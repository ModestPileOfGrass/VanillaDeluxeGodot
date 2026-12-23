#include "ov010/content_object.h"
#include "fixed12.h"
#include "ov010/content_block.h"
#include "ov010/content_object_value_tables.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"
#include "types.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_contact_find.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "main/sound_requests.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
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
#include "ov010/bumping_block.h"
#include "ov010/timed_bump.h"
#include "ov010/attribute_edge_row_marker.h"
#include "ov010/attribute_rect_marker.h"
#include "ov010/attribute_edge_marker.h"
#include "ov010/scroll_zone_marker.h"
#include "ov010/path_scroll_marker.h"
#include "ov010/scroll_edge_marker.h"
#include "ov010/scrolling_quad_grid.h"
#include "ov010/coin.h"
#include "ov010/rotating_platform.h"
#include "ov010/cross_watcher.h"
#include "ov010/course_camera.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "ov010/transient.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "ov000/course_scene.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/smoothed_value.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "ov000/world_object.h"

// mKind: which grid this is; also the index into the per-kind tables below.
#define SCROLLING_QUAD_GRID_KIND_SEA_A 0
#define SCROLLING_QUAD_GRID_KIND_SEA_B 1
#define SCROLLING_QUAD_GRID_KIND_SNOW_A 2
#define SCROLLING_QUAD_GRID_KIND_SNOW_B 3
#define SCROLLING_QUAD_GRID_KIND_SNOW_C 4
#define SCROLLING_QUAD_GRID_KIND_SPARK_A 5
#define SCROLLING_QUAD_GRID_KIND_SPARK_B 6
#define SCROLLING_QUAD_GRID_KIND_SPARK_C 7
#define SCROLLING_QUAD_GRID_KIND_TREE_A 8
#define SCROLLING_QUAD_GRID_KIND_TREE_B 9
#define SCROLLING_QUAD_GRID_KIND_CLOUD 10
#define SCROLLING_QUAD_GRID_KIND_HAZE 11
#define SCROLLING_QUAD_GRID_KIND_TCLOUD 12

u16 gAlphaByKind[14] = {0x16, 0x16, 0x19, 0x19, 0x19, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e};
ProcessKindRecord gTcloudSecondQuadGridRecord = {{CreateQuadGrid, 0x12c, 0x145}, LoadEvfTcloud1BNsbtx};
ProcessKindRecord gSeaFirstQuadGridRecord = {{CreateSeaFirstQuadGrid, 0x121, 0x13a}, LoadEvfSea1ANsbtx};
ProcessKindRecord gSeaSecondQuadGridRecord = {{CreateSeaSecondQuadGrid, 0x122, 0x13b}, LoadEvfSea1BNsbtx};
ProcessKindRecord gSnowFirstQuadGridRecord = {{CreateSnowFirstQuadGrid, 0x123, 0x13c}, LoadEvfSnow1ANsbtx};
ProcessKindRecord gSnowSecondQuadGridRecord = {{CreateSnowSecondQuadGrid, 0x124, 0x13d}, LoadEvfSnow1BNsbtx};
ProcessKindRecord gSnowThirdQuadGridRecord = {{CreateSnowThirdQuadGrid, 0x125, 0x13e}, LoadEvfSnow1CNsbtx};
ProcessKindRecord gSparkFirstQuadGridRecord = {{CreateSparkFirstQuadGrid, 0x126, 0x13f}, LoadEvfSpark1ANsbtx};
ProcessKindRecord gSparkSecondQuadGridRecord = {{CreateSparkSecondQuadGrid, 0x127, 0x140}, LoadEvfSpark1BNsbtx};
s16 gQuadWidthByKind[14] = {0x400, 0x400,  0x800,  0x800,  0x800,  0x800,  0x800,
                            0x800, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000};
