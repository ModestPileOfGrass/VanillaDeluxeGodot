#include "ov127/fall_marker.h"
#include "main/line_rider.h"
#include "types.h"
#include "main/plane_vector.h"
#include "ov127/matrix_entry.h"
#include "fixed12.h"
#include "ov127/common.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "timing.h"
#include "ov127/fall_marker_images.h"

s32 gFallOutCount;
OamSourceEntry **gFallMarkerImages;
FallMarker gFallMarkers[3];

void AddFallMarker(s32 screenColumn, s32 screenRow) {
    s32 i;
    s32 clampedHorizontal;
    if (gFallOutCount >= 3) {
        return;
    }
    for (i = 0; i < 3; i++) {
        if (gFallMarkers[i].mIsActive == 0) {
            gFallMarkers[i].mImageIndex = gFallOutCount;
            gFallMarkers[i].mPos.mX = screenColumn << 12;
            clampedHorizontal = gFallMarkers[i].mPos.mX;
            if (clampedHorizontal < 0x20000) {
                clampedHorizontal = 0x20000;
            } else if (clampedHorizontal > 0xe0000) {
                clampedHorizontal = 0xe0000;
            }
            gFallMarkers[i].mPos.mX = clampedHorizontal;
            gFallMarkers[i].mPos.mY = screenRow << 12;
            gFallMarkers[i].mVelocity.mX = 0;
            gFallMarkers[i].mVelocity.mY = -1024;
            gFallMarkers[i].mIsActive = 1;
            gFallMarkers[i].mSwayAngle = 0;
            gFallMarkers[i].mSwayAmplitudeFactor = 4096;
            gFallMarkers[i].mSwayAmplitude = 196608;
            gFallMarkers[i].mTimer = 90;
            gFallOutCount++;
            return;
        }
    }
}

void FallMarker::ClearActive() {
    mIsActive = 0;
}

void FallMarker::AdvanceSwayAndRise() {
    if (mIsActive == 0) {
        return;
    }
    mSwayAngle = mSwayAngle + 0x200;
    mSwayAmplitude = MUL_FIXED12_ROUNDED(mSwayAmplitude, mSwayAmplitudeFactor);
    mVelocity.mY = mVelocity.mY - 64;
    ApproachTargetValue(&mSwayAmplitudeFactor, 0x800, 16);
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        if (mImageIndex != 2) {
            mIsActive = 0;
        }
        return;
    }
    mPos.mX = mPos.mX + mVelocity.mX;
    mPos.mY = mPos.mY + mVelocity.mY;
}

void FallMarker::DrawImage() {
    OamSourceEntry *image;
    if (mIsActive == 0) {
        return;
    }
    if (gFallMarkerImages != 0) {
        image = gFallMarkerImages[mImageIndex];
    } else {
        image = gFallMarkerImageByImageIndex[mImageIndex];
    }
    DrawEntriesOnLower(
        image, (mPos.mX + MUL_FIXED12_ROUNDED(mSwayAmplitude, FX_SinIdx((u16) mSwayAngle))) >> 12,
        mPos.mY >> 12, -1, -1);
}

void ResetFallMarkers(s32 fallOutCount, OamSourceEntry **imageTable) {
    s32 i;
    for (i = 0; i < 3; i++) {
        gFallMarkers[i].ClearActive();
    }
    gFallOutCount = fallOutCount;
    gFallMarkerImages = imageTable;
}

void AdvanceFallMarkers() {
    s32 i;
    for (i = 0; i < 3; i++) {
        gFallMarkers[i].AdvanceSwayAndRise();
    }
}

void DrawFallMarkers() {
    s32 i;
    for (i = 2; i >= 0; i--) {
        gFallMarkers[i].DrawImage();
    }
}
