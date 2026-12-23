#include "ov008/staffroll_and_end.h"
#include "ov008/staffroll_files_and_textures.h"
#include "ov008/staffroll_queued_uploads.h"
#include "types.h"
#include "main/screen_transition.h"
#include "main/file_slot.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/sound_requests.h"
#include "ov008/common.h"
#include "ov008/world_select_camera.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "main/file_loading.h"
#include "main/file_slot_loading.h"
#include "main/save_blocks.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "ov008/fixed_orthographic_camera.h"
#include "ov008/staffroll_scene.h"
#include "ov008/line_glyphs.h"
#include "main/second_startup_screen.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"

enum {
    HANDLER_START_FIRST_ANIMATION_ONCE_AND_SET_FLAG,
    HANDLER_TRY_START_SECOND_ANIMATION_AND_SET_FLAG,
};

enum {
    HANDLER_ADVANCE_MOVE_SOUND_AND_NEXT_STATE_WRAPPER,
    HANDLER_ADVANCE_ANIMATION_AND_SOUND_UNTIL_END,
};

enum {
    HANDLER_START_SECOND_ANIMATION_BLEND,
    HANDLER_START_SECOND_ANIMATION,
};

enum {
    HANDLER_ADVANCE_INITIAL_STATE,
    HANDLER_ADVANCE_ANIMATION_UNTIL_FLAG_SET,
};

enum {
    HANDLER_NOP_TRY_ENTER_STATE2,
    HANDLER_INIT_MODEL_TEXTURE,
};

