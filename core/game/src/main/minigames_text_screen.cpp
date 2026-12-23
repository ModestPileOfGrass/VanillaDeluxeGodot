#include "main/minigames_text_screen.h"
#include "registers.h"
#include "autoload_3/sound_engine_flags.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/parent_session_connection.h"
#include "main/halt_snapshot.h"
#include "main/system_init_and_sleep.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_loading.h"
#include "main/wireless_connection_stages.h"
#include "main/text_rendering.h"
#include "main/scene_hooks.h"
#include "main/screen_oam.h"
#include "main/end_fade_process.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "main/input_repeat.h"

char gIplNcgPath[] = "/ipl/d_2d_new_mario_ncg.bin";
char gIplNclPath[] = "/ipl/d_2d_new_mario_ncl.bin";
u16 gMinigamesTitleJapanese[17] = {0x4e,   0x65, 0x77,   0x30b9, 0x30fc, 0x30d1, 0x30fc, 0x30de, 0x30ea,
                                   0x30aa, 0x20, 0x30df, 0x30cb, 0x30b2, 0x30fc, 0x30e0, 0x0};
u16 gMinigamesTitleEnglish[32] = {0x4e, 0x65, 0x77, 0x20, 0x53, 0x75, 0x70, 0x65, 0x72, 0x20, 0x4d,
                                  0x61, 0x72, 0x69, 0x6f, 0x20, 0x42, 0x72, 0x6f, 0x73, 0x2e, 0x20,
                                  0x4d, 0x69, 0x6e, 0x69, 0x67, 0x61, 0x6d, 0x65, 0x73, 0x0};
u16 gMinigamesDescriptionJapanese[36] = {0x30bf, 0x30c3, 0x30c1, 0x30da, 0x30f3, 0x3092, 0x3064, 0x304b, 0x3046,
                                         0x30df, 0x30cb, 0x30b2, 0x30fc, 0x30e0, 0x304c, 0x3044, 0x3063, 0x3071,
                                         0x3044, 0xff01, 0xa,    0x34,   0x306b, 0x3093, 0x307e, 0x3067, 0x305f,
                                         0x3044, 0x305b, 0x3093, 0x3067, 0x304d, 0x307e, 0x3059, 0x3002, 0x0};
u16 gMinigamesDescriptionEnglish[61] = {0x50, 0x6c, 0x61, 0x79, 0x20, 0x74, 0x6f, 0x6e, 0x73, 0x20, 0x6f, 0x66, 0x20,
                                        0x54, 0x6f, 0x75, 0x63, 0x68, 0x20, 0x53, 0x63, 0x72, 0x65, 0x65, 0x6e, 0x20,
                                        0x6d, 0x69, 0x6e, 0x69, 0x67, 0x61, 0x6d, 0x65, 0x73, 0xa,  0x77, 0x69, 0x74,
                                        0x68, 0x20, 0x75, 0x70, 0x20, 0x74, 0x6f, 0x20, 0x66, 0x6f, 0x75, 0x72, 0x20,
                                        0x70, 0x6c, 0x61, 0x79, 0x65, 0x72, 0x73, 0x21, 0x0};
ParentSessionInfo gMinigamesParentInfoRegion45 = {
    0, gMinigamesTitleEnglish, gMinigamesDescriptionEnglish, gIplNcgPath, gIplNclPath, 0x00800056, 4};
ParentSessionInfo gMinigamesParentInfoOtherRegion = {
    0, gMinigamesTitleEnglish, gMinigamesDescriptionEnglish, gIplNcgPath, gIplNclPath, 0x00400151, 4};
ParentSessionInfo gMinigamesParentInfoRegion4a = {
    0, gMinigamesTitleJapanese, gMinigamesDescriptionJapanese, gIplNcgPath, gIplNclPath, 0x103, 4};

u32 GetMinigamesGgidForRegionCode(void) {
    switch (gRegionCode) {
        case REGION_CODE_J:
            return 0x00000103;
        case REGION_CODE_E:
            return 0x00800056;
        case REGION_CODE_U:
        default:
            return 0x00400151;
    }
}

