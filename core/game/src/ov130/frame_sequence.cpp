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
#include "main/main_oam_entries.h"
#include "ov127/common.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"

void AddOamEntryWithMatrix(s32 listIndex, OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, s32 upperField,
                           s32 lowerField, s32 *matrix) {
    OamSourceEntry *sourceEntry = entries;
    OamSourceEntry *sourceEntryAlias = (OamSourceEntry *) entries;
    OamRecord *record;
    s32 *usedMatrixCountPointer;
    s32 *recordCountPointer;
    s32 column;
    s32 row;
    s32 oamWidth;
    s32 oamHeight;
    s32 matrixIndex;
    s32 recordWordBits;
    s32 i;
    if (listIndex == 0) {
        recordCountPointer = &gFirstScreenOamEntryCount;
        i = *recordCountPointer;
        if (i >= 128) {
            return;
        }
        usedMatrixCountPointer = &gFirstScreenMatrixRecordCount;
        record = gOamBufferFirstScreen + i;
    } else {
        recordCountPointer = &gSecondScreenOamEntryCount;
        i = *recordCountPointer;
        if (i >= 128) {
            return;
        }
        usedMatrixCountPointer = &gSecondScreenMatrixRecordCount;
        record = gOamBufferSecondScreen + i;
    }
    column = sourceEntryAlias->mX;
    if (column >= 256) {
        column -= 512;
    }
    row = sourceEntry->mYSigned;
    column += anchorColumn;
    row += anchorRow;
    oamWidth = GetOamWidth((sourceEntry->mUnk_00 << 16) >> 30, sourceEntry->mUnk_00 >> 30);
    oamHeight = GetOamHeight((sourceEntry->mUnk_00 << 16) >> 30, sourceEntry->mUnk_00 >> 30);
    if (matrix != NULL) {
        if (((sourceEntry->mUnk_00 << 22) >> 30) != 1) {
            column -= oamWidth >> 1;
            row -= oamHeight >> 1;
            oamWidth <<= 1;
            oamHeight <<= 1;
        }
    }
    if (column + oamWidth < 0) {
        return;
    }
    if (column > 256) {
        return;
    }
    if (row + oamHeight < 0) {
        return;
    }
    if (row > 192) {
        return;
    }
    if (upperField == -1) {
        upperField = (sourceEntry->mUnk_04 << 16) >> 28;
    }
    if (lowerField == -1) {
        lowerField = (sourceEntry->mUnk_04 << 20) >> 30;
    }
    if (matrix != NULL) {
        matrixIndex = FindOrAddMatrix(record - *recordCountPointer, usedMatrixCountPointer, matrix);
        if (matrixIndex == -1) {
            return;
        }
        if (((sourceEntry->mUnk_00 << 22) >> 30) == 1) {
            recordWordBits = 0x100;
        } else {
            recordWordBits = 0x300;
        }
    } else {
        matrixIndex = 0;
        recordWordBits = sourceEntry->mUnk_00 & 0x30000000;
    }
    WriteOamRecordWords(record, column, row, lowerField, sourceEntryAlias->mFlagBits6To7, sourceEntryAlias->mUnk_0c,
                        recordWordBits, sourceEntryAlias->mUnk_00 & 0xc000c000, sourceEntryAlias->mUnk_0d,
                        sourceEntryAlias->mT, upperField, matrixIndex);
    *recordCountPointer += 1;
}

