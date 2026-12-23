#pragma once

#include "types.h"
#include "model_draw_state.h"
struct MtxFx44;

extern const MtxFx43 gNoRotationMatrix;

extern "C" {}

void NopBeforeUpdateActiveEndFade(void);
void NopAfterG3xInit(void);
void ResetG3xAndSetIdentity(void);
void InitG3xTextureBanksAndMatrix(void);
void InitG3xAndG3d(u32 clearAlpha);
void SetCaptureOutputEffect(u32 effectType);
