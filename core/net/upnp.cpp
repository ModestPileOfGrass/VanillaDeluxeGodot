// See upnp.h
#include "upnp.h"
#include <stdio.h>
#include <stdlib.h>
#include <atomic>
#include <memory>
#include <mutex>
#include <thread>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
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

Address Upnp::search_at;

struct Upnp::Job {
    std::mutex lock;
    std::thread thread;
    State state = Working;
    std::string why, host, path, service;
    uint16_t port = 0, http_port = 0;
    Address outside;
    std::atomic<bool> stop{false};
    void run();
    bool describe(const std::string &location, const Address &from);
    std::string soap(const char *action, const std::string &args, int *code);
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

bool Upnp::Job::describe(const std::string &location, const Address &from) {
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
        host = where;
        http_port = at;
        if (control.compare(0, 7, "http://") == 0) {
            std::string h;
            uint16_t p;
            if (!split(control, &h, &p, &control) || h != where) continue;
            http_port = p;
        }
        path = control[0] == '/' ? control : "/" + control;
        service = type;
        return true;
    }
    return false;
}

std::string Upnp::Job::soap(const char *action, const std::string &args, int *code) {
    const std::string body = std::string("<?xml version=\"1.0\"?><s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" ") +
        "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:" + action + " xmlns:u=\"" + service + "\">" + args + "</u:" + action +
        "></s:Body></s:Envelope>";
    const std::string head = "POST " + path + " HTTP/1.1\r\nHost: " + host + ":" + std::to_string(http_port) + "\r\nContent-Type: text/xml; charset=\"utf-8\"\r\nSOAPAction: \"" +
        service + "#" + action + "\"\r\nContent-Length: " + std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n";
    const std::string answer = http(host, http_port, head + body, nullptr);
    *code = answer.size() > 12 ? atoi(answer.c_str() + 9) : 0;
    return answer;
}

void Upnp::Job::run() {
    auto finish = [&](State s, const char *text) {
        std::lock_guard<std::mutex> hold(lock);
        state = s;
        why = text;
    };
    // Who is the router?
    Udp u;
    if (!u.open(0, true)) return finish(Failed, "no socket");
    Address group = search_at;
    if (!group.port) Address::parse("223.255.255.250:1900", &group), group.ip[12] = 239;
    static const char ask[] = "M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nST: urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\nMAN: \"ssdp:discover\"\r\nMX: 2\r\n\r\n";
    bool found = false;
    for (int tries = 0; tries < 3 && !found && !stop; tries++) {
        u.send_any(group, ask, sizeof ask - 1);
        const Micros end = now_us() + 1300000;
        while (!found && !stop && now_us() < end) {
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
            found = describe(text.substr(s, e == std::string::npos ? e : e - s), from);
        }
    }
    if (!found) return finish(Failed, "the router does not offer it");
    std::string own;
    http(host, http_port, "GET / HTTP/1.1\r\nHost: " + host + "\r\nConnection: close\r\n\r\n", &own);
    int code = 0;
    const std::string p = std::to_string(port);
    for (const char *lease : {"7200", "0"}) {      // some routers only know "for ever"
        soap("AddPortMapping", "<NewRemoteHost></NewRemoteHost><NewExternalPort>" + p + "</NewExternalPort><NewProtocol>UDP</NewProtocol><NewInternalPort>" + p +
             "</NewInternalPort><NewInternalClient>" + own + "</NewInternalClient><NewEnabled>1</NewEnabled><NewPortMappingDescription>Vanilla Deluxe</NewPortMappingDescription><NewLeaseDuration>" +
             lease + "</NewLeaseDuration>", &code);
        if (code == 200 || stop) break;
    }
    if (code != 200) return finish(Failed, "the router refused");
    const std::string ip = between(soap("GetExternalIPAddress", "", &code), "<NewExternalIPAddress>", "</NewExternalIPAddress>");
    std::lock_guard<std::mutex> hold(lock);
    Address::parse((ip + ":" + p).c_str(), &outside);
    state = Open;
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
    if (job_->state == Open) {
        int code;
        job_->soap("DeletePortMapping", "<NewRemoteHost></NewRemoteHost><NewExternalPort>" + std::to_string(job_->port) + "</NewExternalPort><NewProtocol>UDP</NewProtocol>", &code);
    }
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
    return job_->state == Open ? job_->outside : Address();
}
bool Upnp::behind_another() const {
    const Address a = outside();
    return a.port && (a.home() || (a.v4() && a.ip[12] == 100 && (a.ip[13] & 0xc0) == 64));
}

}  // namespace net
