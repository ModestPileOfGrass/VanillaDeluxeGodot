#include "ov050/surface_jumper.h"
#include "main/sound_requests.h"
#include "ov050/common.h"
#include "ov000/reactive_object.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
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
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov018/bosspuku.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "ov000/tile_map_view_ov000.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "func_step.h"

const s32 gSurfaceJumperSpeedPerCallByLevel[3] = {0x100, 0x200, 0x400};
const u16 gSurfaceJumperJumpVelocities[4][2] = {{0x6000, 0x2000}, {0x6400, 0x1c00}, {0x6200, 0x1e00}, {0x5e00, 0x1c00}};
ProcessKindRecord gSurfaceJumperRecord = {{CreateSurfaceJumper, 0x88, 0x9a}, LoadPukupukuFiles};
const u16 gSurfaceJumperNonChildVelocities[8] = {0x7000, 0x2000, 0x5400, 0x1c00, 0x5200, 0x1e00, 0x4e00, 0x1c00};
const s32 gSurfaceJumperMoveVelocityByFacing[2] = {0x1000, -0x1000};
const ColliderParams gSurfaceJumperColliderParams = {0, 0,    0x4000, 0x4000, 4,
                                                     0, 0x93, -2,     0,      ResolveEnemyOrPlayerContact};
const s32 gSurfaceJumperAngleYStepByLevel[3] = {0x400, 0x800, 0xc00};
Process *CreateSurfaceJumper() {
    return new SurfaceJumper();
}

BOOL LoadPukupukuFiles() {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PUKUPUKU_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PUKUPUKU_NSBCA, 0);
    return TRUE;
}

BOOL SurfaceJumper::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *pukupukuNsbmd = FindSlotFileData(FILE_ENEMY_PUKUPUKU_NSBMD);
    NNSG3dResFileHeader *pukupukuNsbca = FindSlotFileData(FILE_ENEMY_PUKUPUKU_NSBCA);
    return mPukupukuNsbmdAndNsbca.TryInitModelAndAnm(pukupukuNsbmd, pukupukuNsbca, 0, 0, 0) != 0;
}

// Row picked by a random value from 0 to 3: the upward speed first, the sideways speed second.

void SurfaceJumper::ResolveContactWithPlayer(Collider *ownCollider, SlotPlayer *otherObject) {
    s32 stompResult = 0;
    if (GetBlueShellSlideKind(otherObject) == 1) {
        return;
    }
    SurfaceJumperFn jumpArcFunc = &SurfaceJumper::AdvanceJumpArc;
    BOOL isJumpArc = mCurrentFunc == jumpArcFunc;
    if (isJumpArc != 0) {
        stompResult = ResolveStompContact(ownCollider, 0x480, 1, 1);
    }
    if (stompResult == 1) {
        ReactToStomp();
        mBehaviorState = 0;
        SetCurrentFunc(&SurfaceJumper::AdvanceDefeatedFall, 0);
    } else if (stompResult == 2) {
        otherObject->TryJumpWithSpeed(0x3480, 0, 0, 1, 0);
        if (mVelocity.y > 0) {
            mVelocity.y = 0;
        }
    } else {
        otherObject->TryTakeDamage(this, 0, 0x4000, 0);
    }
}

void SurfaceJumper::ReactToStomp() {
    mFacing = mContactSide;
    mCollider.RemoveFromColliderList();
    s16 savedAngleY = mRotation.mAngleY;
    mTargetVelocity.y = -0x4000;
    AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, 0);
    StartDefeatedFlight(gSideVelocityX[mFacing], 0x3000, -0x300, 0);
    mRotation.mAngleY = savedAngleY;
}

void SurfaceJumper::ReactToProjectile() {
    ReactiveObject::ReactToProjectile();
    mBehaviorState = 0;
    SetCurrentFunc(&SurfaceJumper::AdvanceDefeatedFall, 1);
}

void SurfaceJumper::ReactToBlueShellSlide() {
    ReactiveObject::ReactToBlueShellSlide();
    mBehaviorState = 0;
    SetCurrentFunc(&SurfaceJumper::AdvanceDefeatedFall, 1);
}

