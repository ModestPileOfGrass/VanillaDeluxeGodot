#include "array_cleanup.h"
#include "type_string_match_and_global_object_register.h"

extern "C" void __cxa_vec_cleanup(void *a, u32 b, u32 c, void (*d)(void *)) {
    u8 *e;

    if (d == NULL) {
        return;
    }
    try {
        e = (u8 *) a + b * c;
        if (b == 0) {
            return;
        }
        do {
            e -= c;
            d(e);
        } while (--b != 0);
    } catch (...) {
        CTRDG_EraseAgbFlashChip();
    }
}
