#include "coop.h"  // PORT: coop
#include "ov010/content_object.h"
#include "fixed12.h"
#include "ov010/content_block.h"
#include "ov010/content_object_value_tables.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"
#include "types.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_contact_find.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "main/sound_requests.h"
#include "ov010/slot_player.h"
#include "main/common.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov011/file_table_slot_entry_tables.h"
#include "ov010/bumping_block.h"
#include "ov010/scrolling_quad_grid.h"
#include "ov010/coin.h"
#include "ov010/cross_watcher.h"
#include "main/display_and_geometry_init.h"
#include "main/main_oam_entries.h"
#include "main/rect_records.h"
#include "main/course_entries.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov010/common.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

// mMovementKind: 1 makes the block orbit instead of bumping up.
#define CONTENT_BLOCK_MOVEMENT_ORBIT 1

// mStrikeKind: 3 starts the block in its bump-down function only when gContentKindFlags[mContentKind] is nonzero;
// it also sets mBumpDisabled.
#define CONTENT_BLOCK_STRIKE_KIND_BUMP_DOWN 3

// mFirstTimer: frames before the block gives its next coin.
#define CONTENT_BLOCK_HIT_INTERVAL_FRAMES 8

const s32 gContentBlockTripleObjectY[2] = {0x10000, -0x10000};
const s32 gContentBlockObjectSideXByFacing[2] = {0, -0xc000};
const s32 gContentBlockContentSideXByFacing[2] = {0x6000, -0x6000};
const s32 gContentBlockTripleSoundObjectY[2] = {0x18000, -0xc000};
ProcessKindRecord gContentBlockRecord = {{CreateContentBlock, 0xf0, 0x2b}, 0};
const s32 gContentBlockTripleEmitterY[2] = {0x18000, -0x8000};
const TileBoundsRecord gContentBlockTopBounds = {0x80000000, 0, 0};
const TileBoundsRecord gContentBlockUndersideBounds = {0x90080000, 0, 0x10000};
const s32 gContentBlockOrbitCenterXByFacing[2] = {0x20000, -0x20000};
const s32 gContentBlockTripleSoundEmitterY[2] = {0x1a000, -0xa000};
const u16 gContentBlockTileValueByTileIndex[10] = {1, 2, 0, 0, 1, 1, 3, 5, 0x11, 0};
u8 gContentKindFlags[32] = {1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1,
                            0, 0, 0, 0, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0, 1, 0};
const ColliderParams gContentBlockColliderParams = {0, 0x8000, 0x9000, 0x9000, 4,
                                                    0, 0x2d0,  0,      0,      StrikeObjectTouchingBlock};
ContentBlockFn gBumpUpFuncEntry = &ContentBlock::AdvanceBumpUp;
ContentBlockFn gBumpDownFuncEntry = &ContentBlock::AdvanceBumpDown;
ContentBlockFn gUnreadIncrementStepOnceFuncEntry = &ContentBlock::AdvanceIncrementStepOnce;
ContentBlockFn gOrbitFuncEntry = &ContentBlock::AdvanceOrbit;
const s32 gContentBlockEntryIndexByBlockKind[9] = {0, 5, 0, 0, 0, 0, 0, 0, 4};

Process *CreateContentBlock(void) {
    return new ContentBlock();
}

void StrikeObjectTouchingBlock(Collider *blockCollider, Collider *touchingCollider) {
    ReactiveObject *touchingObject = (ReactiveObject *) touchingCollider->mOwner;
    ReactiveObject *block = (ReactiveObject *) blockCollider->mOwner;
    if (touchingObject->mGroup != WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        return;
    }
    if (touchingObject->mBehaviorState == BEHAVIOR_STATE_BEING_CARRIED) {
        return;
    }
    if (touchingObject->mKindNumber == PROCESS_KIND_CONTENT_BLOCK) {
        return;
    }
    s32 halfOverlapRow = touchingObject->mCollider.mHalfOverlapRows[4];
    s32 halfOverlapColumn = touchingObject->mCollider.mHalfOverlapColumns[4];
    if (halfOverlapRow < 0) {
        return;
    }
    s32 absDoubledColumnOverlap = halfOverlapColumn << 1;
    if (absDoubledColumnOverlap < 0) {
        absDoubledColumnOverlap = -absDoubledColumnOverlap;
    }
    if (absDoubledColumnOverlap < 0x4000) {
        return;
    }
    if (touchingObject->mHazardTimer != 0) {
        return;
    }
    u16 touchingFlags = touchingObject->mFlags;
    if (touchingFlags & 1) {
        touchingObject->mFlags = touchingFlags & ~1;
        u8 chainCount = block->mChainCount;
        if (touchingObject->mScoreKind != REACTIVE_OBJECT_SCORE_KIND_NO_SCORE) {
            if (touchingObject->mScoreKind == 0) {
                block->AddScoreAtOffsetUnlessTwoSlots(chainCount, 0, 0x18000, 0);
            } else {
                block->AddScoreAtOffset(chainCount, 0, 0x18000, 0);
            }
        }
        if (chainCount < 8) {
            chainCount++;
        }
        block->mChainCount = chainCount;
    }
    touchingObject->mHazardTimer = 8;
    touchingObject->SetOwnerSlot(block->mOwnerSlot);
    touchingObject->mPendingReactions |= PENDING_REACTION_HAZARD;
    touchingObject->mHazardSide = block->IsRightOfOther(touchingObject);
}

