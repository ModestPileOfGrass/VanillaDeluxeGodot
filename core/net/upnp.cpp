// See upnp.h
#include "upnp.h"
#include "secure.h"
#include <stdio.h>
#include <stdlib.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <thread>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET Sock;
#define CLOSE closesocket
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
typedef int Sock;
#define CLOSE ::close
#endif

namespace net {

Address Upnp::search_at, Upnp::ask_at;
int Upnp::renew_seconds;

namespace {
enum How { NONE, PCP, PMP, IGD };
struct Service { std::string host, path, type; uint16_t port = 0; };       // the page of a router that takes UPnP commands
struct Opening {                       // one router that lets us in
    How how = NONE;
    Address router, client, outside;   // client: who the packets are for, as this router sees it
    uint16_t inside = 0;               // the port there
    uint8_t nonce[12] = {};
    Service at;                        // UPnP only
    int seconds = 0;                   // how long it stays, 0 = for ever
    Micros next = 0;                   // when to ask again
};
}  // namespace

struct Upnp::Job {
    std::mutex lock;
    std::thread thread;
    State state = Working;
    std::string why, how;
    uint16_t port = 0;
    Address outside;
    std::atomic<bool> stop{false};
    std::vector<Opening> open;         // only used by the thread, and by close() after it
    bool refused = false, found = false;
    void run();
    bool first();
    void second();
    void six();
    bool add(Opening &o, int life);
    bool pcp(Opening &o, int life);
    bool igd(Opening &o, int life);
    bool search(const Address &where, bool group, Service *out);
    bool describe(const std::string &location, const Address &from, Service *out);
    void tell();
};

namespace {
void limit(Sock s, int ms) {
#ifdef _WIN32
    DWORD t = (DWORD) ms;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *) &t, sizeof t);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char *) &t, sizeof t);
#else
    timeval t = {ms / 1000, ms % 1000 * 1000};
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &t, sizeof t);
#endif
}

// One request to the router. own: gets the address of this PC as the router sees it.
std::string http(const std::string &host, uint16_t port, const std::string &request, std::string *own) {
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    if (inet_pton(AF_INET, host.c_str(), &a.sin_addr) != 1) return "";
    const Sock s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if ((intptr_t) s == -1) return "";
    limit(s, 3000);
    std::string out;
    if (connect(s, (const sockaddr *) &a, sizeof a) == 0 && ::send(s, request.data(), (int) request.size(), 0) == (int) request.size()) {
        if (own) {
            sockaddr_in me = {};
#ifdef _WIN32
            int n = sizeof me;
#else
            socklen_t n = sizeof me;
#endif
            char text[32] = "";
            if (getsockname(s, (sockaddr *) &me, &n) == 0) inet_ntop(AF_INET, &me.sin_addr, text, sizeof text);
            *own = text;
        }
        char b[4096];
        for (int n; out.size() < 200000 && (n = (int) recv(s, b, sizeof b, 0)) > 0;) {
            out.append(b, (size_t) n);
            // Some routers keep the connection open: stop when the announced length is there
            const size_t head = out.find("\r\n\r\n");
            if (head == std::string::npos) continue;
            size_t at = 0;
            for (const char *name : {"Content-Length:", "CONTENT-LENGTH:", "content-length:"})
                if (!at && (at = out.find(name)) == std::string::npos) at = 0;
            if (at && at < head && out.size() >= head + 4 + (size_t) atoi(out.c_str() + at + 15)) break;
        }
    }
    CLOSE(s);
    return out;
}

std::string between(const std::string &s, const std::string &a, const std::string &b, size_t from = 0) {
    const size_t i = s.find(a, from);
    if (i == std::string::npos) return "";
    const size_t j = s.find(b, i + a.size());
    return j == std::string::npos ? "" : s.substr(i + a.size(), j - i - a.size());
}

// "http://192.168.0.1:5000/desc.xml". Only the router's own address counts: nobody can send this PC somewhere else.
bool split(const std::string &url, std::string *host, uint16_t *port, std::string *path) {
    if (url.compare(0, 7, "http://")) return false;
    const size_t slash = url.find('/', 7), end = slash == std::string::npos ? url.size() : slash;
    const std::string where = url.substr(7, end - 7);
    const size_t colon = where.find(':');
    *host = where.substr(0, colon);
    const int p = colon == std::string::npos ? 80 : atoi(where.c_str() + colon + 1);
    *port = (uint16_t) p;
    *path = slash == std::string::npos ? "/" : url.substr(slash);
    return p > 0 && p < 65536;
}
}  // namespace

