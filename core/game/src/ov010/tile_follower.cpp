#include "ov010/quad_grid.h"
#include "fixed12.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "ov010/tiled_part_quad_bar.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/file_slot_loading.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/smoothed_value.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "model_set_and_texture_getters.h"
#include "geometry_flush_and_node_opcodes.h"
#include "fixed_vector_math_3.h"
#include "ov010/common.h"
#include "ov010/tile_follower.h"
#include "fixed_arctangent.h"
#include "main/main_oam_entries.h"
#include "ov010/model_projectile_fourth_kind_model.h"
#include "ov010/model_projectile_bone_0_kind_model.h"
#include "ov010/model_projectile.h"
#include "ov010/countdown_timer.h"
#include "ov010/bare_reactive_object.h"
#include "ov000/reactive_object.h"
#include "main/sound_requests.h"
#include "ov010/slot_player.h"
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
#include "ov010/rider_platform.h"
#include "ov010/platform_ref.h"
#include "ov010/load_three_part_quad_texture_file.h"
#include "main/halt_screen_and_irq_wait.h"
#include "angle.h"

static inline s32 GetPlaneXVolatile(PlaneVector *planeVector) {
    return *((volatile s32 *) (&planeVector->mX));
}

void TileFollower::ReverseSpeed() {
    mSpeed = -mSpeed;
    mReversed ^= 1;
}

void TileFollower::ClearBlockOffsets() {
    PlaneVector *offset = mBlockOffsets;
    PlaneVector *offsetsEnd = &mBlockOffsets[3];
    do {
        offset->mX = 0;
        offset->mY = 0;
        offset++;
    } while (offset < offsetsEnd);
}

BOOL TileFollower::TryReverseOnBlock() {
    PlaneVector *offset = mBlockOffsets;
    PlaneVector *offsetsEnd = &mBlockOffsets[3];
    do {
        PlaneVector probePos;
        probePos.mX = mPos.mX;
        probePos.mY = mPos.mY;
        probePos.mX += offset->mX;
        probePos.mY += offset->mY;
        probePos.mY += 0x10000;
        probePos.mY &= -0x10000;
        if (GetTileValueAtFixedPos(probePos.mX, probePos.mY) == 0x22) {
            if (mNoReverseOnBlock == 0) {
                ReverseSpeed();
            }
            mBlockedFlags |= 1;
            return TRUE;
        }
        offset++;
    } while (offset < offsetsEnd);
    return FALSE;
}

BOOL TileFollower::TryGetCrossingOnSlopeLine(s32 lineSlope, s32 xLimit, PlaneVector *prevPos, PlaneVector *pos,
                                             PlaneVector *outPoint) {
    PlaneVector crossing;
    PlaneVector delta = ComputePairDifference(pos, &prevPos->mX);
    s32 posHorizontal;
    if (delta.mX != 0) {
        s32 stepSlope = FX_Div(delta.mY, delta.mX);
        s32 stepIntercept = pos->mY - MUL_FIXED12_ROUNDED(stepSlope, pos->mX);
        s32 slopeDifference = lineSlope - stepSlope;
        if (slopeDifference != 0) {
            s32 crossingX = FX_Div(stepIntercept, slopeDifference);
            crossing.mX = crossingX;
            crossing.mY = MUL_FIXED12_ROUNDED(lineSlope, crossingX);
        } else {
            if (stepIntercept != 0) {
                return FALSE;
            }
            crossing.mX = GetPlaneXVolatile(pos);
            crossing.mY = pos->mY;
        }
        if ((u32) crossing.mX < (u32) xLimit) {
            s32 lowX;
            s32 highX;
            if (pos->mX < prevPos->mX) {
                lowX = pos->mX;
                highX = prevPos->mX;
            } else {
                lowX = prevPos->mX;
                highX = pos->mX;
            }
            if (crossing.mX >= lowX && crossing.mX <= highX) {
                outPoint->mX = ((PlaneVector *) (&crossing))->mX;
                outPoint->mY = crossing.mY;
                return TRUE;
            }
        }
    } else if ((u32) pos->mX < (u32) xLimit) {
        posHorizontal = pos->mX;
        crossing.mX = posHorizontal;
        crossing.mY = MUL_FIXED12_ROUNDED(lineSlope, posHorizontal);
        s32 lowY;
        s32 highY;
        if (pos->mY < prevPos->mY) {
            lowY = pos->mY;
            highY = prevPos->mY;
        } else {
            lowY = prevPos->mY;
            highY = pos->mY;
        }
        if (crossing.mY >= lowY && crossing.mY <= highY) {
            outPoint->mX = crossing.mX;
            outPoint->mY = crossing.mY;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL TileFollower::TryGetCrossingYAtZeroX(s32 limit, PlaneVector *prevPos, PlaneVector *pos, s32 *crossingY) {
    s32 prevX = prevPos->mX;
    if (prevX != 0 && pos->mX != 0 && (prevX ^ pos->mX) >= 0) {
        return FALSE;
    }
    PlaneVector delta = ComputePairDifference(pos, &prevPos->mX);
    if (delta.mX != 0) {
        s32 slope = FX_Div(delta.mY, delta.mX);
        s32 interceptY = pos->mY - MUL_FIXED12_ROUNDED(slope, pos->mX);
        if ((u32) interceptY < (u32) limit) {
            s32 lowY;
            s32 highY;
            if (pos->mY < prevPos->mY) {
                lowY = pos->mY;
                highY = prevPos->mY;
            } else {
                lowY = prevPos->mY;
                highY = pos->mY;
            }
            if (interceptY >= lowY && interceptY <= highY) {
                *crossingY = interceptY;
                return TRUE;
            }
        }
    } else if (pos->mX == 0) {
        if ((u32) pos->mY < (u32) limit) {
            *crossingY = pos->mY;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL TileFollower::DoesMotionCrossCircle(s32 radiusSquared, PlaneVector *prevPos, PlaneVector *pos) {
    s32 newSide = MUL_FIXED12_ROUNDED(pos->mX, pos->mX);
    newSide += MUL_FIXED12_ROUNDED(pos->mY, pos->mY);
    newSide -= radiusSquared;
    if (newSide == 0) {
        return TRUE;
    }
    s32 oldSide = MUL_FIXED12_ROUNDED(prevPos->mX, prevPos->mX);
    oldSide += MUL_FIXED12_ROUNDED(prevPos->mY, prevPos->mY);
    oldSide -= radiusSquared;
    if ((newSide ^ oldSide) < 0) {
        return TRUE;
    }
    return FALSE;
}

BOOL TileFollower::TryStartDiagonalRise(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mY -= 0x10000;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    PlaneVector hitPos;
    BOOL hit;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        hit = TryGetCrossingOnSlopeLine(0x1000, 0x10000, &relPrevPos, &relPos, &hitPos);
    }
    if (hit) {
        hitPos.mX += tilePos->mX;
        hitPos.mY += tilePos->mY;
        hitPos.mY = tilePos->mY;
        mPos.mX = hitPos.mX;
        mPos.mY = hitPos.mY;
        StartDiagonalRise();
    }
    return hit;
}

BOOL TileFollower::TryStartDiagonalLower(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    PlaneVector hitPos;
    BOOL hit;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        hit = TryGetCrossingOnSlopeLine(-0x1000, 0x10000, &relPrevPos, &relPos, &hitPos);
    }
    if (hit) {
        hitPos.mX += tilePos->mX;
        hitPos.mY += tilePos->mY;
        hitPos.mY = tilePos->mY;
        hitPos.mY -= 0x10000;
        mPos.mX = hitPos.mX;
        mPos.mY = hitPos.mY;
        StartDiagonalLower();
    }
    return hit;
}

BOOL TileFollower::TryStartCornerBottomEdge(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mY -= 0x10000;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    PlaneVector hitPos;
    BOOL hit;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        hit = TryGetCrossingOnSlopeLine(0, 0x10000, &relPrevPos, &relPos, &hitPos);
    }
    if (hit) {
        hitPos.mX += tilePos->mX;
        hitPos.mY += tilePos->mY;
        hitPos.mY = tilePos->mY;
        mPos.mX = hitPos.mX;
        mPos.mY = hitPos.mY;
        StartCornerBottomEdge();
    }
    return hit;
}

BOOL TileFollower::TryStartCornerRightEdge(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mX += 0x10000;
    tilePos->mY -= 0x10000;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    PlaneVector hitPos;
    BOOL hit;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        hit = TryGetCrossingYAtZeroX(0x10000, &relPrevPos, &relPos, &hitPos.mY);
    }
    if (hit) {
        hitPos.mX = tilePos->mX;
        hitPos.mY += tilePos->mY;
        mPos.mX = hitPos.mX;
        mPos.mY = hitPos.mY;
        if (mVelocity.mY < 0) {
            if (mSpeed > 0) {
                ReverseSpeed();
            }
        } else {
            if (mSpeed < 0) {
                ReverseSpeed();
            }
        }
        StartCornerRightEdge();
    }
    return hit;
}

BOOL TileFollower::TryStartBottomEdge(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mY -= 0x10000;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    PlaneVector hitPos;
    BOOL hit;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        hit = TryGetCrossingOnSlopeLine(0, 0x10000, &relPrevPos, &relPos, &hitPos);
    }
    if (hit) {
        hitPos.mX += tilePos->mX;
        hitPos.mY += tilePos->mY;
        hitPos.mY = tilePos->mY;
        mPos.mX = hitPos.mX;
        mPos.mY = hitPos.mY;
        StartBottomEdge();
    }
    return hit;
}

BOOL TileFollower::TryStartRightEdge(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mX += 0x10000;
    tilePos->mY -= 0x10000;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    PlaneVector hitPos;
    BOOL hit;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        hit = TryGetCrossingYAtZeroX(0x10000, &relPrevPos, &relPos, &hitPos.mY);
    }
    if (hit) {
        hitPos.mX = tilePos->mX;
        hitPos.mY += tilePos->mY;
        mPos.mX = hitPos.mX;
        mPos.mY = hitPos.mY;
        if (mVelocity.mY < 0) {
            if (mSpeed > 0) {
                ReverseSpeed();
            }
        } else {
            if (mSpeed < 0) {
                ReverseSpeed();
            }
        }
        StartRightEdge();
    }
    return hit;
}

BOOL TileFollower::TryStartShallowRiseBottom(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mY -= 0x10000;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    PlaneVector hitPos;
    BOOL hit;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        hit = TryGetCrossingOnSlopeLine(0x800, 0x10000, &relPrevPos, &relPos, &hitPos);
    }
    if (hit) {
        hitPos.mX += tilePos->mX;
        hitPos.mY += tilePos->mY;
        hitPos.mY = tilePos->mY;
        mPos.mX = hitPos.mX;
        mPos.mY = hitPos.mY;
        StartShallowRiseBottom();
    }
    return hit;
}

BOOL TileFollower::TryStartShallowRiseTop(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mY -= 0x8000;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    PlaneVector hitPos;
    BOOL hit;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        hit = TryGetCrossingOnSlopeLine(0x800, 0x10000, &relPrevPos, &relPos, &hitPos);
    }
    if (hit) {
        hitPos.mX += tilePos->mX;
        hitPos.mY += tilePos->mY;
        hitPos.mY = tilePos->mY;
        mPos.mX = hitPos.mX;
        mPos.mY = hitPos.mY;
        StartShallowRiseTop();
    }
    return hit;
}

BOOL TileFollower::TryStartShallowLowerTop(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    PlaneVector hitPos;
    BOOL hit;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        hit = TryGetCrossingOnSlopeLine(-0x800, 0x10000, &relPrevPos, &relPos, &hitPos);
    }
    if (hit) {
        hitPos.mX += tilePos->mX;
        hitPos.mY += tilePos->mY;
        hitPos.mY = tilePos->mY;
        hitPos.mY -= 0x10000;
        mPos.mX = hitPos.mX;
        mPos.mY = hitPos.mY;
        StartShallowLowerTop();
    }
    return hit;
}

BOOL TileFollower::TryStartShallowLowerBottom(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mY -= 0x8000;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    PlaneVector hitPos;
    BOOL hit;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        hit = TryGetCrossingOnSlopeLine(-0x800, 0x10000, &relPrevPos, &relPos, &hitPos);
    }
    if (hit) {
        hitPos.mX += tilePos->mX;
        hitPos.mY += tilePos->mY;
        tilePos->mY += 0x8000;
        hitPos.mY = tilePos->mY;
        hitPos.mY -= 0x10000;
        mPos.mX = hitPos.mX;
        mPos.mY = hitPos.mY;
        StartShallowLowerBottom();
    }
    return hit;
}

BOOL TileFollower::TryStartSteepRiseRight(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mX += 0x8000;
    tilePos->mY -= 0x10000;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    PlaneVector hitPos;
    BOOL hit;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        hit = TryGetCrossingOnSlopeLine(0x2000, 0x8000, &relPrevPos, &relPos, &hitPos);
    }
    if (hit) {
        hitPos.mX += tilePos->mX;
        hitPos.mY += tilePos->mY;
        hitPos.mY = tilePos->mY;
        mPos.mX = hitPos.mX;
        mPos.mY = hitPos.mY;
        StartSteepRiseRight();
    }
    return hit;
}

BOOL TileFollower::TryStartSteepRiseLeft(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mY -= 0x10000;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    PlaneVector hitPos;
    BOOL hit;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        hit = TryGetCrossingOnSlopeLine(0x2000, 0x8000, &relPrevPos, &relPos, &hitPos);
    }
    if (hit) {
        hitPos.mX += tilePos->mX;
        hitPos.mY += tilePos->mY;
        hitPos.mY = tilePos->mY;
        mPos.mX = hitPos.mX;
        mPos.mY = hitPos.mY;
        StartSteepRiseLeft();
    }
    return hit;
}

BOOL TileFollower::TryStartSteepLowerRight(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mX += 0x8000;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    PlaneVector hitPos;
    BOOL hit;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        hit = TryGetCrossingOnSlopeLine(-0x2000, 0x8000, &relPrevPos, &relPos, &hitPos);
    }
    if (hit) {
        hitPos.mX += tilePos->mX;
        hitPos.mY += tilePos->mY;
        hitPos.mY = tilePos->mY;
        hitPos.mY -= 0x10000;
        mPos.mX = hitPos.mX;
        mPos.mY = hitPos.mY;
        StartSteepLowerRight();
    }
    return hit;
}

BOOL TileFollower::TryStartSteepLowerLeft(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    PlaneVector hitPos;
    BOOL hit;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        hit = TryGetCrossingOnSlopeLine(-0x2000, 0x8000, &relPrevPos, &relPos, &hitPos);
    }
    if (hit) {
        hitPos.mX += tilePos->mX;
        hitPos.mY += tilePos->mY;
        hitPos.mY = tilePos->mY;
        hitPos.mY -= 0x10000;
        mPos.mX = hitPos.mX;
        mPos.mY = hitPos.mY;
        StartSteepLowerLeft();
    }
    return hit;
}

BOOL TileFollower::TryStartTileCenterOrbit(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mX += 0x8000;
    tilePos->mY -= 0x8000;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    BOOL crossed;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        crossed = DoesMotionCrossCircle(0x40000, &relPrevPos, &relPos);
    }
    if (crossed) {
        mAngle = FX_Atan2Idx(pos->mY, pos->mX);
        tilePos->mX -= 0x8000;
        mPos.mX = tilePos->mX;
        mPos.mY = tilePos->mY;
        StartTileCenterOrbit();
    }
    return crossed;
}

BOOL TileFollower::TryStartSmallOrbitBottomRight(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mX += 0x10000;
    tilePos->mY -= 0x10000;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    BOOL crossed;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        crossed = DoesMotionCrossCircle(0x100000, &relPrevPos, &relPos);
    }
    if (!crossed) {
        return crossed;
    }
    u16 angle = (s32) FX_Atan2Idx(pos->mY, pos->mX);
    if ((u16) (angle - 0x4000) >= 0x4000) {
        return FALSE;
    }
    mAngle = angle;
    tilePos->mX -= 0x10000;
    mPos.mX = tilePos->mX;
    mPos.mY = tilePos->mY;
    StartSmallOrbitBottomRight();
    return crossed;
}

