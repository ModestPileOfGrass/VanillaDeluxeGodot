#pragma once

#include "types.h"
#include "main/frame_counter.h"
#include "render_object_resources_5.h"

struct NNSG3dResFileHeader;

extern const u32 gArchiveSlotByEntryArchiveIndex[];

BOOL TryReadTexturePaletteBase(NNSG3dResTex *texture, u32 paletteIndex, u32 *paletteBaseOut);

BOOL TryReadTextureImageParam(NNSG3dResTex *texture, u32 textureIndex, u32 *imageParamOut);

void InitG3d(void);

extern "C" {}

struct MtxFx43;

struct NNSG3dResFileHeader;

struct NNSG3dResMatData;

struct AnimationObjectEntry {
    /* 00 */ NNSG3dAnmObj *mAnimationObject;
    /* 04 */ u8 mAdded;
};


extern "C" {}

class ModelRenderBase {
public:
    ModelRenderBase();
    virtual ~ModelRenderBase();
};

class Vector;

class ModelRender : public ModelRenderBase {
public:
    ModelRender();
    virtual ~ModelRender();
    virtual void func_v2();
    virtual void DrawWithScale(Vec3 *scale);
    virtual void DrawWithMatrixAndScale(MtxFx43 *matrix, Vec3 *scale);
    virtual void DrawWithoutTransformSetup();
    BOOL InitModelRenderObject(NNSG3dResFileHeader *modelFileData, u32 modelIndex, s32 polygonId);
    void DrawRenderObject();
    void FlushGlobalState();
    void SetRenderObjectCallback(NNSG3dSbcCallBackFunc callbackFn, u8 *callbackData, u8 commandId, u32 callTiming);
    NNSG3dResMatData *GetMatData(u32 matIndex);
    NNSG3dResMat *GetMatBlock();
    s32 GetMatIndexByName(u8 *name);
    NNSG3dResDict *GetNodeDict();
    s32 GetNodeIndexByName(u8 *name);
    BOOL TryGetNodeMatrix(s32 nodeIndex, MtxFx43 *matrixOut);
    BOOL TryGetNodePosition(s32 nodeIndex, Vector *nodePosition);
    BOOL TryRestoreNodeMatrix(s32 nodeIndex);
    static void *operator new(unsigned long size);

    /* 04 */ NNSG3dRenderObj mRenderObject;
    /* 58 */ NNSG3dResMdl *mModelResource;
    /* 5c */ NNSG3dResTex *mTextureResource;
    /* 60 */ MtxFx43 mDrawMatrix;
};

class AnimationHolderBase {
public:
    AnimationHolderBase();
    virtual ~AnimationHolderBase();

    /* 04 */ NNSG3dRenderObj *mRenderObject;
    /* 08 */ NNSG3dResMdl *mModelResource;
    /* 0c */ NNSG3dResTex *mTextureResource;
    /* 10 */ NNSG3dResFileHeader *mAnimationFile;
    /* 14 */ NNSG3dAnmObj *mAnimationObject;
};

class ModelRenderAnimation : public ModelRender {
public:
    ModelRenderAnimation();
    virtual ~ModelRenderAnimation();
    virtual void DrawWithScale(Vec3 *scale);
    virtual void DrawWithMatrixAndScale(MtxFx43 *matrix, Vec3 *scale);
    virtual void DrawWithoutTransformSetup();
    BOOL TryInitModelAndAnm(NNSG3dResFileHeader *modelFile, NNSG3dResFileHeader *animationFile, u32 modelIndex,
                            s32 animationIndex, s32 polygonId);
    void StartAnimation(s32 animationIndex, s32 counterFlags, s32 animationSpeed, u16 startFrame);

    /* 90 */ FrameCounter mFrameIndexCounter;
    /* 9c */ NNSG3dResFileHeader *mAnimationFile;
    /* a0 */ NNSG3dAnmObj *mAnimationObject;
    /* a4 */ s32 mAnimationIndex;
};

