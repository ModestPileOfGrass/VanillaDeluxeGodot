// Reports of the checking build (build.py --ubsan). Each place is reported once, with its function name. The game goes
// on afterwards: some of these are harmless habits of the original.
#include "platform.h"
#include "types.h"

extern "C" {

static void report(const char *what, void *place) {
    static void *seen[1024];
    static u32 count;
    for (u32 i = 0; i < count; i++)
        if (seen[i] == place) return;
    if (count == 1024) return;
    seen[count++] = place;
    char name[400];
    host_name_of((u8 *) place - 1, name, sizeof name);
    hw_log("CHECK %s in %s", what, name);
}

#define CHECK(name, what) \
    void __ubsan_handle_##name##_minimal(void) { report(what, __builtin_return_address(0)); }
CHECK(out_of_bounds, "index outside an array")
CHECK(shift_out_of_bounds, "shift by a negative or too large number")
CHECK(divrem_overflow, "division by zero")
CHECK(missing_return, "function without a result")
CHECK(type_mismatch, "access through a null pointer")
CHECK(builtin_unreachable, "unreachable code")

}  // extern "C"
