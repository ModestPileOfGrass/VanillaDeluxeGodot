// Extension class NsmbNgx: DLSS and its relatives. Built only when NVIDIA's SDK was fetched.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include "../../gd.h"
#include "dlss.h"
#include "neural.h"
#include "ngx_start.h"
#if __has_include("../../rtx/ngx/rtx_ngx.h")
#include "../../rtx/ngx/rtx_ngx.h"   // must define: extern const gd::ClassDef rtx_ngx_class;
#define HAS_RTX 1
#endif

using gd::Var;
namespace {
const GDExtensionVariantType NIL = GDEXTENSION_VARIANT_TYPE_NIL, INT = GDEXTENSION_VARIANT_TYPE_INT, STRING = GDEXTENSION_VARIANT_TYPE_STRING,
                             DICT = GDEXTENSION_VARIANT_TYPE_DICTIONARY, BYTES = GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY;

void wide(const void *v, wchar_t *out) {
    char *t = gd::to_utf8(v);
    MultiByteToWideChar(CP_UTF8, 0, t ? t : "", -1, out, 1024);
    out[1023] = 0;
    for (wchar_t *c = out; *c; c++) if (*c == '/') *c = '\\';
    gd::release(t);
}
void folders(void *, const void *const *a, Var &) {
    static wchar_t lib[1024], data[1024];
    wide(a[0], lib), wide(a[1], data);
    ngx_folders(lib, data);
}
void why_not(void *, const void *const *a, Var &ret) { ret = Var::text(ngx_why_not((NgxFeature) gd::to_int(a[0]))); }
void render_size(void *, const void *const *a, Var &ret) {
    uint32_t w, h;
    const bool ok = ngx_render_size((NgxFeature) gd::to_int(a[0]), (NgxQuality) gd::to_int(a[1]), (uint32_t) gd::to_int(a[2]), (uint32_t) gd::to_int(a[3]), &w, &h);
    gd::Dict d;
    d.set("ok", Var::boolean(ok)), d.set("w", Var::integer(w)), d.set("h", Var::integer(h));
    ret = d.var();
}
void values(void *, const void *const *a, Var &ret) {
    const gd::View b(a[0]);
    if (b.type != BYTES || b.size != (int64_t) sizeof(DlssFrame)) return gd::error("dlss_values: wrong size");
    DlssFrame f;
    memcpy(&f, b.data, sizeof f);
    ret = Var::integer(dlss_values(&f));
}
void neural(void *, const void *const *a, Var &ret) {
    const gd::View b(a[0]);
    if (b.type != BYTES || b.size != (int64_t) sizeof(DlssFrame)) return gd::error("neural_values: wrong size");
    DlssFrame f;
    memcpy(&f, b.data, sizeof f);
    ret = Var::integer(neural_values(&f));
}
void strength(void *, const void *const *a, Var &) { neural_strength((int) gd::to_int(a[0]), (int) gd::to_int(a[1]), (int) gd::to_int(a[2]), (int) gd::to_int(a[3])); }
void neural_text(void *, const void *const *, Var &ret) { ret = Var::text(neural_state()); }
void neural_count(void *, const void *const *, Var &ret) { ret = Var::integer(neural_runs()); }
void prepare(void *, const void *const *a, Var &ret) {
    ret = Var::boolean(dlss_prepare((uint32_t) gd::to_int(a[0]), (uint32_t) gd::to_int(a[1]), (uint32_t) gd::to_int(a[2]), (uint32_t) gd::to_int(a[3]), (int) gd::to_int(a[4]), (int) gd::to_int(a[5])));
}
void starting(void *, const void *const *, Var &ret) { ret = Var::boolean(ngx_starting()); }
void begin(void *, const void *const *, Var &) { ngx_begin(); }
void state(void *, const void *const *, Var &ret) { ret = Var::text(dlss_state()); }
void runs(void *, const void *const *, Var &ret) { ret = Var::integer(dlss_runs()); }
void shutdown(void *, const void *const *, Var &) { ngx_shutdown(); }

const gd::MethodDef methods[] = {
    {"set_folders", folders, 2, {STRING, STRING}, NIL},   // NVIDIA's libraries, a folder NGX may write to
    {"why_not", why_not, 1, {INT}, STRING},               // NgxFeature. "" = available
    {"render_size", render_size, 4, {INT, INT, INT, INT}, DICT},
    {"dlss_values", values, 1, {BYTES}, INT},             // struct DlssFrame, 160 bytes
    {"begin", begin, 0, {}, NIL},                         // starts NVIDIA's software on a thread, so a later question is quick
    {"is_starting", starting, 0, {}, GDEXTENSION_VARIANT_TYPE_BOOL},
    {"dlss_prepare", prepare, 6, {INT, INT, INT, INT, INT, INT}, GDEXTENSION_VARIANT_TYPE_BOOL},   // width, height, full width, height, quality, preset
    {"dlss_state", state, 0, {}, STRING},
    {"dlss_runs", runs, 0, {}, INT},
    {"neural_values", neural, 1, {BYTES}, INT},
    {"neural_strength", strength, 4, {INT, INT, INT, INT}, NIL},   // structure, tone, skin, all of it, in percent
    {"neural_state", neural_text, 0, {}, STRING},
    {"neural_runs", neural_count, 0, {}, INT},
    {"shutdown", shutdown, 0, {}, NIL},                   // before the program ends
};
void *make_nothing() { static char x; return &x; }
void free_nothing(void *) {}
const gd::ClassDef ngx_class = {"NsmbNgx", make_nothing, free_nothing, methods, (int) (sizeof methods / sizeof *methods)};

void initialize(void *, GDExtensionInitializationLevel level) {
    if (level != GDEXTENSION_INITIALIZATION_SCENE) return;
    gd::add_class(ngx_class);
#ifdef HAS_RTX
    gd::add_class(rtx_ngx_class);
#endif
}
void deinitialize(void *, GDExtensionInitializationLevel level) {
    if (level != GDEXTENSION_INITIALIZATION_SCENE) return;
    ngx_shutdown();
#ifdef HAS_RTX
    gd::remove_class(rtx_ngx_class);
#endif
    gd::remove_class(ngx_class);
}
}  // namespace
static_assert(sizeof(DlssFrame) == 4 * 32 + 32, "dlss.h, gfx_dlss.gd");

extern "C" __declspec(dllexport) GDExtensionBool nsmb_ngx_init(GDExtensionInterfaceGetProcAddress get, GDExtensionClassLibraryPtr lib,
                                                               GDExtensionInitialization *init) {
    if (!gd::init(get, lib)) return 0;
    init->minimum_initialization_level = GDEXTENSION_INITIALIZATION_SCENE;
    init->userdata = nullptr;
    init->initialize = initialize;
    init->deinitialize = deinitialize;
    return 1;
}
