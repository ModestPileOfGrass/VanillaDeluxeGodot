#pragma once

#include "types.h"
#include "main/screen_transition.h"
#include "main/file_slot.h"

class Vector;

struct ProcessKindRecord;

class EndKp;

typedef BOOL (EndKp::*EndKpBoolFn)();

typedef void (EndKp::*EndKpVoidFn)();

// EndKp: a model with its animation file, a position and a four-entry state table; two states copy the position that
// EndKpjr stores in gEndKpjrPos and one of them sets up a screen transition.
class EndKp {
public:
    void AdvanceFollowPosAndTransition();
    BOOL StartSecondAnimationBlend();
    void AdvanceAnimationUntilFlagSet();
    BOOL StartFirstAnimationOnce();
    void AdvanceFollowPosUntilFlagClear();
    BOOL StartSecondAnimation();
    void AdvanceInitialState();
    BOOL NopTryEnterState();
    void AdvanceState();
    BOOL TryEnterState(s32 state);
    BOOL NopRelease();
    BOOL DrawModelAndUpdateTransition();
    BOOL AdvanceStateWrapper();
    BOOL InitPosAndStartAnimation();
    BOOL TryInitModelAndAnmEntries();
    static EndKpBoolFn HandlerForGroup1(s32 use);
    static EndKpBoolFn StartFirstAnimationOnceFunc();
    static EndKpVoidFn HandlerForGroup2(s32 use);
    static EndKpBoolFn NopTryEnterStateFunc();
    static EndKpVoidFn AdvanceFollowPosAndTransitionFunc();
    static EndKpVoidFn AdvanceFollowPosUntilFlagClearFunc();

    /* 00 */ ModelRenderAnimationBlend mModelAndAnimation;
    /* c4 */ Vector mPos;
    /* d4 */ u8 mTransitionStarted;
    /* d5 */ u8 mTransitionFrames;
    /* d6 */ u8 mTransitionFinished;
    /* d7 */ u8 pad_d7;
    /* d8 */ s32 mState;
    /* dc */ ScreenTransitionHolder mTransition;
};

// StaffrollTextureEntry: one row of gStaffrollTextureEntries: the file loaded for the entry, a string, a selector of
// the tested bit and two indices into the save cache table.
typedef struct StaffrollTextureEntry {
    /* 00 */ u32 mFileId;
    /* 04 */ char mUnk_04[20];
    /* 18 */ u8 mFlagBitSelector;
    /* 19 */ u8 mWorldIndex;
    /* 1a */ u8 mSaveCacheEntryIndex;
    /* 1b */ u8 pad_1b;
} StaffrollTextureEntry;

class Staffroll;

typedef BOOL (Staffroll::*StaffrollBoolFn)();

typedef void (Staffroll::*StaffrollVoidFn)();

// Staffroll: queues the file of each row of gStaffrollTextureEntries that passes its save cache bit test as the texture
// of its model; a three-entry state table, of which state 1 steps from row to row and counts the timer of each row
// down.
class Staffroll {
public:
    void NopStateHandler();
    BOOL NopTryEnterState();
    void AdvanceTextureState();
    BOOL EnterTextureState();
    void AdvanceInitialState();
    BOOL InitModelTexture();
    void AdvanceState();
    BOOL TryEnterState(s32 state);
    void CopyNewEnpgIntoFileBuffer();
    void FreeNewEnpgBufferAndClearPointer();
    void LoadStaffrollNewEnpgIfNull();
    u8 *GetFileBuffer();
    void FreeFileBufferAndClearPointer();
    void LoadFileBufferIfNull(u32 fileId);
    BOOL Release();
    BOOL DrawQuadsOrModels();
    BOOL AdvanceStateWrapper();
    BOOL InitBuffersAndEnterState();
    BOOL TryInitModelsAndAnimations();
    static StaffrollBoolFn EnterTextureStateFunc();
    static StaffrollBoolFn HandlerFor(s32 use);

    /* 00 */ ModelRenderAnimation mStaffrollNsbmdAndNsbca;
    /* a8 */ ModelRenderAnimation mStaffrollBackNsbmd;
    /* 150 */ AnimationHolder mStaffrollNsbtp;
    /* 17c */ u16 mTextureTimer;
    /* 17e */ s16 mTextureEntryIndex;
    /* 180 */ u16 mUploadFrames;
    /* 182 */ u8 pad_182;
    /* 183 */ u8 mTextureQueued;
    /* 184 */ u8 mPastLastEntry;
    /* 185 */ u8 mIsModelHidden;
    /* 186 */ u8 mUploadPending;
    /* 187 */ u8 pad_187;
    /* 188 */ u8 *mFileBuffer;
    /* 18c */ u8 *mNewEnpgBuffer;
    /* 190 */ u16 mExtraFrameEntryCount;
    /* 192 */ u16 mStartedEntryCount;
    /* 194 */ u8 mTextureSlotIndex;
    /* 195 */ u8 pad_195[3];
    /* 198 */ s32 mState;
};

extern u8 gTransitionFramesStarted;
extern const u32 gTextureOffsets[2];
extern const u32 gPaletteOffsets[2];
extern const char gStaffrollMaterialName[11];
extern const StaffrollTextureEntry gStaffrollTextureEntries[105];
extern ProcessKindRecord gStaffrollAndEndRecord;
extern u8 gEndStateGateFlag;
extern Vector gInitialPos;
extern Vector gEndKpjrPos;
extern s32 gTextureCount;
extern s32 gTextureFrameCount;
