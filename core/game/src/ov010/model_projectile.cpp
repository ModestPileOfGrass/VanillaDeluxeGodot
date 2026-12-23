#include "ov010/model_projectile.h"
#include "main/smoothed_value.h"
#include "ov010/transient.h"
#include "types.h"
#include "ov010/common.h"
#include "ov010/boomerang_kind_model.h"
#include "ov010/model_projectile_i_hanmmer_kind_model.h"
#include "ov010/model_projectile_third_kind_model.h"
#include "ov010/model_projectile_fourth_kind_model.h"
#include "ov010/model_projectile_bone_0_kind_model.h"
#include "main/sound_requests.h"
#include "main/frame_counter.h"
#include "ov000/reactive_object.h"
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
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov010/projectile.h"
#include "ov010/goomba.h"
#include "ov010/frame_cycles.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_contact_find.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "ov010/koopa_troopa.h"
#include "ov010/countdown_timer.h"
#include "ov010/bare_reactive_object.h"
#include "main/save_blocks.h"
#include "ov000/collider.h"
#include "main/view_bounds_checks.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "func_step.h"

// AdvanceFirstKind: mVelocityXStage steps through the velocity limits (bit 0 picks the side) until its done bit is set.
#define MODEL_PROJECTILE_VELOCITY_X_DONE_BIT 0x80
#define MODEL_PROJECTILE_VELOCITY_X_STAGE_DONE 0xff
#define MODEL_PROJECTILE_VELOCITY_X_DELAY_FRAMES 0x40
#define MODEL_PROJECTILE_VELOCITY_X_STAGE_FRAMES 0x30

inline void *KindModel::operator new(__SIZE_TYPE__ size) {
    return ForwardAllocFromCurrentHeap(size);
}

static inline Vec3 *GetVectorAsVec3(Vector *vector) {
    return vector;
}

static inline BOOL IsPlayerGiant(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

const s32 gFirstKindVelocityXs[2] = {0x2000, -0x2000};
const s32 gFirstKindVelocityYLimits[2] = {-0x1200, 0x1200};
const s32 gFirstKindVelocityXPerCall[2] = {0x100, -0x100};
const s32 gFirstKindVelocityXStages[2] = {1, 0};
TileContact gModelProjectileContact;
const s32 gFirstKindVelocityYPerCall[2] = {-0x100, 0x100};
const BoundsRect gFirstKindBoundsRect = {0, 0x8000, 0x40000, 0x8000};
const ColliderParams gFirstKindAngleAbove4000Params = {
    0x4000, 0x7000, 0x4000, 0xd000, 4, 0, 0x11, 0, 0, SetColliderFlagOnBoomerangBros};
LineAttachment gModelProjectilePlacement;
const ColliderParams gFirstKindAngle0To4000Params = {
    0, 0xd000, 0x8000, 0x3000, 4, 0, 0x11, 0, 0, SetColliderFlagOnBoomerangBros};
ModelProjectilePool *gModelProjectilePool;
const ColliderParams gFirstKindAngleBelowMinus4000Params = {
    0, 0x1000, 0x8000, 0x3000, 4, 0, 0x11, 0, 0, SetColliderFlagOnBoomerangBros};
const ColliderParams gFirstKindAngleMinus4000To0Params = {
    -0x4000, 0x7000, 0x4000, 0xd000, 4, 0, 0x11, 0, 0, SetColliderFlagOnBoomerangBros};
Collider gModelProjectileCollider;
ModelProjectileFn gKindSetupTable[5] = {&ModelProjectile::SetupFirstKind, &ModelProjectile::SetupSecondKind,
                                        &ModelProjectile::SetupThirdKind, &ModelProjectile::SetupFourthKind,
                                        &ModelProjectile::SetupFifthKind};

BOOL ModelProjectile::DrawKindModel() {
    DrawWithKindModelInPool();
    return TRUE;
}

BOOL ModelProjectile::AdvanceFirstKind() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocityXStage = gFirstKindVelocityXStages[mDirection];
        mVelocityYStage = 0;
        mVelocity.x = gFirstKindVelocityXs[mDirection];
        mVelocity.y = 0x1600;
        mVelocity.z = 0;
        mUnk_90 = 0;
        mVelocityXTimer = MODEL_PROJECTILE_VELOCITY_X_DELAY_FRAMES;
        mUnk_8c = 0x20;
        mUnk_7c = 9;
        mUnk_88 = 0;
        mRotation.mAngleX = 0;
        mRotation.mAngleY = ANGLE_QUARTER_TURN;
        mRotation.mAngleZ = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mUnk_7c != 0) {
            mUnk_7c = mUnk_7c - 1;
        }
        if (mUnk_8c != 0) {
            mUnk_8c = mUnk_8c - 1;
        }
        if (mUnk_7c == 1) {
            mPos.z = 0x180000;
        }
        mUnk_90 = mUnk_90 + 1;
        if ((mVelocityXStage & MODEL_PROJECTILE_VELOCITY_X_DONE_BIT) == 0 && mVelocityXTimer == 0) {
            u8 velocitySideX = mVelocityXStage & 1;
            mVelocity.x = mVelocity.x + gFirstKindVelocityXPerCall[velocitySideX];
            if (mVelocity.x == gFirstKindVelocityXs[velocitySideX]) {
                mVelocityXTimer = MODEL_PROJECTILE_VELOCITY_X_STAGE_FRAMES;
                mVelocityXStage = mVelocityXStage + 1;
                if (mVelocityYStage != 0) {
                    mVelocityXStage = MODEL_PROJECTILE_VELOCITY_X_STAGE_DONE;
                }
            }
        }
        if ((mUnk_90 & 1) == 0 && (mVelocityYStage < 1 || mVelocity.y != 0)) {
            u8 velocitySideY = mVelocityYStage & 1;
            mVelocity.y = mVelocity.y + gFirstKindVelocityYPerCall[velocitySideY];
            if (mVelocity.y == gFirstKindVelocityYLimits[velocitySideY]) {
                mVelocityYStage = mVelocityYStage + 1;
            }
        }
        if (mDirection != 0) {
            mRotation.mAngleX = mRotation.mAngleX - 0x800;
        } else {
            mRotation.mAngleX = mRotation.mAngleX + 0x800;
        }
        StartSoundIdUnlessRunning(SE_EMY_BOOMERANG, &mPos);
        UpdatePos();
        if (ApplyFirstKindContact() == 0) {
            if (IsBoundsOutsideEverySlotView(&mPos, &gFirstKindBoundsRect, mPosRectId) != 0 ||
                IsBoundsOutsideRectById(&mPos, &gFirstKindBoundsRect, mPosRectId) != 0) {
                RemoveFromPool();
            }
        }
    }
    return TRUE;
}

