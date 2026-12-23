#include "ov130/window_fade.h"
#include "ov130/entry_code_menu.h"
#include "types.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "main/display_and_geometry_init.h"
#include "main/file_loading.h"
#include "main/second_startup_screen.h"
#include "main/set_next_and_loaded_object_id.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/common.h"
#include "interrupt_control.h"
#include "dma_copy_fill_wait_5.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/connection_callback_queue.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/archive_slots.h"
#include "ov130/common.h"
#include "registers.h"
#include "hblank_interrupt_and_texture_palette_size.h"

inline BrightnessFade::BrightnessFade() {
    mFadeLevel = 0;
    mFadeLevelPerFrame = 0;
}

inline BlendBrightnessFade::BlendBrightnessFade() {
    mIsPositiveBrightness = 0;
}

u16 gFadeOutColorDefault = 0x7fff;
u16 gFadeInColorDefault = 0x7fff;
// PORT: gKindChars0 is read from the ROM, see core/platform/sys_romdata.cpp

WindowFade::WindowFade() {
    ResetFade();
}

WindowFade::~WindowFade() {
    if (mIsHBlankActive == 1) {
        StopHBlankWindows();
    }
}

void WindowFade::StopHBlankWindows() {
    u16 previousMasterEnable = reg_OS_IME;
    reg_OS_IME = 0;
    OS_DisableIrqMask(2);
    GX_HBlankIntr(0);
    OS_SetIrqFunction(2, NULL);
    if (previousMasterEnable != 0) {
        reg_OS_IME;
        reg_OS_IME = 1;
    }
    reg_GX_DISPCNT &= ~0xe000;
    reg_GXS_DB_DISPCNT &= ~0xe000;
    if (mHasPendingFadeKind == 1) {
        mFadeKind = mPendingFadeKind;
        mHasPendingFadeKind = 0;
    }
}

s32 WindowFade::StartFadeIn(s32 stepDivisor, s32 unusedArgument) {
    if (mFadeKind == 1) {
        return BlendBrightnessFade::StartFadeIn(stepDivisor, unusedArgument);
    }
    if (mState == 0 || mState == WINDOW_FADE_STATE_FADED) {
        if (stepDivisor == 0) {
            mSpeedPerCall = 0x200000;
            mAccelerationPerCall = 0;
        } else {
            s32 frameCount;
            if (mFadeKind == 0) {
                frameCount = 45;
            } else {
                frameCount = 60;
            }
            mSpeedPerCall = 0x200000 / frameCount;
            mAccelerationPerCall = (mSpeedPerCall << 1) / frameCount;
            mSpeedPerCall = 0;
        }
        if (mFadeKind == 2) {
            FlushCacheRangeOrAll(&gFadeInColorKind2, 2);
            GX_LoadBGPltt(&gFadeInColorKind2, 0, 2);
            GXS_LoadBGPltt(&gFadeInColorKind2, 0, 2);
        } else {
            FlushCacheRangeOrAll(&gFadeInColorDefault, 2);
            GX_LoadBGPltt(&gFadeInColorDefault, 0, 2);
            GXS_LoadBGPltt(&gFadeInColorDefault, 0, 2);
        }
        mFadeLevel = 0;
        reg_G2_WIN0H = 0x7f7f;
        reg_G2_WIN0V = 192;
        reg_G2S_DB_WIN0H = 0x7f7f;
        reg_G2S_DB_WIN0V = 192;
        reg_G2_WIN1H = 0x8080;
        reg_G2_WIN1V = 192;
        reg_G2S_DB_WIN1H = 0x8080;
        reg_G2S_DB_WIN1V = 192;
        mState = WINDOW_FADE_STATE_FADING_IN;
        ResetWindows();
        u16 previousMasterEnable = reg_OS_IME;
        reg_OS_IME = 0;
        OS_SetIrqFunction(2, (void (*)(u32)) HBlankWindowHandler);
        OS_EnableIrqMask(2);
        GX_HBlankIntr(1);
        if (previousMasterEnable != 0) {
            reg_OS_IME;
            reg_OS_IME = 1;
        }
        mIsHBlankActive = 1;
        gUnreadIsWindowActive = 1;
        return 0;
    }
    if (mState == WINDOW_FADE_STATE_CLEAR) {
        return 1;
    }
    mState = WINDOW_FADE_STATE_FADING_IN;
    gUnreadIsWindowActive = 1;
    return 0;
}

