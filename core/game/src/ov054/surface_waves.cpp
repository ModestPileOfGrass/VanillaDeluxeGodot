#include "ov054/surface_waves.h"
#include "types.h"
#include "main/display_and_geometry_init.h"
#include "main/halt_screen_and_irq_wait.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/quad_grid.h"
#include "ov054/common.h"
#include "registers.h"
#include "cpu_clear_copy_fill_bytes.h"

const u16 gRippleAnglesPerCall[4] = {0x1000, 0x800, 0xaaa, 0};

static inline u16 GetSurfaceWavesFirstAngle(SurfaceWaves *surfaceWaves) {
    return surfaceWaves->mFirstAngle;
}

void Ripple::DecayHeights() {
    s32 *heightCursor = &mHeights[0];
    s32 *heightsEnd = &mHeights[64];
    do {
        *heightCursor -= *heightCursor >> 4;
        heightCursor++;
    } while (heightCursor < heightsEnd);
}

void Ripple::PushSampleAndDecayHeights() {
    s32 sine = FX_SinIdx(mAngle);
    s32 headIndex = mHeadIndex & 0x3f;
    mHeights[headIndex] = MUL_FIXED12_ROUNDED(sine, mAmplitude);
    mHeadIndex = (headIndex + 1) & 0x3f;
    DecayHeights();
}

void Ripple::NopHandler() {}

void Ripple::AdvanceActive() {
    mTimer -= 1;
    if (mTimer == 0) {
        mHandlerFunc = &Ripple::NopHandler;
        return;
    }
    mAmplitude -= mAmplitude >> 3;
    mAngle += mAnglePerCall;
    PushSampleAndDecayHeights();
}

const u32 gRippleAmplitudes[4] = {0x8000, 0x10000, 0x20000, 0x40000};

void Ripple::ResetAnglePerCallAndStop(u8 anglePerCallIndex) {
    mAnglePerCall = gRippleAnglesPerCall[anglePerCallIndex];
    mHandlerFunc = &Ripple::NopHandler;
}

void Ripple::AdvanceHandlerFunc() {
    (this->*mHandlerFunc)();
}

void Ripple::StartAtPosition(s32 posX, u32 amplitude) {
    MIi_CpuClear32(0, this, 0x100);
    mHandlerFunc = &Ripple::AdvanceActive;
    mPosX = posX;
    mAmplitude = amplitude;
    mAngle = mAnglePerCall;
    mTimer = 0x60;
    mHeadIndex = 0;
    PushSampleAndDecayHeights();
}

void SurfaceWaves::AddSineWaves(s32 positionX) {
    const WaveParameters *parameters = mParameters;
    u16 firstAngle =
        GetSurfaceWavesFirstAngle(this) + (u16) (((s64) positionX * parameters->mFirstAngleScale + 0x800 >> 12));
    s32 *firstColumnCursor = &mStrip.mColumnHeights[0];
    s32 *firstColumnEnd = firstColumnCursor + 0xe0;
    do {
        s32 firstSine = FX_SinIdx(firstAngle);
        *firstColumnCursor += (s32) ((s64) firstSine * parameters->mFirstAmplitude + 0x800 >> 12);
        firstAngle += parameters->mFirstAnglePerColumn;
        firstColumnCursor++;
    } while (firstColumnCursor < firstColumnEnd);
    u16 secondAngle = mSecondAngle + (u16) (((s64) positionX * parameters->mSecondAngleScale + 0x800 >> 12));
    s32 *secondColumnCursor = &mStrip.mColumnHeights[0];
    s32 *secondColumnEnd = secondColumnCursor + 0xe0;
    do {
        s32 secondSine = FX_SinIdx(secondAngle);
        *secondColumnCursor += (s32) ((s64) secondSine * parameters->mSecondAmplitude + 0x800 >> 12);
        secondAngle += parameters->mSecondAnglePerColumn;
        secondColumnCursor++;
    } while (secondColumnCursor < secondColumnEnd);
}

void SurfaceWaves::ClampColumnHeights() {
    WaveStrip *strip = &mStrip;
    s32 *columnCursor = &strip->mColumnHeights[0];
    s32 *columnEnd = &strip->mColumnHeights[224];
    do {
        s32 columnHeight = *columnCursor;
        if (columnHeight > 0x40000) {
            *columnCursor = 0x40000;
        } else if (columnHeight < -0x40000) {
            *columnCursor = -0x40000;
        } else if (columnHeight <= 0x800 && columnHeight >= -0x800) {
            *columnCursor = 0;
        }
        columnCursor++;
    } while (columnCursor < columnEnd);
}