struct TextureParams;

// Several owners declare the base AnimationHolderBase and cast to this class to call its methods.
class AnimationHolder : public AnimationHolderBase {
public:
    AnimationHolder();
    virtual ~AnimationHolder();
    void SetFrameIndex(s32 frame);
    void AdvanceAnimationFrame();
    void StartAnimation(s32 animationIndex, u32 counterFlags, s32 animationSpeed, u16 startFrame);
    BOOL InitAnimationObjectAndCounter(NNSG3dRenderObj *renderObject, NNSG3dResFileHeader *animationFile,
                                       s32 animationIndex, NNSG3dResTex *textureResource);
    void RemoveAnimationObject();
    void AddAnimationObject();
    BOOL TryInitAnimationByIndex(s32 animationIndex);
    void SetupAnimationAndFrame(s32 animationIndex, s32 frame);
    BOOL InitAnimationObject(NNSG3dRenderObj *renderObject, NNSG3dResFileHeader *animationFileData, s32 animationIndex,
                             NNSG3dResTex *textureResource);

    /* 18 */ s32 mAnimationIndex;
    /* 1c */ u16 mFrameCount;
    /* 20 */ FrameCounter mFrameCounter;
};

class TextureHolder {
public:
    TextureHolder();
    virtual ~TextureHolder();
    BOOL TryReadPaletteBase(u32 *paletteBaseOut, u32 paletteIndex);
    BOOL TryReadImageParam(u32 *imageParamOut, u32 textureIndex);
    BOOL LocateTexture(NNSG3dResFileHeader *textureFileData);
    TextureParams *WriteTextureParamsForRange(TextureParams *records, u32 flags, u32 index, u32 endIndex);
    u32 GetPlttBase(u32 index);
    u32 GetTexImageParam(u32 index);
    BOOL TryLocateIKaitenAmiTexture();

    /* 04 */ NNSG3dResTex *mTextureResource;
};

class ModelRenderAnimationBlend : public ModelRender {
public:
    ModelRenderAnimationBlend();
    virtual ~ModelRenderAnimationBlend();
    virtual void DrawWithScale(Vec3 *scale);
    virtual void DrawWithMatrixAndScale(MtxFx43 *matrix, Vec3 *scale);
    virtual void DrawWithoutTransformSetup();
    BOOL TryInitModelAndAnmEntries(NNSG3dResFileHeader *modelFile, NNSG3dResFileHeader *animationFile, u32 modelIndex,
                                   s32 animationIndex, s32 polygonId);
    void AddAnimationObjectEntry(AnimationObjectEntry *entry);
    void RemoveAnimationObjectEntry(AnimationObjectEntry *entry);
    void AdvanceAnimationBlend();
    void StartAnimationBlend(s32 animationIndex, s32 blendCallsMinusOne, s32 counterFlags, s32 animationSpeed,
                             u16 startFrame);

    /* 90 */ FrameCounter mFrameIndexCounter;
    /* 9c */ NNSG3dResFileHeader *mAnimationFile;
    /* a0 */ AnimationObjectEntry mAnimationEntries[2];
    /* b0 */ s32 mAnimationIndex;
    /* b4 */ s32 mPreviousAnimationIndex;
    /* b8 */ s32 mBlendRatio;
    /* bc */ s32 mBlendRatioPerCall;
    /* c0 */ s8 mCurrentEntryIndex;
    /* c1 */ s8 mPreviousEntryIndex;
};

void NopReleaseG3d(void);

NNSG3dResMdl *FindModelAndTexture(NNSG3dResFileHeader *modelFileData, u32 modelIndex, NNSG3dResTex **textureOut);

BOOL TryGetNodeMatrixFromDict(NNSG3dResDict *nodeDict, s32 nodeIndex, MtxFx43 *matrixOut);
