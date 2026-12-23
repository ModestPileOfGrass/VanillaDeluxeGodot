#include "ov070/keronpa_body.h"
#include "fixed12.h"
#include "ov070/keronpa_creator.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "fixed_arctangent.h"
#include "neighbor_slope_rules.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov070/common.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "heap_block_free_and_resize.h"

Process *CreateKeronpaBody(void) {
    return new KeronpaBody;
}

BOOL LoadKeronpaBodyFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KERONPA_BODY_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KERONPA_BODY_NSBTP, 0);
    return TRUE;
}

BOOL KeronpaBody::TryCreateModelsOrLocateTexture() {
    if (mKeronpaBodyNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_KERONPA_BODY_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    if (((AnimationHolder *) &mKeronpaBodyNsbtp)
            ->InitAnimationObject(&mKeronpaBodyNsbmd.mRenderObject, FindSlotFileData(FILE_ENEMY_KERONPA_BODY_NSBTP), 0,
                                  mKeronpaBodyNsbmd.mTextureResource) == 0) {
        return FALSE;
    }
    mKeronpaBodyNsbtp.mAnimationObject->mFrame = 0;
    return TRUE;
}

void KeronpaBody::CreateEmittersThenRequestEnd() {
    CreateEmitterAt(0xac, &mPos);
    CreateEmitterAt(0xad, &mPos);
    RequestEnd();
}

s32 KeronpaBody::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x60, gProcessHeap) == 0) {
        return FALSE;
    }
    mEndBoundsSize.mX = 0x10;
    mEndBoundsSize.mY = 0x10;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 0x10;
    mViewBoundsSize.mY = 0x10;
    mFlags = 0x230;
    mUnk_2c8 = 0;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mSpeedScale = 0x3000;
    SetVelocityFactorsFromAngle(0);
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mTargetVelocity.x = 0;
    mTargetVelocity.y = 0;
    mTargetVelocity.z = 0;
    mVerticalAcceleration = 0;
    mCollider.SetupCollider(this, &gKeronpaBodyColliderParams, 0);
    mCollider.AddToColliderList();
    mNsbtpFrames = 0;
    return TRUE;
}

BOOL KeronpaBody::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    s32 velocityScale = mSpeedScale - 0x200;
    if (velocityScale < 0x1000) {
        velocityScale = 0x1000;
    }
    mSpeedScale = velocityScale;
    s32 newVelocityX = MUL_FIXED12_ROUNDED(velocityScale, mVelocityFactorX);
    s32 newVelocityY = MUL_FIXED12_ROUNDED(velocityScale, mVelocityFactorY);
    mVelocity.x = newVelocityX;
    mVelocity.y = newVelocityY;
    mTargetVelocity.x = newVelocityX;
    mTargetVelocity.y = newVelocityY;
    AdvancePosByVelocity();
    mNsbtpFrames = mNsbtpFrames + 1;
    mKeronpaBodyNsbtp.mAnimationObject->mFrame = (mNsbtpFrames & 7) << 12;
    return TRUE;
}

s32 KeronpaBody::DrawObject() {
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    mKeronpaBodyNsbmd.mDrawMatrix = gScratchMatrix;
    mKeronpaBodyNsbmd.DrawWithScale(&mScale);
    return TRUE;
}

void KeronpaBody::SetVelocityFactorsFromAngle(s32 angle) {
    s32 pairIndex = angle >> 4;
    mVelocityFactorX = FX_SinCosTable_[pairIndex * 2 + 1];
    mVelocityFactorY = FX_SinCosTable_[pairIndex * 2];
}

void KeronpaBody::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    if (reactiveObject->IsAnyInvulnerableTimerRunning()) {
        return;
    }
    if (GetBlueShellSlideKind(reactiveObject) == 1) {
        CreateEmittersThenRequestEnd();
        return;
    }
    reactiveObject->TryTakeDamage(this, 0, 0x4000, 0);
}

void KeronpaBody::ReactToPlayerAttack() {
    CreateEmittersThenRequestEnd();
}

void KeronpaBody::ReactToBlueShellSlide() {
    CreateEmittersThenRequestEnd();
}

void KeronpaBody::ReactToGiantContact() {
    CreateEmittersThenRequestEnd();
}

ProcessKindRecord gKeronpaBodyRecord = {{CreateKeronpaBody, 0x6d, 0x7d}, LoadKeronpaBodyFiles};
const ColliderParams gKeronpaBodyColliderParams = {0, 0, 0x4000, 0x4000, 4, 0, 1, 0, 0, ResolveEnemyOrPlayerContact};