void SurfaceJumper::ReactToGroundPoundDive() {
    SlotPlayer *player = GetObjectBySlot(mOwnerSlot);
    Vector centerPos = ComputeVectorSum(mPos, mCenterOffset);
    mCollider.RemoveFromColliderList();
    if (player->mStompChainCount < SLOT_PLAYER_STATE_STOMP_CHAIN_LIMIT) {
        player->mStompChainCount = player->mStompChainCount + 1;
    }
    player->mStompJumpKind = player->mStompJumpKind + 1;
    player->mStompJumpKind = player->mStompJumpKind % 4;
    if (player->mStompChainCount > SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP) {
        player->mStompChainCount = SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP;
    }
    AddScoreAtOffsetUnlessTwoSlots(player->mStompChainCount, 0, 0x18000, mOwnerSlot);
    {
        Vector emitterPos;
        s32 contactPointY = mOwnContactPoint.mY;
        s32 contactPointX = mOwnContactPoint.mX;
        emitterPos.x = contactPointX;
        emitterPos.y = contactPointY;
        emitterPos.z = 0x200000;
        CreateEmitterAt(0xba, &emitterPos);
        CreateEmitterAt(0xbb, &emitterPos);
        CreateEmitterAt(0xbc, &emitterPos);
    }
    StartSoundId(SE_EMY_KAME_KERU, &centerPos);
    mBehaviorState = 0;
    SetCurrentFunc(&SurfaceJumper::AdvanceDefeatedFall, 1);
}

const s16 gSurfaceJumperJumpAngleYByFacing[2] = {0x3000, -0x3000};
void SurfaceJumper::ReactToGiantContact() {
    SetCurrentFunc(&SurfaceJumper::AdvanceDefeatedFall, 2);
    ReactiveObject::ReactToGiantContact();
    mBehaviorState = 0;
}

BOOL SurfaceJumper::SetCurrentFunc(SurfaceJumperFn newFunc, s32 funcArg) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArg);
        }
        mCurrentFunc = newFunc;
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_ENTER;
            (this->*mCurrentFunc)(funcArg);
        }
    }
    return TRUE;
}

