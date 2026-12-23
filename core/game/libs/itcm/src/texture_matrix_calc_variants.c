#include "texture_matrix_calc_variants.h"
#include "matrix_concat_and_fixed_division.h"
#include "fixed_vector_math.h"
#include "model_draw_state.h"

void texmtxCalc_flag_(MtxFx44 *matrix, NNSG3dMatAnmResult *matAnmResult) {
    s32 d;
    s32 g;
    s32 k;
    s32 j;
    s32 l;
    s32 i;
    s32 c;
    u32 h;

    g = matAnmResult->mOrigWidth << 12;
    h = matAnmResult->mOrigHeight << 12;
    FX_DivAsync(h, g);
    j = matAnmResult->mScaleST[0];
    l = matAnmResult->mScaleST[1];
    k = matAnmResult->mSinCosR[0];
    d = ((s64) j * k) >> 12;
    i = matAnmResult->mSinCosR[1];
    c = ((s64) j * i) >> 12;
    k = ((s64) l * k) >> 12;
    matrix->mRows[0].x = c;
    i = ((s64) l * i) >> 12;
    matrix->mRows[1].y = i;
    matrix->mRows[0].y = (-k * FX_GetDivResult()) >> 12;
    FX_DivAsync(g, h);
    matrix->mRows[3].x =
        (matAnmResult->mOrigWidth * (matAnmResult->mScaleST[0] - (d + c)) << 3) -
        matAnmResult->mOrigWidth * (s32) (((s64) matAnmResult->mScaleST[0] * matAnmResult->mTransST[0]) >> 8);
    matrix->mRows[3].y =
        matAnmResult->mOrigHeight * (k - i - matAnmResult->mScaleST[1] + 0x2000) * 8 +
        matAnmResult->mOrigHeight * (s32) (((s64) matAnmResult->mScaleST[1] * matAnmResult->mTransST[1]) >> 8);
    matrix->mRows[1].x = (d * FX_GetDivResult()) >> 12;
}

void texmtxCalc_flagT_(MtxFx44 *matrix, NNSG3dMatAnmResult *matAnmResult) {
    s32 c;
    s32 d;
    s32 e;
    s32 f;
    s32 g;
    s32 h;
    g = matAnmResult->mOrigWidth << 12;
    h = matAnmResult->mOrigHeight << 12;
    FX_DivAsync(h, g);
    d = (s64) matAnmResult->mScaleST[0] * matAnmResult->mSinCosR[0] >> 12;
    c = (s64) matAnmResult->mScaleST[0] * matAnmResult->mSinCosR[1] >> 12;
    e = (s64) matAnmResult->mScaleST[1] * matAnmResult->mSinCosR[0] >> 12;
    f = (s64) matAnmResult->mScaleST[1] * matAnmResult->mSinCosR[1] >> 12;
    matrix->mRows[0].x = c;
    matrix->mRows[1].y = f;
    matrix->mRows[0].y = -e * FX_GetDivResult() >> 12;
    FX_DivAsync(g, h);
    matrix->mRows[3].x = matAnmResult->mOrigWidth * (matAnmResult->mScaleST[0] - (d + c)) << 3;
    matrix->mRows[3].y = matAnmResult->mOrigHeight * (e - f - matAnmResult->mScaleST[1] + 0x2000) << 3;
    matrix->mRows[1].x = d * FX_GetDivResult() >> 12;
}

void texmtxCalc_flagTS_(MtxFx44 *matrix, NNSG3dMatAnmResult *matAnmResult) {
    s32 c;
    s32 d;
    s32 e;
    s32 f;
    s32 g;
    f = matAnmResult->mOrigWidth << 12;
    g = matAnmResult->mOrigHeight << 12;
    FX_DivAsync(g, f);
    matrix->mRows[0].x = matAnmResult->mSinCosR[1];
    matrix->mRows[1].y = matAnmResult->mSinCosR[1];
    matrix->mRows[0].y = -matAnmResult->mSinCosR[0] * FX_GetDivResult() >> 12;
    FX_DivAsync(f, g);
    matrix->mRows[3].x =
        matAnmResult->mOrigWidth * (((u32) - (matAnmResult->mSinCosR[0] + matAnmResult->mSinCosR[1])) + 0x1000) << 3;
    matrix->mRows[3].y = matAnmResult->mOrigHeight * (matAnmResult->mSinCosR[0] - matAnmResult->mSinCosR[1] + 0x1000)
                         << 3;
    matrix->mRows[1].x = matAnmResult->mSinCosR[0] * FX_GetDivResult() >> 12;
}