BOOL TileFollower::TryStartSmallOrbitBottomLeft(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mY -= 0x10000;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    BOOL crossed;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        crossed = DoesMotionCrossCircle(0x100000, &relPrevPos, &relPos);
    }
    if (!crossed) {
        return crossed;
    }
    u16 angle = (s32) FX_Atan2Idx(pos->mY, pos->mX);
    if (angle >= 0x4000) {
        return FALSE;
    }
    mAngle = angle;
    mPos.mX = tilePos->mX;
    mPos.mY = tilePos->mY;
    StartSmallOrbitBottomLeft();
    return crossed;
}

BOOL TileFollower::TryStartSmallOrbitTopRight(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mX += 0x10000;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    BOOL crossed;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        crossed = DoesMotionCrossCircle(0x100000, &relPrevPos, &relPos);
    }
    if (!crossed) {
        return crossed;
    }
    u16 angle = (s32) FX_Atan2Idx(pos->mY, pos->mX);
    if ((u16) (angle - 0x8000) >= 0x4000) {
        return FALSE;
    }
    mAngle = angle;
    tilePos->mX -= 0x10000;
    tilePos->mY -= 0x10000;
    mPos.mX = tilePos->mX;
    mPos.mY = tilePos->mY;
    StartSmallOrbitTopRight();
    return crossed;
}

BOOL TileFollower::TryStartSmallOrbitTopLeft(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    BOOL crossed;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        crossed = DoesMotionCrossCircle(0x100000, &relPrevPos, &relPos);
    }
    if (!crossed) {
        return crossed;
    }
    u16 angle = (s32) FX_Atan2Idx(pos->mY, pos->mX);
    if ((u16) (angle - 0xc000) >= 0x4000) {
        return FALSE;
    }
    mAngle = angle;
    tilePos->mY -= 0x10000;
    mPos.mX = tilePos->mX;
    mPos.mY = tilePos->mY;
    StartSmallOrbitTopLeft();
    return crossed;
}

BOOL TileFollower::TryStartLargeOrbitBottomLeft(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mY -= 0x20000;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    BOOL crossed;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        crossed = DoesMotionCrossCircle(0x400000, &relPrevPos, &relPos);
    }
    if (!crossed) {
        return crossed;
    }
    u16 angle = (s32) FX_Atan2Idx(pos->mY, pos->mX);
    if (angle >= 0x4000) {
        return FALSE;
    }
    mAngle = angle;
    mPos.mX = tilePos->mX;
    mPos.mY = tilePos->mY;
    StartLargeOrbitBottomLeft();
    return crossed;
}

BOOL TileFollower::TryStartLargeOrbitBottomRight(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mX += 0x20000;
    tilePos->mY -= 0x20000;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    BOOL crossed;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        crossed = DoesMotionCrossCircle(0x400000, &relPrevPos, &relPos);
    }
    if (!crossed) {
        return crossed;
    }
    u16 angle = (s32) FX_Atan2Idx(pos->mY, pos->mX);
    if ((u16) (angle - 0x4000) >= 0x4000) {
        return FALSE;
    }
    mAngle = angle;
    tilePos->mX -= 0x20000;
    mPos.mX = tilePos->mX;
    mPos.mY = tilePos->mY;
    StartLargeOrbitBottomRight();
    return crossed;
}

BOOL TileFollower::TryStartLargeOrbitTopRight(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    tilePos->mX += 0x20000;
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    BOOL crossed;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        crossed = DoesMotionCrossCircle(0x400000, &relPrevPos, &relPos);
    }
    if (!crossed) {
        return crossed;
    }
    u16 angle = (s32) FX_Atan2Idx(pos->mY, pos->mX);
    if ((u16) (angle - 0x8000) >= 0x4000) {
        return FALSE;
    }
    mAngle = angle;
    tilePos->mX -= 0x20000;
    tilePos->mY -= 0x20000;
    mPos.mX = tilePos->mX;
    mPos.mY = tilePos->mY;
    StartLargeOrbitTopRight();
    return crossed;
}

BOOL TileFollower::TryStartLargeOrbitTopLeft(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos) {
    pos->mX -= tilePos->mX;
    pos->mY -= tilePos->mY;
    prevPos->mX -= tilePos->mX;
    prevPos->mY -= tilePos->mY;
    BOOL crossed;
    {
        PlaneVector relPrevPos;
        relPrevPos.mX = prevPos->mX;
        relPrevPos.mY = prevPos->mY;
        PlaneVector relPos;
        relPos.mX = pos->mX;
        relPos.mY = pos->mY;
        crossed = DoesMotionCrossCircle(0x400000, &relPrevPos, &relPos);
    }
    if (!crossed) {
        return crossed;
    }
    u16 angle = (s32) FX_Atan2Idx(pos->mY, pos->mX);
    if ((u16) (angle - 0xc000) >= 0x4000) {
        return FALSE;
    }
    mAngle = angle;
    tilePos->mY -= 0x20000;
    mPos.mX = tilePos->mX;
    mPos.mY = tilePos->mY;
    StartLargeOrbitTopLeft();
    return crossed;
}

