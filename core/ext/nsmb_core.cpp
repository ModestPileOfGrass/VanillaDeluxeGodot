// Engine classes NsmbCore (the game) and NsmbAdapter (GameCube adapter).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../input/fast_input.h"
#include "../input/gc_adapter.h"
#include "../platform/host_save.h"
#include "gd.h"
#include "../hw/snd_out.h"
#include "link_client.h"
#include "link_os.h"
#include "link_show.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

using gd::Var;

namespace {

const int SCREEN_W = 256, SCREEN_H = 192;

// ---------------------------------------------------------------- NsmbCore
// The game itself runs in its own process, see link.h. There is one game at a time, whatever number of objects exist.
struct Game {
    wchar_t program[1024], log[1024];
    uint8_t *save;  // from set_save, given to the game at the next start
    uint32_t save_size;
    LinkWish wish = {LINK_PICTURES, 0, false};
    LinkRun run = LINK_RUN_OFF;
    int show = 2;
    uint32_t seen_step;
    uint32_t inputs;
    int16_t pen[4][2] = {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}};  // where players 2 to 4 touch
    bool shown_error;
} game;

void to_path(const void *text, wchar_t *out) {
    char *utf8 = gd::to_utf8(text);
    MultiByteToWideChar(CP_UTF8, 0, utf8 ? utf8 : "", -1, out, 1024);
    out[1023] = 0;
    for (wchar_t *c = out; *c; c++)
        if (*c == '/') *c = '\\';
    gd::release(utf8);
}

// program: full path of nsmb_core.exe, log: a text file for its messages
void core_open(void *, const void *const *args, Var &ret) {
    to_path(args[0], game.program);
    to_path(args[1], game.log);
    ret = Var::boolean(GetFileAttributesW(game.program) != INVALID_FILE_ATTRIBUTES);
}

// ---- the direct way to the sound card, core/hw/snd_out.h. The sound card's thread takes the sound out of the shared memory
bool sound_open;

void core_open_sound(void *, const void *const *, Var &ret) {  // false: use take_audio
    if (!sound_open) sound_open = snd_out_open(nullptr) == 0;
    if (sound_open) snd_out_source(link_memory() ? link_take_audio : nullptr);
    ret = Var::boolean(sound_open);
}

void core_close_sound(void *, const void *const *, Var &) {
    snd_out_source(nullptr);
    if (sound_open) snd_out_close();
    sound_open = false;
}

void core_sound_volume(void *, const void *const *args, Var &) { snd_out_volume((float) gd::to_int(args[0]) / 1000.0f); }

void core_sound_info(void *, const void *const *, Var &ret) {
    SndOutStats s = {};
    if (sound_open) snd_out_get_stats(&s);
    gd::Dict d;
    d.set("open", Var::boolean(sound_open));
    d.set("rate", Var::integer(s.rate));  // 0 = no device now
    d.set("gaps", Var::integer(s.dry));
    d.set("skipped", Var::integer(s.skipped));
    d.set("devices", Var::integer(s.opened));
    d.set("queue_ms", Var::real(s.queue_ms));
    d.set("card_ms", Var::real(s.device_ms));
    ret = d.var();
}

void classic_forget(void);
void core_load_rom(void *, const void *const *args, Var &ret) {
    snd_out_source(nullptr);  // the shared memory is made anew
    ret = Var::boolean(false);
    if (!game.program[0]) return gd::error("load_rom: call open_core first.");
    const gd::View rom(args[0]);
    // The header holds the game code: A2DE is New Super Mario Bros. (USA).
    if (rom.type != GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY || rom.size < 0x200) return;
    if (memcmp((const uint8_t *) rom.data + 0x0c, "A2DE01", 6) != 0) return;
    game.shown_error = false;
    classic_forget();
    ret = Var::boolean(link_start(game.program, game.log, (const uint8_t *) rom.data, (size_t) rom.size, game.save, game.save_size,
                                  game.wish.muted));
}

void core_stop(void *, const void *const *, Var &) {
    snd_out_source(nullptr);
    game.run = LINK_RUN_OFF;
    fast::stop();
    link_stop();
}

