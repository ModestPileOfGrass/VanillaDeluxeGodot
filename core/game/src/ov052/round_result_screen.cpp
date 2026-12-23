#include "ov052/round_result_screen.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "autoload_3/bg_scroll_affine_state.h"
#include "main/touch_state.h"
#include "main/input_repeat.h"
#include "main/display_and_geometry_init.h"
#include "main/save_blocks.h"
#include "main/connection_callback_queue.h"
#include "ov000/sub_screen.h"
#include "main/screen_transition.h"
#include "main/file_loading.h"
#include "main/file_slot_loading.h"
#include "main/wireless_connection_stages.h"
#include "main/sound_requests.h"
#include "main/line_rider.h"
#include "main/plane_vector.h"
#include "main/textured_strip.h"
#include "ov052/two_player_course_intro_screen.h"
#include "ov052/common.h"
#include "main/sub_screen_animation.h"
#include "registers.h"
#include "autoload_2/process_create_delete.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "wireless_system_commands.h"
#include "particle_system.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/sound_ids.h"

enum {
    HANDLER_ADVANCE_BUTTON_OFFSET_SHRINK,
    HANDLER_ADVANCE_HOLD_THEN_REQUEST_SCENE,
    HANDLER_DRAW_WINS_AND_BUTTONS,
    HANDLER_NOP_DRAW,
    HANDLER_DRAW_WINS_AND_BUTTONS_WRAPPER_OFFSET_SHRINK,
    HANDLER_ADVANCE_BUTTON_INPUT,
    HANDLER_DRAW_WINS_AND_BUTTONS_WRAPPER_HOLD,
};

extern OamSourceEntry gOwnWinsOamEntriesKindZero0[1];
extern OamSourceEntry gOwnWinsOamEntriesKindOne0[1];
extern OamSourceEntry gOtherWinsOamEntriesKindOne2[3];
extern OamSourceEntry gOtherWinsOamEntriesKindOne1[2];
extern OamSourceEntry gOwnWinsOamEntriesKindZero2[3];
extern OamSourceEntry gOtherWinsOamEntriesKindZero2[3];
extern OamSourceEntry gOtherWinsOamEntriesKindZero0[1];

OamSourceEntry gOtherWinsOamEntriesKindZero1[2] = {{0x400200f8, 0x1346}, {0x41ee00f8, 0xffff1346}};
Process *CreateRoundResultScreen(void) {
    return new RoundResultScreen();
}

RoundResultScreen::RoundResultScreen() {}

RoundResultScreen::~RoundResultScreen() {}

