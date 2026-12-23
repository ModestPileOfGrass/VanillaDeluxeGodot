#include "touch_panel_sampling.h"
#include "arm_fifo_messaging.h"
#include "fifo_callback_and_command_translation.h"
#include "digest_hmac_overlay_hash.h"
#include "main/halt_with_registers.h"
#include "autoload_3/touch_panel_state.h"
#include "wireless_system_commands.h"
#include "dma_copy_fill_wait.h"
#include "dma_copy_fill_wait_5.h"
#include "registers.h"

void TPi_TpCallback(u32 tag, u32 data, u32 err) {
    u32 f;
    u32 g;
    u16 h;
    Unk0206c200 d;
    Unk0206c200 e;
    TPData *i;

    h = data;
    f = (u32) ((h & 0x7f00) << 8) >> 16;
    if (err != 0) {
        gTouchPanelState.mUnk_34 |= 1 << f;
        if (gTouchPanelState.mUnk_00 != 0) {
            gTouchPanelState.mUnk_00(f, 4, 0);
        }
        return;
    }
    if (f == 0x10) {
        gTouchPanelState.mUnk_0c++;
        if (gTouchPanelState.mUnk_0c >= gTouchPanelState.mUnk_14) {
            gTouchPanelState.mUnk_0c = 0;
        }
        d.mUnk_00 = *(u16 *) HW_PTR(0x027fffaa);
        i = &gTouchPanelState.mUnk_10[gTouchPanelState.mUnk_0c];
        d.mUnk_02 = *(u16 *) HW_PTR(0x027fffac);
        i->mX = d.mUnk_00_0;
        i->mY = d.mUnk_00_12;
        i->mTouch = (u8) d.mUnk_00_24;
        i->mValidity = (u8) d.mUnk_00_25;
        if (gTouchPanelState.mUnk_00 != 0) {
            gTouchPanelState.mUnk_00(f, 0, (u8) gTouchPanelState.mUnk_0c);
        }
        return;
    }
    if ((data & 0x1000000) == 0) {
        return;
    }
    switch (h & 0xff) {
        case 0:
            switch (f) {
            case 0:
                e.mUnk_00 = *(u16 *) HW_PTR(0x027fffaa);
                e.mUnk_02 = *(u16 *) HW_PTR(0x027fffac);
                gTouchPanelState.mUnk_32 = 0;
                gTouchPanelState.mUnk_04 = e.mUnk_00_0;
                gTouchPanelState.mUnk_06 = e.mUnk_00_12;
                gTouchPanelState.mUnk_08 = (u8) e.mUnk_00_24;
                gTouchPanelState.mUnk_0a = (u8) e.mUnk_00_25;
                break;
            case 1:
                gTouchPanelState.mUnk_32 = 2;
                break;
            case 2:
                gTouchPanelState.mUnk_32 = 0;
                break;
            }
            gTouchPanelState.mUnk_36 &= ~(1 << f);
            if (gTouchPanelState.mUnk_00 != 0) {
                gTouchPanelState.mUnk_00(f, 0, 0);
            }
            break;
        case 4:
            g = 3;
            goto L1;
        case 2:
            g = 1;
            goto L1;
        case 3:
            g = 2;
        L1:
            gTouchPanelState.mUnk_34 |= 1 << f;
            gTouchPanelState.mUnk_36 &= ~(1 << f);
            if (gTouchPanelState.mUnk_00 != 0) {
                gTouchPanelState.mUnk_00(f, (u8) g, 0);
            }
            break;
        default:
            HaltWithRegisters();
            break;
    }
}

void TP_Init(void) {
    if (gTouchPanelInitialized != 0) {
        return;
    }
    gTouchPanelInitialized = 1;
    PXI_Init();
    gTouchPanelState.mUnk_32 = 0;
    gTouchPanelState.mUnk_36 = 0;
    gTouchPanelState.mUnk_0c = 0;
    gTouchPanelState.mUnk_00 = 0;
    gTouchPanelState.mUnk_10 = 0;
    gTouchPanelState.mUnk_30 = 0;
    gTouchPanelState.mUnk_34 = 0;
    while (PXI_IsCallbackReady(6, 1) == 0) {
    }
    PXI_SetFifoRecvCallback(6, (void (*)(u32 a, u32 b))TPi_TpCallback);
}

u32 TP_CalcCalibrateParam(TPCalibrateParam *calibrate, u16 rawX1, u16 rawY1, u16 dx1, u16 dy1, u16 rawX2, u16 rawY2,
                          u16 dx2, u16 dy2);

