#include "ov057/w_pile_quad.h"
#include "autoload_2/process_kinds.h"
#include "ov057/common.h"
#include "ov057/wanwan_anchor.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "types.h"
#include "ov011/slot_player_state.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "heap_block_free_and_resize.h"
#include "geometry_flush_and_node_opcodes.h"
#include "ov098/common.h"
#include "func_step.h"

ProcessKindRecord gWanwanAnchorRecord = {{CreateWanwanAnchor, 0x2c, 0x3a}, LoadWPileNsbtxAndWanwanFiles};

const s32 gChainLinkScale = 0x1000;

Process *CreateWanwanAnchor(void) {
    return new WanwanAnchor;
}

BOOL LoadWPileNsbtxAndWanwanFiles(void) {
    LoadWPileNsbtx();
    LoadWanwanFiles();
    return TRUE;
}

BOOL WanwanAnchor::TryCreateModelsOrLocateTexture() {
    return mQuad.TryLocateWPileTexture();
}

BOOL WanwanAnchor::SetCurrentFunc(WanwanAnchorFn newFunc, s32 argument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(argument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(argument);
    }
    return TRUE;
}

void WanwanAnchor::AdvanceCurrentFunc(s32 argument) {
    (this->*mCurrentFunc)(argument);
}

void WanwanAnchor::CreateWanwans(s32 count) {
    s32 *idPtr = &mWanwanId;
    idPtr[1] = count;
    Vector startPos(mPos.x, mPos.y, 0x81000);
    s32 *endPtr = idPtr + count;
    for (; idPtr < endPtr; idPtr++) {
        Process *wanwanProcess = CreateWithStartValues(PROCESS_KIND_WANWAN, 0, &startPos, NULL, NULL, NULL);
        if (wanwanProcess != NULL) {
            *idPtr = wanwanProcess->mId;
        } else {
            *idPtr = 0;
        }
    }
}

void WanwanAnchor::RequestEndWanwans() {
    s32 *idPtr = &mWanwanId;
    s32 *endPtr = idPtr + idPtr[1];
    for (; idPtr < endPtr; idPtr++) {
        if (*idPtr != 0) {
            Wanwan *wanwanProcess = FindObjectById<Wanwan>(*idPtr);
            if (wanwanProcess == NULL) {
                *idPtr = 0;
            } else {
                wanwanProcess->RequestEndUnlessFlying();
                *idPtr = 0;
            }
        }
    }
}

void WanwanAnchor::StartWanwansMovingAway() {
    s32 *idPtr = &mWanwanId;
    s32 *endPtr = idPtr + idPtr[1];
    for (; idPtr < endPtr; idPtr++) {
        if (*idPtr != 0) {
            Wanwan *wanwanProcess = FindObjectById<Wanwan>(*idPtr);
            if (wanwanProcess == NULL) {
                *idPtr = 0;
            } else {
                wanwanProcess->StartMovingAwayFromAnchor();
                *idPtr = 0;
            }
        }
    }
}

s32 WanwanAnchor::ComputeGroundPoundLevel() {
    TileContact *contact = mBounds.mAttachedContacts[0];
    while (contact != NULL) {
        SlotPlayerState *player = (SlotPlayerState *) contact->mOwner;
        if (player != NULL) {
            BOOL isPlayerGroup = player->mGroup == 1;
            if (isPlayerGroup) {
                if ((player->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
                    BOOL isGiant = player->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
                    return isGiant ? 2 : 1;
                }
            }
        }
        contact = contact->mNextAttached[0];
    }
    return 0;
}

void WanwanAnchor::RefreshBoundsFromHeight() {
    s32 height = mHeight;
    PlaneVector *topLeftPtr = &mBounds.mLocalTopLeft;
    PlaneVector topLeft = *topLeftPtr;
    PlaneVector *bottomRightPtr = &mBounds.mLocalBottomRight;
    PlaneVector bottomRight = *bottomRightPtr;
    topLeft.mY = height;
    PlaneVector topLeftArg = topLeft;
    PlaneVector bottomRightArg = bottomRight;
    mBounds.SetLocalBoundsFromVectors(&topLeftArg, &bottomRightArg, NULL);
}

BOOL WanwanAnchor::AdvanceUntilGroundPounded(s32 argument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        s32 poundLevel = ComputeGroundPoundLevel();
        if (poundLevel != 1) {
            if (poundLevel == 2) {
                mIsGiantGroundPound = 1;
                SetCurrentFunc(&WanwanAnchor::AdvanceSinkToTarget, 0);
            }
        } else {
            mIsGiantGroundPound = 0;
            SetCurrentFunc(&WanwanAnchor::AdvanceSinkToTarget, 0);
        }
    }
    return TRUE;
}

