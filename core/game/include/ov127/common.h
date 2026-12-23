#pragma once
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/approach_target_values.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "microphone_start_stop_and_sleep_callbacks.h"

struct MtxFx43;

struct MtxFx44;

struct NNSG3dResFileHeader;

struct Quaternion;

class Scene;

class TouchButton;

#define PEAK_FLAG_TRACK_AMPLITUDE 2

// gMicState.mAutoParam.mType values, named by the copy loop each takes in the sample reader.
#define MICROPHONE_SAMPLE_TYPE_BYTES_FIRST 0

#define MICROPHONE_SAMPLE_TYPE_BYTES_SECOND 2

typedef struct MicState {
    void InitMicSampleAnalysis();
    /* 00 */ MICAutoParam mAutoParam;
    /* 1c */ u16 mPeakIndex;
    /* 1e */ u16 mPeakAmplitude;
    /* 20 */ void *mCopyBuffer;
    /* 24 */ u16 mCopyCapacity;
    /* 26 */ u16 mCopiedCount;
    /* 28 */ s32 mIsSampling;
    /* 2c */ s32 mIsSetup;
    /* 30 */ s32 mPeakFlags;
    /* 34 */ void *mReadPtr;
    /* 38 */ s32 mAmpGain;
    /* 3c */ u8 mIsClearRequested;
    /* 3d */ u8 mPauseRemaining;
} MicState;

extern MicState gMicState;

typedef void (TouchButton::*TouchButtonFn)();

typedef struct ColumnRowPos {
    /* 00 */ s16 mColumn;
    /* 02 */ s16 mRow;
} ColumnRowPos;

#define TOUCH_BUTTON_KIND_TITLE_BUTTON 0

#define TOUCH_BUTTON_KIND_PLAYER_PASS 21

#define TOUCH_BUTTON_KIND_PARTICIPANT_FIRST 28

#define TOUCH_BUTTON_KIND_PARTICIPANT_LAST 31

#define TOUCH_BUTTON_KIND_PLAYER_ENTRIES 46

#define TOUCH_BUTTON_KIND_REMOVED 0x2f

class TouchButton {
public:
    void Remove();
    void Draw();
    void AdvanceHandler();
    void Open(s32 kind, s32 column, s32 row, s32 screen, s32 priority, s16 entranceStyle);
    void DrawEntriesGrowAndSpread();
    void AdvanceGrowAndSlideThenBurst();
    void StartGrowAndSlide();
    void DrawEntriesShrinkInThenRock();
    void DrawEntriesShrinkInThenRock2();
    void AdvanceShrinkInThenRock();
    void StartShrinkInThenRock();
    void DrawPressedEntry();
    void DrawUnpressedEntry();
    void AdvancePressedProgress();
    void StartPressed();
    BOOL IsPressFinished();
    void DrawEntries();
    void StartGrowThenPulse();
    void DrawEntriesGrowThenPulse();
    void DrawEntriesBigGrowThenPulse();
    void DrawEntriesGrowThenPulse2();
    void AdvanceGrowThenPulse();
    void StartGrowThenPulseWithBurst();
    void AdvanceSlideThenEnable();
    void StartSlideFromRight();
    void AdvanceSlideThenEnable2();
    void StartSlideFromLeft();
    void AdvanceSlideVertical();
    void StartSlideFromBottom();
    void AdvanceSlideVertical2();
    void StartSlideFromTop();
    TouchButton();
    ~TouchButton() {}
    void DrawEntriesBobbing();
    void AdvanceSlideDownThenBob();
    void StartSlideDownAndBob();
    void DrawEntriesAndPlayerEntries();
    void DrawEntriesAndPlayerMarker();
    void AdvanceSlideHorizontal();
    void StartSlideFromRightAndProgress();
    void DrawEntriesAndNumber();
    void NopHandler();
    void DrawEntriesRocking();
    void AdvanceProgressCycle();
    void EnterRockingState();
    void AdvanceFramesThenSlideAndRock();
    void StartSlideFromAboveScreen();
    void DrawEntriesPulse();
    void AdvanceProgressCycle2();
    void StartPulseWithBurst();

    static TouchButtonFn HandlerForGroup3(s32 use);
    static TouchButtonFn HandlerForGroup1(s32 use);
    static TouchButtonFn HandlerForGroup2(s32 use);

    /* 00 */ TouchButtonFn mHandlerFunc;
    /* 08 */ TouchButtonFn mDrawFunc;
    /* 10 */ ColumnRowPos mPos;
    /* 14 */ s16 mFinalPosX;
    /* 16 */ s16 mFinalPosY;
    /* 18 */ s32 mPriority;
    /* 1c */ s32 mScreen;
    /* 20 */ s32 mKind;
    /* 24 */ s32 mProgress;
    /* 28 */ s32 mProgressEnd;
    /* 2c */ s16 mEntryCount;
    /* 2e */ s16 mPlayerEntryCounts[6];
    /* 3a */ s16 mAfterPlayerEntryCount;
    /* 3c */ s16 mTrailingEntryIndex;
    /* 3e */ s16 mEntranceStyle;
    /* 40 */ s16 mFirstTileSlot;
    /* 42 */ u8 mIsShown;
    /* 43 */ u8 mIsEnabled;
    /* 44 */ u8 mUsesTwoTileSlots;
    /* 45 */ u8 pad_45[0x3];
    /* 48 */ OamSourceEntry mEntries[32];
};