s32 gTextureCount = 0x69;
inline EndKpjrBoolFn EndKpjr::HandlerForGroup1(s32 use) {
    return use == HANDLER_START_FIRST_ANIMATION_ONCE_AND_SET_FLAG ? &EndKpjr::StartFirstAnimationOnceAndSetFlag
                                                                  : &EndKpjr::TryStartSecondAnimationAndSetFlag;
}
inline EndKpjrVoidFn EndKpjr::HandlerForGroup2(s32 use) {
    return use == HANDLER_ADVANCE_MOVE_SOUND_AND_NEXT_STATE_WRAPPER ? &EndKpjr::AdvanceMoveSoundAndNextStateWrapper
                                                                    : &EndKpjr::AdvanceAnimationAndSoundUntilEnd;
}
Vector gInitialPos(0x3c000, -0xb0000, -0x64000);
inline EndKpBoolFn EndKp::HandlerForGroup1(s32 use) {
    return use == HANDLER_START_SECOND_ANIMATION_BLEND ? &EndKp::StartSecondAnimationBlend
                                                       : &EndKp::StartSecondAnimation;
}
const StaffrollTextureEntry gStaffrollTextureEntries[105] = {
    {0x436, "W1_01", 0, 0, 1},  {0x437, "W1_02", 0, 0, 2},  {0x438, "W1_03", 0, 0, 3},  {0x439, "W1_TW", 0, 0, 4},
    {0x43a, "W1_TW", 1, 0, 4},  {0x43b, "W1_DK", 0, 0, 9},  {0x43c, "W1_04", 0, 0, 5},  {0x43d, "W1_05", 0, 0, 6},
    {0x43e, "W1_0A", 0, 0, 12}, {0x43f, "W1_SH", 0, 0, 7},  {0x440, "W1_SH", 1, 0, 7},  {0x441, "W2_01", 0, 1, 1},
    {0x442, "W2_02", 0, 1, 2},  {0x443, "W2_03", 0, 1, 3},  {0x444, "W2_0A", 0, 1, 12}, {0x445, "W2_DK", 0, 1, 13},
    {0x446, "W2_04", 0, 1, 4},  {0x447, "W2_TW", 0, 1, 5},  {0x448, "W2_TW", 1, 1, 5},  {0x449, "W2_05", 0, 1, 7},
    {0x44a, "W2_06", 0, 1, 9},  {0x44b, "W2_SH", 0, 1, 10}, {0x44c, "W2_SH", 1, 1, 10}, {0x44d, "W3_01", 0, 2, 2},
    {0x44e, "W3_0A", 0, 2, 11}, {0x44f, "W3_02", 0, 2, 4},  {0x450, "W3_TW", 0, 2, 5},  {0x451, "W3_TW", 1, 2, 5},
    {0x452, "W3_03", 0, 2, 7},  {0x453, "W3_0B", 0, 2, 13}, {0x454, "W3_HH", 0, 2, 8},  {0x455, "W3_DK", 0, 2, 17},
    {0x456, "W3_0C", 0, 2, 15}, {0x457, "W3_SH", 0, 2, 10}, {0x458, "W3_SH", 1, 2, 10}, {0x459, "W4_01", 0, 3, 1},
    {0x45a, "W4_02", 0, 3, 2},  {0x45b, "W4_03", 0, 3, 3},  {0x45c, "W4_TW", 0, 3, 4},  {0x45d, "W4_TW", 1, 3, 4},
    {0x45e, "W4_04", 0, 3, 6},  {0x45f, "W4_0A", 0, 3, 14}, {0x460, "W4_HH", 0, 3, 8},  {0x461, "W4_DK", 0, 3, 16},
    {0x462, "W4_05", 0, 3, 9},  {0x463, "W4_06", 0, 3, 10}, {0x464, "W4_SH", 0, 3, 11}, {0x465, "W4_SH", 1, 3, 11},
    {0x466, "W5_01", 0, 4, 1},  {0x467, "W5_02", 0, 4, 3},  {0x468, "W5_0A", 0, 4, 13}, {0x469, "W5_TW", 0, 4, 5},
    {0x46a, "W5_TW", 1, 4, 5},  {0x46b, "W5_03", 0, 4, 7},  {0x46c, "W5_0B", 0, 4, 16}, {0x46d, "W5_HH", 0, 4, 8},
    {0x46e, "W5_DK", 0, 4, 20}, {0x46f, "W5_0C", 0, 4, 18}, {0x470, "W5_04", 0, 4, 10}, {0x471, "W5_SH", 0, 4, 11},
    {0x472, "W5_SH", 1, 4, 11}, {0x473, "W6_01", 0, 5, 2},  {0x474, "W6_0A", 0, 5, 13}, {0x475, "W6_02", 0, 5, 4},
    {0x476, "W6_TW", 0, 5, 5},  {0x477, "W6_TW", 1, 5, 5},  {0x478, "W6_03", 0, 5, 6},  {0x479, "W6_04", 0, 5, 7},
    {0x47a, "W6_T2", 0, 5, 8},  {0x47b, "W6_T2", 0, 5, 8},  {0x47c, "W6_05", 0, 5, 10}, {0x47d, "W6_0B", 0, 5, 19},
    {0x47e, "W6_06", 0, 5, 11}, {0x47f, "W6_SH", 0, 5, 12}, {0x480, "W6_SH", 1, 5, 12}, {0x481, "W7_01", 0, 6, 1},
    {0x482, "W7_HH", 0, 6, 2},  {0x483, "W7_02", 0, 6, 3},  {0x484, "W7_03", 0, 6, 4},  {0x485, "W7_TW", 0, 6, 5},
    {0x486, "W7_TW", 1, 6, 5},  {0x487, "W7_04", 0, 6, 6},  {0x488, "W7_05", 0, 6, 7},  {0x489, "W7_06", 0, 6, 16},
    {0x48a, "W7_0A", 0, 6, 8},  {0x48b, "W7_07", 0, 6, 17}, {0x48c, "W7_SH", 0, 6, 10}, {0x48d, "W7_SH", 1, 6, 10},
    {0x48e, "W8_01", 0, 7, 1},  {0x48f, "W8_02", 0, 7, 2},  {0x490, "W8_TW", 0, 7, 3},  {0x491, "W8_TW", 1, 7, 3},
    {0x492, "W8_03", 0, 7, 4},  {0x493, "W8_04", 0, 7, 5},  {0x494, "W8_SH", 0, 7, 6},  {0x495, "W8_SH", 1, 7, 6},
    {0x496, "W8_05", 0, 7, 7},  {0x497, "W8_06", 0, 7, 8},  {0x498, "W8_07", 0, 7, 9},  {0x499, "W8_08", 0, 7, 10},
    {0x49a, "W8_T2", 0, 7, 11}, {0x49b, "W8_T2", 1, 7, 11}, {0x49c, "W8_S2", 0, 7, 12}, {0x49d, "W8_S2", 1, 7, 12},
    {0x49e, "W8_S2", 0, 7, 12}};
