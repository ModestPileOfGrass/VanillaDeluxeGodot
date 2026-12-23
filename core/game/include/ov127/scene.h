#pragma once

#include "types.h"
#include "main/end_fade_process.h"
#include "main/scene_hooks.h"

struct OamSourceEntry;
void NopVramHook(void);
void ResetVramAllocators(void);

u32 AllocPaletteVramKey(u32 size, u32 fromStart);
u32 AllocTextureVramKey(u32 size, u32 isCompressed);
u32 AllocPaletteVramOffset(u32 size, u32 fromStart);

void AllocCompressedTextureOffsets(u32 *texelOffsetOut, u32 *indexOffsetOut, u32 size);

s32 GetMusicKind(void);
s32 GetMusicId(void);

void EndJingleAndStartSceneMusic(void);
void StartJingle(s32 jingleId);
void StopMusicOrStartSceneMusic(void);
void StopMusicIfKindZeroElseStart(void);
void RequestNextScene(void);

s32 GetActiveSceneRoundIndex(void);

void SetButtonShownByKind(s32 kind, u8 shownValue);
void RemoveButtonsOfKind(s32 kind);

BOOL TryActivateButtonOfKind(s32 kind);

void OpenButton(s32 kind, s32 column, s32 row, s32 screen, s32 priority, s16 entranceStyle);
void ResetButtonsParticlesAndTileSlots(void);
void DrawMatrixEntryOnScreen(OamSourceEntry *entry, s32 column, s32 row, s32 screen, s32 priority, s32 *matrix);
void DrawEntriesOnScreen(OamSourceEntry *entries, s32 column, s32 row, s32 screen, s32 priority);
void DrawEntryOnScreenWithNullMatrix(OamSourceEntry *entry, s32 column, s32 row, s32 screen, s32 priority);

s32 GetScreenGap(void);

void SetScreenGap(s32 gap);

class Scene;

class SceneForwarder : public SceneHooks {
public:
    SceneForwarder();
    virtual s32 TryContinueFrameStart();
    virtual s32 UpdateBeforeGeometryFlush();
    virtual BOOL TryContinueVBlankWrite();
    virtual s32 UpdateOnVBlank();

    /* 04 */ Scene *mScene;
};

extern SceneForwarder gSceneForwarder;

class Scene : public EndFadeProcess {
public:
    Scene();
    virtual ~Scene();
    virtual void ProcessCreateResult(s32 createResult);
    virtual void ProcessDeleteResult(s32 deleteResult);
    virtual void StampLinePoint(s32 centerColumn, s32 centerRow, s32 color, s32 size);
    virtual void ResetForStartCode(s32 startCode);
    virtual BOOL TryAllowSceneFinish(s32 callerState);
    virtual void NotifyDealCycleReached();
    virtual s32 UpdateBeforeGeometryFlush() = 0;
    virtual BOOL TryContinueFrameStart() = 0;
    virtual BOOL TryContinueVBlankWrite() = 0;
    virtual s32 UpdateOnVBlank() = 0;
    virtual void StartNextSceneRequest() = 0;
    virtual s32 GetScreenMode() = 0;
    virtual s32 GetOpenCount() = 0;

    void ResetWithStartCode(s32 startCode);
    void DrawLine(s32 startColumn, s32 startRow, s32 endColumn, s32 endRow, s32 color, s32 size);
    void ResetDrawingBg(u8 isMainDrawn, s32 bgIndex, s32 paletteBank);

// Scene.mRoundIndex: zero-based number that the touch button shows plus one; several scenes raise it
// by one in ResetForStartCode for one start code and set it to 0 for the others; RibbonScene sets it from
// gOffscreenCount / 10.
    /* 64 */ s32 mRoundIndex;
// Scene.mIsFadeClearSkipped: 1 lets the execute gate run before the fade is clear.
    /* 68 */ s32 mIsFadeClearSkipped;
    /* 6c */ u8 mIsMainDrawn;
    /* 6d */ u8 pad_6d[0x3];
    /* 70 */ s32 mDrawingBgIndex;
    /* 74 */ s32 mMusicId;
    /* 78 */ s32 mMusicKind;
    /* 7c */ s32 mEntryAlternateTimer;
};

extern Scene *gActiveScene;
extern u32 gPaletteFreeStart;
extern u32 gFourthRegionFreeEnd;
extern u32 gThirdRegionFreeEnd;
extern u32 gSecondRegionFreeEnd;
extern u32 gFirstRegionFreeEnd;
extern u32 gFourthRegionFreeStart;
extern u32 gThirdRegionFreeStart;
extern u32 gSecondRegionFreeStart;
extern u32 gFirstRegionFreeStart;
extern u32 gPaletteFreeEnd;
extern u32 gDotRowScratch;
extern const u8 gDrawingBgPalette[];