typedef struct FirstTileTable {
    /* 00 */ s32 mFirstTileBySlot[3];
} FirstTileTable;

extern const FirstTileTable gSlotFirstTiles;
extern TouchButtonFn gStyleAdvanceFuncs[16];
extern TouchButtonFn gStyleStartFuncs[16];
extern TouchButtonFn gStyleDrawFuncs[16];
extern OamSourceEntry *gKindEntryLists[];
extern const u8 *gKindChars[];

void DrawNumberUncapped(s32 drawX, s32 drawY, s32 value, s32 drawMode, s32 drawArg, s32 alignment, s32 glyphBase);

s32 GetMenuLevel(void);

extern OamSourceEntry *gMultiEntryLists[];
extern TouchButton gButtons[6];
extern u8 gTileSlotInUse[2][3];

class Floater;

class ContactTarget;

extern MicState *gAnalysisMicState;
extern s32 gWasKindOneOrTwoPressed;

class Particle;

typedef void (Particle::*ParticleFn)();

class Particle {
public:
    Particle();
    ~Particle() {}
    void DrawFixedEntry();
    void DrawEntryByTimer();
    void DrawByKind();
    void AdvanceBetweenPoints();
    void AdvanceWithDragAndGravity();
    void AdvanceByKind();
    void Start(s32 kind, s16 frames, PlaneVector *position, PlaneVector *velocityOrStartPos,
               PlaneVector *gravityOrEndPos, void (*arrivalFunc)());

    static ParticleFn HandlerFor(s32 use);

    /* 00 */ void (*mArrivalFunc)();
    /* 04 */ PlaneVector mPos;
    /* 10 */ PlaneVector mVelocityOrStartPos;
    /* 1c */ PlaneVector mGravityOrEndPos;
    /* 28 */ u8 pad_28[0x2];
    /* 2a */ s16 mTimer;
    /* 2c */ s16 mTotalFrameCounts;
    /* 2e */ s16 mKind;
};

extern Particle gParticles[64];
extern ParticleFn gParticleAdvanceFuncs[2];
extern ParticleFn gParticleDrawFuncs[2];

class Camera;

class PlaneVector;

extern Camera *gFirstCamera;
extern Camera *gSecondCamera;
extern Camera *gSceneSecondCamera;

void AddNumberPopup(s32 popupX, s32 popupY, s32 number);
void StartSoundWithPanFromFixedX(s32 soundId, s32 positionX);

BOOL TryStartJingleAndSetVolumeTargets(s32 jingleId, s32 musicVolumeTarget, s32 jingleVolumeTarget, s32 amount,
                                       s32 overrideCurrentJingle);

void StartMusicOrStopIfNegative(s32 musicId);

void AddOamEntriesWithScaleAndAngle(s32 listIndex, OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow,
                                    s32 upperField, s32 lowerField, s32 horizontalScale, s32 verticalScale, s32 angle,
                                    s32 overrideField);

void AddOamEntriesToSecondListEx(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, s32 upperField,
                                 s32 lowerField);

struct OamRecord;

void AddOamEntryWithMatrix(s32 listIndex, OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, s32 upperField,
                           s32 lowerField, s32 *matrix);

void WriteQuaternionBetweenVectors(Quaternion *quat, Vector *firstVector, Vector *secondVector);
void WriteRotationMatrixAtOrigin(Quaternion *quat, MtxFx43 *matrix);
void StartSoundSeqWithPanFromX(s32 offsetTableIndex, s32 seqIndex, s32 fixedX);
void StartSound2(s32 soundId);
void *InitModelFileAndReturn(void *file, u32 fileId);
void *InitAnimationFileAndReturn(void *file, u32 fileId);

ReferenceCountedFile *SetModelFileIdGlobalAndReturnFile(ReferenceCountedFile *referenceCountedFile);

ReferenceCountedFile *SetAnimationFileIdGlobalAndReturnFile(ReferenceCountedFile *referenceCountedFile);

NNSG3dResFileHeader *AcquireFileHeaderWithResSetup(ReferenceCountedFile *referenceCountedFile);

NNSG3dResFileHeader *AcquireFileHeader(ReferenceCountedFile *referenceCountedFile);

class ReferenceCountedFileById : public ReferenceCountedFile {
public:
    ReferenceCountedFileById(u32 fileId) {
        InitAnimationFileAndReturn(this, fileId);
    }
    ~ReferenceCountedFileById() {
        SetAnimationFileIdGlobalAndReturnFile(this);
    }
};
