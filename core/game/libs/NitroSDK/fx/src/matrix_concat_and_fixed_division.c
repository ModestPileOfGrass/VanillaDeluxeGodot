#include "matrix_concat_and_fixed_division.h"
#include "registers.h"
#include "model_draw_state.h"

// Waits for the square root unit and returns the result rounded to 20.12.
s32 FX_GetSqrtResult(void) {
    while (reg_CP_SQRTCNT & REG_CP_SQRTCNT_BUSY_MASK) {
    }
    return (reg_CP_SQRT_RESULT + 0x200) >> 10;
}

// Starts numer / denom on the divider without waiting.
void FX_DivAsync(s32 numer, s32 denom) {
    reg_CP_DIVCNT = 1;
    reg_CP_DIV_NUMER = (u64) (u32) numer << 32;
    reg_CP_DIV_DENOM = (u32) denom;
}

// Integer remainder on the divider.
s32 FX_ModS32(s32 numer, s32 denom) {
    reg_CP_DIVCNT = 0;
    reg_CP_DIV_NUMER_L = numer;
    reg_CP_DIV_DENOM = (u32) denom;
    while (reg_CP_DIVCNT & REG_CP_DIVCNT_BUSY_MASK) {
    }
    return reg_CP_DIVREM_RESULT_L;
}

void MTX_Concat44(const MtxFx44 *lhs, const MtxFx44 *rhs, MtxFx44 *product) {
    MtxFx44 scratch;
    MtxFx44 *result;
    s32 lhsRow0;
    s32 lhsRow1;
    s32 lhsRow2;
    s32 lhsRow3;
    s32 rhsColumn0;
    s32 rhsColumn1;
    s32 rhsColumn2;
    s32 rhsColumn3;

    result = product;
    if (result == rhs) {
        result = &scratch;
    }
    lhsRow0 = lhs->mRows[0].x;
    lhsRow1 = lhs->mRows[0].y;
    lhsRow2 = lhs->mRows[0].z;
    lhsRow3 = lhs->mRows[0].wComponent;
    result->mRows[0].x = DOT4_Q12(lhsRow0, rhs->mRows[0].x, lhsRow1, rhs->mRows[1].x, lhsRow2, rhs->mRows[2].x,
                                      lhsRow3, rhs->mRows[3].x);
    result->mRows[0].y = DOT4_Q12(lhsRow0, rhs->mRows[0].y, lhsRow1, rhs->mRows[1].y, lhsRow2, rhs->mRows[2].y,
                                      lhsRow3, rhs->mRows[3].y);
    result->mRows[0].wComponent = DOT4_Q12(lhsRow0, rhs->mRows[0].wComponent, lhsRow1, rhs->mRows[1].wComponent,
                                               lhsRow2, rhs->mRows[2].wComponent, lhsRow3, rhs->mRows[3].wComponent);
    rhsColumn0 = rhs->mRows[0].z;
    rhsColumn1 = rhs->mRows[1].z;
    rhsColumn2 = rhs->mRows[2].z;
    rhsColumn3 = rhs->mRows[3].z;
    result->mRows[0].z =
        DOT4_Q12(lhsRow0, rhsColumn0, lhsRow1, rhsColumn1, lhsRow2, rhsColumn2, lhsRow3, rhsColumn3);
    lhsRow0 = lhs->mRows[1].x;
    lhsRow1 = lhs->mRows[1].y;
    lhsRow2 = lhs->mRows[1].z;
    lhsRow3 = lhs->mRows[1].wComponent;
    result->mRows[1].z =
        DOT4_Q12(lhsRow0, rhsColumn0, lhsRow1, rhsColumn1, lhsRow2, rhsColumn2, lhsRow3, rhsColumn3);
    result->mRows[1].y = DOT4_Q12(lhsRow0, rhs->mRows[0].y, lhsRow1, rhs->mRows[1].y, lhsRow2, rhs->mRows[2].y,
                                      lhsRow3, rhs->mRows[3].y);
    result->mRows[1].wComponent = DOT4_Q12(lhsRow0, rhs->mRows[0].wComponent, lhsRow1, rhs->mRows[1].wComponent,
                                               lhsRow2, rhs->mRows[2].wComponent, lhsRow3, rhs->mRows[3].wComponent);
    rhsColumn0 = rhs->mRows[0].x;
    rhsColumn1 = rhs->mRows[1].x;
    rhsColumn2 = rhs->mRows[2].x;
    rhsColumn3 = rhs->mRows[3].x;
    result->mRows[1].x =
        DOT4_Q12(lhsRow0, rhsColumn0, lhsRow1, rhsColumn1, lhsRow2, rhsColumn2, lhsRow3, rhsColumn3);
    lhsRow0 = lhs->mRows[2].x;
    lhsRow1 = lhs->mRows[2].y;
    lhsRow2 = lhs->mRows[2].z;
    lhsRow3 = lhs->mRows[2].wComponent;
    result->mRows[2].x =
        DOT4_Q12(lhsRow0, rhsColumn0, lhsRow1, rhsColumn1, lhsRow2, rhsColumn2, lhsRow3, rhsColumn3);
    result->mRows[2].y = DOT4_Q12(lhsRow0, rhs->mRows[0].y, lhsRow1, rhs->mRows[1].y, lhsRow2, rhs->mRows[2].y,
                                      lhsRow3, rhs->mRows[3].y);
    result->mRows[2].wComponent = DOT4_Q12(lhsRow0, rhs->mRows[0].wComponent, lhsRow1, rhs->mRows[1].wComponent,
                                               lhsRow2, rhs->mRows[2].wComponent, lhsRow3, rhs->mRows[3].wComponent);
    rhsColumn0 = rhs->mRows[0].z;
    rhsColumn1 = rhs->mRows[1].z;
    rhsColumn2 = rhs->mRows[2].z;
    rhsColumn3 = rhs->mRows[3].z;
    result->mRows[2].z =
        DOT4_Q12(lhsRow0, rhsColumn0, lhsRow1, rhsColumn1, lhsRow2, rhsColumn2, lhsRow3, rhsColumn3);
    lhsRow0 = lhs->mRows[3].x;
    lhsRow1 = lhs->mRows[3].y;
    lhsRow2 = lhs->mRows[3].z;
    lhsRow3 = lhs->mRows[3].wComponent;
    result->mRows[3].z =
        DOT4_Q12(lhsRow0, rhsColumn0, lhsRow1, rhsColumn1, lhsRow2, rhsColumn2, lhsRow3, rhsColumn3);
    result->mRows[3].y = DOT4_Q12(lhsRow0, rhs->mRows[0].y, lhsRow1, rhs->mRows[1].y, lhsRow2, rhs->mRows[2].y,
                                      lhsRow3, rhs->mRows[3].y);
    result->mRows[3].x = DOT4_Q12(lhsRow0, rhs->mRows[0].x, lhsRow1, rhs->mRows[1].x, lhsRow2, rhs->mRows[2].x,
                                      lhsRow3, rhs->mRows[3].x);
    result->mRows[3].wComponent = DOT4_Q12(lhsRow0, rhs->mRows[0].wComponent, lhsRow1, rhs->mRows[1].wComponent,
                                               lhsRow2, rhs->mRows[2].wComponent, lhsRow3, rhs->mRows[3].wComponent);
    if (result == &scratch) {
        *product = scratch;
    }
}
