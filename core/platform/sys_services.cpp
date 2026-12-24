// The services of the second CPU: sound commands, touch panel, clock, power, save memory, microphone.
// The SDK's half of every protocol is unchanged. It sends words with a channel number (tag); the answers go into a
// queue and raise the same interrupt as on the DS, so they reach the SDK's handlers at the usual places.
#include "platform.h"
#include "types.h"
#include "registers.h"
#include "wireless_system_commands.h"
#include "arm_fifo_messaging.h"

enum {
    TAG_CLOCK = 5,
    TAG_TOUCH = 6,
    TAG_SOUND = 7,
    TAG_POWER = 8,
    TAG_MICROPHONE = 9,
    TAG_WIRELESS = 10,
    TAG_BACKUP = 11,
    TAG_RESET = 12,
    TAG_CARTRIDGE = 13,
    TAG_CARD = 14,
    IRQ_FIFO = 0x40000,
};

// Commands and results of the save memory service (CARDi_Request).
struct BackupRequest {
    /* 00 */ u32 mResult;
    /* 04 */ u32 mType;
    /* 08 */ u32 mId;
    /* 0c */ u32 mSrc;
    /* 10 */ u32 mDst;
    /* 14 */ u32 mSize;
};

uint8_t hw_save[0x2000];
int hw_save_writes;
int hw_save_ready;
int hw_fixed_clock;

static u32 sQueue[256];
static u32 sRead, sWrite;
static u32 sCommand[16];      // first word of a command of several words
static BackupRequest *sBackup;
static BOOL sBackupPointerNext;
static s32 sTouchPerFrame;    // automatic touch samples per picture, 0 = off
static struct {
    BOOL mRunning;
    u8 *mBuffer;
    u32 mSize, mSpan, mFlags;
    u32 mPosition;            // bytes written
    u32 mTicks;
} sMic;

static void reply(u32 tag, u32 data, u32 err) {
    PxiWord w;
    w.mTag = tag;
    w.mErr = err;
    w.mData = data;
    if (sWrite - sRead >= 256) hw_panic("message queue of the second CPU is full");
    sQueue[sWrite++ & 255] = w.mWhole;
    irq_raise(IRQ_FIFO);
}

// ---------------------------------------------------------------- clock
static u32 bcd(u32 v) { return (v / 10) << 4 | v % 10; }

static void write_clock(void) {
    int t[7] = {2026, 1, 1, 4, 12, 0, 0};
    if (hw_fixed_clock) {
        u32 seconds = (u32) (hw_ticks() * 64 / 33513982);
        t[6] = seconds % 60;
        t[5] = seconds / 60 % 60;
        t[4] = 12 + seconds / 3600 % 12;
    } else {
        host_clock(t);
    }
    RTCRawData *d = &SYSTEM_WORK_PTR->mRealTimeClock;
    d->mWords[0] = bcd(t[0] % 100) | bcd(t[1]) << 8 | bcd(t[2]) << 16 | t[3] << 24;
    d->mWords[1] = bcd(t[4]) | (t[4] >= 12 ? 0x40 : 0) | bcd(t[5]) << 8 | bcd(t[6]) << 16;
}

// ---------------------------------------------------------------- save memory
static void serve_backup(u32 request) {
    if (sBackup == NULL) {
        reply(TAG_BACKUP, request, 1);
        return;
    }
    BackupRequest *r = sBackup;
    r->mResult = 0;
    switch (request) {
        case 2:  // identify
            break;
        case 6:  // read
            if (r->mSrc > sizeof hw_save || r->mSize > sizeof hw_save - r->mSrc) {
                r->mResult = 3;
            } else {
                for (u32 i = 0; i < r->mSize; i++) ((u8 *) r->mDst)[i] = hw_save[r->mSrc + i];
            }
            break;
        case 7:  // write
        case 8:  // write and erase
            if (r->mDst > sizeof hw_save || r->mSize > sizeof hw_save - r->mDst) {
                r->mResult = 3;
            } else {
                for (u32 i = 0; i < r->mSize; i++) hw_save[r->mDst + i] = ((const u8 *) r->mSrc)[i];
                hw_save_writes++;
            }
            break;
        case 9:  // compare
            for (u32 i = 0; i < r->mSize; i++)
                if (r->mDst + i >= sizeof hw_save || hw_save[r->mDst + i] != ((const u8 *) r->mSrc)[i]) r->mResult = 1;
            break;
        default:
            hw_log("save memory request %u is not supported", request);
            r->mResult = 3;
            break;
    }
    reply(TAG_BACKUP, request, 1);
}

