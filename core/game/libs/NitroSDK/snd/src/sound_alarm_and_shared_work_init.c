#include "sound_alarm_and_shared_work_init.h"
#include "cache_range_operations.h"
#include "sound_command_queue.h"

// Clears the status words, the tick counters and sets every variable to -1, then writes the area back to memory.
void SNDi_InitSharedWork(SNDSharedWork *work) {
    s32 playerNo;
    s32 variableNo;

    work->mPlayerStatus = 0;
    work->mChannelStatus = 0;
    work->mCaptureStatus = 0;
    work->mFinishCommandTag = 0;
    for (playerNo = 0; playerNo < 16; playerNo++) {
        work->mPlayer[playerNo].mTickCounter = 0;
        for (variableNo = 0; variableNo < 16; variableNo++) {
            work->mPlayer[playerNo].mVariable[variableNo] = -1;
        }
    }
    for (variableNo = 0; variableNo < 16; variableNo++) {
        work->mGlobalVariable[variableNo] = -1;
    }
    DC_FlushRange(work, 0x280);
}

// Clears the handler, argument and id of each of the 8 alarm table entries.
void SND_AlarmInit(void) {
    s32 alarmNo;

    for (alarmNo = 0; alarmNo < 8; alarmNo++) {
        sCallbackTable[alarmNo].mFunc = 0;
        sCallbackTable[alarmNo].mArg = 0;
        sCallbackTable[alarmNo].mId = 0;
    }
}

// Raises the id byte of alarm table entry alarmNo and returns it.
u32 SNDi_IncAlarmId(u32 alarmNo) {
    AlarmCallbackInfo *info;
    u32 id;

    info = &sCallbackTable[alarmNo];
    id = info->mId + 1;
    info->mId = id;
    return id;
}

// Stores handler and arg in the alarm table entry for alarmNo and returns the id byte of that entry after raising it.
u8 SNDi_SetAlarmHandler(int alarmNo, SNDAlarmHandler handler, void *arg) {
    AlarmCallbackInfo *info;

    info = &sCallbackTable[alarmNo];
    info->mFunc = handler;
    info->mArg = arg;
    info->mId++;
    return info->mId;
}
