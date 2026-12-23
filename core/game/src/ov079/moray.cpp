#include "ov079/moray.h"
#include "fixed12.h"
#include "types.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "ov079/common.h"
#include "ov079/moray_part_collider_params.h"
#include "main/sound_requests.h"
#include "main/file_slot_loading.h"
#include "main/rect_records.h"
#include "main/display_and_geometry_init.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/model_render.h"
#include "main/slot_players.h"
#include "signed_word_pair.h"
#include "neighbor_slope_rules.h"
#include "autoload_2/approach_target_values.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/nameplate_screen.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

// mKind: the big moray is the one created as PROCESS_KIND_MORAY_BIG.
#define MORAY_KIND_BIG 2

Process *CreateMoray() {
    return new Moray;
}

Process *CreateMorayBig() {
    return new MorayBig;
}

Moray::Moray() {}

Moray::~Moray() {}

BOOL LoadMorayFiles() {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_MORAY_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_MORAY_BIG_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_MORAY_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_MORAY_BIG_NSBCA, 0);
    return TRUE;
}

BOOL Moray::SetCurrentFunc(MorayFn newFunc) {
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

void Moray::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&Moray::AdvanceMoveAcross);
    }
    (this->*mCurrentFunc)();
}

const s32 gMorayOffsetXByFacing[2] = {0x40000, 0x40000};
const s32 gMorayKnockBackSpeed[2] = {0x2000, -0x2000};
ProcessKindRecord gMorayRecord = {{CreateMoray, 0x4b, 0x57}, LoadMorayFiles};
void Moray::StartDefeatedFlight() {
    if (mKind != 0) {
        return;
    }
    mContactSide = mFacing;
    ReactiveObject::ReactToPlayerAttack();
    mVerticalAcceleration = -0x100;
    mTargetVelocity.y = -0x1000;
    mVelocity.x = gMorayDefeatVelocityX[mFacing ^ 1];
    mCollider.RemoveFromColliderList();
}

void Moray::KnockBackCurrentPlayer() {
    u8 nearestHorizontalSignBit = GetNearestHorizontalSignBit(this, &mPos);
    PlaneVector knockBackVector(gMorayKnockBackSpeed[nearestHorizontalSignBit], 0x2000);
    GetObjectBySlot(gCurrentSlot)->KnockBackOrNudgeLight(&knockBackVector);
}

void Moray::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    BOOL isInvulnerable;
    SlotPlayer *slotPlayer = reactiveObject;
    if (slotPlayer->mInvulnerableTimer != 0 || slotPlayer->mSecondInvulnerableTimer != 0) {
        isInvulnerable = TRUE;
    } else {
        isInvulnerable = FALSE;
    }
    if (isInvulnerable != 0) {
        return;
    }
    if (mHasPartColliders == 0) {
        if (GetBlueShellSlideKind(reactiveObject) == 1) {
            return;
        }
        if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) != 0) {
            mFirstTimer = 2 * FRAMES_PER_SECOND;
        }
    } else {
        if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) != 0) {
            mFirstTimer = 2 * FRAMES_PER_SECOND;
        }
    }
}

void Moray::ReactToGiantContact() {
    if (mHasPartColliders == 0) {
        StartDefeatedFlight();
        if (mKind == 1) {
            mContactSide = mFacing;
            ReactiveObject::ReactToPlayerAttack();
            mRotation.mAngleY = 0;
            mVerticalAcceleration = -0x100;
            mTargetVelocity.y = -0x1000;
            mVelocity.x = 0;
            mCollider.RemoveFromColliderList();
        }
        AddGaugeValueClamped(mOwnerSlot, 10);
    } else if (mUnk_358 == 0) {
        KnockBackCurrentPlayer();
        mFirstTimer = 2 * FRAMES_PER_SECOND;
    }
}

void Moray::ReactToProjectile() {}

s32 Moray::ReactToHazard() {}

void Moray::ReactToPlayerAttack() {
    if (mHasPartColliders != 0) {
        return;
    }
    StartDefeatedFlight();
}

void Moray::ReactToBlueShellSlide() {
    if (mHasPartColliders != 0) {
        return;
    }
    StartDefeatedFlight();
}

void Moray::RefreshColliderBounds() {
    mColliderOffsetX =
        gMorayColliderOffsetXByFacing[mFacing] + MUL_FIXED12_ROUNDED(mOffsetXPerRotation, mRotation.mAngleY << 12);
    s16 rotationMagnitude = mRotation.mAngleY;
    if (rotationMagnitude < 0) {
        rotationMagnitude = -rotationMagnitude;
    }
    mColliderHalfWidth = mHalfWidthExtra + MUL_FIXED12_ROUNDED(mHalfWidthPerRotation, rotationMagnitude << 12);
    mCollider.mParams.mOffsetX = mColliderOffsetX;
    mCollider.mParams.mOffsetY = mColliderOffsetY;
    mCollider.mParams.mHalfWidth = mColliderHalfWidth;
    mCollider.mParams.mHalfHeight = mColliderHalfHeight;
}

