// See host_save.h. The block format is that of ReadBackupBlockWithFallback and WriteBackupBlockToBothHalves
// (core/game/libs/autoload_2/src/file_archive_access.cpp, core/game/src/autoload_2/process_create_delete.cpp):
//   offset n * 0x80 in both halves of the chip: u16 sum, "Mario2d\0", data
//   n = 0 records, 2, 7, 12 the three files, 17 settings
#include "host_save.h"
#include <string.h>

enum { HALF = SAVE_BYTES / 2, HEAD = 10, FILE_SIZE = 584 };
static const char kName[8] = "Mario2d";

static uint32_t u32_at(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t) p[3] << 24; }

static uint16_t sum_of(const uint8_t *data, uint32_t size) {
    uint16_t s = 0;
    for (int i = 0; i < 8; i++) s = (uint16_t) (s + kName[i]);
    for (uint32_t i = 0; i < size; i++) s = (uint16_t) ((s << 1 | s >> 15) ^ data[i]);
    return s;
}

static bool has_name(const uint8_t *block) { return memcmp(block + 2, kName, 8) == 0; }

// The first copy when it is good, else the second one. NULL: *state says why.
static const uint8_t *find_block(const uint8_t *save, uint32_t unit, uint32_t size, int *state) {
    const uint8_t *first = save + unit * 0x80;
    for (const uint8_t *p = first; p <= first + HALF; p += HALF)
        if (has_name(p) && (p[0] | p[1] << 8) == sum_of(p + HEAD, size)) return p + HEAD;
    *state = has_name(first) || has_name(first + HALF) ? SAVE_DAMAGED : SAVE_EMPTY;
    return nullptr;
}

extern "C" int save_summary(const uint8_t *save, uint32_t size, int file, SaveSummary *out) {
    memset(out, 0, sizeof *out);
    if (!save || size < SAVE_BYTES || file < 0 || file > 2) return out->state;
    const uint8_t *d = find_block(save, file * 5 + 2, FILE_SIZE, &out->state);
    if (!d || (u32_at(d + 4) & 1) == 0) return out->state;  // never saved to
    const uint32_t flags = u32_at(d + 8), third = 0x10 | 2 | 0x100 | 0x80000 | 0x100000 | 0x200000 | 0x400000;
    out->state = SAVE_USED;
    out->lives = (int) u32_at(d + 0xc);
    out->coins = (int) u32_at(d + 0x10);
    out->score = (int) u32_at(d + 0x14);
    out->star_coins = (int) (u32_at(d + 0x18) - u32_at(d + 0x1c));
    if (out->star_coins < 0) out->star_coins = 0;
    out->world = (int) u32_at(d + 0x20);
    out->power = (int) u32_at(d + 0x30);
    for (int i = 0; i < 8 * 25; i++)
        for (int bit = 0; bit < 3; bit++) out->star_coins_all += d[0x70 + i] >> bit & 1;
    out->finished = (flags & 0x20) != 0;
    out->all_levels = (flags & 1) != 0;
    out->complete = (flags & third) == third;
    return out->state;
}

static bool is_ours(const uint8_t *p) {
    static const uint32_t UNITS[] = {0, 2, 7, 12, 17};
    for (uint32_t unit : UNITS)
        if (has_name(p + unit * 0x80) || has_name(p + HALF + unit * 0x80)) return true;
    return false;
}

// NO$GBA's packed form: 0 = end, 1..127 = that many bytes follow, 128 = fill byte and 16-bit count, 129..255 = fill byte
// for (n - 128) places.
static bool unpack_nocash(const uint8_t *in, uint32_t size, uint8_t *out) {
    uint32_t at = 0, n = 0;
    while (n < SAVE_BYTES) {
        if (at >= size || in[at] == 0) return false;
        uint32_t code = in[at++], count = code < 0x80 ? code : code - 0x80;
        if (code < 0x80) {
            if (count > size - at) return false;
            for (uint32_t i = 0; i < count && n < SAVE_BYTES; i++) out[n++] = in[at + i];
            at += count;
            continue;
        }
        if (code == 0x80) {
            if (size - at < 3) return false;
            count = in[at + 1] | in[at + 2] << 8;
        } else if (at >= size) {
            return false;
        }
        for (uint32_t i = 0; i < count && n < SAVE_BYTES; i++) out[n++] = in[at];
        at += code == 0x80 ? 3 : 1;
    }
    return true;
}

extern "C" int save_import(const uint8_t *data, uint32_t size, uint8_t out[SAVE_BYTES]) {
    if (!data) return 1;
    uint8_t unpacked[SAVE_BYTES];
    if (size > 0x4c && memcmp(data, "NocashGbaBackupMediaSavDataFile", 31) == 0) {
        if (u32_at(data + 0x44) != 0) {
            if (!unpack_nocash(data + 0x50, size - 0x50, unpacked)) return 1;
            data = unpacked, size = SAVE_BYTES;
        } else {
            data += 0x4c, size -= 0x4c;
        }
    } else if (size >= 500 + SAVE_BYTES && memcmp(data, "ARDS", 4) == 0) {
        data += 500, size -= 500;
    }
    if (size < SAVE_BYTES || !is_ours(data)) return 1;  // everything behind the 8 KB is padding or an emulator's footer
    memcpy(out, data, SAVE_BYTES);
    return 0;
}

// ---------------------------------------------------------------- one file as text
static const char kDigits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

extern "C" int save_put_file(uint8_t save[SAVE_BYTES], int file, const char *text) {
    if (!save || !text || file < 0 || file > 2) return 1;
    uint8_t d[FILE_SIZE];
    int n = 0, zero = 0;
    uint32_t bits = 0, have = 0;
    for (; *text; text++) {
        const char *at = strchr(kDigits, *text);
        if (!at) return 1;
        bits = bits << 6 | (uint32_t) (at - kDigits), have += 6;
        if (have < 8) continue;
        have -= 8;
        const uint8_t b = (uint8_t) (bits >> have);
        if (zero) {
            if (b == 0 || b > FILE_SIZE - n) return 1;
            memset(d + n, 0, b);
            n += b, zero = 0;
        } else if (b == 0) {
            zero = 1;
        } else {
            if (n >= FILE_SIZE) return 1;
            d[n++] = b;
        }
    }
    if (n != FILE_SIZE || zero || (u32_at(d + 4) & 1) == 0) return 1;
    const uint16_t sum = sum_of(d, FILE_SIZE);
    for (uint32_t half = 0; half <= HALF; half += HALF) {
        uint8_t *p = save + half + (file * 5 + 2) * 0x80;
        p[0] = (uint8_t) sum, p[1] = (uint8_t) (sum >> 8);
        memcpy(p + 2, kName, 8);
        memcpy(p + HEAD, d, FILE_SIZE);
    }
    return 0;
}