void SurfaceWaves::SetupRowOrHalt(TextureHolder *textureHolder, u32 rowIndex) {
    if (rowIndex >= 3) {
        HaltWithRegisters();
    }
    const WaveParameters *row = &gWaveParameters[rowIndex];
    mParameters = row;
    mHorizontalShift = 0;
    mStrip.ResetImages(textureHolder, row->mImageFrameCounts);
    u8 anglePerCallIndex = mParameters->mRippleAnglePerCallIndex;
    Ripple *ripple = &mRipples[0];
    do {
        ripple->ResetAnglePerCallAndStop(anglePerCallIndex);
        ripple++;
    } while (ripple < &mRipples[8]);
    mFirstAngle = 0;
    mSecondAngle = 0;
    mNextRipple = 0;
}

void SurfaceWaves::Advance() {
    Ripple *ripple = &mRipples[0];
    const WaveParameters *parameters = mParameters;
    u16 firstAnglePerCall;
    firstAnglePerCall = parameters->mFirstAnglePerCall;
    mFirstAngle -= firstAnglePerCall;
    mSecondAngle -= parameters->mSecondAnglePerCall;
    mStrip.AdvanceImage();
    Ripple *ripplesEnd = &mRipples[8];
    do {
        ripple->AdvanceHandlerFunc();
        ripple++;
    } while (ripple < ripplesEnd);
}

void SurfaceWaves::UpdateColumnHeights(Vector *position, Vector *stripPosition) {
    MIi_CpuClear32(0, &mStrip, 0x380);
    AddSineWaves(stripPosition->x + mHorizontalShift);
    Ripple *ripple = &mRipples[0];
    Ripple *ripplesEnd = &mRipples[8];
    do {
        BOOL handlerIsNop = ripple->mHandlerFunc == &Ripple::NopHandler;
        if (handlerIsNop == 0) {
            Vector ripplePosition(ripple->mPosX, position->y, position->z);
            CallWrapPositionFunc(&ripplePosition, NULL, 1);
            ripplePosition.x -= stripPosition->x;
            s32 columnIndex = ripplePosition.x >> 13;
            s32 historyOffset = 0;
            s32 newestHeight = ripple->mHeights[(ripple->mHeadIndex - 1) & 0x3f];
            if ((u32) columnIndex < 0xe0) {
                mStrip.mColumnHeights[columnIndex] += newestHeight;
            }
            historyOffset--;
            s32 higherColumnIndex = columnIndex;
            s32 lowerColumnIndex = columnIndex;
            do {
                higherColumnIndex++;
                s32 sampleHeight = ripple->mHeights[((ripple->mHeadIndex - 1) + historyOffset) & 0x3f];
                if ((u32) higherColumnIndex < 0xe0) {
                    mStrip.mColumnHeights[higherColumnIndex] += sampleHeight;
                }
                lowerColumnIndex--;
                if ((u32) lowerColumnIndex < 0xe0) {
                    mStrip.mColumnHeights[lowerColumnIndex] += sampleHeight;
                }
                historyOffset--;
            } while (historyOffset > -0x40);
        }
        ripple++;
    } while (ripple < ripplesEnd);
}

void SurfaceWaves::Draw(Vector *position, s32 alpha) {
    Vector maskedPosition;
    maskedPosition.x = position->x;
    maskedPosition.y = position->y;
    maskedPosition.z = position->z;
    maskedPosition.x &= -0x10000;
    Vector stripPosition = maskedPosition;
    CallWrapPositionFunc(&stripPosition, NULL, 1);
    if (gWrapLevel == 1) {
        stripPosition.x = -0x10000;
    }
    UpdateColumnHeights(&maskedPosition, &stripPosition);
    ClampColumnHeights();
    mStrip.Draw(&stripPosition, alpha, mParameters->mTextureScale);
}

void SurfaceWaves::AddRipple(s32 posX, u32 amplitudeIndex) {
    if (amplitudeIndex >= 4) {
        return;
    }
    s32 rippleIndex = mNextRipple & 7;
    mRipples[rippleIndex].StartAtPosition(posX, gRippleAmplitudes[amplitudeIndex]);
    mNextRipple = rippleIndex + 1;
}