s32 RoundResultScreen::TryInitOnCreate() {
    u8 ownSlot = gOwnParticipantIndex;
    gFadeInBlendPlane1 = 0;
    gFadeInBlendPlane2 = 0x3e;
    gFadeInBlendEv1 = 0x10;
    gFadeInBlendEv2 = 0x10;
    mOwnSlot = ownSlot;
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
    GX_SetBankForTex(6);
    GX_SetBankForBG(8);
    GX_SetBankForTexPltt(0x10);
    GX_SetBankForOBJ(1);
    GX_SetBankForBGExtPltt(0x40);
    GX_SetBankForOBJExtPltt(0x20);
    GX_SetBankForSubBG(0x80);
    GX_SetBankForSubOBJ(0x100);
    GX_SetGraphicsMode(1, 0, 0);
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x38000000) | 0x8000000;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & 0x43) | 0x2004;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x2104;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x204;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x304;
    LoadCompressedFileInto(FILE_MENU_TITLE_USA_D_2D_UI_O_2P_GAME_RESULT_B_U_NCG_BIN, G2_GetBG0CharPtr());
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_RESULT_B_U_NCL_BIN, BG_PLTT_PTR);
    u8 slotKind = gParticipantCharacterIndices[mOwnSlot];
    if (gLastWinnerSlot == mOwnSlot) {
        if (slotKind == 0) {
            LoadCompressedFileInto(FILE_MENU_TITLE_USA_D_2D_UI_O_2P_GAME_RESULT_WINER01_B_U_NSC_BIN, G2_GetBG0ScrPtr());
        } else {
            LoadCompressedFileInto(FILE_MENU_TITLE_USA_D_2D_UI_O_2P_GAME_RESULT_WINER02_B_U_NSC_BIN, G2_GetBG0ScrPtr());
        }
    } else {
        if (slotKind == 0) {
            LoadCompressedFileInto(FILE_MENU_TITLE_USA_D_2D_UI_O_2P_GAME_RESULT_LOSER02_B_U_NSC_BIN, G2_GetBG0ScrPtr());
        } else {
            LoadCompressedFileInto(FILE_MENU_TITLE_USA_D_2D_UI_O_2P_GAME_RESULT_LOSER01_B_U_NSC_BIN, G2_GetBG0ScrPtr());
        }
    }
    if (gLastWinnerSlot == mOwnSlot) {
        LoadCompressedFileInto(FILE_MENU_TITLE_USA_D_2D_UI_O_2P_GAME_RESULT_WIN_B_U_NSC_BIN, G2_GetBG1ScrPtr());
        LoadCompressedFileInto(FILE_MENU_TITLE_USA_D_2D_UI_O_2P_GAME_RESULT_FLAG_WIN_B_U_NSC_BIN, G2_GetBG2ScrPtr());
        gLayoutFiles[0] =
            (LayoutFile *) AcquireHeapFileInActiveSlots(FILE_MENU_TITLE_USA_UI_O_2P_GAME_RESULT_WIN_U_BNCL, 0);
        mPaletteSeries =
            (u8 *) AcquireHeapFileInActiveSlots(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_RESULT_B_U_TEN_NCL_BIN, 0);
        mBg1BitsIndex = 2;
        mBg1BitsTimer = 8;
        mPaletteFrame = 0;
        mPaletteFrameTimer = 6;
    } else {
        LoadCompressedFileInto(FILE_MENU_TITLE_USA_D_2D_UI_O_2P_GAME_RESULT_LOSE_B_U_NSC_BIN, G2_GetBG1ScrPtr());
        LoadCompressedFileInto(FILE_MENU_TITLE_USA_D_2D_UI_O_2P_GAME_RESULT_FLAG_LOSE_B_U_NSC_BIN, G2_GetBG2ScrPtr());
        gLayoutFiles[0] =
            (LayoutFile *) AcquireHeapFileInActiveSlots(FILE_MENU_TITLE_USA_UI_O_2P_GAME_RESULT_LOSE_U_BNCL, 0);
        MIi_CpuCopy32(BG_PLTT_U8 + 0x160, BG_PLTT_U8 + 0x140, 0x20);
        mBg1BitsIndex = 0;
        mBg1BitsTimer = 0;
    }
    LoadCompressedFileInto(FILE_MENU_TITLE_USA_D_2D_UI_O_2P_GAME_RESULT_KABE_B_U_NSC_BIN, G2_GetBG3ScrPtr());
    if (gParticipantCharacterIndices[mOwnSlot] == 1) {
        MIi_CpuCopy32(BG_PLTT_U8 + 0x20, BG_PLTT_PTR, 0x20);
    }
    u8 *objectVram = OBJ_VRAM_U8;
    LoadCompressedFileInto(FILE_MENU_TITLE_UI_O_2P_GAME_RESULT_O_U_NCG_BIN, objectVram + 0x1a000);
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_RESULT_O_U_NCL_BIN, OBJ_PLTT_PTR);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x300010) | 0x200010;
    gDispcntLayerBits = 0x1f;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | 0x1f00;
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~3;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & ~3) | 1;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 3;
    reg_G2_BG0OFS = 4;
    reg_G2_BG1OFS = 0;
    reg_G2_BG2OFS = 0;
    reg_G2_BG3OFS = 0;
    gBgScrollBaseX[1] = 0;
    gBgScrollBaseY[1] = 0;
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~0x40;
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~0x40;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    GXS_SetGraphicsMode(0);
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0xe00;
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_RESULT_B_D_NCG_BIN, G2S_GetBG2CharPtr());
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_RESULT_B_D_NCL_BIN, SUB_BG_PLTT_PTR);
    MIi_CpuCopy32(SUB_BG_PLTT_PTR, SUB_BG_PLTT_U8 + 0xa0, 0x20);
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_RESULT_KABE_B_D_NSC_BIN, G2S_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_MENU_TITLE_USA_UI_O_2P_GAME_RESULT_O_D_NCG_BIN, SUB_OBJ_VRAM_PTR);
    LoadCompressedFileInto(FILE_MENU_TITLE_D_2D_UI_O_2P_GAME_RESULT_O_D_NCL_BIN, SUB_OBJ_PLTT_PTR);
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x300010) | 0x10;
    gLayoutFiles[1] = (LayoutFile *) AcquireHeapFileInActiveSlots(FILE_MENU_TITLE_USA_UI_O_2P_GAME_RESULT_D_BNCL, 0);
    gRectTables[1] = (RectTable *) AcquireHeapFileInActiveSlots(FILE_MENU_TITLE_USA_UI_O_2P_GAME_RESULT_D_BNBL, 0);
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1400;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 2;
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~0x40;
    mState = 0;
    mSelectedButton = 0;
    mButtonOffsets[0].mX = -0x100000;
    mButtonOffsets[0].mY = 0;
    mButtonOffsets[1].mX = 0x100000;
    mButtonOffsets[1].mY = 0;
    mSelectedPaletteOffset = 0;
    mTextPanel.LoadMessages(4);
    if (gLastWinnerSlot == mOwnSlot) {
        mTextPanel.SetupTwoMainCanvases(0x5a, 0x44, 0x5a, 0x94);
        StartSeqUnlessCurrent(BGM_VS_WIN, 0);
    } else {
        mTextPanel.SetupTwoMainCanvases(0x5a, 0x54, 0x5a, 0x14);
        StartSeqUnlessCurrent(BGM_VS_LOSE, 0);
    }
    mStartupFunc = &RoundResultScreen::AdvanceUntilSeqSlotEmpty;
    mIsReady = 0;
    return TRUE;
}

