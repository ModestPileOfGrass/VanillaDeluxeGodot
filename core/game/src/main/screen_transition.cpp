#include "main/screen_transition.h"
#include "registers.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "interrupt_control.h"
#include "hblank_interrupt_and_texture_palette_size.h"
#include "dma_copy_fill_wait_5.h"
#include "fixed_vector_math_3.h"
#include "timing.h"

static inline BOOL IsFadeInNotBusy(u8 levelFlags) {
    return (levelFlags & 1) == 0;
}

u32 gCircleEdgeTable[192] = {
    0xc0000, 0xbfff5, 0xbffd5, 0xbffa0, 0xbff55, 0xbfef5, 0xbfe80, 0xbfdf5, 0xbfd55, 0xbfca0, 0xbfbd5, 0xbfaf4, 0xbf9fe,
    0xbf8f3, 0xbf7d3, 0xbf69c, 0xbf551, 0xbf3ef, 0xbf278, 0xbf0ec, 0xbef4a, 0xbed92, 0xbebc4, 0xbe9e1, 0xbe7e8, 0xbe5d9,
    0xbe3b4, 0xbe179, 0xbdf28, 0xbdcc2, 0xbda45, 0xbd7b2, 0xbd508, 0xbd249, 0xbcf73, 0xbcc87, 0xbc984, 0xbc66b, 0xbc33b,
    0xbbff5, 0xbbc98, 0xbb924, 0xbb599, 0xbb1f8, 0xbae3f, 0xbaa6f, 0xba688, 0xba289, 0xb9e74, 0xb9a46, 0xb9601, 0xb91a5,
    0xb8d30, 0xb88a4, 0xb83ff, 0xb7f43, 0xb7a6e, 0xb7581, 0xb707b, 0xb6b5d, 0xb6626, 0xb60d6, 0xb5b6d, 0xb55eb, 0xb504f,
    0xb4a9a, 0xb44cc, 0xb3ee4, 0xb38e1, 0xb32c5, 0xb2c8e, 0xb263e, 0xb1fd2, 0xb194c, 0xb12aa, 0xb0bee, 0xb0516, 0xafe23,
    0xaf714, 0xaefe9, 0xae8a1, 0xae13e, 0xad9bd, 0xad220, 0xaca66, 0xac28f, 0xaba99, 0xab286, 0xaaa55, 0xaa206, 0xa9998,
    0xa910b, 0xa885e, 0xa7f92, 0xa76a7, 0xa6d9b, 0xa646e, 0xa5b21, 0xa51b2, 0xa4822, 0xa3e70, 0xa349c, 0xa2aa5, 0xa208b,
    0xa164e, 0xa0bec, 0xa0166, 0x9f6bc, 0x9ebec, 0x9e0f6, 0x9d5da, 0x9ca98, 0x9bf2e, 0x9b39c, 0x9a7e2, 0x99bff, 0x98ff3,
    0x983bc, 0x9775a, 0x96acd, 0x95e14, 0x9512e, 0x9441b, 0x936d9, 0x92968, 0x91bc7, 0x90df5, 0x8fff2, 0x8f1bc, 0x8e352,
    0x8d4b4, 0x8c5e1, 0x8b6d7, 0x8a795, 0x8981a, 0x88865, 0x87875, 0x86848, 0x857dd, 0x84733, 0x83648, 0x8251a, 0x813a8,
    0x801f0, 0x7eff0, 0x7dda6, 0x7cb11, 0x7b82e, 0x7a4fa, 0x79174, 0x77d99, 0x76966, 0x754d9, 0x73fee, 0x72aa3, 0x714f3,
    0x6fedb, 0x6e858, 0x6d165, 0x6b9fd, 0x6a21d, 0x689be, 0x670db, 0x6576e, 0x63d70, 0x622db, 0x607a6, 0x5ebc9, 0x5cf3a,
    0x5b1ef, 0x593dc, 0x574f5, 0x5552b, 0x5346d, 0x512aa, 0x4efcc, 0x4cbbc, 0x4a65c, 0x47f8e, 0x4572a, 0x42d03, 0x400e0,
    0x3d27d, 0x3a184, 0x36d86, 0x335f0, 0x2f9fa, 0x2b881, 0x26fcb, 0x21cef, 0x1ba40, 0x13920};

