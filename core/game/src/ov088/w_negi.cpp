#include "ov088/quad_drawer.h"
#include "registers.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "autoload_2/process_create_delete.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/line_attachment.h"
#include "main/plane_vector.h"
#include "geometry_flush_and_node_opcodes.h"
#include "background_pointer_getters.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov088/common.h"
#include "ov088/w_negi.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "ov010/tiled_part_quad_bar.h"
#include "main/remembered_game_state.h"
#include "main/smoothed_value.h"
#include "ov012/s_flag.h"
#include "ov012/tile_follower_platform.h"
#include "ov012/yajirusi.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/view_bounds_checks.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "heap_block_free_and_resize.h"
#include "ov000/course_scene.h"
#include "timing.h"
#include "func_step.h"

const s16 gWNegiFollowerSpeeds[2][4] = {{0x1000, 0x1800, 0x2000, 0x3000}, {-0x1000, -0x1800, -0x2000, -0x3000}};
const s16 gWNegiAnglesPerCall[2][4] = {{-0x800, -0xc00, -0x1000, -0x1800}, {0x800, 0xc00, 0x1000, 0x1800}};

static inline BOOL IsReactiveGroupObject(ColliderObject *reactiveObject) {
    if (reactiveObject->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        return TRUE;
    }
    return FALSE;
}

static inline BOOL func_ov088_02181864_inline2(ColliderObject *reactiveObject) {
    if (reactiveObject->mGroup == 1) {
        return TRUE;
    }
    return FALSE;
}

Process *CreateWNegi(void) {
    return new WNegi();
}

BOOL LoadWNegiFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_W_NEGI_NSBMD, 0);
    LoadObjLiftBlockNsbtx();
    return TRUE;
}