const WaveParameters gWaveParameters[3] = {{1092, 2114, 0xd00, 0x888, 0xd00, 0x1084, 0x6ee, 0xf632, 0x1000, 4, 0},
                                           {1236, 2520, 0x1f00, 0x9a9, 0x1a00, 0x13b1, 0x26a, 0xfd8a, 0xc00, 6, 1},
                                           {1024, 1927, 0x1900, 0x800, 0x1900, 0xf0f, 0x280, 0xfcb5, 0x1000, 4, 2}};

void WaveStrip::CopyImageParams(TextureHolder *textureHolder) {
    u32 *imageParamCursor = &mImageParams[0];
    for (u32 imageIndex = 0; imageIndex < 8; imageIndex++) {
        *imageParamCursor++ = textureHolder->GetTexImageParam(imageIndex) | 0x10000;
    }
    mTextureParams.mTexPlttBase = textureHolder->GetPlttBase(0);
}

void WaveStrip::ResetImages(TextureHolder *textureHolder, u8 imageFrameCount) {
    mImageFrameCounts = imageFrameCount;
    CopyImageParams(textureHolder);
    mCurrentImageParam = &mImageParams[0];
    mTextureParams.mTexImageParam = mImageParams[0];
    mImageTimer = imageFrameCount;
}

void WaveStrip::AdvanceImage() {
    mImageTimer -= 1;
    if (mImageTimer != 0) {
        return;
    }
    mImageTimer = mImageFrameCounts;
    u32 *nextImageParam = mCurrentImageParam + 1;
    if (nextImageParam == &mImageParams[8]) {
        nextImageParam = &mImageParams[0];
    }
    mCurrentImageParam = nextImageParam;
    mTextureParams.mTexImageParam = *nextImageParam;
}

void WaveStrip::Draw(Vector *position, u32 alpha, s32 textureScale) {
    s32 posZ = position->z;
    s32 posY = position->y;
    s32 posX = position->x;
    reg_G3_MTX_TRANS = posX;
    reg_G3_MTX_TRANS = posY;
    reg_G3_MTX_TRANS = posZ;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = 0x40000;
    SetDifAmbAndSpeEmi();
    reg_G3_POLYGON_ATTR = 0x4000080 | (alpha << 16);
    ResetTextureMatrix();
    TextureParams *textureParams = &mTextureParams;
    SetTexImageParamAndPlttBase(textureParams);
    reg_G3_BEGIN_VTXS = 3;
    s32 firstRoundedHeight = (mColumnHeights[0] + 0x800) & -0x1000;
    u16 firstHeightHigh = firstRoundedHeight << 10 >> 16;
    u16 firstTexCoordHigh = MUL_FIXED12_ROUNDED(firstRoundedHeight + 0x1e0000, textureScale) << 8 >> 16;
    reg_G3_TEXCOORD = 0;
    reg_G3_VTX_16 = firstHeightHigh << 16;
    reg_G3_VTX_16 = 0;
    reg_G3_TEXCOORD = firstTexCoordHigh << 16;
    reg_G3_VTX_XY = 0x88000000;
    s32 *columnHeightCursor = &mColumnHeights[1];
    s32 columnVertexCoord = 0x80;
    s32 columnTexCoord = 0x20;
    do {
        s32 roundedHeight = (*columnHeightCursor + 0x800) & -0x1000;
        u16 texCoordLow = (s16) columnTexCoord;
        u16 heightHigh = roundedHeight << 10 >> 16;
        u16 vertexCoordLow = (s16) columnVertexCoord;
        reg_G3_TEXCOORD = texCoordLow;
        reg_G3_VTX_XY = vertexCoordLow | heightHigh << 16;
        u16 texCoordHigh = MUL_FIXED12_ROUNDED(roundedHeight + 0x1e0000, textureScale) << 8 >> 16;
        reg_G3_TEXCOORD = texCoordLow | texCoordHigh << 16;
        reg_G3_VTX_XY = vertexCoordLow | 0x88000000;
        columnHeightCursor++;
        columnVertexCoord += 0x80;
        columnTexCoord += 0x20;
    } while (columnHeightCursor < (s32 *) textureParams);
    reg_G3_END_VTXS = 0;
}