BOOL ScreenTransition::StartFadeIn(s32 frames, s32 slot) {
    s32 currentSlot;
    s32 overrideFrames;
    u8 *levelFlagsPtr;

    overrideFrames = gTransitionFrameCountOverride;
    if (overrideFrames != 0) {
        frames = overrideFrames;
    }
    levelFlagsPtr = &mLevelFlags[slot];
    currentSlot = gCurrentSlot;
    if (!(*levelFlagsPtr & 2)) {
        *levelFlagsPtr = 3;
        if (frames == 0) {
            mLevelPerFrame[slot] = -0x1000;
        } else {
            mLevelPerFrame[slot] = FX_Div(-0x1000, frames << 12);
        }
        if (slot == currentSlot && (u8) (mScreenFlags[slot] & SCREEN_TRANSITION_FLAG_MAIN_SCREEN) != 0) {
            reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | (gDispcntLayerBits << 8);
            switch (mMode) {
                case SCREEN_TRANSITION_MODE_WINDOW_INSETS:
                    SetupHBlankWindows(1, slot);
                    break;
                case SCREEN_TRANSITION_MODE_DRAWN_MODEL:
                    mDisplayRestoreTimer = 4;
                    gTransitionModelSlotBits |= 1 << slot;
                    reg_GX_DISPCNT &= ~0x1f00;
                    break;
            }
        }
    }
    return IsFadeInNotBusy(*levelFlagsPtr) != 0;
}

BOOL ScreenTransition::StartFadeOutBothSlots(s32 frames) {
    s32 i;

    for (i = 0; i < 2; i++) {
        StartFadeOut(frames, i);
    }
    return IsAnySlotNotFadingOut() != 0;
}

static inline BOOL IsFadeOutNotBusy(u8 levelFlags) {
    return (levelFlags & 8) == 0;
}

BOOL ScreenTransition::StartFadeOut(s32 frames, s32 slot) {
    s32 currentSlot;
    s32 overrideFrames;
    u8 *levelFlagsPtr;

    overrideFrames = gTransitionFrameCountOverride;
    if (overrideFrames != 0) {
        frames = overrideFrames;
    }
    levelFlagsPtr = &mLevelFlags[slot];
    currentSlot = gCurrentSlot;
    if (!(*levelFlagsPtr & 0x10)) {
        *levelFlagsPtr = 0x18;
        if (frames == 0) {
            mLevelPerFrame[slot] = 0x1000;
        } else {
            mLevelPerFrame[slot] = FX_Div(0x1000, frames << 12);
        }
        if (slot == currentSlot && (u8) (mScreenFlags[slot] & SCREEN_TRANSITION_FLAG_MAIN_SCREEN) != 0) {
            switch (mMode) {
                case SCREEN_TRANSITION_MODE_WINDOW_INSETS:
                    SetupHBlankWindows(8, slot);
                    break;
                case SCREEN_TRANSITION_MODE_DRAWN_MODEL:
                    gTransitionModelSlotBits |= 1 << slot;
                    break;
            }
        }
    }
    return IsFadeOutNotBusy(*levelFlagsPtr) != 0;
}

u32 ScreenTransition::IsAnySlotNotFadingIn() {
    u32 anyNotBusy;
    s32 i;

    anyNotBusy = 0;
    for (i = 0; i < 2; i++) {
        anyNotBusy |= (mLevelFlags[i] & SCREEN_TRANSITION_FLAG_FADE_IN_BUSY) == 0;
    }
    return anyNotBusy;
}

