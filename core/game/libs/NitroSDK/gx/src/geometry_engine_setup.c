// PORT: both functions write the load ports by name instead of through a pointer.
#include "geometry_engine_setup.h"
#include "fixed_vector_math_4.h"
#include "registers.h"
#include "model_draw_state.h"
#include "fixed_vector_math.h"

// Builds an orthographic projection matrix from the six edge values, scaled by scaleW. With draw nonzero it sets the
// projection matrix mode and loads the 16 words with the 4x4 load command; with mtx not null it stores them there.
void G3i_OrthoW_(s32 top, s32 bottom, s32 left, s32 right, s32 nearPlane, s32 farPlane, s32 scaleW, int draw,
                 MtxFx44 *mtx) {
    s64 invWidth;
    s64 invHeight;
    s64 invDepth;
    s32 xScale;
    s32 yScale;
    s32 zScale;

    FX_InvAsync(right - left);
    if (draw != 0) {
        reg_G3_MTX_MODE = 0;
    }
    if (mtx != 0) {
        mtx->mRows[0].y = 0;
        mtx->mRows[0].z = 0;
        mtx->mRows[0].wComponent = 0;
        mtx->mRows[1].x = 0;
        mtx->mRows[1].z = 0;
        mtx->mRows[1].wComponent = 0;
        mtx->mRows[2].x = 0;
        mtx->mRows[2].y = 0;
        mtx->mRows[2].wComponent = 0;
        mtx->mRows[3].wComponent = scaleW;
    }
    invWidth = FX_GetDivResultFx64c();
    reg_CP_DIV_NUMER = 0x100000000000ULL;
    reg_CP_DIV_DENOM = (u32) (top - bottom);
    if (scaleW != 0x1000) {
        invWidth = invWidth * scaleW / 0x1000;
    }
    xScale = ((invWidth << 13) + 0x80000000) >> 32;
    if (draw != 0) {
        reg_G3_MTX_LOAD_4x4 = xScale;
        reg_G3_MTX_LOAD_4x4 = 0;
        reg_G3_MTX_LOAD_4x4 = 0;
        reg_G3_MTX_LOAD_4x4 = 0;
        reg_G3_MTX_LOAD_4x4 = 0;
    }
    if (mtx != 0) {
        mtx->mRows[0].x = xScale;
    }
    invHeight = FX_GetDivResultFx64c();
    reg_CP_DIV_NUMER = 0x100000000000ULL;
    reg_CP_DIV_DENOM = (u32) (nearPlane - farPlane);
    if (scaleW != 0x1000) {
        invHeight = invHeight * scaleW / 0x1000;
    }
    yScale = ((invHeight << 13) + 0x80000000) >> 32;
    if (draw != 0) {
        reg_G3_MTX_LOAD_4x4 = yScale;
        reg_G3_MTX_LOAD_4x4 = 0;
        reg_G3_MTX_LOAD_4x4 = 0;
        reg_G3_MTX_LOAD_4x4 = 0;
        reg_G3_MTX_LOAD_4x4 = 0;
    }
    if (mtx != 0) {
        mtx->mRows[1].y = yScale;
    }
    invDepth = FX_GetDivResultFx64c();
    if (scaleW != 0x1000) {
        invDepth = invDepth * scaleW / 0x1000;
    }
    zScale = ((invDepth << 13) + 0x80000000) >> 32;
    if (draw != 0) {
        reg_G3_MTX_LOAD_4x4 = zScale;
        reg_G3_MTX_LOAD_4x4 = 0;
    }
    if (mtx != 0) {
        mtx->mRows[2].z = zScale;
    }
    {
        s32 negSumLR = -(right + left);
        s32 negSumTB = -(top + bottom);
        s32 sumNF = farPlane + nearPlane;
        s32 xTranslate = (invWidth * negSumLR + 0x80000000) >> 32;
        s32 yTranslate = (invHeight * negSumTB + 0x80000000) >> 32;
        s32 zTranslate = (invDepth * sumNF + 0x80000000) >> 32;
        if (draw != 0) {
            reg_G3_MTX_LOAD_4x4 = xTranslate;
            reg_G3_MTX_LOAD_4x4 = yTranslate;
            reg_G3_MTX_LOAD_4x4 = zTranslate;
            reg_G3_MTX_LOAD_4x4 = scaleW;
        }
        if (mtx != 0) {
            mtx->mRows[3].x = xTranslate;
            mtx->mRows[3].y = yTranslate;
            mtx->mRows[3].z = zTranslate;
        }
    }
}

// Builds a view matrix from the camera position, the up vector and the target. With draw nonzero it sets the position
// vector matrix mode and loads the 12 words with the 4x3 load command; with mtx not null it stores them there.
void G3i_LookAt_(const Vec3 *camPos, const Vec3 *camUp, const Vec3 *target, int draw, MtxFx43 *mtx) {
    Vec3 look;
    Vec3 right;
    Vec3 up;
    s32 transX;
    s32 transY;
    s32 transZ;

    look.x = camPos->x - target->x;
    look.y = camPos->y - target->y;
    look.z = camPos->z - target->z;
    VEC_Normalize(&look, &look);
    VEC_CrossProduct(camUp, &look, &right);
    VEC_Normalize(&right, &right);
    VEC_CrossProduct(&look, &right, &up);
    if (draw != 0) {
        reg_G3_MTX_MODE = 2;
        reg_G3_MTX_LOAD_4x3 = right.x;
        reg_G3_MTX_LOAD_4x3 = up.x;
        reg_G3_MTX_LOAD_4x3 = look.x;
        reg_G3_MTX_LOAD_4x3 = right.y;
        reg_G3_MTX_LOAD_4x3 = up.y;
        reg_G3_MTX_LOAD_4x3 = look.y;
        reg_G3_MTX_LOAD_4x3 = right.z;
        reg_G3_MTX_LOAD_4x3 = up.z;
        reg_G3_MTX_LOAD_4x3 = look.z;
    }
    transX = -VEC_DotProduct(camPos, &right);
    transY = -VEC_DotProduct(camPos, &up);
    transZ = -VEC_DotProduct(camPos, &look);
    if (draw != 0) {
        reg_G3_MTX_LOAD_4x3 = transX;
        reg_G3_MTX_LOAD_4x3 = transY;
        reg_G3_MTX_LOAD_4x3 = transZ;
    }
    if (mtx != 0) {
        mtx->mRows[0].x = right.x;
        mtx->mRows[0].y = up.x;
        mtx->mRows[0].z = look.x;
        mtx->mRows[1].x = right.y;
        mtx->mRows[1].y = up.y;
        mtx->mRows[1].z = look.y;
        mtx->mRows[2].x = right.z;
        mtx->mRows[2].y = up.z;
        mtx->mRows[2].z = look.z;
        mtx->mRows[3].x = transX;
        mtx->mRows[3].y = transY;
        mtx->mRows[3].z = transZ;
    }
}
