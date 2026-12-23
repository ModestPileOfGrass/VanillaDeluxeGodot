// Stand-in for the real core: a moving test picture, a tone and a small save. It has the functions of hw/hw.h that the
// extension uses, so the extension and the engine side can be tested without the game or a ROM.
//   top screen     colour bars that scroll, a square moved with the D-pad, one light per button
//   bottom screen  grey ramp, a cross where the stylus is
//   sound          a tone while A is held
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../platform/platform.h"

// A ROM whose byte 0x100 is 1 crashes after 30 steps, 2 reports an error, 3 hangs. For the tests of the link.
static const uint8_t *image;

extern "C" {
void (*hw_panic_hook)(const char *text);
int hw_save_writes, hw_no_draw, hw_line;
void host_install_crash_reports(void) {}
void hw_shutdown(void) {}
static int left;
int core_left(void) { return left; }
int core_start(int file, int character, int mode) {
    left = 0;
    return file < 0 || file > 2 || character < 0 || character > 1 || mode < 0 || mode > 1;
}
uint32_t hw_frame;
uint32_t hw_screen[2][192][256];
int hw_top_is_main = 1;
int snd_muted;
void sound_levels(int, int) {}
}

namespace {
int box_x, box_y, ready;
uint32_t pads, phase;
uint8_t save[0x2000];
char state[256];

void rect(int s, int x, int y, int w, int h, uint32_t c) {
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++)
            if (i >= 0 && i < 256 && j >= 0 && j < 192) hw_screen[s][j][i] = c;
}
}  // namespace

extern "C" {

int hw_boot(const uint8_t *rom, uint32_t size) {
    image = rom;
    if (size < 0x200) return 1;
    hw_frame = 0;
    box_x = 120;
    box_y = 88;
    return 0;
}

void hw_step(uint32_t bits, int touch_x, int touch_y) {
    pads = bits;
    if ((bits & 0x30c) == 0x30c) left = 1;  // L + R + START + SELECT, as in the game
    hw_frame++;
    if (hw_frame == 30 && image[0x100] == 1) *(volatile int *) nullptr = 1;
    if (hw_frame == 30 && image[0x100] == 2) {
        hw_panic_hook("test message");
        exit(2);
    }
    static volatile int forever = 1;
    while (hw_frame == 30 && image[0x100] == 3 && forever) {}
    ready += 547;
    box_x += ((bits & PADB_RIGHT) != 0) - ((bits & PADB_LEFT) != 0);
    box_y += ((bits & PADB_DOWN) != 0) - ((bits & PADB_UP) != 0);
    for (int y = 0; y < 192; y++) {
        for (int x = 0; x < 256; x++) {
            const uint32_t v = (uint32_t) ((x + hw_frame) >> 5) & 7;
            hw_screen[0][y][x] = 0xff000000u | (v & 1 ? 0xc0u : 0x20u) | (v & 2 ? 0xc000u : 0x2000u) | (v & 4 ? 0xc00000u : 0x200000u);
            const uint32_t g = (uint32_t) (x ^ y);
            hw_screen[1][y][x] = 0xff000000u | g << 16 | g << 8 | g;
        }
    }
    for (int b = 0; b < 12; b++) rect(0, 8 + b * 20, 170, 14, 14, bits >> b & 1 ? 0xff00ffffu : 0xff404040u);
    rect(0, box_x, box_y, 16, 16, 0xffffffffu);
    if (touch_x >= 0) {
        rect(1, touch_x, 0, 1, 192, 0xff0000ffu);
        rect(1, 0, touch_y, 256, 1, 0xff0000ffu);
    }
}

int snd_ready(void) { return ready; }

void snd_mix(int16_t *stereo, int frames) {
    ready = ready > frames ? ready - frames : 0;
    for (int i = 0; i < frames; i++) {
        phase += 440;
        const int16_t v = pads & PADB_A && !snd_muted ? (phase % 32768 < 16384 ? 3000 : -3000) : 0;
        stereo[i * 2] = stereo[i * 2 + 1] = v;
    }
}

const char *hw_state_json(void) {
    snprintf(state, sizeof state,
             "{\"scene\":\"level\",\"world\":1,\"level\":1,\"area\":1,\"lives\":5,\"coins\":%u,\"score\":0,\"time\":400,"
             "\"star_coins\":[true,false,false],\"players\":[{\"x\":%d,\"y\":%d,\"alive\":true}]}",
             hw_frame / 60 % 100, box_x, box_y);
    return state;
}

const uint8_t *hw_save_get(uint32_t *size) {
    if (size) *size = sizeof save;
    return save;
}

int hw_save_set(const uint8_t *data, uint32_t size) {
    if (size > sizeof save) return 1;
    if (data) memcpy(save, data, size);
    return 0;
}

}  // extern "C"