OamRecord *AddOamEntryWithScaleAndAngle(s32 listIndex, OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow,
                                        s32 upperField, s32 lowerField, s32 scale, u16 angle) {
    OamSourceEntry *sourceEntry = entries;
    OamSourceEntry *sourceEntryAlias = (OamSourceEntry *) entries;
    s32 oamWidth;
    OamRecord *record;
    s32 column;
    s32 row;
    s32 *usedMatrixCountPointer;
    s32 *recordCountPointer;
    s32 oamHeight;
    s32 matrixIndex;
    s32 recordWordBits;
    s32 matrix[4];
    s32 i;
    if (listIndex == 0) {
        recordCountPointer = &gFirstScreenOamEntryCount;
        i = *recordCountPointer;
        if (i >= 128) {
            return NULL;
        }
        usedMatrixCountPointer = &gFirstScreenMatrixRecordCount;
        record = gOamBufferFirstScreen + i;
    } else {
        recordCountPointer = &gSecondScreenOamEntryCount;
        i = *recordCountPointer;
        if (i >= 128) {
            return NULL;
        }
        usedMatrixCountPointer = &gSecondScreenMatrixRecordCount;
        record = gOamBufferSecondScreen + i;
    }
    column = sourceEntryAlias->mX;
    if (column >= 256) {
        column -= 512;
    }
    row = sourceEntry->mYSigned;
    oamWidth = GetOamWidth((sourceEntry->mUnk_00 << 16) >> 30, sourceEntry->mUnk_00 >> 30);
    oamHeight = GetOamHeight((sourceEntry->mUnk_00 << 16) >> 30, sourceEntry->mUnk_00 >> 30);
    if (angle != 0) {
        s32 evenEntry = FX_SinIdx((u16) (s16) angle);
        s32 oddEntry = FX_CosIdx((u16) (s16) angle);
        s32 centerRow = row + (oamHeight >> 1);
        s32 centerColumn = column + (oamWidth >> 1);
        s32 rotatedColumn = centerColumn * oddEntry - centerRow * evenEntry;
        s32 rotatedRow = centerRow * oddEntry + centerColumn * evenEntry;
        column = (rotatedColumn >> 12) - (oamWidth >> 1);
        row = (rotatedRow >> 12) - (oamHeight >> 1);
    }
    if (scale != 0x1000 || angle != 0) {
        if (((sourceEntry->mUnk_00 << 22) >> 30) != 1) {
            column -= oamWidth >> 1;
            row -= oamHeight >> 1;
            oamWidth <<= 1;
            oamHeight <<= 1;
        }
    }
    column += anchorColumn;
    row += anchorRow;
    if (angle != 0) {
        if (oamWidth < oamHeight) {
            oamWidth = oamHeight;
        }
        if (column + oamWidth < 0 || column > 256) {
            return NULL;
        }
        if (row + oamWidth < 0 || row > 192) {
            return NULL;
        }
    } else {
        if (column + oamWidth < 0 || column > 256) {
            return NULL;
        }
        if (row + oamHeight < 0 || row > 192) {
            return NULL;
        }
    }
    if (upperField == -1) {
        upperField = (sourceEntry->mUnk_04 << 16) >> 28;
    }
    if (lowerField == -1) {
        lowerField = (sourceEntry->mUnk_04 << 20) >> 30;
    }
    if (scale != 0x1000 || angle != 0) {
        s32 matrixOddEntry = FX_CosIdx(angle);
        s32 matrixEvenEntry = FX_SinIdx(angle);
        s32 scaledOddEntry = (matrixOddEntry * scale + 0x800) >> 12;
        matrix[0] = scaledOddEntry;
        matrix[1] = ((matrixEvenEntry * scale + 0x800) >> 12);
        matrix[2] = -((matrixEvenEntry * scale + 0x800) >> 12);
        matrix[3] = scaledOddEntry;
        if (sourceEntryAlias->mUnk_00 & 0x10000000) {
            matrix[1] = -((matrixEvenEntry * scale + 0x800) >> 12);
            matrix[0] = -scaledOddEntry;
        }
        if (sourceEntryAlias->mUnk_00 & 0x20000000) {
            matrix[2] = -matrix[2];
            matrix[3] = -matrix[3];
        }
        matrixIndex = FindOrAddMatrix(record - *recordCountPointer, usedMatrixCountPointer, matrix);
        if (matrixIndex == -1) {
            return NULL;
        }
        if (((sourceEntry->mUnk_00 << 22) >> 30) == 1) {
            recordWordBits = 0x100;
        } else {
            recordWordBits = 0x300;
        }
    } else {
        matrixIndex = 0;
        recordWordBits = sourceEntry->mUnk_00 & 0x30000000;
    }
    WriteOamRecordWords(record, column, row, lowerField, sourceEntryAlias->mFlagBits6To7, sourceEntryAlias->mUnk_0c,
                        recordWordBits, sourceEntryAlias->mUnk_00 & 0xc000c000, sourceEntryAlias->mUnk_0d,
                        sourceEntryAlias->mT, upperField, matrixIndex);
    *recordCountPointer += 1;
    return record;
}

void AddOamEntriesToSecondListEx(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, s32 upperField,
                                 s32 lowerField) {
    AddOamEntriesWithScaleAndAngle(1, entries, anchorColumn, anchorRow, upperField, lowerField, 0x1000, 0x1000, 0, -1);
}

