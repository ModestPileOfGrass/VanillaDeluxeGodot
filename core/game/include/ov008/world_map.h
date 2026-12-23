#pragma once

#include "types.h"
#include "ov011/character_model.h"
#include "ov008/scripted_cursor.h"
#include "ov008/world_select_camera.h"

class WorldMap;

typedef void (WorldMap::*WorldMapFn)();

struct ProcessKindRecord;

typedef struct RevealObject {
    /* 00 */ u32 mObjectId;
    /* 04 */ u32 mUnk_04;
} RevealObject;

class WorldMapCharacterModel {
public:
    WorldMapCharacterModel();
    virtual ~WorldMapCharacterModel();
    void StartTexturePatternAnimation(s32 animationIndex);
    void StartAnimation(s32 animationIndex, s32 keepCurrentFrame);
    void AdvanceAnimationUnlessFrozen(s32 freezeFlags);
    void DrawWithMatrixAndScale(MtxFx43 *matrix, Vector *scale);
    BOOL TryInitModel(u8 characterIndex, s32 power, s32 animationIndex);

    /* 004 */ CharacterModel mModel;
    /* 3c8 */ const s8 *mBodyRow;
    /* 3cc */ s32 mAnimationIndex;
    /* 3d0 */ s32 mTexturePatternAnimationIndex;
    /* 3d4 */ u8 mCharacterIndex;
    /* 3d5 */ s8 mBodyIndex;
    /* 3d6 */ s8 mBodyRowIndex;
    /* 3d7 */ u8 pad_3d7;
};

#define WORLD_MAP_STATE_INPUT 0

#define WORLD_MAP_STATE_LEAVE_TIMER 1

#define WORLD_MAP_STATE_TRAVEL 2

#define WORLD_MAP_STATE_SCRIPTED_TRAVEL 4

#define WORLD_MAP_STATE_BUILDING_ENTRY 5

#define WORLD_MAP_STATE_NODE_OPEN 6

#define WORLD_MAP_STATE_ROAMING_MOVE 7

#define WORLD_MAP_STATE_REVEAL_PATHS 9

#define WORLD_MAP_STATE_REMOVE_KINOKO 10

#define WORLD_MAP_STATE_APPEAR_KINOKO 11

#define WORLD_MAP_STATE_SCROLL_VIEW 12

#define WORLD_MAP_STATE_APPROACH_CURSOR 13

#define WORLD_MAP_STATE_SCRIPTED_CURSOR 14

#define WORLD_MAP_STATE_SCRIPTED_TRAVEL_TIMER 15

#define WORLD_MAP_STATE_REMOVE_DRAGON 16

#define WORLD_MAP_STATE_REQUIREMENT_MESSAGE 17

#define WORLD_MAP_STATE_BRIDGE 18

#define WORLD_MAP_STATE_BLINK_FANFARE_PULSE 19

// Values of WorldMap::mStep, one set per state handler named by the prefix: SCRIPTED_TRAVEL_, BUILDING_ENTRY_,
// REVEAL_PATHS_, REMOVE_KINOKO_, APPEAR_KINOKO_, REMOVE_DRAGON_, REQUIREMENT_MESSAGE_, BRIDGE_, BLINK_FANFARE_.
#define SCRIPTED_TRAVEL_START_BUILDING_ANIMATION 0

#define SCRIPTED_TRAVEL_FOLLOW_SCRIPT_PATH 1

#define SCRIPTED_TRAVEL_DONE 2

#define BUILDING_ENTRY_UNTIL_JUMP_TIMER 0

#define BUILDING_ENTRY_JUMP_ALONG_PATH 1

#define BUILDING_ENTRY_UNTIL_END_TIMER 2

#define REVEAL_PATHS_APPROACH_CAMERA_TARGET 0

#define REVEAL_PATHS_UPDATE_REVEAL_OBJECTS 1

#define REVEAL_PATHS_UNTIL_NEW_ROAD_TIMER 2

#define REVEAL_PATHS_ADVANCE_PATH_REVEAL 3

#define REVEAL_PATHS_UNTIL_PATH_REVEAL_TIMER 4

#define REVEAL_PATHS_APPROACH_CURSOR_CAMERA 5

#define REMOVE_KINOKO_UNTIL_REMOVE_TIMER 0

#define REMOVE_KINOKO_SHRINK_BY_CURVE 1

#define REMOVE_KINOKO_UNTIL_END_TIMER 2

#define APPEAR_KINOKO_UNTIL_START_TIMER 0

