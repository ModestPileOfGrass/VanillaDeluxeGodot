#include "ov129/pen_markers.h"
#include "main/connection_callback_queue.h"
#include "types.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov129/common.h"
#include "ov127/climb_decor_marker_entries.h"

const s32 gPaletteByPlayer[4] = {0xa, 0xb, 8, 0xc};

void PenMarkers::ResetMarkers() {
    ClearPositionsAndFlagsWrapper();
    for (s32 i = 0; i < 4; i++) {
        mMarkers[i].mFollowMode = 0;
        mMarkers[i].mScreenIndex = 0;
        mMarkers[i].mKind = 0;
    }
}

void PenMarkers::ClearPositionsAndFlagsWrapper() {
    ClearPositionsAndFlags();
}

void PenMarkers::AdvanceFollowPensWrapper() {
    AdvanceFollowPens();
}

void PenMarkers::DrawMarkers() {
    for (s32 i = 0; i < 4; i++) {
        if (mMarkers[i].mVisible != 0) {
            s32 drawX = mMarkers[i].mPosX;
            s32 drawY = mMarkers[i].mPosY;
            s32 charNumber;
            s32 paletteNumber;
            if (mMarkers[i].mKind == 0 || mMarkers[i].mKind == PEN_MARKER_KIND_WITH_EXTRA_OAM_ENTRIES) {
                charNumber = 532;
                paletteNumber = 13;
            } else {
                charNumber = 0x292;
                paletteNumber = gPaletteByPlayer[i];
            }
            s32 screenIndex;
            if (mMarkers[i].mFollowMode == PEN_MARKER_FOLLOW_MODE_PEN_MIRRORED) {
                if (mMarkers[i].mScreenIndex == 0) {
                    screenIndex = 1;
                } else {
                    screenIndex = 0;
                }
                drawX = 255 - drawX;
                drawY = 192 - drawY;
            } else {
                screenIndex = mMarkers[i].mScreenIndex;
            }
            BOOL isDrawAllowed;
            s32 currentCameraIndex = gCurrentCameraIndex;
            s32 isMainOamOnly = gIsMainOamOnly;
            isDrawAllowed = FALSE;
            if (isMainOamOnly == 1) {
                if (currentCameraIndex == 0) {
                    isDrawAllowed = TRUE;
                }
            }
            if (isMainOamOnly == 0) {
                isDrawAllowed = TRUE;
            }
            if (isDrawAllowed != 0) {
                if (mMarkers[i].mKind == PEN_MARKER_KIND_WITH_EXTRA_OAM_ENTRIES) {
                    if (screenIndex == 0) {
                        AddOamEntriesToSecondList(gMarkerEntryTables[i], drawX, drawY - 16);
                    } else {
                        AddOamEntriesWithScaleAndAngle(0, gMarkerEntryTables[i], drawX, drawY - 16, -1, -1, 4096, 4096,
                                                       0, -1);
                    }
                }
                if (screenIndex == 0) {
                    AddCenteredScreenOamEntry(1, drawX, drawY, charNumber, paletteNumber, 0x40000000, 0);
                } else {
                    AddCenteredScreenOamEntry(0, drawX, drawY, charNumber, paletteNumber, 0x40000000, 0);
                }
            }
        }
    }
}

void PenMarkers::SetKindForAllPlayers(s32 kind) {
    for (s32 i = 0; i < 4; i++) {
        mMarkers[i].mKind = kind;
    }
}

void PenMarkers::PlaceMarker(s32 playerIndex, u16 markerX, u16 markerY) {
    mMarkers[playerIndex].mPosX = markerX;
    mMarkers[playerIndex].mPosY = markerY;
    if (playerIndex != gOwnParticipantIndex) {
        mMarkers[playerIndex].mEnabled = 1;
        mMarkers[playerIndex].mVisible = 1;
    }
}

