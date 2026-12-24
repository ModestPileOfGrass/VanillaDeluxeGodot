// See card.h
#include "card.h"
#include <algorithm>

namespace net {

namespace {
const char LETTERS[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
enum { VERSION = 2, LONGEST = 100 };         // VERSION is the first byte, never 0: it also keeps the length

// All bytes together are one large number, written with 62 digits
std::string to_text(std::vector<uint8_t> d) {
    std::string s;
    while (!d.empty()) {
        uint32_t rest = 0;
        for (uint8_t &b : d) rest = rest << 8 | b, b = (uint8_t) (rest / 62), rest %= 62;
        s += LETTERS[rest];
        while (!d.empty() && !d[0]) d.erase(d.begin());
    }
    std::reverse(s.begin(), s.end());
    return s;
}
std::vector<uint8_t> from_text(const std::string &s) {
    std::vector<uint8_t> d;                  // lowest byte first
    for (const char c : s) {
        const char *p = strchr(LETTERS, c);
        if (!c || !p) return {};
        uint32_t carry = (uint32_t) (p - LETTERS);
        for (uint8_t &b : d) carry += b * 62u, b = (uint8_t) carry, carry >>= 8;
        if (carry) d.push_back((uint8_t) carry);
    }
    std::reverse(d.begin(), d.end());
    return d;
}
uint16_t sum(const uint8_t *d, int n) {      // finds typing and copying mistakes
    uint32_t h = 2166136261u;
    for (int i = 0; i < n; i++) h = (h ^ d[i]) * 16777619u;
    return (uint16_t) (h ^ h >> 16);
}
}  // namespace

std::vector<Address> Card::all() const {
    std::vector<Address> out;
    auto add = [&](Address a, uint16_t p) {
        a.port = p;
        if (a.ok() && std::find(out.begin(), out.end(), a) == out.end()) out.push_back(a);
    };
    for (auto &a : outside) add(a, a.port), add(a, port);        // the second one: a port that somebody forwarded by hand
    for (auto &a : home) add(a, port);
    for (auto &a : six) add(a, port);
    return out;
}

std::string write_card(const Card &c) {
    uint8_t d[LONGEST];
    Writer w(d, sizeof d);
    const int outs = (int) std::min(c.outside.size(), (size_t) 2), homes = (int) std::min(c.home.size(), (size_t) 2), six = !c.six.empty();
    uint32_t same = 0;
    for (int i = 0; i < outs; i++) same |= (uint32_t) (c.outside[(size_t) i].port == c.port) << i;
    w.u8(VERSION);
    w.u8((uint32_t) (c.answer | c.place << 1 | (int) c.router.kind << 3 | c.open << 5 | (c.port == GAME_PORT) << 6));
    w.u8((uint32_t) outs | same << 2 | (uint32_t) homes << 4 | (uint32_t) six << 6);
    if (c.answer) w.u8(c.tag);
    else w.raw(c.key, CARD_KEY);
    if (c.port != GAME_PORT) w.u16(c.port);
    if (c.router.kind == RouterKind::Steps) w.u8((uint8_t) c.router.step), w.u16(c.router.base);
    for (int i = 0; i < outs; i++) {
        w.raw(c.outside[(size_t) i].ip + 12, 4);
        if (!(same >> i & 1)) w.u16(c.outside[(size_t) i].port);
    }
    for (int i = 0; i < homes; i++) {        // most are 192.168.x.y: two bytes are enough. 0 = not one of those
        const uint8_t *a = c.home[(size_t) i].ip + 12;
        if (a[0] == 192 && a[1] == 168) w.u8(192), w.raw(a + 2, 2);
        else if (a[0] == 10) w.u8(10), w.raw(a + 1, 3);
        else w.u8(0), w.raw(a, 4);
    }
    if (six) w.raw(c.six[0].ip, 16);
    w.u16(sum(d, w.at));
    return "VD" + to_text(std::vector<uint8_t>(d, d + w.at));
}

static CardError read_word(const std::string &word, Card *out) {
    // Up to version 0.9.1 the texts began with VD1 and were much longer
    const CardError broken = word.size() > 75 && word[2] == '1' ? CardError::OtherVersion : CardError::Incomplete;
    const std::vector<uint8_t> d = from_text(word.substr(2));
    if (d.size() < 6 || d.size() > LONGEST) return broken;
    const int size = (int) d.size() - 2;
    if (sum(d.data(), size) != (d[(size_t) size] | d[(size_t) size + 1] << 8)) return broken;
    if (d[0] != VERSION) return CardError::OtherVersion;
    Reader r(d.data() + 1, size - 1);
    Card c;
    const uint32_t a = r.u8(), b = r.u8();
    c.answer = a & 1;
    c.place = (int) (a >> 1 & 3);
    c.router.kind = (RouterKind) (a >> 3 & 3);
    c.open = a >> 5 & 1;
    if (c.answer) c.tag = (uint8_t) r.u8();
    else r.raw(c.key, CARD_KEY);
    if (!(a >> 6 & 1)) c.port = (uint16_t) r.u16();
    if (c.router.kind == RouterKind::Steps) c.router.step = (int8_t) r.u8(), c.router.base = (uint16_t) r.u16();
    auto v4 = [](Address &x) { x.ip[10] = x.ip[11] = 0xff; return x.ip + 12; };
    for (uint32_t i = 0; i < (b & 3) && i < 2; i++) {
        Address x;
        r.raw(v4(x), 4);
        x.port = b >> (2 + i) & 1 ? c.port : (uint16_t) r.u16();
        c.outside.push_back(x);
    }
    for (uint32_t i = 0; i < (b >> 4 & 3) && i < 2; i++) {
        Address x;
        uint8_t *p = v4(x);
        x.port = c.port;
        p[0] = (uint8_t) r.u8();
        if (p[0] == 192) p[1] = 168, r.raw(p + 2, 2);
        else if (p[0] == 10) r.raw(p + 1, 3);
        else r.raw(p, 4);
        c.home.push_back(x);
    }
    if (b >> 6 & 1) {
        Address x;
        r.raw(x.ip, 16);
        x.port = c.port;
        c.six.push_back(x);
    }
    if (r.bad || r.left() || c.place < 1 || !c.port || (c.router.kind == RouterKind::Steps && !c.router.step)) return CardError::Incomplete;
    *out = c;
    return CardError::None;
}

CardError read_card(const std::string &text, Card *out) {
    CardError worst = CardError::NotOurs;
    for (size_t i = 0; i < text.size();) {
        size_t e = i;
        while (e < text.size() && isalnum((unsigned char) text[e])) e++;
        if (e - i >= 5 && !text.compare(i, 2, "VD")) {
            const CardError now = read_word(text.substr(i, e - i), out);
            if (now == CardError::None) return now;
            worst = now;
        } else if (e - i > 60 && !text.compare(i, 3, "VR1")) worst = CardError::OtherVersion;
        i = e + 1;
    }
    return worst;
}

}  // namespace net
