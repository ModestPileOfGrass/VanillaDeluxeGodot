// Runs the game without a window.
//
// core_test ROM [options]
// All numbers count turns of the game's main loop since power-on, not pictures (see TURN below).
//   --turns N, --frames N   stops after that turn (default 600)
//   --input FILE            lines "from to BUTTONS" (turns, both included). BUTTONS: names joined with +, for example
//                           RIGHT+B, or TOUCH:x,y for the pen. "#" starts a comment.
//   --shot TURN OUT.bmp     saves both screens after that turn, upper screen first
//   --dump TURN FOLDER      writes palette, sprites, video memory and registers after that turn (names as in the fixtures)
//   --shots EVERY PREFIX    saves PREFIX00000.bmp and so on
//   --trace OUT.csv         one line per turn, same columns as the reference traces
//   --compare REF           compares every turn with a reference trace; prints the first difference of each column.
//                           REF is a trace.csv, or a folder that also has objects.csv and player.bin
//   --symbols PATH          DS addresses of functions and variables: symbols.txt of the decompilation, or its folder
//                           config/usa/arm9 with all of them. Needed to compare pointers
//   --random TURN SHARED PARTICLE   sets the two clock dependent random states when that turn ends (hex)
//   --randoms TRACE.csv     follows a trace of the original through all scenes: each scene change gets its turn number
//                           there, and all random states are set to its values after every turn (in levels: after the first)
//   --scene TURN KIND PARAM asks for another scene before that turn (numbers as in the original, hex)
//   --levels MUSIC EFFECTS  loudness of both, 0..10
//   --options TURN SOUND LAYOUT   Sound Mode and Button Layout as our menu changes them, see platform.h
//   --shift TURN N          the turn after TURN is called TURN + 1 + N: the original spent N turns on loading there
//   --random-before PICTURE SHARED   sets the shared random state before that picture (hex), for the numbers a level uses while
//                           it loads
//   --level WORLD LEVEL AREA [POWER [ENTRANCE]]   every level start loads this one instead (numbers from 0, as in the
//                           files; -1 = the game's own)
//   --start SCENE TURN      turn at which the original reached that scene, when a script differs from the usual ones
//   --no-align              leave the turn counter alone at scene changes
//   --save FILE             save memory: read at start if it exists, written at the end
//   --map FILE CHARACTER MODE   starts on the world map with core_start(): file 0..2, character 0..1, mode 0 = continue,
//                           1 = new. The turn counter then begins with the map (scene 9)
//   --pictures FILE [OUT]   compares both screens with pictures of the original: records of int turn, then 256 x 384 pixels
//                           0xXXRRGGBB, upper screen first. Prints the pixels that differ; OUT = folder for the differing ones
//   --wide W EVERY [OUT]    also makes the wide Classic picture and compares its middle with the DS picture
//   --put TURN X Y          puts the player at a place of the level (pixels, y down) before that turn
//   --puts FILE             the same for many turns: lines "turn x y". The player also stays safe from harm all the time
//   --memory TURN FILE      writes all game memory after that turn, for compare_memory.py
//   --no-draw               skips drawing, for speed
//   --wav OUT.wav           records the sound
//   --boots N               starts the game N times in one process (checks that a restart is clean)
//   --watch NAME[+OFFSET]   prints the 32-bit value of a game variable every time it changes (needs --symbols)
//   --verbose               reports scene changes
//   --brief                 leaves the raw player memory out of the list of differences
//   --check-heaps           checks the game's heaps after every picture
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include "platform.h"
#include "host_sound.h"
#include "wide.h"

extern "C" uint8_t hw_main_arena[0x24fe20];
extern "C" uint8_t hw_begin_data_own[], hw_end_data_own[], hw_begin_bss_own[], hw_end_bss_own[];