s32 RoundResultScreen::Release() {
    mTextPanel.ReleaseMessages();
    ClearOwnSyncBitWrapper(0);
    if (mSelectedButton != 0) {
        ReleaseAllSlotFilesInBothSets();
        if (gAreMainScreenOverlaysLoaded != 0) {
            ReleaseMainScreenOverlaysAndFiles();
            gAreMainScreenOverlaysLoaded = FALSE;
        }
    }
    reg_G2_BG0OFS = 0;
    return TRUE;
}

void RoundResultScreen::NotifyEndRequested() {}

s32 RoundResultScreen::AdvanceOnExecute() {
    static RoundResultScreenFn advanceHandlersByState[6] = {
        &RoundResultScreen::EnterSlideInState,
        &RoundResultScreen::AdvanceSlideInButtons,
        HandlerForGroup2(HANDLER_ADVANCE_BUTTON_INPUT),
        &RoundResultScreen::AdvanceButtonOffsetGrow,
        HandlerForGroup2(HANDLER_ADVANCE_BUTTON_OFFSET_SHRINK),
        HandlerForGroup2(HANDLER_ADVANCE_HOLD_THEN_REQUEST_SCENE),
    };
    RefreshTouchState();
    if (gLastWinnerSlot == mOwnSlot) {
        CycleBg1BitsAndPalette();
    } else {
        CycleBg1BitsByTable();
    }
    (this->*advanceHandlersByState[mState])();
    if (mStartupFunc) {
        (this->*mStartupFunc)();
    }
    return TRUE;
}

OamSourceEntry gOwnWinsOamEntriesKindZero0[1] = {{0x81f000f0, 0xffff1342}};
OamSourceEntry gOwnWinsOamEntriesKindOne1[2] = {{0x800000f0, 0x1347}, {0x81e000f0, 0xffff1347}};
OamSourceEntry gOwnWinsOamEntriesKindZero2[3] = {{0x801000f0, 0x1342}, {0x81f000f0, 0x1342}, {0x81d000f0, 0xffff1342}};
s32 gOwnWinsOamIndexIfNotLastWinner[2] = {3, 4};
const u8 gBg1BitsByIndex[8] = {0x6, 0x7, 0x8, 0x9, 0x8, 0x7, 0x0, 0x0};  // PORT: C++ linkage, as in the header
OamSourceEntry gSecondButtonOamEntries[12] = {{0x81b040f8, 0x5c}, {0x81d040f8, 0x64}, {0x81f040f8, 0x6c},
                                              {0x801040f8, 0x74}, {0x803040f8, 0x7c}, {0x406080f0, 0x28},
                                              {0x804000f0, 0x2c}, {0x802000f0, 0x3c}, {0x800000f0, 0x3c},
                                              {0x81e000f0, 0x3c}, {0x81c000f0, 0x3c}, {0x81a000f0, 0xffff004c}};