BOOL WanwanAnchor::AdvanceSinkToTarget(s32 argument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        if (mIsGiantGroundPound != 0) {
            mTargetHeight = 0x1000;
        } else {
            mTargetHeight = mTargetHeight - 0x10000;
        }
    } else if (step != FUNC_STEP_EXIT) {
        s32 previousHeight = mHeight;
        mHeight = previousHeight - 0x2000;
        RefreshBoundsFromHeight();
        s32 targetHeight = mTargetHeight;
        if (previousHeight - 0x2000 <= targetHeight) {
            mHeight = targetHeight;
            RefreshBoundsFromHeight();
            u32 newCount;
            if (mIsGiantGroundPound != 0) {
                newCount = 3;
            } else {
                newCount = mSinkCount + 1;
            }
            u32 groundPoundCount = newCount & 0xf;
            mSinkCount = groundPoundCount;
            u32 pointValue = GetPointValue(mPos.x, mPos.y);
            pointValue = pointValue & ~0xf;
            pointValue = pointValue | groundPoundCount;
            SetPointValue(mPos.x, mPos.y, pointValue);
            if (groundPoundCount < 3) {
                SetCurrentFunc(&WanwanAnchor::AdvanceUntilGroundPounded, 0);
            } else {
                mReleaseKind = 2;
                for (s32 i = 0; i < 3; i++) {
                    CreateWithStartValues(PROCESS_KIND_COIN, 0xb, &mPos, NULL, NULL, NULL);
                }
                RequestEnd();
                if (mEntryFlagsPointer != NULL) {
                    *mEntryFlagsPointer = 0;
                }
            }
        }
    }
    return TRUE;
}

s32 WanwanAnchor::TryInitOnCreate() {
    mReleaseKind = 0;
    u32 savedCount = GetPointValue(mPos.x, mPos.y) & 0xf;
    if (savedCount >= 3) {
        return FALSE;
    }
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mReleaseKind = 1;
    mSinkCount = savedCount;
    mEndBoundsSize.mX = 0xf8;
    mEndBoundsSize.mY = 0x8c;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x36;
    mViewBoundsSize.mX = 0x10;
    mViewBoundsSize.mY = 0x6c;
    u32 wanwanCount = mCreationParam & 0xf;
    if (wanwanCount > 1) {
        HaltWithRegisters();
    }
    CreateWanwans(wanwanCount);
    s32 startHeight = 0x31000;
    startHeight -= savedCount << 16;
    mHeight = startHeight;
    mTargetHeight = startHeight;
    mQuad.InitTextureParams();
    mBounds.InitWithBounds(this, -0x7000, startHeight, 0x6000, -0xf000, NULL, NULL, NULL, 0, 0, NULL);
    mBounds.AddToList();
    mCurrentFunc = 0;
    SetCurrentFunc(&WanwanAnchor::AdvanceUntilGroundPounded, 0);
    return TRUE;
}

BOOL WanwanAnchor::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    mBounds.RefreshBounds();
    return TRUE;
}

const s32 gChainTrailOffsetY = 0;

s32 WanwanAnchor::DrawObject() {
    Vector drawPos(mPos);
    drawPos.x = drawPos.x & -0x1000;
    drawPos.y = drawPos.y & -0x1000;
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    mQuad.DrawWithHeight(&drawPos, mHeight);
    return TRUE;
}

s32 WanwanAnchor::Release() {
    if (mReleaseKind != 1) {
        if (mReleaseKind == 2) {
            StartWanwansMovingAway();
        }
    } else {
        RequestEndWanwans();
    }
    mBounds.RemoveFromList();
    return TRUE;
}
