#include "ov013/koopafire.h"
#include "main/sound_requests.h"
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
#include "autoload_3/slot_and_material_texture_state.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "ov013/koopa_new.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov013/tile_clear_switch.h"
#include "ov000/tile_contact_find.h"
#include "heap_block_free_and_resize.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "angle.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

s8 gLastPolygonIdOffset = -1;
const s32 gVerticalOffsetsAndVelocities[4] = {-0xd0000, 0xd0000, 0x1400, -0x1400};
const u32 gModelFileIdByKind[4] = {0x578, 0x57a, 0x57a, 0x578};
const s32 gEmitterIdPairs[3][2] = {{5, 6}, {8, 9}, {0x17, 0x18}};
const u32 gNsbtaFileIdByKind[4] = {0x579, 0x57b, 0x57b, 0x579};
const ColliderParams gKoopafireColliderParams = {0, 0, 0x5000, 0x5000, 4, 0, 0x83, 4, 0, 0};
ProcessKindRecord gKoopafireRecord = {{CreateKoopafire, 0x4e, 0x5a}, 0};

static inline void SetVectorXyzForBurst(Vector *vector, s32 xValue, s32 yValue, s32 zValue) {
    vector->x = xValue;
    vector->y = yValue;
    vector->z = zValue;
}

static inline BOOL IsSignedTimerZero(s16 timer) {
    return timer == 0;
}

static inline BOOL IsSignedTimerSet(s16 timer) {
    return timer != 0;
}

static inline BOOL IsPowerGiant(s8 power) {
    return power == 3;
}

static inline BOOL IsEitherInvulnerableTimerSet(SlotPlayer *slotPlayer) {
    return slotPlayer->mInvulnerableTimer != 0 || slotPlayer->mSecondInvulnerableTimer != 0;
}

static inline void SetVectorXyz(Vector *vector, s32 xValue, s32 yValue, s32 zValue) {
    vector->x = xValue;
    vector->y = yValue;
    vector->z = zValue;
}

Process *CreateKoopafire() {
    return new Koopafire();
}

BOOL LoadKoopafire1NsbmdAndNsbta() {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPAFIRE1_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPAFIRE1_NSBTA, 0);
    return TRUE;
}

BOOL LoadKoopafire1AndKoopafire2() {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPAFIRE1_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPAFIRE1_NSBTA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPAFIRE2_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPAFIRE2_NSBTA, 0);
    return TRUE;
}

s32 Koopafire::TryCreateModelsOrLocateTexture() {
    u32 kind = mCreationParam & 15;
    if (mModel.InitModelRenderObject(FindSlotFileData(gModelFileIdByKind[kind]), 0, 0) == 0) {
        return 0;
    }
    NNSG3dResFileHeader *nsbtaFile = FindSlotFileData(gNsbtaFileIdByKind[kind]);
    return mNsbtaAnimationObject.InitAnimationObjectAndCounter(&mModel.mRenderObject, nsbtaFile, 0,
                                                               mModel.mTextureResource) != 0;
}

BOOL Koopafire::SetCurrentFunc(KoopafireFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != NULL) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*(mCurrentFunc))(funcArgument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*(mCurrentFunc))(funcArgument);
    }
    return TRUE;
}

void Koopafire::RequestEndOnEvent(SlotPlayer *other) {
    Vector burstPos;
    SetVectorXyzForBurst(&burstPos, mPos.x, mPos.y, 0x101000);
    CreateEmitters121And122At(burstPos);
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    RequestEndAndAdjustEntry(1);
}

BOOL Koopafire::AdvanceCurrentFunc(s32 funcArgument) {
    if (mCurrentFunc == NULL) {
        return TRUE;
    }
    return (this->*mCurrentFunc)(funcArgument);
}

