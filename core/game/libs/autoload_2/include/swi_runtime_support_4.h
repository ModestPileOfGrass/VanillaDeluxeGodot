#pragma once

#include "types.h"
#include "exception_frame_record_parse.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0207f730C {
    /* 00 */ u8 mUnk_00 : 8;
} Unk0207f730C;

typedef struct Unk0207f730 {
    /* 00 */ Unk0207e614F mUnk_00;
    /* 18 */ Unk0207e614 mUnk_18;
} Unk0207f730;

void __call_static_initializers(void);
void RunListNodeCallbacks(void);
Unk0207e614E *FindRecordCoveringAddress(Unk0207e614E *a, s32 b, u32 c);
void FindExceptionRecordForAddress(u32 a, Unk0207e614F *b);
u8 GetCurrentCode(Unk0207f730 *a);
u8 AdvanceToNextCode(Unk0207f730 *a);

#ifdef __cplusplus
}
#endif