BOOL ContentBlock::SetCurrentFunc(ContentBlockFn *newFunc) {
    if (mCurrentFuncEntry != newFunc) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->**mCurrentFuncEntry)();
        }
        mCurrentFuncEntry = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->**mCurrentFuncEntry)();
    }
    return TRUE;
}

void ContentBlock::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gBumpUpFuncEntry);
    }
    (this->**mCurrentFuncEntry)();
}

BOOL ContentBlock::CreateContentAndJumpOrKnockSlots() {
    if (mContactKind == 1 && mFirstTimer == 0 && mContentKind == CONTENT_COIN_PER_HIT && mIsContentDeferred == 0) {
        s32 strikerSlot = 0;
        s8 candidateSlot = mStrikerSlots[0];
        if (candidateSlot != -1) {
            strikerSlot = candidateSlot;
        }
        candidateSlot = mStrikerSlots[1];
        if (candidateSlot != -1) {
            strikerSlot = candidateSlot;
        }
        if (!CreateContentForSlotOrDefer(strikerSlot)) {
            StartSoundId(SE_OBJ_GET_COIN, &mPos);
            mFirstTimer = CONTENT_BLOCK_HIT_INTERVAL_FRAMES;
            if (mVelocity.y < 0) {
                mVelocity.y = -mVelocity.y;
            }
        }
    }
    if (mBumpKind == 2) {
        JumpContactSlots();
    } else {
        KnockBackContactSlots();
    }
    return FALSE;
}

BOOL ContentBlock::TryCreateContentObject() {
    u32 contentParams = mCreationParam & 0xf0ffff7f;
    Vector position(mPos);
    if (coop_rules_slots() == 2 && mContentStruck != 0) {
        u32 contentKind = contentParams & 0x1f;
        if (contentKind == CONTENT_PROJECTILE || contentKind == CONTENT_BLUE_SHELL || contentKind == CONTENT_MUSHROOM) {
            if (contentKind == CONTENT_MUSHROOM) {
                s8 creatorPower = GetObjectBySlot((contentParams >> 16) & 3)->mPower;
                if (creatorPower == 1 || creatorPower == SLOT_PLAYER_STATE_POWER_BLUE_SHELL ||
                    creatorPower == SLOT_PLAYER_STATE_POWER_PROJECTILE) {
                    return FALSE;
                }
            } else {
                return FALSE;
            }
        }
    }
    if (mHasTopContact != 0) {
        CreateWithStartValues(PROCESS_KIND_CONTENT_OBJECT, (contentParams & 0x8003001f) | 0x30001000, &position, NULL,
                              NULL, NULL);
    } else {
        CreateWithStartValues(PROCESS_KIND_CONTENT_OBJECT, contentParams, &position, NULL, NULL, NULL);
    }
    return TRUE;
}

BOOL ContentBlock::CreateContentForSlotOrDefer(u16 slot) {
    u32 tileInfo = AddStrikeAtTile(mCreationPos.x, mCreationPos.y);
    if (tileInfo != 0) {
        s32 tileValue = tileInfo & 0xff;
        if (tileValue >= 10) {
            mIsContentDeferred = 1;
            return TRUE;
        }
    }
    u32 contentParams = mCreationParam & ~0x30000;
    Vector position(mPos);
    CreateWithStartValues(PROCESS_KIND_CONTENT_OBJECT, contentParams | (slot << 16), &position, NULL, NULL, NULL);
    return FALSE;
}

