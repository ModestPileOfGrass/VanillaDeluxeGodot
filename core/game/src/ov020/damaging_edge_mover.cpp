#include "ov020/damaging_edge_mover.h"
#include "main/save_blocks.h"
#include "ov020/common.h"
#include "autoload_2/process_create_delete.h"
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
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "main/display_and_geometry_init.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/smoothed_value.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov010/vertical_quad_mover.h"
#include "ov010/nine_part_quad_object.h"
#include "ov010/bounded_nine_part_quad_object.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/common.h"
#include "ov010/carrying_segment_chain.h"
#include "ov010/slot_player_value_tables.h"
#include "ov000/tile_contact_find.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"
#include "matrix_concat_and_fixed_division.h"
#include "background_pointer_getters.h"
#include "heap_block_free_and_resize.h"
#include "geometry_flush_and_node_opcodes.h"
#include "ov000/course_scene.h"
#include "func_step.h"

const ColliderParams gDamagingEdgeCornerColliderParams = {0, 0,    0x4000, 0x8000, 4,
                                                          0, 0x81, 0,      0,      ResolveEdgeColliderContact};
const TravelSpeedRow gDamagingEdgeSpeedRows[] = {
    {0x400, 0x10, 0x40, 0x40}, {0x800, 0x40, 0x20, 0x20}, {0x1000, 0x100, 0x10, 0x10}, {0x2000, 0x400, 8, 8}};
const u8 gDamagingEdgeQuadBits[] = {0, 1, 2, 3, 4, 8, 0xc, 0};

static inline BOOL IsGroupEqual(s32 value, s32 expected) {
    if (value == expected) {
        return TRUE;
    }
    return FALSE;
}

static inline BOOL IsEitherInvulnerableTimerSet(SlotPlayer *slotPlayer) {
    if (slotPlayer->mInvulnerableTimer != 0 || slotPlayer->mSecondInvulnerableTimer != 0) {
        return TRUE;
    }
    return FALSE;
}

Process *CreateDamagingEdgeMover() {
    return new DamagingEdgeMover;
}

BOOL LoadDamagingEdgeMoverFiles() {
    LoadNinePartQuadFiles();
    return TRUE;
}

BOOL DamagingEdgeMover::TryCreateModelsOrLocateTexture() {
    return mNinePartQuad.TryLocateAllTextures();
}