s16 gRowCountByKind[14] = {7, 7, 7, 5, 5, 5, 4, 4, 1, 1, 4, 4, 4, 4};
ProcessKindRecord gTreeSecondQuadGridRecord = {{CreateTreeSecondQuadGrid, 0x12a, 0x143}, LoadEvfTree1BNsbtx};
ProcessKindRecord gTcloudFirstQuadGridRecord = {{CreateTcloudFirstQuadGrid, 0x12b, 0x144}, LoadEvfTcloud1ANsbtx};
s16 gQuadHeightByKind[14] = {0x400,  0x400, 0x400, 0x800,  0x800,  0x800,  0x1000,
                             0x1000, 0x800, 0x800, 0x1000, 0x1000, 0x1000, 0x1000};
ScrollingQuadGridFn gWaveAdvanceFuncs[14] = {
    &ScrollingQuadGrid::AdvanceWaveOffset,    &ScrollingQuadGrid::AdvanceWaveOffset,
    &ScrollingQuadGrid::AdvanceWaveOffset,    &ScrollingQuadGrid::AdvanceWaveOffset,
    &ScrollingQuadGrid::AdvanceWaveOffset,    &ScrollingQuadGrid::AdvanceWaveOffset,
    &ScrollingQuadGrid::AdvanceWaveOffset,    &ScrollingQuadGrid::AdvanceWaveOffset,
    &ScrollingQuadGrid::AdvanceWaveOffset,    &ScrollingQuadGrid::AdvanceWaveOffset,
    &ScrollingQuadGrid::NopScrollingQuadGrid, &ScrollingQuadGrid::NopScrollingQuadGrid,
    &ScrollingQuadGrid::NopScrollingQuadGrid, &ScrollingQuadGrid::NopScrollingQuadGrid};
u32 gPolygonIds[3] = {10, 11, 12};
ProcessKindRecord gSparkThirdQuadGridRecord = {{CreateSparkThirdQuadGrid, 0x128, 0x141}, LoadEvfSpark1CNsbtx};
s16 gColumnCountByKind[14] = {7, 7, 5, 5, 5, 5, 5, 5, 4, 4, 4, 4, 4, 4};
ProcessKindRecord gCloudQuadGridRecord = {{CreateCloudQuadGrid, 0x120, 0x139}, LoadEvfCloud1Nsbtx};
ProcessKindRecord gTreeFirstQuadGridRecord = {{CreateTreeFirstQuadGrid, 0x129, 0x142}, LoadEvfTree1ANsbtx};
ProcessKindRecord gHazeQuadGridRecord = {{CreateHazeQuadGrid, 0x11f, 0x138}, LoadEvfHaze1Nsbtx};

Process *CreateHazeQuadGrid(void) {
    return new ScrollingQuadGrid();
}

Process *CreateCloudQuadGrid(void) {
    return new ScrollingQuadGrid();
}

Process *CreateSeaFirstQuadGrid(void) {
    return new ScrollingQuadGrid();
}

Process *CreateSeaSecondQuadGrid(void) {
    return new ScrollingQuadGrid();
}

Process *CreateSnowFirstQuadGrid(void) {
    return new ScrollingQuadGrid();
}

Process *CreateSnowSecondQuadGrid(void) {
    return new ScrollingQuadGrid();
}

Process *CreateSnowThirdQuadGrid(void) {
    return new ScrollingQuadGrid();
}

Process *CreateSparkFirstQuadGrid(void) {
    return new ScrollingQuadGrid();
}

Process *CreateSparkSecondQuadGrid(void) {
    return new ScrollingQuadGrid();
}

Process *CreateSparkThirdQuadGrid(void) {
    return new ScrollingQuadGrid();
}

Process *CreateTreeFirstQuadGrid(void) {
    return new ScrollingQuadGrid();
}

Process *CreateTreeSecondQuadGrid(void) {
    return new ScrollingQuadGrid();
}

Process *CreateTcloudFirstQuadGrid(void) {
    return new ScrollingQuadGrid();
}

Process *CreateQuadGrid(void) {
    return new ScrollingQuadGrid();
}

BOOL LoadEvfHaze1Nsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_POLYGON_UNIT_EVF_HAZE1_NSBTX, 0);
    return TRUE;
}

