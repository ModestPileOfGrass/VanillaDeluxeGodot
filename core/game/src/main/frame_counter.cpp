#include "main/view_bounds_checks.h"
#include "main/frame_counter.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "main/remembered_game_state.h"
#include "main/file_slot_loading.h"
#include "main/course_table.h"
#include "ov011/slot_player_state.h"
#include "main/display_and_geometry_init.h"

void FrameCounter::AdvanceFrame() {
    s32 frameCountFixed;

    frameCountFixed = mFrameCountAndClampBits & 0x3fffffff;
    if ((mFrameCountAndClampBits & 0xc0000000) == 0) {
        mFramePosition = (frameCountFixed + (mFramePosition + mSpeedPerCall)) % frameCountFixed;
        return;
    }
    mFramePosition += mSpeedPerCall;
    if (mFramePosition < 0) {
        mFramePosition = 0;
    } else if (mFramePosition >= frameCountFixed) {
        mFramePosition = frameCountFixed - 1;
    }
}

void FrameCounter::ResetFrameCounter(u32 frameCount, u32 counterFlags, s32 animationSpeed, u16 startFrame) {
    mFrameCountAndClampBits = (frameCount << 12) | counterFlags;
    mFramePosition = startFrame << 12;
    mSpeedPerCall = animationSpeed;
}

u16 FrameCounter::GetFrameCount() {
    return (mFrameCountAndClampBits & 0x3fffffff) >> 12;
}

void FrameCounter::ReplaceClampBits(u32 counterFlags) {
    mFrameCountAndClampBits = (mFrameCountAndClampBits & 0x3fffffff) | counterFlags;
}

BOOL FrameCounter::IsAtEnd() {
    if (mSpeedPerCall < 0) {
        return mFramePosition <= 0;
    }
    return mFramePosition >= (s32) (mFrameCountAndClampBits & 0x3fffffff) - 1;
}

BOOL FrameCounter::DoesStepPassFrame(s32 frameValue) {
    u32 countAndClampBits;
    s32 frameFixed;
    u32 clampBits;
    s32 wrappedPosition;
    s32 frameCountFixed;
    s32 position;

    countAndClampBits = mFrameCountAndClampBits;
    position = mFramePosition;
    frameFixed = frameValue << 12;
    frameValue = position + mSpeedPerCall;
    frameCountFixed = countAndClampBits & 0x3fffffff;
    clampBits = countAndClampBits & 0xc0000000;
    if (clampBits == 0) {
        if (frameValue < 0) {
            wrappedPosition = (frameValue + frameCountFixed) % frameCountFixed;
            if ((frameFixed >= 0 && frameFixed < position) ||
                (wrappedPosition <= frameFixed && frameFixed < frameCountFixed)) {
                return TRUE;
            }
        } else if (frameValue >= frameCountFixed) {
            wrappedPosition = frameValue % frameCountFixed;
            if ((position <= frameFixed && frameFixed < frameCountFixed) || frameFixed < wrappedPosition) {
                return TRUE;
            }
        } else if (position <= frameValue) {
            if (position <= frameFixed && frameFixed < frameValue) {
                return TRUE;
            }
        } else if (frameValue <= frameFixed && frameFixed < position) {
            return TRUE;
        }
    } else {
        if (frameValue < 0) {
            frameValue = 0;
        }
        if (frameValue >= frameCountFixed) {
            frameValue = frameCountFixed - 1;
        }
        if (position <= frameValue) {
            if (frameFixed >= position && frameFixed < frameValue) {
                return TRUE;
            }
        } else if (frameFixed >= frameValue && frameFixed < position) {
            return TRUE;
        }
    }
    return FALSE;
}

static inline BOOL IsLinkSessionActive(void) {
    return gLinkSessionKind != 0;
}

s32 FillSubgroupTableAndFindRemembered(s32 flatItemIndex) {
    s32 itemCount;
    s32 resultIndex;
    s32 i;
    s32 group;
    s32 subgroup;
    s32 itemInSubgroup;

    resultIndex = flatItemIndex;
    for (i = 0; i < 4; i++) {
        gItemSeqIds[i] = 0x70;
    }
    ResetPathProgress();
    if (IsLinkSessionActive()) {
        return flatItemIndex;
    }
    if (SplitFlatItemIndex(flatItemIndex, &group, &subgroup, &itemInSubgroup) != 0) {
        itemCount = GetItemCount(group, subgroup);
        flatItemIndex -= itemInSubgroup;
        if (itemCount > 4) {
            itemCount = 4;
        }
        GetGroupTagFirstChar(group);
        for (i = 0; i < itemCount; i++) {
            if (TryLoadCourseTables(flatItemIndex)) {
                gItemSeqIds[i] = gCourseTables[7].mBytes[10];
                RefreshPathLengths();
                if (IsRememberedCourseCurrent()) {
                    if (gCourseTables[0].mRecord->mSecondEntryId != 0) {
                        resultIndex = flatItemIndex;
                    }
                }
                ReleaseCourseTableFile(flatItemIndex);
            }
            flatItemIndex++;
        }
        RefreshPathOffsetsAndTotal();
    }
    return resultIndex;
}

BOOL TryLoadCourseTables(s32 flatIndex) {
    s32 i;
    CourseFileTableEntry *courseFileData;

    courseFileData = NULL;
    if (flatIndex < 185 && gCourseTableFileIds[flatIndex] != FILE_TABLE_ENTRY_END_FILE_ID) {
        courseFileData = (CourseFileTableEntry *) AcquireHeapFileInActiveSlots(gCourseTableFileIds[flatIndex], 0);
    }
    if (courseFileData != NULL) {
        for (i = 0; i < 14; i++) {
            gCourseTables[i].mBytes = (u8 *) courseFileData + courseFileData[i].mTableOffset;
            gTableSizes[i] = courseFileData[i].mTableSize;
            gTableRecordCounts[i] = _u32_div_f(gTableSizes[i], gTableRecordSizes[i]);
        }
        return TRUE;
    }
    for (i = 0; i < 14; i++) {
        gCourseTables[i].mBytes = NULL;
    }
    return FALSE;
}
