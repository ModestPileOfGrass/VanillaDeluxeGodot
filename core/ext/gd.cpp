#include "gd.h"
#include <stdlib.h>
#include <string.h>

namespace gd {
namespace {

GDExtensionClassLibraryPtr library;

// Interface functions, loaded once in init().
#define FUNCS(F) \
    F(GDExtensionInterfacePrintError, print_error) \
    F(GDExtensionInterfaceStringNameNewWithUtf8Chars, string_name_new_with_utf8_chars) \
    F(GDExtensionInterfaceStringNewWithUtf8CharsAndLen2, string_new_with_utf8_chars_and_len2) \
    F(GDExtensionInterfaceStringToUtf8Chars, string_to_utf8_chars) \
    F(GDExtensionInterfaceVariantNewNil, variant_new_nil) \
    F(GDExtensionInterfaceVariantNewCopy, variant_new_copy) \
    F(GDExtensionInterfaceVariantDestroy, variant_destroy) \
    F(GDExtensionInterfaceVariantGetType, variant_get_type) \
    F(GDExtensionInterfaceGetVariantFromTypeConstructor, get_variant_from_type_constructor) \
    F(GDExtensionInterfaceGetVariantToTypeConstructor, get_variant_to_type_constructor) \
    F(GDExtensionInterfaceVariantGetPtrConstructor, variant_get_ptr_constructor) \
    F(GDExtensionInterfaceVariantGetPtrDestructor, variant_get_ptr_destructor) \
    F(GDExtensionInterfaceVariantGetPtrBuiltinMethod, variant_get_ptr_builtin_method) \
    F(GDExtensionInterfacePackedByteArrayOperatorIndex, packed_byte_array_operator_index) \
    F(GDExtensionInterfacePackedInt32ArrayOperatorIndex, packed_int32_array_operator_index) \
    F(GDExtensionInterfacePackedVector2ArrayOperatorIndex, packed_vector2_array_operator_index) \
    F(GDExtensionInterfacePackedByteArrayOperatorIndexConst, packed_byte_array_operator_index_const) \
    F(GDExtensionInterfacePackedInt32ArrayOperatorIndexConst, packed_int32_array_operator_index_const) \
    F(GDExtensionInterfaceDictionaryOperatorIndex, dictionary_operator_index) \
    F(GDExtensionInterfacePackedFloat32ArrayOperatorIndex, packed_float32_array_operator_index) \
    F(GDExtensionInterfacePackedFloat64ArrayOperatorIndex, packed_float64_array_operator_index) \
    F(GDExtensionInterfacePackedInt64ArrayOperatorIndex, packed_int64_array_operator_index) \
    F(GDExtensionInterfaceClassdbGetMethodBind, classdb_get_method_bind) \
    F(GDExtensionInterfaceObjectMethodBindPtrcall, object_method_bind_ptrcall) \
    F(GDExtensionInterfaceClassdbConstructObject3, classdb_construct_object3) \
    F(GDExtensionInterfaceObjectSetInstance, object_set_instance) \
    F(GDExtensionInterfaceClassdbRegisterExtensionClass6, classdb_register_extension_class6) \
    F(GDExtensionInterfaceClassdbRegisterExtensionClassMethod, classdb_register_extension_class_method) \
    F(GDExtensionInterfaceClassdbUnregisterExtensionClass, classdb_unregister_extension_class)
#define DECLARE(type, name) type name;
FUNCS(DECLARE)
#undef DECLARE

GDExtensionPtrDestructor string_name_free, string_free, dictionary_free;
GDExtensionPtrConstructor dictionary_new;

// Method hashes from extension_api.json of Godot 4.8 (resize and size are the same for every packed array type).
const int64_t HASH_RESIZE = 848867239, HASH_SIZE = 3173160232;
const int64_t HASH_ARRAY_PUSH_BACK = 3316032543;
const int64_t HASH_JSON_PARSE_STRING = 309047738, HASH_NOTIFICATION = 4023243586;

}  // namespace

// ---------------------------------------------------------------- values
Name::Name(const char *s) { string_name_new_with_utf8_chars(&v, s); }
Name::~Name() { string_name_free(&v); }
Str::Str(const char *s) { string_new_with_utf8_chars_and_len2(&v, s, (GDExtensionInt) strlen(s)); }
Str::~Str() { string_free(&v); }

Var::Var() { variant_new_nil(b); }
Var::~Var() { variant_destroy(b); }
Var::Var(const Var &o) { variant_new_copy(b, o.b); }
Var &Var::operator=(const Var &o) {
    if (this != &o) {
        variant_destroy(b);
        variant_new_copy(b, o.b);
    }
    return *this;
}
Var Var::from(GDExtensionVariantType type, void *value) {
    Var r;
    variant_destroy(r.b);
    if (type == GDEXTENSION_VARIANT_TYPE_NIL) variant_new_copy(r.b, value);  // the value already is a Variant
    else get_variant_from_type_constructor(type)(r.b, value);
    return r;
}
Var Var::integer(int64_t x) { return from(GDEXTENSION_VARIANT_TYPE_INT, &x); }
Var Var::boolean(bool x) {
    GDExtensionBool y = x;
    return from(GDEXTENSION_VARIANT_TYPE_BOOL, &y);
}
Var Var::real(double x) { return from(GDEXTENSION_VARIANT_TYPE_FLOAT, &x); }
Var Var::text(const char *utf8) {
    Str s(utf8);
    return from(GDEXTENSION_VARIANT_TYPE_STRING, &s.v);
}

Packed::Packed(GDExtensionVariantType t) : type(t) { variant_get_ptr_constructor(t, 0)(&v, nullptr); }
Packed::~Packed() { variant_get_ptr_destructor(type)(&v); }
void Packed::resize(int64_t n) {
    Name m("resize");
    int64_t ret = 0;
    GDExtensionConstTypePtr args[1] = {&n};
    variant_get_ptr_builtin_method(type, &m.v, HASH_RESIZE)(&v, args, &ret, 1);
}
void *Packed::data() {
    switch (type) {
        case GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY: return packed_byte_array_operator_index(&v, 0);
        case GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY: return packed_int32_array_operator_index(&v, 0);
        case GDEXTENSION_VARIANT_TYPE_PACKED_INT64_ARRAY: return packed_int64_array_operator_index(&v, 0);
        case GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT32_ARRAY: return packed_float32_array_operator_index(&v, 0);
        case GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT64_ARRAY: return packed_float64_array_operator_index(&v, 0);
        case GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY: return packed_vector2_array_operator_index(&v, 0);
        default: return nullptr;
    }
}

Dict::Dict() { dictionary_new(&v, nullptr); }
Dict::~Dict() { dictionary_free(&v); }
void Dict::set(const char *key, const Var &value) {
    Var k = Var::text(key);
    void *slot = dictionary_operator_index(&v, k.b);
    variant_destroy(slot);
    variant_new_copy(slot, value.b);
}

List::List() { variant_get_ptr_constructor(GDEXTENSION_VARIANT_TYPE_ARRAY, 0)(&v, nullptr); }
List::~List() { variant_get_ptr_destructor(GDEXTENSION_VARIANT_TYPE_ARRAY)(&v); }
void List::add(const Var &value) {
    Name m("push_back");
    GDExtensionConstTypePtr args[1] = {value.b};
    variant_get_ptr_builtin_method(GDEXTENSION_VARIANT_TYPE_ARRAY, &m.v, HASH_ARRAY_PUSH_BACK)(&v, args, nullptr, 1);
}

GDExtensionVariantType type_of(const void *variant) { return variant_get_type(variant); }
int64_t to_int(const void *variant) {
    int64_t x = 0;
    get_variant_to_type_constructor(GDEXTENSION_VARIANT_TYPE_INT)(&x, const_cast<void *>(variant));
    return x;
}
bool to_bool(const void *variant) {
    GDExtensionBool x = 0;
    get_variant_to_type_constructor(GDEXTENSION_VARIANT_TYPE_BOOL)(&x, const_cast<void *>(variant));
    return x != 0;
}
void to_vector2i(const void *variant, int32_t out[2]) {
    get_variant_to_type_constructor(GDEXTENSION_VARIANT_TYPE_VECTOR2I)(out, const_cast<void *>(variant));
}
char *to_utf8(const void *variant) {
    Opaque s;
    get_variant_to_type_constructor(GDEXTENSION_VARIANT_TYPE_STRING)(&s, const_cast<void *>(variant));
    const GDExtensionInt n = string_to_utf8_chars(&s, nullptr, 0);
    char *out = (char *) malloc((size_t) n + 1);
    if (out) {
        string_to_utf8_chars(&s, out, n);
        out[n] = 0;
    }
    string_free(&s);
    return out;
}
void release(void *p) { free(p); }

View::View(const void *variant) : type(variant_get_type(variant)), data(nullptr), size(0) {
    memset(&v, 0, sizeof v);
    if (type != GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY && type != GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY) {
        type = GDEXTENSION_VARIANT_TYPE_NIL;
        return;
    }
    get_variant_to_type_constructor(type)(&v, const_cast<void *>(variant));
    Name m("size");
    variant_get_ptr_builtin_method(type, &m.v, HASH_SIZE)(&v, nullptr, &size, 0);
    if (size > 0)
        data = type == GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY ? (const void *) packed_byte_array_operator_index_const(&v, 0)
                                                                  : (const void *) packed_int32_array_operator_index_const(&v, 0);
}
View::~View() {
    if (type != GDEXTENSION_VARIANT_TYPE_NIL) variant_get_ptr_destructor(type)(&v);
}

Var parse_json(const char *utf8) {
    static GDExtensionMethodBindPtr bind;
    if (!bind) {
        Name cls("JSON"), method("parse_string");
        bind = classdb_get_method_bind(&cls.v, &method.v, HASH_JSON_PARSE_STRING);
    }
    Var r;
    if (!bind) return r;
    Str s(utf8);
    GDExtensionConstTypePtr args[1] = {&s.v};
    object_method_bind_ptrcall(bind, nullptr, args, r.b);
    return r;
}

void error(const char *text) { print_error(text, "NsmbCore", "core/ext", 0, 0); }

// ---------------------------------------------------------------- classes
namespace {

const char *const PARENT = "RefCounted";

GDExtensionObjectPtr make_instance(void *userdata, GDExtensionBool notify) {
    const ClassDef *def = (const ClassDef *) userdata;
    Name parent(PARENT), cls(def->name);
    GDExtensionObjectPtr obj = classdb_construct_object3(&parent.v);
    object_set_instance(obj, &cls.v, def->create());
    if (notify) {
        static GDExtensionMethodBindPtr bind;
        if (!bind) {
            Name object("Object"), method("notification");
            bind = classdb_get_method_bind(&object.v, &method.v, HASH_NOTIFICATION);
        }
        int64_t what = 0;  // NOTIFICATION_POSTINITIALIZE
        GDExtensionBool reversed = 0;
        GDExtensionConstTypePtr args[2] = {&what, &reversed};
        if (bind) object_method_bind_ptrcall(bind, obj, args, nullptr);
    }
    return obj;
}

void free_instance(void *userdata, GDExtensionClassInstancePtr self) { ((const ClassDef *) userdata)->destroy(self); }

void call(void *userdata, GDExtensionClassInstancePtr self, const GDExtensionConstVariantPtr *args, GDExtensionInt argc,
          GDExtensionVariantPtr ret, GDExtensionCallError *err) {
    const MethodDef *m = (const MethodDef *) userdata;
    if (argc != m->argc) {
        err->error = argc < m->argc ? GDEXTENSION_CALL_ERROR_TOO_FEW_ARGUMENTS : GDEXTENSION_CALL_ERROR_TOO_MANY_ARGUMENTS;
        err->expected = m->argc;
        return;
    }
    Var r;
    m->fn(self, args, r);
    variant_destroy(ret);
    variant_new_copy(ret, r.b);
    err->error = GDEXTENSION_CALL_OK;
}

// Typed calls: wrap the plain values as Variants and use the same code.
void ptrcall(void *userdata, GDExtensionClassInstancePtr self, const GDExtensionConstTypePtr *args, GDExtensionTypePtr ret) {
    const MethodDef *m = (const MethodDef *) userdata;
    Var values[MAX_ARGS];
    const void *list[MAX_ARGS] = {};
    for (int i = 0; i < m->argc; i++) {
        values[i] = Var::from(m->args[i], const_cast<void *>(args[i]));
        list[i] = values[i].b;
    }
    Var r;
    m->fn(self, list, r);
    if (m->ret != GDEXTENSION_VARIANT_TYPE_NIL && ret) get_variant_to_type_constructor(m->ret)(ret, r.b);
}

}  // namespace

void add_class(const ClassDef &def) {
    Name cls(def.name), parent(PARENT), empty("");
    Str no_text("");
    GDExtensionClassCreationInfo6 info;
    memset(&info, 0, sizeof info);
    info.is_exposed = 1;
    info.create_instance_func = make_instance;
    info.free_instance_func = free_instance;
    info.class_userdata = const_cast<ClassDef *>(&def);
    classdb_register_extension_class6(library, &cls.v, &parent.v, &info);
    for (int i = 0; i < def.method_count; i++) {
        const MethodDef &m = def.methods[i];
        Name name(m.name);
        GDExtensionPropertyInfo args[MAX_ARGS], ret;
        GDExtensionClassMethodArgumentMetadata meta[MAX_ARGS] = {};
        for (int a = 0; a < MAX_ARGS; a++) args[a] = {m.args[a], &empty.v, &empty.v, 0, &no_text.v, 6};
        ret = {m.ret, &empty.v, &empty.v, 0, &no_text.v, 6};  // 6 = the default usage flags
        GDExtensionClassMethodInfo mi;
        memset(&mi, 0, sizeof mi);
        mi.name = &name.v;
        mi.method_userdata = const_cast<MethodDef *>(&m);
        mi.call_func = call;
        mi.ptrcall_func = ptrcall;
        mi.method_flags = GDEXTENSION_METHOD_FLAGS_DEFAULT;
        mi.has_return_value = m.ret != GDEXTENSION_VARIANT_TYPE_NIL;
        mi.return_value_info = &ret;
        mi.argument_count = (uint32_t) m.argc;
        mi.arguments_info = args;
        mi.arguments_metadata = meta;
        classdb_register_extension_class_method(library, &cls.v, &mi);
    }
}

void remove_class(const ClassDef &def) {
    Name cls(def.name);
    classdb_unregister_extension_class(library, &cls.v);
}

bool init(GDExtensionInterfaceGetProcAddress get, GDExtensionClassLibraryPtr lib) {
    library = lib;
#define LOAD(type, name) \
    name = (type) get(#name); \
    if (!name) return false;
    FUNCS(LOAD)
#undef LOAD
    string_name_free = variant_get_ptr_destructor(GDEXTENSION_VARIANT_TYPE_STRING_NAME);
    string_free = variant_get_ptr_destructor(GDEXTENSION_VARIANT_TYPE_STRING);
    dictionary_free = variant_get_ptr_destructor(GDEXTENSION_VARIANT_TYPE_DICTIONARY);
    dictionary_new = variant_get_ptr_constructor(GDEXTENSION_VARIANT_TYPE_DICTIONARY, 0);
    return true;
}

}  // namespace gd
