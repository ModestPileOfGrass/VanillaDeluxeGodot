#pragma once

#include "types.h"

#define PEN_MARKER_FOLLOW_MODE_PEN 1

#define PEN_MARKER_FOLLOW_MODE_PEN_MIRRORED 2

#define PEN_MARKER_KIND_WITH_EXTRA_OAM_ENTRIES 2

struct PenMarker {
    /* 00 */ u16 mPosX;
    /* 02 */ u16 mPosY;
    /* 04 */ u16 mLastPosX;
    /* 06 */ u16 mLastPosY;
    /* 08 */ u8 mEnabled;
    /* 09 */ u8 mVisible;
    /* 0a */ u8 mScreenIndex;
    /* 0b */ u8 mKind;
    /* 0c */ u8 mFollowMode;
    /* 0d */ u8 pad_0d[0x3];
};

class PenMarkers {
public:
    void AdvanceFollowPens();
    void ClearPositionsAndFlags();
    void SetFollowPenMirrored(s32 playerIndex);
    void SetFollowPen(s32 playerIndex);
    void HideMarkers(s32 playerIndex);
    void ShowMarkers(s32 playerIndex);
    void PlaceMarker(s32 playerIndex, u16 markerX, u16 markerY);
    void SetKindForAllPlayers(s32 kind);
    void DrawMarkers();
    void AdvanceFollowPensWrapper();
    void ClearPositionsAndFlagsWrapper();
    void ResetMarkers();

    /* 00 */ PenMarker mMarkers[4];
};

extern const s32 gPaletteByPlayer[];
extern const s32 gPaletteByPlayer[];
