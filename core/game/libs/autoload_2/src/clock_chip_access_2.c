#include "clock_chip_access_2.h"
#include "arm_fifo_messaging.h"
#include "power_management_commands.h"
#include "fifo_callback_and_command_translation.h"
#include "dma_copy_fill_wait_5.h"
#include "autoload_3/real_time_clock_state.h"
#include "wireless_system_commands.h"
#include "card_enable_and_lock.h"

BOOL RTCi_ReadRawTimeAsync(void) {
    return RtcSendPxiCommand(0x12);
}

// Sends the command that writes status register 2.
BOOL RTCi_WriteRawStatus2Async(void) {
    return RtcSendPxiCommand(0x27);
}

// Sends command number command on tag 5; TRUE when the FIFO took the word.
BOOL RtcSendPxiCommand(u32 command) {
    return PXI_SendWordByFifo(5, (command << 8) & 0x7f00, 0) >= 0;
}

extern void RtcCommonCallback(s32 data, u32 err, s32 c);

void RTC_Init(void) {
    s32 a;
    s32 b;

    if (rtcInitialized != 0) {
        return;
    }
    rtcInitialized = 1;
    rtcWork.mUnk_00 = 0;
    rtcWork.mUnk_04 = 0;
    rtcWork.mUnk_1c = 0;
    rtcWork.mUnk_08 = 0;
    rtcWork.mUnk_0c = 0;
    PXI_Init();
    a = 5;
    b = 1;
    while (PXI_IsCallbackReady(a, b) == 0) {
    }
    PXI_SetFifoRecvCallback(5, (void (*)(u32 a, u32 b))RtcCommonCallback);
}

s32 RTC_GetTimeAsync(void *time, void (*callback)(s32 time), s32 arg) {
    u32 d = OS_DisableInterrupts();

    if (rtcWork.mUnk_00 != 0) {
        OS_RestoreInterrupts(d);
        return 1;
    }
    rtcWork.mUnk_00 = 1;
    OS_RestoreInterrupts(d);
    rtcWork.mUnk_14 = 1;
    rtcWork.mUnk_18 = 0;
    rtcWork.mUnk_08 = time;
    rtcWork.mUnk_04 = callback;
    rtcWork.mUnk_10 = arg;
    if (RTCi_ReadRawTimeAsync() != 0) {
        return 0;
    }
    return 3;
}

s32 RTC_GetTime(void *time) {
    s32 r = RTC_GetTimeAsync(time, RtcGetResultCallback, 0);

    rtcWork.mUnk_20 = r;
    if (r == 0) {
        RtcWaitBusy();
    }
    return rtcWork.mUnk_20;
}

