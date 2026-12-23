#include "ov118/w_turntable.h"
#include "main/sound_requests.h"
#include "registers.h"
#include "ov000/reactive_object.h"
#include "ov010/hanging_strip.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "main/smoothed_value.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "neighbor_slope_rules.h"
#include "autoload_2/process_create_delete.h"
#include "ov118/common.h"
#include "ov118/dipping_surface.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/display_and_geometry_init.h"
#include "geometry_flush_and_node_opcodes.h"
#include "background_pointer_getters.h"
#include "autoload_3/transition_view_and_toon_state.h"

void Dip::NopAdvance() {}

void Dip::AdvanceEaseToLowestY() {
    s32 currentY = mPos.mY;
    s32 lowestY = mLowestY;
    s32 lowestYGap = lowestY - currentY;
    if (lowestYGap >= 0) {
        mIsGiant = 0;
        mAdvanceFunc = &Dip::NopAdvance;
        return;
    }
    s32 easeStep = (lowestYGap >> 3) - 0x200;
    if (easeStep < -0x2000) {
        easeStep = -0x2000;
    }
    currentY += easeStep;
    if (currentY < lowestY) {
        currentY = lowestY;
    }
    mPos.mY = currentY;
}

void Dip::Reset(s32 surfaceY) {
    mAdvanceFunc = &Dip::NopAdvance;
    mPos.mX = 0;
    mPos.mY = 0;
    mLowestY = 0;
    mSurfaceY = surfaceY;
    mPlayerSlot = 0;
    mIsGiant = 0;
}

void Dip::Start(PlaneVector *position, u32 slot, s32 minLowestY) {
    if (mAdvanceFunc == &Dip::AdvanceEaseToLowestY) {
        return;
    }
    if (slot >= 2) {
        return;
    }
    SlotPlayer *player = GetObjectBySlot(slot);
    if (player == NULL) {
        return;
    }
    BOOL isGiant = player->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
    if (isGiant) {
        mIsGiant = 1;
    } else {
        mIsGiant = 0;
    }
    mPos.mX = position->mX;
    mPos.mY = position->mY;
    mPlayerSlot = slot;
    s32 lowestY = position->mY - 0x20000;
    if (lowestY < minLowestY) {
        lowestY = minLowestY;
    }
    mLowestY = lowestY;
    mAdvanceFunc = &Dip::AdvanceEaseToLowestY;
}

static inline s32 ComputeMinLowestYFromBottom(s32 bottom) {
    return bottom + 0x8000;
}

BOOL Dip::TryGetPos(PlaneVector *outPos) {
    if (mAdvanceFunc == &Dip::NopAdvance) {
        return FALSE;
    }
    outPos->mX = mPos.mX;
    outPos->mY = mPos.mY;
    return TRUE;
}

Segment::Segment() {}

Dip::Dip() {}

Process *CreateDippingSurface(void) {
    return new DippingSurface;
}

void DippingSurface::InitSegments(s32 bottom) {
    s32 leftEdge = 0;
    s32 rightEdge = 0;
    Segment *segment = mSegments;
    Segment *segmentsEnd = mSegmentsEnd;
    do {
        rightEdge += 0x10000;
        segment->mBounds.InitWithBounds(this, leftEdge, 0, rightEdge, bottom, NULL, NULL, NULL, 0, 0, NULL);
        segment->mBounds.AddToList();
        segment->mRiseSpeed = 0x200;
        segment->mTimer = 0;
        segment++;
        leftEdge += 0x10000;
    } while (segment < segmentsEnd);
}

void DippingSurface::UpdateSegmentBounds() {
    Segment *segment = mSegments;
    Segment *segmentsEnd = mSegmentsEnd;
    do {
        segment->mBounds.RefreshBounds();
        segment++;
    } while (segment < segmentsEnd);
}

void DippingSurface::RemoveSegmentsFromList() {
    Segment *segment = mSegments;
    Segment *segmentsEnd = mSegmentsEnd;
    do {
        segment->mBounds.RemoveFromList();
        segment++;
    } while (segment < segmentsEnd);
}

void DippingSurface::UpdateSegmentRise() {
    Segment *segment = mSegments;
    Segment *segmentsEnd = mSegmentsEnd;
    do {
        PlaneVector *localTopLeft = &segment->mBounds.mLocalTopLeft;
        PlaneVector top = *localTopLeft;
        PlaneVector *localBottomRight = &segment->mBounds.mLocalBottomRight;
        PlaneVector bottom = *localBottomRight;
        if (segment->mTimer != 0) {
            top.mY += 0x200;
            segment->mTimer--;
        } else {
            s32 riseSpeed = segment->mRiseSpeed + 0x500;
            if (riseSpeed > 0x2800) {
                riseSpeed = 0x2800;
            }
            segment->mRiseSpeed = riseSpeed;
            s32 riseStep = (-top.mY >> 4) + 0x200;
            if (riseStep > 0x2800) {
                riseStep = 0x2800;
            }
            if (riseSpeed <= riseStep) {
                riseStep = riseSpeed;
            }
            top.mY += riseStep;
        }
        if (top.mY > 0) {
            top.mY = 0;
        }
        PlaneVector newTopLeft = top;
        PlaneVector newBottomRight = bottom;
        segment->mBounds.SetLocalBoundsFromVectors(&newTopLeft, &newBottomRight, NULL);
        segment++;
    } while (segment < segmentsEnd);
}

