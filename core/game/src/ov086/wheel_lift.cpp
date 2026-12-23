#include "ov086/wheel_lift.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "geometry_flush_and_node_opcodes.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "background_pointer_getters.h"
#include "ov086/sand_tornado.h"
#include "ov000/reactive_object.h"
#include "ov010/common.h"
#include "ov010/horizontal_quad_mover.h"
#include "main/second_startup_screen.h"
#include "main/file_slot.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/line_attachment.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "main/file_ids.h"
#include "ov000/tile_map_view_ov000.h"

inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

Process *CreateWheelLift(void) {
    return new WheelLift;
}

BOOL LoadKuruma3FilesAndKurumaLiftNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KURUMA3_S_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KURUMA3_L_NSBMD, 0);
    LoadFileById(FILE_ENEMY_KURUMA_LIFT_NSBTX);
    return ResetNextZIndex();
}

BOOL WheelLift::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(gModelFileIds[mIsLarge & 1]);
    if (mModel.InitModelRenderObject(modelFileData, 0, 0) == 0) {
        return FALSE;
    }
    return mThreePartQuad.TryLocateTextureById(0x588);
}

void WheelLift::InitLines(s32 sizeIndex) {
    s32 halfLength = gLineHalfLengths[sizeIndex];
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + 3;
    do {
        line->SetupFromArgs(this, 0, 0, 0x8000, halfLength, -halfLength, 0, 0, NULL);
        line++;
    } while (line < linesEnd);
}

void WheelLift::RemoveLinesFromList() {
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + 3;
    do {
        line->RemoveFromList();
        line++;
    } while (line < linesEnd);
}

void WheelLift::UpdateLinePointsFromOwner() {
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + 3;
    do {
        line->RefreshPointsFromOwner();
        line++;
    } while (line < linesEnd);
}

void WheelLift::DrawLineQuads() {
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + 3;
    do {
        Vector drawPosition = mPos;
        drawPosition.x = drawPosition.x + line->mOffset.mX;
        drawPosition.y = drawPosition.y + line->mOffset.mY;
        drawPosition.x = drawPosition.x & -0x1000;
        drawPosition.y = drawPosition.y & -0x1000;
        G3_LoadMtx43(&gViewMatrix);
        mThreePartQuad.DrawQuadsOfLength(&drawPosition, &mQuadOffset, mQuadLength, 0);
        line++;
    } while (line < linesEnd);
}

void WheelLift::UpdateLineOffsets() {
    AngleLine *line;
    AngleLine *linesEnd;
    s16 angle;
    u8 radius;
    angle = mAngle;
    radius = mRadius;
    line = mLines;
    linesEnd = line + 3;
    do {
        s32 tableIndex = (u16) angle >> 4;
        s32 horizontalOffset = FX_SinCosTable_[tableIndex * 2 + 1];
        horizontalOffset *= radius;
        s32 verticalOffset = FX_SinCosTable_[tableIndex * 2];
        verticalOffset *= radius;
        line->mOffset = PlaneVector(horizontalOffset, verticalOffset);
        line++;
        angle = angle + 0x5555;
    } while (line < linesEnd);
}

void WheelLift::AddLinesToList() {
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + 3;
    do {
        line->AddToList();
        line++;
    } while (line < linesEnd);
}

void WheelLift::JumpRidersBelowLimit() {
    s32 surfaceHeight = gSurfaceHeights[gCurrentSlot];
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + 3;
    do {
        LineAttachment *riderNode = line->mFirstRider;
        while (riderNode != NULL) {
            SlotPlayer *player = (SlotPlayer *) riderNode->mOwner;
            if (player->mGroup == 1) {
                s32 limitOffset = 0x1c000;
                if ((player)->mPower == SLOT_PLAYER_STATE_POWER_GIANT) {
                    limitOffset = limitOffset + 0x40000;
                }
                if (line->mOffset.mY + mPos.y < surfaceHeight - limitOffset) {
                    player->TryJumpWithSpeed(0x1000, 0, 0, 1, 0);
                }
            }
            riderNode = riderNode->mNextObject;
        }
        line++;
    } while (line < linesEnd);
}

s32 WheelLift::TryInitOnCreate() {
    u32 isLargeBit;
    u32 parameter = mCreationParam;
    isLargeBit = parameter & 1;
    mIsLarge = (s32) isLargeBit & 1;
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    if (ZIndexReactiveObject::TryInitOnCreate() == 0) {
        return FALSE;
    }
    mThreePartQuad.SetupWithFlipBits(0);
    mQuadLength = gQuadLengths[isLargeBit & 1];
    mQuadOffset.x = gQuadOffsetsHorizontal[isLargeBit & 1];
    mQuadOffset.y = 0x8000;
    mQuadOffset.z = 0;
    mAnglePerCall = gAnglesPerCall[(parameter & 0x1000000) >> 24][(parameter & 0x10000) >> 16];
    mRadius = gWheelRadii[isLargeBit & 1];
    mAngle = 0;
    InitLines(isLargeBit & 1);
    UpdateLineOffsets();
    AddLinesToList();
    return TRUE;
}

BOOL WheelLift::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    mAngle = mAngle + mAnglePerCall;
    JumpRidersBelowLimit();
    UpdateLineOffsets();
    UpdateLinePointsFromOwner();
    return TRUE;
}

s32 WheelLift::DrawObject() {
    NNS_G3dGeFlushBuffer();
    DrawLineQuads();
    {
        Vector modelPosition = *&mPos;
        modelPosition.z = modelPosition.z - 0x800;
        WriteTranslationMatrix(&gScratchMatrix, modelPosition.x, modelPosition.y, modelPosition.z);
    }
    ConcatRotationMatrixZ(&gScratchMatrix, mAngle - 0x4000);
    mModel.mDrawMatrix = gScratchMatrix;
    static Vector modelScale(0x1000, 0x1000, 0x1000);
    mModel.DrawWithScale(&modelScale);
    return TRUE;
}

s32 WheelLift::Release() {
    RemoveLinesFromList();
    return TRUE;
}

ProcessKindRecord gWheelLiftRecord = {{CreateWheelLift, 0xaf, 0xd6}, LoadKuruma3FilesAndKurumaLiftNsbtx};
const u8 gWheelRadii[4] = {0x28, 0x30, 0, 0};
const s32 gLineHalfLengths[2] = {0x14000, 0x1c000};
const u32 gModelFileIds[2] = {FILE_ENEMY_KURUMA3_S_NSBMD, FILE_ENEMY_KURUMA3_L_NSBMD};
const s32 gQuadLengths[2] = {0x20000, 0x30000};
const s16 gAnglesPerCall[2][2] = {{0x100, -0x100}, {0x80, -0x80}};
const s32 gQuadOffsetsHorizontal[2] = {-0x10000, -0x18000};
