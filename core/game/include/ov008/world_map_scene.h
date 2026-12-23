#pragma once

#include "types.h"
#include "main/emitter_managers.h"

class Vector;

struct LayoutEntry;

struct OamSourceEntry;

struct ProcessKind;

struct WorldMapPath;

struct WorldMapNodePosition;

struct WorldMapPathPosition;

struct WorldMapNodeRevealPosition;

struct WorldMapNode;

struct WorldMapNodeExit;

extern ProcessKind gWorldMapSceneRecord;
extern s32 gButtonComboLetterX;
extern s32 gButtonComboLetterL;
extern s32 gButtonComboLetterY;
extern s32 gButtonComboLetterR;
extern u8 gWorld5RoamingEntries[2][2];
extern u8 gWorld6RoamingEntries[2][2];
extern u8 gWorld8RoamingEntries[2][2];
extern WorldMapNodeExit gWorld3Node6Exits[1];
extern u8 gWorld2RoamingEntries[2][2];
extern u8 gWorld4RoamingEntries[2][2];
extern u8 gWorld3RoamingEntries[2][2];
extern u8 gWorld1RoamingEntries[2][2];
extern u8 gWorld7RoamingEntries[2][2];
extern u8 gWorld3ScriptPair2[8];
extern u8 gWorld5ScriptPair2[8];
extern u8 gWorld1ScriptPair2[8];
extern u8 gWorld8ScriptPair4[8];
extern u8 gWorld4ScriptPair2[8];
extern u8 gWorld6ScriptPair2[8];
extern u8 gWorld2ScriptPair2[8];
extern u8 gWorld7ScriptPair2[8];
extern WorldMapNodeExit gWorld3Node16Exits[2];
extern WorldMapNodeExit gWorld4Node0Exits[2];
extern WorldMapNodeExit gWorld1Node8Exits[2];
extern WorldMapNodeExit gWorld5Node21Exits[2];
extern WorldMapNodeExit gWorld1Node9Exits[2];
extern WorldMapNodeExit gWorld4Node17Exits[2];
extern WorldMapNodeExit gWorld6Node15Exits[2];
extern WorldMapNodeExit gWorld5Node0Exits[2];
extern WorldMapNodeExit gWorld8Node12Exits[2];
extern WorldMapNodeExit gWorld7Node13Exits[2];
extern WorldMapNodeExit gWorld8Node17Exits[2];
extern WorldMapNodeExit gWorld8Node18Exits[2];
extern WorldMapNodeExit gWorld8Node15Exits[2];
extern u8 gWorld8ScriptPair3[8];
extern WorldMapNodeExit gWorld8Node16Exits[2];
extern WorldMapNodeExit gWorld5Node14Exits[2];
extern WorldMapNodeExit gWorld4Node15Exits[2];
extern WorldMapNodeExit gWorld5Node22Exits[2];
extern WorldMapNodeExit gWorld6Node17Exits[2];
extern WorldMapNodeExit gWorld1Node11Exits[2];
extern WorldMapNodeExit gWorld6Node0Exits[2];
extern WorldMapNodeExit gWorld3Node0Exits[2];
extern WorldMapNodeExit gWorld1Node13Exits[2];
extern WorldMapNodeExit gWorld3Node17Exits[2];
extern WorldMapNodeExit gWorld4Node12Exits[2];
extern WorldMapNodeExit gWorld8Node0Exits[2];
extern WorldMapNodeExit gWorld4Node11Exits[2];
extern WorldMapNodeExit gWorld8Node13Exits[2];
extern WorldMapNodeExit gWorld6Node12Exits[2];
extern WorldMapNodeExit gWorld1Node0Exits[2];
extern WorldMapNodeExit gWorld6Node16Exits[2];
extern WorldMapNodeExit gWorld8Node14Exits[2];
extern WorldMapNodeExit gWorld1Node7Exits[2];
extern WorldMapNodeExit gWorld2Node17Exits[2];
extern WorldMapNodeExit gWorld7Node0Exits[2];
extern WorldMapNodeExit gWorld6Node14Exits[2];
extern WorldMapNodeExit gWorld3Node12Exits[2];
extern WorldMapNodeExit gWorld2Node11Exits[2];
extern WorldMapNodeExit gWorld7Node12Exits[2];
extern WorldMapNodeExit gWorld6Node20Exits[2];
extern WorldMapNodeExit gWorld2Node13Exits[2];
extern WorldMapNodeExit gWorld6Node18Exits[2];
extern WorldMapNodeExit gWorld2Node18Exits[2];
extern WorldMapNodeExit gWorld2Node0Exits[2];
extern WorldMapNodeExit gWorld4Node18Exits[2];
extern WorldMapNodeExit gWorld7Node10Exits[2];
extern WorldMapNodeExit gWorld7Node11Exits[2];
extern WorldMapNodeExit gWorld1Node17Exits[2];
extern WorldMapNodeExit gWorld3Node10Exits[2];
extern WorldMapNodeExit gWorld3Node14Exits[2];
extern WorldMapNodeExit gWorld4Node16Exits[2];
extern WorldMapNodeExit gWorld5Node20Exits[2];
extern WorldMapNodeExit gWorld1Node10Exits[2];
extern WorldMapNodeExit gWorld2Node15Exits[2];
extern u8 gWorld8ScriptPair0[12];
extern WorldMapNodeExit gWorld7Node17Exits[3];
extern u8 *gWorld3ScriptPairs[3];
extern WorldMapNodeExit gWorld4Node3Exits[3];
extern WorldMapNodeExit gWorld4Node6Exits[3];
extern u8 *gWorld7ScriptPairs[3];
extern WorldMapNodeExit gWorld4Node13Exits[3];
extern WorldMapNodeExit gWorld8Node1Exits[3];
extern WorldMapNodeExit gWorld8Node3Exits[3];
extern WorldMapNodeExit gWorld8Node6Exits[3];
extern u8 gWorld4ScriptPair0[12];
extern WorldMapNodeExit gWorld8Node7Exits[3];
extern u8 *gWorld4ScriptPairs[3];
extern WorldMapNodeExit gWorld8Node8Exits[3];
extern WorldMapNodeExit gWorld5Node1Exits[3];
extern WorldMapNodeExit gWorld8Node9Exits[3];
extern WorldMapNodeExit gWorld8Node10Exits[3];
extern WorldMapNodeExit gWorld8Node11Exits[3];
extern WorldMapNodeExit gWorld5Node11Exits[3];
extern WorldMapNodeExit gWorld5Node12Exits[3];
extern WorldMapNodeExit gWorld5Node13Exits[3];
extern WorldMapNodeExit gWorld5Node15Exits[3];
extern WorldMapNodeExit gWorld5Node18Exits[3];
extern WorldMapNodeExit gWorld5Node19Exits[3];
extern WorldMapNodeExit gWorld5Node23Exits[3];
extern u8 *gWorld5ScriptPairs[3];
extern u8 gWorld8ScriptPair1[12];
extern WorldMapNodeExit gWorld6Node2Exits[3];
extern WorldMapNodeExit gWorld6Node5Exits[3];
extern WorldMapNodeExit gWorld6Node8Exits[3];
extern WorldMapNodeExit gWorld6Node10Exits[3];
extern WorldMapNodeExit gWorld1Node18Exits[3];
extern WorldMapNodeExit gWorld2Node1Exits[3];
extern WorldMapNodeExit gWorld2Node5Exits[3];
extern WorldMapNodeExit gWorld2Node10Exits[3];
extern WorldMapNodeExit gWorld2Node14Exits[3];
extern WorldMapNodeExit gWorld2Node16Exits[3];
extern u8 gWorld6ScriptPair1[12];
extern WorldMapNodeExit gWorld2Node19Exits[3];
extern u8 *gWorld2ScriptPairs[3];
extern WorldMapNodeExit gWorld2Node7Exits[3];
extern WorldMapNodeExit gWorld7Node8Exits[3];
extern WorldMapNodeExit gWorld3Node2Exits[3];
extern WorldMapNodeExit gWorld3Node5Exits[3];
extern u8 *gWorld1ScriptPairs[3];
extern WorldMapNodeExit gWorld7Node14Exits[3];
extern WorldMapNodeExit gWorld3Node13Exits[3];
extern WorldMapNodeExit gWorld7Node15Exits[3];
extern u8 gWorld3ScriptPair0[16];
extern u8 gWorld7ScriptPair0[16];
extern u8 gWorld5ScriptPair0[16];
extern u8 gWorld1ScriptPair0[16];
extern u8 gWorld6ScriptPair0[16];
extern u8 gWorld6ScriptPair3[16];
extern u8 gWorld2ScriptPair0[16];
extern WorldMapNodeExit gWorld3Node15Exits[4];
extern WorldMapNodeExit gWorld7Node16Exits[4];
extern u8 gWorld3ScriptPair1[16];
extern WorldMapNodeExit gWorld4Node1Exits[4];
extern WorldMapNodeExit gWorld4Node2Exits[4];
extern WorldMapNodeExit gWorld4Node4Exits[4];
extern WorldMapNodeExit gWorld4Node5Exits[4];
extern u8 gWorld7ScriptPair1[16];
extern WorldMapNodeExit gWorld4Node7Exits[4];
extern WorldMapNodeExit gWorld4Node8Exits[4];
extern WorldMapNodeExit gWorld4Node9Exits[4];
extern WorldMapNodeExit gWorld4Node10Exits[4];
extern WorldMapNodeExit gWorld4Node14Exits[4];
extern WorldMapNodeExit gWorld8Node2Exits[4];
extern WorldMapNodeExit gWorld8Node4Exits[4];
extern WorldMapNodeExit gWorld8Node5Exits[4];
extern WorldMapNodeExit gWorld5Node2Exits[4];
extern WorldMapNodeExit gWorld5Node3Exits[4];
extern WorldMapNodeExit gWorld5Node4Exits[4];
extern WorldMapNodeExit gWorld5Node5Exits[4];
extern WorldMapNodeExit gWorld5Node6Exits[4];
extern WorldMapNodeExit gWorld5Node7Exits[4];
extern WorldMapNodeExit gWorld5Node8Exits[4];
extern WorldMapNodeExit gWorld5Node9Exits[4];
extern WorldMapNodeExit gWorld5Node10Exits[4];
extern WorldMapNodeExit gWorld5Node16Exits[4];
extern WorldMapNodeExit gWorld5Node17Exits[4];
extern WorldMapNodeExit gWorld6Node1Exits[4];
extern WorldMapNodeExit gWorld6Node3Exits[4];
extern WorldMapNodeExit gWorld6Node4Exits[4];
extern u8 gWorld8ScriptPair2[16];
extern WorldMapNodeExit gWorld6Node6Exits[4];
extern WorldMapNodeExit gWorld6Node7Exits[4];
extern WorldMapNodeExit gWorld1Node1Exits[4];
extern WorldMapNodeExit gWorld6Node9Exits[4];
extern WorldMapNodeExit gWorld6Node11Exits[4];
extern WorldMapNodeExit gWorld1Node2Exits[4];
extern WorldMapNodeExit gWorld1Node3Exits[4];
extern WorldMapNodeExit gWorld1Node4Exits[4];
extern WorldMapNodeExit gWorld1Node5Exits[4];
extern WorldMapNodeExit gWorld6Node13Exits[4];
extern WorldMapNodeExit gWorld1Node6Exits[4];
extern WorldMapNodeExit gWorld1Node12Exits[4];
extern WorldMapNodeExit gWorld1Node14Exits[4];
extern WorldMapNodeExit gWorld1Node15Exits[4];
extern WorldMapNodeExit gWorld1Node16Exits[4];
extern WorldMapNodeExit gWorld6Node19Exits[4];
extern u8 gWorld1ScriptPair1[16];
extern WorldMapNodeExit gWorld2Node2Exits[4];
extern WorldMapNodeExit gWorld2Node3Exits[4];
extern WorldMapNodeExit gWorld2Node6Exits[4];
extern WorldMapNodeExit gWorld2Node8Exits[4];
extern WorldMapNodeExit gWorld2Node9Exits[4];
extern u8 *gWorld6ScriptPairs[4];
extern WorldMapNodeExit gWorld2Node12Exits[4];
extern WorldMapNodeExit gWorld7Node1Exits[4];
extern WorldMapNodeExit gWorld7Node2Exits[4];
extern WorldMapNodeExit gWorld7Node3Exits[4];
extern WorldMapNodeExit gWorld7Node4Exits[4];
extern WorldMapNodeExit gWorld7Node5Exits[4];
extern u8 gWorld2ScriptPair1[16];
extern WorldMapNodeExit gWorld7Node7Exits[4];
extern WorldMapNodeExit gWorld3Node1Exits[4];
extern WorldMapNodeExit gWorld3Node3Exits[4];
extern WorldMapNodeExit gWorld3Node4Exits[4];
extern WorldMapNodeExit gWorld3Node7Exits[4];
extern WorldMapNodeExit gWorld3Node8Exits[4];
extern WorldMapNodeExit gWorld3Node9Exits[4];
extern WorldMapNodeExit gWorld3Node11Exits[4];
extern u8 gWorld5ScriptPair1[20];
extern u8 gWorld4ScriptPair1[20];
extern u8 *gWorld8ScriptPairs[5];
extern WorldMapNodeExit gWorld2Node4Exits[5];
extern WorldMapNodeExit gWorld7Node6Exits[5];
extern WorldMapNodeExit gWorld7Node9Exits[5];
extern WorldMapNodePosition gWorld3BuildingPositions[3];
extern WorldMapNodePosition gWorld7BuildingPositions[3];
extern WorldMapNodePosition gWorld4BuildingPositions[3];
extern WorldMapNodePosition gWorld5BuildingPositions[3];
extern WorldMapNodePosition gWorld1BuildingPositions[3];
extern WorldMapNodePosition gWorld2BuildingPositions[3];
extern WorldMapPathPosition gWorld3DragonPositions[4];
extern WorldMapPathPosition gWorld7DragonPositions[4];
extern WorldMapPathPosition gWorld8DragonPositions[4];
extern WorldMapNodePosition gWorld6BuildingPositions[4];
extern WorldMapNodePosition gWorld3KinokoPositions[5];
extern WorldMapNodePosition gWorld5KinokoPositions[5];
extern WorldMapNodePosition gWorld8BuildingPositions[5];
extern WorldMapNodePosition gWorld8KinokoPositions[5];
extern WorldMapPathPosition gWorld1DragonPositions[5];
extern WorldMapPathPosition gWorld2DragonPositions[5];
extern WorldMapPath gWorld8Paths[22];
extern WorldMapPath gWorld4Paths[23];
extern WorldMapPath gWorld1Paths[23];
extern WorldMapPath gWorld3Paths[23];
extern WorldMapPathPosition gWorld4DragonPositions[6];
extern WorldMapPathPosition gWorld5DragonPositions[6];
extern WorldMapPathPosition gWorld6DragonPositions[6];
extern WorldMapPath gWorld2Paths[24];
extern WorldMapPath gWorld7Paths[24];
extern WorldMapPath gWorld6Paths[26];
extern WorldMapNodePosition gWorld7KinokoPositions[7];
extern WorldMapNodePosition gWorld4KinokoPositions[7];
extern WorldMapNodePosition gWorld6KinokoPositions[7];
extern WorldMapNodePosition gWorld2KinokoPositions[7];
extern WorldMapPath gWorld5Paths[30];
extern WorldMapNodePosition gWorld1KinokoPositions[8];
extern WorldMapNode gWorld3Nodes[18];
extern WorldMapNode gWorld7Nodes[18];
extern WorldMapNode gWorld4Nodes[19];
extern WorldMapNode gWorld8Nodes[19];
extern WorldMapNode gWorld1Nodes[19];
extern WorldMapNode gWorld2Nodes[20];
extern WorldMapNode gWorld6Nodes[21];
extern WorldMapNode gWorld5Nodes[24];
extern WorldMapNodeRevealPosition gWorld3NodePositionsAndReveals[18];
extern WorldMapNodeRevealPosition gWorld7NodePositionsAndReveals[18];
extern WorldMapNodeRevealPosition gWorld4NodePositionsAndReveals[19];
extern WorldMapNodeRevealPosition gWorld8NodePositionsAndReveals[19];
extern WorldMapNodeRevealPosition gWorld1NodePositionsAndReveals[19];
extern WorldMapNodeRevealPosition gWorld2NodePositionsAndReveals[20];
extern WorldMapNodeRevealPosition gWorld6NodePositionsAndReveals[21];
extern WorldMapNodeRevealPosition gWorld5NodePositionsAndReveals[24];