s32 Koopafire::ResolvePlayerContact() {
    if ((u16) (mCollider.mContactCategoryBits & 1) != 0) {
        SlotPlayer *touchedObject = GetContactSlotPlayer(&mCollider);
        if (IsSignedTimerSet(gInvincibleTimers[touchedObject->mOwnerSlot]) == 0) {
            if (GetBlueShellSlideKind(touchedObject) == 1) {
                StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
                return 1;
            }
            if (GetBlueShellSlideKind(touchedObject) == 2) {
                StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
                return 1;
            }
            if (IsPowerGiant(touchedObject->mPower) != 0) {
                StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
                return 1;
            }
            if (IsEitherInvulnerableTimerSet(touchedObject) == 0) {
                if (IsColliderOffViewTop(mPos.y, &mCollider, touchedObject->mOwnerSlot) != 0) {
                    return 2;
                }
                touchedObject->TryTakeDamage(this, 0, 0x4000, 0);
                return 1;
            }
        }
    }
    return 0;
}

BOOL Koopafire::AdvanceConstantLeftVelocity(s32 handlerArg) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocity.x = -0x1400;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mTimer = 0xf3;
        SetEmitterIdsFromTable();
        ClearRotationAngleZ();
        mNsbtaAnimationObject.StartAnimation(0, 0, 0x800, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        AdvancePosByVelocity();
        mNsbtaAnimationObject.AdvanceAnimationFrame();
        mTimer = mTimer - 1;
        if (IsSignedTimerZero(mTimer) != 0) {
            Vector burstPos;
            SetVectorXyzForBurst(&burstPos, mPos.x, mPos.y, 0x101000);
            CreateEmitters121And122At(burstPos);
            RequestEndAndAdjustEntry(1);
            return TRUE;
        }
    }
    return TRUE;
}

BOOL Koopafire::AdvanceReduceSpeedThenCoast(s32 handlerArg) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        SetAngledEmitterIds();
        SetAngleFromParam();
        mSpeed = 0x3000;
        s32 startAngleIndex = (u16) mAngle >> 4;
        s32 startSpeed = mSpeed;
        mVelocity.x = (s32) (((s64) startSpeed * FX_SinCosTable_[startAngleIndex * 2 + 1] + 0x800) >> 12);
        mVelocity.y = (s32) (((s64) startSpeed * FX_SinCosTable_[startAngleIndex * 2] + 0x800) >> 12);
        mVelocity.z = 0;
        mTimer = 0x17c;
        mNsbtaAnimationObject.StartAnimation(0, 0, 0x800, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (mTimer >= 0x170) {
            s32 angleIndex = (u16) mAngle >> 4;
            s32 speed = mSpeed;
            mVelocity.x = (s32) (((s64) speed * FX_SinCosTable_[angleIndex * 2 + 1] + 0x800) >> 12);
            mVelocity.y = (s32) (((s64) speed * FX_SinCosTable_[angleIndex * 2] + 0x800) >> 12);
            mVelocity.z = 0;
            mSpeed -= 0x32a;
        }
        AdvancePosByVelocity();
        mNsbtaAnimationObject.AdvanceAnimationFrame();
        mTimer = mTimer - 1;
        if (IsSignedTimerZero(mTimer) != 0) {
            Vector burstPos;
            SetVectorXyzForBurst(&burstPos, mPos.x, mPos.y, 0x101000);
            CreateEmitters121And122At(burstPos);
            RequestEndAndAdjustEntry(1);
            return TRUE;
        }
    }
    return TRUE;
}