void texmtxCalc_flagTR_(MtxFx44 *matrix, NNSG3dMatAnmResult *matAnmResult) {
    u32 c;
    matrix->mRows[0].x = matAnmResult->mScaleST[0];
    matrix->mRows[1].y = matAnmResult->mScaleST[1];
    matrix->mRows[0].y = 0;
    matrix->mRows[3].x = 0;
    c = -(matAnmResult->mScaleST[1] * 2);
    matrix->mRows[3].y = matAnmResult->mOrigHeight * (c + 0x2000) << 3;
    matrix->mRows[1].x = 0;
}

void texmtxCalc_flagTRS_(MtxFx44 *matrix) {
    matrix->mRows[0].x = 0x1000;
    matrix->mRows[0].y = 0;
    matrix->mRows[1].x = 0;
    matrix->mRows[1].y = 0x1000;
    matrix->mRows[3].x = 0;
    matrix->mRows[3].y = 0;
}

void texmtxCalc_flagS_(MtxFx44 *matrix, NNSG3dMatAnmResult *matAnmResult) {
    s32 c;
    s32 d;
    c = matAnmResult->mOrigWidth << 12;
    d = matAnmResult->mOrigHeight << 12;
    FX_DivAsync(d, c);
    matrix->mRows[0].x = matAnmResult->mSinCosR[1];
    matrix->mRows[1].y = matAnmResult->mSinCosR[1];
    matrix->mRows[0].y = -matAnmResult->mSinCosR[0] * FX_GetDivResult() >> 12;
    FX_DivAsync(c, d);
    matrix->mRows[3].x =
        (matAnmResult->mOrigWidth * (((u32) - (matAnmResult->mSinCosR[0] + matAnmResult->mSinCosR[1])) + 0x1000) << 3) -
        (matAnmResult->mTransST[0] * matAnmResult->mOrigWidth << 4);
    matrix->mRows[3].y =
        (matAnmResult->mOrigHeight * (matAnmResult->mSinCosR[0] - matAnmResult->mSinCosR[1] + 0x1000) << 3) +
        (matAnmResult->mTransST[1] * matAnmResult->mOrigHeight << 4);
    matrix->mRows[1].x = matAnmResult->mSinCosR[0] * FX_GetDivResult() >> 12;
}

void texmtxCalc_flagR_(MtxFx44 *matrix, NNSG3dMatAnmResult *matAnmResult) {
    s32 c;
    s32 d;

    matrix->mRows[0].x = matAnmResult->mScaleST[0];
    matrix->mRows[1].y = matAnmResult->mScaleST[1];
    matrix->mRows[0].y = 0;
    c = ((s64) matAnmResult->mScaleST[0] * matAnmResult->mTransST[0]) >> 8;
    matrix->mRows[3].x = matAnmResult->mOrigWidth * -c;
    d = -2 * matAnmResult->mScaleST[1];
    matrix->mRows[3].y =
        matAnmResult->mOrigHeight * (s32) (((s64) matAnmResult->mScaleST[1] * matAnmResult->mTransST[1]) >> 8) +
        (matAnmResult->mOrigHeight * (d + 0x2000) << 3);
    matrix->mRows[1].x = 0;
}

void texmtxCalc_flagRS_(MtxFx44 *matrix, NNSG3dMatAnmResult *matAnmResult) {
    matrix->mRows[0].x = 0x1000;
    matrix->mRows[1].y = 0x1000;
    matrix->mRows[0].y = 0;
    matrix->mRows[3].x = -(matAnmResult->mTransST[0] * matAnmResult->mOrigWidth) << 4;
    matrix->mRows[3].y = matAnmResult->mTransST[1] * matAnmResult->mOrigHeight << 4;
    matrix->mRows[1].x = 0;
}