s32 WindowFade::StartFadeOut(s32 stepDivisor, s32 unusedArgument) {
    u16 previousMasterEnable;
    if (mState == 0 || mState == WINDOW_FADE_STATE_CLEAR) {
        if (mFadeKind == 1) {
            return BlendBrightnessFade::StartFadeOut(stepDivisor, unusedArgument);
        }
        if (stepDivisor == 0) {
            mSpeedPerCall = -0x200000;
            mAccelerationPerCall = 0;
        } else {
            s32 frameCount;
            if (mFadeKind == 0) {
                frameCount = 45;
            } else {
                frameCount = 60;
            }
            mSpeedPerCall = -0x200000 / frameCount;
            mAccelerationPerCall = (-mSpeedPerCall << 1) / frameCount;
            mSpeedPerCall = mSpeedPerCall << 1;
        }
        if (mFadeKind == 2) {
            FlushCacheRangeOrAll(&gFadeOutColorKind2, 2);
            GX_LoadBGPltt(&gFadeOutColorKind2, 0, 2);
            GXS_LoadBGPltt(&gFadeOutColorKind2, 0, 2);
        } else {
            FlushCacheRangeOrAll(&gFadeOutColorDefault, 2);
            GX_LoadBGPltt(&gFadeOutColorDefault, 0, 2);
            GXS_LoadBGPltt(&gFadeOutColorDefault, 0, 2);
        }
        mFadeLevel = 0x200000;
        reg_G2_WIN0H = 127;
        reg_G2_WIN0V = 192;
        reg_G2S_DB_WIN0H = 127;
        reg_G2S_DB_WIN0V = 192;
        reg_G2_WIN1H = 0x80ff;
        reg_G2_WIN1V = 192;
        reg_G2S_DB_WIN1H = 0x80ff;
        reg_G2S_DB_WIN1V = 192;
        mState = WINDOW_FADE_STATE_FADING_OUT;
        ResetWindows();
        previousMasterEnable = reg_OS_IME;
        reg_OS_IME = 0;
        OS_SetIrqFunction(2, (void (*)(u32)) HBlankWindowHandler);
        OS_EnableIrqMask(2);
        GX_HBlankIntr(1);
        if (previousMasterEnable != 0) {
            reg_OS_IME;
            reg_OS_IME = 1;
        }
        mIsHBlankActive = 1;
        gUnreadIsWindowActive = 1;
        return 0;
    }
    if (mState == WINDOW_FADE_STATE_FADED) {
        return 1;
    }
    mState = WINDOW_FADE_STATE_FADING_OUT;
    gUnreadIsWindowActive = 1;
    return 0;
}

void WindowFade::ResetWindows() {
    u32 windowInsideMask;
    mUnk_0e = 1;
    windowInsideMask = reg_G2_WININ & ~0x3f | 0x1f;
    windowInsideMask |= 0x20;
    reg_G2_WININ = windowInsideMask;
    windowInsideMask = reg_G2S_DB_WININ & ~0x3f | 0x1f;
    windowInsideMask |= 0x20;
    reg_G2S_DB_WININ = windowInsideMask;
    windowInsideMask = reg_G2_WININ & ~0x3f00 | 0x1f00;
    windowInsideMask |= 0x2000;
    reg_G2_WININ = windowInsideMask;
    windowInsideMask = reg_G2S_DB_WININ & ~0x3f00 | 0x1f00;
    windowInsideMask |= 0x2000;
    reg_G2S_DB_WININ = windowInsideMask;
    reg_G2_WINOUT &= ~0x3f;
    reg_G2S_DB_WINOUT &= ~0x3f;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0xe000 | 0x6000;
    if (gIsSubBgCaptureSetUp != 0) {
        reg_GXS_DB_DISPCNT &= ~0xe000;
    } else {
        reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & ~0xe000 | 0x6000;
    }
    gShownWindowEdgeTableIndex = 0;
    gBuiltWindowEdgeTableIndex = 0;
    RefreshWindowTable();
    gShownWindowEdgeTableIndex = 1;
    gBuiltWindowEdgeTableIndex = 1;
    gWindowFirstRowWritten = 0;
    RefreshWindowTable();
    if ((reg_G2_BLDCNT & 0x80) == 0x80) {
        reg_G2_BLDCNT = 0;
    }
    if ((reg_G2S_DB_BLDCNT & 0x80) == 0x80) {
        reg_G2S_DB_BLDCNT = 0;
    }
}

