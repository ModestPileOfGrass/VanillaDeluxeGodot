#include "ov010/tiled_part_quad_bar.h"
#include "main/sound_requests.h"
#include "ov000/collider.h"
#include "ov000/tile_contact.h"
#include "types.h"
#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "ov010/quad_grid.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "background_pointer_getters.h"
#include "geometry_flush_and_node_opcodes.h"
#include "ov010/curve_weight.h"
#include "ov010/hanging_strip.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"
#include "func_step.h"

const ColliderParams gTiledPartQuadBarColliderParams = {0, 0, 0x10000, 0x10000, 4,
                                                        7, 2, 0x18,    0,       ResolveEnemyOrPlayerContact};
const ColliderParams gHiddenBlockColliderParams = {0, 0, 0x8000, 0x8000, 4,
                                                   0, 3, 0,      0,      HiddenBlock::ShiftPlayerAndFlagUpwardContact};

Process *CreateTiledPartQuadBar(void) {
    return new TiledPartQuadBar;
}

BOOL TiledPartQuadBar::TryCreateModelsOrLocateTexture() {
    return TryFillPartQuadBarTextureParams(mPartQuadBar.mTextureParams);
}

void NopPartQuadBarBoundsCallback(void) {}

void NopPartQuadBarUndersideContact(void) {}

void NopPartQuadBarSideContact(void) {}

// mKind: kinds 0 to 24 are full-tile bars (0 to 16 vertical, 17 to 24 horizontal); kinds 25 to 49 are the half-tile
// bars of the same layout (25 to 41 vertical, 42 to 49 horizontal), so kind - 25 indexes the part-kind tables.
#define TILED_PART_QUAD_BAR_FULL_VERTICAL_LAST 16
#define TILED_PART_QUAD_BAR_FULL_HORIZONTAL_LAST 24
#define TILED_PART_QUAD_BAR_HALF_FIRST 25
#define TILED_PART_QUAD_BAR_HALF_VERTICAL_LAST 41
#define TILED_PART_QUAD_BAR_REVERSED_FULL 21
#define TILED_PART_QUAD_BAR_REVERSED_HALF 46

// AdvanceEndTimerAlternateOffset: frames the bar shakes before its tiles are written back.
#define TILED_PART_QUAD_BAR_SHAKE_FRAMES 0xb4

BOOL TiledPartQuadBar::SetCurrentFunc(TiledPartQuadBarFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_ENTER;
            (this->*mCurrentFunc)(funcArgument);
        }
    }
    return TRUE;
}

BOOL TiledPartQuadBar::AdvanceRotateAndAccelerate(s32 handlerArg) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mVelocity.y = 0x6000;
        mAcceleration.y = 0x400;
        if (mDirection == TILED_PART_QUAD_BAR_DIRECTION_POSITIVE_X) {
            mVelocity.x = 0x7000;
            mAcceleration.x = -0x100;
        } else {
            mVelocity.x = -0x7000;
            mAcceleration.x = 0x100;
        }
        if (mSlotIndex <= 1) {
            AddScore(mSlotIndex, 100);
        }
        Vector transientPos(mInitialPos);
        transientPos.x += 0x10000;
        s32 heightOffset = mLengthInTiles;
        if ((heightOffset & 1) == 0) {
            heightOffset = heightOffset << 16;
        } else {
            heightOffset = (heightOffset << 16) + 0x8000;
        }
        if (mKind != 1 && mKind != 26) {
            transientPos.y -= heightOffset;
        }
        AddTransientToPool(21, &transientPos, 0, mDirection, mSlotIndex, mHalfTileBit | mSetIndex);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mKind == 1 || mKind == 26) {
            if (mDirection == TILED_PART_QUAD_BAR_DIRECTION_POSITIVE_X) {
                mRotation.mAngleZ += 0x800;
            } else {
                mRotation.mAngleZ -= 0x800;
            }
        } else {
            if (mDirection == TILED_PART_QUAD_BAR_DIRECTION_POSITIVE_X) {
                mRotation.mAngleZ -= 0x800;
            } else {
                mRotation.mAngleZ += 0x800;
            }
        }
        mVelocity.x += mAcceleration.x;
        mVelocity.y -= mAcceleration.y;
        AdvancePositionByAngle();
    }
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

