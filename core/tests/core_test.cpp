// Runs the game without a window.
//
// core_test ROM [options]
// All numbers count turns of the game's main loop since power-on, not pictures (see TURN below).
//   --turns N, --frames N   stops after that turn (default 600)
//   --input FILE            lines "from to BUTTONS" (turns, both included). BUTTONS: names joined with +, for example
//                           RIGHT+B, or TOUCH:x,y for the pen. "#" starts a comment.
//   --shot TURN OUT.bmp     saves both screens after that turn, upper screen first
//   --shots EVERY PREFIX    saves PREFIX00000.bmp and so on
//   --trace OUT.csv         one line per turn, same columns as the reference traces
//   --compare REF.csv       compares every turn with a reference trace; prints the first difference of each column
//   --symbols FILE          DS addresses of functions (symbols.txt of the decompilation), for state_func columns
//   --random TURN SHARED PARTICLE   sets the two clock dependent random states when that turn ends (hex)
//   --no-align              leave the turn counter alone at scene changes
//   --save FILE             save memory: read at start if it exists, written at the end
//   --no-draw               skips drawing, for speed
//   --wav OUT.wav           records the sound
//   --boots N               starts the game N times in one process (checks that a restart is clean)
//   --verbose               reports scene changes
//   --check-heaps           checks the game's heaps after every picture
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include "platform.h"

struct Input {
    int from, to;
    unsigned pad;
    int x, y;
};
struct Shot {
    int turn;
    std::string file;
};

static std::vector<uint8_t> read_file(const char *path) {
    std::vector<uint8_t> data;
    FILE *f = fopen(path, "rb");
    if (!f) return data;
    fseek(f, 0, SEEK_END);
    data.resize(ftell(f));
    fseek(f, 0, SEEK_SET);
    if (fread(data.data(), 1, data.size(), f) != data.size()) data.clear();
    fclose(f);
    return data;
}

static bool read_input(const char *path, std::vector<Input> &out) {
    static const struct {
        const char *name;
        unsigned bit;
    } kNames[] = {{"A", PADB_A}, {"B", PADB_B}, {"SELECT", PADB_SELECT}, {"START", PADB_START}, {"RIGHT", PADB_RIGHT},
                  {"LEFT", PADB_LEFT}, {"UP", PADB_UP}, {"DOWN", PADB_DOWN}, {"R", PADB_R}, {"L", PADB_L},
                  {"X", PADB_X}, {"Y", PADB_Y}};
    FILE *f = fopen(path, "r");
    if (!f) return false;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        Input in = {0, 0, 0, -1, -1};
        char keys[128];
        if (line[0] == '#' || sscanf(line, "%d %d %127s", &in.from, &in.to, keys) != 3) continue;
        for (char *k = strtok(keys, "+"); k; k = strtok(nullptr, "+")) {
            if (sscanf(k, "TOUCH:%d,%d", &in.x, &in.y) == 2) continue;
            bool known = false;
            for (auto &n : kNames)
                if (!strcmp(n.name, k)) in.pad |= n.bit, known = true;
            if (!known) fprintf(stderr, "unknown button %s\n", k);
        }
        out.push_back(in);
    }
    fclose(f);
    return true;
}

static bool write_bmp(const char *path) {
    const int w = 256, h = 384;
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    uint8_t head[54] = {'B', 'M'};
    *(uint32_t *) (head + 2) = 54 + w * h * 4;
    *(uint32_t *) (head + 10) = 54;
    *(uint32_t *) (head + 14) = 40;
    *(int32_t *) (head + 18) = w;
    *(int32_t *) (head + 22) = -h;
    *(uint16_t *) (head + 26) = 1;
    *(uint16_t *) (head + 28) = 32;
    fwrite(head, 1, 54, f);
    for (int y = 0; y < h; y++) {
        uint32_t row[256];
        const uint32_t *src = hw_screen[(y < 192) == (hw_top_is_main != 0) ? 0 : 1][y % 192];
        for (int x = 0; x < w; x++) row[x] = (src[x] & 0xff00ff00) | (src[x] >> 16 & 0xff) | (src[x] & 0xff) << 16;
        fwrite(row, 4, w, f);
    }
    fclose(f);
    return true;
}

// ---------------------------------------------------------------- function names and their DS addresses
static std::map<unsigned, std::string> sPcNames;           // from the linker's map file
static std::unordered_map<std::string, unsigned> sDsAddress;  // from symbols.txt

