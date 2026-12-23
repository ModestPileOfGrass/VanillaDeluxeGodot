#include "inverse_sqrt.h"
#include "sqrt_async.h"
#include "fixed_vector_math.h"
#include "registers.h"

s32 ComputeInverseSqrt(s32 a) {
    s64 b;

    if (a > 0) {
        FX_InvAsync(a);
        FX_SqrtAsync(a);
        b = FX_GetDivResultFx64c();
        while (reg_CP_SQRTCNT & REG_CP_SQRTCNT_BUSY_MASK) {
        }
        return (s64) (b * (u64) reg_CP_SQRT_RESULT + 0x20000000000LL) >> 42;
    }
    return 0;
}
