// Measures how long a press takes to be seen, without a window.
//
//   latency_test ROM RECORDING.txt [--random SHARED PARTICLE] [--study] [--response] [--trials N] [--lists]
//
// --study      the game's own delay: at several moments of the recording the game goes on twice from the same saved state,
//              once with a button changed. Tells after how many steps the game's variables differ, and after how many
//              the picture differs.
// --response   time from a press at a random moment to the first displayed frame that shows it, for the console's timing,
//              for blending the last two pictures and for the run-ahead (platform/ahead.h), at several display rates.
//              The clock is made up, but the time the core needs is the real time measured on this PC.
// --lists      also makes the draw list of every shown step, as the Deluxe graphics need it
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#define main core_test_main
#include "core_test.cpp"
#undef main
#include <math.h>
#include "../hw/gfx3d.h"
#include "ahead.h"
#include "state.h"

static std::vector<Input> sInputs;
static int sTrials = 200, sLists;

static unsigned pad_at(int turn) {
    unsigned pad = 0;
    for (auto &in : sInputs)
        if (turn >= in.from && turn <= in.to) pad |= in.pad;
    return pad;
}

static double real_us(void) {
    static LARGE_INTEGER rate;
    LARGE_INTEGER t;
    if (!rate.QuadPart) QueryPerformanceFrequency(&rate);
    QueryPerformanceCounter(&t);
    return t.QuadPart * 1e6 / rate.QuadPart;
}

struct Spot {
    int x, y, animation;
    bool there;
};
static Spot player_spot(void) {
    int v[64];
    Spot s = {0, 0, 0, state_read(v) != 0};
    if (!s.there) return s;
    for (int i = 0; i < state_column_count; i++) {
        if (!strcmp(state_columns[i].name, "x")) s.x = v[i];
        if (!strcmp(state_columns[i].name, "y")) s.y = v[i];
        if (!strcmp(state_columns[i].name, "animation")) s.animation = v[i];
    }
    return s;
}

static int different_pixels(const std::vector<uint32_t> &a, const std::vector<uint32_t> &b) {
    int n = 0;
    for (size_t i = 0; i < a.size(); i++) n += a[i] != b[i];
    return n;
}

// ---------------------------------------------------------------- the game's own delay
static const struct Case {
    const char *name;
    int turn;            // of recording 11_goal, or any later one with the same start
    unsigned on, off;    // buttons added and removed
} kCases[] = {
    {"title: Start", 900, PADB_START, 0},
    {"map: right", 2600, PADB_RIGHT, 0},
};

// Like core_test: at the first change to a scene the turn counter gets the number it had on the console
static void play_to(int turn) {
    static int scene;
    static bool seen[4];
    while (state_turn() < turn) {
        hw_step(pad_at(state_turn()), -1, -1);
        if (state_scene() == scene) continue;
        scene = state_scene();
        for (int i = 0; i < 4; i++)
            if (kSceneStart[i].scene == scene && !seen[i]) seen[i] = true, state_set_turn(kSceneStart[i].turn + 1);
    }
}

static void study_one(const char *name, unsigned pad, unsigned other) {
    enum { STEPS = 10 };
    std::vector<uint32_t> picture[STEPS];
    uint32_t sum[STEPS];
    Spot spot[STEPS];
    hw_no_draw = 0;
    const uint32_t here = state_save();
    for (int i = 0; i < STEPS; i++) {
        hw_step(pad, -1, -1);
        picture[i].assign(&hw_screen[0][0][0], &hw_screen[0][0][0] + 2 * 192 * 256);
        sum[i] = state_checksum();
        spot[i] = player_spot();
    }
    state_load(here);
    int game = 0, shown = 0, moved = 0, pixels = 0, pose = 0;
    for (int i = 0; i < STEPS; i++) {
        hw_step(other, -1, -1);
        const std::vector<uint32_t> now(&hw_screen[0][0][0], &hw_screen[0][0][0] + 2 * 192 * 256);
        const int n = different_pixels(now, picture[i]);
        const Spot s = player_spot();
        if (!game && state_checksum() != sum[i]) game = i + 1;
        if (!moved && s.there && (s.x != spot[i].x || s.y != spot[i].y)) moved = i + 1;
        if (!pose && s.there && s.animation != spot[i].animation) pose = i + 1;
        if (!shown && n) shown = i + 1, pixels = n;
    }
    hw_no_draw = 1;
    state_load(here);
    auto t = [](int n) { return n ? std::to_string(n) : std::string("-"); };
    printf("  %-28s game %2s   animation %2s   place %2s   picture %2s  (%d pixels)\n", name, t(game).c_str(), t(pose).c_str(), t(moved).c_str(),
           t(shown).c_str(), pixels);
}