BOOL LoadEvfCloud1Nsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_POLYGON_UNIT_EVF_CLOUD1_NSBTX, 0);
    return TRUE;
}

BOOL LoadEvfSea1ANsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_POLYGON_UNIT_EVF_SEA1_A_NSBTX, 0);
    return TRUE;
}

BOOL LoadEvfSea1BNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_POLYGON_UNIT_EVF_SEA1_B_NSBTX, 0);
    return TRUE;
}

BOOL LoadEvfSnow1ANsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_POLYGON_UNIT_EVF_SNOW1_A_NSBTX, 0);
    return TRUE;
}

BOOL LoadEvfSnow1BNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_POLYGON_UNIT_EVF_SNOW1_B_NSBTX, 0);
    return TRUE;
}

BOOL LoadEvfSnow1CNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_POLYGON_UNIT_EVF_SNOW1_C_NSBTX, 0);
    return TRUE;
}

BOOL LoadEvfSpark1ANsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_POLYGON_UNIT_EVF_SPARK1_A_NSBTX, 0);
    return TRUE;
}

BOOL LoadEvfSpark1BNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_POLYGON_UNIT_EVF_SPARK1_B_NSBTX, 0);
    return TRUE;
}

BOOL LoadEvfSpark1CNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_POLYGON_UNIT_EVF_SPARK1_C_NSBTX, 0);
    return TRUE;
}

BOOL LoadEvfTree1ANsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_POLYGON_UNIT_EVF_TREE1_A_NSBTX, 0);
    return TRUE;
}

BOOL LoadEvfTree1BNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_POLYGON_UNIT_EVF_TREE1_B_NSBTX, 0);
    return TRUE;
}

BOOL LoadEvfTcloud1ANsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_POLYGON_UNIT_EVF_TCLOUD1_A_NSBTX, 0);
    return TRUE;
}

BOOL LoadEvfTcloud1BNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_POLYGON_UNIT_EVF_TCLOUD1_B_NSBTX, 0);
    return TRUE;
}

ScrollingQuadGrid::ScrollingQuadGrid() {}

BOOL ScrollingQuadGrid::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *textureFile;
    switch (mKindNumber) {
        case PROCESS_KIND_QUAD_GRID_HAZE:
            textureFile = FindSlotFileData(FILE_POLYGON_UNIT_EVF_HAZE1_NSBTX);
            break;
        case PROCESS_KIND_QUAD_GRID_CLOUD:
            textureFile = FindSlotFileData(FILE_POLYGON_UNIT_EVF_CLOUD1_NSBTX);
            break;
        case PROCESS_KIND_QUAD_GRID_SEA_A:
            textureFile = FindSlotFileData(FILE_POLYGON_UNIT_EVF_SEA1_A_NSBTX);
            break;
        case PROCESS_KIND_QUAD_GRID_SEA_B:
            textureFile = FindSlotFileData(FILE_POLYGON_UNIT_EVF_SEA1_B_NSBTX);
            break;
        case PROCESS_KIND_QUAD_GRID_SNOW_A:
            textureFile = FindSlotFileData(FILE_POLYGON_UNIT_EVF_SNOW1_A_NSBTX);
            break;
        case PROCESS_KIND_QUAD_GRID_SNOW_B:
            textureFile = FindSlotFileData(FILE_POLYGON_UNIT_EVF_SNOW1_B_NSBTX);
            break;
        case PROCESS_KIND_QUAD_GRID_SNOW_C:
            textureFile = FindSlotFileData(FILE_POLYGON_UNIT_EVF_SNOW1_C_NSBTX);
            break;
        case PROCESS_KIND_QUAD_GRID_SPARK_A:
            textureFile = FindSlotFileData(FILE_POLYGON_UNIT_EVF_SPARK1_A_NSBTX);
            break;
        case PROCESS_KIND_QUAD_GRID_SPARK_B:
            textureFile = FindSlotFileData(FILE_POLYGON_UNIT_EVF_SPARK1_B_NSBTX);
            break;
        case PROCESS_KIND_QUAD_GRID_SPARK_C:
            textureFile = FindSlotFileData(FILE_POLYGON_UNIT_EVF_SPARK1_C_NSBTX);
            break;
        case PROCESS_KIND_QUAD_GRID_TREE_A:
            textureFile = FindSlotFileData(FILE_POLYGON_UNIT_EVF_TREE1_A_NSBTX);
            break;
        case PROCESS_KIND_QUAD_GRID_TREE_B:
            textureFile = FindSlotFileData(FILE_POLYGON_UNIT_EVF_TREE1_B_NSBTX);
            break;
        case PROCESS_KIND_QUAD_GRID_TCLOUD_A:
            textureFile = FindSlotFileData(FILE_POLYGON_UNIT_EVF_TCLOUD1_A_NSBTX);
            break;
        case PROCESS_KIND_QUAD_GRID_TCLOUD_B:
            textureFile = FindSlotFileData(FILE_POLYGON_UNIT_EVF_TCLOUD1_B_NSBTX);
            break;
    }
    if (textureFile == NULL) {
        return FALSE;
    }
    NNSG3dResTex *textureBlock = NNS_G3dGetTex(textureFile);
    if (textureBlock == NULL) {
        return FALSE;
    }
    TryReadTextureImageParam(textureBlock, 0, &mTexImageParam);
    TryReadTexturePaletteBase(textureBlock, 0, &mTexPlttBase);
    mTexImageParam &= ~0xf0000;
    mTexImageParam |= 0x20000;
    mTexImageParam |= 0x10000;
    return TRUE;
}

