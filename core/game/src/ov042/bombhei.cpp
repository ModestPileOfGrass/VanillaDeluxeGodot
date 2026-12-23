#include "ov042/obj_rot_cannon.h"
#include "ov042/bombhei.h"
#include "types.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov000/reactive_object.h"
#include "main/sound_requests.h"
#include "ov042/killer.h"
#include "ov042/killer_cannon.h"
#include "ov011/slot_player_state.h"
#include "main/second_startup_screen.h"
#include "ov000/tile_contact_find.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "ov019/chorotank.h"
#include "ov000/collider.h"
#include "ov010/carrying_segment_chain.h"
#include "ov010/slot_player_value_tables.h"
#include "ov010/segment_chain.h"
#include "ov010/rotated_strip.h"
#include "ov010/load_idokan_nsbtx_wrapper.h"
#include "ov010/common.h"
#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "signed_word_pair.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/save_blocks.h"
#include "main/file_slot_loading.h"
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "ov000/tile_map_view_ov000.h"
#include "itcm/tile_contact_itcm.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "main/sound_ids.h"
#include "timing.h"
#include "func_step.h"

// Frames mFuseTimer counts before the fuse expires, and frames mStartTimer delays the surface check of a spawned one.
#define BOMBHEI_FUSE_FRAMES 0xf0
#define BOMBHEI_SURFACE_CHECK_DELAY_FRAMES 5

const TileBoundsRecord gBombheiUndersideBounds = {0, 0, 0x10000};
const TileBoundsRecord gBombheiTopBounds = {0, 0, 0};

static inline BOOL IsCurrentFuncEqual(BombheiFn *currentFuncEntry, BombheiFn expectedFunc) {
    return *currentFuncEntry == expectedFunc;
}

const TileBoundsRecord gBombheiSideBounds = {0, 0x6000, 0x6000};

ProcessKindRecord gBombheiRecord = {{CreateBombhei, 0x23, 0x30}, LoadBombheiFiles};

const ColliderParams gBombheiColliderParams = {0, 0x8000, 0x8000, 0x8000, 4,
                                               0, 0x93,   0xfffe, 0,      ResolveEnemyOrPlayerContact};

const s16 gYawPerCallByFacing[2] = {0x400, -0x400};
// Not read. The data order of this file needs this object here; what it held is not known.
static const s16 sUnreadPair[2] = {1, 2};

const s16 gMoveVelocityXByFacing[2] = {0x800, -0x800};

Process *CreateBombhei() {
    return new Bombhei();
}

BOOL LoadBombheiFiles() {
    AcquireHeapFileInActiveSlots(0xc70904d1, 0);
    AcquireHeapFileInActiveSlots(0xc70804d0, 0);
    return TRUE;
}

const s16 gPushVelocityXByFacing[2] = {0x2800, -0x2800};

BOOL Bombhei::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(0xc70904d1);
    NNSG3dResFileHeader *animationFile = FindSlotFileData(0xc70804d0);
    if (mBombheiNsbmdAndNsbca.TryInitModelAndAnm(modelFile, animationFile, 0, 0, 0) != 0) {
        return TRUE;
    }
    return FALSE;
}

BOOL Bombhei::SetCurrentFunc(BombheiFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mPrevFunc = mCurrentFunc;
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void Bombhei::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL Bombhei::AdvanceMoveUntilWall(s32 handlerArg) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mBombheiNsbmdAndNsbca.StartAnimation(1, 0, 0x800, 0);
        mVelocity.x = gMoveVelocityXByFacing[mFacing];
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshSurfaceVelocity();
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
            mVelocity.y = 0;
        }
        mMainTileContact.RefreshContactFlags(mMainTileContact.mContactFlags);
        RefreshSideContactsByMove();
        if ((mMainTileContact.mContactFlags & (TILE_CONTACT_SIDE_RIGHT_MASK << mFacing)) != 0) {
            SetCurrentFunc(&Bombhei::AdvanceFlipFacingAndRotate, 0);
            return TRUE;
        }
        mBombheiNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Bombhei::AdvanceFlipFacingAndRotate(s32 handlerArg) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mBombheiNsbmdAndNsbca.StartAnimation(1, 0, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.z = 0;
        mFacing = mFacing ^ 1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshSurfaceVelocity();
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
            mVelocity.y = 0;
        }
        mMainTileContact.RefreshContactFlags(mMainTileContact.mContactFlags);
        RefreshSideContactsByMove();
        s16 yaw = mRotation.mAngleY;
        if (yaw == gFacingAngleY[mFacing]) {
            SetCurrentFunc(mPrevFunc, 0);
            return TRUE;
        }
        mRotation.mAngleY = yaw + gYawPerCallByFacing[mFacing];
        mBombheiNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Bombhei::TryExpireFuse() {
    mFuseTimer = mFuseTimer - 1;
    return mFuseTimer == 0;
}

