#include "ov130/quaternion.h"
#include "types.h"
#include "ov130/sound_engine.h"
#include "ov130/object_archive_loading.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "main/minigames_text_screen.h"
#include "main/random_init_from_ticks.h"
#include "main/save_blocks.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "main/screen_transition_process.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/file_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/common.h"
#include "heap_block_free_and_resize.h"
#include "fixed_vector_math_4.h"
#include "fixed_vector_math_2.h"
#include "power_management_commands.h"
#include "inverse_sqrt.h"
#include "main/connection_callback_queue.h"
#include "ov130/common.h"
#include "fixed_vector_math_3.h"

static inline s32 MultiplyFixed12Rounded(s32 multiplicand, s32 multiplier) {
    return (multiplicand * (s64) multiplier + 0x800) >> 12;
}

const Quaternion gIdentityQuaternion = {0, 0, 0, 0x1000};
s32 gRoundCount = 5;
Quaternion gInitialQuaternion = {0, 0, 0, 0x1000};
s32 gMenuLevel;
s32 gPressedEntry;
s32 gStoredEntryIndex;
s32 gCursorIndex;
s32 gChoiceIndex;
s32 gRoundIndex;

void Quaternion::Normalize() {
    s64 runningSquareSum;
    s64 squaredXWide;
    s64 squaredX;
    squaredX = (s64) mX * mX;
    runningSquareSum = (s64) mY * mY;
    squaredXWide = squaredX;
    runningSquareSum = (s64) (squaredXWide + runningSquareSum);
    s32 zCopy = mZ;
    s32 wCopy = mW;
    runningSquareSum += (s64) zCopy * zCopy;
    runningSquareSum += (s64) wCopy * wCopy;
    s32 normalizeScale = ComputeInverseSqrt((runningSquareSum >> 12));
    mX = MUL_FIXED12_ROUNDED(normalizeScale, mX);
    mY = MUL_FIXED12_ROUNDED(normalizeScale, mY);
    mZ = MUL_FIXED12_ROUNDED(normalizeScale, mZ);
    mW = MUL_FIXED12_ROUNDED(normalizeScale, mW);
}

void WriteRotationMatrix(Quaternion *quat, MtxFx43 *matrix) {
    s32 xSquared = MUL_FIXED12_ROUNDED(quat->mX, quat->mX);
    s32 xTimesY = MUL_FIXED12_ROUNDED(quat->mX, quat->mY);
    s32 xTimesZ = MUL_FIXED12_ROUNDED(quat->mX, quat->mZ);
    s32 zSquared = MUL_FIXED12_ROUNDED(quat->mZ, quat->mZ);
    s32 zTimesY = MUL_FIXED12_ROUNDED(quat->mZ, quat->mY);
    s32 ySquared = MUL_FIXED12_ROUNDED(quat->mY, quat->mY);
    s32 wTimesX = MUL_FIXED12_ROUNDED(quat->mW, quat->mX);
    s32 wTimesY = MUL_FIXED12_ROUNDED(quat->mW, quat->mY);
    s32 wTimesZ = MUL_FIXED12_ROUNDED(quat->mW, quat->mZ);
    matrix->mAxes.mElements[0] = 0x1000 - ((ySquared + zSquared) << 1);
    matrix->mAxes.mElements[1] = (xTimesY + wTimesZ) << 1;
    matrix->mAxes.mElements[2] = (xTimesZ - wTimesY) << 1;
    matrix->mAxes.mElements[3] = (xTimesY - wTimesZ) << 1;
    matrix->mAxes.mElements[4] = 0x1000 - ((xSquared + zSquared) << 1);
    matrix->mAxes.mElements[5] = (zTimesY + wTimesX) << 1;
    matrix->mAxes.mElements[6] = (wTimesY + xTimesZ) << 1;
    matrix->mAxes.mElements[7] = (zTimesY - wTimesX) << 1;
    matrix->mAxes.mElements[8] = 0x1000 - ((xSquared + ySquared) << 1);
}

void WriteRotationMatrixAtOrigin(Quaternion *quat, MtxFx43 *matrix) {
    WriteRotationMatrix(quat, matrix);
    matrix->mRows[3].x = 0;
    matrix->mRows[3].y = 0;
    matrix->mRows[3].z = 0;
}