void Moray::RefreshSegmentBounds(Vector *firstNode, Vector *secondNode, s32 firstNodeMarginPlus,
                                 s32 firstNodeMarginMinus, s32 secondNodeMarginPlus, s32 secondNodeMarginMinus) {
    s32 firstNodeOffsetHorizontal = firstNode->x - mPos.x;
    s32 secondNodeOffsetHorizontal = secondNode->x - mPos.x;
    s32 firstNodeOffsetVertical = firstNode->y - mPos.y;
    s32 secondNodeOffsetVertical = secondNode->y - mPos.y;
    s32 spanHorizontal;
    s32 spanVertical;
    s32 centerVertical;
    s32 halfSpanVertical;
    s32 halfSpanHorizontal;
    if (mFacing == FACING_RIGHT) {
        spanHorizontal = firstNodeOffsetHorizontal - secondNodeOffsetHorizontal;
        spanVertical = firstNodeOffsetVertical - secondNodeOffsetVertical;
        halfSpanHorizontal = spanHorizontal >> 1;
        halfSpanVertical = spanVertical >> 1;
        mSegmentFirstEdgeStartOffset = secondNodeMarginPlus - halfSpanVertical;
        mSegmentSecondEdgeStartOffset = -(secondNodeMarginMinus + halfSpanVertical);
        centerVertical = secondNodeOffsetVertical + halfSpanVertical;
        mSegmentFirstEdgeEndOffset = (firstNodeOffsetVertical + firstNodeMarginPlus) - centerVertical;
        mSegmentSecondEdgeEndOffset = (firstNodeOffsetVertical - firstNodeMarginMinus) - centerVertical;
        mSegmentOffsetX = secondNodeOffsetHorizontal + halfSpanHorizontal;
        mSegmentOffsetY = centerVertical;
    } else {
        spanHorizontal = secondNodeOffsetHorizontal - firstNodeOffsetHorizontal;
        spanVertical = secondNodeOffsetVertical - firstNodeOffsetVertical;
        halfSpanHorizontal = spanHorizontal >> 1;
        halfSpanVertical = spanVertical >> 1;
        mSegmentFirstEdgeStartOffset = firstNodeMarginPlus - halfSpanVertical;
        mSegmentSecondEdgeStartOffset = -(firstNodeMarginMinus + halfSpanVertical);
        centerVertical = firstNodeOffsetVertical + halfSpanVertical;
        mSegmentFirstEdgeEndOffset = (secondNodeOffsetVertical + secondNodeMarginPlus) - centerVertical;
        mSegmentSecondEdgeEndOffset = (secondNodeOffsetVertical - secondNodeMarginMinus) - centerVertical;
        mSegmentOffsetX = firstNodeOffsetHorizontal + halfSpanHorizontal;
        mSegmentOffsetY = centerVertical;
    }
    if (halfSpanHorizontal < 0) {
        halfSpanHorizontal = -halfSpanHorizontal;
    }
    mSegmentHalfWidth = halfSpanHorizontal;
    if (halfSpanVertical < 0) {
        halfSpanVertical = -halfSpanVertical;
    }
    mSegmentHalfHeight = halfSpanVertical;
}

