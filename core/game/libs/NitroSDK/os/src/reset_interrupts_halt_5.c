#include "reset_interrupts_halt_5.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "cpu_copy_clear_16.h"
#include "wireless_system_commands.h"


// Copies the 6-byte MAC address from the fixed system block into macAddress.
void OS_GetMacAddress(void *macAddress) {
    MI_CpuCopy8(SYSTEM_WORK_PTR->mNvramUserInfo.mMacAddress, macAddress, 6);
}

// Fills info from the owner data block in the system area.
void OS_GetOwnerInfo(OwnerInfo *info) {
    NvramUserInfo *source;

    source = &SYSTEM_WORK_PTR->mNvramUserInfo;
    info->mLanguage = (u32) (source->mOption << 29) >> 29;
    info->mFavoriteColor = (u32) (source->mFavoriteColor << 28) >> 28;
    info->mBirthdayMonth = source->mBirthdayMonth;
    info->mBirthdayDay = source->mBirthdayDay;
    info->mNickNameLength = source->mNickNameLength;
    info->mCommentLength = source->mCommentLength;
    MIi_CpuCopy16(source->mNickName, info->mNickName, 0x14);
    MIi_CpuCopy16(source->mComment, info->mComment, 0x34);
}
