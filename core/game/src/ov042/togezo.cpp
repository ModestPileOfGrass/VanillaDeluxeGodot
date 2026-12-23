#include "ov042/togezo.h"
#include "ov017/common.h"
#include "ov066/common.h"
#include "ov066/jugem.h"
#include "main/sound_requests.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/reactive_object.h"
#include "signed_word_pair.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/save_blocks.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/plane_vector.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov000/tile_contact_find.h"
#include "ov000/tile_contact.h"
#include "main/halt_screen_and_irq_wait.h"
#include "ov042/common.h"
#include "main/file_slot_loading.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/sound_ids.h"

enum {
    HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED,
    HANDLER_ROTATE_PITCH_DOWN_FROM_ROTATE_PITCH_UP,
    HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_RESOLVE_CONTACT_WITH_PLAYER,
    HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_MOVE_ALONG_CEILING_SIDE_CONTACTS,
    HANDLER_UNTIL_NOT_CARRIED,
    HANDLER_UNTIL_NOT_CARRIED_FROM_TRY_INIT_ON_CREATE,
    HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_ROTATE_PITCH_UP,
    HANDLER_MOVE_ALONG_CEILING,
    HANDLER_ROTATE_PITCH_DOWN,
    HANDLER_MOVE_UNTIL_WALL_OR_TILE,
    HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_REACT_TO_GROUND_POUND_DIVE,
    HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_REACT_TO_HAZARD,
    HANDLER_ROLL_AND_REFLECT_FROM_UNTIL_NOT_CARRIED,
    HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_RESOLVE_ENEMY_CONTACT,
    HANDLER_ROTATE_PITCH_UP_FROM_ROLL_AND_REFLECT,
    HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_MOVE_UNTIL_WALL_OR_TILE_TOP_CONTACT,
    HANDLER_ROTATE_PITCH_UP_FROM_MOVE_UNTIL_WALL_OR_TILE,
    HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_MOVE_UNTIL_WALL_OR_TILE_SAVED_FACING_DIFFERS,
    HANDLER_ROTATE_PITCH_DOWN_FROM_MOVE_UNTIL_WALL_OR_TILE,
    HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_MOVE_UNTIL_WALL_OR_TILE_SIDE_CONTACT,
    HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_FLIP_FACING_AND_ROTATE_YAW,
    HANDLER_ROTATE_PITCH_DOWN_FROM_UPSIDE_DOWN_UNTIL_RECOVERED,
    HANDLER_ROTATE_PITCH_DOWN_FROM_THROWN_REVERSE_KEEP_SPEED_STATE,
    HANDLER_ROTATE_PITCH_DOWN_FROM_MOVE_ALONG_CEILING,
    HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_TRY_INIT_ON_CREATE,
    HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_REACT_TO_GROUND_POUND_DIVE_CHECK,
    HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_RESOLVE_CONTACT_WITH_PLAYER,
    HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_MOVE_ALONG_CEILING_NO_CONTACT,
    HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_UPSIDE_DOWN_UNTIL_RECOVERED,
    HANDLER_MOVE_ALONG_CEILING_FROM_TRY_INIT_ON_CREATE,
    HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_START_SLIDE_FROM_STRIKER,
    HANDLER_FLIP_FACING_AND_ROTATE_YAW,
    HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_STOP_SLIDE,
    HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_BEING_CARRIED_STATE,
    HANDLER_ROTATE_PITCH_DOWN_FROM_FLIP_FACING_AND_ROTATE_YAW_MODEL_KIND4,
    HANDLER_ROTATE_PITCH_UP,
    HANDLER_MOVE_ALONG_CEILING_FROM_FLIP_FACING_AND_ROTATE_YAW,
    HANDLER_ROTATE_PITCH_DOWN_FROM_FLIP_FACING_AND_ROTATE_YAW_NOT_MODEL_KIND4,
    HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_RESOLVE_ENEMY_CONTACT,
    HANDLER_ROLL_AND_REFLECT,
};

inline TogezoFn Togezo::HandlerFor(s32 use) {
    return use == HANDLER_ROLL_AND_REFLECT                                     ? &Togezo::AdvanceRollAndReflect
           : use == HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_RESOLVE_ENEMY_CONTACT ? &Togezo::AdvanceMoveUntilWallOrTile
           : use == HANDLER_ROTATE_PITCH_DOWN_FROM_FLIP_FACING_AND_ROTATE_YAW_NOT_MODEL_KIND4
               ? &Togezo::AdvanceRotatePitchDown
           : use == HANDLER_MOVE_ALONG_CEILING_FROM_FLIP_FACING_AND_ROTATE_YAW ? &Togezo::AdvanceMoveAlongCeiling
           : use == HANDLER_ROTATE_PITCH_UP                                    ? &Togezo::AdvanceRotatePitchUp
           : use == HANDLER_ROTATE_PITCH_DOWN_FROM_FLIP_FACING_AND_ROTATE_YAW_MODEL_KIND4
               ? &Togezo::AdvanceRotatePitchDown
           : use == HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_BEING_CARRIED_STATE ? &Togezo::AdvanceMoveUntilWallOrTile
           : use == HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_STOP_SLIDE      ? &Togezo::AdvanceUpsideDownUntilRecovered
           : use == HANDLER_FLIP_FACING_AND_ROTATE_YAW                       ? &Togezo::AdvanceFlipFacingAndRotateYaw
           : use == HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_START_SLIDE_FROM_STRIKER
               ? &Togezo::AdvanceUpsideDownUntilRecovered
           : use == HANDLER_MOVE_ALONG_CEILING_FROM_TRY_INIT_ON_CREATE ? &Togezo::AdvanceMoveAlongCeiling
           : use == HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_UPSIDE_DOWN_UNTIL_RECOVERED
               ? &Togezo::AdvanceMoveUntilWallOrTile
           : use == HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_MOVE_ALONG_CEILING_NO_CONTACT
               ? &Togezo::AdvanceFlipFacingAndRotateYaw
           : use == HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_RESOLVE_CONTACT_WITH_PLAYER
               ? &Togezo::AdvanceMoveUntilWallOrTile
           : use == HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_REACT_TO_GROUND_POUND_DIVE_CHECK
               ? &Togezo::AdvanceUpsideDownUntilRecovered
           : use == HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_TRY_INIT_ON_CREATE
               ? &Togezo::AdvanceUpsideDownUntilRecovered
           : use == HANDLER_ROTATE_PITCH_DOWN_FROM_MOVE_ALONG_CEILING              ? &Togezo::AdvanceRotatePitchDown
           : use == HANDLER_ROTATE_PITCH_DOWN_FROM_THROWN_REVERSE_KEEP_SPEED_STATE ? &Togezo::AdvanceRotatePitchDown
           : use == HANDLER_ROTATE_PITCH_DOWN_FROM_UPSIDE_DOWN_UNTIL_RECOVERED     ? &Togezo::AdvanceRotatePitchDown
           : use == HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_FLIP_FACING_AND_ROTATE_YAW
               ? &Togezo::AdvanceMoveUntilWallOrTile
           : use == HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_MOVE_UNTIL_WALL_OR_TILE_SIDE_CONTACT
               ? &Togezo::AdvanceFlipFacingAndRotateYaw
           : use == HANDLER_ROTATE_PITCH_DOWN_FROM_MOVE_UNTIL_WALL_OR_TILE ? &Togezo::AdvanceRotatePitchDown
           : use == HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_MOVE_UNTIL_WALL_OR_TILE_SAVED_FACING_DIFFERS
               ? &Togezo::AdvanceFlipFacingAndRotateYaw
           : use == HANDLER_ROTATE_PITCH_UP_FROM_MOVE_UNTIL_WALL_OR_TILE ? &Togezo::AdvanceRotatePitchUp
           : use == HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_MOVE_UNTIL_WALL_OR_TILE_TOP_CONTACT
               ? &Togezo::AdvanceFlipFacingAndRotateYaw
           : use == HANDLER_ROTATE_PITCH_UP_FROM_ROLL_AND_REFLECT ? &Togezo::AdvanceRotatePitchUp
           : use == HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_RESOLVE_ENEMY_CONTACT
               ? &Togezo::AdvanceFlipFacingAndRotateYaw
           : use == HANDLER_ROLL_AND_REFLECT_FROM_UNTIL_NOT_CARRIED          ? &Togezo::AdvanceRollAndReflect
           : use == HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_REACT_TO_HAZARD ? &Togezo::AdvanceUpsideDownUntilRecovered
           : use == HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_REACT_TO_GROUND_POUND_DIVE
               ? &Togezo::AdvanceUpsideDownUntilRecovered
           : use == HANDLER_MOVE_UNTIL_WALL_OR_TILE                      ? &Togezo::AdvanceMoveUntilWallOrTile
           : use == HANDLER_ROTATE_PITCH_DOWN                            ? &Togezo::AdvanceRotatePitchDown
           : use == HANDLER_MOVE_ALONG_CEILING                           ? &Togezo::AdvanceMoveAlongCeiling
           : use == HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_ROTATE_PITCH_UP ? &Togezo::AdvanceMoveUntilWallOrTile
           : use == HANDLER_UNTIL_NOT_CARRIED_FROM_TRY_INIT_ON_CREATE    ? &Togezo::AdvanceUntilNotCarried
           : use == HANDLER_UNTIL_NOT_CARRIED                            ? &Togezo::AdvanceUntilNotCarried
           : use == HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_MOVE_ALONG_CEILING_SIDE_CONTACTS
               ? &Togezo::AdvanceFlipFacingAndRotateYaw
           : use == HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_RESOLVE_CONTACT_WITH_PLAYER
               ? &Togezo::AdvanceUpsideDownUntilRecovered
           : use == HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED ? &Togezo::AdvanceUpsideDownUntilRecovered
                                                        : &Togezo::AdvanceRotatePitchDown;
}