BOOL SurfaceJumper::AdvanceMoveBelowSurface(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mSpeedPerCall = gSurfaceJumperSpeedPerCallByLevel[mLevel];
        if (mIsBosspukuChild != 1) {
            mVelocity.x = gSurfaceJumperMoveVelocityByFacing[mFacing];
            if (mUnk_4c2 != 0) {
                mVelocity.x = mVelocity.x << 1;
            }
            mTargetVelocity.x = mVelocity.x;
        }
        mRotation.mAngleY = gFacingAngleY[mFacing];
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        ApproachTargetVelocityX();
        AdvancePositionByAngle();
        s32 surfaceHeight = gSurfaceHeights[gCurrentSlot];
        if (mPos.y + 0xc000 < surfaceHeight) {
            mVelocity.y = mVelocity.y + 0x200;
            if (mVelocity.y > 0x400) {
                mVelocity.y = 0x400;
            }
        } else {
            mPos.y = surfaceHeight - 0xc000;
            mVelocity.y = 0;
        }
        if (mIsBosspukuChild == 1) {
            s32 velocityX = mVelocity.x;
            s32 targetVelocityX = mTargetVelocity.x;
            if (targetVelocityX == velocityX) {
                if ((velocityX > 0 && gViewLeft[0] + gViewWidth[0] - 0x30000 < mPos.x) ||
                    (velocityX < 0 && gViewLeft[0] + 0x30000 > mPos.x)) {
                    mTargetVelocity.x = -targetVelocityX;
                }
            }
            mFacing = (mVelocity.x & 0x80000000) >> 31;
            s32 currentTargetVelocityX = mTargetVelocity.x;
            if (currentTargetVelocityX > 0 && mVelocity.x > -0x200) {
                mRotation.mAngleY = mRotation.mAngleY + gSurfaceJumperAngleYStepByLevel[mLevel];
                if (mRotation.mAngleY > gFacingAngleY[0]) {
                    mRotation.mAngleY = gFacingAngleY[0];
                }
            } else if (currentTargetVelocityX < 0 && mVelocity.x < 0x200) {
                mRotation.mAngleY = mRotation.mAngleY - gSurfaceJumperAngleYStepByLevel[mLevel];
                if (mRotation.mAngleY < gFacingAngleY[1]) {
                    mRotation.mAngleY = gFacingAngleY[1];
                }
            }
            s32 currentVelocityX = mVelocity.x;
            s32 absCurrentVelocityX = currentVelocityX < 0 ? -currentVelocityX : currentVelocityX;
            if (absCurrentVelocityX > 0x600) {
                s16 velocityAngle =
                    ComputeAngleFromComponents(-mVelocity.y, currentVelocityX * gSignByDirection[mFacing]);
                mRotation.mAngleX = velocityAngle;
                ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleX, velocityAngle, 0x40, 0x800);
            }
            mPukupukuNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
            if (mRotation.mAngleY == gFacingAngleY[mFacing]) {
                s32 canDive = 1;
                if (mUnk_4c2 == 0) {
                    PlaneVector nearestOffset;
                    FindNearestSlotObject(&nearestOffset.mX, &nearestOffset.mY);
                    if (mFacing == FACING_RIGHT) {
                        if (nearestOffset.mX >= 0x20 && nearestOffset.mX < 0x80) {
                            canDive = 1;
                        }
                    } else {
                        if (nearestOffset.mX <= -0x20 && nearestOffset.mX > -0x80) {
                            canDive = 1;
                        }
                    }
                } else {
                    canDive = 0;
                }
                if (canDive != 0) {
                    if (mBosspukuId != 0) {
                        Bosspuku *boss = (Bosspuku *) FindObjectById(mBosspukuId);
                        s32 actionOrderResult = canDive;
                        if (boss != NULL) {
                            actionOrderResult = boss->AdvanceActionOrder(mActorIndex);
                        }
                        if (actionOrderResult == 0) {
                            mUnk_4c2 = 1;
                            SetCurrentFunc(&SurfaceJumper::AdvanceDiveThenRise, 0);
                        }
                    } else {
                        mUnk_4c2 = 1;
                        SetCurrentFunc(&SurfaceJumper::AdvanceDiveThenRise, 0);
                    }
                }
            }
        } else {
            s32 nonChildVelocityX = mVelocity.x;
            s32 nonChildAbsVelocityX = nonChildVelocityX < 0 ? -nonChildVelocityX : nonChildVelocityX;
            if (nonChildAbsVelocityX > 0x600) {
                s16 nonChildVelocityAngle =
                    ComputeAngleFromComponents(-mVelocity.y, nonChildVelocityX * gSignByDirection[mFacing]);
                mRotation.mAngleX = nonChildVelocityAngle;
                ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleX, nonChildVelocityAngle, 0x40, 0x800);
            }
            s32 isNearViewEdge = 0;
            s32 viewEdgeDistanceLimit = 0x30000;
            if (mUnk_4c2 == 0) {
                u8 facing = mFacing;
                s32 viewVelocityXAbs = gSlotViewVelocity[0].x;
                if (viewVelocityXAbs < 0) {
                    viewVelocityXAbs = -viewVelocityXAbs;
                }
                if (viewVelocityXAbs < 0x2800) {
                    viewEdgeDistanceLimit = -0x10000;
                }
                s32 viewLeft = gViewLeft[0];
                if (facing != 0) {
                    if (mPos.x - (viewLeft + 0x100000) <= viewEdgeDistanceLimit) {
                        isNearViewEdge = 1;
                    }
                } else {
                    if (viewLeft - mPos.x <= viewEdgeDistanceLimit) {
                        isNearViewEdge = 1;
                    }
                }
                if (mUnk_4c2 == 0 && isNearViewEdge == 1) {
                    mUnk_4c2 = 1;
                    SetCurrentFunc(&SurfaceJumper::AdvanceDiveThenRise, 0);
                }
            } else {
                mUnk_4c2 = mUnk_4c2 + 1;
                if (mUnk_4c2 == 20) {
                    SetCurrentFunc(&SurfaceJumper::AdvanceDiveThenRise, 0);
                }
            }
            mPukupukuNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        }
    }
    return TRUE;
}

