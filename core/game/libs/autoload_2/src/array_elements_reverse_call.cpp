#include "array_elements_reverse_call.h"
#include "type_string_match_and_global_object_register.h"

extern "C" void CallOnArrayElementsReverse(void *a, u32 b, u32 c, void (*d)(void *)) {
    u8 *e;

    if (d == NULL) {
        return;
    }
    e = (u8 *) a + b * c;
    try {
        if (b == 0) {
            return;
        }
        do {
            e -= c;
            d(e);
        } while (--b != 0);
    } catch (...) {
        try {
            while (--b != 0) {
                e -= c;
                d(e);
            }
        } catch (...) {
            CTRDG_EraseAgbFlashChip();
        }
        throw;
    }
}