#define APPEAR_KINOKO_APPROACH_KINOKO_CAMERA 1

#define APPEAR_KINOKO_UNTIL_EMITTER_TIMER 2

#define APPEAR_KINOKO_GROW_BY_CURVE 3

#define APPEAR_KINOKO_REFRESH_NODES_UNTIL_TIMER 4

#define APPEAR_KINOKO_APPROACH_CURSOR_CAMERA 5

#define APPEAR_KINOKO_UNTIL_END_TIMER 6

#define REMOVE_DRAGON_UNTIL_FLAGS_TIMER 0

#define REMOVE_DRAGON_UNTIL_CAMERA_TIMER 1

#define REMOVE_DRAGON_APPROACH_CAMERA_TARGET 2

#define REMOVE_DRAGON_PLAY_ANIMATION 3

#define REMOVE_DRAGON_UPDATE_REVEAL_OBJECTS 4

#define REMOVE_DRAGON_UNTIL_NEW_ROAD_TIMER 5

#define REMOVE_DRAGON_ADVANCE_PATH_REVEAL 6

#define REMOVE_DRAGON_UNTIL_PATH_REVEAL_TIMER 7

#define REMOVE_DRAGON_APPROACH_CURSOR_CAMERA 8

#define REQUIREMENT_MESSAGE_UNTIL_OPEN_TIMER 0

#define REQUIREMENT_MESSAGE_GROW_WINDOW 1

#define REQUIREMENT_MESSAGE_UNTIL_ANSWERED 2

#define REQUIREMENT_MESSAGE_SHRINK_WINDOW 3

#define BRIDGE_UNTIL_START_TIMER 0

#define BRIDGE_RAISE_SHAKE_UNTIL_TIMER 1

#define BRIDGE_ADVANCE_CAMERA_UNTIL_LIMIT 2

#define BRIDGE_UNTIL_BRIDGE_ANIMATION_END 3

#define BRIDGE_LOWER_SHAKE_UNTIL_TIMER 4

#define BRIDGE_PAN_CAMERA_TO_CURSOR 5

#define BRIDGE_UNTIL_END_TIMER 6

#define BLINK_FANFARE_BLINK_UNTIL_TIMER 0

#define BLINK_FANFARE_APPROACH_CAMERA_TARGET 1

#define BLINK_FANFARE_UNTIL_FANFARE_TIMER 2

#define BLINK_FANFARE_GROW_VALUE_SCALE 4

#define BLINK_FANFARE_SHRINK_VALUE_SCALE 5

#define BLINK_FANFARE_UNTIL_HOLD_TIMER 6

#define BLINK_FANFARE_APPROACH_CURSOR_CAMERA 7

struct WorldMapNodeExit;

// WorldMap: the object of process kind 0x13f; it loads the world's map, character and cursor models and runs one of
// twenty state handlers chosen by mState through gWorldMapStateEnterFuncs and gWorldMapStateAdvanceFuncs.
class WorldMap : public WorldObject {
public:
    WorldMap();
    virtual ~WorldMap();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    void DrawWindow(s32 windowScale);
    void ApplyPathAlphaAndPolygonId(NNSG3dRS *renderState);
    void UpdateRevealObjects();
    void RefreshNodePointIndices(s32 createEmitters);
    BOOL TryEnterNodeState();
    void RefreshRoamingKindAndEnableHandlers();
    BOOL TryEnterBlinkFanfareAndPulseScale();
    BOOL TryEnterScriptedTravelState();
    BOOL TryEnterRoamingMoveState();
    BOOL StartPendingMessage();
    BOOL TryEnterAppearKinokoState();
    BOOL TryEnterRemoveKinokoState();
    BOOL TryEnterRevealPathsState(s32 cameraHorizontal);
    BOOL TryEnterScriptedCursorOrTravelTimer();
    void AdvanceState();
    void SetState(s32 newState);
    void AdvanceBlinkFanfareAndPulseScale();
    void EnterBlinkFanfareAndPulseScale();
    void AdvanceBridge();
    void EnterBridge();
    void AdvanceRequirementMessage();
    void EnterRequirementMessage();
    void AdvanceRemoveDragon();
    void EnterRemoveDragon();
    void AdvanceScriptedTravelTimer();
    void EnterScriptedTravelTimer();
    void AdvanceScriptedCursor();
    void EnterScriptedCursor();
    void AdvanceApproachCursor();
    void NopEnterApproachCursor();
    void AdvanceScrollView();
    void NopEnterScrollView();
    void AdvanceAppearKinoko();
    void EnterAppearKinoko();
    void AdvanceRemoveKinoko();
    void EnterRemoveKinoko();
    BOOL AdvancePathReveal();
    void AdvanceRevealPaths();
    void EnterRevealPaths();
    void RefreshCameraTarget(s32 nodeIndex);
    void AdvanceRemoveRoaming();
    void EnterRemoveRoaming();
    void EnterRoamingMove();
    void FinishRoamingPath(s32 roamingIndex);
    void StartRoamingPath(s32 roamingIndex, WorldMapNodeExit *worldMapNodeExit);
    void AdvanceNodeOpen();
    void EnterNodeOpen();
    void AdvanceBuildingEntry();
    void EnterBuildingEntry();
    void AdvanceScriptedTravel();
    void EnterScriptedTravel();
    void StartScriptedCursorPath();
    void FinishCursorFrame();
    BOOL AdvanceCursorFrameAndEmitters(s32 emitterMask);
    void AdvanceTravel();
    void EnterTravel();
    void AdvanceLeaveTimer();
    void EnterLeaveTimer();
    void AdvanceInput();
    void EnterInput();
    void AdvanceRoamingMove();
    static WorldMapFn HandlerFor(s32 use);

