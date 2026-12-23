#include "ov000/selection_rows.h"
#include "types.h"
#include "ov000/row_value_oam_entries.h"
#include "main/touch_state.h"
#include "main/display_and_geometry_init.h"
#include "ov054/row_entries_at_entry_pos.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/remembered_game_state.h"
#include "main/sound_requests.h"
#include "main/common.h"
#include "ov000/tile_map_view_display_layers.h"
#include "main/textured_strip.h"
#include "registers.h"
#include "particle_system.h"
#include "main/input_repeat.h"
#include "main/sound_ids.h"

s8 gSelectionStateTimer;
u8 gSelectionScreenState;
u8 gScrollProgress;
u8 gSelectedRow;
s32 gFirstRowOffsetX;
s32 gSubBgScrollHorizontal;
s32 gFirstRowValue;
s32 gSecondRowValue;
s32 gThirdRowOffset;
s32 gThirdRowExtraOffsetY;
s32 gSecondRowExtraOffsetX;

static inline u32 GetSubDisplayControlBits(void) {
    return (reg_GXS_DB_DISPCNT & 0x1f00) >> 8;
}

static inline void SetSubDisplayControlBits(u32 displayControlBits) {
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | (displayControlBits << 8);
}

static inline BOOL IsTouchDownChanged(void) {
    return gTouchDown[0] != 0 && gTouchChanged[0] != 0;
}

void StartScrollGrow(void) {
    gScrollProgress = 0;
    gSelectionScreenState = SELECTION_STATE_SCROLL_GROW;
}

// State 1: the progress counts up to 12 scrolling the sub BGs; at 12 they are hidden, offsets set, state advances.
void AdvanceScrollGrowHideBgsSetOffsets(void) {
    u32 verticalScroll;

    if (gScrollProgress < 12) {
        gScrollProgress++;
        gSubBgScrollHorizontal = gScrollProgress * 250 / 12;
        verticalScroll = gCurrentKind == 9 ? 4 : 0;
        RequestSubBgScroll(0, gSubBgScrollHorizontal, verticalScroll);
        RequestSubBgScroll(1, gSubBgScrollHorizontal, verticalScroll);
        RequestSubBgScroll(2, gSubBgScrollHorizontal, verticalScroll);
        return;
    }
    if (gCurrentKind == 9) {
        SetSubDisplayControlBits(GetSubDisplayControlBits() & ~7);
    } else {
        SetSubDisplayControlBits(GetSubDisplayControlBits() & ~6);
    }
    gScrollProgress = 15;
    gSecondRowExtraOffsetX = 80;
    gFirstRowOffsetX = 320;
    gThirdRowExtraOffsetY = 80;
    gThirdRowOffset = 0;
    gSelectionScreenState++;
}

// State 3: the progress counts down to 0 moving the row offsets to 0; at 0 the state advances.
void AdvanceRowOffsetsToZero(void) {
    if (gScrollProgress != 0) {
        gScrollProgress--;
    } else {
        gSelectionScreenState++;
        gSecondRowExtraOffsetX = 0;
    }
    if (gScrollProgress < 3) {
        gFirstRowOffsetX = 0;
        gSecondRowExtraOffsetX = gScrollProgress * 80 / 3;
    } else {
        gFirstRowOffsetX = (gScrollProgress - 3) * 320 / 12;
    }
    gThirdRowExtraOffsetY = (gFirstRowOffsetX + gSecondRowExtraOffsetX) >> 2;
}