OamSourceEntry gOwnWinsOamEntriesKindOne2[3] = {{0x801000f0, 0x1347}, {0x81f000f0, 0x1347}, {0x81d000f0, 0xffff1347}};
OamSourceEntry *gOtherWinsOamEntriesKindZero[3] = {gOtherWinsOamEntriesKindZero0, gOtherWinsOamEntriesKindZero1,
                                                   gOtherWinsOamEntriesKindZero2};
OamSourceEntry gOtherWinsOamEntriesKindOne1[2] = {{0x400200f8, 0x1340}, {0x41ee00f8, 0xffff1340}};
OamSourceEntry gOwnWinsOamEntriesKindZero1[2] = {{0x800000f0, 0x1342}, {0x81e000f0, 0xffff1342}};
void RoundResultScreen::EnterSlideInState() {
    mTimer = 60;
    mState = ROUND_RESULT_STATE_SLIDE_IN_BUTTONS;
}

void RoundResultScreen::AdvanceSlideInButtons() {
    if (mTimer == 0 && mIsReady != 0) {
        BOOL hasArrived = ApproachTargetValueByFraction(&mButtonOffsets[0].mX, 0, 0x400, 0x30000, 0x800) == 0;
        mButtonOffsets[1].mX = -mButtonOffsets[0].mX;
        if (hasArrived) {
            mState = ROUND_RESULT_STATE_BUTTON_INPUT;
        }
    }
    if (mTimer > 0) {
        mTimer--;
    }
}

void RoundResultScreen::AdvanceButtonInput() {
    u8 previousState = mState;
    u8 previousSelection = mSelectedButton;
    BOOL isNewTouch;
    if (gTouchDown[0] != 0 && gTouchChanged[0] != 0) {
        isNewTouch = 1;
    } else {
        isNewTouch = 0;
    }
    if (isNewTouch) {
        s32 touchedButton = RectTableFindContaining(gRectTables[1], gTouchX[0], gTouchY[0]);
        switch (touchedButton) {
            case 0:
            case 1:
                mSelectedButton = touchedButton;
                mState = ROUND_RESULT_STATE_REQUEST_SCENE;
                mHoldTimer = 30;
                StartSoundId(SE_SYS_DECIDE, NULL);
                break;
        }
    } else {
        u16 pressedBits = gParticipantInputBits[0].mPressedBits;
        if (pressedBits & 1) {
            mState = ROUND_RESULT_STATE_BUTTON_OFFSET_GROW;
            mSelectedPaletteOffset = 2;
            mTimer = 3;
            StartSoundId(SE_SYS_DECIDE, NULL);
        } else if (pressedBits & 0x40) {
            if (previousSelection == 1) {
                mSelectedButton = 0;
                if (gCurrentSlot == 0) {
                    StartSoundId(SE_SYS_CURSOR, NULL);
                }
            }
        } else if (pressedBits & 0x80) {
            if (previousSelection == 0) {
                mSelectedButton = 1;
                StartSoundId(SE_SYS_CURSOR, NULL);
            }
        }
    }
    if (previousState != mState || previousSelection != mSelectedButton) {
        WriteSelectionPalette(mSelectedButton);
    }
}

void RoundResultScreen::AdvanceButtonOffsetGrow() {
    s32 offsetValue = 3 - mTimer << 12;
    PlaneVector *buttonOffset = &mButtonOffsets[mSelectedButton];
    buttonOffset->mX = offsetValue;
    buttonOffset->mY = offsetValue;
    mTimer--;
    if (mTimer == 0) {
        mState = ROUND_RESULT_STATE_BUTTON_OFFSET_SHRINK;
        mTimer = 3;
    }
}

void RoundResultScreen::AdvanceButtonOffsetShrink() {
    s32 offsetValue = mTimer << 12;
    PlaneVector *buttonOffset = &mButtonOffsets[mSelectedButton];
    buttonOffset->mX = offsetValue;
    buttonOffset->mY = offsetValue;
    mTimer--;
    if (mTimer == 0) {
        mState = ROUND_RESULT_STATE_REQUEST_SCENE;
        mHoldTimer = 30;
    }
}