LinkInput input_from(const void *const *args) {
    LinkInput in = {};
    in.time = link_now();
    const gd::View pads(args[0]);
    if (pads.type == GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY)
        for (int i = 0; i < 4 && i < pads.size; i++) {
            uint32_t b = (uint32_t) ((const int32_t *) pads.data)[i] & (i == 0 ? 0xfffff : 0x7fff);  // 12..14: how strong he blows, 16..19: start_options
            // Opposite directions cannot be pressed together on a DS.
            if ((b & 0x30) == 0x30) b &= ~0x30u;
            if ((b & 0xc0) == 0xc0) b &= ~0xc0u;
            in.pad[i] = b;
        }
    memcpy(in.pen, game.pen, sizeof in.pen);
    in.pen[0][0] = in.pen[0][1] = -1;
    if (gd::type_of(args[1]) == GDEXTENSION_VARIANT_TYPE_VECTOR2I) {
        int32_t t[2];
        gd::to_vector2i(args[1], t);
        if (t[0] >= 0 && t[0] < SCREEN_W && t[1] >= 0 && t[1] < SCREEN_H) in.pen[0][0] = (int16_t) t[0], in.pen[0][1] = (int16_t) t[1];
    }
    return in;
}

void core_step(void *, const void *const *args, Var &) {
    if (!link_running() || game.run != LINK_RUN_OFF) return;
    LinkInput in = input_from(args);
    in.number = ++game.inputs;
    if (!link_step(&in, &game.wish, 1) && !game.shown_error) {
        game.shown_error = true;
        gd::error(link_error());
    }
}

// ---------------------------------------------------------------- save files, for menus
// Straight to the world map. file 0..2, character 0 Mario 1 Luigi 2 both, + 16 for the Deluxe mode. After load_rom.
void core_start_file(void *, const void *const *args, Var &ret) {
    const int32_t arg[4] = {(int32_t) gd::to_int(args[0]), (int32_t) gd::to_int(args[1]) & 15, gd::to_bool(args[2]), (int32_t) gd::to_int(args[1]) >> 4};
    bool ok = link_command(LINK_START, arg, 4, &game.wish);
    if (ok && game.run != LINK_RUN_OFF) ok = link_run(game.run, game.show, &game.wish);
    ret = Var::boolean(ok);
}

// The minigames, for 1 to 4 players on this PC. luck: any number, equal numbers give equal matches. After load_rom.
void core_start_minigames(void *, const void *const *args, Var &ret) {
    const int32_t arg[2] = {(int32_t) gd::to_int(args[0]), (int32_t) gd::to_int(args[1])};
    bool ok = link_command(LINK_MINIGAMES, arg, 2, &game.wish);
    if (ok && game.run != LINK_RUN_OFF) ok = link_run(game.run, game.show, &game.wish);
    ret = Var::boolean(ok);
}

// Mario vs. Luigi for two on this PC, each with a view of his own: get_screen 0 and 1 are Mario's, 2 and 3 Luigi's.
void core_start_versus(void *, const void *const *args, Var &ret) {
    const int32_t arg[3] = {2, (int32_t) gd::to_int(args[0]), 1};
    bool ok = link_command(LINK_MINIGAMES, arg, 3, &game.wish);
    if (ok && game.run != LINK_RUN_OFF) ok = link_run(game.run, game.show, &game.wish);
    ret = Var::boolean(ok);
}

// These two only look at the bytes, no game has to run.
void core_save_summary(void *, const void *const *args, Var &ret) {
    static const char *const STATES[] = {"empty", "used", "damaged"};
    const gd::View save(args[0]);
    SaveSummary s = {};
    if (save.type == GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY && save.size > 0)
        save_summary((const uint8_t *) save.data, (uint32_t) save.size, (int) gd::to_int(args[1]), &s);
    gd::Dict d;
    d.set("state", Var::text(STATES[s.state < 0 || s.state > 2 ? 2 : s.state]));
    const struct { const char *name; int value; } list[] = {
        {"world", s.world}, {"lives", s.lives}, {"coins", s.coins}, {"score", s.score}, {"star_coins", s.star_coins},
        {"star_coins_all", s.star_coins_all}, {"power", s.power}, {"finished", s.finished}, {"all_levels", s.all_levels}, {"complete", s.complete}};
    for (const auto &e : list) d.set(e.name, Var::integer(e.value));
    ret = d.var();
}

// A save file of a flash card or an emulator -> the 8 KB for set_save, empty = not a save file of this game.
void core_save_import(void *, const void *const *args, Var &ret) {
    const gd::View file(args[0]);
    gd::Packed out(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY);
    uint8_t save[SAVE_BYTES];
    if (file.type == GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY && file.size > 0 &&
        save_import((const uint8_t *) file.data, (uint32_t) file.size, save) == 0) {
        out.resize(SAVE_BYTES);
        memcpy(out.data(), save, SAVE_BYTES);
    }
    ret = out.var();
}

