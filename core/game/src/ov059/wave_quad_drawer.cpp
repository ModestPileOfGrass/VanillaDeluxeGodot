#include "ov059/wave_quad_drawer.h"
#include "ov000/reactive_object.h"
#include "fixed12.h"
#include "autoload_2/sine_table.h"
#include "ov059/common.h"
#include "registers.h"

static inline s32 ScaleAroundThirtyOne(s32 value, s32 factor) {
    value -= 31;
    value *= factor;
    value >>= 16;
    value += 31;
    return value;
}

u16 WaveQuadDrawer::ComputeWhiteToRedColor(s32 scaleFactor) {
    s32 lowFieldValue = ScaleAroundThirtyOne(31, scaleFactor);
    s32 upperFieldValue = ScaleAroundThirtyOne(0, scaleFactor);
    return lowFieldValue | (upperFieldValue << 5) | (upperFieldValue << 10);
}

static inline void WriteTexImageAndPlttRegs(TextureParams *textureParams) {
    TextureParams *textureParamsCopy = textureParams;
    reg_G3_TEXIMAGE_PARAM = textureParamsCopy->mTexImageParam;
    reg_G3_TEXPLTT_BASE = textureParamsCopy->mTexPlttBase;
}

void WaveQuadDrawer::DrawWaveQuads(s32 amplitude) {
    s32 scaledCoord;
    s16 coordFactor = mCoordFactor;
    s32 coordMultiple = 0x4000;
    s32 nextTexCoord = 0x20000;
    u16 waveAngle = 0x1000;
    scaledCoord = MUL_FIXED12_ROUNDED(coordFactor, coordMultiple) << 12 >> 16;
    s32 coord = scaledCoord;
    s16 waveValue = -0x1000;
    waveValue -= MUL_FIXED12_ROUNDED(amplitude, FX_SinCosTable_[waveAngle >> 4 << 1]) >> 4;
    nextTexCoord -= 0x8000;
    WriteTexImageAndPlttRegs(&mTextureParams[0]);
    coordMultiple += 0x4000;
    reg_G3_BEGIN_VTXS = 1;
    reg_G3_TEXCOORD = 0x2000000;
    reg_G3_VTX_16 = 0xf000;
    reg_G3_VTX_16 = 0;
    reg_G3_TEXCOORD = 0x2000100;
    reg_G3_VTX_XY = 0;
    reg_G3_TEXCOORD = 0x1c00100;
    u32 packedCoord = (u16) coord << 16;
    reg_G3_VTX_XY = packedCoord;
    reg_G3_TEXCOORD = 0x1c00000;
    reg_G3_VTX_XY = (u16) waveValue | packedCoord;
    reg_G3_END_VTXS = 0;
    WriteTexImageAndPlttRegs(&mTextureParams[2]);
    reg_G3_BEGIN_VTXS = 1;
    reg_G3_TEXCOORD = 0x2000000;
    reg_G3_VTX_XY = 0;
    reg_G3_TEXCOORD = 0x2000100;
    reg_G3_VTX_XY = 0x1000;
    reg_G3_TEXCOORD = 0x1c00100;
    reg_G3_VTX_XY = (u16) (s16) -waveValue | packedCoord;
    reg_G3_TEXCOORD = 0x1c00000;
    reg_G3_VTX_XY = packedCoord;
    reg_G3_END_VTXS = 0;
    s16 nextWaveValue;
    u32 packedNextCoord;
    s32 texCoord = 0x1c000;
    scaledCoord = MUL_FIXED12_ROUNDED(coordMultiple, coordFactor) << 12 >> 16;
    waveAngle += 0x1000;
    nextWaveValue = -0x1000;
    nextWaveValue -= MUL_FIXED12_ROUNDED(amplitude, FX_SinCosTable_[waveAngle >> 4 << 1]) >> 4;
    for (s32 segmentIndex = 1; segmentIndex < 8; segmentIndex++) {
        WriteTexImageAndPlttRegs(&mTextureParams[0]);
        u32 packedTexCoord = (u16) (texCoord << 8 >> 16) << 16;
        reg_G3_BEGIN_VTXS = 1;
        reg_G3_TEXCOORD = packedTexCoord;
        reg_G3_VTX_XY = (u16) waveValue | (u16) coord << 16;
        reg_G3_TEXCOORD = packedTexCoord | 0x100;
        reg_G3_VTX_XY = (u16) coord << 16;
        u32 nextPackedTexCoord = (u16) (s16) (nextTexCoord >> 8) << 16;
        reg_G3_TEXCOORD = nextPackedTexCoord | 0x100;
        packedNextCoord = (u16) scaledCoord << 16;
        reg_G3_VTX_XY = packedNextCoord;
        reg_G3_TEXCOORD = nextPackedTexCoord;
        reg_G3_VTX_XY = (u16) nextWaveValue | packedNextCoord;
        reg_G3_END_VTXS = 0;
        WriteTexImageAndPlttRegs(&mTextureParams[2]);
        reg_G3_BEGIN_VTXS = 1;
        reg_G3_TEXCOORD = packedTexCoord;
        reg_G3_VTX_XY = (u16) coord << 16;
        reg_G3_TEXCOORD = packedTexCoord | 0x100;
        reg_G3_VTX_XY = (u16) (s16) -waveValue | (u16) coord << 16;
        reg_G3_TEXCOORD = nextPackedTexCoord | 0x100;
        reg_G3_VTX_XY = (u16) (s16) -nextWaveValue | packedNextCoord;
        reg_G3_TEXCOORD = nextPackedTexCoord;
        reg_G3_VTX_XY = packedNextCoord;
        reg_G3_END_VTXS = 0;
        waveValue = nextWaveValue;
        coord = scaledCoord;
        texCoord = nextTexCoord;
        nextTexCoord -= 0x4000;
        coordMultiple += 0x4000;
        scaledCoord = MUL_FIXED12_ROUNDED(coordMultiple, coordFactor) << 12 >> 16;
        waveAngle += 0x1000;
        nextWaveValue = -0x1000;
        nextWaveValue -= MUL_FIXED12_ROUNDED(amplitude, FX_SinCosTable_[waveAngle >> 4 << 1]) >> 4;
    }
    WriteTexImageAndPlttRegs(&mTextureParams[1]);
    u16 coordPlusOne = (s16) (coord + 0x1000);
    reg_G3_BEGIN_VTXS = 1;
    reg_G3_TEXCOORD = 0x1000000;
    reg_G3_VTX_XY = packedNextCoord | 0xf000;
    reg_G3_TEXCOORD = 0x1000100;
    reg_G3_VTX_XY = packedNextCoord;
    reg_G3_TEXCOORD = 0x100;
    reg_G3_VTX_XY = coordPlusOne << 16;
    reg_G3_TEXCOORD = 0;
    reg_G3_VTX_XY = coordPlusOne << 16 | 0xf000;
    reg_G3_END_VTXS = 0;
    WriteTexImageAndPlttRegs(&mTextureParams[3]);
    reg_G3_BEGIN_VTXS = 1;
    reg_G3_TEXCOORD = 0x1000000;
    reg_G3_VTX_XY = packedNextCoord;
    reg_G3_TEXCOORD = 0x1000100;
    reg_G3_VTX_XY = packedNextCoord | 0x1000;
    reg_G3_TEXCOORD = 0x100;
    reg_G3_VTX_XY = coordPlusOne << 16 | 0x1000;
    reg_G3_TEXCOORD = 0;
    reg_G3_VTX_XY = coordPlusOne << 16;
    reg_G3_END_VTXS = 0;
}