void AdvanceSelectionInput(void) {
    s32 valueBefore = gFirstRowValue;
    s32 flagBefore = gSecondRowValue;
    u16 firstPressedBits;
    u16 pressedBits;
    u32 selectedRow;

    RefreshTouchState();
    if (IsTouchDownChanged() && ((reg_GX_POWCNT & 0x8000) >> 15) == 1) {
        switch (RectTableFindContaining(gRectTables[1], gTouchX[0], gTouchY[0])) {
            case 0:
            case 3:
                gSelectedRow = 0;
                if (gFirstRowValue == 2) {
                    gFirstRowValue = 0;
                } else {
                    gFirstRowValue++;
                }
                StartSoundId(SE_SYS_CURSOR, NULL);
                break;
            case 2:
                gSelectedRow = 0;
                if (gFirstRowValue == 0) {
                    gFirstRowValue = 2;
                } else {
                    gFirstRowValue--;
                }
                StartSoundId(SE_SYS_CURSOR, NULL);
                break;
            case 1:
            case 4:
            case 5:
                gSelectedRow = 1;
                gSecondRowValue = gSecondRowValue ^ 1;
                StartSoundId(SE_SYS_CURSOR, NULL);
                break;
            case 6:
                gSelectedRow = 2;
                gSelectionScreenState = SELECTION_STATE_THIRD_ROW_OFFSET_GROW;
                gSelectionStateTimer = 3;
                StartSoundId(SE_SYS_DECIDE, NULL);
                if (TryWriteMarkedSlotIndexBlock(&gSaveCache.mSlotIndexBlock) == 0) {
                    RequestSaveResetSceneAndClearFlag(15);
                }
                break;
        }
    } else {
        firstPressedBits = gParticipantInputBits[0].mPressedBits;
        if (((firstPressedBits & 1) != 0 && gSelectedRow == 2) || (firstPressedBits & 2) != 0) {
            gSelectedRow = 2;
            gSelectionScreenState = SELECTION_STATE_THIRD_ROW_OFFSET_GROW;
            gSelectionStateTimer = 3;
            if ((firstPressedBits & 2) != 0) {
                StartSoundId(SE_SYS_BACK, NULL);
            } else {
                StartSoundId(SE_SYS_DECIDE, NULL);
                if (TryWriteMarkedSlotIndexBlock(&gSaveCache.mSlotIndexBlock) == 0) {
                    RequestSaveResetSceneAndClearFlag(15);
                }
            }
        } else {
            pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
            if ((pressedBits & 0x80) != 0 || (pressedBits & 1) != 0) {
                if (gSelectedRow < 2) {
                    gSelectedRow++;
                    StartSoundId(SE_SYS_CURSOR, NULL);
                }
            } else if ((pressedBits & 0x40) != 0) {
                if (gSelectedRow != 0) {
                    gSelectedRow--;
                    StartSoundId(SE_SYS_CURSOR, NULL);
                }
            } else if ((pressedBits & 0x20) != 0) {
                selectedRow = gSelectedRow;
                if (selectedRow == 0) {
                    if (gFirstRowValue == 0) {
                        gFirstRowValue = 2;
                    } else {
                        gFirstRowValue--;
                    }
                } else if (selectedRow == 1) {
                    gSecondRowValue = gSecondRowValue ^ 1;
                }
                if (selectedRow != 2) {
                    StartSoundId(SE_SYS_CURSOR, NULL);
                }
            } else if ((pressedBits & 0x10) != 0) {
                selectedRow = gSelectedRow;
                if (selectedRow == 0) {
                    if (gFirstRowValue == 2) {
                        gFirstRowValue = 0;
                    } else {
                        gFirstRowValue++;
                    }
                } else if (selectedRow == 1) {
                    gSecondRowValue = gSecondRowValue ^ 1;
                }
                if (selectedRow != 2) {
                    StartSoundId(SE_SYS_CURSOR, NULL);
                }
            }
        }
    }
    if (gFirstRowValue != valueBefore) {
        SetCaptureOutputLevel(gFirstRowValue);
    }
    if (gSecondRowValue != flagBefore) {
        gButtonLayouts[0] = gSecondRowValue;
        gSaveCache.mSlotIndexBlock.mButtonLayout = gSecondRowValue;
        SetActionMasksByButtonLayout(gSecondRowValue, 0);
    }
}

void AdvanceThirdRowOffsetGrow(void) {
    if (gSelectionStateTimer == 0) {
        gSelectionScreenState++;
        gSelectionStateTimer = 3;
        return;
    }
    gSelectionStateTimer--;
    gThirdRowOffset = 3 - gSelectionStateTimer;
}

void AdvanceThirdRowOffsetShrink(void) {
    if (gSelectionStateTimer == 0) {
        gSelectionScreenState++;
        gSelectionStateTimer = 10;
    } else {
        gSelectionStateTimer--;
        gThirdRowOffset = gSelectionStateTimer;
    }
}

