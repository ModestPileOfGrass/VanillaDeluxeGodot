#include "autoload_3/slot_and_material_texture_state.h"
#include "main/rect_records.h"
#include "types.h"
#include "main/slot_players.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/tile_contact_find.h"
#include "ov010/common.h"
#include "ov010/slot_zoom.h"
#include "itcm/tile_contact_itcm.h"
#include "main/second_startup_screen.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov010/scrolling_quad_grid.h"
#include "ov010/coin.h"
#include "ov010/cross_watcher.h"
#include "ov000/reactive_object.h"
#include "ov010/round_banner.h"
#include "ov010/slot_player.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "ov011/common.h"
#include "fixed_vector_math_3.h"
#include "ov000/world_object.h"

s16 gZoomFactorLimits[4] = {0x1400, 0x1400, 0x1400, 0x1400};
u8 gUseZoomClamp[2];
u16 gZoomHoldTimer;
u8 gFollowLatch[2];
u8 gUnreadSlotZoom[2];
s32 gZoomState;
s32 gZoomDecreasePerCall;
s32 gZoomIncreasePerCall;
s32 gZoomYOffset;
s32 gZoomBeforeFactor[2];
s32 gZoomPerCall[2];
s32 gZoomFrameCount[2];
s32 gFollowX[2];
u8 gZoomFactorCounts[2][4];
s32 gTargetZoom[2];
s32 gPrevZoom[2];
s32 gZoomFactor[2];
s32 gEdgeZoomRequestXs[2];

void ResetZoom(s32 zoom) {
    s32 i;
    s32 j;
    for (i = 0; i < 2; i++) {
        gTargetZoom[i] = zoom;
        gZoomBeforeFactor[i] = gTargetZoom[i];
        gZoom[i] = zoom;
        gPrevZoom[i] = zoom;
        gZoomPerCall[i] = 0;
        gUnreadSlotZoom[i] = 0;
        gZoomFactor[i] = 0x1000;
        gUseZoomClamp[i] = 1;
        gFollowLatch[i] = 0;
        for (j = 0; j < 4; j++) {
            gZoomFactorCounts[i][j] = 0;
        }
    }
    for (i = 0; i < 2; i++) {
        gEdgeZoomRequestXs[i] = 0;
    }
    gZoomYOffset = 0;
    gZoomDecreasePerCall = 0;
    gZoomIncreasePerCall = 0;
    gZoomState = 0;
}

BOOL UpdateEdgeYOffset(s32 firstX, s32 secondX) {
    s32 leftLimit = gViewLeft[0];
    s32 rightLimit = leftLimit + gViewWidth[0];
    s32 scrollFromLeftLimit = gHorizontalScrolls[0].mMainScroll - leftLimit;
    if (firstX < leftLimit + 0x10000 || rightLimit - 0x10000 < firstX) {
        if (firstX < leftLimit + 0x10000) {
            gZoomYOffset -= 0x800;
            if (gZoomYOffset < -0x60000) {
                gZoomYOffset = -0x60000;
            }
        }
        gHorizontalScrollOffset = gZoomYOffset - scrollFromLeftLimit;
        return TRUE;
    }
    if (secondX < leftLimit + 0x10000 || rightLimit - 0x10000 < secondX) {
        if (secondX < leftLimit + 0x10000) {
            gZoomYOffset -= 0x800;
            if (gZoomYOffset < -0x60000) {
                gZoomYOffset = -0x60000;
            }
        }
        gHorizontalScrollOffset = gZoomYOffset - scrollFromLeftLimit;
        return TRUE;
    }
    gHorizontalScrollOffset = gZoomYOffset - scrollFromLeftLimit;
    return FALSE;
}