const s16 gSlideVelocityXByFacing[2] = {0x1800, -0x1800};
const YawByFacing gEndYawByFacing = {{-0x6000, 0x6000}};
const u16 gRecoveryPitchOffsets[2] = {0xa00, 0xf600};
const YawByFacing gStartYawByFacing = {{-0x6000, 0x6000}};
const s16 gLandedVelocityXByFacing[2] = {0xc00, -0xc00};
const s16 gVelocityXByParamBitAndFacing[2][2] = {{0x800, -0x800}, {0x1110, -0x1110}};
const s32 gReflectFactorByParamBit[2] = {0x800, 0xc00};
const s32 gMinReflectSpeedByParamBit[2] = {0x300, 0x1c00};
const s16 gYawPerCallByParamBitAndFacing[2][2] = {{0x400, -0x400}, {0x800, -0x800}};
const TileBoundsValues gTogezoSideBounds = {0, 0x6000, 0x6000};
const TileBoundsValues gPaipoUndersideBounds = {0, 0, 0xc000};
const TileBoundsValues gPaipoTopBounds = {0, 0, 0};
const TileBoundsValues gPaipoSideBounds = {0, 0x6000, 0x6000};
const TileBoundsValues gTogezoUndersideBounds = {0, 0, 0xc000};
const TileBoundsValues gTogezoTopBounds = {0, 0, 0};
const TileBoundsRecord gCeilingSlideTopBounds = {1, -0x3000, 0x2000, {0}};
const ColliderParams gColliderParams = {0, 0x6000, 0x8000, 0x6000, 4, 0, 0x93, 0xfffe, 0, ResolveEnemyOrPlayerContact};

ProcessKindRecord gTogezoRecord = {{CreateTogezo, 0x28, 0x36}, LoadTogezoPaipoAndShellFiles};
ProcessKindRecord gCeilingTogezoRecord = {{CreateCeilingTogezo, 0x7b, 0x8e}, LoadTogezoPaipoAndShellFiles};

Process *CreateTogezo(void) {
    return new Togezo();
}

Process *CreateCeilingTogezo(void) {
    return new Togezo();
}

BOOL LoadTogezoPaipoAndShellFiles(void) {
    AcquireHeapFileInActiveSlots(0xc70f05eb, 0);
    AcquireHeapFileInActiveSlots(0xc71005ec, 0);
    AcquireHeapFileInActiveSlots(0xc70c05b0, 0);
    AcquireHeapFileInActiveSlots(0xc70e05ea, 0);
    return TRUE;
}

BOOL Togezo::TryCreateModelsOrLocateTexture() {
    if (mPaipoNsbmd.InitModelRenderObject(FindSlotFileData(0xc70c05b0), 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *togezoModel = FindSlotFileData(0xc70f05eb);
    NNSG3dResFileHeader *togezoAnimation = FindSlotFileData(0xc70e05ea);
    if (mTogezoNsbmdAndNsbca.TryInitModelAndAnm(togezoModel, togezoAnimation, 0, 0, 0) == 0) {
        return FALSE;
    }
    return mTogezoShellNsbmd.InitModelRenderObject(FindSlotFileData(0xc71005ec), 0, 0) != 0;
}

BOOL Togezo::SetCurrentFunc(TogezoFn newFunc) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = -1;
            (this->*mCurrentFunc)();
        }
        mPrevFunc = mCurrentFunc;
        mCurrentFunc = newFunc;
        mCurrentFuncStep = 0;
        (this->*mCurrentFunc)();
    }
    return TRUE;
}

BOOL Togezo::AdvanceUpsideDownPitchAndFunc() {
    if (mIsUpsideDown != 0) {
        u16 pitch = mRotation.mAngleX;
        pitch = pitch + 0x800;
        if (pitch > 0x8000) {
            pitch = 0x8000;
        }
        mRotation.mAngleX = pitch;
    }
    return (this->*mCurrentFunc)();
}

BOOL Togezo::AdvanceUntilNotCarried() {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mScale.x = 0x2100;
        mScale.y = 0x2100;
        mScale.z = 0x2100;
        mModelKind = 1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == -1) {
        mColliderParams.mOffsetX = gColliderParams.mOffsetX;
        mColliderParams.mOffsetY = gColliderParams.mOffsetY;
        mColliderParams.mHalfWidth = gColliderParams.mHalfWidth;
        mColliderParams.mHalfHeight = gColliderParams.mHalfHeight;
        mColliderParams.mCategory = gColliderParams.mCategory;
        mColliderParams.mSecondCategory = gColliderParams.mSecondCategory;
        mColliderParams.mCategoryMask = gColliderParams.mCategoryMask;
        mColliderParams.mSecondCategoryMask = gColliderParams.mSecondCategoryMask;
        mColliderParams.mFlags = gColliderParams.mFlags;
        mColliderParams.mContactCallback = gColliderParams.mContactCallback;
        mCollider.SetupCollider(this, &mColliderParams, 0);
        mCollider.AddToColliderList();
        mCollider.mParams.mHalfWidth = 0x6000;
        mRotation.mAngleY = gFacingAngleY[mFacing];
    } else if (mIsCarried == 0) {
        mUndersideBounds.mFlags |= TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS;
        mTopBounds.mFlags |= TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS;
        mSideBounds.mFlags |= TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS;
        mMainTileContact.SetBoundsFromObject(this, &mTopBounds, &mUndersideBounds, &mSideBounds, NULL);
        mPos.z = 0x80000;
        SetCurrentFunc(HandlerFor(HANDLER_ROLL_AND_REFLECT_FROM_UNTIL_NOT_CARRIED));
        return TRUE;
    }
    return TRUE;
}