struct Input {
    int from, to;
    unsigned pad;
    int x, y;
};
struct Watch {
    std::string name;
    const int *address;
    int last;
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

// Pictures of the original for --pictures. The DS has 6 bits per colour, so only those are compared.
static std::map<int, std::vector<uint32_t>> sPictures;
static std::string sPictureOut;
static bool read_pictures(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    int turn;
    while (fread(&turn, 4, 1, f) == 1) {
        std::vector<uint32_t> p(256 * 384);
        if (fread(p.data(), 4, p.size(), f) != p.size()) break;
        sPictures[turn] = std::move(p);
    }
    fclose(f);
    return true;
}
// The console shows a picture some vertical blanks after the turn that made it, how many depends on the scene. So each one
// is compared with ours of the turns around it; the closest counts and its distance is printed.
static void compare_picture(int turn) {
    enum { KEEP = 8, AFTER = 2 };
    static struct {
        int turn;
        uint32_t p[384][256];
    } own[KEEP];
    static int at;
    auto &now = own[at++ % KEEP];
    now.turn = turn;
    for (int y = 0; y < 384; y++) memcpy(now.p[y], hw_screen[(y < 192) == (hw_top_is_main != 0) ? 0 : 1][y % 192], sizeof now.p[y]);
    auto r = sPictures.find(turn - AFTER);
    if (r == sPictures.end()) return;
    int best = -1, least = 1 << 30, count[2] = {}, x0 = 256, x1 = -1, y0 = 384, y1 = -1, most = 0;
    for (int pass = 0, k = 0; pass < 2; k++) {
        if (k == KEEP) pass++, k = best;
        if (k < 0) break;
        if (k >= at) continue;
        int n = 0;
        for (int y = 0; y < 384; y++)
            for (int x = 0; x < 256; x++) {
                uint32_t a = own[k].p[y][x], b = r->second[y * 256 + x];
                if (((a >> 16 & 255) | (a & 0xff00) | (a & 255) << 16) >> 2 << 2 == b) continue;
                int d = std::max({abs((int) (a >> 2 & 63) - (int) (b >> 18 & 63)), abs((int) (a >> 10 & 63) - (int) (b >> 10 & 63)),
                                  abs((int) (a >> 18 & 63) - (int) (b >> 2 & 63))});
                if (!d) continue;
                n++;
                if (!pass) continue;
                count[y / 192]++;
                most = std::max(most, d);
                x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
            }
        if (pass) break;
        if (n < least || (n == least && own[k].turn > own[best].turn)) least = n, best = k;
    }
    if (best < 0) return;
    printf("picture %d: %d %d pixels differ, scene %d, ours of turn %+d", turn - AFTER, count[0], count[1], state_scene(), own[best].turn - turn + AFTER);
    if (x1 >= 0) printf(", x %d..%d y %d..%d, by up to %d", x0, x1, y0, y1, most);
    printf("\n");
    fflush(stdout);
    if (x1 < 0 || sPictureOut.empty()) return;
    std::string name = sPictureOut + "/" + std::to_string(turn - AFTER);
    if (FILE *f = fopen((name + ".own").c_str(), "wb")) fwrite(own[best].p, 1, sizeof own[best].p, f), fclose(f);
    if (FILE *f = fopen((name + ".ref").c_str(), "wb")) fwrite(r->second.data(), 4, r->second.size(), f), fclose(f);
}

// The wide picture made from the lists: where the DS picture is in the middle, those pixels must be the same.
static int sWideEvery;
static std::string sWideOut;
static void compare_wide(int turn) {
    if (!wide_frame() || !(wide_frame()->flags & WIDE_LEVEL)) return;
    static std::vector<uint32_t> p;
    const WideView v = {wide_wanted, 1, 1, 0, WIDE_SIDES_MIRROR, WIDE_HUD_KEEP, 0};
    p.assign(wide_wanted * 192 + 16, 0);
    wide_compose(p.data(), &v);
    const float at = wide_origin(&v, nullptr, nullptr);
    const int origin = (int) at, early = (int) std::count_if(wide_frame()->object, wide_frame()->object + wide_frame()->object_count, [](const WideObject &o) { return o.id >= 0x40000000; });
    int n = 0;
    for (int y = 0; y < 192; y++)
        for (int x = 0; x < 256; x++) n += ((p[y * wide_wanted + x + origin] ^ hw_screen[0][y][x]) & 0xfcfcfc) != 0;
    printf("wide %d: %d pixels differ, DS picture at %d of %d, early %d\n", turn, n, origin, wide_wanted, early);
    if (sWideOut.empty() || (!n && !early)) return;
    if (FILE *f = fopen((sWideOut + "/" + std::to_string(turn) + ".wide").c_str(), "wb")) fwrite(p.data(), 4, wide_wanted * 192, f), fwrite(hw_screen[0], 4, 256 * 192, f), fclose(f);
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

// PC address -> DS address: memory blocks by offset, functions and variables by name. Unknown numbers stay as they are.
static unsigned ds_address(unsigned pc) {
    if (pc < 0x10000) return pc;
    if (unsigned block = state_ds_address(pc)) return block;
    auto n = sPcNames.upper_bound(pc);
    if (n == sPcNames.begin()) return pc;
    --n;
    if (pc - n->first > 0x4000) return pc;
    auto d = sDsAddress.find(n->second);
    return d == sDsAddress.end() ? pc : d->second + (pc - n->first);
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

// objects.csv and player.bin of a reference folder
struct ReferenceObjects {
    std::map<int, std::vector<std::vector<std::string>>> rows;
};
static bool read_reference_objects(const char *path, ReferenceObjects &r) {
    FILE *f = fopen(path, "r");
    if (!f) return false;
    static char line[1024];
    bool first = true;
    while (fgets(line, sizeof line, f)) {
        if (!first) {
            auto row = split(line);
            r.rows[atoi(row[0].c_str())].push_back(row);
        }
        first = false;
    }
    fclose(f);
    return true;
}
struct ReferencePlayers {
    enum { HEAD = 16, SIZE = 0xbf0 };
    std::vector<uint8_t> data;
    std::map<int, const uint8_t *> rows;
};

struct Difference {
    int turn;
    std::string got, want;
    int count;
};

// TURN: the game counts gElapsedFrames up at the end of each turn, so turn N runs while the counter is N. The console
// waits in some places until an amount of real time has passed. Loading is part of that time there, but takes none here,
// so the PC needs more turns. The turn counter is therefore set at each first scene change to that of the original (new
// save file, opening not skipped).
static void note(std::map<std::string, Difference> &all, const std::string &what, int turn, const std::string &got,
                 const std::string &want) {
    auto &d = all[what];
    if (!d.count++) d.turn = turn, d.got = got, d.want = want;
}

static void compare_objects(const std::vector<std::vector<std::string>> &want, int turn, std::map<std::string, Difference> &all) {
    static StateObject now[2000];
    int n = state_objects(now, 2000);
    if (n != (int) want.size()) note(all, "number of objects", turn, std::to_string(n), std::to_string(want.size()));
    for (int i = 0; i < n && i < (int) want.size(); i++) {
        const StateObject &o = now[i];
        const auto &w = want[i];
        char t[16];
        auto hex = [&t](unsigned v) { return snprintf(t, sizeof t, "%08x", v), std::string(t); };
        std::string who = "object kind " + w[2] + " ";
        if (std::to_string(o.kind) != w[2]) {
            note(all, "object order", turn, std::to_string(o.kind), w[2]);
            return;
        }
        auto check = [&](const char *name, const std::string &got, const std::string &ref) {
            if (got != ref) note(all, who + name, turn, got, ref);
        };
        check("id", std::to_string(o.id), w[1]);
        check("param", hex(o.param), w[3]);
        check("category", std::to_string(o.category), w[4]);
        check("lifecycle", std::to_string(o.lifecycle), w[5]);
        check("address", hex(ds_address((unsigned) (UINT_PTR) o.address)), "0" + w[13]);
        if (o.category < 2) continue;  // other fields lie there
        check("x", std::to_string(o.x), w[6]);
        check("y", std::to_string(o.y), w[7]);
        check("z", std::to_string(o.z), w[8]);
        check("vx", std::to_string(o.vx), w[9]);
        check("vy", std::to_string(o.vy), w[10]);
        check("behavior", std::to_string((int) ds_address(o.behavior)), w[11]);
    }
}

static void compare_player(const uint8_t *want, int turn, std::map<std::string, Difference> &all) {
    unsigned size;
    const uint8_t *now = (const uint8_t *) state_player_memory(0, &size);
    if (!now) return;
    if (size > ReferencePlayers::SIZE) size = ReferencePlayers::SIZE;
    for (unsigned at = 0; at + 4 <= size; at += 4) {
        unsigned a = *(const unsigned *) (now + at), b = *(const unsigned *) (want + ReferencePlayers::HEAD + at);
        if (a == b || ds_address(a) == b) continue;
        if (at == 0x264) continue;  // the slope tile: the original stores what an unset variable happened to hold
        char name[32], got[32], ref[16];
        snprintf(name, sizeof name, "player memory %03x", at);
        snprintf(got, sizeof got, "%08x", ds_address(a));
        snprintf(ref, sizeof ref, "%08x", b);
        note(all, name, turn, got, ref);
    }
}

// For compare_memory.py: blocks of address, size, name[16], data.
static void write_memory(const char *path) {
    FILE *f = fopen(path, "wb");
    if (!f) return;
    auto block = [&](const char *name, const void *data, size_t size) {
        struct {
            unsigned address, size;
            char name[16];
        } head = {(unsigned) (UINT_PTR) data, (unsigned) size, {}};
        strncpy(head.name, name, sizeof head.name - 1);
        fwrite(&head, 1, sizeof head, f);
        fwrite(data, 1, size, f);
    };
    for (int i = 0; i < hw_group_count; i++) {
        const OverlayGroup &g = hw_groups[i];
        char name[16];
        snprintf(name, sizeof name, "data %d", g.id);
        block(name, g.data_begin, g.data_end - g.data_begin);
        snprintf(name, sizeof name, "bss %d", g.id);
        block(name, g.bss_begin, g.bss_end - g.bss_begin);
    }
    block("data own", hw_begin_data_own, hw_end_data_own - hw_begin_data_own);
    block("bss own", hw_begin_bss_own, hw_end_bss_own - hw_begin_bss_own);
    block("arena", hw_main_arena, 0x24fe20);
    block("io", hw_io, sizeof hw_io);
    block("palette", hw_pal, sizeof hw_pal);
    block("vram", hw_vram, sizeof hw_vram);
    block("oam", hw_oam, sizeof hw_oam);
    block("shared", hw_shared, sizeof hw_shared);
    block("save", hw_save, 0x2000);
    fclose(f);
}

static struct {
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
        if (still < 120) continue;
        SuspendThread(sMain);
        CONTEXT c;
        c.ContextFlags = CONTEXT_FULL;
        GetThreadContext(sMain, &c);
        char name[600];
        host_name_of((void *) (UINT_PTR) c.Eip, name, sizeof name);
        fprintf(stderr, "[core %u] line %d: no progress for 2 minutes, at %s\n", hw_frame, hw_line, name);
        for (DWORD *p = (DWORD *) (UINT_PTR) c.Esp, n = 0; n < 400; n++) {
            if (IsBadReadPtr(p + n, 4)) break;
            host_name_of((void *) (UINT_PTR) (p[n] - 1), name, sizeof name);
            if (name[0] != '?' && strchr(name, '(')) fprintf(stderr, "  %08lx %s\n", p[n], name);
        }
        fflush(stderr);
        TerminateProcess(GetCurrentProcess(), 4);
    }
}

extern "C" uint32_t romdata_sum(void);  // sys_romdata.cpp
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
    std::vector<Watch> watches;
    std::vector<Shot> dumps, memories;
    std::vector<Input> puts;
    unsigned beforePicture = 0, beforeState = 0;
    int map[3] = {-1, 0, 0};
    Reference reference, randoms;
    bool firstOfScene = true;
    int from = 0, offset = 0;  // offset: turns before the last restart of the program, where the game counts from 0 again
    std::map<int, int> shifts;
    bool safe = false;
    int sceneAt = -1, sceneKind = 0, optionsAt = -1;
    unsigned options = 0;
    unsigned sceneParam = 0;
    ReferenceObjects objects;
    ReferencePlayers players;
    bool verbose = false, align = true, checkHeaps = false, brief = false;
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
        } else if (a == "--dump") {
            int n = atoi(next());
            dumps.push_back({n, next()});
        } else if (a == "--memory") {
            int n = atoi(next());
            memories.push_back({n, next()});
        } else if (a == "--random-before") {
            beforePicture = atoi(next());
            beforeState = strtoul(next(), nullptr, 16);
        } else if (a == "--pictures") {
            const char *f = next();
            if (!read_pictures(f)) return fprintf(stderr, "cannot read %s\n", f), 1;
            if (i + 1 < argc && argv[i + 1][0] != '-') sPictureOut = next();
        } else if (a == "--wide") {
            wide_wanted = atoi(next()), sWideEvery = atoi(next());
            if (i + 1 < argc && argv[i + 1][0] != '-') sWideOut = next();
        } else if (a == "--put") {
            Input in = {atoi(next()), 0, 0, 0, 0};
            in.x = atoi(next());
            in.y = atoi(next());
            puts.push_back(in);
        } else if (a == "--map") {
            for (int &m : map) m = atoi(next());
        } else if (a == "--shots") {
            every = atoi(next());
            prefix = next();
        } else if (a == "--compare") {
            std::string f = next();
            bool folder = GetFileAttributesA(f.c_str()) != INVALID_FILE_ATTRIBUTES &&
                          (GetFileAttributesA(f.c_str()) & FILE_ATTRIBUTE_DIRECTORY);
            if (!read_reference((folder ? f + "/trace.csv" : f).c_str(), reference))
                return fprintf(stderr, "cannot read %s\n", f.c_str()), 1;
            // Loading another level takes the console a different time: the first row tells when it starts.
            if (!reference.rows.empty() && !reference.rows.count(0)) kSceneStart[3].turn = reference.rows.begin()->first;
            if (folder) {
                read_reference_objects((f + "/objects.csv").c_str(), objects);
                players.data = read_file((f + "/player.bin").c_str());
                const size_t step = ReferencePlayers::HEAD + ReferencePlayers::SIZE;
                for (size_t at = 0; at + step <= players.data.size(); at += step)
                    players.rows[*(const int *) &players.data[at]] = &players.data[at];
            }
        } else if (a == "--puts") {
            safe = true;
            if (FILE *f = fopen(next(), "r")) {
                Input in = {};
                while (fscanf(f, "%d %d %d", &in.from, &in.x, &in.y) == 3) puts.push_back(in);
                fclose(f);
            }
        } else if (a == "--scene") {
            sceneAt = atoi(next()), sceneKind = strtol(next(), nullptr, 16);
            sceneParam = strtoul(next(), nullptr, 16);
        } else if (a == "--levels") {
            int music = atoi(next());
            sound_levels(music, atoi(next()));
        } else if (a == "--options") {
            optionsAt = atoi(next());
            options = 0x10000 | atoi(next()) << 17;
            options |= atoi(next()) << 19;
        } else if (a == "--shift") {
            int at = atoi(next());
            shifts[at] = atoi(next());
        } else if (a == "--randoms") {
            const char *f = next();
            if (!read_reference(f, randoms)) return fprintf(stderr, "cannot read %s\n", f), 1;
        } else if (a == "--symbols") {
            std::string f = next();
            WIN32_FIND_DATAA found;
            HANDLE h = FindFirstFileA((f + "/*").c_str(), &found);
            if (h == INVALID_HANDLE_VALUE) {
                if (!read_symbols(f.c_str())) return fprintf(stderr, "cannot read %s\n", f.c_str()), 1;
                continue;
            }
            FindClose(h);
            for (const char *part : {"", "/itcm", "/dtcm", "/autoload_2", "/autoload_3"}) read_symbols((f + part + "/symbols.txt").c_str());
            for (int n = 0; n < 131; n++) {
                char part[40];
                snprintf(part, sizeof part, "/overlays/ov%03d/symbols.txt", n);
                read_symbols((f + part).c_str());
            }
        } else if (a == "--random") {
            randomTurn = atoi(next());
            randomShared = strtoul(next(), nullptr, 16);
            randomParticle = strtoul(next(), nullptr, 16);
        } else if (a == "--start") {
            int wanted = atoi(next()), at = atoi(next());
            for (auto &k : kSceneStart)
                if (k.scene == wanted) k.turn = at;
        } else if (a == "--level") {
            for (int k = 0; k < 3; k++) hw_level_override[k] = atoi(next());
            for (int k = 3; k < 5; k++)
                if (i + 1 < argc && (isdigit((unsigned char) argv[i + 1][0]) || !strcmp(argv[i + 1], "-1"))) hw_level_override[k] = atoi(next());
        } else if (a == "--trace") tracePath = next();
        else if (a == "--save") savePath = next();
        else if (a == "--wav") wavPath = next(), snd_muted = 0;  // written to the file only, nothing is played
        else if (a == "--watch") watches.push_back({next(), nullptr, 0});
        else if (a == "--no-draw") hw_no_draw = 1;
        else if (a == "--no-align") align = false;
        else if (a == "--boots") boots = atoi(next());
        else if (a == "--verbose") verbose = true;
        else if (a == "--check-heaps") checkHeaps = true;
        else if (a == "--brief") brief = true;
        else return fprintf(stderr, "unknown option %s\n", a.c_str()), 1;
    }
    std::vector<uint8_t> rom = read_file(argv[1]);
    if (rom.empty()) return fprintf(stderr, "cannot read %s\n", argv[1]), 1;
    if (!savePath.empty()) {
        std::vector<uint8_t> save = read_file(savePath.c_str());
        if (!save.empty()) hw_save_set(save.data(), (uint32_t) save.size());
    }
    if (!sDsAddress.empty() || !watches.empty()) read_map();
    for (auto &w : watches) {
        size_t plus = w.name.find('+');
        for (auto &n : sPcNames)
            if (n.second == w.name.substr(0, plus))
                w.address = (const int *) (UINT_PTR) (n.first + (plus == std::string::npos ? 0 : strtoul(&w.name[plus], nullptr, 16)));
        if (!w.address) return fprintf(stderr, "no variable %s\n", w.name.c_str()), 1;
    }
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
        if (romdata_sum() != 0x8efd74ac) return fprintf(stderr, "the pictures from the program part of the ROM are wrong: %08x\n", romdata_sum()), 1;
        int scene = 0;
        bool seen[4] = {};
        if (map[0] >= 0) {
            if ((error = core_start(map[0], map[1], map[2])) != 0) return fprintf(stderr, "core_start failed: %d\n", error), 1;
            seen[0] = true;
        }
        LARGE_INTEGER t0, t1, freq;
        QueryPerformanceFrequency(&freq);
        QueryPerformanceCounter(&t0);
        for (;;) {
            int turn = state_turn() + offset;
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
            for (auto &in : puts) {
                unsigned size;
                int *player = in.from == turn ? (int *) state_player_memory(0, &size) : nullptr;
                if (player && (!safe || (state_scene() == 3))) {
                    player[0x60 / 4] = in.x * 4096, player[0x64 / 4] = -in.y * 4096;
                    if (safe) player[0xd0 / 4] = player[0xd4 / 4] = 0;
                }
            }
            if (safe && state_scene() == 3) {
                unsigned size;
                if (uint8_t *player = (uint8_t *) state_player_memory(0, &size))
                    if (*(int16_t *) (player + 0x79c) < 60) *(int16_t *) (player + 0x79c) = 60;
            }
            if (beforePicture && hw_frame + 1 == beforePicture) state_set_level_random(beforeState, 0);
            auto beat = randoms.rows.find(turn);
            hw_test_seq = nullptr;
            if (beat != randoms.rows.end() && beat->second.size() >= 52) {  // seq0 .. seq3 at the end of the line
                static int32_t v[4];
                for (int c = 0; c < 4; c++) v[c] = atoi(beat->second[beat->second.size() - 4 + c].c_str());
                hw_test_seq = v;
            }
            if (!sPictures.empty()) {  // only the pictures near one of the original have to be drawn
                auto r = sPictures.lower_bound(turn - 4);
                hw_no_draw = r == sPictures.end() || r->first > turn + 3;
            }
            if (turn == sceneAt) state_request_scene(sceneKind, sceneParam);
            if (turn == optionsAt) pad |= options;
            hw_step(pad, x, y);
            if (auto s = shifts.find(turn); s != shifts.end()) {
                state_set_turn(state_turn() + s->second);
                shifts.erase(s);
            }
            if (core_left()) {
                fprintf(stderr, "turn %d: the game has left for the title\n", turn);
                break;
            }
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
            // Minigames restart the console's program, and the game's own count begins again
            if (from && state_turn() + offset + 5 < turn) offset = from;
            if (state_scene() != scene) {
                scene = state_scene();
                int old = turn;
                if (!randoms.rows.empty()) {  // the next time the original comes to this scene
                    align = false;
                    int before = -1;
                    auto r = randoms.rows.upper_bound(from);
                    if (r != randoms.rows.begin()) before = atoi(std::prev(r)->second[3].c_str());
                    for (; r != randoms.rows.end(); ++r) {
                        int kind = atoi(r->second[3].c_str());
                        if (kind == scene && kind != before) {
                            from = turn = r->first;
                            break;
                        }
                        before = kind;
                    }
                    if (r == randoms.rows.end()) printf("turn %d: scene %d, not in the original from here on\n", turn, scene);
                    firstOfScene = true;
                }
                for (int i = 0; i < 4 && align; i++)
                    if (kSceneStart[i].scene == scene && !seen[i]) {
                        seen[i] = true;
                        turn = kSceneStart[i].turn;
                    }
                // The level starts again after a death: go to the next stretch of rows of the reference. The console
                // spent a different number of turns on the card before it, so the clock dependent states come from there.
                if (scene == 3 && lastCompared >= 0 && randoms.rows.empty()) {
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
                if (offset) offset = turn - state_turn();
                else if (turn != old) state_set_turn(turn + 1);
                if (verbose) fprintf(stderr, "[core %u] turn %d: scene %d, now called turn %d\n", hw_frame, old, scene, turn);
            }
            if (state_turn() + offset == before) continue;  // this picture had no turn
            bool waiting = false;  // the console was already in the next scene here
            for (int i = 0; i < 4 && align; i++) waiting |= !seen[i] && turn >= kSceneStart[i].turn;
            if (turn == randomTurn && !waiting) state_set_level_random(randomShared, randomParticle), randomTurn = -1;
            auto numbers = randoms.rows.find(turn);
            if (numbers != randoms.rows.end() && atoi(numbers->second[3].c_str()) == scene && (scene != 3 || firstOfScene)) {
                firstOfScene = false;
                uint32_t v[5];
                for (int c = 0; c < 5; c++) v[c] = strtoul(numbers->second[6 + c].c_str(), nullptr, c == 1 ? 10 : 16);
                if (scene == 3) {
                    int now[64];
                    state_read(now);
                    printf("turn %d: random numbers after loading %08x, original %08x\n", turn, now[5], v[2]);
                }
                state_set_randoms(v);
            }
            for (auto &w : watches)
                if (*w.address != w.last) {
                    fprintf(stderr, "turn %d: %s = %d (0x%x), was 0x%x\n", turn, w.name.c_str(), *w.address, *w.address, w.last);
                    w.last = *w.address;
                }
            int values[64];
            int hasPlayer = state_read(values);
            if (trace) {
                fprintf(trace, "%d,%u", turn, hw_frame);
                for (int i = 0; i < state_column_count; i++)
                    fprintf(trace, ",%s", state_columns[i].player && !hasPlayer ? "" : format_value(state_columns[i].format, values[i]).c_str());
                fputs("\n", trace);
            }
            waiting |= !randoms.rows.empty() && scene != 3;
            waiting |= lastCompared >= 0 && scene != 3 && !reference.rows.count(0);  // rows of the level only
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
            if (!waiting) {
                auto o = objects.rows.find(turn);
                if (o != objects.rows.end()) compare_objects(o->second, turn, differences);
                auto p = players.rows.find(turn);
                if (p != players.rows.end() && hasPlayer) compare_player(p->second, turn, differences);
            }
            for (auto &s : shots)
                if (s.turn == turn && !write_bmp(s.file.c_str())) fprintf(stderr, "cannot write %s\n", s.file.c_str());
            if (!sPictures.empty()) compare_picture(turn);
            if (sWideEvery && turn % sWideEvery == 0) compare_wide(turn);
            for (auto &m : memories)
                if (m.turn == turn) write_memory(m.file.c_str());
            for (auto &d : dumps)
                if (d.turn == turn) {
                    CreateDirectoryA(d.file.c_str(), nullptr);
                    const struct {
                        const char *name;
                        const uint8_t *data;
                        size_t size;
                    } parts[] = {{"io.bin", hw_io, 0x2000}, {"pal.bin", hw_pal, 0x800}, {"oam.bin", hw_oam, 0x800},
                                 {"vram.bin", hw_vram + 0x800000, 0xa4000}, {"map_main_bg.bin", hw_vram, 0x80000},
                                 {"map_sub_bg.bin", hw_vram + 0x200000, 0x20000}, {"map_main_obj.bin", hw_vram + 0x400000, 0x40000},
                                 {"map_sub_obj.bin", hw_vram + 0x600000, 0x20000}, {"vramcnt.bin", hw_io + 0x240, 10}};
                    for (auto &x : parts)
                        if (FILE *f = fopen((d.file + "/" + x.name).c_str(), "wb")) fwrite(x.data, 1, x.size, f), fclose(f);
                }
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
        printf("compared %d turns, %zu values differ\n", compared, order.size());
        for (auto &o : order) {
            auto &d = differences[o.second];
            if (brief && o.second.compare(0, 13, "player memory") == 0) continue;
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
