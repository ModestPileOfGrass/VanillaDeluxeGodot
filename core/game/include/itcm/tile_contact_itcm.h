#pragma once

#include "types.h"
#include "main/plane_vector.h"

class Collider;

void RecordAllPairContacts();
BOOL TrySetPairOverlap(Collider *first, Collider *second);
BOOL TrySetPairOverlapWrapped(Collider *first, Collider *second);

#define TILE_VALUE_STRIKE_BLOCK 0x40000
// Tile value bits that make the top-tile test, unless the tile value field 0xf000 is 3, compare the tested cell against
// the previous position; with any of them set a passing test sets result bit 0x40000000, without them the request bit
// 0x40000000 is cleared.
#define TILE_VALUE_PREV_POSITION_CHECK_BITS 0x80000400
// Tile value bit that makes a strike use the break tables (gBreakTileValuesKind2 and gBreakVariantsKind2 in
// WriteTileAndBreakBlock; ResolveTileStrike clears the tile and starts a timed bump) instead of the strike tables.
#define TILE_VALUE_STRIKE_USES_BREAK_TABLE 0x80000
// Tile value bit of a coin tile: with the coin request bit set in the request flags the tile is collected through
// CollectCoinTile (src/itcm/tile_contact_itcm.cpp:364-366) and a bounds with it sets BOUNDS_CONTACT_FLAG_COIN_COLLECTED
// (src/ov000/tile_contact_find.cpp:125-135).
#define TILE_VALUE_COIN 0x20000
// Tile value bit a strike needs (DoesRequestAllowTile, IsTileStrikeAllowedByFlags in src/ov000/tile_contact.cpp:53-55).
#define TILE_VALUE_STRIKE_ALLOWED 0x100000
#define TILE_STRIKE_RESOLVE_MASK 0xc3f

typedef struct TileStrikeRecord {
    /* 00 */ s32 mStrikePosX;
    /* 04 */ s32 mStrikePosY;
    /* 08 */ u32 mStrikeTileBits;
} TileStrikeRecord;

extern "C" u32 ApplyNeighborSlopeRule(u32 tileValue, s32 positionInTile, u32 ruleIndex, u32 sideIndex);

// Block flag test: tile flag 0x100000 with request bit 25, plus request bit 27 when the tile has 0x100.
static inline BOOL DoesRequestAllowTile(u32 tileValue, u32 requestFlags) {
    BOOL isBlockFlagAllowed;

    if (!(tileValue & 0x100000)) {
        isBlockFlagAllowed = FALSE;
    } else if (!(requestFlags & 0x2000000)) {
        isBlockFlagAllowed = FALSE;
    } else if ((tileValue & 0x100) && !(requestFlags & 0x8000000)) {
        isBlockFlagAllowed = FALSE;
    } else {
        isBlockFlagAllowed = TRUE;
    }
    return isBlockFlagAllowed;
}

#define TILE_POINT_RECORD_TEST_TOP_BOUND 0x8000
#define TILE_POINT_RECORD_TEST_BOTTOM_BOUND 0x4000
#define TILE_POINT_RECORD_TEST_LEFT_BOUND 0x2000
#define TILE_POINT_RECORD_TEST_RIGHT_BOUND 0x1000
#define TILE_POINT_RECORD_TEST_BOUND_MASK                                                                              \
    (TILE_POINT_RECORD_TEST_TOP_BOUND | TILE_POINT_RECORD_TEST_BOTTOM_BOUND | TILE_POINT_RECORD_TEST_LEFT_BOUND |      \
     TILE_POINT_RECORD_TEST_RIGHT_BOUND)
#define TILE_POINT_RECORD_VERTICAL_BOUND_MASK (TILE_POINT_RECORD_TEST_TOP_BOUND | TILE_POINT_RECORD_TEST_BOTTOM_BOUND)
#define TILE_ATTRIBUTE_FLAG_BOUND_GATED 0x80
#define TILE_ATTRIBUTE_FLAG_VERTICAL_SCROLL 0x800

struct TilePointRecord {
    /* 00 */ PlaneVector mPos;
    /* 0c */ s16 mTop;
    /* 0e */ s16 mBottom;
    /* 10 */ s16 mLeft;
    /* 12 */ s16 mRight;
    /* 14 */ s16 mPointX;
    /* 16 */ s16 mPointY;
    /* 18 */ u16 mTestMask;
    /* 1a */ u16 mAttributeValue;
    /* 1c */ u16 mAttributePageIndex;
};

extern s32 gCurrentSlot;