BOOL StaffrollAndEnd::TryCreateModelsOrLocateTexture() {
    if (mStaffroll.TryInitModelsAndAnimations() == 0) {
        return FALSE;
    }
    if (mEndKpjr.TryInitModelAndAnmEntries() == 0) {
        return FALSE;
    }
    return mEndKp.TryInitModelAndAnmEntries() != 0;
}

s32 StaffrollAndEnd::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x200, gProcessHeap) == 0) {
        return 0;
    }
    gEndStateGateFlag = 0;
    RefreshTextureCountsFromFlags();
    mStaffroll.InitBuffersAndEnterState();
    mEndKpjr.InitPosAndStartAnimation();
    mEndKp.InitPosAndStartAnimation();
    return 1;
}

s32 StaffrollAndEnd::AdvanceOnExecute() {
    mStaffroll.AdvanceStateWrapper();
    mEndKpjr.AdvanceStateAndSetPos();
    mEndKp.AdvanceStateWrapper();
    return 1;
}

s32 StaffrollAndEnd::DrawObject() {
    mStaffroll.DrawQuadsOrModels();
    mEndKpjr.DrawModel();
    mEndKp.DrawModelAndUpdateTransition();
    return 1;
}

s32 StaffrollAndEnd::Release() {
    mStaffroll.Release();
    mEndKp.NopRelease();
    mEndKpjr.NopRelease();
    return 1;
}