void ScrollingQuadGrid::SetWaveParams(u32 initWord) {
    mWaveAnglePerCall = (initWord & 0xf00000) >> 12;
    mWaveAmplitude = (initWord & 0xf000000) >> 12;
}

void ScrollingQuadGrid::SetTextureOffsetFine(u32 initWord) {
    mTextureOffset.mY = initWord & 0x30000;
    mTextureOffset.mX = (initWord & 0xc0000) >> 2;
}

void ScrollingQuadGrid::SetTextureOffsetCoarse(u32 initWord) {
    mTextureOffset.mY = (initWord & 0x30000) << 2;
    mTextureOffset.mX = initWord & 0xc0000;
}

static inline void CopyTextureOffsetToDrawOffsetAndClear(ScrollingQuadGrid *grid) {
    grid->mDrawOffset.mY = grid->mTextureOffset.mY;
    grid->mDrawOffset.mX = grid->mTextureOffset.mX;
    grid->mTextureOffset.mY = 0;
    grid->mTextureOffset.mX = 0;
}

s32 ScrollingQuadGrid::TryInitOnCreate() {
    u32 initWord = mCreationParam;
    s32 slot = gCurrentSlot;
    mContainingRectId = GetContainingRectId(&mPos);
    if (IsAnySlotObjectInSameRect() == 0) {
        return 0;
    }
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    s32 oneFlag = 1;
    mAlwaysInView = oneFlag;
    mDrawOffset.mY = 0;
    mDrawOffset.mX = 0;
    switch (mKindNumber) {
        case PROCESS_KIND_QUAD_GRID_HAZE:
        default:
            mKind = SCROLLING_QUAD_GRID_KIND_HAZE;
            SetTextureOffsetCoarse(initWord);
            break;
        case PROCESS_KIND_QUAD_GRID_CLOUD:
            mKind = SCROLLING_QUAD_GRID_KIND_CLOUD;
            SetTextureOffsetCoarse(initWord);
            break;
        case PROCESS_KIND_QUAD_GRID_SEA_A:
            if (gLinkSessionKind == 0) {
                oneFlag = 0;
            }
            if (oneFlag == 0) {
                gTileMapView->ResetBgWaves(slot);
            }
            mKind = SCROLLING_QUAD_GRID_KIND_SEA_A;
            SetTextureOffsetFine(initWord);
            SetWaveParams(initWord);
            break;
        case PROCESS_KIND_QUAD_GRID_SEA_B:
            mKind = oneFlag;
            SetTextureOffsetFine(initWord);
            SetWaveParams(initWord);
            break;
        case PROCESS_KIND_QUAD_GRID_SNOW_A:
            mKind = SCROLLING_QUAD_GRID_KIND_SNOW_A;
            SetTextureOffsetFine(initWord);
            SetWaveParams(initWord);
            break;
        case PROCESS_KIND_QUAD_GRID_SNOW_B:
            mKind = SCROLLING_QUAD_GRID_KIND_SNOW_B;
            SetTextureOffsetFine(initWord);
            SetWaveParams(initWord);
            break;
        case PROCESS_KIND_QUAD_GRID_SNOW_C:
            mKind = SCROLLING_QUAD_GRID_KIND_SNOW_C;
            SetTextureOffsetFine(initWord);
            SetWaveParams(initWord);
            break;
        case PROCESS_KIND_QUAD_GRID_SPARK_A:
            mKind = SCROLLING_QUAD_GRID_KIND_SPARK_A;
            SetTextureOffsetFine(initWord);
            SetWaveParams(initWord);
            break;
        case PROCESS_KIND_QUAD_GRID_SPARK_B:
            mKind = SCROLLING_QUAD_GRID_KIND_SPARK_B;
            SetTextureOffsetFine(initWord);
            SetWaveParams(initWord);
            break;
        case PROCESS_KIND_QUAD_GRID_SPARK_C:
            mKind = SCROLLING_QUAD_GRID_KIND_SPARK_C;
            SetTextureOffsetFine(initWord);
            SetWaveParams(initWord);
            break;
        case PROCESS_KIND_QUAD_GRID_TREE_A:
            mKind = SCROLLING_QUAD_GRID_KIND_TREE_A;
            SetTextureOffsetCoarse(initWord);
            SetWaveParams(initWord);
            CopyTextureOffsetToDrawOffsetAndClear(this);
            break;
        case PROCESS_KIND_QUAD_GRID_TREE_B:
            mKind = SCROLLING_QUAD_GRID_KIND_TREE_B;
            SetTextureOffsetCoarse(initWord);
            SetWaveParams(initWord);
            CopyTextureOffsetToDrawOffsetAndClear(this);
            break;
        case PROCESS_KIND_QUAD_GRID_TCLOUD_A:
            mKind = SCROLLING_QUAD_GRID_KIND_TCLOUD;
            SetTextureOffsetCoarse(initWord);
            break;
        case PROCESS_KIND_QUAD_GRID_TCLOUD_B:
            mKind = SCROLLING_QUAD_GRID_KIND_TCLOUD;
            SetTextureOffsetCoarse(initWord);
            break;
    }
    u32 createCounter = gQuadGridCreateCount;
    mScrollPerCall.mY = (initWord & 0xf) << 9;
    if (initWord & 0x10000000) {
        s32 scrollYSign = -1;
        mScrollPerCall.mY = mScrollPerCall.mY * scrollYSign;
    }
    mScrollPerCall.mX = (initWord & 0xf0) << 5;
    if (initWord & 0x20000000) {
        s32 scrollXSign = -1;
        mScrollPerCall.mX = mScrollPerCall.mX * scrollXSign;
    }
    s32 slotScaleSign = -1;
    mSlotPosScale.mY = initWord & 0xf00;
    mSlotPosScale.mY = mSlotPosScale.mY + 0x800;
    mSlotPosScale.mY = mSlotPosScale.mY - 0x1000;
    mSlotPosScale.mY = mSlotPosScale.mY * slotScaleSign;
    mSlotPosScale.mX = (initWord & 0xf000) >> 4;
    mSlotPosScale.mX = mSlotPosScale.mX + 0x800;
    mSlotPosScale.mX = mSlotPosScale.mX - 0x1000;
    mSlotPosScale.mX = mSlotPosScale.mX * slotScaleSign;
    mQuadWidth = gQuadWidthByKind[mKind];
    mQuadHeight = gQuadHeightByKind[mKind];
    mGridWidth = mQuadWidth * gColumnCountByKind[mKind];
    mGridHeight = mQuadHeight * gRowCountByKind[mKind];
    s32 viewLeft = gViewLeft[slot];
    mPos.x = MUL_FIXED12_ROUNDED(viewLeft, mSlotPosScale.mX);
    s32 negViewTop = -gViewTop[slot];
    mPos.y = MUL_FIXED12_ROUNDED(negViewTop, mSlotPosScale.mY);
    mDrawPos.z = 0x3ef000;
    mDrawPos.z = mDrawPos.z - (createCounter << 12);
    mQuadOffset.mX = 0;
    mQuadOffset.mY = 0;
    mScrollPos.mX = 0;
    mScrollPos.mY = 0;
    mTextureCoordEnd.mX = mQuadWidth << 8;
    mTextureCoordEnd.mY = mQuadHeight << 8;
    if (mKind <= SCROLLING_QUAD_GRID_KIND_SEA_B) {
        s32 currentSlot = gCurrentSlot;
        gPrevSurfaceHeights[currentSlot] = 0;
        gSurfaceHeights[currentSlot] = 0;
        mTextureCoordEnd.mX = mTextureCoordEnd.mX << 1;
        mTextureCoordEnd.mY = mTextureCoordEnd.mY << 1;
    }
    u16 kind = mKind;
    if (kind == SCROLLING_QUAD_GRID_KIND_HAZE ||
        kind == SCROLLING_QUAD_GRID_KIND_TREE_A || kind == SCROLLING_QUAD_GRID_KIND_TREE_B ||
        (u16) (kind + 0xfff4) <= 1) {
        mTextureCoordEnd.mX = mTextureCoordEnd.mX >> 1;
    }
    mWaveAngle = (initWord & 0xc0000000) >> 16;
    mWaveOffset = 0;
    mPolygonId = gPolygonIds[createCounter & 3];
    createCounter = createCounter + 1;
    mAlpha = gAlphaByKind[mKind];
    if (mKind >= SCROLLING_QUAD_GRID_KIND_CLOUD) {
        mAlpha = (initWord & 0x1f00000) >> 20;
    }
    gQuadGridCreateCount = createCounter;
    s32 quadSizeX = mQuadWidth << 8;
    s32 distanceXSign = -1;
    s32 distanceX = gViewLeft[slot] - mPos.x;
    if (distanceX < 0) {
        distanceX = distanceX * distanceXSign;
    }
    while (distanceX >= quadSizeX) {
        ComputePosX();
        distanceX = gViewLeft[slot] - mPos.x;
        if (distanceX < 0) {
            distanceX = distanceX * distanceXSign;
        }
    }
    s32 quadSizeY = mQuadHeight << 8;
    s32 distanceYSign = -1;
    s32 viewTop = gViewTop[slot];
    s32 viewTopPlusPosY = viewTop + mPos.y;
    s32 distanceY = -viewTopPlusPosY;
    if (distanceY < 0) {
        distanceY = distanceY * distanceYSign;
    }
    while (distanceY >= quadSizeY) {
        ComputePosY();
        viewTop = gViewTop[slot];
        viewTopPlusPosY = viewTop + mPos.y;
        distanceY = -viewTopPlusPosY;
        if (distanceY < 0) {
            distanceY = distanceY * distanceYSign;
        }
    }
    return 1;
}

