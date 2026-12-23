// The memory blocks of hw.h, the SDK's copy, fill and unpack functions, DMA, and the divider and square root units.
#include "platform.h"
#include "types.h"
#include "registers.h"

extern "C" {

alignas(64) uint8_t hw_io[0x2000];
alignas(64) uint8_t hw_pal[0x800];
alignas(64) uint8_t hw_vram[0x8a4000];
alignas(64) uint8_t hw_oam[0x800];
alignas(64) uint8_t hw_shared[0x1000];
alignas(64) uint8_t hw_low_memory[0x8040];
const uint8_t *hw_rom;
uint32_t hw_rom_size;

void *memcpy(void *dst, const void *src, __SIZE_TYPE__ size);
void *memset(void *dst, int value, __SIZE_TYPE__ size);

void hw_rom_read(uint32_t offset, void *dst, uint32_t size) {
    if (offset > hw_rom_size || size > hw_rom_size - offset) {
        hw_log("ROM read outside the file: 0x%x + 0x%x", offset, size);
        memset(dst, 0, size);
        return;
    }
    memcpy(dst, hw_rom + offset, size);
}

// ---------------------------------------------------------------- 3D command ports as a copy target
static BOOL is_g3_port(const volatile void *p) {
    return (u32) p >= (u32) hw_io + 0x400 && (u32) p < (u32) hw_io + 0x600;
}
static u32 port_offset(const volatile void *p) { return (u32) p - (u32) hw_io; }

// ---------------------------------------------------------------- copy and fill
// Word loops from low to high addresses, like the original: overlapping blocks behave the same.
void MIi_CpuClear32(u32 data, void *destp, u32 size) {
    u32 *d = (u32 *) destp;
    for (s32 left = (s32) size; left > 0; left -= 4) *d++ = data;
}
void OSi_CpuClear32(u32 data, void *destp, u32 size) { MIi_CpuClear32(data, destp, size); }
void INITi_CpuClear32(u32 data, void *destp, u32 size) { MIi_CpuClear32(data, destp, size); }
void MIi_CpuClearFast(u32 data, void *destp, u32 size) { MIi_CpuClear32(data, destp, size); }

void MIi_CpuCopy32(const void *srcp, void *destp, u32 size) {
    const u32 *s = (const u32 *) srcp;
    u32 *d = (u32 *) destp;
    for (s32 left = (s32) size; left > 0; left -= 4) *d++ = *s++;
}

void MIi_CpuCopyFast(const void *srcp, void *destp, u32 size) {
    const u32 *s = (const u32 *) srcp;
    u32 *d = (u32 *) destp;
    s32 left = (s32) size;
    for (; left >= 32; left -= 32) {  // eight words are read before they are written
        u32 a = s[0], b = s[1], c = s[2], e = s[3], f = s[4], g = s[5], h = s[6], i = s[7];
        d[0] = a, d[1] = b, d[2] = c, d[3] = e, d[4] = f, d[5] = g, d[6] = h, d[7] = i;
        s += 8;
        d += 8;
    }
    for (; left > 0; left -= 4) *d++ = *s++;
}

void MIi_CpuSend32(const void *srcp, vu32 *destp, u32 size) {
    if (is_g3_port(destp)) {
        hw_g3_write_block(port_offset(destp), srcp, size >> 2);
        return;
    }
    const u32 *s = (const u32 *) srcp;
    for (s32 left = (s32) size; left > 0; left -= 4) *destp = *s++;
}

static void copy_words(const void *src, void *dst, u32 words) {
    if (is_g3_port(dst)) {
        hw_g3_write_block(port_offset(dst), src, words);
        return;
    }
    const u32 *s = (const u32 *) src;
    u32 *d = (u32 *) dst;
    while (words--) *d++ = *s++;
}
void MI_Copy32B(const void *src, void *dst) { copy_words(src, dst, 8); }
void MI_Copy36B(const void *src, void *dst) { copy_words(src, dst, 9); }
void MI_Copy48B(const void *src, void *dst) { copy_words(src, dst, 12); }
void MI_Copy64B(const void *src, void *dst) { copy_words(src, dst, 16); }
void MI_Zero36B(void *dst) { MIi_CpuClear32(0, dst, 36); }
void GX_SendFifo48B(const void *src, void *dst) { copy_words(src, dst, 12); }
void GXi_NopClearFifo128_(void *dst) {
    static const u32 zeros[128] = {0};
    hw_g3_write_block(port_offset(dst), zeros, 128);
}

void MI_CpuFill8(void *dstp, u32 value, u32 size) {
    u8 *d = (u8 *) dstp;
    while (size--) *d++ = (u8) value;
}
void MI_CpuCopy8(const void *srcp, void *dstp, u32 size) {
    const u8 *s = (const u8 *) srcp;
    u8 *d = (u8 *) dstp;
    if (d <= s || d >= s + size) {
        memcpy(d, s, size);
        return;
    }
    while (size--) *d++ = *s++;
}

void FillWordPairs(u32 first, u32 second, void *dst, u32 size) {
    u32 *d = (u32 *) dst;
    for (s32 left = (s32) size; left > 0; left -= 8) {
        *d++ = first;
        *d++ = second;
    }
}

u32 MI_SwapWord(u32 value, volatile u32 *address) {
    u32 old = *address;
    *address = value;
    return old;
}

u32 OsCountZeroBits(u32 value) { return value ? __builtin_clz(value) : 32; }

// ---------------------------------------------------------------- LZ77
void MI_UncompressLZ8(const void *srcp, void *dstp) {
    const u8 *s = (const u8 *) srcp;
    u8 *d = (u8 *) dstp;
    s32 left = *(const u32 *) s >> 8;
    s += 4;
    while (left > 0) {
        u32 flags = *s++;
        for (s32 i = 0; i < 8 && left > 0; i++, flags <<= 1) {
            if ((flags & 0x80) == 0) {
                *d++ = *s++;
                left--;
                continue;
            }
            s32 length = 3 + (s[0] >> 4);
            u32 distance = ((s[0] & 15) << 8 | s[1]) + 1;
            s += 2;
            left -= length;
            for (; length > 0; length--, d++) *d = d[-(s32) distance];
        }
    }
}
// The original writes whole halfwords because video memory has no byte writes. The result is the same.
void UncompressToHalfwords(const void *src, void *dst) { MI_UncompressLZ8(src, dst); }
void SVC_UncompressLZ8(const void *src, void *dst) { MI_UncompressLZ8(src, dst); }

// One chunk of a stream. State: output pointer, bytes to write, flags, flag bits left, a match's first byte, 1 when
// only that first byte was read.
struct LzStream {
    u8 *mDest;
    s32 mLeft;
    u8 mPad[3];
    u8 mFlags, mFlagBits, mFirst, mHalfRead;
};
s32 MI_ReadUncompLZ8(LzStream *c, const u8 *s, u32 size) {
    u8 *d = c->mDest;
    s32 left = c->mLeft;
    u32 flags = c->mFlags, bits = c->mFlagBits, first = c->mFirst, half = c->mHalfRead;
    while (left > 0) {
        if (bits == 0) {
            if (size == 0) break;
            flags = *s++;
            bits = 8;
            size--;
            continue;
        }
        if (size == 0) break;
        if ((flags & 0x80) == 0) {
            *d++ = *s++;
            left--;
            size--;
        } else {
            if (half == 0) {
                first = *s++;
                half = 1;
                size--;
            }
            if (size == 0) break;
            u32 distance = ((first & 15) << 8 | *s++) + 1;
            half = 0;
            size--;
            s32 length = 3 + (first >> 4);
            for (; length > 0; length--, d++, left--) *d = d[-(s32) distance];
            first = 0;
        }
        if (left == 0) break;
        flags <<= 1;
        bits--;
    }
    c->mDest = d;
    c->mLeft = left;
    c->mFlags = (u8) flags;
    c->mFlagBits = (u8) bits;
    c->mFirst = (u8) first;
    c->mHalfRead = (u8) half;
    return left;
}

// Unpacks a program module in place, from its end to its start.
void MIi_UncompressBackward(u8 *end) {
    if (end == NULL) return;
    u32 lengths = *(u32 *) (end - 8);
    u8 *d = end + *(u32 *) (end - 4);
    const u8 *s = end - (lengths >> 24), *start = end - (lengths & 0xffffff);
    while (s > start) {
        u32 flags = *--s;
        for (s32 i = 0; i < 8 && s > start; i++, flags <<= 1) {
            if ((flags & 0x80) == 0) {
                *--d = *--s;
                continue;
            }
            u32 high = *--s, low = *--s;
            u32 distance = ((high << 8 | low) & 0xfff) + 3;
            for (s32 length = (high >> 4) + 3; length > 0; length--) {
                --d;
                *d = d[distance];
            }
        }
    }
}

// ---------------------------------------------------------------- DMA
// A transfer that starts at once is finished before the function returns. Transfers for the horizontal and vertical
// blank stay armed in the registers and run from hw_step.
static struct {
    u32 mSrc, mDst;
} sDma[4];
static vu32 *dma_regs(u32 channel) { return (vu32 *) HW_IO(0x040000b0 + channel * 12); }

static void dma_run(u32 ch) {
    vu32 *r = dma_regs(ch);
    u32 control = r[2], count = control & 0x1fffff, unit = (control >> 26 & 1) ? 4 : 2;
    if (count == 0) count = 0x200000;
    u32 src = sDma[ch].mSrc & ~(unit - 1), dst = sDma[ch].mDst & ~(unit - 1);
    u32 dstMode = control >> 21 & 3, srcMode = control >> 23 & 3;
    s32 srcStep = srcMode == 0 ? (s32) unit : srcMode == 1 ? -(s32) unit : 0;
    s32 dstStep = (dstMode & 1) == 0 ? (dstMode == 0 ? (s32) unit : 0) : dstMode == 1 ? -(s32) unit : (s32) unit;
    if (is_g3_port((void *) dst)) {
        if (srcStep == 4) {
            hw_g3_write_block(port_offset((void *) dst), (const void *) src, count);
        } else {
            for (u32 i = 0; i < count; i++) hw_g3_write(port_offset((void *) dst), *(u32 *) (src + srcStep * i));
        }
        src += srcStep * count;
    } else if (srcStep == (s32) unit && dstStep == (s32) unit && (dst + count * unit <= src || dst >= src + count * unit)) {
        memcpy((void *) dst, (const void *) src, count * unit);
        src += count * unit;
        dst += count * unit;
    } else {
        for (u32 i = 0; i < count; i++, src += srcStep, dst += dstStep) {
            if (unit == 4) *(vu32 *) dst = *(vu32 *) src;
            else *(vu16 *) dst = *(vu16 *) src;
        }
    }
    sDma[ch].mSrc = src;
    sDma[ch].mDst = dstMode == 3 ? r[1] : dst;
    u32 timing = control >> 27 & 7;
    if ((control >> 25 & 1) == 0 || timing == 0) r[2] = control & 0x7fffffff;
    if (control >> 30 & 1) irq_raise(0x100 << ch);
}

static void dma_start(u32 ch, u32 src, u32 dst, u32 control) {
    vu32 *r = dma_regs(ch);
    r[0] = src;
    r[1] = dst;
    r[2] = control;
    sDma[ch].mSrc = src;
    sDma[ch].mDst = dst;
    if ((control & 0x80000000) == 0) return;
    u32 timing = control >> 27 & 7;
    if (timing == 1 || timing == 2) return;
    dma_run(ch);
    irq_poll();
}

static void dma_on(u32 timing) {
    for (u32 ch = 0; ch < 4; ch++) {
        u32 control = dma_regs(ch)[2];
        if ((control & 0x80000000) != 0 && (control >> 27 & 7) == timing) dma_run(ch);
    }
}
void dma_on_hblank(void) { dma_on(2); }
void dma_on_vblank(void) { dma_on(1); }
void dma_reset(void) { __builtin_memset(sDma, 0, sizeof sDma); }

void StartDmaTransfer(u32 ch, const void *src, u32 dst, u32 control) { dma_start(ch, (u32) src, dst, control); }
void StartDmaTransferWithoutIrqDisable(u32 ch, u32 src, u32 dst, u32 control) { dma_start(ch, src, dst, control); }
void StartDmaTransferAndChannel0Dummy(u32 ch, u32 src, u32 dst, u32 control) { dma_start(ch, src, dst, control); }
void StartDmaTransferAndChannel0DummyWithoutIrqDisable(u32 ch, u32 src, u32 dst, u32 control) {
    dma_start(ch, src, dst, control);
}

// ---------------------------------------------------------------- system calls that copy
void SVC_CpuSet(const void *src, void *dst, u32 control) {
    u32 count = control & 0x1fffff;
    if (control >> 26 & 1) {
        const u32 *s = (const u32 *) src;
        for (u32 *d = (u32 *) dst; count--;) {
            *d++ = *s;
            if ((control >> 24 & 1) == 0) s++;
        }
    } else {
        const u16 *s = (const u16 *) src;
        for (u16 *d = (u16 *) dst; count--;) {
            *d++ = *s;
            if ((control >> 24 & 1) == 0) s++;
        }
    }
}
void SVC_CpuSetFast(const void *src, void *dst, u32 control) { SVC_CpuSet(src, dst, (control & 0x1ffffff) | 1 << 26); }
s32 SVC_Div(s32 a, s32 b) { return a / b; }
s32 SVC_DivRem(s32 a, s32 b) { return a % b; }
u16 SVC_Sqrt(u32 value) {
    u32 root = 0;
    for (u32 bit = 0x8000; bit; bit >>= 1)
        if ((root | bit) * (root | bit) <= value) root |= bit;
    return (u16) root;
}
// CRC-16 with the reversed polynomial 0xa001
u16 SVC_GetCRC16(u32 crc, const void *data, u32 size) {
    const u8 *p = (const u8 *) data;
    crc &= 0xffff;
    for (; size; size--) {
        crc ^= *p++;
        for (s32 i = 0; i < 8; i++) crc = crc & 1 ? crc >> 1 ^ 0xa001 : crc >> 1;
    }
    return (u16) crc;
}
s32 SVC_IsMmemExpanded(void) { return 0; }

// ---------------------------------------------------------------- caches and memory protection: nothing to do
void DC_InvalidateRange(const void *start, u32 size) {}
void DC_StoreRange(const void *start, u32 size) {}
void DC_FlushRange(const void *start, u32 size) {}
void DC_FlushAll(void) {}
void DC_StoreAll(void) {}
void DC_WaitWriteBufferEmpty(void) {}
void IC_InvalidateAll(void) {}
void IC_InvalidateRange(const void *start, u32 size) {}
void InvalidateEntireDataCache(void) {}
void OS_EnableProtectionUnit(void) {}
void OS_DisableProtectionUnit(void) {}
void OS_SetProtectionRegion1(u32 value) {}
void OS_SetProtectionRegion2(u32 value) {}

}  // extern "C"

