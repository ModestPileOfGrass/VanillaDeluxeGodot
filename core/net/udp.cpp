// See udp.h
#include "udp.h"
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <windows.h>
#include <mstcpip.h>
typedef int socklen;
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#define closesocket ::close
typedef socklen_t socklen;
#endif

namespace net {

Micros now_us() {
#ifdef _WIN32
    static LARGE_INTEGER rate;
    LARGE_INTEGER t;
    if (!rate.QuadPart) QueryPerformanceFrequency(&rate);
    QueryPerformanceCounter(&t);
    return t.QuadPart / rate.QuadPart * 1000000 + t.QuadPart % rate.QuadPart * 1000000 / rate.QuadPart;
#else
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (Micros) t.tv_sec * 1000000 + t.tv_nsec / 1000;
#endif
}

static bool start() {
#ifdef _WIN32
    static const bool ok = [] { WSADATA d; return WSAStartup(MAKEWORD(2, 2), &d) == 0; }();
    return ok;
#else
    return true;
#endif
}

static Address from_v4(const in_addr &a, uint16_t port) {
    Address r;
    r.ip[10] = r.ip[11] = 0xff;
    memcpy(r.ip + 12, &a, 4);
    r.port = port;
    return r;
}

bool Address::ok() const {
    if (!port) return false;
    if (v4()) return ip[12] != 0 && ip[12] < 224;
    bool any = false;
    for (int i = 0; i < 16; i++) any |= ip[i] != 0;
    return any && ip[0] != 0xff;
}
bool Address::home() const {
    if (v4()) return ip[12] == 10 || ip[12] == 127 || (ip[12] == 192 && ip[13] == 168) || (ip[12] == 172 && (ip[13] & 0xf0) == 16) ||
                     (ip[12] == 169 && ip[13] == 254);
    static const uint8_t self[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
    return !memcmp(ip, self, 16) || (ip[0] & 0xfe) == 0xfc || (ip[0] == 0xfe && (ip[1] & 0xc0) == 0x80);
}
std::string Address::text() const {
    char a[64] = "", out[80];
    if (v4()) snprintf(out, sizeof out, "%d.%d.%d.%d:%d", ip[12], ip[13], ip[14], ip[15], port);
    else {
        inet_ntop(AF_INET6, (void *) ip, a, sizeof a);
        snprintf(out, sizeof out, "[%s]:%d", a, port);
    }
    return out;
}
bool Address::parse(const char *text, Address *out) {
    start();
    char host[80];
    const char *colon = strrchr(text, ':');
    if (!colon || colon == text || colon - text >= (int) sizeof host) return false;
    const int port = atoi(colon + 1);
    if (port < 1 || port > 65535) return false;
    size_t n = (size_t) (colon - text);
    const bool box = text[0] == '[' && text[n - 1] == ']';
    memcpy(host, text + box, n - 2 * (size_t) box);
    host[n - 2 * (size_t) box] = 0;
    *out = Address();
    if (box) {
        if (inet_pton(AF_INET6, host, out->ip) != 1) return false;
        out->port = (uint16_t) port;
    } else {
        in_addr a;
        if (inet_pton(AF_INET, host, &a) != 1) return false;
        *out = from_v4(a, (uint16_t) port);
    }
    return out->ok();
}
bool Address::find(const char *host, uint16_t port, bool v6, Address *out) {
    if (!start()) return false;
    addrinfo want = {}, *list = nullptr;
    want.ai_family = v6 ? AF_INET6 : AF_INET;
    want.ai_socktype = SOCK_DGRAM;
    if (getaddrinfo(host, nullptr, &want, &list) != 0) return false;
    bool found = false;
    if (list) {
        if (v6) {
            *out = Address();
            memcpy(out->ip, &((const sockaddr_in6 *) list->ai_addr)->sin6_addr, 16);
            out->port = port;
        } else *out = from_v4(((const sockaddr_in *) list->ai_addr)->sin_addr, port);
        found = true;
    }
    freeaddrinfo(list);
    return found;
}

bool Udp::open(uint16_t port, bool only_v4, int memory) {
    close();
    if (!start()) return false;
    for (const bool v6 : {true, false}) {
        if (v6 && only_v4) continue;
        const auto s = ::socket(v6 ? AF_INET6 : AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if ((intptr_t) s == -1) continue;
        int off = 0, size = memory;
        bool ok = !v6 || setsockopt(s, IPPROTO_IPV6, IPV6_V6ONLY, (const char *) &off, sizeof off) == 0;
        setsockopt(s, SOL_SOCKET, SO_RCVBUF, (const char *) &size, sizeof size);
        setsockopt(s, SOL_SOCKET, SO_SNDBUF, (const char *) &size, sizeof size);
        sockaddr_storage a = {};
        socklen n;
        if (v6) {
            auto *p = (sockaddr_in6 *) &a;
            p->sin6_family = AF_INET6;
            p->sin6_port = htons(port);
            n = sizeof *p;
        } else {
            auto *p = (sockaddr_in *) &a;
            p->sin_family = AF_INET;
            p->sin_port = htons(port);
            n = sizeof *p;
        }
#ifdef _WIN32
        BOOL alone = TRUE;                   // else Windows lets a second program take the same port, and packets go to either
        setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char *) &alone, sizeof alone);
#endif
        ok = ok && bind(s, (const sockaddr *) &a, n) == 0;
#ifdef _WIN32
        u_long on = 1;
        ok = ok && ioctlsocket(s, FIONBIO, &on) == 0;
        // Without this an answer "nobody is there" makes the next receive fail.
        BOOL no = FALSE;
        DWORD got;
        const DWORD connreset = 0x9800000c;  // SIO_UDP_CONNRESET, not in every header
        WSAIoctl(s, connreset, &no, sizeof no, nullptr, 0, &got, nullptr, nullptr);
#else
        ok = ok && fcntl(s, F_SETFL, O_NONBLOCK) == 0;
#endif
        n = sizeof a;
        if (ok && getsockname(s, (sockaddr *) &a, &n) == 0) {
            socket_ = (intptr_t) s;
            v6_ = v6;
            port_ = ntohs(v6 ? ((sockaddr_in6 *) &a)->sin6_port : ((sockaddr_in *) &a)->sin_port);
            return true;
        }
        closesocket(s);
        if (port && v6 && !ok) {                     // taken, or no IPv6 at all on this PC?
            Udp free;
            if (free.open(0) && free.v6_) return false;
        }
    }
    return false;
}

void Udp::close() {
    if (socket_ == -1) return;
#ifdef _WIN32
    closesocket((SOCKET) socket_);
#else
    closesocket((int) socket_);
#endif
    socket_ = -1;
}

Address Udp::lab;
enum { LAB_HEAD = 18 };

bool Udp::send(const Address &to, const void *data, int size) {
    if (!lab.port) return to.ok() && send_any(to, data, size);
    uint8_t b[LAB_HEAD + 2048];
    if (!to.ok() || size > 2048) return false;
    memcpy(b, to.ip, 16);
    b[16] = (uint8_t) to.port, b[17] = (uint8_t) (to.port >> 8);
    memcpy(b + LAB_HEAD, data, (size_t) size);
    return send_any(lab, b, size + LAB_HEAD);
}
bool Udp::send_any(const Address &to, const void *data, int size) {
    if (socket_ == -1) return false;
    sockaddr_storage a = {};
    socklen n;
    if (v6_) {
        auto *p = (sockaddr_in6 *) &a;
        p->sin6_family = AF_INET6;
        p->sin6_port = htons(to.port);
        memcpy(&p->sin6_addr, to.ip, 16);
        p->sin6_scope_id = to.zone;
        n = sizeof *p;
    } else {
        if (!to.v4()) return false;
        auto *p = (sockaddr_in *) &a;
        p->sin_family = AF_INET;
        p->sin_port = htons(to.port);
        memcpy(&p->sin_addr, to.ip + 12, 4);
        n = sizeof *p;
    }
#ifdef _WIN32
    return sendto((SOCKET) socket_, (const char *) data, size, 0, (const sockaddr *) &a, n) == size;
#else
    return sendto((int) socket_, data, (size_t) size, 0, (const sockaddr *) &a, n) == size;
#endif
}

int Udp::receive(Address *from, void *out, int room) {
    if (socket_ == -1) return 0;
    for (int tries = 0; tries < 16; tries++) {
        sockaddr_storage a = {};
        socklen n = sizeof a;
#ifdef _WIN32
        const int size = recvfrom((SOCKET) socket_, (char *) out, room, 0, (sockaddr *) &a, &n);
        if (size < 0) {
            if (WSAGetLastError() == WSAEWOULDBLOCK) return 0;
            continue;                // too large, or an old error: the next one
        }
#else
        const int size = (int) recvfrom((int) socket_, out, (size_t) room, 0, (sockaddr *) &a, &n);
        if (size < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) return 0;
            continue;
        }
#endif
        if (size == 0) continue;
        if (a.ss_family == AF_INET6) {
            const auto *p = (const sockaddr_in6 *) &a;
            memcpy(from->ip, &p->sin6_addr, 16);
            from->port = ntohs(p->sin6_port);
        } else {
            const auto *p = (const sockaddr_in *) &a;
            *from = from_v4(p->sin_addr, ntohs(p->sin_port));
        }
        if (lab.port) {
            if (!(*from == lab) || size < LAB_HEAD) continue;
            uint8_t *b = (uint8_t *) out;
            memcpy(from->ip, b, 16);
            from->port = (uint16_t) (b[16] | b[17] << 8);
            memmove(b, b + LAB_HEAD, (size_t) (size - LAB_HEAD));
            return size - LAB_HEAD;
        }
        return size;
    }
    return 0;
}

