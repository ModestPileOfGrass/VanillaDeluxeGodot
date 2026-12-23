#pragma once

#include "types.h"

class Collider;

extern BOOL (*gOverlapFuncTable[])(Collider *, Collider *);

class Collider;

extern Collider *gColliderTail;

extern Collider *gColliderHead;

extern BOOL (*gOverlapFuncs[])(Collider *, Collider *);

void InitOverlapFuncs(s32 wrapLevel);

BOOL DoesYSlopeOverlapBox(Collider *slope, Collider *box);

BOOL DoesBoxOverlapYSlope(Collider *box, Collider *slope);

s32 ClassifyLineXAtY(s32 startX, s32 startY, s32 endX, s32 endY, s32 pointX, s32 pointY);

BOOL IsDescendingSpanWithinSpan(s32 firstStart, s32 firstEnd, s32 secondStart, s32 secondEnd);

BOOL DoesXSlopeOverlapBox(Collider *slope, Collider *box);

BOOL DoesBoxOverlapXSlope(Collider *box, Collider *slope);

s32 ClassifyLineYAtX(s32 startX, s32 startY, s32 endX, s32 endY, s32 pointX, s32 pointY);

BOOL IsSpanWithinSpan(s32 firstStart, s32 firstEnd, s32 secondStart, s32 secondEnd);

BOOL IsCenterDistanceWithinSizes(Collider *first, Collider *second);

void InitColliderList(void);