void AdvanceEdgeZoom(void) {
    s32 i;
    s32 zoom;
    s32 secondX;
    s32 firstX;
    if ((u8) (gExecuteBlockedMask & 4) != 0) {
        for (i = 0; i < 2; i++) {
            gEdgeZoomRequestXs[i] = 0;
        }

        return;
    }
    if (GetObjectBySlot(0) != NULL) {
        secondX = gEdgeZoomRequestXs[1];
        firstX = gEdgeZoomRequestXs[0];
        if (secondX == 0) {
            secondX = firstX;
        }
        if (firstX == 0) {
            firstX = secondX;
        }
        BOOL nearEdge = UpdateEdgeYOffset(firstX, secondX);
        zoom = gZoom[0];
        if (nearEdge != 0) {
            gZoomHoldTimer = 60;
            zoom += gZoomIncreasePerCall >> 12;
            if (zoom > 0x1500) {
                zoom = 0x1500;
            }
            gZoomIncreasePerCall += 0x600;
            if (gZoomIncreasePerCall > 0x30000) {
                gZoomIncreasePerCall = 0x30000;
            }
        } else {
            if (gZoomHoldTimer != 0) {
                gZoomHoldTimer = gZoomHoldTimer - 1;
                gZoomDecreasePerCall = 0;
            } else {
                gZoomIncreasePerCall = 0;
                gZoomYOffset = gTileMapView->ApproachZero(gZoomYOffset, 0x100);
                zoom -= gZoomDecreasePerCall >> 12;
                if (zoom < 0x1000) {
                    zoom = 0x1000;
                }
                gZoomDecreasePerCall += 0x200;
                if (gZoomDecreasePerCall > 0x10000) {
                    gZoomDecreasePerCall = 0x10000;
                }
            }
            gHorizontalScrollOffset = gZoomYOffset - (gHorizontalScrolls[0].mMainScroll - gViewLeft[0]);
        }
        gZoom[0] = zoom;
    }
    for (i = 0; i < 2; i++) {
        gEdgeZoomRequestXs[i] = 0;
    }

    gZoomState = ZOOM_STATE_TO_NORMAL;
}

void AdvanceZoomToNormal(void) {
    s32 i;
    s32 yOffset;
    s32 zoom;
    if ((u8) (gExecuteBlockedMask & 4) != 0) {
        gZoomState = ZOOM_STATE_EDGE;
        return;
    }
    yOffset = gTileMapView->ApproachZero(gHorizontalScrollOffset, 0x800);
    gHorizontalScrollOffset = yOffset;
    zoom = gZoom[0] - 16;
    if (zoom < 0x1000) {
        zoom = 0x1000;
    }
    gZoom[0] = zoom;
    if (zoom == 0x1000 && yOffset == 0) {
        gZoomState = 0;
    }
    for (i = 0; i < 2; i++) {
        gEdgeZoomRequestXs[i] = 0;
    }
}

void AdvanceZoomToTarget(void) {
    u32 zoom;
    zoom = gZoom[0];
    zoom = (s32) zoom;
    s32 newZoom = zoom + gZoomPerCall[0];
    s32 step = gZoomPerCall[0];
    if (step > 0) {
        s32 target = gTargetZoom[0];
        if (newZoom >= target) {
            newZoom = target;
            gZoomPerCall[0] = 0;
            gZoomState = 0;
        }
    } else {
        s32 target = gTargetZoom[0];
        if (newZoom <= target) {
            newZoom = target;
            gZoomPerCall[0] = 0;
            gZoomState = 0;
        }
    }
    gZoom[0] = newZoom;
}

