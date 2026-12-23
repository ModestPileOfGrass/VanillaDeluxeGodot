#include "ov130/sound_engine.h"
#include "main/scene_hooks.h"
#include "ov130/object_archive_loading.h"
#include "types.h"
#include "ov130/mgvs_sound_ids.h"
#include "main/archive_slots.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/second_startup_screen.h"
#include "main/connection_callback_queue.h"
#include "main/save_blocks.h"
#include "main/screen_transition_process.h"
#include "main/course_table.h"
#include "main/g3x_init.h"
#include "main/minigames_text_screen.h"
#include "main/set_next_and_loaded_object_id.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "autoload_2/approach_target_values.h"
#include "sound_main_init_and_channel_locks.h"
#include "sound_archive_item_loading.h"
#include "stream_main_and_output_effects.h"
#include "sound_command_queue_7.h"
#include "ov130/animation_file.h"
#include "ov130/menu_widgets.h"
#include "main/nameplate_screen.h"
#include "main/textured_strip.h"
#include "main/remembered_game_state.h"
#include "main/slot_players.h"
#include "main/file_slot_loading.h"
#include "main/common.h"
#include "autoload_2/vector.h"
#include "geometry_buffer_op_write.h"
#include "fixed_vector_math_3.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "model_material_set.h"
#include "animation_object_calc.h"
#include "render_object_animation_objects.h"
#include "model_draw_state.h"
#include "parent_start_and_heap_forwarding.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "render_object_resources.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "render_object_init_function.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "ov000/reactive_object.h"
#include "main/file_slot.h"
#include "flush_memcmp_raise_and_string_copy.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "ov130/common.h"
#include "ov130/entry_menu_screen.h"
#include "background_pointer_getters.h"
#include "cpu_copy_clear_16.h"
#include "registers.h"
#include "main/halt_screen_and_irq_wait.h"
#include "fixed_point_graphics_setup.h"
#include "vram_load_2d_graphics.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "uncompress_to_halfwords.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"

const s16 gEntryMenuRepeatFrameCounts[6] = {0x14, 0xc, 8, 6, 4, 0};

void EntryMenuScreen::PickSelectedOrTouchedEntry() {
    if (TryFindPressedParticipant(NULL, 1) != 0) {
        StartSound(NCS_SE_SYS_DECIDE);
        RequestEntryScene(mSelectedEntryIndex);
        return;
    }
    if (TryGetChangedDownTouchIndex(NULL) == 0) {
        return;
    }
    s32 visibleRowCount = mEntryCount;
    s32 touchHorizontal = gTouchRecords[0].mX;
    s32 touchVertical = gTouchRecords[0].mY;
    s32 rowIndex;
    s32 textRight;
    s32 rowTop;
    if (visibleRowCount >= 10) {
        visibleRowCount = 10;
    }
    for (rowIndex = 0; rowIndex < visibleRowCount; rowIndex++) {
        textRight = strlen((const u8 *) GetEntryText(rowIndex));
        textRight = textRight * 8 + 32;
        rowTop = (rowIndex * 2 + 4) * 8 - 4;
        s32 rowBottom = rowTop + 16;
        if (touchHorizontal >= 32 && touchHorizontal <= textRight && touchVertical >= rowTop &&
            touchVertical < rowBottom && mIsTouchPickEnabled != 0) {
            StartSound(NCS_SE_SYS_DECIDE);
            if (mEntryCount < 10) {
                RequestEntryScene(rowIndex);
            } else if (mSelectedEntryIndex <= mEntryCount - 10) {
                RequestEntryScene(rowIndex + mSelectedEntryIndex);
            } else {
                RequestEntryScene(rowIndex + mEntryCount - 10);
            }
        }
    }
}

BOOL EntryMenuScreen::TryAdvanceUpRepeat() {
    if (TryFindPressedParticipant(NULL, 0x40) != 0) {
        mUpRepeatFrames = 0;
        mUpRepeatStage = 0;
        mUpRepeatFrameCount = gEntryMenuRepeatFrameCounts[mUpRepeatStage];
        return TRUE;
    }
    if (TryFindDownParticipant(NULL, 0x40) != 0) {
        if (ApproachTargetValueHalfword(&mUpRepeatFrames, mUpRepeatFrameCount, 1) != 0) {
            mUpRepeatFrames = 0;
            mUpRepeatFrameCount = gEntryMenuRepeatFrameCounts[mUpRepeatStage];
            ApproachTargetValueHalfword(&mUpRepeatStage, 4, 1);
            return TRUE;
        }
    } else {
        mUpRepeatFrames = 0;
        mUpRepeatStage = 0;
        mUpRepeatFrameCount = 0;
    }
    return FALSE;
}

