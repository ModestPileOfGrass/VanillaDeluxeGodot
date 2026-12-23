#pragma once

#include "types.h"

class ScreenTransition;

class Process;

extern u8 gIsRequestedObjectCreated;

extern u16 gPreviousKind;

extern u32 gRequestedKindParam;

extern u8 gIsEndFadeBitsReleased;

extern u8 gIsObjectRequestLocked;

extern u8 gCharacterShapeIndices[];

void InitTextRendering(void);

void ShutDownConnection(void);

void UpdateSleepWhileStateThenForward(u32 forwardedArgument);

Process *CreateMainLoopRequestedObject(void);

void SetupScreenTransitionAndFirstKind(void);

u8 GetShapeIndexForCharacter(s32 character);

s32 DrawShapeModelWrapper(ScreenTransition *transition, u8 shapeIndex, s32 *scaleAndLevel, s32 diffuse, s32 alpha,
                          s32 placementKind);

BOOL TryInitModelSlotsWrapper(ScreenTransition *transition);

s32 LoadShapeModelFile(void);

extern u8 gIsEndFadeBitsActionEnabled;

u8 GetShapeIndexForCharacter(s32 character);