u32 ScreenTransition::IsAnySlotNotFadingOut() {
    u32 anyNotBusy;
    s32 i;

    anyNotBusy = 0;
    for (i = 0; i < 2; i++) {
        anyNotBusy |= (mLevelFlags[i] & SCREEN_TRANSITION_FLAG_FADE_OUT_BUSY) == 0;
    }
    return anyNotBusy;
}

void ScreenTransition::EnableMainScreenBothSlots() {
    s32 i;

    for (i = 0; i < 2; i++) {
        mScreenFlags[i] |= SCREEN_TRANSITION_FLAG_MAIN_SCREEN;
    }
}

void ScreenTransition::DisableMainScreenBothSlots() {
    s32 i;

    for (i = 0; i < 2; i++) {
        mScreenFlags[i] &= ~SCREEN_TRANSITION_FLAG_MAIN_SCREEN;
    }
}

void ScreenTransition::EnableSubScreenBothSlots() {
    s32 i;

    for (i = 0; i < 2; i++) {
        mScreenFlags[i] |= SCREEN_TRANSITION_FLAG_SUB_SCREEN;
    }
}

void ScreenTransition::DisableSubScreenBothSlots() {
    s32 i;

    for (i = 0; i < 2; i++) {
        mScreenFlags[i] &= ~SCREEN_TRANSITION_FLAG_SUB_SCREEN;
    }
}

void ScreenTransition::RequestFadeInBothSlots() {
    s32 i;

    for (i = 0; i < 2; i++) {
        mLevelFlags[i] |= 5;
    }
}

void ScreenTransition::RequestFadeOutBothSlots() {
    s32 i;

    for (i = 0; i < 2; i++) {
        mLevelFlags[i] |= 0x28;
    }
}

void ApplyWindowInsetsOnHBlank(void) {
    u32 win0Inset;
    u32 win1Inset;
    u32 scanline;
    u32 workBase;
    scanline = reg_GX_VCOUNT;
    if ((s32) scanline < 192) {
        win0Inset = gWindowLineInsets[scanline];
        reg_G2_WIN0H = win0Inset << 8 & 0xff00 | 0x80;
        reg_G2_WIN0V = 192;
        win1Inset = gWindowLineInsets[scanline];
        reg_G2_WIN1H = 256 - win1Inset & 0xff | 0x8000;
        reg_G2_WIN1V = 192;
    }
    workBase = (u32) gWordBase;
    workBase = (s32) workBase;
    ((u32 *) (workBase + 0x3000))[0x3fe] = ((u32 *) ((u32) gWordBase + 0x3000))[0x3fe] | 2;
}

void ScreenTransition::SetupHBlankWindows(u32 flags, s32 slot) {
    u16 masterEnableValue;
    u32 winInValue;
    s32 i;
    s32 lineIndex;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0xe000 | 0x6000;
    winInValue = reg_G2_WININ & ~0x3f | 0x1f;
    winInValue |= 0x20;
    reg_G2_WININ = winInValue;
    winInValue = reg_G2_WININ & ~0x3f00 | 0x1f00;
    winInValue |= 0x2000;
    reg_G2_WININ = winInValue;
    reg_G2_WINOUT &= ~0x3f;
    if (flags & 1) {
        reg_G2_WIN0H = 0x8080;
        reg_G2_WIN0V = 0;
        reg_G2_WIN1H = 0;
        reg_G2_WIN1V = 0;
        for (i = 0; i < 192; i++) {
            gWindowLineInsets[i] = 0x80;
        }

    } else {
        reg_G2_WIN0H = 0x80;
        reg_G2_WIN0V = 0xc0;
        reg_G2_WIN1H = 0x8000;
        reg_G2_WIN1V = 0xc0;
        for (lineIndex = 0; lineIndex < 192; lineIndex++) {
            gWindowLineInsets[lineIndex] = 0;
        }
    }
    switch (mShapeIndex[slot]) {
        case SCREEN_TRANSITION_WINDOW_SHAPE_LINEAR:

        case SCREEN_TRANSITION_WINDOW_SHAPE_CIRCLE:
            masterEnableValue = reg_OS_IME;
            reg_OS_IME = 0;
            OS_SetIrqFunction(2, (void (*)(u32)) ApplyWindowInsetsOnHBlank);
            OS_EnableIrqMask(2);
            GX_HBlankIntr(1);
            masterEnableValue = reg_OS_IME;
            reg_OS_IME = 1;
            UpdateWindowShape(slot);
            break;
    }
}