void TileFollower::StartOnCrossedTile() {
    PlaneVector prevPosRounded;
    prevPosRounded.mX = mPrevPos.mX;
    prevPosRounded.mY = mPrevPos.mY;
    prevPosRounded.mX &= -0x1000;
    prevPosRounded.mY &= -0x1000;
    PlaneVector posRounded;
    posRounded.mX = mPos.mX;
    posRounded.mY = mPos.mY;
    posRounded.mX &= -0x1000;
    posRounded.mY &= -0x1000;
    PlaneVector scanStart;
    scanStart.mX = posRounded.mX;
    scanStart.mY = posRounded.mY;
    scanStart.mX &= -0x10000;
    scanStart.mY -= 1;
    scanStart.mX -= 0x10000;
    scanStart.mY &= -0x10000;
    PlaneVector scanEnd;
    scanEnd.mX = scanStart.mX;
    scanEnd.mY = scanStart.mY;
    scanEnd.mX += 0x30000;
    scanEnd.mY += 0x30000;
    PlaneVector shiftedCell;
    PlaneVector cell(scanStart.mX, scanStart.mY);
    BOOL started;
    for (; cell.mY < scanEnd.mY; cell.mY += 0x10000) {
        for (cell.mX = scanStart.mX; cell.mX < scanEnd.mX; cell.mX += 0x10000) {
            switch (GetTileValueAtFixedPos(cell.mX, cell.mY)) {
                case TILE_FOLLOWER_TILE_DIAGONAL_RISE: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartDiagonalRise(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_DIAGONAL_LOWER: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartDiagonalLower(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_CORNER_BOTTOM_RIGHT: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartCornerBottomEdge(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    {
                        PlaneVector tilePosCopy(cell.mX, cell.mY);
                        PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                        PlaneVector posCopy(posRounded.mX, posRounded.mY);
                        started = TryStartCornerRightEdge(&tilePosCopy, &prevPosCopy, &posCopy);
                    }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_BOTTOM_EDGE: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartBottomEdge(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_RIGHT_EDGE: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartRightEdge(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_SHALLOW_RISE_BOTTOM: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartShallowRiseBottom(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_SHALLOW_RISE_TOP: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartShallowRiseTop(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_SHALLOW_LOWER_TOP: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartShallowLowerTop(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_SHALLOW_LOWER_BOTTOM: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartShallowLowerBottom(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_STEEP_RISE_RIGHT: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartSteepRiseRight(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_STEEP_RISE_LEFT: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartSteepRiseLeft(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_STEEP_LOWER_RIGHT: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartSteepLowerRight(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_STEEP_LOWER_LEFT: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartSteepLowerLeft(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_CENTER_ORBIT: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartTileCenterOrbit(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_SMALL_ORBIT_BOTTOM_RIGHT: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartSmallOrbitBottomRight(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_SMALL_ORBIT_BOTTOM_LEFT: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartSmallOrbitBottomLeft(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_SMALL_ORBIT_TOP_RIGHT: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartSmallOrbitTopRight(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_SMALL_ORBIT_TOP_LEFT: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartSmallOrbitTopLeft(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_LEFT_MINUS_X_PLUS_Y: {
                    shiftedCell.mX = cell.mX;
                    shiftedCell.mX -= 0x10000;
                    shiftedCell.mY = cell.mY;
                    shiftedCell.mY += 0x10000;
                    PlaneVector tilePosCopy(shiftedCell.mX, shiftedCell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartLargeOrbitBottomLeft(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_LEFT_MINUS_X: {
                    shiftedCell.mX = cell.mX;
                    shiftedCell.mY = cell.mY;
                    shiftedCell.mX -= 0x10000;
                    PlaneVector tilePosCopy(shiftedCell.mX, shiftedCell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartLargeOrbitBottomLeft(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_LEFT: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartLargeOrbitBottomLeft(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_RIGHT_MINUS_X: {
                    shiftedCell.mX = cell.mX;
                    shiftedCell.mY = cell.mY;
                    shiftedCell.mX -= 0x10000;
                    PlaneVector tilePosCopy(shiftedCell.mX, shiftedCell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartLargeOrbitBottomRight(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_RIGHT: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartLargeOrbitBottomRight(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_RIGHT_PLUS_Y: {
                    shiftedCell.mY = cell.mY;
                    shiftedCell.mX = cell.mX;
                    shiftedCell.mY += 0x10000;
                    PlaneVector tilePosCopy(shiftedCell.mX, shiftedCell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartLargeOrbitBottomRight(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_RIGHT: {
                    PlaneVector tilePosCopy(cell.mX, cell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartLargeOrbitTopRight(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_RIGHT_PLUS_Y: {
                    shiftedCell.mY = cell.mY;
                    shiftedCell.mX = cell.mX;
                    shiftedCell.mY += 0x10000;
                    PlaneVector tilePosCopy(shiftedCell.mX, shiftedCell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartLargeOrbitTopRight(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_RIGHT_MINUS_X_PLUS_Y: {
                    shiftedCell.mX = cell.mX;
                    shiftedCell.mX -= 0x10000;
                    shiftedCell.mY = cell.mY;
                    shiftedCell.mY += 0x10000;
                    PlaneVector tilePosCopy(shiftedCell.mX, shiftedCell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartLargeOrbitTopRight(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_LEFT_PLUS_Y: {
                    shiftedCell.mX = cell.mX;
                    shiftedCell.mY = cell.mY;
                    shiftedCell.mY += 0x10000;
                    PlaneVector tilePosCopy(shiftedCell.mX, shiftedCell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartLargeOrbitTopLeft(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_LEFT_MINUS_X_PLUS_Y: {
                    shiftedCell.mX = cell.mX;
                    shiftedCell.mX -= 0x10000;
                    shiftedCell.mY = cell.mY;
                    shiftedCell.mY += 0x10000;
                    PlaneVector tilePosCopy(shiftedCell.mX, shiftedCell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartLargeOrbitTopLeft(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
                case TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_LEFT_MINUS_X: {
                    shiftedCell.mX = cell.mX;
                    shiftedCell.mY = cell.mY;
                    shiftedCell.mX -= 0x10000;
                    PlaneVector tilePosCopy(shiftedCell.mX, shiftedCell.mY);
                    PlaneVector prevPosCopy(prevPosRounded.mX, prevPosRounded.mY);
                    PlaneVector posCopy(posRounded.mX, posRounded.mY);
                    started = TryStartLargeOrbitTopLeft(&tilePosCopy, &prevPosCopy, &posCopy);
                }
                    if (started) {
                        return;
                    }
                    break;
            }
        }
    }
}

void TileFollower::SetNopHandlerFunc() {
    mHandlerKind = 0;
    mHandlerFunc = &TileFollower::NopHandler;
}

void TileFollower::StartFall() {
    mHandlerKind = 1;
    mHandlerFunc = &TileFollower::AdvanceFall;
}

void TileFollower::StartDiagonalRise() {
    mPos.mY = (mPos.mY & -0x10000) + (mPos.mX & 0xffff);
    mHandlerKind = 2;
    mHandlerFunc = &TileFollower::AdvanceDiagonalRise;
}

void TileFollower::StartDiagonalLower() {
    mPos.mY = ((mPos.mY & -0x10000) + 0xffff) - (mPos.mX & 0xffff);
    mHandlerKind = 3;
    mHandlerFunc = &TileFollower::AdvanceDiagonalLower;
}

void TileFollower::StartCornerRightEdge() {
    mPos.mX &= -0x10000;
    mHandlerKind = 4;
    mHandlerFunc = &TileFollower::AdvanceCornerRightEdge;
}

void TileFollower::StartCornerBottomEdge() {
    mPos.mY &= -0x10000;
    mHandlerKind = 5;
    mHandlerFunc = &TileFollower::AdvanceCornerBottomEdge;
}

void TileFollower::StartBottomEdge() {
    mPos.mY &= -0x10000;
    mHandlerKind = 6;
    mHandlerFunc = &TileFollower::AdvanceBottomEdge;
}

void TileFollower::StartRightEdge() {
    mPos.mX &= -0x10000;
    mHandlerKind = 7;
    mHandlerFunc = &TileFollower::AdvanceRightEdge;
}

void TileFollower::StartShallowRiseBottom() {
    mPos.mY = (mPos.mY & -0x10000) + ((mPos.mX & 0xffff) >> 1);
    mHandlerKind = 8;
    mHandlerFunc = &TileFollower::AdvanceShallowRiseBottom;
}

void TileFollower::StartShallowRiseTop() {
    mPos.mY = (mPos.mY & -0x10000) + 0x8000 + ((mPos.mX & 0xffff) >> 1);
    mHandlerKind = 9;
    mHandlerFunc = &TileFollower::AdvanceShallowRiseTop;
}

void TileFollower::StartShallowLowerTop() {
    mPos.mY = ((mPos.mY & -0x10000) + 0xffff) - ((mPos.mX & 0xffff) >> 1);
    mHandlerKind = 10;
    mHandlerFunc = &TileFollower::AdvanceShallowLowerTop;
}

void TileFollower::StartShallowLowerBottom() {
    mPos.mY = (mPos.mY & -0x10000) + 0x7fff - ((mPos.mX & 0xffff) >> 1);
    mHandlerKind = 11;
    mHandlerFunc = &TileFollower::AdvanceShallowLowerBottom;
}

void TileFollower::StartSteepRiseRight() {
    mPos.mY = (mPos.mY & -0x10000) + ((mPos.mX & 0x7fff) << 1);
    mHandlerKind = 12;
    mHandlerFunc = &TileFollower::AdvanceSteepRiseRight;
}

void TileFollower::StartSteepRiseLeft() {
    mPos.mY = (mPos.mY & -0x10000) + ((mPos.mX & 0x7fff) << 1);
    mHandlerKind = 13;
    mHandlerFunc = &TileFollower::AdvanceSteepRiseLeft;
}

void TileFollower::StartSteepLowerRight() {
    mPos.mY = (mPos.mY & -0x10000) + 0xffff - ((mPos.mX & 0x7fff) << 1);
    mHandlerKind = 14;
    mHandlerFunc = &TileFollower::AdvanceSteepLowerRight;
}

void TileFollower::StartSteepLowerLeft() {
    mPos.mY = (mPos.mY & -0x10000) + 0xffff - ((mPos.mX & 0x7fff) << 1);
    mHandlerKind = 15;
    mHandlerFunc = &TileFollower::AdvanceSteepLowerLeft;
}

void TileFollower::StartTileCenterOrbit() {
    mPos.mX &= -0x10000;
    mPos.mY &= -0x10000;
    mOrbitTilePos.mX = mPos.mX;
    mOrbitTilePos.mY = mPos.mY;
    s32 cellLeft = mPos.mX;
    s32 cellBottom = mPos.mY;
    mOrbitCenter.mX = cellLeft + 0x8000;
    mOrbitCenter.mY = cellBottom + 0x8000;
    mPos.mX = mOrbitCenter.mX;
    mPos.mY = mOrbitCenter.mY;
    mPos.mX += FX_CosIdx(mAngle) << 3;
    mPos.mY += FX_SinIdx(mAngle) << 3;
    mHandlerKind = 16;
    mHandlerFunc = &TileFollower::AdvanceTileCenterOrbit;
}

void TileFollower::StartSmallOrbitBottomRight() {
    mPos.mX &= -0x10000;
    mPos.mY &= -0x10000;
    mOrbitTilePos.mX = mPos.mX;
    mOrbitTilePos.mY = mPos.mY;
    s32 cellLeft = mPos.mX;
    s32 cellBottom = mPos.mY;
    mOrbitCenter.mX = cellLeft + 0x10000;
    mOrbitCenter.mY = cellBottom;
    mPos.mX = mOrbitCenter.mX;
    mPos.mY = mOrbitCenter.mY;
    mPos.mX += FX_CosIdx(mAngle) << 4;
    mPos.mY += FX_SinIdx(mAngle) << 4;
    mHandlerKind = 17;
    mHandlerFunc = &TileFollower::AdvanceSmallOrbitBottomRight;
}

void TileFollower::StartSmallOrbitBottomLeft() {
    mPos.mX &= -0x10000;
    mPos.mY &= -0x10000;
    mOrbitTilePos.mX = mPos.mX;
    mOrbitTilePos.mY = mPos.mY;
    mOrbitCenter.mX = mPos.mX;
    mOrbitCenter.mY = mPos.mY;
    mPos.mX += FX_CosIdx(mAngle) << 4;
    mPos.mY += FX_SinIdx(mAngle) << 4;
    mHandlerKind = 18;
    mHandlerFunc = &TileFollower::AdvanceSmallOrbitBottomLeft;
}

void TileFollower::StartSmallOrbitTopRight() {
    mPos.mX &= -0x10000;
    mPos.mY &= -0x10000;
    mOrbitTilePos.mX = mPos.mX;
    mOrbitTilePos.mY = mPos.mY;
    s32 cellLeft = mPos.mX;
    s32 cellBottom = mPos.mY;
    mOrbitCenter.mX = cellLeft + 0x10000;
    mOrbitCenter.mY = cellBottom + 0x10000;
    mPos.mX = mOrbitCenter.mX;
    mPos.mY = mOrbitCenter.mY;
    mPos.mX += FX_CosIdx(mAngle) << 4;
    mPos.mY += FX_SinIdx(mAngle) << 4;
    mHandlerKind = 19;
    mHandlerFunc = &TileFollower::AdvanceSmallOrbitTopRight;
}

void TileFollower::StartSmallOrbitTopLeft() {
    mPos.mX &= -0x10000;
    mPos.mY &= -0x10000;
    mOrbitTilePos.mX = mPos.mX;
    mOrbitTilePos.mY = mPos.mY;
    s32 centerY = mPos.mY + 0x10000;
    s32 cellLeft = mPos.mX;
    mOrbitCenter.mX = cellLeft;
    mOrbitCenter.mY = centerY;
    mPos.mX = mOrbitCenter.mX;
    mPos.mY = mOrbitCenter.mY;
    mPos.mX += FX_CosIdx(mAngle) << 4;
    mPos.mY += FX_SinIdx(mAngle) << 4;
    mHandlerKind = 20;
    mHandlerFunc = &TileFollower::AdvanceSmallOrbitTopLeft;
}

void TileFollower::StartLargeOrbitBottomLeft() {
    mPos.mX &= -0x10000;
    mPos.mY &= -0x10000;
    mOrbitTilePos.mX = mPos.mX;
    mOrbitTilePos.mY = mPos.mY;
    mOrbitCenter.mX = mPos.mX;
    mOrbitCenter.mY = mPos.mY;
    mPos.mX += FX_CosIdx(mAngle) << 5;
    mPos.mY += FX_SinIdx(mAngle) << 5;
    mHandlerKind = 21;
    mHandlerFunc = &TileFollower::AdvanceLargeOrbitBottomLeft;
}

void TileFollower::StartLargeOrbitBottomRight() {
    mPos.mX &= -0x10000;
    mPos.mY &= -0x10000;
    mOrbitTilePos.mX = mPos.mX;
    mOrbitTilePos.mY = mPos.mY;
    s32 cellLeft = mPos.mX;
    s32 cellBottom = mPos.mY;
    mOrbitCenter.mX = cellLeft + 0x20000;
    mOrbitCenter.mY = cellBottom;
    mPos.mX = mOrbitCenter.mX;
    mPos.mY = mOrbitCenter.mY;
    mPos.mX += FX_CosIdx(mAngle) << 5;
    mPos.mY += FX_SinIdx(mAngle) << 5;
    mHandlerKind = 22;
    mHandlerFunc = &TileFollower::AdvanceLargeOrbitBottomRight;
}

void TileFollower::StartLargeOrbitTopRight() {
    mPos.mX &= -0x10000;
    mPos.mY &= -0x10000;
    mOrbitTilePos.mX = mPos.mX;
    mOrbitTilePos.mY = mPos.mY;
    s32 cellLeft = mPos.mX;
    s32 cellBottom = mPos.mY;
    mOrbitCenter.mX = cellLeft + 0x20000;
    mOrbitCenter.mY = cellBottom + 0x20000;
    mPos.mX = mOrbitCenter.mX;
    mPos.mY = mOrbitCenter.mY;
    mPos.mX += FX_CosIdx(mAngle) << 5;
    mPos.mY += FX_SinIdx(mAngle) << 5;
    mHandlerKind = 23;
    mHandlerFunc = &TileFollower::AdvanceLargeOrbitTopRight;
}

void TileFollower::StartLargeOrbitTopLeft() {
    mPos.mX &= -0x10000;
    mPos.mY &= -0x10000;
    mOrbitTilePos.mX = mPos.mX;
    mOrbitTilePos.mY = mPos.mY;
    s32 centerY = mPos.mY + 0x20000;
    s32 cellLeft = mPos.mX;
    mOrbitCenter.mX = cellLeft;
    mOrbitCenter.mY = centerY;
    mPos.mX = mOrbitCenter.mX;
    mPos.mY = mOrbitCenter.mY;
    mPos.mX += FX_CosIdx(mAngle) << 5;
    mPos.mY += FX_SinIdx(mAngle) << 5;
    mHandlerKind = 24;
    mHandlerFunc = &TileFollower::AdvanceLargeOrbitTopLeft;
}

void TileFollower::NopHandler() {}

void TileFollower::AdvanceFall() {
    mPos.mX += mVelocity.mX;
    s32 fallVelocity = mVelocity.mY - 0x100;
    if (fallVelocity < -0x4000) {
        fallVelocity = -0x4000;
    }
    mVelocity.mY = fallVelocity;
    mPos.mY += fallVelocity;
    StartOnCrossedTile();
}

BOOL TileFollower::StartRiseSegmentIfTileMatches() {
    PlaneVector lookupPos;
    lookupPos.mX = mPos.mX;
    lookupPos.mY = mPos.mY;
    lookupPos.mY += 0x10000;
    lookupPos.mY &= -0x10000;
    s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
    if (tileValue == 1) {
        StartDiagonalRise();
        return FALSE;
    } else if (tileValue == 4) {
        StartCornerBottomEdge();
        return FALSE;
    } else if (tileValue == 5) {
        StartBottomEdge();
        return FALSE;
    } else if (tileValue == 8) {
        StartShallowRiseBottom();
        return FALSE;
    } else if (tileValue == 13) {
        StartSteepRiseLeft();
        return FALSE;
    } else if (tileValue == 17) {
        ReverseSpeed();
        mAngle = 0x7fff;
        StartSmallOrbitBottomRight();
        return FALSE;
    } else if (tileValue == 20) {
        mAngle = ANGLE_THREE_QUARTER_TURN;
        StartSmallOrbitTopLeft();
        return FALSE;
    } else if (tileValue == 25) {
        ReverseSpeed();
        mAngle = 0x7fff;
        StartLargeOrbitBottomRight();
        return FALSE;
    } else if (tileValue != 31) {
        return TRUE;
    }
    mAngle = ANGLE_THREE_QUARTER_TURN;
    StartLargeOrbitTopLeft();
    return FALSE;
}

BOOL TileFollower::StartLowerSegmentIfTileMatches() {
    PlaneVector lookupPos;
    lookupPos.mX = mPos.mX;
    lookupPos.mY = mPos.mY;
    lookupPos.mY += 0x10000;
    lookupPos.mY &= -0x10000;
    s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
    if (tileValue == 2) {
        StartDiagonalLower();
        return FALSE;
    } else if (tileValue == 10) {
        StartShallowLowerTop();
        return FALSE;
    } else if (tileValue == 15) {
        StartSteepLowerLeft();
        return FALSE;
    } else if (tileValue == 18) {
        ReverseSpeed();
        mAngle = 0x3fff;
        StartSmallOrbitBottomLeft();
        return FALSE;
    } else if (tileValue == 19) {
        mAngle = ANGLE_HALF_TURN;
        StartSmallOrbitTopRight();
        return FALSE;
    } else if (tileValue == 23) {
        lookupPos.mY -= 0x20000;
        mPos.mY = lookupPos.mY;
        ReverseSpeed();
        mAngle = 0x3fff;
        StartLargeOrbitBottomLeft();
        return FALSE;
    } else if (tileValue != 27) {
        return TRUE;
    }
    lookupPos.mY -= 0x20000;
    mPos.mY = lookupPos.mY;
    mAngle = ANGLE_HALF_TURN;
    StartLargeOrbitTopRight();
    return FALSE;
}

void TileFollower::StartRiseThenLowerSegmentLeft() {
    PlaneVector lookupPos;
    lookupPos.mX = mPos.mX;
    lookupPos.mY = mPos.mY;
    lookupPos.mY += 0x10000;
    lookupPos.mY &= -0x10000;
    GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
    if (StartRiseSegmentIfTileMatches()) {
        lookupPos.mX -= 0x10000;
        s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue == 2) {
            lookupPos.mX += 0x10000;
            lookupPos.mX &= -0x10000;
            lookupPos.mX -= 1;
            mPos.mX = lookupPos.mX;
            ReverseSpeed();
            StartDiagonalLower();
        } else if (tileValue == 5) {
            lookupPos.mX += 0x10000;
            lookupPos.mX &= -0x10000;
            lookupPos.mX -= 1;
            mPos.mX = lookupPos.mX;
            ReverseSpeed();
            StartBottomEdge();
        } else if (tileValue == 6) {
            StartRightEdge();
        } else if (tileValue == 11) {
            lookupPos.mX += 0x10000;
            lookupPos.mX &= -0x10000;
            lookupPos.mX -= 1;
            mPos.mX = lookupPos.mX;
            ReverseSpeed();
            StartShallowLowerBottom();
        } else if (tileValue == 14) {
            lookupPos.mX += 0x10000;
            lookupPos.mX &= -0x10000;
            lookupPos.mX -= 1;
            mPos.mX = lookupPos.mX;
            ReverseSpeed();
            StartSteepLowerRight();
        } else if (tileValue == 18) {
            mPos.mX = lookupPos.mX;
            mAngle = 0;
            StartSmallOrbitBottomLeft();
        } else if (tileValue == 19) {
            mPos.mX = lookupPos.mX;
            ReverseSpeed();
            mAngle = 0xbfff;
            StartSmallOrbitTopRight();
        } else if (tileValue == 26) {
            lookupPos.mX -= 0x10000;
            mPos.mX = lookupPos.mX;
            mAngle = 0;
            StartLargeOrbitBottomLeft();
        } else if (tileValue == 30) {
            lookupPos.mX -= 0x10000;
            mPos.mX = lookupPos.mX;
            ReverseSpeed();
            mAngle = 0xbfff;
            StartLargeOrbitTopRight();
        } else {
            s32 savedY = mPos.mY;
            mPos.mY = savedY - 0x10000;
            if (StartLowerSegmentIfTileMatches()) {
                mPos.mY = savedY;
                StartFall();
            }
        }
    }
}

void TileFollower::StartRiseThenLowerSegment() {
    PlaneVector lookupPos;
    lookupPos.mX = mPos.mX;
    lookupPos.mY = mPos.mY;
    lookupPos.mY += 0x10000;
    lookupPos.mY &= -0x10000;
    s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
    if (tileValue == 1) {
        StartDiagonalRise();
    } else if (tileValue == 4) {
        lookupPos.mX += 0x10000;
        mPos.mX = lookupPos.mX;
        StartCornerRightEdge();
    } else if (tileValue == 6) {
        lookupPos.mX += 0x10000;
        mPos.mX = lookupPos.mX;
        StartRightEdge();
    } else if (tileValue == 9) {
        StartShallowRiseTop();
    } else if (tileValue == 12) {
        StartSteepRiseRight();
    } else if (tileValue == 17) {
        ReverseSpeed();
        mAngle = ANGLE_QUARTER_TURN;
        StartSmallOrbitBottomRight();
    } else if (tileValue == 20) {
        mAngle = 0xffff;
        StartSmallOrbitTopLeft();
    } else if (tileValue == 22) {
        lookupPos.mX -= 0x10000;
        lookupPos.mY -= 0x20000;
        mPos.mX = lookupPos.mX;
        mPos.mY = lookupPos.mY;
        ReverseSpeed();
        mAngle = ANGLE_QUARTER_TURN;
        StartLargeOrbitBottomRight();
    } else if (tileValue == 28) {
        lookupPos.mX -= 0x10000;
        lookupPos.mY -= 0x20000;
        mPos.mX = lookupPos.mX;
        mPos.mY = lookupPos.mY;
        mAngle = 0xffff;
        StartLargeOrbitTopLeft();
    } else {
        lookupPos.mY += 0x10000;
        tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue == 2) {
            lookupPos.mY -= 0x10000;
            mPos.mY = lookupPos.mY;
            StartDiagonalLower();
        } else if (tileValue == 5) {
            lookupPos.mY -= 0x10000;
            mPos.mY = lookupPos.mY;
            StartBottomEdge();
        } else if (tileValue == 6) {
            lookupPos.mX += 0x10000;
            lookupPos.mY -= 0x10000;
            mPos.mX = lookupPos.mX;
            mPos.mY = lookupPos.mY;
            ReverseSpeed();
            StartRightEdge();
        } else if (tileValue == 11) {
            lookupPos.mY -= 0x10000;
            mPos.mY = lookupPos.mY;
            StartShallowLowerBottom();
        } else if (tileValue == 14) {
            lookupPos.mY -= 0x10000;
            mPos.mY = lookupPos.mY;
            StartSteepLowerRight();
        } else if (tileValue == 18) {
            lookupPos.mY -= 0x10000;
            mPos.mY = lookupPos.mY;
            ReverseSpeed();
            mAngle = 0;
            StartSmallOrbitBottomLeft();
        } else if (tileValue == 19) {
            lookupPos.mY -= 0x10000;
            mPos.mY = lookupPos.mY;
            mAngle = 0xbfff;
            StartSmallOrbitTopRight();
        } else if (tileValue == 26) {
            lookupPos.mX -= 0x10000;
            lookupPos.mY -= 0x10000;
            mPos.mX = lookupPos.mX;
            mPos.mY = lookupPos.mY;
            ReverseSpeed();
            mAngle = 0;
            StartLargeOrbitBottomLeft();
        } else if (tileValue == 30) {
            lookupPos.mX -= 0x10000;
            lookupPos.mY -= 0x10000;
            mPos.mX = lookupPos.mX;
            mPos.mY = lookupPos.mY;
            mAngle = 0xbfff;
            StartLargeOrbitTopRight();
        } else {
            s32 savedX = mPos.mX;
            mPos.mX = savedX + 0x10000;
            mPos.mX = mPos.mX & -0x10000;
            ReverseSpeed();
            if (StartLowerSegmentIfTileMatches()) {
                mPos.mX = savedX;
                ReverseSpeed();
                StartFall();
            }
        }
    }
}

void TileFollower::StartLowerThenRiseSegmentLeft() {
    PlaneVector lookupPos;
    lookupPos.mX = mPos.mX;
    lookupPos.mY = mPos.mY;
    lookupPos.mY += 0x10000;
    lookupPos.mY &= -0x10000;
    GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
    if (StartLowerSegmentIfTileMatches()) {
        s32 savedY = mPos.mY;
        mPos.mY = savedY + 0x10000;
        if (StartRiseSegmentIfTileMatches()) {
            mPos.mY = savedY;
            lookupPos.mY += 0x10000;
            GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
            lookupPos.mY -= 0x10000;
            lookupPos.mX -= 0x10000;
            s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
            if (tileValue == 6) {
                ReverseSpeed();
                StartRightEdge();
            } else if (tileValue == 4) {
                ReverseSpeed();
                StartCornerRightEdge();
            } else if (tileValue == 1) {
                lookupPos.mX += 0x10000;
                lookupPos.mX &= -0x10000;
                lookupPos.mX -= 1;
                mPos.mX = lookupPos.mX;
                ReverseSpeed();
                StartDiagonalRise();
            } else if (tileValue == 9) {
                lookupPos.mX += 0x10000;
                lookupPos.mX &= -0x10000;
                lookupPos.mX -= 1;
                mPos.mX = lookupPos.mX;
                ReverseSpeed();
                StartShallowRiseTop();
            } else if (tileValue == 12) {
                lookupPos.mX += 0x10000;
                lookupPos.mX &= -0x10000;
                lookupPos.mX -= 1;
                mPos.mX = lookupPos.mX;
                ReverseSpeed();
                StartSteepRiseRight();
            } else if (tileValue == 17) {
                mPos.mX = lookupPos.mX;
                mAngle = ANGLE_QUARTER_TURN;
                StartSmallOrbitBottomRight();
            } else if (tileValue == 20) {
                mPos.mX = lookupPos.mX;
                ReverseSpeed();
                mAngle = 0xffff;
                StartSmallOrbitTopLeft();
            } else if (tileValue == 22) {
                lookupPos.mX -= 0x10000;
                lookupPos.mY -= 0x20000;
                mPos.mX = lookupPos.mX;
                mPos.mY = lookupPos.mY;
                mAngle = ANGLE_QUARTER_TURN;
                StartLargeOrbitBottomRight();
            } else if (tileValue == 28) {
                lookupPos.mX -= 0x10000;
                lookupPos.mY -= 0x20000;
                mPos.mX = lookupPos.mX;
                mPos.mY = lookupPos.mY;
                ReverseSpeed();
                mAngle = 0xffff;
                StartLargeOrbitTopLeft();
            } else {
                StartFall();
            }
        }
    }
}

void TileFollower::StartLowerThenRiseSegment() {
    PlaneVector lookupPos;
    lookupPos.mX = mPos.mX;
    lookupPos.mY = mPos.mY;
    lookupPos.mY += 0x10000;
    lookupPos.mY &= -0x10000;
    s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
    if (tileValue == 2) {
        StartDiagonalLower();
    } else if (tileValue == 5) {
        StartBottomEdge();
    } else if (tileValue == 6) {
        lookupPos.mX += 0x10000;
        mPos.mX = lookupPos.mX;
        ReverseSpeed();
        StartRightEdge();
    } else if (tileValue == 11) {
        StartShallowLowerBottom();
    } else if (tileValue == 14) {
        StartSteepLowerRight();
    } else if (tileValue == 18) {
        ReverseSpeed();
        mAngle = 0;
        StartSmallOrbitBottomLeft();
    } else if (tileValue == 19) {
        mAngle = 0xbfff;
        StartSmallOrbitTopRight();
    } else if (tileValue == 26) {
        lookupPos.mX -= 0x10000;
        mPos.mX = lookupPos.mX;
        ReverseSpeed();
        mAngle = 0;
        StartLargeOrbitBottomLeft();
    } else if (tileValue == 30) {
        lookupPos.mX -= 0x10000;
        mPos.mX = lookupPos.mX;
        mAngle = 0xbfff;
        StartLargeOrbitTopRight();
    } else {
        s32 savedX = mPos.mX;
        mPos.mX = savedX + 0x10000;
        mPos.mX = mPos.mX & -0x10000;
        ReverseSpeed();
        if (StartRiseSegmentIfTileMatches()) {
            mPos.mX = savedX;
            ReverseSpeed();
            lookupPos.mY -= 0x10000;
            tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
            if (tileValue == 1) {
                lookupPos.mY -= 0x10000;
                mPos.mY = lookupPos.mY;
                StartDiagonalRise();
            } else if (tileValue == 4) {
                lookupPos.mX += 0x10000;
                lookupPos.mY -= 1;
                mPos.mX = lookupPos.mX;
                mPos.mY = lookupPos.mY;
                StartCornerRightEdge();
            } else if (tileValue == 6) {
                lookupPos.mX += 0x10000;
                lookupPos.mY -= 1;
                mPos.mX = lookupPos.mX;
                mPos.mY = lookupPos.mY;
                StartRightEdge();
            } else if (tileValue == 9) {
                lookupPos.mY -= 0x10000;
                mPos.mY = lookupPos.mY;
                StartShallowRiseTop();
            } else if (tileValue == 12) {
                lookupPos.mY -= 0x10000;
                mPos.mY = lookupPos.mY;
                StartSteepRiseRight();
            } else if (tileValue == 17) {
                lookupPos.mY -= 0x10000;
                mPos.mY = lookupPos.mY;
                ReverseSpeed();
                mAngle = ANGLE_QUARTER_TURN;
                StartSmallOrbitBottomRight();
            } else if (tileValue == 20) {
                lookupPos.mY -= 0x10000;
                mPos.mY = lookupPos.mY;
                mAngle = 0xffff;
                StartSmallOrbitTopLeft();
            } else if (tileValue == 22) {
                lookupPos.mX -= 0x10000;
                lookupPos.mY -= 0x20000;
                mPos.mX = lookupPos.mX;
                mPos.mY = lookupPos.mY;
                ReverseSpeed();
                mAngle = ANGLE_QUARTER_TURN;
                StartLargeOrbitBottomRight();
            } else if (tileValue == 28) {
                lookupPos.mX -= 0x10000;
                lookupPos.mY -= 0x20000;
                mPos.mX = lookupPos.mX;
                mPos.mY = lookupPos.mY;
                mAngle = 0xffff;
                StartLargeOrbitTopLeft();
            } else {
                StartFall();
            }
        }
    }
}

void TileFollower::AdvanceOrbitBottomLeft(s32 radius, s32 angleFactor) {
    PlaneVector prevPos;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    u16 prevAngle = mAngle;
    mAngle = prevAngle + MUL_FIXED12_ROUNDED(mSpeed, angleFactor);
    s32 negatedSine = -FX_SinIdx(mAngle);
    mVelocity.mX = MUL_FIXED12_ROUNDED(negatedSine, mSpeed);
    s32 velocityCosine = FX_CosIdx(mAngle);
    mVelocity.mY = MUL_FIXED12_ROUNDED(velocityCosine, mSpeed);
    mPos.mX = mOrbitCenter.mX;
    mPos.mY = mOrbitCenter.mY;
    s32 posCosine = FX_CosIdx(mAngle);
    mPos.mX += MUL_FIXED12_ROUNDED(posCosine, radius);
    s32 posSine = FX_SinIdx(mAngle);
    mPos.mY += MUL_FIXED12_ROUNDED(posSine, radius);
    if (TryReverseOnBlock()) {
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        mAngle = prevAngle;
        mVelocity.mX = -mVelocity.mX;
        mVelocity.mY = -mVelocity.mY;
    } else {
        s32 signedAngle = (s16) mAngle;
        if (signedAngle < 0) {
            PlaneVector exitPos;
            exitPos.mX = mOrbitTilePos.mX;
            exitPos.mY = mOrbitTilePos.mY;
            exitPos.mX += radius;
            s32 exitTile = GetTileValueAtFixedPos(exitPos.mX, exitPos.mY);
            if (exitTile == TILE_FOLLOWER_TILE_DIAGONAL_LOWER) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                StartDiagonalLower();
            } else if (exitTile == TILE_FOLLOWER_TILE_SHALLOW_LOWER_TOP) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                StartShallowLowerTop();
            } else if (exitTile == TILE_FOLLOWER_TILE_STEEP_LOWER_LEFT) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                StartSteepLowerLeft();
            } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_BOTTOM_LEFT) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                mAngle = ANGLE_QUARTER_TURN;
                mAngle = mAngle + signedAngle;
                StartSmallOrbitBottomLeft();
            } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_TOP_RIGHT) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                mAngle = 0x7fff;
                mAngle = mAngle - signedAngle;
                StartSmallOrbitTopRight();
            } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_LEFT) {
                exitPos.mY -= 0x20000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                mAngle = ANGLE_QUARTER_TURN;
                mAngle = mAngle + signedAngle;
                StartLargeOrbitBottomLeft();
            } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_RIGHT) {
                exitPos.mY -= 0x20000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                mAngle = 0x7fff;
                mAngle = mAngle - signedAngle;
                StartLargeOrbitTopRight();
            } else {
                exitPos.mX -= 0x10000;
                exitTile = GetTileValueAtFixedPos(exitPos.mX, exitPos.mY);
                if (exitTile == TILE_FOLLOWER_TILE_DIAGONAL_RISE) {
                    exitPos.mX += 0xffff;
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    StartDiagonalRise();
                } else if (exitTile == TILE_FOLLOWER_TILE_CORNER_BOTTOM_RIGHT) {
                    exitPos.mX += 0x10000;
                    exitPos.mY -= 1;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    StartCornerRightEdge();
                } else if (exitTile == TILE_FOLLOWER_TILE_RIGHT_EDGE) {
                    exitPos.mX += 0x10000;
                    exitPos.mY -= 1;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    StartRightEdge();
                } else if (exitTile == TILE_FOLLOWER_TILE_SHALLOW_RISE_TOP) {
                    exitPos.mX += 0xffff;
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    StartShallowRiseTop();
                } else if (exitTile == TILE_FOLLOWER_TILE_STEEP_RISE_RIGHT) {
                    exitPos.mX += 0xffff;
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    StartSteepRiseRight();
                } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_BOTTOM_RIGHT) {
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    ReverseSpeed();
                    mAngle = 0x3fff;
                    mAngle = mAngle - signedAngle;
                    StartSmallOrbitBottomRight();
                } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_TOP_LEFT) {
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    StartSmallOrbitTopLeft();
                } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_RIGHT_MINUS_X) {
                    exitPos.mX -= 0x10000;
                    exitPos.mY -= 0x20000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    ReverseSpeed();
                    mAngle = 0x3fff;
                    mAngle = mAngle - signedAngle;
                    StartLargeOrbitBottomRight();
                } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_LEFT_MINUS_X) {
                    exitPos.mX -= 0x10000;
                    exitPos.mY -= 0x20000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    StartLargeOrbitTopLeft();
                } else {
                    exitPos.mX += 0x10000;
                    exitPos.mY += 0x10000;
                    exitTile = GetTileValueAtFixedPos(exitPos.mX, exitPos.mY);
                    if (exitTile == TILE_FOLLOWER_TILE_DIAGONAL_RISE) {
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        ReverseSpeed();
                        StartDiagonalRise();
                    } else if (exitTile == TILE_FOLLOWER_TILE_CORNER_BOTTOM_RIGHT) {
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        ReverseSpeed();
                        StartCornerBottomEdge();
                    } else if (exitTile == TILE_FOLLOWER_TILE_BOTTOM_EDGE) {
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        ReverseSpeed();
                        StartBottomEdge();
                    } else if (exitTile == TILE_FOLLOWER_TILE_SHALLOW_RISE_BOTTOM) {
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        ReverseSpeed();
                        StartShallowRiseBottom();
                    } else if (exitTile == TILE_FOLLOWER_TILE_STEEP_RISE_LEFT) {
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        ReverseSpeed();
                        StartSteepRiseLeft();
                    } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_TOP_LEFT) {
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        ReverseSpeed();
                        mAngle = 0xbfff;
                        mAngle = mAngle - signedAngle;
                        StartSmallOrbitTopLeft();
                    } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_LEFT_PLUS_Y) {
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        ReverseSpeed();
                        mAngle = 0xbfff;
                        mAngle = mAngle - signedAngle;
                        StartLargeOrbitTopLeft();
                    } else {
                        mPos.mX = mOrbitTilePos.mX;
                        mPos.mY = mOrbitTilePos.mY;
                        mPos.mX += radius;
                        mVelocity.mX = 0;
                        mVelocity.mY = mSpeed;
                        StartFall();
                    }
                }
            }
        } else if ((s16) (signedAngle - 0x4000) >= 0) {
            PlaneVector otherExitPos;
            otherExitPos.mX = mOrbitTilePos.mX;
            otherExitPos.mY = mOrbitTilePos.mY;
            otherExitPos.mX -= 0x10000;
            otherExitPos.mY += radius;
            s32 otherExitTile = GetTileValueAtFixedPos(otherExitPos.mX, otherExitPos.mY);
            if (otherExitTile == 1) {
                ReverseSpeed();
                otherExitPos.mX += 0xffff;
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartDiagonalRise();
            } else if (otherExitTile == 4) {
                ReverseSpeed();
                otherExitPos.mX += 0x10000;
                otherExitPos.mY -= 1;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartCornerRightEdge();
            } else if (otherExitTile == 6) {
                ReverseSpeed();
                otherExitPos.mX += 0x10000;
                otherExitPos.mY -= 1;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartRightEdge();
            } else if (otherExitTile == 9) {
                ReverseSpeed();
                otherExitPos.mX += 0xffff;
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartShallowRiseTop();
            } else if (otherExitTile == 12) {
                ReverseSpeed();
                otherExitPos.mX += 0xffff;
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartSteepRiseRight();
            } else if (otherExitTile == 17) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartSmallOrbitBottomRight();
            } else if (otherExitTile == 20) {
                ReverseSpeed();
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                mAngle = 0xffff;
                mAngle = mAngle - (s16) (signedAngle - 0x4000);
                StartSmallOrbitTopLeft();
            } else if (otherExitTile == 22) {
                otherExitPos.mX -= 0x10000;
                otherExitPos.mY -= 0x20000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartLargeOrbitBottomRight();
            } else if (otherExitTile == 28) {
                ReverseSpeed();
                otherExitPos.mX -= 0x10000;
                otherExitPos.mY -= 0x20000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                mAngle = 0xffff;
                mAngle = mAngle - (s16) (signedAngle - 0x4000);
                StartLargeOrbitTopLeft();
            } else {
                otherExitPos.mY += 0x10000;
                otherExitTile = GetTileValueAtFixedPos(otherExitPos.mX, otherExitPos.mY);
                if (otherExitTile == 2) {
                    ReverseSpeed();
                    otherExitPos.mX += 0xffff;
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    StartDiagonalLower();
                } else if (otherExitTile == 5) {
                    ReverseSpeed();
                    otherExitPos.mX += 0xffff;
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    StartBottomEdge();
                } else if (otherExitTile == 6) {
                    otherExitPos.mX += 0x10000;
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    StartRightEdge();
                } else if (otherExitTile == 11) {
                    ReverseSpeed();
                    otherExitPos.mX += 0xffff;
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    StartShallowLowerBottom();
                } else if (otherExitTile == 14) {
                    ReverseSpeed();
                    otherExitPos.mX += 0xffff;
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    StartSteepLowerRight();
                } else if (otherExitTile == 18) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    mAngle = signedAngle - 0x4000;
                    StartSmallOrbitBottomLeft();
                } else if (otherExitTile == 19) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    ReverseSpeed();
                    mAngle = 0xbfff;
                    mAngle = mAngle - (s16) (signedAngle - 0x4000);
                    StartSmallOrbitTopRight();
                } else if (otherExitTile == 26) {
                    otherExitPos.mX -= 0x10000;
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    mAngle = signedAngle - 0x4000;
                    StartLargeOrbitBottomLeft();
                } else if (otherExitTile == 30) {
                    otherExitPos.mX -= 0x10000;
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    ReverseSpeed();
                    mAngle = 0xbfff;
                    mAngle = mAngle - (s16) (signedAngle - 0x4000);
                    StartLargeOrbitTopRight();
                } else {
                    otherExitPos.mX += 0x10000;
                    otherExitTile = GetTileValueAtFixedPos(otherExitPos.mX, otherExitPos.mY);
                    if (otherExitTile == 1) {
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        StartDiagonalRise();
                    } else if (otherExitTile == 8) {
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        StartShallowRiseBottom();
                    } else if (otherExitTile == 13) {
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        StartSteepRiseLeft();
                    } else if (otherExitTile == 17) {
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        mAngle = 0x7fff;
                        mAngle = mAngle - (s16) (signedAngle - 0x4000);
                        StartSmallOrbitBottomRight();
                    } else if (otherExitTile == 25) {
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        mAngle = 0x7fff;
                        mAngle = mAngle - (s16) (signedAngle - 0x4000);
                        StartLargeOrbitBottomRight();
                    } else {
                        mPos.mX = mOrbitTilePos.mX;
                        mPos.mY = mOrbitTilePos.mY;
                        mPos.mY += radius;
                        ReverseSpeed();
                        mVelocity.mX = mSpeed;
                        mVelocity.mY = 0;
                        StartFall();
                    }
                }
            }
        }
    }
}

void TileFollower::AdvanceOrbitBottomRight(s32 radius, s32 angleFactor) {
    PlaneVector prevPos;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    u16 prevAngle = mAngle;
    mAngle = prevAngle + MUL_FIXED12_ROUNDED(mSpeed, angleFactor);
    s32 negatedSine = -FX_SinIdx(mAngle);
    mVelocity.mX = MUL_FIXED12_ROUNDED(negatedSine, mSpeed);
    s32 velocityCosine = FX_CosIdx(mAngle);
    mVelocity.mY = MUL_FIXED12_ROUNDED(velocityCosine, mSpeed);
    mPos.mX = mOrbitCenter.mX;
    mPos.mY = mOrbitCenter.mY;
    s32 posCosine = FX_CosIdx(mAngle);
    mPos.mX += MUL_FIXED12_ROUNDED(posCosine, radius);
    s32 posSine = FX_SinIdx(mAngle);
    mPos.mY += MUL_FIXED12_ROUNDED(posSine, radius);
    if (TryReverseOnBlock()) {
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        mAngle = prevAngle;
        mVelocity.mX = -mVelocity.mX;
        mVelocity.mY = -mVelocity.mY;
    } else {
        s32 signedAngle = (s16) mAngle;
        if ((s16) (signedAngle - 0x4000) < 0) {
            PlaneVector exitPos;
            exitPos.mX = mOrbitTilePos.mX;
            exitPos.mY = mOrbitTilePos.mY;
            exitPos.mX += radius;
            exitPos.mY += radius;
            s32 exitTile = GetTileValueAtFixedPos(exitPos.mX, exitPos.mY);
            if (exitTile == TILE_FOLLOWER_TILE_DIAGONAL_LOWER) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                StartDiagonalLower();
            } else if (exitTile == TILE_FOLLOWER_TILE_SHALLOW_LOWER_TOP) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                StartShallowLowerTop();
            } else if (exitTile == TILE_FOLLOWER_TILE_STEEP_LOWER_LEFT) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                StartSteepLowerLeft();
            } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_BOTTOM_LEFT) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                StartSmallOrbitBottomLeft();
            } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_TOP_RIGHT) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                mAngle = 0x7fff;
                mAngle = mAngle - (s16) (signedAngle - 0x4000);
                StartSmallOrbitTopRight();
            } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_LEFT) {
                exitPos.mY -= 0x20000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                StartLargeOrbitBottomLeft();
            } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_RIGHT) {
                exitPos.mY -= 0x20000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                mAngle = 0x7fff;
                mAngle = mAngle - (s16) (signedAngle - 0x4000);
                StartLargeOrbitTopRight();
            } else {
                exitPos.mY += 0x10000;
                exitTile = GetTileValueAtFixedPos(exitPos.mX, exitPos.mY);
                if (exitTile == TILE_FOLLOWER_TILE_DIAGONAL_RISE) {
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    ReverseSpeed();
                    StartDiagonalRise();
                } else if (exitTile == TILE_FOLLOWER_TILE_CORNER_BOTTOM_RIGHT) {
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    ReverseSpeed();
                    StartCornerBottomEdge();
                } else if (exitTile == TILE_FOLLOWER_TILE_BOTTOM_EDGE) {
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    ReverseSpeed();
                    StartBottomEdge();
                } else if (exitTile == TILE_FOLLOWER_TILE_SHALLOW_RISE_BOTTOM) {
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    ReverseSpeed();
                    StartShallowRiseBottom();
                } else if (exitTile == TILE_FOLLOWER_TILE_STEEP_RISE_LEFT) {
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    ReverseSpeed();
                    StartSteepRiseLeft();
                } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_BOTTOM_RIGHT) {
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    mAngle = ANGLE_HALF_TURN;
                    mAngle = mAngle + (s16) (signedAngle - 0x4000);
                    StartSmallOrbitBottomRight();
                } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_TOP_LEFT) {
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    ReverseSpeed();
                    mAngle = 0xbfff;
                    mAngle = mAngle - (s16) (signedAngle - 0x4000);
                    StartSmallOrbitTopLeft();
                } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_RIGHT_PLUS_Y) {
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    mAngle = ANGLE_HALF_TURN;
                    mAngle = mAngle + (s16) (signedAngle - 0x4000);
                    StartLargeOrbitBottomRight();
                } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_LEFT_PLUS_Y) {
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    ReverseSpeed();
                    mAngle = 0xbfff;
                    mAngle = mAngle - (s16) (signedAngle - 0x4000);
                    StartLargeOrbitTopLeft();
                } else {
                    exitPos.mX -= 0x10000;
                    exitTile = GetTileValueAtFixedPos(exitPos.mX, exitPos.mY);
                    if (exitTile == TILE_FOLLOWER_TILE_DIAGONAL_LOWER) {
                        exitPos.mX += 0xffff;
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        StartDiagonalLower();
                    } else if (exitTile == TILE_FOLLOWER_TILE_RIGHT_EDGE) {
                        exitPos.mX += 0x10000;
                        exitPos.mY -= 0x10000;
                        ReverseSpeed();
                        StartRightEdge();
                    } else if (exitTile == TILE_FOLLOWER_TILE_SHALLOW_LOWER_BOTTOM) {
                        exitPos.mX += 0xffff;
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        StartShallowLowerBottom();
                    } else if (exitTile == TILE_FOLLOWER_TILE_STEEP_LOWER_RIGHT) {
                        exitPos.mX += 0xffff;
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        StartSteepLowerRight();
                    } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_BOTTOM_LEFT) {
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        ReverseSpeed();
                        mAngle = 0xffff;
                        mAngle = mAngle - (s16) (signedAngle - 0x4000);
                        StartSmallOrbitBottomLeft();
                    } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_LEFT_MINUS_X_PLUS_Y) {
                        exitPos.mX -= 0x10000;
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        ReverseSpeed();
                        mAngle = 0xffff;
                        mAngle = mAngle - (s16) (signedAngle - 0x4000);
                        StartLargeOrbitBottomLeft();
                    } else {
                        mPos.mX = mOrbitTilePos.mX;
                        mPos.mY = mOrbitTilePos.mY;
                        mPos.mX += radius;
                        mPos.mY += radius;
                        ReverseSpeed();
                        mVelocity.mX = mSpeed;
                        mVelocity.mY = 0;
                        StartFall();
                    }
                }
            }
        } else if ((s16) (signedAngle - 0x8000) >= 0) {
            PlaneVector otherExitPos;
            otherExitPos.mX = mOrbitTilePos.mX;
            otherExitPos.mY = mOrbitTilePos.mY;
            s32 otherExitTile = GetTileValueAtFixedPos(otherExitPos.mX, otherExitPos.mY);
            if (otherExitTile == 2) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartDiagonalLower();
            } else if (otherExitTile == 10) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartShallowLowerTop();
            } else if (otherExitTile == 15) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartSteepLowerLeft();
            } else if (otherExitTile == 18) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                ReverseSpeed();
                mAngle = 0x3fff;
                mAngle = mAngle - (s16) (signedAngle - 0x8000);
                StartSmallOrbitBottomLeft();
            } else if (otherExitTile == 19) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartSmallOrbitTopRight();
            } else if (otherExitTile == 23) {
                otherExitPos.mY -= 0x20000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                ReverseSpeed();
                mAngle = 0x3fff;
                mAngle = mAngle - (s16) (signedAngle - 0x8000);
                StartLargeOrbitBottomLeft();
            } else if (otherExitTile == 27) {
                otherExitPos.mY -= 0x20000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartLargeOrbitTopRight();
            } else {
                otherExitPos.mX -= 0x10000;
                otherExitTile = GetTileValueAtFixedPos(otherExitPos.mX, otherExitPos.mY);
                if (otherExitTile == 1) {
                    otherExitPos.mX += 0xffff;
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    ReverseSpeed();
                    StartDiagonalRise();
                } else if (otherExitTile == 4) {
                    otherExitPos.mX += 0x10000;
                    otherExitPos.mY -= 1;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    ReverseSpeed();
                    StartCornerRightEdge();
                } else if (otherExitTile == 6) {
                    otherExitPos.mX += 0x10000;
                    otherExitPos.mY -= 1;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    ReverseSpeed();
                    StartRightEdge();
                } else if (otherExitTile == 9) {
                    otherExitPos.mX += 0xffff;
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    ReverseSpeed();
                    StartShallowRiseTop();
                } else if (otherExitTile == 12) {
                    otherExitPos.mX += 0xffff;
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    ReverseSpeed();
                    StartSteepRiseRight();
                } else if (otherExitTile == 17) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    mAngle = ANGLE_QUARTER_TURN;
                    mAngle = mAngle + (s16) (signedAngle - 0x8000);
                    StartSmallOrbitBottomRight();
                } else if (otherExitTile == 20) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    ReverseSpeed();
                    mAngle = 0xffff;
                    mAngle = mAngle - (s16) (signedAngle - 0x8000);
                    StartSmallOrbitTopLeft();
                } else if (otherExitTile == 22) {
                    otherExitPos.mX -= 0x10000;
                    otherExitPos.mY -= 0x20000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    mAngle = ANGLE_QUARTER_TURN;
                    mAngle = mAngle + (s16) (signedAngle - 0x8000);
                    StartLargeOrbitBottomRight();
                } else if (otherExitTile == 28) {
                    otherExitPos.mX -= 0x10000;
                    otherExitPos.mY -= 0x20000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    ReverseSpeed();
                    mAngle = 0xffff;
                    mAngle = mAngle - (s16) (signedAngle - 0x8000);
                    StartLargeOrbitTopLeft();
                } else {
                    otherExitPos.mY += 0x10000;
                    otherExitTile = GetTileValueAtFixedPos(otherExitPos.mX, otherExitPos.mY);
                    if (otherExitTile == 2) {
                        otherExitPos.mX += 0xffff;
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        StartDiagonalLower();
                    } else if (otherExitTile == 5) {
                        otherExitPos.mX += 0xffff;
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        StartBottomEdge();
                    } else if (otherExitTile == 11) {
                        otherExitPos.mX += 0xffff;
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        StartShallowLowerBottom();
                    } else if (otherExitTile == 14) {
                        otherExitPos.mX += 0xffff;
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        StartSteepLowerRight();
                    } else if (otherExitTile == 19) {
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        mAngle = 0xbfff;
                        mAngle = mAngle - (s16) (signedAngle - 0x8000);
                        StartSmallOrbitTopRight();
                    } else if (otherExitTile == 30) {
                        otherExitPos.mX -= 0x10000;
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        mAngle = 0xbfff;
                        mAngle = mAngle - (s16) (signedAngle - 0x8000);
                        StartLargeOrbitTopRight();
                    } else {
                        mPos.mX = mOrbitTilePos.mX;
                        mPos.mY = mOrbitTilePos.mY;
                        ReverseSpeed();
                        mVelocity.mX = 0;
                        mVelocity.mY = mSpeed;
                        StartFall();
                    }
                }
            }
        }
    }
}

void TileFollower::AdvanceOrbitTopRight(s32 radius, s32 angleFactor) {
    PlaneVector prevPos;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    u16 prevAngle = mAngle;
    mAngle = prevAngle + MUL_FIXED12_ROUNDED(mSpeed, angleFactor);
    s32 negatedSine = -FX_SinIdx(mAngle);
    mVelocity.mX = MUL_FIXED12_ROUNDED(negatedSine, mSpeed);
    s32 velocityCosine = FX_CosIdx(mAngle);
    mVelocity.mY = MUL_FIXED12_ROUNDED(velocityCosine, mSpeed);
    mPos.mX = mOrbitCenter.mX;
    mPos.mY = mOrbitCenter.mY;
    s32 posCosine = FX_CosIdx(mAngle);
    mPos.mX += MUL_FIXED12_ROUNDED(posCosine, radius);
    s32 posSine = FX_SinIdx(mAngle);
    mPos.mY += MUL_FIXED12_ROUNDED(posSine, radius);
    if (TryReverseOnBlock()) {
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        mAngle = prevAngle;
        mVelocity.mX = -mVelocity.mX;
        mVelocity.mY = -mVelocity.mY;
    } else {
        s32 signedAngle = (s16) mAngle;
        if ((s16) (signedAngle - 0x8000) < 0) {
            PlaneVector exitPos;
            exitPos.mX = mOrbitTilePos.mX;
            exitPos.mY = mOrbitTilePos.mY;
            exitPos.mY += radius + 0x10000;
            s32 exitTile = GetTileValueAtFixedPos(exitPos.mX, exitPos.mY);
            if (exitTile == TILE_FOLLOWER_TILE_DIAGONAL_RISE) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                StartDiagonalRise();
            } else if (exitTile == TILE_FOLLOWER_TILE_CORNER_BOTTOM_RIGHT) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                StartCornerBottomEdge();
            } else if (exitTile == TILE_FOLLOWER_TILE_BOTTOM_EDGE) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                StartBottomEdge();
            } else if (exitTile == TILE_FOLLOWER_TILE_SHALLOW_RISE_BOTTOM) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                StartShallowRiseBottom();
            } else if (exitTile == TILE_FOLLOWER_TILE_STEEP_RISE_LEFT) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                StartSteepRiseLeft();
            } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_BOTTOM_RIGHT) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                StartSmallOrbitBottomRight();
            } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_TOP_LEFT) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                mAngle = 0xbfff;
                mAngle = mAngle - (s16) (signedAngle - 0x8000);
                StartSmallOrbitTopLeft();
            } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_RIGHT_PLUS_Y) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                StartLargeOrbitBottomRight();
            } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_LEFT_PLUS_Y) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                mAngle = 0xbfff;
                mAngle = mAngle - (s16) (signedAngle - 0x8000);
                StartLargeOrbitTopLeft();
            } else {
                exitPos.mX -= 0x10000;
                exitTile = GetTileValueAtFixedPos(exitPos.mX, exitPos.mY);
                if (exitTile == TILE_FOLLOWER_TILE_DIAGONAL_LOWER) {
                    exitPos.mX += 0xffff;
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    StartDiagonalLower();
                } else if (exitTile == TILE_FOLLOWER_TILE_BOTTOM_EDGE) {
                    exitPos.mX += 0xffff;
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    StartBottomEdge();
                } else if (exitTile == TILE_FOLLOWER_TILE_RIGHT_EDGE) {
                    exitPos.mX += 0x10000;
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    ReverseSpeed();
                    StartRightEdge();
                } else if (exitTile == TILE_FOLLOWER_TILE_SHALLOW_LOWER_BOTTOM) {
                    exitPos.mX += 0xffff;
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    StartShallowLowerBottom();
                } else if (exitTile == TILE_FOLLOWER_TILE_STEEP_LOWER_RIGHT) {
                    exitPos.mX += 0xffff;
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    StartSteepLowerRight();
                } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_BOTTOM_LEFT) {
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    ReverseSpeed();
                    mAngle = 0xffff;
                    mAngle = mAngle - (s16) (signedAngle - 0x8000);
                    StartSmallOrbitBottomLeft();
                } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_TOP_RIGHT) {
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    mAngle = ANGLE_THREE_QUARTER_TURN;
                    mAngle = mAngle + (s16) (signedAngle - 0x8000);
                    StartSmallOrbitTopRight();
                } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_LEFT_MINUS_X_PLUS_Y) {
                    exitPos.mX -= 0x10000;
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    ReverseSpeed();
                    mAngle = 0xffff;
                    mAngle = mAngle - (s16) (signedAngle - 0x8000);
                    StartLargeOrbitBottomLeft();
                } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_RIGHT_MINUS_X_PLUS_Y) {
                    exitPos.mX -= 0x10000;
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    mAngle = ANGLE_THREE_QUARTER_TURN;
                    mAngle = mAngle + (s16) (signedAngle - 0x8000);
                    StartLargeOrbitTopRight();
                } else {
                    exitPos.mY -= 0x10000;
                    exitTile = GetTileValueAtFixedPos(exitPos.mX, exitPos.mY);
                    if (exitTile == TILE_FOLLOWER_TILE_DIAGONAL_RISE) {
                        exitPos.mX += 0xffff;
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        StartDiagonalRise();
                    } else if (exitTile == TILE_FOLLOWER_TILE_SHALLOW_RISE_TOP) {
                        exitPos.mX += 0xffff;
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        StartShallowRiseTop();
                    } else if (exitTile == TILE_FOLLOWER_TILE_STEEP_RISE_RIGHT) {
                        exitPos.mX += 0xffff;
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        StartSteepRiseRight();
                    } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_BOTTOM_RIGHT) {
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        ReverseSpeed();
                        mAngle = 0x3fff;
                        mAngle = mAngle - (s16) (signedAngle - 0x8000);
                        StartSmallOrbitBottomRight();
                    } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_RIGHT_MINUS_X) {
                        exitPos.mX -= 0x10000;
                        exitPos.mY -= 0x20000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        ReverseSpeed();
                        mAngle = 0x3fff;
                        mAngle = mAngle - (s16) (signedAngle - 0x8000);
                        StartLargeOrbitBottomRight();
                    } else {
                        mPos.mX = mOrbitTilePos.mX;
                        mPos.mY = mOrbitTilePos.mY;
                        mPos.mY += radius;
                        ReverseSpeed();
                        mVelocity.mX = 0;
                        mVelocity.mY = mSpeed;
                        StartFall();
                    }
                }
            }
        } else if ((s16) (signedAngle - 0xc000) >= 0) {
            PlaneVector otherExitPos;
            otherExitPos.mX = mOrbitTilePos.mX;
            otherExitPos.mY = mOrbitTilePos.mY;
            otherExitPos.mX += radius;
            otherExitPos.mY += 0x10000;
            s32 otherExitTile = GetTileValueAtFixedPos(otherExitPos.mX, otherExitPos.mY);
            if (otherExitTile == 1) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartDiagonalRise();
            } else if (otherExitTile == 4) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartCornerBottomEdge();
            } else if (otherExitTile == 5) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartBottomEdge();
            } else if (otherExitTile == 8) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartShallowRiseBottom();
            } else if (otherExitTile == 13) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartSteepRiseLeft();
            } else if (otherExitTile == 17) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                ReverseSpeed();
                mAngle = 0x7fff;
                mAngle = mAngle - (s16) (signedAngle - 0xc000);
                StartSmallOrbitBottomRight();
            } else if (otherExitTile == 20) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartSmallOrbitTopLeft();
            } else if (otherExitTile == 25) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                ReverseSpeed();
                mAngle = 0x7fff;
                mAngle = mAngle - (s16) (signedAngle - 0xc000);
                StartLargeOrbitBottomRight();
            } else if (otherExitTile == 31) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartLargeOrbitTopLeft();
            } else {
                otherExitPos.mY -= 0x10000;
                otherExitTile = GetTileValueAtFixedPos(otherExitPos.mX, otherExitPos.mY);
                if (otherExitTile == 2) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    StartDiagonalLower();
                } else if (otherExitTile == 10) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    StartShallowLowerTop();
                } else if (otherExitTile == 15) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    StartSteepLowerLeft();
                } else if (otherExitTile == 18) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    ReverseSpeed();
                    mAngle = 0x3fff;
                    mAngle = mAngle - (s16) (signedAngle - 0xc000);
                    StartSmallOrbitBottomLeft();
                } else if (otherExitTile == 19) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    mAngle = ANGLE_HALF_TURN;
                    mAngle = mAngle + (s16) (signedAngle - 0xc000);
                    StartSmallOrbitTopRight();
                } else if (otherExitTile == 23) {
                    otherExitPos.mY -= 0x20000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    ReverseSpeed();
                    mAngle = 0x3fff;
                    mAngle = mAngle - (s16) (signedAngle - 0xc000);
                    StartLargeOrbitBottomLeft();
                } else if (otherExitTile == 27) {
                    otherExitPos.mY -= 0x20000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    mAngle = ANGLE_HALF_TURN;
                    mAngle = mAngle + (s16) (signedAngle - 0xc000);
                    StartLargeOrbitTopRight();
                } else {
                    otherExitPos.mX -= 0x10000;
                    otherExitTile = GetTileValueAtFixedPos(otherExitPos.mX, otherExitPos.mY);
                    if (otherExitTile == 1) {
                        otherExitPos.mX += 0xffff;
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        StartDiagonalRise();
                    } else if (otherExitTile == 4) {
                        otherExitPos.mX += 0x10000;
                        otherExitPos.mY -= 1;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        StartCornerRightEdge();
                    } else if (otherExitTile == 6) {
                        otherExitPos.mX += 0x10000;
                        otherExitPos.mY -= 1;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        StartRightEdge();
                    } else if (otherExitTile == 9) {
                        otherExitPos.mX += 0xffff;
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        StartShallowRiseTop();
                    } else if (otherExitTile == 12) {
                        otherExitPos.mX += 0xffff;
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        StartSteepRiseRight();
                    } else if (otherExitTile == 20) {
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        mAngle = 0xffff;
                        mAngle = mAngle - (s16) (signedAngle - 0xc000);
                        StartSmallOrbitTopLeft();
                    } else if (otherExitTile == 28) {
                        otherExitPos.mX -= 0x10000;
                        otherExitPos.mY -= 0x20000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        mAngle = 0xffff;
                        mAngle = mAngle - (s16) (signedAngle - 0xc000);
                        StartLargeOrbitTopLeft();
                    } else {
                        mPos.mX = mOrbitTilePos.mX;
                        mPos.mY = mOrbitTilePos.mY;
                        mPos.mX += radius;
                        mVelocity.mX = mSpeed;
                        mVelocity.mY = 0;
                        StartFall();
                    }
                }
            }
        }
    }
}

