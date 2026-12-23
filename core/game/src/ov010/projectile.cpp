#include "ov010/model_projectile.h"
#include "main/smoothed_value.h"
#include "ov010/transient.h"
#include "types.h"
#include "ov010/common.h"
#include "ov010/projectile.h"
#include "deluxe.h"  // PORT
#include "ov011/file_table_slot_entry_tables.h"
#include "main/sound_requests.h"
#include "main/frame_counter.h"
#include "ov000/reactive_object.h"
#include "ov010/slot_player.h"
#include "main/common.h"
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
#include "ov010/goomba.h"
#include "ov010/frame_cycles.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_contact_find.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "ov010/koopa_troopa.h"
#include "main/save_blocks.h"
#include "ov000/collider.h"
#include "autoload_3/slot_and_material_texture_state.h"
#include "main/view_bounds_checks.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/tile_contact_tile_pairs.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

static inline Vec3 *GetVectorAsVec3(Vector *vector) {
    return vector;
}

static inline BOOL IsPlayerGiant(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

static inline BOOL IsEitherInvulnerableTimerSet(SlotPlayer *slotPlayer) {
    return slotPlayer->mInvulnerableTimer != 0 || slotPlayer->mSecondInvulnerableTimer != 0;
}

static inline BOOL IsPlayerTiny(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_TINY;
}

static inline BOOL IsInvincibleTimerRunning(SlotPlayer *slotPlayer) {
    return gInvincibleTimers[slotPlayer->mOwnerSlot] != 0;
}

s8 gProjectileCounts[4];  // PORT: 3 in the original, kind 3 counts in the unused byte behind it
ProjectilePool *gProjectilePool;
TileContact gProjectileContacts[16];
LineAttachment gProjectilePlacements[16];
Collider gProjectileCollider;
const s16 gProjectileDirectionAngles[2] = {0x4000, -16384};  // PORT: C++ linkage, as in the header
const s32 gSlotKindVelocityXs[2] = {0x3a00, -14848};  // PORT: C++ linkage, as in the header
const s32 gKindThreeVelocityXs[2] = {0x1d00, -7424};  // PORT: C++ linkage, as in the header
const s32 gDiagonalVelocityYs[2] = {0xb00, 0x500};  // PORT: C++ linkage, as in the header
const s32 gDiagonalVelocityXs[2] = {0xb00, 0xe00};  // PORT: C++ linkage, as in the header
const TileBoundsRecord gProjectileSideBounds = {0, 0x4000, 0x4000};  // PORT: C++ linkage, as in the header
const TileBoundsRecord gProjectileTopBounds = {0, 0, 0};  // PORT: C++ linkage, as in the header
const TileBoundsRecord gProjectileUndersideBounds = {0, 0, 0x8000};  // PORT: C++ linkage, as in the header
const BoundsRect gProjectileBoundsRect = {0, 0, 0x8000, 0x8000};  // PORT: C++ linkage, as in the header
const ColliderParams gSlotColliderParams = {0, 0, 0x3000, 0x3000, 7, 1, 0x373, 0, 0, SlotColliderCallback};  // PORT: C++ linkage, as in the header

ProjectilePool::ProjectilePool() {
    gProjectilePool = this;
    for (s32 i = 0; i < 3; i++) {
        gProjectileCounts[i] = 0;
    }
}

ProjectilePool::~ProjectilePool() {
    gProjectilePool = NULL;
}

BOOL ProjectilePool::NopAlwaysTrue() {
    return TRUE;
}

void ProjectilePool::DrawProjectiles() {
    PlaneVector scale;
    RotationCenter zeroRecord;
    zeroRecord.mCenterX = 0;
    zeroRecord.mCenterY = 0;
    s32 i = 0;
    Projectile *projectile = mProjectiles;
    for (; i < 16; i++) {
        if (projectile->mPresent != 0) {
            scale.mX = projectile->mScale.x;
            scale.mY = projectile->mScale.y;
            projectile->mEntryTable.AddCurrentRowMainOamEntries(
                projectile->mPos.x, projectile->mPos.y + 0x4000,
                (projectile->mTileDrawBits | (projectile->mDirection ^ 1)), deluxe_ball_colour(projectile->mKind), 3, &scale, 0, &zeroRecord, 0);
        }
        projectile++;
    }
}

void ProjectilePool::UpdateProjectiles() {
    s32 i = 0;
    Projectile *projectile = mProjectiles;
    for (; i < 16; i++) {
        if (projectile->mPresent != 0) {
            projectile->Update();
        }
        projectile++;
    }
}

void ProjectilePool::UpdateSlotKindsOrRemove() {
    s32 i = 0;
    Projectile *projectile = mProjectiles;
    for (; i < 16; i++) {
        if (projectile->mPresent != 0) {
            projectile->UpdateSlotKindOrRemove();
        }
        projectile++;
    }
}

BOOL ProjectilePool::AddProjectile(s8 kind, Vector *pos, u8 direction, Vector *unusedPos) {
    Projectile *projectile = mProjectiles;
    for (s32 i = 0; i < 16; i++) {
        if (projectile->mPresent == 0) {
            return projectile->SetupAtPosition(kind, pos, direction, unusedPos, i);
        }
        projectile++;
    }
    return FALSE;
}

BOOL NopAlwaysTrueBeforeLoadShape(void) {
    return TRUE;
}

BOOL ForwardToProjectilePoolNop(void) {
    return gProjectilePool->NopAlwaysTrue();
}

void DrawProjectilePool(void) {
    gProjectilePool->DrawProjectiles();
}

void UpdateProjectilePool(void) {
    gProjectilePool->UpdateProjectiles();
}

void UpdateSlotKindsOrRemoveInPool(void) {
    gProjectilePool->UpdateSlotKindsOrRemove();
}

BOOL AddProjectileToPool(s8 kind, Vector *pos, u8 direction, Vector *unusedPos) {
    return gProjectilePool->AddProjectile(kind, pos, direction, unusedPos);
}

BOOL AddSlotProjectile(s8 kind, Vector *pos, u8 direction) {
    if (gProjectileCounts[kind] >= 2) {
        return FALSE;
    }
    Vector unusedPos(0x1e99, 0x1e99, 0x1e99);
    return AddProjectileToPool(kind, pos, direction, &unusedPos);
}

BOOL AddDiagonalProjectile(Vector &pos, u8 direction, Vector *unusedPos) {
    if (gProjectileCounts[2] >= 12) {
        return FALSE;
    }
    return AddProjectileToPool(2, &pos, direction, unusedPos);
}

BOOL AddKindThreeProjectile(Vector &pos, u8 direction) {
    if (gProjectileCounts[2] >= 12) {
        return FALSE;
    }
    Vector unusedPos(0x1e99, 0x1e99, 0x1e99);
    return AddProjectileToPool(3, &pos, direction, &unusedPos);
}

Projectile::Projectile() {
    mPresent = 0;
    mKind = 0;
    mUnk_82 = -1;
    mCurrentFunc = 0;
}

Projectile::~Projectile() {}

void Projectile::UpdateVelocityY() {
    s32 clampedVelocity = mVelocityYLimit;
    s32 velocity = mVelocity.y;
    if (velocity < clampedVelocity) {
        s32 velocityMinusPerCall = velocity - mVelocityYPerCall;
        if (velocityMinusPerCall <= clampedVelocity) {
            clampedVelocity = velocityMinusPerCall;
        }
        mVelocity.y = clampedVelocity;
    } else if (velocity > clampedVelocity) {
        s32 velocityPlusPerCall = velocity + mVelocityYPerCall;
        if (velocityPlusPerCall >= clampedVelocity) {
            clampedVelocity = velocityPlusPerCall;
        }
        mVelocity.y = clampedVelocity;
    }
}

void Projectile::UpdateTileDrawBits(Vector *pos) {
    if ((GetTileValueAtFixedPos(pos->x, pos->y) & 0x3000) != 0) {
        mTileDrawBits = 0x10;
    } else {
        mTileDrawBits = 0;
    }
}

BOOL Projectile::SetupAtPosition(s8 kind, Vector *pos, u8 direction, Vector *unusedPos, u8 poolIndex) {
    mPresent = 1;
    mKind = kind;
    mPos.x = pos->x;
    mPos.y = pos->y;
    mPos.z = pos->z;
    mPrevPos.x = pos->x;
    mPrevPos.y = pos->y;
    mPrevPos.z = pos->z;
    mDirection = direction;
    mPosRectId = GetContainingRectId(&mPos);
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mEntryTable.SetupEntryTable(gProjectileTransientEntryTables, 0, 1, 0x1000, 0);
    mPoolIndex = poolIndex;
    UpdateTileDrawBits(&mPos);
    gProjectileCounts[mKind] = gProjectileCounts[mKind] + 1;
    if (mKind == 2) {
        SetupDiagonal();
    } else if (mKind == 3) {
        SetupKindThree();
    } else {
        SetupSlotKind();
    }
    gProjectileContacts[mPoolIndex].ResetBounds();
    return TRUE;
}

void Projectile::RemoveFromPool() {
    if (gProjectileCounts[mKind] != 0) {
        gProjectileCounts[mKind]--;
    }
    mPresent = 0;
    mKind = 0;
    mUnk_82 = -1;
    mCurrentFunc = 0;
}

void Projectile::Update() {
    mEntryTable.AdvanceEntryTable();
    if (mCurrentFunc != 0) {
        mPrevPos.x = mPos.x;
        mPrevPos.y = mPos.y;
        mPrevPos.z = mPos.z;
        (this->*mCurrentFunc)(0);
    }
}

BOOL Projectile::SetCurrentFunc(ProjectileFn func, s32 argument) {
    if (mCurrentFunc != func) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(argument);
        }
        mCurrentFunc = func;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(argument);
    }
    return TRUE;
}