BOOL DamagingEdgeMover::SetCurrentFunc(DamagingEdgeMoverFn newFunc, s32 funcArgument) {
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

void DamagingEdgeMover::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

void ResolveEdgeColliderContact(Collider *ownCollider, Collider *otherCollider) {
    ReactiveObject *edgeMover = (ReactiveObject *) ownCollider->mOwner;
    SlotPlayer *toucher = (SlotPlayer *) otherCollider->mOwner;
    if (toucher->mGroup != 1) {
        return;
    }
    if (edgeMover->TryClaimContactFromPlayer(ownCollider, otherCollider) != 0) {
        return;
    }
    s32 halfOverlap = ownCollider->mHalfOverlapColumns[0];
    if (halfOverlap > 0x4000 || halfOverlap < -0x4000) {
        edgeMover->ResolveContactWithPlayer(ownCollider, toucher);
        return;
    }
    TryAddClampedPosX(toucher, -halfOverlap << 1);
    toucher->mMoveSpeed = 0;
}

void DamagingEdgeMover::SetEdgeColliderOffsets(s32 widthCount, s32 heightCount) {
    mEdgeColliderOffsets[0].mX = 0x5000;
    mEdgeColliderOffsets[0].mY = -0x9000;
    mEdgeColliderOffsets[1].mX = (widthCount << 16) - 0x6000;
    mEdgeColliderOffsets[1].mY = -0x9000;
    mEdgeColliderOffsets[2].mX = widthCount << 15;
    mEdgeColliderOffsets[2].mY = ((-heightCount) << 16) + 0x9000;
}

void DamagingEdgeMover::SetupEdgeColliders(s32 widthCount, s32 heightCount) {
    SetEdgeColliderOffsets(widthCount, heightCount);
    mEdgeColliders[0].SetupCollider(this, &gDamagingEdgeCornerColliderParams, 0);
    mEdgeColliders[1].SetupCollider(this, &gDamagingEdgeCornerColliderParams, 0);
    ColliderParams spanParams = gDamagingEdgeSpanColliderParams;
    spanParams.mHalfWidth = widthCount << 15;
    mEdgeColliders[2].SetupCollider(this, &spanParams, 0);
}

void DamagingEdgeMover::AddEdgeColliders(s32 edgeKind) {
    if (edgeKind == DAMAGING_EDGE_KIND_TOP || edgeKind == DAMAGING_EDGE_KIND_TOP_UNDERSIDE) {
        mEdgeColliders[0].AddToColliderList();
        mEdgeColliders[1].AddToColliderList();
    }
    if (edgeKind == DAMAGING_EDGE_KIND_UNDERSIDE || edgeKind == DAMAGING_EDGE_KIND_TOP_UNDERSIDE) {
        mEdgeColliders[2].AddToColliderList();
    }
}

void DamagingEdgeMover::SetRightLineX(s32 widthCount) {
    mRightLineX = (widthCount << 16) - 0x1000;
}

void DamagingEdgeMover::SetupSideLines(s32 widthCount) {
    SetRightLineX(widthCount);
    mSideLines[0].SetupFromArgs(this, 0x1000, 0, 0, 0, -0x8000, 0, 0, NULL);
    mSideLines[1].SetupFromArgs(this, mRightLineX, 0, 0, 0x8000, 0, 0, 0, NULL);
}

void DamagingEdgeMover::AddSideLines(s32 edgeKind) {
    if (edgeKind == DAMAGING_EDGE_KIND_LEFT || edgeKind == DAMAGING_EDGE_KIND_BOTH_SIDES) {
        mSideLines[0].AddToList();
    }
    if (edgeKind == DAMAGING_EDGE_KIND_RIGHT || edgeKind == DAMAGING_EDGE_KIND_BOTH_SIDES) {
        mSideLines[1].AddToList();
    }
}

void DamagingEdgeMover::UpdateSideLineOffsets() {
    PlaneVector axisVector;
    if (mIsHorizontal != 0) {
        axisVector.mX = mAxisOffset;
        axisVector.mY = 0;
    } else {
        axisVector.mX = 0;
        axisVector.mY = mAxisOffset;
    }
    mSideLines[0].mOffset = PlaneVector(axisVector.mX + 0x1000, axisVector.mY);
    mSideLines[1].mOffset = PlaneVector(axisVector.mX + mRightLineX, axisVector.mY);
}

void DamagingEdgeMover::UpdateSideLinePoints() {
    AngleLine *line = mSideLines;
    AngleLine *linesEnd = mSideLines + 2;
    do {
        line->RefreshPointsFromOwner();
        line++;
    } while (line < linesEnd);
}

void DamagingEdgeMover::RemoveSideLines() {
    AngleLine *line = mSideLines;
    AngleLine *linesEnd = mSideLines + 2;
    do {
        line->RemoveFromList();
        line++;
    } while (line < linesEnd);
}

void DamagingEdgeMover::UpdateEdgeColliderOffsets() {
    PlaneVector axisVector;
    if (mIsHorizontal != 0) {
        axisVector.mX = mAxisOffset;
        axisVector.mY = 0;
    } else {
        axisVector.SetXY(0, mAxisOffset);
    }
    for (s32 colliderIndex = 0; colliderIndex < 3; colliderIndex++) {
        PlaneVector sum;
        sum = axisVector.ComputeSum(&mEdgeColliderOffsets[colliderIndex].mX);
        s32 horizontal = sum.mX;
        s32 vertical = sum.mY;
        mEdgeColliders[colliderIndex].mParams.mOffsetX = horizontal;
        mEdgeColliders[colliderIndex].mParams.mOffsetY = vertical;
    }
}

void DamagingEdgeMover::RemoveEdgeColliders() {
    Collider *collider = mEdgeColliders;
    Collider *collidersEnd = mEdgeColliders + 3;
    do {
        (collider)->RemoveFromColliderList();
        collider++;
    } while (collider < collidersEnd);
}

void DamagingEdgeMover::SetupBodyCorners(s32 edgeKind, s32 widthCount, s32 heightCount) {
    mBodyCorners[0].mX = 0x1000;
    mBodyCorners[0].mY = 0;
    mBodyCorners[1].mX = (widthCount << 16) - 0x2000;
    mBodyCorners[1].mY = ((-heightCount) << 16) + 0x1000;
    if (edgeKind == DAMAGING_EDGE_KIND_TOP || edgeKind == DAMAGING_EDGE_KIND_TOP_UNDERSIDE) {
        mBodyCorners[0].mY = mBodyCorners[0].mY - 0x1000;
    }
    if (edgeKind == DAMAGING_EDGE_KIND_UNDERSIDE || edgeKind == DAMAGING_EDGE_KIND_TOP_UNDERSIDE) {
        mBodyCorners[1].mY = mBodyCorners[1].mY + 0x10000;
    }
}

void ResolveEdgeTopContact(DamagingEdgeMover *edgeMover, SlotPlayer *toucher) {
    if (gCourseEndFlags & COURSE_END_SLOT_BITS) {
        return;
    }
    if (IsGroupEqual(toucher->mGroup, 2)) {
        (toucher)->mPushedSideBits |= COLLIDER_PUSHED_SIDE_UNDERSIDE_CONTACT;
        return;
    }
    if (!IsGroupEqual(toucher->mGroup, 1)) {
        return;
    }
    if (edgeMover->mEdgeKind == DAMAGING_EDGE_KIND_TOP || edgeMover->mEdgeKind == DAMAGING_EDGE_KIND_TOP_UNDERSIDE) {
        if (!IsEitherInvulnerableTimerSet(toucher) && GetBlueShellSlideKind(toucher) != 1) {
            toucher->TryTakeDamage(edgeMover, 0, 0x4000, 0);
        }
    }
    if (edgeMover->mIsHorizontal != 0) {
        return;
    }
    if (edgeMover->mAxisSpeed > 0) {
        toucher->mMoverPushedSideBits |= SLOT_PLAYER_MOVER_PUSHED_SIDE_CEILING;
    }
}

void ResolveEdgeUndersideContact(DamagingEdgeMover *edgeMover, SlotPlayer *toucher) {
    if (gCourseEndFlags & COURSE_END_SLOT_BITS) {
        return;
    }
    if (IsGroupEqual(toucher->mGroup, 2)) {
        (toucher)->mPushedSideBits |= COLLIDER_PUSHED_SIDE_TOP_CONTACT;
        return;
    }
    if (!IsGroupEqual(toucher->mGroup, 1)) {
        return;
    }
    if (edgeMover->mEdgeKind == DAMAGING_EDGE_KIND_UNDERSIDE ||
        edgeMover->mEdgeKind == DAMAGING_EDGE_KIND_TOP_UNDERSIDE) {
        if (!IsEitherInvulnerableTimerSet(toucher) && GetBlueShellSlideKind(toucher) != 1) {
            toucher->TryTakeDamage(edgeMover, 0, 0x4000, 0);
        }
    }
    if (edgeMover->mIsHorizontal != 0) {
        return;
    }
    if (edgeMover->mAxisSpeed < 0) {
        toucher->mMoverPushedSideBits |= SLOT_PLAYER_MOVER_PUSHED_SIDE_GROUND;
    }
}

void ResolveEdgeSideContact(DamagingEdgeMover *edgeMover, SlotPlayer *toucher) {
    if (gCourseEndFlags & COURSE_END_SLOT_BITS) {
        return;
    }
    if (IsGroupEqual(toucher->mGroup, 2)) {
        s32 pushCenter = edgeMover->mBodyCorners[0].mX;
        pushCenter += edgeMover->mBodyCorners[1].mX;
        pushCenter = edgeMover->mPos.x + (pushCenter >> 1);
        s32 pushedHorizontal = toucher->mPos.x;
        if (edgeMover->mIsHorizontal != 0) {
            pushCenter += edgeMover->mAxisOffset;
        }
        if (pushedHorizontal < pushCenter) {
            (toucher)->mPushedSideBits |= COLLIDER_PUSHED_SIDE_LEFT_OF_CENTER;
        } else {
            (toucher)->mPushedSideBits |= COLLIDER_PUSHED_SIDE_RIGHT_OF_CENTER;
        }
        return;
    }
    if (!IsGroupEqual(toucher->mGroup, 1)) {
        return;
    }
    s32 cornerSum = edgeMover->mBodyCorners[0].mX;
    cornerSum += edgeMover->mBodyCorners[1].mX;
    s32 bodyCenter = edgeMover->mPos.x;
    bodyCenter += cornerSum >> 1;
    s32 toucherHorizontal = toucher->mPos.x;
    if (edgeMover->mIsHorizontal != 0) {
        bodyCenter += edgeMover->mAxisOffset;
    }
    if (toucherHorizontal < bodyCenter) {
        if (edgeMover->mEdgeKind == DAMAGING_EDGE_KIND_LEFT || edgeMover->mEdgeKind == DAMAGING_EDGE_KIND_BOTH_SIDES) {
            if (!IsEitherInvulnerableTimerSet(toucher) && GetBlueShellSlideKind(toucher) != 1) {
                toucher->TryTakeDamage(edgeMover, 0, 0x4000, 0);
            }
        }
    } else {
        if (edgeMover->mEdgeKind == DAMAGING_EDGE_KIND_RIGHT || edgeMover->mEdgeKind == DAMAGING_EDGE_KIND_BOTH_SIDES) {
            if (!IsEitherInvulnerableTimerSet(toucher) && GetBlueShellSlideKind(toucher) != 1) {
                toucher->TryTakeDamage(edgeMover, 0, 0x4000, 0);
            }
        }
    }
    if (edgeMover->mIsHorizontal == 0) {
        return;
    }
    if (toucherHorizontal < bodyCenter) {
        if (edgeMover->mAxisSpeed < 0) {
            toucher->mMoverPushedSideBits |= SLOT_PLAYER_MOVER_PUSHED_SIDE_LEFT_WALL;
        }
    } else {
        if (edgeMover->mAxisSpeed > 0) {
            toucher->mMoverPushedSideBits |= SLOT_PLAYER_MOVER_PUSHED_SIDE_RIGHT_WALL;
        }
    }
}

BOOL DamagingEdgeMover::AdvanceStill(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
    }
    return TRUE;
}

