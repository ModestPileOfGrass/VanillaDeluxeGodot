#include "exception_table_find.h"
#include "exception_frame_record_parse.h"

extern Unk0207e614E __exception_table_start__[];
extern Unk0207e614E __exception_table_end__[];

s32 __FindExceptionTable(Unk0207e614F *a, u32 b) {
    a->mUnk_0c = __exception_table_start__;
    a->mUnk_10 = __exception_table_end__;
    return 1;
}
