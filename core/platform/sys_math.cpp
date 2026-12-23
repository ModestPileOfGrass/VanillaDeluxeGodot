// Matrix functions that were assembly. Fixed point, 0x1000 = 1.0. Rows are stored one after the other.
#include "platform.h"
#include "types.h"

extern "C" {

static void put(s32 *m, u32 count, const s32 *values) {
    for (u32 i = 0; i < count; i++) m[i] = values[i];
}
#define PUT(m, n, ...)                 \
    do {                               \
        const s32 values[] = {__VA_ARGS__}; \
        put(m, n, values);             \
    } while (0)

void MTX_Identity22_(s32 *m) { PUT(m, 4, 0x1000, 0, 0, 0x1000); }
void MTX_Identity33_(s32 *m) { PUT(m, 9, 0x1000, 0, 0, 0, 0x1000, 0, 0, 0, 0x1000); }
void MTX_Identity43_(s32 *m) { PUT(m, 12, 0x1000, 0, 0, 0, 0x1000, 0, 0, 0, 0x1000, 0, 0, 0); }
void MTX_Identity44_(s32 *m) { PUT(m, 16, 0x1000, 0, 0, 0, 0, 0x1000, 0, 0, 0, 0, 0x1000, 0, 0, 0, 0, 0x1000); }

void MTX_RotX33_(s32 *m, s32 s, s32 c) { PUT(m, 9, 0x1000, 0, 0, 0, c, s, 0, -s, c); }
void MTX_RotY33_(s32 *m, s32 s, s32 c) { PUT(m, 9, c, 0, -s, 0, 0x1000, 0, s, 0, c); }
void MTX_RotZ33_(s32 *m, s32 s, s32 c) { PUT(m, 9, c, s, 0, -s, c, 0, 0, 0, 0x1000); }
void MTX_RotX43_(s32 *m, s32 s, s32 c) { PUT(m, 12, 0x1000, 0, 0, 0, c, s, 0, -s, c, 0, 0, 0); }
void MTX_RotY43_(s32 *m, s32 s, s32 c) { PUT(m, 12, c, 0, -s, 0, 0x1000, 0, s, 0, c, 0, 0, 0); }
void MTX_RotZ43_(s32 *m, s32 s, s32 c) { PUT(m, 12, c, s, 0, -s, c, 0, 0, 0, 0x1000, 0, 0, 0); }
void MTX_Scale43_(s32 *m, s32 x, s32 y, s32 z) { PUT(m, 12, x, 0, 0, 0, y, 0, 0, 0, z, 0, 0, 0); }

void MTX_Copy33To43_(const s32 *a, s32 *b) {
    for (u32 i = 0; i < 9; i++) b[i] = a[i];
    b[9] = b[10] = b[11] = 0;
}
void MTX_Copy43To44_(const s32 *a, s32 *b) {
    for (u32 row = 0; row < 4; row++, a += 3, b += 4) {
        s32 x = a[0], y = a[1], z = a[2];
        b[0] = x, b[1] = y, b[2] = z, b[3] = row == 3 ? 0x1000 : 0;
    }
}
void MTX_Copy44To43_(const s32 *a, s32 *b) {
    for (u32 row = 0; row < 4; row++, a += 4, b += 3) {
        s32 x = a[0], y = a[1], z = a[2];
        b[0] = x, b[1] = y, b[2] = z;
    }
}

// Integer division helpers the game calls by name: x / 0 = x, remainder 0.
s32 _s32_div_f(s32 a, s32 b) { return b == 0 ? a : b == -1 ? (s32) (0u - (u32) a) : a / b; }
u32 _u32_div_f(u32 a, u32 b) { return b == 0 ? a : a / b; }

}  // extern "C"
