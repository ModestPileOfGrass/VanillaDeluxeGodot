#include "main/file_loading.h"
#include "main/file_slot.h"
#include "registers.h"
#include "main/file_system_load_state.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/screen_transition_process.h"
#include "main/screen_transition.h"
#include "file_archive_access_7.h"
#include "overlay_rom_loader.h"
#include "background_pointer_getters.h"
#include "interrupt_control.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "hblank_interrupt_and_texture_palette_size.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "uncompress_to_halfwords.h"
#include "file_archive_access_6.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "timing.h"

char gOpenFileFunctionName[] = "dFS_OpenFile";
char gReadFileFunctionName[] = "dFS_ReadFile";
char gOpenFileFastFunctionName[] = "dFS_OpenFileFast";
char gConvertPathToFileIdFunctionName[] = "dFS_ConvertPathToFileID";

void *LoadOpenFileViaTemporaryBuffer(FSFile *file, s32 storeCache) {
    void *resultBuffer;
    s32 fileSize;
    void *temporaryBuffer;
    s32 bytesRead;

    fileSize = file->mProp.p.mUnk_08 - file->mProp.p.mUnk_04;
    temporaryBuffer = AllocFromCurrentHeapEx(fileSize, -4);
    FlushCacheRangeOrAll(temporaryBuffer, fileSize);
    bytesRead = ReadFileOrHalt(file, temporaryBuffer, fileSize);
    if (bytesRead != fileSize) {
        return NULL;
    }
    if (DoesStartWithLz77Signature(temporaryBuffer) != 0) {
        fileSize = GetUncompressedSize(PTR_AT(u32, temporaryBuffer, 4));
        resultBuffer = AllocFromCurrentHeap(fileSize);
        UncompressToHalfwords(PTR_AT(u8, temporaryBuffer, 4), resultBuffer);
    } else {
        resultBuffer = AllocFromCurrentHeap(fileSize);
        MI_CpuCopy8(temporaryBuffer, resultBuffer, fileSize);
    }
    FreeToCurrentHeap(temporaryBuffer);
    FS_CloseFile(file);
    UnloadLookupLoadedArchive();
    if (storeCache != 0) {
        StoreCacheRangeOrAll(resultBuffer, fileSize);
    }
    return resultBuffer;
}

void SetFileLoadLevel(u8 loadLevel) {
    gFileLoadLevel = loadLevel;
}

void SetFileLoadLevelToTemporaryBuffer(void) {
    SetFileLoadLevel(1);
}

void SetFileLoadLevelToStreamed(void) {
    SetFileLoadLevel(0);
}

void *LoadOpenFileByLevel(FSFile *file, s32 storeCache) {
    return gOpenFileLoadFuncs[gFileLoadLevel](file, storeCache);
}

s32 ReadFileToBuffer(u32 fileId, void *buffer) {
    return ReadFileToBufferWithLimit(fileId, buffer, -1);
}

s32 ReadFileToBufferWithLimit(u32 fileId, void *buffer, s32 limit) {
    FSFile file;

    OpenFileByIdOrHalt(&file, ComputeFileTableId(fileId));
    return ReadOpenFileToBuffer(&file, buffer, limit);
}

void *LoadFileIdToHeap(u32 fileId, s32 storeCache) {
    FSFile file;
    FSFile file2;
    void *archiveData;
    u32 bufferSize;
    void *resultBuffer;
    u8 *compressedPayload;

    archiveData = FindOrLoadArchiveFile(fileId);
    if (archiveData != NULL) {
        if (DoesStartWithLz77Signature(archiveData) != 0) {
            compressedPayload = (u8 *) archiveData + 4;
            bufferSize = GetUncompressedSize((u32 *) compressedPayload);
            resultBuffer = AllocFromCurrentHeap(bufferSize);
            UncompressToHalfwords(compressedPayload, resultBuffer);
        } else {
            OpenFileByIdOrHalt(&file, fileId);
            bufferSize = file.mProp.p.mUnk_08 - file.mProp.p.mUnk_04;
            FS_CloseFile(&file);
            resultBuffer = AllocFromCurrentHeapEx(bufferSize, 32);
            MI_CpuCopy8(archiveData, resultBuffer, bufferSize);
        }
        UnloadLookupLoadedArchive();
        if (storeCache != 0) {
            StoreCacheRangeOrAll(resultBuffer, bufferSize);
        }
        return resultBuffer;
    }
    OpenFileByIdOrHalt(&file2, fileId);
    return LoadOpenFileByLevel(&file2, storeCache);
}