const s32 gSurfaceJumperMoveVelocitiesByLevel[3][2] = {{0x2000, -0x2000}, {0x3000, -0x3000}, {0x4000, -0x4000}};
BOOL SurfaceJumper::AdvanceDiveThenRise(s32 funcArgument) {
    FindNearestSlotObject(NULL, NULL);
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        if (mIsBosspukuChild == 1) {
            if (mBosspukuId != 0) {
                Bosspuku *boss = (Bosspuku *) FindObjectById(mBosspukuId);
                if (boss != NULL) {
                    mLevel = boss->mDamage / 30;
                }
            }
            mVerticalAcceleration = gSurfaceJumperDiveAccelerations[mLevel];
        } else {
            mVerticalAcceleration = -0x600;
            s32 viewVelocityXAbs = gSlotViewVelocity[0].x;
            s32 horizontalSpeed = 0x800;
            if (viewVelocityXAbs < 0) {
                viewVelocityXAbs = -viewVelocityXAbs;
            }
            if (mUnk_4c2 == 1) {
                if (viewVelocityXAbs < 0x1800) {
                    horizontalSpeed = 0x1000;
                } else if (viewVelocityXAbs < 0x2800) {
                    horizontalSpeed = 0x800;
                }
            } else {
                horizontalSpeed = 0x800;
                if (viewVelocityXAbs < 0x2800) {
                    horizontalSpeed = 0x1000;
                }
            }
            mVelocity.x = horizontalSpeed * gSignByDirection[mFacing];
            mTargetVelocity.x = mVelocity.x;
        }
        mVerticalTarget = -0x2000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        ApproachTargetVelocityY();
        AdvancePositionByAngle();
        s32 surfaceHeight = gSurfaceHeights[gCurrentSlot];
        if (mPos.y + 0xc000 > surfaceHeight) {
            Vector surfacePos(mPos.x, surfaceHeight, mPos.z);
            CreateEmitters165And166At(surfacePos);
            StartSoundId(SE_OBJ_SPRAY, &mPos);
            AddSurfaceRipple(mPos.x, 1);
            SetCurrentFunc(&SurfaceJumper::AdvanceJumpArc, 0);
            return TRUE;
        }
        if (mVelocity.y == mVerticalTarget) {
            mVerticalTarget = 0x4e00;
        }
        s16 velocityAngle = ComputeAngleFromComponents(-mVelocity.y, mVelocity.x * gSignByDirection[mFacing]);
        mRotation.mAngleX = velocityAngle;
        ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleX, velocityAngle, 0x10, 0x1000);
        mPukupukuNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL SurfaceJumper::AdvanceJumpArc(s32 funcArgument) {
    FindNearestSlotObject(NULL, NULL);
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        u8 randomIndex = AdvanceRandomAndSetCaller() & 3;
        mSavedVelocityX = mVelocity.x;
        mRotation.mAngleY = gSurfaceJumperJumpAngleYByFacing[mFacing];
        if (mIsBosspukuChild == 1) {
            s32 jumpVelocityY = gSurfaceJumperJumpVelocities[randomIndex][0];
            mVelocity.y = jumpVelocityY;
            mVerticalTarget = -jumpVelocityY;
            PlaneVector nearestOffset;
            FindNearestSlotObject(&nearestOffset.mX, &nearestOffset.mY);
            u8 isNearestInRange = 0;
            if (mFacing == FACING_RIGHT) {
                if (nearestOffset.mX >= -0x20 && nearestOffset.mX <= 0x30) {
                    isNearestInRange = 1;
                }
            } else {
                if (nearestOffset.mX <= 0x20 && nearestOffset.mX >= -0x30) {
                    isNearestInRange = 1;
                }
            }
            if (isNearestInRange != 0 && (AdvanceRandomAndSetCaller() & 1) == 1) {
                mVelocity.x = gSignByDirection[mFacing] * 0x1800;
                mVelocity.y = mVelocity.y + 0x1000;
                mVerticalTarget = -mVelocity.y;
            } else {
                mVelocity.x = gSignByDirection[mFacing] * gSurfaceJumperJumpVelocities[randomIndex][1];
            }
        } else {
            s32 nonChildJumpVelocityY = gSurfaceJumperNonChildVelocities[0];
            mVelocity.y = nonChildJumpVelocityY;
            mVerticalTarget = -nonChildJumpVelocityY;
        }
        mVerticalAcceleration = -0x300;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep == FUNC_STEP_EXIT) {
        if (mIsBosspukuChild == 0) {
            mVelocity.x = mSavedVelocityX;
        }
        mVerticalTarget = 0;
        mVerticalAcceleration = 0;
    } else {
        AdvancePosByVelocity();
        ApproachTargetVelocityY();
        s16 velocityAngle = ComputeAngleFromComponents(-mVelocity.y, mVelocity.x * gSignByDirection[mFacing]);
        if (mIsBosspukuChild == 1) {
            mRotation.mAngleX = velocityAngle;
            ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleX, velocityAngle, 0x40, 0x1000);
        } else {
            ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleX, velocityAngle, 12, 0x5000);
        }
        if (mVelocity.y < 0) {
            if (mUnk_4c2 != 0) {
                if (mPos.y - 0x20000 < gSurfaceHeights[gCurrentSlot] && mIsBosspukuChild == 1) {
                    if (mBosspukuId != 0) {
                        Bosspuku *boss = (Bosspuku *) FindObjectById(mBosspukuId);
                        if (boss != NULL) {
                            boss->FinishActorAction(mActorIndex);
                            mUnk_4c2 = 0;
                        }
                    }
                }
            }
            s32 surfaceHeight = gSurfaceHeights[gCurrentSlot];
            if (mPos.y + 0xc000 < surfaceHeight) {
                Vector surfacePos(mPos.x, surfaceHeight, mPos.z);
                CreateEmitters165And166At(surfacePos);
                StartSoundId(SE_OBJ_SPRAY, &mPos);
                AddSurfaceRipple(mPos.x, 1);
                mVelocity.x = gSurfaceJumperMoveVelocitiesByLevel[mLevel][mFacing];
                mVelocity.y = -0x1800;
                SetCurrentFunc(&SurfaceJumper::AdvanceMoveBelowSurface, 0);
                return TRUE;
            }
        }
        mPukupukuNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

