#pragma once
#include "autoload_2/sine_table.h"
#include "types.h"
#include "main/emitter_managers.h"
#include "ov010/common.h"
#include "main/model_render.h"
#include "ov010/projectile.h"
#include "ov010/model_projectile.h"
#include "ov000/sub_screen.h"

struct CourseSceneKind;
struct LayoutFile;

extern CourseSceneKind gCourseSceneRecord;
extern u8 gMenuOpen;
extern u8 gFadeOutRequestedSlotBits;
extern s32 gTimeRemaining;
extern s32 gPosXClampLimit;

// gCourseEndFlags bit 0: the Defeat steps, TileClearSwitch::AdvanceContactThenEnterClear and KoopaNew::SetupDefeat set
// it right after gSharedSlotIndex = 0.
#define COURSE_END_SLOT0_BIT 1

extern u32 gCourseEndFlags;

// gCourseSceneFlags bit: set while the wrap mask is 0xfffff (wrap level 1), cleared otherwise; the x bound tests are
// skipped while it is set.
#define COURSE_SCENE_FLAG_WRAP_LEVEL_1 0x1000

// gCourseSceneFlags bit: while set, DrawCounters lowers mCounterOffset by 2 per call down to -20, else raises it by 2
// back to 0.
// gCourseSceneFlags bit set by UnblockExecuteAndSetUnblockedFlag; RoundBanner then zeroes gExecuteBlockedMask instead
// of clearing one bit.
#define COURSE_SCENE_FLAG_EXECUTE_UNBLOCKED 0x4000

#define COURSE_SCENE_FLAG_COUNTER_OFFSET 0x8000

// gMenuPage values handled by the course menu input switch.
#define COURSE_MENU_PAGE_WAIT_SUB_SCREEN 2

#define COURSE_MENU_PAGE_FADE_OUT_SUB_SCREEN 3

#define COURSE_MENU_PAGE_TWO_CHOICE_FIRST 4

#define COURSE_MENU_PAGE_TWO_CHOICE_SECOND 5

#define COURSE_MENU_PAGE_TWO_CHOICE_THIRD 6

#define COURSE_MENU_PAGE_TWO_CHOICE_FOURTH 7

#define COURSE_MENU_PAGE_CONFIRM_ONLY_FIRST 8

#define COURSE_MENU_PAGE_CONFIRM_ONLY_SECOND 9

// DrawChoicePanelByKind panel kinds.
#define COURSE_PANEL_KIND_SELECTED_EDGES 1

#define COURSE_PANEL_KIND_SELECTED_EDGES_SECOND 2

#define COURSE_PANEL_KIND_SHIFTED_OAM 3

extern u32 gCourseSceneFlags;
extern LayoutFile *gAcquiredLayoutFile;

class QuadGrid;

class PlaneVector;

class ChoicePanel;

class Rotation;

class Vector;

class QuadGrid; class Vector;

extern ChoicePanel gChoicePanel;
extern u32 gSavedFrmTexVramRanges[];
extern u32 gSavedFramePlttVramState[];
extern u16 gCommonLoadEntryIds[];
extern u16 gLinkLoadEntryIds[];
extern u16 gNonLinkLoadEntryIds[];
extern s32 gMenuLayoutIds[][2];
extern s32 gLinkMenuLayoutIds[];
extern s32 gMenuPageAndNumberTable[][2];
extern u32 gExtendedPaletteFileIds[2][4];

class SlotPlayer;

// gCourseSceneFlags bit set by SlotPlayer and RoundBanner; UnblockExecuteAndSetUnblockedFlag clears it and then zeroes
// gExecuteBlockedMask.
#define COURSE_SCENE_FLAG_UNBLOCK_PENDING 0x2000

extern SlotPlayer *(*gNearestFinder)(s32 goalColumn, s32 goalRow, void *outColumn, void *outRow);

BOOL NopAlwaysTrueBeforeLoadShape(void);