void Moray::RefreshBodyColliders() {
    mFirstPartOffsetX = mFirstPartPos.x - mPos.x;
    mFirstPartOffsetY = mFirstPartPos.y - mPos.y;
    mFirstPartCollider.mParams.mOffsetX = mFirstPartOffsetX;
    mFirstPartCollider.mParams.mOffsetY = mFirstPartOffsetY;
    mFirstPartCollider.mParams.mHalfWidth = mFirstPartHalfWidth;
    mFirstPartCollider.mParams.mHalfHeight = mFirstPartHalfHeight;
    mSecondPartOffsetX = mSecondPartPos.x - mPos.x;
    mSecondPartOffsetY = mSecondPartPos.y - mPos.y;
    mSecondPartCollider.mParams.mOffsetX = mSecondPartOffsetX;
    mSecondPartCollider.mParams.mOffsetY = mSecondPartOffsetY;
    mSecondPartCollider.mParams.mHalfWidth = mSecondPartHalfWidth;
    mSecondPartCollider.mParams.mHalfHeight = mSecondPartHalfHeight;
    mThirdPartOffsetX = mThirdPartPos.x - mPos.x;
    mThirdPartOffsetY = mThirdPartPos.y - mPos.y;
    mThirdPartCollider.mParams.mOffsetX = mThirdPartOffsetX;
    mThirdPartCollider.mParams.mOffsetY = mThirdPartOffsetY;
    mThirdPartCollider.mParams.mHalfWidth = mThirdPartHalfWidth;
    mThirdPartCollider.mParams.mHalfHeight = mThirdPartHalfHeight;
    mFourthPartOffsetX = mFourthPartPos.x - mPos.x;
    mFourthPartOffsetY = mFourthPartPos.y - mPos.y;
    mFourthPartCollider.mParams.mOffsetX = mFourthPartOffsetX;
    mFourthPartCollider.mParams.mOffsetY = mFourthPartOffsetY;
    mFourthPartCollider.mParams.mHalfWidth = mFourthPartHalfWidth;
    mFourthPartCollider.mParams.mHalfHeight = mFourthPartHalfHeight;
    mFifthPartOffsetX = mFifthPartPos.x - mPos.x;
    mFifthPartOffsetY = mFifthPartPos.y - mPos.y;
    mFifthPartCollider.mParams.mOffsetX = mFifthPartOffsetX;
    mFifthPartCollider.mParams.mOffsetY = mFifthPartOffsetY;
    mFifthPartCollider.mParams.mHalfWidth = mFifthPartHalfWidth;
    mFifthPartCollider.mParams.mHalfHeight = mFifthPartHalfHeight;
    mSixthPartOffsetX = mSixthPartPos.x - mPos.x;
    mSixthPartOffsetY = mSixthPartPos.y - mPos.y;
    mSixthPartCollider.mParams.mOffsetX = mSixthPartOffsetX;
    mSixthPartCollider.mParams.mOffsetY = mSixthPartOffsetY;
    mSixthPartCollider.mParams.mHalfWidth = mSixthPartHalfWidth;
    mSixthPartCollider.mParams.mHalfHeight = mSixthPartHalfHeight;
    RefreshSegmentBounds(&mFirstChainPos, &mSecondChainPos, 0x26000, 0x24000, 0x1e000, 0x1c000);
    mFirstSegmentCollider.mParams.mOffsetX = mSegmentOffsetX;
    mFirstSegmentCollider.mParams.mOffsetY = mSegmentOffsetY;
    mFirstSegmentCollider.mParams.mHalfWidth = mSegmentHalfWidth;
    mFirstSegmentCollider.mParams.mHalfHeight = mSegmentHalfHeight;
    s32 firstSegmentFourthLimit = mSegmentSecondEdgeEndOffset;
    s32 firstSegmentThirdLimit = mSegmentFirstEdgeEndOffset;
    s32 firstSegmentSecondLimit = mSegmentSecondEdgeStartOffset;
    s32 firstSegmentFirstLimit = mSegmentFirstEdgeStartOffset;
    mFirstSegmentCollider.mFirstEdgeStartOffset = firstSegmentFirstLimit;
    mFirstSegmentCollider.mSecondEdgeStartOffset = firstSegmentSecondLimit;
    mFirstSegmentCollider.mFirstEdgeEndOffset = firstSegmentThirdLimit;
    mFirstSegmentCollider.mSecondEdgeEndOffset = firstSegmentFourthLimit;
    RefreshSegmentBounds(&mSecondChainPos, &mThirdChainPos, 0x1e000, 0x1c000, 0x1a000, 0x1c000);
    mSecondSegmentCollider.mParams.mOffsetX = mSegmentOffsetX;
    mSecondSegmentCollider.mParams.mOffsetY = mSegmentOffsetY;
    mSecondSegmentCollider.mParams.mHalfWidth = mSegmentHalfWidth;
    mSecondSegmentCollider.mParams.mHalfHeight = mSegmentHalfHeight;
    s32 secondSegmentFourthLimit = mSegmentSecondEdgeEndOffset;
    s32 secondSegmentThirdLimit = mSegmentFirstEdgeEndOffset;
    s32 secondSegmentSecondLimit = mSegmentSecondEdgeStartOffset;
    s32 secondSegmentFirstLimit = mSegmentFirstEdgeStartOffset;
    mSecondSegmentCollider.mFirstEdgeStartOffset = secondSegmentFirstLimit;
    mSecondSegmentCollider.mSecondEdgeStartOffset = secondSegmentSecondLimit;
    mSecondSegmentCollider.mFirstEdgeEndOffset = secondSegmentThirdLimit;
    mSecondSegmentCollider.mSecondEdgeEndOffset = secondSegmentFourthLimit;
    RefreshSegmentBounds(&mThirdChainPos, &mFourthChainPos, 0x1a000, 0x1c000, 0x18000, 0x1c000);
    mThirdSegmentCollider.mParams.mOffsetX = mSegmentOffsetX;
    mThirdSegmentCollider.mParams.mOffsetY = mSegmentOffsetY;
    mThirdSegmentCollider.mParams.mHalfWidth = mSegmentHalfWidth;
    mThirdSegmentCollider.mParams.mHalfHeight = mSegmentHalfHeight;
    s32 thirdSegmentFourthLimit = mSegmentSecondEdgeEndOffset;
    s32 thirdSegmentThirdLimit = mSegmentFirstEdgeEndOffset;
    s32 thirdSegmentSecondLimit = mSegmentSecondEdgeStartOffset;
    s32 thirdSegmentFirstLimit = mSegmentFirstEdgeStartOffset;
    mThirdSegmentCollider.mFirstEdgeStartOffset = thirdSegmentFirstLimit;
    mThirdSegmentCollider.mSecondEdgeStartOffset = thirdSegmentSecondLimit;
    mThirdSegmentCollider.mFirstEdgeEndOffset = thirdSegmentThirdLimit;
    mThirdSegmentCollider.mSecondEdgeEndOffset = thirdSegmentFourthLimit;
    RefreshSegmentBounds(&mFourthChainPos, &mFifthChainPos, 0x18000, 0x1c000, 0x18000, 0x1c000);
    mFourthSegmentCollider.mParams.mOffsetX = mSegmentOffsetX;
    mFourthSegmentCollider.mParams.mOffsetY = mSegmentOffsetY;
    mFourthSegmentCollider.mParams.mHalfWidth = mSegmentHalfWidth;
    mFourthSegmentCollider.mParams.mHalfHeight = mSegmentHalfHeight;
    s32 fourthSegmentFourthLimit = mSegmentSecondEdgeEndOffset;
    s32 fourthSegmentThirdLimit = mSegmentFirstEdgeEndOffset;
    s32 fourthSegmentSecondLimit = mSegmentSecondEdgeStartOffset;
    s32 fourthSegmentFirstLimit = mSegmentFirstEdgeStartOffset;
    mFourthSegmentCollider.mFirstEdgeStartOffset = fourthSegmentFirstLimit;
    mFourthSegmentCollider.mSecondEdgeStartOffset = fourthSegmentSecondLimit;
    mFourthSegmentCollider.mFirstEdgeEndOffset = fourthSegmentThirdLimit;
    mFourthSegmentCollider.mSecondEdgeEndOffset = fourthSegmentFourthLimit;
    RefreshSegmentBounds(&mFifthChainPos, &mSixthChainPos, 0x18000, 0x1c000, 0x12000, 0x10000);
    mFifthSegmentCollider.mParams.mOffsetX = mSegmentOffsetX;
    mFifthSegmentCollider.mParams.mOffsetY = mSegmentOffsetY;
    mFifthSegmentCollider.mParams.mHalfWidth = mSegmentHalfWidth;
    mFifthSegmentCollider.mParams.mHalfHeight = mSegmentHalfHeight;
    s32 fifthSegmentFourthLimit = mSegmentSecondEdgeEndOffset;
    s32 fifthSegmentThirdLimit = mSegmentFirstEdgeEndOffset;
    s32 fifthSegmentSecondLimit = mSegmentSecondEdgeStartOffset;
    s32 fifthSegmentFirstLimit = mSegmentFirstEdgeStartOffset;
    mFifthSegmentCollider.mFirstEdgeStartOffset = fifthSegmentFirstLimit;
    mFifthSegmentCollider.mSecondEdgeStartOffset = fifthSegmentSecondLimit;
    mFifthSegmentCollider.mFirstEdgeEndOffset = fifthSegmentThirdLimit;
    mFifthSegmentCollider.mSecondEdgeEndOffset = fifthSegmentFourthLimit;
}

BOOL Moray::IsBeyondViewEdge(s32 slot) {
    u8 beyondCount = 0;
    if (mFacing != FACING_RIGHT) {
        if (gViewLeft[slot] >= mPos.x + (mEndBoundsSize.mX << 11)) {
            beyondCount++;
        }
    } else {
        if (gViewLeft[slot] + gViewWidth[slot] <= mPos.x - (mEndBoundsSize.mX << 11)) {
            beyondCount++;
        }
    }
    return beyondCount != 0;
}

void Moray::FlipAtViewEdge(s32 slot) {
    if (IsBeyondViewEdge(slot) == 0) {
        return;
    }
    mFacing = mFacing ^ 1;
    mRotation.mAngleY = gMorayRotationByFacing[mFacing];
    mVelocity.x = gMorayMoveVelocity[mFacing];
    if (mFacing != FACING_RIGHT) {
        mPos.z = 0;
    } else {
        mPos.z = 0x80000;
    }
    RefreshColliderBounds();
}