BOOL Staffroll::TryInitModelsAndAnimations() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_DEMO_STAFFROLL_NSBMD);
    NNSG3dResFileHeader *animationFile = FindSlotFileData(FILE_DEMO_STAFFROLL_NSBCA);
    if (mStaffrollNsbmdAndNsbca.TryInitModelAndAnm(modelFile, animationFile, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *backModelFile = FindSlotFileData(FILE_DEMO_STAFFROLL_BACK_NSBMD);
    NNSG3dResFileHeader *backAnimationFile = FindSlotFileData(FILE_DEMO_STAFFROLL_NSBCA);
    if (mStaffrollBackNsbmd.TryInitModelAndAnm(backModelFile, backAnimationFile, 0, 0, 0) == 0) {
        return FALSE;
    }
    return mStaffrollNsbtp.InitAnimationObjectAndCounter(&mStaffrollNsbmdAndNsbca.mRenderObject,
                                                         FindSlotFileData(FILE_DEMO_STAFFROLL_NSBTP), 0,
                                                         mStaffrollNsbmdAndNsbca.mTextureResource) != 0;
}

BOOL Staffroll::InitBuffersAndEnterState() {
    mFileBuffer = NULL;
    LoadStaffrollNewEnpgIfNull();
    TryEnterState(0);
    return TRUE;
}

BOOL Staffroll::AdvanceStateWrapper() {
    AdvanceState();
    return TRUE;
}

BOOL Staffroll::DrawQuadsOrModels() {
    if (mIsModelHidden == 0) {
        if (mUploadPending != 0) {
            DrawQuadWithModelTexture(0, mStaffrollNsbmdAndNsbca.mModelResource, gTextureOffsets[mTextureSlotIndex],
                                     gPaletteOffsets[mTextureSlotIndex]);
        } else {
            static Vector modelPos(0x80000, -0x60000, 0);
            static Vector backModelPos(0x80000, -0x60000, 0x4000);
            Vector scale(0x1000, 0x1000, 0x1000);
            WriteTranslationMatrix(&gScratchMatrix, modelPos.x, modelPos.y, modelPos.z);
            mStaffrollNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
            mStaffrollNsbmdAndNsbca.DrawWithScale(&scale);
            WriteTranslationMatrix(&gScratchMatrix, backModelPos.x, backModelPos.y, backModelPos.z);
            mStaffrollBackNsbmd.mDrawMatrix = gScratchMatrix;
            mStaffrollBackNsbmd.DrawWithScale(&scale);
        }
    }
    if (mPastLastEntry == 0) {
        u8 otherSlotIndex = (mTextureSlotIndex + 1) & 1;
        DrawQuadWithModelTexture(-0x1000, mStaffrollNsbmdAndNsbca.mModelResource, gTextureOffsets[otherSlotIndex],
                                 gPaletteOffsets[otherSlotIndex]);
    }
    return TRUE;
}

inline StaffrollBoolFn Staffroll::EnterTextureStateFunc() {
    return &Staffroll::EnterTextureState;
}
const char gStaffrollMaterialName[11] = "mat_s_roll";
inline EndKpBoolFn EndKp::StartFirstAnimationOnceFunc() {
    return &EndKp::StartFirstAnimationOnce;
}
BOOL Staffroll::Release() {
    StaffrollClearQueuedUploads();
    FreeFileBufferAndClearPointer();
    FreeNewEnpgBufferAndClearPointer();
    return TRUE;
}

void Staffroll::LoadFileBufferIfNull(u32 fileId) {
    if (mFileBuffer == NULL) {
        mFileBuffer = (u8 *) LoadCompressedFileToHeap(fileId);
    }
}

void Staffroll::FreeFileBufferAndClearPointer() {
    if (mFileBuffer != NULL) {
        FreeBlockIfNotNull(mFileBuffer);
        mFileBuffer = NULL;
    }
}

u8 *Staffroll::GetFileBuffer() {
    if (mFileBuffer == NULL) {
        return NULL;
    }
    return mFileBuffer;
}

void Staffroll::LoadStaffrollNewEnpgIfNull() {
    if (mNewEnpgBuffer == NULL) {
        mNewEnpgBuffer = (u8 *) LoadCompressedFileToHeap(0x4a1);
    }
}

void Staffroll::FreeNewEnpgBufferAndClearPointer() {
    if (mNewEnpgBuffer != NULL) {
        FreeBlockIfNotNull(mNewEnpgBuffer);
        mNewEnpgBuffer = NULL;
    }
}

void Staffroll::CopyNewEnpgIntoFileBuffer() {
    u8 *newEnpgData = mNewEnpgBuffer;
    if (newEnpgData == NULL) {
        return;
    }
    u16 *source = (u16 *) (newEnpgData + 0x1000);
    u16 *destination = (u16 *) (GetFileBuffer() + 0x10000);
    for (u32 i = 1; i < 5; i++) {
        (destination + i)[-1] = source[i];
    }
    u8 *fileBuffer = GetFileBuffer();
    for (u32 column = 0; column < 64; column++) {
        for (u32 row = 0, sourceIndex = column; row < 64; row++, sourceIndex += 64) {
            u32 destIndex = column + 0xb6 + ((row + 0x80) << 8);
            u8 sourceByte = newEnpgData[sourceIndex];
            if (sourceByte != 0) {
                fileBuffer[destIndex] = sourceByte - 1;
            }
        }
    }
}

BOOL Staffroll::TryEnterState(s32 state) {
    static StaffrollBoolFn enterHandlers[3] = {HandlerFor(HANDLER_INIT_MODEL_TEXTURE), EnterTextureStateFunc(),
                                               HandlerFor(HANDLER_NOP_TRY_ENTER_STATE2)};
    if (state < 3) {
        if ((this->*enterHandlers[state])() != 0) {
            mState = state;
            return TRUE;
        }
    }
    return FALSE;
}

const u32 gPaletteOffsets[2] = {0, 0x200};
s32 gTextureFrameCount = 1;
void Staffroll::AdvanceState() {
    static StaffrollVoidFn stateHandlers[3] = {&Staffroll::AdvanceInitialState, &Staffroll::AdvanceTextureState,
                                               &Staffroll::NopStateHandler};
    if (mState < 3) {
        (this->*stateHandlers[mState])();
    }
}

BOOL Staffroll::InitModelTexture() {
    mUploadPending = 1;
    mStartedEntryCount = 0;
    mExtraFrameEntryCount = 0x3f48 - (gTextureFrameCount + 0x41) * gTextureCount;
    LoadFileBufferIfNull(0x4a0);
    UploadModelTextureAndPalette(mStaffrollNsbmdAndNsbca.mModelResource, gStaffrollMaterialName, GetFileBuffer(),
                                 0x10000, GetFileBuffer() + 0x10000, 0x200);
    FreeFileBufferAndClearPointer();
    mTextureEntryIndex = ComputeFirstFlaggedTextureEntry();
    return TRUE;
}

void Staffroll::AdvanceInitialState() {
    if (IsFlyOffStageNonZero() != 0) {
        TryEnterState(1);
    }
}

BOOL Staffroll::EnterTextureState() {
    mUploadPending = 1;
    if (mTextureEntryIndex == -1) {
        mTextureSlotIndex = (mTextureSlotIndex + 1) & 1;
    } else {
        mTextureSlotIndex = ComputeFlaggedEntryParity(mTextureEntryIndex);
    }
    mStaffrollNsbmdAndNsbca.StartAnimation(0, 0x40000000, 0x1000, 0);
    mStaffrollBackNsbmd.StartAnimation(0, 0x40000000, 0x1000, 0);
    mStaffrollNsbmdAndNsbca.mFrameIndexCounter.mFramePosition = 0;
    mStaffrollBackNsbmd.mFrameIndexCounter.mFramePosition = 0;
    mStaffrollNsbtp.StartAnimation(0, 0x40000000, 0, 1);
    mStaffrollNsbtp.SetFrameIndex(mTextureSlotIndex);
    if (mStartedEntryCount < mExtraFrameEntryCount) {
        mTextureTimer = gTextureFrameCount + 1;
    } else {
        mTextureTimer = gTextureFrameCount;
    }
    if (mTextureEntryIndex == 104) {
        mTextureTimer = mTextureTimer << 1;
    }
    mTextureQueued = 0;
    mUploadFrames = 0;
    mStartedEntryCount = mStartedEntryCount + 1;
    return TRUE;
}

void Staffroll::AdvanceTextureState() {
    if (mTextureQueued == 0) {
        u32 entryIndex = mTextureEntryIndex;
        if (entryIndex < 105) {
            u32 rowIndex = entryIndex % 105;
            LoadFileBufferIfNull(gStaffrollTextureEntries[rowIndex].mFileId);
            u32 slotIndex = ComputeFlaggedEntryParity(mTextureEntryIndex);
            u32 otherSlotIndex = (slotIndex + 1) & 1;
            u8 *textureData = GetFileBuffer();
            u8 *palette = GetFileBuffer() + 0x10000;
            if ((gSaveCache.mProgressFlags & PROGRESS_FLAG_CHOICE_STARTED) != 0 &&
                ((gSaveCache.mStaffrollEntryFlags.mWords[rowIndex >> 5] >> (rowIndex & 31)) & 1) == 0) {
                CopyNewEnpgIntoFileBuffer();
            }
            if (QueueModelTextureAndPalette(mStaffrollNsbmdAndNsbca.mModelResource, gStaffrollMaterialName, textureData,
                                            0x10000, palette, 0x200, gTextureOffsets[otherSlotIndex],
                                            gPaletteOffsets[otherSlotIndex]) != 0) {
                mTextureQueued = 1;
            }
        }
    }
    if (mStaffrollNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0) {
        if (mTextureEntryIndex == -1) {
            if (TryEnterState(2) != 0) {
                mIsModelHidden = 1;
                return;
            }
        }
        FreeFileBufferAndClearPointer();
        if (mTextureTimer != 0) {
            mTextureTimer = mTextureTimer - 1;
        }
        if (mTextureTimer == 0) {
            s16 previousEntryIndex = mTextureEntryIndex;
            mTextureEntryIndex = ComputeNextFlaggedTextureEntry(previousEntryIndex);
            if (TryEnterState(1) == 0) {
                mTextureEntryIndex = previousEntryIndex;
            } else {
                if (mTextureEntryIndex == -1) {
                    mPastLastEntry = 1;
                }
                return;
            }
        }
    }
    if (IsAnyUploadQueued() == 0 && mUploadFrames >= 5) {
        if (mPastLastEntry != 0) {
            gEndStateGateFlag = 1;
        }
        mUploadPending = 0;
        mStaffrollNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        mStaffrollBackNsbmd.mFrameIndexCounter.AdvanceFrame();
        return;
    }
    mUploadFrames = mUploadFrames + 1;
}

BOOL Staffroll::NopTryEnterState() {
    return TRUE;
}

void Staffroll::NopStateHandler() {}

BOOL EndKp::TryInitModelAndAnmEntries() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_DEMO_END_KP_NSBMD);
    NNSG3dResFileHeader *animationFile = FindSlotFileData(FILE_DEMO_END_KP_NSBCA);
    return mModelAndAnimation.TryInitModelAndAnmEntries(modelFile, animationFile, 0, 0, 0) != 0;
}