BOOL DamagingEdgeMover::AdvanceSpeedUp(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mCurrentSpeedPerFrame = mCurrentLeg->mSpeedPerFrame;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mAxisSpeed = mAxisSpeed + mCurrentSpeedPerFrame;
        mAxisOffset = mAxisOffset + mAxisSpeed;
        mCurrentFuncTimer--;
        if (mCurrentFuncTimer == 0) {
            u16 cruiseFrameCount = mCruiseFrameCount;
            if (cruiseFrameCount != 0) {
                mCurrentFuncTimer = cruiseFrameCount;
                SetCurrentFunc(&DamagingEdgeMover::AdvanceCruise, 0);
            } else {
                mCurrentFuncTimer = mRampFrameCount;
                SetCurrentFunc(&DamagingEdgeMover::AdvanceSlowDown, 0);
            }
        }
    }
    return TRUE;
}

BOOL DamagingEdgeMover::AdvanceCruise(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mAxisSpeed = mCurrentLeg->mCruiseSpeed;
        mCurrentSpeedPerFrame = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mAxisOffset = mAxisOffset + mAxisSpeed;
        mCurrentFuncTimer--;
        if (mCurrentFuncTimer == 0) {
            mCurrentFuncTimer = mRampFrameCount;
            SetCurrentFunc(&DamagingEdgeMover::AdvanceSlowDown, 0);
        }
    }
    return TRUE;
}