// Goes to a standing Mario and keeps the state as bytes
static std::vector<uint8_t> sStanding, sWalking, sJumping;
static std::vector<uint8_t> bytes_now(void) {
    std::vector<uint8_t> b(state_export(nullptr, 0));
    b.resize(state_export(b.data(), b.size()));
    return b;
}
static void back_to(const std::vector<uint8_t> &b) {
    if (state_import(b.data(), b.size())) printf("import failed\n"), exit(8);
}
static void prepare_level(void) {
    play_to(2990);
    for (int i = 0; i < 80; i++) hw_step(0, -1, -1);
    sStanding = bytes_now();
    for (int i = 0; i < 40; i++) hw_step(PADB_RIGHT, -1, -1);
    sWalking = bytes_now();
    for (int i = 0; i < 12; i++) hw_step(PADB_RIGHT | PADB_A, -1, -1);
    sJumping = bytes_now();
    back_to(sStanding);
}

static void study_level(void) {
    const struct {
        const char *name;
        const std::vector<uint8_t> *from;
        unsigned pad, other;
    } list[] = {
        {"standing: jump (A)", &sStanding, 0, PADB_A},         {"standing: jump (B)", &sStanding, 0, PADB_B},
        {"standing: walk right", &sStanding, 0, PADB_RIGHT},   {"standing: walk left", &sStanding, 0, PADB_LEFT},
        {"standing: duck", &sStanding, 0, PADB_DOWN},          {"standing: pause", &sStanding, 0, PADB_START},
        {"walking: jump", &sWalking, PADB_RIGHT, PADB_RIGHT | PADB_A}, {"walking: stop", &sWalking, PADB_RIGHT, 0},
        {"walking: turn", &sWalking, PADB_RIGHT, PADB_LEFT},   {"walking: run", &sWalking, PADB_RIGHT, PADB_RIGHT | PADB_Y},
        {"in the air: let go of A", &sJumping, PADB_RIGHT | PADB_A, PADB_RIGHT},
        {"in the air: steer back", &sJumping, PADB_RIGHT | PADB_A, PADB_LEFT | PADB_A},
        {"in the air: ground pound", &sJumping, PADB_RIGHT | PADB_A, PADB_DOWN | PADB_A},
    };
    for (const auto &c : list) {
        back_to(*c.from);
        for (int i = 0; i < 4; i++) hw_step(c.pad, -1, -1);  // the picture is complete again
        study_one(c.name, c.pad, c.other);
    }
}

// ---------------------------------------------------------------- from the press to the displayed frame
static const int64_t RATE = 10000000;
struct Place2 { double x, y; };
static Place2 sAfter[AHEAD_RING];   // player after the newest run of each step
static void note(uint32_t step, int shown) {
    const Spot s = player_spot();
    sAfter[step % AHEAD_RING] = {s.x / 4096.0, s.y / 4096.0};
    if (sLists && shown) gfx3d_draw_list();
}

enum Way { CONSOLE, BLEND, AHEAD_2, AHEAD_3, WAYS };
static const char *const kWay[WAYS] = {"console timing", "blend of 2 pictures", "run-ahead", "run-ahead + 1 step"};
static int show_of(Way w) { return w == CONSOLE ? 1 : w == BLEND ? 0 : w == AHEAD_2 ? 2 : 3; }

struct Published {      // what the display side has at one moment
    AheadPicture picture;
    bool made;
    Place2 a, b;
};
struct Trial { double first_ms, most_px, usual_px; };

static uint32_t player_id(void) {
    static StateObject o[256];
    const int n = state_objects(o, 256);
    for (int i = 0; i < n; i++)
        if (o[i].kind == 21) return (uint32_t) o[i].id;
    return 0;
}

static Published take(uint32_t step) {
    Published p = {};
    const AheadPicture *q = ahead_picture(step);
    p.picture.step = step;
    if (!q) return p;
    p.picture = *q, p.made = true;
    p.a = sAfter[(step - 2) % AHEAD_RING], p.b = sAfter[(step - 1) % AHEAD_RING];
    return p;
}