BOOL Projectile::AdvanceSlotKind(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (IsBoundsOutsideEverySlotView(&mPos, &gProjectileBoundsRect, mPosRectId) != 0 ||
            IsBoundsOutsideRectById(&mPos, &gProjectileBoundsRect, mPosRectId) != 0) {
            RemoveFromPool();
            return TRUE;
        }
        TileContact *contact = &gProjectileContacts[mPoolIndex];
        LineAttachment *placement = &gProjectilePlacements[mPoolIndex];
        VEC_Add(GetVectorAsVec3(&mPos), &mVelocity, GetVectorAsVec3(&mPos));
        UpdateVelocityY();
        contact->ResetResult();
        gProjectilePlacements[mPoolIndex].SetLine(NULL);
        contact->SetupFromPointers(&mPos, &mVelocity, &mKind, &gProjectileTopBounds, &gProjectileUndersideBounds,
                                   &gProjectileSideBounds, placement, 0);
        UpdateTileDrawBits(&mPos);
        if (AddCrossingRippleAndEmitters(mPos, &mPrevPos, 1, 1) == 2) {
            StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
            CreateEmittersAndRemove();
            return TRUE;
        }
        u32 contactBits = contact->mContactFlags;
        if ((contactBits & 0xff7f) != 0) {
            if ((contactBits & 0xe03f) != 0) {
                StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
                CreateEmittersAndRemove();
                return TRUE;
            }
            if ((contactBits & TILE_CONTACT_TOP_MASK) != 0 &&
                ((contactBits & TILE_CONTACT_FLAG_LINE_FOUND) == 0 ||
                 gProjectilePlacements[mPoolIndex].GetLineBits(0x200) == 0)) {
                if (contact->GetBestTileType() != 0x3000) {
                    BOOL slopeClass = contact->GetSlopeClass();
                    u8 slopeSide = contact->GetSlopeSide();
                    if (contact->GetSlopeAngle(mDirection) >= 0x2d16) {
                        StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
                        CreateEmittersAndRemove();
                        return TRUE;
                    }
                    SetVelocityFromSlope(slopeClass, slopeSide);
                }
            } else {
                StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
                CreateEmittersAndRemove();
                return TRUE;
            }
        }
        if (TryContactForSlot() != 0 ||
            (placement->GetLineOrFoundLine() != NULL &&
             (u16) (placement->GetLineOrFoundLine()->mLineFlags & POINT_LINE_FLAG_SLOPED) != 0)) {
            if ((u16) (gProjectileCollider.mContactCategoryBits & 1) != 0) {
                Collider *collider = (Collider *) &gProjectileCollider;
                SlotPlayer *hitObject = GetContactSlotPlayer(collider);
                SlotPlayer *hitObjectForSlot = GetContactSlotPlayer(collider);
                if (IsColliderOffViewTop(mPos.y, collider, hitObjectForSlot->mOwnerSlot) == 0) {
                    if (IsPlayerGiant(hitObject) || (hitObject->mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) != 0) {
                        StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
                    }
                    CreateEmittersAndRemove();
                    return TRUE;
                }
            } else {
                CreateEmittersAndRemove();
                return TRUE;
            }
        }
        mTrailFrames = mTrailFrames + 1;
        if (mTrailFrames > 2) {
            mTrailFrames = 0;
            if (deluxe_ball_colour(mKind) == 0) AddTransientToPool(0x12, &mPos, 0, 0, 0, mTileDrawBits);  // PORT: no sparks from ice
        }
    }
    return TRUE;
}