BOOL DamagingEdgeMover::AdvanceSlowDown(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mCurrentSpeedPerFrame = -mCurrentLeg->mSpeedPerFrame;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mAxisSpeed = mAxisSpeed + mCurrentSpeedPerFrame;
        mAxisOffset = mAxisOffset + mAxisSpeed;
        mCurrentFuncTimer--;
        if (mCurrentFuncTimer == 0) {
            mCurrentFuncTimer = mCurrentLeg->mPauseFrameCount;
            SetCurrentFunc(&DamagingEdgeMover::AdvancePause, 0);
        }
    }
    return TRUE;
}

BOOL DamagingEdgeMover::AdvancePause(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mAxisSpeed = 0;
        mAxisOffset = mCurrentLeg->mEndOffset;
    } else if (mCurrentFuncStep == FUNC_STEP_EXIT) {
        s32 nextLegIndex = (mLegIndex + 1) & 1;
        mLegIndex = nextLegIndex;
        mCurrentLeg = &mTravelLegs[nextLegIndex];
    } else {
        mCurrentFuncTimer--;
        if (mCurrentFuncTimer == 0) {
            mCurrentFuncTimer = mRampFrameCount;
            SetCurrentFunc(&DamagingEdgeMover::AdvanceSpeedUp, 0);
        }
    }
    return TRUE;
}

