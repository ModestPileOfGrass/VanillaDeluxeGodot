#include "ov009/s_logo.h"
#include "ov009/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_2/process_create_delete.h"
#include "main/file_slot_loading.h"
#include "ov009/title_menu.h"
#include "ov009/s_hana.h"
#include "ov009/title_bird.h"
#include "ov009/title_character.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/save_blocks.h"
#include "main/text_reader_and_canvas.h"
#include "texture_vram_key_and_range_save.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "main/textured_strip.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "billboard_opcodes_and_draw_setup.h"

ProcessKindRecord gSLogoRecord = {{CreateSLogo, 0x137, 0x12e}, LoadSLogoNsbmd};

SLogoFn gSLogoStateHandlerTable[3] = {
    &SLogo::StartBlendAlphaOnCreatorState,
    &SLogo::AdvanceFadeInThenSetCreatorState,
    &SLogo::NopStateHandler,
};

Process *CreateSLogo(void) {
    return new SLogo();
}

s32 SLogo::TryInitOnCreate() {
    return TryCreateFittedHeap(0x40, gProcessHeap);
}

void ResetTitleSLogo(SLogo *logo) {
    logo->mPos.x = 0x81000;
    logo->mPos.y = -0x80000;
    logo->mPos.z = 0;
    logo->mScale.x = 0x800;
    logo->mScale.y = 0x800;
    logo->mScale.z = 0x800;
    logo->SetState(S_LOGO_STATE_START_BLEND_ON_CREATOR);
}

BOOL SLogo::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_S_LOGO_NSBMD);
    return mSLogoNsbmd.InitModelRenderObject(modelFileData, 0, 0) != 0;
}

s32 SLogo::Release() {
    return TRUE;
}

void SLogo::NotifyEndRequested() {}

s32 SLogo::DrawObject() {
    if (mCreator->mChildrenHidden != 0) {
        return TRUE;
    }
    if (mStateNumber != S_LOGO_STATE_FADE_IN_THEN_SET_CREATOR) {
        return TRUE;
    }
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    mSLogoNsbmd.mDrawMatrix = gScratchMatrix;
    mSLogoNsbmd.DrawWithScale(&mScale);
    return TRUE;
}

s32 SLogo::AdvanceOnExecute() {
    if (mCreator->mSkipUpdate != 0) {
        return TRUE;
    }
    (this->*mStateHandler)();
    return TRUE;
}

void SLogo::StartBlendAlphaOnCreatorState() {
    if (mCreator->mState != TITLE_SEQUENCE_AFTER_LOGO_FIRST_SLIDE) {
        return;
    }
    G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 1, 0xe, 0, 0x1f);
    mFadeAlpha = 0;
    NNS_G3dMdlSetMdlAlphaAll(mSLogoNsbmd.mModelResource, 0);
    SetState(S_LOGO_STATE_FADE_IN_THEN_SET_CREATOR);
}

void SLogo::AdvanceFadeInThenSetCreatorState() {
    mFadeAlpha = mFadeAlpha + 0x100;
    if (mFadeAlpha >= 0x2000) {
        mFadeAlpha = 0x1fff;
        if (mCreator->mAlternateSequence == 0) {
            mCreator->SetState(TITLE_SEQUENCE_PUT_BACKGROUND_TWO);
        } else {
            mCreator->SetState(TITLE_SEQUENCE_START_LUIGI_RIGHT);
        }
        mCreator->mLogo.mExtraLayersShown = 1;
        SetState(2);
    }
    NNS_G3dMdlSetMdlAlphaAll(mSLogoNsbmd.mModelResource, mFadeAlpha >> 8);
}

void SLogo::NopStateHandler() {}

void SLogo::SetState(s32 stateNumber) {
    mStateNumber = stateNumber;
    mStateHandler = gSLogoStateHandlerTable[stateNumber];
}

BOOL LoadSLogoNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_S_LOGO_NSBMD, 0);
    return TRUE;
}