void AddOamEntriesToSecondList(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow) {
    AddOamEntriesWithScaleAndAngle(1, entries, anchorColumn, anchorRow, -1, -1, 0x1000, 0x1000, 0, -1);
}

void AddOamEntriesWithScaleAndAngle(s32 listIndex, OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow,
                                    s32 upperField, s32 lowerField, s32 horizontalScale, s32 verticalScale, s32 angle,
                                    s32 overrideField) {
    OamSourceEntry *entry = entries;
    s32 *recordCountPtr;
    s32 *matrixUsedCountPtr;
    s32 matrixIndex;
    s32 fieldValue;
    s32 oamWidth;
    OamRecord *record;
    s32 entryColumn;
    s32 entryRow;
    s32 oamHeight;
    s32 matrix[4];
    if (listIndex == 0) {
        record = gOamBufferFirstScreen + gFirstScreenOamEntryCount;
        recordCountPtr = &gFirstScreenOamEntryCount;
        matrixUsedCountPtr = &gFirstScreenMatrixRecordCount;
    } else {
        record = gOamBufferSecondScreen + gSecondScreenOamEntryCount;
        recordCountPtr = &gSecondScreenOamEntryCount;
        matrixUsedCountPtr = &gSecondScreenMatrixRecordCount;
    }
    s32 rotationTableIndex = ((u16) (s16) angle >> 4) * 2;
    s32 defaultMatrixIndex = 0;
    s32 fieldValueHigh = 0x300;
    s32 fieldValueLow = 0x100;
    while (true) {
        if (*recordCountPtr >= 128) {
            return;
        }
        OamSourceEntry *oamSource = (OamSourceEntry *) entry;
        entryColumn = oamSource->mX;
        if (entryColumn >= 256) {
            entryColumn -= 512;
        }
        entryRow = entry->mYSigned;
        oamWidth = GetOamWidth((entry->mUnk_00 << 16) >> 30, entry->mUnk_00 >> 30);
        oamHeight = GetOamHeight((entry->mUnk_00 << 16) >> 30, entry->mUnk_00 >> 30);
        if (horizontalScale != 0x1000 || verticalScale != 0x1000 || angle != 0) {
            s32 centerX = (entryColumn + (oamWidth >> 1)) << 12;
            s32 centerY = (entryRow + (oamHeight >> 1)) << 12;
            s32 halfWidth = oamWidth >> 1;
            s32 halfHeight = oamHeight >> 1;
            if (horizontalScale != 0x1000) {
                centerX = FX_Div(centerX, horizontalScale);
            }
            if (verticalScale != 0x1000) {
                centerY = FX_Div(centerY, verticalScale);
            }
            if (angle != 0) {
                s32 sineValue = FX_SinCosTable_[rotationTableIndex];
                s32 cosineValue = FX_SinCosTable_[rotationTableIndex + 1];
                s64 sineTimesY = (s64) sineValue * centerY;
                s64 cosineTimesY = (s64) cosineValue * centerY;
                s64 cosineTimesX = (s64) cosineValue * centerX;
                s64 sineTimesX = (s64) sineValue * centerX;
                s32 rotatedX = (s32) ((cosineTimesX + 0x800) >> 12) - (s32) ((sineTimesY + 0x800) >> 12);
                s32 rotatedY = (s32) ((cosineTimesY + 0x800) >> 12) + (s32) ((sineTimesX + 0x800) >> 12);
                entryColumn = (rotatedX >> 12) - halfWidth;
                entryRow = (rotatedY >> 12) - halfHeight;
            } else {
                entryColumn = (centerX >> 12) - halfWidth;
                entryRow = (centerY >> 12) - halfHeight;
            }
            if (((entry->mUnk_00 << 22) >> 30) != 1) {
                entryColumn -= halfWidth;
                oamWidth <<= 1;
                entryRow -= halfHeight;
                oamHeight <<= 1;
            }
        }
        entryColumn += anchorColumn;
        entryRow += anchorRow;
        if (angle != 0) {
            if (oamWidth < oamHeight) {
                oamWidth = oamHeight;
            }
            if (entryColumn + oamWidth < 0 || entryColumn > 256) {
                if (entry->mUnk_06 == 0xffff) {
                    return;
                }
                entry++;
                continue;
            }
            if (entryRow + oamWidth < 0 || entryRow > 192) {
                if (entry->mUnk_06 == 0xffff) {
                    return;
                }
                entry++;
                continue;
            }
        } else {
            if (entryColumn + oamWidth < 0 || entryColumn > 256) {
                if (entry->mUnk_06 == 0xffff) {
                    return;
                }
                entry++;
                continue;
            }
            if (entryRow + oamHeight < 0 || entryRow > 192) {
                if (entry->mUnk_06 == 0xffff) {
                    return;
                }
                entry++;
                continue;
            }
        }
        s32 upperValue;
        s32 lowerValue;
        if (upperField == -1) {
            upperValue = (entry->mUnk_04 << 16) >> 28;
        } else {
            upperValue = upperField;
        }
        if (lowerField == -1) {
            lowerValue = (entry->mUnk_04 << 20) >> 30;
        } else {
            lowerValue = lowerField;
        }
        if (overrideField > 0) {
            oamHeight = overrideField;
        } else {
            oamHeight = (entry->mUnk_00 << 20) >> 30;
        }
        if (horizontalScale != 0x1000 || verticalScale != 0x1000 || angle != 0) {
            s32 matrixTableIndex = (angle >> 4) * 2;
            s16 cosineForMatrix = FX_SinCosTable_[matrixTableIndex + 1];
            s16 sineForMatrix = FX_SinCosTable_[matrixTableIndex];
            matrix[0] = (cosineForMatrix * horizontalScale + 0x800) >> 12;
            matrix[1] = (sineForMatrix * horizontalScale + 0x800) >> 12;
            matrix[2] = -((sineForMatrix * verticalScale + 0x800) >> 12);
            matrix[3] = (cosineForMatrix * verticalScale + 0x800) >> 12;
            if (oamSource->mUnk_00 & 0x10000000) {
                matrix[0] = -matrix[0];
                matrix[1] = -matrix[1];
            }
            if (oamSource->mUnk_00 & 0x20000000) {
                matrix[2] = -matrix[2];
                matrix[3] = -matrix[3];
            }
            matrixIndex = FindOrAddMatrix(record - *recordCountPtr, matrixUsedCountPtr, matrix);
            if (matrixIndex == -1) {
                if (entry->mUnk_06 == 0xffff) {
                    return;
                }
                entry++;
                continue;
            }
            if (((entry->mUnk_00 << 22) >> 30) == 1) {
                fieldValue = fieldValueLow;
            } else {
                fieldValue = fieldValueHigh;
            }
        } else {
            matrixIndex = defaultMatrixIndex;
            fieldValue = entry->mUnk_00 & 0x30000000;
        }
        WriteOamRecordWords(record, entryColumn, entryRow, lowerValue, oamHeight, oamSource->mUnk_0c, fieldValue,
                            oamSource->mUnk_00 & 0xc000c000, oamSource->mUnk_0d, oamSource->mT, upperValue,
                            matrixIndex);
        record++;
        *recordCountPtr += 1;
        if (entry->mUnk_06 == 0xffff) {
            return;
        }
        entry++;
    }
}