void DippingSurface::UpdateContactsAndStartDips() {
    Segment *segmentsEnd = mSegmentsEnd;
    Segment *segment = mSegments;
    do {
        for (TileContact *contact = segment->mBounds.mAttachedContacts[0]; contact != NULL;
             contact = contact->mNextAttached[0]) {
            SlotPlayerState *owner = (SlotPlayerState *) contact->mOwner;
            if (owner != NULL && owner->mGroup == 1) {
                Vector *position = &owner->mPos;
                position->y = segment->mBounds.mLocalTopLeft.mY + mPos.y;
                if (owner->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) {
                    s8 slot = owner->mOwnerSlot;
                    if ((u32) slot < 2) {
                        PlaneVector dipPos;
                        dipPos.mX = position->x;
                        dipPos.mX = dipPos.mX - mPos.x;
                        dipPos.mY = position->y;
                        dipPos.mY = dipPos.mY - mPos.y;
                        mDips[slot].Start(&dipPos, slot, mMinLowestY);
                    }
                }
            }
        }
        segment++;
    } while (segment < segmentsEnd);
}

void DippingSurface::InitControlPoints() {
    PlaneVector *pointCursor = mControlPoints;
    s32 horizontalPos = 0;
    PlaneVector *pointsEnd = &mControlPoints[mSegmentCount * 2 + 2];
    mControlPointsEnd = pointsEnd;
    do {
        pointCursor[0].mX = horizontalPos;
        pointCursor[0].mY = 0;
        pointCursor[1].mX = horizontalPos;
        pointCursor[1].mY = 0;
        pointCursor += 2;
        horizontalPos += 0x10000;
    } while (pointCursor < pointsEnd);
}

void DippingSurface::ResetDips() {
    s32 surfaceY = mPos.y;
    Dip *dip = mDips;
    Dip *dipsEnd = dip + 2;
    do {
        dip->Reset(surfaceY);
        dip++;
    } while (dip < dipsEnd);
}

void DippingSurface::AdvanceDips() {
    Dip *dip = mDips;
    Dip *dipsEnd = dip + 2;
    do {
        (dip->*(dip->mAdvanceFunc))();
        dip++;
    } while (dip < dipsEnd);
}

void DippingSurface::LowerSegmentsToDips() {
    u32 segmentCount = mSegmentCount;
    s32 segmentIndex;
    s32 lastSegmentIndex;
    Segment *segment;
    Dip *dip = mDips;
    Dip *dipsEnd = dip + 2;
    do {
        PlaneVector dipPos;
        if (dip->TryGetPos(&dipPos)) {
            s32 dipHorizontalPos = dipPos.mX;
            if (dip->mIsGiant) {
                segmentIndex = dipHorizontalPos - 0x18000;
            } else {
                segmentIndex = dipHorizontalPos - 0x8000;
            }
            segmentIndex = segmentIndex - 0x800;
            segmentIndex >>= 16;
            switch (dip->mIsGiant) {
                default:
                    lastSegmentIndex = segmentIndex + 3;
                    break;

                case 0:
                    lastSegmentIndex = segmentIndex + 1;
                    break;
            }

            segment = &mSegments[segmentIndex];
            do {
                if (segmentIndex < segmentCount) {
                    PlaneVector *localTopLeft = &segment->mBounds.mLocalTopLeft;
                    PlaneVector top = *localTopLeft;
                    if (top.mY > dipPos.mY) {
                        top.mY = dipPos.mY;
                        PlaneVector *localBottomRight = &segment->mBounds.mLocalBottomRight;
                        PlaneVector bottom = *localBottomRight;
                        {
                            PlaneVector newTopLeft = top;
                            PlaneVector newBottomRight = bottom;
                            segment->mBounds.SetLocalBoundsFromVectors(&newTopLeft, &newBottomRight, NULL);
                        }
                        segment->mRiseSpeed = 0x200;
                        segment->mTimer = 0x60;
                    }
                }
                segment++;
                segmentIndex++;
            } while (segmentIndex < lastSegmentIndex + 1);
        }
        dip++;
    } while (dip < dipsEnd);
}

void DippingSurface::CopyHeightsToControlPoints() {
    PlaneVector *pointCursor = &mControlPoints[1];
    Segment *segmentsEnd = mSegmentsEnd;
    Segment *segment = mSegments;
    do {
        s32 height = segment->mBounds.mLocalTopLeft.mY;
        segment++;
        pointCursor[0].mY = height;
        pointCursor[1].mY = height;
        pointCursor += 2;
    } while (segment < segmentsEnd);
}

s32 DippingSurface::TryInitOnCreate() {
    mSegmentsEnd = NULL;
    mPendingReactions = 1;
    mPos.z = 0xc0000;
    u32 creationValue = mCreationParam;
    s32 segmentCount = (creationValue & 0xf) + 1;
    u32 bottom = -(((creationValue & 0xf0) >> 4) + 1) << 16;
    mSegmentCount = segmentCount;
    mSegmentsEnd = &mSegments[segmentCount];
    mMinLowestY = ComputeMinLowestYFromBottom(bottom);
    SetVertexCoord(&mBottomCoord, bottom);
    InitSegments(bottom);
    ResetDips();
    InitControlPoints();
    return 1;
}

BOOL DippingSurface::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceDips();
    UpdateSegmentRise();
    LowerSegmentsToDips();
    UpdateContactsAndStartDips();
    UpdateSegmentBounds();
    CopyHeightsToControlPoints();
    return TRUE;
}

s32 DippingSurface::DrawObject() {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    DrawVertexStrip(&mBottomCoord, &mPos, mControlPoints, mControlPointsEnd, mCurvePoints);
    return TRUE;
}

s32 DippingSurface::Release() {
    if (mSegmentsEnd != NULL) {
        RemoveSegmentsFromList();
    }
    return TRUE;
}

ProcessKindRecord gDippingSurfaceRecord = {{CreateDippingSurface, 0xc7, 0xf6}, 0};