static void read_map(void) {
    char path[MAX_PATH];
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    strcat(path, ".map");
    FILE *f = fopen(path, "r");
    if (!f) return;
    unsigned base = 0x400000, shift = (unsigned) (UINT_PTR) GetModuleHandleW(nullptr);
    static char line[8192];
    while (fgets(line, sizeof line, f)) {
        unsigned section, offset, address;
        static char name[8192];
        if (sscanf(line, " Preferred load address is %x", &base) == 1) continue;
        if (sscanf(line, " %x:%x %s %x", &section, &offset, name, &address) == 4)
            sPcNames[address - base + shift] = name[0] == '_' ? name + 1 : name;
    }
    fclose(f);
}

static bool read_symbols(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return false;
    static char line[4096], name[4096];
    while (fgets(line, sizeof line, f)) {
        unsigned address;
        const char *at = strstr(line, " addr:");
        if (at && sscanf(line, "%4095s", name) == 1 && sscanf(at, " addr:%x", &address) == 1) sDsAddress[name] = address;
    }
    fclose(f);
    return true;
}

static unsigned ds_address(unsigned pc) {
    if (!pc) return 0;
    auto n = sPcNames.find(pc);
    if (n == sPcNames.end()) return pc;
    auto d = sDsAddress.find(n->second);
    return d == sDsAddress.end() ? pc : d->second;
}

// ---------------------------------------------------------------- trace and comparison
static std::string format_value(StateFormat f, int v) {
    char t[16];
    snprintf(t, sizeof t, f == STATE_DEC ? "%d" : f == STATE_HEX ? "%x" : "%08x", f == STATE_FUNC ? (int) ds_address(v) : v);
    return t;
}

struct Reference {
    std::vector<std::string> columns;
    std::map<int, std::vector<std::string>> rows;
};

static std::vector<std::string> split(const char *line) {
    std::vector<std::string> out(1);
    for (; *line && *line != '\n' && *line != '\r'; line++) {
        if (*line == ',') out.emplace_back();
        else out.back() += *line;
    }
    return out;
}

static bool read_reference(const char *path, Reference &r) {
    FILE *f = fopen(path, "r");
    if (!f) return false;
    static char line[4096];
    while (fgets(line, sizeof line, f)) {
        if (r.columns.empty()) r.columns = split(line);
        else {
            auto row = split(line);
            r.rows[atoi(row[0].c_str())] = row;
        }
    }
    fclose(f);
    return true;
}

struct Difference {
    int turn;
    std::string got, want;
    int count;
};

// TURN: the game counts gElapsedFrames up at the end of each turn, so turn N runs while the counter is N. The console
// waits in some places until an amount of real time has passed. Loading is part of that time there, but takes none here,
// so the PC needs more turns. The turn counter is therefore set at each first scene change to that of the original (new
// save file, opening not skipped).
static const struct {
    int scene, turn;
} kSceneStart[] = {{4, 155}, {9, 2204}, {13, 2756}, {3, 2860}};

// A game loop that never sleeps would hang the test: report where it is.
static HANDLE sMain;
static volatile LONG sHeartbeat;
static DWORD WINAPI watchdog(void *) {
    LONG last = -1;
    for (int still = 0;;) {
        Sleep(1000);
        LONG now = sHeartbeat;
        still = now == last ? still + 1 : 0;
        last = now;
        if (still < 20) continue;
        SuspendThread(sMain);
        CONTEXT c;
        c.ContextFlags = CONTEXT_FULL;
        GetThreadContext(sMain, &c);
        char name[600];
        host_name_of((void *) (UINT_PTR) c.Eip, name, sizeof name);
        fprintf(stderr, "[core %u] line %d: no progress for 20 seconds, at %s\n", hw_frame, hw_line, name);
        for (DWORD *p = (DWORD *) (UINT_PTR) c.Esp, n = 0; n < 400; n++) {
            if (IsBadReadPtr(p + n, 4)) break;
            host_name_of((void *) (UINT_PTR) (p[n] - 1), name, sizeof name);
            if (name[0] != '?' && strchr(name, '(')) fprintf(stderr, "  %08lx %s\n", p[n], name);
        }
        fflush(stderr);
        TerminateProcess(GetCurrentProcess(), 4);
    }
}