// ---------------------------------------------------------------- the game on its own clock (link_show.h)
// mode: 0 = off (step() is needed), 1 = run, 2 = hold. show: 0 blend, 1 console timing, 2 run-ahead, 3 one more step.
void core_run(void *, const void *const *args, Var &ret) {
    const int64_t mode = gd::to_int(args[0]);
    game.run = mode == 1 ? LINK_RUN_ON : mode == 2 ? LINK_RUN_HOLD : LINK_RUN_OFF;
    game.show = (int) gd::to_int(args[1]);
    game.seen_step = 0;
    const bool ok = link_run(game.run, game.show, &game.wish);
    if (!ok) game.run = LINK_RUN_OFF;
    if (game.run == LINK_RUN_OFF) fast::stop();
    ret = Var::boolean(ok);
}

// Which devices the controller thread reads by itself: 28 numbers per device, see fast::Device in core/input/fast_input.h.
// focused: the window is in front. Starts the thread at the first call.
void core_set_controls(void *, const void *const *args, Var &) {
    const gd::View list(args[0]);
    static_assert(sizeof(fast::Device) == 28 * 4, "scripts/core/step/fast_controls.gd");
    fast::set_focused(gd::to_bool(args[1]));
    if (list.type == GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY)
        fast::set_devices((const fast::Device *) list.data, (int) (list.size / 28));
    if (game.run != LINK_RUN_OFF) fast::start(link_input);
}

// [looks per second, changes so far, number of the only XInput controller or -1]
void core_control_stats(void *, const void *const *, Var &ret) {
    gd::Packed out(GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY);
    out.resize(3);
    int32_t *d = (int32_t *) out.data();
    const fast::Stats s = fast::stats();
    d[0] = s.looks_per_second, d[1] = (int32_t) s.changes, d[2] = fast::xpad_index();
    ret = out.var();
}

// Online: where to draw everything in this frame, after moment(). usec: since the last drawn frame. 10 numbers per thing:
// id, flags (1 own character, 2 not certain that it is gone: draw it standing still, 4 new), step (draw the pose of this moment),
// x, y, z (DS pixels, y up), and x, y, z of what to add to its place in the present picture, kind. Empty = a game for one.
void core_partner(void *, const void *const *args, Var &ret) {
    gd::Packed out(GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT64_ARRAY);
    const ViewActor *v = nullptr;
    const int n = game.run != LINK_RUN_OFF ? link_partner((double) gd::to_int(args[0]) / 1000, &v) : 0;
    if (n) {
        out.resize(n * 10);
        double *d = (double *) out.data();
        for (int i = 0; i < n; i++, v++, d += 10) {
            const double row[10] = {(double) v->id, (double) v->flags, v->step, v->x / 4096, v->y / 4096, v->z / 4096,
                                    (v->x - v->here[0]) / 4096, (v->y - v->here[1]) / 4096, (v->z - v->here[2]) / 4096, (double) v->to->kind};
            memcpy(d, row, sizeof row);
        }
    }
    ret = out.var();
}

Var array_of(const LinkArray &a, const uint8_t *blob);
// The partner's models as they stood after a step, with the names and columns of get_lists(). Empty = not kept.
void core_partner_lists(void *, const void *const *args, Var &ret) {
    static LinkPast past;
    gd::Dict d;
    if (link_partner_models((uint32_t) gd::to_int(args[0]), &past))
        for (uint32_t i = 0; i < past.arrays && i < LINK_PAST_ARRAYS; i++) d.set(past.array[i].name, array_of(past.array[i], past.blob));
    ret = d.var();
}

// Counters that may be shown now: 6 numbers per player: lives, coins, score, stars, power, 1 = hurt.
void core_partner_results(void *, const void *const *, Var &ret) {
    gd::Packed out(GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY);
    ActorResult r[2];
    link_partner_results(r);
    out.resize(12);
    memcpy(out.data(), r, sizeof r);
    ret = out.var();
}

// The buttons now, once per drawn frame. Only changes are sent. With set_controls: those of the devices that the controller
// thread does not read.
void core_send_input(void *, const void *const *args, Var &) {
    const LinkInput in = input_from(args);
    if (fast::running()) fast::set_other(in.pad, in.pen);
    else link_input(in.pad, in.pen, in.time);
}

