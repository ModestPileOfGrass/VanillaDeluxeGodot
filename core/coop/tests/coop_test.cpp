// Plays the game with scripted buttons for several players, without a window.
//
// coop_test ROM [options]
//   --mode versus|campaign|off   --players N   --view K   --start title|versus|map   --seed HEX
//   --p FILE           buttons of the next player (first --p = player 1 ...). Lines: "[@KIND[#N]] FROM TO BUTTONS"
//                      FROM and TO count steps, both included, from power-on, or with @KIND from the last start of that scene
//                      (3 level, 5 rules, 6 opponent, 9 map, 13 intro card, 10 result), #N = only its N-th start.
//                      BUTTONS: RIGHT+B or TOUCH:x,y. "#" starts a comment
//   --bot MASK          players that run to the right by themselves in levels (1 = player 1, 3 = both)
//   --grab SEED         both players pick each other up and throw all the time. Counts it, and players inside walls
//   --no-carry         rule: nobody can be picked up
//   --mash SEED        all players press random buttons in levels
//   --own-camera, --contact 0|1|2, --separate     rules of the campaign, see coop.h
//   --steps N          stops after N steps (default 600)
//   --shots EVERY PREFIX, --shot STEP FILE     pictures, upper screen first
//   --hash-log FILE    the parts of coop_hash() after every step, for comparing two cores or two runs
//   --log EVERY        prints the players
//   --objects STEP     prints the running objects after that step
//   --verbose          prints scene changes
//   --level W L A      every level start loads this one
//   --save FILE        save memory at the start (never written)
//   --no-draw          skips drawing
//   --watch            fails when a player is held still for ever, nobody plays any more or the clock of the level stands
//   --hold STEP        player 2 is held still from this step on, for ever: the game must let him go
//   --power N          both wear this when the level starts
//   --tour E0,E1,...   goes through all areas of the level by the game's own way through doors, and to the first two again. En is an
//                      entrance of area n. Prints the least free memory of every area
//   --twice            plays everything a second time and compares the complete memory byte by byte
//   --rollback N       after every step beyond 60: goes back N steps and plays them again; the state must be the same
// At the end: one line with coop_hash and the hash of the complete memory.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include "coop.h"
#include "../../deluxe/deluxe.h"
#include "platform.h"
#include "state.h"

struct Input { int kind, nth, from, to; unsigned pad; int x, y; };
extern "C" uint8_t hw_main_arena[];
static std::vector<Input> sInput[COOP_MAX_PLAYERS];

