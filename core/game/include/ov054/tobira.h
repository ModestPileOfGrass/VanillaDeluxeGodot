#pragma once

#include "types.h"
#include "main/file_slot.h"
#include "main/model_render.h"
#include "parent_start_and_heap_forwarding.h"

BOOL LoadTobiraFiles(void);

extern const u32 gTobiraSecondSoundIds[4];
extern const u32 gTobiraFirstSoundIds[4];

typedef struct TobiraAnimations {
    /* 00 */ s32 mFirstAnimation;
    /* 04 */ s32 mSecondAnimation;
} TobiraAnimations;

extern const TobiraAnimations gTobiraAnimationsByStyle[4];

// Tobira: tobira is Japanese for door.
class Tobira {
public:
    Tobira();
    virtual ~Tobira();
    BOOL AdvanceSecondAnimation();
    BOOL AdvanceFirstAnimation();
    BOOL DrawModel();
    BOOL TryInitModelAndAnimationByKind(s32 kind);
    static void *operator new(__SIZE_TYPE__ size) {
        return ForwardAllocFromCurrentHeap(size);
    }
    static void operator delete(void *memory) {
        ::operator delete(memory);
    }

    /* 04 */ ModelRenderAnimation mModelAndAnimation;
    /* ac */ const TobiraAnimations *mAnimations;
    /* b0 */ Vector mPos;
    /* c0 */ Vector mScale;
    /* d0 */ s32 mModelFileId;
    /* d4 */ s32 mAnimationFileId;
    /* d8 */ s32 mKind;
    /* dc */ s32 mStyleIndex;
    /* e0 */ s32 mIsSoundStarted;
    /* e4 */ s32 mAnimationIndex;
};