void UpdateZoom(void) {
    s32 finalZoom;
    s32 state;
    s32 changed;
    s32 factorTarget;
    s32 j;
    s32 i;
    s32 step;
    u32 rectId;

    state = gZoomState;
    if (state != 0) {
        switch (state) {
            case ZOOM_STATE_EDGE:
                AdvanceEdgeZoom();
                break;
            case ZOOM_STATE_TO_NORMAL:
                AdvanceZoomToNormal();
                break;
            case ZOOM_STATE_TO_TARGET:
                AdvanceZoomToTarget();
                break;
        }
        return;
    }
    {
        for (i = 0; i < 2; i++) {
            changed = 0;
            step = gZoomPerCall[i];
            if (step != 0) {
                gZoomBeforeFactor[i] = gZoomBeforeFactor[i] + step;
                if (step > 0) {
                    if (gZoomBeforeFactor[i] >= gTargetZoom[i]) {
                        gZoomBeforeFactor[i] = gTargetZoom[i];
                        gZoomPerCall[i] = 0;
                    }
                } else {
                    if (gZoomBeforeFactor[i] <= gTargetZoom[i]) {
                        gZoomBeforeFactor[i] = gTargetZoom[i];
                        gZoomPerCall[i] = 0;
                    }
                }
                changed = 1;
            }
            for (j = 0; j < 4; j++) {
                if (gZoomFactorCounts[i][j] != 0) {
                    break;
                }
            }
            if (j < 4) {
                factorTarget = gZoomFactorLimits[j];
                rectId = GetObjectBySlot(i)->mContainingRectId;
                if (GetRectWidth(rectId) <= 0x100 || GetRectHeight(rectId) <= 0xc0) {
                    factorTarget = 0x1000;
                }
                if (factorTarget > gZoomFactorMax[i]) {
                    factorTarget = gZoomFactorMax[i];
                }
                if (factorTarget != gZoomFactor[i]) {
                    ApproachTargetValue(&gZoomFactor[i], factorTarget, 0x40);
                    changed = 1;
                    if (gZoomFactor[i] == 0x1000) {
                        gZoomFactorCounts[i][j] = 0;
                    }
                }
            } else {
                if (gZoomFactor[i] != 0x1000) {
                    ApproachTargetValue(&gZoomFactor[i], 0x1000, 0x20);
                    changed = 1;
                }
            }
            gPrevZoom[i] = gZoom[i];
            if (changed != 0) {
                finalZoom = ((s64) gZoomBeforeFactor[i] * gZoomFactor[i] + 0x800) >> 12;
                if (gUseZoomClamp[i] != 0) {
                    finalZoom = ClampZoom(finalZoom);
                }
                gZoom[i] = finalZoom;
            }
        }
    }
}

void StartZoomChange(s32 target, s32 frameCount, u8 slot, u8 useClamp) {
    if (target == 0) {
        return;
    }
    if (useClamp != 0) {
        target = ClampZoom(target);
    }
    if (target == gTargetZoom[slot]) {
        return;
    }
    gZoomBeforeFactor[slot] = gZoom[slot];
    gTargetZoom[slot] = target;
    gZoomFrameCount[slot] = frameCount;
    gZoomPerCall[slot] = (target - gZoomBeforeFactor[slot]) / frameCount;
    gUseZoomClamp[slot] = useClamp;
}

void SetSlotZoom(s32 zoom, s32 slot) {
    if (zoom == 0) {
        return;
    }
    s32 clamped = ClampZoom(zoom);
    gZoomBeforeFactor[slot] = clamped;
    gTargetZoom[slot] = clamped;
    gZoomFrameCount[slot] = 1;
    gZoomPerCall[slot] = 0;
    gUseZoomClamp[slot] = 1;
    gZoom[slot] = clamped;
    gPrevZoom[slot] = clamped;
}

void ResetSlotZoom(s32 zoom, s32 slot) {
    if (zoom == 0) {
        return;
    }
    s32 clamped = ClampZoom(zoom);
    gZoomBeforeFactor[slot] = clamped;
    gTargetZoom[slot] = clamped;
    gZoom[slot] = clamped;
    gPrevZoom[slot] = clamped;
    gZoomFrameCount[slot] = 1;
    gZoomPerCall[slot] = 0;
    gUnreadSlotZoom[slot] = 0;
    gZoomFactor[slot] = 0x1000;
    gUseZoomClamp[slot] = 1;
    gFollowLatch[slot] = 0;
    ClearZoomFactorCounts(slot);
}

