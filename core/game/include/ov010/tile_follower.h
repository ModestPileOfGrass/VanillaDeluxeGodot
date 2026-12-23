#pragma once

#include "types.h"
#include "main/plane_vector.h"

class PlaneVector;

class TileFollower;

enum TileFollowerTile {
    TILE_FOLLOWER_TILE_DIAGONAL_RISE = 1,
    TILE_FOLLOWER_TILE_DIAGONAL_LOWER = 2,
    TILE_FOLLOWER_TILE_CORNER_BOTTOM_RIGHT = 4,
    TILE_FOLLOWER_TILE_BOTTOM_EDGE = 5,
    TILE_FOLLOWER_TILE_RIGHT_EDGE = 6,
    TILE_FOLLOWER_TILE_SHALLOW_RISE_BOTTOM = 8,
    TILE_FOLLOWER_TILE_SHALLOW_RISE_TOP = 9,
    TILE_FOLLOWER_TILE_SHALLOW_LOWER_TOP = 10,
    TILE_FOLLOWER_TILE_SHALLOW_LOWER_BOTTOM = 11,
    TILE_FOLLOWER_TILE_STEEP_RISE_RIGHT = 12,
    TILE_FOLLOWER_TILE_STEEP_RISE_LEFT = 13,
    TILE_FOLLOWER_TILE_STEEP_LOWER_RIGHT = 14,
    TILE_FOLLOWER_TILE_STEEP_LOWER_LEFT = 15,
    TILE_FOLLOWER_TILE_CENTER_ORBIT = 16,
    TILE_FOLLOWER_TILE_SMALL_ORBIT_BOTTOM_RIGHT = 17,
    TILE_FOLLOWER_TILE_SMALL_ORBIT_BOTTOM_LEFT = 18,
    TILE_FOLLOWER_TILE_SMALL_ORBIT_TOP_RIGHT = 19,
    TILE_FOLLOWER_TILE_SMALL_ORBIT_TOP_LEFT = 20,
    TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_RIGHT = 21,
    TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_RIGHT_MINUS_X = 22,
    TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_LEFT = 23,
    TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_LEFT_MINUS_X = 24,
    TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_RIGHT_PLUS_Y = 25,
    TILE_FOLLOWER_TILE_LARGE_ORBIT_BOTTOM_LEFT_MINUS_X_PLUS_Y = 26,
    TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_RIGHT = 27,
    TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_LEFT_MINUS_X = 28,
    TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_RIGHT_PLUS_Y = 29,
    TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_RIGHT_MINUS_X_PLUS_Y = 30,
    TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_LEFT_PLUS_Y = 31,
    TILE_FOLLOWER_TILE_LARGE_ORBIT_TOP_LEFT_MINUS_X_PLUS_Y = 32,
};

typedef void (TileFollower::*TileFollowerHandlerFn)();

