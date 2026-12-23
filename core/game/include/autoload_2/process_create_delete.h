#pragma once

#include "types.h"
#include "autoload_2/object_lists.h"
#include "itcm/irq_wake.h"
#include "overlay_rom_loader.h"

struct ObjectLinks;

class Process;

typedef struct ProcessKind {
    /* 00 */ Process *(*mCreateFunc)(void);
    /* 04 */ u16 mFirstPriority;
    /* 06 */ u16 mSecondPriority;
} ProcessKind;

typedef struct ProcessKindRecord {
    /* 00 */ ProcessKind mKind;
    /* 08 */ BOOL (*mLoadFunc)(void);
} ProcessKindRecord;

s32 WriteBackupBlockToBothHalves(u8 *data, u32 dataSize, u32 unitIndex);

s32 InitBackupAndStoreString(s32 backupType, u8 *sourceString);

u64 GetScaledTick(void);

void InitTick(void);

Process *CreateRootProcessOfKind(u16 kindNumber, u32 creationParam, u32 category);

Process *CreateChildProcessOfKind(u16 kindNumber, Process *parentProcess, u32 creationParam, u32 category);

void RunReleaseKindOverlaysHook(u16 kindNumber);

s32 RunLoadKindOverlaysHook(u16 kindNumber);

Process *CreateProcessOfKind(u16 kindNumber, ObjectLinks *parentLinks, u32 creationParam, u32 category);

void SetPendingCreation(u16 kindNumber, ObjectLinks *parentLinks, u32 creationParam, u32 category);

extern u8 gCreatingObjectStep;

extern u8 gPendingCategory;

extern u16 gCreatingObjectId;

extern u16 gPendingKindNumber;

class EntrySequence;

class Process;

class Heap;

// Process.mLifecycleState values: before the process joins the execute list, while it is in the execute and draw
// lists, and once its end was processed and it waits in the delete list.
#define PROCESS_LIFECYCLE_STATE_CREATING 0
#define PROCESS_LIFECYCLE_STATE_IN_EXECUTE_LIST 1
#define PROCESS_LIFECYCLE_STATE_IN_DELETE_LIST 2

class Process {
public:
    static void *operator new(__SIZE_TYPE__ size);
    static void operator delete(void *memory);
    Process();
    virtual s32 TryInitOnCreate();
    virtual BOOL TryPassCreateGate();
    virtual void ProcessCreateResult(s32 state);
    virtual s32 Release();
    virtual BOOL TryPassDeleteGate();
    virtual void ProcessDeleteResult(s32 state);
    virtual s32 AdvanceOnExecute();
    virtual BOOL TryPassExecuteGate();
    virtual void ProcessExecuteResult(s32 result);
    virtual s32 DrawObject();
    virtual s32 TryPassDrawGate();
    virtual void ProcessDrawResult(s32 result);
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateFittedHeap(u32 size, Heap *parentHeap);
    virtual BOOL TryCreateExactHeap(u32 size, Heap *parentHeap);
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual ~Process() = 0;
    BOOL IsAnyChildCreating();
    s32 RunDeletePass();
    s32 RunExecutePass();
    s32 RunDrawPass();
    s32 RunCreatePass();
    void RunCreateOrQueue();
    static ProcessS32NoArgFn TryInitOnCreateFunc();
    Process *GetParent();
    void RequestEnd();
    s32 AdvanceListMembership();
    s32 RunGatedPass(ProcessS32NoArgFn action, ProcessS32NoArgFn gate, ProcessVoidS32ArgFn processResult);

    /* 04 */ s32 mId;
    /* 08 */ u32 mCreationParam;
    /* 0c */ u16 mKindNumber;
    /* 0e */ u8 mLifecycleState;
    /* 0f */ u8 mEndRequested;
    /* 10 */ u8 mJoinPending;
    /* 11 */ u8 mQueuePending;
    /* 12 */ u8 mCategory;
    /* 13 */ u8 mGateBlockFlags;
    /* 14 */ ObjectLinks mLinks;
    /* 54 */ EntrySequence *mEntrySequence;
    /* 58 */ Heap *mHeap;
};

class EndOnFailedCreateProcess : public Process {
public:
    EndOnFailedCreateProcess() {}
    virtual ~EndOnFailedCreateProcess() {}
    virtual void ProcessCreateResult(s32 createResult);
};

extern ObjectLinks *gPendingParentLinks;

extern u32 gPendingCreationParam;
