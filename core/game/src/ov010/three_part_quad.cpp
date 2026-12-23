#include "ov010/coin.h"
#include "ov010/rotating_platform.h"
#include "ov010/scrolling_quad_grid.h"
#include "ov010/cross_watcher.h"
#include "ov010/slot_zoom.h"
#include "ov000/tile_contact_find.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov010/course_camera.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "ov010/transient.h"
#include "render_object_resources_5.h"
#include "ov010/slot_player.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "main/file_slot_loading.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "registers.h"

u8 gNextZIndex;

static inline void SetPositionY(SlotPlayer *object, s32 newHeight) {
    Vector *positionPtr = &object->mPos;
    Vector positionCopy = *positionPtr;
    positionCopy.y = newHeight;
    object->mPos = positionCopy;
}

static inline BOOL IsObjectLinked(SlotPlayer *object) {
    return object->mLinkedObject != NULL;
}

static inline BOOL IsGroupValueEqual(s32 value, s32 expected) {
    return value == expected;
}

static inline void WriteTexCoord(s16 horizontalTextureCoord, s16 verticalTextureCoord) {
    reg_G3_TEXCOORD = (u16) horizontalTextureCoord | (verticalTextureCoord << 16);
}

static inline void WriteVertexXYZ(s16 horizontal, s16 vertical, s16 depth) {
    reg_G3_VTX_16 = (u16) horizontal | ((u16) vertical << 16);
    reg_G3_VTX_16 = depth;
}

static inline void WriteVertexXY(s16 horizontal, s16 vertical) {
    reg_G3_VTX_XY = (u16) horizontal | ((u16) vertical << 16);
}

BOOL ThreePartQuad::TryLocateTextureById(u32 fileId) {
    return mTextureParts.LocateTexture(FindSlotFileData(fileId)) != 0;
}

void ThreePartQuad::SetupTextureParams() {
    WriteTextureParams(&mTextureParts, &mFirstTextureParams, 0, 0, 0);
    WriteTextureParams(&mTextureParts, &mMiddleTextureParams, 0x10000, 1, 1);
    WriteTextureParams(&mTextureParts, &mLastTextureParams, 0, 2, 2);
}

void ThreePartQuad::SetupWithFlipBits(s32 flipBits) {
    mFlipBits = flipBits;
    SetupTextureParams();
    if ((flipBits & 1) != 0) {
        mScale.x = -0x40000;
    } else {
        mScale.x = 0x40000;
    }
    mScale.y = 0x40000;
    mScale.z = 0x40000;
}

void ThreePartQuad::DrawQuadsOfLength(Vector *drawPos, Vector *origin, s32 length, u16 rotationAngle) {
    SetTranslateScaleRotZTwoSidedAttr(*drawPos, &mScale, rotationAngle);
    s32 originY = origin->y;
    s32 currentX = origin->x;
    s16 topVertexY = originY >> 6;
    s16 bottomVertexY = (originY - 0x10000) >> 6;
    SetTexImageParamAndPlttBase(&mFirstTextureParams);
    s16 leftVertexX = currentX >> 6;
    reg_G3_BEGIN_VTXS = 1;
    WriteTexCoord(0, 0);
    WriteVertexXYZ(leftVertexX, topVertexY, 0);
    WriteTexCoord(0, 0x100);
    WriteVertexXY(leftVertexX, bottomVertexY);
    currentX += 0x10000;
    s16 edgeVertexX = currentX >> 6;
    WriteTexCoord(0x100, 0x100);
    WriteVertexXY(edgeVertexX, bottomVertexY);
    WriteTexCoord(0x100, 0);
    WriteVertexXY(edgeVertexX, topVertexY);
    reg_G3_END_VTXS = 0;
    if (length - 0x20000 > 0) {
        SetTexImageParamAndPlttBase(&mMiddleTextureParams);
        s32 middleLength = length - 0x20000;
        s16 middleTextureCoordEnd = middleLength >> 8;
        currentX += middleLength;
        s16 middleEndVertexX = currentX >> 6;
        reg_G3_BEGIN_VTXS = 1;
        WriteTexCoord(0, 0);
        WriteVertexXY(edgeVertexX, topVertexY);
        WriteTexCoord(0, 0x100);
        WriteVertexXY(edgeVertexX, bottomVertexY);
        WriteTexCoord(middleTextureCoordEnd, 0x100);
        WriteVertexXY(middleEndVertexX, bottomVertexY);
        WriteTexCoord(middleTextureCoordEnd, 0);
        WriteVertexXY(middleEndVertexX, topVertexY);
        reg_G3_END_VTXS = 0;
        edgeVertexX = middleEndVertexX;
    }
    SetTexImageParamAndPlttBase(&mLastTextureParams);
    s16 rightEndVertexX = (currentX + 0x10000) >> 6;
    reg_G3_BEGIN_VTXS = 1;
    WriteTexCoord(0, 0);
    WriteVertexXY(edgeVertexX, topVertexY);
    WriteTexCoord(0, 0x100);
    WriteVertexXY(edgeVertexX, bottomVertexY);
    WriteTexCoord(0x100, 0x100);
    WriteVertexXY(rightEndVertexX, bottomVertexY);
    WriteTexCoord(0x100, 0);
    WriteVertexXY(rightEndVertexX, topVertexY);
    reg_G3_END_VTXS = 0;
}

void ThreePartQuad::SetScale(s32 scaleValue) {
    if ((mFlipBits & 1) != 0) {
        mScale.x = -(scaleValue << 6);
    } else {
        mScale.x = scaleValue << 6;
    }
    scaleValue = scaleValue << 6;
    mScale.y = scaleValue;
    mScale.z = scaleValue;
}

BOOL ResetNextZIndex(void) {
    gNextZIndex = 0;
    return TRUE;
}

s32 ZIndexReactiveObject::TryInitOnCreate() {
    mPendingReactions = 1;
    s32 zOffset = 0x40000;
    zOffset -= (gNextZIndex & 0x1f) << 12;
    mPos.z = zOffset;
    gNextZIndex = ((gNextZIndex & 0x1f) + 1) & 0x1f;
    return 1;
}

ZIndexReactiveObject::~ZIndexReactiveObject() {}