void WindowFade::UpdateFade() {
    if (mFadeKind == 1) {
        BlendBrightnessFade::UpdateFade();
        return;
    }
    switch (mState) {
        case 0:
            return;
        case WINDOW_FADE_STATE_FADING_IN: {
            BOOL canAdvance = (gConnectionState != CONNECTION_STATE_NOP_HANDLER || gConnectionStep == 0);
            if (canAdvance != 0) {
                mFadeLevel += mSpeedPerCall;
                mSpeedPerCall += mAccelerationPerCall;
                if (mFadeLevel >= 0x200000) {
                    mFadeLevel = 0x200000;
                    mIsHBlankActive = 0;
                    StopHBlankWindows();
                    mState = WINDOW_FADE_STATE_CLEAR;
                    gUnreadIsWindowActive = 0;
                }
            }
            break;
        }
        case WINDOW_FADE_STATE_CLEAR:
            return;
        case WINDOW_FADE_STATE_FADING_OUT: {
            BOOL canAdvance = (gConnectionState != CONNECTION_STATE_NOP_HANDLER || gConnectionStep == 0);
            if (canAdvance != 0) {
                mFadeLevel += mSpeedPerCall;
                mSpeedPerCall += mAccelerationPerCall;
                if (mFadeLevel <= 0) {
                    mFadeLevel = 0;
                    mIsHBlankActive = 0;
                    s32 brightnessFactor;
                    if (mFadeKind == 0) {
                        brightnessFactor = 16;
                    } else {
                        brightnessFactor = -16;
                    }
                    G2x_SetBlendBrightness_(&reg_G2_BLDCNT, 63, brightnessFactor);
                    G2x_SetBlendBrightness_(&reg_G2S_DB_BLDCNT, 63, brightnessFactor);
                    StopHBlankWindows();
                    mState = WINDOW_FADE_STATE_FADED;
                    gUnreadIsWindowActive = 0;
                }
            }
            break;
        }
        case WINDOW_FADE_STATE_FADED:
        default:
            return;
    }
    RefreshWindowTable();
}

void WriteFirstWindowRow(void) {
    gShownWindowEdgeTableIndex = gBuiltWindowEdgeTableIndex;
    MIi_CpuCopy32(gWindowEdgeTables[gShownWindowEdgeTableIndex], (u32 *) &reg_G2_WIN0H, 4);
    MIi_CpuCopy32(gWindowEdgeTables[gShownWindowEdgeTableIndex], (u32 *) &reg_G2S_DB_WIN0H, 4);
    gWindowFirstRowWritten = 1;
}

void HBlankWindowHandler(void) {
    u32 nextScanline;
    u32 sharedMemory;
    sharedMemory = (u32) gWordBase;
    sharedMemory = (s32) sharedMemory;
    ((u32 *) (sharedMemory + 0x3000))[0x3fe] = ((u32 *) ((u32) gWordBase + 0x3000))[0x3fe] | 2;
    nextScanline = reg_GX_VCOUNT + 1;
    if ((s32) nextScanline >= 192) {
        if (gWindowFirstRowWritten == 1) {
            return;
        }
        WriteFirstWindowRow();
        return;
    }
    if ((reg_GX_DISPSTAT & 2) == 0) {
        return;
    }
    MIi_CpuCopy32(gWindowEdgeTables[gShownWindowEdgeTableIndex] + nextScanline, (u32 *) &reg_G2_WIN0H, 4);
    MIi_CpuCopy32(gWindowEdgeTables[gShownWindowEdgeTableIndex] + nextScanline, (u32 *) &reg_G2S_DB_WIN0H, 4);
    gWindowFirstRowWritten = 0;
}

