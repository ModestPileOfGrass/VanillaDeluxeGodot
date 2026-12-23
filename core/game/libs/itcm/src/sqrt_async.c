#include "sqrt_async.h"
#include "registers.h"

void FX_SqrtAsync(s32 a) {
    if (a > 0) {
        reg_CP_SQRTCNT = 1;
        reg_CP_SQRT_PARAM = (u64) a << 32;
    } else {
        reg_CP_SQRTCNT = 1;
        reg_CP_SQRT_PARAM = 0;
    }
}