void ScrollingQuadGrid::ComputePosX() {
    s8 slotIndex = gCurrentSlot;
    s32 quadWidth = mQuadWidth;
    s64 tableValue;
    tableValue = (s64) gViewLeft[slotIndex];
    mPos.x = (tableValue * mSlotPosScale.mX + 0x800 >> 12);
    s32 quadSize = quadWidth << 8;
    s32 distance = gViewLeft[slotIndex] - (mPos.x + mQuadOffset.mX);
    if (distance >= quadSize) {
        mQuadOffset.mX += quadSize;
    } else if (distance <= -quadSize) {
        mQuadOffset.mX -= quadSize;
    }
    mPos.x = mPos.x + mQuadOffset.mX;
    mDrawPos.x = mPos.x - quadSize;
}

void ScrollingQuadGrid::ComputePosY() {
    s32 slotIndex = (s8) gCurrentSlot;
    s32 quadHeight = mQuadHeight;
    s32 tableValue;
    tableValue = gViewTop[slotIndex];
    mPos.y = (s32) (-tableValue * (s64) mSlotPosScale.mY + 0x800 >> 12);
    s32 quadSize = quadHeight << 8;
    s32 distance = -(gViewTop[slotIndex] + (mPos.y + mQuadOffset.mY));
    if (distance >= quadSize) {
        mQuadOffset.mY += quadSize;
    } else if (distance <= -quadSize) {
        mQuadOffset.mY -= quadSize;
    }
    mPos.y = mPos.y + mQuadOffset.mY;
    mDrawPos.y = mPos.y - quadSize;
    mDrawPos.y -= 0xc0000;
    if (mKind == SCROLLING_QUAD_GRID_KIND_CLOUD) {
        mDrawPos.y -= 0xc0000;
    }
}

