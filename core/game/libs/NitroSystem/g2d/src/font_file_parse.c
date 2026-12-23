#include "font_file_parse.h"

u16 NNSi_G2dSplitCharUTF16(u16 **stringPtr) {
    u16 *cursor;
    u16 character;

    cursor = *stringPtr;
    character = *cursor++;
    *stringPtr = cursor;
    return character;
}