void RtcCommonCallback(s32 tag, u32 data, s32 err) {
    s32 *c;
    s32 d;
    u8 g;
    s32 e;

    if (err) {
        if (rtcWork.mUnk_18) {
            rtcWork.mUnk_18 = 0;
        }
        if (rtcWork.mUnk_00) {
            rtcWork.mUnk_00 = 0;
        }
        if (rtcWork.mUnk_04) {
            void (*f)(s32, s32) = rtcWork.mUnk_04;
            rtcWork.mUnk_04 = 0;
            f(6, rtcWork.mUnk_10);
        }
        return;
    }
    e = data & 0xff;
    g = (data & 0x7f00) >> 8;
    if (g == 0x30) {
        if (rtcWork.mUnk_1c) {
            rtcWork.mUnk_1c();
        }
        return;
    }
    if (e == 0) {
        d = 0;
        switch (rtcWork.mUnk_14) {
        case 0:
            c = rtcWork.mUnk_08;
            c[0] = RtcBCD2HEX(SYSTEM_WORK_PTR->mRealTimeClock.mDate.mYear);
            c[1] = RtcBCD2HEX(SYSTEM_WORK_PTR->mRealTimeClock.mDate.mMonth);
            c[2] = RtcBCD2HEX(SYSTEM_WORK_PTR->mRealTimeClock.mDate.mDay);
            c[3] = RTC_GetDayOfWeek((RTCDate *) c);
            break;
        case 1:
            c = rtcWork.mUnk_08;
            c[0] = RtcBCD2HEX(SYSTEM_WORK_PTR->mRealTimeClock.mTime.mValue.mHour);
            c[1] = RtcBCD2HEX(SYSTEM_WORK_PTR->mRealTimeClock.mTime.mValue.mMinute);
            c[2] = RtcBCD2HEX(SYSTEM_WORK_PTR->mRealTimeClock.mTime.mValue.mSecond);
            break;
        case 2:
            c = rtcWork.mUnk_08;
            c[0] = RtcBCD2HEX(SYSTEM_WORK_PTR->mRealTimeClock.mWords[0] & 0xff);
            c[1] = RtcBCD2HEX(SYSTEM_WORK_PTR->mRealTimeClock.mDate.mMonth);
            c[2] = RtcBCD2HEX(SYSTEM_WORK_PTR->mRealTimeClock.mDate.mDay);
            c[3] = RTC_GetDayOfWeek((RTCDate *) c);
            c = rtcWork.mUnk_0c;
            c[0] = RtcBCD2HEX(SYSTEM_WORK_PTR->mRealTimeClock.mTime.mValue.mHour);
            c[1] = RtcBCD2HEX(SYSTEM_WORK_PTR->mRealTimeClock.mTime.mValue.mMinute);
            c[2] = RtcBCD2HEX(SYSTEM_WORK_PTR->mRealTimeClock.mTime.mValue.mSecond);
            break;
        case 6:
            c = rtcWork.mUnk_08;
            switch (SYSTEM_WORK_PTR->mRealTimeClock.mStatus2.mValue.mIntrMode) {
                case 4:
                    c[0] = 1;
                    break;
                default:
                    c[0] = 0;
                    break;
            }
            break;
        case 7:
            c = rtcWork.mUnk_08;
            if (SYSTEM_WORK_PTR->mRealTimeClock.mStatus2.mValue.mIntr2Mode) {
                c[0] = 1;
            } else {
                c[0] = 0;
            }
            break;
        case 8:
            c = rtcWork.mUnk_08;
            c[0] = SYSTEM_WORK_PTR->mRealTimeClock.mAlarm.mValue.mWeek;
            c[1] = RtcBCD2HEX(SYSTEM_WORK_PTR->mRealTimeClock.mAlarm.mValue.mHour);
            c[2] = RtcBCD2HEX(SYSTEM_WORK_PTR->mRealTimeClock.mAlarm.mValue.mMinute);
            c[3] = 0;
            if (SYSTEM_WORK_PTR->mRealTimeClock.mAlarm.mValue.mWe) {
                c[3] += 1;
            }
            if (SYSTEM_WORK_PTR->mRealTimeClock.mAlarm.mValue.mHe) {
                c[3] += 2;
            }
            if (SYSTEM_WORK_PTR->mRealTimeClock.mAlarm.mValue.mMe) {
                c[3] += 4;
            }
            break;
        case 9:
            if (rtcWork.mUnk_18 == 0) {
                if (rtcWork.mUnk_08[0] == 1) {
                    if (SYSTEM_WORK_PTR->mRealTimeClock.mStatus2.mValue.mIntrMode != 4) {
                        rtcWork.mUnk_18++;
                        SYSTEM_WORK_PTR->mRealTimeClock.mStatus2.mValue.mIntrMode = 4;
                        if (!RTCi_WriteRawStatus2Async()) {
                            rtcWork.mUnk_18 = 0;
                            d = 3;
                        }
                    }
                } else if (SYSTEM_WORK_PTR->mRealTimeClock.mStatus2.mValue.mIntrMode != 0) {
                    rtcWork.mUnk_18++;
                    SYSTEM_WORK_PTR->mRealTimeClock.mStatus2.mValue.mIntrMode = 0;
                    if (!RTCi_WriteRawStatus2Async()) {
                        rtcWork.mUnk_18 = 0;
                        d = 3;
                    }
                }
            } else {
                rtcWork.mUnk_18 = 0;
            }
            break;
        case 10:
            if (rtcWork.mUnk_18 == 0) {
                if (rtcWork.mUnk_08[0] == 1) {
                    if (!SYSTEM_WORK_PTR->mRealTimeClock.mStatus2.mValue.mIntr2Mode) {
                        rtcWork.mUnk_18++;
                        SYSTEM_WORK_PTR->mRealTimeClock.mStatus2.mValue.mIntr2Mode = 1;
                        if (!RTCi_WriteRawStatus2Async()) {
                            rtcWork.mUnk_18 = 0;
                            d = 3;
                        }
                    }
                } else if (SYSTEM_WORK_PTR->mRealTimeClock.mStatus2.mValue.mIntr2Mode) {
                    rtcWork.mUnk_18++;
                    SYSTEM_WORK_PTR->mRealTimeClock.mStatus2.mValue.mIntr2Mode = 0;
                    if (!RTCi_WriteRawStatus2Async()) {
                        rtcWork.mUnk_18 = 0;
                        d = 3;
                    }
                }
            } else {
                rtcWork.mUnk_18 = 0;
            }
            break;
        case 3:
        case 4:
        case 5:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
            break;
        default:
            rtcWork.mUnk_18 = 0;
            d = 4;
            break;
        }
    } else {
        rtcWork.mUnk_18 = 0;
        switch (e) {
        case 1:
            d = 4;
            break;
        case 2:
            d = 5;
            break;
        case 3:
            d = 1;
            break;
        case 0:
        case 4:
        default:
            d = 6;
            break;
        }
    }
    if (rtcWork.mUnk_18 == 0) {
        if (rtcWork.mUnk_00) {
            rtcWork.mUnk_00 = 0;
        }
        if (rtcWork.mUnk_04) {
            void (*f)(s32, s32) = rtcWork.mUnk_04;
            rtcWork.mUnk_04 = 0;
            f(d, rtcWork.mUnk_10);
        }
    }
}

u32 RtcBCD2HEX(u32 bcd) {
    u32 hex;
    u32 scale;
    s32 digitIndex;

    hex = 0;
    for (digitIndex = 0; digitIndex < 8; digitIndex++) {
        if (((bcd >> (digitIndex * 4)) & 0xf) >= 10) {
            return 0;
        }
    }
    scale = 1;
    for (digitIndex = 0; digitIndex < 8; digitIndex++) {
        hex += scale * ((bcd >> (digitIndex * 4)) & 0xf);
        scale *= 10;
    }
    return hex;
}

void RtcGetResultCallback(s32 a) {
    rtcWork.mUnk_20 = a;
}
