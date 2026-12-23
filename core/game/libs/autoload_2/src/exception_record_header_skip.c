#include "exception_record_header_skip.h"
#include "swi_runtime_support_3.h"

u8 *SkipExceptionRecordHeader(u8 *a) {
    u32 b;
    u32 c;

    c = *a;
    a += 2;
    a = ReadUnsignedVariableLengthValue(a, &b);
    if ((c & 0x40) != 0) {
        a = ReadUnsignedVariableLengthValue(a, &b);
    }
    return a;
}