class Process;

struct ButtonComboStep;

struct WorldPair;

class TextRenderCanvas;

struct WorldMapPath;

struct WorldMapNodePosition;

struct WorldMapPathPosition;

struct WorldMapNodeRevealPosition;

struct WorldMapNode;

struct WorldMapNodeExit;

class ChoicePanel;

class WorldSelectRing;

typedef struct WorldMapTables {
    /* 00 */ WorldMapNode *mNodes;
    /* 04 */ WorldMapPath *mPaths;
    /* 08 */ u8 (*mRoamingEntries)[2];
    /* 0c */ WorldMapNodeRevealPosition *mNodePositionsAndReveals;
    /* 10 */ WorldMapPathPosition *mDragonPositions;
    /* 14 */ WorldMapNodePosition *mBuildingPositions;
    /* 18 */ WorldMapNodePosition *mKinokoPositions;
    /* 1c */ u8 **mScriptPairs;
    /* 20 */ u16 mNodeCount;
    /* 22 */ u16 mPathCount;
    /* 24 */ u16 mFlags;
    /* 26 */ u8 pad_26[2];
} WorldMapTables;

extern WorldMapTables gWorldMapTables[];

typedef struct RoamingOffset {
    /* 00 */ s32 mX;
    /* 04 */ s32 mY;
    /* 08 */ s32 mZ;
} RoamingOffset;