// Computes the calibration from the values stored in the shared block; zeroes it when there are none or they are
// refused.
BOOL TP_GetUserInfo(TPCalibrateParam *calibrate) {
    NvramUserInfo *info = &SYSTEM_WORK_PTR->mNvramUserInfo;
    u16 rawX1;
    u16 rawY1;
    u16 rawX2;
    u16 rawY2;
    u16 dx1;
    u16 dy1;
    u16 dx2;
    u16 dy2;

    rawX1 = info->mRawX1;
    rawY1 = info->mRawY1;
    dx1 = info->mDx1;
    dy1 = info->mDy1;
    rawX2 = info->mRawX2;
    rawY2 = info->mRawY2;
    dx2 = info->mDx2;
    dy2 = info->mDy2;
    if ((rawX1 == 0 && rawX2 == 0 && rawY1 == 0 && rawY2 == 0) ||
        TP_CalcCalibrateParam(calibrate, rawX1, rawY1, dx1, dy1, rawX2, rawY2, dx2, dy2) != 0) {
        calibrate->mX0 = 0;
        calibrate->mY0 = 0;
        calibrate->mXDotSize = 0;
        calibrate->mYDotSize = 0;
        return TRUE;
    }
    return TRUE;
}

void TP_SetCalibrateParam(TPCalibrateParam *param) {
    OSIntrMode b;
    s32 c;
    s32 d;

    if (param == 0) {
        gTouchPanelState.mUnk_30 = 0;
        return;
    }
    b = OS_DisableInterrupts();
    c = param->mXDotSize;
    if (c != 0) {
        reg_CP_DIVCNT = 0;
        reg_CP_DIV_NUMER_L = 0x10000000;
        reg_CP_DIV_DENOM = (u32) c;
        gTouchPanelState.mUnk_18.mUnk_00 = param->mX0;
        gTouchPanelState.mUnk_18.mUnk_04 = param->mXDotSize;
        while (reg_CP_DIVCNT & REG_CP_DIVCNT_BUSY_MASK) {
        }
        gTouchPanelState.mUnk_18.mUnk_08 = reg_CP_DIV_RESULT_L;
    } else {
        gTouchPanelState.mUnk_18.mUnk_00 = 0;
        gTouchPanelState.mUnk_18.mUnk_04 = 0;
        gTouchPanelState.mUnk_18.mUnk_08 = 0;
    }
    d = param->mYDotSize;
    if (d != 0) {
        reg_CP_DIVCNT = 0;
        reg_CP_DIV_NUMER_L = 0x10000000;
        reg_CP_DIV_DENOM = (u32) d;
        gTouchPanelState.mUnk_18.mUnk_0c = param->mY0;
        gTouchPanelState.mUnk_18.mUnk_10 = param->mYDotSize;
        while (reg_CP_DIVCNT & REG_CP_DIVCNT_BUSY_MASK) {
        }
        gTouchPanelState.mUnk_18.mUnk_14 = reg_CP_DIV_RESULT_L;
    } else {
        gTouchPanelState.mUnk_18.mUnk_0c = 0;
        gTouchPanelState.mUnk_18.mUnk_10 = 0;
        gTouchPanelState.mUnk_18.mUnk_14 = 0;
    }
    OS_RestoreInterrupts(b);
    gTouchPanelState.mUnk_30 = 1;
}

void TP_RequestAutoSamplingStartAsync(u32 vcount, u32 frequence, TPData *samplingBufs, u32 bufSize) {
    OSIntrMode e;
    u32 f;
    u32 g;

    gTouchPanelState.mUnk_10 = samplingBufs;
    gTouchPanelState.mUnk_0c = 0;
    gTouchPanelState.mUnk_0e = frequence;
    gTouchPanelState.mUnk_14 = bufSize;
    for (g = 0; g < bufSize; g++) {
        gTouchPanelState.mUnk_10[g].mTouch = 0;
    }
    e = OS_DisableInterrupts();
    if (PXI_SendWordByFifo(6, (frequence & 0xff) | 0x02000100, 0) < 0) {
        f = 0;
    } else {
        if (PXI_SendWordByFifo(6, vcount | 0x01010000, 0) < 0) {
            f = 0;
        } else {
            f = 1;
        }
    }
    if ((u8) f == 0) {
        OS_RestoreInterrupts(e);
        gTouchPanelState.mUnk_34 |= 2;
        if (gTouchPanelState.mUnk_00 != 0) {
            gTouchPanelState.mUnk_00(1, 4, 0);
        }
    } else {
        gTouchPanelState.mUnk_36 |= 2;
        gTouchPanelState.mUnk_34 &= ~2;
        OS_RestoreInterrupts(e);
    }
}

