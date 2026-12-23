#include "coop.h"  // PORT: coop
#include "main/textured_strip.h"
#include "main/touch_record.h"
#include "autoload_3/end_fade_hook.h"
#include "main/connection_callback_queue.h"
#include "file_references_touch_and_rotation_matrices.h"

s32 GetTouchRectIdAtPoint(TouchRect *rects, u32 pointX, u32 pointY) {
    for (;;) {
        if (rects->mId == -1) {
            return -1;
        }
        if (pointX >= rects->mRectMinX && pointX < rects->mRectLimitX && pointY >= rects->mRectMinY &&
            pointY < rects->mRectLimitY) {
            return rects->mId;
        }
        rects++;
    }
}

void InitTouchAndClearSourcePointers(void) {
    s32 i;
    InitTouch();
    for (i = 0; i < 4; i++) {
        gTouchSources[i] = NULL;
    }
}

void UpdateTouchRecords(void) {
    s32 i;
    if (gIsEndFadeRequested != 0) {
        for (i = 0; i < 4; i++) {
            SetTouchRecordFromBytes(i, 0, 0, 0);
        }
        return;
    }
    for (i = 0; i < 4; i++) {
        TouchSource *touchSource = gTouchSources[i];
        if (touchSource == NULL) {
            SetTouchRecordFromTouchData(i, GetParticipantTouch(i));
        } else {
            SetTouchRecordFromTouchData(i, touchSource->mTouch);
        }
    }
    gTouchRecordIndex = coop_campaign() ? 0 : gOwnParticipantIndex;  // PORT: coop
}

void SetTouchRecordFromTouchData(s32 slotIndex, TouchData touch) {
    gTouchRecords[slotIndex].mDownChanged = touch.mDown ^ gTouchRecords[slotIndex].mDown;
    gTouchRecords[slotIndex].mDown = touch.mDown;
    gTouchRecords[slotIndex].mX = touch.mX;
    gTouchRecords[slotIndex].mY = touch.mY;
}

void SetTouchRecordFromBytes(s32 slotIndex, u8 down, u8 touchX, u8 touchY) {
    gTouchRecords[slotIndex].mDownChanged = down ^ gTouchRecords[slotIndex].mDown;
    gTouchRecords[slotIndex].mDown = down;
    gTouchRecords[slotIndex].mX = touchX;
    gTouchRecords[slotIndex].mY = touchY;
}

BOOL TryGetDownTouchIndex(u32 *outIndex) {
    u32 i;
    for (i = 0; i < 4; i++) {
        if (gTouchRecords[i].mDown != 0) {
            if (outIndex != NULL) {
                *outIndex = i;
            }
            return TRUE;
        }
    }
    return FALSE;
}

BOOL TryGetChangedDownTouchIndex(u32 *outIndex) {
    u32 i;
    for (i = 0; i < 4; i++) {
        TouchRecord *touchRecord = &gTouchRecords[(s64) i];
        s32 isChangedDown = gTouchRecords[i].mDown != 0 && gTouchRecords[(s64) i].mDownChanged != 0;
        if (isChangedDown != 0) {
            if (outIndex != NULL) {
                *outIndex = i;
            }
            return TRUE;
        }
    }

    return FALSE;
}

u8 gTouchRecordIndex;
TouchRecord gTouchRecords[4];
TouchSource *gTouchSources[4];
