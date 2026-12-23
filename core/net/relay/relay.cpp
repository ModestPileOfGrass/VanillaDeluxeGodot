// The meeting server: a small program for a cheap server, for players without any other service.
//
//   net_relay [PORT] [--local]          default port 27016 (UDP). --local: only this PC may connect (tests)
//
// It does three things. It can read none of the players' data: that is protected with a key it never gets.
//   1. Meeting: players with the same room tag get each other's card (their addresses, sealed with the room key).
//   2. "How do I look from outside": it answers every player, and normal STUN questions.
//   3. Relay: it passes packets on between the players of one room when they cannot reach each other directly.
//
// Against abuse: nobody is remembered before he proved that he receives at his address (cookie), answers are never larger
// than questions, every room and every address has limits, and rooms without life are forgotten after one minute.
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include "../hub.h"

using namespace net;

namespace {
enum { PLACES = MAX_PLAYERS, MAX_ROOMS = 20000, MAX_CARD = 700 };
const Micros ROOM_LIFE = 60 * 1000000LL, MEMBER_LIFE = 20 * 1000000LL;
const int ROOM_BYTES = 400000;     // per second and room: four players need about 60000

struct Member {
    bool on = false;
    Address at;
    uint8_t id[8];
    Micros heard = 0;
    std::vector<uint8_t> card;
};
struct Room {
    Member member[PLACES];
    Micros heard = 0, second = 0;
    int bytes = 0;
};
struct Limit { Micros second = 0; int packets = 0; };

typedef std::string Tag;
std::map<Tag, Room> rooms;
std::map<std::string, Limit> limits;    // by address without port
uint8_t secret[32];
Udp udp;
long long total_packets, total_bytes;
volatile sig_atomic_t stop;

void cookie_for(const Address &a, Micros now, uint8_t out[8]) {
    uint8_t d[26], h[32];
    memcpy(d, a.ip, 16);
    memcpy(d + 16, &a.port, 2);
    const int64_t minute = now / 300000000;   // changes every five minutes; the one before is still good
    memcpy(d + 18, &minute, 8);
    hash_key(h, secret, "cookie", d, sizeof d);
    memcpy(out, h, 8);
}
bool cookie_ok(const Address &a, Micros now, const uint8_t c[8]) {
    uint8_t want[8];
    for (int k = 0; k < 2; k++) {
        cookie_for(a, now - k * 300000000LL, want);
        if (!memcmp(want, c, 8)) return true;
    }
    return false;
}

void refuse(const Address &to, const char *why) {
    uint8_t b[64] = {FIRST_RELAY, RELAY_NO};
    const size_t n = std::min(strlen(why), sizeof b - 2);
    memcpy(b + 2, why, n);
    udp.send(to, b, (int) n + 2);
}

void join(const Address &from, const uint8_t *d, int size, Micros now) {
    Reader r(d + 2, size - 2);
    uint8_t tag[8], id[8], cookie[8];
    r.raw(tag, 8);
    r.raw(id, 8);
    r.raw(cookie, 8);
    const bool create = r.u8() != 0;
    const int card = (int) r.u16();
    if (r.bad || size < 64 || card > r.left() || card > MAX_CARD) return;
    if (!cookie_ok(from, now, cookie)) {
        uint8_t b[10] = {FIRST_RELAY, RELAY_COOKIE};
        cookie_for(from, now, b + 2);
        udp.send(from, b, sizeof b);
        return;
    }
    const Tag key((const char *) tag, 8);
    auto it = rooms.find(key);
    if (it == rooms.end()) {
        if (!create) return refuse(from, "There is no room with this code.");
        if (rooms.size() >= MAX_ROOMS) return refuse(from, "The meeting server is full. Try again later.");
        it = rooms.emplace(key, Room()).first;
    }
    Room &room = it->second;
    int place = -1;
    for (int k = 0; k < PLACES; k++)
        if (room.member[k].on && !memcmp(room.member[k].id, id, 8)) place = k;
    if (place < 0 && create && room.member[0].on) return refuse(from, "This code is already in use.");
    for (int k = create ? 0 : 1; k < PLACES && place < 0; k++)
        if (!room.member[k].on) place = k;
    if (place < 0) return refuse(from, "The room is full.");
    Member &m = room.member[place];
    m.on = true;
    m.at = from;
    memcpy(m.id, id, 8);
    m.heard = room.heard = now;
    m.card.assign(d + 2 + r.at, d + 2 + r.at + card);

    uint8_t b[MAX_CARD + 8];
    Writer w(b, sizeof b);
    w.u8(FIRST_RELAY);
    w.u8(RELAY_WELCOME);
    w.u8((uint32_t) place);
    w.raw(from.ip, 16);
    w.u16(from.port);
    udp.send(from, b, w.at);
    // Everybody gets the others' cards
    for (int k = 0; k < PLACES; k++) {
        if (k == place || !room.member[k].on) continue;
        for (int way = 0; way < 2; way++) {
            const Member &of = way ? m : room.member[k], &to = way ? room.member[k] : m;
            Writer c(b, sizeof b);
            c.u8(FIRST_RELAY);
            c.u8(RELAY_MEMBER);
            c.u8((uint32_t) (way ? place : k));
            c.raw(of.card.data(), (int) of.card.size());
            udp.send(to.at, b, c.at);
        }
    }
}

void pass_on(const Address &from, uint8_t *d, int size, Micros now) {
    if (size < 12 || size > MAX_PACKET + 100) return;
    auto it = rooms.find(Tag((const char *) d + 2, 8));
    if (it == rooms.end()) return;
    Room &room = it->second;
    int place = -1;
    for (int k = 0; k < PLACES; k++)
        if (room.member[k].on && room.member[k].at == from) place = k;
    const int to = d[10];
    if (place < 0 || to >= PLACES || to == place || !room.member[to].on) return;
    if (now - room.second > 1000000) room.second = now, room.bytes = 0;
    if ((room.bytes += size) > ROOM_BYTES) return;
    room.member[place].heard = room.heard = now;
    d[8] = FIRST_RELAY;
    d[9] = RELAY_FROM;
    d[10] = (uint8_t) place;
    udp.send(room.member[to].at, d + 8, size - 8);
}

void stun(const Address &from, const uint8_t *d, int size) {
    static const uint8_t cookie[4] = {0x21, 0x12, 0xa4, 0x42};
    if (size < 20 || memcmp(d + 4, cookie, 4)) return;
    uint8_t b[44] = {1, 1, 0, 12, 0x21, 0x12, 0xa4, 0x42};
    memcpy(b + 8, d + 8, 12);
    b[21] = 0x20;
    const bool v4 = from.v4();
    b[3] = (uint8_t) (v4 ? 12 : 24);
    b[23] = (uint8_t) (v4 ? 8 : 20);
    b[25] = v4 ? 1 : 2;
    b[26] = (uint8_t) (from.port >> 8 ^ 0x21);
    b[27] = (uint8_t) (from.port ^ 0x12);
    for (int i = 0; i < (v4 ? 4 : 16); i++) b[28 + i] = from.ip[(v4 ? 12 : 0) + i] ^ (i < 4 ? cookie[i] : d[8 + i - 4]);
    udp.send(from, b, v4 ? 32 : 44);
}
}  // namespace

