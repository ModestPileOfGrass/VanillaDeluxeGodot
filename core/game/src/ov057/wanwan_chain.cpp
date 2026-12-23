#include "ov057/wanwan_chain.h"
#include "ov057/common.h"
#include "fixed12.h"
#include "ov057/wanwan_anchor.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "fixed_arctangent.h"
#include "autoload_3/scratch_matrix.h"

inline WanwanChainFn WanwanChain::GetFollowTrailFunc() {
    return &WanwanChain::AdvanceFollowTrail;
}

static inline void SubtractVector(Vector *minuend, Vec3 &subtrahend) {
    VEC_Subtract(minuend, &subtrahend, minuend);
}

static inline void StoreTrailAndStepBack(WanwanChain *chain, s32 &i, const Vector &position) {
    PlaneVector *entry = chain->mTrailPositions;
    entry += i;
    entry->mX = position.x;
    entry->mY = position.y;
    i--;
}

static inline void StoreTrailWrappedAndStepBack(WanwanChain *chain, s32 &i, const Vector &position) {
    i &= 0x1f;
    PlaneVector *entry = chain->mTrailPositions;
    entry += i;
    entry->mX = position.x;
    entry->mY = position.y;
    i--;
}

static inline void FillTrail(WanwanChain *chain, const Vector &position) {
    s32 x = position.x;
    s32 y = position.y;
    PlaneVector *entry = chain->mTrailPositions;
    PlaneVector *entriesEnd = entry + 32;
    for (; entry < entriesEnd; entry++) {
        entry->mX = x;
        entry->mY = y;
    }
}

static inline void StoreTrail(WanwanChain *chain, s32 i, const Vector &position) {
    PlaneVector *entry = chain->mTrailPositions;
    entry += i;
    entry->mX = position.x;
    entry->mY = position.y;
}

BOOL LoadWanwanChainNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_WANWAN_CHAIN_NSBMD, 0);
    return TRUE;
}

BOOL WanwanChain::TryInitModelRenderObject() {
    mIsModelReady = mWanwanChainNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_WANWAN_CHAIN_NSBMD), 0, 0);
    return mIsModelReady != 0;
}

void WanwanChain::UpdateLinksFall(Vector *headPos) {
    s32 lowestHeight = headPos->y - 0x4000;
    ChainLink *link = mLinks;
    ChainLink *linksEnd = link + 7;
    for (; link < linksEnd; link++) {
        s32 verticalSpeed = link->mVelocity.mY - 0x300;
        Vector *linkPos = &link->mPos;
        if (verticalSpeed < -0x8000) {
            verticalSpeed = -0x8000;
        }
        s32 newHeight = linkPos->y + verticalSpeed;
        if (lowestHeight < mAnchorPos.y) {
            lowestHeight = mAnchorPos.y;
        }
        if (newHeight < lowestHeight) {
            verticalSpeed = 0;
            newHeight = lowestHeight;
        }
        link->mVelocity.mY = verticalSpeed;
        linkPos->y = newHeight;
        lowestHeight = newHeight - 0x8000;
    }
}

void WanwanChain::ClampLinksHorizontal(Vector *headPos, s32 spacing) {
    s32 headHorizontal = headPos->x;
    s32 leftLimit = headHorizontal - (spacing >> 1);
    s32 rightLimit = headHorizontal + (spacing >> 1);
    ChainLink *link = mLinks;
    ChainLink *linksEnd = link + 7;
    for (; link < linksEnd; link++) {
        s32 *horizontalPtr = &link->mPos.x;
        s32 linkHorizontal = *horizontalPtr;
        if (linkHorizontal < leftLimit) {
            linkHorizontal = leftLimit;
            *horizontalPtr = leftLimit;
        } else if (linkHorizontal > rightLimit) {
            linkHorizontal = rightLimit;
            *horizontalPtr = rightLimit;
        }
        leftLimit = linkHorizontal - spacing;
        rightLimit = linkHorizontal + spacing;
    }
}

