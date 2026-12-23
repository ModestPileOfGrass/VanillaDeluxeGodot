#include "ov035/bomb_menbo.h"
#include "main/sound_requests.h"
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
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "ov035/bakudan.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/sound_ids.h"
#include "func_step.h"

Process *CreateBakudan(void) {
    return new Bakudan;
}

BOOL LoadBakudanFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BAKUDAN_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BAKUDAN_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BAKUDAN_NSBTP, 0);
    return TRUE;
}

BOOL Bakudan::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_BAKUDAN_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_BAKUDAN_NSBCA);
    if (mBakudanNsbmdAndNsbca.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *patternFileData = FindSlotFileData(FILE_ENEMY_BAKUDAN_NSBTP);
    if (((AnimationHolder *) &mBakudanNsbtp)
            ->InitAnimationObject(&mBakudanNsbmdAndNsbca.mRenderObject, patternFileData, 0,
                                  mBakudanNsbmdAndNsbca.mTextureResource) == 0) {
        return FALSE;
    }
    mBakudanNsbtp.mAnimationObject->mFrame = 0;
    return TRUE;
}

void Bakudan::ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject) {}

void Bakudan::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    if (reactiveObject->IsAnyInvulnerableTimerRunning()) {
        return;
    }
    reactiveObject->TryTakeDamage(this, 0, 0x4000, 0);
    mPendingReactions = mPendingReactions | PENDING_REACTION_STOMP;
}

const TileBoundsRecord gBakudanBoundsRecord = {0x86002001, -0x8000, 0x7000, {0}};
ProcessKindRecord gBakudanRecord = {{CreateBakudan, 0x7a, 0x8d}, LoadBakudanFiles};

void Bakudan::ReactToStomp() {
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    RequestEndWithEmitters121And122();
}

s32 Bakudan::ReactToHazard() {
    mFacing = mHazardSide;
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    RequestEndWithEmitters121And122();
}

void Bakudan::StartDefeatedFlight(s32 velocityX, s32 velocityY, s32 verticalAcceleration, u8 unreadStoredByte) {
    RequestEndWithEmitters121And122();
}

BOOL Bakudan::AdvanceDefeatedFlightState() {
    if (mFacing != FACING_RIGHT) {
        mRotation.mAngleZ = mRotation.mAngleZ + 0x300;
    } else {
        mRotation.mAngleZ = mRotation.mAngleZ - 0x300;
    }
    AdvanceVelocityY();
    AdvancePosByVelocity();
    AdvanceVisualsAfterMove();
    RequestEndIfOutOfBounds((u32) ((mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

BOOL Bakudan::SetCurrentFunc(BakudanFn newFunc, s32 funcArgument) {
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

void Bakudan::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL Bakudan::AdvanceFallWithRipple(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mBakudanNsbmdAndNsbca.StartAnimation(0, 0, 0x1000, 0);
        mVelocity.x = 0;
        mVelocity.y = -0x3400;
        mVelocity.z = 0;
        mUnk_4cc = 0;
        mEmitterStage = 0;
        mDrawGatePassed = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        ApproachFallVelocityLimit();
        AdvancePositionByAngle();
        s32 surfaceHeight = gSurfaceHeights[gCurrentSlot];
        if (mPos.y <= surfaceHeight) {
            Vector effectPos;
            if (mEmitterStage == 0) {
                s32 posZ = mPos.z;
                s32 posX = mPos.x;
                effectPos.x = posX;
                effectPos.y = surfaceHeight;
                effectPos.z = posZ;
                CreateEmitters165And166At(effectPos);
                StartSoundId(SE_OBJ_SPRAY, &mPos);
                AddSurfaceRipple(mPos.x, 1);
                mEmitterStage = 1;
            } else if (mEmitterStage == 1) {
                s32 posY = mPos.y;
                if (posY <= surfaceHeight - 0x16a00) {
                    if (mDrawGatePassed != 0) {
                        s32 posZ = mPos.z;
                        s32 posX = mPos.x;
                        effectPos.x = posX;
                        effectPos.y = posY + 0x8000;
                        effectPos.z = posZ;
                        CreateEmitterAt(0xdb, &effectPos);
                        CreateEmitterAt(0xdc, &effectPos);
                    }
                    mEmitterStage = 2;
                }
            }
        } else {
            mPos.y = surfaceHeight;
        }
        u32 topContactResult = mMainTileContact.RefreshTopContactWithLine();
        if (topContactResult != 0 && (topContactResult & 0x10000000) == 0) {
            ReactToStomp();
            return TRUE;
        }
        mBakudanNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void Bakudan::ApproachFallVelocityLimit() {
    Vector *velocity = &mVelocity;
    velocity->y = velocity->y + 0x400;
    if (velocity->y > -0xa00) {
        velocity->y = -0xa00;
    }
}

void Bakudan::RequestEndWithEmitters121And122() {
    Vector emitterPos;
    Vector *pos = &mPos;
    emitterPos.x = pos->x;
    emitterPos.y = pos->y;
    emitterPos.z = pos->z;
    emitterPos.z = 0x200000;
    CreateEmitters121And122At(*pos);
    RequestEndAndAdjustEntry(1);
}

s32 Bakudan::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mFlags = 0x21;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    StartSoundId(SE_EMY_MENBO_SHOOT, &mPos);
    mMainTileContact.SetBoundsFromObject(this, &gBakudanBoundsRecord, NULL, NULL, NULL);
    mUnk_4c4 = gSurfaceHeights[gCurrentSlot];
    mCollider.SetupCollider(this, &gBakudanColliderParams, 0);
    mCollider.AddToColliderList();
    mEndBoundsSize.mX = 0x10;
    mEndBoundsSize.mY = 0x10;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 0x10;
    mViewBoundsSize.mY = 0x10;
    SetCurrentFunc(&Bakudan::AdvanceFallWithRipple, 0);
    return TRUE;
}

BOOL Bakudan::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    RequestEndIfOutOfBounds(0);
    mUnk_4c4 = gSurfaceHeights[gCurrentSlot];
    return TRUE;
}

s32 Bakudan::TryPassDrawGate() {
    mDrawGatePassed = ReactiveObject::TryPassDrawGate();
    return mDrawGatePassed;
}

s32 Bakudan::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
    mBakudanNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mBakudanNsbmdAndNsbca.DrawWithScale(&mScale);
    return TRUE;
}

void Bakudan::NotifyEndRequested() {
    mCollider.RemoveFromColliderList();
}

s32 Bakudan::Release() {
    return TRUE;
}

const ColliderParams gBakudanColliderParams = {0, 0, 0x8000, 0x8000, 4, 0xa, 0x83, -2, 0, ResolveEnemyOrPlayerContact};