BOOL Togezo::AdvanceRollAndReflect() {
    u32 paramBit = (mCreationParam & 0x1000) >> 12;
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mScale.x = 0x2100;
        mScale.y = 0x2100;
        mScale.z = 0x2100;
        mCounter = 0;
        StartSoundId(SE_OBJ_PAIPO, &mPos);
        mTargetVelocity.x = 0;
        mHasUsedSavedFacing = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == -1) {
        mSpeedPerCall = 0;
        mVerticalAcceleration = -0x300;
    } else {
        ApproachTargetVelocityX();
        ApproachTargetVelocityY();
        AdvancePositionByAngle();
        RefreshSurfaceVelocity();
        mMainTileContact.RefreshContactFlags(mMainTileContact.mContactFlags);
        RefreshSideContactsByMove();
        if ((mUndersideBounds.mFlags & TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS) != 0) {
            if (mMainTileContact.mContactFlags != 0) {
                mMainTileContact.mContactFlags = 0;
            } else {
                mUndersideBounds.mFlags &= ~TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS;
                mTopBounds.mFlags &= ~TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS;
                mSideBounds.mFlags = mSideBounds.mFlags & ~TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS;
                mMainTileContact.SetBoundsFromObject(this, &mTopBounds, &mUndersideBounds, &mSideBounds, NULL);
            }
        }
        mIsInFlaggedTileOrBelowLimit = IsInFlaggedTileOrBelowLimit(mPos.x, mPos.y + 0x6000, NULL, -1);
        if (mIsInFlaggedTileOrBelowLimit != 0) {
            if (mWasInFlaggedTileOrBelowLimit == 0) {
                if (mFlaggedTileEntrancesRemaining != 0) {
                    mFlaggedTileEntrancesRemaining = mFlaggedTileEntrancesRemaining - 1;
                }
                if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
                    mPos.y = gSurfaceHeights[gCurrentSlot] - 0x6000;
                }
            }
            mSpeedPerCall = 0x80;
            mVerticalTarget = 0x1800;
        } else {
            if (mFlaggedTileEntrancesRemaining == 0 && (mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
                mPos.y = gSurfaceHeights[gCurrentSlot] - 0x6000;
            }
            mSpeedPerCall = 0;
            mVerticalTarget = -0x3000;
        }
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_UNDERSIDE_MASK) != 0) {
            mVelocity.y = 0;
        }
        if ((mMainTileContact.mContactFlags & (TILE_CONTACT_SIDE_RIGHT_MASK << mFacing)) != 0) {
            mFacing ^= 1;
            mRotation.mAngleY = gFacingAngleY[mFacing];
            mVelocity.x = -mVelocity.x;
            if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
                mVelocity.x = mVelocity.x >> 1;
            }
            mTargetVelocity.x = -mTargetVelocity.x;
        }
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
            if (mHasUsedSavedFacing != 0) {
                DecayVelocityOnGround(gMinReflectSpeedByParamBit[paramBit], 0x1000, gReflectFactorByParamBit[paramBit]);
            } else {
                DecayVelocityOnGround(gMinReflectSpeedByParamBit[paramBit], 0xe00, gReflectFactorByParamBit[paramBit]);
            }
            if (mCounter == 0) {
                mCounter = mCounter + 1;
                if (paramBit != 0) {
                    mVelocity.y = 0x4000;
                }
                mSavedFacing = GetNearestHorizontalSignBit(this, &mPos);
                if (mIsInFlaggedTileOrBelowLimit == 0 && mFlaggedTileEntrancesRemaining == 0 &&
                    (mCreationParam & 0x10) == 0) {
                    mVelocity.y = 0x2000;
                    SetCurrentFunc(HandlerFor(HANDLER_ROTATE_PITCH_UP));
                    return TRUE;
                }
            } else if (mHasUsedSavedFacing == 0 && mVelocity.y == 0 && mFirstTimer == 0) {
                if ((mCreationParam & 0x10) != 0) {
                    mFacing = mSavedFacing;
                    mRotation.mAngleY = gFacingAngleY[mFacing];
                    mVelocity.x = gLandedVelocityXByFacing[mFacing];
                } else {
                    mVelocity.y = 0x2000;
                    SetCurrentFunc(HandlerFor(HANDLER_ROTATE_PITCH_UP_FROM_ROLL_AND_REFLECT));
                    return TRUE;
                }
                mHasUsedSavedFacing = mHasUsedSavedFacing + 1;
            }
            mFlaggedTileEntrancesRemaining = 2;
        } else {
            mFirstTimer = 12;
        }
        s32 absSpeed = mVelocity.x;
        if (absSpeed < 0) {
            absSpeed = -absSpeed;
        }
        s16 pitchPerCall = absSpeed >> 1;
        s16 maxPitchPerCall = 0x400;
        if ((mCreationParam & 0x1000) != 0) {
            maxPitchPerCall <<= 1;
        }
        if (pitchPerCall > maxPitchPerCall) {
            pitchPerCall = maxPitchPerCall;
        }
        mRotation.mAngleX = mRotation.mAngleX + pitchPerCall;
    }
    return TRUE;
}

BOOL Togezo::AdvanceMoveUntilWallOrTile() {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mModelKind = 0;
        mScale.x = 0x1b00;
        mScale.y = 0x1b00;
        mScale.z = 0x1b00;
        mTogezoNsbmdAndNsbca.StartAnimation(0, 0, 0x1800, 0);
        mRotation.mAngleY = gFacingAngleY[mFacing];
        mVelocity.z = 0;
        mTargetVelocity.y = -0x4000;
        mFlaggedTileEntrancesRemaining = 2;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshSurfaceVelocity();
        mMainTileContact.RefreshContactFlags(mMainTileContact.mContactFlags);
        RefreshSideContactsByMove();
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
            mVelocity.y = 0;
            if (mTimer != 0) {
                mTimer = mTimer - 1;
                if (mTimer != 0) {
                    mVelocity.x = 0;
                } else {
                    mVelocity.x = gVelocityXByParamBitAndFacing[(mCreationParam & 0x100) >> 8][mFacing];
                }
            }
            if ((s32) gSeqVariables[2] > 0) {
                mVelocity.y = 0x2000;
                mTimer = 10;
                SetCurrentFunc(HandlerFor(HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_MOVE_UNTIL_WALL_OR_TILE_TOP_CONTACT));
                return TRUE;
            }
            TogezoFn rotateUpFunc = HandlerFor(HANDLER_ROTATE_PITCH_UP_FROM_MOVE_UNTIL_WALL_OR_TILE);
            BOOL cameFromRotateUp = mPrevFunc == rotateUpFunc;
            if (cameFromRotateUp != 0) {
                if (mFacing == mSavedFacing) {
                    mVelocity.x = gVelocityXByParamBitAndFacing[(mCreationParam & 0x100) >> 8][mFacing];
                } else {
                    SetCurrentFunc(HandlerFor(
                        HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_MOVE_UNTIL_WALL_OR_TILE_SAVED_FACING_DIFFERS));
                    return TRUE;
                }
            }
        }
        if (IsInFlaggedTileOrBelowLimit(mPos.x, mPos.y + 0x6000, NULL, -1) != 0) {
            SetCurrentFunc(HandlerFor(HANDLER_ROTATE_PITCH_DOWN_FROM_MOVE_UNTIL_WALL_OR_TILE));
            return TRUE;
        }
        if ((mMainTileContact.mContactFlags & (TILE_CONTACT_SIDE_RIGHT_MASK << mFacing)) != 0) {
            SetCurrentFunc(HandlerFor(HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_MOVE_UNTIL_WALL_OR_TILE_SIDE_CONTACT));
            return TRUE;
        }
        if (mTimer != 0) {
            if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
                mTogezoNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
            }
        } else {
            mTogezoNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        }
    }
    return TRUE;
}

BOOL Togezo::AdvanceRecoveryCountdown() {
    if (mRecoveryHoldRemaining != 0) {
        mRecoveryHoldRemaining = mRecoveryHoldRemaining - 1;
        return FALSE;
    }
    mCounter = mCounter - 1;
    if ((u32) mCounter < 0x60) {
        mFlags = mFlags | 1;
        if (mIsUpsideDown != 0) {
            mRotation.mAngleX = *(u16 *) ((u8 *) gRecoveryPitchOffsets + (mCounter & 2)) + 0x8000;
        } else {
            mRotation.mAngleX = *(u16 *) ((u8 *) gRecoveryPitchOffsets + (mCounter & 2));
        }
        if (mCounter == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL Togezo::AdvanceUpsideDownUntilRecovered() {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mModelKind = 2;
        mScale.x = 0x1c59;
        mScale.y = 0x1c59;
        mScale.z = 0x1c59;
        mChainCount = 0;
        mCounter = 0x1ff;
        mFlags = mFlags & 0xfffe;
        mVerticalAcceleration = -0x300;
        mTargetVelocity.y = -0x4000;
        mRotation.mAngleY = gFacingAngleY[mFacing];
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == -1) {
        mFlags = mFlags | 1;
    } else {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshSurfaceVelocity();
        mMainTileContact.RefreshContactFlags(mMainTileContact.mContactFlags);
        RefreshSideContactsByMove();
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
            DecayVelocityOnGround(0x300, 0x800, 0x800);
        }
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_UNDERSIDE_MASK) != 0) {
            mVelocity.y = 0;
        }
        if ((mMainTileContact.mContactFlags & (TILE_CONTACT_SIDE_RIGHT_MASK << mFacing)) != 0) {
            mFacing ^= 1;
            mVelocity.x = -mVelocity.x;
            mTargetVelocity.x = -mTargetVelocity.x;
        }
        if (IsInFlaggedTileOrBelowLimit(mPos.x, mPos.y + 0x6000, NULL, -1) != 0) {
            SetCurrentFunc(HandlerFor(HANDLER_ROTATE_PITCH_DOWN_FROM_UPSIDE_DOWN_UNTIL_RECOVERED));
            return TRUE;
        }
        if (AdvanceRecoveryCountdown() != 0) {
            mFacing = GetNearestHorizontalSignBit(this, &mPos);
            mIsUpsideDown = 0;
            mRotation.mAngleX = 0;
            mVelocity.x = gVelocityXByParamBitAndFacing[(mCreationParam & 0x100) >> 8][mFacing];
            SetCurrentFunc(HandlerFor(HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_UPSIDE_DOWN_UNTIL_RECOVERED));
            return TRUE;
        }
    }
    return TRUE;
}