BOOL EndKp::InitPosAndStartAnimation() {
    mModelAndAnimation.StartAnimationBlend(1, 0, 0, 0x1800, 0);
    mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
    mPos.x = gInitialPos.x;
    mPos.y = gInitialPos.y;
    mPos.z = gInitialPos.z;
    return TRUE;
}

BOOL EndKp::AdvanceStateWrapper() {
    AdvanceState();
    return TRUE;
}

BOOL EndKp::DrawModelAndUpdateTransition() {
    Vector scale(0x1000, 0x1000, 0x1000);
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, -0x4000);
    mModelAndAnimation.mDrawMatrix = gScratchMatrix;
    mModelAndAnimation.DrawWithScale(&scale);
    if (mTransitionStarted != 0 && mTransitionFinished == 0) {
        mTransition.mScreenTransition.UpdateTransition();
    }
    return TRUE;
}

BOOL EndKp::NopRelease() {
    return TRUE;
}

BOOL EndKp::TryEnterState(s32 state) {
    static EndKpBoolFn enterHandlers[4] = {NopTryEnterStateFunc(), HandlerForGroup1(HANDLER_START_SECOND_ANIMATION),
                                           StartFirstAnimationOnceFunc(),
                                           HandlerForGroup1(HANDLER_START_SECOND_ANIMATION_BLEND)};
    if (state < 4) {
        if ((this->*enterHandlers[state])() != 0) {
            mState = state;
            return TRUE;
        }
    }
    return FALSE;
}

