// Online play: shared small types. See docs/ONLINE.md for the whole picture.
#pragma once
#include <stdint.h>
#include <string.h>

namespace net {

enum {
    MAX_PLAYERS = 4,        // also the most PCs, and the most players on one PC
    MAX_BACK = 20,          // most steps the game may run without knowing everybody's inputs
    RING = 1024,            // steps of inputs and checksums kept for fast access
    MAX_PACKET = 1200,      // plain bytes of one packet: fits every normal internet path
};

typedef int32_t Step;       // steps of the game since the start of the session, first one is 0
typedef int64_t Micros;     // a clock of this PC that only goes up

// What one player holds during one step.
struct Hand {
    uint16_t pad = 0;       // DS buttons, PADB_* (12 bits), and how strong the player blows (3 bits)
    uint8_t touch = 0;      // 1 = the pen is down at x, y
    uint8_t x = 0, y = 0;
    bool operator==(const Hand &o) const { return pad == o.pad && touch == o.touch && x == o.x && y == o.y; }
    bool operator!=(const Hand &o) const { return !(*this == o); }
};
// What one PC gives for one step. Usually it has one player. In the minigames up to three more can sit there: more[0] is
// its second player. The session knows only PCs, net_ahead.cpp gives every player of the game his own buttons.
struct Input : Hand {
    Hand more[MAX_PLAYERS - 1];
    Hand &of(int seat) { return seat ? more[seat - 1] : *this; }
    const Hand &of(int seat) const { return seat ? more[seat - 1] : *this; }
    bool operator==(const Input &o) const { return Hand::operator==(o) && more[0] == o.more[0] && more[1] == o.more[1] && more[2] == o.more[2]; }
    bool operator!=(const Input &o) const { return !(*this == o); }
};

// The game as the netcode sees it. Everything is called from one thread, the one that calls Session::work().
struct Game {
    virtual ~Game() {}
    virtual void save(Step next) = 0;             // remember the game as it is before step `next`
    virtual bool load(Step next) = 0;             // go back to that moment. false = it is gone
    virtual void forget_before(Step next) = 0;    // nobody will go back behind this
    // Runs one step. again = this step was shown before with other inputs: no sound, no picture needed.
    virtual void run(Step step, const Input in[MAX_PLAYERS], bool again) = 0;
    virtual uint32_t checksum() = 0;              // of the state after the last step, equal on all PCs
    virtual int describe(char *out, int size) { if (size) out[0] = 0; return 0; }  // the same values as text, one per line
    virtual bool rebuild() { return false; }      // start again as at step 0 (the session then runs all inputs again)
};

// ---------------------------------------------------------------- bytes
// Little endian. Both check their limits: a reader that ran out of data gives zeros and says so with `bad`.
struct Writer {
    uint8_t *p;
    int size, at = 0;
    bool bad = false;
    Writer(uint8_t *out, int room) : p(out), size(room) {}
    void raw(const void *d, int n) {
        if (n < 0 || at + n > size) { bad = true; return; }
        memcpy(p + at, d, (size_t) n);
        at += n;
    }
    void u8(uint32_t v) { uint8_t b = (uint8_t) v; raw(&b, 1); }
    void u16(uint32_t v) { u8(v); u8(v >> 8); }
    void u32(uint32_t v) { u16(v); u16(v >> 16); }
    void u64(uint64_t v) { u32((uint32_t) v); u32((uint32_t) (v >> 32)); }
    void var(uint32_t v) { while (v >= 0x80) { u8(v | 0x80); v >>= 7; } u8(v); }       // small numbers are short
    void step(Step s) { var((uint32_t) (s + 1)); }                                      // -1 = none
};
struct Reader {
    const uint8_t *p;
    int size, at = 0;
    bool bad = false;
    Reader(const uint8_t *in, int n) : p(in), size(n) {}
    void raw(void *d, int n) {
        if (n < 0 || at + n > size) { bad = true; if (n > 0) memset(d, 0, (size_t) n); return; }
        memcpy(d, p + at, (size_t) n);
        at += n;
    }
    uint32_t u8() { uint8_t b; raw(&b, 1); return b; }
    uint32_t u16() { uint32_t a = u8(); return a | u8() << 8; }
    uint32_t u32() { uint32_t a = u16(); return a | u16() << 16; }
    uint64_t u64() { uint64_t a = u32(); return a | (uint64_t) u32() << 32; }
    uint32_t var() {
        uint32_t v = 0;
        for (int shift = 0; shift < 35; shift += 7) {
            const uint32_t b = u8();
            v |= (b & 0x7f) << (shift < 32 ? shift : 31);
            if (!(b & 0x80)) return v;
        }
        bad = true;
        return 0;
    }
    Step step() {
        const uint32_t v = var();
        if (v > 0x7ffffff0u) { bad = true; return -1; }
        return (Step) v - 1;
    }
    int left() const { return size - at; }
};

// Small fast random numbers for tests and for the bad network, never for keys.
struct Random {
    uint64_t s;
    explicit Random(uint64_t seed) : s(seed * 0x9e3779b97f4a7c15ull + 0x632be59bd9b4e019ull) {}
    uint32_t next() {
        s ^= s >> 12;
        s ^= s << 25;
        s ^= s >> 27;
        return (uint32_t) ((s * 0x2545f4914f6cdd1dull) >> 32);
    }
    uint32_t below(uint32_t n) { return n ? next() % n : 0; }
    double unit() { return next() / 4294967296.0; }
};

}  // namespace net