BOOL Togezo::AdvanceMoveAlongCeiling() {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mScale.x = 0x1b00;
        mScale.y = 0x1b00;
        mScale.z = 0x1b00;
        mTogezoNsbmdAndNsbca.StartAnimation(0, 0, 0x1800, 0);
        YawByFacing startYaws = gStartYawByFacing;
        mRotation.mAngleY = startYaws.mYawByFacing[mFacing];
        mRotation.mAngleX = -0x8000;
        if (mHasEnteredMoveAlongCeiling == 0) {
            PlaneVector firstNearestOffset;
            SlotPlayer *firstNearestObject = FindNearestSlotObject(&firstNearestOffset.mX, &firstNearestOffset.mY);
            if (mMainTileContact.RefreshContactFlags(0) == 0) {
                StartSlideFromStriker(firstNearestObject);
                return TRUE;
            }
        }
        mVelocity.x = gVelocityXByParamBitAndFacing[(mCreationParam & 0x100) >> 8][mFacing];
        mVelocity.y = 0;
        mVelocity.z = 0;
        mVerticalAcceleration = 0x300;
        mHasEnteredMoveAlongCeiling = 1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == -1) {
        if (mIsFlippingFacing == 0) {
            mUndersideBounds.mFlags = mUndersideBounds.mFlags | 0x2400000;
            mSideBounds.mFlags = mSideBounds.mFlags | 0x2400000;
            mMainTileContact.SetBoundsFromObject(this, &mTopBounds, &mUndersideBounds, &mSideBounds, NULL);
        }
    } else {
        u32 eventBits = gGlobalReactionFlags;
        if (((eventBits & 10) != 0 && ((1 << mContainingRectId) & gKnockUpRectMasks[0]) != 0) ||
            ((eventBits & 20) != 0 && ((1 << mContainingRectId) & gKnockUpRectMasks[1]) != 0)) {
            StartKnockedUpward();
            return TRUE;
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        u32 contactFlags = mMainTileContact.RefreshContactFlags(0);
        if (contactFlags != 0) {
            mVelocity.y = 0;
        }
        if (IsInFlaggedTileOrBelowLimit(mPos.x, mPos.y + 0x6000, NULL, -1) != 0) {
            SetCurrentFunc(HandlerFor(HANDLER_ROTATE_PITCH_DOWN_FROM_MOVE_ALONG_CEILING));
            return TRUE;
        }
        mIsFlippingFacing = 0;
        if (RefreshSideContactsByMove() != 0) {
            mVerticalAcceleration = 0;
            mIsFlippingFacing = 1;
            SetCurrentFunc(HandlerFor(HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_MOVE_ALONG_CEILING_SIDE_CONTACTS));
            return TRUE;
        }
        if (contactFlags == 0) {
            mVelocity.y = 0;
            mVerticalAcceleration = 0;
            mIsFlippingFacing = 1;
            SetCurrentFunc(HandlerFor(HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_MOVE_ALONG_CEILING_NO_CONTACT));
            return TRUE;
        }
        PlaneVector secondNearestOffset;
        SlotPlayer *secondNearestObject = FindNearestSlotObject(&secondNearestOffset.mX, &secondNearestOffset.mY);
        if (secondNearestOffset.mX > -0x40 && secondNearestOffset.mX < 0x40) {
            StartSlideFromStriker(secondNearestObject);
            return TRUE;
        }
        mTogezoNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void Togezo::StartSlideFromStriker(SlotPlayer *striker) {
    TogezoFn upsideDownFunc = HandlerFor(HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_START_SLIDE_FROM_STRIKER);
    BOOL isUpsideDownFunc = mCurrentFunc == upsideDownFunc;
    if (isUpsideDownFunc != 0) {
        ReactiveObject::StartSlideFromStriker(striker);
        return;
    }
    mUnk_3df = 1;
    mPos.y = mPos.y - 0x1000;
    mOwnerSlot = striker->mOwnerSlot;
    mModelKind = 2;
    mIsUpsideDown = 1;
    mRotation.mAngleX = -0x8000;
    if (striker->mPos.x - mPos.x >= 0) {
        mFacing = FACING_RIGHT;
    } else {
        mFacing = FACING_LEFT;
    }
    mVerticalAcceleration = -0x300;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mTargetVelocity.x = 0;
    mTargetVelocity.y = -0x4800;
    mTargetVelocity.z = 0;
    mCollider.mParams.mCategoryMask = mCollider.mParams.mCategoryMask | COLLIDER_CATEGORY_MASK_THROWN_OR_SLIDING;
    mCollider.mParams.mSecondCategory = COLLIDER_SECOND_CATEGORY_CARRIED_SLIDING;
    mCollider.mParams.mContactCallback = ResolveSlideOrThrownContact;
    mUndersideBounds.mFlags = mUndersideBounds.mFlags | 0x2400000;
    mSideBounds.mFlags = mSideBounds.mFlags | 0x2400000;
    TogezoFn kindFourFunc = HandlerFor(HANDLER_MOVE_ALONG_CEILING);
    BOOL isKindFourFunc = mCurrentFunc == kindFourFunc;
    if (isKindFourFunc != 0) {
        mMainTileContact.SetBoundsFromObject(this, &gCeilingSlideTopBounds, &mUndersideBounds, &mSideBounds, NULL);
    }
    mMainTileContact.mOwnerSlot = mOwnerSlot;
    mBehaviorState = BEHAVIOR_STATE_SLIDE;
}

BOOL Togezo::AdvanceThrownReverseKeepSpeedState() {
    ReactiveObject::AdvanceThrownReverseKeepSpeedState();
    if (IsInFlaggedTileOrBelowLimit(mPos.x, mPos.y + 0x6000, NULL, -1) != 0) {
        StopBeingThrown();
        mBehaviorState = 0;
        SetCurrentFunc(HandlerFor(HANDLER_ROTATE_PITCH_DOWN_FROM_THROWN_REVERSE_KEEP_SPEED_STATE));
        return TRUE;
    }
    return TRUE;
}

BOOL Togezo::AdvanceSlideState() {
    ReactiveObject::AdvanceSlideState();
    if (IsInFlaggedTileOrBelowLimit(mPos.x, mPos.y + 0x6000, NULL, -1) != 0) {
        StopSlide();
        mBehaviorState = 0;
        SetCurrentFunc(HandlerFor(HANDLER_ROTATE_PITCH_DOWN));
        return TRUE;
    }
    if (mTargetVelocity.x == 0 && (mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
        mFlaggedTileEntrancesRemaining = 2;
        mVelocity.x = gSlideVelocityXByFacing[mFacing];
        mTargetVelocity.x = mVelocity.x;
        mMainTileContact.SetBoundsFromObject(this, &mTopBounds, &mUndersideBounds, &mSideBounds, NULL);
    }
    return TRUE;
}

void Togezo::StartSlide() {
    ReactiveObject::StartSlide();
    mUndersideBounds.mFlags = mUndersideBounds.mFlags | 0x2700000;
    mTopBounds.mFlags = mTopBounds.mFlags | 0x300000;
    mSideBounds.mFlags = mSideBounds.mFlags | 0x2700000;
    mMainTileContact.SetBoundsFromObject(this, &gTileContactTopBounds, &mUndersideBounds, &mSideBounds, NULL);
    mMainTileContact.mOwnerSlot = mOwnerSlot;
    mFlags = mFlags | 1;
    if (mIsUpsideDown != 0) {
        mRotation.mAngleX = -0x8000;
    } else {
        mRotation.mAngleX = 0;
    }
}

void Togezo::StopSlide() {
    ReactiveObject::StopSlide();
    mUndersideBounds.mFlags = mUndersideBounds.mFlags & ~0x2700000;
    mTopBounds.mFlags = mTopBounds.mFlags & ~0x300000;
    mSideBounds.mFlags = mSideBounds.mFlags & ~0x2700000;
    mMainTileContact.SetBoundsFromObject(this, &mTopBounds, &mUndersideBounds, &mSideBounds, NULL);
    mMainTileContact.mOwnerSlot = -1;
    mUnk_3df = 0;
    mCurrentFuncStep = 0;
    SetCurrentFunc(HandlerFor(HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_STOP_SLIDE));
}

void Togezo::StartBeingCarried() {
    ReactiveObject::StartBeingCarried();
    if ((u32) mCounter > 0x60) {
        mRecoveryHoldRemaining = mCounter;
    }
    mScale.x = 0x1c59;
    mScale.y = 0x1c59;
    mScale.z = 0x1c59;
    mModelKind = 2;
}

void Togezo::StopBeingCarried() {
    ReactiveObject::StopBeingCarried();
    mRecoveryHoldRemaining = 0;
}

BOOL Togezo::AdvanceBeingCarriedState() {
    if (AdvanceRecoveryCountdown() != 0) {
        SlotPlayer *slotObject = GetObjectBySlot(mOwnerSlot);
        mFacing = slotObject->mFacing;
        if (RefreshSideContactAndIsCenterSolid() != 0) {
            mCollider.RemoveFromColliderList();
            StartSoundId(SE_EMY_KAME_KERU, &mPos);
            AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
            StartDefeatedFlight(0, 0x3000, -0x300, 0);
            return TRUE;
        }
        StopBeingCarried();
        mBehaviorState = 0;
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
        mIsUpsideDown = 0;
        mRotation.mAngleX = 0;
        mVelocity.x = gVelocityXByParamBitAndFacing[(mCreationParam & 0x100) >> 8][mFacing];
        SetCurrentFunc(HandlerFor(HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_BEING_CARRIED_STATE));
        return TRUE;
    }
    return ReactiveObject::AdvanceBeingCarriedState();
}

void Togezo::StartBeingThrown() {
    ReactiveObject::StartBeingThrown();
    mUndersideBounds.mFlags = mUndersideBounds.mFlags | 0x2500000;
    mTopBounds.mFlags = mTopBounds.mFlags | 0x100000;
    mSideBounds.mFlags = mSideBounds.mFlags | 0x2500000;
    mMainTileContact.mOwnerSlot = mOwnerSlot;
    mFlags = mFlags | 1;
    if (mIsUpsideDown != 0) {
        mRotation.mAngleX = -0x8000;
    } else {
        mRotation.mAngleX = 0;
    }
}

void Togezo::StopBeingThrown() {
    ReactiveObject::StopBeingThrown();
    mUndersideBounds.mFlags = mUndersideBounds.mFlags & ~0x2500000;
    mTopBounds.mFlags = mTopBounds.mFlags & ~0x100000;
    mSideBounds.mFlags = mSideBounds.mFlags & ~0x2500000;
    mMainTileContact.mOwnerSlot = -1;
}

BOOL Togezo::AdvanceFlipFacingAndRotateYaw() {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mTogezoNsbmdAndNsbca.StartAnimation(0, 0, 0x1800, 0);
        mVelocity.x = 0;
        mVelocity.z = 0;
        mFacing = mFacing ^ 1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != -1) {
        mTogezoNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        if (mModelKind == 4) {
            u32 eventBits = gGlobalReactionFlags;
            if (((eventBits & 10) != 0 && ((1 << mContainingRectId) & gKnockUpRectMasks[0]) != 0) ||
                ((eventBits & 20) != 0 && ((1 << mContainingRectId) & gKnockUpRectMasks[1]) != 0)) {
                StartKnockedUpward();
                return TRUE;
            }
            mVelocity.y = 0;
            AdvancePositionByAngle();
            RefreshSurfaceVelocity();
            mMainTileContact.RefreshContactFlags(mMainTileContact.mContactFlags);
            RefreshSideContactsByMove();
            if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
                mVelocity.y = 0;
            }
            if (IsInFlaggedTileOrBelowLimit(mPos.x, mPos.y + 0x6000, NULL, -1) != 0) {
                SetCurrentFunc(HandlerFor(HANDLER_ROTATE_PITCH_DOWN_FROM_FLIP_FACING_AND_ROTATE_YAW_MODEL_KIND4));
                return TRUE;
            }
            YawByFacing endYaws = gEndYawByFacing;
            mRotation.mAngleY =
                mRotation.mAngleY + gYawPerCallByParamBitAndFacing[(mCreationParam & 0x100) >> 8][mFacing];
            if (mRotation.mAngleY == endYaws.mYawByFacing[mFacing]) {
                mVelocity.x = gVelocityXByParamBitAndFacing[(mCreationParam & 0x100) >> 8][mFacing];
                SetCurrentFunc(HandlerFor(HANDLER_MOVE_ALONG_CEILING_FROM_FLIP_FACING_AND_ROTATE_YAW));
                return TRUE;
            }
        } else {
            AdvanceVelocityY();
            AdvancePositionByAngle();
            RefreshSurfaceVelocity();
            mMainTileContact.RefreshContactFlags(mMainTileContact.mContactFlags);
            RefreshSideContactsByMove();
            if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
                mVelocity.y = 0;
                if ((s32) gSeqVariables[2] > 0) {
                    mTimer = 0x28;
                    mVelocity.y = 0x2000;
                }
            }
            if (IsInFlaggedTileOrBelowLimit(mPos.x, mPos.y + 0x6000, 0, -1) != 0) {
                SetCurrentFunc(HandlerFor(HANDLER_ROTATE_PITCH_DOWN_FROM_FLIP_FACING_AND_ROTATE_YAW_NOT_MODEL_KIND4));
                return TRUE;
            }
            mRotation.mAngleY =
                mRotation.mAngleY + gYawPerCallByParamBitAndFacing[(mCreationParam & 0x100) >> 8][mFacing];
            if (mRotation.mAngleY == gFacingAngleY[mFacing]) {
                mVelocity.x = gVelocityXByParamBitAndFacing[(mCreationParam & 0x100) >> 8][mFacing];
                SetCurrentFunc(HandlerFor(HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_FLIP_FACING_AND_ROTATE_YAW));
                return TRUE;
            }
        }
    }
    return TRUE;
}

