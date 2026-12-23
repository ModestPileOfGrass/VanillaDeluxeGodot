#include "main/fill_words_fast.h"
#include "cpu_clear_copy_fill_bytes.h"

#pragma thumb on
void FillWordsFast(u32 value, void *destination, u32 size) {
    MIi_CpuClearFast(value, destination, size);
}
#pragma thumb off