extern const RoamingOffset gRoamingOffsets[];

typedef struct LightDirection {
    /* 00 */ s32 mX;
    /* 04 */ s32 mY;
    /* 08 */ s32 mZ;
} LightDirection;

extern LightDirection gLightDirections[];

typedef struct TargetHorizontalLimit {
    /* 00 */ s32 mTargetMinHorizontal;
    /* 04 */ s32 mTargetMaxHorizontal;
} TargetHorizontalLimit;

extern TargetHorizontalLimit gTargetHorizontalLimits[];

typedef struct ViewTableEntry {
    /* 00 */ s32 mViewOffsetY;
    /* 04 */ s32 mViewOffsetZ;
    /* 08 */ s32 mViewOffsetX;
    /* 0c */ s32 mAngleDegrees;
} ViewTableEntry;

extern ViewTableEntry gViewTable[][2];
extern const s32 gRoamingExtraAmplitudes[];
extern u32 gWorldMapSeqIds[];
extern u8 gMenuEntryIndices[][2];
extern s32 gMessageIndexBySubStateAndPanel[][2];
extern s32 gWorldFileIds[][16];
extern s32 gFlatItemIndexByEntryFlag[];
extern ChoicePanel gWorldMapChoicePanel;
extern const s32 gDigitEntryIndices[2];
extern const u32 gSubBg3ScreenFileIds[5];
extern const s32 gEntryOffsetYByStep[7];
extern const u32 gFogTable[8];
extern const u32 gProgressFlagMasks[9];
extern const s16 gEntryOffsetYByFrame[22];
extern const ButtonComboStep gButtonComboSteps[8];
extern s8 gTouchedWorldIndex;
extern u8 gMaxSelectedIndexByPanel[4];
extern s32 gOamEntryPosByCourseBit[3];
extern OamSourceEntry *gStoredPowerSourceEntries[6];
extern OamSourceEntry *gWorldMapOamEntries[24];
extern WorldPair gWorldPairs[9];

