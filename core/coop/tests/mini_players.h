// Made-up players for the minigames, for mini_test.cpp and core/net/tests/net_core_test.cpp. They only depend on the step
// and on the scene, so the same step gives the same touches again.
#pragma once
#include <stdint.h>
#include <vector>
#include "../coop.h"

extern "C" void coop_minigames_look(int32_t out[11]);

static int sPlayers = 2, sView = 0, sGame = 0, sTour = 0, sLevel = 1;
static uint32_t sSeed = 1;
static int32_t sLook[11];
static int sSince;                       // steps since the scene began

static uint32_t noise(uint32_t a, uint32_t b, uint32_t c) {
    uint32_t h = a * 0x9e3779b1u ^ b * 0x85ebca77u ^ c * 0xc2b2ae3du ^ sSeed * 0x27d4eb2fu;
    h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u;
    return h ^ h >> 15;
}

struct Line { int player, from, to, x, y; unsigned pad; };
static std::vector<Line> sMiniLines;

static void tap(CoopPad &p, int at, int x, int y) {
    if (sSince >= at && sSince < at + 6) p.touch_x = (int16_t) x, p.touch_y = (int16_t) y;
}
// Presses again and again, for pages whose buttons come in at an unknown moment
static void taps(CoopPad &p, int from, int x, int y) {
    if (sSince >= from && (sSince - from) % 40 < 5) p.touch_x = (int16_t) x, p.touch_y = (int16_t) y;
}

static void players(uint32_t step, CoopPad *pads) {
    for (int i = 0; i < COOP_MAX_PLAYERS; i++) pads[i] = {0, -1, -1};
    const int scene = sLook[0];
    if (scene == 0x14a) return taps(pads[0], 60, 126, sTour ? 54 : 142);
    if (scene == 0x150) {
        for (int i = 0; i < sPlayers; i++) {   // after the first game the last one chooses, so everybody presses
            tap(pads[i], 100, 40, 24 + sGame / 9 * 48);
            tap(pads[i], 150, 40, 24 + sGame / 9 * 48);
            taps(pads[i], 220, 112 + sGame % 3 * 56, 48 + sGame % 9 / 3 * 56);
        }
        return;
    }
    if (scene < 0x166 || scene > 0x180) {    // pages before and after a game: everybody presses, in the middle of the usual places
        static const int at[][2] = {{128, 96}, {128, 160}, {128, 120}, {232, 170}, {128, 60}, {200, 100}, {60, 100}, {180, 160}};
        if (scene == 0x151) {
            for (int i = 0; i < sPlayers; i++) taps(pads[i], 130, 105, 168);
            return;
        }
        for (int i = 0; i < sPlayers; i++) {
            const int *a = at[(step / 48 + (uint32_t) i) % 8];
            if (step % 48 < 6 && !(a[0] == 232)) pads[i].touch_x = (int16_t) a[0], pads[i].touch_y = (int16_t) a[1];
        }
        return;
    }
    if (!sMiniLines.empty()) {
        for (const Line &l : sMiniLines)
            if (l.player < sPlayers && sSince >= l.from && sSince <= l.to) {
                if (l.x >= 0) pads[l.player].touch_x = (int16_t) l.x, pads[l.player].touch_y = (int16_t) l.y;
                pads[l.player].buttons |= (uint16_t) l.pad;
            }
        return;
    }
    for (int i = 0; i < sPlayers; i++) {     // strokes and taps, each player his own
        const uint32_t part = step / 24, r = noise(part, (uint32_t) i, 1), q = noise(part, (uint32_t) i, 2);
        const int t = (int) (step % 24);
        if (scene == 0x175) {                                       // cards that must be put on one of two piles
            const int from = 53 + (int) (r >> 8) % 4 * 49, to = sPlayers == 2 ? (r >> 20 & 1 ? 91 : 175) : 47 + (int) (r >> 20) % 5 * 40;
            if (t < 20) pads[i].touch_x = (int16_t) (from + (to - from) * t / 19), pads[i].touch_y = (int16_t) (104 - 64 * t / 19);
            continue;
        }
        if (r % 8 == 0) continue;                                   // a rest
        const int x0 = 8 + (int) (r >> 8) % 240, y0 = 8 + (int) (r >> 16) % 176, x1 = 8 + (int) (q >> 8) % 240, y1 = 8 + (int) (q >> 16) % 176;
        if (r % 8 < 4) {                                            // a stroke
            if (t < 20) pads[i].touch_x = (int16_t) (x0 + (x1 - x0) * t / 20), pads[i].touch_y = (int16_t) (y0 + (y1 - y0) * t / 20);
        } else if (t % 12 < 5) pads[i].touch_x = (int16_t) (t < 12 ? x0 : x1), pads[i].touch_y = (int16_t) (t < 12 ? y0 : y1);
        if (noise(step / 90, (uint32_t) i, 3) & 1) pads[i].buttons |= 3u << 12;   // blows with strength 3
    }
}