void *LoadFileToHeap(u32 fileId, s32 storeCache) {
    return LoadFileIdToHeap(ComputeFileTableId(fileId), storeCache);
}

void *LoadFileToHeapNoCacheStore(u32 fileId) {
    return LoadFileToHeap(fileId, 0);
}

void *LoadFileToHeapAndStoreCache(u32 fileId) {
    return LoadFileToHeap(fileId, 1);
}

void *LoadFileIdToHeapAndStoreCache(u32 fileId) {
    return LoadFileIdToHeap(fileId, 1);
}

void FreeBlockIfNotNull(void *block) {
    if (block != NULL) {
        FreeToCurrentHeap(block);
    }
}

u32 LoadCompressedFileInto(u32 fileId, void *destination) {
    void *block;
    u32 size;

    block = LoadFileToHeapNoCacheStore(fileId);
    if (block == NULL) {
        return 0;
    }
    size = GetUncompressedSize((u32 *) block);
    UncompressToHalfwords(block, destination);
    FreeBlockIfNotNull(block);
    return size;
}

void *LoadCompressedFileToHeap(u32 fileId) {
    FSFile file;
    u32 fileTableId;
    void *compressedData;
    void *resultBuffer;
    u32 uncompressedSize;
    s32 bytesRead;

    fileTableId = ComputeFileTableId(fileId);
    compressedData = FindOrLoadArchiveFile(fileTableId);
    if (compressedData != NULL) {
        uncompressedSize = GetUncompressedSize((u32 *) compressedData);
        resultBuffer = AllocFromCurrentHeap(uncompressedSize);
        UncompressToHalfwords(compressedData, resultBuffer);
        UnloadLookupLoadedArchive();
        StoreCacheRangeOrAll(resultBuffer, uncompressedSize);
    } else {
        OpenFileByIdOrHalt(&file, fileTableId);
        uncompressedSize = file.mProp.p.mUnk_08 - file.mProp.p.mUnk_04;
        compressedData = AllocFromCurrentHeapEx(uncompressedSize, -4);
        FlushCacheRangeOrAll(compressedData, uncompressedSize);
        bytesRead = ReadFileOrHalt(&file, compressedData, uncompressedSize);
        if (bytesRead != uncompressedSize) {
            return NULL;
        }
        uncompressedSize = GetUncompressedSize((u32 *) compressedData);
        resultBuffer = AllocFromCurrentHeap(uncompressedSize);
        UncompressToHalfwords(compressedData, resultBuffer);
        FreeToCurrentHeap(compressedData);
        FS_CloseFile(&file);
        UnloadLookupLoadedArchive();
        StoreCacheRangeOrAll(resultBuffer, uncompressedSize);
    }
    return resultBuffer;
}

void ExitThreadWithFunctionName(const char *functionName) {
    if (SetStatusBitsIfZero(0) == 0) {
        return;
    }
    gExitThreadFunctionName = (u32) functionName;
    OS_ExitThread();
}

u32 ConvertPathToFileIdOrHalt(FSFileID *fileID, const u8 *path) {
    u32 result;

    result = FS_ConvertPathToFileID(fileID, path);
    if (result == 0) {
        ExitThreadWithFunctionName(gConvertPathToFileIdFunctionName);
        HaltWithRegisters();
    }
    return result;
}

u32 OpenFileFastOrHalt(FSFile *file, FSFileID fileID) {
    u32 result;

    result = FS_OpenFileFast(file, fileID);
    if (result == 0) {
        ExitThreadWithFunctionName(gOpenFileFastFunctionName);
        HaltWithRegisters();
    }
    return result;
}

u32 OpenFileOrHalt(FSFile *file, const u8 *path) {
    u32 result;

    result = FS_OpenFile(file, path);
    if (result == 0) {
        ExitThreadWithFunctionName(gOpenFileFunctionName);
        HaltWithRegisters();
    }
    return result;
}