void Projectile::SetupSlotKind() {
    if (IsSolidOrInsideAnyBounds(mPos.x, mPos.y) != 0) {
        StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
        CreateEmittersAndRemove();
        return;
    }
    UpdateTileDrawBits(&mPos);
    mRotation.mAngleY = gProjectileDirectionAngles[mDirection];
    mVelocity.x = gSlotKindVelocityXs[mDirection];
    mVelocity.y = -0x3000;
    mVelocity.z = 0;
    mVelocityYPerCall = -0x700;
    mVelocityYLimit = -0x4000;
    SetCurrentFunc(&Projectile::AdvanceSlotKind, 0);
}

void Projectile::CreateEmittersAndRemove() {
    CreateEmitterAt(0xac, &mPos);
    CreateEmitterAt(0xad, &mPos);
    RemoveFromPool();
}

void Projectile::SetVelocityFromSlope(s32 slopeClass, u8 slopeSide) {
    s32 sideIndex = 0;
    if (mDirection == slopeSide) {
        sideIndex = 1;
    }
    mVelocity.x = gSignByDirection[mDirection] * gSlopeVelocityXs[slopeClass][sideIndex];
    mVelocity.y = gSlopeVelocityYs[slopeClass][sideIndex];
    mVelocity.z = 0;
}