BOOL Bombhei::AdvanceMoveAndCountFuse(s32 handlerArg) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mRotation.mAngleY = gFacingAngleY[mFacing];
        mBombheiNsbmdAndNsbca.StartAnimation(2, 0, 0x800, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mHasCreatorBit != 0 && mHasLanded == 0) {
            mPos.x = mPos.x + gSlotViewVelocity[0].x;
        }
        if (mStartTimer != 0) {
            mStartTimer = mStartTimer - 1;
        } else {
            RefreshSurfaceVelocity();
            if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
                mHasLanded = 1;
                DecayVelocityOnGround(0x300, 0x800, 0x800);
                if (mHasCreatorBit != 0 && mVelocity.y != 0) {
                    StartSoundId(SE_OBJ_BOMB_LAND, &mPos);
                }
            }
            mMainTileContact.RefreshContactFlags(mMainTileContact.mContactFlags);
            RefreshSideContactsByMove();
        }
        if (TryExpireFuse() != 0) {
            SetCurrentFunc(&Bombhei::AdvanceExplodeAndBreakTiles, 0);
            return TRUE;
        }
        mBombheiNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Bombhei::AdvanceSlideAndHalveAtWalls(s32 handlerArg) {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mBombheiNsbmdAndNsbca.StartAnimation(2, 0, 0x800, 0);
        mChainCount = 0;
        mSpeedPerCall = 0x100;
        mVelocity.x = gStrikerSlideVelocityXByFacing[mFacing];
        mTargetVelocity.x = 0;
        mRotation.mAngleY = gFacingAngleY[mFacing];
        mSlotContactBlockRemaining[mOwnerSlot] = 10;
        mCollider.mParams.mSecondCategory = COLLIDER_SECOND_CATEGORY_CARRIED_SLIDING;
        mCollider.mParams.mContactCallback = ResolveSlidingContact;
        StartSoundId(SE_EMY_KAME_KERU, &mPos);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == FUNC_STEP_EXIT) {
        mChainCount = 0;
        mSpeedPerCall = 0;
        mTargetVelocity.x = 0;
        mCollider.mParams.mSecondCategory = 0;
        mCollider.mParams.mContactCallback = ResolveEnemyOrPlayerContact;
    } else {
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        s32 contactBits = RefreshSurfaceVelocity();
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
            if (mSpeedPerCall != 0) {
                DecayVelocityOnGround(0x300, 0x1000, 0x800);
            } else {
                DecayVelocityOnGround(0x300, 0x800, 0x800);
            }
        }
        mMainTileContact.RefreshContactFlags(contactBits);
        RefreshSideContactsByMove();
        if ((mMainTileContact.mContactFlags & (TILE_CONTACT_SIDE_RIGHT_MASK << mFacing)) != 0) {
            mFacing ^= 1;
            mRotation.mAngleY = gFacingAngleY[mFacing];
            mVelocity.x = -mVelocity.x >> 1;
        }
        if (TryExpireFuse() != 0) {
            SetCurrentFunc(&Bombhei::AdvanceExplodeAndBreakTiles, 0);
            return TRUE;
        }
        if (mVelocity.x == 0) {
            SetCurrentFunc(&Bombhei::AdvanceMoveAndCountFuse, 0);
            return TRUE;
        }
        mBombheiNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void Bombhei::StartBeingCarried() {
    mBombheiNsbmdAndNsbca.StartAnimation(0, 0, 0x800, 0);
    mCollider.mParams.mCategoryMask = mCollider.mParams.mCategoryMask | COLLIDER_CATEGORY_MASK_CARRIED;
    mCollider.mParams.mSecondCategory = COLLIDER_SECOND_CATEGORY_CARRIED_SLIDING;
    mCollider.mParams.mContactCallback = ResolveCarriedContact;
}

void Bombhei::StopBeingCarried() {
    ReactiveObject::StopBeingCarried();
    mRotation.mAngleY = gFacingAngleY[mFacing];
    mBombheiNsbmdAndNsbca.StartAnimation(2, 0, 0x800, 0);
}

void Bombhei::StartBeingThrown() {
    ReactiveObject::StartBeingThrown();
    mCollider.mParams.mSecondCategory = 0;
    mCollider.mParams.mContactCallback = (ColliderContactFn) ResolveMovingContact;
}

void Bombhei::StopBeingThrown() {
    ReactiveObject::StopBeingThrown();
    mLastPlayerSlot = mOwnerSlot;
}

BOOL Bombhei::AdvanceBeingCarriedState() {
    if (TryExpireFuse() != 0) {
        mFacing = GetObjectBySlot(mOwnerSlot)->mFacing;
        if (RefreshSideContactAndIsCenterSolid() != 0) {
            mCollider.RemoveFromColliderList();
            StartSoundId(SE_EMY_KAME_KERU, &mPos);
            AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
            StartDefeatedFlight(0, 0x3000, -0x300, 0);
            return TRUE;
        }
        mLastPlayerSlot = mOwnerSlot;
        StopBeingCarried();
        mBehaviorState = 0;
        SetCurrentFunc(&Bombhei::AdvanceExplodeAndBreakTiles, 0);
        return TRUE;
    }
    return ReactiveObject::AdvanceBeingCarriedState();
}

BOOL Bombhei::AdvanceThrownReverseKeepSpeedState() {
    if (TryExpireFuse() != 0) {
        mLastPlayerSlot = mOwnerSlot;
        StopBeingThrown();
        mBehaviorState = 0;
        SetCurrentFunc(&Bombhei::AdvanceExplodeAndBreakTiles, 0);
        return TRUE;
    }
    return ReactiveObject::AdvanceThrownReverseKeepSpeedState();
}

