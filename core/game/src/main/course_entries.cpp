#include "main/rect_records.h"
#include "main/display_and_geometry_init.h"
#include "main/course_entries.h"
#include "main/screen_transition_process.h"
#include "types.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "main/smoothed_value.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/sound_requests.h"
#include "main/screen_transition.h"
#include "main/file_loading.h"
#include "main/course_table.h"
#include "main/frame_counter.h"
#include "ov000/course_scene.h"
#include "main/remembered_game_state.h"
#include "timing.h"

s32 gSeqIdOverride = 0x1e;  // PORT: C++ linkage, as in the header
u8 gSlotSkipFlagMasks[4] = {4, 2, 0, 0};  // PORT: C++ linkage, as in the header
u8 gEntranceTypeValues[24] = {0,   0,   5,   1,   2,    3,    4,    6,    7,   8,    9, 0xa,  // PORT: C++ linkage, as in the header
                                         0xb, 0xc, 0xe, 0xf, 0x11, 0x12, 0x13, 0x14, 0xd, 0x10, 0, 0};

const u8 gStuckWatchModeByFlatItem[188] = {  // PORT: C++ linkage, as in the header
    1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 2, 0, 1, 1, 1, 0, 0, 1, 1, 0, 1, 1, 0, 0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 2,
    2, 0, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 2, 0, 1, 0, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1,
    1, 1, 1, 1, 2, 2, 1, 2, 0, 1, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, 1, 1, 1,
    1, 1, 1, 0, 0, 1, 1, 1, 2, 0, 2, 0, 1, 0, 0, 1, 1, 0, 0, 1, 2, 1, 1, 0, 1, 1, 1, 0, 1, 2, 1, 1, 1, 2, 0, 1, 0, 1,
    1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 2, 1, 1, 1, 0, 2, 0, 2, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
s32 gEntranceTypeOffsets[22][4] = {{0, -65536, 0x8000, 0},  // PORT: C++ linkage, as in the header
                                              {0, 0, 0x8000, 0},
                                              {0x10000, -65536, 0, 0},
                                              {0x10000, -131072, 0, 0},
                                              {0x10000, -65536, 0, 0},
                                              {0x10000, -131072, 0, 0},
                                              {0, -131072, 0, 0},
                                              {0, 0, 0x8000, 0},
                                              {0, 0, 0x8000, 0},
                                              {0, 0, 0x8000, 0},
                                              {0, 0, 0, 0},
                                              {0, 0, 0, 0},
                                              {0, 0, 0x8000, 0},
                                              {0, 0, 0, 0},
                                              {0x8000, -65536, 0, 1},
                                              {0x8000, -65536, 0, 0},
                                              {0x8000, -65536, 0, 1},
                                              {0x8000, -65536, 0, 1},
                                              {0x8000, -65536, 0, 1},
                                              {0x8000, -65536, 0, 1},
                                              {0, 0, 0x8000, 0},
                                              {0, 0, 0x8000, 0}};

u32 SetFlatItemIndexAndEntryIdFromId(u32 entryId) {
    CourseEntry *entries = GetEntries();

    SetFlatItemIndexAndEntryIdFromEntry(&entries[GetEntryIndexById((u8) entryId)]);
    return 1;
}

u32 ResolveEntryAtPositionForSlot(s32 positionX, s32 positionY, s32 slot) {
    s32 x;
    s32 entryCount;
    s32 y;
    u8 flags;
    s32 width;
    s32 height;
    u32 shapeIndex;
    CourseEntry *entry;
    s32 i;
    positionX &= gWrapMask;
    positionY = -positionY;
    entry = GetEntries();
    entryCount = GetEntryCount();
    for (i = 0; i < entryCount; i++, entry++) {
        flags = entry->mFlags;
        x = entry->mPosX << 12;
        y = entry->mPosY << 12;
        if (flags & 0x80) {
            continue;
        }
        if (flags & gSlotSkipFlagMasks[slot]) {
            continue;
        }
        switch (entry->mEntranceType) {
            default:
                width = 0x20000;
                height = 0x10000;
                break;

            case COURSE_ENTRY_TYPE_EXIT_WITHOUT_DOOR:

            case COURSE_ENTRY_TYPE_EXIT_PIPE_UP_SHORT:

            case COURSE_ENTRY_TYPE_EXIT_PIPE_DOWN_SHORT:

            case COURSE_ENTRY_TYPE_EXIT_PIPE_LEFT_SHORT:

            case COURSE_ENTRY_TYPE_EXIT_PIPE_RIGHT_SHORT:
                width = 0x10000;
                height = 0x10000;
                break;

            case COURSE_ENTRY_TYPE_EXIT_SECOND_DOOR:
                width = 0x30000;
                height = 0x10000;
                break;

            case COURSE_ENTRY_TYPE_EXIT_PIPE_LEFT:

            case COURSE_ENTRY_TYPE_EXIT_PIPE_RIGHT:
                width = 0x10000;
                height = 0x20000;
                break;
        }

        if (x > positionX) {
            continue;
        }
        x += width;
        if (positionX >= x) {
            continue;
        }
        if (y > positionY) {
            continue;
        }
        y += height;
        if (positionY >= y) {
            continue;
        }
        if (flags & 8) {
            if (!FindPathById(entry->mSubgroupNumber)) {
                return 0;
            }
            gSlotPathIds[slot] = entry->mSubgroupNumber;
            gIsSlotPathReversed[slot] = entry->mItemNumber;
            return 2;
        }
        if (entry->mUnreadSlotEntryHandle != 0) {
            u8 slotEntryValue;
            gFlatItemIndex = -1;
            gEntryId = i;
            gSlotEntrySetupPending[slot] = 2;
            slotEntryValue = entry->mUnreadSlotEntryHandle - 1;
            if (slotEntryValue >= 8) {
                slotEntryValue = 0;
            }
            gUnreadSlotEntry[slot] = slotEntryValue;
        } else {
            SetFlatItemIndexAndEntryIdFromEntry(entry);
            u8 *slotFlagsPtr = &gSlotFlags[slot];
            *slotFlagsPtr &= ~6;
            gScreenTransitionHolder.mScreenTransition.mShapeIndex[slot] =
                (shapeIndex = GetShapeIndexForCharacter(GetSlotCharacter(slot)));
            if (flags & 0x10) {
                u8 flagBit = *slotFlagsPtr & 1;
                if (flagBit == 0) {
                    gScreenTransitionHolder.mScreenTransition.mShapeIndex[slot] = 8;
                    *slotFlagsPtr |= 3;
                } else {
                    gScreenTransitionHolder.mScreenTransition.mShapeIndex[slot] = 9;
                    *slotFlagsPtr |= 5;
                }
            } else if (GetEntryById(gEntryId)->mFlags & 1) {
                u8 flagBit = *slotFlagsPtr & 1;
                if (flagBit == 0) {
                    *slotFlagsPtr |= 2;
                }
            } else {
                u8 flagBit = *slotFlagsPtr & 1;
                if (flagBit) {
                    *slotFlagsPtr |= 4;
                }
            }
        }
        return 1;
    }

    return 0;
}

void SetFlatItemIndexAndEntryIdFromEntry(CourseEntry *entry) {
    u8 itemHandle = entry->mItemNumber;

    if (itemHandle == 0) {
        gFlatItemIndex = gCurrentFlatItemIndex;
    } else {
        u32 itemIndex = itemHandle - 1;
        u32 y = entry->mSubgroupNumber;
        u32 z;

        if (y == 0) {
            y = gCurrentSubgroup;
        } else {
            y -= 1;
        }
        z = entry->mGroupNumber;
        if (z == 0) {
            z = gCurrentGroup;
        } else {
            z -= 1;
        }
        gFlatItemIndex = ComputeFlatItemIndex(z, y, itemIndex);
    }
    gEntryId = entry->mDestinationEntryId;
}

void SetFlatItemIndexAndEntryId(u8 entryId, s32 itemHandle) {
    if (itemHandle == 0) {
        gFlatItemIndex = gCurrentFlatItemIndex;
    } else {
        gFlatItemIndex = ComputeFlatItemIndex(gCurrentGroup, gCurrentSubgroup, itemHandle - 1);
    }
    gEntryId = entryId;
}

void SetCurrentSlotValuesAndFlatItem(u8 storedValue) {
    gSlotEntrySetupPending[gCurrentSlot] = 2;
    gUnreadSlotEntry[gCurrentSlot] = storedValue;
    gFlatItemIndex = gCurrentFlatItemIndex;
    gCourseSceneFlags |= 0x400;
}

u32 StopSeqAndRequestEntryFadeOut(void) {
    s32 itemInSubgroup;
    ObjectArgumentWord argumentRecord;
    u32 argumentWord;
    if (gTimeRemaining + 0xfff >> 12 != 0) {
        if (SplitFlatItemIndex(gFlatItemIndex, NULL, NULL, &itemInSubgroup)) {
            s32 tableValue = gItemSeqIds[itemInSubgroup];
            if (tableValue == 0xff || tableValue < 0x70 && tableValue != gRememberedSeqId) {
                StopSeqIfNoRequestAndSetLoadPending(FRAMES_PER_SECOND / 2);
            }
        }
    }
    argumentRecord.mWord = 0;
    argumentRecord.mFields.mFlatItemIndex = gFlatItemIndex;
    argumentRecord.mFields.mEntryId = gEntryId;
    argumentWord = argumentRecord.mWord;
    RequestFadeOutAndEnableSubScreen(3, argumentWord);
    return 0;
}

Vector ComputeEntryPositionAndSetSlotBit(u32 entryId, s32 slot) {
    CourseEntry *entry = GetEntryById(entryId);
    Vector position;
    u8 entranceType;
    u8 flags;

    position.x = entry->mPosX << 12;
    position.y = -entry->mPosY << 12;
    position.z = 0;
    entranceType = entry->mEntranceType;
    flags = entry->mFlags;
    position.x += gEntranceTypeOffsets[entranceType][0];
    position.y += gEntranceTypeOffsets[entranceType][1];
    if ((flags & 0x40) == 0) {
        position.x += gEntranceTypeOffsets[entranceType][2];
    }
    if (gEntranceTypeOffsets[entranceType][3] != 0) {
        gUnreadEntranceSlotMask |= 1 << slot;
    } else {
        gUnreadEntranceSlotMask &= ~(1 << slot);
    }
    return position;
}

Vector SetSlotEntryAndComputePosition(s32 slot) {
    Vector position;
    u8 entryId;
    s32 isLinkSessionKindSet = gLinkSessionKind != 0;
    if (isLinkSessionKindSet) {
        if (GetSlotCharacter(slot) == 0) {
            entryId = gCourseTables[0].mRecord->mFirstEntryId;
        } else {
            entryId = gCourseTables[0].mRecord->mSecondEntryId;
        }
        SetSlotEntryById(entryId, slot);
        return ComputeEntryPositionAndSetSlotBit(entryId, (s8) slot);
    }
    if (gSlotPositions[slot].mX == 0 && gSlotPositions[slot].mY == 0) {
        entryId = GetCourseTable0Byte(slot);
        SetSlotEntryById(entryId, slot);
        return ComputeEntryPositionAndSetSlotBit(entryId, (s8) slot);
    }
    position.x = gSlotPositions[slot].mX;
    position.y = gSlotPositions[slot].mY;
    position.z = 0;
    SetupSlotEntryAtPosition(position.x, position.y, slot, 1, gSlotCopiedFlags[slot] != 0, 255);
    return position;
}

u8 LookupEntryEntranceTypeValue(s32 entryId) {
    u8 result = 0;
    CourseEntry *entry = GetEntryById(entryId);
    u32 entranceType = entry->mEntranceType;
    if (entranceType < 22) {
        result = gEntranceTypeValues[entranceType];
    }
    return result;
}

s32 ComputeEntryZoom(s32 entryId) {
    CourseEntry *entry = GetEntryById(entryId);
    u32 zoom = entry->mZoom;
    if (zoom == 255) {
        return 0;
    }
    if (zoom == 0) {
        zoom = 16;
    }
    if (zoom < 8) {
        zoom = 8;
    }
    if (zoom > 24) {
        zoom = 24;
    }
    return ClampZoom(zoom << 8);
}

CourseEntry *GetEntries(void) {
    return gCourseTables[5].mCourseEntries;
}

CourseEntry *GetEntryById(s32 entryId) {
    s8 entryIdNarrowed = entryId;
    if (entryIdNarrowed < 0) {
        return gSlotEntries[-1 - entryIdNarrowed];
    }
    return GetEntries() + GetEntryIndexById(entryId);
}

s32 GetEntryCount(void) {
    return gTableRecordCounts[5];
}

s32 GetEntryIndexById(s32 entryId) {
    CourseEntry *entry = GetEntries();
    s32 count = GetEntryCount();
    s32 i;
    for (i = 0; i < count; i++, entry++) {
        if (entry->mEntryId == entryId) {
            return i;
        }
    }
    return 0;
}

void SetSlotEntryById(s32 entryId, s32 slot) {
    gSlotEntryIds[slot] = entryId;
    CourseEntry *entries = GetEntries();
    s32 index = GetEntryIndexById((u8) entryId);
    gSlotEntries[slot] = entries + index;
}

void SetupSlotEntryAtPosition(s32 positionX, s32 positionY, s32 slot, u8 entranceType, s32 flagBits, u8 rectId) {
    u8 flags = flagBits | 0xc0;
    if (positionX & 0x8000) {
        flags = flags & ~0x40;
    }
    u8 containingRectId = rectId;
    if (containingRectId == 255) {
        Vector position;
        position.x = positionX;
        position.y = positionY;
        position.z = 0;
        containingRectId = GetContainingRectId(&position);
    }
    gSlotPositionEntries[slot].mEntryId = slot;
    gSlotPositionEntries[slot].mPosX = positionX >> 16;
    gSlotPositionEntries[slot].mPosY = -positionY >> 16;
    gSlotPositionEntries[slot].mUnk_04 = 0;
    gSlotPositionEntries[slot].mUnk_06 = 0;
    gSlotPositionEntries[slot].mItemNumber = 0;
    gSlotPositionEntries[slot].mSubgroupNumber = 0;
    gSlotPositionEntries[slot].mGroupNumber = 0;
    gSlotPositionEntries[slot].mDestinationEntryId = 0;
    gSlotPositionEntries[slot].mZoom = 16;
    gSlotPositionEntries[slot].mEntranceType = entranceType;
    gSlotPositionEntries[slot].mFlags = flags;
    gSlotPositionEntries[slot].mUnk_10 = 0;
    gSlotPositionEntries[slot].mUnreadSlotEntryHandle = 0;
    gSlotPositionEntries[slot].mContainingRectId = containingRectId;
    gSlotPositionEntries[slot].mNextCourseNumber = 0;
    gSlotEntries[slot] = &gSlotPositionEntries[slot];
    gSlotEntryIds[slot] = -(slot + 1);
    gFlatItemIndex = gCurrentFlatItemIndex;
}

u16 GetSlotRectTop(s32 slot) {
    if (gSlotEntries[slot]->mContainingRectId == COURSE_ENTRY_CONTAINING_RECT_ID_NONE) {
        return 0xffff;
    }
    RectRecord *rect = FindRectById(gSlotEntries[slot]->mContainingRectId, NULL);
    if (rect == NULL) {
        return 0xffff;
    }
    return rect->mTop;
}

u16 GetSlotRectBottom(s32 slot) {
    if (gSlotEntries[slot]->mContainingRectId == COURSE_ENTRY_CONTAINING_RECT_ID_NONE) {
        return 0xffff;
    }
    RectRecord *rect = FindRectById(gSlotEntries[slot]->mContainingRectId, NULL);
    if (rect == NULL) {
        return 0xffff;
    }
    return rect->mTop + rect->mHeight;
}

u16 GetSlotRectLeft(s32 slot) {
    if (gSlotEntries[slot]->mContainingRectId == COURSE_ENTRY_CONTAINING_RECT_ID_NONE) {
        return 0xffff;
    }
    RectRecord *rect = FindRectById(gSlotEntries[slot]->mContainingRectId, NULL);
    if (rect == NULL) {
        return 0xffff;
    }
    return rect->mLeft;
}

u16 GetSlotRectRight(s32 slot) {
    if (gSlotEntries[slot]->mContainingRectId == COURSE_ENTRY_CONTAINING_RECT_ID_NONE) {
        return 0xffff;
    }
    RectRecord *rect = FindRectById(gSlotEntries[slot]->mContainingRectId, NULL);
    if (rect == NULL) {
        return 0xffff;
    }
    return rect->mLeft + rect->mWidth;
}

s32 GetSlotSeqId(s32 slot) {
    s32 isLinkSessionKindSet = gLinkSessionKind != 0;
    if (isLinkSessionKindSet) {
        return gSeqIdOverride;
    }
    if (gSlotEntries[slot]->mContainingRectId == COURSE_ENTRY_CONTAINING_RECT_ID_NONE) {
        return 0;
    }
    RectRecord *rect = FindRectById(gSlotEntries[slot]->mContainingRectId, NULL);
    if (rect == NULL) {
        return 0;
    }
    return rect->mSeqId;
}

void ClearSeqIdOverride(void) {
    gSeqIdOverride = 0;
}

void ToggleSeqIdOverride(void) {
    if (gSeqIdOverride == 0) {
        gSeqIdOverride = 30;
    } else {
        gSeqIdOverride = 0;
    }
}

void SetSlotPositionAndCopyFlag(s32 slot, s32 positionX, s32 positionY) {
    gSlotPositions[slot].SetXY(positionX, positionY);
    u8 flagBit = gSlotFlags[slot] & 1;
    if (flagBit == 0) {
        gSlotCopiedFlags[slot] = 0;
    } else {
        gSlotCopiedFlags[slot] = 1;
    }
}

u8 gIsSlotPathReversed[4];
u8 gEntryId;
u8 gSlotFlags[4];
u8 gSlotCopiedFlags[4];
s32 gFlatItemIndex;
CourseEntry *gSlotEntries[2];
CourseEntry gSlotPositionEntries[2];
u8 gSlotEntryIds[4];
PlaneVector gSlotPositions[2];
u8 gSlotPathIds[4];
