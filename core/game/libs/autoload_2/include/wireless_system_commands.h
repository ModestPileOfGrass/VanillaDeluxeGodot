#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CARDRomRegion {
    /* 00 */ u8 *mOffset;
    /* 04 */ u32 mLength;
} CARDRomRegion;

typedef struct RomHeaderStart {
    /* 00 */ u8 mUnk_00[0x20];
    /* 20 */ u32 mMainRomOffset;
    /* 24 */ u8 mMainEntryAddress[0x4];
    /* 28 */ u32 mMainRamAddress;
    /* 2c */ u32 mMainSize;
    /* 30 */ u32 mSubRomOffset;
    /* 34 */ u8 mUnk_34[0x8];
    /* 3c */ u32 mSubSize;
    union {
        struct {
            /* 40 */ u32 mFntOffset;
            /* 44 */ u32 mFntSize;
        };
        /* 40 */ CARDRomRegion mFntTable;
    };
    union {
        struct {
            /* 48 */ u32 mFatOffset;
            /* 4c */ u32 mFatSize;
        };
        /* 48 */ CARDRomRegion mFatTable;
    };
    union {
        struct {
            /* 50 */ u32 mOverlayTable0Offset;
            /* 54 */ u32 mOverlayTable0Size;
        };
        /* 50 */ CARDRomRegion mOverlayTable0;
    };
    union {
        struct {
            /* 58 */ u32 mOverlayTable1Offset;
            /* 5c */ u32 mOverlayTable1Size;
        };
        /* 58 */ CARDRomRegion mOverlayTable1;
    };
} RomHeaderStart;

typedef struct CARDRomHeader {
    /* 00 */ RomHeaderStart mHead;
    /* 60 */ u32 mRomCtrl;
    /* 64 */ u8 mUnk_64[0x1c];
    /* 80 */ u32 mRomSize;
    /* 84 */ u8 mUnk_84[0xdc];
} CARDRomHeader;

typedef struct CTRDGModuleInfo {
    /* 00 */ u16 mIdHalfword;
    /* 02 */ u8 mExLsiId[3];
    /* 05 */ u8 mIsAgbCartridge : 1;
    u8 mDetectPullOut : 1;
    u8 mUnk_05_2 : 6;
    /* 06 */ u16 mMakerCode;
    /* 08 */ u32 mIdWord;
} CTRDGModuleInfo;

typedef enum {
    ARENA_SLOT_MAIN_RAM = 0,
    ARENA_SLOT_1 = 1,
    ARENA_SLOT_MAIN_RAM_EXTRA = 2,
    ARENA_SLOT_ITCM = 3,
    ARENA_SLOT_DTCM = 4,
    ARENA_SLOT_SHARED = 5,
    ARENA_SLOT_WRAM = 6,
    ARENA_SLOT_7 = 7,
    ARENA_SLOT_8 = 8,
    ARENA_SLOT_COUNT = 9
} OSArenaId;

// Lo and Hi bound of every arena, kept in OSSystemWork.mArenaInfo.
typedef struct {
    void *lo[ARENA_SLOT_COUNT];
    void *hi[ARENA_SLOT_COUNT];
} OSArenaInfo;

typedef struct OSLockWord OSLockWord;

typedef struct OSLockWord {
    /* 00 */ u32 mLockFlag;
    /* 04 */ u16 mOwnerID;
    /* 06 */ u16 mExtension;
} OSLockWord;

#define BOOT_INFO_BOOT_TYPE_MULTIBOOT_CHILD 2

typedef struct BootInfo {
    /* 00 */ u16 mBootType;
    /* 02 */ u8 mParentBssDesc[0x3e];
} BootInfo;

// The user settings the system keeps in shared memory: language option, favorite color, birthday, nickname, comment,
// touch calibration, MAC address, allowed channel.
typedef struct NvramUserInfo {
    /* 00 */ u8 mUnk_00[2];
    /* 02 */ u8 mFavoriteColor;
    /* 03 */ u8 mBirthdayMonth;
    /* 04 */ u8 mBirthdayDay;
    /* 05 */ u8 mUnk_05;
    /* 06 */ u8 mNickName[0x14];
    /* 1a */ u8 mNickNameLength;
    /* 1b */ u8 mUnk_1b;
    /* 1c */ u8 mComment[0x34];
    /* 50 */ u8 mCommentLength;
    /* 51 */ u8 mUnk_51[7];
    /* 58 */ u16 mRawX1;
    /* 5a */ u16 mRawY1;
    /* 5c */ u8 mDx1;
    /* 5d */ u8 mDy1;
    /* 5e */ u16 mRawX2;
    /* 60 */ u16 mRawY2;
    /* 62 */ u8 mDx2;
    /* 63 */ u8 mDy2;
    /* 64 */ u16 mOption;
    /* 66 */ u8 mUnk_66[0xe];
    /* 74 */ u8 mMacAddress[6];
    /* 7a */ u16 mAllowedChannel;
    /* 7c */ u8 mUnk_7c[0x84];
} NvramUserInfo;

