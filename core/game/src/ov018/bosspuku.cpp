#include "coop.h"  // PORT: coop
#include "ov018/bosspuku.h"
#include "fixed12.h"
#include "ov050/common.h"
#include "ov050/surface_jumper.h"
#include "ov000/reactive_object.h"
#include "main/sound_requests.h"
#include "ov011/slot_player_state.h"
#include "main/smoothed_value.h"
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
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/course_scene.h"
#include "ov000/tile_map_view_ov000.h"
#include "registers.h"
#include "matrix_4x3_basic_2.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "timing.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "func_step.h"

#define BOSSPUKU_FOG_PULSE_RAISE_FRAMES 6
#define BOSSPUKU_FOG_PULSE_LOWER_FRAMES 4

static inline BOOL AreValuesEqual(s32 firstValue, s32 secondValue) {
    return firstValue == secondValue;
}

static inline BOOL IsCurrentFuncEqualForPlayerContact(BosspukuFn *leftFunc, BosspukuFn *rightFunc) {
    return *leftFunc == *rightFunc;
}

static inline BOOL IsCurrentFuncEqualForFlash(BosspukuFn *leftFunc, BosspukuFn *rightFunc) {
    return *leftFunc == *rightFunc;
}

const s32 gBosspukuKnockBackSpeed[2] = {0x2000, -0x2000};
const s32 gBosspukuMoveVelocityByLevel[3][2] = {{0x2800, -0x2800}, {0x3800, -0x3800}, {0x4800, -0x4800}};
const ColliderParams gBosspukuColliderParams = {-0x4000, 0,    0x10000, 0xa000, 5,
                                                0,       0x93, -2,      0,      ResolveEnemyOrPlayerContact};
const s32 gBosspukuActionTimerMinimums[3] = {0x78, 0x3c, 0x1e};
const u16 gBosspukuJumpVelocities[4] = {0x6000, 0x6200, 0x6400, 0x6800};
ProcessKindRecord gBosspukuRecord = {{CreateBosspuku, 0x87, 0x99}, Bosspuku::LoadBosspukuFiles};
const TileBoundsRecord gBosspukuBoundsRecord = {0, 0, -0x10000};
const Vec3 gNodeOffset = {0, -0x4000, 0};

Process *CreateBosspuku(void) {
    return new Bosspuku();
}

BOOL Bosspuku::LoadBosspukuFiles() {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BOSSPUKU_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BOSSPUKU_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BOSSPUKU_NSBTP, 0);
    LoadPukupukuFiles();
    LoadKoopaKeyNsbmd();
    return TRUE;
}

BOOL Bosspuku::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_BOSSPUKU_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_BOSSPUKU_NSBCA);
    if (mBosspukuNsbmdAndNsbca.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *patternFileData = FindSlotFileData(FILE_ENEMY_BOSSPUKU_NSBTP);
    return mBosspukuNsbtp.InitAnimationObjectAndCounter(&mBosspukuNsbmdAndNsbca.mRenderObject, patternFileData, 0,
                                                        mBosspukuNsbmdAndNsbca.mTextureResource) != 0;
}

void Bosspuku::AddDamageAndStartHurt(s32 amount) {
    mDamage += amount;
    if (amount > 10 || mDamage >= 90) {
        s32 clampedDamage = mDamage;
        if (clampedDamage > 90) {
            clampedDamage = 90;
        }
        AddScoreAtOffsetUnlessTwoSlots(gBosspukuScoreKindByDamageLevel[clampedDamage / 30 - 1], 0, 0x18000, 0);
    }
    mFlashToggle = 1;
    if (amount == 10) {
        mFlashRemaining = 4;
    } else {
        mFlashRemaining = 80;
    }
    if (amount < 30) {
        return;
    }
    mBosspukuNsbmdAndNsbca.StartAnimation(0, 0x40000000, 0x800, 0);
    mBosspukuNsbtp.StartAnimation(0, 0x40000000, 0x800, 0);
    mPreviousAnimationKind = mAnimationKind;
    mAnimationKind = 2;
}