BOOL Koopafire::AdvanceMoveLeftThenAimAtPlayer(s32 handlerArg) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mAimFrames = -1;
        mTimer = 0x10e;
        if (((mCreationParam >> 12) & 15) != 0) {
            mTimer = 200;
        }
        mNsbtaAnimationObject.StartAnimation(0, 0, 0x800, 0);
        mSpeed = 0x3000;
        SetAimedEmitterIdsAtStart();
        ClearModelAngle();
        mAngle = -ANGLE_HALF_TURN;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (step == 1) {
            mPos.x = mPos.x - mSpeed;
            mNsbtaAnimationObject.AdvanceAnimationFrame();
            mTimer = mTimer - 1;
            if (((mCreationParam >> 12) & 15) != 0) {
                if (mTimer > 0xbc) {
                    mSpeed -= 0x32a;
                } else if (mTimer < 0xaa) {
                    mCurrentFuncStep = 2;
                }
            } else {
                if (mTimer > 0x102) {
                    mSpeed -= 0x32a;
                } else if (mTimer < 0xf0) {
                    mCurrentFuncStep = 2;
                }
            }
        } else if (step == 2) {
            mAimFrames = mAimFrames + 1;
            mAimFrames = mAimFrames & 0x1f;
            if (mAimFrames == 0) {
                SlotPlayer *player = GetCurrentSlotObject();
                PlaneVector aimPoint;
                aimPoint.mX = player->mPos.x;
                aimPoint.mY = player->mPos.y;
                mTargetAngle = ComputeAngleToPoint(&aimPoint);
                mApproachCallsRemaining = 7;
            }
            if (mApproachCallsRemaining > 0) {
                ApproachTargetAngle(&mAngle, mTargetAngle, 0x100);
                mRotation.mAngleZ = mAngle + 0x8000;
                s32 angleIndex = (u16) mAngle >> 4;
                mVelocity.x = (s32) (((s64) FX_SinCosTable_[angleIndex * 2 + 1] * 0xa00 + 0x800) >> 12);
                mVelocity.y = (s32) (((s64) FX_SinCosTable_[angleIndex * 2] * 0xa00 + 0x800) >> 12);
                mVelocity.z = 0;
                mApproachCallsRemaining = mApproachCallsRemaining - 1;
            }
            AdvancePositionByAngle();
            mNsbtaAnimationObject.AdvanceAnimationFrame();
            mTimer = mTimer - 1;
            if (IsSignedTimerZero(mTimer) != 0) {
                Vector burstPos;
                SetVectorXyzForBurst(&burstPos, mPos.x, mPos.y, 0x101000);
                CreateEmitters121And122At(burstPos);
                RequestEndAndAdjustEntry(1);
                return TRUE;
            }
        }
    }
    return TRUE;
}

BOOL Koopafire::AdvanceAimAtPointsThenAtPlayer(s32 handlerArg) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mAimFrames = -1;
        mTimer = 0x10e;
        mNsbtaAnimationObject.StartAnimation(0, 0, 0x800, 0);
        mSpeed = 0x1800;
        SetAimedEmitterIds();
        InitAimPosFromPlayerOffset();
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (step == 1) {
            if (mTimer > 0x102) {
                mSpeed -= 0x12a;
            }
            mAimFrames = mAimFrames + 1;
            mAimFrames = mAimFrames & 0x1f;
            if (mAimFrames == 0) {
                mTargetAngle = ComputeAngleToPoint(&mAimPos);
                mApproachCallsRemaining = 7;
                mAimPos.mX = mAimPos.mX + mAimPosPerAim.mX;
                mAimPos.mY = mAimPos.mY + mAimPosPerAim.mY;
            }
            if (mApproachCallsRemaining > 0) {
                ApproachTargetAngle(&mAngle, mTargetAngle, 0x100);
                mRotation.mAngleZ = mAngle + 0x8000;
                s32 angleIndex = (u16) mAngle >> 4;
                s32 speed = mSpeed;
                mVelocity.x = (s32) (((s64) speed * FX_SinCosTable_[angleIndex * 2 + 1] + 0x800) >> 12);
                mVelocity.y = (s32) (((s64) speed * FX_SinCosTable_[angleIndex * 2] + 0x800) >> 12);
                mVelocity.z = 0;
                mApproachCallsRemaining = mApproachCallsRemaining - 1;
            }
            AdvancePositionByAngle();
            mNsbtaAnimationObject.AdvanceAnimationFrame();
            mTimer = mTimer - 1;
            if (mTimer < 0xf0) {
                mCurrentFuncStep = 2;
            }
        } else if (step == 2) {
            mAimFrames = mAimFrames + 1;
            mAimFrames = mAimFrames & 0x1f;
            if (mAimFrames == 0) {
                SlotPlayer *player = GetCurrentSlotObject();
                PlaneVector aimPoint;
                aimPoint.mX = player->mPos.x;
                aimPoint.mY = player->mPos.y;
                mTargetAngle = ComputeAngleToPoint(&aimPoint);
                mApproachCallsRemaining = 7;
            }
            if (mApproachCallsRemaining > 0) {
                ApproachTargetAngle(&mAngle, mTargetAngle, 0x100);
                mRotation.mAngleZ = mAngle + 0x8000;
                s32 playerAngleIndex = (u16) mAngle >> 4;
                mVelocity.x = (s32) (((s64) FX_SinCosTable_[playerAngleIndex * 2 + 1] * 0xa00 + 0x800) >> 12);
                mVelocity.y = (s32) (((s64) FX_SinCosTable_[playerAngleIndex * 2] * 0xa00 + 0x800) >> 12);
                mVelocity.z = 0;
                mApproachCallsRemaining = mApproachCallsRemaining - 1;
            }
            AdvancePositionByAngle();
            mNsbtaAnimationObject.AdvanceAnimationFrame();
            mTimer = mTimer - 1;
            if (IsSignedTimerZero(mTimer) != 0) {
                Vector burstPos;
                SetVectorXyzForBurst(&burstPos, mPos.x, mPos.y, 0x101000);
                CreateEmitters121And122At(burstPos);
                RequestEndAndAdjustEntry(1);
                return TRUE;
            }
        }
    }
    return TRUE;
}