void Bombhei::SetFacingAndPushVelocity() {
    mRotation.mAngleY = gFacingAngleY[mFacing];
    mVelocity.x = gPushVelocityXByFacing[mFacing];
    mVelocity.y = 0x2000;
    mVelocity.z = 0;
}

BOOL Bombhei::AdvanceMoveAndReverseAtWalls(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        StartSoundId(SE_EMY_KAME_KERU, &mPos);
        mChainCount = 0;
        mCollider.mParams.mContactCallback = (ColliderContactFn) ResolveMovingContact;
        mVerticalAcceleration = -0x300;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == FUNC_STEP_EXIT) {
        mChainCount = 0;
        mCollider.mParams.mCategoryMask = mCollider.mParams.mCategoryMask & ~COLLIDER_CATEGORY_MASK_THROWN_OR_SLIDING;
        mCollider.mParams.mContactCallback = (ColliderContactFn) ResolveEnemyOrPlayerContact;
    } else {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        s32 contactBits = RefreshSurfaceVelocity();
        DecayVelocityOnGround(0x300, 0x800, 0x800);
        mMainTileContact.RefreshContactFlags(contactBits);
        RefreshSideContactsByMove();
        u8 facingBit = mFacing;
        if ((mMainTileContact.mContactFlags & (TILE_CONTACT_SIDE_RIGHT_MASK << facingBit)) != 0) {
            mFacing = facingBit ^ 1;
            mRotation.mAngleY = gFacingAngleY[mFacing];
            mVelocity.x = -mVelocity.x;
        }
        if (mVelocity.x == 0) {
            SetCurrentFunc(&Bombhei::AdvanceMoveAndCountFuse, 0);
            return TRUE;
        }
        if (TryExpireFuse() != 0) {
            SetCurrentFunc(&Bombhei::AdvanceExplodeAndBreakTiles, 0);
            return TRUE;
        }
    }
    return TRUE;
}

const u16 gExplosionTileOffsets[18] = {0xfff0, 0,      0x10,   0xfff0, 0, 0x10, 0xfff0, 0,    0x10,
                                       0xfff0, 0xfff0, 0xfff0, 0,      0, 0,    0x10,   0x10, 0x10};

const u8 gTransientInitByteByTileValue[4] = {5, 2, 1, 6};

BOOL Bombhei::AdvanceExplodeAndBreakTiles(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        CreateEmitterAt(19, &mPos);
        CreateEmitterAt(20, &mPos);
        CreateEmitterAt(21, &mPos);
        CreateEmitterAt(22, &mPos);
        CreateEmitterAt(23, &mPos);
        CreateEmitterAt(24, &mPos);
        CreateEmitterAt(25, &mPos);
        StartSoundId(SE_EMY_BH_BOMB, &mPos);
        if (mHasCreatorBit != 0) {
            StartShakeOnMatchingSlots(4, mContainingRectId);
        }
        mExplosionFrames = 0;
        mColliderStartTimer = 1;
        mCollider.mParams.mCategoryMask = 0;
        mCollider.mParams.mContactCallback = NULL;
        mRotation.mAngleY = gFacingAngleY[mFacing];
        mPos.y = mPos.y + 0x8000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (mColliderStartTimer != 0) {
            mColliderStartTimer = mColliderStartTimer - 1;
            if (mColliderStartTimer != 0) {
                return TRUE;
            }
            mCollider.mParams.mSecondCategory = COLLIDER_SECOND_CATEGORY_CARRIED_SLIDING;
            mCollider.mParams.mCategoryMask = mCollider.mParams.mCategoryMask | 0x1b3;
            mCollider.mParams.mSecondCategoryMask = 0;
            mCollider.mParams.mOffsetX = 0;
            mCollider.mParams.mOffsetY = 0;
            mCollider.mParams.mHalfWidth = 0x12000;
            mCollider.mParams.mHalfHeight = 0x12000;
            mCollider.mParams.mContactCallback = (ColliderContactFn) ResolveExplosionContact;
        }
        u16 offsetIndex = mExplosionFrames;
        if (offsetIndex < 9) {
            s32 cellIndex = 0;
            s32 pixelRow = -mPos.y >> 12;
            s32 centerRow = (pixelRow & 0xfff0) + 8;
            s32 centerColumn = (0xfff0 & (mPos.x >> 12)) + 8;
            u16 blockColumn = (u16) centerColumn;
            u16 blockRow = (u16) centerRow;
            blockColumn += gExplosionTileOffsets[offsetIndex];
            blockRow += gExplosionTileOffsets[offsetIndex + 9];
            s32 blockWorldY = -blockRow << 12;
            s32 zeroTileValue = cellIndex;
            s32 zeroInitByte = cellIndex;
            s32 zeroPieceArg = cellIndex;
            s32 transientKind = 22;
            for (; cellIndex < 2; cellIndex++) {
                s32 tileFlags = gTileMapView->GetTileFlagsForSlot(blockColumn, blockRow, gCurrentSlot);
                if ((tileFlags & 0x1c0000) != 0) {
                    gTileMapView->WriteTileValueFromTable(blockColumn, blockRow, zeroTileValue, zeroTileValue);
                    Vector piecePosition(blockColumn << 12, blockWorldY, 0x200000);
                    u32 initByte;
                    if ((tileFlags & 0x40000) != 0) {
                        initByte = 3;
                    } else if ((tileFlags & 0x100000) != 0) {
                        initByte = zeroInitByte;
                    } else {
                        initByte = gTransientInitByteByTileValue[0x80003 - tileFlags];
                    }
                    AddTransientToPool(transientKind, &piecePosition, zeroPieceArg, zeroPieceArg, 3,
                                       (initByte << 8) | 2);
                    StartSoundId(SE_OBJ_BLOCK_BREAK, &piecePosition);
                }
                blockColumn = blockColumn + 16;
            }
        }
        mExplosionFrames = mExplosionFrames + 1;
        if (mExplosionFrames < 16) {
            return TRUE;
        }
        RequestEndAndAdjustEntry(1);
    }
    return TRUE;
}