    /* 120 */ WorldMapCharacterModel mCharacterModels[2];
    /* 8d0 */ RoamingModel mRoamingModels[2];
    /* c00 */ ModelRender mMapNsbmd;
    /* c90 */ ModelRender *mMapNsbmdPtr;
    /* c94 */ AnimationHolder mMapAnimation;
    /* cc0 */ AnimationHolder mMapNsbta;
    /* cec */ AnimationHolder mMapNsbtp;
    /* d18 */ ModelRender mTreeNsbmd;
    /* da8 */ AnimationHolder mTreeNsbca;
    /* dd4 */ AnimationHolder mTreeNsbtp;
    /* e00 */ ModelRenderAnimation mBuildings[4];
    /* 10a0 */ ModelRenderAnimation mBridgeNsbmdAndNsbca;
    /* 1148 */ ModelRender mMapPointNsbmd[4];
    /* 1388 */ AnimationHolder mMapPointNsbtp[4];
    /* 1438 */ ModelRender mMapDragonNsbmd[5];
    /* 1708 */ AnimationHolder mMapDragonNsbca[5];
    /* 17e4 */ AnimationHolder mMapDragonNsbtp[5];
    /* 18c0 */ ModelRender mKinokoNsbmd[5];
    /* 1b90 */ ModelRender mWindowNsbmd;
    /* 1c20 */ ModelRenderAnimation mPlayerCursorNsbmdAndMoveNsbca;
    /* 1cc8 */ ModelRenderAnimation mRoamingCursorNsbmdAndMoveNsbca[2];
    /* 1e18 */ u8 *mScriptPairPtr;
    /* 1e1c */ Vector mCursorPos;
    /* 1e2c */ Vector mRoamingPos[2];
    /* 1e4c */ Vector mRoamingOffset[2];
    /* 1e6c */ Vector mRoamingExtraOffset[2];
    /* 1e8c */ Vector mCharacterScale;
    /* 1e9c */ Rotation mUnk_1e9c;
    /* 1ea8 */ Vector mUnk_1ea8;
    /* 1eb8 */ Rotation mUnk_1eb8;
    /* 1ec4 */ Vector mScrollApproachSpeed;
    /* 1ed4 */ Vector mApproachSpeed;
    /* 1ee4 */ Vector mBuildingPos[4];
    /* 1f24 */ Vector mDragonPos[5];
    /* 1f74 */ Rotation mDragonRotation[5];
    /* 1fb0 */ Vector mKinokoPos[8];
    /* 2030 */ Vector mCurveScale;
    /* 2040 */ Vector mBridgePos;
    /* 2050 */ Vector mWindowScaleAndAlpha;
    /* 2060 */ PlaneVector mScrollIndicatorOffset;
    /* 206c */ WorldMapNodeExit *mTakenExit;
    /* 2070 */ void (WorldMap::*mStateFunc)();
    u8 ComputeRandomChoiceWrapper();
    void PickRoamingExits();
    /* 2078 */ s32 mState;
    /* 207c */ s32 mEnterPending;
    /* 2080 */ s32 mRoamingReversedOrAbsent[4];
    /* 2090 */ s32 mRoamingFrame[2];
    /* 2098 */ s32 mRoamingFramePerCall[2];
    /* 20a0 */ s32 mRoamingEndFrame[2];
    /* 20a8 */ s32 mRoamingExtraSpeedPerCall[2];
    /* 20b0 */ s32 mCursorReversed;
    /* 20b4 */ u8 pad_20b4[4];
    /* 20b8 */ s32 mCursorFrame;
    /* 20bc */ s32 mCursorEndFrame;
    /* 20c0 */ s32 mCharacterAnimationSpeed;
    /* 20c4 */ s32 mCharacterHorizontalScale;
    /* 20c8 */ s32 mAnimationFreezeFlags;
    /* 20cc */ s32 mCharacterScaleFactor;
    /* 20d0 */ s32 mPathPolygonIds[4];
    /* 20e0 */ s32 mUnk_20e0;
    /* 20e4 */ s32 mCameraDepth;
    /* 20e8 */ s32 mCameraTargetHorizontal;
    /* 20ec */ s32 mCameraTargetDepth;
    /* 20f0 */ s32 mCameraTargetVertical;
    /* 20f4 */ s32 mUnk_20f4;
    /* 20f8 */ s32 mPrevHeights[2];
    /* 2100 */ s32 mRoamingKind[2];
    /* 2108 */ s32 mPathNodeIndices[30];
    /* 2180 */ s32 mPathAlphas[30];
    /* 21f8 */ s32 mPathMaterialIndices[2];
    /* 2200 */ u8 pad_2200[4];
    /* 2204 */ s32 mDirectionHoldTimer;
    /* 2208 */ s32 mTimer;
    /* 220c */ s32 mCurveIndexOrChoice;
    /* 2210 */ s32 mUnk_2210;
    /* 2214 */ s32 mDragonIndex;
    /* 2218 */ s32 mDragonNodeIndex;
    /* 221c */ s32 mStep;
    /* 2220 */ s32 mUnk_2220;
    /* 2224 */ s32 mUnk_2224;
    /* 2228 */ s32 mObjectKinds[2];
    /* 2230 */ s32 mObjectIds[2];
    /* 2238 */ s32 mFixedObjectIds[2][3];
    /* 2250 */ s32 mOnGroundObjectIds[2];
    /* 2258 */ RevealObject mRevealObjects[2];
    /* 2268 */ s32 mRequiredCount;
    /* 226c */ s32 mScriptIndex;
    /* 2270 */ s32 mMapAnimationFileId;
    /* 2274 */ s32 mMapNsbtaFileId;
    /* 2278 */ s32 mMapNsbtpFileId;
    /* 227c */ s32 mTreeNsbmdFileId;
    /* 2280 */ s32 mTreeNsbcaFileId;
    /* 2284 */ s32 mTreeNsbtpFileId;
    /* 2288 */ s32 mTowerNsbmdFileId;
    /* 228c */ s32 mCastleNsbmdFileId;
    /* 2290 */ s16 mRoamingFacingAngle[2];
    /* 2294 */ s16 mUnk_2294[2];
    /* 2298 */ s16 mUnk_2298[2];
    /* 229c */ u16 mScrollIndicatorAngle;
    /* 229e */ u8 pad_229e[2];
    /* 22a0 */ s32 mBuildingFlags[4];
    /* 22b0 */ u8 mNodePointIndices[25];
    /* 22c9 */ u8 mDragonVisible[5];
    /* 22ce */ u8 mKinokoFlags[8];
    /* 22d6 */ u8 mIsRoamingInAir[2];
    /* 22d8 */ u8 mRoamingExitIndices[2][2];
    /* 22dc */ u8 mRoamingNextExitIndex[2];
    /* 22de */ u8 mIsRoamingMoving[2];
    /* 22e0 */ u8 mIsPathRevealPending;
    /* 22e1 */ u8 mIsKinokoRemovePending;
    /* 22e2 */ u8 mUnk_22e2;
    /* 22e3 */ u8 mHasPendingMessage;
    /* 22e4 */ u8 pad_22e4;
    /* 22e5 */ u8 mBridgeFlags;
    /* 22e6 */ u8 mDestinationNode;
    /* 22e7 */ u8 mPathRevealIndex;
    /* 22e8 */ u8 mCharacterIndex;
    /* 22e9 */ u8 mIsTiny;
    /* 22ea */ u8 mIsCharacterInAir;
    /* 22eb */ u8 mUnk_22eb;
    /* 22ec */ u8 pad_22ec[2];
    /* 22ee */ u8 mIsRequirementMet;
    /* 22ef */ u8 mUnk_22ef;
    /* 22f0 */ u8 mIsKinokoAppearPending;
    /* 22f1 */ u8 mKinokoIndex;
    /* 22f2 */ u8 mFocusNodeIndex;
    /* 22f3 */ u8 mFacingIndex;
    /* 22f4 */ u8 mIsMusicPending;
    /* 22f5 */ u8 mUnk_22f5;
    /* 22f6 */ u8 mIsTreeAnimationPaused;
    /* 22f7 */ u8 mUnk_22f7;
    /* 22f8 */ u8 mIsScriptedTravelPending;
    /* 22f9 */ u8 pad_22f9;
    /* 22fa */ u8 mIsBuildingAnimationDone;
    /* 22fb */ u8 mScrollIndicatorFlags;
};