// Values of WorldMapScene::mMenuStep, then of mSaveStep for the menu save and the save choice.
#define MENU_STEP_GROW_WINDOW 0

#define MENU_STEP_RUN_SUB_STATE 1

#define MENU_STEP_START_CLOSE 2

#define MENU_STEP_SHRINK_WINDOW 3

#define MENU_SAVE_STEP_SELECT_ANSWER 0

#define MENU_SAVE_STEP_UNTIL_WRITE_TIMER 1

#define MENU_SAVE_STEP_UNTIL_CONFIRMED 2

#define SAVE_CHOICE_STEP_GROW_WINDOW 0

#define SAVE_CHOICE_STEP_SELECT_ANSWER 1

#define SAVE_CHOICE_STEP_UNTIL_WRITE_TIMER 2

#define SAVE_CHOICE_STEP_UNTIL_CONFIRMED 3

#define SAVE_CHOICE_STEP_SHRINK_WINDOW 4

class WorldMapScene;

typedef void (WorldMapScene::*WorldMapSceneFn)();

// WorldMapScene: the process of the world map screen; it creates the camera, the map object and the node marker process
// and runs one of five state handlers chosen by gState.
class WorldMapScene : public ScreenTransitionProcess {
public:
    WorldMapScene() {}
    virtual ~WorldMapScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual void ProcessExecuteResult(s32 executeResult);
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    void NopStateHandler();
    void AdvanceSaveChoiceState();
    void AdvanceMenuState();
    void AdvanceMapState();
    void AdvanceInitialState();
    void UploadShowBgsStartShrinkWrapper();
    void AdvanceSelectionInputWrapper();
    void AdvanceRowOffsetsOrScrollShrink();
    void InitSelectionRowsWrapper();
    void AdvanceBySelectionScreenState();
    void RecordTouchedEntry();
    void DrawSelectionRowsWrapper();
    void DrawEntries();
    BOOL AdvanceButtonCombo();
    void ClearMatchedCountWrapper();
    void AdvanceSelectionState();
    void DrawSelectionState();
    static WorldMapSceneFn HandlerForGroup2(s32 use);  // PORT: by value, was a reference to a temporary
    static WorldMapSceneFn HandlerForGroup3(s32 use);  // PORT: by value, was a reference to a temporary
    static WorldMapSceneFn HandlerForGroup4(s32 use);  // PORT: by value, was a reference to a temporary
    static WorldMapSceneFn HandlerForGroup5(s32 use);  // PORT: by value, was a reference to a temporary
    static WorldMapSceneFn HandlerForGroup6(s32 use);  // PORT: by value, was a reference to a temporary
    static WorldMapSceneFn HandlerForGroup7(s32 use);  // PORT: by value, was a reference to a temporary
    static WorldMapSceneFn HandlerForGroup1(s32 use);  // PORT: by value, was a reference to a temporary