void Bosspuku::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    SlotPlayer *slotPlayer = reactiveObject;
    Vector *slotPlayerPosPtr = &slotPlayer->mPos;
    Vector slotPlayerPos;
    slotPlayerPos.x = slotPlayerPosPtr->x;
    slotPlayerPos.y = slotPlayerPosPtr->y;
    slotPlayerPos.z = slotPlayerPosPtr->z;
    if (mFlashRemaining != 0) {
        return;
    }
    if (mKnockBackTimer != 0) {
        return;
    }
    s32 stompResult = 0;
    if (GetBlueShellSlideKind(reactiveObject) == 1) {
        s32 nearestHorizontalSignBit = GetNearestHorizontalSignBit(this, &mPos);
        PlaneVector knockBack;
        knockBack.mX = gBosspukuKnockBackSpeed[nearestHorizontalSignBit];
        knockBack.mY = 0x2000;
        slotPlayer->KnockBackOrNudgeLight(&knockBack);
        mKnockBackTimer = 8;
        StartSoundId(SE_PLY_CLASH_2, &mPos);
        CreateEmitterAt(0x56, &slotPlayerPos);
        CreateEmitterAt(0x57, &slotPlayerPos);
    } else {
        BosspukuFn jumpArcFunc = &Bosspuku::AdvanceJumpArc;
        if (IsCurrentFuncEqualForPlayerContact(&mCurrentFunc, &jumpArcFunc)) {
            s32 savedStompSoundId = mStompSoundId;
            if (slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_TINY) {
                mStompSoundId = -1;
            }
            stompResult = ResolveStompContact(collider, 0x480, 1, 1);
            mStompSoundId = savedStompSoundId;
        }
        if (stompResult == 1) {
            if (AreValuesEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
                StartSoundId(SE_EMY_BOSS_FUMARE, &mPos);
                AddDamageAndStartHurt(90);
                AddGaugeValueClamped(0, 10);
            } else {
                if (AreValuesEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_TINY)) {
                    StartSoundId(SE_EMY_KURIBO_FUMU, &mPos);
                    CreateEmitterAt(0xe2, &slotPlayerPos);
                }
                AddDamageAndStartHurt(30);
            }
            if (mDamage < 90) {
                if (slotPlayerPos.x < mPos.x) {
                    stompResult = 0;
                } else if (stompResult == 1) {
                    stompResult = 1;
                }
            } else {
                if (AreValuesEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
                    SetCurrentFunc(&Bosspuku::AdvanceDefeatSquash, 0);
                } else {
                    SetCurrentFunc(&Bosspuku::AdvanceDefeatFog, 0);
                }
            }
        } else if (stompResult == 2) {
            StartSoundId(SE_PLY_JUMP_3, &mPos);
        } else if (AreValuesEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            if (mGiantContactHandled == 0) {
                stompResult = 1;
                if (mFacing == FACING_RIGHT) {
                    if (mPos.x > slotPlayerPos.x) {
                        stompResult = 0;
                    }
                } else {
                    if (mPos.x < slotPlayerPos.x) {
                        stompResult = 0;
                    }
                }
                slotPlayer->mMoveSpeed = GetNearestHorizontalSignBit(this, &mPos) != 0 ? -0x3000 : 0x3000;
                if (stompResult != 0) {
                    mVelocity.x = -mVelocity.x;
                }
                mGiantContactHandled = 1;
                mMainTileContact.mContactFlags = 0;
                Vector emitterPos(mPos);
                if (mFacing == FACING_RIGHT) {
                    if (mPos.x > slotPlayerPos.x) {
                        emitterPos.x = emitterPos.x - 0x10000;
                    } else {
                        emitterPos.x = emitterPos.x + 0x10000;
                    }
                } else {
                    if (mPos.x < slotPlayerPos.x) {
                        emitterPos.x = emitterPos.x + 0x10000;
                    } else {
                        emitterPos.x = emitterPos.x - 0x10000;
                    }
                }
                CreateSecondEmitterAt(8, emitterPos);
                CreateSecondEmitterAt(9, emitterPos);
                CreateSecondEmitterAt(10, emitterPos);
                StartSoundId(SE_PLY_CLASH_2, &mPos);
            }
        } else {
            slotPlayer->TryTakeDamage(this, 0, 0x4000, 0);
        }
    }
}

void Bosspuku::ReactToProjectile() {
    if (mFlashRemaining != 0) {
        return;
    }
    AddDamageAndStartHurt(10);
    StartSoundId(SE_EMY_BOSS_DAMAGE, &mPos);
    if (mDamage < 90) {
        return;
    }
    mBosspukuNsbmdAndNsbca.StartAnimation(0, 0x40000000, 0x800, 0);
    mBosspukuNsbtp.StartAnimation(0, 0x40000000, 0x800, 0);
    mPreviousAnimationKind = mAnimationKind;
    mAnimationKind = 2;
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    SetCurrentFunc(&Bosspuku::AdvanceDefeatFog, 0);
}

void Bosspuku::ReactToBlueShellSlide() {
    if (mFlashRemaining != 0) {
        return;
    }
    if (mKnockBackTimer != 0) {
        return;
    }
    SlotPlayer *slotPlayer = GetObjectBySlot(mOwnerSlot);
    Vector *slotPlayerPosPtr = &slotPlayer->mPos;
    Vector slotPlayerPos;
    slotPlayerPos.x = slotPlayerPosPtr->x;
    slotPlayerPos.y = slotPlayerPosPtr->y;
    slotPlayerPos.z = slotPlayerPosPtr->z;
    StartSoundId(SE_EMY_BOSS_DAMAGE, &mPos);
    AddDamageAndStartHurt(30);
    slotPlayer->mMoveSpeed = -slotPlayer->mMoveSpeed;
    slotPlayer->TryJumpWithSpeed(0x4480, 0, 1, 1, 0);
    if (mDamage >= 90) {
        mBosspukuNsbmdAndNsbca.StartAnimation(0, 0x40000000, 0x800, 0);
        mBosspukuNsbtp.StartAnimation(0, 0x40000000, 0x800, 0);
        mPreviousAnimationKind = mAnimationKind;
        mAnimationKind = 2;
        StartSoundId(SE_EMY_KAME_KERU, &mPos);
        SetCurrentFunc(&Bosspuku::AdvanceDefeatFog, 0);
    }
}

