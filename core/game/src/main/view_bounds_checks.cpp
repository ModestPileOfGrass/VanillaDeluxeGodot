#include "main/view_bounds_checks.h"
#include "fixed12.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "main/frame_counter.h"
#include "ov000/course_scene.h"
#include "main/file_slot.h"
#include "main/slot_input.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "fixed_vector_math_3.h"
#include "main/slot_players.h"
extern "C" s32 wide_cull_left, wide_cull_right;  // PORT: 0 except while the wide picture is drawn
#include "main/second_startup_screen.h"

PlaneVector ComputeRotatedPair(s32 vectorX, s32 vectorY, s16 angle) {
    PlaneVector rotated;
    s32 angleIndex = (u16) angle >> 4;
    s32 firstFactor = FX_SinCosTable_[angleIndex * 2];
    s32 secondFactor = FX_SinCosTable_[angleIndex * 2 + 1];

    rotated.mX = MUL_FIXED12_ROUNDED(vectorX, secondFactor) - MUL_FIXED12_ROUNDED(vectorY, firstFactor);
    rotated.mY = MUL_FIXED12_ROUNDED(vectorX, firstFactor) + MUL_FIXED12_ROUNDED(vectorY, secondFactor);
    return rotated;
}

PlaneVector ComputeRotatedPlaneVector(PlaneVector *planeVector, s16 angle) {
    return ComputeRotatedPair(planeVector->mX, planeVector->mY, angle);
}

void CopyMatrix(s32 *source, s32 *destination) {
    s32 i;

    for (i = 0; i < 9; i++) {
        destination[i] = source[i];
    }
}

// The wrapped x test runs only under the same two conditions as in IsBoundsOutsideViewPadded.
BOOL IsBoundsOutsideViewPaddedWrapped(Vector *position, const BoundsRect *boundsRect, s8 slotIndex, s32 rectId) {
    u8 k = 0;
    if (!(gCourseSceneFlags & COURSE_SCENE_FLAG_WRAP_LEVEL_1) && GetBg3EntryScreenIndex(rectId) != 0x27) {
        u32 viewLeft;
        u32 bound;
        u32 maskPlusOne;
        s32 paddedHalfWidth;
        u32 x;
        u32 diff;
        paddedHalfWidth = boundsRect->mHalfWidth + 0x50000;
        Vector o(paddedHalfWidth, 0, 0);
        x = position->x + boundsRect->mOffsetX - paddedHalfWidth;
        viewLeft = gViewLeft[slotIndex];
        x &= gWrapMask;
        maskPlusOne = gWrapMask + 1;
        x -= maskPlusOne;
        diff = x;
        diff -= viewLeft;
        bound = gViewWidth[slotIndex] + paddedHalfWidth * 2;
        if ((diff + paddedHalfWidth * 2) <= bound) {
            k++;
        }
        x = x & gWrapMask;
        if ((x - viewLeft + (u32) paddedHalfWidth * 2) <= bound) {
            k++;
        }
        if ((x - (viewLeft + maskPlusOne) + paddedHalfWidth * 2u) <= bound) {
            k++;
        }
        if ((x - (viewLeft - maskPlusOne) + (s32) ((u64) paddedHalfWidth << 1)) <= bound) {
            k++;
        }
        if (k == 0) {
            return TRUE;
        }
    }
    s32 paddedHalfHeight;
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_SHORT_VIEW_PADDING)) {
        paddedHalfHeight = boundsRect->mHalfHeight + 0xc0000;
    } else {
        paddedHalfHeight = boundsRect->mHalfHeight + 0x100000;
    }
    s32 boundsY = position->y + boundsRect->mOffsetY;
    Vector paddedHalfPos(0, paddedHalfHeight, 0);
    s32 negatedTop = boundsY + paddedHalfPos.y + gViewTop[slotIndex];
    negatedTop = -negatedTop;
    Vector v(0, negatedTop, 0);
    return (v.y + paddedHalfPos.y * 2) > (u32) (gViewHeight[slotIndex] + paddedHalfPos.y * 2);
}

u16 GetBg3EntryScreenIndex(s32 tableIndex) {
    // PORT: 255 (no rectangle) reads the upper half of a pointer in gTilePages in the original, never 0x27
    if ((u32) tableIndex >= 16) return 0xffff;
    return gBg3EntryScreenIndices[tableIndex];
}

// The x test runs only while bit 0x1000 of gCourseSceneFlags is clear and the table value for rectId is not 0x27.
BOOL IsBoundsOutsideViewPadded(Vector *position, const BoundsRect *boundsRect, s8 slotIndex, s32 rectId) {
    s32 paddedHalfWidth = boundsRect->mHalfWidth + 0x50000;
    s32 paddedHalfHeight = (u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_SHORT_VIEW_PADDING)
                               ? boundsRect->mHalfHeight + 0xc0000
                               : boundsRect->mHalfHeight + 0x100000;
    Vector o(paddedHalfWidth, paddedHalfHeight, 0);
    s32 py = position->y + boundsRect->mOffsetY;
    s32 relX = (position->x + boundsRect->mOffsetX) - o.x - gViewLeft[slotIndex];
    s32 relY = -(py + o.y + gViewTop[slotIndex]);
    Vector u(relX, relY, 0);
    if (!(gCourseSceneFlags & COURSE_SCENE_FLAG_WRAP_LEVEL_1) && GetBg3EntryScreenIndex(rectId) != 0x27) {
        if ((u.x + o.x * 2) > (u32) (gViewWidth[slotIndex] + o.x * 2)) {
            return TRUE;
        }
    }
    return (u.y + o.y * 2) > (u32) (gViewHeight[slotIndex] + o.y * 2);
}