BOOL ModelProjectile::ApplyFirstKindContact() {
    Collider *collider = &gModelProjectileCollider;
    collider->mUnk_9c = 0;
    collider->ResetContactsKeepPrevBits();
    u16 colliderBits;
    s16 angle = mRotation.mAngleX;
    if (angle >= 0 && angle <= 0x4000) {
        colliderBits = collider->RecordContactsAtPosition(&mPos, &gFirstKindAngle0To4000Params, 0, 0);
    } else if (angle < -0x4000) {
        colliderBits = collider->RecordContactsAtPosition(&mPos, &gFirstKindAngleBelowMinus4000Params, 0, 0);
    } else if (angle > 0x4000) {
        colliderBits = collider->RecordContactsAtPosition(&mPos, &gFirstKindAngleAbove4000Params, 0, 0);
    } else {
        colliderBits = collider->RecordContactsAtPosition(&mPos, &gFirstKindAngleMinus4000To0Params, 0, 0);
    }
    if ((colliderBits & 1) != 0) {
        if (IsColliderOffViewTop(mPos.y, collider, collider->mContactSlot) != 0) {
            return FALSE;
        }
        SlotPlayer *object = GetContactSlotPlayer(collider);
        if (object != NULL) {
            if (!IsPlayerGiant(object)) {
                if (GetBlueShellSlideKind(object) != 1) {
                    object->TryTakeDamage(NULL, 0, 0x4000, 0);
                }
            }
        }
    }
    if (mUnk_8c == 0) {
        if ((colliderBits & 0x10) != 0) {
            if (collider->mUnk_9c != 0) {
                RemoveFromPool();
                return TRUE;
            }
        }
    }
    return FALSE;
}

ModelProjectile::ModelProjectile() {
    RemoveFromPool();
}

ModelProjectile::~ModelProjectile() {}

