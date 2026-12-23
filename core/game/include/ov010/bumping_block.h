#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

class ReactiveObject;

class PlaneVector;

class BumpingBlock : public ReactiveObject {
public:
    static void RecordStrikerSlot(BumpingBlock *block, ColliderObject *touchingObject);
    static void RecordSideContact(BumpingBlock *block, ColliderObject *touchingObject);
    static void RecordStrikerSlotAndStartBump(BumpingBlock *block, ColliderObject *touchingObject);
    static void RecordContactSlotAndMarkContent(BumpingBlock *block, ColliderObject *touchingObject);
    static void RecordContactSlotAndStrikeObject(BumpingBlock *block, ColliderObject *touchingObject);
    BumpingBlock() {}
    virtual ~BumpingBlock() {}
    void ResetBumpState();
    void JumpContactSlots();
    void JumpSlotPlayer(u32 slot);
    void KnockBackContactSlots();
    void KnockBackSlotPlayer(u32 slot);

    /* 3f4 */ PlaneVector mBumpScale;
    /* 400 */ s32 mHomePosY;
    /* 404 */ u8 mContentStruck;
    /* 405 */ s8 mContactSlots[2];
    /* 407 */ s8 mStrikerSlots[2];
    /* 409 */ s8 mUnk_409[2];
    /* 40b */ u8 mSlotLaunched[2];
    /* 40d */ s8 mGiantSlots[2];
    /* 40f */ u8 mGiantVariants[2];
    /* 411 */ u8 mHasGiantContact;
    /* 412 */ u8 mBumpActive;
    /* 413 */ u8 mContactKind;
    /* 414 */ u8 mUnk_414[2];
    /* 416 */ u8 mUnk_416[2];
    /* 418 */ u8 mBumpDisabled;
    /* 419 */ u8 pad_419;
    /* 41a */ u16 mStrikeTileValue;
};