s32 FindOrAddMatrix(OamRecord *records, s32 *usedCountPointer, s32 *matrix) {
    u32 *matrixWords = (u32 *) matrix;
    u16 firstValue = matrixWords[0] >> 4;
    u16 secondValue = matrixWords[1] >> 4;
    u16 thirdValue = matrixWords[2] >> 4;
    u16 fourthValue = matrixWords[3] >> 4;
    s32 usedCount = *usedCountPointer;
    for (s32 i = 0; i < usedCount; i = i + 4U) {
        OamRecord *groupRecords = &records[i];
        if (firstValue == groupRecords[0].mMatrixValue && secondValue == groupRecords[1].mMatrixValue &&
            thirdValue == groupRecords[2].mMatrixValue && fourthValue == groupRecords[3].mMatrixValue) {
            return i >> 2;
        }
    }

    if (usedCount >= 128) {
        return -1;
    }
    OamRecord *newRecords = &records[usedCount];
    newRecords[0].mMatrixValue = matrix[0] >> 4;
    newRecords[1].mMatrixValue = matrix[1] >> 4;
    newRecords[2].mMatrixValue = matrix[2] >> 4;
    newRecords[3].mMatrixValue = matrix[3] >> 4;
    s32 oldUsedCount = *usedCountPointer;
    *usedCountPointer = oldUsedCount + 4;
    return oldUsedCount >> 2;
}

FrameSequence::FrameSequence() {}

FrameSequence::~FrameSequence() {}