BOOL Moray::TryWrapToHomePos() {
    s32 zoneRect[4];
    FindZoneRectById(mRectId, zoneRect);
    s32 rectLeft = zoneRect[0];
    s32 rectWidth = zoneRect[2];
    s32 rectRight = rectLeft + rectWidth;
    s32 objectLeft = mPos.x - (mEndBoundsSize.mX << 11);
    s32 objectRight = mPos.x + (mEndBoundsSize.mX << 11);
    u8 pastRectCount = 0;
    if (mFacing != FACING_RIGHT) {
        if (objectRight <= rectLeft) {
            pastRectCount++;
        }
    } else {
        if (objectLeft >= rectRight) {
            pastRectCount++;
        }
    }
    if (pastRectCount != 0) {
        mPos.x = mHomePosX;
        return TRUE;
    }
    return FALSE;
}

BOOL Moray::IsObjectInRectBounds(WorldObject *object, u8 rectId) {
    s32 zoneRect[9];
    if (IsObjectInRect(object, rectId) != 0) {
        return TRUE;
    }
    FindZoneRectById(rectId, zoneRect);
    s32 rectEndX = zoneRect[0] + zoneRect[2];
    s32 rectEndY = zoneRect[1] - zoneRect[3];
    Vector *position = &object->mPos;
    s32 x = position->x;
    s32 y = position->y;
    if (zoneRect[0] <= x && x <= rectEndX && zoneRect[1] >= y && y >= rectEndY) {
        return TRUE;
    }
    return FALSE;
}