// Where players 2 to 4 touch, for the next step or send_input and all after it: x, y of each. x below 0 = no touch.
void core_set_pens(void *, const void *const *args, Var &) {
    memset(game.pen, 0xff, sizeof game.pen);
    const gd::View list(args[0]);
    if (list.type != GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY) return;
    for (int i = 0; i < 3 && i * 2 + 1 < list.size; i++) {
        const int32_t *t = (const int32_t *) list.data + i * 2;
        if (t[0] >= 0 && t[0] < SCREEN_W && t[1] >= 0 && t[1] < SCREEN_H) game.pen[i + 1][0] = (int16_t) t[0], game.pen[i + 1][1] = (int16_t) t[1];
    }
}

// The picture for a moment: offset = microseconds from now. Afterwards get_lists, get_screen and get_state belong to it.
// Returns [fresh, step, share, steps, press age, final step, then id, x, y, z for every object that is still being
// steered]: fresh 1 = another picture than last time; share: draw prev + (now - prev) * share; steps: how many game steps
// have passed since the last call; press age: microseconds since the newest press was read, only in the first frame that
// shows it, else -1; x, y, z: DS pixels, y up, to add to the object's place (id 4294967295 = the camera).
// Empty = no picture (yet), or the game has ended.
void core_moment(void *, const void *const *args, Var &ret) {
    gd::Packed out(GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT64_ARRAY);
    LinkMoment m;
    const int64_t now = link_now(), rate = link_clock_rate();
    if (game.run != LINK_RUN_OFF && link_moment(now + gd::to_int(args[0]) * rate / 1000000, &m)) {
        out.resize(6 + m.steer_count * 4);
        double *d = (double *) out.data();
        const uint32_t step = m.frame->ahead.step;
        d[0] = m.fresh;
        d[1] = step;
        d[2] = m.share;
        d[3] = game.seen_step && step > game.seen_step ? step - game.seen_step : 0;
        d[4] = m.press_time ? (double) (now - m.press_time) * 1e6 / (double) rate : -1;
        d[5] = m.frame->final_step;
        if (step > game.seen_step) game.seen_step = step;
        for (int i = 0; i < m.steer_count; i++) {
            d[6 + i * 4] = m.steer[i].id;
            d[7 + i * 4] = m.steer[i].x / 4096.0;
            d[8 + i * 4] = m.steer[i].y / 4096.0;
            d[9 + i * 4] = m.steer[i].z / 4096.0;
        }
    } else if (link_error()[0] && !game.shown_error) {
        game.shown_error = true;
        gd::error(link_error());
    }
    ret = out.var();
}

// what: 1 = Classic pictures, 2 = 3D list, 4 = level lists, 8 = test masks, added together. width: DS pixels to prepare, 0 = 256.
void core_set_output(void *, const void *const *args, Var &) {
    const LinkWish before = game.wish;
    game.wish.want = (uint32_t) gd::to_int(args[0]) & 31;
    game.wish.wide_width = (int32_t) gd::to_int(args[1]);
    if (game.run != LINK_RUN_OFF && (before.want != game.wish.want || before.wide_width != game.wish.wide_width))
        link_run(game.run, game.show, &game.wish);
}

void core_get_state(void *, const void *const *, Var &ret) {
    const LinkFrame *f = link_frame();
    if (f && f->state[0]) {
        ret = gd::parse_json(f->state);
        if (gd::type_of(ret.b) == GDEXTENSION_VARIANT_TYPE_DICTIONARY) return;
        gd::error("get_state: the core sent text that is not a dictionary.");
    }
    gd::Dict d;
    ret = d.var();
}

void core_get_info(void *, const void *const *, Var &ret) {
    const LinkFrame *f = link_frame();
    const LinkTiming t = link_timing(false);
    gd::Dict d;
    d.set("loaded", Var::boolean(link_memory() != nullptr));
    d.set("running", Var::boolean(link_running()));
    d.set("error", Var::text(link_error()));
    d.set("frame", Var::integer(f ? f->number : 0));
    bool left = false;
    for (uint32_t i = 0; f && i < f->array_count && i < LINK_ARRAYS; i++)
        if (strcmp(f->array[i].name, "core") == 0) left = *(const int32_t *) (f->blob + f->array[i].offset) != 0;
    d.set("left", Var::boolean(left));
    d.set("top_is_main", Var::boolean(!f || f->top_is_main));
    d.set("step_us", Var::real(t.step));
    d.set("step_max_us", Var::real(t.step_max));
    d.set("exchange_us", Var::real(t.exchange));
    d.set("exchange_max_us", Var::real(t.exchange_max));
    ret = d.var();
}