u32 TP_GetLatestIndexInAuto(void) {
    return gTouchPanelState.mUnk_0c;
}

u32 TP_CalcCalibrateParam(TPCalibrateParam *calibrate, u16 rawX1, u16 rawY1, u16 dx1, u16 dy1, u16 rawX2, u16 rawY2,
                          u16 dx2, u16 dy2) {
    s32 rxWidth;
    s32 dxWidth;
    s32 ryWidth;
    u32 dyWidth;
    s32 value;
    OSIntrMode enabled;

    if (rawX1 >= 0x1000 || rawY1 >= 0x1000 || rawX2 >= 0x1000 || rawY2 >= 0x1000) {
        return 1;
    }
    if (dx1 >= 0x100 || dx2 >= 0x100 || dy1 >= 0xc0 || dy2 >= 0xc0) {
        return 1;
    }
    if (dx1 == dx2 || dy1 == dy2 || rawX1 == rawX2 || rawY1 == rawY2) {
        return 1;
    }
    enabled = OS_DisableInterrupts();
    reg_CP_DIVCNT = 0;
    reg_CP_DIV_NUMER_L = (rawX1 - rawX2) << 8;
    reg_CP_DIV_DENOM = (u32) (dx1 - dx2);
    ryWidth = rawY1 - rawY2;
    dyWidth = dy1 - dy2;
    while (reg_CP_DIVCNT & REG_CP_DIVCNT_BUSY_MASK) {
    }
    value = reg_CP_DIV_RESULT_L;
    reg_CP_DIVCNT = 0;
    reg_CP_DIV_NUMER_L = ryWidth << 8;
    reg_CP_DIV_DENOM = dyWidth;
    if (value >= 0x8000 || value < -0x8000) {
        OS_RestoreInterrupts(enabled);
        return 1;
    }
    calibrate->mXDotSize = value;
    value = (s16) ((((rawX1 + rawX2) << 8) - calibrate->mXDotSize * (dx1 + dx2)) >> 7);
    if (value >= 0x8000 || value < -0x8000) {
        OS_RestoreInterrupts(enabled);
        return 1;
    }
    calibrate->mX0 = value;
    while (reg_CP_DIVCNT & REG_CP_DIVCNT_BUSY_MASK) {
    }
    value = reg_CP_DIV_RESULT_L;
    OS_RestoreInterrupts(enabled);
    if (value >= 0x8000 || value < -0x8000) {
        return 1;
    }
    calibrate->mYDotSize = value;
    value = (s16) ((((rawY1 + rawY2) << 8) - calibrate->mYDotSize * (dy1 + dy2)) >> 7);
    if (value >= 0x8000 || value < -0x8000) {
        return 1;
    }
    calibrate->mY0 = value;
    return 0;
}

void TP_GetCalibratedPoint(TPData *disp, TPData *raw) {
    Unk02096178Calib *c;

    if (gTouchPanelState.mUnk_30 == 0) {
        *disp = *raw;
        return;
    }
    c = &gTouchPanelState.mUnk_18;
    disp->mTouch = raw->mTouch;
    disp->mValidity = raw->mValidity;
    if (raw->mTouch == 0) {
        disp->mX = 0;
        disp->mY = 0;
        return;
    }
    disp->mX = ((s64) ((u16) raw->mX << 2) - c->mUnk_00) * c->mUnk_08 >> 22;
    if (disp->mX < 0) {
        disp->mX = 0;
    } else if (disp->mX > 255) {
        disp->mX = 255;
    }
    disp->mY = ((s64) ((u16) raw->mY << 2) - c->mUnk_0c) * c->mUnk_14 >> 22;
    if (disp->mY < 0) {
        disp->mY = 0;
    } else if (disp->mY > 191) {
        disp->mY = 191;
    }
}

void TP_WaitBusy(u32 commandFlgs) {
    do {
    } while (gTouchPanelState.mUnk_36 & commandFlgs);
}

u32 TP_CheckError(u32 commandFlgs) {
    return gTouchPanelState.mUnk_34 & commandFlgs;
}