BOOL ModelProjectile::SetupWithDirection(s32 kind, Vector *startPos, s32 startValue, u8 direction, Vector *scale) {
    mKind = kind;
    mPos.x = startPos->x;
    mPos.y = startPos->y;
    mPos.z = startPos->z;
    mTimer = startValue;
    mDirection = direction;
    mPosRectId = GetContainingRectId(&mPos);
    if (scale == NULL) {
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
    } else {
        mScale.x = scale->x;
        mScale.y = scale->y;
        mScale.z = scale->z;
    }
    (this->*gKindSetupTable[mKind])();
    if (mKindModelIndex != -1) {
        if (gModelProjectilePool->mKindModels[mKindModelIndex] == NULL) {
            mPresent = 0;
            return FALSE;
        }
    }
    mPresent = 1;
    return TRUE;
}

BOOL ModelProjectile::SetupWithRotation(s32 kind, Vector *startPos, s32 startValue, s32 initValue, Vector *scale,
                                        Rotation *rotation) {
    mKind = kind;
    mPos.x = startPos->x;
    mPos.y = startPos->y;
    mPos.z = startPos->z;
    mTimer = startValue;
    mInitValue = initValue;
    mPosRectId = GetContainingRectId(&mPos);
    if (scale == NULL) {
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
    } else {
        mScale.x = scale->x;
        mScale.y = scale->y;
        mScale.z = scale->z;
    }
    if (rotation == NULL) {
        mRotation.mAngleX = 0;
        mRotation.mAngleY = 0;
        mRotation.mAngleZ = 0;
    } else {
        mRotation.mAngleX = rotation->mAngleX;
        mRotation.mAngleY = rotation->mAngleY;
        mRotation.mAngleZ = rotation->mAngleZ;
    }
    (this->*gKindSetupTable[mKind])();
    if (mKindModelIndex != -1) {
        if (gModelProjectilePool->mKindModels[mKindModelIndex] == NULL) {
            mPresent = 0;
            return FALSE;
        }
    }
    mPresent = 1;
    return TRUE;
}

void ModelProjectile::RemoveFromPool() {
    mPresent = 0;
    mOwnerSlot = -1;
    mCurrentFunc = 0;
    mDrawFunc = 0;
    mInitValue = 0;
}

void ModelProjectile::Draw() {
    if (mDrawFunc != 0) {
        (this->*mDrawFunc)();
    }
}

BOOL ModelProjectile::SetDrawFunc(ModelProjectileFn newFunc) {
    if (mDrawFunc != newFunc) {
        if (mDrawFunc != 0) {
            mDrawFuncStep = FUNC_STEP_EXIT;
            (this->*mDrawFunc)();
        }
        mDrawFunc = newFunc;
        mDrawFuncStep = FUNC_STEP_ENTER;
        (this->*mDrawFunc)();
    }
    return TRUE;
}

void ModelProjectile::Update() {
    if (mCurrentFunc != 0) {
        DecrementHalfwordUnlessZero(&mTimer);
        DecrementHalfwordUnlessZero(&mVelocityXTimer);
        (this->*mCurrentFunc)();
    }
}

BOOL ModelProjectile::SetCurrentFunc(ModelProjectileFn newFunc) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)();
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)();
    }
    return TRUE;
}

void ModelProjectile::UpdateVelocityY() {
    s32 velocityLimit = mVelocityYLimit;
    s32 velocityY = mVelocity.y;
    if (velocityY < velocityLimit) {
        s32 nextVelocityBelow = velocityY - mVelocityYPerCall;
        if (nextVelocityBelow <= velocityLimit) {
            velocityLimit = nextVelocityBelow;
        }
        mVelocity.y = velocityLimit;
        return;
    }
    if (velocityY > velocityLimit) {
        s32 nextVelocityAbove = velocityY + mVelocityYPerCall;
        if (nextVelocityAbove >= velocityLimit) {
            velocityLimit = nextVelocityAbove;
        }
        mVelocity.y = velocityLimit;
    }
}

void ModelProjectile::UpdatePos() {
    VEC_Add(GetVectorAsVec3(&mPos), &mVelocity, GetVectorAsVec3(&mPos));
}

KindModel::KindModel() {}

KindModel::~KindModel() {}

BOOL KindModel::TryCreateModel() {
    return TRUE;
}

void KindModel::DrawProjectileModel(ModelProjectile *projectile) {}

ModelProjectilePool::ModelProjectilePool() {
    gModelProjectilePool = this;
    s32 i = 0;
    for (; i < 5; i++) {
        mKindModels[i] = NULL;
    }
    mHeap = NULL;
}

ModelProjectilePool::~ModelProjectilePool() {
    gModelProjectilePool = NULL;
}