void Bosspuku::ReactToGroundPoundDive() {
    if (mFlashRemaining != 0) {
        return;
    }
    SlotPlayer *slotPlayer = GetObjectBySlot(mOwnerSlot);
    Vector *slotPlayerPosPtr = &slotPlayer->mPos;
    Vector emitterPos;
    emitterPos.x = slotPlayerPosPtr->x;
    emitterPos.y = slotPlayerPosPtr->y;
    emitterPos.z = slotPlayerPosPtr->z;
    if (AreValuesEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
        StartSoundId(SE_EMY_BOSS_FUMARE, &mPos);
        StartSoundId(SE_PLY_HIP_ATTACK_H, &mPos);
        AddDamageAndStartHurt(90);
        AddGaugeValueClamped(0, 10);
    } else {
        StartSoundId(SE_EMY_BOSS_HIP, &mPos);
        AddDamageAndStartHurt(60);
    }
    if (mDamage < 90) {
        slotPlayer->TryJumpWithSpeed(0x4480, 0, 1, 1, 0);
        slotPlayer->mMoveSpeed = mFacing != FACING_RIGHT ? -0x3000 : 0x3000;
    } else {
        slotPlayer->TryJumpWithSpeed(0x4480, 0, 1, 1, 0);
        slotPlayer->mMoveSpeed = mFacing != FACING_RIGHT ? 0x1800 : -0x1800;
    }
    emitterPos.z += 0x40000;
    if (AreValuesEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_TINY) ||
        AreValuesEqual(slotPlayer->mPower, 0)) {
        CreateEmitterAt(0xe2, &emitterPos);
    } else {
        CreateEmitterAt(0xe1, &emitterPos);
    }
    if (mDamage >= 90) {
        mBosspukuNsbmdAndNsbca.StartAnimation(0, 0x40000000, 0x800, 0);
        mBosspukuNsbtp.StartAnimation(0, 0x40000000, 0x800, 0);
        mPreviousAnimationKind = mAnimationKind;
        mAnimationKind = 2;
        if (AreValuesEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            SetCurrentFunc(&Bosspuku::AdvanceDefeatSquash, 0);
        } else {
            SetCurrentFunc(&Bosspuku::AdvanceDefeatFog, 0);
        }
    }
}

BOOL Bosspuku::SetCurrentFunc(BosspukuFn newFunc, s32 funcArgument) {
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

BOOL Bosspuku::AdvanceUntilBitSet(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mSpeedPerCall = 0x100;
        mBosspukuNsbmdAndNsbca.StartAnimation(3, 0, 0x800, 0);
        mAnimationKind = 0;
        mPos.x += 0x30000;
        mChildCreatePos.x = mPos.x;
        mChildCreatePos.y = mPos.y;
        mChildCreatePos.z = mPos.z;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if ((mFlagMask & gFlags) != 0) {
            StartDefaultActionWithGroundMove((SlotPlayer *) coop_near_player());  // PORT: coop, was GetObjectBySlot(0)
            mViewLeftX = gViewLeft[0];
            mViewRightX = mViewLeftX + 0x100000;
            gCourseGateFlags &= ~1;
            gTimeRemainingGateFlags &= ~0x10;
            SetCurrentFunc(&Bosspuku::AdvanceMoveBetweenLimits, 0);
            for (s32 i = 0; i < 4; i++) {
                mActorActive[i] = 0;
            }
            mActionOrderIndex = 4;
            FinishActorAction(3);
            mChildCreateStage = 1;
        }
    }
    return TRUE;
}

BOOL Bosspuku::AdvanceMoveBetweenLimits(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mBosspukuNsbmdAndNsbca.StartAnimation(3, 0, 0x800, 0);
        mAnimationKind = 0;
        mUnk_579 = 0;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        SlotPlayer *nearestSlotPlayer = FindNearestSlotObject(NULL, NULL);
        s8 ownerSlot = nearestSlotPlayer->mOwnerSlot;
        AdvancePosByVelocity();
        ApproachTargetVelocityX();
        s32 surfaceHeight = gSurfaceHeights[gCurrentSlot];
        if (mPos.y + 0xc000 < surfaceHeight) {
            mVelocity.y += 0x200;
            if (mVelocity.y > 0x400) {
                mVelocity.y = 0x400;
            }
        } else {
            mPos.y = surfaceHeight - 0xc000;
            mVelocity.y = 0;
            mSpeedPerCall = 0x200;
        }
        s32 velocityX = mVelocity.x;
        if (mTargetVelocity.x == velocityX) {
            if ((velocityX > 0 && gViewLeft[ownerSlot] + gViewWidth[ownerSlot] - 0x30000 < mPos.x) ||
                (velocityX < 0 && gViewLeft[ownerSlot] + 0x30000 > mPos.x)) {
                mTargetVelocity.x = -mTargetVelocity.x;
            }
        }
        mFacing = (mVelocity.x & 0x80000000) >> 31;
        if (mTargetVelocity.x > 0 && mVelocity.x > -0x200) {
            mRotation.mAngleY += 0x800;
            s16 facingAngleLimit = gFacingAngleY[0];
            if (mRotation.mAngleY > facingAngleLimit) {
                mRotation.mAngleY = facingAngleLimit;
            }
        } else if (mTargetVelocity.x < 0 && mVelocity.x < 0x200) {
            mRotation.mAngleY -= 0x800;
            s16 facingAngleLimit = gFacingAngleY[1];
            if (mRotation.mAngleY < facingAngleLimit) {
                mRotation.mAngleY = facingAngleLimit;
            }
        }
        s32 horizontalVelocity = mVelocity.x;
        if ((horizontalVelocity < 0 ? -horizontalVelocity : horizontalVelocity) > 0x1000) {
            s16 angleX = ComputeAngleFromComponents(-mVelocity.y, horizontalVelocity * gSignByDirection[mFacing]);
            mRotation.mAngleX = angleX;
            ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleX, angleX, 0x40, 0x800);
        }
        mBosspukuNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        if (mRotation.mAngleY == gFacingAngleY[mFacing]) {
            BOOL isWithinViewLimits = TRUE;
            if (mFacing == FACING_RIGHT) {
                if (mPos.x > mViewRightX - 0x70000) {
                    isWithinViewLimits = FALSE;
                }
            } else {
                if (mPos.x < mViewLeftX + 0x70000) {
                    isWithinViewLimits = FALSE;
                }
            }
            if (isWithinViewLimits != 0 && AdvanceActionOrder(3) == 0) {
                mUnk_579 = 1;
                SetCurrentFunc(&Bosspuku::AdvanceDiveThenRise, 0);
            }
        }
    }
    return TRUE;
}