s32 ReadFileOrHalt(FSFile *file, void *buffer, s32 len) {
    s32 bytesRead;

    bytesRead = FS_ReadFile(file, buffer, len);
    if (bytesRead != len) {
        ExitThreadWithFunctionName(gReadFileFunctionName);
        HaltWithRegisters();
    }
    return bytesRead;
}

u32 LoadOverlayInfoWrapper(FSOverlayInfo *info, u32 selector, u32 index) {
    return FS_LoadOverlayInfo(info, selector, index);
}

u32 LoadOverlayWrapper(u32 selector, u32 index) {
    return FS_LoadOverlay(selector, index);
}

u32 UnloadOverlayWrapper(u32 selector, u32 index) {
    return FS_UnloadOverlay(selector, index);
}

ScreenTransitionHolder::ScreenTransitionHolder() {
    s32 i;

    for (i = 0; i < 2; i++) {
        mScreenTransition.mScreenFlags[i] =
            SCREEN_TRANSITION_FLAG_MAIN_SCREEN | SCREEN_TRANSITION_FLAG_SUB_SCREEN;
    }
}

void ScreenTransition::SetupTransition(u8 mode, s32 isPositiveBrightness, s32 setsAlphaBlend) {
    s32 i;
    s32 currentSlot;
    u8 *screenFlagsPtr;

    currentSlot = gCurrentSlot;
    if (isPositiveBrightness != 0) {
        mFullLevelBrightness = 16;
    } else {
        mFullLevelBrightness = -16;
    }
    for (i = 0; i < 2; i++) {
        mLevelFlags[i] = 5;
        mLevelPerFrame[i] = 0;
    }
    mMode = mode;
    mDisplayRestoreTimer = 4;
    gTransitionFrameCountOverride = 0;
    mSkipLevelStep = 0;
    mPlacementKind = TRANSITION_PLACEMENT_CAMERA_CENTERED;
    screenFlagsPtr = &mScreenFlags[currentSlot];
    if ((u8) (*screenFlagsPtr & 1) != 0) {
        switch (mMode) {
            case SCREEN_TRANSITION_MODE_WINDOW_INSETS:
                SetupHBlankWindows(1, currentSlot);
                if (setsAlphaBlend != 0) {
                    G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 1, 62, 15, 15);
                }
                break;
            case SCREEN_TRANSITION_MODE_DRAWN_MODEL:
                if (TryInitModelSlotsWrapper(this) != 0) {
                    gTransitionModelSlotBits = 3;
                    G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 1, 62, 15, 15);
                    break;
                }
                mMode = SCREEN_TRANSITION_MODE_BRIGHTNESS_BLEND;
            default:
                G2x_SetBlendBrightness_(&reg_G2_BLDCNT, 63, mFullLevelBrightness);
                reg_GX_DISPCNT &= ~0xe000;
                break;
        }
    }
    if ((u8) (*screenFlagsPtr & 2) != 0) {
        G2x_SetBlendBrightness_(&reg_G2S_DB_BLDCNT, 63, mFullLevelBrightness);
        reg_GXS_DB_DISPCNT &= ~0xe000;
    }
}