void PenMarkers::ShowMarkers(s32 playerIndex) {
    if (playerIndex != -1) {
        if ((gParticipantFlags[playerIndex] & 2) != 0) {
            mMarkers[playerIndex].mEnabled = 1;
            mMarkers[playerIndex].mVisible = 1;
        }
    } else {
        for (s32 i = 0; i < 4; i++) {
            if ((gParticipantFlags[i] & 2) != 0) {
                if (i != gOwnParticipantIndex) {
                    mMarkers[i].mEnabled = 1;
                    mMarkers[i].mVisible = 1;
                }
            }
        }
    }
}

void PenMarkers::HideMarkers(s32 playerIndex) {
    if (playerIndex != -1) {
        mMarkers[playerIndex].mEnabled = 0;
        mMarkers[playerIndex].mVisible = 0;
    } else {
        for (s32 i = 0; i < 4; i++) {
            mMarkers[i].mEnabled = 0;
            mMarkers[i].mVisible = 0;
        }
    }
}

void PenMarkers::SetFollowPen(s32 playerIndex) {
    if (playerIndex != -1) {
        mMarkers[playerIndex].mKind = 1;
        mMarkers[playerIndex].mFollowMode = PEN_MARKER_FOLLOW_MODE_PEN;
    } else {
        for (s32 i = 0; i < 4; i++) {
            mMarkers[i].mKind = 1;
            mMarkers[i].mFollowMode = PEN_MARKER_FOLLOW_MODE_PEN;
        }
    }
}

void PenMarkers::SetFollowPenMirrored(s32 playerIndex) {
    if (playerIndex != -1) {
        mMarkers[playerIndex].mKind = 1;
        mMarkers[playerIndex].mFollowMode = PEN_MARKER_FOLLOW_MODE_PEN_MIRRORED;
    } else {
        for (s32 i = 0; i < 4; i++) {
            mMarkers[i].mKind = 1;
            mMarkers[i].mFollowMode = PEN_MARKER_FOLLOW_MODE_PEN_MIRRORED;
        }
    }
}

void PenMarkers::ClearPositionsAndFlags() {
    for (s32 i = 0; i < 4; i++) {
        mMarkers[i].mPosX = 0;
        mMarkers[i].mPosY = 0;
        mMarkers[i].mEnabled = 0;
        mMarkers[i].mVisible = 0;
    }
}

void PenMarkers::AdvanceFollowPens() {
    for (s32 i = 0; i < 4; i++) {
        if (mMarkers[i].mEnabled != 0) {
            if (mMarkers[i].mFollowMode == PEN_MARKER_FOLLOW_MODE_PEN ||
                mMarkers[i].mFollowMode == PEN_MARKER_FOLLOW_MODE_PEN_MIRRORED) {
                if (mMarkers[i].mVisible != 0) {
                    if (gTouchRecords[(u8) i].mDown == 0) {
                        mMarkers[i].mVisible = 0;
                    } else {
                        s32 deltaY = gTouchRecords[i].mY - mMarkers[i].mLastPosY;
                        s32 deltaX = gTouchRecords[i].mX - mMarkers[i].mLastPosX;
                        if (ComputeSquareRoot((s64) deltaX * deltaX + (s64) deltaY * deltaY) >= 2) {
                            mMarkers[i].mPosX = gTouchRecords[i].mX;
                            mMarkers[i].mPosY = gTouchRecords[i].mY;
                            mMarkers[i].mLastPosX = mMarkers[i].mPosX;
                            mMarkers[i].mLastPosY = mMarkers[i].mPosY;
                        }
                    }
                } else {
                    if (gTouchRecords[i].mDown != 0) {
                        mMarkers[i].mVisible = 1;
                        mMarkers[i].mPosX = gTouchRecords[i].mX;
                        mMarkers[i].mPosY = gTouchRecords[i].mY;
                        mMarkers[i].mLastPosX = mMarkers[i].mPosX;
                        mMarkers[i].mLastPosY = mMarkers[i].mPosY;
                    }
                }
            }
        }
    }
}