// ---------------------------------------------------------------- touch
static void write_touch(int x, int y) {
    // 12 bits X, 12 bits Y, 1 bit pressed, 2 bits invalid. The calibration written at start is 16 steps per pixel.
    u32 v = 0;
    if (x >= 0) v = (u32) (x * 16 + 8) | (u32) (y * 16 + 8) << 12 | 1 << 24;
    SYSTEM_WORK_PTR->mTouchPanel[0] = (u16) v;
    SYSTEM_WORK_PTR->mTouchPanel[1] = (u16) (v >> 16);
}

// ---------------------------------------------------------------- microphone: always silent
static void mic_word(u32 data) {
    if (data & 0x2000000) sMic.mFlags = data & 0xff, sCommand[TAG_MICROPHONE] = data >> 8 & 0x7f;
    u32 part = data & 0xffff;
    switch (data >> 16 & 0xff) {
        case 1: sMic.mBuffer = (u8 *) (part << 16); break;
        case 2: sMic.mBuffer = (u8 *) ((u32) sMic.mBuffer | part); break;
        case 3: sMic.mSize = part << 16; break;
        case 4: sMic.mSize |= part; break;
        case 5: sMic.mSpan = part << 16; break;
        case 6: sMic.mSpan |= part; break;
    }
    if ((data & 0x1000000) == 0) return;
    u32 command = sCommand[TAG_MICROPHONE];
    if (command == 0x41) {
        sMic.mRunning = TRUE;
        sMic.mPosition = 0;
        sMic.mTicks = 0;
    } else if (command == 0x42) {
        sMic.mRunning = FALSE;
    } else if (command == 0x40) {
        SYSTEM_WORK_PTR->mMicSamplingData = 0x800;
    }
    reply(TAG_MICROPHONE, command << 8, 0);
}

static void mic_frame(void) {
    if (!sMic.mRunning || sMic.mSpan == 0) return;
    sMic.mTicks += 355 * 6 * 263;  // bus cycles of one picture; the span is in bus cycles
    u32 unit = (sMic.mFlags & 3) == 0 ? 1 : 2;
    while (sMic.mTicks >= sMic.mSpan) {
        sMic.mTicks -= sMic.mSpan;
        // GUESS: the middle value of each format. 8 or 12 bits, unsigned or signed.
        u8 *p = sMic.mBuffer + sMic.mPosition;
        BOOL isSigned = (sMic.mFlags & 4) != 0 || (sMic.mFlags & 7) == 3;
        if (unit == 1) *p = isSigned ? 0 : 0x80;
        else *(u16 *) p = isSigned ? 0 : 0x8000;
        SYSTEM_WORK_PTR->mMicLastAddress = (u32) p;
        sMic.mPosition += unit;
        if (sMic.mPosition < sMic.mSize) continue;
        sMic.mPosition = 0;
        if ((sMic.mFlags & 0x10) == 0) sMic.mRunning = FALSE;
        reply(TAG_MICROPHONE, 0x5100, 0);
        if (!sMic.mRunning) return;
    }
}