void WanwanChain::AdvanceStretchToAnchor(Vector *headPos) {
    Vector stepVector;
    s32 dx = mAnchorPos.x;
    dx -= headPos->x;
    s32 dy = mAnchorPos.y;
    dy -= headPos->y;
    s32 angleIndex = FX_Atan2Idx(dy, dx) >> 4;
    s32 cosine = FX_SinCosTable_[angleIndex * 2 + 1];
    s32 sine = FX_SinCosTable_[angleIndex * 2];
    stepVector.z = 0;
    stepVector.x = MUL_FIXED12_ROUNDED(cosine, 0x8000);
    stepVector.y = MUL_FIXED12_ROUNDED(sine, 0x8000);
    stepVector.z = 0;
    Vector nextPos = *headPos;
    Vector previousPos = nextPos;
    nextPos.x = nextPos.x + (stepVector.x >> 1);
    nextPos.y = nextPos.y + (stepVector.y >> 1);
    ChainLink *link = mLinks;
    ChainLink *linksEnd = link + 7;
    for (; link < linksEnd; link++) {
        Vector *linkPos = &link->mPos;
        if (nextPos.y >= mAnchorPos.y) {
            linkPos->x = nextPos.x;
            linkPos->y = nextPos.y;
            linkPos->z = nextPos.z;
        } else {
            linkPos->y = mAnchorPos.y;
            s32 gap = previousPos.x - linkPos->x;
            if (gap < -0x8000) {
                linkPos->x = previousPos.x + 0x8000;
            } else if (gap > 0x8000) {
                linkPos->x = previousPos.x - 0x8000;
            }
        }
        previousPos.x = linkPos->x;
        previousPos.y = linkPos->y;
        previousPos.z = linkPos->z;
        link->mVelocity.mY = 0;
        nextPos += stepVector;
    }
}

void WanwanChain::AdvanceWave(Vector *headPos) {
    s16 waveSine = FX_SinIdx(mWaveAngle);
    s32 linkAngle = 0x924;
    ChainLink *link = mLinks;
    ChainLink *linksEnd = link + 7;
    s32 waveScale = waveSine * mWaveAmplitude;
    for (; link < linksEnd; link++) {
        link->mDrawOffsetY = MUL_FIXED12_ROUNDED(waveScale >> 12, FX_SinIdx(linkAngle));
        linkAngle += 0x1249;
    }
    mWaveAngle = mWaveAngle + 0x2000;
    mWaveAmplitude = mWaveAmplitude - ((mWaveAmplitude >> 4) + 0x200);
    if (mWaveAmplitude < 0) {
        mWaveAmplitude = 0;
    }
}

void WanwanChain::AdvanceHang(Vector *headPos) {
    UpdateLinksFall(headPos);
    ClampLinksHorizontal(headPos, 0x8000);
}

Vector WanwanChain::GetTrailPosition(s32 index) {
    PlaneVector *trail = mTrailPositions;
    return Vector(trail[index].mX, trail[index].mY, -0x40000);
}

void WanwanChain::AdvanceFollowTrail(Vector *headPos) {
    ChainLink *link;
    ChainLink *linksEnd;
    s32 readIndex;
    ClampLinksHorizontal(headPos, 0x4000);
    s32 trailIndex;
    {
        Vector trailPos(*headPos);
        trailPos.y += mTrailOffsetY;
        trailIndex = (mTrailIndex + 1) & 0x1f;
        mTrailIndex = trailIndex;
        StoreTrail(this, trailIndex, trailPos);
    }
    link = mLinks;
    linksEnd = link + 7;
    readIndex = (trailIndex - 1) & 0x1f;
    for (; link < linksEnd; link++) {
        link->mPos.y = GetTrailPosition(readIndex).y;
        link->mPos.z = mAnchorPos.z;
        readIndex = (readIndex - 2) & 0x1f;
    }
}

void WanwanChain::NopHandler(Vector *headPos) {}

void WanwanChain::Init(Vector *anchorPos) {
    mHandlerFunc = &WanwanChain::AdvanceStretchToAnchor;
    mAnchorPos.x = anchorPos->x;
    mAnchorPos.y = anchorPos->y;
    mAnchorPos.z = anchorPos->z;
    ChainLink *link = mLinks;
    ChainLink *linksEnd = link + 7;
    for (; link < linksEnd; link++) {
        link->ResetToIdle();
        Vector *linkPos = &link->mPos;
        linkPos->x = anchorPos->x;
        linkPos->y = anchorPos->y;
        linkPos->z = anchorPos->z;
    }
    s32 scale = gChainLinkScale;
    mLinkScale.x = scale;
    mLinkScale.y = scale;
    mLinkScale.z = scale;
    mTrailOffsetY = gChainTrailOffsetY;
}

