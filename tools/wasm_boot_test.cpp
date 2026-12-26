// Boots your ROM in the WebAssembly core, runs some frames without input and saves pictures of both screens.
// Arguments: ROM file, number of frames (default 600). Writes boot_<frame>.bmp beside them, top screen above.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "hw.h"

static void put32(uint8_t *p, uint32_t v) { p[0] = v, p[1] = v >> 8, p[2] = v >> 16, p[3] = v >> 24; }

static void save_picture(unsigned frame) {
    char name[32];
    snprintf(name, sizeof name, "boot_%05u.bmp", frame);
    FILE *f = fopen(name, "wb");
    if (!f) { printf("cannot write %s\n", name); return; }
    uint8_t head[54] = {'B', 'M'};
    put32(head + 2, 54 + 256 * 384 * 4), put32(head + 10, 54), put32(head + 14, 40);
    put32(head + 18, 256), put32(head + 22, (uint32_t) -384), head[26] = 1, head[28] = 32;  // negative: top line first
    fwrite(head, 1, sizeof head, f);
    for (int s = 0; s < 2; s++) {
        const int engine = s == 0 ? !hw_top_is_main : hw_top_is_main != 0;
        for (int y = 0; y < 192; y++) {
            uint8_t line[256 * 4];
            for (int x = 0; x < 256; x++) {
                const uint32_t c = hw_screen[engine][y][x];  // 0xAABBGGRR
                line[x * 4] = c >> 16, line[x * 4 + 1] = c >> 8, line[x * 4 + 2] = c, line[x * 4 + 3] = 255;
            }
            fwrite(line, 1, sizeof line, f);
        }
    }
    fclose(f);
    printf("saved %s\n", name);
}

int main(int argc, char **argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);  // the last line must survive a crash
    if (argc < 2) return puts("give the ROM file"), 1;
    FILE *f = fopen(argv[1], "rb");
    if (!f) return printf("cannot open %s\n", argv[1]), 1;
    fseek(f, 0, SEEK_END);
    const long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *rom = (uint8_t *) malloc(size);
    if (!rom || fread(rom, 1, size, f) != (size_t) size) return puts("cannot read the ROM"), 1;
    fclose(f);
    printf("ROM read: %ld bytes. Booting\n", size);
    const int error = hw_boot(rom, (uint32_t) size);
    if (error) return printf("boot failed with %d (1 too small, 2 not the USA game, 3 program data unreadable)\n", error), 1;
    const unsigned frames = argc > 2 ? (unsigned) atoi(argv[2]) : 600;
    static int16_t sound[2048 * 2];
    for (unsigned i = 1; i <= frames; i++) {
        if (i <= 5 || i % 60 == 0) printf("frame %u\n", i);
        hw_step(0, -1, -1);
        for (int n; (n = snd_ready()) > 0;) snd_mix(sound, n > 2048 ? 2048 : n);
        if (i % 120 == 0 || i == frames) save_picture(i);
    }
    puts("boot test finished");
    return 0;
}