    /* 064 */ EmitterManagerHolder mEmitterManagers;
    /* 858 */ PlaneVector mDrawScale;
    /* 864 */ s32 mClosePending;
    /* 868 */ s32 mSaveWriteTimer;
    /* 86c */ s32 mDisplayedValue;
    /* 870 */ s32 mDecrementTimer;
    /* 874 */ s32 mUnk_874;
    /* 878 */ u8 pad_878[0x2];
    /* 87a */ u16 mScaleAngle;
    /* 87c */ u8 mSelectedIndex;
    /* 87d */ u8 mMaxSelectedIndex;
    /* 87e */ u8 mIsWindowVisible;
    /* 87f */ u8 mSaveStep;
    /* 880 */ u8 mMenuStep;
    /* 881 */ u8 pad_881[0x1];
    /* 882 */ u16 mDrawFrames;
    /* 884 */ LayoutEntry *mEntries;
};

u8 GetPathBits(s32 worldIndex, s32 pathIndex, u32 mask);

u16 GetEntryBits(s32 worldIndex, s32 entryIndex, u32 mask);

u16 GetWorldNodeCount(s32 worldIndex);

WorldMapNodeExit *GetEntryRecords(s32 worldIndex, s32 entryIndex);

BOOL IsAnyFlaggedEntryHighBitSet(s32 worldIndex);