void WanwanChain::Update(Vector *headPos) {
    (this->*mHandlerFunc)(headPos);
    ChainLink *link = mLinks;
    ChainLink *linksEnd = link + 7;
    for (; link < linksEnd; link++) {
        link->Update();
    }
}

void WanwanChain::DrawLinks() {
    if (mIsModelReady == 0) {
        return;
    }
    ChainLink *link = mLinks;
    ChainLink *linksEnd = link + 7;
    for (; link < linksEnd; link++) {
        Vec3 *drawPos = &link->mDrawPos;
        WriteTranslationMatrix(&gScratchMatrix, drawPos->x, drawPos->y, drawPos->z);
        mWanwanChainNsbmd.mDrawMatrix = gScratchMatrix;
        mWanwanChainNsbmd.DrawWithScale(&mLinkScale);
    }
}

void WanwanChain::StartWave() {
    mWaveAmplitude = 0x8000;
    mWaveAngle = 0;
    mHandlerFunc = &WanwanChain::AdvanceWave;
}

void WanwanChain::StartFollowTrail(Vector *headPos) {
    {
        Vector fillPos(headPos->x, headPos->y + mTrailOffsetY, headPos->z);
        FillTrail(this, fillPos);
    }
    s32 i = 0;
    mTrailIndex = 0;
    {
        i &= 0x1f;
        Vector firstPos(headPos->x, headPos->y + mTrailOffsetY, headPos->z);
        StoreTrailAndStepBack(this, i, firstPos);
    }
    Vector *previousPos = headPos;
    ChainLink *link = mLinks;
    ChainLink *linksEnd = link + 7;
    do {
        link->mDrawOffsetY = 0;
        Vector *linkPos = &link->mPos;
        {
            Vector midPos = *linkPos;
            SubtractVector(&midPos, *previousPos);
            midPos.x = midPos.x >> 1;
            midPos.y = midPos.y >> 1;
            midPos += *previousPos;
            midPos.y = midPos.y + mTrailOffsetY;
            StoreTrailWrappedAndStepBack(this, i, midPos);
        }
        StoreTrailWrappedAndStepBack(this, i, Vector(linkPos->x, linkPos->y + mTrailOffsetY, linkPos->z));
        previousPos = linkPos;
    } while (++link < linksEnd);
    mHandlerFunc = GetFollowTrailFunc();
}

enum {
    HANDLER_FALL,
    HANDLER_LINK_NOP_HANDLER,
};

inline ChainLinkFn ChainLink::HandlerFor(s32 use) {
    return use == HANDLER_FALL ? &ChainLink::AdvanceFall
           : &ChainLink::NopHandler;
}

void WanwanChain::StartFlyingApart() {
    ChainLink *link = mLinks;
    ChainLink *linksEnd = link + 7;
    for (; link < linksEnd; link++) {
        link->StartFlyingApart();
    }
    mHandlerFunc = &WanwanChain::NopHandler;
}

void ChainLink::NopHandler() {}

void ChainLink::AdvanceFall() {
    s32 verticalSpeed = mVelocity.mY - 0x300;
    if (verticalSpeed < -0x8000) {
        verticalSpeed = -0x8000;
    }
    mVelocity.mY = verticalSpeed;
    mPos.x = mPos.x + mVelocity.mX;
    mPos.y = mPos.y + verticalSpeed;
}

void ChainLink::ResetToIdle() {
    mDrawOffsetY = 0;
    mVelocity.mX = 0;
    mVelocity.mY = 0;
    mHandlerFunc = HandlerFor(HANDLER_LINK_NOP_HANDLER);
}

void ChainLink::Update() {
    (this->*mHandlerFunc)();
    mDrawPos.x = mPos.x;
    mDrawPos.y = mPos.y;
    mDrawPos.z = mPos.z;
    mDrawPos.y = mDrawPos.y + mDrawOffsetY;
}

void ChainLink::StartFlyingApart() {
    mVelocity.mY = ((AdvanceRandomAndSetCaller() & 0x7fff) << 14 >> 15) + 0x4000;
    mVelocity.mX = ((AdvanceRandomAndSetCaller() & 0x7fff) << 14 >> 15) - 0x2000;
    mDrawOffsetY = 0;
    mHandlerFunc = HandlerFor(HANDLER_FALL);
}