BOOL DamagingEdgeMover::EnterFuncByCyclePosition() {
    s32 cruiseFrameCount;
    s32 phaseEnd;
    s32 rampFrameCount;
    TravelLeg *firstLeg;
    TravelLeg *secondLeg;
    s32 secondSpeedPerFrame;
    s32 phaseStart;
    s32 secondPhaseStart;
    s32 firstLegTravel;
    s32 secondLegTravel;
    s32 firstSpeedPerFrame;
    s32 frameCounter;
    s32 secondSlowDownEnd;
    u32 cyclePosition;
    s32 firstRampSpeed;
    s32 phaseElapsed;
    s32 area;
    s32 legCruiseSpeed;
    s32 total;
    u32 span;
    s32 rampElapsed;
    s32 secondRampSpeed;
    s32 posC;
    cruiseFrameCount = mCruiseFrameCount;
    rampFrameCount = mRampFrameCount;
    span = cruiseFrameCount * 2 + rampFrameCount * 4;
    span += mTravelLegs[0].mPauseFrameCount;
    span += mTravelLegs[1].mPauseFrameCount;
    frameCounter = gCourseFrames;
    if (span == 0) {
        cyclePosition = 0;
    } else {
        cyclePosition = FX_ModS32(frameCounter & 0x7fffffff, span);
    }
    firstLeg = mCurrentLeg;
    phaseEnd = rampFrameCount;
    firstLegTravel = 0;
    firstSpeedPerFrame = firstLeg->mSpeedPerFrame;
    if (cyclePosition < rampFrameCount) {
        mCurrentFuncTimer = rampFrameCount - cyclePosition;
        firstRampSpeed = firstSpeedPerFrame * cyclePosition;
        mAxisSpeed = firstRampSpeed;
        mAxisOffset += (s32) (cyclePosition * firstRampSpeed) >> 1;
        return SetCurrentFunc(&DamagingEdgeMover::AdvanceSpeedUp, 0);
    }
    firstLegTravel += (rampFrameCount * (firstSpeedPerFrame * rampFrameCount)) >> 1;
    phaseStart = rampFrameCount;
    if (cruiseFrameCount != 0) {
        phaseEnd = rampFrameCount + cruiseFrameCount;
        if (cyclePosition < phaseEnd) {
            phaseElapsed = cyclePosition - rampFrameCount;
            mCurrentFuncTimer = cruiseFrameCount - phaseElapsed;
            area = mCurrentLeg->mCruiseSpeed * phaseElapsed;
            area += firstLegTravel;
            mAxisOffset += area;
            return SetCurrentFunc(&DamagingEdgeMover::AdvanceCruise, 0);
        }
        phaseStart = phaseEnd;
        firstLegTravel += firstLeg->mCruiseSpeed * cruiseFrameCount;
    }
    phaseEnd += rampFrameCount;
    if (cyclePosition < phaseEnd) {
        phaseElapsed = cyclePosition - phaseStart;
        mCurrentFuncTimer = rampFrameCount - phaseElapsed;
        legCruiseSpeed = mCurrentLeg->mCruiseSpeed;
        area = firstSpeedPerFrame * phaseElapsed;
        mAxisSpeed = legCruiseSpeed - area;
        total = legCruiseSpeed * phaseElapsed - ((phaseElapsed * area) >> 1);
        total += firstLegTravel;
        mAxisOffset += total;
        return SetCurrentFunc(&DamagingEdgeMover::AdvanceSlowDown, 0);
    }
    span = firstLeg->mPauseFrameCount;
    phaseStart = phaseEnd;
    phaseEnd += span;
    if (cyclePosition < phaseEnd) {
        mCurrentFuncTimer = span - (cyclePosition - phaseStart);
        return SetCurrentFunc(&DamagingEdgeMover::AdvancePause, 0);
    }
    phaseStart = phaseEnd;
    phaseEnd += rampFrameCount;
    mAxisOffset = firstLeg->mEndOffset;
    mLegIndex = 1;
    mCurrentLeg = &mTravelLegs[mLegIndex];
    secondLeg = mCurrentLeg;
    secondSpeedPerFrame = secondLeg->mSpeedPerFrame;
    secondLegTravel = 0;
    if (cyclePosition < phaseEnd) {
        rampElapsed = cyclePosition - phaseStart;
        mCurrentFuncTimer = rampFrameCount - rampElapsed;
        secondRampSpeed = secondSpeedPerFrame * rampElapsed;
        mAxisSpeed = secondRampSpeed;
        mAxisOffset += (rampElapsed * secondRampSpeed) >> 1;
        return SetCurrentFunc(&DamagingEdgeMover::AdvanceSpeedUp, 0);
    }
    secondLegTravel += (rampFrameCount * (secondSpeedPerFrame * rampFrameCount)) >> 1;
    secondPhaseStart = phaseEnd;
    if (cruiseFrameCount != 0) {
        phaseEnd += cruiseFrameCount;
        if (cyclePosition < phaseEnd) {
            posC = cyclePosition - secondPhaseStart;
            mCurrentFuncTimer = cruiseFrameCount - posC;
            area = mCurrentLeg->mCruiseSpeed * posC;
            area += secondLegTravel;
            mAxisOffset += area;
            return SetCurrentFunc(&DamagingEdgeMover::AdvanceCruise, 0);
        }
        secondPhaseStart = phaseEnd;
        secondLegTravel = secondLeg->mCruiseSpeed * cruiseFrameCount + secondLegTravel;
    }
    secondSlowDownEnd = phaseEnd + rampFrameCount;
    if (cyclePosition < secondSlowDownEnd) {
        posC = cyclePosition - secondPhaseStart;
        mCurrentFuncTimer = rampFrameCount - posC;
        legCruiseSpeed = mCurrentLeg->mCruiseSpeed;
        area = secondSpeedPerFrame * posC;
        mAxisSpeed = legCruiseSpeed - area;
        total = legCruiseSpeed * posC - ((posC * area) >> 1);
        total += secondLegTravel;
        mAxisOffset += total;
        return SetCurrentFunc(&DamagingEdgeMover::AdvanceSlowDown, 0);
    }
    posC = secondLeg->mPauseFrameCount - (cyclePosition - secondSlowDownEnd);
    if (posC == 0) {
        posC = 1;
    }
    mCurrentFuncTimer = posC;
    return SetCurrentFunc(&DamagingEdgeMover::AdvancePause, 0);
}