void StopSeqAndRequestScene(u32 sceneNumber, u32 sceneValue);
void DrawLinesAndOptionsByMode(s32 drawMode, s32 selectedIndex);
void CreateCanvasForSubState(void);

TextRenderCanvas *CreateWorldMapCanvasIfLayoutChanged(s32 messageIndex, s32 useOptionsLayout, void *messageFile);

u8 GetMenuEntryIndex(s32 entryIndex);

void CombineWorldFlagBitsThrough(u32 lastWorldIndex);

u32 CountSecondHighBitsAndCombineFlags(void);
u32 CountFirstHighBitsAndCombineFlags(void);
u32 ComputeSecondTotalAndCombineFlags(void);
u32 CountFirstLowBitsAndCombineFlags(void);

void RefreshEntryTotalsAndFlags(void);

s32 GetRoamingExtraAmplitude(s32 index);

Vector GetRoamingOffset(s32 rowIndex);

s32 GetWorldSeqId(s32 worldIndex);
s32 GetLightDirectionZ(s32 worldIndex);
s32 GetLightDirectionY(s32 worldIndex);
s32 GetLightDirectionX(s32 worldIndex);
s32 GetTargetMaxHorizontal(s32 worldIndex);
s32 GetTargetMinHorizontal(s32 worldIndex);
s32 GetAngleDegrees(s32 worldIndex, s32 viewIndex);
s32 GetViewOffsetX(s32 worldIndex, s32 viewIndex);
s32 GetViewOffsetZ(s32 worldIndex, s32 viewIndex);
s32 GetViewOffsetY(s32 worldIndex, s32 viewIndex);
s32 GetWorldFileId(s32 worldIndex, s32 columnIndex);

