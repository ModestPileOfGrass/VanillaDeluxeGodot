#pragma once

#include "types.h"
#include "ov011/cap_model.h"

class ModelRender;
struct AnimationResource;

extern u32 gBodyMatTexImageParamIndices[][2];
extern u32 gPartMatTexImageParamIndexBases[][2][4];
extern const u16 gBodyTexPlttBaseOffsets[];
extern const u16 gPartTexPlttBaseOffsets[];
extern const u32 gPartNoFlagsTexPlttBaseIndices[][2];
extern const u32 gBodyTexPlttBaseIndices[][2];
extern const u32 gPartHighTexPlttBaseIndices[][2];

struct CapKindRow {
    /* 00 */ u32 mAnimationIndices[2][2];
    /* 10 */ u32 mCounterFlags;
    /* 14 */ s32 mSpeedPerCall;
    /* 18 */ u16 mStartFrame;
    /* 1a */ u8 pad_1a[2];
};

extern const u32 gBodyModelIndexBySet[];
extern const u32 gBodyModelFileIdByCharacter[];
extern const u32 gPartModelIndexByCharacterSet[][2];
extern const u32 gPartModelFileIdByCharacter[][4];
extern u16 gMatTexPlttBases[];
extern u32 gMatTexImageParams[];

struct CharacterModelSet {
    /* 00 */ ModelRender *mBodyModel;
    /* 04 */ ModelRender *mPartModels[4];
};

// Values of CharacterModel.mPartIndex.
#define CHARACTER_MODEL_PART_NO_FLAGS 0

#define CHARACTER_MODEL_PART_LOW_OR_CAP 1

#define CHARACTER_MODEL_PART_HIGH 2

#define CHARACTER_MODEL_PART_LOW_OR_CAP_AND_HIGH 3

class CharacterModel {
public:
    CharacterModel();
    virtual ~CharacterModel();
    BOOL TryInitModels(u8 characterIndex, u32 animationFileId);
    BOOL TryInitBodyModelsAndAnimation(u32 animationFileId);
    BOOL TryInitPartModels();
    void SetRenderCallback(NNSG3dSbcCallBackFunc renderCallback);
    void SetRenderUserData(void *userData);
    void Draw(MtxFx43 *matrix, Vector *scale, u32 paletteRow, BOOL drawFlag, u32 diffuseColor, u32 ambientColor,
              BOOL drawUntexturedPass);
    void SetBodyPolygonModeTwo(ModelRender *modelRender);
    void SetPartPolygonModeTwo(ModelRender *modelRender);
    void SetBodyPolygonModeZero(ModelRender *modelRender);
    void SetPartPolygonModeZero(ModelRender *modelRender);
    void ApplyMaterialTextureIds();
    void StartBodyAnimation(AnimationResource *animation, s32 blendFrames, u32 counterFlags, s32 speed, u16 startFrame);
    void MoveAnimationObjects(s32 sourceIndex, s32 targetIndex);
    void StartPartAnimation(AnimationResource *animation, u32 counterFlags, s32 speed, u16 startFrame);
    void UpdateAnimations();
    BOOL IsAnimationAtEnd();
    void SetAnimationFrameIndex(s32 frameIndex);
    u16 GetAnimationFrameIndex();
    s32 GetAnimationFrameIndexFixed();
    u32 GetAnimationFrameCount();
    void SetAnimationSpeed(s32 speed);
    s32 GetAnimationSpeed();
    BOOL DoesAnimationStepPassFrame(s32 frameIndex);
    void StartOverlayAnimation(AnimationResource *animation, u32 counterFlags, s32 speed, u16 startFrame);
    void EnableOverlayFromIndex(s32 firstMapIndex);
    void EnableOverlayForBones(s32 first, s32 last);  // PORT: coop
    void DisableOverlay();
    void UpdateOverlayFrame();
    void RefreshNodeMatrices();

    /* 004 */ AnimationResource *mBodyAnimation;
    /* 008 */ AnimationResource *mPrevBodyAnimation;
    /* 00c */ AnimationResource *mOverlayAnimation;
    /* 010 */ NNSG3dAnmObj *mBodyAnimationObjects[2];
    /* 018 */ NNSG3dAnmObj *mOverlayAnimationObject;
    /* 01c */ u16 *mSavedMapData;
    /* 020 */ AnimationResource *mPartAnimation;
    /* 024 */ NNSG3dAnmObj *mPartAnimationObject;
    /* 028 */ FrameCounter mBodyFrameCounter;
    /* 034 */ FrameCounter mOverlayFrameCounter;
    /* 040 */ CharacterModelSet mModelSets[2];
    /* 068 */ FrameCounter mPartFrameCounter;
    /* 074 */ CapModel mCapModel;
    /* 138 */ ShellModel mShellModel;
    /* 1cc */ MtxFx43 mNodeMatrices[10];
    /* 3ac */ s32 mBlendRatio;
    /* 3b0 */ s32 mBlendRatioPerCall;
    /* 3b4 */ s32 mCurrentAnimationIndex;
    /* 3b8 */ s32 mOverlayFirstMapIndex;
    /* 3bc */ s32 mIsOverlayOn;
    /* 3c0 */ u8 mCharacterIndex;
    /* 3c1 */ s8 mBodyIndex;
    /* 3c2 */ s8 mPartIndex;
    /* 3c3 */ u8 mDrawFlags;
};