const ColliderParams gDamagingEdgeSpanColliderParams = {0, 0, 0, 0x8000, 4, 0, 0x81, 0, 0, ResolveEdgeColliderContact};
ProcessKindRecord gDamagingEdgeMoverRecord = {{CreateDamagingEdgeMover, 0xa8, 0xcf}, LoadDamagingEdgeMoverFiles};

inline void DamagingEdgeMover::InitBounds(u32 parameter, u32 isHorizontal) {
    if (isHorizontal != 0) {
        mBounds.InitWithBounds(this, mAxisOffset + mBodyCorners[0].mX, mBodyCorners[0].mY,
                               mAxisOffset + mBodyCorners[1].mX, mBodyCorners[1].mY, ResolveEdgeTopContact,
                               (BoundsContactFn) ResolveEdgeUndersideContact, (BoundsContactFn) ResolveEdgeSideContact,
                               0, 0xff, NULL);
    } else {
        mBounds.InitWithBounds(this, mBodyCorners[0].mX, mAxisOffset + mBodyCorners[0].mY, mBodyCorners[1].mX,
                               mAxisOffset + mBodyCorners[1].mY, ResolveEdgeTopContact,
                               (BoundsContactFn) ResolveEdgeUndersideContact, (BoundsContactFn) ResolveEdgeSideContact,
                               0, 0xff, NULL);
    }
    mBounds.mOptionFlags = BOUNDS_OPTION_FLAG_STORE_PENDING_SHIFT;
    switch ((parameter & 0x60000000) >> 29) {
        case DAMAGING_EDGE_SCAN_MODE_NO_TOP_AND_SIDE:
            mBounds.mScanFlags = BOUNDS_SCAN_FLAG_NO_TOP_CONTACT | BOUNDS_SCAN_FLAG_NO_SIDE_CONTACT;
            break;
        case DAMAGING_EDGE_SCAN_MODE_NO_UNDERSIDE:
            mBounds.mScanFlags = BOUNDS_SCAN_FLAG_NO_UNDERSIDE_CONTACT;
            break;
    }
}

inline void DamagingEdgeMover::InitViewBounds(s32 width, s32 negHeight, s32 travelCount) {
    mViewBounds.mOffsetX = width >> 1;
    mViewBounds.mOffsetY = negHeight >> 1;
    mViewBounds.mHalfWidth = width >> 1;
    mViewBounds.mHalfHeight = -negHeight >> 1;
    if (mIsHorizontal != 0) {
        mViewBoundsSize.mX = (travelCount << 5) + 0x100;
        mViewBoundsSize.mY = 0x100;
    } else {
        mViewBoundsSize.mX = 0x100;
        mViewBoundsSize.mY = (travelCount << 5) + 0x100;
    }
}

inline void DamagingEdgeMover::InitDrawOffset(u32 edgeKind, u32 widthCount, s32 negHeightCount) {
    mDrawOffset.mX = widthCount << 15;
    mDrawOffset.mY = negHeightCount << 15;
    switch (edgeKind) {
        case DAMAGING_EDGE_KIND_TOP:
            mDrawOffset.mY -= 0x8000;
            break;
        case DAMAGING_EDGE_KIND_UNDERSIDE:
            mDrawOffset.mY += 0x8000;
            break;
        case DAMAGING_EDGE_KIND_RIGHT:
            mDrawOffset.mX -= 0x8000;
            break;
        case DAMAGING_EDGE_KIND_LEFT:
            mDrawOffset.mX += 0x8000;
            break;
    }
}