void ScrollingQuadGrid::NopScrollingQuadGrid() {}

void ScrollingQuadGrid::AdvanceWaveOffset() {
    mWaveOffset = MUL_FIXED12_ROUNDED(mWaveAmplitude, FX_SinIdx(mWaveAngle));
    mWaveAngle = mWaveAngle + mWaveAnglePerCall;
}

void ScrollingQuadGrid::AdvanceScroll() {
    mScrollPos.mX = mScrollPos.mX + mScrollPerCall.mX;
    s32 scrollWrapX = mQuadWidth << 8;
    u16 kind = mKind;
    if (kind <= SCROLLING_QUAD_GRID_KIND_SEA_B) {
        scrollWrapX = scrollWrapX << 1;
    }
    if (kind == SCROLLING_QUAD_GRID_KIND_HAZE ||
        kind == SCROLLING_QUAD_GRID_KIND_TREE_A || kind == SCROLLING_QUAD_GRID_KIND_TREE_B ||
        (u16) (kind + 0xfff4) <= 1) {
        scrollWrapX = scrollWrapX >> 1;
    }
    if (mScrollPos.mX >= scrollWrapX) {
        mScrollPos.mX -= scrollWrapX;
    }
    if (mScrollPos.mX <= -scrollWrapX) {
        mScrollPos.mX += scrollWrapX;
    }
    mScrollPos.mY = mScrollPos.mY - mScrollPerCall.mY;
    s32 scrollWrapY = mQuadHeight << 8;
    if (mKind <= SCROLLING_QUAD_GRID_KIND_SEA_B) {
        scrollWrapY = scrollWrapY << 1;
    }
    if (mScrollPos.mY <= scrollWrapY) {
        mScrollPos.mY += scrollWrapY;
    }
    if (mScrollPos.mY >= -scrollWrapY) {
        mScrollPos.mY -= scrollWrapY;
    }
    (this->*gWaveAdvanceFuncs[mKind])();
    if (mKind <= SCROLLING_QUAD_GRID_KIND_SEA_B) {
        mTextureCoordEnd.mX = mScrollPos.mX + (mQuadWidth << 9);
        mTextureCoordEnd.mY = mScrollPos.mY + (mQuadHeight << 9);
        return;
    }
    u16 kindForTextureEnd = mKind;
    if (kindForTextureEnd == SCROLLING_QUAD_GRID_KIND_HAZE || kindForTextureEnd == SCROLLING_QUAD_GRID_KIND_TREE_A ||
        kindForTextureEnd == SCROLLING_QUAD_GRID_KIND_TREE_B || (u16) (kindForTextureEnd + 0xfff4) <= 1) {
        mTextureCoordEnd.mX = mScrollPos.mX + (mQuadWidth << 7);
    } else {
        mTextureCoordEnd.mX = mScrollPos.mX + (mQuadWidth << 8);
    }
    mTextureCoordEnd.mY = mScrollPos.mY + (mQuadHeight << 8);
}