void ContentBlock::CreateTripleEmittersAndObject() {
    Vector objectPos(mPos);
    Vector emitterPos(mPos);
    u8 rowIndex = mStrikeKind - 2;
    if ((s8) rowIndex < 0) {
        mStrikeKind = 1;
    }
    emitterPos.y += gContentBlockTripleEmitterY[rowIndex];
    CreateEmitterAt(0x76, &emitterPos);
    CreateEmitterAt(0x77, &emitterPos);
    CreateEmitterAt(0x78, &emitterPos);
    objectPos.y += gContentBlockTripleObjectY[rowIndex];
    CreateObjectByKind(0x21, 0, &objectPos);
}

void ContentBlock::NopContentBlock() {}

void ContentBlock::UpdateContentCreation() {
    if (mContentRemaining == 0) {
        return;
    }
    Vector position(mCreationPos);
    Coin *createdObject = (Coin *) CreateWithStartValues(PROCESS_KIND_COIN, ((mContentRemaining - 1) << 4) | 7,
                                                         &position, NULL, NULL, NULL);
    if (createdObject != NULL) {
        createdObject->SetCreatorId(mId);
    }
    mContentRemaining--;
}

void ContentBlock::CreateTripleEmittersObjectAndSound() {
    Vector objectPos(mPos);
    Vector emitterPos(mPos);
    u8 rowIndex = mStrikeKind - 2;
    if ((s8) rowIndex < 0) {
        mStrikeKind = 1;
    }
    emitterPos.y += gContentBlockTripleSoundEmitterY[rowIndex];
    CreateEmitterAt(0x76, &emitterPos);
    CreateEmitterAt(0x77, &emitterPos);
    CreateEmitterAt(0x78, &emitterPos);
    objectPos.y += gContentBlockTripleSoundObjectY[rowIndex];
    CreateObjectByKind(0x26, 0, &objectPos);
    StartSoundIdStacked(SE_EMY_TERESA, &mPos);
}

void ContentBlock::CreateContentToFacingSide() {
    u32 contentParams = mCreationParam & 0x80ffff7f;
    Vector position(mPos);
    position.x += gContentBlockContentSideXByFacing[mFacing];
    position.y += 0xc000;
    CreateWithStartValues(PROCESS_KIND_CONTENT_OBJECT, contentParams | 0x40000000, &position, NULL, NULL, NULL);
    StartSoundIdStacked(SE_EMY_TERESA, &mPos);
}

void ContentBlock::CreateObjectToFacingSide() {
    Vector position;
    s32 blockHorizontal = mPos.x;
    position.x = blockHorizontal;
    position.y = mPos.y;
    position.z = mPos.z;
    position.x = blockHorizontal + gContentBlockObjectSideXByFacing[mFacing];
    position.y += 0x1c000;
    CreateWithStartValues(PROCESS_KIND_COIN, mFacing << 28 | 10, &position, NULL, NULL, NULL);
}

void ContentBlock::FinishBump() {
    s32 tileIndex = mBlockKind;
    if (tileIndex == 1) {
        s32 contentKind = mContentKind;
        if (contentKind == CONTENT_NONE) {
            if (mCreatedGlobalTimerId != gGlobalTimerId) {
                tileIndex = 7;
            }
        }
        if (contentKind == CONTENT_COIN_PER_HIT) {
            if (mIsContentDeferred != 0) {
                u32 params = mCreationParam & 0xf0ffff60;
                Vector position(mPos);
                CreateWithStartValues(PROCESS_KIND_CONTENT_OBJECT, params | 8, &position, NULL, NULL, NULL);
            }
            mContentKind = CONTENT_NONE;
            tileIndex = 6;
        } else if (contentKind == CONTENT_COIN) {
            mContentKind = CONTENT_NONE;
            tileIndex = 0;
        } else if (contentKind != CONTENT_NONE) {
            tileIndex = 0;
        }
        if (mIsFirstTileForced != 0) {
            tileIndex = 0;
        }
    }
    if (mBlockKind == 8) {
        tileIndex = 0;
    }
    gTileMapView->WriteTileValueFromTable((mPos.x - 0x8000) >> 12, -((mPos.y + 0x10000) >> 12),
                                          gContentBlockTileValueByTileIndex[tileIndex], mStrikeTileValue);
    s32 currentContentKind = mContentKind;
    if (currentContentKind == CONTENT_NONE) {
        return;
    }
    if (currentContentKind == CONTENT_TRANSIENT_ONLY) {
        this->AddTransientAtOffsetToPool(0, 0x20000, 4);
        return;
    }
    if (currentContentKind == CONTENT_ENTRY) {
        SetCurrentSlotValuesAndFlatItem(1);
        return;
    }
    if (currentContentKind == CONTENT_TRIPLE_EMITTERS) {
        CreateTripleEmittersAndObject();
        StartSoundId(SE_OBJ_ITEM_APPEAR, &mPos);
        return;
    }
    if (currentContentKind == CONTENT_TRIPLE_EMITTERS_WITH_SOUND) {
        CreateTripleEmittersObjectAndSound();
        return;
    }
    if (currentContentKind == CONTENT_COIN) {
        return;
    }
    if (!TryCreateContentObject()) {
        return;
    }
    if (mContentKind == CONTENT_GROW_TILE_TRAIL) {
        return;
    }
    if (mContentKind == CONTENT_GIANT) {
        StartSoundId(SE_OBJ_HUGE_KINO_APP, &mPos);
        return;
    }
    StartSoundId(SE_OBJ_ITEM_APPEAR, &mPos);
}