void ScreenTransition::UpdateTransition() {
    s32 i;
    s32 alpha;
    u8 *shapeIndexPtr;
    BOOL isCurrentSlotActive;
    s32 currentSlot;
    Vector scaleVector;

    currentSlot = gCurrentSlot;
    isCurrentSlotActive = 0;
    for (i = 0; i < 2; i++) {
        if (mLevelFlags[i] == 0) {
            continue;
        }
        if (i == currentSlot) {
            isCurrentSlotActive = TRUE;
        }
        if (mSkipLevelStep != 0) {
            continue;
        }
        if (mLevelFlags[i] & 2) {
            mLevel[i] += mLevelPerFrame[i];
            if (mLevel[i] > 0) {
                continue;
            }
            mLevel[i] = 0;
            mLevelFlags[i] = 0;
            gTransitionModelSlotBits &= ~(1 << i);
            if (i != currentSlot) {
                continue;
            }
            isCurrentSlotActive = 0;
            if ((u8) (mScreenFlags[i] & SCREEN_TRANSITION_FLAG_MAIN_SCREEN) == 0) {
                continue;
            }
            if (mMode == SCREEN_TRANSITION_MODE_WINDOW_INSETS) {
                reg_GX_DISPCNT &= ~0xe000;
                reg_OS_IME;
                reg_OS_IME = 0;
                OS_DisableIrqMask(2);
                GX_HBlankIntr(0);
                reg_OS_IME;
                reg_OS_IME = 1;
            }
            G2x_SetBlendAlpha_(&reg_G2_BLDCNT, gFadeInBlendPlane1, gFadeInBlendPlane2, gFadeInBlendEv1,
                               gFadeInBlendEv2);
        } else if (mLevelFlags[i] & 0x10) {
            mLevel[i] += mLevelPerFrame[i];
            if (mLevel[i] < 0x1000) {
                continue;
            }
            mLevel[i] = 0x1000;
            mLevelFlags[i] = 0x40;
            gTransitionModelSlotBits &= ~(1 << i);
            if (i != currentSlot) {
                continue;
            }
            isCurrentSlotActive = 0;
            if ((u8) (mScreenFlags[i] & SCREEN_TRANSITION_FLAG_MAIN_SCREEN) != 0) {
                reg_GX_DISPCNT &= ~0x1f00;
                if (mMode == SCREEN_TRANSITION_MODE_WINDOW_INSETS) {
                    reg_G2_WIN0H = 0;
                    reg_G2_WIN0V = 0;
                    reg_G2_WIN1H = 0;
                    reg_G2_WIN1V = 0;
                    reg_OS_IME;
                    reg_OS_IME = 0;
                    OS_DisableIrqMask(2);
                    GX_HBlankIntr(0);
                    reg_OS_IME;
                    reg_OS_IME = 1;
                } else {
                    G2x_SetBlendBrightness_(&reg_G2_BLDCNT, 63, mFullLevelBrightness);
                }
            }
            if ((u8) (mScreenFlags[i] & SCREEN_TRANSITION_FLAG_SUB_SCREEN) != 0) {
                G2x_SetBlendBrightness_(&reg_G2S_DB_BLDCNT, 63, mFullLevelBrightness);
            }
        }
    }
    if (isCurrentSlotActive != 0) {
        if ((u8) (mScreenFlags[currentSlot] & SCREEN_TRANSITION_FLAG_MAIN_SCREEN) != 0) {
            switch (mMode) {
                case SCREEN_TRANSITION_MODE_WINDOW_INSETS:
                    UpdateWindowShape(currentSlot);
                    break;
                case SCREEN_TRANSITION_MODE_DRAWN_MODEL:
                    if (mDisplayRestoreTimer != 0) {
                        mDisplayRestoreTimer--;
                        if (mDisplayRestoreTimer == 0) {
                            reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | (gDispcntLayerBits << 8);
                            G2x_SetBlendAlpha_(&reg_G2_BLDCNT, gFadeInBlendPlane1, gFadeInBlendPlane2, gFadeInBlendEv1,
                                               gFadeInBlendEv2);
                        }
                    }
                    shapeIndexPtr = &mShapeIndex[currentSlot];
                    alpha = 31;
                    if (*shapeIndexPtr >= 8) {
                        scaleVector.x = 0x1000;
                        scaleVector.y = 0x1000;
                        scaleVector.z = mLevel[currentSlot];
                    } else {
                        s32 scaleValue = (0x1000 - mLevel[currentSlot]) * 384;
                        if (scaleValue < 0x1000) {
                            scaleValue = 0x1000;
                        }
                        scaleVector.x = scaleValue;
                        scaleVector.y = scaleValue;
                        scaleVector.z = scaleValue;
                        if (*shapeIndexPtr != 0 && mLevel[currentSlot] < 0x400) {
                            alpha = mLevel[currentSlot] >> 5;
                        }
                    }
                    DrawShapeModelWrapper(this, *shapeIndexPtr, &scaleVector.x, 0, alpha, mPlacementKind);
                    break;
                default:
                    G2x_SetBlendBrightness_(&reg_G2_BLDCNT, 63, (mFullLevelBrightness * mLevel[currentSlot]) >> 12);
                    break;
            }
        }
        if ((u8) (mScreenFlags[currentSlot] & SCREEN_TRANSITION_FLAG_SUB_SCREEN) != 0) {
            G2x_SetBlendBrightness_(&reg_G2S_DB_BLDCNT, 63, (mFullLevelBrightness * mLevel[currentSlot]) >> 12);
        }
    }
}

u32 gExitThreadFunctionName;