// Plays from `from` with buttons `pad` that change to `other` at a random moment. Returns the time to the first displayed
// frame where the player is `limit` DS pixels away from where he would be without the press.
static Trial one_trial(const std::vector<uint8_t> &from, unsigned pad, unsigned other, Way way, int fps, bool steer, double limit) {
    static std::vector<Place2> plain;      // places after each step without the press
    static const std::vector<uint8_t> *plain_of;
    static unsigned plain_pad;
    enum { BEFORE = 6, AFTER = 24 };
    if (plain_of != &from || plain_pad != pad) {
        plain_of = &from, plain_pad = pad;
        back_to(from);
        plain.clear();
        Spot s = player_spot();
        plain.push_back({s.x / 4096.0, s.y / 4096.0});
        for (int i = 0; i < BEFORE + AFTER + 6; i++) {
            hw_step(pad, -1, -1);
            s = player_spot();
            plain.push_back({s.x / 4096.0, s.y / 4096.0});
        }
    }
    back_to(from);
    const uint32_t id = player_id(), first = hw_frame;
    for (int i = 0; i < 4; i++) sAfter[(first - (unsigned) i) % AHEAD_RING] = plain[0];
    AheadConfig c = {};
    c.rate = RATE;
    c.show = show_of(way);
    c.local = 1;
    c.after = note;
    int64_t now = RATE;
    ahead_stamp(0, 0, -1, -1, 1);
    ahead_start(&c, now + RATE / 60);
    ahead_stamp(0, pad, -1, -1, now);
    const int64_t press = ahead_step_time(first + BEFORE) + (int64_t) ((rand() + 0.5) / (RAND_MAX + 1.0) * RATE / 60);
    const int64_t seen = press + (int64_t) ((rand() + 0.5) / (RAND_MAX + 1.0) * RATE / 1000);  // read 1000 times per second
    const double frame = (double) RATE / fps;
    double picture = now + (rand() + 0.5) / (RAND_MAX + 1.0) * frame;
    const int64_t end = ahead_step_time(first + BEFORE + AFTER);
    bool pressed = false;
    std::vector<Published> have, old;      // what is published now, and before the work that is going on
    int64_t old_until = 0;
    Trial r = {-1, 0, 0};
    static AheadView view;
    memset(&view, 0, sizeof view);
    Place2 before = {0, 0};
    bool any = false;
    auto lookup = [&](const std::vector<Published> &v, uint32_t step) -> const Published * {
        for (const Published &p : v)
            if (p.picture.step == step && p.made) return &p;
        return nullptr;
    };
    auto display = [&](double t) {
        const std::vector<Published> &v = t < old_until ? old : have;
        const uint32_t step = ahead_shown_step((int64_t) t);
        const Published *p = lookup(v, step);
        if (!p) p = lookup(v, step - 1);   // late: the last picture stays
        if (!p) return;
        double share = way == CONSOLE ? 0 : 1, sx = 0, sy = 0;  // console: a picture stays until the next one
        if (way != CONSOLE) {
            AheadSteer out[AHEAD_STEER];
            int count = 0;
            share = ahead_view(&view, &p->picture, (int64_t) t, (int64_t) frame, RATE, out, &count);
            for (int i = 0; i < count && steer; i++)
                if (out[i].id == id) sx = out[i].x / 4096.0, sy = out[i].y / 4096.0;
        }
        const Place2 at = {p->a.x + (p->b.x - p->a.x) * share + sx, p->a.y + (p->b.y - p->a.y) * share + sy};
        // Where he would be without the press
        const size_t i = p->picture.step - 2 - first, n = plain.size() - 1;
        const Place2 a = plain[std::min(i, n)], b = plain[std::min(i + 1, n)];
        const double dx = at.x - (a.x + (b.x - a.x) * share), dy = at.y - (a.y + (b.y - a.y) * share);
        if (pressed && t >= press && r.first_ms < 0 && hypot(dx, dy) >= limit) r.first_ms = (t - press) * 1000 / RATE;
        if (any) {
            const double move = hypot(at.x - before.x, at.y - before.y);
            if (t >= press) r.most_px = std::max(r.most_px, move);
            else r.usual_px = std::max(r.usual_px, move);
        }
        before = at, any = true;
    };
    while (now < end) {
        // Everything that is due now
        if (!pressed && now >= seen) {
            pressed = true;
            ahead_stamp(0, other, -1, -1, seen);
        }
        const double t = real_us();
        const int did = ahead_work(now);
        const int64_t took = (int64_t) ((real_us() - t) * RATE / 1e6);
        if (did & (AHEAD_NEW_PICTURE | AHEAD_DID_RUN)) {
            // Frames drawn during the work still see the old pictures
            const std::vector<Published> last = have;
            have.clear();
            const uint32_t shown = ahead_shown_step(now);
            for (uint32_t k = shown - 1; k <= shown + 1; k++) {
                Published p = take(k);
                const Published *o = lookup(last, k);
                if (!p.made && o) p = *o;
                if (p.made) have.push_back(p);
            }
            old = last;
            old_until = now + took;
            while (picture < (double) (now + took)) display(picture), picture += frame;
            now += took;
            continue;
        }
        int64_t next = ahead_next_time();
        if (!pressed && seen < next) next = seen;
        if (next <= now) next = now + 1;
        while (picture < (double) next) display(picture), picture += frame;
        now = next;
    }
    ahead_stop();
    return r;
}

