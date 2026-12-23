// Engine classes NsmbCore (the game) and NsmbAdapter (GameCube adapter).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../input/gc_adapter.h"
#include "core_api.h"
#include "gd.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

using gd::Var;

namespace {

const int SCREEN_W = 256, SCREEN_H = 192, MAX_AUDIO = 8192;

// ---------------------------------------------------------------- NsmbCore
// The original code keeps everything in globals, so there is one game at a time, whatever number of objects exist.
struct Game {
    HMODULE dll;
    wchar_t path[1024];
    CoreApi api;
    bool running;
    uint8_t *rom;  // the game reads its files from here while it runs
    uint32_t rom_size;
    uint8_t *save;  // from set_save, given to the core at the next start
    uint32_t save_size;
} game;

void unload() {
    game.running = false;
    if (!game.dll) return;
    if (game.api.hw_shutdown) game.api.hw_shutdown();
    FreeLibrary(game.dll);
    game.dll = nullptr;
    memset(&game.api, 0, sizeof game.api);
}

// hw_ptr() in hw.h takes addresses that begin with 04 to 07 (and 027ff) for DS hardware. If Windows put a stack or a
// buffer of the core there, a normal pointer would be misread. Whatever is still free in those ranges is reserved, which
// uses no memory, so nothing of the core can land there.
void reserve_ds_addresses() {
    static bool done;
    if (done) return;
    done = true;
    const struct { uintptr_t from, to; } ranges[] = {{0x027f0000, 0x02800000}, {0x04000000, 0x08000000}};
    for (const auto &r : ranges) {
        uintptr_t at = r.from;
        while (at < r.to) {
            MEMORY_BASIC_INFORMATION m;
            if (!VirtualQuery((void *) at, &m, sizeof m)) break;
            uintptr_t end = (uintptr_t) m.BaseAddress + m.RegionSize;
            if (end > r.to) end = r.to;
            if (m.State == MEM_FREE) VirtualAlloc((void *) at, end - at, MEM_RESERVE, PAGE_NOACCESS);
            at = (end + 0xffff) & ~(uintptr_t) 0xffff;  // reservations start at multiples of 64 KB
        }
    }
}

bool load() {
    unload();
    reserve_ds_addresses();
    game.dll = LoadLibraryExW(game.path, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!game.dll) {
        char text[96];
        snprintf(text, sizeof text, "The core DLL could not be loaded (Windows error %lu).", GetLastError());
        gd::error(text);
        return false;
    }
    CoreApi &a = game.api;
    const struct { const char *name; void **slot; bool required; } list[] = {
        {"hw_boot", (void **) &a.hw_boot, true},
        {"hw_step", (void **) &a.hw_step, true},
        {"snd_mix", (void **) &a.snd_mix, true},
        {"snd_ready", (void **) &a.snd_ready, true},
        {"hw_frame", (void **) &a.hw_frame, true},
        {"hw_screen", (void **) &a.hw_screen, true},
        {"hw_top_is_main", (void **) &a.hw_top_is_main, true},
        {"snd_muted", (void **) &a.snd_muted, true},
        {"hw_state_json", (void **) &a.hw_state_json, false},
        {"hw_save_get", (void **) &a.hw_save_get, false},
        {"hw_save_set", (void **) &a.hw_save_set, false},
        {"hw_shutdown", (void **) &a.hw_shutdown, false},
    };
    for (const auto &f : list) {
        *f.slot = (void *) GetProcAddress(game.dll, f.name);
        if (!*f.slot && f.required) {
            char text[96];
            snprintf(text, sizeof text, "The core DLL has no %s.", f.name);
            gd::error(text);
            unload();
            return false;
        }
    }
    return true;
}

bool keep(uint8_t **to, uint32_t *to_size, const gd::View &from) {
    free(*to);
    *to = nullptr;
    *to_size = 0;
    if (from.size <= 0 || from.size > 0x20000000) return false;
    *to = (uint8_t *) malloc((size_t) from.size);
    if (!*to) return false;
    memcpy(*to, from.data, (size_t) from.size);
    *to_size = (uint32_t) from.size;
    return true;
}

void core_open(void *, const void *const *args, Var &ret) {
    char *utf8 = gd::to_utf8(args[0]);
    MultiByteToWideChar(CP_UTF8, 0, utf8 ? utf8 : "", -1, game.path, 1024);
    game.path[1023] = 0;
    for (wchar_t *c = game.path; *c; c++)
        if (*c == '/') *c = '\\';
    gd::release(utf8);
    ret = Var::boolean(load());
}

void core_load_rom(void *, const void *const *args, Var &ret) {
    ret = Var::boolean(false);
    if (!game.path[0]) return gd::error("load_rom: call open_core first.");
    const gd::View rom(args[0]);
    // The header holds the game code: A2DE is New Super Mario Bros. (USA). Byte 0x1e is the revision.
    if (rom.type != GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY || rom.size < 0x200) return;
    if (memcmp((const uint8_t *) rom.data + 0x0c, "A2DE01", 6) != 0) return;
    if ((game.running || !game.dll) && !load()) return;  // a new start needs fresh memory
    if (!keep(&game.rom, &game.rom_size, rom)) return;
    if (game.save && game.api.hw_save_set && game.api.hw_save_set(game.save, game.save_size) != 0)
        gd::error("load_rom: the core did not accept the save data.");
    const int result = game.api.hw_boot(game.rom, game.rom_size);
    game.running = result == 0;
    ret = Var::boolean(game.running);
}

void core_step(void *, const void *const *args, Var &) {
    if (!game.running) return;
    const gd::View pads(args[0]);
    // The original solo game has one set of buttons. The other players' pads are used once co-op exists in the core.
    const uint32_t bits = pads.type == GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY && pads.size > 0
                              ? (uint32_t) ((const int32_t *) pads.data)[0] : 0;
    int32_t touch[2] = {-1, -1};
    if (gd::type_of(args[1]) == GDEXTENSION_VARIANT_TYPE_VECTOR2I) gd::to_vector2i(args[1], touch);
    if (touch[0] < 0 || touch[0] >= SCREEN_W || touch[1] < 0 || touch[1] >= SCREEN_H) touch[0] = touch[1] = -1;
    // Opposite directions cannot be pressed together on a DS.
    uint32_t b = bits & 0xfff;
    if ((b & 0x30) == 0x30) b &= ~0x30u;
    if ((b & 0xc0) == 0xc0) b &= ~0xc0u;
    game.api.hw_step(b, touch[0], touch[1]);
}

void core_get_state(void *, const void *const *, Var &ret) {
    if (game.running && game.api.hw_state_json) {
        ret = gd::parse_json(game.api.hw_state_json());
        if (gd::type_of(ret.b) == GDEXTENSION_VARIANT_TYPE_DICTIONARY) return;
        gd::error("get_state: the core sent text that is not a dictionary.");
    }
    gd::Dict d;
    ret = d.var();
}

void core_get_info(void *, const void *const *, Var &ret) {
    gd::Dict d;
    d.set("loaded", Var::boolean(game.dll != nullptr));
    d.set("running", Var::boolean(game.running));
    d.set("frame", Var::integer(game.dll ? *game.api.hw_frame : 0));
    d.set("top_is_main", Var::boolean(!game.dll || *game.api.hw_top_is_main != 0));
    d.set("has_state", Var::boolean(game.api.hw_state_json != nullptr));
    d.set("has_save", Var::boolean(game.api.hw_save_get != nullptr));
    ret = d.var();
}

// index: 0 = top screen, 1 = bottom screen. RGBA8, 256 x 192, ready for Image.create_from_data.
void core_get_screen(void *, const void *const *args, Var &ret) {
    const int index = gd::to_int(args[0]) ? 1 : 0;
    gd::Packed bytes(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY);
    if (game.dll) {
        bytes.resize(SCREEN_W * SCREEN_H * 4);
        const int engine = *game.api.hw_top_is_main ? index : 1 - index;
        const uint32_t *from = game.api.hw_screen + engine * SCREEN_W * SCREEN_H;
        uint32_t *to = (uint32_t *) bytes.data();
        for (int i = 0; i < SCREEN_W * SCREEN_H; i++) to[i] = from[i] | 0xff000000u;
    }
    ret = bytes.var();
}

// frames below 0 = everything that is ready, about 547 after each step.
void core_take_audio(void *, const void *const *args, Var &ret) {
    static int16_t mixed[MAX_AUDIO * 2];
    int64_t frames = gd::to_int(args[0]);
    if (!game.running) frames = 0;
    else if (frames < 0) frames = game.api.snd_ready();
    if (frames > MAX_AUDIO) frames = MAX_AUDIO;
    gd::Packed out(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY);
    if (frames > 0) {
        game.api.snd_mix(mixed, (int) frames);
        out.resize(frames);
        float *to = (float *) out.data();
        for (int64_t i = 0; i < frames * 2; i++) to[i] = mixed[i] * (1.0f / 32768.0f);
    }
    ret = out.var();
}

void core_set_muted(void *, const void *const *args, Var &) {
    if (game.dll) *game.api.snd_muted = gd::to_bool(args[0]);
}

void core_get_save(void *, const void *const *, Var &ret) {
    gd::Packed bytes(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY);
    uint32_t size = 0;
    const uint8_t *from = game.running && game.api.hw_save_get ? game.api.hw_save_get(&size) : nullptr;
    if (from && size > 0) {
        bytes.resize(size);
        memcpy(bytes.data(), from, size);
    }
    ret = bytes.var();
}

void core_set_save(void *, const void *const *args, Var &ret) {
    const gd::View bytes(args[0]);
    ret = Var::boolean(bytes.type == GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY && keep(&game.save, &game.save_size, bytes));
}

const GDExtensionVariantType NIL = GDEXTENSION_VARIANT_TYPE_NIL, BOOL = GDEXTENSION_VARIANT_TYPE_BOOL,
                             INT = GDEXTENSION_VARIANT_TYPE_INT, STRING = GDEXTENSION_VARIANT_TYPE_STRING,
                             VEC2I = GDEXTENSION_VARIANT_TYPE_VECTOR2I, DICT = GDEXTENSION_VARIANT_TYPE_DICTIONARY,
                             BYTES = GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY,
                             INTS = GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY,
                             VEC2S = GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY;

const gd::MethodDef core_methods[] = {
    {"open_core", core_open, 1, {STRING}, BOOL},   // full path of the core DLL
    {"load_rom", core_load_rom, 1, {BYTES}, BOOL},  // also restarts a running game
    {"step", core_step, 2, {INTS, VEC2I}, NIL},     // touch x below 0 = no touch
    {"get_state", core_get_state, 0, {}, DICT},
    {"get_info", core_get_info, 0, {}, DICT},
    {"get_screen", core_get_screen, 1, {INT}, BYTES},
    {"take_audio", core_take_audio, 1, {INT}, VEC2S},  // 32728.5 Hz on a DS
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
    unload();
    free(game.rom);
    free(game.save);
    game.rom = game.save = nullptr;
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