extern WorldMapFn gWorldMapStateEnterFuncs[];

extern WorldMapFn gWorldMapStateAdvanceFuncs[];

void ApplyPathAlphaAndPolygonIdWrapper(NNSG3dRS *renderState);

extern u32 gOnGroundObjectKinds[2];

extern u32 gInAirEmitterKinds[2];

extern ProcessKindRecord gWorldMapRecord;

class Process;

struct ProcessKindRecord;

class WorldMap;

class ScriptedCursor;

typedef struct CursorFilePairParam {
    u32 pad_00 : 28;
    u32 mUnk_1c : 4;
} CursorFilePairParam;

typedef union CursorFilePairView {
    u32 mWord;
    CursorFilePairParam mFields;
} CursorFilePairView;

typedef struct CursorScriptParam {
    u32 mUnk_00 : 4;
    u32 pad_04 : 28;
} CursorScriptParam;

typedef union CursorScriptView {
    u32 mWord;
    CursorScriptParam mFields;
} CursorScriptView;

typedef struct CursorFilePair {
    /* 00 */ u32 mModelFileId;
    /* 04 */ u32 mAnimationFileId;
} CursorFilePair;


extern ProcessKindRecord gScriptedCursorRecord;

extern CursorFilePair gCursorFilePairs[2];