s16 Koopafire::ComputeAngleToPoint(PlaneVector *point) {
    s16 angle = ComputeAngleFromComponents(point->mX - mPos.x, -(point->mY - mPos.y));
    u32 shiftedAngle;
    shiftedAngle = angle + 0xc000 & 0xffff;
    return shiftedAngle;
}

s32 Koopafire::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x60, gProcessHeap) == 0) {
        return 0;
    }
    gLastPolygonIdOffset = (s8) (gLastPolygonIdOffset + 1) % 5;
    mPolygonIdOffset = gLastPolygonIdOffset;
    mCollider.SetupCollider(this, &gKoopafireColliderParams, 0);
    mCollider.AddToColliderList();
    mVelocity.x = (gVerticalOffsetsAndVelocities + 2)[mFacing];
    mVelocity.y = 0;
    mVelocity.z = 0;
    mFlags = 0x2ff0;
    mEndBoundsSize.mX = 0x30;
    mEndBoundsSize.mY = 4;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 0x30;
    mViewBoundsSize.mY = 4;
    mFirstEmitterHandle = 0;
    mSecondEmitterHandle = 0;
    EnterKindHandler();
    return 1;
}

void Koopafire::EnterKindHandler() {
    static KoopafireFn kindHandlers[4] = {
        &Koopafire::AdvanceConstantLeftVelocity, &Koopafire::AdvanceMoveLeftThenAimAtPlayer,
        &Koopafire::AdvanceAimAtPointsThenAtPlayer, &Koopafire::AdvanceReduceSpeedThenCoast};
    SetCurrentFunc(kindHandlers[mCreationParam & 15], 1);
}

void Koopafire::SetEmitterIdsFromTable() {
    s32 emitterPairIndex = (mCreationParam >> 28) & 15;
    mFirstEmitterId = gEmitterIdPairs[emitterPairIndex][0];
    mSecondEmitterId = gEmitterIdPairs[emitterPairIndex][1];
}

void Koopafire::SetAimedEmitterIdsAtStart() {
    mFirstEmitterId = 25;
    mSecondEmitterId = 26;
}

void Koopafire::SetAimedEmitterIds() {
    mFirstEmitterId = 25;
    mSecondEmitterId = 26;
}