ParentSessionInfo *GetMinigamesParentInfoForRegionCode(void) {
    switch (gRegionCode) {
        case REGION_CODE_J:
            return &gMinigamesParentInfoRegion4a;
        case REGION_CODE_E:
            return &gMinigamesParentInfoRegion45;
        case REGION_CODE_U:
        default:
            return &gMinigamesParentInfoOtherRegion;
    }
}

void RegisterTextScreenCallbacks(void) {
    RegisterConnectionCallbacks(SuspendAndAdvanceSound, SetupTextScreenByMultiBootRole, AddLinkLevelOamEntry);
}

void SetMinigamesGgidAndTryParentEntry(void) {
    gSessionGgid = GetMinigamesGgidForRegionCode();
    TryStartParentEntry();
}

BOOL SetMinigamesGgidAndTryStartParent(void) {
    gSessionGgid = GetMinigamesGgidForRegionCode();
    return TryStartParentSessionWithInfo(GetMinigamesParentInfoForRegionCode());
}

BOOL SetMinigamesGgidAndTryStartFakeScan(void) {
    gSessionGgid = GetMinigamesGgidForRegionCode();
    return TryStartFakeScanConnection();
}

void AddLinkLevelOamEntry(u32 tile, u32 palette) {
    AddCenteredScreenOamEntry(0, 8, 184, tile, palette, 0x40000000, 0);
}

void SuspendAndAdvanceSound(void) {
    SuspendUntilNextIrq();
    if (gIsSoundEngineReady != 0) {
        AdvanceSound();
    }
}

void LoadTextScreenBackgrounds(void) {
    void *paletteFileData;
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2_GetBG3CharPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2S_GetBG3CharPtr());
    paletteFileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    GX_LoadBGPltt(paletteFileData, 0, 512);
    MIi_CpuClear16(0, BG_PLTT_PTR, 2);
    GXS_LoadBGPltt(paletteFileData, 0, 512);
    MIi_CpuClear16(0, SUB_BG_PLTT_PTR, 2);
    FreeBlockIfNotNull(paletteFileData);
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON03_NSC_BIN, G2_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON03_NSC_BIN, G2S_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_LAYER13_NSC_BIN, G2S_GetBG2ScrPtr());
}

void SetupScreensAndRenderText(u32 textIndex, u32 subBg1ScrollY) {
    MIi_CpuClear16(0, BG_PLTT_PTR, 2);
    MIi_CpuClear16(0, SUB_BG_PLTT_PTR, 2);
    gMainDispcntFlags = 0;
    gSubDispcntFlags = 0;
    reg_GX_DISPCNT &= ~0x1f00;
    reg_GXS_DB_DISPCNT &= ~0x1f00;
    FlushAndDisableG3x();
    DisableEachVramBankWrapper();
    GX_SetBankForBG(1);
    GX_SetBankForOBJ(0x60);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    GX_SetGraphicsMode(1, 0, 0);
    GXS_SetGraphicsMode(0);
    reg_GX_DISPCNT &= 0xffcfffef;
    reg_GXS_DB_DISPCNT &= 0xffcfffef;
    reg_GX_DISPCNT &= ~0x7000000;
    reg_GX_DISPCNT &= ~0x38000000;
    reg_GX_POWCNT |= 0x8000;
    reg_G2_BLDCNT = 0;
    reg_G2S_DB_BLDCNT = 0;
    reg_GX_DISPCNT &= ~0xe000;
    reg_GXS_DB_DISPCNT &= ~0xe000;
    gSceneHooks = NULL;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x810;
    reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & 0x43) | 0x8;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x610;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x810;
    reg_G2_BG3CNT &= ~0x40;
    reg_G2_BG3CNT &= ~0x3;
    reg_G2_BG3OFS = 0;
    SetMainBg3Scroll(0, 0);
    reg_G2S_DB_BG1CNT &= ~0x40;
    reg_G2S_DB_BG2CNT &= ~0x40;
    reg_G2S_DB_BG3CNT &= ~0x40;
    reg_G2S_DB_BG1CNT &= ~0x3;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~0x3) | 0x1;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~0x3) | 0x2;
    reg_G2S_DB_BG1OFS = 0x01ff0000 & (subBg1ScrollY << 16);
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG3OFS = 0;
    SetSubBg1Scroll(0, subBg1ScrollY);
    SetSubBg2Scroll(0, 0);
    SetSubBg3Scroll(0, 0);
    LoadTextScreenBackgrounds();
    gMainDispcntFlags = 8;
    gSubDispcntFlags = 14;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | 0x800;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0xe00;
    {
        u8 *subBg1Char = SUB_BG1_CHAR_U8();
        u16 *subBg1Screen = SUB_BG1_SCR_U16();
        SetupTextTargetsAndClearMap(subBg1Char, 0, 15, subBg1Screen, 228, 24, 12);
    }
    RenderTextToScreenMap(textIndex, 0, 0, 1, 0);
}

