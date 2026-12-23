#pragma once

#include "types.h"

void LoadCourseTablesAndPathsIfLinked(void);
void InitKindModelsInPool(void);

void ApplyRectLighting(u32 rectId);
void ResetZoom(s32 zoom);
void StartZoomChange(s32 target, s32 frameCount, u8 slot, u8 useClamp);
void ClearShakesWrapper2(void);
u32 ComputeCreateArgument(u32 state, u32 variantFlag, u32 highFlag);