void Koopafire::SetAngledEmitterIds() {
    mFirstEmitterId = 23;
    mSecondEmitterId = 24;
}

void Koopafire::ClearRotationAngleZ() {
    mRotation.mAngleZ = 0;
}

void Koopafire::ClearModelAngle() {
    mRotation.mAngleZ = 0;
}

void Koopafire::InitAimPosFromPlayerOffset() {
    SlotPlayer *player = GetCurrentSlotObject();
    PlaneVector aimPoint;
    aimPoint.mX = player->mPos.x;
    aimPoint.mY = player->mPos.y;
    s32 verticalOffset = gVerticalOffsetsAndVelocities[(mCreationParam >> 8) & 3];
    aimPoint.mX = aimPoint.mX - 0x30000;
    aimPoint.mY = aimPoint.mY + verticalOffset;
    if (verticalOffset > 0) {
        mAimPosPerAim.mX = 0;
        mAimPosPerAim.mY = -0x20000;
    } else {
        mAimPosPerAim.mX = 0;
        mAimPosPerAim.mY = 0x20000;
    }
    mAimPos.mX = aimPoint.mX;
    mAimPos.mY = aimPoint.mY;
    s16 angle = ComputeAngleToPoint(&aimPoint);
    mAngle = angle;
    mRotation.mAngleZ = angle + 0x8000;
}

void Koopafire::SetAngleFromParam() {
    mAngle = mCreationParam >> 4;
    mRotation.mAngleZ = mAngle + 0x8000;
}

BOOL Koopafire::AdvanceNormalState() {
    AdvanceCurrentFunc(1);
    Vector emitterPos;
    SetVectorXyz(&emitterPos, mPos.x, mPos.y, mPos.z + 0x1000);
    mFirstEmitterHandle =
        KeepOrCreateSecondEmitterEntry(mFirstEmitterHandle, mFirstEmitterId, emitterPos, NULL, NULL, NULL, NULL);
    mSecondEmitterHandle =
        KeepOrCreateSecondEmitterEntry(mSecondEmitterHandle, mSecondEmitterId, emitterPos, NULL, NULL, NULL, NULL);
    StartSoundIdUnlessRunning(SE_EMY_OLKP_FIRE, &mPos);
    s32 contactResult = ResolvePlayerContact();
    if (contactResult != 0) {
        if (contactResult == 1) {
            Vector burstPos;
            SetVectorXyz(&burstPos, mPos.x, mPos.y, 0x101000);
            CreateEmitters121And122At(burstPos);
        }
        RequestEndAndAdjustEntry(1);
        return TRUE;
    }
    if (IsOffscreenLeftTopBottom() == 0) {
        return TRUE;
    }
    RequestEndAndAdjustEntry(1);
    return TRUE;
}

BOOL Koopafire::IsOffscreenLeftTopBottom() {
    s32 slotIndex = gCurrentSlot;
    if (mPos.x + 0x14000 < gViewLeft[slotIndex] - 0x20000) {
        return TRUE;
    }
    s32 scrollVertical = gViewTop[slotIndex];
    s32 shotVertical = mPos.y;
    if (shotVertical - 0x14000 > 0x20000 - scrollVertical) {
        return TRUE;
    }
    return shotVertical + 0x14000 < -0xe0000 - scrollVertical;
}

s32 Koopafire::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawAngles = mRotation;
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, drawAngles.mAngleY);
    ConcatRotationMatrixZ(&gScratchMatrix, drawAngles.mAngleZ);
    mModel.mDrawMatrix = gScratchMatrix;
    NNS_G3dMdlSetMdlPolygonIDAll(mModel.mModelResource, mPolygonIdOffset + 5);
    mModel.DrawWithScale(&mScale);
    return 1;
}

void Koopafire::NotifyEndRequested() {}

s32 Koopafire::Release() {
    return 1;
}

BOOL Koopafire::IsOutsideView() {
    return FALSE;
}

