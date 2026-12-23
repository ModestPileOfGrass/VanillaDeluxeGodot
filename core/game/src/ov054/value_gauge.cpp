#include "ov054/value_gauge.h"
#include "ov010/slot_player.h"
#include "fixed12.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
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
#include "main/display_and_geometry_init.h"
#include "main/sub_screen_animation.h"
#include "main/main_oam_entries.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/smoothed_value.h"
#include "ov054/common.h"
#include "ov011/file_table_slot_oam_entries.h"
#include "ov054/counter_digit_gauge_cell_oam_entries.h"
#include "array_cleanup.h"
#include "array_construct.h"
#include "ov000/course_scene.h"

static inline BOOL IsSlotPlayerKindDeath(SlotPlayer *slotPlayer) {
    return slotPlayer->mKind == SLOT_PLAYER_KIND_DEATH;
}

ValueGauge *gValueGauge;
inline ValueGaugeEnterFn ValueGauge::EnterSlideInStateFunc() {
    return &ValueGauge::EnterSlideInState;
}
GaugeStateEntry gGaugeStateFuncs[5] = {{&ValueGauge::EnterHiddenState, &ValueGauge::AdvanceSlideInOnColorTimer},
                                       {ValueGauge::EnterSlideInStateFunc(), &ValueGauge::AdvanceSlideIn},
                                       {0, ValueGauge::AdvanceRiseToSlotValueFunc()},
                                       {0, ValueGauge::AdvanceSlideOutFunc()},
                                       {ValueGauge::EnterBlinkAnchorStateFunc(), &ValueGauge::AdvanceBlinkAnchor}};
OamSourceEntry *gCellTileEntries[21] = {&gCellTileEmptyEntry,     &gCellTilePartial1Entry,  &gCellTilePartial2Entry,
                                        &gCellTilePartial3Entry,  &gCellTilePartial4Entry,  &gCellTilePartial5Entry,
                                        &gCellTilePartial6Entry,  &gCellTilePartial7Entry,  &gCellTilePartial8Entry,
                                        &gCellTilePartial9Entry,  &gCellTilePartial10Entry, &gCellTilePartial11Entry,
                                        &gCellTilePartial12Entry, &gCellTilePartial13Entry, &gCellTilePartial14Entry,
                                        &gCellTilePartial15Entry, &gCellTilePartial16Entry, &gCellTilePartial17Entry,
                                        &gCellTilePartial18Entry, &gCellTilePartial19Entry, &gCellTileFullEntry};
inline ValueGaugeCreateFn ValueGauge::CreateContentAtIconFunc() {
    return &ValueGauge::CreateContentAtIcon;
}
inline ValueGaugeEnterFn ValueGauge::EnterBlinkAnchorStateFunc() {
    return &ValueGauge::EnterBlinkAnchorState;
}
inline ValueGaugeVoidNoArgFn ValueGauge::AdvanceRiseToSlotValueFunc() {
    return &ValueGauge::AdvanceRiseToSlotValue;
}
ProcessKind gValueGaugeRecord = {CreateValueGauge, 0xa0, 0x6};
OamSourceEntry *gGaugeCellEntriesPtr = gGaugeCellEntries;
inline ValueGaugeVoidNoArgFn ValueGauge::AdvanceSlideOutFunc() {
    return &ValueGauge::AdvanceSlideOut;
}
OamSourceEntry *gGaugeIconEntriesPtr = &gFileTableSlot9Tables7Entry14;
Process *CreateValueGauge(void) {
    return new ValueGauge;
}

ValueGauge::ValueGauge() {}

ValueGauge::~ValueGauge() {}

s32 ValueGauge::TryInitOnCreate() {
    gValueGauge = this;
    CopyableS16Point anchorPos;
    GetFirstLayoutEntryPos(&anchorPos, 3);
    mAnchorPosX = anchorPos.x;
    mAnchorPosY = anchorPos.y;
    CopyableS16Point fillPos;
    GetFirstLayoutEntryPos(&fillPos, 4);
    mFillPosX = fillPos.x;
    mFillPosY = fillPos.y;
    s32 iconIndex;
    s32 iconHorizontalPos = (s16) (mAnchorPosX - 46);
    for (iconIndex = 0; iconIndex < 5; iconIndex++) {
        mIconPositions[iconIndex].x = iconHorizontalPos;
        mIconPositions[iconIndex].y = mAnchorPosY;
        iconHorizontalPos += 23;
    }
    mAnchorOffsetY = -20;
    mIconOffsetY = 0;
    EnterStateByIndex(VALUE_GAUGE_STATE_SLIDE_IN_COLOR_TIMER);
    EnterLaunchStateByIndex(2);
    mIconMask = 0;
    mTimer = 0;
    return TRUE;
}

