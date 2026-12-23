#pragma once

#include "types.h"

class BrightnessFade;
class SceneHooks;

extern u8 gIsBufferSwappedThisVBlank;
extern u8 gSubDispcntBits13to15;
extern u8 gSubDispcntFlags;
extern u8 gMainDispcntBits13to15;
extern u8 gMainDispcntFlags;
extern s16 gMainBg1ScrollX;
extern s16 gSubBg3ScrollY;
extern s16 gMainBg3ScrollY;
extern s16 gMainBg2ScrollX;
extern s16 gMainBg0ScrollY;
extern s16 gMainBg3ScrollX;
extern s16 gSubBg0ScrollX;
extern s16 gSubBg3ScrollX;
extern s16 gSubBg1ScrollX;
extern s16 gSubBg2ScrollX;
extern s16 gMainBg1ScrollY;
extern s16 gMainBg2ScrollY;
extern s16 gMainBg0ScrollX;
extern s16 gSubBg0ScrollY;
extern s16 gSubBg1ScrollY;
extern s16 gSubBg2ScrollY;
extern BrightnessFade *gActiveBrightnessFade;
extern BrightnessFade *gActiveObjectFade;
extern BrightnessFade *gActiveEndFade;
extern SceneHooks *gSceneHooks;
