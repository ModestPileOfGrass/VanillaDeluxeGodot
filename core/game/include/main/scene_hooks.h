#pragma once

#include "types.h"

class SceneHooks {
public:
    virtual s32 TryContinueFrameStart();
    virtual s32 UpdateBeforeGeometryFlush();
    virtual s32 TryContinueVBlankWrite();
    virtual s32 UpdateOnVBlank();
};

extern u8 gIsG3xEnabled;

void InitDisplayAndG3x(void);
void UpdateSceneHooksBeforeFlush(void);
void ResetFrameAndUpdateFades(void);
void WriteVBlankRegisters(void);
void UpdateSceneHooksOnVBlank(void);
void FlushAndSwapBuffersIfEnabled(void);
void FlushAndEnableG3x(void);
void FlushAndDisableG3x(void);
void SetMainBg0Scroll(u32 horizontal, u32 vertical);
void SetMainBg1Scroll(u32 horizontal, u32 vertical);
void SetMainBg2Scroll(u32 horizontal, u32 vertical);
void SetMainBg3Scroll(u32 horizontal, u32 vertical);
void SetSubBg0Scroll(u32 horizontal, u32 vertical);
void SetSubBg1Scroll(u32 horizontal, u32 vertical);
void SetSubBg2Scroll(u32 horizontal, u32 vertical);
void SetSubBg3Scroll(u32 horizontal, u32 vertical);
void UpdateActiveObjectFade(void);
void UpdateActiveBrightnessFade(void);
void UpdateActiveEndFade(void);