BOOL Bosspuku::AdvanceDiveThenRise(s32 funcArgument) {
    SlotPlayer *nearestSlotPlayer = FindNearestSlotObject(NULL, NULL);
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mBosspukuNsbmdAndNsbca.StartAnimation(4, 0, 0x800, 0);
        mAnimationKind = 1;
        mVerticalAcceleration = -0x600;
        mVerticalTarget = -0x3000;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        s8 ownerSlot = nearestSlotPlayer->mOwnerSlot;
        AdvancePosByVelocity();
        ApproachTargetVelocityY();
        Vector *viewVelocity = &gSlotViewVelocity[ownerSlot];
        mPos.x += viewVelocity->x;
        s32 surfaceHeight = gSurfaceHeights[gCurrentSlot];
        if (mPos.y + 0xc000 > surfaceHeight) {
            Vector splashPosition(mPos.x, surfaceHeight, mPos.z);
            s32 startScale = 0x1800;
            CreateEmitterAt(0x10e, &splashPosition);
            CreateEmitterAt(0x10f, &splashPosition);
            CreateEmitterAt(0x113, &splashPosition);
            splashPosition.y = splashPosition.y - 0x8000;
            CreateWithStartValues(PROCESS_KIND_EF_WATER, 0, &splashPosition, NULL, &startScale, NULL);
            StartSoundId(SE_OBJ_SPRAY, &mPos);
            AddSurfaceRipple(mPos.x, 3);
            SetCurrentFunc(&Bosspuku::AdvanceJumpArc, 0);
            return TRUE;
        }
        if (mVelocity.y == mVerticalTarget) {
            mVerticalTarget = 0x4e00;
        }
        s16 angleX = ComputeAngleFromComponents(-mVelocity.y, mVelocity.x * gSignByDirection[mFacing]);
        mRotation.mAngleX = angleX;
        ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleX, angleX, 8, 0x1000);
        mBosspukuNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

const s32 gBosspukuScoreKindByDamageLevel[4] = {4, 5, 6, 6};

BOOL Bosspuku::AdvanceJumpArc(s32 funcArgument) {
    FindNearestSlotObject(NULL, NULL);
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        u8 jumpIndex = AdvanceRandomAndSetCaller() & 3;
        s32 jumpVelocity = gBosspukuJumpVelocities[jumpIndex];
        mVelocity.y = jumpVelocity;
        mVerticalTarget = -jumpVelocity;
        mUnk_510 = mVelocity.x;
        s32 absVelocityX = mVelocity.x;
        if (absVelocityX < 0) {
            absVelocityX = -absVelocityX;
        }
        if (absVelocityX < 0x1c00) {
            mVelocity.x = gSignByDirection[mFacing] * 0x1c00;
        }
        mVerticalAcceleration = -0x300;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep == FUNC_STEP_EXIT) {
        mVerticalTarget = 0;
        mVerticalAcceleration = 0;
    } else {
        AdvancePosByVelocity();
        ApproachTargetVelocityY();
        if (mRotation.mAngleX != 0) {
            ComputeAngleFromComponents(-mVelocity.y, mVelocity.x * gSignByDirection[mFacing]);
            ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleX, 0, 8, 0x2000);
        }
        u32 topContact = 0;
        if (mGiantContactHandled == 0 && mPos.x > mViewLeftX + 0x20000 && mPos.x < mViewRightX - 0x20000 &&
            mPos.y + 0x5000 >= gSurfaceHeights[gCurrentSlot]) {
            topContact = mMainTileContact.RefreshTopContactWithLine();
        } else {
            mMainTileContact.mContactFlags = 0;
        }
        if (topContact != 0) {
            StartSoundId(SE_EMY_PUKU_HANE, &mPos);
            StartShakeOnMatchingSlots(4, mContainingRectId);
            Vector emitterPos(mNodeOffsetPosition);
            emitterPos.y = emitterPos.y - 0x18000;
            CreateSecondEmitterAt(11, emitterPos);
            CreateSecondEmitterAt(12, emitterPos);
            CreateSecondEmitterAt(13, emitterPos);
            mVelocity.y = 0x3000;
        }
        if (mVelocity.y < 0) {
            if (mUnk_579 != 0 && mPos.y - 0x20000 < gSurfaceHeights[gCurrentSlot]) {
                FinishActorAction(3);
                mUnk_579 = 0;
            }
            s32 surfaceHeight = gSurfaceHeights[gCurrentSlot];
            if (mPos.y + 0xc000 < surfaceHeight) {
                Vector splashPosition(mPos.x, surfaceHeight, mPos.z);
                s32 startScale = 0x1800;
                CreateEmitterAt(0x10e, &splashPosition);
                CreateEmitterAt(0x10f, &splashPosition);
                CreateEmitterAt(0x113, &splashPosition);
                splashPosition.y = splashPosition.y - 0x8000;
                CreateWithStartValues(PROCESS_KIND_EF_WATER, 0, &splashPosition, NULL, &startScale, NULL);
                StartSoundId(SE_OBJ_SPRAY, &mPos);
                AddSurfaceRipple(mPos.x, 3);
                mVelocity.x = gBosspukuMoveVelocityByLevel[mDamage / 30][mFacing];
                mVelocity.y = -0x1800;
                mGiantContactHandled = 0;
                SetCurrentFunc(&Bosspuku::AdvanceMoveBetweenLimits, 0);
                return TRUE;
            }
        }
        mBosspukuNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        if (mAnimationKind == 2) {
            mBosspukuNsbtp.AdvanceAnimationFrame();
            if (mBosspukuNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0 && mPreviousAnimationKind == 1) {
                mBosspukuNsbmdAndNsbca.StartAnimation(4, 0, 0x800, 0);
                mPreviousAnimationKind = mAnimationKind;
                mAnimationKind = 1;
            }
        }
    }
    return TRUE;
}