BOOL ContentBlock::AdvanceBumpUp() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocity.y = 0x2000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        mVelocity.y = mVelocity.y - 0x480;
        if (mVelocity.y <= -0x2000) {
            mVelocity.y = -0x2000;
        }
        if (mVelocity.y > 0) {
            mBumpScale.mX = mBumpScale.mX + 0xe0;
            if (mBumpScale.mX >= BUMPING_BLOCK_BUMP_SCALE_MAX) {
                mBumpScale.mX = BUMPING_BLOCK_BUMP_SCALE_MAX;
            }
        } else {
            mBumpActive = 0;
            mBumpScale.mX = mBumpScale.mX - 0xe0;
            if (mBumpScale.mX <= BUMPING_BLOCK_BUMP_SCALE_MIN) {
                mBumpScale.mX = BUMPING_BLOCK_BUMP_SCALE_MIN;
            }
        }
        mBumpScale.mY = mBumpScale.mX;
        this->AdvancePosByVelocity();
        CreateContentAndJumpOrKnockSlots();
        mMainTileContact.RefreshContactFlags(0);
        mPos.x = mCreationPos.x + 0x8000;
        if (mHomePosY >= mPos.y) {
            mPos.y = mHomePosY;
            mBumpScale.mX = BUMPING_BLOCK_BUMP_SCALE_MIN;
            mBumpScale.mY = BUMPING_BLOCK_BUMP_SCALE_MIN;
            FinishBump();
            this->RequestEnd();
        }
    }
    return TRUE;
}

BOOL ContentBlock::AdvanceBumpDown() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocity.y = -0x2000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mHasTopContact = 0;
    } else if (step != FUNC_STEP_EXIT) {
        mVelocity.y = mVelocity.y + 0x480;
        if (mVelocity.y >= 0x2000) {
            mVelocity.y = 0x2000;
        }
        if (mVelocity.y < 0) {
            mBumpScale.mX = mBumpScale.mX + 0xe0;
            if (mBumpScale.mX >= BUMPING_BLOCK_BUMP_SCALE_MAX) {
                mBumpScale.mX = BUMPING_BLOCK_BUMP_SCALE_MAX;
            }
        } else {
            mBumpActive = 0;
            mBumpScale.mX = mBumpScale.mX - 0xe0;
            if (mBumpScale.mX <= BUMPING_BLOCK_BUMP_SCALE_MIN) {
                mBumpScale.mX = BUMPING_BLOCK_BUMP_SCALE_MIN;
            }
        }
        mBumpScale.mY = mBumpScale.mX;
        this->AdvancePosByVelocity();
        CreateContentAndJumpOrKnockSlots();
        mPos.x = mCreationPos.x + 0x8000;
        u8 isHome = 0;
        if (mHomePosY <= mPos.y) {
            mPos.y = mHomePosY;
            mBumpScale.mX = BUMPING_BLOCK_BUMP_SCALE_MIN;
            mBumpScale.mY = BUMPING_BLOCK_BUMP_SCALE_MIN;
            FinishBump();
            this->RequestEnd();
            isHome = 1;
        }
        if (isHome == 0) {
            if (mMainTileContact.RefreshTopContactFlags(0) != 0) {
                mHasTopContact = 1;
            }
        }
    }
    return TRUE;
}