extern "C" {

// ---------------------------------------------------------------- the FIFO
int hw_pxi_receive(u32 *word) {
    if (sRead == sWrite) return 0;
    *word = sQueue[sRead++ & 255];
    return 1;
}

void hw_pxi_send(u32 tag, u32 data, u32 err) {
    switch (tag) {
        case TAG_SOUND:
            snd_command_list((const void *) data);
            break;
        case TAG_CLOCK:
            write_clock();
            reply(TAG_CLOCK, data & 0x7f00, 0);
            break;
        case TAG_TOUCH:
            if (data & 0x2000000) sCommand[TAG_TOUCH] = data;
            if ((data & 0x1000000) == 0) break;
            switch (sCommand[TAG_TOUCH] >> 8 & 0x7f) {
                case 1: sTouchPerFrame = sCommand[TAG_TOUCH] & 0xff; break;
                case 2: sTouchPerFrame = 0; break;
            }
            reply(TAG_TOUCH, 0x1000000 | (sCommand[TAG_TOUCH] & 0x7f00), 0);
            break;
        case TAG_POWER: {
            if (data & 0x2000000) sCommand[TAG_POWER] = data;
            if ((data & 0x1000000) == 0) break;
            u32 command = sCommand[TAG_POWER] >> 8 & 0x7f;
            // Register reads answer with 0x70 + register. Register 0: both screen lights on, amplifier on.
            if (command == 0x65) reply(TAG_POWER, (0x70 + (sCommand[TAG_POWER] & 0xff)) << 8 | 0x0d, 0);
            else reply(TAG_POWER, command << 8, 0);
            break;
        }
        case TAG_MICROPHONE:
            mic_word(data);
            break;
        case TAG_BACKUP:
            if (sBackupPointerNext) {
                sBackupPointerNext = FALSE;
                sBackup = (BackupRequest *) data;
                reply(TAG_BACKUP, 0, 1);
            } else if (data == 0) {
                sBackupPointerNext = TRUE;
            } else {
                serve_backup(data);
            }
            break;
        case TAG_RESET:
            break;
        case TAG_CARTRIDGE:
        case TAG_CARD:
            break;
        default:
            hw_log("message 0x%x on channel %u has no receiver", data, tag);
            break;
    }
}

static void sound_alarm(uint32_t data) {
    reply(TAG_SOUND, data, 0);
    hw_irq(IRQ_FIFO);
}

void services_reset(void) {
    sRead = sWrite = 0;
    for (u32 i = 0; i < sizeof sQueue / sizeof sQueue[0]; i++) sQueue[i] = 0;
    for (u32 i = 0; i < sizeof sCommand / sizeof sCommand[0]; i++) sCommand[i] = 0;
    __builtin_memset(&sMic, 0, sizeof sMic);
    sBackup = NULL;
    sBackupPointerNext = FALSE;
    sTouchPerFrame = 0;
    sMic.mRunning = FALSE;
    snd_reset();
    snd_alarm_callback = sound_alarm;
    sound_connect();
    // Everything answers except wireless: its start function then reports an error at once.
    SYSTEM_WORK_PTR->mPxiHandleChecker[1] = ~(1u << TAG_WIRELESS);
}

// Before the vertical blank of each frame: buttons, touch, microphone.
// The microphone comes in as one of 7 strengths. The original's own values for a breath go from 1 to 255.
u8 hw_mic_level;
static const u8 kMicLevels[8] = {0, 12, 24, 36, 48, 80, 128, 200};

void services_frame(uint32_t pad, int x, int y) {
    hw_mic_level = kMicLevels[pad >> 12 & 7];
    // 0 = pressed. X and Y are in shared memory, with the debug button (0x2000) and the closed lid (0x8000 = closed).
    reg_PAD_KEYINPUT = (u16) (~pad & 0x3ff);
    SYSTEM_WORK_PTR->mButtonXY = (u16) ((~pad & 0xc00) | 0x2000);
    write_touch(x, y);
    for (s32 i = 0; i < sTouchPerFrame; i++) reply(TAG_TOUCH, 0x1000, 0);
    mic_frame();
}

const uint8_t *hw_save_get(uint32_t *size) {
    if (size) *size = sizeof hw_save;
    return hw_save;
}

int hw_save_set(const uint8_t *data, uint32_t size) {
    if (size > sizeof hw_save) return 1;
    for (u32 i = 0; i < sizeof hw_save; i++) hw_save[i] = i < size ? data[i] : 0xff;
    hw_save_ready = 1;
    return 0;
}

}  // extern "C"