BOOL ScrollingQuadGrid::AdvanceNormalState() {
    if (mKind <= SCROLLING_QUAD_GRID_KIND_SEA_B) {
        s32 currentSlot = gCurrentSlot;
        gPrevSurfaceHeights[currentSlot] = 0;
        gSurfaceHeights[currentSlot] = 0;
    }
    return TRUE;
}

s32 ScrollingQuadGrid::DrawObject() {
    Vector drawPos;
    ComputePosX();
    ComputePosY();
    drawPos.x = mDrawPos.x;
    drawPos.y = mDrawPos.y;
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
        if (gWrapMaskAtLevel2 >= 0x100000) {
            CallWrapPositionFunc(&drawPos, NULL, 1);
        }
    }
    if ((!(u8) (gExecuteBlockedMask & 4) && gMenuOpen == 0) || (u8) (gCourseGateFlags & COURSE_START_BANNER_ACTIVE)) {
        AdvanceScroll();
    }
    G3_LoadMtx43(&gViewMatrix);
    s32 transX = drawPos.x + mDrawOffset.mX;
    s32 transZ = mDrawPos.z;
    s32 transY = drawPos.y + mDrawOffset.mY;
    reg_G3_MTX_TRANS = transX;
    reg_G3_MTX_TRANS = transY;
    reg_G3_MTX_TRANS = transZ;
    reg_G3_MTX_SCALE = 0x100000;
    reg_G3_MTX_SCALE = 0x100000;
    reg_G3_MTX_SCALE = 0x100000;
    reg_G3_DIF_AMB = 0xffff;
    reg_G3_SPE_EMI = 0;
    reg_G3_POLYGON_ATTR = (mAlpha << 16) | ((mPolygonId << 24) | 0x8080);
    for (s16 y = 0; y < mGridHeight; y = y + mQuadHeight) {
        for (s16 x = 0; x < mGridWidth; x = x + mQuadWidth) {
            s16 quadEndX = x + mQuadWidth;
            s16 quadEndY = y + mQuadHeight;
            reg_G3_TEXIMAGE_PARAM = mTexImageParam;
            reg_G3_TEXPLTT_BASE = mTexPlttBase;
            reg_G3_BEGIN_VTXS = 1;
            reg_G3_TEXCOORD = (u16) ((s16) ((mWaveOffset + (mScrollPos.mX + mTextureOffset.mX)) >> 8)) |
                              ((u16) ((s16) ((mScrollPos.mY + mTextureOffset.mY) >> 8)) << 16);
            reg_G3_VTX_10 = ((x >> 6) & 0x3ff) | (((quadEndY >> 6) & 0x3ff) << 10);
            reg_G3_TEXCOORD = (u16) ((s16) ((mWaveOffset + (mScrollPos.mX + mTextureOffset.mX)) >> 8)) |
                              ((u16) ((s16) ((mTextureCoordEnd.mY + mTextureOffset.mY) >> 8)) << 16);
            reg_G3_VTX_XY = (u16) x | ((u16) y << 16);
            reg_G3_TEXCOORD = (u16) ((s16) ((mWaveOffset + (mTextureCoordEnd.mX + mTextureOffset.mX)) >> 8)) |
                              ((u16) ((s16) ((mTextureCoordEnd.mY + mTextureOffset.mY) >> 8)) << 16);
            reg_G3_VTX_XY = (u16) quadEndX | ((u16) y << 16);
            reg_G3_TEXCOORD = (u16) ((s16) ((mWaveOffset + (mTextureCoordEnd.mX + mTextureOffset.mX)) >> 8)) |
                              ((u16) ((s16) ((mScrollPos.mY + mTextureOffset.mY) >> 8)) << 16);
            reg_G3_VTX_XY = (u16) quadEndX | ((u16) quadEndY << 16);
            reg_G3_END_VTXS = 0;
        }
    }
    return 1;
}

BOOL ScrollingQuadGrid::TryPassExecuteGate() {
    if (this->RequestEndIfOutOfBounds(2) == 1) {
        return FALSE;
    }
    return ReactiveObject::TryPassExecuteGate();
}