void Projectile::SetKindThreeVelocityFromSlope(s32 slopeClass, u8 slopeSide) {
    s32 sideIndex = 0;
    if (mDirection == slopeSide) {
        sideIndex = 1;
    }
    mVelocity.x = gSignByDirection[mDirection] * gKindThreeSlopeVelocityXs[slopeClass][sideIndex];
    mVelocity.y = gKindThreeSlopeVelocityYs[slopeClass][sideIndex];
    mVelocity.z = 0;
}

void SlotColliderCallback(Collider *self, Collider *other) {
    if ((u16) (other->mParams.mSecondCategoryMask & 2) == 0) {
        return;
    }
    ReactiveObject *selfOwner = (ReactiveObject *) self->mOwner;
    ReactiveObject *otherOwner = (ReactiveObject *) other->mOwner;
    self->mDisabledBits = self->mDisabledBits | COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
    if (otherOwner->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        if ((otherOwner->mPendingReactions & PENDING_REACTION_PROJECTILE) != 0) {
            return;
        }
        otherOwner->mContactSide = (selfOwner->mVelocity.x & 0x80000000) >> 31;
        if (otherOwner->mBehaviorState != BEHAVIOR_STATE_BEING_CARRIED) {
            otherOwner->SetOwnerSlot(selfOwner->mOwnerSlot);
        }
        otherOwner->mPendingReactions = otherOwner->mPendingReactions | PENDING_REACTION_PROJECTILE;
    } else if (otherOwner->mGroup == 1) {
        s8 otherSlot = otherOwner->mOwnerSlot;
        if (IsColliderOffViewTop(selfOwner->mPos.y, self, otherSlot) != 0) {
            return;
        }
        if (otherSlot == selfOwner->mOwnerSlot) {
            self->mContactCategoryBits = self->mContactCategoryBits & ~1;
            return;
        }
        SlotPlayer *slotObject = GetObjectBySlot(otherSlot);
        if (IsEitherInvulnerableTimerSet(slotObject)) {
            self->mContactCategoryBits = self->mContactCategoryBits & ~1;
            return;
        }
        if (IsPlayerTiny(slotObject)) {
            slotObject->TryTakeDamage(NULL, 0, 0x4000, 0);
            return;
        }
        if ((slotObject->mActionFlags & PLAYER_FLAG_HEAVY_KNOCK_BACK) != 0) {
            return;
        }
        if (IsPlayerGiant(slotObject)) {
            return;
        }
        if (IsInvincibleTimerRunning(slotObject)) {
            return;
        }
        if ((slotObject->mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) != 0) {
            return;
        }
        PlaneVector horizontalVector;
        horizontalVector.mX = gSignByDirection[(u8) ((u32) (selfOwner->mVelocity.x & 0x80000000) >> 31)] * 0x1600;
        horizontalVector.mY = 0;
        slotObject->TryKnockBackLight(&horizontalVector);
    }
}

