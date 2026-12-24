// Plays the minigames for 2 to 4 consoles without a window, with made-up players.
//   mini_test ROM [--players N] [--view V] [--seed S] [--steps N] [--game RECORD | --tour] [--level 0..2] [--games N]
//             [--shots EVERY PREFIX] [--back N] [--log] [--input FILE]
// --game R: player 1 chooses game R (0..35, gEntryCellRecords). --tour: the first big button, several games in a row.
// --games N: ends after N results. --back N: goes back N steps after every step and plays them again.
// --input FILE: lines "PLAYER FROM TO X Y [BUTTONS hex]" instead of the made-up play inside the games.
// --versus: Mario vs. Luigi with a console for each. Both are coop_bot with moods. Both consoles must agree
//             after every step. Ends after --games N matches (default 1).
// Prints every scene and result, and at the end a number of all consoles. Equal numbers with another --view: the same match.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include "../group.h"
#include "platform.h"
#include "state.h"

#include "mini_players.h"

static void write_bmp(const char *path, const uint32_t *top, const uint32_t *bottom) {
    FILE *f = fopen(path, "wb");
    if (!f) return;
    const int w = 256, h = 384;
    uint8_t head[54] = {'B', 'M'};
    *(uint32_t *) (head + 2) = 54 + w * h * 4, *(uint32_t *) (head + 10) = 54, *(uint32_t *) (head + 14) = 40;
    *(int32_t *) (head + 18) = w, *(int32_t *) (head + 22) = -h, *(uint16_t *) (head + 26) = 1, *(uint16_t *) (head + 28) = 32;
    fwrite(head, 1, 54, f);
    for (int y = 0; y < h; y++) {
        const uint32_t *src = y < 192 ? top + y * 256 : bottom + (y - 192) * 256;
        uint32_t row[256];
        for (int x = 0; x < w; x++) row[x] = (src[x] & 0xff00ff00) | (src[x] >> 16 & 0xff) | (src[x] & 0xff) << 16;
        fwrite(row, 4, w, f);
    }
    fclose(f);
}

static void shot(const char *prefix, uint32_t step) {
    for (int i = 0; i < sPlayers; i++) {
        char name[600];
        snprintf(name, sizeof name, "%s%06u_%d.bmp", prefix, step, i + 1);
        const uint32_t *p = group_picture(i);
        if (p) write_bmp(name, p, p + 192 * 256);
        else write_bmp(name, hw_screen[!hw_top_is_main][0], hw_screen[hw_top_is_main != 0][0]);
    }
}

static int play_versus(int steps, int matches, int every, const char *prefix) {
    coop_bot_memory(calloc(1, coop_bot_memory(nullptr)));
    int kind = -1, differ = 0, ended = 0, since = 0;
    std::string battle;
    bool level = false;
    for (int n = 0; n < steps && ended < matches; n++, since++) {
        CoopPad pads[COOP_MAX_PLAYERS] = {{0, -1, -1}, {0, -1, -1}, {0, -1, -1}, {0, -1, -1}};
        if (kind == 3) {
            for (int p = 0; p < 2; p++) {
                uint32_t pad = coop_bot(p);
                const uint32_t r = noise((uint32_t) n / 240, (uint32_t) p, 9);
                if (r % 5 == 0 && pad & PADB_RIGHT) pad ^= PADB_RIGHT | PADB_LEFT;       // the other way for a while
                if (r % 5 < 3 && noise((uint32_t) n / 22, (uint32_t) p, 5) % 5 < 2) pad |= PADB_A;
                pads[p].buttons = (uint16_t) pad;
            }
        } else if (kind == 5 && since > 60 && since < 60 + 30 * 8) {     // the rules: 1 win, 3 stars, few lives for both
            static const uint16_t kRules[8] = {PADB_LEFT, PADB_DOWN, PADB_LEFT, PADB_DOWN, PADB_LEFT, PADB_LEFT, PADB_LEFT, 0};
            if (since % 30 < 4) pads[0].buttons = pads[1].buttons = kRules[(since - 60) / 30];
        } else if (since > 60 && since % 40 < 4) pads[0].buttons = PADB_A;
        hw_no_draw = !(every && n % every >= every - 2);
        coop_step(pads);
        if (group_seat_hash(0) != group_seat_hash(1) && differ++ < 5) printf("%6d the consoles differ\n", n);
        if (every && n % every == every - 1) shot(prefix, (uint32_t) n);
        const std::string state = hw_state_json();
        const size_t at = state.find("\"battle\":");
        const std::string now = at == std::string::npos ? "" : state.substr(at + 9, state.find(']', at) - at - 8);
        const int was = kind;
        kind = state_scene();
        if (kind != was || (kind == 3 && now != battle)) printf("%6d scene %d stars %s %016llx\n", n, kind, now.c_str(), (unsigned long long) coop_hash());
        level |= kind == 3;
        if (kind == 5 && kind != was && level) ended++, level = false;      // back at the rules: the match is over
        if (kind != was) since = 0;
        battle = now;
        fflush(stdout);
    }
    printf("end: %u steps, %d matches, %d steps in which the consoles differ\n", hw_frame, ended, differ);
    return differ || ended < matches;
}

