#pragma once
#include "types.h"
#include "main/second_startup_screen.h"

struct ProcessKind;

struct OamSourceEntry;

class Process;

class DropSlot;

Process *CreateGameOverScene(void);

Process *CreateGameOverScreen(void);

extern const s32 gLinearCoefficientsByCrossing[4];
extern const s32 gQuadraticCoefficientsByCrossing[4];
extern const s32 gSlotStartY[8];
extern OamSourceEntry *gDropSlotOamSources[8];
extern void (DropSlot::*gDropSlotHandlers[3])();
extern ProcessKind gGameOverSceneRecord;

class GameOverScene : public ScreenTransitionProcess {
public:
    GameOverScene();
    virtual ~GameOverScene();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
};