void AdvanceTimerThenZeroProgressOffsets(void) {
    if (gSelectionStateTimer != 0) {
        gSelectionStateTimer--;
        return;
    }
    gSelectionScreenState++;
    gScrollProgress = 0;
    gSecondRowExtraOffsetX = 0;
    gFirstRowOffsetX = 0;
    gThirdRowExtraOffsetY = 0;
}

// State 8: the progress counts up to 15 growing the row offsets; at 15 the state advances and the block is written.
void AdvanceRowOffsetsGrowThenWrite(void) {
    if (gScrollProgress < 15) {
        gScrollProgress++;
        gFirstRowOffsetX = gScrollProgress * 320 / 12;
        if (gScrollProgress < 3) {
            gSecondRowExtraOffsetX = -gFirstRowOffsetX;
        } else {
            gSecondRowExtraOffsetX = -80;
        }
        gThirdRowExtraOffsetY = (gFirstRowOffsetX + gSecondRowExtraOffsetX) >> 2;
    } else {
        gSelectionScreenState++;
        if (TryWriteMarkedSlotIndexBlock(&gSaveCache.mSlotIndexBlock) == 0) {
            RequestSaveResetSceneAndClearFlag(15);
        }
    }
}

// The progress counts down to 0 scrolling the sub backgrounds back; at 0 the state is set to 0.
void AdvanceScrollShrinkUntilZero(void) {
    u32 verticalScroll;

    if (gScrollProgress != 0) {
        gScrollProgress--;
        gSubBgScrollHorizontal = gScrollProgress * 250 / 12;
        verticalScroll = gCurrentKind == 9 ? 4 : 0;
        RequestSubBgScroll(0, gSubBgScrollHorizontal, verticalScroll);
        RequestSubBgScroll(1, gSubBgScrollHorizontal, verticalScroll);
        RequestSubBgScroll(2, gSubBgScrollHorizontal, verticalScroll);
    } else {
        gSelectionScreenState = 0;
    }
}

void InitSelectionRows(void) {
    UploadMenuOptionSubObjGraphics();
    gSelectedRow = 0;
    gSecondRowValue = gButtonLayouts[0];
    gFirstRowValue = gSaveCache.mSlotIndexBlock.mCaptureOutputLevel;
    gSelectionScreenState = SELECTION_STATE_ROW_OFFSETS_TO_ZERO;
}

void UploadGameShowBgsStartShrink(void) {
    Upload1PGameInSubObjGraphics();
    if ((gSceneStateFlags & 0x20) != 0 || gNodeKind == 16) {
        SetSubDisplayControlBits(GetSubDisplayControlBits() | 4);
    } else {
        SetSubDisplayControlBits(GetSubDisplayControlBits() | 6);
    }
    gScrollProgress = 12;
    gSelectionScreenState = 10;
}

void UploadShowBgsStartShrink(void) {
    UploadSubObjGraphicsAndPalette();
    SetSubDisplayControlBits(GetSubDisplayControlBits() | 7);
    gScrollProgress = 12;
    gSelectionScreenState = 10;
}