// A real time clock alarm register: mWeek, mHour with mAfternoon and mMinute, with the enable bits mWe, mHe and mMe.
typedef struct RTCRawAlarm {
    /* 00 */ u32 mWeek : 3;
    /* 00 */ u32 : 4;
    /* 00 */ u32 mWe : 1;
    /* 00 */ u32 mHour : 6;
    /* 00 */ u32 mAfternoon : 1;
    /* 00 */ u32 mHe : 1;
    /* 00 */ u32 mMinute : 7;
    /* 00 */ u32 mMe : 1;
    /* 00 */ u32 : 8;
} RTCRawAlarm;

// The real time clock's date words: year, month, day and weekday.
typedef struct RTCRawDate {
    /* 00 */ u32 mYear : 8;
    /* 00 */ u32 mMonth : 5;
    /* 00 */ u32 : 3;
    /* 00 */ u32 mDay : 6;
    /* 00 */ u32 : 2;
    /* 00 */ u32 mWeek : 3;
    /* 00 */ u32 : 5;
} RTCRawDate;

// The real time clock's status register 2: mIntrMode and mIntr2Mode.
typedef struct RTCRawStatus2 {
    /* 00 */ u16 mIntrMode : 4;
    /* 00 */ u16 : 2;
    /* 00 */ u16 mIntr2Mode : 1;
    /* 00 */ u16 : 9;
} RTCRawStatus2;

// The real time clock's time words: hour, afternoon flag, minute and second.
typedef struct RTCRawTime {
    /* 00 */ u32 mHour : 6;
    /* 00 */ u32 mAfternoon : 1;
    /* 00 */ u32 : 1;
    /* 00 */ u32 mMinute : 7;
    /* 00 */ u32 : 1;
    /* 00 */ u32 mSecond : 7;
    /* 00 */ u32 : 9;
} RTCRawTime;

// The 8 bytes the other processor writes into shared memory: the views overlap, and the alarm and time words share one.
typedef union RTCRawData {
    u32 mWords[2];
    RTCRawDate mDate;
    struct {
        /* 00 */ u8 mUnk_00[2];
        /* 02 */ RTCRawStatus2 mValue;
    } mStatus2;
    struct {
        /* 00 */ u8 mUnk_00[4];
        /* 04 */ RTCRawTime mValue;
    } mTime;
    struct {
        /* 00 */ u8 mUnk_00[4];
        /* 04 */ RTCRawAlarm mValue;
    } mAlarm;
} RTCRawData;

// The shared system memory block both processors use: cartridge, boot, user, arena and clock info, ROM header, locks.
typedef struct OSSystemWork {
    /* 000 */ u32 mUnk_000;
    /* 004 */ u8 mUnk_004[0xc];
    /* 010 */ u16 mUnk_010;
    /* 012 */ u8 mUnk_012[2];
    /* 014 */ u16 mUnk_014;
    /* 016 */ u8 mUnk_016[0xa];
    /* 020 */ u32 mUnk_020;
    /* 024 */ u8 mUnk_024[0xc];
    /* 030 */ CTRDGModuleInfo mCartridgeModuleInfo;
    /* 03c */ vu32 mVblankCount;
    /* 040 */ BootInfo mWmBootBuf;
    /* 080 */ NvramUserInfo mNvramUserInfo;
    /* 180 */ u8 mUnk_180[0x20];
    /* 1a0 */ OSArenaInfo mArenaInfo;
    /* 1e8 */ RTCRawData mRealTimeClock;
    /* 1f0 */ u8 mUnk_1f0[0x10];
    /* 200 */ CARDRomHeader mRomHeader;
    /* 360 */ u8 mUnk_360[0x28];
    /* 388 */ u32 mPxiHandleChecker[2];
    /* 390 */ u32 mMicLastAddress;
    /* 394 */ u16 mMicSamplingData;
    /* 396 */ u16 mWmCallbackControl;
    /* 398 */ u16 mUnk_398;
    /* 39a */ u8 mUnk_39a[6];
    /* 3a0 */ struct OSThreadInfo *mUnk_3a0;
    /* 3a4 */ u8 mUnk_3a4[4];
    /* 3a8 */ vu16 mButtonXY;
    /* 3aa */ u16 mTouchPanel[2];
    /* 3ae */ u8 mUnk_3ae[2];
    /* 3b0 */ u32 mLockIdFlagMain[2];
    /* 3b8 */ u8 mUnk_3b8[8];
    /* 3c0 */ OSLockWord mLockVramC;
    /* 3c8 */ u32 mUnk_3c8[6];
    /* 3e0 */ OSLockWord mLockCard;
    /* 3e8 */ OSLockWord mLockCartridge;
    /* 3f0 */ OSLockWord mLockInit;
    /* 3f8 */ u16 mUnk_3f8;
    /* 3fa */ u16 mMmemCheckerSub;
    /* 3fc */ u8 mUnk_3fc[4];
} OSSystemWork;

#define HW_MAIN_MEM_SYSTEM ((u32) (hw_shared + 0xc00))  // PORT: was 0x027ffc00

#define SYSTEM_WORK_PTR ((OSSystemWork *) HW_MAIN_MEM_SYSTEM)

void WmClearFifoRecvFlag(void);

#ifdef __cplusplus
}
#endif

typedef struct WirelessMessage WirelessMessage;

#ifdef __cplusplus
extern "C" {
#endif

void WmReceiveFifo(u32 tag, WirelessMessage *callback, s32 err);
s32 WMi_CheckStateEx(s32 paramNum, ...);

#ifdef __cplusplus
}
#endif
