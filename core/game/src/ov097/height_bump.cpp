#include "types.h"
#include "ov097/common.h"
#include "ov097/height_bump.h"

static inline BOOL TryStartRiseIfNopHandler(HeightBump *heightBump, s32 bumpColumn, s32 ownerSlot) {
    BOOL hasNopHandler = heightBump->mHandlerFunc == &HeightBump::NopHandler;
    if (hasNopHandler) {
        heightBump->mCenterX = bumpColumn;
        heightBump->mOwnerSlot = ownerSlot;
        heightBump->StartRise();
    }
    return hasNopHandler;
}

void HeightBump::NopHandler() {}

void HeightBump::AdvanceRiseAndFall() {
    s32 newSpeed = mRiseSpeed - 0x200;
    s32 newHeight = mHeight + newSpeed;
    mRiseSpeed = newSpeed;
    mHeight = newHeight;
    if (newHeight > 0) {
        return;
    }
    Reset();
}

void HeightBump::Reset() {
    mHeight = 0;
    mHandlerFunc = &HeightBump::NopHandler;
}

void HeightBump::StartRise() {
    mRiseSpeed = 0x1000;
    mHandlerFunc = &HeightBump::AdvanceRiseAndFall;
}

void HeightBump::Init(s32 bumpColumn) {
    mCenterX = bumpColumn;
    mOwnerSlot = -1;
    Reset();
}

void HeightBump::AdvanceHandler() {
    (this->*mHandlerFunc)();
}

BOOL HeightBump::TryStart(s32 bumpColumn, s32 ownerSlot) {
    return TryStartRiseIfNopHandler(this, bumpColumn, ownerSlot);
}
