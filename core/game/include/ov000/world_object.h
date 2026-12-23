#pragma once

#include "types.h"

extern u8 gExecuteBlockedMask;

class QuadGrid;

class SlotPlayer;

class Vector;

class QuadGrid; class Vector;

class Rotation;

extern Vector *gStartPosition;

extern Rotation *gStartRotation;

extern s8 *gStartOwnerSlot;

extern s32 *gStartScale;

extern u8 gDrawBlockedMask;

SlotPlayer *FindNearestWrapped(s32 goalColumn, s32 goalRow, s32 *outColumn, s32 *outRow);

SlotPlayer *FindNearest(s32 goalColumn, s32 goalRow, s32 *outColumn, s32 *outRow);

void SetInitialValueInputs(Vector *position, Rotation *rotation, s32 *scale, s8 *ownerSlot);

s32 CountByRegisteredId(void *unused, s32 registeredId);
