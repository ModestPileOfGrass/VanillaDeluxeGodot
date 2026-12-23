#include "array_new.h"
#include "parent_start_and_heap_forwarding.h"
#include "range_backwards_call.h"

extern "C" void *__cxa_vec_new(u32 a, u32 b, u32 c, void (*d)(u8 *), void (*e)(u8 *)) {
    u8 *p;
    u8 *q;
    u8 *r;

    p = (u8 *) AllocBufferFromCurrentHeap(a * b + c);
    if (p == NULL) {
        return NULL;
    }
    if (c != 0) {
        *(u32 *) (p + c - 4) = a;
        if (c >= 8) {
            *(u32 *) (p + c - 8) = b;
        }
    }
    if (d != NULL) {
        q = p + c;
        r = q;
        try {
            while (a != 0) {
                d(r);
                r += b;
                a--;
            }
        } catch (...) {
            if (e != NULL) {
                CallOnRangeBackwards((u32) q, (u32) r, b, (void (*)(u32)) e);
            }
            ForwardFreeToCurrentHeap(p);
            throw;
        }
    }
    return p + c;
}
