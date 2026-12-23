#include "ov130/sound_engine.h"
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
#include "autoload_3/sound_player_state_and_kind_records.h"
#include "ov130/common.h"
#include "ov130/entry_cell_tables.h"
#include "ov130/title_screen.h"
#include "ov130/quaternion.h"

u8 gUnreadIsPopupScreenSaved;
u8 gPickedLevelImageGroupPlusOne;
u8 gIsValueTableWriteRequested;
s32 gPickedPlainEntryKind;
s32 gSelectedEntryGroup;
s32 gCurrentEntryIndex;
s32 gUnreadClearedAtMenuArchivesReset;
u16 gPickedObjectId;
PlainEntryCell gPickedPlainEntryCell;
s32 gSelectedLevel;

void ResetMenuArchivesAndSound(void) {
    gUnreadClearedAtMenuArchivesReset = 0;
    gSelectedEntryGroup = 0;
    gPickedRecordIndex = -1;
    UnloadArchiveSlotsLoadedFromFile();
    StopMusic(0);
    StopAndStartOutputEffect();
    ClearUnreadSoundEngineByte();
    SetMenuLevel(0);
    gIsSoundGroupSetUp = 0;
}

BOOL TryEndWirelessResetAndRequestTitle(void) {
    BOOL isStateNotZeroEightOrNine = FALSE;
    BOOL isStateNotZeroOrNine = FALSE;
    u8 connectionState = gConnectionState;
    if (connectionState != 0) {
        if (connectionState != CONNECTION_STATE_SHUT_DOWN) {
            isStateNotZeroOrNine = TRUE;
        }
    }
    if (isStateNotZeroOrNine != 0) {
        if (connectionState != 8) {
            isStateNotZeroEightOrNine = TRUE;
        }
    }
    if (isStateNotZeroEightOrNine != 0) {
        ShutDownConnection();
    }
    if (ConnectionMB_IsMultiBootChild() != 0) {
        return FALSE;
    }
    ResetMenuArchivesAndSound();
    RequestObjectIfChangedWithValue(0x148, 0, 0);
    return TRUE;
}

void SetupSoundGroupByCode(s32 musicId) {
    s32 groupId;
    switch (musicId) {
        case 11:
            groupId = 8;
            break;
        case 6:
            groupId = 9;
            break;
        case 13:
            groupId = 10;
            break;
        case 12:
            groupId = 11;
            break;
        case 5:
            groupId = 12;
            break;
        case 8:
            groupId = 13;
            break;
        case 10:
            groupId = 14;
            break;
        case 9:
            groupId = 15;
            break;
        case 7:
            groupId = 16;
            break;
        case 14:
            groupId = 17;
            break;
        case 15:
            groupId = 18;
            break;
        case 29:
            groupId = 19;
            break;
        case 30:
            groupId = 20;
            break;
        default:
            return;
    }
    SetupSoundGroupWithOne(groupId);
}

void LoadNextObjectArchivesAndSoundGroup(s32 unusedArgument) {
    u16 previousObjectId = gLoadedObjectId;
    u16 nextObjectId = gNextObjectId;
    KindTableRecord *nextKindRecord = NULL;
    if (previousObjectId != nextObjectId) {
        nextKindRecord = gKindRecordsByNumber[nextObjectId];
        if (previousObjectId == 0x181) {
            TryLoadArchiveSlotList(nextKindRecord->mArchiveSlotList, 0, NULL);
        } else {
            TryReloadArchiveSlotList(nextKindRecord->mArchiveSlotList,
                                     gKindRecordsByNumber[previousObjectId]->mArchiveSlotList, 1, NULL);
        }
        gLoadedObjectId = nextObjectId;
    }
    if (ConnectionMB_IsMultiBootChild() == 0) {
        return;
    }
    if (nextKindRecord == NULL) {
        return;
    }
    SetupSoundGroupByCode(nextKindRecord->mMusicId);
}

s32 QueueNextObjectArchiveLoad(void) {
    return RunOrQueueCallbackWithStage(LoadNextObjectArchivesAndSoundGroup, 0, 10, 1);
}

void SetupSoundGroup5Callback(s32 unusedArgument) {
    SetupSoundGroupWithOne(5);
}