BOOL Togezo::AdvanceRotatePitchDown() {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mCounter = 0x8000;
        mTargetVelocity.x = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == -1) {
        if (mModelKind != 1) {
            mModelKind = 1;
            mScale.x = 0x1b00;
            mScale.y = 0x1b00;
            mScale.z = 0x1b00;
            mRotation.mAngleY = gFacingAngleY[mFacing];
            mUndersideBounds.mFlags = gPaipoUndersideBounds.mFlags;
            mUndersideBounds.mFirst = gPaipoUndersideBounds.mFirst;
            mUndersideBounds.mSecond = gPaipoUndersideBounds.mSecond;
            mTopBounds.mFlags = gPaipoTopBounds.mFlags;
            mTopBounds.mFirst = gPaipoTopBounds.mFirst;
            mTopBounds.mSecond = gPaipoTopBounds.mSecond;
            mSideBounds.mFlags = gPaipoSideBounds.mFlags;
            mSideBounds.mFirst = gPaipoSideBounds.mFirst;
            mSideBounds.mSecond = gPaipoSideBounds.mSecond;
            mCollider.mParams.mHalfWidth = 0x6000;
        }
        mSpeedPerCall = 0;
    } else {
        ApproachTargetVelocityX();
        ApproachTargetVelocityY();
        AdvancePositionByAngle();
        RefreshSurfaceVelocity();
        mMainTileContact.RefreshContactFlags(mMainTileContact.mContactFlags);
        RefreshSideContactsByMove();
        mIsInFlaggedTileOrBelowLimit = IsInFlaggedTileOrBelowLimit(mPos.x, mPos.y + 0x6000, NULL, -1);
        if (mIsInFlaggedTileOrBelowLimit != 0) {
            if (mWasInFlaggedTileOrBelowLimit == 0) {
                if (mFlaggedTileEntrancesRemaining != 0) {
                    mFlaggedTileEntrancesRemaining = mFlaggedTileEntrancesRemaining - 1;
                }
                if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
                    mPos.y = gSurfaceHeights[gCurrentSlot] - 0x6000;
                }
            }
            mSpeedPerCall = 0x60;
            mVerticalTarget = 0x1800;
        } else {
            if (mFlaggedTileEntrancesRemaining == 0 && (mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
                mPos.y = gSurfaceHeights[gCurrentSlot] - 0x6000;
            }
            mSpeedPerCall = 0;
            mVerticalTarget = -0x4000;
        }
        DecayVelocityOnGround(0x300, 0x1000, 0x800);
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_UNDERSIDE_MASK) != 0) {
            mVelocity.y = 0;
        }
        if ((mMainTileContact.mContactFlags & (TILE_CONTACT_SIDE_RIGHT_MASK | TILE_CONTACT_SIDE_LEFT_MASK)) != 0) {
            mFacing = mFacing ^ 1;
            mRotation.mAngleY = gFacingAngleY[mFacing];
            mVelocity.x = -mVelocity.x;
            mTargetVelocity.x = -mTargetVelocity.x;
        }
        u16 pitch = mRotation.mAngleX;
        mCounter = mCounter - 0x800;
        mRotation.mAngleX = pitch - 0x800;
        if (mCounter == 0) {
            SetCurrentFunc(HandlerFor(HANDLER_ROLL_AND_REFLECT));
            return TRUE;
        }
    }
    return TRUE;
}