bool Upnp::Job::describe(const std::string &location, const Address &from, Service *out) {
    std::string where, way;
    uint16_t at;
    if (!split(location, &where, &at, &way)) return false;
    Address router;
    if (!Address::parse((where + ":" + std::to_string(at)).c_str(), &router) || memcmp(router.ip, from.ip, 16) || !router.home()) return false;
    const std::string xml = http(where, at, "GET " + way + " HTTP/1.1\r\nHost: " + where + ":" + std::to_string(at) + "\r\nConnection: close\r\n\r\n", nullptr);
    for (const char *type : {"urn:schemas-upnp-org:service:WANIPConnection:1", "urn:schemas-upnp-org:service:WANIPConnection:2",
                             "urn:schemas-upnp-org:service:WANPPPConnection:1"}) {
        const size_t i = xml.find(type);
        if (i == std::string::npos) continue;
        std::string control = between(xml, "<controlURL>", "</controlURL>", i);
        if (control.empty()) continue;
        out->host = where;
        out->port = at;
        if (control.compare(0, 7, "http://") == 0) {
            std::string h;
            uint16_t p;
            if (!split(control, &h, &p, &control) || h != where) continue;
            out->port = p;
        }
        out->path = control[0] == '/' ? control : "/" + control;
        out->type = type;
        return true;
    }
    return false;
}