BOOL Bosspuku::AdvanceDefeatSquash(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        ((SlotPlayer *) coop_near_player())->mStompChainCount = 0;  // PORT: coop, was GetObjectBySlot(0)
        gSharedSlotIndex = 0;
        gCourseEndFlags |= COURSE_END_SLOT0_BIT;
        StopSeqAndClearRequest(FRAMES_PER_SECOND);
        mIsExecuteHoldSkipped = 1;
        CreateSecondEmitterAt(14, mPos);
        CreateSecondEmitterAt(15, mPos);
        CreateSecondEmitterAt(16, mPos);
        CreateSecondEmitterAt(17, mPos);
        CreateSecondEmitterAt(18, mPos);
        mDrawScaleOverride = 1;
        mSquashFrames = 0;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mSquashFrames < 8) {
            mSquashScale.x += 0x400;
            mSquashScale.y -= 0x200;
        } else {
            mSquashScale.x -= 0x400;
            mSquashScale.y += 0x200;
        }
        Vector clampedSquashScale(mSquashScale);
        if (clampedSquashScale.y <= 0) {
            clampedSquashScale.y = 0x200;
        }
        mDrawScale.x = MUL_FIXED12_ROUNDED(clampedSquashScale.x, mScale.x);
        mDrawScale.y = MUL_FIXED12_ROUNDED(clampedSquashScale.y, mScale.y);
        mDrawScale.z = MUL_FIXED12_ROUNDED(clampedSquashScale.z, mScale.z);
        mSquashFrames++;
        if (mSquashFrames == 7) {
            ((SlotPlayer *) coop_near_player())->TryJumpWithSpeed(0x6480, 0, 1, 1, 0);  // PORT: coop, was GetObjectBySlot(0)
        }
        if (mSquashFrames >= 16) {
            mDrawScale.x = mScale.x;
            mDrawScale.y = mScale.y;
            mDrawScale.z = mScale.z;
            mDrawScaleOverride = 0;
            SetCurrentFunc(&Bosspuku::AdvanceDefeatFog, 0);
        }
    }
    return TRUE;
}

const u8 gBosspukuActionOrders[8][4] = {{0, 2, 1, 3}, {1, 3, 2, 0}, {3, 2, 1, 0}, {2, 0, 3, 1},
                                        {1, 3, 0, 2}, {2, 1, 0, 3}, {0, 2, 3, 1}, {3, 0, 1, 2}};
const s32 gBosspukuFogStartAdjustments[11] = {-0x14, -0x14, -0x14, -0x14, -0xa, 0, 5, 0xa, 0xf, 0x14, 0x32};

inline void Bosspuku::StartDefeatFog() {
    ((SlotPlayer *) coop_near_player())->mStompChainCount = 0;  // PORT: coop, was GetObjectBySlot(0)
    gSharedSlotIndex = 0;
    gCourseEndFlags |= COURSE_END_SLOT0_BIT;
    StopSeqAndClearRequest(FRAMES_PER_SECOND);
    mIsExecuteHoldSkipped = 1;
    mCollider.RemoveFromColliderList();
    mUnk_579 = 0;
    mDefeatStep = BOSSPUKU_DEFEAT_FIRST_ANIMATION_END;
    mFirstDefeatEmitterEntry = 0;
    mSecondDefeatEmitterEntry = 0;
    mDefeatTimerRunning = 1;
    mDefeatFrames = 0;
    mFogStartAdjustment = gBosspukuFogStartAdjustments[(((mPos.y + 0x8000) & 0xf0000) >> 16) - 4];
    if (mFogStartAdjustment < -20) {
        mFogStartAdjustment = -20;
    }
    if (mFogStartAdjustment > 20) {
        mFogStartAdjustment = 20;
    }
    if ((u32) mPos.y < (u32) -0x1b0000) {
        mFogStartAdjustment = -30;
    }
}

inline void Bosspuku::StartFogPulseOnAnimationEnd() {
    if (mBosspukuNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0 && mFlashToggle == 0) {
        mBosspukuNsbmdAndNsbca.StartAnimation(1, 0x40000000, 0x800, 0);
        mBosspukuNsbtp.StartAnimation(1, 0x40000000, 0x800, 0);
        mFogState = BOSSPUKU_FOG_STATE_PULSE_RAISE;
        mFogPulseTimer = BOSSPUKU_FOG_PULSE_RAISE_FRAMES;
        mUnk_543 = 0;
        mFogPulseCount = 0;
        G3X_SetFog(1, 0, 2, 0x1800);
        mFogTableByte = 0x80;
        u32 fogByte = mFogTableByte;
        for (s32 i = 0; i < 8; i++) {
            mFogTable[i] = fogByte << 24 | fogByte << 16 | fogByte << 8 | fogByte;
        }
        G3X_SetFogTable(mFogTable);
        reg_G3X_FOG_COLOR = 0x1f7fff;
        mFlashToggle = 1;
        SetSecondManagerPolygonAttrBits(0x8000);
        mDefeatStep = BOSSPUKU_DEFEAT_SECOND_ANIMATION_END;
    }
}

