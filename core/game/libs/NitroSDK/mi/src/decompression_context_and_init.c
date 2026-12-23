#include "decompression_context_and_init.h"
#include "wram_bank_select.h"
#include "dma_copy_fill_wait.h"

void MI_Init(void) {
    MI_SetWramBank(3);
    MI_StopDma(0);
}

void MI_InitUncompContextLZ(MIUncompContextLZ *context, u8 *dest, const MICompressionHeader *header) {
    context->mDestp = dest;
    context->mDestCount = header->mDestSize;
    context->mFlags = 0;
    context->mFlagIndex = 0;
    context->mLength = 0;
    context->mLengthFlg = 0;
    context->mDestTmp = 0;
    context->mDestTmpCnt = 0;
}