s32 DamagingEdgeMover::TryInitOnCreate() {
    if (!TryCreateFittedHeap(0x40, gProcessHeap)) {
        return FALSE;
    }
    mPendingReactions = 1;
    mPos.z = 0;
    mCurrentSpeedPerFrame = 0;
    mAxisSpeed = 0;
    mAxisOffset = 0;
    u32 isHorizontal = (mCreationParam & 0x10000000) >> 28;
    u32 edgeKind = (mCreationParam & 0x7000000) >> 24;
    u32 parameter = mCreationParam;
    mIsHorizontal = isHorizontal;
    mEdgeKind = edgeKind;
    u32 widthCount = (parameter & 0xf) + 1;
    u32 minWidthCount;
    switch (edgeKind) {
        case DAMAGING_EDGE_KIND_RIGHT:
        case DAMAGING_EDGE_KIND_LEFT:
            minWidthCount = 3;
            break;
        case DAMAGING_EDGE_KIND_BOTH_SIDES:
            minWidthCount = 4;
            break;
        default:
            minWidthCount = 2;
            break;
    }
    if (widthCount < minWidthCount) {
        widthCount = minWidthCount;
    }
    s32 width = widthCount << 16;
    mUnk_8a4 = width;
    u32 heightCount = ((parameter & 0xf0) >> 4) + 1;
    u32 minHeightCount;
    switch (edgeKind) {
        case DAMAGING_EDGE_KIND_TOP:
        case DAMAGING_EDGE_KIND_UNDERSIDE:
            minHeightCount = 2;
            break;
        case DAMAGING_EDGE_KIND_TOP_UNDERSIDE:
            minHeightCount = 3;
            break;
        default:
            minHeightCount = 1;
            break;
    }
    if (heightCount < minHeightCount) {
        heightCount = minHeightCount;
    }
    s32 negHeightCount = -heightCount;
    s32 negHeight = negHeightCount << 16;
    SetupEdgeColliders(widthCount, heightCount);
    UpdateEdgeColliderOffsets();
    AddEdgeColliders(edgeKind);
    SetupSideLines(widthCount);
    UpdateSideLineOffsets();
    AddSideLines(edgeKind);
    SetupBodyCorners(edgeKind, widthCount, heightCount);
    s32 centerHeightCount = heightCount - 1;
    s32 centerWidthCount = widthCount - 2;
    switch (edgeKind) {
        case DAMAGING_EDGE_KIND_TOP:
        case DAMAGING_EDGE_KIND_UNDERSIDE:
            centerHeightCount -= 1;
            break;
        case DAMAGING_EDGE_KIND_TOP_UNDERSIDE:
            centerHeightCount -= 2;
            break;
        case DAMAGING_EDGE_KIND_RIGHT:
        case DAMAGING_EDGE_KIND_LEFT:
            centerWidthCount -= 1;
            break;
        case DAMAGING_EDGE_KIND_BOTH_SIDES:
            centerWidthCount -= 2;
            break;
    }
    mNinePartQuad.SetupSize(centerWidthCount, centerHeightCount, gDamagingEdgeQuadBits[edgeKind & 7]);
    InitDrawOffset(edgeKind, widthCount, negHeightCount);
    s32 travelCount = (parameter & 0x7000) >> 12;
    s32 travel = travelCount << 16;
    if (parameter & 0x8000) {
        travel = -travel;
        mLimitMin = travel;
        mLimitMax = 0;
    } else {
        mLimitMin = 0;
        mLimitMax = travel;
    }
    s32 legEndOffset = 0;
    mTravelLegs[1].mEndOffset = legEndOffset;
    legEndOffset += travel;
    mTravelLegs[0].mEndOffset = legEndOffset;
    s32 pauseCodeLow = (parameter & 0xf0000) >> 16;
    s32 pauseCodeHigh = (parameter & 0xf00000) >> 20;
    if (travel < 0) {
        mTravelLegs[0].mPauseFrameCount = (pauseCodeHigh + 1) << 4;
        mTravelLegs[1].mPauseFrameCount = (pauseCodeLow + 1) << 4;
    } else {
        mTravelLegs[0].mPauseFrameCount = (pauseCodeLow + 1) << 4;
        mTravelLegs[1].mPauseFrameCount = (pauseCodeHigh + 1) << 4;
    }
    const TravelSpeedRow *speedRow = &gDamagingEdgeSpeedRows[(parameter & 0x300) >> 8];
    mTargetVelocity.SetComponents(0, -speedRow->mCruiseSpeed, 0);
    if (travel < 0) {
        mTravelLegs[0].mCruiseSpeed = -speedRow->mCruiseSpeed;
        mTravelLegs[0].mSpeedPerFrame = -speedRow->mSpeedPerFrame;
        mTravelLegs[1].mCruiseSpeed = speedRow->mCruiseSpeed;
        mTravelLegs[1].mSpeedPerFrame = speedRow->mSpeedPerFrame;
    } else {
        mTravelLegs[0].mCruiseSpeed = speedRow->mCruiseSpeed;
        mTravelLegs[0].mSpeedPerFrame = speedRow->mSpeedPerFrame;
        mTravelLegs[1].mCruiseSpeed = -speedRow->mCruiseSpeed;
        mTravelLegs[1].mSpeedPerFrame = -speedRow->mSpeedPerFrame;
    }
    s32 cruiseFrameCount = travelCount - 1;
    cruiseFrameCount *= speedRow->mCruiseFramesPerTravelCount;
    mCruiseFrameCount = cruiseFrameCount;
    mRampFrameCount = speedRow->mRampFrameCount;
    mCurrentFuncTimer = 0;
    mLegIndex = 0;
    mCurrentLeg = &mTravelLegs[mLegIndex];
    mCurrentFunc = 0;
    if (travelCount != 0) {
        EnterFuncByCyclePosition();
    } else {
        SetCurrentFunc(&DamagingEdgeMover::AdvanceStill, 0);
    }
    InitViewBounds(width, negHeight, travelCount);
    InitBounds(parameter, isHorizontal);
    mBounds.AddToList();
    return TRUE;
}

