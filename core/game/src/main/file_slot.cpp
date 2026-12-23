#include "main/file_slot_loading.h"
#include "main/file_slot.h"
#include "main/slot_input.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "autoload_3/end_fade_hook.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "main/connection_callback_queue.h"
#include "main/file_loading.h"
#include "heap_block_free_and_resize.h"

FileSlot::FileSlot() {
    mReferenceCount = 0;
    mId = 0xffff;
    mCompressionMode = 0;
    mHeap = NULL;
    mData = NULL;
}

FileSlot::~FileSlot() {
    mId = 0xffff;
    mReferenceCount = 0;
    if (mData != NULL) {
        FreeSlotHeapBlock(this);
        mHeap = NULL;
        mData = NULL;
        mSize = 0;
    }
}

void *FileSlot::LoadFile(u32 fileId, u32 loadMode) {
    if (loadMode == 1) {
        mData = LoadCompressedFileToHeap(fileId);
    } else {
        mData = LoadFileToHeapAndStoreCache(fileId);
    }
    if (mData != NULL) {
        mId = fileId;
        mCompressionMode = loadMode;
        mHeap = gCurrentHeap;
        mSize = GetHeapBlockSize(gCurrentHeap, mData);
        DC_StoreRange(mData, mSize);
    }
    return mData;
}

s32 gIsAlternateFileSlotsActive;
u32 gSlotBufferRemaining;
FileSlot gFileSlots[128];
FileSlot gAlternateFileSlots[128];
u8 *gSlotBufferNext;