BOOL EntryMenuScreen::TryAdvanceDownRepeat() {
    if (TryFindPressedParticipant(NULL, 0x80) != 0) {
        mDownRepeatFrames = 0;
        mDownRepeatStage = 0;
        mDownRepeatFrameCount = gEntryMenuRepeatFrameCounts[mDownRepeatStage];
        return TRUE;
    }
    if (TryFindDownParticipant(NULL, 0x80) != 0) {
        if (ApproachTargetValueHalfword(&mDownRepeatFrames, mDownRepeatFrameCount, 1) != 0) {
            mDownRepeatFrameCount = gEntryMenuRepeatFrameCounts[mDownRepeatStage];
            ApproachTargetValueHalfword(&mDownRepeatStage, 4, 1);
            mDownRepeatFrames = 0;
            return TRUE;
        }
    } else {
        mDownRepeatFrames = 0;
        mDownRepeatStage = 0;
        mDownRepeatFrameCount = 0;
    }
    return FALSE;
}

void EntryMenuScreen::MoveSelectedEntry() {
    if (TryAdvanceUpRepeat() != 0) {
        StartSound(NCS_SE_SYS_CURSOR);
        if (mSelectedEntryIndex > 0) {
            mSelectedEntryIndex = mSelectedEntryIndex - 1;
        } else {
            mSelectedEntryIndex = mEntryCount - 1;
        }
        RefreshBg1Scr();
        return;
    }
    if (TryAdvanceDownRepeat() != 0) {
        StartSound(NCS_SE_SYS_CURSOR);
        if (mSelectedEntryIndex < mEntryCount - 1) {
            mSelectedEntryIndex = mSelectedEntryIndex + 1;
        } else {
            mSelectedEntryIndex = 0;
        }
        RefreshBg1Scr();
    }
}

