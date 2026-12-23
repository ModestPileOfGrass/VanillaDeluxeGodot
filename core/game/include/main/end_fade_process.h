#pragma once
#include "types.h"
#include "main/brightness_fade.h"
#include "main/kind_overlays.h"
#include "autoload_2/process_create_delete.h"

class Process;

class BlendBrightnessFade;

class BrightnessFade;

class EndResetHook;
class VirtualRoot;

struct SoundEntryPool;

extern BlendBrightnessFade gObjectFade;
extern BrightnessFade gEndFade;
extern EndResetHook gEndResetHook;
extern SoundEntryPool gSoundEntryPool;
extern u8 gRequestedObjectLatch;

void ResetMenuArchivesAndSound(void);
void RemoveAllSoundEntries(SoundEntryPool *soundEntryPool);
void ResetMusicAndJingleState(void);
void StopAndResetWindowFade(void);
void ResetDisplayRegistersWrapper(void);
void DisableEachVramBankWrapper(void);
void ResetDisplayAndSetupG3xLight(void);

BOOL RequestObjectIfChanged(u32 objectId, u32 objectArgument);

void RequestObjectIfChangedWithValue(u32 objectId, u32 objectArgument, u32 value);
void StartDisplayAndRequestObject(void);

Process *CreateRequestedObjectIfPending(void);

class EndFadeProcess : public EndOnFailedCreateProcess {
public:
    BOOL TryPassGateSetFadeResetMusic();
    EndFadeProcess();
    virtual ~EndFadeProcess() {}
    virtual BOOL TryPassCreateGate();
    virtual void ProcessCreateResult(s32 createResult);
    virtual BOOL TryPassDeleteGate();
    virtual void ProcessDeleteResult(s32 deleteResult);
    virtual BOOL TryPassExecuteGate();
    virtual void ProcessExecuteResult(s32 result);
    virtual s32 TryPassDrawGate();
    virtual void ProcessDrawResult(s32 result);

    /* 5c */ s32 mLinkLevelTileIndex;
    /* 60 */ s32 mObjPaletteIndex;
};

extern "C" {
void SetObjectFadeActiveAndStopped(void);
void SetActiveObjectFade(VirtualRoot *fade);
}

class BlendBrightnessFade : public BrightnessFade {
public:
    BlendBrightnessFade();
    virtual ~BlendBrightnessFade();
    virtual void UpdateFade();

    /* 0c */ u16 mIsPositiveBrightness;
};

class EndResetHook : public EndHook {
public:
    EndResetHook();
    virtual ~EndResetHook();
    virtual void NotifyEndFadeRequestCleared();

    u32 mUnk_04;
};

extern BrightnessFade *gLastSetObjectFade;
extern u32 gRequestedObjectArgument;
extern Process *gEndFadeProcess;
extern u16 gRequestedObjectId;
