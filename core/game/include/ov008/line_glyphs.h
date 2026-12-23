#pragma once

#include "types.h"
#include "ov008/staffroll_and_end.h"
#include "main/slot_players.h"

struct GlyphLine;

class Vector;

class TouchRipple;

struct OamSourceEntry;

typedef struct LineEntry {
    /* 00 */ u8 *mTextBytes;
    /* 04 */ u8 mGroupIndex;
    /* 05 */ u8 mHomeY;
    /* 06 */ u8 mLevelOffset;
    /* 07 */ u8 mIsKept;
} LineEntry;

class EndKpjr;

typedef BOOL (EndKpjr::*EndKpjrBoolFn)();

typedef void (EndKpjr::*EndKpjrVoidFn)();

// EndKpjr: a model with its animation file, a position and a four-entry state table; each execute call runs the state
// function and stores the position in gEndKpjrPos.
class EndKpjr {
public:
    void AdvanceMoveSoundAndNextStateWrapper();
    BOOL TryStartSecondAnimationAndSetFlag();
    void AdvanceAnimationAndSoundUntilEnd();
    BOOL StartFirstAnimationOnceAndSetFlag();
    BOOL StartSecondAnimation();
    void AdvanceMoveSoundAndNextState();
    BOOL TryEnterState(s32 state);
    void AdvanceInitialState();
    BOOL NopTryEnterState();
    void AdvanceState();
    BOOL NopRelease();
    BOOL DrawModel();
    BOOL AdvanceStateAndSetPos();
    BOOL InitPosAndStartAnimation();
    BOOL TryInitModelAndAnmEntries();
    static EndKpjrBoolFn HandlerForGroup1(s32 use);
    static EndKpjrVoidFn HandlerForGroup2(s32 use);
    static EndKpjrVoidFn AdvanceInitialStateFunc();
    static EndKpjrVoidFn AdvanceMoveSoundAndNextStateFunc();

    /* 00 */ ModelRenderAnimationBlend mModelAndAnimation;
    /* c4 */ AnimationHolderBase mUnk_c4;
    /* dc */ u8 pad_dc[0x8];
    /* e4 */ Vector mPos;
    /* f4 */ u8 pad_f4[0x4];
    /* f8 */ s32 mState;
};

// StaffrollAndEnd: the process of kind 0x13a that owns one Staffroll, one EndKp and one EndKpjr and calls each of them
// in every phase.
class StaffrollAndEnd : public WorldObject {
public:
    virtual ~StaffrollAndEnd() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();

    /* 120 */ EndKp mEndKp;
    /* 7c4 */ EndKpjr mEndKpjr;
    /* 8c0 */ Staffroll mStaffroll;
};

extern LineEntry gLineEntries[115];
extern u8 gGlyphLeftShiftsByCode[0x68];
extern u8 gGlyphWidthsByCode[0x68];
extern u16 gScreenSubObjPalette[0x100];
extern u16 gSubBgPaletteValues[2];
extern OamSourceEntry gGlyphOamSource;
extern u8 gScreenSubObjGraphics[0x3800];
extern u16 gMainBgPaletteValue;
extern s32 gSubScreenStateCounter;
extern u8 gGlyphLevels[];
extern u16 gGlyphAngles[];
extern s32 gGlyphTileIndices[];
extern s32 gGlyphWavePhaseOrSpeed[];
extern s32 gGlyphWavePeriods[];
extern s32 gGlyphDistances[];
extern u8 gUnreadFirstAnimationStarted;

void StartSubBlendFade(void);

BOOL AdvanceLinesFlyOff(void);

BOOL AdvanceLineGlyphsFlyOff(s32 lineIndex);

void StartLinesFlyOff(void);
void ReduceLineGlyphDistances(s32 lineIndex, s32 amount);

s32 ResetLineGlyphsAndGetMaxDistance(s32 lineIndex);

BOOL AdvanceLinesToHome(void);

BOOL AdvanceLineGlyphsToHome(s32 lineIndex);

void ResetGlyphState(void);
void UpdateGlyphOffsetsAndLevel(s32 glyphIndex);
void AddSineToLineGlyphOffsetY(s32 lineIndex, s32 isDistanceLimited);

BOOL AdvanceToNextGroup(void);

void StartGroupLines(s32 groupIndex);
void AddLineGlyphs(s32 homeY, u8 *text, s32 unusedValue);

s32 ComputeTextWidth(u8 *text, s32 count);
s32 GetGlyphWidth(u32 code);
s32 GetGlyphLeftShift(u32 code);

extern TouchRipple gTouchRipples[4];
extern GlyphLine gGlyphLines[6];
extern u8 gGlyphReachTimers[];
extern u8 gGlyphLineBytes[];
extern s32 gGlyphHomeX[];
extern s32 gGlyphHomeY[];
extern s32 gGlyphOffsetX[];
extern s32 gGlyphOffsetY[];
extern s32 gGlyphRippleOffsetX[];
extern s32 gGlyphRippleOffsetY[];
extern u16 gRippleGlyphAngles[4][0x80];
extern s32 gRippleGlyphSpeeds[4][0x80];
extern s32 gRippleGlyphDisplacements[4][0x80];

void AdvanceSubScreenState(void);
void LoadScreenGraphics(void);
void DrawGlyphs(void);

extern s32 gScaledFramesPerLine;
extern s32 gPrevLineFrameSum;
extern s32 gAddedLineCount;
extern s32 gFadeFrames;
extern s32 gStateTimer;

#define SUB_SCREEN_STATE_UNTIL_LINES_AT_HOME 2

#define SUB_SCREEN_STATE_UNTIL_TIMER_FLY_OFF 3

#define SUB_SCREEN_STATE_LINES_FLY_OFF 4

#define SUB_SCREEN_STATE_UNTIL_TIMER_NEXT_GROUP 5

#define SUB_SCREEN_STATE_UNTIL_BLEND_REQUEST 6

#define SUB_SCREEN_STATE_BLEND_FADE_UNTIL_FRAMES 7

#define SUB_SCREEN_STATE_AFTER_BLEND_FADE 8

extern s32 gSubScreenState;
extern s32 gLineEntryCount;
extern s32 gGlyphCount;
extern s32 gGroupIndex;
extern s32 gGroupCount;