void ScreenTransition::UpdateWindowShape(s32 slot) {
    s32 level;
    s32 verticalBound;
    s32 horizontalBound;
    u16 windowVBounds;
    s32 reciprocal;
    s32 linePair;
    s32 circleEdge;
    s32 inset;
    switch (mShapeIndex[slot]) {
        case SCREEN_TRANSITION_WINDOW_SHAPE_RECTANGLE:
            level = mLevel[slot];
            horizontalBound = level << 7 >> 12;
            verticalBound = level * 96 >> 12;
            reg_G2_WIN0H = horizontalBound << 8 & 0xff00 | 0x80;
            windowVBounds = verticalBound << 8 & 0xff00 | 192 - verticalBound & 0xff;
            reg_G2_WIN0V = windowVBounds;
            reg_G2_WIN1H = 256 - horizontalBound & 0xff | 0x8000;
            reg_G2_WIN1V = windowVBounds;
            break;

        case SCREEN_TRANSITION_WINDOW_SHAPE_LINEAR:
            for (linePair = 0; linePair < 96; linePair++) {
                verticalBound = (s32) (((s64) mLevel[slot] << 8) + 0x800 >> 12) - (linePair << 7) / 96;
                if (verticalBound < 0) {
                    verticalBound = 0;
                } else if (verticalBound > 128) {
                    verticalBound = 128;
                }
                gWindowLineInsets[191 - linePair] = verticalBound;
                gWindowLineInsets[linePair] = gWindowLineInsets[191 - linePair];
            }
            reg_G2_WIN0H = gWindowLineInsets[0] << 8 & 0xff00 | 0x80;
            reg_G2_WIN0V = 192;
            reg_G2_WIN1H = 256 - gWindowLineInsets[0] & 0xff | 0x8000;
            reg_G2_WIN1V = 192;
            break;

        case SCREEN_TRANSITION_WINDOW_SHAPE_CIRCLE:
            verticalBound = 4096 - mLevel[slot];
            reciprocal = FX_Div(0x1000, verticalBound);
            for (linePair = 0; linePair < 96; linePair++) {
                horizontalBound = ((s64) (96 - linePair) * reciprocal + 0x800 >> 12);
                if (horizontalBound >= 192 || verticalBound == 0) {
                    inset = 128;
                } else {
                    circleEdge = gCircleEdgeTable[horizontalBound];
                    inset = 128 - ((s32) ((s64) verticalBound * circleEdge + 0x800 >> 12) >> 12);
                    if (inset < 0) {
                        inset = 0;
                    } else if (inset > 128) {
                        inset = 128;
                    }
                }
                gWindowLineInsets[191 - linePair] = inset;
                gWindowLineInsets[linePair] = gWindowLineInsets[191 - linePair];
            }
            reg_G2_WIN0H = gWindowLineInsets[0] << 8 & 0xff00 | 0x80;
            reg_G2_WIN0V = 192;
            reg_G2_WIN1H = 256 - gWindowLineInsets[0] & 0xff | 0x8000;
            reg_G2_WIN1V = 192;
            break;
    }
}

s32 gFadeInBlendPlane2;
u32 gFadeInBlendEv1;
s32 gFadeInBlendEv2;
s32 gTransitionFrameCountOverride;
u32 gFadeInBlendPlane1;
vu8 gWindowLineInsets[192];