BOOL Bombhei::AdvanceWhileCarried(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mBombheiNsbmdAndNsbca.StartAnimation(2, 0, 0x800, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == FUNC_STEP_EXIT) {
        mCollider.SetupCollider(this, &gBombheiColliderParams, 0);
        mCollider.AddToColliderList();
        mRotation.mAngleY = gFacingAngleY[mFacing];
    } else {
        if (mIsCarried == 0) {
            mLastPlayerSlot = 0;
            SetCurrentFunc(&Bombhei::AdvanceMoveAndCountFuse, 0);
            return TRUE;
        }
        mBombheiNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

const s32 gStartVelocityXByKind[4] = {0, 0, -0x800, 0x800};

const s32 gStartVelocityYByKind[4] = {0x800, -0x800, 0, 0};

BOOL Bombhei::AdvanceMoveFromParamVelocity(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        u8 kindBits = mCreationParam & 3;
        mBombheiNsbmdAndNsbca.StartAnimation(1, 0, 0x800, 0);
        mCollider.SetupCollider(this, &gBombheiColliderParams, 0);
        mCollider.AddToColliderList();
        if ((kindBits & 2) != 0) {
            mFacing = (kindBits & 1) ^ 1;
        } else {
            mFacing = GetNearestHorizontalSignBit(this, &mPos);
        }
        mRotation.mAngleY = gFacingAngleY[mFacing];
        mVelocity.x = gStartVelocityXByKind[kindBits];
        mVelocity.y = gStartVelocityYByKind[kindBits];
        mVelocity.z = 0;
        mFirstTimer = 0x20;
        mCollider.mParams.mCategoryMask = mCollider.mParams.mCategoryMask & ~0x10;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step == FUNC_STEP_EXIT) {
        mCollider.mParams.mCategoryMask = mCollider.mParams.mCategoryMask | 0x10;
        mPos.z = 0x80000;
    } else {
        if (mFirstTimer == 0) {
            SetCurrentFunc(&Bombhei::AdvanceMoveUntilWall, 0);
            return TRUE;
        }
        AdvancePosByVelocity();
        mBombheiNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void Bombhei::StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                  u8 unreadValue) {
    mCollider.RemoveFromColliderList();
    ReactiveObject::StartDefeatedFlight(horizontalVelocity, verticalVelocity, verticalAcceleration, unreadValue);
}

s32 Bombhei::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return 0;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mHasLanded = 0;
    mCarrierObjectId = 0;
    mCarryKind = 1;
    mThrowKind = 1;
    mFuseTimer = BOMBHEI_FUSE_FRAMES;
    mTargetVelocity.x = 0;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
    mFlags = 1;
    mEndBoundsSize.mX = 16;
    mEndBoundsSize.mY = 16;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 8;
    mViewBoundsSize.mX = 16;
    mViewBoundsSize.mY = 16;
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x8000;
    mCenterOffset.z = 0;
    mMainTileContact.SetBoundsFromObject(this, &gBombheiTopBounds, &gBombheiUndersideBounds, &gBombheiSideBounds, NULL);
    mMainTileContact.mPrevPos.mX = mPos.x;
    mStartTimer = 0;
    u32 parameter = mCreationParam;
    if ((parameter & 0x80000000) != 0) {
        mHasCreatorBit = 1;
        SetCurrentFunc(&Bombhei::AdvanceWhileCarried, 0);
    } else if ((parameter & 0x40000000) != 0) {
        SetCurrentFunc(&Bombhei::AdvanceMoveFromParamVelocity, 0);
    } else if ((parameter & 0x20000000) != 0) {
        mHasCreatorBit = 1;
        mStartTimer = BOMBHEI_SURFACE_CHECK_DELAY_FRAMES;
        mCollider.SetupCollider(this, &gBombheiColliderParams, 0);
        mCollider.AddToColliderList();
        SetCurrentFunc(&Bombhei::AdvanceMoveAndCountFuse, 0);
    } else {
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
        mRotation.mAngleY = gFacingAngleY[mFacing];
        mCollider.SetupCollider(this, &gBombheiColliderParams, 0);
        mCollider.AddToColliderList();
        SetCurrentFunc(&Bombhei::AdvanceMoveUntilWall, 0);
    }
    return 1;
}

void Bombhei::ResolveContactWithPlayer(Collider *collider, SlotPlayer *other) {
    if (mIsCarried != 0) {
        return;
    }
    s32 sideValue;
    u8 contactSide = (collider->mHalfOverlapColumns[0] & 0x80000000) >> 31;
    BombheiFn countFuseFunc = &Bombhei::AdvanceMoveAndCountFuse;
    BOOL isCountFuse = mCurrentFunc == countFuseFunc;
    if (isCountFuse) {
        goto hit;
    }
    {
        BombheiFn slideFunc = &Bombhei::AdvanceSlideAndHalveAtWalls;
        BOOL isSlide = mCurrentFunc == slideFunc;
        if (isSlide) {
            goto hit;
        }
    }
    {
        BombheiFn reverseFunc = &Bombhei::AdvanceMoveAndReverseAtWalls;
        BOOL isReverse = mCurrentFunc == reverseFunc;
        if (isReverse == 0) {
            goto miss;
        }
    }
hit: {
    if (TryStartBeingCarriedBy(other) != 0) {
        return;
    }
    mFacing = contactSide;
    SetFacingAndPushVelocity();
    mLastPlayerSlot = other->mOwnerSlot;
    mCurrentFuncStep = FUNC_STEP_ENTER;
    SetCurrentFunc(&Bombhei::AdvanceMoveAndReverseAtWalls, 0);
    return;
}
miss:
    s32 contactResult = ResolveStompContact(collider, 0x480, 1, 0);
    if (contactResult != 0) {
        if (contactResult != 1) {
            return;
        }
        BombheiFn paramVelocityFunc = &Bombhei::AdvanceMoveFromParamVelocity;
        BOOL isParamVelocity = mCurrentFunc == paramVelocityFunc;
        if (isParamVelocity) {
            sideValue = gSignByDirection[mFacing ^ 1];
            mMainTileContact.RefreshSideContactFlags(&sideValue, 0);
        }
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mLastPlayerSlot = other->mOwnerSlot;
        SetCurrentFunc(&Bombhei::AdvanceMoveAndCountFuse, 0);
        return;
    }
    if (GetBlueShellSlideKind(other) == 1) {
        if ((contactSide == 0 && other->mMoveSpeed > 0) || (contactSide != 0 && other->mMoveSpeed < 0)) {
            other->mMoveSpeed = 0;
        }
        if (mFacing == contactSide) {
            return;
        }
        BombheiFn moveUntilWallFunc = &Bombhei::AdvanceMoveUntilWall;
        BOOL isMoveUntilWall = mCurrentFunc == moveUntilWallFunc;
        if (isMoveUntilWall == 0) {
            return;
        }
        SetCurrentFunc(&Bombhei::AdvanceFlipFacingAndRotate, 0);
    } else {
        other->TryTakeDamage(this, 0, 0x4000, 0);
    }
}

void Bombhei::ResolveEnemyContact(Collider *collider, ReactiveObject *other) {
    if (mHasCreatorBit != 0 && other->mKindNumber == PROCESS_KIND_CHOROTANK) {
        if (mBehaviorState == 0) {
            BombheiFn reverseFunc = &Bombhei::AdvanceMoveAndReverseAtWalls;
            BOOL isReverse = mCurrentFunc == reverseFunc;
            if (isReverse == 0) {
                goto skip;
            }
        }
        ResetStateValueAndStartExplode();
        return;
    }
skip:
    BombheiFn moveUntilWallFunc = &Bombhei::AdvanceMoveUntilWall;
    BOOL isMoveUntilWall = mCurrentFunc == moveUntilWallFunc;
    if (isMoveUntilWall == 0) {
        return;
    }
    u8 facingBit = mFacing;
    s32 contactEntry = collider->mHalfOverlapColumns[4];
    if ((facingBit == 1 && contactEntry > 0) || (facingBit == 0 && contactEntry < 0)) {
        SetCurrentFunc(&Bombhei::AdvanceFlipFacingAndRotate, 0);
    }
}

BOOL Bombhei::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    if (IsPushedIntoSurface() != 0) {
        SetCurrentFunc(&Bombhei::AdvanceExplodeAndBreakTiles, 0);
    }
    BombheiFn carriedFunc = &Bombhei::AdvanceWhileCarried;
    BOOL isCarriedFunc = mCurrentFunc == carriedFunc;
    if (isCarriedFunc == 0) {
        RequestEndIfOutOfBounds(0);
    }
    return TRUE;
}

