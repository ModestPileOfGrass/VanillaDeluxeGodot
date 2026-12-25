// Vector code for the inside of polygons and for the last step of a line, at scale 2 and up (positions are not on
// the DS grid there, so float is precise enough). Included once per vector width VW (4 = SSE2, 8 = AVX2).
// Every value here has the same meaning as in do_pixel in gfx3d_raster.inl; the two must stay in step.

namespace VNAME {

typedef s32 VI __attribute__((vector_size(VW * 4), aligned(4)));
typedef float VF __attribute__((vector_size(VW * 4), aligned(4)));
#define VFN static inline __attribute__((always_inline))

VFN VI vi(s32 a) { return (VI) {} + a; }
VFN VF vf(float a) { return (VF) {} + a; }
VFN VI load(const u32 *p) { return *(const VI *) p; }
VFN void store(u32 *p, VI v) { *(VI *) p = v; }
VFN VI pick(VI m, VI a, VI b) { return (m & a) | (~m & b); }
VFN VI toi(VF a) { return __builtin_convertvector(a, VI); }  // toward zero
VFN VI shr(VI a, int n) { return (VI) ((a >> n) & (s32) (0xffffffffu >> n)); }
VFN VI floori(VF a) {
    VI i = toi(a);
    return i + (VI) (a < __builtin_convertvector(i, VF));
}
#if VW == 8
VFN int bits(VI m) { return __builtin_ia32_movmskps256((__attribute__((vector_size(32))) float) m); }
VFN VI gather(const u32 *t, VI i) {
    typedef int V __attribute__((vector_size(32)));
    return (VI) __builtin_ia32_gatherd_d256((V) {}, (const int *) t, (V) i, (V) {} - 1, 4);
}
const VI LANE = {0, 1, 2, 3, 4, 5, 6, 7};
#else
#ifdef __wasm__
VFN int bits(VI m) { return __builtin_wasm_bitmask_i32x4((__attribute__((vector_size(16))) int) m); }
#else
VFN int bits(VI m) { return __builtin_ia32_movmskps((__attribute__((vector_size(16))) float) m); }
#endif
VFN VI gather(const u32 *t, VI i) { return (VI) {(s32) t[i[0]], (s32) t[i[1]], (s32) t[i[2]], (s32) t[i[3]]}; }
const VI LANE = {0, 1, 2, 3};
#endif
// Products below 2^16: one 16 bit multiply per lane
VFN VI mul16(VI a, VI b) {
    typedef u16 V __attribute__((vector_size(VW * 4), aligned(4)));
    return (VI) ((V) a * (V) b);
}

VFN VI wrap(VI v, int size, u32 mode) {
    if (!(mode & 1)) {
        v = v & ~(v >> 31);
        VI m = v > size - 1;
        return pick(m, vi(size - 1), v);
    }
    if (mode & 2) v = v ^ (VI) ((v & size) != 0);
    return v & (size - 1);
}

// PERSP: the w values at the two ends differ. PLAIN: opaque white polygon with a texture, so the texel is the colour.
// SOFT: some pixels may be translucent.
template <bool PERSP, bool PLAIN, bool SOFT> void inside_t(const VSpan &s, int xa, int xb) {
    const VF lane = __builtin_convertvector(LANE, VF);
    const VF wl = vf(s.wl), wr = vf(s.wr), inv = vf(s.inv), len = vf(s.len);
    VI fr = vi(s.flat[0]), fg = vi(s.flat[1]), fb = vi(s.flat[2]);
    const u32 mode = PLAIN ? 0 : s.mode;
    for (int x = xa; x < xb; x += VW) {
        const VI live = LANE < xb - x;
        const VF dx = vf((float) x - s.x0) + lane;
        VF lin = dx * inv, f = lin;
        if (PERSP) {
            VF a = dx * wl;
            f = a / (a + (len - dx) * wr);
        }
        const VI z = toi(vf(s.zl) + vf(s.zd) * (s.wbuffer ? f : lin));
        const VI dz = load(s.dep + x), da = load(s.att + x);
        VI pass;
        switch (s.depth_mode) {
            case DEPTH_LESS: pass = z < dz; break;
            case DEPTH_LESS_FRONT: pass = (z < dz) | ((z == dz) & ((da & 0x400010) == 0x10)); break;
            case DEPTH_EQUAL_Z: pass = (dz - z >= -0x200) & (dz - z <= 0x200); break;
            default: pass = (dz - z >= -0xff) & (dz - z <= 0xff); break;
        }
        // Edge pixels have a second pixel below them: leave those to the plain code when it matters
        VI slow = vi(0);
        if (s.aa) {
            slow = live & ((da & 15) != 0);
            if (!SOFT) slow &= ~pass;
        }
        pass &= live & ~slow;
        VI texel = vi(0), a = vi(s.alpha);
        if (bits(pass) && (PLAIN || s.tex)) {
            VF k = f * 0.0625f;
            VI u = wrap(floori(vf(s.al[3] * 0.0625f) + vf(s.ad[3]) * k), s.tw, s.wrap_s);
            VI v = wrap(floori(vf(s.al[4] * 0.0625f) + vf(s.ad[4]) * k), s.th, s.wrap_t);
            texel = gather(s.tex, (v << s.tw_shift) + u);
            if (PLAIN) a = shr(texel, 24);
            else if (!(mode & 1)) a = (mul16(shr(texel, 24) + 1, vi(s.alpha + 1)) - 1) >> 5;
        }
        pass &= a > s.alpha_ref;
        if (bits(pass)) {
            VI r = fr, gg = fg, b = fb, color;
            const VI tr = texel & 63, tg = (texel >> 8) & 63, tb = (texel >> 16) & 63;
            if (PLAIN) {
                color = texel;
                r = tr;
                gg = tg;
                b = tb;
            } else {
                if (!s.flat_color) {
                    VF k = f * 0.125f;
                    r = toi(vf(s.al[0] * 0.125f) + vf(s.ad[0]) * k);
                    gg = toi(vf(s.al[1] * 0.125f) + vf(s.ad[1]) * k);
                    b = toi(vf(s.al[2] * 0.125f) + vf(s.ad[2]) * k);
                }
                VI toon = vi(0);
                if (mode == 2) {
                    toon = gather(s.toon, r >> 1);
                    if (s.highlight) {
                        gg = b = r;
                    } else {
                        r = toon & 63;
                        gg = (toon >> 8) & 63;
                        b = (toon >> 16) & 63;
                    }
                }
                if (s.tex && (mode & 1)) {
                    const VI ta = shr(texel, 24), all = ta == 31, none = ta == 0, na = 31 - ta;
                    r = pick(all, tr, pick(none, r, (mul16(tr, ta) + mul16(r, na)) >> 5));
                    gg = pick(all, tg, pick(none, gg, (mul16(tg, ta) + mul16(gg, na)) >> 5));
                    b = pick(all, tb, pick(none, b, (mul16(tb, ta) + mul16(b, na)) >> 5));
                } else if (s.tex) {
                    r = (mul16(tr + 1, r + 1) - 1) >> 6;
                    gg = (mul16(tg + 1, gg + 1) - 1) >> 6;
                    b = (mul16(tb + 1, b + 1) - 1) >> 6;
                }
                if (mode == 2 && s.highlight) {
                    r += toon & 63;
                    gg += (toon >> 8) & 63;
                    b += (toon >> 16) & 63;
                    r = pick(r > 63, vi(63), r);
                    gg = pick(gg > 63, vi(63), gg);
                    b = pick(b > 63, vi(63), b);
                }
                color = r | (gg << 8) | (b << 16) | (a << 24);
            }
            const VI dc = load(s.col + x);
            VI solid = pass;
            VI attr = vi((s32) s.attr);
            VI put_z = pass;
            if (SOFT) {
                solid = pass & (a == 31);
                VI soft = pass & ~solid & ((da & 0x7f0000) != (s32) s.soft_id);
                pass = solid | soft;
                if (bits(soft)) {
                    VI sa = shr(dc, 24), empty = sa == 0;
                    VI m = pick(a > sa, a, sa), sr = r, sg = gg, sb = b;
                    if (s.blend_on) {
                        VI p1 = a + 1, p2 = 31 - a;
                        sr = (mul16(r, p1) + mul16(dc & 63, p2)) >> 5;
                        sg = (mul16(gg, p1) + mul16((dc >> 8) & 63, p2)) >> 5;
                        sb = (mul16(b, p1) + mul16((dc >> 16) & 63, p2)) >> 5;
                    }
                    VI mixed = sr | (sg << 8) | (sb << 16) | (m << 24);
                    color = pick(soft & ~empty, mixed, color);
                    VI at = (s32) s.soft_id | (da & (s32) (0xff001f0fu | (s.attr & 0x8000))) | (s32) (s.attr & 0x10);
                    attr = pick(soft, at, attr);
                }
                put_z = s.soft_depth ? pass : solid;
            }
            store(s.col + x, pick(pass, color, dc));
            store(s.att + x, pick(pass, attr, da));
            store(s.dep + x, pick(put_z, z, dz));
        }
        for (int m = bits(slow); m; m &= m - 1) s.slow(s.self, x + __builtin_ctz((u32) m));
    }
}

static void inside(const VSpan &s, int xa, int xb) {
    static void (*const F[8])(const VSpan &, int, int) = {
        inside_t<0, 0, 0>, inside_t<1, 0, 0>, inside_t<0, 1, 0>, inside_t<1, 1, 0>,
        inside_t<0, 0, 1>, inside_t<1, 0, 1>, inside_t<0, 1, 1>, inside_t<1, 1, 1>,
    };
    const bool plain = s.tex && s.mode == 0 && s.alpha == 31 && s.flat_color && s.flat[0] == 63 && s.flat[1] == 63 && s.flat[2] == 63;
    F[s.persp | plain << 1 | s.may_blend << 2](s, xa, xb);
}

// 6 bit colour and 5 bit alpha to bytes. Returns after n pixels (rounded up to VW).
static void to_bytes(const u32 *in, u32 *out, int n) {
    int x = 0;
    for (; x + VW <= n; x += VW) {
        VI v = load(in + x), c = v & 0x3f3f3f, a = shr(v, 24);
        store(out + x, (c << 2) | ((c >> 4) & 0x030303) | (((a << 3) | (a >> 2)) << 24));
    }
    for (; x < n; x++) out[x] = to_byte(in[x]);
}

static void fill(u32 *p, u32 v, int n) {
    for (int x = 0; x < n; x += VW) store(p + x, vi((s32) v));  // lines have room behind the end
}

#undef VFN
}  // namespace VNAME
