// Extension classes for graphics card features. Everything is off until it is asked for, and every call is harmless on
// cards that lack a feature. Loaded by scripts/core/gfx/gfx_native.gd.
#include <stdio.h>
#include <string.h>
#include "../gd.h"
#include "low_delay.h"

using gd::Var;
namespace {

const GDExtensionVariantType NIL = GDEXTENSION_VARIANT_TYPE_NIL, BOOL = GDEXTENSION_VARIANT_TYPE_BOOL, INT = GDEXTENSION_VARIANT_TYPE_INT,
                             DICT = GDEXTENSION_VARIANT_TYPE_DICTIONARY;

// ---------------------------------------------------------------- NsmbLowDelay
void ld_open(void *, const void *const *a, Var &ret) {
    static const char *const names[] = {"", "nvidia", "amd", "intel", "generic"};
    ret = Var::text(names[low_delay_open((ID3D12Device *) gd::to_int(a[0]), (ID3D12CommandQueue *) gd::to_int(a[1]), gd::to_bool(a[2]))]);
}
void ld_close(void *, const void *const *, Var &) { low_delay_close(); }
void ld_why(void *, const void *const *, Var &ret) { ret = Var::text(low_delay_why()); }
void ld_set(void *, const void *const *a, Var &ret) {
    ret = Var::boolean(low_delay_set((LowDelayMode) gd::to_int(a[0]), (uint32_t) gd::to_int(a[1])));
}
void ld_wait(void *, const void *const *, Var &ret) { ret = Var::integer(low_delay_wait()); }
void ld_mark(void *, const void *const *a, Var &) { low_delay_mark((LowDelayMark) gd::to_int(a[0])); }
void ld_input(void *, const void *const *, Var &) { low_delay_input(); }
void ld_shown(void *, const void *const *, Var &) { low_delay_shown(); }
void ld_times(void *, const void *const *a, Var &ret) {
    LowDelayTimes t;
    low_delay_times(&t, gd::to_bool(a[0]));
    gd::Dict d;
    d.set("count", Var::integer(t.count)), d.set("median", Var::real(t.median)), d.set("p99", Var::real(t.p99)), d.set("sleep", Var::real(t.sleep));
    d.set("refresh", Var::real(t.refresh)), d.set("seen", Var::real(t.seen)), d.set("missed", Var::integer(t.missed));
    ret = d.var();
}
void ld_sync(void *, const void *const *a, Var &ret) { ret = Var::boolean(low_delay_sync(gd::to_bool(a[0]), (void *) gd::to_int(a[1]))); }
void ld_report(void *, const void *const *, Var &ret) {
    LowDelayReport r;
    low_delay_report(&r);
    gd::Dict d;
    d.set("frames", Var::integer(r.frames)), d.set("active", Var::boolean(r.active)), d.set("vrr", Var::boolean(r.vrr));
    d.set("direct_output", Var::boolean(r.full_screen));
    const struct { const char *name; double v; } list[] = {{"total", r.total}, {"simulation", r.simulation}, {"submit", r.submit},
        {"driver", r.driver}, {"queue", r.queue}, {"card", r.card}, {"interval", r.interval}, {"sleep", r.sleep}};
    for (const auto &x : list) d.set(x.name, Var::real(x.v));
    ret = d.var();
}
const gd::MethodDef ld_methods[] = {
    {"open", ld_open, 3, {INT, INT, BOOL}, GDEXTENSION_VARIANT_TYPE_STRING},  // device, queue, generic. "" = none
    {"close", ld_close, 0, {}, NIL},
    {"why", ld_why, 0, {}, GDEXTENSION_VARIANT_TYPE_STRING},
    {"set_mode", ld_set, 2, {INT, INT}, BOOL},  // LowDelayMode, shortest time between pictures in microseconds
    {"set_sync", ld_sync, 2, {BOOL, INT}, BOOL},  // V-Sync without a queue; window handle
    {"wait", ld_wait, 0, {}, INT},
    {"mark", ld_mark, 1, {INT}, NIL},
    {"report", ld_report, 0, {}, DICT},
    {"note_input", ld_input, 0, {}, NIL},     // the devices are read now
    {"note_shown", ld_shown, 0, {}, NIL},
    {"times", ld_times, 1, {BOOL}, DICT},     // true: start counting again
};

void *make_nothing() { static char x; return &x; }
void free_nothing(void *) {}
#define COUNT(a) (int) (sizeof(a) / sizeof *(a))
const gd::ClassDef classes[] = {
    {"NsmbLowDelay", make_nothing, free_nothing, ld_methods, COUNT(ld_methods)},
};

void initialize(void *, GDExtensionInitializationLevel level) {
    if (level != GDEXTENSION_INITIALIZATION_SCENE) return;
    for (const auto &c : classes) gd::add_class(c);
}
void deinitialize(void *, GDExtensionInitializationLevel level) {
    if (level != GDEXTENSION_INITIALIZATION_SCENE) return;
    low_delay_close();
    for (const auto &c : classes) gd::remove_class(c);
}

}  // namespace

extern "C" __declspec(dllexport) GDExtensionBool nsmb_gfx_init(GDExtensionInterfaceGetProcAddress get, GDExtensionClassLibraryPtr lib,
                                                               GDExtensionInitialization *init) {
    if (!gd::init(get, lib)) return 0;
    init->minimum_initialization_level = GDEXTENSION_INITIALIZATION_SCENE;
    init->userdata = nullptr;
    init->initialize = initialize;
    init->deinitialize = deinitialize;
    return 1;
}
