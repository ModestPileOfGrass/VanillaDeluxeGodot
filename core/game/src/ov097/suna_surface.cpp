#include "ov097/suna_surface.h"
#include "geometry_flush_and_node_opcodes.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "main/kind_overlays.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/file_slot_loading.h"
#include "main/textured_strip.h"
#include "ov097/common.h"
#include "autoload_2/process_create_delete.h"
#include "heap_block_free_and_resize.h"

const PointRecord gPointsNegativeY[12] = {{0x0, 0x0, 0x0},          {0x20000, 0x0, -0x10000}, {0x40000, 0x0, -0x30000},
                                          {0x50000, 0x0, -0x50000}, {0x58000, 0x0, -0x58000}, {0x60000, 0x0, -0x60000},
                                          {0xb0000, 0x0, -0x60000}, {0xb8000, 0x0, -0x58000}, {0xc0000, 0x0, -0x50000},
                                          {0xd0000, 0x0, -0x30000}, {0xf0000, 0x0, -0x10000}, {0x110000, 0x0, 0x0}};
ProcessKindRecord gSunaSurfaceRecord = {{CreateSunaSurface, 0xe7, 0xc2}, LoadSunaSurfaceFiles};
s32 gFillBottomYs[2] = {-0x80000, -0x100000};
const PointRecord *gPointTables[2] = {gPointsPositiveY, gPointsNegativeY};
u32 gSunaStripTextureCoords[28];
s16 gSunaStripPoints[56];
const PointRecord gPointsPositiveY[12] = {{0x0, 0x0, 0x0},         {0x20000, 0x0, 0x10000}, {0x40000, 0x0, 0x30000},
                                          {0x50000, 0x0, 0x50000}, {0x58000, 0x0, 0x58000}, {0x68000, 0x0, 0x60000},
                                          {0xa8000, 0x0, 0x60000}, {0xb8000, 0x0, 0x58000}, {0xc0000, 0x0, 0x50000},
                                          {0xd0000, 0x0, 0x30000}, {0xf0000, 0x0, 0x10000}, {0x110000, 0x0, 0x0}};
SunaSurfaceFn gStateEnterFuncsOv097[4] = {&SunaSurface::NopEnterUntilFlagSetState, &SunaSurface::NopEnterRampUpState,
                                          &SunaSurface::NopEnterUntilFlagClearState,
                                          &SunaSurface::NopEnterRampDownState};
SunaSurfaceFn gStateAdvanceFuncsOv097[4] = {&SunaSurface::AdvanceUntilFlagSet, &SunaSurface::AdvanceRampUpState,
                                            &SunaSurface::AdvanceUntilFlagClear, &SunaSurface::AdvanceRampDownState};

Process *CreateSunaSurface(void) {
    return new SunaSurface();
}

s32 SunaSurface::TryInitOnCreate() {
    u32 i;
    SunaSurfaceCreationView creationValue;
    creationValue.mWord = mCreationParam;
    if (!TryCreateFittedHeap(0x40, gProcessHeap)) {
        return FALSE;
    }
    for (i = 0; i < 2; i++) {
        if (!mTexture.TryReadImageParam(&mTextureImageParams[i], i)) {
            return FALSE;
        }
        mTextureImageParams[i] |= 0x30000;
    }
    mTextureImageParams[1] &= ~0x20000;
    if (!mTexture.TryReadPaletteBase(&mTexturePaletteBase, 0)) {
        return FALSE;
    }
    mPos.z = 0;
    mUsesFractionEase = creationValue.mFields.mEaseKind & 1;
    mScale.x = 0x100000;
    mScale.y = 0x100000;
    mScale.z = 0x100000;
    SetState(SUNA_SURFACE_STATE_UNTIL_FLAG_SET);
    mHeightFraction.Reset(0x400, 0x180, 0, 0x7fffffff);
    u8 shapeIndex = creationValue.mFields.mShapeIndex & 1;
    const PointRecord *shapePoints = gPointTables[shapeIndex];
    mFillBottomY = gFillBottomYs[shapeIndex];
    for (i = 0; i < 12; i++) {
        mPoints[i].mX = shapePoints[i].mX - 0x80000;
        mPoints[i].mY = shapePoints[i].mY;
        mPointRanges[i].mX = shapePoints[i].mY;
        mPointRanges[i].mY = shapePoints[i].mTargetY;
    }
    for (i = 0; i < 11; i++) {
        mSegments[i].SetupFromArgs(this, mPoints[i].mX, mPoints[i].mY, (mPoints + 1)[i].mX, (mPoints + 1)[i].mY);
        mSegments[i].mLineFlags |= 0x23;
        mSegments[i].mCarryByMovement = 1;
        mSegments[i].mTileType = 14;
        mSegments[i].AddToList();
    }
    mPendingReactions = 1;
    return TRUE;
}