BOOL WNegi::TryCreateModelsOrLocateTexture() {
    if (mWNegiNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_W_NEGI_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    return TryLocateObjLiftBlockTexture(&mQuadDrawer.mTextureHolder);
}

BOOL WNegi::SetCurrentFunc(WNegiFn newFunc, s32 funcArgument) {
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

void WNegi::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

void WNegi::RecordSlotCarried(u32 slot) {
    if (slot < 2) {
        mIsSlotCarried[slot] = 1;
    }
}

void WNegi::RecordContactAndCarriedSlot(ColliderObject *reactiveObject) {
    if (func_ov088_02181864_inline2(reactiveObject)) {
        mHasPlayerContact = 1;
        RecordSlotCarried(reactiveObject->mOwnerSlot);
    }
}

void ResolveWNegiTopContact(WNegi *owner, ColliderObject *reactiveObject) {
    if ((gCourseEndFlags & COURSE_END_SLOT_BITS) != 0) {
        return;
    }
    if (IsReactiveGroupObject(reactiveObject)) {
        reactiveObject->mPushedSideBits =
            reactiveObject->mPushedSideBits | COLLIDER_PUSHED_SIDE_UNDERSIDE_CONTACT;
        return;
    }
    if (owner->mMoveDelta.y > 0) {
        if (func_ov088_02181864_inline2(reactiveObject)) {
            SlotPlayer *slotPlayer = (SlotPlayer *) reactiveObject;
            slotPlayer->mMoverPushedSideBits = slotPlayer->mMoverPushedSideBits | SLOT_PLAYER_MOVER_PUSHED_SIDE_CEILING;
        }
    }
}

void ResolveWNegiUndersideContact(WNegi *owner, ColliderObject *reactiveObject) {
    if ((gCourseEndFlags & COURSE_END_SLOT_BITS) != 0) {
        return;
    }
    if (IsReactiveGroupObject(reactiveObject)) {
        reactiveObject->mPushedSideBits = reactiveObject->mPushedSideBits | COLLIDER_PUSHED_SIDE_TOP_CONTACT;
        return;
    }
    if (owner->mMoveDelta.y < 0) {
        if (func_ov088_02181864_inline2(reactiveObject)) {
            SlotPlayer *slotPlayer = (SlotPlayer *) reactiveObject;
            slotPlayer->mMoverPushedSideBits = slotPlayer->mMoverPushedSideBits | SLOT_PLAYER_MOVER_PUSHED_SIDE_GROUND;
        }
    }
}

void WNegi::ResolveSideContact(ColliderObject *reactiveObject, Bounds *bounds) {
    if (IsReactiveGroupObject(reactiveObject)) {
        s32 localXSum = bounds->mLocalTopLeft.mX;
        localXSum += bounds->mLocalBottomRight.mX;
        s32 centerX = mPos.x;
        centerX += localXSum >> 1;
        if (reactiveObject->mPos.x < centerX) {
            reactiveObject->mPushedSideBits =
                reactiveObject->mPushedSideBits | COLLIDER_PUSHED_SIDE_LEFT_OF_CENTER;
        } else {
            reactiveObject->mPushedSideBits =
                reactiveObject->mPushedSideBits | COLLIDER_PUSHED_SIDE_RIGHT_OF_CENTER;
        }
        return;
    }
    RecordContactAndCarriedSlot(reactiveObject);
    if (func_ov088_02181864_inline2(reactiveObject)) {
        s32 localXSum = bounds->mLocalTopLeft.mX;
        localXSum += bounds->mLocalBottomRight.mX;
        s32 centerX = mPos.x;
        centerX += localXSum >> 1;
        if (reactiveObject->mPos.x < centerX) {
            if (mMoveDelta.x < 0) {
                SlotPlayer *slotPlayer = (SlotPlayer *) reactiveObject;
                slotPlayer->mMoverPushedSideBits =
                    slotPlayer->mMoverPushedSideBits | SLOT_PLAYER_MOVER_PUSHED_SIDE_LEFT_WALL;
            }
        } else {
            if (mMoveDelta.x > 0) {
                SlotPlayer *slotPlayer = (SlotPlayer *) reactiveObject;
                slotPlayer->mMoverPushedSideBits =
                    slotPlayer->mMoverPushedSideBits | SLOT_PLAYER_MOVER_PUSHED_SIDE_RIGHT_WALL;
            }
        }
    }
}

void ResolveWNegiFullWidthSideContact(WNegi *owner, ColliderObject *reactiveObject) {
    if ((gCourseEndFlags & COURSE_END_SLOT_BITS) != 0) {
        return;
    }
    owner->ResolveSideContact(reactiveObject, &owner->mFullWidthBounds);
}

void ResolveWNegiLeftSideContact(WNegi *owner, ColliderObject *reactiveObject) {
    if ((gCourseEndFlags & COURSE_END_SLOT_BITS) != 0) {
        return;
    }
    owner->ResolveSideContact(reactiveObject, &owner->mLeftBounds);
}

void ResolveWNegiRightSideContact(WNegi *owner, ColliderObject *reactiveObject) {
    if ((gCourseEndFlags & COURSE_END_SLOT_BITS) != 0) {
        return;
    }
    owner->ResolveSideContact(reactiveObject, &owner->mRightBounds);
}

void WNegi::CarryFlaggedPlayers() {
    s32 delta = mPos.x - mPrevPos.x;
    u8 *flags = mIsSlotCarried;
    for (s32 slot = 0; slot < 2; slot++) {
        if (*flags++ != 0) {
            SlotPlayer *player = GetObjectBySlot(slot);
            if (player != NULL) {
                player->mPos.x = player->mPos.x + delta;
            }
        }
    }
}

static inline void ClearTwoFlagBytes(u8 *flags) {
    *flags++ = 0;
    *flags++ = 0;
}

BOOL WNegi::AdvanceUntilPlayerContact(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mHasPlayerContact = 0;
    } else if (step != FUNC_STEP_EXIT) {
        if (mHasPlayerContact != 0) {
            SetCurrentFunc(&WNegi::AdvanceMovingState, 0);
        }
    }
    return TRUE;
}

BOOL WNegi::AdvanceMovingState(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        mTileFollower.AdvanceUnlessStopped();
        {
            PlaneVector followerPos = mTileFollower.GetPos();
            mPos.x = followerPos.mX;
            mPos.y = followerPos.mY;
        }
        s16 anglePerCall = mAnglePerCall;
        if ((mTileFollower.mBlockedFlags & 1) != 0) {
            mTileFollower.mBlockedFlags &= ~1;
            mTileFollower.mStopped = 1;
            anglePerCall = -anglePerCall;
            mAnglePerCall = anglePerCall;
            mTimer = 8;
        }
        if (mTimer == 0) {
            mNodeAngleZ = mNodeAngleZ + anglePerCall;
        } else {
            mTimer = mTimer - 1;
            if (mTimer == 0) {
                mTileFollower.mStopped = 0;
            }
        }
    }
    return TRUE;
}

ProcessKindRecord gWNegiRecord = {{CreateWNegi, 0xd1, 0x113}, LoadWNegiFiles};