BOOL Togezo::AdvanceRotatePitchUp() {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        ResetToKindZero();
        mIsUpsideDown = 0;
        mRotation.mAngleX = -0x8000;
        mCounter = 0x8000;
        mTargetVelocity.x = 0;
        mVerticalTarget = -0x4000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == -1) {
        mSpeedPerCall = 0;
    } else {
        ApproachTargetVelocityY();
        AdvancePositionByAngle();
        RefreshSurfaceVelocity();
        mMainTileContact.RefreshContactFlags(mMainTileContact.mContactFlags);
        RefreshSideContactsByMove();
        if (IsInFlaggedTileOrBelowLimit(mPos.x, mPos.y + 0x6000, NULL, -1) != 0) {
            SetCurrentFunc(HandlerFor(HANDLER_ROTATE_PITCH_DOWN_FROM_ROTATE_PITCH_UP));
            return TRUE;
        }
        DecayVelocityOnGround(0x300, 0x1000, 0x800);
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_UNDERSIDE_MASK) != 0) {
            mVelocity.y = 0;
        }
        if ((mMainTileContact.mContactFlags & (TILE_CONTACT_SIDE_RIGHT_MASK | TILE_CONTACT_SIDE_LEFT_MASK)) != 0) {
            mFacing = mFacing ^ 1;
            mRotation.mAngleY = gFacingAngleY[mFacing];
            mVelocity.x = -mVelocity.x;
            mTargetVelocity.x = -mTargetVelocity.x;
        }
        u16 pitch = mRotation.mAngleX;
        mCounter = mCounter - 0xc00;
        mRotation.mAngleX = pitch + 0xc00;
        if ((u32) mCounter > 0x8000) {
            SetCurrentFunc(HandlerFor(HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_ROTATE_PITCH_UP));
            return TRUE;
        }
    }
    return TRUE;
}

s32 Togezo::TryInitOnCreate() {
    if (mKindNumber == PROCESS_KIND_CEILING_TOGEZO) {
        mModelKind = 4;
    } else {
        mModelKind = mCreationParam & 3;
    }
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mFirstCarrierObjectId = 0;
    mSecondCarrierObjectId = 0;
    mFlags = 0x8205;
    mEndBoundsSize.mX = 16;
    mEndBoundsSize.mY = 16;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 8;
    mViewBoundsSize.mX = 16;
    mViewBoundsSize.mY = 16;
    mUnk_614 = gSurfaceHeights[gCurrentSlot];
    if (mModelKind == 4) {
        mColliderParams.mOffsetX = gColliderParams.mOffsetX;
        mColliderParams.mOffsetY = gColliderParams.mOffsetY;
        mColliderParams.mHalfWidth = gColliderParams.mHalfWidth;
        mColliderParams.mHalfHeight = gColliderParams.mHalfHeight;
        mColliderParams.mCategory = gColliderParams.mCategory;
        mColliderParams.mSecondCategory = gColliderParams.mSecondCategory;
        mColliderParams.mCategoryMask = gColliderParams.mCategoryMask;
        mColliderParams.mSecondCategoryMask = gColliderParams.mSecondCategoryMask;
        mColliderParams.mFlags = gColliderParams.mFlags;
        mColliderParams.mContactCallback = gColliderParams.mContactCallback;
        mCollider.SetupCollider(this, &mColliderParams, 0);
        mCollider.AddToColliderList();
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
        mUndersideBounds.mFlags = gTogezoUndersideBounds.mFlags;
        mUndersideBounds.mFirst = gTogezoUndersideBounds.mFirst;
        mUndersideBounds.mSecond = gTogezoUndersideBounds.mSecond;
        mTopBounds.mFlags = gTogezoTopBounds.mFlags;
        mTopBounds.mFirst = gTogezoTopBounds.mFirst;
        mTopBounds.mSecond = gTogezoTopBounds.mSecond;
        mSideBounds.mFlags = gTogezoSideBounds.mFlags;
        mSideBounds.mFirst = gTogezoSideBounds.mFirst;
        mSideBounds.mSecond = gTogezoSideBounds.mSecond;
    } else if (mModelKind == 1) {
        mUndersideBounds.mFlags = gPaipoUndersideBounds.mFlags;
        mUndersideBounds.mFirst = gPaipoUndersideBounds.mFirst;
        mUndersideBounds.mSecond = gPaipoUndersideBounds.mSecond;
        mTopBounds.mFlags = gPaipoTopBounds.mFlags;
        mTopBounds.mFirst = gPaipoTopBounds.mFirst;
        mTopBounds.mSecond = gPaipoTopBounds.mSecond;
        mSideBounds.mFlags = gPaipoSideBounds.mFlags;
        mSideBounds.mFirst = gPaipoSideBounds.mFirst;
        mSideBounds.mSecond = gPaipoSideBounds.mSecond;
    } else {
        mColliderParams.mOffsetX = gColliderParams.mOffsetX;
        mColliderParams.mOffsetY = gColliderParams.mOffsetY;
        mColliderParams.mHalfWidth = gColliderParams.mHalfWidth;
        mColliderParams.mHalfHeight = gColliderParams.mHalfHeight;
        mColliderParams.mCategory = gColliderParams.mCategory;
        mColliderParams.mSecondCategory = gColliderParams.mSecondCategory;
        mColliderParams.mCategoryMask = gColliderParams.mCategoryMask;
        mColliderParams.mSecondCategoryMask = gColliderParams.mSecondCategoryMask;
        mColliderParams.mFlags = gColliderParams.mFlags;
        mColliderParams.mContactCallback = gColliderParams.mContactCallback;
        mCollider.SetupCollider(this, &mColliderParams, 0);
        mCollider.AddToColliderList();
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
        mUndersideBounds.mFlags = gTogezoUndersideBounds.mFlags;
        mUndersideBounds.mFirst = gTogezoUndersideBounds.mFirst;
        mUndersideBounds.mSecond = gTogezoUndersideBounds.mSecond;
        mTopBounds.mFlags = gTogezoTopBounds.mFlags;
        mTopBounds.mFirst = gTogezoTopBounds.mFirst;
        mTopBounds.mSecond = gTogezoTopBounds.mSecond;
        mSideBounds.mFlags = gTogezoSideBounds.mFlags;
        mSideBounds.mFirst = gTogezoSideBounds.mFirst;
        mSideBounds.mSecond = gTogezoSideBounds.mSecond;
    }
    mMainTileContact.SetBoundsFromObject(this, &mTopBounds, &mUndersideBounds, &mSideBounds, NULL);
    mMainTileContact.mPrevPos.mX = mPos.x;
    mCarryKind = 1;
    mThrowKind = 1;
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x6000;
    mCenterOffset.z = 0;
    mCounter = 0;
    mRotation.mAngleY = gFacingAngleY[mFacing];
    mTargetVelocity.x = 0;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
    mFlaggedTileEntrancesRemaining = 2;
    mTimer = 0;
    s32 modelKind = mModelKind;
    if (modelKind == 4) {
        mPos.y = mPos.y + 0x6000;
        mHasEnteredMoveAlongCeiling = 0;
        SetCurrentFunc(HandlerFor(HANDLER_MOVE_ALONG_CEILING_FROM_TRY_INIT_ON_CREATE));
    } else if (modelKind == 1) {
        SetCurrentFunc(HandlerFor(HANDLER_UNTIL_NOT_CARRIED_FROM_TRY_INIT_ON_CREATE));
    } else if (modelKind == 2) {
        mVelocity.y = 0;
        SetCurrentFunc(HandlerFor(HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_TRY_INIT_ON_CREATE));
    } else if (modelKind == 3) {
        mModelKind = 2;
        mIsUpsideDown = 1;
        mRotation.mAngleX = -0x8000;
        mVelocity.y = 0;
        SetCurrentFunc(HandlerFor(HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED));
    } else {
        mVelocity.x = gVelocityXByParamBitAndFacing[(mCreationParam & 0x100) >> 8][mFacing];
        SetCurrentFunc(HandlerFor(HANDLER_MOVE_UNTIL_WALL_OR_TILE));
    }
    return TRUE;
}