void ClearZoomFactorCounts(s32 slot) {
    s32 i;
    u8 *counts = gZoomFactorCounts[slot];
    s64 zeroByte;
    u32 zeroValue;
    i = 0;
    zeroValue = (s64) i;
    i = zeroValue;
    while (i < 4) {
        zeroByte = zeroValue;
        i = i + 1;
        *counts = zeroByte;
        ++counts;
    }
}

void ResetFollowXAndHoldTimer(void) {
    s32 i;
    for (i = 0; i < 2; i++) {
        SlotPlayer *object = GetObjectBySlot(i);
        if (object != NULL) {
            gFollowX[i] = object->mPos.x;
        }
    }
    gZoomHoldTimer = 0;
}

void UpdateSlotPositionsAndZoom(Vector &pos, u32 positionBits, u8 rectId) {
    s32 objectX;
    u32 lowTwoBits = positionBits & 3;
    u32 topBit = positionBits & 0x80000000;
    u32 bitZeroAndThree = positionBits & 9;
    s32 absoluteDifferenceX;
    SlotPlayer *object;
    u8 i;
    s32 differenceX;
    positionBits = positionBits & 8;
    for (i = 0; i < 2; i++) {
        object = GetObjectBySlot(i);
        if (object == NULL) {
            continue;
        }
        if (rectId != object->mContainingRectId) {
            if (gFollowLatch[i] != 0) {
                SetSlotZoom(0x1000, i);
                gFollowLatch[i] = 0;
            }
        } else {
            gFollowLatch[i] = 1;
            objectX = object->mPos.x;
            differenceX = pos.x - objectX;
            absoluteDifferenceX = differenceX < 0 ? -differenceX : differenceX;
            s32 zoom = gZoom[i];
            if (positionBits == 0 && lowTwoBits == 0) {
                if (topBit != 0) {
                    StartZoomChange(0x1200, 16, i, 1);
                } else if (zoom >= 0x1000) {
                    s32 clampedDistance = absoluteDifferenceX;
                    s32 frameCount;
                    if (absoluteDifferenceX < 0x80000) {
                        clampedDistance = 0x80000;
                    } else if (absoluteDifferenceX > 0x100000) {
                        clampedDistance = 0x100000;
                    }
                    frameCount = (FX_Div(clampedDistance - 0x80000, 0x80000) << 4) / 4096;
                    if (frameCount == 0) {
                        frameCount = 1;
                    }
                    ApproachTargetValueByFraction(&zoom, (clampedDistance - 0x80000) / 256 + 0x1000, 0x800, 0x1000,
                                                  0x100);
                    StartZoomChange(zoom, frameCount, i, 1);
                }
            }
            s32 maxDistance = (s32) (((s64) zoom * 0x68000 + 0x800) >> 12);
            absoluteDifferenceX /= 2;
            if (absoluteDifferenceX > maxDistance) {
                absoluteDifferenceX = maxDistance;
            }
            if (differenceX < 0) {
                absoluteDifferenceX = -absoluteDifferenceX;
            }
            s32 newX = objectX + absoluteDifferenceX;
            Vector *positionPointer = &object->mPos;
            Vector position(*positionPointer);
            if (bitZeroAndThree != 0) {
                ApproachTargetValue(&gFollowX[i], positionBits == 0 ? newX : position.x, 0x3000);
                position.x = gFollowX[i];
            } else {
                gFollowX[i] = newX;
                position.x = gFollowX[i];
            }
            gSlotViewCenterPos[i].x = position.x;
            gSlotViewCenterPos[i].y = position.y;
            gSlotViewCenterPos[i].z = position.z;
            gSlotViewVelocity[i].x = 0;
            gSlotViewVelocity[i].y = 0;
            gSlotViewVelocity[i].z = 0;
        }
    }
}

void RequestEdgeZoom(s32 requestedX) {
    s32 i;
    gZoomFactorMax[0] = 0x1800;
    for (i = 0; i < 2; i++) {
        if (gEdgeZoomRequestXs[i] == 0) {
            gEdgeZoomRequestXs[i] = requestedX;
            gZoomState = ZOOM_STATE_EDGE;
            return;
        }
    }
}
