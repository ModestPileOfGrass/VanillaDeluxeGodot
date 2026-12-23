#pragma once

#include "types.h"
#include "autoload_2/approach_target_values.h"
#include "block_request_and_port_messages.h"
#include "game_info_block_types.h"
#include "itcm/irq_wake.h"

struct TreeLink;

struct ObjectTree;

struct LinkList;

struct ObjectLink;

struct ObjectTreeLink;

class Heap;

class Process;

class EntrySequence;

struct ObjectLink {
    ObjectLink() {}
    ObjectLink(Process *o) : mPrevLink(0), mNextLink(0), mOwner(o) {}
    /* 00 */ ObjectLink *mPrevLink;
    /* 04 */ ObjectLink *mNextLink;
    /* 08 */ Process *mOwner;
};

struct ObjectPriorityLink : public ObjectLink {
    ObjectPriorityLink(Process *o) {
        ObjectPriorityLink *b = this;
        b->mPrevLink = 0;
        b->mNextLink = 0;
        b->mOwner = o;
        b->mListPriority = 0;
        b->mNextPriority = 0;
    }
    ~ObjectPriorityLink();
    /* 0c */ u16 mListPriority;
    /* 0e */ u16 mNextPriority;
};

struct ObjectIdLink : public ObjectLink {
    ObjectIdLink(Process *o) : ObjectLink(o) {}
    ~ObjectIdLink();
};

struct ObjectLinks : public ObjectTreeLink {
    ObjectLinks(Process *o) : ObjectTreeLink(o), mFirstPriorityLink(o), mSecondPriorityLink(o), mIdLink(o) {}
    s32 ComputeIdListIndex();
    /* 14 */ ObjectPriorityLink mFirstPriorityLink;
    /* 24 */ ObjectPriorityLink mSecondPriorityLink;
    /* 34 */ ObjectIdLink mIdLink;
};

#define PROCESS_FLAG_BLOCK_CHILD_EXECUTE 1

#define PROCESS_FLAG_BLOCK_EXECUTE 2

#define PROCESS_FLAG_BLOCK_CHILD_DRAW 4

#define PROCESS_FLAG_BLOCK_DRAW 8

typedef struct ObjectPassList : public LinkList {
    ObjectPassList(const ProcessS32NoArgFn &handlerFunc);
    BOOL RunHandlerOnAllObjects();
    BOOL InsertByPriority(ObjectPriorityLink *newLink);
    /* 08 */ ProcessS32NoArgFn mHandlerFunc;
} ObjectPassList;

typedef struct ObjectTree {
    ObjectTree(const ProcessS32NoArgFn &handlerFunc);
    BOOL TryRemoveLeafTreeLink(TreeLink *link);
    BOOL AddTreeLinkAsLastChildOrRoot(ObjectTreeLink *link, ObjectTreeLink *parent);
    ObjectTreeLink *FindNextLinkOfCategory(s32 category, ObjectTreeLink *previous);
    ObjectTreeLink *FindNextLinkOfKind(s32 kind, ObjectTreeLink *previous);
    BOOL RunHandlerOnAllObjects();
    /* 00 */ ObjectTreeLink *mRootLink;
    /* 04 */ ProcessS32NoArgFn mHandlerFunc;
} ObjectTree;

class EntrySequence {
public:
    virtual void func_v0();
    virtual void func_v1();
    virtual s16 func_v2(s32 b);
    virtual void func_v3(s32 b);
    BOOL AdvanceIfState1ThenIsNotState1();
    s16 AdvanceEntries(s32 advanceAll);
    void RunV3OnEntriesInReverse();
    /* 04 */ s16 mState;
    /* 06 */ s16 mEntryIndex;
    /* 08 */ s32 *mEntries;
    /* 0c */ u8 mUnk_0c[6];
    /* 12 */ s16 mUnreadClearedAfterEntry;
};

void UpdateObjectLists(void);

Process *FindNextObjectOfCategory(s32 category, Process *previous);

Process *FindNextObjectOfKind(s32 kind, Process *previous);

Process *FindObjectById(s32 objectId);

template <class T> static inline T *FindObjectById(s32 objectId) {
    return (T *) FindObjectById(objectId);
}

s32 LookupLoopProcName(s32 loopNumber);

void SetTrackMuteByFlag(s32 flag);

s32 CreatePlayerHeapAndSaveState(void);

void SetCurrentSoundArchive(s32 archiveChoice);

void SetSoundCharacterIndex(s32 value);

void SetThreePlayersPlayableSeqCount(s32 count);

void CopySeqVariables(s32 *out);

void SetCaptureOutputEffectUnguarded(u32 type);

void StopAllSeqArcSlots(s32 fadeSteps);

void StopMatchingSeqArcSlots(s32 firstKey, s32 secondKey);

extern ObjectLink *gCurrentObject;

#include "autoload_2/value_helpers_player_volume_and_loop_names.h"
