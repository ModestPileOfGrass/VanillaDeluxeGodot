#include "itcm/irq_wake.h"
#include "interrupt_control_4.h"
#include "autoload_2/approach_target_values.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_kinds.h"
#include "main/process_lists.h"
#include "main/second_startup_screen.h"

extern void *hw_running_object;  // PORT

#pragma define_section ITCM ".text" ".bss" abs32 RWX
#pragma section ITCM begin

s32 Process::RunGatedPass(ProcessS32NoArgFn action, ProcessS32NoArgFn gate, ProcessVoidS32ArgFn processResult) {
    s32 value;
    s32 state;
    void *before = hw_running_object;  // PORT: whose sounds these are, see core/platform/sys_sound.cpp

    hw_running_object = this;
    value = (this->*gate)();
    if (value != 0) {
        value = (this->*action)();
        if (value == -1) {
            state = 3;
        } else if (value == 1) {
            state = 2;
        } else {
            state = 1;
        }
    } else {
        state = 0;
    }
    (this->*processResult)(state);
    hw_running_object = before;
    return value;
}

s32 Process::AdvanceOnExecute() {
    return 1;
}

BOOL Process::TryPassExecuteGate() {
    if (mEndRequested != 0 || (mGateBlockFlags & PROCESS_FLAG_BLOCK_EXECUTE)) {
        return FALSE;
    }
    return TRUE;
}

void Process::ProcessExecuteResult(s32 result) {}

s32 Process::DrawObject() {
    return 1;
}

s32 Process::TryPassDrawGate() {
    if (mEndRequested != 0 || (mGateBlockFlags & PROCESS_FLAG_BLOCK_DRAW)) {
        return 0;
    }
    return 1;
}

void Process::ProcessDrawResult(s32 result) {}

static inline BOOL IsInExecuteList(u8 lifecycleState) {
    BOOL result;

    result = 0;
    if (lifecycleState == PROCESS_LIFECYCLE_STATE_IN_EXECUTE_LIST) {
        result = 1;
    }
    return result;
}

static inline BOOL IsInDeleteList(u8 lifecycleState) {
    BOOL result;

    if (lifecycleState == PROCESS_LIFECYCLE_STATE_IN_DELETE_LIST) {
        result = 1;
    } else {
        result = 0;
    }
    return result;
}

static inline BOOL HasPriorityChanged(const ObjectPriorityLink *objectPriorityLink) {
    const ObjectPriorityLink *copy = objectPriorityLink;
    return copy->mNextPriority != copy->mListPriority;
}

s32 Process::AdvanceListMembership() {
    Process *parent;
    ObjectTreeLink *childLinks;
    u8 parentFlags;
    ObjectPriorityLink *listB;
    ObjectPriorityLink *listA;
    u32 changedA;
    u32 changedB;
    u8 i;
    switch (mEndRequested) {
        default:
            mEndRequested = 0;
            if (IsInExecuteList(mLifecycleState)) {
                gExecuteList.Remove(&mLinks.mFirstPriorityLink);
                gDrawList.Remove(&mLinks.mSecondPriorityLink);
            } else {
                gCreateList.Remove(&mLinks.mFirstPriorityLink);
            }
            gDeleteList.AddToFront(&mLinks.mFirstPriorityLink);
            mLifecycleState = PROCESS_LIFECYCLE_STATE_IN_DELETE_LIST;
            childLinks = mLinks.mFirstChild;
            while (childLinks != NULL) {
                childLinks->mOwner->RequestEnd();
                childLinks = childLinks->mNextSibling;
            }
            break;

        case 0:
            parent = GetParent();
            if (parent != NULL) {
                parentFlags = parent->mGateBlockFlags;
                if (parentFlags & PROCESS_FLAG_BLOCK_CHILD_EXECUTE || parentFlags & PROCESS_FLAG_BLOCK_EXECUTE) {
                    mGateBlockFlags |= PROCESS_FLAG_BLOCK_EXECUTE;
                } else if (*((vu8 *) &mGateBlockFlags) & PROCESS_FLAG_BLOCK_EXECUTE) {
                    mGateBlockFlags &= ~PROCESS_FLAG_BLOCK_EXECUTE;
                }
                parentFlags = parent->mGateBlockFlags;
                if (parentFlags & PROCESS_FLAG_BLOCK_CHILD_DRAW || parentFlags & PROCESS_FLAG_BLOCK_DRAW) {
                    mGateBlockFlags |= PROCESS_FLAG_BLOCK_DRAW;
                } else if (mGateBlockFlags & PROCESS_FLAG_BLOCK_DRAW) {
                    i = *((volatile u8 *) (&mGateBlockFlags));
                    mGateBlockFlags = i & ~PROCESS_FLAG_BLOCK_DRAW;
                }
            }
            if (mLifecycleState == PROCESS_LIFECYCLE_STATE_IN_EXECUTE_LIST ? TRUE : FALSE) {
                changedA = HasPriorityChanged(&mLinks.mFirstPriorityLink);
                if (changedA) {
                    gExecuteList.Remove(&mLinks.mFirstPriorityLink);
                    listA = &mLinks.mFirstPriorityLink;
                    listA->mListPriority = listA->mNextPriority;
                    gExecuteList.InsertByPriority(&mLinks.mFirstPriorityLink);
                }
                changedB = HasPriorityChanged(&mLinks.mSecondPriorityLink);
                if (changedB) {
                    gDrawList.Remove(&mLinks.mSecondPriorityLink);
                    listB = &mLinks.mSecondPriorityLink;
                    listB->mListPriority = listB->mNextPriority;
                    gDrawList.InsertByPriority(&mLinks.mSecondPriorityLink);
                }
            } else if (!(IsInDeleteList(mLifecycleState))) {
                if (mQueuePending != 0) {
                    mQueuePending = 0;
                    gCreateList.AddToBack(&mLinks.mFirstPriorityLink);
                } else if (mJoinPending != 0) {
                    mJoinPending = 0;
                    gExecuteList.InsertByPriority(&mLinks.mFirstPriorityLink);
                    gDrawList.InsertByPriority(&mLinks.mSecondPriorityLink);
                    mLifecycleState = PROCESS_LIFECYCLE_STATE_IN_EXECUTE_LIST;
                }
            }
            break;
    }

    return 1;
}

s32 Process::RunExecutePass() {
    return RunGatedPass(*(ProcessS32NoArgFn *) gAdvanceOnExecuteMethod,
                        *(ProcessS32NoArgFn *) gTryPassExecuteGateMethod,
                        *(ProcessVoidS32ArgFn *) gProcessExecuteResultMethod);
}

s32 Process::RunDrawPass() {
    return RunGatedPass(*(ProcessS32NoArgFn *) gDrawObjectMethod, *(ProcessS32NoArgFn *) gTryPassDrawGateMethod,
                        *(ProcessVoidS32ArgFn *) gProcessDrawResultMethod);
}

#pragma section ITCM end
