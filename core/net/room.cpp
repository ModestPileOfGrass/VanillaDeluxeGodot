// See room.h
#include "room.h"
#include <stdio.h>
#include <algorithm>
extern "C" {
#include "third_party/monocypher/monocypher.h"
}

namespace net {

namespace {
const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
std::string to_text(const uint8_t *d, int n) {
    std::string s;
    for (int i = 0; i < n; i += 3) {
        const uint32_t v = (uint32_t) d[i] << 16 | (i + 1 < n ? d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0);
        s += B64[v >> 18];
        s += B64[v >> 12 & 63];
        if (i + 1 < n) s += B64[v >> 6 & 63];
        if (i + 2 < n) s += B64[v & 63];
    }
    return s;
}
std::vector<uint8_t> from_text(const char *s) {
    std::vector<uint8_t> out;
    uint32_t v = 0;
    int bits = 0;
    for (; *s; s++) {
        if (*s == ' ' || *s == '\n' || *s == '\r' || *s == '\t') continue;
        const char *p = strchr(B64, *s);
        if (!p) return {};
        v = v << 6 | (uint32_t) (p - B64);
        bits += 6;
        if (bits >= 8) out.push_back((uint8_t) (v >> (bits -= 8)));
    }
    return out;
}
void write_addresses(Writer &w, const std::vector<Address> &list) {
    const int n = (int) std::min(list.size(), (size_t) 6);
    w.u8((uint32_t) n);
    for (int i = 0; i < n; i++) {
        const Address &a = list[(size_t) i];
        w.u8(a.v4() ? 4 : 6);
        w.raw(a.ip + (a.v4() ? 12 : 0), a.v4() ? 4 : 16);
        w.u16(a.port);
    }
}
std::vector<Address> read_addresses(Reader &r) {
    std::vector<Address> out;
    const int n = (int) r.u8();
    if (n > 6) { r.bad = true; return out; }
    for (int i = 0; i < n && !r.bad; i++) {
        Address a;
        const uint32_t kind = r.u8();
        if (kind == 4) a.ip[10] = a.ip[11] = 0xff, r.raw(a.ip + 12, 4);
        else if (kind == 6) r.raw(a.ip, 16);
        else { r.bad = true; break; }
        a.port = (uint16_t) r.u16();
        if (!r.bad && a.ok()) out.push_back(a);
    }
    return out;
}
void write_text(Writer &w, const std::string &s, size_t most) {
    const size_t n = std::min(s.size(), most);
    w.u16((uint32_t) n);
    w.raw(s.data(), (int) n);
}
std::string read_text(Reader &r, size_t most) {
    const uint32_t n = r.u16();
    if (r.bad || n > most || (int) n > r.left()) { r.bad = true; return ""; }
    std::string s((const char *) r.p + r.at, n);
    r.at += (int) n;
    for (char &c : s) if ((uint8_t) c < 32) c = ' ';
    return s;
}
// A checksum in the invitation: finds typing and copying mistakes
uint16_t short_sum(const uint8_t *d, int n) {
    uint32_t h = 2166136261u;
    for (int i = 0; i < n; i++) h = (h ^ d[i]) * 16777619u;
    return (uint16_t) (h ^ h >> 16);
}
}  // namespace

std::vector<Address> Room::own() const {
    if (hub_.relay_only()) return {};           // the others must not see them
    std::vector<Address> a = hub_.seen();       // how it looks from outside comes first
    const Micros now = now_us();
    if (!home_at_ || now - home_at_ > 5000000) home_ = Udp::own(hub_.port()), home_at_ = now;
    int six = 0;                                // Windows has several IPv6 addresses for one line: two are enough
    for (auto &o : home_)
        if (std::find(a.begin(), a.end(), o) == a.end() && (o.v4() || o.home() || ++six <= 2)) a.push_back(o);
    return a;
}

void Room::begin(const uint8_t key[32], int place) {
    memcpy(key_, key, 32);
    place_ = place;
    open_ = true;
    started_ = false;
    error.clear();
    box_[0] = 0;
    mail_card_.clear();
    for (auto &m : member_) m = RoomMember();
    hub_.members.clear();
    hub_.place_given = -1;
    hub_.relay_error.clear();
    if (place >= 0) hub_.room(key, place);
    opened_ = now_us();
    card_at_ = 0;
    card_known_ = 99;
}

// ---------------------------------------------------------------- with a meeting server
bool Room::host_code(const Address &server, char code[16]) {
    char place[5];
    uint8_t key[32], tag[32];
    make_code(code);
    if (!read_code(code, place, key)) return false;
    begin(key, 0);
    with_server_ = true;
    static const uint8_t none[32] = {};
    hash_key(tag, none, "room tag", place, 4);      // the server sees only this, never the rest of the code
    hub_.relay(server, tag, true);
    return true;
}
bool Room::join_code(const Address &server, const char *code) {
    char place[5];
    uint8_t key[32], tag[32];
    if (!read_code(code, place, key)) {
        error = "This is not a complete code. It has 12 letters and digits.";
        return false;
    }
    begin(key, -1);
    with_server_ = true;
    static const uint8_t none[32] = {};
    hash_key(tag, none, "room tag", place, 4);
    hub_.relay(server, tag, false);
    return true;
}

// The card tells the others how to reach this PC. Sealed: the server cannot read it.
void Room::make_card() {
    const std::vector<uint8_t> c = sealed_card();
    hub_.card(c.data(), (int) c.size());
}
std::vector<uint8_t> Room::sealed_card() const {
    uint8_t plain[400], sealed[460];
    Writer w(plain, sizeof plain);
    write_text(w, name, 32);
    write_addresses(w, own());
    random_bytes(sealed, 24);
    crypto_aead_lock(sealed + 40, sealed + 24, key_, sealed, nullptr, 0, plain, (size_t) w.at);
    return std::vector<uint8_t>(sealed, sealed + 40 + w.at);
}
bool Room::read_card(int place, const std::vector<uint8_t> &c) {
    uint8_t plain[700];
    if (c.size() < 41 || c.size() > 700) return false;
    if (crypto_aead_unlock(plain, c.data() + 24, key_, c.data(), nullptr, 0, c.data() + 40, c.size() - 40)) {
        if (place == 0) error = "The code is not right. The first part fits a room, the rest does not.";
        return false;
    }
    Reader r(plain, (int) c.size() - 40);
    const std::string who = read_text(r, 32);
    const auto list = read_addresses(r);
    if (r.bad) return false;
    if (member_[place].name.empty()) member_[place].name = who;
    hub_.add_player(place);
    for (auto &a : list) hub_.add_address(place, a);
    member_[place].addresses = list;
    return true;
}

// ---------------------------------------------------------------- with a mailbox
bool Room::host_mail(char code[16]) {
    char place[5];
    uint8_t key[32];
    make_code(code);
    if (!read_code(code, place, key)) return false;
    begin(key, 0);
    with_server_ = false;
    memcpy(box_, place, 5);
    for (int p = 1; p < MAX_PLAYERS; p++) hub_.add_player(p);
    return true;
}
bool Room::join_mail(const char *code) {
    char place[5];
    uint8_t key[32];
    if (!read_code(code, place, key)) {
        error = "This is not a complete code. It has 12 letters and digits.";
        return false;
    }
    begin(key, -1);
    with_server_ = false;
    memcpy(box_, place, 5);
    return true;
}
std::string Room::mail_tag() const {
    if (!open_ || with_server_) return "";
    static const uint8_t none[32] = {};
    uint8_t h[32];
    if (box_[0]) hash_key(h, none, "mailbox code", box_, 4);       // the first four letters of the code
    else hash_key(h, key_, "mailbox invitation", "", 0);
    char t[33];
    for (int i = 0; i < 16; i++) snprintf(t + i * 2, 3, "%02x", h[i]);
    return t;
}
std::string Room::mail_card() {
    const auto now = own();
    if (mail_card_.empty() || now != mail_of_) {
        mail_of_ = now;
        std::vector<uint8_t> c = sealed_card();
        mail_card_ = to_text(c.data(), (int) c.size());
    }
    return mail_card_;
}
void Room::mail_place(int place) {
    if (place_ >= 0 || place < 1 || place >= MAX_PLAYERS) return;
    place_ = place;
    hub_.room(key_, place);
}
bool Room::mail_take(int place, const char *card) {
    if (!open_ || place < 0 || place >= MAX_PLAYERS || place == place_ || strlen(card) > 1000) return false;
    const std::vector<uint8_t> c = from_text(card);
    return !c.empty() && read_card(place, c);
}

// ---------------------------------------------------------------- without a server
void Room::host_direct() {
    random_bytes(short_, sizeof short_);
    uint8_t key[32], zero[32] = {};
    hash_key(key, zero, "invitation", short_, sizeof short_);
    begin(key, 0);
    with_server_ = false;
    for (int p = 1; p < MAX_PLAYERS; p++) hub_.add_player(p);     // whoever has an invitation may come
}
std::string Room::invitation(int place) const {
    uint8_t d[300];
    Writer w(d, sizeof d);
    w.u8((uint32_t) place);
    w.raw(short_, sizeof short_);
    write_addresses(w, own());
    w.u16(short_sum(d, w.at));
    return "VD1" + to_text(d, w.at);
}
bool Room::join_invitation(const char *text) {
    while (*text == ' ' || *text == '\n') text++;
    const std::vector<uint8_t> d = strncmp(text, "VD1", 3) ? std::vector<uint8_t>() : from_text(text + 3);
    Reader r(d.data(), (int) d.size() - 2);
    const int place = (int) r.u8();
    uint8_t code[16];
    r.raw(code, sizeof code);
    const auto list = d.size() > 20 ? read_addresses(r) : std::vector<Address>();
    if (d.size() <= 20 || r.bad || place < 1 || place >= MAX_PLAYERS || short_sum(d.data(), (int) d.size() - 2) != (d[d.size() - 2] | d[d.size() - 1] << 8)) {
        error = "This invitation is not complete. Copy the whole text.";
        return false;
    }
    uint8_t key[32], zero[32] = {};
    memcpy(short_, code, sizeof short_);
    hash_key(key, zero, "invitation", short_, sizeof short_);
    begin(key, place);
    with_server_ = false;
    for (auto &a : list) hub_.add_address(0, a);
    return true;
}
std::string Room::answer() const {
    uint8_t d[300];
    Writer w(d, sizeof d);
    w.u8((uint32_t) place_);
    write_addresses(w, own());
    w.u16(short_sum(d, w.at));
    return "VR1" + to_text(d, w.at);
}
bool Room::take_answer(const char *text) {
    while (*text == ' ' || *text == '\n') text++;
    const std::vector<uint8_t> d = strncmp(text, "VR1", 3) ? std::vector<uint8_t>() : from_text(text + 3);
    Reader r(d.data(), (int) d.size() - 2);
    const int place = (int) r.u8();
    const auto list = d.size() > 4 ? read_addresses(r) : std::vector<Address>();
    if (d.size() <= 4 || r.bad || place < 1 || place >= MAX_PLAYERS || short_sum(d.data(), (int) d.size() - 2) != (d[d.size() - 2] | d[d.size() - 1] << 8)) {
        error = "This answer is not complete. Copy the whole text.";
        return false;
    }
    for (auto &a : list) hub_.add_address(place, a);
    return true;
}

// ---------------------------------------------------------------- together
void Room::start() {
    error.clear();
    if (!open_ || place_ != 0 || started_) return;
    int n = 0;
    for (int p = 0; p < MAX_PLAYERS; p++) {
        if (p && !member_[p].here) continue;
        seat_[n++] = p;
    }
    if (n < 2) { error = "Nobody else is here yet."; return; }
    for (int s = 1; s < n; s++) {
        const int p = seat_[s];
        if (member_[p].build != build) { error = member_[p].name + " has another version of the game program. Both need the same version."; return; }
        if (member_[p].rom != rom) { error = member_[p].name + " uses another game file. Both need the same USA version."; return; }
        if (!member_[p].ready) { error = member_[p].name + " is not ready."; return; }
    }
    players_ = n;
    started_ = true;
    said_ = 0;
}

void Room::leave(Micros now) {
    if (!open_) return;
    const uint8_t bye[1] = {2};
    for (int k = 0; k < 3; k++)
        for (int p = 0; p < MAX_PLAYERS; p++)
            if (p != place_) hub_.send_room(p, bye, 1, now);
    open_ = false;
}

void Room::tick(Micros now) {
    if (!open_) return;
    if (with_server_) {
        if (!hub_.relay_error.empty()) error = hub_.relay_error;
        if (place_ < 0 && hub_.place_given >= 0) {
            place_ = hub_.place_given;
            hub_.room(key_, place_);
        }
        if (now - opened_ > 8000000 && hub_.place_given < 0 && error.empty()) error = "The meeting server does not answer.";
        // The own addresses become known one after the other
        const size_t known = hub_.seen().size();
        if (known != card_known_ || now - card_at_ > 10000000) make_card(), card_known_ = known, card_at_ = now;
        if (place_ >= 0) {
            for (auto &m : hub_.members)
                if (m.place != place_) read_card(m.place, m.card);
            hub_.members.clear();
        }
    }
    // What the others say
    uint8_t d[MAX_PACKET];
    int q;
    Micros at;
    while (const int n = hub_.receive_room(&q, d, sizeof d, &at)) {
        RoomMember &m = member_[q];
        Reader r(d, n);
        const uint32_t kind = r.u8();
        if (kind == 2) { m.here = false; continue; }
        if (kind != 1) continue;
        RoomMember t;
        t.name = read_text(r, 32);
        t.ready = r.u8() != 0;
        t.build = r.u32();
        t.rom = r.u32();
        const bool from_host = r.u8() != 0;
        std::string s;
        int players = 0;
        int seat[MAX_PLAYERS] = {};
        std::vector<Address> list[MAX_PLAYERS];
        if (from_host) {
            players = (int) r.u8();
            for (int &v : seat) v = (int) r.u8() & 3;
            s = read_text(r, 600);
            for (auto &l : list) l = read_addresses(r);
        }
        if (r.bad || from_host != (q == 0)) continue;
        t.here = true;
        t.heard = at;
        t.addresses = m.addresses;
        m = t;
        if (!from_host) continue;
        settings = s;
        for (int p = 1; p < MAX_PLAYERS; p++)
            for (auto &a : list[p]) if (p != place_) hub_.add_address(p, a);
        if (players >= 2 && players <= MAX_PLAYERS && !started_) {
            memcpy(seat_, seat, sizeof seat_);
            players_ = players;
            started_ = this->seat() >= 0;       // not when the game began without this PC
        }
    }
    for (int p = 0; p < MAX_PLAYERS; p++)
        if (member_[p].here && now - member_[p].heard > 6000000 && !started_) member_[p].here = false;
    if (place_ < 0 || now - said_ < 150000) return;
    said_ = now;
    Writer w(d, sizeof d);
    w.u8(1);
    write_text(w, name, 32);
    w.u8(ready);
    w.u32(build);
    w.u32(rom);
    w.u8(place_ == 0);
    if (place_ == 0) {
        w.u8((uint32_t) (started_ ? players_ : 0));
        for (const int v : seat_) w.u8((uint32_t) v);
        write_text(w, settings, 600);
        // Addresses of the players for each other: only those that do not hide behind the relay
        for (int p = 0; p < MAX_PLAYERS; p++) {
            std::vector<Address> l = member_[p].addresses;
            Address a;
            const std::string way = p ? hub_.way(p) : "";
            if (member_[p].here && way.compare(0, 7, "direct ") == 0 && Address::parse(way.c_str() + 7, &a) && !a.home()) l.insert(l.begin(), a);
            if (l.size() > 3) l.resize(3);
            write_addresses(w, p && member_[p].here ? l : std::vector<Address>());
        }
    }
    if (w.bad) return;
    for (int p = 0; p < MAX_PLAYERS; p++)
        if (p != place_) hub_.send_room(p, d, w.at, now);
}

}  // namespace net