BOOL IsBoundsOutsideEverySlotView(Vector *position, const BoundsRect *boundsRect, s32 rectId) {
    BOOL isOutsideFirstSlotView;
    BOOL isOutsideSecondSlotView;

    if (GetSlotCount() < 2) {
        if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
            return IsBoundsOutsideViewPaddedWrapped(position, boundsRect, gCurrentSlot, rectId);
        }
        return IsBoundsOutsideViewPadded(position, boundsRect, gCurrentSlot, rectId);
    }
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
        isOutsideFirstSlotView = IsBoundsOutsideViewPaddedWrapped(position, boundsRect, 0, rectId);
        isOutsideSecondSlotView = IsBoundsOutsideViewPaddedWrapped(position, boundsRect, 1, rectId);
    } else {
        isOutsideFirstSlotView = IsBoundsOutsideViewPadded(position, boundsRect, 0, rectId);
        isOutsideSecondSlotView = IsBoundsOutsideViewPadded(position, boundsRect, 1, rectId);
    }
    if (isOutsideFirstSlotView != 0 && isOutsideSecondSlotView != 0) {
        return TRUE;
    }
    return FALSE;
}

BOOL IsBoundsOutsideView(const Vector *position, const BoundsRect *boundsRect, s8 slotIndex) {
    u8 wrapBit;

    wrapBit = gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP;
    if (wrapBit) {
        return IsBoundsOutsideViewWrapped(position, boundsRect, slotIndex);
    }
    return IsBoundsOutsideViewPlain(position, boundsRect, slotIndex);
}

BOOL IsBoundsOutsideViewPlain(const Vector *position, const BoundsRect *boundsRect, s32 slotIndex) {
    s32 px = position->x + boundsRect->mOffsetX;
    s32 py = position->y + boundsRect->mOffsetY;
    Vector halfSize(boundsRect->mHalfWidth, boundsRect->mHalfHeight, 0);
    Vector viewOffset(px - halfSize.x - (gViewLeft[slotIndex] - wide_cull_left), -(py + halfSize.y + gViewTop[slotIndex]), 0);
    if ((viewOffset.x + halfSize.x * 2) > (u32) (gViewWidth[slotIndex] + wide_cull_left + wide_cull_right + halfSize.x * 2)) {  // PORT
        return TRUE;
    }
    return (viewOffset.y + halfSize.y * 2) > (u32) (gViewHeight[slotIndex] + halfSize.y * 2);
}

BOOL IsBoundsOutsideViewWrapped(const Vector *position, const BoundsRect *boundsRect, s32 slotIndex) {
    u8 insideCount;
    u32 x;
    Vector z(0, 0, 0);
    Vector halfSize(boundsRect->mHalfWidth, boundsRect->mHalfHeight, 0);
    s32 viewLeft = gViewLeft[slotIndex] - wide_cull_left;  // PORT
    s32 paddedViewWidth = gViewWidth[slotIndex] + wide_cull_left + wide_cull_right + halfSize.x * 2;  // PORT
    x = position->x + boundsRect->mOffsetX - halfSize.x;
    x &= gWrapMask;
    x -= gWrapMask + 1;
    insideCount = 0;
    if ((x - viewLeft + halfSize.x * 2) <= paddedViewWidth) {
        insideCount++;
    }
    x = x & gWrapMask;
    if ((x - viewLeft + halfSize.x * 2) <= paddedViewWidth) {
        insideCount++;
    }
    if ((x - (viewLeft + (gWrapMask + 1)) + halfSize.x * 2) <= paddedViewWidth) {
        insideCount++;
    }
    if ((x - (viewLeft - (gWrapMask + 1)) + halfSize.x * 2) <= paddedViewWidth) {
        insideCount++;
    }
    if (insideCount == 0) {
        return TRUE;
    }
    s32 boundsY = position->y + boundsRect->mOffsetY;
    return ((boundsRect->mHalfHeight << 1) - (boundsY + boundsRect->mHalfHeight + gViewTop[slotIndex])) >
           (u32) (gViewHeight[slotIndex] + (boundsRect->mHalfHeight << 1));
}

s32 ComputeViewCenterX(s32 slotIndex) {
    return gViewLeft[slotIndex] + (gViewWidth[slotIndex] >> 1);
}

// Negated, as the view tests negate the position y before comparing it with gViewTop.
s32 ComputeViewCenterY(s32 slotIndex) {
    return -(gViewTop[slotIndex] + (gViewHeight[slotIndex] >> 1));
}