bool Udp::wait(int ms) {
    if (socket_ == -1) return false;
#ifdef _WIN32
    WSAPOLLFD p = {(SOCKET) socket_, POLLRDNORM, 0};
    return WSAPoll(&p, 1, ms) > 0;
#else
    pollfd p = {(int) socket_, POLLIN, 0};
    return poll(&p, 1, ms) > 0;
#endif
}

// The address that this PC uses towards the internet. Nothing is sent: connecting a UDP socket only looks up the way.
static bool used(bool v6, Address *out) {
    Address there;
    Address::parse(v6 ? "[2001:4860:4860::8888]:9" : "8.8.8.8:9", &there);
    const auto s = ::socket(v6 ? AF_INET6 : AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if ((intptr_t) s == -1) return false;
    sockaddr_in6 six = {};
    sockaddr_in four = {};
    six.sin6_family = AF_INET6;
    four.sin_family = AF_INET;
    six.sin6_port = four.sin_port = htons(9);
    memcpy(&six.sin6_addr, there.ip, 16);
    memcpy(&four.sin_addr, there.ip + 12, 4);
    socklen n = v6 ? sizeof six : sizeof four;
    sockaddr *a = v6 ? (sockaddr *) &six : (sockaddr *) &four;
    const bool ok = connect(s, a, n) == 0 && getsockname(s, a, &n) == 0;
    closesocket(s);
    if (!ok) return false;
    if (v6) memcpy(out->ip, &six.sin6_addr, 16);
    else *out = from_v4(four.sin_addr, 0);
    return true;
}

bool Udp::router(bool v6, Address *router, Address *own) {
    if (!start() || !used(v6, own)) return false;
#ifdef _WIN32
    ULONG size = 65536;
    std::vector<uint8_t> buffer(size);
    auto *list = (IP_ADAPTER_ADDRESSES *) buffer.data();
    if (GetAdaptersAddresses(v6 ? AF_INET6 : AF_INET, GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER, nullptr, list, &size)) return false;
    for (auto *a = list; a; a = a->Next) {
        bool here = false;
        for (auto *u = a->FirstUnicastAddress; u; u = u->Next)
            here |= v6 ? !memcmp(&((const sockaddr_in6 *) u->Address.lpSockaddr)->sin6_addr, own->ip, 16) : !memcmp(&((const sockaddr_in *) u->Address.lpSockaddr)->sin_addr, own->ip + 12, 4);
        if (!here || !a->FirstGatewayAddress) continue;
        const sockaddr *g = a->FirstGatewayAddress->Address.lpSockaddr;
        if (v6) {
            *router = Address();
            memcpy(router->ip, &((const sockaddr_in6 *) g)->sin6_addr, 16);
            router->zone = ((const sockaddr_in6 *) g)->sin6_scope_id;
            if (!router->zone) router->zone = a->Ipv6IfIndex;
        } else *router = from_v4(((const sockaddr_in *) g)->sin_addr, 0);
        return true;
    }
    return false;
#else
    FILE *f = v6 ? nullptr : fopen("/proc/net/route", "r");
    if (!f) return false;
    char line[256];
    bool found = false;
    while (!found && fgets(line, sizeof line, f)) {
        unsigned to, by;
        if (sscanf(line, "%*s %x %x", &to, &by) != 2 || to || !by) continue;
        in_addr a;
        a.s_addr = by;
        *router = from_v4(a, 0);
        found = true;
    }
    fclose(f);
    return found;
#endif
}

std::vector<Address> Udp::own(uint16_t port) {
    std::vector<Address> out;
    if (!start()) return out;
    // The one in use comes first. Of IPv6, only that one: a firewall opens for the address that packets come from.
    Address first;
    for (const bool v6 : {false, true})
        if (used(v6, &first) && (first.port = port, first.ok()) && first.v4() != v6 && (first.v4() ? first.ip[12] != 127 : !first.home())) out.push_back(first);
    auto add = [&](const sockaddr *s) {
        Address a;
        if (s && s->sa_family == AF_INET) a = from_v4(((const sockaddr_in *) s)->sin_addr, port);
        else if (s && s->sa_family == AF_INET6) {
            memcpy(a.ip, &((const sockaddr_in6 *) s)->sin6_addr, 16);
            a.port = port;
            for (auto &o : out) if (!o.v4()) return;
            if (a.home()) return;     // link-local addresses need a zone, the IPv4 one serves the home network
        } else return;
        if (!a.ok() || (a.v4() && (a.ip[12] == 127 || (a.ip[12] == 169 && a.ip[13] == 254)))) return;
        for (auto &o : out) if (o == a) return;
        if (out.size() < 8) out.push_back(a);
    };
#ifdef _WIN32
    ULONG size = 32768;
    std::vector<uint8_t> buffer(size);
    auto *list = (IP_ADAPTER_ADDRESSES *) buffer.data();
    const ULONG flags = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER | GAA_FLAG_SKIP_FRIENDLY_NAME;
    if (GetAdaptersAddresses(AF_UNSPEC, flags, nullptr, list, &size) == ERROR_BUFFER_OVERFLOW) {
        buffer.resize(size);
        list = (IP_ADAPTER_ADDRESSES *) buffer.data();
        if (GetAdaptersAddresses(AF_UNSPEC, flags, nullptr, list, &size)) return out;
    }
    for (auto *a = list; a; a = a->Next) {
        if (a->OperStatus != IfOperStatusUp || a->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
        bool made_up = false;                // networks of virtual machines: no friend is there
        for (const wchar_t *name : {L"Hyper-V", L"VirtualBox", L"VMware", L"WSL"}) made_up |= a->Description && wcsstr(a->Description, name);
        if (made_up) continue;
        for (auto *u = a->FirstUnicastAddress; u; u = u->Next) add(u->Address.lpSockaddr);
    }
#else
    ifaddrs *list = nullptr;
    if (getifaddrs(&list)) return out;
    for (auto *a = list; a; a = a->ifa_next)
        if ((a->ifa_flags & IFF_UP) && !(a->ifa_flags & IFF_LOOPBACK)) add(a->ifa_addr);
    freeifaddrs(list);
#endif
    return out;
}

}  // namespace net