void ValueGauge::ResetCellTiles() {
    OamSourceEntry *cellRecord = gGaugeCellEntriesPtr;
    OamSourceEntry *emptyRecord = gCellTileEntries[0];
    s32 cellIndex;
    for (cellIndex = 0; cellIndex < 5; cellIndex++) {
        cellRecord->mTh = emptyRecord->mTh;
        cellRecord->mAddendFieldh = emptyRecord->mAddendFieldh;
        cellRecord++;
    }
}

void ValueGauge::RefreshCellTiles() {
    s32 displayedValue = mDisplayedValue;
    u16 copiedLowField;
    if (mDrawnValue == displayedValue) {
        return;
    }
    OamSourceEntry *cellRecord = gGaugeCellEntriesPtr;
    s32 fullCellCount = displayedValue / 200;
    s32 partialIndex = (displayedValue - fullCellCount * 200) / 10;
    s32 cellIndex;
    if (fullCellCount > 5) {
        fullCellCount = 5;
    }
    OamSourceEntry *fullRecord = gCellTileEntries[20];
    for (cellIndex = 0; cellIndex < fullCellCount; cellIndex++) {
        cellRecord->mTh = fullRecord->mTh;
        copiedLowField = fullRecord->mAddendFieldh;
        cellRecord->mAddendFieldh = copiedLowField;
        cellRecord++;
    }

    if (fullCellCount < 5) {
        OamSourceEntry *partialRecord = gCellTileEntries[partialIndex];
        cellRecord->mTh = partialRecord->mTh;
        cellRecord->mAddendFieldh = partialRecord->mAddendFieldh;
    }
    mDrawnValue = mDisplayedValue;
}

BOOL ValueGauge::TryMarkFullIcons() {
    s32 fullCellCount = mDisplayedValue / 200;
    s32 anyFull = 0;
    if (fullCellCount > 5) {
        fullCellCount = 5;
    }
    s32 cellIndex = 0;
    if (fullCellCount > 0) {
        u16 *maskPtr = &mIconMask;
        anyFull = 1;
        for (; cellIndex < fullCellCount; cellIndex++) {
            mIconMask |= anyFull << cellIndex;
        }
    }
    return anyFull;
}

void ValueGauge::EnterStateByIndex(s32 stateIndex) {
    GaugeStateEntry *stateEntry = gGaugeStateFuncs + stateIndex;
    if (stateEntry == NULL) {
        return;
    }
    if (stateEntry->mEnterFunc != 0) {
        if ((this->*stateEntry->mEnterFunc)() == 0) {
            return;
        }
    }
    mStateFunc = stateEntry->mStateFunc;
}

void ValueGauge::EnterLaunchStateByIndex(s32 launchStateIndex) {
    if (launchStateIndex < 2) {
        mLaunchStateFunc = gGaugeLaunchStateFuncs[launchStateIndex];
    } else {
        mLaunchStateFunc = 0;
    }
}

BOOL ValueGauge::EnterHiddenState() {
    mDisplayedValue = 0;
    mDrawnValue = 0;
    mAnchorVisible = 0;
    mUnk_87 = 0;
    ResetCellTiles();
    mUnk_86 = 0;
    return TRUE;
}

void ValueGauge::AdvanceSlideInOnColorTimer() {
    if (GetColorTimer(gCurrentSlot) <= 0) {
        return;
    }
    if (IsSlotPlayerKindDeath(GetCurrentSlotObject())) {
        return;
    }
    if ((gCourseEndFlags & COURSE_END_SLOT_BITS) != 0) {
        return;
    }
    EnterStateByIndex(VALUE_GAUGE_STATE_SLIDE_IN);
}

BOOL ValueGauge::EnterSlideInState() {
    mAnchorVisible = 1;
    return TRUE;
}

void ValueGauge::AdvanceSlideIn() {
    if (mAnchorOffsetY < 0) {
        mAnchorOffsetY = mAnchorOffsetY + 2;
    }
    if (mAnchorOffsetY != 0) {
        return;
    }
    EnterStateByIndex(VALUE_GAUGE_STATE_RISE_TO_SLOT_VALUE);
}