inline void Bosspuku::StartFallOnAnimationEnd() {
    if (mBosspukuNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0) {
        mBosspukuNsbmdAndNsbca.StartAnimation(2, 0, 0x800, 0);
        mBosspukuNsbtp.StartAnimation(2, 0, 0x800, 0);
        mSpeedPerCall = 0;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVerticalAcceleration = -0x300;
        mTargetVelocity.y = -0x4000;
        mDefeatStep = BOSSPUKU_DEFEAT_FALL;
    }
}

inline void Bosspuku::AdvanceFogTableAndDefeatEmitters() {
    if (mDefeatTimerRunning != 0) {
        mDefeatFrames++;
        if (mDefeatFrames >= mFogStartAdjustment + 0x4e) {
            if (mFogState == BOSSPUKU_FOG_STATE_PULSE_RAISE) {
                mFogTableByte += 12;
                mFogPulseTimer--;
                if (mFogPulseTimer == 0) {
                    mFogPulseTimer = BOSSPUKU_FOG_PULSE_LOWER_FRAMES;
                    mFogState = BOSSPUKU_FOG_STATE_PULSE_LOWER;
                }
            } else if (mFogState == BOSSPUKU_FOG_STATE_PULSE_LOWER) {
                mFogTableByte -= 12;
                mFogPulseTimer--;
                if (mFogPulseTimer == 0) {
                    mFogPulseTimer = BOSSPUKU_FOG_PULSE_RAISE_FRAMES;
                    mFogState = BOSSPUKU_FOG_STATE_PULSE_RAISE;
                    mFogPulseCount++;
                    if (mFogPulseCount == 2) {
                        mFogState = BOSSPUKU_FOG_STATE_RAISE_TO_FULL;
                    }
                }
            } else if (mFogState == BOSSPUKU_FOG_STATE_RAISE_TO_FULL) {
                if (mFogTableByte < 0xff) {
                    if (mFogTableByte >= 0xf8) {
                        mFogTableByte = 0xff;
                    } else {
                        mFogTableByte += 8;
                    }
                } else {
                    mFogState = BOSSPUKU_FOG_STATE_HOLD_AFTER_FULL;
                }
            }
            u32 fogByte = mFogTableByte;
            for (s32 i = 0; i < 8; i++) {
                mFogTable[i] = fogByte << 24 | fogByte << 16 | fogByte << 8 | fogByte;
            }
            G3X_SetFogTable(mFogTable);
            if (mFirstDefeatEmitterEntry == 0) {
                StartSoundId(SE_EMY_BOSS_DEATH, &mPos);
            }
            mFirstDefeatEmitterEntry =
                KeepOrCreateSecondEmitterEntry(mFirstDefeatEmitterEntry, 6, mPos, NULL, NULL, NULL, GetEmitterKeeper());
            mSecondDefeatEmitterEntry = KeepOrCreateSecondEmitterEntry(mSecondDefeatEmitterEntry, 7, mPos, NULL, NULL,
                                                                       NULL, GetEmitterKeeper());
        }
    }
}

inline void Bosspuku::ReduceDefeatFallVelocity() {
    mUnk_579 = 2;
    mVelocity.y = mVelocity.y >> 10;
    mTargetVelocity.y = mTargetVelocity.y >> 2;
    mVerticalAcceleration = -0x300;
}

BOOL Bosspuku::AdvanceDefeatFog(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        StartDefeatFog();
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mBosspukuNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        mBosspukuNsbtp.AdvanceAnimationFrame();
        switch (mDefeatStep) {
            case BOSSPUKU_DEFEAT_FIRST_ANIMATION_END:
                StartFogPulseOnAnimationEnd();
                break;
            case BOSSPUKU_DEFEAT_SECOND_ANIMATION_END:
                StartFallOnAnimationEnd();
                break;
            case BOSSPUKU_DEFEAT_FALL:
            case BOSSPUKU_DEFEAT_FALL_AFTER_KEY:
            case 4:
                this->AdvanceVelocityY();
                this->AdvancePositionByAngle();
                if ((u16) mRotation.mAngleZ < 0x8000) {
                    mRotation.mAngleZ += 0x450;
                    if ((u16) mRotation.mAngleZ >= 0x8000) {
                        mRotation.mAngleZ = -ANGLE_HALF_TURN;
                    }
                }
                if (mPos.y < gSurfaceHeights[gCurrentSlot] && mDefeatStep == BOSSPUKU_DEFEAT_FALL) {
                    Vector keySpawnPos(mPos);
                    CreateWithStartValues(PROCESS_KIND_KOOPA_KEY, 0, &keySpawnPos, NULL, NULL, NULL);
                    mDefeatStep = BOSSPUKU_DEFEAT_FALL_AFTER_KEY;
                    mDefeatTimerRunning = 0;
                    CreateSecondEmitterAt(0, keySpawnPos);
                    CreateSecondEmitterAt(1, keySpawnPos);
                    CreateSecondEmitterAt(2, keySpawnPos);
                    CreateSecondEmitterAt(3, keySpawnPos);
                    CreateSecondEmitterAt(4, keySpawnPos);
                    CreateSecondEmitterAt(5, keySpawnPos);
                    ClearSecondManagerPolygonAttrBits();
                    RequestEndAndAdjustEntry(1);
                }
                if (mPos.y - 0x10000 < gSurfaceHeights[gCurrentSlot] && mUnk_579 == 0) {
                    mUnk_579 = 1;
                    Vector waterEffectPosition(mPos.x, gSurfaceHeights[gCurrentSlot], mPos.z);
                    s32 startScale = 0x1800;
                    CreateEmitterAt(0x10e, &waterEffectPosition);
                    CreateEmitterAt(0x10f, &waterEffectPosition);
                    CreateEmitterAt(0x113, &waterEffectPosition);
                    waterEffectPosition.y = waterEffectPosition.y - 0x8000;
                    CreateWithStartValues(PROCESS_KIND_EF_WATER, 0, &waterEffectPosition, NULL, &startScale, NULL);
                    StartSoundId(SE_OBJ_SPRAY, &mPos);
                    AddSurfaceRipple(mPos.x, 3);
                    Vector spawnPosition(mPos);
                    CreateWithStartValues(PROCESS_KIND_KOOPA_KEY, 0, &spawnPosition, NULL, NULL, NULL);
                    mDefeatStep = BOSSPUKU_DEFEAT_FALL_AFTER_KEY;
                    mDefeatTimerRunning = 0;
                    CreateSecondEmitterAt(0, spawnPosition);
                    CreateSecondEmitterAt(1, spawnPosition);
                    CreateSecondEmitterAt(2, spawnPosition);
                    CreateSecondEmitterAt(3, spawnPosition);
                    CreateSecondEmitterAt(4, spawnPosition);
                    CreateSecondEmitterAt(5, spawnPosition);
                    ClearSecondManagerPolygonAttrBits();
                    RequestEndAndAdjustEntry(1);
                }
                if (mPos.y + 0x10000 < gSurfaceHeights[gCurrentSlot] && mUnk_579 == 1) {
                    ReduceDefeatFallVelocity();
                }
                if (mPos.y + 0x60000 < gSurfaceHeights[gCurrentSlot]) {
                    RequestEndAndAdjustEntry(1);
                }
                break;
        }
        AdvanceFogTableAndDefeatEmitters();
    }
    return TRUE;
}

