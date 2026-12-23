#include "autoload_2/sine_table.h"
#include "ov059/wave_quad_drawer.h"
#include "ov059/common.h"
#include "ov059/bellows_cork_parent.h"
#include "ov059/obj_bellows.h"
#include "ov059/obj_cork.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "autoload_2/process_create_delete.h"
#include "main/smoothed_value.h"
#include "main/rect_records.h"
#include "main/course_entries.h"
#include "types.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/tile_contact.h"
#include "main/save_blocks.h"
#include "ov000/tile_map_view_ov000.h"
#include "background_pointer_getters.h"
#include "heap_block_free_and_resize.h"
#include "geometry_flush_and_node_opcodes.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "timing.h"
#include "func_step.h"

static inline void SetCurrentFuncMoveSpinAndEmit(ObjCork *cork) {
    cork->SetCurrentFunc(&ObjCork::AdvanceMoveSpinAndEmit, 0);
}

static inline BOOL IsSlotPlayerGroupObject(ColliderObject *reactiveObject) {
    return reactiveObject->mGroup == 1;
}

ProcessKindRecord gBellowsCorkParentRecord = {{CreateBellowsCorkParent, 0xcc, 0xfb}, LoadBellowsCorkParentFiles};

Process *CreateBellowsCorkParent(void) {
    return new BellowsCorkParent;
}

BOOL LoadBellowsCorkParentFiles(void) {
    LoadObjBellowsNsbmd();
    LoadObjCorkNsbmd();
    LoadIDokanNsbtx();
    return TRUE;
}

BOOL BellowsCorkParent::TryCreateModelsOrLocateTexture() {
    return TryFillIDokanTextureParams(mDrawer.mTextureParams);
}

BOOL BellowsCorkParent::SetCurrentFunc(BellowsCorkParentFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void BellowsCorkParent::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL BellowsCorkParent::TryClaimAttachedPlayer() {
    TileContact *contact = mBounds.mAttachedContacts[0];
    while (contact != NULL) {
        s32 ownerHorizontal;
        ColliderObject *owner = contact->mOwner;
        if (owner != NULL && IsSlotPlayerGroupObject(owner)) {
            SlotPlayer *player = (SlotPlayer *) owner;
            s8 ownerSlot = contact->mOwnerSlot;
            if ((u32) ownerSlot < 2) {
                ownerHorizontal = owner->mPos.x;
                Vector topBounds;
                TryGetTopBounds(&owner->mMainTileContact, &topBounds);
                s32 centerHorizontal = mPos.x;
                if (ownerHorizontal + topBounds.x > centerHorizontal - 0x10000 &&
                    ownerHorizontal + topBounds.y < centerHorizontal + 0x10000) {
                    if (player->TryClaimForApproach() != 0) {
                        mLine = player;
                        mUnk_4b6 = ownerSlot;
                        return TRUE;
                    }
                }
            }
        }
        contact = contact->mNextAttached[0];
    }
    return FALSE;
}

BOOL BellowsCorkParent::AdvanceUntilBellowsContact(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mBellows->mContactFlags = mBellows->mContactFlags & ~3;
    } else if (step != FUNC_STEP_EXIT) {
        u32 bellowsBits = mBellows->mContactFlags;
        if ((bellowsBits & 1) != 0) {
            mHeightPerCall = 0x200;
            SetCurrentFunc(&BellowsCorkParent::AdvanceGrowHeight, 0);
        } else if ((bellowsBits & 2) != 0) {
            mHeightPerCall = 0x600;
            SetCurrentFunc(&BellowsCorkParent::AdvanceGrowHeight, 0);
        }
    }
    return TRUE;
}

BOOL BellowsCorkParent::AdvanceGrowHeight(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mTimer = 20;
    } else if (step != FUNC_STEP_EXIT) {
        if (mTimer <= 10) {
            ObjCork *cork = mCork;
            cork->mPos.y = cork->mPos.y + (mHeightPerCall << 1);
        }
        mHeight = mHeight + mHeightPerCall;
        if (mHeight >= 0xc800) {
            SetCurrentFunc(&BellowsCorkParent::AdvanceLaunchCorkThenReduceHeight, 0);
        } else {
            mTimer = mTimer - 1;
            if (mTimer == 0) {
                SetCurrentFunc(&BellowsCorkParent::AdvanceUntilBellowsContact, 0);
            }
        }
    }
    return TRUE;
}

