#pragma once

#include "types.h"
#include "autoload_2/vector.h"
#include "main/file_slot.h"

struct TouchPoint;

class RibbonCharacter;

class Ribbon;

typedef void (Ribbon::*RibbonFn)();

class Ribbon {
public:
    Ribbon();
    ~Ribbon() {}
    void RefreshGridOffsets(Vector *hitPoint, Vector *hitNormal);
    void UpdateGridNormals();
    void DrawVertexGrid();
    void AdvanceHandlerFunc();
    void AdvanceAlphaFadeAndGrowScale();
    void SetAlphaFadeAndGrowHandlerFunc();
    void AdvanceAlphaFadeAndMoveGrid();
    void SetAlphaFadeHandlerFunc();
    void AdvanceApplyTargetsAndMoveGrid();
    void SetApplyTargetsAndMoveHandlerFunc();
    BOOL ApplyCrossedTargets();
    void SetupFromPoints(TouchPoint *firstPoint, TouchPoint *secondPoint);

    /* 00 */ RibbonFn mHandlerFunc;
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
    /* 334 */ s16 mTimer;
    /* 336 */ s16 mPolygonId;
    /* 338 */ u16 mAngle;
    /* 33a */ u16 mAngleStep;
    /* 33c */ u16 mCrossesRemaining;
    /* 33e */ u16 mColorIndex;
    /* 340 */ u8 mStatus;
    /* 341 */ u8 mAlpha;
    /* 342 */ u8 pad_342[0x2];
};

extern const s32 gRibbonGridWeights[16];

extern const u16 gRibbonDiffuseColors[4];

extern const u16 gRibbonAmbientColors[4];

extern const s32 gRibbonTextureCoords[16];

void DrawFallMarkers(void);

void AdvanceFallMarkers(void);

u32 AllocPaletteVramOffset(u32 size, u32 fromStart);

extern s32 gApplySmallOffsetPitchEnd;

extern s32 gApplySmallOffsetPitchCenter;

extern s32 gApplyCrossedPitchEnd;

extern s32 gApplyCrossedPitchCenter;

extern s32 gSetupSmallOffsetPitchCenter;

extern s32 gSetupCrossedPitchEnd;

extern s32 gSetupCrossedPitchCenter;

extern s32 gSetupSmallOffsetPitchEnd;