BOOL TiledPartQuadBar::AdvanceEndTimerAlternateOffset(s32 handlerArg) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCollider.SetupCollider(this, &gTiledPartQuadBarColliderParams, 0);
        mEndTimer = TILED_PART_QUAD_BAR_SHAKE_FRAMES;
        StartSoundId(SE_EMY_BATTAN_WALK, &mPos);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep == FUNC_STEP_EXIT) {
        mCollider.RemoveFromColliderList();
    } else {
        mEndTimer = mEndTimer - 1;
        if (mEndTimer == 0) {
            WriteTileRun(mInitialPos.x, mInitialPos.y, (u8) mLengthInTiles, mKind, mSetIndex);
            mPos.x = mHomePos.x;
            RequestEndAndAdjustEntry(1);
        } else if ((mEndTimer & 2) != 0) {
            mDrawOffsetX = 0x2000;
        } else {
            mDrawOffsetX = -0x2000;
        }
    }
    return TRUE;
}

BOOL TiledPartQuadBar::AdvanceMoveAndShorten(s32 handlerArg) {
    s32 distance;
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mOffsetTileCount = 1;
        mShortenAmount = 1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep == FUNC_STEP_EXIT) {
        mBounds.RemoveFromList();
    } else {
        switch (mDirection) {
            case TILED_PART_QUAD_BAR_DIRECTION_POSITIVE_X:
                distance = mPos.x - mHomePos.x;
                break;
            case TILED_PART_QUAD_BAR_DIRECTION_NEGATIVE_X:
                distance = mHomePos.x - mPos.x;
                break;
            case TILED_PART_QUAD_BAR_DIRECTION_NEGATIVE_Y:
                distance = mHomePos.y - mPos.y;
                break;
            case TILED_PART_QUAD_BAR_DIRECTION_POSITIVE_Y:
                distance = mPos.y - mHomePos.y;
                break;
        }
        if (distance >= (mOffsetTileCount << 15)) {
            if ((u8) (mBounds.mScanFlags & 1) == 0) {
                u8 remainingLength = mLengthInTiles - mOffsetTileCount;
                switch (mDirection) {
                    case TILED_PART_QUAD_BAR_DIRECTION_POSITIVE_X:
                        WriteTileRun(mInitialPos.x + (mOffsetTileCount << 16), mInitialPos.y, remainingLength, mKind,
                                     mSetIndex);
                        break;
                    case TILED_PART_QUAD_BAR_DIRECTION_NEGATIVE_X:
                        WriteTileRun(mInitialPos.x - (mOffsetTileCount << 16), mInitialPos.y, remainingLength, mKind,
                                     mSetIndex);
                        break;
                    case TILED_PART_QUAD_BAR_DIRECTION_NEGATIVE_Y:
                        WriteTileRun(mInitialPos.x, mInitialPos.y - (mOffsetTileCount << 16), remainingLength, mKind,
                                     mSetIndex);
                        break;
                    case TILED_PART_QUAD_BAR_DIRECTION_POSITIVE_Y:
                        WriteTileRun(mInitialPos.x, mInitialPos.y + (mOffsetTileCount << 16), remainingLength, mKind,
                                     mSetIndex);
                        break;
                }
                RequestEndAndAdjustEntry(1);
            } else {
                mOffsetTileCount = mOffsetTileCount + 1;
                if (mSplitTileCount <= mOffsetTileCount) {
                    WriteTileRun(mInitialPos.x, mInitialPos.y - (mSplitTileCount << 16),
                                 (u8) (mLengthInTiles - mSplitTileCount), mKind, mSetIndex);
                    RequestEndAndAdjustEntry(1);
                }
            }
        } else {
            if ((u8) (mBounds.mScanFlags & 1) == 0) {
                switch (mDirection) {
                    case TILED_PART_QUAD_BAR_DIRECTION_POSITIVE_X:
                        mPos.x += 0x1000;
                        break;
                    case TILED_PART_QUAD_BAR_DIRECTION_NEGATIVE_X:
                        mPos.x -= 0x1000;
                        break;
                    case TILED_PART_QUAD_BAR_DIRECTION_NEGATIVE_Y:
                        mPos.y -= 0x1000;
                        break;
                    case TILED_PART_QUAD_BAR_DIRECTION_POSITIVE_Y:
                        mPos.y += 0x1000;
                        break;
                }
                if (mDirection < 2) {
                    mShortenAmount = mShortenAmount + 1;
                    mPartQuadBar.mLength = (mLengthInTiles << 16) - (mShortenAmount << 12);
                } else {
                    mShortenAmount = mHomePos.y - mPos.y;
                    mPartQuadBar.mLength = (mLengthInTiles << 16) - mShortenAmount;
                }
            }
        }
        mBounds.RefreshBounds();
    }
    return TRUE;
}