BOOL BellowsCorkParent::AdvanceLaunchCorkThenReduceHeight(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mBellows->RequestEnd();
        mBellows = NULL;
        SetCurrentFuncMoveSpinAndEmit(mCork);
        mCork = NULL;
        Vector emitterPos(mPos.x, mPos.y + mBounds.mLocalTopLeft.mY, mPos.z + 0x1000);
        s16 angleSineCosine[3];
        angleSineCosine[0] = FX_SinCosTable_[0x801];
        angleSineCosine[1] = FX_SinCosTable_[0x800];
        angleSineCosine[2] = 0;
        CreateEmitterAtWithThreeHalfwords(0x98, &emitterPos, angleSineCosine);
        CreateEmitterAtWithThreeHalfwords(0x99, &emitterPos, angleSineCosine);
    } else if (step != FUNC_STEP_EXIT) {
        mHeight -= 0x2000;
        if (mHeight <= 0) {
            mHeight = 0;
            SetCurrentFunc(&BellowsCorkParent::AdvanceUntilPlayerClaimed, 0);
        }
    }
    return TRUE;
}

BOOL BellowsCorkParent::AdvanceUntilPlayerClaimed(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (TryClaimAttachedPlayer() != 0) {
            SlotPlayer *claimedPlayer = mLine;
            Vector approachPos = mPos;
            approachPos.y += 0x30000;
            approachPos.z = -0x80000;
            claimedPlayer->StartApproachTargetPosBelow(&approachPos);
            SetFlatItemIndexAndEntryId(mEntryId, mItemHandle);
            SetSlotEntryById(gEntryId, claimedPlayer->mOwnerSlot);
        }
    }
    return TRUE;
}

s32 BellowsCorkParent::TryInitOnCreate() {
    mCork = NULL;
    mBellows = NULL;
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mPendingReactions = 1;
    mPos.z = 0;
    {
        Vector corkPos = mPos;
        corkPos.x += 0x1000;
        corkPos.y += 0x30000;
        corkPos.z -= 0x10000;
        mCork = CreateWithStartValuesAs<ObjCork>(PROCESS_KIND_OBJ_CORK, 0, &corkPos, NULL, NULL, NULL);
        if (mCork == NULL) {
            return FALSE;
        }
    }
    u32 creationValue = mCreationParam;
    {
        s32 horizontalOffset = (s32) ((creationValue & 0x1f0) >> 4) << 27 >> 11;
        if (horizontalOffset < 0) {
            horizontalOffset -= 0x20000;
        } else {
            horizontalOffset += 0x30000;
        }
        Vector bellowsPos = mPos;
        bellowsPos.x += horizontalOffset;
        bellowsPos.y += (s32) ((creationValue & 0x1f000) >> 12) << 27 >> 11;
        mBellows = CreateWithStartValuesAs<ObjBellows>(PROCESS_KIND_OBJ_BELLOWS, 0, &bellowsPos, NULL, NULL, NULL);
        if (mBellows == NULL) {
            return FALSE;
        }
    }
    mEntryId = creationValue & 0xf;
    mItemHandle = (creationValue & 0xf00000) >> 20;
    mHeight = 0;
    s32 scaledHeight = mDrawer.SetHeightAndComputeScaledHeight(mHeight);
    mBounds.InitWithBounds(this, -0x10000, scaledHeight + 0x10000, 0x10000, 0, NULL, NULL, NULL, 0, 0, NULL);
    mBounds.AddToList();
    mCurrentFunc = 0;
    SetCurrentFunc(&BellowsCorkParent::AdvanceUntilBellowsContact, 0);
    return TRUE;
}

BOOL BellowsCorkParent::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    s32 scaledHeight = mDrawer.SetHeightAndComputeScaledHeight(mHeight);
    {
        PlaneVector *topLeftPtr = &mBounds.mLocalTopLeft;
        PlaneVector topLeft = *topLeftPtr;
        PlaneVector *bottomRightPtr = &mBounds.mLocalBottomRight;
        PlaneVector bottomRight = *bottomRightPtr;
        topLeft.mY = scaledHeight + 0x10000;
        PlaneVector topLeftCopy = topLeft;
        PlaneVector bottomRightCopy = bottomRight;
        mBounds.SetLocalBoundsFromVectors(&topLeftCopy, &bottomRightCopy, NULL);
    }
    mBounds.RefreshBounds();
    return TRUE;
}

s32 BellowsCorkParent::DrawObject() {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    mDrawer.DrawAtPosition(&mPos);
    return TRUE;
}

s32 BellowsCorkParent::Release() {
    mBounds.RemoveFromList();
    if (mCork != NULL) {
        mCork->RequestEnd();
    }
    if (mBellows != NULL) {
        mBellows->RequestEnd();
    }
    return TRUE;
}
