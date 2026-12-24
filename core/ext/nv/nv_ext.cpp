// Extension classes for graphics card features. Everything is off until it is asked for, and every call is harmless on
// cards that lack a feature. Loaded by scripts/core/gfx/gfx_native.gd.
#include <stdio.h>
#include <string.h>
#include "../gd.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "low_delay.h"
#include "vk_hook.h"

using gd::Var;
namespace {

const GDExtensionVariantType NIL = GDEXTENSION_VARIANT_TYPE_NIL, BOOL = GDEXTENSION_VARIANT_TYPE_BOOL, INT = GDEXTENSION_VARIANT_TYPE_INT,
                             DICT = GDEXTENSION_VARIANT_TYPE_DICTIONARY;

// ---------------------------------------------------------------- NsmbLowDelay
void ld_open(void *, const void *const *a, Var &ret) {
    static const char *const names[] = {"", "nvidia", "amd", "intel", "generic"};
    const LowDelayBackend b = gd::to_bool(a[3]) ? low_delay_open_vulkan((uint64_t) gd::to_int(a[0]), (uint64_t) gd::to_int(a[1]), gd::to_bool(a[2]))
                                                : low_delay_open((ID3D12Device *) gd::to_int(a[0]), (ID3D12CommandQueue *) gd::to_int(a[1]), gd::to_bool(a[2]));
    ret = Var::text(names[b]);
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
    {"open", ld_open, 4, {INT, INT, BOOL, BOOL}, GDEXTENSION_VARIANT_TYPE_STRING},  // device, queue, generic, Vulkan. "" = none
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

// ---------------------------------------------------------------- NsmbVkHook, for the options screen and tests
void hook_why(void *, const void *const *, Var &ret) { ret = Var::text(vk_hook_why()); }
void hook_has(void *, const void *const *a, Var &ret) {
    char *name = gd::to_utf8(a[0]);
    ret = Var::boolean(name && vk_hook_has(name));
    gd::release(name);
}
int slot_calls;
void test_call(uint64_t, int32_t values, void *) { slot_calls += values; }
void hook_test(void *, const void *const *, Var &ret) {  // counts the calls of slot 0, which belongs to nobody
    vk_hook_slot(0, test_call, nullptr);
    ret = Var::integer(slot_calls);
}
void hook_end(void *, const void *const *a, Var &) { TerminateProcess(GetCurrentProcess(), (UINT) gd::to_int(a[0])); }
void hook_hide(void *, const void *const *, Var &) {
    EnumWindows([](HWND w, LPARAM) -> int {
        DWORD process;
        GetWindowThreadProcessId(w, &process);
        if (process == GetCurrentProcessId() && IsWindowVisible(w)) ShowWindow(w, SW_HIDE);
        return TRUE;
    }, 0);
}
const gd::MethodDef hook_methods[] = {
    {"hide_windows", hook_hide, 0, {}, NIL},     // while the program ends
    {"end_program", hook_end, 1, {INT}, NIL},   // at once, with this exit code. Only for tools/package/game/report.gd
    {"why", hook_why, 0, {}, GDEXTENSION_VARIANT_TYPE_STRING},
    {"has", hook_has, 1, {GDEXTENSION_VARIANT_TYPE_STRING}, BOOL},
    {"test", hook_test, 0, {}, INT},
};

void *make_nothing() { static char x; return &x; }
void free_nothing(void *) {}
#define COUNT(a) (int) (sizeof(a) / sizeof *(a))
const gd::ClassDef classes[] = {
    {"NsmbLowDelay", make_nothing, free_nothing, ld_methods, COUNT(ld_methods)},
    {"NsmbVkHook", make_nothing, free_nothing, hook_methods, COUNT(hook_methods)},
};

void initialize(void *, GDExtensionInitializationLevel level) {
    if (level == GDEXTENSION_INITIALIZATION_CORE) {  // the engine has no Vulkan instance yet: the only time for the layer
        wchar_t folder[1024];
        HMODULE self = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR) &initialize, &self);
        const DWORD n = GetModuleFileNameW(self, folder, 1000);
        wchar_t *slash = n ? wcsrchr(folder, L'\\') : nullptr;
        if (slash) *slash = 0, vk_hook_install(folder);
    }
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
    init->minimum_initialization_level = GDEXTENSION_INITIALIZATION_CORE;
    init->userdata = nullptr;
    init->initialize = initialize;
    init->deinitialize = deinitialize;
    return 1;
}
