#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// The owner info of the console: language, favorite color, birthday, nickname and comment with their lengths.
typedef struct OwnerInfo {
    /* 00 */ u8 mLanguage;
    /* 01 */ u8 mFavoriteColor;
    /* 02 */ u8 mBirthdayMonth;
    /* 03 */ u8 mBirthdayDay;
    /* 04 */ u8 mNickName[0x14];
    /* 18 */ u16 mNickNameLength;
    /* 1a */ u8 mComment[0x34];
    /* 4e */ u16 mCommentLength;
} OwnerInfo;

void OS_GetOwnerInfo(OwnerInfo *info);
void OS_GetMacAddress(void *macAddress);

#ifdef __cplusplus
}
#endif
