#include "coop.h"  // PORT: coop
#include "autoload_2/process_create_delete.h"
#include "main/course_table.h"
#include "main/second_startup_screen.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "heap_block_free_and_resize.h"
#include "file_archive_access.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "types.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/process_lists.h"
#include "lock_id_get.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "sound_player_control.h"
#include "sound_archive_load.h"
#include "sequence_archive_slot_control.h"
#include "stream_main_and_output_effects.h"
#include "card_enable_and_lock.h"
#include "card_backup_identify_and_requests.h"
#include "tick_counter.h"
#include "tick_alarm_and_reset_init.h"
#include "lock_id_release_and_owner.h"
#include "main/remembered_game_state.h"

#include "autoload_3/backup_block_string.h"
#include "autoload_3/sound_player_state_and_kind_records.h"

void StopMatchingSeqArcSlots(s32 firstKey, s32 secondKey) {
    s32 i;
    SeqArcSlot *slot;

    if (gFileSoundInitDone == 0 && gSoundSetupDone == 0) {
        return;
    }
    slot = gSeqArcSlots;
    for (i = 0; i < 16; i++) {
        if (firstKey == slot->mUnk_04 && secondKey == slot->mUnk_08 && slot->mUnk_00.mPlayer != NULL) {
            StopSeqPlayersBySeqNoAndArc(slot->mUnk_08, slot->mUnk_04, 0);
            slot->mUnk_04 = -1;
            slot->mUnk_08 = -1;
        }
        slot++;
    }
}

void StopAllSeqArcSlots(s32 fadeSteps) {
    s32 i;
    SeqArcSlot *slot;

    if (gFileSoundInitDone == 0 && gSoundSetupDone == 0) {
        return;
    }
    slot = gSeqArcSlots;
    for (i = 0; i < 16; i++) {
        NNS_SndPlayerStopSeq(&slot->mUnk_00, fadeSteps);
        slot->mUnk_04 = -1;
        slot->mUnk_08 = -1;
        slot++;
    }
}

void SetAndMovePlayerVolume(s32 volume, s32 steps) {
    gPlayerVolume = volume;
    if (IsCurrentSeqHandleSet() == 0) {
        return;
    }
    NNS_SndPlayerMoveVolume(&gSeqPlayerSlots[gCurrentSeqPlayerIndex].mUnk_00, gPlayerVolume, steps);
}

void SetCaptureOutputEffectUnguarded(u32 type) {
    NNS_SndCaptureChangeOutputEffect(type);
    gCaptureOutputEffect = type;
}

s32 WrapValueOnceIntoRange(s32 value, s32 endA, s32 endB) {
    s32 span = endB - endA;

    if (span < 0) {
        s32 swapTemp = endA;
        endA = endB;
        endB = swapTemp;
        span = endB - endA;
    }
    if (value < endA) {
        return value + span;
    }
    if (value >= endB) {
        return value - span;
    }
    return value;
}

s32 ClampValueBetween(s32 value, s32 low, s32 high) {
    if (value < low) {
        return low;
    }
    if (value > high) {
        value = high;
    }
    return value;
}

s32 ComputeAbsoluteValue(s32 value) {
    if (value < 0) {
        value = -value;
    }
    return value;
}

BOOL IsValueInRange(s32 value, s32 low, s32 high) {
    if (value >= low && value < high) {
        return TRUE;
    }
    return FALSE;
}

void CopySeqVariables(s32 *out) {
    s32 i;
    s32 currentValue;

    if (IsCurrentSeqHandleSet() == 0) {
        return;
    }
    currentValue = gCurrentSeqNo;
    if (currentValue == 13 || currentValue == 100 || currentValue == 101 || currentValue == 102 ||
        currentValue == 103 || currentValue == 104 || currentValue == 106 || currentValue == 107 || currentValue == 6 ||
        currentValue == 11 || currentValue == 9 || currentValue == 12 || currentValue == 14 || currentValue == 24 ||
        currentValue == 26) {
        for (i = 0; i < 4; i++) {
            out[i] = gSeqVariableValues[i];
        }
    } else {
        for (i = 0; i < 4; i++) {
            out[i] = gSeqVariableValues[i];
        }
    }
}

void SetThreePlayersPlayableSeqCount(s32 count) {
    if (count == 2) {
        NNS_SndPlayerSetPlayableSeqCount(6, count);
        NNS_SndPlayerSetPlayableSeqCount(7, count);
        NNS_SndPlayerSetPlayableSeqCount(0x18, count);
    } else {
        NNS_SndPlayerSetPlayableSeqCount(6, 1);
        NNS_SndPlayerSetPlayableSeqCount(7, 1);
        NNS_SndPlayerSetPlayableSeqCount(0x18, 1);
    }
}

