#pragma once

#include "types.h"
#include "main/plane_vector.h"

struct OamSourceEntry;
class PlaneVector;

class FallMarker {
public:
    void DrawImage();
    void AdvanceSwayAndRise();
    void ClearActive();
    FallMarker() {}

    /* 00 */ PlaneVector mPos;
    /* 0c */ PlaneVector mVelocity;
    /* 18 */ s32 mSwayAmplitude;
    /* 1c */ s32 mSwayAmplitudeFactor;
    /* 20 */ s16 mIsActive;
    /* 22 */ s16 mImageIndex;
    /* 24 */ s16 mSwayAngle;
    /* 26 */ s16 mTimer;
};

extern FallMarker gFallMarkers[3];

void DrawFallMarkers();
void AdvanceFallMarkers();
void ResetFallMarkers(s32 fallOutCount, OamSourceEntry **imageTable);
void AddFallMarker(s32 screenColumn, s32 screenRow);

extern s32 gFallOutCount;
extern OamSourceEntry **gFallMarkerImages;