void UnblockExecuteAndSetUnblockedFlag(void);
void OpenMenuPageAndWriteNumber(u32 tableIndex, u32 useOptionsLayout);
void DrawChoicePanelByKind(void *courseScene, s32 panelKind, s32 cursorRow);
void CreateLinesCanvasForMenuPage(void);
void UploadExtendedPalettes(u8 rectId);
void RunObjectKindLoadFuncsAndSetFlag(void);
void RestoreFramePaletteVramState(void);
void RunCallbacksAndSavePaletteState(void);
void RequestFadeOutAndEnableSubScreen(s32 objectId, u32 objectArgument);
void RequestFadeOutByFlags(u32 flags);

class SlotPlayer;

struct ScaleLevelParams {
    /* 00 */ s32 mZoomTarget;
    /* 04 */ s32 mScrollPerFrame;
    /* 08 */ u8 mFirstBannerY;
    /* 09 */ u8 mSecondBannerY;
    /* 0a */ u8 pad_0a[2];
};

extern ScaleLevelParams gScaleLevelParams[];

void UpdateSlotKindsOrRemoveInPool(void);
void StartZoomChange(s32 target, s32 frameCount, u8 slot, u8 useClamp);

u32 ComputeCreateArgument(u32 state, u32 variantFlag, u32 highFlag);

class Vector;

// CourseScene.mState values, the indices of gCourseSceneAdvanceHandlers.
#define COURSE_SCENE_STATE_START 0

#define COURSE_SCENE_STATE_ACTIVE 1

#define COURSE_SCENE_STATE_PAUSE_MENU 2

#define COURSE_SCENE_STATE_COURSE_END 3

// Frames of the zoom that AdvanceCourseEndState starts, which mStep then counts down.
#define COURSE_SCENE_END_ZOOM_FRAMES 0x25

// gCourseSceneFlags bits that StartShake sets: a knock-up for the first or second slot, a light or a heavy nudge.
#define COURSE_SCENE_FLAG_KNOCK_UP_FIRST_SLOT 0x10

#define COURSE_SCENE_FLAG_KNOCK_UP_SECOND_SLOT 0x20

#define COURSE_SCENE_FLAG_NUDGE_LIGHT 0x40

#define COURSE_SCENE_FLAG_NUDGE_HEAVY 0x80

#define COURSE_SCENE_STEP_GROW_MENU 0

#define COURSE_SCENE_STEP_MENU_FULL_SIZE 1

#define COURSE_SCENE_STEP_SHRINK_MENU 2

class CourseScene : public ScreenTransitionProcess {
public:
    CourseScene();
    virtual ~CourseScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    void AdvanceCourseEndState();
    void AdvancePauseMenuState();
    void AdvanceActiveState();
    void AdvanceStartState();
    void DrawPauseMenu();
    void NopStateHandler();
    void RefreshCounterDigits();
    void DrawCounters();
    void InitWrapLevel(s32 currentSlot);
    void ResetFlagsAndMenu();
    void CreateBannerPanelAndScoreboard(s32 currentSlot);
    void InitUpperFileIdSetup();
    void InitCourseSetup();

    /* 0x0064 */ SubScreen mSubScreen;
    /* 0x0160 */ EmitterManagerHolder mEmitterManagers;
    /* 0x0954 */ FrameCycles mUnk_954;
    /* 0x0958 */ ProjectilePool mUnk_958;
    /* 0x121c */ TransientPool mUnk_121c;
    /* 0x4cc4 */ ModelProjectilePool mUnk_4cc4;
    /* 0x6360 */ ModelRender mUnk_6360;
    /* 0x63f0 */ PlaneVector mPulseScale;
    /* 0x63fc */ s32 mState;
    /* 0x6400 */ s32 mStep;
    /* 0x6404 */ u8 pad_6404[0x640c - 0x6404];
    /* 0x640c */ s32 mIsInitDone;
    /* 0x6410 */ s32 mUnk_6410;
    /* 0x6414 */ s32 mCounterOffset;
    /* 0x6418 */ s32 mDisplayedValue;
    /* 0x641c */ s32 mDecrementTimer;
    /* 0x6420 */ s32 mMenuScale;
    /* 0x6424 */ u16 mPulseAngle;
    /* 0x6426 */ u8 pad_6426;
    /* 0x6427 */ u8 mMenuInputEnabled;
    /* 0x6428 */ u8 mMenuSlot;
    /* 0x6429 */ u8 mMenuRequested;
    /* 0x642a */ u8 mInputClearPending[2];
    /* 0x642c */ u8 mExitRequested;
    /* 0x642d */ u8 mCloseRequested;
    /* 0x642e */ u8 pad_642e[2];
};