static std::string soap(const Service &s, const char *action, const std::string &args, int *code) {
    const std::string body = std::string("<?xml version=\"1.0\"?><s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" ") +
        "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:" + action + " xmlns:u=\"" + s.type + "\">" + args + "</u:" + action +
        "></s:Body></s:Envelope>";
    const std::string head = "POST " + s.path + " HTTP/1.1\r\nHost: " + s.host + ":" + std::to_string(s.port) + "\r\nContent-Type: text/xml; charset=\"utf-8\"\r\nSOAPAction: \"" +
        s.type + "#" + action + "\"\r\nContent-Length: " + std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n";
    const std::string answer = http(s.host, s.port, head + body, nullptr);
    *code = answer.size() > 12 ? atoi(answer.c_str() + 9) : 0;
    return answer;
}

// Who takes UPnP commands? group: everybody in the home network is asked, else only one address
bool Upnp::Job::search(const Address &where, bool group, Service *out) {
    static const char ask[] = "M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nST: urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\nMAN: \"ssdp:discover\"\r\nMX: 2\r\n\r\n";
    Udp u;
    if (!u.open(0, true)) return false;
    for (int tries = 0; tries < (group ? 3 : 1) && !stop; tries++) {
        u.send_any(where, ask, sizeof ask - 1);
        const Micros end = now_us() + 1300000;
        while (!stop && now_us() < end) {
            if (!u.wait(100)) continue;
            char b[2048];
            Address from;
            const int n = u.receive(&from, b, sizeof b - 1);
            if (n <= 0) continue;
            b[n] = 0;
            std::string low(b), text(b);
            for (char &c : low) if (c >= 'A' && c <= 'Z') c = (char) (c + 32);
            const size_t i = low.find("\nlocation:");
            if (i == std::string::npos) continue;
            size_t s = i + 10, e = text.find_first_of("\r\n", s);
            while (s < text.size() && text[s] == ' ') s++;
            if (describe(text.substr(s, e == std::string::npos ? e : e - s), from, out)) return true;
        }
    }
    return false;
}

// UPnP: opens for `life` seconds, or closes (0)
bool Upnp::Job::igd(Opening &o, int life) {
    int code = 0;
    auto ports = [&](int outside) { return "<NewRemoteHost></NewRemoteHost><NewExternalPort>" + std::to_string(outside) + "</NewExternalPort><NewProtocol>UDP</NewProtocol>"; };
    if (!life) return soap(o.at, "DeletePortMapping", ports(o.outside.port), &code), true;
    std::string client = o.client.text();
    client.resize(client.rfind(':'));
    // Another PC of this home may have the same port already: then the next one
    const int from = o.outside.port ? o.outside.port : o.inside, to = o.outside.port ? from : from + 3;
    for (int p = from; p <= to && !stop; p++)
        for (const int lease : {life, 0}) {                // some routers only know "for ever"
            soap(o.at, "AddPortMapping", ports(p) + "<NewInternalPort>" + std::to_string(o.inside) + "</NewInternalPort><NewInternalClient>" + client +
                 "</NewInternalClient><NewEnabled>1</NewEnabled><NewPortMappingDescription>Vanilla Deluxe</NewPortMappingDescription><NewLeaseDuration>" + std::to_string(lease) +
                 "</NewLeaseDuration>", &code);
            if (code != 200) continue;
            o.seconds = lease;
            std::string ip = between(soap(o.at, "GetExternalIPAddress", "", &code), "<NewExternalIPAddress>", "</NewExternalIPAddress>");
            Address a;
            if (Address::parse((ip + ":" + std::to_string(p)).c_str(), &a)) o.outside = a;
            else o.outside.port = (uint16_t) p;
            return true;
        }
    refused = true;
    return false;
}

// PCP, or NAT-PMP when the router only knows the older one. life 0 closes.
bool Upnp::Job::pcp(Opening &o, int life) {
    Udp u;
    if (!u.open(0, o.router.v4())) return false;
    bool old = o.how == PMP;
    auto put = [](uint8_t *p, uint32_t v, int n) { for (int i = n; i-- > 0; v >>= 8) p[i] = (uint8_t) v; };
    auto get = [](const uint8_t *p, int n) { uint32_t v = 0; for (int i = 0; i < n; i++) v = v << 8 | p[i]; return v; };
    Address router_ip;
    bool mapped = false;
    int wait = 200;
    for (int tries = 0; tries < 4 && !(stop && life); tries++, wait *= 2) {
        uint8_t q[60] = {};
        if (!old) {
            q[0] = 2, q[1] = 1;
            put(q + 4, (uint32_t) life, 4);
            memcpy(q + 8, o.client.ip, 16);
            memcpy(q + 24, o.nonce, 12);
            q[36] = 17;
            put(q + 40, o.inside, 2);
            put(q + 42, life ? (o.outside.port ? o.outside.port : o.inside) : 0, 2);
            if (o.router.v4()) q[54] = q[55] = 0xff;
            u.send_any(o.router, q, 60);
        } else {
            u.send_any(o.router, q, 2);                    // which address does the router have outside?
            q[1] = 1;
            put(q + 4, o.inside, 2);
            put(q + 6, life ? (o.outside.port ? o.outside.port : o.inside) : 0, 2);
            put(q + 8, (uint32_t) life, 4);
            u.send_any(o.router, q, 12);
        }
        const Micros end = now_us() + wait * 1000;
        while (now_us() < end) {
            if (!u.wait(20)) continue;
            uint8_t a[1100];
            Address from;
            const int n = u.receive(&from, a, sizeof a);
            if (n < 4 || !(from == o.router)) continue;
            found = true;
            if (!old && a[0] == 0) { old = true, wait = 100; break; }      // "I only know version 0"
            if (!old && a[0] == 2 && a[1] == 0x81) {
                if (a[3] || n < 60 || memcmp(a + 24, o.nonce, 12)) { if (a[3]) return refused = true, false; continue; }
                o.how = PCP;
                if (!life) return true;
                o.seconds = (int) std::min(get(a + 4, 4), 86400u);
                memcpy(o.outside.ip, a + 44, 16);
                o.outside.port = (uint16_t) get(a + 42, 2);
                return o.seconds > 0;
            }
            if (old && a[0] == 0 && a[1] == 128 && n >= 12 && !get(a + 2, 2)) router_ip.ip[10] = router_ip.ip[11] = 0xff, memcpy(router_ip.ip + 12, a + 8, 4), router_ip.port = 1;
            if (old && a[0] == 0 && a[1] == 129 && n >= 16) {
                if (get(a + 2, 2)) return refused = true, false;
                o.how = PMP;
                if (!life) return true;
                o.seconds = (int) std::min(get(a + 12, 4), 86400u);
                o.outside.port = (uint16_t) get(a + 10, 2);
                mapped = o.seconds > 0;
            }
            if (mapped && router_ip.port) { memcpy(o.outside.ip, router_ip.ip, 16); return true; }
        }
    }
    return false;
}

bool Upnp::Job::add(Opening &o, int life) {
    if (!(o.how == IGD ? igd(o, life) : pcp(o, life))) return false;
    const int again = renew_seconds ? renew_seconds : o.seconds ? std::max(30, o.seconds / 2) : 1 << 30;
    o.next = now_us() + (Micros) again * 1000000;
    return true;
}

bool Upnp::Job::first() {
    Opening o;
    o.inside = port;
    random_bytes(o.nonce, 12);
    const bool known = ask_at.port ? Address::parse("127.0.0.1:1", &o.client) : Udp::router(false, &o.router, &o.client);
    if (ask_at.port) o.router = ask_at;
    else o.router.port = 5351;
    if (known && o.router.home() && add(o, 7200)) return open.push_back(o), true;
    if (stop) return false;
    Address group = search_at;
    if (!group.port) Address::parse("223.255.255.250:1900", &group), group.ip[12] = 239;
    if (!search(group, true, &o.at)) return false;
    found = true;
    std::string own;                   // of several adapters: the address that this router sees
    http(o.at.host, o.at.port, "GET / HTTP/1.1\r\nHost: " + o.at.host + "\r\nConnection: close\r\n\r\n", &own);
    Address::parse((own + ":1").c_str(), &o.client);
    Address::parse((o.at.host + ":1").c_str(), &o.router);
    o.how = IGD;
    o.outside = Address();
    if (!add(o, 7200)) return false;
    open.push_back(o);
    return true;
}

// The own router's outside address is in another home network: a second router. Most have the number 1 or 254 there.
void Upnp::Job::second() {
    const Opening &a = open[0];
    if (!a.outside.v4() || !a.outside.home() || (a.outside.ip[12] == 127 && !ask_at.port)) return;
    for (const int last : {1, 254}) {
        Opening o;
        o.inside = a.outside.port;
        o.client = a.outside;
        o.router = a.outside;
        o.router.ip[15] = (uint8_t) last;
        o.router.port = ask_at.port ? ask_at.port : 5351;
        random_bytes(o.nonce, 12);
        bool ok = add(o, 7200);
        if (!ok && !stop) {
            Address where = o.router;
            where.port = search_at.port ? search_at.port : 1900;
            o.how = IGD;
            o.outside = Address();
            ok = search(where, false, &o.at) && add(o, 7200);
        }
        if (ok) return open.push_back(o);
        if (stop) return;
    }
}

// IPv6 has no other address outside, but a firewall in the router
void Upnp::Job::six() {
    Opening o;
    if (ask_at.port || !Udp::router(true, &o.router, &o.client) || o.client.home()) return;
    o.router.port = 5351;
    o.inside = port;
    random_bytes(o.nonce, 12);
    if (add(o, 7200)) open.push_back(o);
}

void Upnp::Job::tell() {
    std::lock_guard<std::mutex> hold(lock);
    outside = Address();
    how.clear();
    static const char *names[] = {"", "PCP", "NAT-PMP", "UPnP"};
    int routers = 0;
    for (auto &o : open) {
        if (o.router.v4()) outside = o.outside, routers++;
        how += (how.empty() ? "" : ", ") + std::string(names[o.how]) + (o.router.v4() ? routers > 1 ? " for the second router" : "" : " for IPv6");
    }
    if (!routers) outside = Address();
    state = open.empty() ? Failed : Open;
    why = !open.empty() ? "" : refused ? "the router refused" : found ? "the router did not do it" : "the router does not offer it";
}

void Upnp::Job::run() {
    while (!stop) {
        const bool ok = first();
        if (ok && !stop) tell(), second();
        if (!stop) six();
        tell();
        Micros again = now_us() + 60000000;             // refused or not there: perhaps the switch is turned on in the meantime
        bool lost = false;
        while (!stop && !lost && (!open.empty() || now_us() < again)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            for (auto &o : open)
                if (now_us() > o.next) {
                    if (add(o, 7200)) tell();
                    else lost = true;                   // the router was started again: from the beginning
                }
        }
        if (lost && !stop) open.clear();
    }
}

void Upnp::open(uint16_t port) {
    close();
    job_ = new Job;
    job_->port = port;
    job_->thread = std::thread([j = job_] { j->run(); });
}
void Upnp::close() {
    if (!job_) return;
    job_->stop = true;
    job_->thread.join();
    for (size_t i = job_->open.size(); i-- > 0;) job_->add(job_->open[i], 0);      // the farthest first: the way there leads through the others
    delete job_;
    job_ = nullptr;
}
Upnp::State Upnp::state() const {
    if (!job_) return Off;
    std::lock_guard<std::mutex> hold(job_->lock);
    return job_->state;
}
std::string Upnp::why() const {
    if (!job_) return "";
    std::lock_guard<std::mutex> hold(job_->lock);
    return job_->why;
}
Address Upnp::outside() const {
    if (!job_) return Address();
    std::lock_guard<std::mutex> hold(job_->lock);
    return job_->outside;
}
std::string Upnp::how() const {
    if (!job_) return "";
    std::lock_guard<std::mutex> hold(job_->lock);
    return job_->how;
}
bool Upnp::behind_another() const {
    const Address a = outside();
    return a.port && (a.home() || (a.v4() && a.ip[12] == 100 && (a.ip[13] & 0xc0) == 64));
}

}  // namespace net
