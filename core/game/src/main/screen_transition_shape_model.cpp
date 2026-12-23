#include "main/text_reader_and_canvas.h"
#include "main/screen_transition_shape_model.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "fixed12.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "main/screen_transition.h"
#include "main/file_slot_loading.h"
#include "ov000/tile_contact_find.h"
#include "matrix_4x3_basic_2.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "ov000/camera_process.h"

const u32 gModelIndices[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 8};
u8 gCharacterShapeIndices[4] = {3, 4, 0, 0};

static inline void AddWorldObjectVelocityToPosition(Vector *position, CameraPose *cameraPose) {
    VEC_Add(position, &cameraPose->mCamTarget, position);
}

ScreenTransition::ScreenTransition() {}

ScreenTransition::~ScreenTransition() {}

BOOL ScreenTransition::TryInitModelRenderObjectSlots() {
    s32 i;

    for (i = 0; i < 10; i++) {
        if (mShapeModels[i].InitModelRenderObject(FindSlotFileData(0xc5300614), gModelIndices[i], 14) == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

void ScreenTransition::DrawShapeModel(s32 shapeIndex, s32 *scaleAndLevel, s32 diffuse, s32 alpha, s32 placementKind) {
    Vector position;
    Vector scale;
    s16 angleZ;
    s32 scaleFactor = gCameraZoom;
    CameraPose *cameraObject = gCameraObject;
    s32 currentSlot;

    scale.x = MUL_FIXED12_ROUNDED(scaleAndLevel[0], scaleFactor);
    scale.y = MUL_FIXED12_ROUNDED(scaleAndLevel[1], scaleFactor);
    scale.z = 0x1000;
    currentSlot = gCurrentSlot;
    angleZ = 0;
    if (placementKind == TRANSITION_PLACEMENT_CAMERA_CENTERED) {
        position.x = 0;
        position.y = 0;
        position.z = 0x3f0000;
        if (shapeIndex == 8) {
            position.y = ((0x1000 - scaleAndLevel[2]) << 8) + 0x60000;
        } else if (shapeIndex == 9) {
            position.y = (0x1000 - scaleAndLevel[2]) * -0x100 - 0x60000;
            angleZ = -0x8000;
        }
        gScratchMatrix = gCameraRotationMatrix;
        MTX_MultVec43(&position, &gScratchMatrix, &position);
        AddWorldObjectVelocityToPosition(&position, cameraObject);
    } else if (placementKind == TRANSITION_PLACEMENT_SLOT_OBJECT_OFFSET) {
        SlotPlayer *slotPlayer = GetObjectBySlot(angleZ);
        Vector *slotPositionPointer = &slotPlayer->mPos;
        Vector slotPosition = *slotPositionPointer;

        position.x = angleZ;
        if (slotPlayer->mPower == 0) {
            position.y = slotPosition.y + 0x190000;
        } else {
            position.y = slotPosition.y + 0x198000;
        }
        gScratchMatrix = gCameraRotationMatrix;
        position.z = 0x3f0000;
        MTX_MultVec43(&position, &gScratchMatrix, &position);
        AddWorldObjectVelocityToPosition(&position, cameraObject);
    } else if (placementKind == TRANSITION_PLACEMENT_SLOT_TILE_BY_POWER ||
               placementKind == TRANSITION_PLACEMENT_SLOT_TILE_ALIGNED) {
        SlotPlayer *slotPlayer = GetObjectBySlot(angleZ);
        Vector *slotPositionPointer = &slotPlayer->mPos;
        Vector slotPosition = *slotPositionPointer;
        s32 x = ((slotPosition.x - gViewLeft[0] + 1) & -0x1000) + 0x8000;
        s32 y = -(slotPosition.y + gViewTop[0]);

        position.x = x;
        position.y = y;
        if (placementKind == TRANSITION_PLACEMENT_SLOT_TILE_BY_POWER) {
            if (slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_TINY) {
                position.x = x - 0x4000;
                position.y = 0x9c000 - y;
            } else if (slotPlayer->mPower == 0) {
                position.y = 0xa0000 - y;
            } else {
                position.y = 0xa8000 - y;
            }
        } else {
            if (slotPlayer->mPower == 0) {
                position.y = 0xd0000 - y;
            } else {
                position.y = 0xd8000 - y;
            }
        }
        gScratchMatrix = gCameraRotationMatrix;
        position.z = 0x3f0000;
        MTX_MultVec43(&position, &gScratchMatrix, &position);
        AddWorldObjectVelocityToPosition(&position, cameraObject);
    } else {
        Vector endKpjrPosition = *GetEndKpjrPos();

        position.x = endKpjrPosition.x - 0x90000;
        position.y = endKpjrPosition.y + 0x78000;
        position.z = 0x3f0000;
        gScratchMatrix = gCameraRotationMatrix;
        MTX_MultVec43(&position, &gScratchMatrix, &position);
        AddWorldObjectVelocityToPosition(&position, cameraObject);
    }
    if (placementKind != TRANSITION_PLACEMENT_SLOT_TILE_BY_POWER &&
        placementKind != TRANSITION_PLACEMENT_SLOT_TILE_ALIGNED) {
        position.x += gViewWidth[currentSlot] / 2;
        position.y += gViewHeight[currentSlot] / 2;
    }
    WriteTranslationMatrix(&gScratchMatrix, position.x, position.y, position.z);
    MTX_Concat43(&gCameraRotationMatrix, &gScratchMatrix, &gScratchMatrix);
    ConcatRotationMatrixZ(&gScratchMatrix, angleZ);
    mShapeModels[shapeIndex].mDrawMatrix = gScratchMatrix;
    NNS_G3dMdlSetMdlDiffAll(mShapeModels[shapeIndex].mModelResource, diffuse);
    NNS_G3dMdlSetMdlAlphaAll(mShapeModels[shapeIndex].mModelResource, alpha);
    mShapeModels[shapeIndex].DrawWithScale(&scale);
}