// ---------------------------------------------------------------- divider and square root units
// Results as described in GBATEK, "DS Maths". 64-bit values are used on the 64-bit registers as the mode says.
static void divide(s64 *quotient, s64 *remainder) {
    u32 mode = reg_CP_DIVCNT & 3;
    s64 numer = mode == 0 ? (s64) (s32) reg_CP_DIV_NUMER_L : (s64) reg_CP_DIV_NUMER;
    s64 denom = mode == 2 ? (s64) reg_CP_DIV_DENOM : (s64) (s32) reg_CP_DIV_DENOM;
    if (denom == 0) {
        *quotient = numer < 0 ? 1 : -1;
        *remainder = numer;
        if (mode == 0) *quotient ^= (s64) 0xffffffff00000000LL;  // the high word has the wrong sign
        return;
    }
    if (denom == -1 && numer == (mode == 0 ? (s64) (s32) 0x80000000 : (s64) 0x8000000000000000LL)) {
        *quotient = mode == 0 ? 0x80000000LL : numer;
        *remainder = 0;
        return;
    }
    *quotient = numer / denom;
    *remainder = numer % denom;
}

u64 hw_div_quotient(void) {
    s64 q, r;
    divide(&q, &r);
    return q;
}

u64 hw_div_remainder(void) {
    s64 q, r;
    divide(&q, &r);
    return r;
}

u32 hw_sqrt_root(void) {
    u64 value = (reg_CP_SQRTCNT & 1) ? reg_CP_SQRT_PARAM : (u32) reg_CP_SQRT_PARAM;
    u64 root = 0, bit = 1ULL << 62;
    while (bit > value) bit >>= 2;
    for (; bit; bit >>= 2) {
        if (value >= root + bit) {
            value -= root + bit;
            root = (root >> 1) + bit;
        } else {
            root >>= 1;
        }
    }
    return (u32) root;
}