const u32 gTextureOffsets[2] = {0, 0x10000};
inline EndKpVoidFn EndKp::HandlerForGroup2(s32 use) {
    return use == HANDLER_ADVANCE_INITIAL_STATE ? &EndKp::AdvanceInitialState : &EndKp::AdvanceAnimationUntilFlagSet;
}
inline EndKpjrVoidFn EndKpjr::AdvanceInitialStateFunc() {
    return &EndKpjr::AdvanceInitialState;
}
inline EndKpBoolFn EndKp::NopTryEnterStateFunc() {
    return &EndKp::NopTryEnterState;
}
void EndKp::AdvanceState() {
    static EndKpVoidFn stateHandlers[4] = {
        HandlerForGroup2(HANDLER_ADVANCE_INITIAL_STATE), AdvanceFollowPosUntilFlagClearFunc(),
        HandlerForGroup2(HANDLER_ADVANCE_ANIMATION_UNTIL_FLAG_SET), AdvanceFollowPosAndTransitionFunc()};
    if (mState < 4) {
        (this->*stateHandlers[mState])();
    }
}

inline EndKpVoidFn EndKp::AdvanceFollowPosAndTransitionFunc() {
    return &EndKp::AdvanceFollowPosAndTransition;
}
inline EndKpjrVoidFn EndKpjr::AdvanceMoveSoundAndNextStateFunc() {
    return &EndKpjr::AdvanceMoveSoundAndNextState;
}
u8 gEndStateGateFlag __attribute__((aligned(4)));
BOOL EndKp::NopTryEnterState() {
    return TRUE;
}

void EndKp::AdvanceInitialState() {
    if (gEndStateGateFlag != 0) {
        TryEnterState(1);
    }
}

BOOL EndKp::StartSecondAnimation() {
    mModelAndAnimation.StartAnimationBlend(1, 0, 0, 0x1800, 0);
    mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
    return TRUE;
}

void EndKp::AdvanceFollowPosUntilFlagClear() {
    Vec3 *position = (Vec3 *) &GetEndKpjrPos()->x;
    mPos.x = position->x;
    mPos.y = position->y;
    mPos.z = position->z;
    if (gEndStateGateFlag == 0 && TryEnterState(2) != 0) {
        return;
    }
    mModelAndAnimation.AdvanceAnimationBlend();
}

BOOL EndKp::StartFirstAnimationOnce() {
    mModelAndAnimation.StartAnimationBlend(0, 4, 0x40000000, 0x1000, 0);
    mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
    return TRUE;
}

void EndKp::AdvanceAnimationUntilFlagSet() {
    if (gEndStateGateFlag != 0 && TryEnterState(3) != 0) {
        return;
    }
    mModelAndAnimation.AdvanceAnimationBlend();
}