// index: 0 = top screen, 1 = bottom screen. RGBA8, 256 x 192, ready for Image.create_from_data.
// 0 = upper, 1 = lower. Minigames with several consoles on this PC: 2 and 3 are those of player 2, and so on.
void core_get_screen(void *, const void *const *args, Var &ret) {
    const LinkFrame *f = link_frame();
    const int which = (int) gd::to_int(args[0]);
    const uint8_t *other = nullptr;
    if (which > 1 && which < 8 && f) {
        const char name[] = {'c', 'o', 'n', 's', 'o', 'l', 'e', (char) ('1' + which / 2), 0};
        for (uint32_t i = 0; i < f->array_count && !other; i++)
            if (!strcmp(f->array[i].name, name) && f->array[i].count == 2 * SCREEN_W * SCREEN_H * 4) other = f->blob + f->array[i].offset;
    }
    gd::Packed bytes(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY);
    if (f && (which < 2 ? (f->have & LINK_PICTURES) != 0 : other != nullptr)) {
        bytes.resize(SCREEN_W * SCREEN_H * 4);
        const uint32_t *from = other ? (const uint32_t *) other + (which & 1) * SCREEN_W * SCREEN_H : &f->picture[which ? 1 : 0][0][0];
        uint32_t *to = (uint32_t *) bytes.data();
        for (int i = 0; i < SCREEN_W * SCREEN_H; i++) to[i] = from[i] | 0xff000000u;
    }
    ret = bytes.var();
}

// The lists of the last step: {name: packed array}, see host/host_lists.cpp.
Var array_of(const LinkArray &a, const uint8_t *blob) {
    static const GDExtensionVariantType TYPE[LINK_TYPES] = {
        GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY, GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT32_ARRAY,
        GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT64_ARRAY, GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY,
        GDEXTENSION_VARIANT_TYPE_PACKED_INT64_ARRAY, GDEXTENSION_VARIANT_TYPE_STRING};
    static const uint32_t SIZE[LINK_TYPES] = {4, 4, 8, 1, 8, 1};
    if (a.type >= LINK_TYPES) return Var();
    if (a.type == LINK_TEXT) return Var::text((const char *) blob + a.offset);  // ends with 0
    gd::Packed p(TYPE[a.type]);
    if (a.count) {
        p.resize(a.count);
        memcpy(p.data(), blob + a.offset, (size_t) a.count * SIZE[a.type]);
    }
    return p.var();
}

// The Classic picture's backgrounds and atlas, put together from the strips the core sends (classic_new, classic_px). They stay here:
// whoever draws asks with classic_since() for what changed since he asked last.
struct ClassicStore {
    struct Picture { uint8_t *px; int32_t w, h; uint32_t changed[64]; } pic[5];
    uint32_t turn, number;
} classic;

void classic_forget(void) {
    for (auto &p : classic.pic) free(p.px), p = {};
    classic.number = 0, classic.turn++;
}

void classic_take(const LinkFrame *f, uint32_t number) {
    const LinkArray *piece = nullptr, *px = nullptr;
    for (uint32_t i = 0; i < f->array_count && i < LINK_ARRAYS; i++) {
        if (!strcmp(f->array[i].name, "classic_new")) piece = &f->array[i];
        if (!strcmp(f->array[i].name, "classic_px")) px = &f->array[i];
    }
    if (!piece || !px || number == classic.number) return;
    classic.number = number, classic.turn++;
    const uint8_t *from = f->blob + px->offset, *end = from + px->count;
    for (uint32_t i = 0; i + 5 <= piece->count; i += 5) {
        const int32_t *q = (const int32_t *) (f->blob + piece->offset) + i;  // picture, w, h, first line, lines
        if (q[0] < 0 || q[0] > 4 || q[1] < 1 || q[1] > 1024 || q[2] < 1 || q[2] > 1024 || q[3] < 0 || q[4] < 1 || q[3] + q[4] > q[2]) return;
        ClassicStore::Picture &p = classic.pic[q[0]];
        if (p.w != q[1] || p.h != q[2]) {
            free(p.px);
            p.px = (uint8_t *) calloc((size_t) q[1] * q[2], 4), p.w = q[1], p.h = q[2];
            for (uint32_t &c : p.changed) c = classic.turn;
        }
        const size_t size = (size_t) q[1] * q[4] * 4;
        if (!p.px || from + size > end) return;
        memcpy(p.px + (size_t) q[1] * q[3] * 4, from, size), from += size;
        for (int s = q[3] / 16; s * 16 < q[3] + q[4]; s++) p.changed[s] = classic.turn;
    }
}

