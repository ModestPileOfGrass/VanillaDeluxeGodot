#include "hash_digest_and_scan_match.h"
#include "digest_hmac_overlay_hash.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "cache_range_operations.h"

s32 IsScanGameInfoMatch(Unk0207ce20 *a) {
    volatile u16 t[4];
    if (a == 0) {
        return 0;
    }
    if (a->mUnk_3c == 0) {
        return 0;
    }
    MI_CpuCopy8(a->mUnk_50, t, 8);
    DC_StoreRange(t, 8);
    if (a->mUnk_44 == 0 && (t[0] == 0x2348 || t[0] == 0xbd8a)) {
        if (t[3] == 4) {
            return 1;
        }
    }
    return 0;
}

void ComputeHashDigest(void *digest, const void *source, u32 size) {
    DGTHash2Context context;

    DGT_Hash2Reset(&context);
    DGT_Hash2SetSource(&context, source, size);
    DGT_Hash2GetDigest(&context, digest);
}