void Bosspuku::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

SurfaceJumper *Bosspuku::CreateChild(s32 childIndex) {
    Vector spawnPos(mChildCreatePos.x, mChildCreatePos.y, 0x80000);
    SurfaceJumper *createdChild = CreateWithStartValuesAs<SurfaceJumper>(PROCESS_KIND_SURFACE_JUMPER, childIndex | 0x10,
                                                                         &spawnPos, NULL, NULL, NULL);
    mActorActive[childIndex] = 0;
    return createdChild;
}

void Bosspuku::ClearChild(s32 childIndex) {
    if (childIndex == 0) {
        mFirstChildId = 0;
        mFirstChild = NULL;
    } else if (childIndex == 1) {
        mSecondChildId = 0;
        mSecondChild = NULL;
    } else if (childIndex == 2) {
        mThirdChildId = 0;
        mThirdChild = NULL;
    }
    if (mChildCreateStage >= 4) {
        mChildCreateTimer = 2 * FRAMES_PER_SECOND;
    }
}

BOOL Bosspuku::AdvanceActionOrder(s32 actorIndex) {
    if (mActionOrderTimer == 0) {
        u8 orderIndex = mActionOrderIndex;
        u8 nextActor = mActionOrder[orderIndex];
        if (actorIndex == nextActor) {
            BOOL otherActive = FALSE;
            for (s32 i = 0; i < 4; i++) {
                if (i != actorIndex && mActorActive[i] != 0) {
                    otherActive = TRUE;
                }
            }
            if (otherActive == 0) {
                mActorActive[actorIndex] = 1;
                mActionOrderIndex++;
            }
            return otherActive;
        }
        switch (nextActor) {
            case 0:
                if (mFirstChild == NULL && mChildCreated[0] != 0) {
                    mActionOrderIndex = orderIndex + 1;
                }
                break;
            case 1:
                if (mSecondChild == NULL && mChildCreated[1] != 0) {
                    mActionOrderIndex = orderIndex + 1;
                }
                break;
            case 2:
                if (mThirdChild == NULL && mChildCreated[2] != 0) {
                    mActionOrderIndex = orderIndex + 1;
                }
                break;
        }
        if (mActionOrderIndex >= 4) {
            FinishActorAction(mActionOrder[mActionOrderIndex]);
        }
    } else {
        mActionOrderTimer--;
    }
    return TRUE;
}

void Bosspuku::FinishActorAction(s32 actorIndex) {
    mActorActive[actorIndex] = 0;
    if (mActionOrderIndex < 4) {
        return;
    }
    u8 orderRow = AdvanceRandomAndSetCaller() & 7;
    for (s32 i = 0; i < 4; i++) {
        mActionOrder[i] = gBosspukuActionOrders[orderRow][i];
    }
    mActionOrderIndex = 0;
    u16 damageLevel = mDamage / 30;
    u32 randomValue = AdvanceRandomAndSetCaller();
    mActionOrderTimer = randomValue % 60 + gBosspukuActionTimerMinimums[damageLevel];
}

void Bosspuku::UpdateChildCreation() {
    if (mChildCreateStage == 0) {
        return;
    }
    SurfaceJumper *createdChild = NULL;
    if (mChildCreateTimer == 0) {
        if (mFirstChild == NULL && mChildCreated[0] == 0) {
            createdChild = CreateChild(0);
            mFirstChildId = createdChild->mId;
            mFirstChild = FindObjectById(mFirstChildId);
            mChildCreated[0] = 1;
        } else if (mSecondChild == NULL && mChildCreated[1] == 0) {
            createdChild = CreateChild(1);
            mSecondChildId = createdChild->mId;
            mSecondChild = FindObjectById(mSecondChildId);
            mChildCreated[1] = 1;
        } else if (mThirdChild == NULL && mChildCreated[2] == 0) {
            createdChild = CreateChild(2);
            mThirdChildId = createdChild->mId;
            mThirdChild = FindObjectById(mThirdChildId);
            mChildCreated[2] = 1;
            mChildCreateStage = 0;
        }
        if (createdChild == NULL) {
            return;
        }
        createdChild->mBosspukuId = mId;
        if (mChildCreateStage < 4) {
            mChildCreateStage++;
            mChildCreateTimer = 80;
        } else {
            mChildCreateTimer = 2 * FRAMES_PER_SECOND;
        }
    } else {
        mChildCreateTimer--;
    }
}