void DrawSelectionRows(void) {
    s32 touchedRect;
    s32 secondRowOffsetX;
    s32 firstRowOffsetX;
    s32 thirdRowOffset;
    s32 i;
    u8 addend;
    u8 rowNotSelected;

    if (gSelectionScreenState == 2) {
        return;
    }
    if (((reg_GX_POWCNT & 0x8000) >> 15) == 0) {
        touchedRect = -1;
    } else {
        touchedRect = RectTableFindContaining(gRectTables[1], gTouchX[0], gTouchY[0]);
    }
    rowNotSelected = gSelectedRow != 0;
    firstRowOffsetX = gFirstRowOffsetX;
    AddSubOamEntriesAtEntryPos(2, gFirstRowEntriesAtEntryPos2, 0, rowNotSelected, 0, 0, 0, NULL, 0, firstRowOffsetX, 0);
    AddSubOamEntriesAtEntryPos(gFirstRowValuePosIndices[gFirstRowValue], gFirstRowValueOamEntries[gFirstRowValue], 0,
                               rowNotSelected, 0, 0, 0, NULL, 0, firstRowOffsetX, 0);
    AddSubOamEntriesAtEntryPos(0, gFirstRowEntriesAtEntryPos0, 0, rowNotSelected, 0, 0, 0, NULL, 0, firstRowOffsetX, 0);
    for (i = 0; i < 2; i++) {
        if ((i == 0 && touchedRect == 2) || (i == 1 && touchedRect == 3) ||
            (gSelectedRow == 0 && ((i == 0 && (gParticipantInputBits[gOwnParticipantInputIndex].mDownBits &
                                               DOWN_AND_PRESSED_BITS_LEFT) != 0) ||
                                   (i == 1 && (gParticipantInputBits[gOwnParticipantInputIndex].mDownBits &
                                               DOWN_AND_PRESSED_BITS_RIGHT) != 0)))) {
            addend = 1;
        } else if (gSelectedRow == 0) {
            addend = 0;
        } else {
            addend = 2;
        }
        AddSubOamEntriesAtEntryPos(gFirstRowPairPosIndices[i], gRowPairOamEntries[i], 0, addend, 0, 0, 0, NULL, 0,
                                   firstRowOffsetX, 0);
    }
    secondRowOffsetX = gFirstRowOffsetX + gSecondRowExtraOffsetX;
    if (gSecondRowValue == 1) {
        if (gSelectedRow == 1) {
            addend = 0xfd;
        } else {
            addend = 0xff;
        }
    } else {
        if (gSelectedRow == 1) {
            addend = 0xfe;
        } else {
            addend = 0;
        }
    }
    AddSubOamEntriesAtEntryPos(9, gSecondRowEntriesAtEntryPos9, 0, addend, 0, 0, 0, NULL, 0, secondRowOffsetX, 0);
    rowNotSelected = gSelectedRow != 1;
    AddSubOamEntriesAtEntryPos(6, gSecondRowEntriesAtEntryPos6, 0, rowNotSelected, 0, 0, 0, NULL, 0, secondRowOffsetX,
                               0);
    for (i = 0; i < 2; i++) {
        AddSubOamEntriesAtEntryPos(gSecondRowValuePairPosIndices[gSecondRowValue][i], gSecondRowValuePairOamEntries[i],
                                   0, rowNotSelected, 0, 0, 0, NULL, 0, secondRowOffsetX, 0);
    }
    AddSubOamEntriesAtEntryPos(gSecondRowValuePosIndices[gSecondRowValue], gSecondRowValueOamEntries[gSecondRowValue],
                               0, rowNotSelected, 0, 0, 0, NULL, 0, secondRowOffsetX, 0);
    AddSubOamEntriesAtEntryPos(1, gSecondRowEntriesAtEntryPos1, 0, rowNotSelected, 0, 0, 0, NULL, 0, secondRowOffsetX,
                               0);
    for (i = 0; i < 2; i++) {
        if ((i == 0 && touchedRect == 4) || (i == 1 && touchedRect == 5) ||
            (gSelectedRow == 1 && ((i == 0 && (gParticipantInputBits[gOwnParticipantInputIndex].mDownBits &
                                               DOWN_AND_PRESSED_BITS_LEFT) != 0) ||
                                   (i == 1 && (gParticipantInputBits[gOwnParticipantInputIndex].mDownBits &
                                               DOWN_AND_PRESSED_BITS_RIGHT) != 0)))) {
            addend = 1;
        } else if (gSelectedRow == 1) {
            addend = 0;
        } else {
            addend = 2;
        }
        AddSubOamEntriesAtEntryPos(gSecondRowPairPosIndices[i], gRowPairOamEntries[i], 0, addend, 0, 0, 0, NULL, 0,
                                   secondRowOffsetX, 0);
    }
    if (gSelectedRow == 2) {
        if ((u8) (gSelectionScreenState + 251) <= 1) {
            addend = 2;
        } else {
            addend = 0;
        }
    } else {
        addend = 1;
    }
    thirdRowOffset = gThirdRowOffset;
    AddSubOamEntriesAtEntryPos(0x12, gThirdRowEntries, 0, addend, 0, 0, 0, NULL, 0, thirdRowOffset,
                               gThirdRowExtraOffsetY + thirdRowOffset);
}
