#pragma once

#include "types.h"
#include "slope_profiles_and_origins.h"

class WorldObject;

class TileContact;

class TileMapView;

struct DirectionValuePair {
    /* 00 */ s32 mStepX;
    /* 04 */ s32 mStepY;
};

struct DirectionTestMasks {
    /* 00 */ s32 mLaterTileMask;
    /* 04 */ s32 mFirstTileMask;
};

struct TilePair {
    /* 00 */ u16 mTileWhenFlagSet;
    /* 02 */ u16 mTileWhenFlagClear;
};

extern TilePair gRowPairHeadTilePairs[4];

extern TilePair gTileRunWriterPairHeadTilePairs[4];

extern TilePair gRowHeadTilePairs[4];

extern TilePair gTileRunWriterHeadTilePairs[4];

extern s32 gDoorEntranceResultByTileValue[6];

extern u16 gTilePairValues[12];

extern TilePair gRowPairTailTilePairs[8];

extern DirectionValuePair gCursorStepByDirection[4];

extern DirectionTestMasks gTestMasksByDirection[4];

extern TilePair gRowTailTilePairs[8];

extern TilePair gColumnPairTailTilePairs[13];

extern TilePair gColumnTailTilePairs[13];

extern u16 gTileRunResultByKindAndSetIndex[50];

class TileMapView;

extern "C" {
u32 GetCoinCount(s32 slotIndex);
}

extern const TopSlopeProfile gTopSlopeProfiles[19];

extern const s32 gSlopeClassScales[5];

extern const SlopeAngles gSlopeAnglesByShape[19];

extern const s32 gOffsetXByTileValue[6];

extern const s32 gSlopeAccelerationScales[19][2];

extern const s32 gSlopeBrakeScales[19][2];

extern const s32 gSlopeRunScales[19][6];
