#include "microphone_start_stop_and_sleep_callbacks.h"
#include "dma_copy_fill_wait.h"
#include "arm_fifo_messaging.h"
#include "microphone_sampling_2.h"
#include "power_management_commands.h"
#include "fifo_callback_and_command_translation.h"
#include "dma_copy_fill_wait_5.h"
#include "wireless_system_commands.h"
#include "sound_archive_stream.h"
#include "touch_panel_sampling.h"

#include "autoload_3/microphone_state.h"
#include "autoload_3/power_manager_state.h"

// Puts info first in the list PM_GoSleepMode runs before the sleep sequence.
void PM_PrependPreSleepCallback(PMSleepCallbackInfo *info) {
    PMi_PrependList(&PMi_PreSleepCallbackList, info);
}

// Appends info to the list PM_GoSleepMode runs after the wake.
void PM_AppendPostSleepCallback(PMSleepCallbackInfo *info) {
    PMi_AppendList(&PMi_PostSleepCallbackList, info);
}

// Removes info from the pre-sleep list.
void PM_DeletePreSleepCallback(PMSleepCallbackInfo *info) {
    PMi_DeleteList(&PMi_PreSleepCallbackList, info);
}

// Removes info from the post-sleep list.
void PM_DeletePostSleepCallback(PMSleepCallbackInfo *info) {
    PMi_DeleteList(&PMi_PostSleepCallbackList, info);
}

void MIC_Init(void) {
    if (micInitialized != 0) {
        return;
    }
    micInitialized = 1;
    micWork.mLock = 0;
    micWork.mCallback = 0;
    PXI_Init();
    while (PXI_IsCallbackReady(9, 1) == 0) {
    }
    ((OSSystemWork *) HW_PTR(0x027ffc00))->mMicLastAddress = 0;
    PXI_SetFifoRecvCallback(9, (void (*)(u32 a, u32 b))MicCommonCallback);
}

u32 MIC_StartAutoSamplingAsync(MICAutoParam *param, void (*callback)(u32, u32), u32 arg) {
    OSIntrMode d;
    u32 e;
    u8 f;
    u32 g;

    if ((u32) param->mBuffer & 0x1f) {
        return 2;
    }
    if (param->mSize & 0x1f) {
        return 2;
    }
    if (param->mSize == 0) {
        return 2;
    }
    if (param->mRate < 0x400) {
        return 2;
    }
    switch (param->mType) {
        case 0:
            e = 0;
            break;
        case 1:
            e = 1;
            break;
        case 2:
            e = 2;
            break;
        case 3:
            e = 3;
            break;
        case 4:
            e = 5;
            break;
        case 5:
            e = 7;
            break;
        default:
            return 2;
    }
    g = (param->mLoopEnable != 0) ? (u8) (e | 0x10) : (u8) e;
    f = g;
    d = OS_DisableInterrupts();
    if (micWork.mLock != 0) {
        OS_RestoreInterrupts(d);
        return 1;
    }
    micWork.mLock = 1;
    OS_RestoreInterrupts(d);
    micWork.mCallback = callback;
    micWork.mCallbackArg = arg;
    micWork.mFull = param->mFullCallback;
    micWork.mFullArg = param->mFullArg;
    if (MicStartAutoSampling(param->mBuffer, param->mSize, param->mRate, f) != 0) {
        return 0;
    }
    return 3;
}

u32 MIC_StartAutoSampling(MICAutoParam *param) {
    u32 b;

    b = MIC_StartAutoSamplingAsync(param, MicGetResultCallback, 0);
    micWork.mCommonResult = b;
    if (b == 0) {
        MicWaitBusy();
    }
    return micWork.mCommonResult;
}

u32 MIC_StopAutoSamplingAsync(void (*callback)(u32, u32), u32 arg) {
    OSIntrMode c;

    c = OS_DisableInterrupts();
    if (micWork.mLock != 0) {
        OS_RestoreInterrupts(c);
        return 1;
    }
    micWork.mLock = 1;
    OS_RestoreInterrupts(c);
    micWork.mCallback = callback;
    micWork.mCallbackArg = arg;
    if (MicStopAutoSampling() != 0) {
        return 0;
    }
    return 3;
}

u32 MIC_StopAutoSampling(void) {
    u32 a;

    a = MIC_StopAutoSamplingAsync(MicGetResultCallback, 0);
    micWork.mCommonResult = a;
    if (a == 0) {
        MicWaitBusy();
    }
    return micWork.mCommonResult;
}

u32 MIC_GetLastSamplingAddress(void) {
    return ((OSSystemWork *) HW_PTR(0x027ffc00))->mMicLastAddress;
}

void MicCommonCallback(u32 tag, u32 data, u32 err) {
    u32 e;
    u32 d;
    u32 g;
    void (*f)(u32, u32);
    if (err != 0) {
        if (micWork.mLock != 0) {
            micWork.mLock = 0;
        }
        f = micWork.mCallback;
        if (f != 0) {
            micWork.mCallback = 0;
            f(6, micWork.mCallbackArg);
        }
    }
    d = (u16) (data & 0xff);
    e = (u16) ((data & 0x7f00) >> 8);
    switch (d) {
        case 0:
            g = 0;
            break;

        case 1:
            g = 4;
            break;

        case 2:
            g = 2;
            break;

        case 3:
            g = 5;
            break;

        case 4:
            g = 1;
            break;

        default:
            g = 6;
            break;
    }

    if (e == 0x51) {
        if (micWork.mFull != 0) {
            micWork.mFull(g, micWork.mFullArg);
        }
        return;
    }
    if (e == 0x40) {
        if (micWork.mDstBuf != 0) {
            *micWork.mDstBuf = ((OSSystemWork *) HW_PTR(0x027ffc00))->mMicSamplingData;
        }
    }
    if (micWork.mLock != 0) {
        micWork.mLock = 0;
    }
    f = micWork.mCallback;
    if (f != 0) {
        micWork.mCallback = 0;
        f(g, micWork.mCallbackArg);
    }
}