BOOL Bosspuku::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    mColliderOffsetX = mNodeOffsetPosition.x - mPos.x + ((mFacing != FACING_RIGHT ? -4 : 4) << 12);
    mColliderOffsetY = mNodeOffsetPosition.y - mPos.y;
    mCollider.mParams.mOffsetX = mColliderOffsetX;
    mCollider.mParams.mOffsetY = mColliderOffsetY;
    mCollider.mParams.mHalfWidth = mColliderHalfWidth;
    mCollider.mParams.mHalfHeight = mColliderHalfHeight;
    UpdateChildCreation();
    UpdateFlash();
    BosspukuFn untilBitSetFunc = &Bosspuku::AdvanceUntilBitSet;
    if (!IsCurrentFuncEqualForFlash(&mCurrentFunc, &untilBitSetFunc)) {
        {
            Vector nodeOffsetPosCopy(mNodeOffsetPosition);
            SetAimPosFromVector(&nodeOffsetPosCopy);
        }
        SetAimRequested(1);
    }
    if (mKnockBackTimer != 0) {
        mKnockBackTimer--;
    }
    return TRUE;
}

s32 Bosspuku::TryInitOnCreate() {
    if (TryCreateFittedHeap(0xa0, gProcessHeap) == 0) {
        return 0;
    }
    mScale.x = 0x14cc;
    mScale.y = 0x14cc;
    mScale.z = 0x14cc;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = gFacingAngleY[mFacing];
    mCenterOffset.x = 0;
    mCenterOffset.y = 0;
    mCenterOffset.z = 0;
    mColliderHalfWidth = 0x10000;
    mColliderHalfHeight = 0xa000;
    mCollider.SetupCollider(this, &gBosspukuColliderParams, 0);
    mCollider.AddToColliderList();
    mMainTileContact.SetBoundsFromObject(this, &gBosspukuBoundsRecord, NULL, NULL, NULL);
    mUnk_578 = 0;
    mUnk_579 = 0;
    mVelocity.x = gBosspukuMoveVelocityByLevel[mDamage / 30][mFacing];
    mTargetVelocity.x = mVelocity.x;
    mFirstChild = NULL;
    mSecondChild = NULL;
    mSecondChild = NULL;
    mFirstChildId = 0;
    mSecondChildId = 0;
    mThirdChildId = 0;
    mChildCreateStage = 0;
    mChildCreateTimer = FRAMES_PER_SECOND;
    mActionOrderTimer = 20;
    mActionOrderIndex = 0;
    for (s32 i = 0; i < 4; i++) {
        mActorActive[i] = 1;
        mChildCreated[i] = 0;
    }
    mDrawScaleOverride = 0;
    mSquashScale.x = 0x1000;
    mSquashScale.y = 0x1000;
    mSquashScale.z = 0x1000;
    mFogState = BOSSPUKU_FOG_STATE_NONE;
    mKnockBackTimer = 0;
    SetCurrentFunc(&Bosspuku::AdvanceUntilBitSet, 0);
    mPendingReactions = 1;
    return 1;
}

void Bosspuku::UpdateFlash() {
    if (mFogState != BOSSPUKU_FOG_STATE_NONE) {
        return;
    }
    if (mFlashRemaining <= 0) {
        return;
    }
    mFlashRemaining--;
    if ((mFlashRemaining & 3) == 0) {
        mFlashToggle ^= 1;
    }
    if (mFlashRemaining != 0) {
        return;
    }
    BosspukuFn defeatFogFunc = &Bosspuku::AdvanceDefeatFog;
    if (!IsCurrentFuncEqualForFlash(&mCurrentFunc, &defeatFogFunc)) {
        mCollider.AddToColliderList();
    }
    mFlashToggle = 0;
}

void Bosspuku::RefreshNodeOffsetPosition() {
    MtxFx43 nodeMatrix;
    mBosspukuNsbmdAndNsbca.TryGetNodeMatrix(1, &nodeMatrix);
    Vec3 nodeOffset = gNodeOffset;
    MTX_MultVec43(&nodeOffset, &nodeMatrix, &mNodeOffsetPosition);
}

s32 Bosspuku::DrawObject() {
    Vector drawPos(mPos);
    Rotation drawRotation = mRotation;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
    if (mDrawScaleOverride == 0) {
        RefreshDrawScale();
    }
    mBosspukuNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    if (mFlashToggle != 0) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(mBosspukuNsbmdAndNsbca.mModelResource, 1);
        ModelRenderAnimation *modelAnimation = &mBosspukuNsbmdAndNsbca;
        modelAnimation->DrawWithScale(&mDrawScale);
        NNS_G3dMdlSetMdlFogEnableFlagAll(mBosspukuNsbmdAndNsbca.mModelResource, 0);
    } else {
        ModelRenderAnimation *modelAnimation = &mBosspukuNsbmdAndNsbca;
        modelAnimation->DrawWithScale(&mDrawScale);
    }
    RefreshNodeOffsetPosition();
    return 1;
}

void Bosspuku::NotifyEndRequested() {
    mCollider.RemoveFromColliderList();
}

s32 Bosspuku::Release() {
    mCollider.RemoveFromColliderList();
    return 1;
}