static void response(void) {
    const struct {
        const char *name;
        const std::vector<uint8_t> *from;
        unsigned pad, other;
    } list[] = {{"jump while standing", &sStanding, 0, PADB_A}, {"jump while walking", &sWalking, PADB_RIGHT, PADB_RIGHT | PADB_A},
                {"turn while walking", &sWalking, PADB_RIGHT, PADB_LEFT}, {"let go of A in the air", &sJumping, PADB_RIGHT | PADB_A, PADB_RIGHT}};
    const int rates[] = {60, 144, 240, 1000};
    for (const auto &c : list) {
        printf("%s: milliseconds from the press to the first frame that shows it (median, average, 95%%), and the largest move in one frame\n", c.name);
        for (int fps : rates)
            for (int w = 0; w < WAYS; w++) {
                srand(1);
                std::vector<double> ms;
                double most = 0, usual = 0, sum = 0;
                int lost = 0;
                for (int i = 0; i < sTrials; i++) {
                    const Trial t = one_trial(*c.from, c.pad, c.other, (Way) w, fps, true, 0.25);
                    if (t.first_ms < 0) {
                        lost++;
                        continue;
                    }
                    ms.push_back(t.first_ms);
                    sum += t.first_ms;
                    most = std::max(most, t.most_px), usual = std::max(usual, t.usual_px);
                }
                std::sort(ms.begin(), ms.end());
                if (ms.empty()) continue;
                printf("  %4d fps  %-20s %6.1f %6.1f %6.1f   largest move %.2f px (before the press %.2f)%s\n", fps, kWay[w], ms[ms.size() / 2],
                       sum / ms.size(), ms[ms.size() * 95 / 100], most, usual, lost ? " some never seen" : "");
            }
    }
    AheadStats s;
    ahead_get_stats(&s);
    printf("a step takes %.0f us, a press is in the finished picture after %.0f us of work\n", s.run_us, s.react_us);
}

int main(int argc, char **argv) {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    host_install_crash_reports();
    if (argc < 3) return fprintf(stderr, "usage: latency_test ROM RECORDING.txt [--study] [--response]\n"), 1;
    std::vector<uint8_t> rom = read_file(argv[1]);
    if (rom.empty() || !read_input(argv[2], sInputs)) return fprintf(stderr, "cannot read the ROM or the recording\n"), 1;
    bool do_study = false, do_response = false;
    for (int i = 3; i < argc; i++) {
        const std::string a = argv[i];
        if (a == "--study") do_study = true;
        else if (a == "--response") do_response = true;
        else if (a == "--trials" && i + 1 < argc) sTrials = atoi(argv[++i]);
        else if (a == "--lists") sLists = 1;
    }
    hw_fixed_clock = 1;
    snd_muted = 1;
    hw_no_draw = 1;
    if (hw_boot(rom.data(), (uint32_t) rom.size())) return fprintf(stderr, "the game does not start\n"), 1;
    state_open(16);
    if (sLists) gfx3d_list_enable(1);
    if (do_study) {
        printf("The game's own delay. 1 = the step that got the new buttons. Picture n = made by step n, on the screen until step n + 1.\n");
        for (const Case &c : kCases) {
                        play_to(c.turn);
            const unsigned pad = pad_at(state_turn());
            study_one(c.name, pad, (pad & ~c.off) | c.on);
        }
    }
    prepare_level();
    if (do_study) study_level();
    if (do_response) response();
    state_close();
    hw_shutdown();
    return 0;
}