void RoundResultScreen::AdvanceHoldThenRequestScene() {
    if (mHoldTimer == 0) {
        if (mSelectedButton == 0) {
            RequestObjectAndFadeOut(5, 0);
            StopSeqAndClearRequest(30);
            return;
        }
        if (IsMultiBootParentInactive() != 0) {
            gButtonLayouts[0] = gButtonLayouts[1];
        }
        ShutDownConnection();
        BOOL isMultibootChild =
            ((OSSystemWork *) HW_PTR(0x027ffc00))->mWmBootBuf.mBootType == BOOT_INFO_BOOT_TYPE_MULTIBOOT_CHILD;
        if (isMultibootChild) {
            RunMessageScreen();
        }
        RequestObjectAndFadeOut(4, 0);
        StopSeqAndClearRequest(30);
    } else {
        mHoldTimer--;
    }
}

s32 RoundResultScreen::DrawObject() {
    static RoundResultScreenFn drawHandlersByState[6] = {
        HandlerForGroup2(HANDLER_NOP_DRAW),
        &RoundResultScreen::DrawWinsAndButtonsWrapper,
        HandlerForGroup2(HANDLER_DRAW_WINS_AND_BUTTONS),
        &RoundResultScreen::DrawWinsAndButtonsWrapperOffsetGrow,
        HandlerForGroup2(HANDLER_DRAW_WINS_AND_BUTTONS_WRAPPER_OFFSET_SHRINK),
        HandlerForGroup2(HANDLER_DRAW_WINS_AND_BUTTONS_WRAPPER_HOLD),
    };
    RefreshTouchState();
    (this->*drawHandlersByState[mState])();
    return TRUE;
}

s32 gOwnWinsOamIndexIfLastWinner[3] = {0x0, 0x1, 0x2};
s32 gOtherWinsOamIndexIfNotLastWinner[3] = {0x0, 0x1, 0x2};
OamSourceEntry gOtherWinsOamEntriesKindZero0[1] = {{0x41f800f8, 0xffff1346}};
s32 gLastWinnerSlot = 0;
OamSourceEntry gFirstButtonOamEntries[12] = {{0x81b040f8, 0},    {0x81d040f8, 8},    {0x81f040f8, 0x10},
                                             {0x801040f8, 0x18}, {0x803040f8, 0x20}, {0x406080f0, 0x28},
                                             {0x804000f0, 0x2c}, {0x802000f0, 0x3c}, {0x800000f0, 0x3c},
                                             {0x81e000f0, 0x3c}, {0x81c000f0, 0x3c}, {0x81a000f0, 0xffff004c}};
OamSourceEntry gOtherWinsOamEntriesKindOne0[1] = {{0x41f800f8, 0xffff1340}};
OamSourceEntry gOtherWinsOamEntriesKindZero2[3] = {
    {0x400c00f8, 0x1346}, {0x41f800f8, 0x1346}, {0x41e400f8, 0xffff1346}};
void RoundResultScreen::NopDraw() {}

void RoundResultScreen::DrawWinsAndButtonsWrapper() {
    DrawWinsAndButtons();
}