void SetSoundCharacterIndex(s32 value) {
    gSoundCharacterIndex = value;
}

void SetCurrentSoundArchive(s32 archiveChoice) {
    switch (archiveChoice) {
        case 0:
            gCurrentSoundArchive = NNS_SndArcSetCurrent(&gFileSndArc);
            gSoundSetupDone = 1;
            break;
        case 1:
            gCurrentSoundArchive = NNS_SndArcSetCurrent(&gOnMemorySndArc);
            break;
    }
}

s32 CreatePlayerHeapAndSaveState(void) {
    s32 result;

    if (gSndHeap == NULL) {
        return 0;
    }
    result = NNS_SndPlayerCreateHeap(0, gSndHeap, 0x1d8a8);
    if (result != 0) {
        gCurrentSoundHeapState = NNS_SndHeapSaveState(gSndHeap);
    }
    return result;
}

void SetTrackMuteByFlag(s32 flag) {
    gTrackMuteFlag = flag;
    if (gCurrentSeqNo != 0x6b) {
        return;
    }
    if (flag != 0) {
        NNS_SndPlayerSetTrackMuteEx(&gSeqPlayerSlots[gCurrentSeqPlayerIndex].mUnk_00, 0xffff, 0);
    } else {
        NNS_SndPlayerSetTrackMuteEx(&gSeqPlayerSlots[gCurrentSeqPlayerIndex].mUnk_00, 0x102, 1);
    }
}

void EntrySequence::RunV3OnEntriesInReverse() {
    if (mEntries == NULL) {
        return;
    }
    if (mState == 0) {
        return;
    }
    mEntryIndex--;
    while (mEntryIndex >= 0) {
        func_v3(mEntries[mEntryIndex]);
        mEntryIndex--;
    }
}

s16 EntrySequence::AdvanceEntries(s32 advanceAll) {
    if (mEntries == NULL || mState == 2) {
        return 2;
    }
    if (mEntries[mEntryIndex] != 0) {
        do {
            mState = func_v2(mEntries[mEntryIndex]);
            if (mState != 2) {
                break;
            }
            mEntryIndex++;
            mUnreadClearedAfterEntry = 0;
        } while (advanceAll != 0 && mEntries[(s64) mEntryIndex] != 0);
    }
    return mState;
}

BOOL EntrySequence::AdvanceIfState1ThenIsNotState1() {
    if (mState == 1) {
        mState = AdvanceEntries(0);
    }
    if (mState == 1) {
        return FALSE;
    }
    return TRUE;
}

BOOL ObjectTree::RunHandlerOnAllObjects() {
    ObjectTreeLink *link;

    if (mHandlerFunc == 0) {
        return TRUE;
    }
    link = mRootLink;
    while (link != NULL) {
        ObjectTreeLink *nextLink = link->ComputeNextLinkDepthFirst();
        (link->mOwner->*mHandlerFunc)();
        link = nextLink;
    }
    return TRUE;
}

ObjectTreeLink *ObjectTree::FindNextLinkOfKind(s32 kind, ObjectTreeLink *previous) {
    ObjectTreeLink *link;
    u32 isMatch;
    if (previous == NULL) {
        link = mRootLink;
    } else {
        link = previous->ComputeNextLinkDepthFirst();
    }
    while (link != NULL) {
        isMatch = link->mOwner->mKindNumber == kind;
        if (isMatch) {
            return link;
        }
        link = link->ComputeNextLinkDepthFirst();
    }
    return NULL;
}

ObjectTreeLink *ObjectTree::FindNextLinkOfCategory(s32 category, ObjectTreeLink *previous) {
    ObjectTreeLink *link;
    u32 isMatch;
    if (previous == NULL) {
        link = mRootLink;
    } else {
        link = previous->ComputeNextLinkDepthFirst();
    }
    while (link != NULL) {
        isMatch = link->mOwner->mCategory == category;
        if (isMatch) {
            return link;
        }
        link = link->ComputeNextLinkDepthFirst();
    }
    return NULL;
}

s32 LookupLoopProcName(s32 loopNumber) {
    return (s32) gLoopProcNames[loopNumber];
}

s32 ObjectLinks::ComputeIdListIndex() {
    return mIdLink.mOwner->mId & OBJECT_ID_LIST_MASK;
}

Process *FindObjectById(s32 objectId) {
    ObjectLink *link = gObjectIdLists[objectId & OBJECT_ID_LIST_MASK].FindLinkByObjectId(objectId);

    return link != NULL ? link->mOwner : NULL;
}

