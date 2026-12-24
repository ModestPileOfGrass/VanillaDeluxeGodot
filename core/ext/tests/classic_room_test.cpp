// Does a level always come as a wide picture? Plays levels of several saved games in one program, as a long evening does, with
// a random number of steps per picture and steps that are taken back, as on a slow PC or online.
//
//   classic_room_test ROM STEPS SAVE [SAVE ...]
//
// Counts the pictures of a level that the display could not show wide: list "classic" missing, or without the level.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "platform.h"
#include "state.h"
#include "../host/classic_feed.h"
#include "../host/host.h"
#include "wide.h"

LinkMemory *host_link;
static unsigned seed = 4711;
static unsigned random_number(unsigned n) { return seed = seed * 1664525 + 1013904223, (seed >> 8) % n; }
static std::vector<uint8_t> file(const char *name) {
    FILE *f = fopen(name, "rb");
    if (!f) printf("no file %s\n", name), exit(2);
    fseek(f, 0, SEEK_END);
    std::vector<uint8_t> b((size_t) ftell(f));
    rewind(f);
    if (fread(b.data(), 1, b.size(), f) != b.size()) exit(2);
    fclose(f);
    return b;
}
static void quiet() {
    static int16_t part[1024 * 2];
    for (int n; (n = snd_ready()) > 0;) snd_mix(part, n > 1024 ? 1024 : n);
}
static int pictures, missing, flat, first_missing = -1, tallest;
static uint32_t largest;

static void step(unsigned pad, bool shown, int to_go) {
    LinkCommand c = {};
    c.want = LINK_PICTURES | LINK_CLASSIC;
    c.wide_width = 342;
    hw_no_draw = !shown;
    host_lists_want(&c);
    wide_shown = shown, wide_skip_pass = to_go > 2;     // as in host_ahead.cpp
    hw_step(pad, -1, -1);
    quiet();
    if (!shown) return;
    LinkFrame *f = &host_link->frame[0];
    f->number = ++host_link->lists_seen;
    host_lists_pack(f, c.want);
    static int in_level;
    const bool level = wide_frame() && wide_frame()->flags & WIDE_LEVEL && !(wide_frame()->flags & WIDE_PLAIN);
    in_level = level ? in_level + 1 : 0;
    if (state_scene() != 3 || in_level < 2) return;
    pictures++;
    const ClassicHead *h = nullptr;
    for (uint32_t i = 0; i < f->array_count; i++)
        if (!strcmp(f->array[i].name, "classic")) h = (const ClassicHead *) (f->blob + f->array[i].offset), largest = f->array[i].count > largest ? f->array[i].count : largest;
    if (h && h->atlas_h > tallest) tallest = h->atlas_h;
    if (!h) missing++, first_missing = first_missing < 0 ? pictures : first_missing;
    else if ((h->flags & (WIDE_LEVEL | WIDE_WIDEN)) != (WIDE_LEVEL | WIDE_WIDEN) || h->flags & WIDE_PLAIN) flat++;
}

int main(int argc, char **argv) {
    if (argc < 4) return printf("classic_room_test ROM STEPS SAVE [SAVE ...]\n"), 2;
    const auto rom = file(argv[1]);
    host_link = (LinkMemory *) VirtualAlloc(nullptr, sizeof(LinkMemory), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    hw_fixed_clock = 1;
    if (hw_boot(rom.data(), (uint32_t) rom.size())) return 3;
    for (int s = 3; s < argc; s++) {
        const auto save = file(argv[s]);
        state_close();
        hw_save_set(save.data(), 0x2000);
        core_start(0, s & 1, 0);
        state_open(16);
        unsigned pad = 0;
        for (int i = 0, end = atoi(argv[2]); i < end;) {
            const int scene = state_scene();
            if (scene != 3) pad = random_number(3) ? PADB_A : PADB_START;
            else pad = (random_number(5) ? PADB_RIGHT : PADB_LEFT) | PADB_Y | (random_number(3) ? PADB_A : 0) | (random_number(9) ? 0 : PADB_DOWN);
            for (int hold = 4 + (int) random_number(20); hold > 0;) {
                const int group = 1 + (int) random_number(4);    // steps for one picture
                const uint32_t here = state_save();
                for (int k = group - 1; k >= 0; k--) state_save(), step(scene == 3 || hold & 8 ? pad : 0, k == 0, k);
                hold -= group, i += group;
                if (!random_number(3) && !core_wants_restart() && state_load(here) == 0)   // other buttons came late
                    for (int k = group - 1; k >= 0; k--) state_save(), step(scene == 3 || hold & 8 ? pad ^ PADB_A : 0, k == 0, k);
                if (core_wants_restart()) state_restart();
            }
        }
        printf("after %s: %d pictures of levels, %d without the parts (first %d), %d not wide; store %d lines, largest block %u KB\n", strrchr(argv[s], '/') ? strrchr(argv[s], '/') + 1 : argv[s],
               pictures, missing, first_missing, flat, tallest, largest >> 10);
        fflush(stdout);
    }
    const bool good = pictures > 0 && !missing && !flat;
    printf("%s\n", good ? "OK" : "FAILED");
    return good ? 0 : 1;
}