BOOL EndKp::StartSecondAnimationBlend() {
    mModelAndAnimation.StartAnimationBlend(1, 4, 0, 0x1800, 0);
    mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
    return TRUE;
}

void EndKp::AdvanceFollowPosAndTransition() {
    Vec3 *position = (Vec3 *) &GetEndKpjrPos()->x;
    mPos.x = position->x;
    mPos.y = position->y;
    mPos.z = position->z;
    mModelAndAnimation.AdvanceAnimationBlend();
    if (mPos.x < 0xb4000) {
        return;
    }
    if (mTransitionStarted == 0) {
        mTransition.mScreenTransition.mScreenFlags[gCurrentSlot] |= SCREEN_TRANSITION_FLAG_MAIN_SCREEN;
        mTransition.mScreenTransition.mScreenFlags[gCurrentSlot] &= ~SCREEN_TRANSITION_FLAG_SUB_SCREEN;
        mTransition.mScreenTransition.SetupTransition(SCREEN_TRANSITION_MODE_DRAWN_MODEL, 0, 0);
        mTransition.mScreenTransition.mScreenFlags[0] |= SCREEN_TRANSITION_FLAG_MAIN_SCREEN;
        mTransition.mScreenTransition.mScreenFlags[0] &= ~SCREEN_TRANSITION_FLAG_SUB_SCREEN;
        mTransition.mScreenTransition.StartFadeOut(0x4b, 0);
        mTransitionStarted = 1;
        mTransition.mScreenTransition.mPlacementKind = TRANSITION_PLACEMENT_END_POSITION;
        u32 entryIndex = ComputeFirstFlaggedTextureEntry();
        while (entryIndex != -1) {
            u32 bitIndex = entryIndex % 105;
            if (bitIndex < 128) {
                gSaveCache.mStaffrollEntryFlags.mWords[bitIndex >> 5] |= 1 << (bitIndex & 31);
            }
            entryIndex = ComputeNextFlaggedTextureEntry(entryIndex);
        }
        SetSubBlendFadeRequested();
        StartSoundId(SE_SYS_WIPE_1, NULL);
    }
    if (mTransitionStarted == 0) {
        return;
    }
    BOOL isBitClear = (mTransition.mScreenTransition.mLevelFlags[0] & SCREEN_TRANSITION_FLAG_FADE_OUT_BUSY) == 0;
    if (isBitClear == 0) {
        return;
    }
    if (mTransitionFrames == FRAMES_PER_SECOND) {
        return;
    }
    if (mTransitionFrames == 0) {
        gTransitionFramesStarted = 1;
    }
    if (mTransitionFrames >= FRAMES_PER_SECOND) {
        return;
    }
    mTransitionFrames = mTransitionFrames + 1;
    if (mTransitionFrames != FRAMES_PER_SECOND) {
        return;
    }
    StartChoicePanelAndSetProgressFlag();
    gEndStateGateFlag = 0;
    mTransitionFinished = 1;
}

BOOL EndKpjr::TryInitModelAndAnmEntries() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_KOOPAJR_DEMO_NSBMD);
    NNSG3dResFileHeader *animationFile = FindSlotFileData(FILE_DEMO_END_KPJR_NSBCA);
    return mModelAndAnimation.TryInitModelAndAnmEntries(modelFile, animationFile, 0, 0, 0) != 0;
}

BOOL EndKpjr::InitPosAndStartAnimation() {
    mModelAndAnimation.StartAnimationBlend(1, 0, 0, 0x1800, 0);
    mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
    mPos.x = gInitialPos.x;
    mPos.y = gInitialPos.y;
    mPos.z = gInitialPos.z;
    return TRUE;
}

BOOL EndKpjr::AdvanceStateAndSetPos() {
    AdvanceState();
    SetEndKpjrPos(mPos);
    return TRUE;
}

BOOL EndKpjr::DrawModel() {
    Vector scale(0x1000, 0x1000, 0x1000);
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, -0x4000);
    mModelAndAnimation.mDrawMatrix = gScratchMatrix;
    mModelAndAnimation.DrawWithScale(&scale);
    return TRUE;
}

BOOL EndKpjr::NopRelease() {
    return TRUE;
}

