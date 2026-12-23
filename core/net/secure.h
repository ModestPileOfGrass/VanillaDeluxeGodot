// Protection of the packets between two players: nobody else can read, change or invent them.
//
// Everybody in a room has the same room key (32 bytes, from the code or from the provider, see docs/ONLINE.md). With it
// both prove who they are and agree on fresh keys for this connection (X25519, BLAKE2b, XChaCha20-Poly1305 from
// Monocypher). A recorded connection cannot be read later, even with the room key.
#pragma once
#include "net_types.h"

namespace net {

enum { KEY_SIZE = 32, HELLO_SIZE = 64, PACKET_EXTRA = 23, NET_VERSION = 1 };
enum : uint8_t { FIRST_HELLO = 0xd0, FIRST_DATA = 0xd1, FIRST_RELAY = 0xd2 };   // first byte of a packet on the wire

void random_bytes(void *out, int size);                      // from the system, for keys
void hash_key(uint8_t out[32], const uint8_t key[32], const char *what, const void *data, int size);
// A code that people read to each other: 12 characters, "ABCD-EFGH-JKMN". The first four find the room (`place`), the
// other eight never leave the PCs. Slow on purpose, so that nobody can try all codes.
void make_code(char out[16]);
bool read_code(const char *text, char place[5], uint8_t room_key[32]);

class Secure {
public:
    void begin(const uint8_t room_key[32], int own_place, int peer_place);
    // The packet that introduces this PC. Send it to every address of the other one until ready() and once more after
    // each hello that comes in with answer = true.
    void hello(uint8_t out[HELLO_SIZE]) const;
    // false = not from somebody with the room key (or an old copy of an own packet)
    bool take_hello(const uint8_t *in, int size, bool *answer);
    bool ready() const { return now_.on && now_.heard; }     // the other side has the keys, too
    bool can_send() const { return now_.on || next_.on; }
    uint16_t id() const { return id_; }                      // packets for this connection carry it

    int lock(uint8_t *out, int room, const uint8_t *plain, int size);  // size on the wire, 0 = not possible
    int open(uint8_t *out, int room, const uint8_t *in, int size);     // plain size, -1 = refused
    static uint16_t id_of(const uint8_t *in, int size) { return size >= PACKET_EXTRA ? (uint16_t) (in[1] | in[2] << 8) : 0; }
    int refused = 0;

private:
    struct Keys {
        bool on = false, heard = false;
        uint8_t peer[32], send[32], recv[32];
        uint16_t to = 0;
        uint64_t sent = 0, newest = 0, seen[16] = {};        // numbers that arrived: the 960 newest
    };
    bool fresh(const Keys &k, uint64_t n) const;
    static void mark(Keys &k, uint64_t n);
    int try_open(Keys &k, uint8_t *out, const uint8_t *in, int size);
    uint8_t room_[32], secret_[32], public_[32];
    uint16_t id_ = 0;
    int own_ = 0, peer_ = 0;
    Keys now_, next_;                                         // next_: a new hello, not yet proven
};

}  // namespace net