void TileFollower::AdvanceOrbitTopLeft(s32 radius, s32 angleFactor) {
    PlaneVector prevPos;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    u16 prevAngle = mAngle;
    mAngle = prevAngle + MUL_FIXED12_ROUNDED(mSpeed, angleFactor);
    s32 negatedSine = -FX_SinIdx(mAngle);
    mVelocity.mX = MUL_FIXED12_ROUNDED(negatedSine, mSpeed);
    s32 velocityCosine = FX_CosIdx(mAngle);
    mVelocity.mY = MUL_FIXED12_ROUNDED(velocityCosine, mSpeed);
    mPos.mX = mOrbitCenter.mX;
    mPos.mY = mOrbitCenter.mY;
    s32 posCosine = FX_CosIdx(mAngle);
    mPos.mX += MUL_FIXED12_ROUNDED(posCosine, radius);
    s32 posSine = FX_SinIdx(mAngle);
    mPos.mY += MUL_FIXED12_ROUNDED(posSine, radius);
    if (TryReverseOnBlock()) {
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        mAngle = prevAngle;
        mVelocity.mX = -mVelocity.mX;
        mVelocity.mY = -mVelocity.mY;
    } else {
        s32 signedAngle = (s16) mAngle;
        if ((s16) (signedAngle - 0xc000) < 0) {
            PlaneVector exitPos;
            exitPos.mX = mOrbitTilePos.mX;
            exitPos.mY = mOrbitTilePos.mY;
            exitPos.mX -= 0x10000;
            exitPos.mY += 0x10000;
            s32 exitTile = GetTileValueAtFixedPos(exitPos.mX, exitPos.mY);
            if (exitTile == TILE_FOLLOWER_TILE_DIAGONAL_LOWER) {
                exitPos.mX += 0xffff;
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                StartDiagonalLower();
            } else if (exitTile == TILE_FOLLOWER_TILE_BOTTOM_EDGE) {
                exitPos.mX += 0xffff;
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                StartBottomEdge();
            } else if (exitTile == TILE_FOLLOWER_TILE_RIGHT_EDGE) {
                exitPos.mX += 0x10000;
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                StartRightEdge();
            } else if (exitTile == TILE_FOLLOWER_TILE_SHALLOW_LOWER_BOTTOM) {
                exitPos.mX += 0xffff;
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                StartShallowLowerBottom();
            } else if (exitTile == TILE_FOLLOWER_TILE_STEEP_LOWER_RIGHT) {
                exitPos.mX += 0xffff;
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                StartSteepLowerRight();
            } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_BOTTOM_LEFT) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                mAngle = 0xffff;
                mAngle = mAngle - (s16) (signedAngle - 0xc000);
                StartSmallOrbitBottomLeft();
            } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_TOP_RIGHT) {
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                StartSmallOrbitTopRight();
            } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_LEFT_MINUS_X_PLUS_Y) {
                exitPos.mX -= 0x10000;
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                ReverseSpeed();
                mAngle = 0xffff;
                mAngle = mAngle - (s16) (signedAngle - 0xc000);
                StartLargeOrbitBottomLeft();
            } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_RIGHT_MINUS_X_PLUS_Y) {
                exitPos.mX -= 0x10000;
                exitPos.mY -= 0x10000;
                mPos.mX = exitPos.mX;
                mPos.mY = exitPos.mY;
                StartLargeOrbitTopRight();
            } else {
                exitPos.mY -= 0x10000;
                exitTile = GetTileValueAtFixedPos(exitPos.mX, exitPos.mY);
                if (exitTile == TILE_FOLLOWER_TILE_DIAGONAL_RISE) {
                    exitPos.mX += 0xffff;
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    StartDiagonalRise();
                } else if (exitTile == TILE_FOLLOWER_TILE_CORNER_BOTTOM_RIGHT) {
                    exitPos.mX += 0x10000;
                    exitPos.mY -= 1;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    StartCornerRightEdge();
                } else if (exitTile == TILE_FOLLOWER_TILE_RIGHT_EDGE) {
                    exitPos.mX += 0x10000;
                    exitPos.mY -= 1;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    StartRightEdge();
                } else if (exitTile == TILE_FOLLOWER_TILE_SHALLOW_RISE_TOP) {
                    exitPos.mX += 0xffff;
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    StartShallowRiseTop();
                } else if (exitTile == TILE_FOLLOWER_TILE_STEEP_RISE_RIGHT) {
                    exitPos.mX += 0xffff;
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    StartSteepRiseRight();
                } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_BOTTOM_RIGHT) {
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    ReverseSpeed();
                    mAngle = 0x3fff;
                    mAngle = mAngle - (s16) (signedAngle - 0xc000);
                    StartSmallOrbitBottomRight();
                } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_TOP_LEFT) {
                    exitPos.mY -= 0x10000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    mAngle = signedAngle - 0xc000;
                    StartSmallOrbitTopLeft();
                } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_RIGHT_MINUS_X) {
                    exitPos.mX -= 0x10000;
                    exitPos.mY -= 0x20000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    ReverseSpeed();
                    mAngle = 0x3fff;
                    mAngle = mAngle - (s16) (signedAngle - 0xc000);
                    StartLargeOrbitBottomRight();
                } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_LEFT_MINUS_X) {
                    exitPos.mX -= 0x10000;
                    exitPos.mY -= 0x20000;
                    mPos.mX = exitPos.mX;
                    mPos.mY = exitPos.mY;
                    mAngle = signedAngle - 0xc000;
                    StartLargeOrbitTopLeft();
                } else {
                    exitPos.mX += 0x10000;
                    exitTile = GetTileValueAtFixedPos(exitPos.mX, exitPos.mY);
                    if (exitTile == TILE_FOLLOWER_TILE_DIAGONAL_LOWER) {
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        ReverseSpeed();
                        StartDiagonalLower();
                    } else if (exitTile == TILE_FOLLOWER_TILE_SHALLOW_LOWER_TOP) {
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        ReverseSpeed();
                        StartShallowLowerTop();
                    } else if (exitTile == TILE_FOLLOWER_TILE_STEEP_LOWER_LEFT) {
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        ReverseSpeed();
                        StartSteepLowerLeft();
                    } else if (exitTile == TILE_FOLLOWER_TILE_SMALL_ORBIT_TOP_RIGHT) {
                        exitPos.mY -= 0x10000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        ReverseSpeed();
                        mAngle = 0x7fff;
                        mAngle = mAngle - (s16) (signedAngle - 0xc000);
                        StartSmallOrbitTopRight();
                    } else if (exitTile == TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_RIGHT) {
                        exitPos.mY -= 0x20000;
                        mPos.mX = exitPos.mX;
                        mPos.mY = exitPos.mY;
                        ReverseSpeed();
                        mAngle = 0x7fff;
                        mAngle = mAngle - (s16) (signedAngle - 0xc000);
                        StartLargeOrbitTopRight();
                    } else {
                        mPos.mX = mOrbitTilePos.mX;
                        mPos.mY = mOrbitTilePos.mY;
                        mVelocity.mX = mSpeed;
                        mVelocity.mY = 0;
                        StartFall();
                    }
                }
            }
        } else if ((s16) (signedAngle - 0x10000) >= 0) {
            PlaneVector otherExitPos;
            otherExitPos.mX = mOrbitTilePos.mX;
            otherExitPos.mY = mOrbitTilePos.mY;
            otherExitPos.mX += radius - 0x10000;
            otherExitPos.mY += radius + 0x10000;
            s32 otherExitTile = GetTileValueAtFixedPos(otherExitPos.mX, otherExitPos.mY);
            if (otherExitTile == 2) {
                otherExitPos.mX += 0xffff;
                otherExitPos.mY -= 0x10000;
                ReverseSpeed();
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartDiagonalLower();
            } else if (otherExitTile == 5) {
                otherExitPos.mX += 0xffff;
                otherExitPos.mY -= 0x10000;
                ReverseSpeed();
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartBottomEdge();
            } else if (otherExitTile == 6) {
                otherExitPos.mX += 0x10000;
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartRightEdge();
            } else if (otherExitTile == 11) {
                otherExitPos.mX += 0xffff;
                otherExitPos.mY -= 0x10000;
                ReverseSpeed();
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartShallowLowerBottom();
            } else if (otherExitTile == 14) {
                otherExitPos.mX += 0xffff;
                otherExitPos.mY -= 0x10000;
                ReverseSpeed();
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartSteepLowerRight();
            } else if (otherExitTile == 18) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartSmallOrbitBottomLeft();
            } else if (otherExitTile == 19) {
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                ReverseSpeed();
                mAngle = 0xbfff;
                mAngle = mAngle - (s16) (signedAngle - 0x10000);
                StartSmallOrbitTopRight();
            } else if (otherExitTile == 26) {
                otherExitPos.mX -= 0x10000;
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                StartLargeOrbitBottomLeft();
            } else if (otherExitTile == 30) {
                otherExitPos.mX -= 0x10000;
                otherExitPos.mY -= 0x10000;
                mPos.mX = otherExitPos.mX;
                mPos.mY = otherExitPos.mY;
                ReverseSpeed();
                mAngle = 0xbfff;
                mAngle = mAngle - (s16) (signedAngle - 0x10000);
                StartLargeOrbitTopRight();
            } else {
                otherExitPos.mX += 0x10000;
                otherExitTile = GetTileValueAtFixedPos(otherExitPos.mX, otherExitPos.mY);
                if (otherExitTile == 1) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    StartDiagonalRise();
                } else if (otherExitTile == 4) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    StartCornerBottomEdge();
                } else if (otherExitTile == 5) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    StartBottomEdge();
                } else if (otherExitTile == 8) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    StartShallowRiseBottom();
                } else if (otherExitTile == 13) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    StartSteepRiseLeft();
                } else if (otherExitTile == 17) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    mAngle = 0x7fff;
                    mAngle = mAngle - (s16) (signedAngle - 0x10000);
                    ReverseSpeed();
                    StartSmallOrbitBottomRight();
                } else if (otherExitTile == 20) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    mAngle = ANGLE_THREE_QUARTER_TURN;
                    mAngle = mAngle + (s16) (signedAngle - 0x10000);
                    StartSmallOrbitTopLeft();
                } else if (otherExitTile == 25) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    ReverseSpeed();
                    mAngle = 0x7fff;
                    mAngle = mAngle - (s16) (signedAngle - 0x10000);
                    StartLargeOrbitBottomRight();
                } else if (otherExitTile == 31) {
                    otherExitPos.mY -= 0x10000;
                    mPos.mX = otherExitPos.mX;
                    mPos.mY = otherExitPos.mY;
                    mAngle = ANGLE_THREE_QUARTER_TURN;
                    mAngle = mAngle + (s16) (signedAngle - 0x10000);
                    StartLargeOrbitTopLeft();
                } else {
                    otherExitPos.mY -= 0x10000;
                    otherExitTile = GetTileValueAtFixedPos(otherExitPos.mX, otherExitPos.mY);
                    if (otherExitTile == 2) {
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        StartDiagonalLower();
                    } else if (otherExitTile == 10) {
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        StartShallowLowerTop();
                    } else if (otherExitTile == 15) {
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        StartSteepLowerLeft();
                    } else if (otherExitTile == 18) {
                        otherExitPos.mY -= 0x10000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        mAngle = 0x3fff;
                        mAngle = mAngle - (s16) (signedAngle - 0x10000);
                        StartSmallOrbitBottomLeft();
                    } else if (otherExitTile == 23) {
                        otherExitPos.mY -= 0x20000;
                        mPos.mX = otherExitPos.mX;
                        mPos.mY = otherExitPos.mY;
                        ReverseSpeed();
                        mAngle = 0x3fff;
                        mAngle = mAngle - (s16) (signedAngle - 0x10000);
                        StartLargeOrbitBottomLeft();
                    } else {
                        mPos.mX = mOrbitTilePos.mX;
                        mPos.mY = mOrbitTilePos.mY;
                        mPos.mX += radius;
                        mPos.mY += radius;
                        mVelocity.mX = 0;
                        mVelocity.mY = mSpeed;
                        StartFall();
                    }
                }
            }
        }
    }
}