BOOL EndKpjr::TryEnterState(s32 state) {
    static EndKpjrBoolFn enterHandlers[4] = {&EndKpjr::NopTryEnterState, &EndKpjr::StartSecondAnimation,
                                             HandlerForGroup1(HANDLER_START_FIRST_ANIMATION_ONCE_AND_SET_FLAG),
                                             HandlerForGroup1(HANDLER_TRY_START_SECOND_ANIMATION_AND_SET_FLAG)};
    if (state < 4) {
        if ((this->*enterHandlers[state])() != 0) {
            mState = state;
            return TRUE;
        }
    }
    return FALSE;
}

Vector gEndKpjrPos;
inline StaffrollBoolFn Staffroll::HandlerFor(s32 use) {
    return use == HANDLER_NOP_TRY_ENTER_STATE2 ? &Staffroll::NopTryEnterState : &Staffroll::InitModelTexture;
}
u8 gUnreadFirstAnimationStarted __attribute__((aligned(4)));
inline EndKpVoidFn EndKp::AdvanceFollowPosUntilFlagClearFunc() {
    return &EndKp::AdvanceFollowPosUntilFlagClear;
}
void EndKpjr::AdvanceState() {
    static EndKpjrVoidFn stateHandlers[4] = {AdvanceInitialStateFunc(), AdvanceMoveSoundAndNextStateFunc(),
                                             HandlerForGroup2(HANDLER_ADVANCE_ANIMATION_AND_SOUND_UNTIL_END),
                                             HandlerForGroup2(HANDLER_ADVANCE_MOVE_SOUND_AND_NEXT_STATE_WRAPPER)};
    if (mState < 4) {
        (this->*stateHandlers[mState])();
    }
}

u8 gTransitionFramesStarted __attribute__((aligned(4)));
ProcessKindRecord gStaffrollAndEndRecord = {{CreateStaffrollAndEnd, 0x13a, 0x131}, NULL};
BOOL EndKpjr::NopTryEnterState() {
    return TRUE;
}

void EndKpjr::AdvanceInitialState() {
    if (gEndStateGateFlag != 0) {
        TryEnterState(1);
    }
}

BOOL EndKpjr::StartSecondAnimation() {
    mModelAndAnimation.StartAnimationBlend(1, 0, 0, 0x1800, 0);
    mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
    return TRUE;
}

void EndKpjr::AdvanceMoveSoundAndNextState() {
    if (gTransitionFramesStarted == 0 && mModelAndAnimation.mFrameIndexCounter.DoesStepPassFrame(0x2d) == 0 &&
        mModelAndAnimation.mFrameIndexCounter.DoesStepPassFrame(10) != 0) {
        StartSoundId(SE_OBJ_KOOPA_CORPSE, &mPos);
    }
    if (mState == 1 && (u16) (mModelAndAnimation.mFrameIndexCounter.mFramePosition >> 12) == 0 && mPos.x >= 0x80000) {
        gEndStateGateFlag = 0;
        TryEnterState(2);
        return;
    }
    mPos.x = mPos.x + 0x51f;
    mModelAndAnimation.AdvanceAnimationBlend();
}

BOOL EndKpjr::StartFirstAnimationOnceAndSetFlag() {
    mModelAndAnimation.StartAnimationBlend(0, 4, 0x40000000, 0x1000, 0);
    mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
    gUnreadFirstAnimationStarted = 1;
    return TRUE;
}

void EndKpjr::AdvanceAnimationAndSoundUntilEnd() {
    if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() != 0 && TryEnterState(3) != 0) {
        return;
    }
    if (((u32) (mModelAndAnimation.mFrameIndexCounter.mFramePosition << 4) >> 16) == 0x31) {
        StartSoundId(SE_EMY_KPJR_GAU, &mPos);
    }
    mModelAndAnimation.AdvanceAnimationBlend();
}

BOOL EndKpjr::TryStartSecondAnimationAndSetFlag() {
    if (StartSecondAnimation() != 0) {
        gEndStateGateFlag = 1;
        return TRUE;
    }
    return FALSE;
}

void EndKpjr::AdvanceMoveSoundAndNextStateWrapper() {
    AdvanceMoveSoundAndNextState();
}

void SetEndKpjrPos(Vector &position) {
    gEndKpjrPos.x = position.x;
    gEndKpjrPos.y = position.y;
    gEndKpjrPos.z = position.z;
}

Vector *GetEndKpjrPos(void) {
    return &gEndKpjrPos;
}