BOOL ContentBlock::AdvanceIncrementStepOnce() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    }
    return TRUE;
}

void ContentBlock::RefreshOrbitAngleAndPos() {
    if (mFacing != FACING_RIGHT) {
        mOrbitAngle = mOrbitSweep;
        mDrawRotation = -mOrbitSweep;
    } else {
        mOrbitAngle = -0x8000 - mOrbitSweep;
        mDrawRotation = mOrbitSweep;
    }
    s32 tableIndex = mOrbitAngle >> 4;
    mPos.x = mOrbitCenter.mX + MUL_FIXED12_ROUNDED(FX_SinCosTable_[tableIndex * 2 + 1], 0x20000);
    mPos.y = mOrbitCenter.mY + MUL_FIXED12_ROUNDED(FX_SinCosTable_[tableIndex * 2], 0x20000);
}

BOOL ContentBlock::AdvanceOrbit() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mOrbitCenter.mX = mPos.x + gContentBlockOrbitCenterXByFacing[mFacing];
        mOrbitCenter.mY = mPos.y;
        mOrbitAngle = 0;
        mOrbitSweep = 0;
        mIsOrbitReturning = 0;
        RefreshOrbitAngleAndPos();
        mBumpActive = 0;
        mIsContentCreated = 0;
    } else if (step != FUNC_STEP_EXIT) {
        CreateContentAndJumpOrKnockSlots();
        if (mIsOrbitReturning == 0) {
            mOrbitSweep = mOrbitSweep + 0x300;
            if (mOrbitSweep >= 0x1000 && mIsContentCreated == 0) {
                mIsContentCreated = 1;
                if (mContentKind == 0) {
                    CreateContentToFacingSide();
                } else {
                    CreateObjectToFacingSide();
                }
            }
            if (mOrbitSweep >= 0x1800) {
                mOrbitSweep = 0x1800;
                mIsOrbitReturning = mIsOrbitReturning + 1;
            }
        } else {
            mOrbitSweep = mOrbitSweep - 0x300;
            if (mOrbitSweep < 0) {
                mOrbitSweep = 0;
                gTileMapView->WriteTileValueFromTable((mPos.x - 0x8000) >> 12, -((mHomePosY + 0x10000) >> 12), 1,
                                                      mStrikeTileValue);
                this->RequestEnd();
            }
        }
        RefreshOrbitAngleAndPos();
    }
    return TRUE;
}