BOOL Togezo::AdvanceNormalState() {
    Vector probePos;
    mWasInFlaggedTileOrBelowLimit = mIsInFlaggedTileOrBelowLimit;
    AdvanceUpsideDownPitchAndFunc();
    if (IsPushedIntoSurface() != 0) {
        AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, 0);
        BurstAndRequestEnd();
        return TRUE;
    }
    if (mModelKind == 1) {
        if (TryCreateEmittersAtEndPos(&mPos) != 0) {
            BurstAndRequestEnd();
            return TRUE;
        }
        probePos.x = mPos.x;
        probePos.y = mPos.y;
        probePos.z = mPos.z;
        probePos.y = probePos.y + 0x6000;
        mFallSlowed = RefreshFallSlowdown(&probePos, -0x300);
    } else if (mModelKind == 4) {
        RefreshFallSlowdownAndAddRipple(0x300);
    } else {
        RefreshFallSlowdownAndAddRipple(-0x300);
    }
    TogezoFn carriedFunc = HandlerFor(HANDLER_UNTIL_NOT_CARRIED);
    BOOL isCarriedFunc = mCurrentFunc == carriedFunc;
    if (isCarriedFunc == 0) {
        RequestEndIfOutOfBounds(0);
    }
    mUnk_614 = gSurfaceHeights[gCurrentSlot];
    return TRUE;
}

void Togezo::ResetToKindZero() {
    mModelKind = 0;
    mRotation.mAngleX = 0;
    mUndersideBounds.mFlags = gTogezoUndersideBounds.mFlags;
    mUndersideBounds.mFirst = gTogezoUndersideBounds.mFirst;
    mUndersideBounds.mSecond = gTogezoUndersideBounds.mSecond;
    mTopBounds.mFlags = gTogezoTopBounds.mFlags;
    mTopBounds.mFirst = gTogezoTopBounds.mFirst;
    mTopBounds.mSecond = gTogezoTopBounds.mSecond;
    mSideBounds.mFlags = gTogezoSideBounds.mFlags;
    mSideBounds.mFirst = gTogezoSideBounds.mFirst;
    mSideBounds.mSecond = gTogezoSideBounds.mSecond;
    mCollider.mParams.mHalfWidth = 0x8000;
    mScale.x = 0x1b00;
    mScale.y = 0x1b00;
    mScale.z = 0x1b00;
}

void Togezo::ResolveEnemyContact(Collider *ownCollider, ReactiveObject *otherObject) {
    s32 contactValue = mCollider.mHalfOverlapColumns[4];
    TogezoFn moveFunc = HandlerFor(HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_RESOLVE_ENEMY_CONTACT);
    BOOL isMoveFunc = mCurrentFunc == moveFunc;
    if (isMoveFunc == 0) {
        return;
    }
    u8 facing = mFacing;
    if ((facing == 1 && contactValue > 0) || (facing == 0 && contactValue < 0)) {
        SetCurrentFunc(HandlerFor(HANDLER_FLIP_FACING_AND_ROTATE_YAW_FROM_RESOLVE_ENEMY_CONTACT));
    }
}

void Togezo::ResolveContactWithPlayer(Collider *ownCollider, SlotPlayer *otherObject) {
    if (mIsCarried != 0) {
        return;
    }
    BOOL isGuidedKind = otherObject->mKind == SLOT_PLAYER_KIND_GUIDED;
    if (isGuidedKind) {
        mSlotContactBlockRemaining[otherObject->mOwnerSlot] = 0x20;
        return;
    }
    u32 signBit = (ownCollider->mHalfOverlapColumns[0] & 0x80000000) >> 31;
    u8 side = signBit;
    s32 offsetValue = ownCollider->mHalfOverlapRows[0];
    if (GetBlueShellSlideKind(otherObject) == 1) {
        if ((side == 0 && otherObject->mMoveSpeed > 0) || (side != 0 && otherObject->mMoveSpeed < 0)) {
            otherObject->mMoveSpeed = 0;
        }
        if (mFacing == side) {
            return;
        }
        TogezoFn moveFunc = HandlerFor(HANDLER_MOVE_UNTIL_WALL_OR_TILE_FROM_RESOLVE_CONTACT_WITH_PLAYER);
        BOOL isMoveFunc = mCurrentFunc == moveFunc;
        if (isMoveFunc == 0) {
            return;
        }
        SetCurrentFunc(HandlerFor(HANDLER_FLIP_FACING_AND_ROTATE_YAW));
    } else {
        TogezoFn upsideDownFunc = HandlerFor(HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_RESOLVE_CONTACT_WITH_PLAYER);
        BOOL isUpsideDownFunc = mCurrentFunc == upsideDownFunc;
        if (isUpsideDownFunc != 0) {
            if (TryStartBeingCarriedBy(otherObject) != 0) {
                return;
            }
            StartSlideFromStriker(otherObject);
            return;
        }
        if (mTimer != 0 && offsetValue < 0 && -(offsetValue << 1) < 0x6000) {
            mSlotContactBlockRemaining[otherObject->mOwnerSlot] = 0;
            return;
        }
        TryResolveContactAndSetFacing(otherObject);
    }
}

