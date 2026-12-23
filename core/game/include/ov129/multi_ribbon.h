#pragma once

#include "types.h"
#include "autoload_2/vector.h"
#include "main/file_slot.h"

class Vector;

class MultiRibbon;

#define MULTI_RIBBON_STATUS_FREE 0

#define MULTI_RIBBON_STATUS_NO_CROSSING 1

#define MULTI_RIBBON_STATUS_CROSSING_APPLIED 3

typedef void (MultiRibbon::*MultiRibbonFn)();

extern MultiRibbon *gMultiRibbonSlots[];
extern s32 gMultiRibbonApplySmallPitchEnd;
extern s32 gMultiRibbonApplySmallPitchCenter;
extern s32 gMultiRibbonApplyCrossedPitchEnd;
extern s32 gMultiRibbonApplyCrossedPitchCenter;
extern s32 gMultiRibbonSetupCrossedPitchCenter;
extern s32 gMultiRibbonSetupSmallPitchCenter;
extern s32 gMultiRibbonSetupSmallPitchEnd;
extern s32 gMultiRibbonSetupCrossedPitchEnd;

struct TouchPoint;

// MultiRibbon: a 4x4 grid of vertices between two touch points; a target that crosses its line is written a contact
// kind, and once the crossing is used up or the timer runs out the slot fades and frees itself.
class MultiRibbon {
public:
    MultiRibbon();
    ~MultiRibbon();
    void RefreshGridOffsets(Vector *hitPoint, Vector *hitVector);
    void UpdateGridNormals();
    void DrawVertexGrid();
    void AdvanceHandlerFunc();
    void AdvanceAlphaFadeAndGrowScale();
    void SetAlphaFadeAndGrowHandlerFunc();
    void AdvanceAlphaFadeAndMoveGrid();
    void SetAlphaFadeHandlerFunc();
    void SetApplyTargetsAndMoveHandlerFunc();
    void AdvanceApplyTargetsAndMoveGrid();
    BOOL ApplyCrossedTargets();
    void SetupFromPoints(TouchPoint *firstPoint, TouchPoint *secondPoint, s32 isMirrored);

    /* 00 */ MultiRibbonFn mHandlerFunc;
    /* 08 */ Vector mCenter;
    /* 18 */ Vector mCrossDirection;
    /* 28 */ Vector mDirection;
    /* 38 */ Vector mScale;
    /* 48 */ Vector mCrossedPos;
    /* 58 */ Vector mCrossedVelocity;
    /* 68 */ TouchPoint mFirstPoint;
    /* 6c */ TouchPoint mSecondPoint;
    /* 70 */ s32 mHalfLength;
    /* 74 */ Vec3 mGridPoints[16];
    /* 134 */ Vec3 mInitialGridPoints[16];
    /* 1f4 */ Vec3 mGridNormals[16];
    /* 2b4 */ s32 mGridOffsets[16];
    /* 2f4 */ u32 mGridPackedNormals[16];
// MultiRibbon.mIsMirrored: TRUE when the allocator's flag was set (the points were mirrored); it picks the
// live count, the sign of the light vector's y and the contact kind tests.
    /* 334 */ s32 mIsMirrored;
    /* 338 */ s16 mTimer;
    /* 33a */ s16 mPolygonId;
    /* 33c */ u16 mAngle;
    /* 33e */ u16 mAngleStep;
    /* 340 */ u16 mCrossesRemaining;
    /* 342 */ u16 mColorIndex;
// MultiRibbon.mStatus: 0 slot free, 1 setup found no crossing, 3 a crossing was applied.
    /* 344 */ u8 mStatus;
// MultiRibbon.mDoubledAlpha: twice the polygon alpha; set to 62, stepped toward 1, stored shifted right by 1 into
// the alpha bits.
    /* 345 */ u8 mDoubledAlpha;
};

class MultiRibbon;

extern u16 gMultiRibbonTextureImage[512];
extern u16 gMultiRibbonTexPlttColors[16];

#define TOKEN_DIRECTION_MINUS_X_MINUS_Y 0

#define TOKEN_DIRECTION_MINUS_Y 1

#define TOKEN_DIRECTION_PLUS_X_MINUS_Y 2

#define TOKEN_DIRECTION_MINUS_X 3

#define TOKEN_DIRECTION_PLUS_X 4

#define TOKEN_DIRECTION_MINUS_X_PLUS_Y 5

#define TOKEN_DIRECTION_PLUS_Y 6

#define TOKEN_DIRECTION_PLUS_X_PLUS_Y 7

#define TOKEN_SCENE_STATE_SETUP_THEN_MOVE_TOKENS 0

#define TOKEN_SCENE_STATE_MOVE_AND_DRAW_BRIDGES 1

#define TOKEN_SCENE_STATE_END_TIMER 2

#define TOKEN_SCENE_STATE_COUNT_DOWN_AFTER_END 3

void DrawMultiRibbons(void);
void AdvanceMultiRibbons(void);
void ClearMultiRibbonStatusesAndCounts(s32 i);
void InitMultiRibbons(MultiRibbon *slots, s32 count);

MultiRibbon *TryAllocMultiRibbonFromPoints(TouchPoint *firstPoint, TouchPoint *secondPoint, s32 isMirrored);

class MultiRibbonCharacter;

extern const s32 gMultiRibbonGridWeights[16];
extern const u16 gMultiRibbonDiffuseColors[];
extern const u16 gMultiRibbonAmbientColors[];
extern const u32 gMultiRibbonTextureCoords[];
extern s32 gMultiRibbonSlotCount;
extern s32 gMultiUnmirroredRibbonCount;
extern s32 gMultiMirroredRibbonCount;
extern u32 gMultiRibbonTextureOffset;
extern u32 gMultiRibbonTexPlttOffset;
extern MultiRibbonCharacter *gMultiRibbonTargets[5];