void Moray::StartSoundAtFrame() {
    s32 alignedFramePos = (mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000;
    if (alignedFramePos == 0x6000 || alignedFramePos == 0x19000 || alignedFramePos == 0x2e000 ||
        alignedFramePos == 0x42000) {
        if (mLastSoundFrame != alignedFramePos) {
            if (mHasPartColliders != 0) {
                if (mFacing == FACING_RIGHT) {
                    StartSoundId(SE_EMY_BIG_UTSUBO, &mFirstPartPos);
                } else {
                    StartSoundId(SE_EMY_BIG_UTSUBO, &mPos);
                }
            }
            mLastSoundFrame = alignedFramePos;
        }
    }
}

BOOL Moray::AdvanceMoveAcross() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mModel.StartAnimation(1, 0, 0x1000, 0);
        mVelocity.x = gMorayMoveVelocity[mFacing];
    } else if (funcStep != FUNC_STEP_EXIT) {
        AdvancePosByVelocity();
        if (mBoundToRect != 0) {
            FlipAtViewEdge((GetCurrentSlotObject())->mOwnerSlot);
        }
        StartSoundAtFrame();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Moray::AdvanceUntilPlayerInRect() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mModel.StartAnimation(0, 0, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
    } else if (funcStep != FUNC_STEP_EXIT) {
        u8 playersInRectCount = 0;
        if (GetSlotCount() == 1) {
            if (IsObjectInRectBounds(GetCurrentSlotObject(), mRectId) != 0) {
                playersInRectCount++;
            }
        } else {
            if (IsObjectInRectBounds(GetObjectBySlot(0), mRectId) != 0) {
                playersInRectCount++;
            }
            if (IsObjectInRectBounds(GetObjectBySlot(1), mRectId) != 0) {
                playersInRectCount++;
            }
        }
        if (playersInRectCount != 0) {
            SetCurrentFunc(&Moray::AdvanceChasePlayer);
        }
        RefreshBodyColliders();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

const s32 gMorayStartOffsetX[2] = {-0x100000, 0x100000};
const ColliderParams gMorayColliderParams = {0x2000, 0x2000, 0x5c000, 0x8000, 4,
                                             0,      0xd3,   0xfffc,  0,      ResolveEnemyOrPlayerContact};
const s32 gMorayMoveVelocity[2] = {0x800, -0x800};
const s32 gMorayChaseVelocitySpeedKindOther[2] = {0xc00, -0xc00};
const s32 gMorayChaseVelocitySpeedKindZero[2] = {0x1000, -0x1000};
BOOL Moray::AdvanceChasePlayer() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mModel.StartAnimation(0, 0, 0x800, 0);
        if (mSpeedKind == 0) {
            mVelocity.x = gMorayChaseVelocitySpeedKindZero[mFacing];
        } else {
            mVelocity.x = gMorayChaseVelocitySpeedKindOther[mFacing];
        }
        mVelocity.y = 0;
        mVelocity.z = 0;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mFirstTimer == 0) {
            Vector playerPos = (GetCurrentSlotObject())->mPos;
            if (mFacing == FACING_RIGHT) {
                s32 horizontalDistance = playerPos.x - mFirstPartPos.x;
                if (horizontalDistance < 0) {
                    horizontalDistance = -horizontalDistance;
                }
                if (horizontalDistance >= 0x100000) {
                    if (mSpeedKind == 0) {
                        mVelocity.x = gMorayFarVelocitySpeedKindZero[mFacing];
                    } else {
                        mVelocity.x = gMorayFarVelocitySpeedKindOther[mFacing];
                    }
                    mVelocity.y = 0;
                } else if (mPos.x + 0x20000 >= playerPos.x) {
                    if (mSpeedKind == 0) {
                        mVelocity.x = gMorayNearVelocitySpeedKindZero[mFacing];
                    } else {
                        mVelocity.x = gMorayNearVelocitySpeedKindOther[mFacing];
                    }
                    if (mFirstChainPos.y >= playerPos.y) {
                        mVelocity.y -= 0x100;
                        if (mVelocity.y <= -0x800) {
                            mVelocity.y = -0x800;
                        }
                    } else {
                        mVelocity.y += 0x100;
                        if (mVelocity.y >= 0x800) {
                            mVelocity.y = 0x800;
                        }
                    }
                } else {
                    if (mSpeedKind == 0) {
                        mVelocity.x = gMorayChaseVelocitySpeedKindZero[mFacing];
                    } else {
                        mVelocity.x = gMorayChaseVelocitySpeedKindOther[mFacing];
                    }
                    mVelocity.y = 0;
                }
            }
            AdvancePosByVelocity();
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        if (mBoundToRect != 0) {
            TryWrapToHomePos();
        }
        StartSoundAtFrame();
        RefreshBodyColliders();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Moray::AdvanceUntilPlayerNear() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mModel.StartAnimation(5, 0, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mNearestPlayerTimer = 0;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mNearestPlayerTimer != 0) {
            mNearestPlayerTimer = mNearestPlayerTimer - 1;
        }
        if (mNearestPlayerTimer == 0) {
            s32 horizontalOut;
            s32 verticalOut;
            SlotPlayer *nearestSlotObject = FindNearestSlotObject(&horizontalOut, &verticalOut);
            mNearestPlayer = nearestSlotObject;
            Vector &nearestPosRef = nearestSlotObject->mPos;
            Vector nearestPos = nearestPosRef;
            s32 horizontalDistance = nearestPos.x - mPos.x;
            if (horizontalDistance < 0) {
                horizontalDistance = -horizontalDistance;
            }
            s32 verticalDistance = nearestPos.y - mPos.y;
            if (verticalDistance < 0) {
                verticalDistance = -verticalDistance;
            }
            if (horizontalDistance <= 0x70000 && verticalDistance <= 0x40000) {
                mFacing = FACING_RIGHT;
                if (nearestPos.x - mPos.x < 0) {
                    mFacing = FACING_LEFT;
                }
                SetCurrentFunc(&Moray::AdvanceStrike);
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

const s32 gMorayNearVelocitySpeedKindOther[2] = {0x400, -0x400};
const s32 gMorayNearVelocitySpeedKindZero[2] = {0x600, -0x600};
const s16 gMorayRotationByFacing[2] = {0x4000, -0x4000};
const s32 gMorayFarVelocitySpeedKindOther[2] = {0x1600, -0x1600};
ProcessKindRecord gMorayBigRecord = {{CreateMorayBig, 0x4c, 0x58}, LoadMorayFiles};
BOOL Moray::AdvanceStrike() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        if (GetNearestHorizontalSignBit(this, &mPos) != 0) {
            mModel.StartAnimation(4, 0x40000000, 0x800, 0);
        } else {
            mModel.StartAnimation(3, 0x40000000, 0x800, 0);
        }
        StartSoundId(SE_EMY_UTSUBO_POUNCE, &mPos);
    } else if (funcStep != FUNC_STEP_EXIT) {
        s32 homePosX = mHomePosX;
        s32 strikeNodeOffsetX = mStrikeNodePos.x - homePosX;
        mPos.x = homePosX + (strikeNodeOffsetX >> 2);
        mColliderOffsetX = (mStrikeNodePos.x - mPos.x) + (strikeNodeOffsetX >> 2);
        if (mModel.mFrameIndexCounter.IsAtEnd() == 1) {
            SetCurrentFunc(&Moray::AdvanceUntilPlayerNear);
            mNearestPlayerTimer = 0x80;
        }
        mCollider.mParams.mOffsetX = mColliderOffsetX;
        mCollider.mParams.mOffsetY = mColliderOffsetY;
        mCollider.mParams.mHalfWidth = mColliderHalfWidth;
        mCollider.mParams.mHalfHeight = mColliderHalfHeight;
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

const s32 gMorayFarVelocitySpeedKindZero[2] = {0x2200, -0x2200};
const s32 gMorayDefeatVelocityX[2] = {0x800, -0x800};
const s32 gMorayColliderOffsetXByFacing[2] = {0x2000, -0x2000};
const s32 gMorayTileBoundsThirdByFacing[2] = {0x90000, 0x90000};
BOOL Moray::AdvanceDefeatedFlightState() {
    ApproachTargetAngle(&mRotation.mAngleZ, -0x8000, 0x400);
    if (mVelocity.y < 0) {
        ApproachTargetAngle(&mRotation.mAngleX, -0x1000, 0x2a);
    }
    AdvanceVelocityY();
    AdvancePosByVelocity();
    mModel.mFrameIndexCounter.AdvanceFrame();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

BOOL Moray::TryCreateModelsOrLocateTexture() {
    if (mKindNumber == PROCESS_KIND_MORAY_BIG) {
        NNSG3dResFileHeader *bigModelFileData = FindSlotFileData(FILE_ENEMY_MORAY_BIG_NSBMD);
        NNSG3dResFileHeader *bigAnimationFileData = FindSlotFileData(FILE_ENEMY_MORAY_BIG_NSBCA);
        if (mModel.TryInitModelAndAnm(bigModelFileData, bigAnimationFileData, 0, 0, 0) == 0) {
            return FALSE;
        }
    } else {
        NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_MORAY_NSBMD);
        NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_MORAY_NSBCA);
        if (mModel.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

inline void Moray::InitBigMorayLayout(u32 params, u32 boundToRect) {
    mPos.z = 0xc0000;
    mScale.x = 0x400;
    mScale.y = 0x3f00;
    mScale.z = 0x29a0;
    mEndBoundsSize.mX = 0x2d0;
    mEndBoundsSize.mY = 0x80;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 0;
    mViewBoundsSize.mY = 0;
    mPos.x = mPos.x + gMorayStartOffsetX[mFacing];
    mRectId = params >> 8;
    mBoundToRect = boundToRect;
    mTileBoundsRecord.mFlags = 0x96002001;
    mTileBoundsRecord.mFirst = -0x24000;
    mTileBoundsRecord.mSecond = 0x3c000;
    mTileBoundsRecord.mThird = gMorayTileBoundsThirdByFacing[mFacing];
    mMainTileContact.SetBoundsFromObject(this, NULL, NULL, (TileBoundsRecord *) &mTileBoundsRecord, NULL);
}

inline void Moray::InitColliderOffsetsAndStartValues() {
    mCollider.SetupCollider(this, &gMorayColliderParams, 0);
    mColliderOffsetX = ((s64) mScale.x << 13) + 0x800 >> 12;
    mColliderOffsetY = ((s64) mScale.y << 13) + 0x800 >> 12;
    mColliderHalfWidth = ((s64) mScale.x * 0x5c000 + 0x800 >> 12);
    mColliderHalfHeight = ((s64) mScale.y * 0x8000 + 0x800 >> 12);
    mOffsetXPerRotation = -MUL_FIXED12_ROUNDED(mScale.z, 6);
    mHalfWidthPerRotation = ((s64) mScale.z * 22 + 0x800 >> 12);
    mUnk_e08 = 0;
    mHalfWidthExtra = 0;
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0x6000;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    mCenterOffset.x = 0;
    mCenterOffset.y = 0;
    mCenterOffset.z = 0;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mUnk_e20 = 0;
    mHomePosX = mPos.x;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mHasPartColliders = 0;
}

s32 Moray::TryInitOnCreate() {
    u32 params = mCreationParam;
    mSpeedKind = (params >> 20) & 0xf;
    mFacing = (params >> 4) & 1;
    u32 boundToRect = (params >> 16) & 0xf;
    mBoundToRect = boundToRect;
    if (mKindNumber == PROCESS_KIND_MORAY_BIG) {
        mKind = MORAY_KIND_BIG;
    } else {
        mKind = params & 0xf;
    }
    if (mKind == 0 || mKind == MORAY_KIND_BIG) {
        if (mBoundToRect == 0) {
            if (mFacing == FACING_RIGHT) {
                return FALSE;
            }
        }
    }
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    if (mFacing != FACING_RIGHT) {
        mPos.z = 0x40000;
    }
    if (mKind == MORAY_KIND_BIG) {
        InitBigMorayLayout(params, boundToRect);
    } else {
        if (mKind == 0) {
            mPos.x = mPos.x + gMorayOffsetXByFacing[mFacing];
        }
        mScale.x = 0xd80;
        mScale.y = 0xd80;
        mScale.z = 0xd80;
        mScale.z = 0x900;
        mEndBoundsSize.mX = 0xa0;
        mEndBoundsSize.mY = 0x40;
        mBoundsOffset.mX = 0;
        mBoundsOffset.mY = 0;
        mViewBoundsSize.mX = 0;
        mViewBoundsSize.mY = 0;
    }
    InitColliderOffsetsAndStartValues();
    if (mKind == 0 || mKind == MORAY_KIND_BIG) {
        mRotation.mAngleY = gMorayRotationByFacing[mFacing];
        if (mKind == MORAY_KIND_BIG) {
            if (mBoundToRect != 0) {
                SetCurrentFunc(&Moray::AdvanceUntilPlayerInRect);
            } else {
                SetCurrentFunc(&Moray::AdvanceChasePlayer);
            }
            mAlwaysInView = 1;
            mFirstPartOffsetX = 0;
            mFirstPartOffsetY = 0;
            mFirstPartHalfWidth = 0x2e000;
            mFirstPartHalfHeight = 0x2e000;
            mFirstPartCollider.SetupCollider(this, &gMorayPartColliderParams, 0);
            mFirstPartCollider.mParams.mOffsetX = mFirstPartOffsetX;
            mFirstPartCollider.mParams.mOffsetY = mFirstPartOffsetY;
            mFirstPartCollider.mParams.mHalfWidth = mFirstPartHalfWidth;
            mFirstPartCollider.mParams.mHalfHeight = mFirstPartHalfHeight;
            mFirstPartCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
            mFirstPartCollider.mUnk_9c = 0;
            mFirstPartCollider.AddToColliderList();
            mSecondPartOffsetX = 0;
            mSecondPartOffsetY = 0;
            mSecondPartHalfWidth = 0x18000;
            mSecondPartHalfHeight = 0x18000;
            mSecondPartCollider.SetupCollider(this, &gMorayPartColliderParams, 0);
            mSecondPartCollider.mParams.mOffsetX = mSecondPartOffsetX;
            mSecondPartCollider.mParams.mOffsetY = mSecondPartOffsetY;
            mSecondPartCollider.mParams.mHalfWidth = mSecondPartHalfWidth;
            mSecondPartCollider.mParams.mHalfHeight = mSecondPartHalfHeight;
            mSecondPartCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
            mSecondPartCollider.mUnk_9c = 0;
            mSecondPartCollider.AddToColliderList();
            mThirdPartOffsetX = 0;
            mThirdPartOffsetY = 0;
            mThirdPartHalfWidth = 0x2e000;
            mThirdPartHalfHeight = 0x2e000;
            mThirdPartCollider.SetupCollider(this, &gMorayPartColliderParams, 0);
            mThirdPartCollider.mParams.mOffsetX = mThirdPartOffsetX;
            mThirdPartCollider.mParams.mOffsetY = mThirdPartOffsetY;
            mThirdPartCollider.mParams.mHalfWidth = mThirdPartHalfWidth;
            mThirdPartCollider.mParams.mHalfHeight = mThirdPartHalfHeight;
            mThirdPartCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
            mThirdPartCollider.mUnk_9c = 0;
            mThirdPartCollider.AddToColliderList();
            mFourthPartOffsetX = 0;
            mFourthPartOffsetY = 0;
            mFourthPartHalfWidth = 0x18000;
            mFourthPartHalfHeight = 0x18000;
            mFourthPartCollider.SetupCollider(this, &gMorayPartColliderParams, 0);
            mFourthPartCollider.mParams.mOffsetX = mFourthPartOffsetX;
            mFourthPartCollider.mParams.mOffsetY = mFourthPartOffsetY;
            mFourthPartCollider.mParams.mHalfWidth = mFourthPartHalfWidth;
            mFourthPartCollider.mParams.mHalfHeight = mFourthPartHalfHeight;
            mFourthPartCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
            mFourthPartCollider.mUnk_9c = 0;
            mFourthPartCollider.AddToColliderList();
            mFifthPartOffsetX = 0;
            mFifthPartOffsetY = 0;
            mFifthPartHalfWidth = 0x18000;
            mFifthPartHalfHeight = 0x18000;
            mFifthPartCollider.SetupCollider(this, &gMorayPartColliderParams, 0);
            mFifthPartCollider.mParams.mOffsetX = mFifthPartOffsetX;
            mFifthPartCollider.mParams.mOffsetY = mFifthPartOffsetY;
            mFifthPartCollider.mParams.mHalfWidth = mFifthPartHalfWidth;
            mFifthPartCollider.mParams.mHalfHeight = mFifthPartHalfHeight;
            mFifthPartCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
            mFifthPartCollider.mUnk_9c = 0;
            mFifthPartCollider.AddToColliderList();
            mSixthPartOffsetX = 0;
            mSixthPartOffsetY = 0;
            mSixthPartHalfWidth = 0x18000;
            mSixthPartHalfHeight = 0x18000;
            mSixthPartCollider.SetupCollider(this, &gMorayPartColliderParams, 0);
            mSixthPartCollider.mParams.mOffsetX = mSixthPartOffsetX;
            mSixthPartCollider.mParams.mOffsetY = mSixthPartOffsetY;
            mSixthPartCollider.mParams.mHalfWidth = mSixthPartHalfWidth;
            mSixthPartCollider.mParams.mHalfHeight = mSixthPartHalfHeight;
            mSixthPartCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
            mSixthPartCollider.mUnk_9c = 0;
            mSixthPartCollider.AddToColliderList();
            mSegmentFirstEdgeStartOffset = 0;
            mSegmentSecondEdgeStartOffset = 0;
            mSegmentFirstEdgeEndOffset = 0;
            mSegmentSecondEdgeEndOffset = 0;
            mFirstSegmentCollider.SetupCollider(this, &gMorayPartColliderParams, 0);
            mFirstSegmentCollider.mShapeKind = COLLIDER_SHAPE_KIND_X_SLOPE;
            s32 firstSegmentFourthLimit = mSegmentSecondEdgeEndOffset;
            s32 firstSegmentThirdLimit = mSegmentFirstEdgeEndOffset;
            s32 firstSegmentSecondLimit = mSegmentSecondEdgeStartOffset;
            s32 firstSegmentFirstLimit = mSegmentFirstEdgeStartOffset;
            mFirstSegmentCollider.mFirstEdgeStartOffset = firstSegmentFirstLimit;
            mFirstSegmentCollider.mSecondEdgeStartOffset = firstSegmentSecondLimit;
            mFirstSegmentCollider.mFirstEdgeEndOffset = firstSegmentThirdLimit;
            mFirstSegmentCollider.mSecondEdgeEndOffset = firstSegmentFourthLimit;
            mFirstSegmentCollider.mUnk_9c = 1;
            mFirstSegmentCollider.AddToColliderList();
            mSecondSegmentCollider.SetupCollider(this, &gMorayPartColliderParams, 0);
            mSecondSegmentCollider.mShapeKind = COLLIDER_SHAPE_KIND_X_SLOPE;
            s32 secondSegmentFourthLimit = mSegmentSecondEdgeEndOffset;
            s32 secondSegmentThirdLimit = mSegmentFirstEdgeEndOffset;
            s32 secondSegmentSecondLimit = mSegmentSecondEdgeStartOffset;
            s32 secondSegmentFirstLimit = mSegmentFirstEdgeStartOffset;
            mSecondSegmentCollider.mFirstEdgeStartOffset = secondSegmentFirstLimit;
            mSecondSegmentCollider.mSecondEdgeStartOffset = secondSegmentSecondLimit;
            mSecondSegmentCollider.mFirstEdgeEndOffset = secondSegmentThirdLimit;
            mSecondSegmentCollider.mSecondEdgeEndOffset = secondSegmentFourthLimit;
            mSecondSegmentCollider.mUnk_9c = 1;
            mSecondSegmentCollider.AddToColliderList();
            mThirdSegmentCollider.SetupCollider(this, &gMorayPartColliderParams, 0);
            mThirdSegmentCollider.mShapeKind = COLLIDER_SHAPE_KIND_X_SLOPE;
            s32 thirdSegmentFourthLimit = mSegmentSecondEdgeEndOffset;
            s32 thirdSegmentThirdLimit = mSegmentFirstEdgeEndOffset;
            s32 thirdSegmentSecondLimit = mSegmentSecondEdgeStartOffset;
            s32 thirdSegmentFirstLimit = mSegmentFirstEdgeStartOffset;
            mThirdSegmentCollider.mFirstEdgeStartOffset = thirdSegmentFirstLimit;
            mThirdSegmentCollider.mSecondEdgeStartOffset = thirdSegmentSecondLimit;
            mThirdSegmentCollider.mFirstEdgeEndOffset = thirdSegmentThirdLimit;
            mThirdSegmentCollider.mSecondEdgeEndOffset = thirdSegmentFourthLimit;
            mThirdSegmentCollider.mUnk_9c = 1;
            mThirdSegmentCollider.AddToColliderList();
            mFourthSegmentCollider.SetupCollider(this, &gMorayPartColliderParams, 0);
            mFourthSegmentCollider.mShapeKind = COLLIDER_SHAPE_KIND_X_SLOPE;
            s32 fourthSegmentFourthLimit = mSegmentSecondEdgeEndOffset;
            s32 fourthSegmentThirdLimit = mSegmentFirstEdgeEndOffset;
            s32 fourthSegmentSecondLimit = mSegmentSecondEdgeStartOffset;
            s32 fourthSegmentFirstLimit = mSegmentFirstEdgeStartOffset;
            mFourthSegmentCollider.mFirstEdgeStartOffset = fourthSegmentFirstLimit;
            mFourthSegmentCollider.mSecondEdgeStartOffset = fourthSegmentSecondLimit;
            mFourthSegmentCollider.mFirstEdgeEndOffset = fourthSegmentThirdLimit;
            mFourthSegmentCollider.mSecondEdgeEndOffset = fourthSegmentFourthLimit;
            mFourthSegmentCollider.mUnk_9c = 1;
            mFourthSegmentCollider.AddToColliderList();
            mFifthSegmentCollider.SetupCollider(this, &gMorayPartColliderParams, 0);
            mFifthSegmentCollider.mShapeKind = COLLIDER_SHAPE_KIND_X_SLOPE;
            s32 fifthSegmentFourthLimit = mSegmentSecondEdgeEndOffset;
            s32 fifthSegmentThirdLimit = mSegmentFirstEdgeEndOffset;
            s32 fifthSegmentSecondLimit = mSegmentSecondEdgeStartOffset;
            s32 fifthSegmentFirstLimit = mSegmentFirstEdgeStartOffset;
            mFifthSegmentCollider.mFirstEdgeStartOffset = fifthSegmentFirstLimit;
            mFifthSegmentCollider.mSecondEdgeStartOffset = fifthSegmentSecondLimit;
            mFifthSegmentCollider.mFirstEdgeEndOffset = fifthSegmentThirdLimit;
            mFifthSegmentCollider.mSecondEdgeEndOffset = fifthSegmentFourthLimit;
            mFifthSegmentCollider.mUnk_9c = 1;
            mFifthSegmentCollider.AddToColliderList();
            mHasPartColliders = 1;
        } else {
            SetCurrentFunc(&Moray::AdvanceMoveAcross);
            mCollider.AddToColliderList();
        }
    } else {
        mHalfWidthExtra = 0xc000;
        mRotation.mAngleY = 0;
        mOffsetXPerRotation = -MUL_FIXED12_ROUNDED(mScale.z, 5);
        mColliderOffsetY = ((s64) mScale.y * -0x2000 + 0x800 >> 12);
        mColliderHalfHeight = ((s64) mScale.y * 0xc000 + 0x800 >> 12);
        SetCurrentFunc(&Moray::AdvanceUntilPlayerNear);
        mCollider.AddToColliderList();
    }
    mColliderOffsetX = ((s64) mOffsetXPerRotation * (mRotation.mAngleY << 12) + 0x800 >> 12);
    s16 rotationMagnitude = mRotation.mAngleY;
    if (rotationMagnitude < 0) {
        rotationMagnitude = -rotationMagnitude;
    }
    mColliderHalfWidth = mHalfWidthExtra + MUL_FIXED12_ROUNDED(mHalfWidthPerRotation, rotationMagnitude << 12);
    mCollider.mParams.mOffsetX = mColliderOffsetX;
    mCollider.mParams.mOffsetY = mColliderOffsetY;
    mCollider.mParams.mHalfWidth = mColliderHalfWidth;
    mCollider.mParams.mHalfHeight = mColliderHalfHeight;
    return TRUE;
}

BOOL Moray::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    if (mKind == MORAY_KIND_BIG) {
        if (mBoundToRect == 0) {
            RequestEndIfOutOfBounds(0);
        } else {
            s32 horizontalOffset;
            s32 verticalOffset;
            FindNearestSlotObject(&horizontalOffset, &verticalOffset);
            s32 absoluteVerticalOffset = verticalOffset;
            if (absoluteVerticalOffset < 0) {
                absoluteVerticalOffset = -absoluteVerticalOffset;
            }
            if (absoluteVerticalOffset >= 0x100) {
                RequestEndIfOutOfBounds(0);
            }
        }
        mFirstPartCollider.ResetContactsKeepPrevBits();
        mSecondPartCollider.ResetContactsKeepPrevBits();
        mThirdPartCollider.ResetContactsKeepPrevBits();
        mFourthPartCollider.ResetContactsKeepPrevBits();
        mFifthPartCollider.ResetContactsKeepPrevBits();
        mSixthPartCollider.ResetContactsKeepPrevBits();
        mFirstSegmentCollider.ResetContactsKeepPrevBits();
        mSecondSegmentCollider.ResetContactsKeepPrevBits();
        mThirdSegmentCollider.ResetContactsKeepPrevBits();
        mFourthSegmentCollider.ResetContactsKeepPrevBits();
        mFifthSegmentCollider.ResetContactsKeepPrevBits();
    } else {
        RequestEndIfOutOfBounds(0);
    }
    return TRUE;
}

void Moray::NotifyBeforeDraw() {
    if (mKind != MORAY_KIND_BIG) {
        return;
    }
    if ((mOutsideEndBounds & 1) != 0) {
        mModel.mRenderObject.mFlag |= 4;
    } else {
        mModel.mRenderObject.mFlag &= ~4;
    }
}

void Moray::RefreshNodePositionsAfterDraw() {
    if (mKind == MORAY_KIND_BIG) {
        mModel.TryGetNodePosition(2, &mSecondChainPos);
        mModel.TryGetNodePosition(3, &mThirdChainPos);
        mModel.TryGetNodePosition(4, &mFourthChainPos);
        mModel.TryGetNodePosition(5, &mFifthChainPos);
        mModel.TryGetNodePosition(6, &mSixthChainPos);
        mModel.TryGetNodePosition(7, &mFirstChainPos);
        mModel.TryGetNodePosition(8, &mFirstPartPos);
        mModel.TryGetNodePosition(10, &mSecondPartPos);
        mModel.TryGetNodePosition(9, &mThirdPartPos);
        mModel.TryGetNodePosition(11, &mFourthPartPos);
        mModel.TryGetNodePosition(13, &mFifthPartPos);
        mModel.TryGetNodePosition(12, &mSixthPartPos);
    } else {
        mModel.TryGetNodePosition(5, &mStrikeNodePos);
    }
}

void Moray::NotifyEndRequested() {}

s32 Moray::Release() {
    if (mKind == MORAY_KIND_BIG) {
        mFirstPartCollider.RemoveFromColliderList();
        mSecondPartCollider.RemoveFromColliderList();
        mThirdPartCollider.RemoveFromColliderList();
        mFourthPartCollider.RemoveFromColliderList();
        mFifthPartCollider.RemoveFromColliderList();
        mSixthPartCollider.RemoveFromColliderList();
        mFirstSegmentCollider.RemoveFromColliderList();
        mSecondSegmentCollider.RemoveFromColliderList();
        mThirdSegmentCollider.RemoveFromColliderList();
        mFourthSegmentCollider.RemoveFromColliderList();
        mFifthSegmentCollider.RemoveFromColliderList();
    }
    return TRUE;
}

BOOL Moray::IsOutsideView() {
    if (mKind == MORAY_KIND_BIG) {
        mOutsideEndBounds = 0;
        BoundsRect boundsRect;
        boundsRect.mOffsetX = mBoundsOffset.mX << 12;
        boundsRect.mOffsetY = mBoundsOffset.mY << 12;
        boundsRect.mHalfWidth = mEndBoundsSize.mX << 11;
        boundsRect.mHalfHeight = mEndBoundsSize.mY << 11;
        if (IsBoundsOutsideView(&mPos, &boundsRect, gCurrentSlot) != 0) {
            mOutsideEndBounds = 1;
        }
        return FALSE;
    }
    return ReactiveObject::IsOutsideView();
}