void Quaternion::Multiply(Quaternion *other, Quaternion *result) {
    s32 otherX = other->mX;
    s32 thisX = mX;
    s32 otherW = other->mW;
    s32 otherZ = other->mZ;
    s32 thisZ = mZ;
    s32 thisW = mW;
    s32 otherY = other->mY;
    s32 thisY = mY;
    result->mX = MUL_FIXED12_ROUNDED(thisY, otherZ) +
                 (MultiplyFixed12Rounded(thisW, otherX) + MultiplyFixed12Rounded(thisX, otherW)) -
                 MUL_FIXED12_ROUNDED(thisZ, otherY);
    result->mY = MUL_FIXED12_ROUNDED(thisZ, otherX) +
                 (MUL_FIXED12_ROUNDED(thisW, otherY) + MultiplyFixed12Rounded(thisY, otherW)) -
                 MUL_FIXED12_ROUNDED(thisX, otherZ);
    result->mZ = MUL_FIXED12_ROUNDED(thisX, otherY) +
                 (MUL_FIXED12_ROUNDED(thisW, otherZ) + MUL_FIXED12_ROUNDED(thisZ, otherW)) -
                 MUL_FIXED12_ROUNDED(thisY, otherX);
    result->mW = MUL_FIXED12_ROUNDED(thisW, otherW) - MUL_FIXED12_ROUNDED(thisX, otherX) -
                 MUL_FIXED12_ROUNDED(thisY, otherY) - MUL_FIXED12_ROUNDED(thisZ, otherZ);
}

void Quaternion::Blend(Quaternion *other, s32 blendWeight, Quaternion *result) {
    result->mX = MUL_FIXED12_ROUNDED(mX, 0x1000 - blendWeight) + MUL_FIXED12_ROUNDED(other->mX, blendWeight);
    result->mY = MUL_FIXED12_ROUNDED(mY, 0x1000 - blendWeight) + MUL_FIXED12_ROUNDED(other->mY, blendWeight);
    result->mZ = MUL_FIXED12_ROUNDED(mZ, 0x1000 - blendWeight) + MUL_FIXED12_ROUNDED(other->mZ, blendWeight);
    result->mW = MUL_FIXED12_ROUNDED(mW, 0x1000 - blendWeight) + MUL_FIXED12_ROUNDED(other->mW, blendWeight);
}

void WriteQuaternionBetweenVectors(Quaternion *quat, Vector *firstVector, Vector *secondVector) {
    Vector secondVectorCopy;
    secondVectorCopy.x = secondVector->x;
    secondVectorCopy.y = secondVector->y;
    secondVectorCopy.z = secondVector->z;
    Vector normalizedFirstVector;
    normalizedFirstVector.x = firstVector->x;
    normalizedFirstVector.y = firstVector->y;
    normalizedFirstVector.z = firstVector->z;
    if (secondVectorCopy.TryNormalize() != 0 && normalizedFirstVector.TryNormalize() != 0) {
        s32 squareRoot = FX_Sqrt((normalizedFirstVector.ComputeDotProduct(secondVectorCopy) + 0x1000) << 1);
        Vector crossInputCopy(secondVectorCopy.x, secondVectorCopy.y, secondVectorCopy.z);
        secondVectorCopy = secondVectorCopy.SetToCrossProduct(&normalizedFirstVector, &crossInputCopy);
        s32 absSqrtValue = squareRoot < 0 ? -squareRoot : squareRoot;
        if (absSqrtValue > 4) {
            s32 reciprocal = FX_Div(0x1000, squareRoot);
            quat->mX = MUL_FIXED12_ROUNDED(secondVectorCopy.x, reciprocal);
            quat->mY = MUL_FIXED12_ROUNDED(secondVectorCopy.y, reciprocal);
            quat->mZ = MUL_FIXED12_ROUNDED(secondVectorCopy.z, reciprocal);
            quat->mW = squareRoot >> 1;
        } else {
            *quat = gIdentityQuaternion;
        }
    } else {
        *quat = gIdentityQuaternion;
    }
}

void SetMenuLevel(u32 menuLevel) {
    gMenuLevel = menuLevel;
}

s32 GetMenuLevel(void) {
    return gMenuLevel;
}

void SetPressedEntry(s32 pressedEntry) {
    gPressedEntry = pressedEntry;
}

s32 GetPressedEntry(void) {
    return gPressedEntry;
}

void SetChoiceIndex(u8 choiceIndex) {
    gChoiceIndex = choiceIndex;
}

s32 GetChoiceIndex(void) {
    return gChoiceIndex;
}

u8 IsChoiceOwnIndex(void) {
    return gChoiceIndex == gOwnParticipantIndex;
}

void SetStoredEntryIndex(s32 storedEntryIndex) {
    gStoredEntryIndex = storedEntryIndex;
}

s32 GetStoredEntryIndex(void) {
    return gStoredEntryIndex;
}

void SetRoundCount(s32 roundCount) {
    gRoundCount = roundCount;
}

s32 GetRoundCount(void) {
    return gRoundCount;
}

void SetRoundIndex(s32 roundIndex) {
    gRoundIndex = roundIndex;
}

s32 GetRoundIndex(void) {
    return gRoundIndex;
}

void SetCursorIndex(s32 cursorIndex) {
    gCursorIndex = cursorIndex;
}

s32 GetCursorIndex(void) {
    return gCursorIndex;
}