// classic_since(turn) -> {turn, new: picture, w, h, first line, lines, place in px (per piece), px}. 0 = everything
void core_classic_since(void *, const void *const *args, Var &ret) {
    const uint32_t have = (uint32_t) gd::to_int(args[0]);
    static int32_t piece[5 * 64 * 6];
    int n = 0;
    size_t bytes = 0;
    for (int k = 0; k < 5; k++) {
        const ClassicStore::Picture &p = classic.pic[k];
        bool open = false;
        for (int s = 0; p.px && s * 16 < p.h; s++) {
            const bool now = p.changed[s] > have;
            const int lines = p.h - s * 16 < 16 ? p.h - s * 16 : 16;
            if (now && open) piece[n * 6 - 2] += lines;
            else if (now) {
                const int32_t row[6] = {k, p.w, p.h, s * 16, lines, (int32_t) bytes};
                memcpy(piece + n++ * 6, row, sizeof row);
            }
            if (now) bytes += (size_t) p.w * lines * 4;
            open = now;
        }
    }
    gd::Dict d;
    d.set("turn", Var::integer(classic.turn));
    gd::Packed list(GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY), px(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY);
    if (n) {
        list.resize(n * 6), memcpy(list.data(), piece, (size_t) n * 24);
        px.resize((int64_t) bytes);
        uint8_t *to = (uint8_t *) px.data();
        for (int i = 0; i < n; i++) {
            const int32_t *q = piece + i * 6;
            memcpy(to + q[5], classic.pic[q[0]].px + (size_t) q[1] * q[3] * 4, (size_t) q[1] * q[4] * 4);
        }
    }
    d.set("new", list.var());
    d.set("px", px.var());
    ret = d.var();
}

void core_get_lists(void *, const void *const *, Var &ret) {
    const LinkFrame *f = link_frame();
    gd::Dict d;
    for (uint32_t i = 0; f && i < f->array_count && i < LINK_ARRAYS; i++) {
        if (strcmp(f->array[i].name, "classic_new") && strcmp(f->array[i].name, "classic_px")) d.set(f->array[i].name, array_of(f->array[i], f->blob));
        // Tells the core which pictures have arrived, see Sending in host/host_lists.cpp
        if (strcmp(f->array[i].name, "core") == 0) {
            const uint32_t number = ((const uint32_t *) (f->blob + f->array[i].offset))[1];
            classic_take(f, number);
            link_memory()->lists_seen = number;
        }
    }
    ret = d.var();
}

// what: LINK_ASK_* of link.h. Returns {w, h, data}, empty when there is no answer.
void core_query(void *, const void *const *args, Var &ret) {
    const gd::View list(args[1]);
    gd::Dict d;
    if (list.type == GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY &&
        link_query((uint32_t) gd::to_int(args[0]), (const int32_t *) list.data, (int) list.size)) {
        const LinkMemory *m = link_memory();
        d.set("w", Var::integer(m->reply_w));
        d.set("h", Var::integer(m->reply_h));
        d.set("data", array_of(m->reply, m->reply_blob));
    }
    ret = d.var();
}

// frames below 0 = everything that is ready, about 547 after each step.
void core_take_audio(void *, const void *const *args, Var &ret) {
    static int16_t mixed[LINK_AUDIO][2];
    int64_t frames = gd::to_int(args[0]);
    if (frames > LINK_AUDIO) frames = LINK_AUDIO;
    const int n = link_take_audio(mixed, (int) frames);
    gd::Packed out(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY);
    if (n > 0) {
        out.resize(n);
        float *to = (float *) out.data();
        for (int i = 0; i < n * 2; i++) to[i] = mixed[0][i] * (1.0f / 32768.0f);
    }
    ret = out.var();
}

// ---------------------------------------------------------------- online play, core/net/net_api.h
// 0 = done, 1 = not possible now (the reason is in the status), 2 = unknown, -1 = no game program is running
void core_net_command(void *, const void *const *args, Var &ret) {
    char *line = gd::to_utf8(args[0]);
    int result = -1;
    if (!line || !link_net(line, &result)) result = -1;
    gd::release(line);
    ret = Var::integer(result);
}
void core_net_status(void *, const void *const *, Var &ret) { ret = Var::text(link_net_status()); }

void core_set_muted(void *, const void *const *args, Var &) { game.wish.muted = (game.wish.muted & ~1u) | (gd::to_bool(args[0]) ? 1 : 0); }
// set_sound_levels(music, effects): 0..10
void core_set_sound_levels(void *, const void *const *args, Var &) {
    const int64_t music = gd::to_int(args[0]), effects = gd::to_int(args[1]);
    const uint32_t m = music < 0 ? 10 : music > 10 ? 0 : (uint32_t) (10 - music), e = effects < 0 ? 10 : effects > 10 ? 0 : (uint32_t) (10 - effects);
    game.wish.muted = (game.wish.muted & 1) | m << 8 | e << 16;
}

