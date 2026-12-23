#pragma once

#include "types.h"
#include "main/model_render.h"

extern u8 gWordBase[];
extern u32 gCircleEdgeTable[192];
extern s32 gCurrentSlot;
extern u32 gFadeInBlendPlane1;
extern s32 gFadeInBlendEv2;
extern u32 gFadeInBlendEv1;
extern s32 gFadeInBlendPlane2;

extern "C" {}

void ApplyWindowInsetsOnHBlank(void);

#define SCREEN_TRANSITION_FLAG_MAIN_SCREEN 0x1
#define SCREEN_TRANSITION_FLAG_SUB_SCREEN 0x2
#define SCREEN_TRANSITION_FLAG_FADE_IN_BUSY 0x1
#define SCREEN_TRANSITION_FLAG_FADE_IN_REQUEST 0x4
#define SCREEN_TRANSITION_FLAG_FADE_OUT_BUSY 0x8
#define SCREEN_TRANSITION_FLAG_FADE_OUT_REQUEST 0x20
#define SCREEN_TRANSITION_FLAG_FADE_OUT_ENDED 0x40
#define SCREEN_TRANSITION_MODE_BRIGHTNESS_BLEND 0
#define SCREEN_TRANSITION_MODE_WINDOW_INSETS 1
#define SCREEN_TRANSITION_MODE_DRAWN_MODEL 2
// Values of ScreenTransition::mShapeIndex in window mode.
#define SCREEN_TRANSITION_WINDOW_SHAPE_RECTANGLE 0
#define SCREEN_TRANSITION_WINDOW_SHAPE_LINEAR 1
#define SCREEN_TRANSITION_WINDOW_SHAPE_CIRCLE 2
#define SCREEN_TRANSITION_FLAGS_BUSY_OR_ENDED                                                                    \
    (SCREEN_TRANSITION_FLAG_FADE_IN_BUSY | SCREEN_TRANSITION_FLAG_FADE_OUT_BUSY |                          \
     SCREEN_TRANSITION_FLAG_FADE_OUT_ENDED)
#define SCREEN_TRANSITION_LEVEL_FADE_OUT_END 0x1000
// Values of ScreenTransition::mPlacementKind.
#define TRANSITION_PLACEMENT_SLOT_OBJECT_OFFSET 0
#define TRANSITION_PLACEMENT_CAMERA_CENTERED 1
#define TRANSITION_PLACEMENT_END_POSITION 2
#define TRANSITION_PLACEMENT_SLOT_TILE_BY_POWER 3
#define TRANSITION_PLACEMENT_SLOT_TILE_ALIGNED 4

// ScreenTransition: a level per slot (0 = shown, 0x1000 = hidden), stepped by UpdateTransition.
class ScreenTransition {
public:
    ScreenTransition();
    virtual ~ScreenTransition();
    void UpdateWindowShape(s32 idx);
    void SetupHBlankWindows(u32 flags, s32 idx);
    void RequestFadeOutBothSlots();
    void RequestFadeInBothSlots();
    void DisableSubScreenBothSlots();
    void EnableSubScreenBothSlots();
    void DisableMainScreenBothSlots();
    void EnableMainScreenBothSlots();
    u32 IsAnySlotNotFadingOut();
    u32 IsAnySlotNotFadingIn();
    BOOL StartFadeOut(s32 frames, s32 idx);
    BOOL StartFadeOutBothSlots(s32 frames);
    BOOL StartFadeIn(s32 frames, s32 idx);
    void UpdateTransition();
    void SetupTransition(u8 mode, s32 isPositiveBrightness, s32 setsAlphaBlend);
    void DrawShapeModel(s32 shapeIndex, s32 *scaleAndLevel, s32 diffuse, s32 alpha, s32 placementKind);
    BOOL TryInitModelRenderObjectSlots();

    /* 0x004 */ ModelRender mShapeModels[10];
    /* 0x5a4 */ s32 mFullLevelBrightness;
    /* 0x5a8 */ s32 mPlacementKind;
// ScreenTransition.mLevel: 0 when shown, 0x1000 when hidden.
    /* 0x5ac */ s32 mLevel[2];
    /* 0x5b4 */ s32 mLevelPerFrame[2];
// ScreenTransition.mScreenFlags: per slot, bit 0 lets the transition write the main screen's registers, bit 1 the
// sub screen's.
    /* 0x5bc */ u8 mScreenFlags[2];
// ScreenTransition.mLevelFlags: per slot, bits 0 to 2 are fade in busy, stepping and requested, bits 3 to 5 the
// same for a fade out; bit 6 is stored when a fade out ends.
    /* 0x5be */ u8 mLevelFlags[2];
// ScreenTransition.mShapeIndex: per slot; mode 1 switches on it to pick the window outline, mode 2 uses it as the
// index into mShapeModels.
    /* 0x5c0 */ u8 mShapeIndex[2];
// ScreenTransition.mMode: 0 brightness blend, 1 window insets, 2 drawn model; SetupTransition stores it and its
// callers pass 0 or 2.
    /* 0x5c2 */ u8 mMode;
    /* 0x5c3 */ u8 mDisplayRestoreTimer;
    /* 0x5c4 */ u8 mUnk_5c4;
    /* 0x5c5 */ u8 mSkipLevelStep;
};

// ScreenTransitionHolder: holds one ScreenTransition; gScreenTransitionHolder is the global instance.
class ScreenTransitionHolder {
public:
    ScreenTransitionHolder();
    ~ScreenTransitionHolder() {}

    /* 0x000 */ ScreenTransition mScreenTransition;
};

extern s32 gTransitionFrameCountOverride;
extern vu8 gWindowLineInsets[192];