int main(int argc, char **argv) {
    const int follower = group_main(argc, argv);
    if (follower >= 0) return follower;
    if (argc < 2) return 2;
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    host_reserve_hardware_range();
    host_install_crash_reports();
    snd_muted = 1;
    int steps = 6000, every = 0, back = 0, games = 1000;
    bool log = false, versus = false;
    const char *prefix = "";
    for (int i = 2; i < argc; i++) {
        const std::string a = argv[i];
        const auto next = [&] { return i + 1 < argc ? argv[++i] : (char *) "0"; };
        if (a == "--players") sPlayers = atoi(next());
        else if (a == "--view") sView = atoi(next());
        else if (a == "--seed") sSeed = (uint32_t) atoi(next());
        else if (a == "--steps") steps = atoi(next());
        else if (a == "--game") sGame = atoi(next());
        else if (a == "--tour") sTour = 1;
        else if (a == "--level") sLevel = atoi(next());
        else if (a == "--games") games = atoi(next());
        else if (a == "--back") back = atoi(next());
        else if (a == "--log") log = true;
        else if (a == "--versus") versus = true;
        else if (a == "--shots") every = atoi(next()), prefix = next();
        else if (a == "--input") {
            FILE *f = fopen(next(), "r");
            char text[200];
            while (f && fgets(text, sizeof text, f)) {
                Line l = {0, 0, 0, -1, -1, 0};
                if (sscanf(text, "%d %d %d %d %d %x", &l.player, &l.from, &l.to, &l.x, &l.y, &l.pad) >= 5) sMiniLines.push_back(l);
            }
            if (f) fclose(f);
        }
    }
    FILE *f = fopen(argv[1], "rb");
    if (!f) return 2;
    fseek(f, 0, SEEK_END);
    static std::vector<uint8_t> rom((size_t) ftell(f));
    fseek(f, 0, SEEK_SET);
    if (fread(rom.data(), 1, rom.size(), f) != rom.size()) return 2;
    fclose(f);
    if (hw_boot(rom.data(), (uint32_t) rom.size())) return 2;
    hw_no_draw = 1;
    CoopSession s = {};
    s.mode = versus ? COOP_VERSUS : COOP_MINIGAMES;
    s.start = versus ? COOP_START_VERSUS : 0;
    if (versus) sPlayers = 2;
    s.players = sPlayers;
    s.view = sView;
    s.seed = sSeed;
    const int error = group_start(&s, every != 0 ? -1 : 0);
    if (error) {
        printf("start failed: %d %s\n", error, group_error());
        return 1;
    }
    if (back) state_open(back + 2);
    if (versus) {
        const int bad = play_versus(steps, games == 1000 ? 1 : games, every, prefix);
        group_end();
        return bad;
    }
    std::vector<std::vector<CoopPad>> played;
    uint64_t sum = 0;
    int results = 0, scene = 0, differ = 0;
    uint32_t scenes[0x200] = {};
    LARGE_INTEGER rate, t0, t1;
    QueryPerformanceFrequency(&rate);
    QueryPerformanceCounter(&t0);
    const uint32_t first = hw_frame;
    for (int n = 0; n < steps && results < games; n++) {
        std::vector<CoopPad> pads(COOP_MAX_PLAYERS);
        players((uint32_t) n, pads.data());
        const bool draw = every && n % every == every - 1;
        if (back) state_save();
        hw_no_draw = !(draw || (every && n % every >= every - 4));   // screens that take turns need a few pictures
        coop_step(pads.data());
        const uint64_t h = coop_hash();
        if (draw) shot(prefix, (uint32_t) n);
        if (back) {
            played.push_back(pads);
            const int from = (int) played.size() - back;
            if (from > 0 && n % 3 == 0 && !core_wants_restart()) {
                hw_no_draw = 1;
                if (state_load(hw_frame - (uint32_t) back)) printf("step %d: no save\n", n), differ++;
                else {
                    for (int k = from; k < (int) played.size(); k++) {
                        if (k > from) state_save();
                        coop_step(played[(size_t) k].data());
                    }
                    if (coop_hash() != h) printf("step %d: other result after going back\n", n), differ++;
                }
            }
            if (core_wants_restart()) state_restart(), played.clear();
        }
        sum = (sum ^ h) * 0x100000001b3ull;
        const int was = scene;
        coop_minigames_look(sLook);
        scene = sLook[0];
        sSince++;
        if (scene != was) {
            sSince = 0;
            printf("%6d scene %03x", n, scene);
            if (scene == 0x151) printf(" game %d", sLook[1]);
            const bool over = was >= 0x166 && was <= 0x180;
            if (over) printf("  result ranks %d %d %d %d", sLook[3], sLook[4], sLook[5], sLook[6]), results++;
            if (was == 0x152 || was == 0x14c) printf("  points %d %d %d %d", sLook[7], sLook[8], sLook[9], sLook[10]);
            printf("  %016llx\n", (unsigned long long) sum);
            fflush(stdout);
            if (scene < 0x200) scenes[scene]++;
        } else if (log && n % 600 == 0) printf("%6d %016llx\n", n, (unsigned long long) sum), fflush(stdout);
        if (core_left()) {
            printf("%6d left for the title\n", n);
            break;
        }
    }
    QueryPerformanceCounter(&t1);
    const double sec = (double) (t1.QuadPart - t0.QuadPart) / (double) rate.QuadPart;
    printf("end: %u steps, %d results, %d differences, sum %016llx, %.3f ms per step\n", hw_frame - first, results, differ, (unsigned long long) sum,
           sec * 1000 / (hw_frame - first ? hw_frame - first : 1));
    if (state_is_open()) state_close();
    group_end();
    return differ || (games < 1000 && results < games);
}