void RoundResultScreen::DrawWinsAndButtons() {
    mTextPanel.Draw();
    u8 ownSlot = mOwnSlot;
    if (gLastWinnerSlot == ownSlot) {
        if (gParticipantCharacterIndices[ownSlot] == 0) {
            u8 winCount = gWinsBySlot[ownSlot];
            AddMainOamEntriesAtEntryPos(gOwnWinsOamIndexIfLastWinner[winCount - 1],
                                        gOwnWinsOamEntriesKindZero[winCount - 1], 0, NULL, 0, 0, 0, 0, 0, 0, 0);
            winCount = gWinsBySlot[mOwnSlot ^ 1];
            if (winCount != 0) {
                AddMainOamEntriesAtEntryPos(gOtherWinsOamIndexIfLastWinner[winCount - 1],
                                            gOtherWinsOamEntriesKindZero[winCount - 1], 0, 0, 0, 0, NULL, 0, 0, 0, 0);
            }
        } else {
            u8 winCount = gWinsBySlot[ownSlot];
            AddMainOamEntriesAtEntryPos(gOwnWinsOamIndexIfLastWinner[winCount - 1],
                                        gOwnWinsOamEntriesKindOne[winCount - 1], 0, NULL, 0, 0, 0, 0, 0, 0, 0);
            winCount = gWinsBySlot[mOwnSlot ^ 1];
            if (winCount != 0) {
                AddMainOamEntriesAtEntryPos(gOtherWinsOamIndexIfLastWinner[winCount - 1],
                                            gOtherWinsOamEntriesKindOne[winCount - 1], 0, 0, 0, 0, NULL, 0, 0, 0, 0);
            }
        }
    } else {
        if ((gParticipantCharacterIndices[ownSlot] ^ 1) == 0) {
            u8 winCount = gWinsBySlot[ownSlot ^ 1];
            AddMainOamEntriesAtEntryPos(gOtherWinsOamIndexIfNotLastWinner[winCount - 1],
                                        gOtherWinsOamEntriesKindOne[winCount - 1], 0, 0, 0, NULL, 0, 0, 0, 0, 0);
            winCount = gWinsBySlot[mOwnSlot];
            if (winCount != 0) {
                AddMainOamEntriesAtEntryPos(gOwnWinsOamIndexIfNotLastWinner[winCount - 1],
                                            gOwnWinsOamEntriesKindOne[winCount - 1], 0, 0, 0, NULL, 0, 0, 0, 0, 0);
            }
        } else {
            u8 winCount = gWinsBySlot[ownSlot ^ 1];
            AddMainOamEntriesAtEntryPos(gOtherWinsOamIndexIfNotLastWinner[winCount - 1],
                                        gOtherWinsOamEntriesKindZero[winCount - 1], 0, 0, 0, 0, NULL, 0, 0, 0, 0);
            winCount = gWinsBySlot[mOwnSlot];
            if (winCount != 0) {
                AddMainOamEntriesAtEntryPos(gOwnWinsOamIndexIfNotLastWinner[winCount - 1],
                                            gOwnWinsOamEntriesKindZero[winCount - 1], 0, 0, 0, 0, NULL, 0, 0, 0, 0);
            }
        }
    }
    u8 unselectedPaletteOffset = 1;
    if (gCurrentSlot != 0) {
        unselectedPaletteOffset = 3;
    }
    u8 firstPaletteOffset;
    u8 secondPaletteOffset;
    if (mSelectedButton == 0) {
        firstPaletteOffset = mSelectedPaletteOffset;
        secondPaletteOffset = unselectedPaletteOffset;
    } else {
        firstPaletteOffset = unselectedPaletteOffset;
        secondPaletteOffset = mSelectedPaletteOffset;
    }
    AddSubOamEntriesAtEntryPos(0, gFirstButtonOamEntries, 0, firstPaletteOffset, 0, 0, 0, NULL, 0,
                               mButtonOffsets[0].mX >> 12, mButtonOffsets[0].mY >> 12);
    AddSubOamEntriesAtEntryPos(1, gSecondButtonOamEntries, 0, secondPaletteOffset, 0, 0, 0, NULL, 0,
                               mButtonOffsets[1].mX >> 12, mButtonOffsets[1].mY >> 12);
}

void RoundResultScreen::DrawWinsAndButtonsWrapperOffsetGrow() {
    DrawWinsAndButtons();
}

void RoundResultScreen::DrawWinsAndButtonsWrapperOffsetShrink() {
    DrawWinsAndButtons();
}

void RoundResultScreen::DrawWinsAndButtonsWrapperHold() {
    DrawWinsAndButtons();
}

void RoundResultScreen::WriteSelectionPalette(s32 paletteIndex) {
    if (mState == ROUND_RESULT_STATE_REQUEST_SCENE) {
        paletteIndex += 2;
    }
    MIi_CpuCopy32(SUB_BG_PLTT_U8 + gSelectionPaletteOffsets[paletteIndex], SUB_BG_PLTT_PTR, 0x20);
}

void RoundResultScreen::CycleBg1BitsAndPalette() {
    mBg1BitsTimer--;
    if (mBg1BitsTimer < 0) {
        if (mBg1BitsIndex == 5) {
            mBg1BitsIndex = 2;
        } else {
            mBg1BitsIndex++;
        }
        mBg1BitsTimer = 8;
        s32 i;
        u16 *screenWords = BG1_SCR_U16() + 0x20;
        for (i = 0; i < 0x80; i++) {
            screenWords[i] = (screenWords[i] & 0xfff) | (mBg1BitsIndex << 12);
        }
    }
    mPaletteFrameTimer--;
    if (mPaletteFrameTimer >= 0) {
        return;
    }
    if (mPaletteFrame == 13) {
        mPaletteFrame = 0;
    } else {
        mPaletteFrame++;
    }
    mPaletteFrameTimer = 6;
    MIi_CpuCopy32(mPaletteSeries + (mPaletteFrame << 5), BG_PLTT_U8 + 0x140, 0x20);
}