BOOL Projectile::TryContactForSlot() {
    SlotPlayer *slotObject = GetObjectBySlot(mKind);
    Collider *collider = &gProjectileCollider;
    gSceneDriver->mVelocity.x = mVelocity.x;
    gSceneDriver->SetOwnerSlot(mKind);
    collider->ResetContactsKeepPrevBits();
    collider->RecordContactsAtPosition(&mPos, &gSlotColliderParams, slotObject->mCollider.mDepthFilter, 0);
    if ((u16) (collider->mContactCategoryBits & 0x331) != 0) {
        if ((u8) (collider->mSecondMismatchBits & COLLIDER_SECOND_MISMATCH_FIRST_BIT) != 0) {
            StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
        }
        return TRUE;
    }
    return FALSE;
}

void Projectile::SetupDiagonal() {
    PlaneVector screenPos;
    u8 direction = mDirection;
    u8 flipX = direction & 1;
    u8 flipY = (direction & 2) >> 1;
    mRotation.mAngleY = gProjectileDirectionAngles[direction & 1];
    s32 offCenter = 0;
    u32 pixelRow;
    pixelRow = mPos.y >> 12;
    gNearestFinder(mPos.x >> 12, pixelRow, &screenPos.mX, &screenPos.mY);
    if (screenPos.mX <= -0x50 || screenPos.mX >= 0x50) {
        offCenter = 1;
    }
    mVelocity.x = gDiagonalVelocityXs[offCenter];
    mVelocity.y = gDiagonalVelocityYs[offCenter];
    if (flipX != 0) {
        mVelocity.x = -mVelocity.x;
    }
    if (flipY != 0) {
        mVelocity.y = -mVelocity.y;
    }
    mVelocity.z = 0;
    mVelocityYPerCall = 0;
    mVelocityYLimit = 0;
    SetCurrentFunc(&Projectile::AdvanceDiagonal, 0);
}

BOOL Projectile::AdvanceDiagonal(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (IsBoundsOutsideEverySlotView(&mPos, &gProjectileBoundsRect, mPosRectId) != 0 ||
            IsBoundsOutsideRectById(&mPos, &gProjectileBoundsRect, mPosRectId) != 0) {
            RemoveFromPool();
            return TRUE;
        }
        VEC_Add(GetVectorAsVec3(&mPos), &mVelocity, GetVectorAsVec3(&mPos));
        if (AddCrossingRippleAndEmitters(mPos, &mPrevPos, 1, 1) == 2) {
            StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
            CreateEmittersAndRemove();
            return TRUE;
        }
        if (IsOverlappingObject() != 0) {
            Collider *collider = &gProjectileCollider;
            SlotPlayer *hitObject = GetContactSlotPlayer(collider);
            SlotPlayer *hitObjectForSlot = GetContactSlotPlayer(collider);
            s32 hitSlot = hitObjectForSlot->mOwnerSlot;
            if (!IsEitherInvulnerableTimerSet(hitObject)) {
                if (IsColliderOffViewTop(mPos.y, collider, hitSlot) == 0) {
                    if (IsPlayerGiant(hitObject) || (hitObject->mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) != 0) {
                        StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
                        CreateEmittersAndRemove();
                    } else {
                        hitObject->TryTakeDamage(NULL, 0, 0x4000, 0);
                    }
                    return TRUE;
                }
            }
        }
    }
    return TRUE;
}

BOOL Projectile::IsOverlappingObject() {
    gProjectileCollider.ResetContactsKeepPrevBits();
    gProjectileCollider.RecordContactsAtPosition(&mPos, &gOverlapColliderParams, 0, 0);
    return (u16) (gProjectileCollider.mContactCategoryBits & 1) != 0;
}

void Projectile::SetupKindThree() {
    mRotation.mAngleY = gProjectileDirectionAngles[mDirection];
    mVelocity.x = gKindThreeVelocityXs[mDirection];
    mVelocity.y = -0x1800;
    mVelocity.z = 0;
    mVelocityYPerCall = -0x700;
    mVelocityYLimit = -0x4000;
    SetCurrentFunc(&Projectile::AdvanceKindThree, 0);
}