void TileFollower::AdvanceDiagonalRise() {
    PlaneVector prevPos;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    mVelocity.mX = mSpeed;
    mVelocity.mX = mVelocity.mX * 0xb50;
    mVelocity.mX = mVelocity.mX >> 12;
    mVelocity.mY = mVelocity.mX;
    mPos.mX += mVelocity.mX;
    mPos.mY += mVelocity.mY;
    if (TryReverseOnBlock()) {
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        mVelocity.mX = mSpeed;
        mVelocity.mX = mVelocity.mX * 0xb50;
        mVelocity.mX = mVelocity.mX >> 12;
        mVelocity.mY = mVelocity.mX;
    } else {
        PlaneVector lookupPos;
        lookupPos.mX = mPos.mX;
        lookupPos.mY = mPos.mY;
        lookupPos.mY += 0x10000;
        lookupPos.mY &= -0x10000;
        s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue != 1) {
            if ((lookupPos.mX & 0xffff) < 0x8000) {
                StartRiseThenLowerSegmentLeft();
            } else {
                StartRiseThenLowerSegment();
            }
        }
    }
}

void TileFollower::AdvanceDiagonalLower() {
    PlaneVector prevPos;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    mVelocity.mX = mSpeed;
    mVelocity.mX = mVelocity.mX * 0xb50;
    mVelocity.mX = mVelocity.mX >> 12;
    mVelocity.mY = -mVelocity.mX;
    mPos.mX += mVelocity.mX;
    mPos.mY += mVelocity.mY;
    if (TryReverseOnBlock()) {
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        mVelocity.mX = mSpeed;
        mVelocity.mX = mVelocity.mX * 0xb50;
        mVelocity.mX = mVelocity.mX >> 12;
        mVelocity.mY = -mVelocity.mX;
    } else {
        PlaneVector lookupPos;
        lookupPos.mX = mPos.mX;
        lookupPos.mY = mPos.mY;
        lookupPos.mY += 0x10000;
        lookupPos.mY &= -0x10000;
        s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue != 2) {
            if ((lookupPos.mX & 0xffff) < 0x8000) {
                StartLowerThenRiseSegmentLeft();
            } else {
                StartLowerThenRiseSegment();
            }
        }
    }
}