void RoundResultScreen::CycleBg1BitsByTable() {
    mBg1BitsTimer--;
    if (mBg1BitsTimer >= 0) {
        return;
    }
    mBg1BitsIndex++;
    if (mBg1BitsIndex == 6) {
        mBg1BitsIndex = 0;
        mBg1BitsTimer = 180;
    } else {
        mBg1BitsTimer = 8;
    }
    u16 *screenWords = BG1_SCR_U16() + 0x260;
    u16 *endWords = screenWords + 0x80;
    u8 tableBits = gBg1BitsByIndex[mBg1BitsIndex];
    for (; screenWords != endWords; screenWords++) {
        *screenWords = (*screenWords & 0xfff) | (tableBits << 12);
    }
}

void RoundResultScreen::AdvanceUntilSeqSlotEmpty() {
    if (IsCurrentSeqSlotEmpty() == 0) {
        return;
    }
    SetOwnSyncBitWrapper(0);
    mStartupFunc = &RoundResultScreen::AdvanceUntilParticipantsReady;
}

OamSourceEntry *gOwnWinsOamEntriesKindZero[3] = {gOwnWinsOamEntriesKindZero0, gOwnWinsOamEntriesKindZero1,
                                                 gOwnWinsOamEntriesKindZero2};
OamSourceEntry *gOtherWinsOamEntriesKindOne[3] = {gOtherWinsOamEntriesKindOne0, gOtherWinsOamEntriesKindOne1,
                                                  gOtherWinsOamEntriesKindOne2};
OamSourceEntry *gOwnWinsOamEntriesKindOne[3] = {gOwnWinsOamEntriesKindOne0, gOwnWinsOamEntriesKindOne1,
                                                gOwnWinsOamEntriesKindOne2};
OamSourceEntry gOwnWinsOamEntriesKindOne0[1] = {{0x81f000f0, 0xffff1347}};
ProcessKind gKindRecord10 = {CreateRoundResultScreen, 0xa, 0x11};
OamSourceEntry gOtherWinsOamEntriesKindOne2[3] = {{0x400c00f8, 0x1340}, {0x41f800f8, 0x1340}, {0x41e400f8, 0xffff1340}};
const u8 gSelectionPaletteOffsets[4] = {0xa0, 0x40, 0x20, 0x60};  // PORT: C++ linkage, as in the header
inline RoundResultScreenFn RoundResultScreen::HandlerForGroup2(s32 use) {
    return use == HANDLER_DRAW_WINS_AND_BUTTONS_WRAPPER_HOLD ? &RoundResultScreen::DrawWinsAndButtonsWrapperHold
           : use == HANDLER_ADVANCE_BUTTON_INPUT             ? &RoundResultScreen::AdvanceButtonInput
           : use == HANDLER_DRAW_WINS_AND_BUTTONS_WRAPPER_OFFSET_SHRINK
               ? &RoundResultScreen::DrawWinsAndButtonsWrapperOffsetShrink
           : use == HANDLER_NOP_DRAW                     ? &RoundResultScreen::NopDraw
           : use == HANDLER_DRAW_WINS_AND_BUTTONS        ? &RoundResultScreen::DrawWinsAndButtons
           : use == HANDLER_ADVANCE_BUTTON_OFFSET_SHRINK ? &RoundResultScreen::AdvanceButtonOffsetShrink
                                                         : &RoundResultScreen::AdvanceHoldThenRequestScene;
}
s32 gOtherWinsOamIndexIfLastWinner[2] = {3, 4};
void RoundResultScreen::AdvanceUntilParticipantsReady() {
    if (DoesAllHaveSyncBitWrapper(0) == 0) {
        return;
    }
    ClearOwnSyncBitWrapper(0);
    mIsReady = 1;
    StartSeqUnlessCurrent(BGM_VS_FAN_LOOP, 0);
    mStartupFunc = 0;
}
