#pragma once

#include "types.h"
#include "main/model_render.h"

struct CapKindRow;

extern const u32 gCapModelFileIdByCharacter[];
extern const u16 gCapPaletteOffsetByRow[];
extern const CapKindRow gCapKindRows[];
extern u32 gMatTexImageParam;

BOOL LoadTwoMatTextureParams();

extern u16 gMatTexPlttBase;

BOOL LoadOneMatTextureParams();

class CapModel {
public:
    CapModel();
    virtual ~CapModel();
    BOOL TryInitModelAndAnm(u8 tableIndex);
    void StartKindAnimation(s32 kind, BOOL modelIndex, s32 unusedArgument);
    BOOL Draw(BOOL drawFlag, u32 frameIndexFixed, u32 paletteRow, u32 diffuseColor, u32 ambientColor,
              BOOL drawUntexturedPass);

    /* 04 */ ModelRender mModel;
    /* 94 */ AnimationHolderBase mAnimation;
    /* ac */ s32 mAnimationIndex;
    /* b0 */ u16 mFrameCount;
    /* b4 */ FrameCounter mFrameCounter;
    /* c0 */ u8 mTableIndex;
    /* c1 */ s8 mKind;
};

class ShellModel {
public:
    ShellModel();
    virtual ~ShellModel();
    BOOL TryInitModelRenderObject();
    BOOL Draw(BOOL drawFlag, u32 unusedArgument, u32 diffuseColor, u32 ambientColor, BOOL drawUntexturedPass);

    /* 04 */ ModelRender mModel;
};