static unsigned sGrabSeed;
static bool read_input(const char *path, std::vector<Input> &out) {
    static const struct { const char *name; unsigned bit; } kNames[] = {
        {"A", PADB_A}, {"B", PADB_B}, {"SELECT", PADB_SELECT}, {"START", PADB_START}, {"RIGHT", PADB_RIGHT},
        {"LEFT", PADB_LEFT}, {"UP", PADB_UP}, {"DOWN", PADB_DOWN}, {"R", PADB_R}, {"L", PADB_L}, {"X", PADB_X}, {"Y", PADB_Y}};
    FILE *f = fopen(path, "r");
    if (!f) return false;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        Input in = {-1, 0, 0, 0, 0, -1, -1};
        char keys[128], *at = line;
        if (line[0] == '#') continue;
        if (*at == '@') {
            in.kind = strtol(at + 1, &at, 10);
            if (*at == '#') in.nth = strtol(at + 1, &at, 10);
        }
        if (sscanf(at, "%d %d %127s", &in.from, &in.to, keys) != 3) continue;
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

static void write_bmp(const char *path) {
    const int w = 256, h = 384;
    FILE *f = fopen(path, "wb");
    if (!f) return;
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
}

static volatile LONG sBeat;
static HANDLE sMain;
static DWORD WINAPI watchdog(void *) {
    for (LONG last = -1, still = 0;;) {
        Sleep(1000);
        still = sBeat == last ? still + 1 : 0;
        last = sBeat;
        if (still < 120) continue;  // seconds. A busy PC may give a test no time for a while
        SuspendThread(sMain);
        CONTEXT c;
        c.ContextFlags = CONTEXT_FULL;
        GetThreadContext(sMain, &c);
        char name[600];
        host_name_of((void *) (UINT_PTR) c.Eip, name, sizeof name);
        fprintf(stderr, "[step %u] no progress for 120 seconds, at %s\n", hw_frame, name);
        int shown = 0;
        for (DWORD *p = (DWORD *) (UINT_PTR) c.Esp, n = 0; n < 600 && shown < 14; n++) {
            if (IsBadReadPtr(p + n, 4)) break;
            host_name_of((void *) (UINT_PTR) (p[n] - 1), name, sizeof name);
            if (name[0] != '?' && strchr(name, '(')) fprintf(stderr, "  %s\n", name), shown++;
        }
        fflush(stderr);
        TerminateProcess(GetCurrentProcess(), 4);
    }
}

// The normal crash report is not reached from every game stack, so this looks first.
static LONG CALLBACK on_crash(EXCEPTION_POINTERS *e) {
    const EXCEPTION_RECORD *r = e->ExceptionRecord;
    if (r->ExceptionCode != EXCEPTION_ACCESS_VIOLATION && r->ExceptionCode != EXCEPTION_ILLEGAL_INSTRUCTION &&
        r->ExceptionCode != EXCEPTION_STACK_OVERFLOW && r->ExceptionCode != EXCEPTION_PRIV_INSTRUCTION) return EXCEPTION_CONTINUE_SEARCH;
    if (state_is_open()) return EXCEPTION_CONTINUE_SEARCH;  // write protected pages
    static int once;
    if (once++) return EXCEPTION_CONTINUE_SEARCH;
    const CONTEXT *c = e->ContextRecord;
    char name[600];
    fprintf(stderr, "[step %u] crash %08lx at %08lx, address %08lx, esp %08lx\n", hw_frame, r->ExceptionCode, c->Eip,
            r->NumberParameters > 1 ? (DWORD) r->ExceptionInformation[1] : 0, c->Esp);
    fflush(stderr);
    host_name_of((void *) (UINT_PTR) c->Eip, name, sizeof name);
    fprintf(stderr, "  %s\n", name);
    DWORD *p = (DWORD *) (UINT_PTR) (c->Esp & ~3u);
    MEMORY_BASIC_INFORMATION m;
    int room = VirtualQuery(p, &m, sizeof m) ? (int) ((BYTE *) m.BaseAddress + m.RegionSize - (BYTE *) p) / 4 : 0;
    for (int n = 0, shown = 0; n < room && shown < 24; n++) {
        if (p[n] < 0x10001000 || p[n] > 0x11000000) continue;
        host_name_of((void *) (UINT_PTR) (p[n] - 1), name, sizeof name);
        if (name[0] != '?' && strchr(name, '(')) fprintf(stderr, "  %s\n", name), shown++;
    }
    fflush(stderr);
    TerminateProcess(GetCurrentProcess(), 3);
    return EXCEPTION_CONTINUE_SEARCH;
}

static struct { int kind, start, count[400]; } sScene;

static unsigned sMash, sBot;
static unsigned next_random(unsigned *r) { return *r = *r * 1664525 + 1013904223, *r >> 8; }

// Only depends on the step, so going back gives the same again.
static unsigned mash(int player, int step) {
    static const unsigned held[] = {PADB_RIGHT, PADB_RIGHT, PADB_RIGHT, PADB_LEFT, PADB_LEFT, PADB_DOWN, PADB_UP, 0};
    unsigned pad = 0, r;
    r = sMash * 7919 + player * 104729 + step / 24, next_random(&r), next_random(&r);
    pad |= held[next_random(&r) & 7];
    if (next_random(&r) & 3) pad |= PADB_Y;
    r = sMash * 6151 + player * 15485863 + step / 9, next_random(&r), next_random(&r);
    if (next_random(&r) % 5 < 2) pad |= PADB_A;
    return pad;
}

static void pads_for(int step, CoopPad *pads) {
    for (int p = 0; p < COOP_MAX_PLAYERS; p++) {
        pads[p] = {0, -1, -1};
        for (auto &in : sInput[p]) {
            int at = step;
            if (in.kind >= 0) {
                if (in.kind != sScene.kind || (in.nth && in.nth != sScene.count[sScene.kind])) continue;
                at = step - sScene.start;
            }
            if (at < in.from || at > in.to) continue;
            pads[p].buttons |= in.pad;
            if (in.x >= 0) pads[p].touch_x = in.x, pads[p].touch_y = in.y;
        }
        if (sBot >> p & 1) pads[p].buttons |= coop_bot(p);
        if (sGrabSeed && sScene.kind == 3) pads[p].buttons |= coop_bot_grab(p, sGrabSeed);
        if (sMash && sScene.kind == 3) pads[p].buttons |= mash(p, step);
    }
}

static bool sFlowers;
static int sFlowersBad;

// The flowers of the Deluxe mode, one every 200 steps after the level began. want: what is worn, and what lies in the box.
static void flowers(int step) {
    static const struct { int drop, worn, box; } kPlan[] = {{EXTRA_ICE, 1, 0}, {EXTRA_PROPELLER, 2, 0}, {EXTRA_PROPELLER, 2, 2}, {EXTRA_ACORN, 3, 2}, {-2, 0, 2}, {-1, 2, 2}, {EXTRA_NONE, 0, 2}};
    static int begun = -1;
    if (sScene.kind != 3) return;
    if (begun < 0) begun = step;
    const int at = step - begun - 100;
    if (at < 0 || at / 200 >= (int) (sizeof kPlan / sizeof *kPlan)) return;
    const auto &q = kPlan[at / 200];
    if (at % 200 == 0) q.drop == -2 ? deluxe_hurt(0) : deluxe_drop(0, q.drop);
    if (at % 200 == 199) {
        const bool ok = deluxe_power(0) == q.worn && deluxe_box(0) == q.box;
        sFlowersBad += !ok;
        printf("flower %d: wears %d, box %d: %s\n", at / 200, deluxe_power(0), deluxe_box(0), ok ? "ok" : "WRONG");
    }
}

extern "C" int coop_bot_hold(int slot);
extern "C" void coop_bot_memory_free(uint32_t out[4]);

// What this program does to the game between two steps. Going back does it again.
struct Outside { int step, what, a, b; };
static std::vector<Outside> sOutside;
static int outside(int step, int what, int a, int b, bool again = false) {
    if (!again) sOutside.push_back({step, what, a, b});
    if (what == 0) return coop_bot_hold(1);
    if (what == 1) coop_bot_power(a);
    else coop_bot_go(a, b);
    return 1;
}

// Doors: 260 steps in every area. The least free memory while it was there.
static std::vector<int> sTour;
static uint32_t sFree[4] = {0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff};
static int sTourAt, sTourSteps, sTourDone;
static void tour_line(const char *what) {
    printf("area %d (now in %d) %s: free %u KB (largest piece %u), for objects %u KB (largest %u)\n", sTourAt % (int) sTour.size(), coop_bot_area(), what, sFree[0] >> 10, sFree[1] >> 10, sFree[2] >> 10, sFree[3] >> 10);
    fflush(stdout);
    for (auto &f : sFree) f = 0xffffffff;
}
static void tour(int step) {
    if (sTour.empty() || sTourDone) return;
    if (state_scene() != 3) {
        if (sTourSteps > 0 && state_scene() == 9) tour_line("left the level"), sTourDone = 1;
        return;
    }
    uint32_t now[4];
    coop_bot_memory_free(now);
    for (int i = 0; i < 4; i++) sFree[i] = now[i] < sFree[i] ? now[i] : sFree[i];
    if (++sTourSteps % 260) return;
    tour_line("ok");
    if (++sTourAt == (int) sTour.size() + 2 || sTour.size() == 1) sTourDone = 2;  // no door leads into its own area
    else outside(step, 2, sTourAt % (int) sTour.size(), sTour[sTourAt % sTour.size()]);
}

static int sWear, sItems[4], sFrozen;

// Counts the new items by kind, and everything that was frozen.
static void watch_extras(int step) {
    static int seen[2][64], at[2];
    int32_t row[64 * 3];
    for (int i = 0, n = deluxe_list(row, 64); i < n; i++) {
        const int what = row[i * 3] - 1, id = row[i * 3 + 1];
        if (what < 0) continue;
        bool known = false;
        for (int k = 0; k < 64; k++) known |= seen[what][k] == id;
        if (known) continue;
        seen[what][at[what]++ & 63] = id;
        if (what == 0) sItems[row[i * 3 + 2] & 3]++;
        else sFrozen++;
        if (what == 0) printf("item %d at step %d\n", row[i * 3 + 2], step);
    }
}

int main(int argc, char **argv) {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    host_install_crash_reports();
    AddVectoredExceptionHandler(1, on_crash);
    hw_fixed_clock = 1;
    snd_muted = 1;
    coop_bot_memory(calloc(1, coop_bot_memory(nullptr)));
    CoopSession session = {COOP_OFF, 2, 0, COOP_START_TITLE, 1, 0};
    auto &r = session.rules;
    int steps = 600, every = 0, files = 0, logEvery = 0, back = 0;
    bool verbose = false, twice = false, watch = false;
    int power = -1, hold = -1;
    int objectsAt = -1;
    std::string prefix, hashPath, savePath;
    std::vector<std::pair<int, std::string>> shots;
    for (int i = 2; i < argc; i++) {
        std::string a = argv[i];
        auto next = [&]() -> const char * { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--mode") {
            std::string m = next();
            session.mode = m == "versus" ? COOP_VERSUS : m == "campaign" ? COOP_CAMPAIGN : COOP_OFF;
        } else if (a == "--start") {
            std::string m = next();
            session.start = m == "versus" ? COOP_START_VERSUS : m == "map" ? COOP_START_MAP : COOP_START_TITLE;
        } else if (a == "--players") session.players = atoi(next());
        else if (a == "--view") session.view = atoi(next());
        else if (a == "--seed") session.seed = strtoul(next(), nullptr, 16);
        else if (a == "--p") {
            const char *f = next();
            if (files >= COOP_MAX_PLAYERS || !read_input(f, sInput[files++])) return fprintf(stderr, "cannot read %s\n", f), 1;
        } else if (a == "--own-camera") r.camera = COOP_CAMERA_OWN;
        else if (a == "--contact") r.contact = atoi(next());
        else if (a == "--separate") r.separate_lives = 1;
        else if (a == "--steps") steps = atoi(next());
        else if (a == "--shots") every = atoi(next()), prefix = next();
        else if (a == "--shot") {
            int n = atoi(next());
            shots.push_back({n, next()});
        } else if (a == "--hash-log") hashPath = next();
        else if (a == "--log") logEvery = atoi(next());
        else if (a == "--verbose") verbose = true;
        else if (a == "--objects") objectsAt = atoi(next());
        else if (a == "--level") for (int k = 0; k < 3; k++) hw_level_override[k] = atoi(next());
        else if (a == "--save") savePath = next();
        else if (a == "--no-draw") hw_no_draw = 1;
        else if (a == "--bot") sBot = atoi(next());
        else if (a == "--mash") sMash = strtoul(next(), nullptr, 0);
        else if (a == "--grab") sGrabSeed = strtoul(next(), nullptr, 0);
        else if (a == "--no-carry") r.no_carry = 1;
        else if (a == "--deluxe") r.deluxe = 1, sWear = atoi(next());  // both wear this ExtraPower, put on again every 5 seconds
        else if (a == "--flowers") r.deluxe = 1, sFlowers = true;  // picks up, swaps, stores, gets hurt, uses the box
        else if (a == "--watch") watch = true;
        else if (a == "--hold") hold = atoi(next());
        else if (a == "--power") power = atoi(next());
        else if (a == "--tour") for (char *w = strtok((char *) next(), ","); w; w = strtok(nullptr, ",")) sTour.push_back(atoi(w));
        else if (a == "--twice") twice = true;
        else if (a == "--rollback") back = atoi(next());
        else return fprintf(stderr, "unknown option %s\n", a.c_str()), 1;
    }
    auto load = [](const char *path) {
        std::vector<uint8_t> d;
        if (FILE *f = fopen(path, "rb")) {
            fseek(f, 0, SEEK_END), d.resize(ftell(f)), fseek(f, 0, SEEK_SET);
            if (fread(d.data(), 1, d.size(), f) != d.size()) d.clear();
            fclose(f);
        }
        return d;
    };
    std::vector<uint8_t> rom = load(argv[1]);
    if (rom.empty()) return fprintf(stderr, "cannot read the ROM\n"), 1;
    if (!savePath.empty()) {
        auto save = load(savePath.c_str());
        hw_save_set(save.data(), (uint32_t) save.size());
    }
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &sMain, 0, FALSE, DUPLICATE_SAME_ACCESS);
    CreateThread(nullptr, 0, watchdog, nullptr, 0, nullptr);
    void *first = nullptr;
    int passes = twice ? 2 : 1, bad = 0;
    std::vector<uint8_t> chip;
    for (int pass = 0; pass < passes; pass++) {
    if (pass) hw_save_set(chip.data(), (uint32_t) chip.size());
    hw_idle_yields = 0, hw_save_writes = 0;
    memset(&sScene, 0, sizeof sScene);
    int e = hw_boot(rom.data(), (uint32_t) rom.size());
    if (!pass) chip.assign(hw_save, hw_save + sizeof hw_save);
    if (e || (e = coop_start(&session))) return fprintf(stderr, "start failed: %d\n", e), 1;
    FILE *log = hashPath.empty() ? nullptr : fopen(hashPath.c_str(), "wb");
    if (back) state_open(back + 2);
    struct Kept { uint32_t save; CoopPad pads[COOP_MAX_PLAYERS]; };
    std::vector<Kept> kept;
    sScene.kind = -1;
    for (int step = 0; step < steps; step++) {
        sBeat++;
        if (r.deluxe) watch_extras(step);
        if (sFlowers) flowers(step);
        CoopPad pads[COOP_MAX_PLAYERS];
        pads_for(step, pads);
        if (back) {
            Kept k;
            k.save = state_save();
            memcpy(k.pads, pads, sizeof pads);
            kept.push_back(k);
            if ((int) kept.size() > back) kept.erase(kept.begin());
        }
        if (sWear && sScene.kind == 3 && step % 300 == 0) deluxe_wear(0, sWear), deluxe_wear(1, sWear);
        coop_step(pads);
        if (back && step > 60 && (int) kept.size() == back) {
            uint64_t want = state_hash();
            void *copy = verbose ? state_copy() : nullptr;
            if (state_load(kept[0].save)) return fprintf(stderr, "state_load failed at step %d\n", step), 1;
            for (int i = 0; i < back; i++) {
                if (i) kept[i].save = state_save();
                int draw = hw_no_draw;
                hw_no_draw = 1;
                if (const int at = step - back + 1 + i; sWear && sScene.kind == 3 && at % 300 == 0) deluxe_wear(0, sWear), deluxe_wear(1, sWear);
                coop_step(kept[i].pads);
                hw_no_draw = draw;
                for (size_t k = i + 1 < back ? sOutside.size() : 0; k > 0 && sOutside[k - 1].step >= step - back + 1 + i;)
                    if (const Outside &o = sOutside[--k]; o.step == step - back + 1 + i) outside(o.step, o.what, o.a, o.b, true);
            }
            if (state_hash() != want && bad++ < 5) {
                static char text[3000];
                if (copy) state_compare(copy, text, sizeof text);
                fprintf(stderr, "step %d: another state after going back %d steps %s\n", step, back, text);
                if (const char *at = copy ? strstr(text, "hw_main_arena+") : nullptr) {  // whose bytes?
                    const uint8_t *place = (const uint8_t *) hw_main_arena + strtoul(at + 14, nullptr, 16);
                    static StateObject o[1000];
                    const StateObject *best = nullptr;
                    for (int i = 0, n = state_objects(o, 1000); i < n; i++)
                        if ((const uint8_t *) o[i].address <= place && (!best || o[i].address > best->address)) best = &o[i];
                    if (best) fprintf(stderr, "  object of kind %d, byte %x\n", best->kind, (unsigned) (place - (const uint8_t *) best->address));
                }
            }
            state_copy_free(copy);
        }
        if (hold >= 0 && step >= hold && outside(step, 0, 0, 0)) printf("step %d: player 2 is held\n", step), hold = -1;
        if (power >= 0 && state_scene() == 13) outside(step, 1, power, 0);
        tour(step);
        if (sTourDone) steps = step < steps - 60 ? step + 60 : steps, sTour.clear();
        coop_bot_check();  // after the comparison: it asks the game for tiles, and the game remembers the last answer
        int kind = state_scene();
        if (kind != sScene.kind) {
            sScene.kind = kind;
            sScene.start = step + 1;
            if (kind < 400) sScene.count[kind]++;
            if (verbose) fprintf(stderr, "step %d (turn %d): scene %d\n", step, state_turn(), kind);
        }
        if (log) {
            fprintf(log, "%d %d", step, kind);
            for (int i = 0; i < COOP_HASH_PARTS; i++) fprintf(log, " %08x", (unsigned) coop_hash_part(i));
            fputs("\n", log);
        }
        if (logEvery && step % logEvery == 0) printf("step %d %s\n", step, hw_state_json());
        if (step == objectsAt) {
            static StateObject o[1000];
            for (int i = 0, n = state_objects(o, 1000); i < n; i++)
                printf("%d kind %d param %x cat %d life %d pos %d %d vel %d %d\n", o[i].id, o[i].kind, o[i].param, o[i].category,
                       o[i].lifecycle, o[i].x, o[i].y, o[i].vx, o[i].vy);
        }
        for (auto &s : shots)
            if (s.first == step) write_bmp(s.second.c_str());
        if (every && step % every == 0) {
            char name[32];
            snprintf(name, sizeof name, "%05d.bmp", step);
            write_bmp((prefix + name).c_str());
        }
    }
    if (log) fclose(log);
    if (!back) state_open(2);
    if (r.deluxe) printf("items: %d fire, %d ice, %d propeller, %d acorn; frozen %d\n", sItems[0], sItems[1], sItems[2], sItems[3], sFrozen);
    printf("end: step %d scene %d coop %016llx state %016llx, %d bad rollbacks\n", steps, state_scene(),
           (unsigned long long) coop_hash(), (unsigned long long) state_hash(), bad);
    if (sGrabSeed) printf("picked up %d, let go %d, in a wall %d (last at %d %d, course step %d)\n", (int) coop_bot_count()->picked, (int) coop_bot_count()->released, (int) coop_bot_count()->walls, (int) coop_bot_count()->x, (int) coop_bot_count()->y, (int) coop_bot_count()->frame);
    if (watch) {  // every level must be able to end: nobody held for ever, and the clock runs
        const CoopGrabCount &n = *coop_bot_count();
        const bool stuck = n.held > 1900 || n.nobody > 900 || n.clock > 2400;
        printf("%s: held %d steps at most, nobody played for %d, clock stood for %d; %d levels, at the end scene %d\n", stuck ? "STUCK" : "ok", (int) n.held, (int) n.nobody, (int) n.clock, sScene.count[3], state_scene());
        bad += stuck;
    }
    if (twice) {
        static char text[4000];
        int n = first ? state_compare(first, text, sizeof text) : 0;
        if (first) printf("second time: %d bytes differ %s\n", n, text), bad += n != 0;
        else first = state_copy();
        state_close();
        hw_shutdown();
    }
    }
    fflush(nullptr);
    TerminateProcess(GetCurrentProcess(), bad ? 3 : 0);
}