void CombineWorldFlagBitAndRequestScene(void);

s32 ComputeNextWorldIndex(s32 worldIndex);

void EnterSaveChoiceState(void);
void EnterMapMenuState(void);

extern OamSourceEntry gWorldMapValueTwoDigitEntries[6];
extern OamSourceEntry gWorldMapValueThreeDigitEntries[8];
extern OamSourceEntry *gWorldMapDigitEntryLists[47];

class WorldMap;

extern WorldMap *gWorldMap;

struct WorldMapNodePosition;

typedef struct WorldPair {
    /* 00 */ s32 mFirstWorldIndex;
    /* 04 */ s32 mSecondWorldIndex;
    /* 08 */ s32 mBit;
} WorldPair;

extern WorldMapNodePosition *gCurrentBuildingPositions;

void SetLightAndMaterialFromTable(u32 tableIndex);

typedef struct ButtonComboStep {
    /* 00 */ BOOL (*mMatchFunc)(void);
    /* 04 */ s32 *mUnk_04;
} ButtonComboStep;

s32 GetButtonComboPressedL(void);
s32 GetButtonComboPressedR(void);
s32 GetButtonComboPressedY(void);
s32 GetButtonComboPressedX(void);

WorldMapScene *CreateWorldMapScene(void);

struct LoadedFile;