s32 Bombhei::DrawObject() {
    if (mIsCarried != 0) {
        Chorotank *carrier = (Chorotank *) FindObjectById(mCarrierObjectId);
        if (carrier != NULL) {
            Vector *carrierPosition = &carrier->mNodeOffsetPos;
            mPos.x = carrierPosition->x;
            mPos.y = carrierPosition->y;
            mPos.z = carrierPosition->z;
            Rotation *carrierAngles = &carrier->mChoropuRotation;
            mRotation.mAngleX = carrierAngles->mAngleX;
            mRotation.mAngleY = carrierAngles->mAngleY;
            mRotation.mAngleZ = carrierAngles->mAngleZ;
        }
    }
    Vector drawPosition = mPos;
    Rotation drawAngles = mRotation;
    if (IsCurrentFuncEqual(&mCurrentFunc, &Bombhei::AdvanceExplodeAndBreakTiles)) {
        return 1;
    }
    CallWrapPositionFunc(&drawPosition, &drawAngles, 1);
    RefreshDrawScale();
    WriteTranslationMatrix(&gScratchMatrix, drawPosition.x, drawPosition.y, drawPosition.z);
    ConcatRotationMatrixY(&gScratchMatrix, drawAngles.mAngleY);
    ConcatTranslationMatrix(&gScratchMatrix, 0, 0x6000, 0);
    ConcatRotationMatrixX(&gScratchMatrix, drawAngles.mAngleX);
    ConcatTranslationMatrix(&gScratchMatrix, 0, -0x6000, 0);
    mBombheiNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    u16 fuseRemaining = mFuseTimer;
    if (fuseRemaining != 0) {
        if (fuseRemaining < 60) {
            if ((gCourseFrames & 2) != 0) {
                NNS_G3dMdlSetMdlFogEnableFlagAll(mBombheiNsbmdAndNsbca.mModelResource, 1);
                mBombheiNsbmdAndNsbca.DrawWithScale(&mDrawScale);
                NNS_G3dMdlSetMdlFogEnableFlagAll(mBombheiNsbmdAndNsbca.mModelResource, 0);
            } else {
                mBombheiNsbmdAndNsbca.DrawWithScale(&mDrawScale);
            }
        } else {
            mBombheiNsbmdAndNsbca.DrawWithScale(&mDrawScale);
        }
    } else {
        mBombheiNsbmdAndNsbca.DrawWithScale(&mDrawScale);
    }
    return 1;
}

