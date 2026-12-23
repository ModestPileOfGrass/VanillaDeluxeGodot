#pragma once

#include "types.h"
#include "ov130/model_render_default_scale.h"
#include "main/file_slot.h"
#include "model_draw_state.h"
#include "ov130/animation_file.h"
#include "ov127/common.h"

extern "C" void MTX_RotX33_(MtxFx33 *a, s32 b, s32 c);

class Camera {
public:
    Camera();
    void ProjectToScreen(Vec3 *worldPos, s16 *screenPos);
    void ProjectToScreenInts(Vec3 *worldPos, s32 *screenColumn, s32 *screenRow);
    void RefreshMatrices();
    void ResetView();
    void ResetFallingPartsView();

    /* 00 */ MtxFx43 mViewMatrix;
    /* 30 */ u8 pad_30[0x30];
    /* 60 */ MtxFx44 mProjectionMatrix;
    /* a0 */ Vec3 mCamTarget;
    /* ac */ Vec3 mCamPos;
    /* b8 */ Vec3 mCamUp;
    /* c4 */ s16 mFovAngle;
};

class ShadowModel : public MaterialShapeModel {
public:
    ShadowModel() {}
    virtual ~ShadowModel() {}
};

typedef struct WalkPath {
    /* 00 */ s32 mPointCount;
    /* 04 */ Vec3 *mPoints;
} WalkPath;

class PathModel;

typedef void (PathModel::*PathModelFn)();

struct NNSG3dRS;

class PathModel {
public:
    PathModel();
    ~PathModel();
    void AdvanceTimerThenStartPath();
    void StartPause();
    void AdvanceAlongPath();
    void StartNextPath();
    void RefreshModelMatrix();
    void DrawShadow();
    void RefreshMatrixAndDrawModel();
    void AdvanceHandlerAndFacing();
    void LoadModelsAndStart();
    void ApplyJointTilt(NNSG3dRS *renderState);

    /* 00 */ ModelFile mKinoDModelFile;
    /* 08 */ ModelFile mShadowCylinderModelFile;
    /* 10 */ ReferenceCountedFileById mKinoWaitFile;
    /* 18 */ ReferenceCountedFileById mKinoWalkFile;
    /* 20 */ ModelRenderDefaultScaleBlend mModel;
    /* ec */ ShadowModel mShadow;
    /* f8 */ WalkPath *mPath;
    /* fc */ PathModelFn mHandlerFunc;
    /* 104 */ Vector mUnk_104;
    /* 114 */ Vector mPos;
    /* 124 */ Vector mDirection;
    /* 134 */ s32 mPointIndex;
    /* 138 */ s32 mPathIndex;
    /* 13c */ Rotation mRotation;
    /* 148 */ s16 mTargetAngle;
    /* 14a */ u16 mTiltAngle;
    /* 14c */ s16 mTimer;
    /* 14e */ u8 pad_14e[0x2];
    /* 150 */ s32 mIsFacingPoint;
};

extern WalkPath gPaths[4];

extern Vec3 gPath3Points[];

extern Vec3 gPath2Points[];

extern Vec3 gPath0Points[];

extern Vec3 gPath1Points[];

extern const Vec3 gFacingPoint;

struct NNSG3dResFileHeader;

class Dealer;

typedef void (Dealer::*DealerFn)();

#define DEALER_MODE_DEAL_END 0

#define DEALER_MODE_READY_WAIT 1

#define DEALER_MODE_DEAL_END_SECOND 2

class Dealer {
public:
    Dealer();
    ~Dealer();
    void SetIdentityMatrices();
    void AdvanceWin();
    void StartWin();
    void AdvanceFail();
    void StartFail();
    BOOL IsDealing();
    void AdvanceDealCycles();
    void StartDealCycles(s16 dealCycles, s16 *dealtCountPtr);
    void AdvanceDealSequence();
    void StartDeal(s16 dealCycles, s16 *dealtCountPtr);
    void AdvanceShuffleThenDeal();
    void StartShuffleThenDeal(s32 unusedValue, s16 dealCycles, s16 *dealtCountPtr);
    BOOL IsReadyInWaitFilePose();
    BOOL IsReady();
    void NopHandler();
    void EnterReadyState();
    void DrawModelsWithLights();
    void AdvanceHandlerLightsAndPathModel();
    BOOL LoadModelsAndStart();
    void HideNodesNotInMask(NNSG3dRS *renderState);

    /* 00 */ DealerFn mHandlerFunc;
    /* 08 */ Vector mUnk_08;
    /* 18 */ Rotation mUnk_18;
    /* 24 */ s16 mMode;
    /* 26 */ u8 pad_26[0x2];
    /* 28 */ ModelRenderDefaultScaleBlend mCharacterModel;
    /* f4 */ ModelRenderDefaultScale mBoardModel;
    /* 184 */ PathModel mPathModel;
    /* 2d8 */ s16 *mDealtCountPtr;
    /* 2dc */ s16 mCyclesRemaining;
    /* 2de */ s16 mNotifyAtCyclesRemaining;
    /* 2e0 */ s16 mShuffleStartCount;
    /* 2e2 */ s16 mDealCyclesRemaining;
    /* 2e4 */ s16 mLightTimer;
    /* 2e6 */ s16 mLightPattern;
    /* 2e8 */ s16 mLightAngle;
    /* 2ea */ s16 mUnk_2ea;
    /* 2ec */ ModelFile mLuigiDModelFile;
    /* 2f4 */ ModelFile mCasinoBackModelFile;
    /* 2fc */ ReferenceCountedFileById mLuigiDWaitFile;
    /* 304 */ ReferenceCountedFileById mLuigiDShuffleStartFile;
    /* 30c */ ReferenceCountedFileById mLuigiDShuffleFile;
    /* 314 */ ReferenceCountedFileById mLuigiDDealStartFile;
    /* 31c */ ReferenceCountedFileById mLuigiDDealFile;
    /* 324 */ ReferenceCountedFileById mLuigiDDealEndFile;
    /* 32c */ ReferenceCountedFileById mLuigiDDealEnd2File;
    /* 334 */ ReferenceCountedFileById mLuigiDDealWaitFile;
    /* 33c */ ReferenceCountedFileById mLuigiDWinStartFile;
    /* 344 */ ReferenceCountedFileById mLuigiDWinFile;
    /* 34c */ ReferenceCountedFileById mLuigiDWinEndFile;
    /* 354 */ ReferenceCountedFileById mLuigiDLoseFile;
    /* 35c */ NNSG3dResFileHeader *mCharacterModelHeader;
    /* 360 */ NNSG3dResFileHeader *mBoardModelHeader;
    /* 364 */ s32 mIsShuffleSoundStarted;
    /* 368 */ s32 mIsDealEndSoundStarted;
    /* 36c */ s32 mVisibleNodeMask;
};

extern const MtxFx43 gIdentityMatrix;

void ApplyJointTiltCallback(NNSG3dRS *renderState);

void HideNodesNotInMaskCallback(NNSG3dRS *renderState);

extern const s16 gLightPatternFrameCounts[];

extern const char gBoardMaterialName[];

extern const char gLightMaterialName[];

extern const char gSlotMaterialName[];

extern const char gDrawBoardMaterialName[];

extern const char gDrawLightMaterialName[];

extern const char gDrawSlotMaterialName[];
