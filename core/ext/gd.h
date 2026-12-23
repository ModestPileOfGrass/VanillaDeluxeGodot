// A very small binding to the engine's C extension interface (gdextension_interface.h, MIT).
// Only what NsmbCore and NsmbAdapter need. No godot-cpp, so the extension builds in seconds.
#pragma once
#include <stdint.h>
#include "godot/gdextension_interface.h"

namespace gd {

// Opaque engine values. The sizes cover both 32-bit and 64-bit builds.
struct alignas(8) Opaque { uint8_t b[16]; };

struct Name {  // StringName
    Opaque v;
    explicit Name(const char *s);
    ~Name();
    Name(const Name &) = delete;
    Name &operator=(const Name &) = delete;
};

struct Str {  // String
    Opaque v;
    explicit Str(const char *utf8);
    ~Str();
    Str(const Str &) = delete;
    Str &operator=(const Str &) = delete;
};

struct Var {  // Variant
    alignas(8) uint8_t b[24];
    Var();
    ~Var();
    Var(const Var &o);
    Var &operator=(const Var &o);
    static Var integer(int64_t x);
    static Var boolean(bool x);
    static Var real(double x);
    static Var text(const char *utf8);
    static Var from(GDExtensionVariantType type, void *value);  // copies the engine value
};

// Packed arrays, all handled the same way: make, resize, write, turn into a Variant.
struct Packed {
    Opaque v;
    GDExtensionVariantType type;
    explicit Packed(GDExtensionVariantType t);
    ~Packed();
    Packed(const Packed &) = delete;
    Packed &operator=(const Packed &) = delete;
    void resize(int64_t n);
    void *data();  // valid only when the size is above 0
    Var var() { return Var::from(type, &v); }
};

struct Dict {
    Opaque v;
    Dict();
    ~Dict();
    Dict(const Dict &) = delete;
    Dict &operator=(const Dict &) = delete;
    void set(const char *key, const Var &value);
    Var var() { return Var::from(GDEXTENSION_VARIANT_TYPE_DICTIONARY, &v); }
};

// Reading arguments. The engine converts numbers, so an int argument accepts a float too.
GDExtensionVariantType type_of(const void *variant);
int64_t to_int(const void *variant);
bool to_bool(const void *variant);
void to_vector2i(const void *variant, int32_t out[2]);
char *to_utf8(const void *variant);  // free with release()
void release(void *p);
struct View {  // read access to a PackedByteArray or PackedInt32Array argument
    Opaque v;
    GDExtensionVariantType type;
    const void *data;
    int64_t size;
    explicit View(const void *variant);
    ~View();
    View(const View &) = delete;
    View &operator=(const View &) = delete;
};

struct List {  // Array
    Opaque v;
    List();
    ~List();
    List(const List &) = delete;
    List &operator=(const List &) = delete;
    void add(const Var &value);
    Var var() { return Var::from(GDEXTENSION_VARIANT_TYPE_ARRAY, &v); }
};

Var parse_json(const char *utf8);
void error(const char *text);

enum { MAX_ARGS = 6 };
// One method: args are engine Variants, the result goes to ret.
typedef void (*Method)(void *self, const void *const *args, Var &ret);
struct MethodDef {
    const char *name;
    Method fn;
    int argc;  // up to MAX_ARGS
    GDExtensionVariantType args[MAX_ARGS];
    GDExtensionVariantType ret;  // NIL = returns nothing
};
struct ClassDef {
    const char *name;
    void *(*create)();
    void (*destroy)(void *);
    const MethodDef *methods;
    int method_count;
};
void add_class(const ClassDef &def);  // the parent is always RefCounted
void remove_class(const ClassDef &def);
bool init(GDExtensionInterfaceGetProcAddress get, GDExtensionClassLibraryPtr lib);

}  // namespace gd
