#include "range_backwards_call.h"
#include "type_string_match_and_global_object_register.h"

extern "C" void CallOnRangeBackwards(u32 a, u32 b, u32 c, void (*d)(u32)) {
    try {
        if (b > a) {
            do {
                b -= c;
                d(b);
            } while (b > a);
        }
    } catch (...) {
        CTRDG_EraseAgbFlashChip();
    }
}