s32 Togezo::DrawObject() {
    if (mIsCarried != 0) {
        Jugem *carrier = (Jugem *) FindObjectById(mFirstCarrierObjectId);
        if (carrier != NULL) {
            Vector *firstCarrierPos = &carrier->mThrowNodePos;
            mPos.x = firstCarrierPos->x;
            mPos.y = firstCarrierPos->y;
            mPos.z = firstCarrierPos->z;
        } else {
            ThunderJugem *secondCarrier = (ThunderJugem *) FindObjectById(mSecondCarrierObjectId);
            if (secondCarrier != NULL) {
                Vector *secondCarrierPos = &secondCarrier->mThrowNodePos;
                mPos.x = secondCarrierPos->x;
                mPos.y = secondCarrierPos->y;
                mPos.z = secondCarrierPos->z;
            }
        }
    }
    if (mIsHidden != 0) {
        return TRUE;
    }
    Vector drawPos = mPos;
    Rotation drawAngles = mRotation;
    CallWrapPositionFunc(&drawPos, &drawAngles, 1);
    RefreshDrawScale();
    if (mModelKind == 1) {
        drawPos.y = drawPos.y + 0x6000;
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationMatrixY(&gScratchMatrix, drawAngles.mAngleY);
        ConcatRotationMatrixZ(&gScratchMatrix, drawAngles.mAngleZ);
        ConcatRotationMatrixX(&gScratchMatrix, drawAngles.mAngleX);
        mPaipoNsbmd.mDrawMatrix = gScratchMatrix;
        mPaipoNsbmd.DrawWithScale(&mDrawScale);
    } else {
        drawPos.y = drawPos.y - 0x1000;
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationMatrixY(&gScratchMatrix, drawAngles.mAngleY);
        ConcatRotationMatrixZ(&gScratchMatrix, drawAngles.mAngleZ);
        ConcatTranslationMatrix(&gScratchMatrix, 0, 0x6000, 0);
        ConcatRotationMatrixX(&gScratchMatrix, drawAngles.mAngleX);
        ConcatTranslationMatrix(&gScratchMatrix, 0, -0x6000, 0);
        if (mModelKind == 0 || mModelKind == 4) {
            mTogezoNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
            mTogezoNsbmdAndNsbca.DrawWithScale(&mDrawScale);
        } else {
            mTogezoShellNsbmd.mDrawMatrix = gScratchMatrix;
            mTogezoShellNsbmd.DrawWithScale(&mDrawScale);
        }
        if (gWrapLevel == 1) {
            s32 horizontalPos = drawPos.x;
            s32 isWrapped = 0;
            if (horizontalPos < 0x10000) {
                drawPos.x = horizontalPos + 0x100000;
                isWrapped = 1;
            } else if (horizontalPos > 0xf0000) {
                drawPos.x = horizontalPos - 0x100000;
                isWrapped = 1;
            }
            if (isWrapped != 0) {
                WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
                ConcatRotationMatrixY(&gScratchMatrix, drawAngles.mAngleY);
                ConcatRotationMatrixZ(&gScratchMatrix, drawAngles.mAngleZ);
                ConcatTranslationMatrix(&gScratchMatrix, 0, 0x6000, 0);
                ConcatRotationMatrixX(&gScratchMatrix, drawAngles.mAngleX);
                ConcatTranslationMatrix(&gScratchMatrix, 0, -0x6000, 0);
                if (mModelKind == 0 || mModelKind == 4) {
                    mTogezoNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
                    mTogezoNsbmdAndNsbca.DrawWithScale(&mDrawScale);
                } else {
                    mTogezoShellNsbmd.mDrawMatrix = gScratchMatrix;
                    mTogezoShellNsbmd.DrawWithScale(&mDrawScale);
                }
            }
        }
    }
    return TRUE;
}

void Togezo::NotifyEndRequested() {}

s32 Togezo::Release() {
    s32 i;
    for (i = 0; i < GetSlotCount(); i++) {
        SlotPlayer *slotObject = GetObjectBySlot(i);
        if (slotObject != NULL && slotObject->mLinkedObject == this) {
            TryUnlinkObject(slotObject, this);
        }
    }
    return TRUE;
}

void Togezo::AdvanceVisualsAfterMove() {
    s32 behaviorState = mBehaviorState;
    if (behaviorState == 7 || behaviorState == 9) {
        mRotation.mAngleY = mRotation.mAngleY + gRotateYawPerCallHighByFacing[mFacing];
    }
}

s32 Togezo::ReactToHazard() {
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    s32 state = mBehaviorState;
    if (state != 0) {
        if (state == 9) {
            StopSlide();
        } else if (state == 7) {
            StopBeingThrown();
        } else if (state == 5) {
            StopBeingCarried();
        }
        mBehaviorState = 0;
    }
    mFacing = mHazardSide;
    if (mModelKind == 1 && (mCreationParam & 0x10) != 0) {
        StartDefeatedFlight(gSideVelocityX[mFacing], 0x3000, -0x300, 0);
        return;
    }
    mIsUpsideDown = 1;
    mVelocity.x = gSideVelocityX[mFacing] >> 1;
    mVelocity.y = 0x3800;
    mVelocity.z = 0;
    mCurrentFuncStep = 0;
    SetCurrentFunc(HandlerFor(HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_REACT_TO_HAZARD));
}

void Togezo::StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                 u8 unreadValue) {
    mCollider.RemoveFromColliderList();
    if (mModelKind != 1 || (mCreationParam & 0x10) == 0) {
        mModelKind = 2;
        mScale.x = 0x1c59;
        mScale.y = 0x1c59;
        mScale.z = 0x1c59;
    }
    mRotation.mAngleY = gFacingAngleY[mFacing];
    ReactiveObject::StartDefeatedFlight(horizontalVelocity, verticalVelocity, verticalAcceleration, unreadValue);
}

void Togezo::ReactToEnemyContact() {
    mRotation.mAngleY = gFacingAngleY[mFacing];
    ReactiveObject::ReactToEnemyContact();
}

void Togezo::ReactToPlayerAttack() {
    mRotation.mAngleY = gFacingAngleY[mFacing];
    ReactiveObject::ReactToPlayerAttack();
}

void Togezo::ReactToProjectile() {
    mRotation.mAngleY = gFacingAngleY[mFacing];
    ReactiveObject::ReactToProjectile();
}

void Togezo::ReactToGiantContact() {
    mRotation.mAngleY = gFacingAngleY[mFacing];
    ReactiveObject::ReactToGiantContact();
}

void Togezo::ReactToRecordedContact() {
    mRotation.mAngleY = gFacingAngleY[mFacing];
    ReactiveObject::ReactToRecordedContact();
}

void Togezo::ReactToGroundPoundDive() {
    SlotPlayer *slotObject = GetObjectBySlot(mOwnerSlot);
    Vector emitterPos;
    u8 side = IsLeftOfOther(slotObject);
    TogezoFn upsideDownFunc = HandlerFor(HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_REACT_TO_GROUND_POUND_DIVE_CHECK);
    BOOL isUpsideDownFunc = mCurrentFunc == upsideDownFunc;
    if (isUpsideDownFunc != 0 || GetBlueShellSlideKind(slotObject) == 1 || mKindNumber == PROCESS_KIND_CEILING_TOGEZO) {
        if (GetBlueShellSlideKind(slotObject) == 1 && mModelKind == 1) {
            mRotation.mAngleY = gFacingAngleY[mFacing];
            ReactToProjectile();
            return;
        }
        s32 verticalTotal = mOwnContactPoint.mY + mOtherContactPoint.mY;
        s32 horizontalTotal = mOwnContactPoint.mX + mOtherContactPoint.mX;
        s32 verticalMiddle = verticalTotal >> 1;
        s32 horizontalMiddle = horizontalTotal >> 1;
        emitterPos.x = horizontalMiddle;
        emitterPos.y = verticalMiddle;
        emitterPos.z = 0x200000;
        CreateEmitterAt(0xb6, &emitterPos);
        CreateEmitterAt(0xb7, &emitterPos);
        CreateEmitterAt(0xb8, &emitterPos);
        CreateEmitterAt(0xb9, &emitterPos);
        SetCurrentFunc(HandlerFor(HANDLER_UPSIDE_DOWN_UNTIL_RECOVERED_FROM_REACT_TO_GROUND_POUND_DIVE));
        mUnk_3df = 1;
        StartSlideFromStriker(slotObject);
        mTargetVelocity.x = gStrikerSlideVelocityXByFacing[side];
        mVelocity.x = mTargetVelocity.x;
    } else {
        TryResolveContactAndSetFacing(slotObject);
    }
}

BOOL Togezo::TryResolveContactAndSetFacing(SlotPlayer *otherObject) {
    if (otherObject->TryTakeDamage(this, 0, 0x4000, 0) != 0) {
        u8 facing = IsRightOfOther(otherObject);
        if (mFacing != facing) {
            mFacing = facing;
            mRotation.mAngleY = gFacingAngleY[mFacing];
            mVelocity.x = -mVelocity.x;
            mTargetVelocity.x = -mTargetVelocity.x;
        }
        return TRUE;
    }
    return FALSE;
}

BOOL Togezo::IsOutsideView() {
    BoundsRect viewRect;
    viewRect.mOffsetX = mBoundsOffset.mX << 12;
    viewRect.mOffsetY = mBoundsOffset.mY << 12;
    viewRect.mHalfWidth = mViewBoundsSize.mX << 11;
    viewRect.mHalfHeight = mViewBoundsSize.mY << 11;
    mIsHidden = 0;
    if (IsBoundsOutsideView(&mPos, &viewRect, (s8) gCurrentSlot) != 0) {
        mIsHidden = 1;
        return FALSE;
    }
    return FALSE;
}

Togezo *CreateWithMaskedParam(Vector *pos, u32 param) {
    return CreateWithStartValuesAs<Togezo>(PROCESS_KIND_TOGEZO, (param & 0x1113) | 0x8000, pos, NULL, NULL, NULL);
}
