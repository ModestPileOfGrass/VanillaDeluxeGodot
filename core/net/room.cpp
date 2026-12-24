// See room.h
#include "room.h"
#include <stdio.h>
#include <algorithm>

namespace net {

namespace {
enum { ROOM_FULL = 255 };                    // instead of a number of seats: this PC finds none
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
}  // namespace

Card Room::own_card() const {
    Card c;
    c.place = place_ > 0 ? place_ : 1;
    c.open = open_router;
    c.router = hub_.router();
    c.port = hub_.port();
    memcpy(c.key, short_, sizeof c.key);
    c.tag = key_[0];
    const Micros now = now_us();
    if (!home_at_ || now - home_at_ > 5000000) home_ = Udp::own(hub_.port()), home_at_ = now;
    c.outside.clear();
    for (auto &a : hub_.seen()) if (a.v4() && !(a.ip[12] == 100 && (a.ip[13] & 0xc0) == 64)) c.outside.push_back(a);
    // One address of each router: the port that comes from the own one is found out by itself
    for (size_t k = 1; k < c.outside.size();) {
        if (!memcmp(c.outside[k].ip, c.outside[0].ip, 16)) c.outside.erase(c.outside.begin() + (long) k);
        else k++;
    }
    for (auto &a : home_) {
        if (!a.v4()) c.six.push_back(a);
        else if (std::find(c.outside.begin(), c.outside.end(), a) == c.outside.end()) c.home.push_back(a);
    }
    return c;
}
std::vector<Address> Room::own() const { return own_card().all(); }

void Room::begin(const uint8_t key[32], int place) {
    memcpy(key_, key, 32);
    place_ = place;
    open_ = true;
    started_ = false;
    error.clear();
    for (auto &m : member_) m = RoomMember();
    wish = 1;
    if (place == 0) member_[0].seats = 1;
    if (place >= 0) hub_.room(key, place);
    opened_ = now_us();
}

// ---------------------------------------------------------------- the two texts
void Room::host_direct() {
    random_bytes(short_, sizeof short_);
    uint8_t key[32], zero[32] = {};
    hash_key(key, zero, "invitation", short_, sizeof short_);
    begin(key, 0);
    for (int p = 1; p < MAX_PLAYERS; p++) hub_.add_player(p);     // whoever has an invitation may come
}
bool Room::text_ready(Micros now, bool router_busy) const {
    if (!open_) return false;
    const Micros since = now - opened_;
    if (since > 12000000) return true;                            // offline, or nobody answers: the home network is left
    if (!hub_.router_known(now) || (router_busy && since < 7000000)) return false;
    return place_ == 0 || hub_.doors_laid(0);
}
std::string Room::invitation(int place) const {
    Card c = own_card();
    c.place = place;
    return write_card(c);
}
static const char *what_is_wrong(CardError e) {
    return e == CardError::OtherVersion ? "This text comes from another version of the game. You both need the same version." :
           e == CardError::Incomplete ? "This text is not complete. Copy the whole text." : "";
}
bool Room::join_invitation(const char *text) {
    Card c;
    const CardError e = read_card(text, &c);
    if (e != CardError::None || c.answer) {
        error = e == CardError::None ? "This is an answer. It belongs into the room of the friend who made the invitation." :
                e == CardError::NotOurs ? "This is not an invitation. It is one long word that begins with VD." : what_is_wrong(e);
        return false;
    }
    uint8_t key[32], zero[32] = {};
    memcpy(short_, c.key, sizeof short_);
    hash_key(key, zero, "invitation", short_, sizeof short_);
    begin(key, c.place);
    friend_open_ = c.open;
    for (auto &a : c.all()) hub_.add_address(0, a);
    hub_.peer_router(0, c.router);
    return true;
}
std::string Room::answer() const {
    Card c = own_card();
    c.answer = true;
    return write_card(c);
}
bool Room::take_answer(const char *text) {
    Card c;
    const CardError e = read_card(text, &c);
    if (e != CardError::None || !c.answer || c.tag != key_[0]) {
        error = e == CardError::NotOurs ? "This is not an answer. It is one long word that begins with VD." : e != CardError::None ? what_is_wrong(e) :
                !c.answer ? "This is an invitation. Here belongs the answer that your friend gets after pasting it." :
                "This answer belongs to an older invitation. Send your friend the new one.";
        return false;
    }
    for (auto &a : c.all()) hub_.add_address(c.place, a);
    hub_.peer_router(c.place, c.router);
    return true;
}

// ---------------------------------------------------------------- together
// Host: who has a seat keeps it. Whoever is new comes first, then those who want one more, as long as there is room.
void Room::give_seats() {
    if (place_ != 0 || started_) return;
    member_[0].here = true;
    member_[0].wish = wish;
    int all = 0;
    for (auto &m : member_) {
        m.wish = most > 2 ? std::min(m.wish, (int) MAX_PLAYERS - 1) : 1;       // somebody else has to fit in
        m.seats = m.here ? std::min(m.seats, m.wish) : 0;
        all += m.seats;
    }
    for (int one = 1; one <= MAX_PLAYERS; one++)
        for (auto &m : member_)
            if (m.here && m.seats < one && m.wish >= one && all < most) m.seats = one, all++;
}

void Room::start() {
    error.clear();
    if (!open_ || place_ != 0 || started_) return;
    give_seats();
    int n = 0;
    for (int p = 0; p < MAX_PLAYERS; p++) {
        if (p && (!member_[p].here || !member_[p].seats)) continue;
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
        int seats[MAX_PLAYERS] = {};
        std::string s;
        int players = 0;
        int seat[MAX_PLAYERS] = {};
        std::vector<Address> list[MAX_PLAYERS];
        if (from_host) {
            players = (int) r.u8();
            for (int &v : seat) v = (int) r.u8() & 3;
            s = read_text(r, 900);
            for (auto &l : list) l = read_addresses(r);
        }
        if (r.left()) t.wish = std::min(std::max((int) r.u8(), 1), (int) MAX_PLAYERS);       // other versions do not say it
        if (from_host && r.left()) for (int &v : seats) v = (int) r.u8();
        if (r.bad || from_host != (q == 0)) continue;
        t.here = true;
        t.heard = at;
        t.addresses = m.addresses;
        t.seats = m.seats;
        m = t;
        if (!from_host) continue;
        // The host is told when he starts; the friend would wait for ever without a word
        if (m.build != build) error = m.name + " has another version of the game program. Both need the same version.";
        else if (m.rom != rom) error = m.name + " uses another game file. Both need the same USA version.";
        settings = s;
        if (seats[place_] == ROOM_FULL && !started_) {
            leave(now);
            place_ = -1;
            error = "This room is full already.";
            return;
        }
        if (!started_) for (int p = 0; p < MAX_PLAYERS; p++) member_[p].seats = seats[p] <= MAX_PLAYERS ? seats[p] : 0;
        for (int p = 1; p < MAX_PLAYERS; p++)
            for (auto &a : list[p]) if (p != place_) hub_.add_address(p, a);
        if (players >= 2 && players <= MAX_PLAYERS && !started_) {
            memcpy(seat_, seat, sizeof seat_);
            players_ = players;
            started_ = this->seat() >= 0;       // not when the game began without this PC
        }
    }
    for (int p = 0; p < MAX_PLAYERS; p++)
        if (p != place_ && member_[p].here && now - member_[p].heard > 6000000 && !started_) member_[p].here = false;
    give_seats();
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
        write_text(w, settings, 900);
        // Addresses of the players for each other: where their packets come from, comes first
        for (int p = 0; p < MAX_PLAYERS; p++) {
            std::vector<Address> l = member_[p].addresses;
            Address a;
            const std::string way = p ? hub_.way(p) : "";
            if (member_[p].here && way.compare(0, 7, "direct ") == 0 && Address::parse(way.c_str() + 7, &a) && !a.home()) l.insert(l.begin(), a);
            if (l.size() > 3) l.resize(3);
            write_addresses(w, p && member_[p].here ? l : std::vector<Address>());
        }
    }
    w.u8((uint32_t) wish);
    if (place_ == 0)
        for (auto &m : member_) w.u8(m.here && !m.seats ? ROOM_FULL : (uint32_t) m.seats);
    if (w.bad) return;
    for (int p = 0; p < MAX_PLAYERS; p++)
        if (p != place_) hub_.send_room(p, d, w.at, now);
}

}  // namespace net