Process *FindNextObjectOfKind(s32 kind, Process *previous) {
    ObjectTreeLink *link = gConnectTree.FindNextLinkOfKind(kind, previous != NULL ? &previous->mLinks : NULL);

    return link != NULL ? link->mOwner : NULL;
}

Process *FindNextObjectOfCategory(s32 category, Process *previous) {
    ObjectTreeLink *link = gConnectTree.FindNextLinkOfCategory(category, previous != NULL ? &previous->mLinks : NULL);

    return link != NULL ? link->mOwner : NULL;
}

extern "C" void wide_draw_pass(void);  // PORT: core/platform/sys_wide.cpp

void UpdateObjectLists(void) {
    gLoopProcNumber = 4;
    gDeleteList.RunHandlerOnAllObjects();
    gLoopProcNumber = 2;
    gCreateList.RunHandlerOnAllObjects();
    gLoopProcNumber = 3;
    gExecuteList.RunHandlerOnAllObjects();
    gLoopProcNumber = 5;
    wide_draw_pass();  // PORT: wide picture
    gDrawList.RunHandlerOnAllObjects();
    gLoopProcNumber = 1;
    gConnectTree.RunHandlerOnAllObjects();
    gLoopProcNumber = 0;
}

ObjectIdLink::~ObjectIdLink() {
    if (gCurrentObject == this) {
        gCurrentObject = NULL;
    }
}

ObjectPriorityLink::~ObjectPriorityLink() {
    if (gCurrentObject == this) {
        gCurrentObject = NULL;
    }
}

BOOL ObjectPassList::InsertByPriority(ObjectPriorityLink *newLink) {
    ObjectPriorityLink *listLink = (ObjectPriorityLink *) mUnk_00;
    ObjectPriorityLink *nextLink;

    if (newLink == NULL) {
        return FALSE;
    }
    if (listLink == NULL) {
        return AddToBack(newLink);
    }
    if (listLink->mListPriority > newLink->mListPriority) {
        return AddAfterOrToFront(newLink, NULL);
    }
    while ((nextLink = (ObjectPriorityLink *) listLink->mNextLink) != NULL &&
           nextLink->mListPriority <= *(volatile u16 *) &newLink->mListPriority) {
        listLink = nextLink;
    }
    return AddAfterOrToFront(newLink, listLink);
}

BOOL ObjectPassList::RunHandlerOnAllObjects() {
    ObjectLink *link;

    if (mHandlerFunc == 0) {
        return TRUE;
    }
    link = mUnk_00;
    while (link != NULL) {
        ObjectLink *nextLink;
        gCurrentObject = link;
        nextLink = link->mNextLink;
        if (coop_mode == COOP_CAMPAIGN) coop_focus(link->mOwner);  // PORT: coop
        (link->mOwner->*mHandlerFunc)();
        link = nextLink;
    }
    if (coop_mode == COOP_CAMPAIGN) coop_unfocus();  // PORT: coop
    gCurrentObject = link;
    return TRUE;
}

ObjectLink *LinkList::FindLinkByObjectId(s32 objectId) {
    ObjectLink *link = mUnk_00;
    u32 isMatch;
    while (link != NULL) {
        isMatch = link->mOwner->mId == objectId;
        if (isMatch) {
            return link;
        }
        link = link->mNextLink;
    }
    return NULL;
}

inline ObjectTree::ObjectTree(const ProcessS32NoArgFn &handlerFunc) {
    mRootLink = NULL;
    mHandlerFunc = handlerFunc;
}

inline ObjectPassList::ObjectPassList(const ProcessS32NoArgFn &handlerFunc) {
    mUnk_00 = NULL;
    mLastLink = NULL;
    mHandlerFunc = handlerFunc;
}

ObjectTree gConnectTree(&Process::AdvanceListMembership);
char gLoopProcNameConnect[] = "CONNECT";
char gLoopProcNameExecute[] = "EXECUTE";
s32 gLoopProcNumber = 1;
char gLoopProcNameDelete[] = "DELETE";
ObjectLink *gCurrentObject;
char gLoopProcNameCreate[] = "CREATE";
extern const char *const gLoopProcNames[6] = {gLoopProcNameNull,    gLoopProcNameConnect, gLoopProcNameCreate,
                                              gLoopProcNameExecute, gLoopProcNameDelete,  gLoopProcNameDraw};
char gLoopProcNameNull[] = "NULL";
ObjectPassList gCreateList(&Process::RunCreatePass);
ObjectPassList gExecuteList(&Process::RunExecutePass);
ObjectPassList gDrawList(&Process::RunDrawPass);
ObjectPassList gDeleteList(&Process::RunDeletePass);
char gLoopProcNameDraw[] = "DRAW";
ObjectIdList gObjectIdLists[8];
