#include "fixed_vector_math.h"
#include "registers.h"

// Waits for the divider and returns the raw 64-bit quotient.
s64 FX_GetDivResultFx64c(void) {
    while (reg_CP_DIVCNT & REG_CP_DIVCNT_BUSY_MASK) {
    }
    return (s64) reg_CP_DIV_RESULT;
}

// Waits for the divider and returns the quotient rounded to 20.12.
s32 FX_GetDivResult(void) {
    while (reg_CP_DIVCNT & REG_CP_DIVCNT_BUSY_MASK) {
    }
    return ((s64) reg_CP_DIV_RESULT + 0x80000) >> 20;
}

// Starts 1.0 / denom on the divider without waiting.
void FX_InvAsync(s32 denom) {
    reg_CP_DIVCNT = 1;
    reg_CP_DIV_NUMER = 0x100000000000ULL;
    reg_CP_DIV_DENOM = (u32) denom;
}