int main(int argc, char **argv) {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    host_install_crash_reports();
    if (argc < 2) {
        fprintf(stderr, "usage: core_test ROM [--frames N] [--input file] [--shot frame out.bmp] [--trace out.csv]\n");
        return 1;
    }
    int turns = 600, every = 0, boots = 1, randomTurn = -1;
    unsigned randomShared = 0, randomParticle = 0;
    std::string prefix, tracePath, savePath, wavPath;
    std::vector<Input> inputs;
    std::vector<Shot> shots;
    Reference reference;
    bool verbose = false, align = true, checkHeaps = false;
    hw_fixed_clock = 1;
    snd_muted = 1;
    for (int i = 2; i < argc; i++) {
        std::string a = argv[i];
        auto next = [&] { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--frames" || a == "--turns") turns = atoi(next());
        else if (a == "--input") {
            const char *f = next();
            if (!read_input(f, inputs)) return fprintf(stderr, "cannot read %s\n", f), 1;
        } else if (a == "--shot") {
            int n = atoi(next());
            shots.push_back({n, next()});
        } else if (a == "--shots") {
            every = atoi(next());
            prefix = next();
        } else if (a == "--compare") {
            const char *f = next();
            if (!read_reference(f, reference)) return fprintf(stderr, "cannot read %s\n", f), 1;
        } else if (a == "--symbols") {
            const char *f = next();
            if (!read_symbols(f)) return fprintf(stderr, "cannot read %s\n", f), 1;
        } else if (a == "--random") {
            randomTurn = atoi(next());
            randomShared = strtoul(next(), nullptr, 16);
            randomParticle = strtoul(next(), nullptr, 16);
        } else if (a == "--trace") tracePath = next();
        else if (a == "--save") savePath = next();
        else if (a == "--wav") wavPath = next();
        else if (a == "--no-draw") hw_no_draw = 1;
        else if (a == "--no-align") align = false;
        else if (a == "--boots") boots = atoi(next());
        else if (a == "--verbose") verbose = true;
        else if (a == "--check-heaps") checkHeaps = true;
        else return fprintf(stderr, "unknown option %s\n", a.c_str()), 1;
    }
    std::vector<uint8_t> rom = read_file(argv[1]);
    if (rom.empty()) return fprintf(stderr, "cannot read %s\n", argv[1]), 1;
    if (!savePath.empty()) {
        std::vector<uint8_t> save = read_file(savePath.c_str());
        if (!save.empty()) hw_save_set(save.data(), (uint32_t) save.size());
    }
    if (!sDsAddress.empty()) read_map();
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &sMain, 0, FALSE, DUPLICATE_SAME_ACCESS);
    CreateThread(nullptr, 0, watchdog, nullptr, 0, nullptr);

    FILE *trace = tracePath.empty() ? nullptr : fopen(tracePath.c_str(), "w");
    if (trace) {
        fputs("turn,vblank", trace);
        for (int i = 0; i < state_column_count; i++) fprintf(trace, ",%s", state_columns[i].name);
        fputs("\n", trace);
    }
    FILE *wav = wavPath.empty() ? nullptr : fopen(wavPath.c_str(), "wb");
    if (wav) fseek(wav, 44, SEEK_SET);
    unsigned wavFrames = 0;
    std::map<std::string, Difference> differences;
    int compared = 0, lastCompared = -1;
    for (int boot = 0; boot < boots; boot++) {
        int error = hw_boot(rom.data(), (uint32_t) rom.size());
        if (error) return fprintf(stderr, "hw_boot failed: %d\n", error), 1;
        int scene = 0;
        bool seen[4] = {};
        LARGE_INTEGER t0, t1, freq;
        QueryPerformanceFrequency(&freq);
        QueryPerformanceCounter(&t0);
        for (;;) {
            int turn = state_turn();
            if (turn >= turns) break;
            sHeartbeat++;
            unsigned pad = 0;
            int x = -1, y = -1;
            for (auto &in : inputs)
                if (turn >= in.from && turn <= in.to) {
                    pad |= in.pad;
                    if (in.x >= 0) x = in.x, y = in.y;
                }
            int before = turn;
            hw_step(pad, x, y);
            if (checkHeaps)
                if (const char *e = state_check_heaps()) return fprintf(stderr, "turn %d: %s\n", turn, e), 5;
            if (wav) {
                int16_t buffer[2048 * 2];
                int n = snd_ready();
                if (n > 2048) n = 2048;
                snd_mix(buffer, n);
                fwrite(buffer, 4, n, wav);
                wavFrames += n;
            }
            if (state_scene() != scene) {
                scene = state_scene();
                int old = turn;
                for (int i = 0; i < 4 && align; i++)
                    if (kSceneStart[i].scene == scene && !seen[i]) {
                        seen[i] = true;
                        turn = kSceneStart[i].turn;
                    }
                // The level starts again after a death: go to the next stretch of rows of the reference. The console
                // spent a different number of turns on the card before it, so the clock dependent states come from there.
                if (scene == 3 && lastCompared >= 0) {
                    auto r = reference.rows.upper_bound(lastCompared);
                    while (r != reference.rows.end() && reference.rows.count(r->first - 1)) ++r;
                    if (r != reference.rows.end()) {
                        turn = r->first;
                        randomTurn = turn;
                        for (size_t c = 0; c < reference.columns.size(); c++) {
                            if (reference.columns[c] == "random_shared") randomShared = strtoul(r->second[c].c_str(), nullptr, 16);
                            if (reference.columns[c] == "random_particle") randomParticle = strtoul(r->second[c].c_str(), nullptr, 16);
                        }
                    }
                }
                // The game's own counter follows, so that everything that blinks with it has the phase of the original.
                if (turn != old) state_set_turn(turn + 1);
                if (verbose) fprintf(stderr, "[core %u] turn %d: scene %d, now called turn %d\n", hw_frame, old, scene, turn);
            }
            if (state_turn() == before) continue;  // this picture had no turn
            bool waiting = false;  // the console was already in the next scene here
            for (int i = 0; i < 4 && align; i++) waiting |= !seen[i] && turn >= kSceneStart[i].turn;
            if (turn == randomTurn && !waiting) state_set_level_random(randomShared, randomParticle), randomTurn = -1;
            int values[64];
            int hasPlayer = state_read(values);
            if (trace) {
                fprintf(trace, "%d,%u", turn, hw_frame);
                for (int i = 0; i < state_column_count; i++)
                    fprintf(trace, ",%s", state_columns[i].player && !hasPlayer ? "" : format_value(state_columns[i].format, values[i]).c_str());
                fputs("\n", trace);
            }
            waiting |= lastCompared >= 0 && scene != 3;
            auto row = waiting ? reference.rows.end() : reference.rows.find(turn);
            if (row != reference.rows.end()) {
                compared++;
                lastCompared = turn;
                for (size_t c = 0; c < reference.columns.size() && c < row->second.size(); c++) {
                    for (int i = 0; i < state_column_count; i++) {
                        if (reference.columns[c] != state_columns[i].name || reference.columns[c] == "elapsed_frames") continue;
                        std::string got = state_columns[i].player && !hasPlayer ? "" : format_value(state_columns[i].format, values[i]);
                        if (got == row->second[c]) continue;
                        auto &d = differences[reference.columns[c]];
                        if (!d.count++) d.turn = turn, d.got = got, d.want = row->second[c];
                    }
                }
            }
            for (auto &s : shots)
                if (s.turn == turn && !write_bmp(s.file.c_str())) fprintf(stderr, "cannot write %s\n", s.file.c_str());
            if (every && turn % every == 0) {
                char name[32];
                snprintf(name, sizeof name, "%05d.bmp", turn);
                write_bmp((prefix + name).c_str());
            }
        }
        QueryPerformanceCounter(&t1);
        double ms = (t1.QuadPart - t0.QuadPart) * 1000.0 / freq.QuadPart;
        fprintf(stderr, "%u pictures, %.2f ms each, state %s\n", hw_frame, ms / hw_frame, hw_state_json());
    }
    if (!reference.rows.empty()) {
        std::vector<std::pair<int, std::string>> order;
        for (auto &d : differences) order.push_back({d.second.turn, d.first});
        std::sort(order.begin(), order.end());
        printf("compared %d turns, %zu columns differ\n", compared, order.size());
        for (auto &o : order) {
            auto &d = differences[o.second];
            printf("  turn %d %s: %s, original %s (%d turns differ)\n", d.turn, o.second.c_str(), d.got.c_str(),
                   d.want.c_str(), d.count);
        }
    }
    if (trace) fclose(trace);
    if (wav) {
        uint8_t h[44] = "RIFF";
        *(uint32_t *) (h + 4) = 36 + wavFrames * 4;
        memcpy(h + 8, "WAVEfmt ", 8);
        *(uint32_t *) (h + 16) = 16;
        *(uint16_t *) (h + 20) = 1;
        *(uint16_t *) (h + 22) = 2;
        *(uint32_t *) (h + 24) = 32728;
        *(uint32_t *) (h + 28) = 32728 * 4;
        *(uint16_t *) (h + 32) = 4;
        *(uint16_t *) (h + 34) = 16;
        memcpy(h + 36, "data", 4);
        *(uint32_t *) (h + 40) = wavFrames * 4;
        fseek(wav, 0, SEEK_SET);
        fwrite(h, 1, 44, wav);
        fclose(wav);
    }
    if (!savePath.empty()) {
        uint32_t size;
        const uint8_t *data = hw_save_get(&size);
        if (FILE *f = fopen(savePath.c_str(), "wb")) {
            fwrite(data, 1, size, f);
            fclose(f);
        }
    }
    hw_shutdown();
    fflush(nullptr);
    return 0;
}