static inline void WriteTranslationXYZ(s32 translationX, s32 translationY, s32 translationZ) {
    reg_G3_MTX_TRANS = translationX;
    reg_G3_MTX_TRANS = translationY;
    reg_G3_MTX_TRANS = translationZ;
}

static inline void WriteScaleXYZ(s32 scaleX, s32 scaleY, s32 scaleZ) {
    reg_G3_MTX_SCALE = scaleX;
    reg_G3_MTX_SCALE = scaleY;
    reg_G3_MTX_SCALE = scaleZ;
}

s32 WaveQuadDrawer::SetHeightAndComputeScaledHeight(s32 height) {
    mHeight = height;
    s32 coordFactor = MUL_FIXED12_ROUNDED((height >> 1) + 0x20000, 0x80);
    mCoordFactor = coordFactor;
    return MUL_FIXED12_ROUNDED(coordFactor, 0x20000);
}

void WaveQuadDrawer::DrawAtPosition(Vector *position) {
    WriteTranslationXYZ(position->x, position->y, position->z);
    WriteScaleXYZ(0x10000, 0x10000, 0x10000);
    s32 height = mHeight;
    reg_G3_DIF_AMB = ComputeWhiteToRedColor(height) | 0x8000;
    reg_G3_SPE_EMI = 0;
    reg_G3_POLYGON_ATTR = 0x1f00c0;
    reg_G3_MTX_MODE = 3;
    reg_G3_MTX_IDENTITY = 0;
    reg_G3_MTX_MODE = 2;
    DrawWaveQuads(height);
}