void ValueGauge::AdvanceRiseToSlotValue() {
    if (!IsSlotPlayerKindDeath(GetCurrentSlotObject())) {
        s32 slotValue = GetGaugeValue((s8) gCurrentSlot);
        s32 fastRise = 0;
        if (!((gCourseEndFlags & COURSE_END_SLOT_BITS) == 0 ||
              GetCurrentSlotObject()->mPower == SLOT_PLAYER_STATE_POWER_GIANT)) {
            fastRise = 1;
        }
        BOOL timerEnded = GetColorTimer(gCurrentSlot) == 0;
        BOOL fastResult = TRUE;
        if (fastRise == 0 && timerEnded == 0) {
            fastResult = FALSE;
        }
        fastRise = fastResult;
        if (mDisplayedValue < slotValue) {
            s32 risePerCall = 5;
            if (fastRise != 0) {
                risePerCall = 15;
            }
            mDisplayedValue += risePerCall;
            if (mDisplayedValue > slotValue) {
                mDisplayedValue = slotValue;
            }
        }
        RefreshCellTiles();
        if (fastRise == 0) {
            return;
        }
        if (mTimer == 0) {
            mTimer = 30;
        }
        if (mDisplayedValue != slotValue) {
            return;
        }
        if (TryMarkFullIcons() != 0) {
            EnterStateByIndex(VALUE_GAUGE_STATE_BLINK_ANCHOR);
            EnterLaunchStateByIndex(VALUE_GAUGE_LAUNCH_STATE_FOLLOW_ANCHOR);
        } else {
            EnterStateByIndex(VALUE_GAUGE_STATE_SLIDE_OUT);
        }
    } else {
        EnterStateByIndex(VALUE_GAUGE_STATE_SLIDE_OUT);
    }
}

void ValueGauge::AdvanceSlideOut() {
    if (mTimer != 0) {
        return;
    }
    if (mAnchorOffsetY > -20) {
        mAnchorOffsetY = mAnchorOffsetY - 2;
    }
    if (mAnchorOffsetY != -20) {
        return;
    }
    EnterStateByIndex(VALUE_GAUGE_STATE_SLIDE_IN_COLOR_TIMER);
}

BOOL ValueGauge::EnterBlinkAnchorState() {
    if ((gCourseEndFlags & COURSE_END_SLOT_BITS) != 0) {
        mCreateFunc = &ValueGauge::CreateContentWithVelocityAtIcon;
    } else {
        mCreateFunc = CreateContentAtIconFunc();
    }
    return TRUE;
}

OamSourceEntry *gGaugeAnchorEntriesPtr = gGaugeAnchorEntries;
ValueGaugeVoidNoArgFn gGaugeLaunchStateFuncs[2] = {&ValueGauge::AdvanceFollowAnchorOffset,
                                                   ValueGauge::AdvanceLaunchIconsFunc()};
inline ValueGaugeVoidNoArgFn ValueGauge::AdvanceLaunchIconsFunc() {
    return &ValueGauge::AdvanceLaunchIcons;
}
void ValueGauge::AdvanceBlinkAnchor() {
    if (mTimer > 0) {
        mAnchorVisible = (mAnchorVisible + 1) & 1;
        return;
    }
    EnterStateByIndex(VALUE_GAUGE_STATE_SLIDE_IN_COLOR_TIMER);
}

void ValueGauge::AdvanceFollowAnchorOffset() {
    mIconOffsetY = mAnchorOffsetY;
    if (mTimer != 0) {
        return;
    }
    mLaunchedIcon = -1;
    EnterLaunchStateByIndex(VALUE_GAUGE_LAUNCH_STATE_LAUNCH_ICONS);
}

void ValueGauge::FillLaunchVelocity(Vector *outVelocity, Vector *iconPosition, s32 iconIndex) {
    Vector velocity(0, 0x1000, 0x100000);
    SlotPlayer *currentSlotObject = GetCurrentSlotObject();
    if (currentSlotObject != NULL) {
        s32 horizontalGap = currentSlotObject->mPos.x - iconPosition->x;
        if (horizontalGap > 0) {
            velocity.x = velocity.x + 1;
        } else if (horizontalGap < 0) {
            velocity.x = velocity.x - 1;
        }
        velocity.y = velocity.y + ((iconIndex - 1) << 10);
    }
    outVelocity->x = velocity.x;
    outVelocity->y = velocity.y;
    outVelocity->z = velocity.z;
}