// Also after a crash: then it is the save data of the last finished step.
void core_get_save(void *, const void *const *, Var &ret) {
    gd::Packed bytes(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY);
    const LinkFrame *f = link_frame();
    if (f && f->save_writes) {
        bytes.resize(LINK_SAVE);
        memcpy(bytes.data(), f->save, LINK_SAVE);
    }
    ret = bytes.var();
}

void core_set_save(void *, const void *const *args, Var &ret) {
    const gd::View bytes(args[0]);
    free(game.save);
    game.save = nullptr;
    game.save_size = 0;
    ret = Var::boolean(false);
    if (bytes.type != GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY || bytes.size <= 0 || bytes.size > LINK_SAVE) return;
    game.save = (uint8_t *) malloc((size_t) bytes.size);
    if (!game.save) return;
    memcpy(game.save, bytes.data, (size_t) bytes.size);
    game.save_size = (uint32_t) bytes.size;
    ret = Var::boolean(true);
}

const GDExtensionVariantType NIL = GDEXTENSION_VARIANT_TYPE_NIL, BOOL = GDEXTENSION_VARIANT_TYPE_BOOL,
                             INT = GDEXTENSION_VARIANT_TYPE_INT, STRING = GDEXTENSION_VARIANT_TYPE_STRING,
                             VEC2I = GDEXTENSION_VARIANT_TYPE_VECTOR2I, DICT = GDEXTENSION_VARIANT_TYPE_DICTIONARY,
                             BYTES = GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY,
                             INTS = GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY,
                             VEC2S = GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY,
                             DOUBLES = GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT64_ARRAY;

const gd::MethodDef core_methods[] = {
    {"open_core", core_open, 2, {STRING, STRING}, BOOL},  // full paths of nsmb_core.exe and of a log file
    {"load_rom", core_load_rom, 1, {BYTES}, BOOL},  // starts the game, or starts it again
    {"stop", core_stop, 0, {}, NIL},                // ends it
    {"set_output", core_set_output, 2, {INT, INT}, NIL},
    {"get_lists", core_get_lists, 0, {}, DICT},
    {"classic_since", core_classic_since, 1, {INT}, DICT},
    {"query", core_query, 2, {INT, INTS}, DICT},
    {"step", core_step, 2, {INTS, VEC2I}, NIL},     // touch x below 0 = no touch
    {"start_file", core_start_file, 3, {INT, INT, BOOL}, BOOL},
    {"start_minigames", core_start_minigames, 2, {INT, INT}, BOOL},
    {"start_versus", core_start_versus, 1, {INT}, BOOL},
    {"save_summary", core_save_summary, 2, {BYTES, INT}, DICT},
    {"save_import", core_save_import, 1, {BYTES}, BYTES},
    {"run", core_run, 2, {INT, INT}, BOOL},
    {"send_input", core_send_input, 2, {INTS, VEC2I}, NIL},
    {"set_pens", core_set_pens, 1, {INTS}, NIL},
    {"partner", core_partner, 1, {INT}, DOUBLES},
    {"partner_lists", core_partner_lists, 1, {INT}, DICT},
    {"partner_results", core_partner_results, 0, {}, INTS},
    {"set_controls", core_set_controls, 2, {INTS, BOOL}, NIL},
    {"control_stats", core_control_stats, 0, {}, INTS},
    {"moment", core_moment, 1, {INT}, DOUBLES},
    {"get_state", core_get_state, 0, {}, DICT},
    {"get_info", core_get_info, 0, {}, DICT},
    {"get_screen", core_get_screen, 1, {INT}, BYTES},
    {"take_audio", core_take_audio, 1, {INT}, VEC2S},  // 32728.5 per second on a DS
    {"net_command", core_net_command, 1, {STRING}, INT},
    {"net_status", core_net_status, 0, {}, STRING},     // text, about 10 times per second a new one
    {"set_muted", core_set_muted, 1, {BOOL}, NIL},
    {"set_sound_levels", core_set_sound_levels, 2, {INT, INT}, NIL},
    {"open_sound", core_open_sound, 0, {}, BOOL},      // after load_rom
    {"close_sound", core_close_sound, 0, {}, NIL},
    {"set_sound_volume", core_sound_volume, 1, {INT}, NIL},  // 0..1000
    {"sound_info", core_sound_info, 0, {}, DICT},
    {"get_save", core_get_save, 0, {}, BYTES},
    {"set_save", core_set_save, 1, {BYTES}, BOOL},  // used at the next load_rom
};