const ColliderParams gOverlapColliderParams = {0, 0, 0x3000, 0x3000, 4, 0, 3, 0, 0, NULL};  // PORT: C++ linkage, as in the header
const s32 gSlopeVelocityXs[5][2] = {  // PORT: C++ linkage, as in the header
    {0x3a00, 0x3a00}, {0x3800, 0x3a00}, {0x3800, 0x3a00}, {0x3300, 0x3a00}, {0x3100, 0x3a00}};
const s32 gKindThreeSlopeVelocityXs[5][2] = {  // PORT: C++ linkage, as in the header
    {0x2a00, 0x2a00}, {0x2800, 0x2a00}, {0x2800, 0x2a00}, {0x2300, 0x2a00}, {0x2100, 0x2a00}};
const s32 gKindThreeSlopeVelocityYs[5][2] = {  // PORT: C++ linkage, as in the header
    {0x3000, 0x3000}, {0x4c00, 0x2000}, {0x4c00, 0x2000}, {0x6800, 0x1000}, {0x9400, 0x800}};
const s32 gSlopeVelocityYs[5][2] = {  // PORT: C++ linkage, as in the header
    {0x4000, 0x4000}, {0x5c00, 0x3000}, {0x5c00, 0x3000}, {0x7800, 0x2000}, {0xa400, 0x1000}};

BOOL Projectile::AdvanceKindThree(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (IsBoundsOutsideEverySlotView(&mPos, &gProjectileBoundsRect, mPosRectId) != 0 ||
            IsBoundsOutsideRectById(&mPos, &gProjectileBoundsRect, mPosRectId) != 0) {
            RemoveFromPool();
            return TRUE;
        }
        TileContact *contact = &gProjectileContacts[mPoolIndex];
        VEC_Add(GetVectorAsVec3(&mPos), &mVelocity, GetVectorAsVec3(&mPos));
        UpdateVelocityY();
        contact->ResetResult();
        gProjectilePlacements[mPoolIndex].SetLine(NULL);
        contact->SetupFromPointers(&mPos, &mVelocity, &mKind, &gProjectileTopBounds, &gProjectileUndersideBounds,
                                   &gProjectileSideBounds, &gProjectilePlacements[mPoolIndex], 0);
        if (AddCrossingRippleAndEmitters(mPos, &mPrevPos, 1, 1) == 2) {
            StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
            CreateEmittersAndRemove();
            return TRUE;
        }
        u32 contactBits = contact->mContactFlags;
        if ((contactBits & 0xff7f) != 0) {
            if ((contactBits & 0xe03f) != 0) {
                StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
                CreateEmittersAndRemove();
                return TRUE;
            }
            if ((contactBits & TILE_CONTACT_TOP_MASK) != 0) {
                if (contact->GetBestTileType() != 0x3000) {
                    BOOL slopeClass = contact->GetSlopeClass();
                    u8 slopeSide = contact->GetSlopeSide();
                    if (contact->GetSlopeAngle(mDirection) >= 0x2d16) {
                        StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
                        CreateEmittersAndRemove();
                        return TRUE;
                    }
                    SetKindThreeVelocityFromSlope(slopeClass, slopeSide);
                }
            }
        }
        if (IsOverlappingObject() != 0) {
            Collider *collider = &gProjectileCollider;
            SlotPlayer *hitObject = GetContactSlotPlayer(collider);
            SlotPlayer *hitObjectForSlot = GetContactSlotPlayer(collider);
            s32 hitSlot = hitObjectForSlot->mOwnerSlot;
            if (!IsEitherInvulnerableTimerSet(hitObject)) {
                if (IsColliderOffViewTop(mPos.y, collider, hitSlot) == 0) {
                    if (IsPlayerGiant(hitObject) || (hitObject->mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) != 0) {
                        StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
                    } else {
                        hitObject->TryTakeDamage(NULL, 0, 0x4000, 0);
                    }
                    CreateEmittersAndRemove();
                    return TRUE;
                }
            }
        }
    }
    return TRUE;
}

void Projectile::UpdateSlotKindOrRemove() {
    if ((u8) mKind <= 1) {
        Update();
    } else {
        CreateEmittersAndRemove();
    }
}