extern Vector gCameraTargetPos;

// ScaleWave: a scale factor of 0x1000 plus a sine of mWaveAngle times mAmplitude; mMode selects the timer length and
// the end test.
typedef struct ScaleWave {
    ScaleWave() {
        StartWave(0);
    }
    ~ScaleWave();
    void AdvanceWave();
    void StartWave(s32 mode);
    /* 00 */ s32 mScaleFactor;
    /* 04 */ s32 mAmplitude;
    /* 08 */ s32 mWaveAngle;
    /* 0c */ s32 mTimer;
    /* 10 */ s32 mDecayFrames;
    /* 14 */ s32 mMode;
} ScaleWave;

extern ScaleWave gScaleWave;

#define MENU_SUB_STATE_SELECTION_SCREEN 2

#define MENU_SUB_STATE_CHOICE_THEN_REQUEST_SCENE 3

#define MENU_SUB_STATE_UNTIL_CONFIRMED 4

extern u8 gMenuSubState;
extern u8 gIsSaveChoiceEntered;
extern u8 gIsEnterPending;
extern u8 gIsChoicePanelStarted;
extern u8 gWorldFirstNodesLowSetMask;

#define WINDOW_DRAW_MODE_CHOICE_EDGES 2

#define WINDOW_DRAW_MODE_LINES_AND_OPTIONS_ONLY 3

#define WINDOW_DRAW_MODE_SHIFTED_LINES_OPTIONS 4

extern s32 gCanvasMessageIndex;
extern s32 gTargetWorldIndex;
extern s32 gIsMapHandlersEnabled;

// ButtonCombo: counts steps of a table of eight getters; at the eighth step it flips one global flag.
class ButtonCombo {
public:
    ButtonCombo() {
        ClearMatchedCount();
    }
    ~ButtonCombo();
    void ClearMatchedCount();
    BOOL AdvanceMatch();
    /* 00 */ u32 mMatchedCount;
};

extern ButtonCombo gButtonCombo;
extern s32 gWorldMapFlags;
extern s32 gViewOffsetZScale;
extern s32 gCameraShakeAmount;
extern s32 gState;
extern s32 gCurrentPathCount;

typedef struct WorldMapNodeRevealPosition {
    /* 00 */ u8 mRevealPathIndices[2][4];
    /* 08 */ u16 mRevealFocusNodeIndices[2];
    /* 0c */ s32 mPosX;
    /* 10 */ s32 mPosY;
    /* 14 */ s32 mPosZ;
} WorldMapNodeRevealPosition;

extern WorldMapNodeRevealPosition *gCurrentNodePositionsAndReveals;
extern s32 gDisplayedValueScale;
extern s32 gIsWorldTouchEnabled;
extern s32 gCurrentNodeCount;
extern s32 gCurrentFlags;
extern s32 gClampedCameraHorizontal;
extern s32 gWindowScale;
extern s32 gCameraHorizontal;
extern LoadedFile *gWorldMapMessageFile;

typedef struct WorldMapNodePosition {
    /* 00 */ s32 mNodeIndex;
    /* 04 */ s32 mPosX;
    /* 08 */ s32 mPosY;
    /* 0c */ s32 mPosZ;
} WorldMapNodePosition;

extern WorldMapNodePosition *gCurrentKinokoPositions;

typedef struct WorldMapPathPosition {
    /* 00 */ s32 mPathIndex;
    /* 04 */ s32 mPosX;
    /* 08 */ s32 mPosY;
    /* 0c */ s32 mPosZ;
} WorldMapPathPosition;

extern WorldMapPathPosition *gCurrentDragonPositions;
extern u8 **gCurrentScriptPairs;
