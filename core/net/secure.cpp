// See secure.h
#include "secure.h"
#include <stdlib.h>
#include <string.h>
extern "C" {
#include "third_party/monocypher/monocypher.h"
}
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#else
#include <stdio.h>
#endif

namespace net {

void random_bytes(void *out, int size) {
#ifdef _WIN32
    if (BCryptGenRandom(nullptr, (PUCHAR) out, (ULONG) size, BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) abort();
#else
    FILE *f = fopen("/dev/urandom", "rb");
    if (!f || fread(out, 1, (size_t) size, f) != (size_t) size) abort();
    fclose(f);
#endif
}

void hash_key(uint8_t out[32], const uint8_t key[32], const char *what, const void *data, int size) {
    crypto_blake2b_ctx c;
    crypto_blake2b_keyed_init(&c, 32, key, 32);
    crypto_blake2b_update(&c, (const uint8_t *) what, strlen(what) + 1);
    crypto_blake2b_update(&c, (const uint8_t *) data, (size_t) size);
    crypto_blake2b_final(&c, out);
}

// ---------------------------------------------------------------- codes
static const char LETTERS[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";  // without I, L, O, U
void make_code(char out[16]) {
    uint8_t r[12];
    random_bytes(r, sizeof r);
    int at = 0;
    for (int i = 0; i < 12; i++) {
        if (i == 4 || i == 8) out[at++] = '-';
        out[at++] = LETTERS[r[i] & 31];
    }
    out[at] = 0;
}

bool read_code(const char *text, char place[5], uint8_t room_key[32]) {
    char c[12];
    int n = 0;
    for (; *text; text++) {
        char k = *text;
        if (k == '-' || k == ' ' || k == '\t' || k == '\r' || k == '\n') continue;
        if (k >= 'a' && k <= 'z') k = (char) (k - 32);
        if (k == 'O') k = '0';                             // easily mixed up
        if (k == 'I' || k == 'L') k = '1';
        if (!strchr(LETTERS, k) || n >= 12) return false;
        c[n++] = k;
    }
    if (n != 12) return false;
    memcpy(place, c, 4);
    place[4] = 0;
    crypto_argon2_config config = {CRYPTO_ARGON2_ID, 16384, 3, 1};  // 16 MB, three rounds
    uint8_t salt[16] = "vd online room ";
    memcpy(salt + 12, place, 4);
    crypto_argon2_inputs in = {(const uint8_t *) c + 4, salt, 8, sizeof salt};
    void *work = malloc((size_t) config.nb_blocks * 1024);
    if (!work) return false;
    crypto_argon2(room_key, 32, work, config, in, crypto_argon2_no_extras);
    free(work);
    return true;
}

// ---------------------------------------------------------------- hello
// 0 first byte, 1 version, 2 own place, 3 place of the other, 4 public key, 36 connection number, 38 zero,
// 40 first 8 bytes of the other's public key when it is known, 48 proof (keyed hash of everything before it)
void Secure::begin(const uint8_t room_key[32], int own_place, int peer_place) {
    *this = Secure();
    memcpy(room_, room_key, 32);
    random_bytes(secret_, 32);
    crypto_x25519_public_key(public_, secret_);
    do random_bytes(&id_, 2); while (!id_);
    own_ = own_place;
    peer_ = peer_place;
}

void Secure::hello(uint8_t out[HELLO_SIZE]) const {
    memset(out, 0, HELLO_SIZE);
    out[0] = FIRST_HELLO;
    out[1] = NET_VERSION;
    out[2] = (uint8_t) own_;
    out[3] = (uint8_t) peer_;
    memcpy(out + 4, public_, 32);
    memcpy(out + 36, &id_, 2);
    const Keys &k = next_.on ? next_ : now_;
    if (k.on) memcpy(out + 40, k.peer, 8);
    uint8_t h[32];
    hash_key(h, room_, "hello", out, 48);
    memcpy(out + 48, h, 16);
}

bool Secure::take_hello(const uint8_t *in, int size, bool *answer) {
    *answer = false;
    if (size != HELLO_SIZE || in[0] != FIRST_HELLO || in[1] != NET_VERSION || in[2] != peer_ || in[3] != own_) return false;
    uint8_t h[32];
    hash_key(h, room_, "hello", in, 48);
    if (crypto_verify16(h, in + 48)) { refused++; return false; }
    const uint8_t *peer = in + 4;
    if (!memcmp(peer, public_, 32)) return false;
    const bool knows_us = !memcmp(in + 40, public_, 8);
    *answer = !knows_us;
    if ((now_.on && !memcmp(now_.peer, peer, 32)) || (next_.on && !memcmp(next_.peer, peer, 32))) return true;
    Keys k;
    uint8_t shared[32];
    crypto_x25519(shared, secret_, peer);
    static const uint8_t zero[32] = {};
    if (!crypto_verify32(shared, zero)) return false;
    // Both sides mix the same things in the same order, then every direction has its own key.
    const bool low = memcmp(public_, peer, 32) < 0;
    uint8_t all[96], master[32];
    memcpy(all, shared, 32);
    memcpy(all + 32, low ? public_ : peer, 32);
    memcpy(all + 64, low ? peer : public_, 32);
    hash_key(master, room_, "keys", all, sizeof all);
    hash_key(k.send, master, "direction", public_, 32);
    hash_key(k.recv, master, "direction", peer, 32);
    crypto_wipe(shared, sizeof shared);
    crypto_wipe(all, sizeof all);
    crypto_wipe(master, sizeof master);
    memcpy(k.peer, peer, 32);
    memcpy(&k.to, in + 36, 2);
    k.on = true;
    if (!now_.on) now_ = k;
    else next_ = k;    // the other program was started again, or this is an old packet: it has to prove itself first
    return true;
}

// ---------------------------------------------------------------- packets
// 0 first byte, 1 connection number, 3 lower half of the packet number, 7 protected bytes, then 16 bytes of proof
int Secure::lock(uint8_t *out, int room, const uint8_t *plain, int size) {
    Keys &k = now_.on && (now_.heard || !next_.on) ? now_ : next_;
    if (!k.on || size < 0 || room < size + PACKET_EXTRA) return 0;
    const uint64_t n = ++k.sent;
    out[0] = FIRST_DATA;
    memcpy(out + 1, &k.to, 2);
    memcpy(out + 3, &n, 4);
    uint8_t nonce[24] = {};
    memcpy(nonce, &n, 8);
    crypto_aead_lock(out + 7, out + 7 + size, k.send, nonce, out, 7, plain, (size_t) size);
    return size + PACKET_EXTRA;
}

bool Secure::fresh(const Keys &k, uint64_t n) const {
    if (n > k.newest) return true;
    if (n == 0 || k.newest - n >= 960) return false;   // 16 words, the newest one is not full yet
    return !(k.seen[n / 64 % 16] >> (n % 64) & 1);
}
void Secure::mark(Keys &k, uint64_t n) {
    if (n > k.newest) {
        if (n / 64 - k.newest / 64 >= 16) memset(k.seen, 0, sizeof k.seen);
        else for (uint64_t i = k.newest / 64 + 1; i <= n / 64; i++) k.seen[i % 16] = 0;
        k.newest = n;
    }
    k.seen[n / 64 % 16] |= 1ull << (n % 64);
}

int Secure::try_open(Keys &k, uint8_t *out, const uint8_t *in, int size) {
    uint32_t low;
    memcpy(&low, in + 3, 4);
    // The upper half is the one that is nearest to the newest number.
    uint64_t n = (k.newest & ~0xffffffffull) | low;
    if (n + 0x80000000ull < k.newest) n += 0x100000000ull;
    else if (n > k.newest + 0x80000000ull && n >= 0x100000000ull) n -= 0x100000000ull;
    if (!fresh(k, n)) return -1;
    uint8_t nonce[24] = {};
    memcpy(nonce, &n, 8);
    const int plain = size - PACKET_EXTRA;
    if (crypto_aead_unlock(out, in + 7 + plain, k.recv, nonce, in, 7, in + 7, (size_t) plain)) return -1;
    mark(k, n);
    return plain;
}

int Secure::open(uint8_t *out, int room, const uint8_t *in, int size) {
    if (size < PACKET_EXTRA || size - PACKET_EXTRA > room || in[0] != FIRST_DATA) return -1;
    if (now_.on) {
        const int n = try_open(now_, out, in, size);
        if (n >= 0) { now_.heard = true; return n; }
    }
    if (next_.on) {
        const int n = try_open(next_, out, in, size);
        if (n >= 0) {
            now_ = next_;
            next_.on = false;
            now_.heard = true;
            return n;
        }
    }
    refused++;
    return -1;
}

}  // namespace net
