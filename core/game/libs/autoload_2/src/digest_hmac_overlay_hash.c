#include "digest_hmac_overlay_hash.h"
#include "autoload_3/touch_panel_state.h"
#include "cpu_clear_copy_fill_bytes.h"

u32 DGT_SetOverlayTableMode(u32 flag) {
    u32 prev;

    prev = DGTi_OverlayTableMode;
    DGTi_OverlayTableMode = flag;
    if (flag != 0) {
        DGTi_Hash2ProcessMessageBlockFunc = DGTi_Hash2ProcessMessageBlock;
    } else {
        DGTi_Hash2ProcessMessageBlockFunc = DGTi_hash2_arm4_small;
    }
    return prev;
}

u32 DGTi_OverlayTableMode;

void DGT_Hash2Reset(DGTHash2Context *ctx) {
    ctx->mWords[0] = 0x67452301u;
    ctx->mWords[1] = 0xefcdab89u;
    ctx->mWords[2] = 0x98badcfeu;
    ctx->mWords[3] = 0x10325476u;
    ctx->mWords[4] = 0xc3d2e1f0u;
    ctx->mBitCountLow = 0x0u;
    ctx->mBitCountHigh = 0x0u;
    ctx->mBufferLen = 0x0u;
}

void (*DGTi_Hash2ProcessMessageBlockFunc)(DGTHash2Context *, u8 *, int) = DGTi_hash2_arm4_small;

void DGT_Hash2SetSource(DGTHash2Context *ctx, const u8 *input, u32 length) {
    u8 *d;
    u32 e;
    u32 f;

    d = ctx->mMessageBlock;
    if (length == 0) {
        return;
    }
    f = ctx->mBitCountLow + (length << 3);
    if (f < ctx->mBitCountLow) {
        ctx->mBitCountHigh++;
    }
    ctx->mBitCountHigh += length >> 29;
    ctx->mBitCountLow = f;
    if (ctx->mBufferLen != 0) {
        if (ctx->mBufferLen + length >= 0x40) {
            e = 0x40 - ctx->mBufferLen;
            MI_CpuCopy8(input, d + ctx->mBufferLen, e);
            length -= e;
            input += e;
            DGTi_Hash2ProcessMessageBlockFunc(ctx, d, 0x40);
            ctx->mBufferLen = 0;
        } else {
            MI_CpuCopy8(input, d + ctx->mBufferLen, length);
            ctx->mBufferLen += length;
            return;
        }
    }
    if (length >= 0x40) {
        e = length & ~0x3f;
        length -= e;
        if (((u32) input & 3) == 0) {
            DGTi_Hash2ProcessMessageBlockFunc(ctx, (u8 *) input, e);
            input += e;
        } else {
            do {
                MI_CpuCopy8(input, d, 0x40);
                input += 0x40;
                DGTi_Hash2ProcessMessageBlockFunc(ctx, d, 0x40);
                e -= 0x40;
            } while ((s32) e > 0);
        }
    }
    ctx->mBufferLen = length;
    if (length != 0) {
        MI_CpuCopy8(input, d, length);
    }
}

