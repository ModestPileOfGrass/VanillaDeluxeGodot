#pragma once

#include "types.h"
#include "main/screen_oam.h"

class BrightnessFade : public VirtualRoot {
public:
    BrightnessFade();
    virtual ~BrightnessFade();
    virtual void UpdateFade();
    virtual s32 StartFadeIn(s32 stepDivisor, s32 unusedArgument);
    virtual s32 StartFadeOut(s32 stepDivisor, s32 unusedArgument);
    virtual BOOL IsFadeClear();
    virtual BOOL IsFaded();
    virtual BOOL IsFading();
    virtual void SetFaded();
    virtual void SetFadeClear();
    void AdvanceFadeLevel();

    /* 04 */ s32 mFadeLevel;
    /* 08 */ s32 mFadeLevelPerFrame;
};

extern u16 gBrightnessFadeBgPlttEntry;
