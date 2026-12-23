#include "fixed_vector_math_2.h"
#include "registers.h"
#include "matrix_concat_and_fixed_division.h"

// Square root of a 20.12 value, 0 for values that are not positive.
s32 FX_Sqrt(s32 value) {
    if (value > 0) {
        reg_CP_SQRTCNT = 1;
        reg_CP_SQRT_PARAM = (u64) value << 32;
        return FX_GetSqrtResult();
    }
    return 0;
}