BOOL TiledPartQuadBar::AdvanceNormalState() {
    (this->*mCurrentFunc)(0);
    return TRUE;
}

s32 TiledPartQuadBar::DrawObject() {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    Vector drawPos(mPos);
    drawPos.x += mDrawOffsetX;
    drawPos.z += 0x1000;
    DrawAtSnappedPos(&mPartQuadBar, &drawPos, mRotation.mAngleZ);
    return 1;
}

static inline void SetBoundsSizesFromLength(TiledPartQuadBar *bar, s32 length) {
    length = (length >> 12) << 1;
    bar->mEndBoundsSize.mX = length;
    bar->mEndBoundsSize.mY = length;
    bar->mViewBoundsSize.mX = length;
    bar->mViewBoundsSize.mY = length;
}

s32 TiledPartQuadBar::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    mFlags = REACTIVE_FLAG_BLOCK_END_ON_EVENT;
    TiledPartQuadBarCreationView recordBits;
    recordBits.mWord = mCreationParam;
    mHalfTileBit = 0;
    mLengthInTiles = recordBits.mFields.mLengthInTiles;
    mSplitTileCount = recordBits.mFields.mSplitTileCount;
    mSetIndex = recordBits.mFields.mSetIndex;
    mKind = recordBits.mFields.mKind;
    mDirection = recordBits.mFields.mDirection;
    mSlotIndex = recordBits.mFields.mSlotIndex;
    mInitialPos.x = mPos.x;
    mInitialPos.y = mPos.y;
    mInitialPos.z = mPos.z;
    s32 halfLengthOrBoundsSize;
    if ((mLengthInTiles & 1) == 0) {
        halfLengthOrBoundsSize = (mLengthInTiles >> 1) << 16;
    } else {
        halfLengthOrBoundsSize = ((mLengthInTiles >> 1) << 16) + 0x8000;
    }
    switch (mKind) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
            mPos.x += 0x10000;
            mPos.y -= halfLengthOrBoundsSize;
            mBounds.InitWithBounds(this, -0x10000, halfLengthOrBoundsSize, 0x10000, -halfLengthOrBoundsSize,
                                   NopPartQuadBarBoundsCallback, (BoundsContactFn) NopPartQuadBarUndersideContact,
                                   (BoundsContactFn) NopPartQuadBarSideContact, 0, 0, NULL);
            SetBoundsSizesFromLength(this, halfLengthOrBoundsSize);
            break;
        case 25:
        case 26:
        case 27:
        case 28:
        case 29:
        case 30:
        case 31:
        case 32:
        case 33:
        case 34:
        case 35:
        case 36:
        case 37:
        case 38:
        case 39:
        case 40:
        case 41:
            mPos.x += 0x8000;
            mPos.y -= halfLengthOrBoundsSize;
            mBounds.InitWithBounds(this, -0x8000, halfLengthOrBoundsSize, 0x8000, -halfLengthOrBoundsSize,
                                   NopPartQuadBarBoundsCallback, (BoundsContactFn) NopPartQuadBarUndersideContact,
                                   (BoundsContactFn) NopPartQuadBarSideContact, 0, 0, NULL);
            mHalfTileBit = 0x100;
            SetBoundsSizesFromLength(this, halfLengthOrBoundsSize);
            break;
        case 17:
        case 18:
        case 19:
        case 20:
        case 21:
        case 22:
        case 23:
        case 24:
            mPos.x += halfLengthOrBoundsSize;
            mPos.y -= 0x10000;
            mBounds.InitWithBounds(this, -halfLengthOrBoundsSize, 0x10000, halfLengthOrBoundsSize, -0x10000,
                                   NopPartQuadBarBoundsCallback, (BoundsContactFn) NopPartQuadBarUndersideContact,
                                   (BoundsContactFn) NopPartQuadBarSideContact, 0, 0, NULL);
            SetBoundsSizesFromLength(this, halfLengthOrBoundsSize);
            break;
        case 42:
        case 43:
        case 44:
        case 45:
        case 46:
        case 47:
        case 48:
        case 49:
            mPos.x += halfLengthOrBoundsSize;
            mPos.y -= 0x8000;
            mBounds.InitWithBounds(this, -halfLengthOrBoundsSize, 0x8000, halfLengthOrBoundsSize, -0x8000,
                                   NopPartQuadBarBoundsCallback, (BoundsContactFn) NopPartQuadBarUndersideContact,
                                   (BoundsContactFn) NopPartQuadBarSideContact, 0, 0, NULL);
            mHalfTileBit = 0x100;
            SetBoundsSizesFromLength(this, halfLengthOrBoundsSize);
            break;
    }
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mRotation.mAngleZ = 0;
    u16 kindIndex = mKind;
    s32 shapeBits;
    if (kindIndex > TILED_PART_QUAD_BAR_FULL_VERTICAL_LAST) {
        if (kindIndex <= TILED_PART_QUAD_BAR_FULL_HORIZONTAL_LAST) {
            shapeBits = 1;
        } else if (kindIndex <= TILED_PART_QUAD_BAR_HALF_VERTICAL_LAST) {
            shapeBits = 2;
        } else {
            shapeBits = 3;
        }
    } else {
        shapeBits = 0;
    }
    if (kindIndex >= TILED_PART_QUAD_BAR_HALF_FIRST) {
        kindIndex -= TILED_PART_QUAD_BAR_HALF_FIRST;
    }
    mPartQuadBar.SetupLengthAndParts(mLengthInTiles << 16, mSetIndex, shapeBits, gPartQuadBarFirstPartKinds[kindIndex],
                                     gPartQuadBarLastPartKinds[kindIndex], 0);
    if (mKind == TILED_PART_QUAD_BAR_REVERSED_FULL || mKind == TILED_PART_QUAD_BAR_REVERSED_HALF) {
        mPartQuadBar.mReversed = 1;
    }
    mDrawOffsetX = 0;
    switch (mKind) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 25:
        case 26:
        case 27:
        case 28:
            SetCurrentFunc(&TiledPartQuadBar::AdvanceRotateAndAccelerate, 0);
            break;
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 17:
        case 18:
        case 19:
        case 20:
        case 29:
        case 30:
        case 31:
        case 32:
        case 33:
        case 34:
        case 35:
        case 36:
        case 37:
        case 42:
        case 43:
        case 44:
        case 45:
            mBounds.AddToList();
            SetCurrentFunc(&TiledPartQuadBar::AdvanceEndTimerAlternateOffset, 0);
            break;
        case 21:
        case 22:
        case 23:
        case 24:
        case 46:
        case 47:
        case 48:
        case 49:
            mBounds.mTileValue = 0x1000000;
            mBounds.AddToList();
            mBounds.mOptionFlags = BOUNDS_OPTION_FLAG_NO_ATTACHED_X_SHIFT;
            SetCurrentFunc(&TiledPartQuadBar::AdvanceMoveAndShorten, 0);
            break;
        case 13:
        case 14:
        case 15:
        case 16:
        case 38:
        case 39:
        case 40:
        case 41:
            mBounds.mTileValue = 0x1000000;
            mBounds.AddToList();
            SetCurrentFunc(&TiledPartQuadBar::AdvanceMoveAndShorten, 0);
            break;
    }
    return 1;
}

u16 gPartQuadBarFirstPartKinds[26] = {0, 2, 2, 0, 0, 1, 0, 2, 1, 2, 0, 2, 1, 0, 1, 0, 0, 1, 0, 0, 1, 1, 0, 0, 0, 0};
ProcessKindRecord gKindRecord211 = {{CreateTiledPartQuadBar, 0xd3, 0x101}, NULL};
u16 gPartQuadBarLastPartKinds[26] = {2, 0, 2, 0, 1, 0, 0, 1, 2, 2, 2, 0, 1, 1, 0, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0};

s32 TiledPartQuadBar::Release() {
    mBounds.RemoveFromList();
    mCollider.RemoveFromColliderList();
    return 1;
}

void TiledPartQuadBar::RequestEndOnEvent(SlotPlayer *other) {
    mBounds.RemoveFromList();
    mCollider.RemoveFromColliderList();
    this->RequestEnd();
}