BOOL SunaSurface::TryCreateModelsOrLocateTexture() {
    return mTexture.LocateTexture(FindSlotFileData(FILE_ENEMY_I_SUNA_NSBTX)) != 0;
}

s32 SunaSurface::Release() {
    return TRUE;
}

void SunaSurface::NotifyEndRequested() {}

s32 SunaSurface::DrawObject() {
    s32 i;
    s16 column;
    u32 *textureCoords = gSunaStripTextureCoords;
    s16 *stripPoints = gSunaStripPoints;
    s32 height;
    PlaneVector *points = mPoints;
    Vector drawPos = mPos;
    if (gZoom[gCurrentSlot] != 0x1000) {
        drawPos.y -= 0x1000;
    }
    column = (points->mX - 0x2000) >> 8;
    height = points->mY;
    *textureCoords++ = (u16) column;
    *textureCoords++ = (u16) (s16) ((points->mX - 0x2000) >> 8) | 0x1000000;
    *stripPoints++ = column;
    *stripPoints++ = height >> 8;
    *stripPoints++ = column;
    *stripPoints++ = (height - 0x10000) >> 8;
    for (i = 0; i < 12; i++) {
        column = points->mX >> 8;
        height = points->mY;
        *textureCoords++ = (u16) column;
        *textureCoords++ = (u16) (s16) (points->mX >> 8) | 0x1000000;
        *stripPoints++ = column;
        *stripPoints++ = height >> 8;
        *stripPoints++ = column;
        *stripPoints++ = (height - 0x10000) >> 8;
        points++;
    }
    column = (points[-1].mX + 0x2000) >> 8;
    height = points[-1].mY;
    *textureCoords++ = (u16) column;
    *textureCoords++ = (u16) (s16) ((points[-1].mX + 0x2000) >> 8) | 0x1000000;
    *stripPoints++ = column;
    *stripPoints++ = height >> 8;
    *stripPoints++ = column;
    *stripPoints++ = (height - 0x10000) >> 8;
    gStripPoints = (u16 *) gSunaStripPoints;
    gStripTextureCoords = gSunaStripTextureCoords;
    gStripScale.x = mScale.x;
    gStripScale.y = mScale.y;
    gStripScale.z = mScale.z;
    gStripPointCount = 0x1c;
    gStripTextureImageParam = mTextureImageParams[1];
    gStripTexturePaletteBase = mTexturePaletteBase;
    DrawTexturedStrip(&drawPos);
    u32 *lowerTextureCoords = gSunaStripTextureCoords;
    s16 *lowerStripPoints = gSunaStripPoints;
    PlaneVector *lowerPoints = mPoints;
    s32 fillBottom;
    s16 lowerEdge;
    s16 bottomEdge;
    s16 lowerColumn;
    s32 lowerHeight;
    {
        lowerColumn = (lowerPoints->mX - 0x2000) >> 8;
        lowerHeight = lowerPoints->mY;
        fillBottom = mFillBottomY;
        lowerEdge = (lowerHeight - 0x10000) >> 8;
        bottomEdge = fillBottom >> 8;
        gSunaStripTextureCoords[0] = (u16) lowerColumn;
        gSunaStripTextureCoords[1] =
            (u16) (s16) ((lowerPoints->mX - 0x2000) >> 8) | ((u16) (s16) (-(mFillBottomY + 0x10000) >> 8) << 16);
        gSunaStripPoints[1] = lowerEdge;
        gSunaStripPoints[3] = bottomEdge;
        lowerTextureCoords += 2;
        lowerStripPoints += 4;
    }
    for (i = 0; i < 12; i++) {
        lowerColumn = (lowerPoints->mX) >> 8;
        lowerHeight = lowerPoints->mY;
        fillBottom = mFillBottomY;
        lowerEdge = (lowerHeight - 0x10000) >> 8;
        bottomEdge = fillBottom >> 8;
        *lowerTextureCoords++ = (u16) lowerColumn;
        *lowerTextureCoords++ =
            (u16) (s16) ((lowerPoints->mX) >> 8) | ((u16) (s16) (-(mFillBottomY + 0x10000) >> 8) << 16);
        lowerStripPoints++;
        *lowerStripPoints++ = lowerEdge;
        lowerStripPoints++;
        *lowerStripPoints++ = bottomEdge;
        lowerPoints++;
    }
    lowerColumn = (lowerPoints[-1].mX + 0x2000) >> 8;
    lowerHeight = lowerPoints[-1].mY;
    fillBottom = mFillBottomY;
    lowerEdge = (lowerHeight - 0x10000) >> 8;
    bottomEdge = fillBottom >> 8;
    *lowerTextureCoords++ = (u16) lowerColumn;
    *lowerTextureCoords++ =
        (u16) (s16) ((lowerPoints[-1].mX + 0x2000) >> 8) | ((u16) (s16) (-(mFillBottomY + 0x10000) >> 8) << 16);
    lowerStripPoints[1] = lowerEdge;
    lowerStripPoints[3] = bottomEdge;
    lowerStripPoints += 4;
    gStripTextureImageParam = mTextureImageParams[0];
    DrawTexturedStripVertices();
    return TRUE;
}

