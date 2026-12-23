#pragma once

#include "types.h"
#include "main/second_startup_screen.h"

class Process;

struct MtxFx44;

class Vector;

class SaveSlotScene;

class WorldSelectScene;

class WorldSelectCamera;

class WorldSelectRing;

struct ProcessKind;

Process *CreateSaveSlotScene(void);

Process *CreateWorldSelectScene(void);

Process *CreateWorldSelectCamera(void);

BOOL AcquireWorldSelectRingFiles(void);

extern void (WorldSelectCamera::*gWorldSelectCameraStateFuncs[])();
extern void (WorldSelectCamera::*gWorldSelectCameraEnterFuncs[])();
extern void (WorldSelectRing::*gWorldSelectRingStateEnterFuncs[])();
extern void (WorldSelectRing::*gWorldSelectRingStateAdvanceFuncs[])();
extern u32 gWorldNsbmdFileIds[8];
extern u32 gSaveSlotSceneBgPaletteSource;
extern ProcessKind gSaveSlotSceneRecord;

void NormalizeAndStoreLightVector(s32 index, Vector *vector);

class SaveSlotScene : public ScreenTransitionProcess {
public:
    SaveSlotScene() {}
    virtual ~SaveSlotScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();

    /* 64 */ s32 mUnk_64;
    /* 68 */ s32 mSelectedIndex;
};