s32 Bombhei::ReactToHazard() {
    BombheiFn explodeFunc = &Bombhei::AdvanceExplodeAndBreakTiles;
    BOOL isExploding = mCurrentFunc == explodeFunc;
    if (isExploding) {
        return isExploding;
    }
    s32 stateValue = mBehaviorState;
    if (stateValue != 0) {
        if (stateValue == 7) {
            StopBeingThrown();
        } else if (stateValue == 5) {
            StopBeingCarried();
        }
        mBehaviorState = 0;
    }
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    mFacing = mHazardSide;
    mVelocity.x = gSideVelocityX[mFacing];
    mVelocity.y = 0x3000;
    mVelocity.z = 0;
    mCurrentFuncStep = FUNC_STEP_ENTER;
    return SetCurrentFunc(&Bombhei::AdvanceMoveAndCountFuse, 0);
}

void Bombhei::NotifyEndRequested() {}

s32 Bombhei::Release() {
    return 1;
}

void Bombhei::AdvanceVisualsAfterMove() {
    mBombheiNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
}

void Bombhei::ReactToProjectile() {
    mLastPlayerSlot = mOwnerSlot;
    mFacing = mContactSide;
    mRotation.mAngleY = gFacingAngleY[mFacing];
    mVelocity.x = gSignByDirection[mFacing] << 11;
    mVelocity.y = 0x1800;
    mTargetVelocity.x = 0;
    SetCurrentFunc(&Bombhei::AdvanceMoveAndCountFuse, 0);
}

void Bombhei::ReactToGroundPoundDive() {
    mFacing = mContactSide;
    mLastPlayerSlot = mOwnerSlot;
    mCurrentFuncStep = FUNC_STEP_ENTER;
    SetCurrentFunc(&Bombhei::AdvanceSlideAndHalveAtWalls, 0);
}

void ResolveExplosionContact(Collider *ownCollider, Collider *otherCollider) {
    Bombhei *bomb = (Bombhei *) ownCollider->mOwner;
    WorldObject *otherOwner = otherCollider->mOwner;
    u8 side = bomb->IsLeftOfOther(otherOwner);
    PlaneVector *ownPointPtr = &ownCollider->mBoxCenter;
    PlaneVector *otherPointPtr = &otherCollider->mBoxCenter;
    bomb->mOwnContactPoint.mX = ownPointPtr->mX;
    bomb->mOwnContactPoint.mY = ownPointPtr->mY;
    bomb->mOtherContactPoint.mX = otherPointPtr->mX;
    bomb->mOtherContactPoint.mY = otherPointPtr->mY;
    if (otherOwner->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        ReactiveObject *other = (ReactiveObject *) otherOwner;
        if ((otherCollider->mParams.mSecondCategoryMask & COLLIDER_SECOND_BIT_CARRIED_SLIDING) == 0) {
            return;
        }
        if (bomb->mChainCount < other->mChainCount) {
            return;
        }
        other->mContactSide = side ^ 1;
        other->SetOwnerSlot(bomb->mLastPlayerSlot);
        other->mPendingReactions = other->mPendingReactions | PENDING_REACTION_ENEMY_CONTACT;
        ownCollider->mDisabledBits = ownCollider->mDisabledBits | COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
        if (other->mScoreKind == REACTIVE_OBJECT_SCORE_KIND_NO_SCORE) {
            return;
        }
        u8 chainCount = bomb->mChainCount;
        if (chainCount < 8) {
            chainCount = chainCount + 1;
        }
        bomb->mChainCount = chainCount;
        s8 scoreSlot = bomb->mLastPlayerSlot;
        if (scoreSlot != -1) {
            if (other->mScoreKind == 0) {
                other->AddScoreAtOffsetUnlessTwoSlots(chainCount, 0, 0x18000, scoreSlot);
            } else if (other->mScoreKind == 1) {
                other->AddScoreAtOffset(chainCount, 0, 0x18000, scoreSlot);
            }
        }
        if (chainCount < 8) {
            StartSoundId(SE_EMY_KAME_KERU + chainCount, &other->mPos);
        } else {
            StartSoundId(SE_EMY_KAME_HIT_7, &other->mPos);
        }
    } else if (otherOwner->mGroup == 1) {
        SlotPlayer *player = (SlotPlayer *) otherOwner;
        if (IsColliderOffViewTop(bomb->mPos.y, ownCollider, player->mOwnerSlot) != 0) {
            return;
        }
        player->TryTakeDamage(bomb, 0, 0x4000, 0);
    }
}