s32 AdvanceSoundAndHideScreensOnPressed(void) {
    BOOL x;
    if (gIsSoundEngineReady != 0) {
        AdvanceSound();
    }
    x = gConnectionState == CONNECTION_STATE_SHUT_DOWN;
    if (x && ConnectionMB_IsMultiBootChild() == 0) {
        AdvanceConnection();
        UpdateInputAndRepeatBits();
        if (gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & 1) {
            reg_GX_DISPCNT &= ~0x1f00;
            reg_GXS_DB_DISPCNT &= ~0x1f00;
            UpdateSleepWhileStateThenForward(0x00020100);
        }
    }
    return 0;
}

void SetupTextScreenByMultiBootRole(void) {
    u32 textIndex;
    u32 subBg1ScrollY;
    if (ConnectionMB_IsMultiBootChild() != 0) {
        textIndex = 0xa5;
        subBg1ScrollY = 8;
    } else {
        textIndex = 0xa6;
        subBg1ScrollY = 0;
    }
    SetupScreensAndRenderText(textIndex, subBg1ScrollY);
    EnableLcdPowerAndRestoreBacklight();
    if (gIsSoundEngineReady != 0) {
        SetPlayableSeqCounts();
        StartSound(NCS_SE_BTL_CONNECT_ERROR);
        StopSeqsAndClearCountsExceptOne();
        StopMusic(0);
        gAfterIrqWaitHook = AdvanceSoundAndHideScreensOnPressed;
    }
    ClearSleepStateDelayedUpdateLoop();
}

void ShowTextScreenAndRestoreLcd(u32 textIndex, u32 subBg1ScrollY, BOOL useFullSetup) {
    BOOL y = FALSE;
    BOOL x = FALSE;
    u8 connectionState = gConnectionState;
    if (connectionState != 0 && connectionState != CONNECTION_STATE_SHUT_DOWN) {
        x = TRUE;
    }
    if (x && connectionState != 8) {
        y = TRUE;
    }
    if (y) {
        ShutDownConnection();
    }
    if (useFullSetup) {
        SetupScreensAndRenderText(textIndex, subBg1ScrollY);
    } else {
        gMainDispcntFlags = 8;
        gSubDispcntFlags = 8;
        reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | 0x800;
        reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x800;
        LoadTextScreenBackgrounds();
        {
            u8 *subBg1Char = SUB_BG1_CHAR_U8();
            u16 *subBg1Screen = SUB_BG1_SCR_U16();
            SetupTextTargetsAndClearMap(subBg1Char, 0, 15, subBg1Screen, 228, 24, 12);
        }
        RenderTextToScreenMap(textIndex, 0, 0, 1, 0);
        SetSubBg1Scroll(0, subBg1ScrollY);
        SetSubBg2Scroll(0, 0);
        reg_G2S_DB_BG1OFS = 0x01ff0000 & (subBg1ScrollY << 16);
        reg_G2S_DB_BG2OFS = 0;
        gSubDispcntFlags = 14;
        reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0xe00;
    }
    EnableLcdPowerAndRestoreBacklight();
    if (gIsSoundEngineReady != 0) {
        StopSeqsAndClearCountsExceptOne();
        StopMusic(0);
        AdvanceSound();
    }
    HaltSkippingHaltScreen();
}