void TileFollower::AdvanceCornerRightEdge() {
    PlaneVector prevPos;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    s32 speedCopy = mSpeed;
    mVelocity.mX = 0;
    mVelocity.mY = speedCopy;
    mPos.mY += speedCopy;
    if (TryReverseOnBlock()) {
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        s32 speedAfterBlock = mSpeed;
        mVelocity.mX = 0;
        mVelocity.mY = speedAfterBlock;
    } else {
        PlaneVector lookupPos;
        lookupPos.mX = mPos.mX;
        lookupPos.mY = mPos.mY;
        lookupPos.mY += 0x10000;
        lookupPos.mX -= 0x10000;
        lookupPos.mY &= -0x10000;
        s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue != 4) {
            if ((mPos.mY & 0xffff) < 0x8000) {
                if (tileValue == 6) {
                    StartRightEdge();
                } else {
                    StartRiseThenLowerSegmentLeft();
                }
            } else {
                lookupPos.mX += 0x10000;
                lookupPos.mX -= 1;
                mPos.mX = lookupPos.mX;
                mPos.mY = lookupPos.mY;
                StartCornerBottomEdge();
            }
        }
    }
}

void TileFollower::RaiseOneAndStartRiseThenLower() {
    mPos.mY -= 1;
    StartRiseThenLowerSegment();
}