void WindowFade::RefreshWindowTable() {
    if (mFadeKind == 2) {
        RefreshCircleTable();
    } else {
        RefreshCurveTable();
    }
}

void WindowFade::RefreshCurveTable() {
    s32 tableIndex;
    s32 scanline;
    s32 position;
    s32 positionPerScanline;
    WindowEdgeRow *table;
    s32 level;
    tableIndex = gShownWindowEdgeTableIndex == 0 ? 1 : 0;
    table = gWindowEdgeTables[tableIndex];
    scanline = 0;
    MIi_CpuClear32(0x80807f7f, table, 768);
    level = mFadeLevel;
    if (level > 0) {
        position = (s32) (((s64) -96 << 32) / level) + 0x100000;
        s64 wideLevel = level;
        positionPerScanline = (s32) (((s64) 1 << 32) / wideLevel);
        while (position < 0) {
            if (scanline >= 192) {
                break;
            }
            position += positionPerScanline;
            scanline++;
        }
        s32 curveOffset = (s32) ((wideLevel * ((s64) position * 0x532d)) / ((s64) 256 << 32));
        while (position < 0xb0e00) {
            if (scanline >= 192) {
                break;
            }
            curveOffset += 83;
            s32 leftEdge = (32768 - curveOffset) / 256;
            if (leftEdge < 0) {
                leftEdge = 0;
            }
            if (leftEdge > 127) {
                leftEdge = 127;
            }
            table[scanline].mSecondLeftEdge = leftEdge;
            table[scanline].mFirstRightEdge = 256 - table[scanline].mSecondLeftEdge;
            position += positionPerScanline;
            scanline++;
        }
        curveOffset = (s32) (((s64) mFadeLevel * 0x0f37292c) / ((s64) 1 << 32));
        while (position < 0x11e200) {
            if (scanline >= 192) {
                break;
            }
            curveOffset -= 352;
            s32 leftEdge = (32768 - curveOffset) / 256;
            if (leftEdge < 0) {
                leftEdge = 0;
            }
            if (leftEdge > 127) {
                leftEdge = 127;
            }
            table[scanline].mSecondLeftEdge = leftEdge;
            table[scanline].mFirstRightEdge = 256 - table[scanline].mSecondLeftEdge;
            position += positionPerScanline;
            scanline++;
        }
        while (position < 0x161d00) {
            if (scanline >= 192) {
                break;
            }
            curveOffset += 83;
            s32 leftEdge = (32768 - curveOffset) / 256;
            if (leftEdge < 0) {
                leftEdge = 0;
            }
            if (leftEdge > 127) {
                leftEdge = 127;
            }
            table[scanline].mSecondLeftEdge = leftEdge;
            table[scanline].mFirstRightEdge = 256 - table[scanline].mSecondLeftEdge;
            position += positionPerScanline;
            scanline++;
        }
        s32 innerOffset = 0;
        while (position < 0x1cf200) {
            if (scanline >= 192) {
                break;
            }
            curveOffset += 83;
            s32 leftEdge = (32768 - curveOffset) / 256;
            innerOffset += 352;
            s32 innerEdge = (32768 - innerOffset) / 256;
            if (leftEdge < 0) {
                leftEdge = 0;
            }
            if (leftEdge > 127) {
                leftEdge = 127;
            }
            if (innerEdge < leftEdge) {
                innerEdge = leftEdge;
            }
            if (innerEdge > 127) {
                innerEdge = 127;
            }
            table[scanline].mSecondLeftEdge = leftEdge;
            table[scanline].mSecondRightEdge = innerEdge;
            table[scanline].mFirstLeftEdge = 256 - table[scanline].mSecondRightEdge;
            table[scanline].mFirstRightEdge = 256 - table[scanline].mSecondLeftEdge;
            position += positionPerScanline;
            scanline++;
        }
    }
    FlushCacheRangeOrAll(gWindowEdgeTables, 1536);
    gBuiltWindowEdgeTableIndex = tableIndex;
}