BOOL DamagingEdgeMover::AdvanceNormalState() {
    if (!(u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
        if (RequestEndIfOutOfBounds(0)) {
            return TRUE;
        }
    }
    AdvanceCurrentFunc(0);
    if (mAxisOffset < mLimitMin) {
        mAxisOffset = mLimitMin;
    } else if (mAxisOffset > mLimitMax) {
        mAxisOffset = mLimitMax;
    }
    UpdateEdgeColliderOffsets();
    UpdateSideLineOffsets();
    UpdateSideLinePoints();
    {
        PlaneVector *boundsTopLeft = &mBounds.mLocalTopLeft;
        PlaneVector *boundsBottomRight = &mBounds.mLocalBottomRight;
        PlaneVector topLeft;
        topLeft.mX = boundsTopLeft->mX;
        topLeft.mY = boundsTopLeft->mY;
        PlaneVector bottomRight;
        bottomRight.mX = boundsBottomRight->mX;
        bottomRight.mY = boundsBottomRight->mY;
        if (mIsHorizontal != 0) {
            topLeft.mX = mAxisOffset + mBodyCorners[0].mX;
            bottomRight.mX = mAxisOffset + mBodyCorners[1].mX;
        } else {
            topLeft.mY = mAxisOffset + mBodyCorners[0].mY;
            bottomRight.mY = mAxisOffset + mBodyCorners[1].mY;
        }
        PlaneVector newTopLeft(topLeft);
        PlaneVector newBottomRight(bottomRight);
        mBounds.SetLocalBoundsFromVectors(&newTopLeft, &newBottomRight, NULL);
    }
    mBounds.RefreshBounds();
    return TRUE;
}

s32 DamagingEdgeMover::DrawObject() {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    Vector drawPos(mPos);
    CallWrapPositionFunc(&drawPos, NULL, 1);
    if (mIsHorizontal != 0) {
        drawPos.x = drawPos.x + mAxisOffset;
    } else {
        drawPos.y = drawPos.y + mAxisOffset;
    }
    drawPos.x = drawPos.x + mDrawOffset.mX;
    drawPos.y = drawPos.y + mDrawOffset.mY;
    drawPos.x = drawPos.x + 0x800;
    drawPos.y = drawPos.y + 0x800;
    drawPos.z = drawPos.z + 0x800;
    drawPos.x = drawPos.x & ~0xfff;
    drawPos.y = drawPos.y & ~0xfff;
    DrawNinePartQuad(&mNinePartQuad, &drawPos);
    return TRUE;
}

s32 DamagingEdgeMover::Release() {
    mBounds.RemoveFromList();
    RemoveEdgeColliders();
    RemoveSideLines();
    return TRUE;
}

BOOL DamagingEdgeMover::IsOutsideView() {
    if (mAlwaysInView != 0) {
        return FALSE;
    }
    if (mBehaviorState == BEHAVIOR_STATE_BEING_CARRIED) {
        return FALSE;
    }
    Vector viewPos(mPos);
    if (mIsHorizontal != 0) {
        viewPos.x = viewPos.x + mAxisOffset;
    } else {
        viewPos.y = viewPos.y + mAxisOffset;
    }
    if (IsBoundsOutsideView(&viewPos, &mViewBounds, gCurrentSlot)) {
        return TRUE;
    }
    return FALSE;
}

s32 DamagingEdgeMover::ComputeBodyLeftX() {
    s32 bodyLeft = mPos.x + mBodyCorners[0].mX;
    if (mIsHorizontal != 0) {
        bodyLeft += mAxisOffset;
    }
    return bodyLeft;
}

s32 DamagingEdgeMover::ComputeBodyRightX() {
    s32 bodyRight = mPos.x + mBodyCorners[1].mX;
    if (mIsHorizontal != 0) {
        bodyRight += mAxisOffset;
    }
    return bodyRight;
}