const TileBoundsRecord gSurfaceJumperTileBounds = {0, 0, -0x10000};
const s32 gSurfaceJumperDiveAccelerations[3] = {-0x400, -0x600, -0x800};
BOOL SurfaceJumper::AdvanceDefeatedFall(s32 defeatKind) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mDefeatKind = defeatKind;
        if (defeatKind != 2) {
            s16 savedAngleY = mRotation.mAngleY;
            ReactiveObject::ReactToEnemyContact();
            mRotation.mAngleY = savedAngleY;
            mBehaviorState = 0;
            mVelocity.y = mVelocity.y >> 1;
            if (mRotation.mAngleY >= 0) {
                mRotation.mAngleY = ANGLE_QUARTER_TURN;
            } else {
                mRotation.mAngleY = -ANGLE_QUARTER_TURN;
            }
            mVelocity.x = 0;
            mCollider.RemoveFromColliderList();
        }
        if (mBosspukuId != 0) {
            Bosspuku *boss = (Bosspuku *) FindObjectById(mBosspukuId);
            if (boss != NULL) {
                boss->FinishActorAction(mActorIndex);
            }
        }
        mUnk_4c2 = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mDefeatKind == 2) {
            ApproachTargetVelocityX();
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mDefeatKind != 0) {
            mRotation.mAngleX = mRotation.mAngleX + 0x1000;
        } else {
            if (*(u16 *) &mRotation.mAngleZ != ANGLE_HALF_TURN) {
                mRotation.mAngleZ = mRotation.mAngleZ + 0x1000;
            }
            if (mRotation.mAngleX != 0) {
                if (mRotation.mAngleX < 0) {
                    mRotation.mAngleX = mRotation.mAngleX + 0x1000;
                    if (mRotation.mAngleX >= 0) {
                        mRotation.mAngleX = 0;
                    }
                } else {
                    mRotation.mAngleX = mRotation.mAngleX - 0x1000;
                    if (mRotation.mAngleX <= 0) {
                        mRotation.mAngleX = 0;
                    }
                }
            }
        }
        s32 surfaceHeight = gSurfaceHeights[gCurrentSlot];
        if (mPos.y + 0x8000 < surfaceHeight && mUnk_4c2 == 0) {
            Vector surfacePos(mPos.x, surfaceHeight, mPos.z);
            CreateEmitters165And166At(surfacePos);
            StartSoundId(SE_OBJ_SPRAY, &mPos);
            AddSurfaceRipple(mPos.x, 1);
            mUnk_4c2 = 1;
        }
        if (mPos.y < gSurfaceHeights[gCurrentSlot] - 0x60000) {
            SetCurrentFunc(&SurfaceJumper::AdvanceClearChildAndEnd, 0);
        }
    }
    return TRUE;
}