int main(int argc, char **argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    int port = 27016;
    bool local = false;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--local")) local = true;
        else port = atoi(argv[i]);
    }
    random_bytes(secret, sizeof secret);
    if (port < 0 || port > 65535 || !udp.open((uint16_t) port)) return printf("cannot open UDP port %d\n", port), 1;
    printf("meeting server on UDP port %d\n", udp.port());
    signal(SIGINT, [](int) { stop = 1; });
    signal(SIGTERM, [](int) { stop = 1; });
    Micros cleaned = 0, said = now_us();
    while (!stop) {
        udp.wait(200);
        const Micros now = now_us();
        uint8_t d[2048];
        Address from;
        for (int i = 0; i < 1000; i++) {
            const int n = udp.receive(&from, d, sizeof d);
            if (!n) break;
            if (local && !(from.v4() && from.ip[12] == 127)) continue;
            total_packets++;
            total_bytes += n;
            if (n < 2) continue;
            if (d[0] == FIRST_RELAY && d[1] == RELAY_TO) { pass_on(from, d, n, now); continue; }
            // Everything else is rare: a small limit per address
            Limit &l = limits[std::string((const char *) from.ip, from.v4() ? 16 : 8)];
            if (now - l.second > 1000000) l.second = now, l.packets = 0;
            if (++l.packets > 60) continue;
            if (d[0] == FIRST_RELAY && d[1] == RELAY_JOIN) join(from, d, n, now);
            else if (d[0] == 0 && d[1] == 1) stun(from, d, n);
        }
        if (now - cleaned > 5000000) {
            cleaned = now;
            for (auto it = rooms.begin(); it != rooms.end();) {
                for (auto &m : it->second.member)
                    if (m.on && now - m.heard > MEMBER_LIFE) m = Member();
                if (now - it->second.heard > ROOM_LIFE) it = rooms.erase(it);
                else ++it;
            }
            for (auto it = limits.begin(); it != limits.end();) {
                if (now - it->second.second > 10000000) it = limits.erase(it);
                else ++it;
            }
        }
        if (now - said > 3600 * 1000000LL) {
            said = now;
            printf("%zu rooms, %lld packets, %lld MB\n", rooms.size(), total_packets, total_bytes >> 20);
        }
    }
    return 0;
}