void TileFollower::AdvanceCornerBottomEdge() {
    PlaneVector prevPos;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    s32 speedCopy = mSpeed;
    mVelocity.mX = speedCopy;
    mVelocity.mY = 0;
    mPos.mX += speedCopy;
    if (TryReverseOnBlock()) {
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        mVelocity.mX = mSpeed;
        mVelocity.mY = 0;
    } else {
        PlaneVector lookupPos;
        lookupPos.mX = mPos.mX;
        lookupPos.mY = mPos.mY;
        lookupPos.mY += 0x10000;
        lookupPos.mY &= -0x10000;
        s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue != 4) {
            if ((lookupPos.mX & 0xffff) < 0x8000) {
                StartCornerRightEdge();
            } else if (tileValue == 5) {
                StartBottomEdge();
            } else {
                RaiseOneAndStartRiseThenLower();
            }
        }
    }
}

void TileFollower::AdvanceBottomEdge() {
    PlaneVector prevPos;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    s32 speedCopy = mSpeed;
    mVelocity.mX = speedCopy;
    mVelocity.mY = 0;
    mPos.mX += speedCopy;
    if (TryReverseOnBlock()) {
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        mVelocity.mX = mSpeed;
        mVelocity.mY = 0;
    } else {
        PlaneVector lookupPos;
        lookupPos.mX = mPos.mX;
        lookupPos.mY = mPos.mY;
        lookupPos.mY += 0x10000;
        lookupPos.mY &= -0x10000;
        s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue != 5) {
            if ((lookupPos.mX & 0xffff) < 0x8000) {
                mPos.mY -= 1;
                StartLowerThenRiseSegmentLeft();
            } else {
                RaiseOneAndStartRiseThenLower();
            }
        }
    }
}

void TileFollower::AdvanceRightEdge() {
    PlaneVector prevPos;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    s32 speedCopy = mSpeed;
    mVelocity.mX = 0;
    mVelocity.mY = speedCopy;
    mPos.mY += speedCopy;
    if (TryReverseOnBlock()) {
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        s32 speedAfterBlock = mSpeed;
        mVelocity.mX = 0;
        mVelocity.mY = speedAfterBlock;
    } else {
        PlaneVector lookupPos;
        lookupPos.mX = mPos.mX;
        lookupPos.mY = mPos.mY;
        lookupPos.mY += 0x10000;
        lookupPos.mY &= -0x10000;
        lookupPos.mX -= 0x10000;
        s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue != 6) {
            if ((mPos.mY & 0xffff) < 0x8000) {
                StartRiseThenLowerSegmentLeft();
            } else if (tileValue == 1) {
                lookupPos.mX += 0x10000;
                lookupPos.mX -= 1;
                mPos.mX = lookupPos.mX;
                StartDiagonalRise();
            } else if (tileValue == 4) {
                StartCornerRightEdge();
            } else if (tileValue == 9) {
                lookupPos.mX += 0x10000;
                lookupPos.mX -= 1;
                mPos.mX = lookupPos.mX;
                StartShallowRiseTop();
            } else if (tileValue == 12) {
                lookupPos.mX += 0x10000;
                lookupPos.mX -= 1;
                mPos.mX = lookupPos.mX;
                StartSteepRiseRight();
            } else if (tileValue == 17) {
                mPos.mX = lookupPos.mX;
                ReverseSpeed();
                mAngle = ANGLE_QUARTER_TURN;
                StartSmallOrbitBottomRight();
            } else if (tileValue == 20) {
                mPos.mX = lookupPos.mX;
                mAngle = 0xffff;
                StartSmallOrbitTopLeft();
            } else if (tileValue == 22) {
                lookupPos.mX -= 0x10000;
                lookupPos.mY -= 0x20000;
                mPos.mX = lookupPos.mX;
                mPos.mY = lookupPos.mY;
                ReverseSpeed();
                mAngle = ANGLE_QUARTER_TURN;
                StartLargeOrbitBottomRight();
            } else if (tileValue == 28) {
                lookupPos.mX -= 0x10000;
                lookupPos.mY -= 0x20000;
                mPos.mX = lookupPos.mX;
                mPos.mY = lookupPos.mY;
                mAngle = 0xffff;
                StartLargeOrbitTopLeft();
            } else {
                lookupPos.mX += 0x10000;
                tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
                if (tileValue == 2) {
                    ReverseSpeed();
                    StartDiagonalLower();
                } else if (tileValue == 10) {
                    ReverseSpeed();
                    StartShallowLowerTop();
                } else if (tileValue == 15) {
                    ReverseSpeed();
                    StartSteepLowerLeft();
                } else if (tileValue == 18) {
                    mAngle = 0x3fff;
                    StartSmallOrbitBottomLeft();
                } else if (tileValue == 19) {
                    ReverseSpeed();
                    mAngle = ANGLE_HALF_TURN;
                    StartSmallOrbitTopRight();
                } else if (tileValue == 23) {
                    lookupPos.mY -= 0x20000;
                    mPos.mY = lookupPos.mY;
                    mAngle = 0x3fff;
                    StartLargeOrbitBottomLeft();
                } else if (tileValue == 27) {
                    lookupPos.mY -= 0x20000;
                    mPos.mY = lookupPos.mY;
                    ReverseSpeed();
                    mAngle = ANGLE_HALF_TURN;
                    StartLargeOrbitTopRight();
                } else {
                    lookupPos.mY += 0x10000;
                    tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
                    if (tileValue == 1) {
                        lookupPos.mY -= 0x10000;
                        mPos.mY = lookupPos.mY;
                        ReverseSpeed();
                        StartDiagonalRise();
                    } else if (tileValue == 4) {
                        lookupPos.mY -= 0x10000;
                        mPos.mY = lookupPos.mY;
                        ReverseSpeed();
                        StartCornerBottomEdge();
                    } else if (tileValue == 5) {
                        lookupPos.mY -= 0x10000;
                        mPos.mY = lookupPos.mY;
                        ReverseSpeed();
                        StartBottomEdge();
                    } else if (tileValue == 8) {
                        lookupPos.mY -= 0x10000;
                        mPos.mY = lookupPos.mY;
                        ReverseSpeed();
                        StartShallowRiseBottom();
                    } else if (tileValue == 13) {
                        lookupPos.mY -= 0x10000;
                        mPos.mY = lookupPos.mY;
                        ReverseSpeed();
                        StartSteepRiseLeft();
                    } else if (tileValue == 20) {
                        lookupPos.mY -= 0x10000;
                        mPos.mY = lookupPos.mY;
                        ReverseSpeed();
                        mAngle = ANGLE_THREE_QUARTER_TURN;
                        StartSmallOrbitTopLeft();
                    } else if (tileValue == 31) {
                        lookupPos.mY -= 0x10000;
                        mPos.mY = lookupPos.mY;
                        ReverseSpeed();
                        mAngle = ANGLE_THREE_QUARTER_TURN;
                        StartLargeOrbitTopLeft();
                    } else {
                        StartFall();
                    }
                }
            }
        }
    }
}

void TileFollower::AdvanceShallowRiseBottom() {
    PlaneVector prevPos;
    PlaneVector *prevPosPtr;
    s32 scaledSpeed;
    s32 columnBase;
    PlaneVector *lookupPosPtr;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    mVelocity.mX = mSpeed;
    scaledSpeed = mVelocity.mX * 0xe42;
    mVelocity.mX = scaledSpeed;
    mVelocity.mX = mVelocity.mX >> 12;
    mVelocity.mY = mVelocity.mX >> 1;
    s32 oldY = mPos.mY;
    s32 oldX = mPos.mX;
    mPos.mX = oldX + mVelocity.mX;
    mPos.mY = oldY & -0x10000;
    columnBase = oldX & -0x10000;
    columnBase = (u32) columnBase;
    mPos.mY = mPos.mY + (mPos.mX - columnBase >> 1);
    if (TryReverseOnBlock()) {
        PlaneVector unusedPlaneVector;
        mPos.mX = prevPos.mX;
        prevPosPtr = &prevPos;
        mPos.mY = prevPosPtr->mY;
        mVelocity.mX = mSpeed;
        mVelocity.mX = mVelocity.mX * 0xe42;
        mVelocity.mX = mVelocity.mX >> 12;
        mVelocity.mY = mVelocity.mX >> 1;
    } else {
        PlaneVector lookupPos;
        lookupPos.mX = mPos.mX;
        lookupPosPtr = &lookupPos;
        lookupPosPtr->mY = mPos.mY;
        lookupPos.mY += 0x10000;
        lookupPos.mY &= -0x10000;
        s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue != 8) {
            if (tileValue == 9) {
                StartShallowRiseTop();
            } else if ((lookupPos.mX & 0xffff) < 0x8000) {
                if (tileValue == 11) {
                    StartShallowLowerBottom();
                } else {
                    StartFall();
                }
            } else {
                StartRiseThenLowerSegment();
            }
        } else if ((mPos.mY & 0x8000) != 0) {
            StartFall();
        }
    }
}