BOOL ModelProjectilePool::InitKindModels() {
    mHeap = CreateFrameHeap(0x50, gProcessHeap);
    s32 i = 0;
    KindModel **modelSlot;
    for (; i < 5; i++) {
        switch (i) {
            case 0:
                mKindModels[(u32) i] = new BoomerangKindModel();
                modelSlot = &mKindModels[(u32) i];
                break;
            case 1:
                mKindModels[(u32) i] = new IHanmmerKindModel();
                modelSlot = &mKindModels[(u32) i];
                break;
            case 2:
                mKindModels[(u32) i] = new ThirdKindModel();
                modelSlot = &mKindModels[(u32) i];
                break;
            case 3:
                mKindModels[(u32) i] = new FourthKindModel();
                modelSlot = &mKindModels[(u32) i];
                break;
            case 4:
                mKindModels[(u32) i] = new Bone0KindModel();
                modelSlot = &mKindModels[(u32) i];
                break;
            default:
                continue;
        }
        Heap *previousHeap = SetCurrentHeap(mHeap);
        s32 isModelReady = (*modelSlot)->TryCreateModel();
        SetCurrentHeap(previousHeap);
        if (isModelReady == 0) {
            delete *modelSlot;
            *modelSlot = NULL;
        }
    }
    AdjustHeap(mHeap);
    return TRUE;
}

BOOL ModelProjectilePool::AddWithDirection(s32 kind, Vector *startPos, s32 startValue, u8 direction, Vector *scale) {
    ModelProjectile *projectile = mModelProjectiles;
    s32 i = 0;
    for (; i < 32; i++) {
        if (projectile->mPresent == 0) {
            return projectile->SetupWithDirection(kind, startPos, startValue, direction, scale);
        }
        projectile++;
    }
    return FALSE;
}

BOOL ModelProjectilePool::AddWithRotation(s32 kind, Vector *startPos, s32 startValue, s32 initValue, Vector *scale,
                                          Rotation *rotation) {
    ModelProjectile *projectile = mModelProjectiles;
    s32 i = 0;
    for (; i < 32; i++) {
        if (projectile->mPresent == 0) {
            return projectile->SetupWithRotation(kind, startPos, startValue, initValue, scale, rotation);
        }
        projectile++;
    }
    return FALSE;
}

void ModelProjectilePool::DrawModelProjectiles() {
    s32 i = 0;
    ModelProjectile *projectile = mModelProjectiles;
    for (; i < 32; i++) {
        if (projectile->mPresent != 0) {
            projectile->Draw();
        }
        projectile++;
    }
}

void ModelProjectilePool::DrawWithKindModel(ModelProjectile *projectile) {
    mKindModels[projectile->mKindModelIndex]->DrawProjectileModel(projectile);
}

void ModelProjectilePool::UpdateModelProjectiles() {
    s32 i = 0;
    ModelProjectile *projectile = mModelProjectiles;
    for (; i < 32; i++) {
        if (projectile->mPresent != 0) {
            projectile->Update();
        }
        projectile++;
    }
}

void ModelProjectilePool::ReleaseKindModels() {
    s8 i = 0;
    KindModel **modelSlot = mKindModels;
    for (; i < 5; i++) {
        if (*modelSlot != NULL) {
            delete *modelSlot;
            *modelSlot = NULL;
        }
        modelSlot++;
    }
    DeleteHeap(mHeap);
    mHeap = NULL;
}

void InitKindModelsInPool(void) {
    gModelProjectilePool->InitKindModels();
}

void DrawModelProjectilePool(void) {
    gModelProjectilePool->DrawModelProjectiles();
}

void ModelProjectile::DrawWithKindModelInPool() {
    gModelProjectilePool->DrawWithKindModel(this);
}

void UpdateModelProjectilePool(void) {
    gModelProjectilePool->UpdateModelProjectiles();
}

BOOL AddModelProjectileWithDirection(s32 kind, Vector *startPos, s32 startValue, u8 direction, Vector *scale) {
    return gModelProjectilePool->AddWithDirection(kind, startPos, startValue, direction, scale);
}

void AddModelProjectileWithRotation(s32 kind, Vector *startPos, s32 startValue, s32 initValue, Vector *scale,
                                    Rotation *rotation) {
    gModelProjectilePool->AddWithRotation(kind, startPos, startValue, initValue, scale, rotation);
}

void ReleaseKindModelsInPool(void) {
    gModelProjectilePool->ReleaseKindModels();
}