void ResolveMovingContact(Collider *ownCollider, Collider *otherCollider) {
    Bombhei *bomb = (Bombhei *) ownCollider->mOwner;
    WorldObject *other = otherCollider->mOwner;
    u8 side = bomb->IsLeftOfOther(other);
    PlaneVector *ownPointPtr = &ownCollider->mBoxCenter;
    PlaneVector *otherPointPtr;
    bomb->mOwnContactPoint.mX = ownPointPtr->mX;
    bomb->mOwnContactPoint.mY = ownPointPtr->mY;
    otherPointPtr = &otherCollider->mBoxCenter;
    bomb->mOtherContactPoint.mX = otherPointPtr->mX;
    bomb->mOtherContactPoint.mY = otherPointPtr->mY;
    if (other->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        ReactiveObject *reactiveObject = (ReactiveObject *) other;
        if ((otherCollider->mParams.mSecondCategoryMask & COLLIDER_SECOND_BIT_CARRIED_SLIDING) == 0) {
            u8 colliderBit = ownCollider->mSecondMismatchBits & COLLIDER_SECOND_MISMATCH_FIRST_BIT;
            if (colliderBit == 0) {
                return;
            }
            u16 otherFlagBit = otherCollider->mParams.mFlags & COLLIDER_FLAG_IGNORED_BY_REACTIVE;
            if (otherFlagBit != 0) {
                return;
            }
            if (otherCollider->mParams.mSecondCategory != 0) {
                return;
            }
            bomb->mFacing = side;
            u32 velocitySignForKindTwo = (bomb->mVelocity.x & 0x80000000) >> 31;
            if ((side ^ velocitySignForKindTwo) == 0) {
                return;
            }
            bomb->mVelocity.x = -bomb->mVelocity.x;
            bomb->mTargetVelocity.x = -bomb->mTargetVelocity.x;
            StartSoundId(SE_OBJ_KOURA, &bomb->mPos);
            return;
        }
        if (bomb->mHasCreatorBit != 0 && reactiveObject->mKindNumber == PROCESS_KIND_CHOROTANK) {
            bomb->ResetStateValueAndStartExplode();
            return;
        }
        reactiveObject->mContactSide = side ^ 1;
        reactiveObject->SetOwnerSlot(bomb->mLastPlayerSlot);
        reactiveObject->mPendingReactions = reactiveObject->mPendingReactions | PENDING_REACTION_ENEMY_CONTACT;
        if (reactiveObject->mScoreKind != REACTIVE_OBJECT_SCORE_KIND_NO_SCORE) {
            if (reactiveObject->mScoreKind == 0) {
                reactiveObject->AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, bomb->mLastPlayerSlot);
            } else if (reactiveObject->mScoreKind == 1) {
                reactiveObject->AddScoreAtOffset(4, 0, 0x18000, bomb->mLastPlayerSlot);
            }
            StartSoundId(SE_EMY_KAME_KERU, &bomb->mPos);
        }
        ownCollider->mDisabledBits = ownCollider->mDisabledBits | COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
    } else if (other->mGroup == 1) {
        SlotPlayer *player = (SlotPlayer *) other;
        if (IsColliderOffViewTop(bomb->mPos.y, ownCollider, other->mOwnerSlot) != 0) {
            return;
        }
        if (bomb->mSlotContactBlockRemaining[other->mOwnerSlot] != 0) {
            return;
        }
        bomb->mSlotContactBlockRemaining[other->mOwnerSlot] = 5;
        if (bomb->TryClaimContactFromPlayer(ownCollider, otherCollider) != 0) {
            ownCollider->mDisabledBits = ownCollider->mDisabledBits | COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
            return;
        }
        u16 otherWordBit = otherCollider->mContactCategoryBits & COLLIDER_CONTACT_CATEGORY_PLAYER_SECOND;
        if (otherWordBit != 0) {
            return;
        }
        if (GetBlueShellSlideKind(player) == 1) {
            u32 velocitySignForKindOne = (bomb->mVelocity.x & 0x80000000) >> 31;
            if ((side ^ velocitySignForKindOne) != 0) {
                bomb->mVelocity.x = -bomb->mVelocity.x;
                bomb->mTargetVelocity.x = -bomb->mTargetVelocity.x;
                bomb->mFacing = side;
            }
        }
        bomb->ResolveContactWithPlayer(ownCollider, player);
    }
}