extern s32 gSecondAnimationIndices[2];

extern s32 gBodyAnimationIndices[2][2];

void PickRandomRoamingExit(u8 *exitIndices, s32 roamingIndex, u8 *exitTable, u8 *recordedExitNodes, s32 *roamingNodes,
                           s32 avoidOtherRoaming);

void WriteRoamingExit(u8 *exitIndices, s32 roamingIndex, s32 recordedExitIndex, u8 *exitTable, u8 *recordedExitNodes,
                      s32 *roamingNodes, s32 avoidOtherRoaming);

s32 ComputeExitTableIndex(s32 roamingIndex, s32 recordedExitIndex, s32 pairIndex);

BOOL IsNodeOfOtherRoaming(s32 node, s32 roamingIndex, s32 *roamingNodes);

Process *CreateWorldMap(void);

BOOL AcquireScriptedCursorFiles(void);

Process *CreateScriptedCursor(void);

BOOL LoadFilesAndTexPlttBase(void);

extern u32 gBuildingEmitterKinds[];

extern u32 gBridgeEmitterKinds[];

extern u32 gKinokoEmitterKinds[][3];

extern s32 gKinokoRemoveScales[];

extern s32 gCurveHorizontalValues[];

extern s32 gCurveYValues[];

extern const u8 gPathRevealAlphas[16];

extern s32 gCharacterScaleByPower[];

extern u32 gAnimationFrameSoundByWorld[];

extern u32 gExitDirectionBits[];

extern u32 gFixedObjectKinds[];

extern Vector gFixedObjectPositions[2];

extern s32 gFacingAxes[][9];

extern s32 gKinokoFileColumns[];

extern s32 gObjectKindsByWorld[8][2];

extern s32 gMapEmitterKindByWorld[];

extern const u8 *gMaterialNames[][2];

extern const u8 gBridgeBlockedNodes[8];

u8 ComputeRandomChoice(void);

BOOL IsEntryEligibleForRandomChoice(s32 currentWorldIndex, s32 worldIndex, s32 entryIndex);

BOOL IsExitEligibleForRandomChoice(s32 worldIndex, WorldMapNodeExit *worldMapNodeExit);

BOOL IsExitDestinationEligible(s32 worldIndex, WorldMapNodeExit *worldMapNodeExit);