// gCourseEndFlags: bits 0 and 1; while either is set CourseScene runs its course-end state.
#define COURSE_END_SLOT_BITS 3

// gCourseSceneFlags bit: StartMirrorTransitionIfChanged sets it, CourseScene clears it and sets bits 0x2e of
// gExecuteBlockedMask.
#define COURSE_SCENE_FLAG_MIRROR_START 0x100

// gCourseSceneFlags bit: the mirror transition end sets it, CourseScene clears it and clears bits 0x2e of
// gExecuteBlockedMask.
#define COURSE_SCENE_FLAG_MIRROR_END 0x200

void CreateLinesCanvasForMenuPage(void);
void RequestFadeOutAndEnableSubScreen(s32 objectId, u32 objectArgument);
void RequestFadeOutByFlags(u32 flags);
void ShutDownConnection(void);
void RunMessageScreen(void);

extern s32 gCurrentLayoutId;
extern u8 gMenuPage;
extern u8 gMenuCursorRow;
extern u8 gMenuChoiceIndex;
extern u8 gMenuChoiceAccepted;
extern u8 gMenuIsPagePreselected;
extern u8 gMenuNumberPageIsOptionsLayout;
extern u8 gMenuSecondRowEnabled;

class ScreenTransitionHolder;

class TileMapView;

void UpdateProjectilePool(void);
void UpdateModelProjectilePool(void);
void UpdateTransientPool(void);

BOOL UpdateFrameCycles(void);

void UpdateZoom(void);
void UpdateShakes(void);

u8 GetGoalCount(void);

class TileMapView;

struct TextRenderCanvas;

TextRenderCanvas *CreateLinesCanvasIfLayoutChanged(s32 layoutId, s32 useOptionsLayout, void *messages);

extern ScreenTransitionHolder gScreenTransitionHolder;
extern u8 gTimeRemainingGateFlags;

// gCourseGateFlags bit: scene init sets it, the last step of RoundBanner::AdvanceStart clears it.
#define COURSE_START_BANNER_ACTIVE 8

extern u8 gCourseGateFlags;

struct LoadedFile;

extern LoadedFile *gMessageFile;
extern u32 gShakeKnockUpRectMasks[];
extern u32 gShakeNudgeRectMask;

class CourseScene;

struct OamSourceEntry;

struct PausePanelPage {
    /* 00 */ s32 mPanelKind;
    /* 04 */ s32 mUsesChoiceIndex;
};

typedef void (CourseScene::*CourseSceneFn)();

extern PausePanelPage gLinkPausePanelByPage[];
extern PausePanelPage gPausePanelByPage[];
extern OamSourceEntry *gCourseValueDigitEntryLists[];
extern CourseSceneFn gCourseSceneAdvanceHandlers[];
extern CourseSceneFn gCourseSceneDrawHandlers[];
extern Vector gFingerTargetPos;
extern u16 gFingerBlockedBits;
extern u8 gFingerTargetActive;

void DrawProjectilePool(void);
void DrawModelProjectilePool(void);
void ReleaseKindModelsInPool(void);

BOOL ForwardToTransientPoolNop(void);

void ResetPointValues(void);
void ReleaseAlternateFilesAndResetTempo(void);
void ReleaseFilesAndCombineCourseBits(void);

extern "C" {
void ResetPathProgress(void);
void RefreshPathLengths(void);
void RefreshPathOffsetsAndTotal(void);
}

void UnloadEntryArchiveSlot(void);
void NopCourseScene(void);
void LoadCourseTablesAndPathsIfLinked(void);
void InitMainScreenVram(void);

CourseScene *CreateCourseScene(void);

extern Vector gSlotEntryPositions[];
extern u8 gCycleFrameIndex;
extern u8 gHoldFrameIndex;

class TileMapView;

typedef struct StartEntrySetup {
    /* 00 */ s32 mStartZoom;
    /* 04 */ s32 mTargetZoom;
    /* 08 */ u8 mEntryIds[2];
} StartEntrySetup;

extern StartEntrySetup gStartEntrySetup;
