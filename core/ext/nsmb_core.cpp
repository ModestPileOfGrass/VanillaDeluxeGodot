// Engine classes NsmbCore (the game) and NsmbAdapter (GameCube adapter).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../input/gc_adapter.h"
#include "gd.h"
#include "link_client.h"
#include "link_os.h"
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
    uint32_t inputs;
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

void core_load_rom(void *, const void *const *args, Var &ret) {
    ret = Var::boolean(false);
    if (!game.program[0]) return gd::error("load_rom: call open_core first.");
    const gd::View rom(args[0]);
    // The header holds the game code: A2DE is New Super Mario Bros. (USA).
    if (rom.type != GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY || rom.size < 0x200) return;
    if (memcmp((const uint8_t *) rom.data + 0x0c, "A2DE01", 6) != 0) return;
    game.shown_error = false;
    ret = Var::boolean(link_start(game.program, game.log, (const uint8_t *) rom.data, (size_t) rom.size, game.save, game.save_size,
                                  game.wish.muted));
}

void core_stop(void *, const void *const *, Var &) { link_stop(); }

void core_step(void *, const void *const *args, Var &) {
    if (!link_running()) return;
    LinkInput in = {};
    in.time = link_now();
    in.number = ++game.inputs;
    const gd::View pads(args[0]);
    if (pads.type == GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY)
        for (int i = 0; i < 4 && i < pads.size; i++) {
            uint32_t b = (uint32_t) ((const int32_t *) pads.data)[i] & 0xfff;
            // Opposite directions cannot be pressed together on a DS.
            if ((b & 0x30) == 0x30) b &= ~0x30u;
            if ((b & 0xc0) == 0xc0) b &= ~0xc0u;
            in.pad[i] = b;
        }
    in.touch_x = in.touch_y = -1;
    if (gd::type_of(args[1]) == GDEXTENSION_VARIANT_TYPE_VECTOR2I) {
        int32_t t[2];
        gd::to_vector2i(args[1], t);
        if (t[0] >= 0 && t[0] < SCREEN_W && t[1] >= 0 && t[1] < SCREEN_H) in.touch_x = t[0], in.touch_y = t[1];
    }
    if (!link_step(&in, &game.wish, 1) && !game.shown_error) {
        game.shown_error = true;
        gd::error(link_error());
    }
}

// what: 1 = Classic pictures, 2 = 3D list, 4 = level lists, 8 = test masks, added together. width: DS pixels to prepare, 0 = 256.
void core_set_output(void *, const void *const *args, Var &) {
    game.wish.want = (uint32_t) gd::to_int(args[0]) & 15;
    game.wish.wide_width = (int32_t) gd::to_int(args[1]);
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
    d.set("top_is_main", Var::boolean(!f || f->top_is_main));
    d.set("step_us", Var::real(t.step));
    d.set("step_max_us", Var::real(t.step_max));
    d.set("exchange_us", Var::real(t.exchange));
    d.set("exchange_max_us", Var::real(t.exchange_max));
    ret = d.var();
}

// index: 0 = top screen, 1 = bottom screen. RGBA8, 256 x 192, ready for Image.create_from_data.
void core_get_screen(void *, const void *const *args, Var &ret) {
    const LinkFrame *f = link_frame();
    gd::Packed bytes(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY);
    if (f && f->have & LINK_PICTURES) {
        bytes.resize(SCREEN_W * SCREEN_H * 4);
        const uint32_t *from = &f->picture[gd::to_int(args[0]) ? 1 : 0][0][0];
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

void core_get_lists(void *, const void *const *, Var &ret) {
    const LinkFrame *f = link_frame();
    gd::Dict d;
    for (uint32_t i = 0; f && i < f->array_count && i < LINK_ARRAYS; i++) d.set(f->array[i].name, array_of(f->array[i], f->blob));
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

void core_set_muted(void *, const void *const *args, Var &) { game.wish.muted = gd::to_bool(args[0]); }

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
                             VEC2S = GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY;

const gd::MethodDef core_methods[] = {
    {"open_core", core_open, 2, {STRING, STRING}, BOOL},  // full paths of nsmb_core.exe and of a log file
    {"load_rom", core_load_rom, 1, {BYTES}, BOOL},  // starts the game, or starts it again
    {"stop", core_stop, 0, {}, NIL},                // ends it
    {"set_output", core_set_output, 2, {INT, INT}, NIL},
    {"get_lists", core_get_lists, 0, {}, DICT},
    {"query", core_query, 2, {INT, INTS}, DICT},
    {"step", core_step, 2, {INTS, VEC2I}, NIL},     // touch x below 0 = no touch
    {"get_state", core_get_state, 0, {}, DICT},
    {"get_info", core_get_info, 0, {}, DICT},
    {"get_screen", core_get_screen, 1, {INT}, BYTES},
    {"take_audio", core_take_audio, 1, {INT}, VEC2S},  // 32728.5 per second on a DS
    {"set_muted", core_set_muted, 1, {BOOL}, NIL},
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