void EntryMenuScreen::RefreshBg1Scr() {
    u16 *mainScrCursor = BG1_SCR_U16();
    u16 *subScrCursor = SUB_BG1_SCR_U16();
    s32 firstVisibleIndex = mSelectedEntryIndex;
    s32 buildtimeStartColumn = 0;
    s32 textStartColumn = 0;
    s32 rowIndex;
    s32 entryCount;
    char *buildtimeCursor;
    s32 buildtimeColumn;
    s32 selectedEntryIndex;
    if (mEntryCount <= 10) {
        firstVisibleIndex = 0;
    } else if (firstVisibleIndex > mEntryCount - 10) {
        firstVisibleIndex = mEntryCount - 10;
    }
    for (rowIndex = 0; rowIndex < 24; rowIndex++) {
        if (rowIndex < 4) {
            if (rowIndex == 0) {
                buildtimeCursor = gBuildtimeText;
                buildtimeColumn = buildtimeStartColumn;
                do {
                    if (*buildtimeCursor != 0) {
                        MIi_CpuClear16(*buildtimeCursor, mainScrCursor, 2);
                        MIi_CpuClear16(*buildtimeCursor, subScrCursor, 2);
                        buildtimeCursor++;
                    } else {
                        MIi_CpuClear16(32, mainScrCursor, 2);
                        MIi_CpuClear16(32, subScrCursor, 2);
                    }
                    buildtimeColumn++;
                    mainScrCursor++;
                    subScrCursor++;
                } while (buildtimeColumn < 32);
            } else {
                MIi_CpuClear16(32, mainScrCursor, 64);
                MIi_CpuClear16(32, subScrCursor, 64);
                mainScrCursor += 32;
                subScrCursor += 32;
            }
        } else {
            s32 entryIndex = firstVisibleIndex + (rowIndex - 4);
            s32 columnIndex;
            char *textCursor;
            if (entryIndex >= 0 && entryIndex < mEntryCount) {
                textCursor = GetEntryText(entryIndex);
            } else {
                MIi_CpuClear16(32, mainScrCursor, 64);
                MIi_CpuClear16(32, subScrCursor, 64);
                mainScrCursor += 32;
                subScrCursor += 32;
                continue;
            }
            columnIndex = textStartColumn;
            do {
                if (columnIndex > 4 && *textCursor != 0) {
                    MIi_CpuClear16(*textCursor, mainScrCursor, 2);
                    MIi_CpuClear16(*textCursor, subScrCursor, 2);
                    textCursor++;
                } else {
                    MIi_CpuClear16(32, mainScrCursor, 2);
                    MIi_CpuClear16(32, subScrCursor, 2);
                }
                columnIndex++;
                mainScrCursor++;
                subScrCursor++;
            } while (columnIndex < 32);
            MIi_CpuClear16(32, mainScrCursor, 64);
            MIi_CpuClear16(32, subScrCursor, 64);
            mainScrCursor += 32;
            subScrCursor += 32;
        }
    }
    entryCount = mEntryCount;
    if (entryCount <= 10) {
        MIi_CpuClear16(0x103e, BG1_SCR_U16() + (mSelectedEntryIndex * 2 + 4) * 32 + 2, 2);
        MIi_CpuClear16(0x103e, SUB_BG1_SCR_U16() + (mSelectedEntryIndex * 2 + 4) * 32 + 2, 2);
        return;
    }
    selectedEntryIndex = mSelectedEntryIndex;
    if (selectedEntryIndex <= entryCount - 10) {
        u16 *mainCell = BG1_SCR_U16() + 130;
        MIi_CpuClear16(0x103e, mainCell, 2);
        u16 *subCell = SUB_BG1_SCR_U16() + 130;
        MIi_CpuClear16(0x103e, subCell, 2);
        return;
    }
    u16 *mainCell = BG1_SCR_U16() + ((selectedEntryIndex - entryCount + 10) * 2 + 4) * 32 + 2;
    MIi_CpuClear16(0x103e, mainCell, 2);
    u16 *subCell = SUB_BG1_SCR_U16() + ((mSelectedEntryIndex - mEntryCount + 10) * 2 + 4) * 32 + 2;
    MIi_CpuClear16(0x103e, subCell, 2);
}

BOOL EntryMenuScreen::TryPassCreateGate() {
    u8 *subBg1CharDest;
    u8 *mainBg1CharDest;
    if (EndFadeProcess::TryPassCreateGate() == 0) {
        return FALSE;
    }
    DisableEachVramBankWrapper();
    mIsTouchPickEnabled = 1;
    SetEntryCount();
    reg_GXS_DB_DISPCNT |= 0x10000;
    GX_SetGraphicsMode(1, 0, 0);
    GXS_SetGraphicsMode(0);
    reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & 0xffcfffef;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x38000000;
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    GX_SetBankForBG(3);
    GX_SetBankForOBJ(0x10);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    reg_G2_BG1CNT = reg_G2_BG1CNT & 0x43 | 0x10;
    reg_G2S_DB_BG1CNT = reg_G2S_DB_BG1CNT & 0x43 | 0x10;
    mainBg1CharDest = BG1_CHAR_U8() + 0x400;
    UncompressToHalfwords(gBg1CharDataCompressed, mainBg1CharDest);
    subBg1CharDest = SUB_BG1_CHAR_U8() + 0x400;
    UncompressToHalfwords(gBg1CharDataCompressed, subBg1CharDest);
    GX_LoadBGPltt(gEntryMenuBgPalette, 0, 6);
    GXS_LoadBGPltt(gEntryMenuBgPalette, 0, 6);
    mSelectedEntryIndex = 0;
    RefreshBg1Scr();
    gMainDispcntFlags = 2;
    gSubDispcntFlags = 2;
    SetMainBg1Scroll(0, 0);
    SetSubBg1Scroll(0, 0);
    return TRUE;
}

BOOL EntryMenuScreen::TryPassExecuteGate() {
    if (EndFadeProcess::TryPassExecuteGate() == 0) {
        return FALSE;
    }
    MoveSelectedEntry();
    PickSelectedOrTouchedEntry();
    return TRUE;
}

EntryMenuScreen::~EntryMenuScreen() {}