void DGT_Hash2GetDigest(DGTHash2Context *ctx, u8 *digest, ...) {
    u32 *c;
    u8 *d;
    s32 e;
    s32 f;
    u32 g;

    c = (u32 *) ctx->mMessageBlock;
    e = ctx->mBufferLen;
    f = e >> 2;
    if ((e & 3) == 0) {
        c[f] = 0;
    }
    d = ctx->mMessageBlock;
    d[e] = 0x80;
    e++;
    while ((e & 3) != 0) {
        d[e] = 0;
        e++;
    }
    f++;
    if (ctx->mBufferLen >= 0x38) {
        for (; f < 16; f++) {
            c[f] = 0;
        }
        DGTi_Hash2ProcessMessageBlockFunc(ctx, (u8 *) c, 0x40);
        f = 0;
    }
    for (; f < 14; f++) {
        c[f] = 0;
    }
    g = ctx->mBitCountLow;
    d[63] = g;
    d[62] = g >> 8;
    d[61] = g >> 16;
    d[60] = g >> 24;
    g = ctx->mBitCountHigh;
    d[59] = g;
    d[58] = g >> 8;
    d[57] = g >> 16;
    d[56] = g >> 24;
    DGTi_Hash2ProcessMessageBlockFunc(ctx, (u8 *) c, 0x40);
    g = ctx->mWords[0];
    digest[0] = g >> 24;
    digest[1] = g >> 16;
    digest[2] = g >> 8;
    digest[3] = g;
    g = ctx->mWords[1];
    digest[4] = g >> 24;
    digest[5] = g >> 16;
    digest[6] = g >> 8;
    digest[7] = g;
    g = ctx->mWords[2];
    digest[8] = g >> 24;
    digest[9] = g >> 16;
    digest[10] = g >> 8;
    digest[11] = g;
    g = ctx->mWords[3];
    digest[12] = g >> 24;
    digest[13] = g >> 16;
    digest[14] = g >> 8;
    digest[15] = g;
    g = ctx->mWords[4];
    digest[16] = g >> 24;
    digest[17] = g >> 16;
    digest[18] = g >> 8;
    digest[19] = g;
    ctx->mBufferLen = 0;
    MIi_CpuClear32(0, &ctx, 4);
}

void DGTi_Hash2ProcessMessageBlock(DGTHash2Context *ctx, u8 *source, int length) {
    u32 saved18;
    u32 saved38;
    u32 *words;
    int blockIndex;
    int blocks;

    blocks = length / 64;
    for (blockIndex = 0; blockIndex < blocks; blockIndex++) {
        words = (u32 *) source;
        saved18 = words[6];
        saved38 = words[14];
        words[6] = 0;
        words[14] = 0;
        DGTi_hash2_arm4_small(ctx, source, 0x40);
        words[6] = saved18;
        words[14] = saved38;
        source += 0x40;
    }
}

// HMAC-SHA-1 of bin with key, written to digest; a key longer than 64 bytes is hashed down first. Does nothing if
// digest, bin or key is NULL or binLen or keyLen is 0.
void DGT_Hash2CalcHmac(u8 *digest, const u8 *binPtr, u32 binLen, const u8 *keyPtr, s32 keyLen) {
    u8 innerKeyBlock[0x40];
    u8 outerKeyBlock[0x40];
    u8 tempDigest[0x14];
    DGTHash2Context ctx;
    u8 *tempDigestPtr;
    s32 keyIndex;

    tempDigestPtr = tempDigest;
    if (digest == 0 || binPtr == 0 || binLen == 0 || keyPtr == 0 || keyLen == 0) {
        return;
    }
    if (keyLen > 0x40) {
        DGT_Hash2Reset(&ctx);
        DGT_Hash2SetSource(&ctx, keyPtr, keyLen);
        DGT_Hash2GetDigest(&ctx, tempDigestPtr);
        keyPtr = tempDigestPtr;
        keyLen = 0x14;
    }
    for (keyIndex = 0; keyIndex < keyLen; keyIndex++) {
        innerKeyBlock[keyIndex] = *keyPtr ^ 0x36;
        outerKeyBlock[keyIndex] = *keyPtr++ ^ 0x5c;
    }
    for (; keyIndex < 0x40; keyIndex++) {
        innerKeyBlock[keyIndex] = 0x36;
        outerKeyBlock[keyIndex] = 0x5c;
    }
    DGT_Hash2Reset(&ctx);
    DGT_Hash2SetSource(&ctx, innerKeyBlock, 0x40);
    DGT_Hash2SetSource(&ctx, binPtr, binLen);
    DGT_Hash2GetDigest(&ctx, tempDigestPtr);
    DGT_Hash2Reset(&ctx);
    DGT_Hash2SetSource(&ctx, outerKeyBlock, 0x40);
    DGT_Hash2SetSource(&ctx, tempDigestPtr, 0x14);
    DGT_Hash2GetDigest(&ctx, digest);
}
