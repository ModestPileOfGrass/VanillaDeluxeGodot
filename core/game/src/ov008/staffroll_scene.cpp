#include "ov008/fixed_orthographic_camera.h"
#include "main/save_blocks.h"
#include "ov008/staffroll_scene.h"
#include "ov008/line_glyphs.h"
#include "ov008/staffroll_files_and_textures.h"
#include "ov008/staffroll_queued_uploads.h"
#include "types.h"
#include "main/second_startup_screen.h"
#include "ov000/reactive_object.h"
#include "main/sound_requests.h"
#include "autoload_2/process_create_delete.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "ov000/tile_contact_find.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/screen_transition_process.h"
#include "ov008/world_map_scene.h"
#include "ov008/world_select_camera.h"
#include "ov008/world_select_ring.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "fixed12.h"
#include "ov008/world_map.h"
#include "registers.h"
#include "texture_vram_key_and_range_save.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "ov000/camera_process.h"

static inline Vec3 *GetVectorAsVec3(Vector *vector) {
    return vector;
}

Process *CreateStaffrollScene(void) {
    return new StaffrollScene();
}

s32 StaffrollScene::TryInitOnCreate() {
    gZoom[0] = 0x1000;
    reg_GX_POWCNT = (reg_GX_POWCNT & 0xfffffdf1) | 0x20e;
    GX_ResetBankForBG();
    GX_ResetBankForOBJ();
    GX_ResetBankForBGExtPltt();
    GX_ResetBankForOBJExtPltt();
    GX_ResetBankForTex();
    GX_ResetBankForTexPltt();
    GX_ResetBankForClearImage();
    GX_ResetBankForSubBG();
    GX_ResetBankForSubOBJ();
    GX_ResetBankForSubBGExtPltt();
    GX_ResetBankForSubOBJExtPltt();
    GX_SetBankForTex(14);
    GX_SetBankForBG(0x60);
    GX_SetBankForTexPltt(0x10);
    GX_SetBankForOBJ(1);
    GX_SetBankForOBJExtPltt(0);
    GX_SetBankForSubBG(0x80);
    GX_SetBankForSubOBJ(0x100);
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~0x40;
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~0x40;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffbfff9f) | 0x20;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x38000000;
    reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & 0xffcfffef;
    reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & ~0x60;
    NNS_GfdInitFrmTexVramManager(3, 1);
    NNS_GfdInitFrmPlttVramManager(0x10000, 1);
    GX_SetGraphicsMode(1, 0, 1);
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | 0x1100;
    gDispcntLayerBits = 0x11;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    gIsAlternateFileSlotsActive = 0;
    gCameraObject = (CameraPose *) CreateChildOrNullIfEndRequested(PROCESS_KIND_FIXED_ORTHOGRAPHIC_CAMERA, this, 0, 0);
    gViewWidth[0] = 0x100000;
    gViewHeight[0] = 0xc0000;
    StaffrollSceneClearQueuedUploads();
    SetIrqCountCallback(UploadLastQueued);
    LoadShapeModelFile();
    LoadStaffrollAndEndFiles();
    LoadScreenGraphics();
    InitStateAndLoadObjFiles();
    CreateWithStartValues(PROCESS_KIND_STAFFROLL_AND_END, 0, NULL, NULL, NULL, NULL);
    ResetHeapAndLoadSeqAndGroupLists(gStaffrollSceneSeqList, gStaffrollSceneGroupList);
    gWrapMask = -1;
    gViewLeft[0] = 0;
    gViewTop[0] = 0;
    CopyGameCountersToCache();
    RefreshEntryTotalsAndFlags();
    return 1;
}

s32 StaffrollScene::Release() {
    FreeMessageFile();
    ReleaseAllSlotFilesInBothSets();
    ClearIrqCountCallbackPointer();
    StopSeqAndAllSeqArcSlots();
    return 1;
}

void StaffrollScene::NotifyEndRequested() {}

s32 StaffrollScene::DrawObject() {
    DrawGlyphsIfStateInRange();
    DrawChoicePanelByState();
    return 1;
}

s32 StaffrollScene::AdvanceOnExecute() {
    AdvanceSubScreenState();
    AdvanceFadeAndSelectionState();
    return 1;
}

ProcessKind gStaffrollSceneRecord = {CreateStaffrollScene, 0xc, 0x13};

u32 gStaffrollSceneSeqList[2] = {0x6c, 0x70};
u32 gStaffrollSceneGroupList[2] = {5, 0x39};