void WindowFade::RefreshCircleTable() {
    s32 radius;
    s32 scanline;
    s32 tableIndex = gShownWindowEdgeTableIndex == 0 ? 1 : 0;
    MIi_CpuClear32(0x80807f7f, gWindowEdgeTables[tableIndex], 768);
    radius = mFadeLevel >> 12;
    WindowEdgeRow *table = gWindowEdgeTables[tableIndex];
    for (scanline = 0; scanline < 96; scanline++) {
        if (96 - radius <= scanline) {
            s32 depth = scanline - 96 + radius;
            s32 halfChord = ComputeSquareRoot((s64) (depth * (radius * 2 - depth)));
            s32 leftEdge = 128 - halfChord;
            if (leftEdge < 0) {
                leftEdge = 0;
            }
            s32 rightEdge = halfChord + 128;
            if (rightEdge > 255) {
                rightEdge = 0;
            }
            table[scanline].mSecondLeftEdge = leftEdge;
            table[scanline].mFirstRightEdge = rightEdge;
        }
    }
    s32 sourceScanline = 95;
    s32 mirrorScanline;
    for (mirrorScanline = 0; mirrorScanline < 96; mirrorScanline++, sourceScanline--) {
        table[mirrorScanline + 96].mFirstRightEdge = table[sourceScanline].mFirstRightEdge;
        table[mirrorScanline + 96].mSecondLeftEdge = table[sourceScanline].mSecondLeftEdge;
    }
    FlushCacheRangeOrAll(gWindowEdgeTables, 1536);
    gBuiltWindowEdgeTableIndex = tableIndex;
}

BOOL WindowFade::IsFadeClear() {
    if (mFadeKind == 1) {
        return BlendBrightnessFade::IsFadeClear();
    }
    if (mState == 0 || mFadeLevel >= 0x200000) {
        return TRUE;
    }
    return FALSE;
}

BOOL WindowFade::IsFaded() {
    if (mFadeKind == 1) {
        return BlendBrightnessFade::IsFaded();
    }
    if (mState == 0 || mFadeLevel <= 0) {
        return TRUE;
    }
    return FALSE;
}

BOOL WindowFade::IsFading() {
    if (mFadeKind == 1) {
        return BlendBrightnessFade::IsFading();
    }
    if (IsFadeClear() == 0 && IsFaded() == 0) {
        return TRUE;
    }
    return FALSE;
}

void StopAndResetWindowFade(void) {
    if (gWindowFade.mIsHBlankActive == 1) {
        gWindowFade.StopHBlankWindows();
    }
    gWindowFade.ResetFade();
}

void WindowFade::ResetFade() {
    mIsHBlankActive = 0;
    mUnk_0e = 1;
    mState = 0;
    mFadeLevel = 0;
    mSpeedPerCall = 0;
    mAccelerationPerCall = 0;
    mFadeKind = 0;
    mPendingFadeKind = mFadeKind;
    mHasPendingFadeKind = 0;
}

void WindowFade::SetFaded() {
    BlendBrightnessFade::SetFaded();
}

void WindowFade::SetFadeClear() {
    BlendBrightnessFade::SetFadeClear();
}

void WindowFade::RequestFadeKind(s32 fadeKind) {
    if (fadeKind == mFadeKind) {
        mHasPendingFadeKind = 0;
        return;
    }
    if (IsFading() != 0) {
        mPendingFadeKind = fadeKind;
        mHasPendingFadeKind = 1;
    } else {
        mFadeKind = fadeKind;
        mHasPendingFadeKind = 0;
    }
}

u8 gIsSubBgCaptureSetUp;

u8 gIsWindowFadePending;

u16 gFadeOutColorKind2;

volatile u8 gWindowFirstRowWritten;

u16 gFadeInColorKind2;

volatile s32 gShownWindowEdgeTableIndex;

volatile s32 gBuiltWindowEdgeTableIndex;

WindowEdgeRow gWindowEdgeTables[2][192];

WindowFade gWindowFade;