void ResolveSlidingContact(Collider *ownCollider, Collider *otherCollider) {
    Bombhei *bomb = (Bombhei *) ownCollider->mOwner;
    WorldObject *other = otherCollider->mOwner;
    u8 side = bomb->IsLeftOfOther(other);
    PlaneVector *ownPointPtr = &ownCollider->mBoxCenter;
    PlaneVector *otherPointPtr = &otherCollider->mBoxCenter;
    bomb->mOwnContactPoint.mX = ownPointPtr->mX;
    bomb->mOwnContactPoint.mY = ownPointPtr->mY;
    bomb->mOtherContactPoint.mX = otherPointPtr->mX;
    bomb->mOtherContactPoint.mY = otherPointPtr->mY;
    if (other->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        ReactiveObject *reactiveObject = (ReactiveObject *) other;
        if ((otherCollider->mParams.mSecondCategoryMask & COLLIDER_SECOND_BIT_CARRIED_SLIDING) == 0) {
            u8 colliderBit = ownCollider->mSecondMismatchBits & COLLIDER_SECOND_MISMATCH_FIRST_BIT;
            if (colliderBit == 0) {
                return;
            }
            u16 otherFlagBit = otherCollider->mParams.mFlags & COLLIDER_FLAG_IGNORED_BY_REACTIVE;
            if (otherFlagBit != 0) {
                return;
            }
            if (otherCollider->mParams.mSecondCategory != 0) {
                return;
            }
            bomb->mFacing = side;
            u32 velocitySignBit = (bomb->mVelocity.x & 0x80000000) >> 31;
            if ((side ^ velocitySignBit) == 0) {
                return;
            }
            bomb->mVelocity.x = -bomb->mVelocity.x;
            bomb->mTargetVelocity.x = -bomb->mTargetVelocity.x;
            StartSoundId(SE_OBJ_KOURA, &bomb->mPos);
            return;
        }
        if (bomb->mChainCount < reactiveObject->mChainCount) {
            return;
        }
        u16 colliderBits = ownCollider->mContactSecondCategoryBits & COLLIDER_NONZERO_SECOND_CATEGORY_BITS;
        if (colliderBits != 0) {
            bomb->mContactSide = side;
            bomb->mPendingReactions = bomb->mPendingReactions | PENDING_REACTION_ENEMY_CONTACT;
        }
        reactiveObject->mContactSide = side ^ 1;
        reactiveObject->SetOwnerSlot(bomb->mOwnerSlot);
        reactiveObject->mPendingReactions = reactiveObject->mPendingReactions | PENDING_REACTION_ENEMY_CONTACT;
        ownCollider->mDisabledBits = ownCollider->mDisabledBits | COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
        if (reactiveObject->mScoreKind == REACTIVE_OBJECT_SCORE_KIND_NO_SCORE) {
            return;
        }
        u8 chainCount = bomb->mChainCount;
        if (chainCount < 8) {
            chainCount = chainCount + 1;
        }
        bomb->mChainCount = chainCount;
        if (reactiveObject->mScoreKind == 0) {
            reactiveObject->AddScoreAtOffsetUnlessTwoSlots(chainCount, 0, 0x18000, bomb->mOwnerSlot);
        } else if (reactiveObject->mScoreKind == 1) {
            reactiveObject->AddScoreAtOffset(chainCount, 0, 0x18000, bomb->mOwnerSlot);
        }
        if (chainCount < 8) {
            StartSoundId(SE_EMY_KAME_KERU + chainCount, &bomb->mPos);
        } else {
            StartSoundId(SE_EMY_KAME_HIT_7, &bomb->mPos);
        }
    } else if (other->mGroup == 1) {
        SlotPlayer *player = (SlotPlayer *) other;
        if (IsColliderOffViewTop(bomb->mPos.y, ownCollider, other->mOwnerSlot) != 0) {
            return;
        }
        if (bomb->mSlotContactBlockRemaining[other->mOwnerSlot] != 0) {
            return;
        }
        bomb->mSlotContactBlockRemaining[other->mOwnerSlot] = 5;
        if (bomb->TryClaimContactFromPlayer(ownCollider, otherCollider) != 0) {
            ownCollider->mDisabledBits = ownCollider->mDisabledBits | COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
            return;
        }
        u16 otherWordBit = otherCollider->mContactCategoryBits & COLLIDER_CONTACT_CATEGORY_PLAYER_SECOND;
        if (otherWordBit != 0) {
            return;
        }
        bomb->ResolveContactWithPlayer(ownCollider, player);
    }
}

BOOL Bombhei::ResetStateValueAndStartExplode() {
    s32 stateValue = mBehaviorState;
    if (stateValue != 0) {
        if (stateValue == 7) {
            StopBeingThrown();
        } else if (stateValue == 5) {
            StopBeingCarried();
        }
        mBehaviorState = 0;
    }
    return SetCurrentFunc(&Bombhei::AdvanceExplodeAndBreakTiles, 0);
}

Bombhei *CreateBombheiByKind(Vector *position, s32 kind) {
    return CreateWithStartValuesAs<Bombhei>(PROCESS_KIND_BOMBHEI, kind == 0 ? 0x80000000 : 0x20000000, position, NULL,
                                          NULL, NULL);
}
