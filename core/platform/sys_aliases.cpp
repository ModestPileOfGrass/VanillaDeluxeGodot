// Names that the original linker script gave to other functions or objects, and single functions that were assembly.
#include "platform.h"
#include "types.h"
#include "main/zero_rotation.h"
#include "main/zero_vector.h"

// The linker takes the second name when nothing defines the first.
#define ALIAS(name, target) asm(".section .drectve,\"yn\"\n.ascii \" /alternatename:" name "=" target "\"\n.text\n")
ALIAS("_HaltWithRegisters", "__Z17HaltWithRegistersv");
ALIAS("__ZN30WigglerTexturePatternAnimationC1Ev", "__ZN19AnimationHolderBaseC1Ev");
ALIAS("__ZN30WigglerTexturePatternAnimationC2Ev", "__ZN19AnimationHolderBaseC2Ev");
ALIAS("__ZN30WigglerTexturePatternAnimationD1Ev", "__ZN19AnimationHolderBaseD1Ev");
ALIAS("__ZN30WigglerTexturePatternAnimationD2Ev", "__ZN19AnimationHolderBaseD2Ev");
ALIAS("__ZN6RibbonC1Ev", "__ZN6RibbonC2Ev");  // Clang writes only the second form of an inline constructor
ALIAS("__ZN13AnimationFileC1Ej", "__Z26InitAnimationFileAndReturnPvj");
ALIAS("__ZN13AnimationFileD1Ev", "__Z37SetAnimationFileIdGlobalAndReturnFileP20ReferenceCountedFile");
ALIAS("__ZN9ModelFileC1Ej", "__Z22InitModelFileAndReturnPvj");
ALIAS("__ZN9ModelFileD1Ev", "__Z33SetModelFileIdGlobalAndReturnFileP20ReferenceCountedFile");

// These two classes borrowed the destructor and the table of Vector and Rotation, which do the same.
ZeroVector::~ZeroVector() {}
ZeroRotation::~ZeroRotation() {}

extern "C" void *AllocBufferFromCurrentHeap(u32 size);
extern "C" void ForwardFreeToCurrentHeap(void *memory);
extern u32 rtcWork[], micWork[];

// Arrays with a destructor carry their length in front. The original reserved 8 bytes for it, Clang 4: the extra 4
// keep the heap as full as on the DS.
void *operator new[](__SIZE_TYPE__ size) { return AllocBufferFromCurrentHeap(size + 4); }
void operator delete[](void *memory) { ForwardFreeToCurrentHeap(memory); }

extern "C" {

void hw_busy_wait(void);
extern u8 gWordBase[];
s32 OS_UnlockCartridge(u16 lockID);

void __cxa_pure_virtual(void) { hw_panic("pure virtual function called"); }
void msl_abort(void) { hw_panic("abort"); }
s32 Abs(s32 value) { return value < 0 ? -value : value; }
s32 FflushAll(void) { return 0; }
s32 FileFlushBuffer(void *stream, u32 *written) { return 0; }
void msl_exit(int code) { hw_panic("exit(%d)", code); }

void RtcWaitBusy(void) {
    while (*(volatile u32 *) rtcWork == 1) hw_busy_wait();
}
void MicWaitBusy(void) {
    while (*(volatile u32 *) micWork == 1) hw_busy_wait();
}
u32 OS_GetDTCMAddress(void) { return (u32) gWordBase; }
void WaitForResetThenReadCardAndBoot(void) { hw_panic("the game restarts the console"); }

// Lock numbers 0x40 to 0x7f: one bit each in two words, 1 = free.
s32 OS_GetLockID(void) {
    u32 *words = (u32 *) (hw_shared + 0xfb0);
    for (s32 i = 0; i < 2; i++) {
        if (words[i] == 0) continue;
        u32 bit = __builtin_clz(words[i]);
        words[i] &= ~(0x80000000u >> bit);
        return 0x40 + i * 0x20 + bit;
    }
    return -3;
}
void OS_ReleaseLockID(u32 id) {
    u32 *words = (u32 *) (hw_shared + 0xfb0);
    words[(id - 0x40) >> 5] |= 0x80000000u >> (id & 31);
}

s32 OS_UnLockCartridge(u16 lockID) { return OS_UnlockCartridge(lockID); }

// SHA-1 over whole 64-byte blocks.
void DGTi_hash2_arm4_small(u32 *state, const u8 *data, u32 size) {
    for (; (s32) size > 0; size -= 64, data += 64) {
        u32 w[80];
        for (s32 i = 0; i < 16; i++) w[i] = __builtin_bswap32(((const u32 *) data)[i]);
        for (s32 i = 16; i < 80; i++) {
            u32 x = w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16];
            w[i] = x << 1 | x >> 31;
        }
        u32 a = state[0], b = state[1], c = state[2], d = state[3], e = state[4];
        for (s32 i = 0; i < 80; i++) {
            u32 f = i < 20 ? (b & c) | (~b & d) : i < 40 ? b ^ c ^ d : i < 60 ? (b & c) | (b & d) | (c & d) : b ^ c ^ d;
            u32 k = i < 20 ? 0x5a827999 : i < 40 ? 0x6ed9eba1 : i < 60 ? 0x8f1bbcdc : 0xca62c1d6;
            u32 t = (a << 5 | a >> 27) + f + e + k + w[i];
            e = d;
            d = c;
            c = b << 30 | b >> 2;
            b = a;
            a = t;
        }
        state[0] += a;
        state[1] += b;
        state[2] += c;
        state[3] += d;
        state[4] += e;
    }
}

// The register dump of the halt screen. The report goes to the log as well.
void HaltWithStackSnapshot(void) {
    hw_panic("the game stopped itself (HaltWithRegisters)");
}

}  // extern "C"