s32 WNegi::TryInitOnCreate() {
    u32 widthExtra;
    u32 heightExtra;
    s32 halfWidth;
    u32 tableColumn;
    u32 tableRow;
    s32 innerHalfWidth;
    s32 negHeight;
    u32 packedBits;
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mPendingReactions = 1;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    ClearTwoFlagBytes(mIsSlotCarried);
    packedBits = mCreationParam;
    widthExtra = packedBits & 3;
    heightExtra = (packedBits & 0x3000) >> 12;
    SetRenderObjectCallback(WriteWNegiNodeRotationZ);
    SetRenderObjectUser(this);
    mQuadDrawer.InitQuadsFromSize(widthExtra + 4, heightExtra + 3);
    halfWidth = (widthExtra + 4) << 15;
    tableRow = (packedBits & 0x10000) >> 16;
    tableColumn = (packedBits & 0x3000000) >> 24;
    mAnglePerCall = gWNegiAnglesPerCall[tableRow][tableColumn];
    mNodeAngleZ = 0;
    mTimer = 0;
    mFullWidthBounds.InitWithBounds(this, -halfWidth, -0x8000, halfWidth, -0x17000, ResolveWNegiTopContact,
                                    (BoundsContactFn) ResolveWNegiUndersideContact,
                                    (BoundsContactFn) ResolveWNegiFullWidthSideContact, 0, 0, NULL);
    mFullWidthBounds.AddToList();
    negHeight = -(heightExtra + 3) << 16;
    innerHalfWidth = halfWidth - 0x10000;
    mLeftBounds.InitWithBounds(this, -halfWidth, -0x17000, -innerHalfWidth, negHeight - 0x18000, NULL,
                               (BoundsContactFn) ResolveWNegiUndersideContact,
                               (BoundsContactFn) ResolveWNegiLeftSideContact, 0, 0, NULL);
    mLeftBounds.mScanFlags = BOUNDS_SCAN_FLAG_NO_TOP_CONTACT;
    mLeftBounds.AddToList();
    mRightBounds.InitWithBounds(this, innerHalfWidth, -0x17000, halfWidth, negHeight - 0x18000, NULL,
                                (BoundsContactFn) ResolveWNegiUndersideContact,
                                (BoundsContactFn) ResolveWNegiRightSideContact, 0, 0, NULL);
    mRightBounds.mScanFlags = BOUNDS_SCAN_FLAG_NO_TOP_CONTACT;
    mRightBounds.AddToList();
    {
        PlaneVector followerPos(mPos.x, mPos.y);
        mTileFollower.InitAtPosWithSpeed(&followerPos, gWNegiFollowerSpeeds[tableRow][tableColumn], 0);
    }
    mTileFollower.StartOnLeftTileOrFall();
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    mCurrentFunc = 0;
    if (((packedBits & 0x100000) >> 20) != 0) {
        SetCurrentFunc(&WNegi::AdvanceUntilPlayerContact, 0);
    } else {
        SetCurrentFunc(&WNegi::AdvanceMovingState, 0);
    }
    return TRUE;
}

BOOL WNegi::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    CarryFlaggedPlayers();
    mFullWidthBounds.RefreshBounds();
    mLeftBounds.RefreshBounds();
    mRightBounds.RefreshBounds();
    u8 *isSlotCarried = mIsSlotCarried;
    isSlotCarried[0] = 0;
    isSlotCarried[1] = 0;
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    return TRUE;
}

s32 WNegi::DrawObject() {
    {
        Vector modelPos = mPos;
        modelPos.x = modelPos.x & -0x1000;
        modelPos.y = modelPos.y & -0x1000;
        modelPos.z = modelPos.z + 0x400;
        WriteTranslationMatrix(&gScratchMatrix, modelPos.x, modelPos.y, modelPos.z);
    }
    mWNegiNsbmd.mDrawMatrix = gScratchMatrix;
    mWNegiNsbmd.DrawWithScale(&mScale);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    {
        Vector quadsPos = mPos;
        quadsPos.x = quadsPos.x & -0x1000;
        quadsPos.y = quadsPos.y & -0x1000;
        mQuadDrawer.DrawQuadsAtPosition(&quadsPos);
    }
    return TRUE;
}

s32 WNegi::Release() {
    mFullWidthBounds.RemoveFromList();
    mLeftBounds.RemoveFromList();
    mRightBounds.RemoveFromList();
    return TRUE;
}

void WNegi::SetRenderObjectUser(void *user) {
    mWNegiNsbmd.mRenderObject.mPtrUser = user;
}

void WriteWNegiNodeRotationZ(NNSG3dRS *nodeCallbackState) {
    WNegi *user = (WNegi *) nodeCallbackState->mRenderObj->mPtrUser;
    if (nodeCallbackState->mC[1] == 2) {
        nodeCallbackState->mJntAnmResult->mFlag = nodeCallbackState->mJntAnmResult->mFlag & ~2;
        WriteRotationMatrixZ(&gScratchMatrix, user->mNodeAngleZ);
        ConcatRotationMatrixY(&gScratchMatrix, 0);
        ConcatRotationMatrixX(&gScratchMatrix, 0);
        CopyMatrix(gScratchMatrix.mAxes.mElements, nodeCallbackState->mJntAnmResult->mRot.mElements);
    }
}

void WNegi::SetRenderObjectCallback(NNSG3dSbcCallBackFunc renderCallback) {
    mWNegiNsbmd.SetRenderObjectCallback(renderCallback, NULL, 6, 2);
}