void TileFollower::AdvanceShallowRiseTop() {
    PlaneVector prevPos;
    s32 columnBase;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    mVelocity.mX = mSpeed;
    mVelocity.mX = mVelocity.mX * 0xe42;
    mVelocity.mX = mVelocity.mX >> 12;
    mVelocity.mY = mVelocity.mX >> 1;
    s32 oldY = mPos.mY;
    s32 oldX = mPos.mX;
    mPos.mX = oldX + mVelocity.mX;
    mPos.mY = oldY & -0x10000;
    mPos.mY = mPos.mY + 0x8000;
    columnBase = oldX & -0x10000;
    columnBase = (u32) columnBase;
    mPos.mY = mPos.mY + (mPos.mX - columnBase >> 1);
    if (TryReverseOnBlock()) {
        PlaneVector unusedPlaneVector;
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        mVelocity.mX = mSpeed;
        mVelocity.mX = mVelocity.mX * 0xe42;
        mVelocity.mX = mVelocity.mX >> 12;
        mVelocity.mY = mVelocity.mX >> 1;
    } else {
        PlaneVector lookupPos;
        lookupPos.mX = mPos.mX;
        lookupPos.mY = mPos.mY;
        lookupPos.mY += 0x10000;
        lookupPos.mY &= -0x10000;
        s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue != 9) {
            if (tileValue == 8) {
                StartShallowRiseBottom();
            } else if ((lookupPos.mX & 0xffff) < 0x8000) {
                StartRiseThenLowerSegmentLeft();
            } else if (tileValue == 10) {
                StartShallowLowerTop();
            } else {
                StartFall();
            }
        } else if ((mPos.mY & 0x8000) == 0) {
            StartFall();
        }
    }
}

void TileFollower::AdvanceShallowLowerTop() {
    PlaneVector prevPos;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    mVelocity.mX = mSpeed;
    mVelocity.mX = mVelocity.mX * 0xe42;
    mVelocity.mX = mVelocity.mX >> 12;
    mVelocity.mY = -(mVelocity.mX >> 1);
    s32 rowBase = mPos.mY & -0x10000;
    s32 columnBase = mPos.mX & -0x10000;
    mPos.mX += mVelocity.mX;
    mPos.mY = rowBase;
    mPos.mY += 0xffff;
    s32 columnOffset = mPos.mX - columnBase;
    mPos.mY -= columnOffset >> 1;
    if (TryReverseOnBlock()) {
        PlaneVector unusedPlaneVector;
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        mVelocity.mX = mSpeed;
        mVelocity.mX = mVelocity.mX * 0xe42;
        mVelocity.mX = mVelocity.mX >> 12;
        mVelocity.mY = -(mVelocity.mX >> 1);
    } else {
        PlaneVector lookupPos;
        lookupPos.mX = mPos.mX;
        lookupPos.mY = mPos.mY;
        lookupPos.mY += 0x10000;
        lookupPos.mY &= -0x10000;
        s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue != 10) {
            if (tileValue == 11) {
                StartShallowLowerBottom();
            } else if ((lookupPos.mX & 0xffff) < 0x8000) {
                if (tileValue == 9) {
                    StartShallowRiseTop();
                } else {
                    StartFall();
                }
            } else {
                StartLowerThenRiseSegment();
            }
        } else if ((mPos.mY & 0x8000) == 0) {
            StartFall();
        }
    }
}

void TileFollower::AdvanceShallowLowerBottom() {
    s32 columnBase;
    PlaneVector prevPos;
    s32 prevVertical;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    mVelocity.mX = mSpeed;
    mVelocity.mX = mVelocity.mX * 0xe42;
    mVelocity.mX = mVelocity.mX >> 12;
    mVelocity.mY = -(mVelocity.mX >> 1);
    s32 oldY = mPos.mY;
    s32 oldX = mPos.mX;
    mPos.mX = oldX + mVelocity.mX;
    mPos.mY = oldY & -0x10000;
    columnBase = oldX & -0x10000;
    mPos.mY = mPos.mY + 0x7fff;
    columnBase = (s32) columnBase;
    mPos.mY = mPos.mY - (mPos.mX - columnBase >> 1);
    if (TryReverseOnBlock()) {
        PlaneVector unusedPlaneVector;
        mPos.mX = prevPos.mX;
        prevVertical = prevPos.mY;
        mPos.mY = prevVertical;
        mVelocity.mX = mSpeed;
        mVelocity.mX = mVelocity.mX * 0xe42;
        mVelocity.mX = mVelocity.mX >> 12;
        mVelocity.mY = -(mVelocity.mX >> 1);
    } else {
        PlaneVector lookupPos;
        lookupPos.mX = mPos.mX;
        lookupPos.mY = mPos.mY;
        lookupPos.mY += 0x10000;
        lookupPos.mY &= -0x10000;
        s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue != 11) {
            if (tileValue == 10) {
                StartShallowLowerTop();
            } else if ((lookupPos.mX & 0xffff) < 0x8000) {
                StartLowerThenRiseSegmentLeft();
            } else if (tileValue == 8) {
                StartShallowRiseBottom();
            } else {
                StartFall();
            }
        } else if ((mPos.mY & 0x8000) != 0) {
            StartFall();
        }
    }
}

void TileFollower::AdvanceSteepRiseRight() {
    PlaneVector prevPos;
    s32 rowBase;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    mVelocity.mY = mSpeed;
    mVelocity.mY = mVelocity.mY * 0xe42;
    mVelocity.mY = mVelocity.mY >> 12;
    mVelocity.mX = mVelocity.mY >> 1;
    s32 oldY = mPos.mY;
    s32 oldX = mPos.mX;
    mPos.mY = oldY + mVelocity.mY;
    rowBase = oldY & -0x10000;
    mPos.mX = oldX & -0x8000;
    rowBase = (s32) rowBase;
    mPos.mX = mPos.mX + (mPos.mY - rowBase >> 1);
    if (TryReverseOnBlock()) {
        PlaneVector unusedPlaneVector;
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        mVelocity.mY = mSpeed;
        mVelocity.mY = mVelocity.mY * 0xe42;
        mVelocity.mY = mVelocity.mY >> 12;
        mVelocity.mX = mVelocity.mY >> 1;
    } else {
        PlaneVector lookupPos;
        lookupPos.mX = mPos.mX;
        lookupPos.mY = mPos.mY;
        lookupPos.mY += 0x10000;
        lookupPos.mY &= -0x10000;
        s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue != 12) {
            if (tileValue == 13) {
                StartSteepRiseLeft();
            } else if ((mPos.mY & 0xffff) < 0x8000) {
                StartRiseThenLowerSegmentLeft();
            } else if (tileValue == 14) {
                StartSteepLowerRight();
            } else {
                StartFall();
            }
        } else if ((lookupPos.mX & 0x8000) == 0) {
            StartFall();
        }
    }
}

void TileFollower::AdvanceSteepRiseLeft() {
    PlaneVector prevPos;
    s32 rowBase;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    mVelocity.mY = mSpeed;
    mVelocity.mY = mVelocity.mY * 0xe42;
    mVelocity.mY = mVelocity.mY >> 12;
    mVelocity.mX = mVelocity.mY >> 1;
    s32 oldY = mPos.mY;
    s32 oldX = mPos.mX;
    mPos.mY = oldY + mVelocity.mY;
    rowBase = oldY & -0x10000;
    mPos.mX = oldX & -0x8000;
    rowBase = (u32) rowBase;
    mPos.mX = mPos.mX + (mPos.mY - rowBase >> 1);
    if (TryReverseOnBlock()) {
        PlaneVector unusedPlaneVector;
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        mVelocity.mY = mSpeed;
        mVelocity.mY = mVelocity.mY * 0xe42;
        mVelocity.mY = mVelocity.mY >> 12;
        mVelocity.mX = mVelocity.mY >> 1;
    } else {
        PlaneVector lookupPos;
        lookupPos.mX = mPos.mX;
        lookupPos.mY = mPos.mY;
        lookupPos.mY += 0x10000;
        lookupPos.mY &= -0x10000;
        s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue != 13) {
            if (tileValue == 12) {
                StartSteepRiseRight();
            } else if ((mPos.mY & 0xffff) < 0x8000) {
                if (tileValue == 15) {
                    StartSteepLowerLeft();
                } else {
                    StartFall();
                }
            } else {
                StartRiseThenLowerSegment();
            }
        } else if ((lookupPos.mX & 0x8000) != 0) {
            StartFall();
        }
    }
}

void TileFollower::AdvanceSteepLowerRight() {
    PlaneVector prevPos;
    s32 rowBase;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    mVelocity.mY = mSpeed;
    mVelocity.mY = mVelocity.mY * -0xe42;
    mVelocity.mY = mVelocity.mY >> 12;
    mVelocity.mX = -(mVelocity.mY >> 1);
    s32 oldY = mPos.mY;
    s32 oldX = mPos.mX;
    mPos.mY = oldY + mVelocity.mY;
    rowBase = oldY & -0x10000;
    mPos.mX = oldX & -0x8000;
    mPos.mX = mPos.mX + 0x7fff;
    rowBase = (s32) rowBase;
    mPos.mX = mPos.mX - (mPos.mY - rowBase >> 1);
    if (TryReverseOnBlock()) {
        PlaneVector unusedPlaneVector;
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        mVelocity.mY = mSpeed;
        mVelocity.mY = mVelocity.mY * -0xe42;
        mVelocity.mY = mVelocity.mY >> 12;
        mVelocity.mX = -(mVelocity.mY >> 1);
    } else {
        PlaneVector lookupPos;
        lookupPos.mX = mPos.mX;
        lookupPos.mY = mPos.mY;
        lookupPos.mY += 0x10000;
        lookupPos.mY &= -0x10000;
        s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue != 14) {
            if (tileValue == 15) {
                StartSteepLowerLeft();
            } else if ((mPos.mY & 0xffff) < 0x8000) {
                if (tileValue == 12) {
                    StartSteepRiseRight();
                } else {
                    StartFall();
                }
            } else {
                StartLowerThenRiseSegmentLeft();
            }
        } else if ((lookupPos.mX & 0x8000) == 0) {
            StartFall();
        }
    }
}

void TileFollower::AdvanceSteepLowerLeft() {
    PlaneVector prevPos;
    s32 rowBase;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    mVelocity.mY = mSpeed;
    mVelocity.mY = mVelocity.mY * -0xe42;
    mVelocity.mY = mVelocity.mY >> 12;
    mVelocity.mX = -(mVelocity.mY >> 1);
    s32 oldY = mPos.mY;
    s32 oldX = mPos.mX;
    mPos.mY = oldY + mVelocity.mY;
    rowBase = oldY & -0x10000;
    mPos.mX = oldX & -0x8000;
    mPos.mX = mPos.mX + 0x7fff;
    rowBase = (u32) rowBase;
    mPos.mX = mPos.mX - (mPos.mY - rowBase >> 1);
    if (TryReverseOnBlock()) {
        PlaneVector unusedPlaneVector;
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        mVelocity.mY = mSpeed;
        mVelocity.mY = mVelocity.mY * -0xe42;
        mVelocity.mY = mVelocity.mY >> 12;
        mVelocity.mX = -(mVelocity.mY >> 1);
    } else {
        PlaneVector lookupPos;
        lookupPos.mX = mPos.mX;
        lookupPos.mY = mPos.mY;
        lookupPos.mY += 0x10000;
        lookupPos.mY &= -0x10000;
        s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue != 15) {
            if (tileValue == 14) {
                StartSteepLowerRight();
            } else if ((mPos.mY & 0xffff) < 0x8000) {
                StartLowerThenRiseSegment();
            } else if (tileValue == 13) {
                StartSteepRiseLeft();
            } else {
                StartFall();
            }
        } else if ((lookupPos.mX & 0x8000) != 0) {
            StartFall();
        }
    }
}

void TileFollower::AdvanceTileCenterOrbit() {
    PlaneVector prevPos;
    prevPos.mX = mPos.mX;
    prevPos.mY = mPos.mY;
    u16 prevAngle = mAngle;
    mAngle = prevAngle + MUL_FIXED12_ROUNDED(mSpeed, 0x517);
    s32 negatedSine = -FX_SinIdx(mAngle);
    mVelocity.mX = MUL_FIXED12_ROUNDED(negatedSine, mSpeed);
    s32 cosine = FX_CosIdx(mAngle);
    mVelocity.mY = MUL_FIXED12_ROUNDED(cosine, mSpeed);
    mPos.mX = mOrbitCenter.mX;
    mPos.mY = mOrbitCenter.mY;
    mPos.mX += FX_CosIdx(mAngle) << 3;
    mPos.mY += FX_SinIdx(mAngle) << 3;
    if (TryReverseOnBlock()) {
        mPos.mX = prevPos.mX;
        mPos.mY = prevPos.mY;
        mAngle = prevAngle;
        mVelocity.mX = -mVelocity.mX;
        mVelocity.mY = -mVelocity.mY;
    }
}

void TileFollower::AdvanceSmallOrbitBottomRight() {
    AdvanceOrbitBottomRight(0x10000, 0x28b);
}

void TileFollower::AdvanceSmallOrbitBottomLeft() {
    AdvanceOrbitBottomLeft(0x10000, 0x28b);
}

void TileFollower::AdvanceSmallOrbitTopRight() {
    AdvanceOrbitTopRight(0x10000, 0x28b);
}

void TileFollower::AdvanceSmallOrbitTopLeft() {
    AdvanceOrbitTopLeft(0x10000, 0x28b);
}

void TileFollower::AdvanceLargeOrbitBottomLeft() {
    AdvanceOrbitBottomLeft(0x20000, 0x145);
}

void TileFollower::AdvanceLargeOrbitBottomRight() {
    AdvanceOrbitBottomRight(0x20000, 0x145);
}

void TileFollower::AdvanceLargeOrbitTopRight() {
    AdvanceOrbitTopRight(0x20000, 0x145);
}

void TileFollower::AdvanceLargeOrbitTopLeft() {
    AdvanceOrbitTopLeft(0x20000, 0x145);
}

void TileFollower::InitAtPosWithSpeed(PlaneVector *pos, s32 speed, u8 noReverse) {
    mNoReverseOnBlock = noReverse;
    ClearBlockOffsets();
    mVelocity.mX = 0;
    mVelocity.mY = 0;
    mPos.mX = pos->mX;
    mPos.mY = pos->mY;
    mPrevPos.mX = pos->mX;
    mPrevPos.mY = pos->mY;
    mSpeed = speed;
    mReversed = 0;
    mBlockedFlags = 0;
    SetNopHandlerFunc();
    mStopped = 0;
}

void TileFollower::AdvanceUnlessStopped() {
    if (mStopped != 0) {
        return;
    }
    (this->*mHandlerFunc)();
    mPrevPos.mX = mPos.mX;
    mPrevPos.mY = mPos.mY;
}

PlaneVector TileFollower::GetPos() {
    PlaneVector result;
    result.mX = mPos.mX;
    result.mY = mPos.mY;
    return result;
}

void TileFollower::SetPos(PlaneVector *pos) {
    mPos.mX = pos->mX;
    mPos.mY = pos->mY;
}

s32 TileFollower::SetSpeedWithDirection(s32 speed) {
    if (mReversed != 0) {
        speed = -speed;
    }
    mSpeed = speed;
    return mSpeed;
}

void TileFollower::SetBlockOffset(PlaneVector *offset, u32 index) {
    if (index >= 3) {
        HaltWithRegisters();
    }
    mBlockOffsets[index].mX = offset->mX;
    mBlockOffsets[index].mY = offset->mY;
}

void TileFollower::StartOnLeftTileOrFall() {
    if ((mPos.mX & 0xffff) == 0) {
        PlaneVector lookupPos;
        lookupPos.mX = mPos.mX;
        lookupPos.mY = mPos.mY;
        lookupPos.mY += 0x10000;
        lookupPos.mY &= -0x10000;
        lookupPos.mX -= 0x10000;
        s32 tileValue = GetTileValueAtFixedPos(lookupPos.mX, lookupPos.mY);
        if (tileValue == 6) {
            StartRightEdge();
        } else if (tileValue == 4) {
            StartCornerRightEdge();
        } else {
            StartFall();
        }
    } else {
        StartFall();
    }
}