BOOL SunaSurface::AdvanceNormalState() {
    AdvanceState();
    for (s32 i = 0; i < 11; i++) {
        mSegments[i].RefreshPointsFromOwner();
    }
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

void SunaSurface::NopEnterUntilFlagSetState() {}

void SunaSurface::AdvanceUntilFlagSet() {
    if ((gFlags & mFlagMask) != 0) {
        SetState(SUNA_SURFACE_STATE_RAMP_UP);
    }
}

void SunaSurface::NopEnterRampUpState() {}

void SunaSurface::AdvanceRampUpState() {
    s32 heightFraction;
    s32 i;
    if (mUsesFractionEase != 0) {
        heightFraction = mHeightFraction.AdvanceFractionToTarget(0x1000, 0x80, 0x100, 16);
    } else {
        heightFraction = mHeightFraction.AdvanceSpringToTarget(0x1000, 0);
    }
    if (mHeightFraction.mReached != 0) {
        SetState(SUNA_SURFACE_STATE_UNTIL_FLAG_CLEAR);
    }
    for (i = 0; i < 12; i++) {
        s32 heightSpan = mPointRanges[i].mY - mPointRanges[i].mX;
        mPoints[i].mY = (((s64) heightSpan * heightFraction + 0x800) >> 12);
    }
    for (i = 0; i < 11; i++) {
        mSegments[i].SortCoordinatesLeftToRight(mPoints[i].mX, mPoints[i].mY, mPoints[i + 1].mX, mPoints[i + 1].mY);
    }
}

void SunaSurface::NopEnterUntilFlagClearState() {}

void SunaSurface::AdvanceUntilFlagClear() {
    if ((gFlags & mFlagMask) == 0) {
        SetState(SUNA_SURFACE_STATE_RAMP_DOWN);
    }
}

void SunaSurface::NopEnterRampDownState() {}

void SunaSurface::AdvanceRampDownState() {
    if ((gFlags & mFlagMask) != 0) {
        SetState(SUNA_SURFACE_STATE_RAMP_UP);
        return;
    }
    s32 heightFraction;
    s32 i;
    if (mUsesFractionEase != 0) {
        heightFraction = mHeightFraction.AdvanceFractionToTarget(0, 0x80, 0x100, 16);
    } else {
        heightFraction = mHeightFraction.AdvanceFractionToTarget(0, 0x100, 0x100, 16);
    }
    if (mHeightFraction.mReached != 0) {
        SetState(SUNA_SURFACE_STATE_UNTIL_FLAG_SET);
    }
    for (i = 0; i < 12; i++) {
        s32 heightSpan = mPointRanges[i].mY - mPointRanges[i].mX;
        mPoints[i].mY = (((s64) heightSpan * heightFraction + 0x800) >> 12);
    }
    for (i = 0; i < 11; i++) {
        mSegments[i].SortCoordinatesLeftToRight(mPoints[i].mX, mPoints[i].mY, mPoints[i + 1].mX, mPoints[i + 1].mY);
    }
}

void SunaSurface::SetState(s32 state) {
    mState = state;
    mStateFunc = gStateAdvanceFuncsOv097[state];
    mEnterPending = 1;
}

void SunaSurface::AdvanceState() {
    if (mEnterPending != 0) {
        (this->*gStateEnterFuncsOv097[mState])();
        mEnterPending = 0;
    }
    (this->*mStateFunc)();
}

BOOL LoadSunaSurfaceFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_SUNA_NSBTX, 0);
    return TRUE;
}