void ValueGauge::CreateContentAtIcon(Vector *iconPosition, s32 iconIndex) {
    CreateWithStartValues(PROCESS_KIND_CONTENT_OBJECT, 0x1887, iconPosition, NULL, NULL, NULL);
}

void ValueGauge::CreateContentWithVelocityAtIcon(Vector *iconPosition, s32 iconIndex) {
    Vector velocity(0, 0x6000, 0x100000);
    FillLaunchVelocity(&velocity, iconPosition, iconIndex);
    CreateWithVelocityAtThis(*iconPosition, &velocity);
}

void ValueGauge::AdvanceLaunchIcons() {
    s32 iconVerticalOffset;
    s32 iconHorizontalOffset;
    s32 screenBaseVertical;
    s32 viewLeft;
    u16 iconMask;
    s32 currentSlot;
    s8 previousIcon;
    s32 viewScaleVertical;
    s32 viewTop;
    s32 zoom;
    previousIcon = mLaunchedIcon;
    if ((u8) previousIcon < 5) {
        mIconMask = mIconMask & ~(1 << previousIcon);
    }
    mLaunchedIcon = -1;
    iconMask = mIconMask;
    if (iconMask != 0) {
        viewScaleVertical = gInverseZoomY;
        currentSlot = gCurrentSlot;
        viewTop = gViewTop[currentSlot];
        viewLeft = gViewLeft[currentSlot];
        zoom = gZoom[currentSlot];
        screenBaseVertical = -viewTop;
        screenBaseVertical += 0x8000 - MUL_FIXED12_ROUNDED(viewScaleVertical, 0x8000);
        for (s32 iconIndex = 0; iconIndex < 5; iconIndex++) {
            if ((iconMask & (1 << iconIndex)) != 0) {
                Vector iconPosition(viewLeft, screenBaseVertical, 0x100000);
                iconHorizontalOffset = mIconPositions[iconIndex].x << 12;
                iconVerticalOffset = ((mIconOffsetY + mIconPositions[iconIndex].y) << 12) + 0x8000;
                s32 scaledVertical = MUL_FIXED12_ROUNDED(iconVerticalOffset, zoom);
                s32 scaledHorizontal = MUL_FIXED12_ROUNDED(iconHorizontalOffset, zoom);
                iconPosition.x += scaledHorizontal;
                iconPosition.y -= scaledVertical;
                (this->*mCreateFunc)(&iconPosition, iconIndex);
                mLaunchedIcon = iconIndex;
                return;
            }
        }
    } else {
        EnterLaunchStateByIndex(2);
    }
}

s32 ValueGauge::AdvanceOnExecute() {
    if (gMenuOpen != 0) {
        return TRUE;
    }
    if (mTimer > 0) {
        mTimer = mTimer - 1;
    }
    if (mStateFunc != 0) {
        (this->*mStateFunc)();
    }
    if (mLaunchStateFunc != 0) {
        (this->*mLaunchStateFunc)();
    }
    return TRUE;
}

s32 ValueGauge::DrawObject() {
    if (mIconMask != 0) {
        PlaneVector inverseZoom(gInverseZoomX, gInverseZoomY);
        s32 iconIndex;
        for (iconIndex = 0; iconIndex < 5; iconIndex++) {
            if ((mIconMask & (1 << iconIndex)) != 0) {
                AddMainOamEntriesWithScale(gGaugeIconEntriesPtr, mIconPositions[iconIndex].x,
                                           mIconOffsetY + mIconPositions[iconIndex].y, 0, 0, 0, &inverseZoom, 0, NULL,
                                           0);
            }
        }
    }
    if (mAnchorVisible != 0) {
        AddMainOamEntriesWithScale(gGaugeCellEntriesPtr, mFillPosX, mFillPosY + mAnchorOffsetY, 0, 0, 0, NULL, 0, NULL,
                                   0);
        AddMainOamEntriesWithScale(gGaugeAnchorEntriesPtr, mAnchorPosX, mAnchorPosY + mAnchorOffsetY, 0, 0, 0, NULL, 0,
                                   NULL, 0);
    }
    return TRUE;
}

s32 ValueGauge::Release() {
    gValueGauge = NULL;
    return TRUE;
}
