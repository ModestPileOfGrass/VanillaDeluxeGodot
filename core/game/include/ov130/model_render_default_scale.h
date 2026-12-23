#pragma once

#include "types.h"
#include "main/model_render.h"
#include "main/plane_vector.h"

struct OamSourceEntry;

struct AnimationResource;

struct MtxFx43;

struct NNSG3dResTex;

struct NNSG3dResMdl;

struct NNSG3dResFileHeader;

struct NNSG3dResMatData;

class ModelRenderDefaultScaleRoot {
public:
    ModelRenderDefaultScaleRoot();
    virtual ~ModelRenderDefaultScaleRoot();
};

typedef struct FrameSequenceRow {
    /* 00 */ OamSourceEntry *mOamEntries;
    /* 04 */ s32 mFrameCount;
    /* 08 */ s32 mUnk_08;
} FrameSequenceRow;

typedef struct FrameSequenceTable {
    /* 00 */ FrameSequenceRow *mRows;
    /* 04 */ s32 mRowCount;
} FrameSequenceTable;

class FrameSequence {
public:
    FrameSequence();
    virtual ~FrameSequence();
    BOOL TryStartFirstImage();
    BOOL TryStartImage(s32 imageIndex);
    void DrawImage(s32 column, s32 row);
    void AdvanceImage();
    void SetupFromTable(FrameSequenceTable *table, s32 listIndex, u8 cycleCount, u8 isRunning, u8 isSequenceShown);

    /* 04 */ FrameSequenceRow *mRows;
    /* 08 */ OamSourceEntry *mOamEntries;
    /* 0c */ PlaneVector mScale;
    /* 18 */ s32 mRowCount;
    /* 1c */ s32 mImageIndex;
    /* 20 */ s32 mImageFrameCount;
    /* 24 */ s32 mImageShownFrames;
    /* 28 */ s32 mScreenGap;
    /* 2c */ u16 mAngle;
    /* 2e */ s8 mPaletteOverride;
    /* 2f */ s8 mPriorityOverride;
    /* 30 */ u8 mCyclesRemaining;
    /* 31 */ u8 mIsRunning;
    /* 32 */ u8 mIsShown;
    /* 33 */ u8 mIsEntryTransformKept;
    /* 34 */ s32 mListIndex;
};

class ModelRenderDefaultScale : public ModelRenderDefaultScaleRoot {
public:
    ModelRenderDefaultScale();
    virtual ~ModelRenderDefaultScale();
    virtual void NopBeforeMatrixRefresh();
    virtual void DrawWithScale(const Vec3 *scale);
    virtual void DrawWithoutTransformSetup();
    virtual void DrawWithScaleAddress(const Vec3 *scale);
    NNSG3dResMatData *GetMatData(s32 matIndex);
    void SetInitFunc(NNSG3dSbcCallBackFunc initFunc);
    void SetRenderObjectCallback(NNSG3dSbcCallBackFunc renderCallback, u8 *callbackData, u8 commandId, u32 callTiming);
    void FlushGlobalState();
    void DrawRenderObject();
    BOOL InitRenderObject(NNSG3dResFileHeader *modelFile, u32 modelIndex, s32 polygonId);

    /* 04 */ NNSG3dRenderObj mRenderObject;
    /* 58 */ NNSG3dResMdl *mModelResource;
    /* 5c */ NNSG3dResTex *mTexture;
    /* 60 */ MtxFx43 mDrawMatrix;
};

class ModelRenderDefaultScaleAnimation : public ModelRenderDefaultScale {
public:
    ModelRenderDefaultScaleAnimation();
    virtual ~ModelRenderDefaultScaleAnimation();
    virtual void DrawWithScale(const Vec3 *scale);
    virtual void DrawWithoutTransformSetup();
    virtual void DrawWithScaleAddress(const Vec3 *scale);
    void StartAnm(NNSG3dResFileHeader *animationFile, s32 animationIndex, u32 counterFlags, s32 animationSpeed,
                  u16 startFrame);
    BOOL TryInitModelAndAnm(NNSG3dResFileHeader *modelFile, NNSG3dResFileHeader *animationFile, u32 modelIndex,
                            s32 animationIndex, s32 polygonId);

    /* 90 */ FrameCounter mFrameIndexCounter;
    /* 9c */ NNSG3dAnmObj *mAnimationObject;
    /* a0 */ AnimationResource *mAnimationResource;
    /* a4 */ NNSG3dResFileHeader *mAnimationFile;
    /* a8 */ s32 mAnimationIndex;
};

class MaterialShapeModel {
public:
    MaterialShapeModel();
    virtual ~MaterialShapeModel();
    void DrawTwiceWithPolyAttr(MtxFx43 *matrix, s32 firstWord, s32 secondWord, s32 thirdWord, u8 polyAttrValue);
    void DrawMaterialShape(void *matrix, s32 sendMat, void *threeWords, s32 materialIndex, s32 shapeIndex);
    void LocateModelAndTex(NNSG3dResFileHeader *modelFile, s32 modelIndex, NNSG3dResFileHeader *textureFile);

    /* 04 */ NNSG3dResMdl *mModelResource;
    /* 08 */ NNSG3dResTex *mTexture;
};

class ModelRenderDefaultScaleBlend : public ModelRenderDefaultScale {
public:
    ModelRenderDefaultScaleBlend();
    virtual ~ModelRenderDefaultScaleBlend();
    virtual void DrawWithScale(const Vec3 *scale);
    virtual void DrawWithoutTransformSetup();
    virtual void DrawWithScaleAddress(const Vec3 *scale);
    void StartAnimationBlend(NNSG3dResFileHeader *animationFile, s32 animationIndex, s32 blendLength, s32 counterFlags,
                             s32 animationSpeed, u16 startFrame);
    void AdvanceAnimationBlend();
    void RemoveAnimationObjectEntry(AnimationObjectEntry *entry);
    void AddAnimationObjectEntry(AnimationObjectEntry *entry);
    BOOL TryInitModelAndAnmEntries(NNSG3dResFileHeader *modelFile, NNSG3dResFileHeader *animationFile, u32 modelIndex,
                                   s32 animationIndex, s32 polygonId);

    /* 90 */ FrameCounter mFrameIndexCounter;
    /* 9c */ NNSG3dResFileHeader *mAnimationFile;
    /* a0 */ AnimationResource *mAnimationResource;
    /* a4 */ AnimationResource *mPreviousAnimationResource;
    /* a8 */ AnimationObjectEntry mAnimationEntries[2];
    /* b8 */ s32 mAnimationIndex;
    /* bc */ s32 mPreviousAnimationIndex;
    /* c0 */ s32 mBlendRatio;
    /* c4 */ s32 mBlendRatioPerCall;
    /* c8 */ s8 mCurrentEntryIndex;
    /* c9 */ s8 mPreviousEntryIndex;
};

NNSG3dResMdl *FindModelAndTextureUnguarded(NNSG3dResFileHeader *modelFile, s32 modelIndex, NNSG3dResTex **outTexture);

extern const s32 gEntryCellRecordsByteSize;
extern const Vec3 gDrawWithScaleAddressDefaultScale;
extern const Vec3 gDrawWithScaleDefaultScale;