// ---------------------------------------------------------------- NsmbAdapter
gc::Service *service;  // one for the whole program, ended before the extension is unloaded

void adapter_set_enabled(void *, const void *const *args, Var &ret) {
    const bool on = gd::to_bool(args[0]);
    // Automated runs set VD_NO_USB so that they can never touch a real device.
    if (on && GetEnvironmentVariableW(L"VD_NO_USB", nullptr, 0) != 0) {
        ret = Var::boolean(false);
        return;
    }
    if (on || service) {
        if (!service) service = new gc::Service(gc::open_usb);
        service->set_listener(fast::on_adapter);
        service->set_enabled(on);
    }
    ret = Var::boolean(true);
}

void adapter_get_status(void *, const void *const *, Var &ret) {
    static const char *const names[] = {"off", "searching", "busy", "no_driver", "connected"};
    const gc::Status s = service ? service->status() : gc::Status{gc::OFF, 0};
    gd::Dict d;
    d.set("state", Var::text(names[s.state]));
    d.set("reports_per_second", Var::integer(s.reports_per_second));
    ret = d.var();
}

// 4 ports x 8 numbers: type (0 none, 1 wired, 2 wireless), buttons, stick x y, C stick x y, trigger L R.
void adapter_get_pads(void *, const void *const *, Var &ret) {
    gc::Pad pads[4] = {};
    if (service) service->read(pads);
    gd::Packed out(INTS);
    out.resize(32);
    int32_t *to = (int32_t *) out.data();
    for (const gc::Pad &p : pads) {
        *to++ = p.type;
        *to++ = p.buttons;
        for (int16_t a : p.axis) *to++ = a;
    }
    ret = out.var();
}

void adapter_rumble(void *, const void *const *args, Var &) {
    if (service) service->rumble((int) gd::to_int(args[0]), gd::to_bool(args[1]));
}

void adapter_recalibrate(void *, const void *const *args, Var &) {
    if (service) service->recalibrate((int) gd::to_int(args[0]));
}

void adapter_inject(void *, const void *const *args, Var &) {
    const gd::View report(args[0]);
    if (!service) service = new gc::Service(gc::open_usb);  // stays off, so no device is opened
    service->set_listener(fast::on_adapter);
    if (report.type == BYTES && report.size > 0) service->inject((const uint8_t *) report.data, (int) report.size);
}

const gd::MethodDef adapter_methods[] = {
    {"set_enabled", adapter_set_enabled, 1, {BOOL}, BOOL},
    {"get_status", adapter_get_status, 0, {}, DICT},
    {"get_pads", adapter_get_pads, 0, {}, INTS},
    {"rumble", adapter_rumble, 2, {INT, BOOL}, NIL},
    {"recalibrate", adapter_recalibrate, 1, {INT}, NIL},
    {"inject_report", adapter_inject, 1, {BYTES}, NIL},  // tests only
};

// ---------------------------------------------------------------- start and end
void *make_nothing() { return malloc(1); }  // the objects have no data of their own
void free_nothing(void *p) { free(p); }

#define COUNT(a) (int) (sizeof(a) / sizeof *(a))
const gd::ClassDef core_class = {"NsmbCore", make_nothing, free_nothing, core_methods, COUNT(core_methods)};
const gd::ClassDef adapter_class = {"NsmbAdapter", make_nothing, free_nothing, adapter_methods, COUNT(adapter_methods)};

void initialize(void *, GDExtensionInitializationLevel level) {
    if (level != GDEXTENSION_INITIALIZATION_SCENE) return;
    gd::add_class(core_class);
    gd::add_class(adapter_class);
}

void deinitialize(void *, GDExtensionInitializationLevel level) {
    if (level != GDEXTENSION_INITIALIZATION_SCENE) return;
    fast::stop();
    delete service;
    service = nullptr;
    link_stop();
    free(game.save);
    game.save = nullptr;
    gd::remove_class(adapter_class);
    gd::remove_class(core_class);
}

}  // namespace

extern "C" __declspec(dllexport) GDExtensionBool nsmb_core_init(GDExtensionInterfaceGetProcAddress get, GDExtensionClassLibraryPtr lib,
                                                                GDExtensionInitialization *init) {
    if (!gd::init(get, lib)) return 0;
    init->minimum_initialization_level = GDEXTENSION_INITIALIZATION_SCENE;
    init->userdata = nullptr;
    init->initialize = initialize;
    init->deinitialize = deinitialize;
    return 1;
}