s32 ContentBlock::TryInitOnCreate() {
    u32 creationParams = mCreationParam;
    mCreationPos.x = mPos.x;
    mCreationPos.y = mPos.y;
    mCreationPos.z = mPos.z;
    mStrikeTileValue = 0;
    mContentKind = creationParams & 0x1f;
    mBlockKind = (creationParams >> 5) & 7;
    mMovementKind = (creationParams >> 8) & 3;
    mFacing = mCreationParam >> 31;
    mIsFirstTileForced = creationParams & 0x8000;
    mStrikeKind = (creationParams >> 18) & 3;
    mEndBoundsSize.mX = 16;
    mEndBoundsSize.mY = 16;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 8;
    mViewBoundsSize.mX = 16;
    mViewBoundsSize.mY = 16;
    mBumpKind = (creationParams >> 24) & 3;
    mChainCount = 1;
    mCreatedGlobalTimerId = gGlobalTimerId;
    mCreatorSlot = (creationParams >> 16) & 3;
    mOwnerSlot = mCreatorSlot;
    if (creationParams & 0x800000) {
        mBlockKind = 8;
    }
    SlotPlayer *creator = GetObjectBySlot(mCreatorSlot);
    s32 creatorDeltaX = creator->mPos.x - mPos.x;
    mUnk_509 = 1;
    if (creatorDeltaX >= 0x8000) {
        mUnk_509 = 0;
    }
    mMainTileContact.SetBoundsFromObject(this, NULL, &gContentBlockUndersideBounds, NULL, NULL);
    mMainTileContact.mOwnerSlot = mCreatorSlot;
    mPos.x = mPos.x + 0x8000;
    mPos.y = mPos.y - 0x10000;
    mHomePosY = mPos.y;
    mUnk_50b = 2;
    mDrawRotation = 0;
    mContentRemaining = 0;
    mIsContentDeferred = 0;
    mHasTopContact = 0;
    ResetBumpState();
    mBumpActive = 1;
    if (mContentKind == CONTENT_COIN || mContentKind == CONTENT_COIN_PER_HIT) {
        StartSoundId(SE_OBJ_GET_COIN, &mPos);
        TryCreateContentObject();
        if (mContentKind != CONTENT_COIN) {
            mFirstTimer = CONTENT_BLOCK_HIT_INTERVAL_FRAMES;
        }
    } else if (mContentKind == 17) {
        NopContentBlock();
        mContentKind = CONTENT_NONE;
    } else if (mContentKind == CONTENT_FIVE_COINS) {
        mContentRemaining = 5;
        mContentKind = CONTENT_NONE;
    }
    u8 startsBumpDown = 0;
    if (gContentKindFlags[mContentKind] != 0) {
        if (mStrikeKind == CONTENT_BLOCK_STRIKE_KIND_BUMP_DOWN) {
            startsBumpDown++;
        }
    }
    if (startsBumpDown != 0) {
        mMainTileContact.SetBoundsFromObject(this, &gContentBlockTopBounds, NULL, NULL, NULL);
        SetCurrentFunc(&gBumpDownFuncEntry);
    } else if (mMovementKind == CONTENT_BLOCK_MOVEMENT_ORBIT) {
        SetCurrentFunc(&gOrbitFuncEntry);
    } else {
        SetCurrentFunc(&gBumpUpFuncEntry);
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    if (mStrikeKind == CONTENT_BLOCK_STRIKE_KIND_BUMP_DOWN) {
        mBumpDisabled = 1;
    }
    mBoundsScale.x = mScale.x;
    mBoundsScale.y = mScale.y;
    mBoundsScale.z = mScale.z;
    mBoundsRecord.mTopContactFunc = BumpingBlock::RecordContactSlotAndMarkContent;
    mBoundsRecord.mUndersideContactFunc = (BoundsContactFn) BumpingBlock::RecordStrikerSlot;
    mBoundsRecord.mSideContactFunc = NULL;
    mBoundsRecord.mLeft = -0x8000;
    mBoundsRecord.mTop = 0x10000;
    mBoundsRecord.mRight = 0x8000;
    mBoundsRecord.mBottom = 0;
    mBounds.InitFromRecord(this, &mBoundsRecord, 0, 0, &mBoundsScale);
    mBounds.mDepthFilter = BOUNDS_DEPTH_FILTER_ANY;
    mBounds.mTileValue = 0x5002f;
    mBounds.AddToList();
    mCollider.SetupCollider(this, &gContentBlockColliderParams, 0);
    mCollider.AddToColliderList();
    ContentBlock::DrawObject();
    return 1;
}

s32 ContentBlock::AdvanceOnExecute() {
    if (mBounds.mContactFlags & BOUNDS_CONTACT_FLAG_BUMP_HIT) {
        this->RequestEnd();
        return 1;
    }
    AdvanceCurrentFuncOrDefault();
    mBounds.RefreshBounds();
    mContactKind = 0;
    mContactSlots[0] = -1;
    mContactSlots[1] = -1;
    mStrikerSlots[0] = -1;
    mStrikerSlots[1] = -1;
    UpdateContentCreation();
    mSlotContactBlockRemaining[2] = 0;
    return 1;
}

s32 ContentBlock::DrawObject() {
    Vector drawPos(mPos);
    Rotation rotationCopy(mRotation);
    CallWrapPositionFunc(&drawPos, &rotationCopy, 1);
    s32 rowOffset;
    s32 entryIndex = gContentBlockEntryIndexByBlockKind[mBlockKind];
    if (entryIndex == 0) {
        entryIndex = gQuarterFrameIndex;
    }
    rowOffset = mBumpScale.mY << 3;
    u8 drawFlags = 16;
    if (mMovementKind == CONTENT_BLOCK_MOVEMENT_ORBIT) {
        rowOffset = 0x8000;
        drawFlags = 0;
    }
    AddMainOamEntriesScrolled(gFileTableSlot9Tables5[entryIndex], drawPos.x, drawPos.y + rowOffset, drawFlags, 0, 0,
                              &mBumpScale, mDrawRotation, NULL, 0);
    return 1;
}

void ContentBlock::NotifyEndRequested() {}

s32 ContentBlock::Release() {
    mBounds.RemoveFromList();
    return 1;
}