BOOL SurfaceJumper::AdvanceClearChildAndEnd(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        if (mBosspukuId != 0) {
            Bosspuku *boss = (Bosspuku *) FindObjectById(mBosspukuId);
            if (boss != NULL) {
                boss->ClearChild(mActorIndex);
            }
        }
        RequestEndAndAdjustEntry(mDefeated);
    }
    return TRUE;
}

void SurfaceJumper::AdvanceCurrentFunc(s32 funcArg) {
    (this->*mCurrentFunc)(funcArg);
}

BOOL SurfaceJumper::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    if (mIsBosspukuChild == 0) {
        RequestEndIfOutOfBounds(0);
    }
    return TRUE;
}

s32 SurfaceJumper::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mActorIndex = mCreationParam & 3;
    mIsBosspukuChild = (mCreationParam >> 4) & 1;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = gFacingAngleY[mFacing];
    mCenterOffset.x = 0;
    mCenterOffset.y = 0;
    mCenterOffset.z = 0;
    mCollider.SetupCollider(this, &gSurfaceJumperColliderParams, 0);
    mCollider.AddToColliderList();
    mMainTileContact.SetBoundsFromObject(this, &gSurfaceJumperTileBounds, NULL, NULL, NULL);
    mUnk_4c5 = 0;
    mUnk_4c2 = 0;
    mLevel = 0;
    if (mIsBosspukuChild == 1) {
        mVelocity.x = gSurfaceJumperMoveVelocitiesByLevel[mLevel][mFacing];
        mTargetVelocity.x = mVelocity.x;
    } else {
        mVelocity.x = gSurfaceJumperMoveVelocityByFacing[mFacing];
        mTargetVelocity.x = mVelocity.x;
    }
    mBosspukuId = 0;
    mViewLeftX = gViewLeft[0];
    mViewRightX = mViewLeftX + 0x100000;
    mPukupukuNsbmdAndNsbca.StartAnimation(0, 0, 0x800, 0);
    SetCurrentFunc(&SurfaceJumper::AdvanceMoveBelowSurface, 0);
    return TRUE;
}

s32 SurfaceJumper::DrawObject() {
    Vector drawPos = mPos;
    Rotation rotation = mRotation;
    CallWrapPositionFunc(&drawPos, &rotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, rotation.mAngleX, rotation.mAngleY, rotation.mAngleZ);
    RefreshDrawScale();
    mPukupukuNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mPukupukuNsbmdAndNsbca.DrawWithScale(&mDrawScale);
    return TRUE;
}