class TileFollower {
public:
    void StartOnLeftTileOrFall();
    s32 SetSpeedWithDirection(s32 speed);
    void SetPos(PlaneVector *pos);
    void AdvanceTileCenterOrbit();
    void AdvanceSteepLowerLeft();
    void AdvanceSteepLowerRight();
    void AdvanceSteepRiseLeft();
    void AdvanceSteepRiseRight();
    void AdvanceShallowLowerBottom();
    void AdvanceShallowLowerTop();
    void AdvanceShallowRiseTop();
    void AdvanceShallowRiseBottom();
    void AdvanceRightEdge();
    void AdvanceBottomEdge();
    void AdvanceCornerBottomEdge();
    void AdvanceCornerRightEdge();
    void AdvanceDiagonalLower();
    void AdvanceDiagonalRise();
    void SetBlockOffset(PlaneVector *offset, u32 index);
    PlaneVector GetPos();
    void AdvanceUnlessStopped();
    void InitAtPosWithSpeed(PlaneVector *pos, s32 speed, u8 noReverse);
    void AdvanceLargeOrbitTopLeft();
    void AdvanceLargeOrbitTopRight();
    void AdvanceLargeOrbitBottomRight();
    void AdvanceLargeOrbitBottomLeft();
    void AdvanceSmallOrbitTopLeft();
    void AdvanceSmallOrbitTopRight();
    void AdvanceSmallOrbitBottomLeft();
    void AdvanceSmallOrbitBottomRight();
    void RaiseOneAndStartRiseThenLower();
    void AdvanceOrbitTopLeft(s32 radius, s32 angleFactor);
    void AdvanceOrbitTopRight(s32 radius, s32 angleFactor);
    void AdvanceOrbitBottomRight(s32 radius, s32 angleFactor);
    void AdvanceOrbitBottomLeft(s32 radius, s32 angleFactor);
    void StartLowerThenRiseSegment();
    void StartLowerThenRiseSegmentLeft();
    void StartRiseThenLowerSegment();
    void StartRiseThenLowerSegmentLeft();
    BOOL StartLowerSegmentIfTileMatches();
    BOOL StartRiseSegmentIfTileMatches();
    void AdvanceFall();
    void NopHandler();
    void StartLargeOrbitTopLeft();
    void StartLargeOrbitTopRight();
    void StartLargeOrbitBottomRight();
    void StartLargeOrbitBottomLeft();
    void StartSmallOrbitTopLeft();
    void StartSmallOrbitTopRight();
    void StartSmallOrbitBottomLeft();
    void StartSmallOrbitBottomRight();
    void StartTileCenterOrbit();
    void StartSteepLowerLeft();
    void StartSteepLowerRight();
    void StartSteepRiseLeft();
    void StartSteepRiseRight();
    void StartShallowLowerBottom();
    void StartShallowLowerTop();
    void StartShallowRiseTop();
    void StartShallowRiseBottom();
    void StartRightEdge();
    void StartBottomEdge();
    void StartCornerBottomEdge();
    void StartCornerRightEdge();
    void StartDiagonalLower();
    void StartDiagonalRise();
    void StartFall();
    void SetNopHandlerFunc();
    void StartOnCrossedTile();
    BOOL TryStartLargeOrbitTopLeft(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartLargeOrbitTopRight(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartLargeOrbitBottomRight(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartLargeOrbitBottomLeft(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartSmallOrbitTopLeft(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartSmallOrbitTopRight(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartSmallOrbitBottomLeft(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartSmallOrbitBottomRight(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartTileCenterOrbit(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartSteepLowerLeft(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartSteepLowerRight(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartSteepRiseLeft(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartSteepRiseRight(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartShallowLowerBottom(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartShallowLowerTop(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartShallowRiseTop(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartShallowRiseBottom(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartRightEdge(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartBottomEdge(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartCornerRightEdge(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartCornerBottomEdge(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartDiagonalLower(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryStartDiagonalRise(PlaneVector *tilePos, PlaneVector *prevPos, PlaneVector *pos);
    BOOL DoesMotionCrossCircle(s32 radiusSquared, PlaneVector *prevPos, PlaneVector *pos);
    BOOL TryGetCrossingYAtZeroX(s32 limit, PlaneVector *prevPos, PlaneVector *pos, s32 *crossingY);
    BOOL TryReverseOnBlock();
    void ClearBlockOffsets();
    void ReverseSpeed();
    BOOL TryGetCrossingOnSlopeLine(s32 lineSlope, s32 xLimit, PlaneVector *prevPos, PlaneVector *pos,
                                   PlaneVector *outPoint);

    /* 00 */ PlaneVector mBlockOffsets[3];
    /* 24 */ TileFollowerHandlerFn mHandlerFunc;
    /* 2c */ PlaneVector mVelocity;
    /* 38 */ PlaneVector mPos;
    /* 44 */ PlaneVector mPrevPos;
    /* 50 */ PlaneVector mOrbitTilePos;
    /* 5c */ PlaneVector mOrbitCenter;
    /* 68 */ s32 mSpeed;
    /* 6c */ u16 mAngle;
    /* 6e */ u8 mHandlerKind;
    /* 6f */ u8 mBlockedFlags;
    /* 70 */ u8 mStopped;
    /* 71 */ u8 mReversed;
    /* 72 */ u8 mNoReverseOnBlock;
    /* 73 */ u8 pad_73;
};
