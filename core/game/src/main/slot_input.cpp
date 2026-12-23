#include "main/view_bounds_checks.h"
#include "fixed12.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "main/frame_counter.h"
#include "ov000/course_scene.h"
#include "main/file_slot.h"
#include "main/slot_input.h"
#include "main/input_repeat.h"
#include "autoload_2/vector_arithmetic.h"
#include "fixed_vector_math_3.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"

void InitSlotInput(void) {
    s32 i;
    s32 j;
    s32 maskBits[3];
    SlotActionMasks *maskEntry;

    gSlotHistoryIndex = 0;
    for (i = 0; i < 2; i++) {
        gSlotDownBits[i] = 0;
        gSlotPressedBits[i] = 0;
        gSlotRepeatBits[i] = 0;
        gSlotRepeatTimer[i] = 0;
        gSlotRepeatDelay[i] = 16;
        gSlotRepeatInterval[i] = 8;
        gUnreadSlotDownHighNibble[i] = 0;
        for (j = 0; j < 4; j++) {
            gSlotDownBitsHistory[i][j] = 0;
            gSlotPressedBitsHistory[i][j] = 0;
        }
    }
    maskBits[0] = 0x100;
    maskBits[1] = 0x200;
    maskBits[2] = 0x400;
    maskEntry = gSlotActionMasks;
    for (i = 0; i < 2; i++, maskEntry++) {
        maskEntry->mUnk_04 = 4;
        maskEntry->mUnk_06 = 8;
        maskEntry->mUnk_08 = 16;
        maskEntry->mUnk_0a = 32;
        maskEntry->mUnk_0c = 64;
        maskEntry->mUnk_0e = 128;
        maskEntry->mProjectileMask = maskBits[0];
        maskEntry->mUnk_12 = maskBits[1];
        maskEntry->mUnk_14 = maskBits[2];
        SetActionMasksByButtonLayout(gButtonLayouts[i], i);
    }
}

BOOL UpdateSlotInputBits(void) {
    u32 i;
    u32 j;
    s32 inputBits;
    u32 highNibble;
    u32 bit;
    s32 writeIndex;

    for (i = 0; i < 2; i++) {
        if (gInputBufferMode != 1) {
            inputBits = gParticipantInputBits[i].mDownBits;
        } else {
            inputBits = ReadInputBufferBits(i);
        }
        highNibble = (inputBits & 0xf0) >> 4;
        gSlotPressedBits[i] = inputBits & (inputBits ^ gSlotDownBits[i]);
        gSlotDownBits[i] = inputBits;
        gUnreadSlotDownHighNibble[i] = gSlotDownHighNibbleValues[highNibble];
        inputBits = gSlotPressedBits[i];
        gSlotRepeatBits[i] = 0;
        for (j = 0; j < 16; j++) {
            bit = 1 << j;
            if (bit & inputBits) {
                gSlotRepeatBits[i] |= bit;
                gSlotRepeatTimer[i] = gSlotRepeatDelay[i];
            } else if (bit & gSlotDownBits[i]) {
                if (gSlotRepeatTimer[i] != 0) {
                    gSlotRepeatTimer[i]--;
                } else {
                    gSlotRepeatBits[i] |= bit;
                    gSlotRepeatTimer[i] = gSlotRepeatInterval[i];
                }
            }
        }
        writeIndex = gSlotHistoryIndex;
        gSlotDownBitsHistory[i][writeIndex] = gSlotDownBits[i];
        gSlotPressedBitsHistory[i][writeIndex] = inputBits;
    }
    gSlotHistoryIndex = writeIndex + 1;
    if (gSlotHistoryIndex >= 4) {
        gSlotHistoryIndex = 0;
    }
    if (gInputBufferMode != 0 && gInputBytesRead >= 0xfc0) {
        return TRUE;
    }
    return FALSE;
}

void SetActionMasksByButtonLayout(u32 buttonLayout, u32 slotIndex) {
    if (buttonLayout != 0) {
        gSlotActionMasks[slotIndex].mUnk_00 = 0;
        gSlotActionMasks[slotIndex].mJumpMask = DOWN_AND_PRESSED_BITS_A | DOWN_AND_PRESSED_BITS_B;
        gSlotActionMasks[slotIndex].mUnk_14 = 0;
        gSlotActionMasks[slotIndex].mRunMask = DOWN_AND_PRESSED_BITS_X | DOWN_AND_PRESSED_BITS_Y;
    } else {
        gSlotActionMasks[slotIndex].mUnk_00 = 0;
        gSlotActionMasks[slotIndex].mJumpMask = DOWN_AND_PRESSED_BITS_X | DOWN_AND_PRESSED_BITS_A;
        gSlotActionMasks[slotIndex].mUnk_14 = 0;
        gSlotActionMasks[slotIndex].mRunMask = DOWN_AND_PRESSED_BITS_Y | DOWN_AND_PRESSED_BITS_B;
    }
}

u32 ReadInputBufferBits(s32 slotIndex) {
    u16 inputBits;
    u8 inputByte;
    if (slotIndex != 0) {
        return 0;
    }
    if (gInputBytesRemaining == 0) {
        return 0;
    }
    u8 *inputCursor = gInputBytePtr;
    inputByte = *inputCursor;
    gInputBytePtr = inputCursor + 1;
    gInputBytesRemaining--;
    gInputBytesRead++;
    inputBits = inputByte & 0xf0;
    if (inputByte & 1) {
        inputBits |= gSlotActionMasks[0].mRunMask;
    }
    if (inputByte & 2) {
        inputBits |= gSlotActionMasks[0].mJumpMask;
    }
    return inputBits;
}

s32 gInputBytesRead;
u16 gSlotDownBits[2];
u16 gSlotPressedBits[2];
u16 gSlotRepeatBits[2];
u16 gSlotRepeatTimer[2];
u16 gSlotRepeatDelay[2];
u16 gSlotRepeatInterval[2];
u16 gUnreadSlotDownHighNibble[2];
s32 gInputBytesRemaining;
s32 gSlotHistoryIndex;
s32 gInputBufferMode;
u8 *gInputBytePtr;
u16 gSlotDownBitsHistory[2][4];
u16 gSlotPressedBitsHistory[2][4];
SlotActionMasks gSlotActionMasks[2] = {0};


const s16 gSlotDownHighNibbleValues[16] = {0, 16384, -16384, 16384, -32768, 24576, -24576, 24576,
                                           0, 8192,  -8192,  8192,  -32768, 24576, -24576, 24576};
