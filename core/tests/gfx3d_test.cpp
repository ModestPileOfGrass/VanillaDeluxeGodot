// Tests for core/hw/gfx3d.cpp, without the game.
//
//   gfx3d_test                     built-in scenes and register checks
//   gfx3d_test <fixture>...        replays recorded frames and compares geometry and picture
//   gfx3d_test --bench <fixture>   time per picture at scale 1, 2, 4, 8
//   gfx3d_test --blend <fixture>   moves the camera by 8 pixels and checks the picture half way
//   gfx3d_test --paths <fixture>   compares the vector code with the plain code, and the scaled path with the exact one
//   --out <folder>                 writes pictures (.bmp), also of the differences
//   --view <scale> <extra> <blend> picture settings for --out
//
// A fixture folder has gx_prologue.bin and gx_cmds.bin (words: command | parameter count << 8, then parameters),
// gx_tex.bin and gx_texpal.bin (texture memory as mapped), gx_io.bin (registers), gx_picture.bin (256 x 192 words:
// 6 bit r, g << 8, b << 16, 5 bit alpha << 24), gx_polys.bin (screen vertices of every polygon) and meta.txt.
#include "hw.h"
#include "gfx3d.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
static double now_ms() {
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double) c.QuadPart * 1000.0 / (double) f.QuadPart;
}
#else
#include <time.h>
static double now_ms() {
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double) t.tv_sec * 1000.0 + (double) t.tv_nsec / 1e6;
}
#endif

extern "C" {
uint8_t hw_io[0x2000];
uint8_t hw_pal[0x800];
uint8_t hw_vram[0x8a4000];
uint8_t hw_oam[0x800];
uint8_t hw_shared[0x1000];
int gfx3d_debug_polygons(int32_t *out, int max_words);  // see gfx3d_raster.inl
void gfx3d_debug_vector_width(int width);
}

typedef std::vector<uint32_t> Words;
typedef std::vector<uint8_t> Bytes;

static int g_failed, g_checks;
static std::string g_out;
static gfx3d_view g_view = {0, 0, 1, 0};

static void check(bool ok, const char *what) {
    g_checks++;
    if (ok) return;
    g_failed++;
    printf("FAILED: %s\n", what);
}

static uint32_t rd32(uint32_t o) { uint32_t v; memcpy(&v, hw_io + (o & 0x1fff), 4); return v; }
static void wr32(uint32_t o, uint32_t v) { memcpy(hw_io + o, &v, 4); }
static void wr16(uint32_t o, uint16_t v) { memcpy(hw_io + o, &v, 2); }
static void send(uint32_t c, const uint32_t *p, int n) {
    if (!n) hw_g3_write(0x400 + c * 4, 0);
    for (int i = 0; i < n; i++) hw_g3_write(0x400 + c * 4, p[i]);
}
template <typename... A> static void cmd(uint32_t c, A... a) {
    const uint32_t p[] = {(uint32_t) a..., 0};
    send(c, p, (int) sizeof...(a));
}

static void bmp(const std::string &path, const uint32_t *px, int w, int h) {
    FILE *f = fopen(path.c_str(), "wb");
    if (!f) return;
    uint8_t head[54] = {'B', 'M'};
    auto put = [&](int at, uint32_t v) { memcpy(head + at, &v, 4); };
    put(2, 54 + (uint32_t) (w * h * 4));
    put(10, 54);
    put(14, 40);
    put(18, (uint32_t) w);
    put(22, (uint32_t) -h);
    put(26, 1 | 32 << 16);
    fwrite(head, 1, 54, f);
    Words row((size_t) w);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {  // over grey, so that transparent parts can be seen
            uint32_t p = px[y * w + x], a = p >> 24, q = 0;
            for (int i = 0; i < 24; i += 8) q |= ((p >> i & 255) * a + 0x50 * (255 - a)) / 255 << (16 - i);
            row[(size_t) x] = q | 0xff000000;
        }
        fwrite(row.data(), 4, (size_t) w, f);
    }
    fclose(f);
}

static uint32_t to_ds(uint32_t v) { return (v >> 2 & 0x3f3f3f) | v >> 27 << 24; }

// ---------------------------------------------------------------- fixtures
static bool load(const std::string &path, Bytes &out) {
    FILE *f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    out.resize((size_t) ftell(f));
    fseek(f, 0, SEEK_SET);
    size_t n = fread(out.data(), 1, out.size(), f);
    fclose(f);
    return n == out.size();
}

static uint32_t meta_value(const Bytes &b, const char *key) {
    std::string t(b.begin(), b.end());
    size_t at = t.find(key);
    return at == std::string::npos ? 0 : (uint32_t) strtoul(t.c_str() + at + strlen(key), nullptr, 10);
}

static int g_shift;  // moves the picture of a replay to the right by this many pixels
static void replay(const Bytes &b) {
    const uint32_t *w = (const uint32_t *) b.data();
    uint32_t mode = 0;
    for (size_t i = 0, n = b.size() / 4; i < n;) {
        uint32_t c = w[i] & 0xff, k = w[i] >> 8;
        if (c == 0x10) mode = w[i + 1] & 3;
        if (c == 0x16 && mode == 0 && g_shift) {
            int32_t m[16];
            memcpy(m, w + i + 1, 64);
            for (int r = 0; r < 4; r++) m[r * 4] += m[r * 4 + 3] * g_shift / 128;
            send(c, (const uint32_t *) m, 16);
        } else {
            send(c, w + i + 1, (int) k);
        }
        i += 1 + k;
    }
}

struct Fixture { Bytes pro, cmds, tex, pal, io, pic, polys, meta; };

static bool read_fixture(const std::string &dir, Fixture &f) {
    return load(dir + "/gx_prologue.bin", f.pro) && load(dir + "/gx_cmds.bin", f.cmds) && load(dir + "/gx_tex.bin", f.tex) &&
           load(dir + "/gx_texpal.bin", f.pal) && load(dir + "/gx_io.bin", f.io) && load(dir + "/gx_picture.bin", f.pic) &&
           load(dir + "/gx_polys.bin", f.polys) && load(dir + "/meta.txt", f.meta);
}

static void show_fixture(const Fixture &f) {
    memset(hw_io, 0, sizeof hw_io);
    gfx3d_reset();
    // texture slots in banks A..D, palettes in E, F, G
    memcpy(hw_vram + 0x800000, f.tex.data(), 0x80000);
    memcpy(hw_vram + 0x880000, f.pal.data(), 0x18000);
    static const uint8_t cnt[7] = {0x83, 0x8b, 0x93, 0x9b, 0x83, 0x93, 0x9b};
    memcpy(hw_io + 0x240, cnt, 7);
    hw_g3_write(0x540, meta_value(f.meta, "gx_previous_swap_param"));  // its W bit rules this frame
    gfx3d_vblank();
    replay(f.pro);
    replay(f.cmds);
    memcpy(hw_io + 0x60, f.io.data() + 0x60, 2);
    memcpy(hw_io + 0x330, f.io.data() + 0x330, 0x90);
    gfx3d_vblank();
}

static int compare_polys(const Fixture &f) {
    static int32_t mine[1 << 18];
    const int32_t *p = (const int32_t *) f.polys.data();
    int n = *p++, bad = 0;
    int m = gfx3d_debug_polygons(mine, 1 << 18);
    const int32_t *q = mine;
    if (n != m) printf("    polygon count %d, expected %d\n", m, n);
    for (int i = 0; i < n && i < m; i++) {
        int nv = p[0], mv = q[0];
        bool degenerate = p[4] & 32;
        const int32_t *a = p + 5, *b = q + 5;
        bool same = nv == mv && p[1] == q[1] && p[2] == q[2] && p[3] == q[3] && (p[4] & 31) == (q[4] & 31);
        for (int v = 0; same && v < nv * 9; v++) same = a[v] == b[v];
        if (!same && !degenerate && bad++ < 3) {
            printf("    polygon %d: vertices %d/%d attr %08x/%08x tex %08x/%08x pal %x/%x flags %x/%x (mine/expected)\n", i, mv, nv,
                   q[1], p[1], q[2], p[2], q[3], p[3], q[4], p[4]);
            for (int v = 0; v < nv && v < mv; v++) {
                printf("      ");
                for (int k = 0; k < 9; k++) printf("%d%s", b[v * 9 + k], k < 8 ? "," : "  |  ");
                for (int k = 0; k < 9; k++) printf("%d%s", a[v * 9 + k], k < 8 ? "," : "\n");
            }
        }
        p += 5 + nv * 9;
        q += 5 + mv * 9;
    }
    return bad + abs(n - m);
}

static int run_fixture(const std::string &dir) {
    Fixture f;
    if (!read_fixture(dir, f)) {
        printf("%s: cannot be read\n", dir.c_str());
        g_failed++;
        return -1;
    }
    show_fixture(f);
    Words pic(256 * 192);
    gfx3d_render(pic.data(), 1);
    const uint32_t *want = (const uint32_t *) f.pic.data();
    int diff = 0, big = 0, first = -1, drawn = 0;
    Words marks(256 * 192);
    for (size_t i = 0; i < 256 * 192; i++) {
        uint32_t a = to_ds(pic[i]), b = want[i] & 0x1f3f3f3f;
        if (!(a >> 24) && !(b >> 24)) continue;  // colour of a clear pixel does not show
        drawn++;
        if (a == b) continue;
        diff++;
        if (first < 0) first = (int) i;
        int d = 0;
        for (int k = 0; k < 32; k += 8) {
            int e = abs((int) (a >> k & 255) - (int) (b >> k & 255));
            if (e > d) d = e;
        }
        big += d > 2;
        marks[i] = d > 2 ? 0xff0000ff : 0xff00ffff;
    }
    int bad = compare_polys(f);
    gfx3d_stats st;
    gfx3d_get_stats(&st);
    std::string name = dir.substr(dir.find_last_of("/\\") + 1);
    printf("%-24s polygons %4d wrong %3d | pixels %5d wrong %5d (large %d)", name.c_str(), st.polygons, bad, drawn, diff, big);
    if (first >= 0) printf(" first %d,%d mine %08x expected %08x", first % 256, first / 256, to_ds(pic[(size_t) first]), want[first]);
    printf("\n");
    if (!g_out.empty()) {
        Words ref(256 * 192);
        for (size_t i = 0; i < 256 * 192; i++) ref[i] = (want[i] & 0x3f3f3f) << 2 | (want[i] >> 24 & 31) * 255 / 31 << 24;
        bmp(g_out + "/" + name + "_ref.bmp", ref.data(), 256, 192);
        bmp(g_out + "/" + name + "_mine.bmp", pic.data(), 256, 192);
        if (diff) bmp(g_out + "/" + name + "_diff.bmp", marks.data(), 256, 192);
        if (g_view.scale) {
            int w = (256 + 2 * g_view.extra) * g_view.scale, h = 192 * g_view.scale;
            Words v((size_t) (w * h));
            gfx3d_render_view(v.data(), &g_view);
            bmp(g_out + "/" + name + "_view.bmp", v.data(), w, h);
        }
    }
    return diff;
}

static void bench(const std::string &dir) {
    Fixture f;
    if (!read_fixture(dir, f)) return;
    show_fixture(f);
    Words pic(2048 * 1536);
    gfx3d_stats st;
    gfx3d_render(pic.data(), 1);
    gfx3d_get_stats(&st);
    printf("%s: %d polygons, %d textures, vector width %d\n", dir.substr(dir.find_last_of("/\\") + 1).c_str(), st.polygons, st.textures, st.uses_simd);
    for (int threads = 1; threads <= 8; threads *= 8) {
        gfx3d_set_threads(threads);
        for (int scale = 1; scale <= 8; scale *= 2) {
            double best = 1e9, sum = 0;
            const int n = 60;
            for (int i = 0; i < n + 5; i++) {
                double t = now_ms();
                gfx3d_render(pic.data(), scale);
                t = now_ms() - t;
                if (i < 5) continue;
                best = t < best ? t : best;
                sum += t;
            }
            printf("  %d thread%s scale %d: best %.3f ms, average %.3f ms\n", threads, threads > 1 ? "s" : " ", scale, best, sum / n);
        }
    }
    gfx3d_set_threads(0);
}

static int differ(const Words &a, const Words &b, int limit) {
    int n = 0;
    for (size_t i = 0; i < a.size(); i++) {
        uint32_t p = to_ds(a[i]), q = to_ds(b[i]);
        if (!(p >> 24) && !(q >> 24)) continue;
        bool apart = false;
        for (int k = 0; k < 32; k += 8) apart |= abs((int) (p >> k & 255) - (int) (q >> k & 255)) > limit;
        n += apart;
    }
    return n;
}

static void compare_paths(const std::string &dir) {
    Fixture f;
    if (!read_fixture(dir, f)) return;
    show_fixture(f);
    const gfx3d_view v = {3, 20, 1, 0}, one = {1, 1, 1, 0};
    Words pic[3], exact(256 * 192), wide(258 * 192), crop(256 * 192);
    const int width[3] = {1, 4, 8};
    for (int i = 0; i < 3; i++) {
        pic[i].resize(296 * 3 * 192 * 3);
        gfx3d_debug_vector_width(width[i]);
        gfx3d_render_view(pic[i].data(), &v);
    }
    gfx3d_debug_vector_width(0);
    gfx3d_render(exact.data(), 1);
    gfx3d_render_view(wide.data(), &one);
    for (size_t y = 0; y < 192; y++) memcpy(&crop[y * 256], &wide[y * 258 + 1], 256 * 4);
    printf("%-30s plain/4 %d (large %d)  4/8 %d  | exact/scaled path %d (large %d)\n", dir.substr(dir.find_last_of("/\\") + 1).c_str(),
           differ(pic[0], pic[1], 0), differ(pic[0], pic[1], 2), differ(pic[1], pic[2], 0), differ(exact, crop, 0), differ(exact, crop, 2));
}

static void check_blend(const std::string &dir) {
    Fixture f;
    if (!read_fixture(dir, f)) return;
    const gfx3d_view half = {2, 0, 0.5f, 0}, full = {2, 0, 1, 0};
    Words want(512 * 384), got(512 * 384), still(512 * 384);
    g_shift = 4;
    show_fixture(f);
    gfx3d_render_view(want.data(), &full);
    g_shift = 0;
    show_fixture(f);
    g_shift = 8;
    replay(f.pro);
    replay(f.cmds);
    gfx3d_vblank();
    gfx3d_render_view(still.data(), &full);
    double t = now_ms();
    gfx3d_render_view(got.data(), &half);
    t = now_ms() - t;
    g_shift = 0;
    gfx3d_stats st;
    gfx3d_get_stats(&st);
    printf("%-30s groups %3d, found in both %3d | half way: %d pixels differ (large %d), without blending %d | %.2f ms\n",
           dir.substr(dir.find_last_of("/\\") + 1).c_str(), st.vertex_groups, st.blended_groups, differ(want, got, 0), differ(want, got, 2),
           differ(want, still, 2), t);
}

// ---------------------------------------------------------------- built-in scenes
static void begin_scene() {
    memset(hw_io, 0, sizeof hw_io);
    memset(hw_vram + 0x800000, 0, 0xa4000);
    gfx3d_reset();
    wr16(0x60, 0x0009);  // textures, blending
    wr32(0x350, 0x3f000000);
    wr16(0x354, 0x7fff);
    hw_io[0x240] = 0x83;
    hw_io[0x244] = 0x83;
    cmd(0x60, 0xbfff0000u);
    cmd(0x29, 0x1f00c0u);
    cmd(0x20, 0x7fffu);
}

// Vertex at a DS pixel position with an identity projection. z: -4096..4095
static void at_pixel(int x, int y, int z) {
    int px = (x * 2 * 4096 + 128) / 256 - 4096, py = 4096 - (y * 2 * 4096 + 191) / 192;
    cmd(0x23, (uint32_t) (uint16_t) px | (uint32_t) (uint16_t) py << 16, (uint32_t) (uint16_t) z);
}
static void rect(int x0, int y0, int x1, int y1, int z, int s = 0, int t = 0) {
    cmd(0x40, 1);
    const int c[4][2] = {{0, 0}, {0, 1}, {1, 1}, {1, 0}};  // counterclockwise
    for (const int *k : c) {
        cmd(0x22, (uint32_t) (uint16_t) (k[0] * s * 16) | (uint32_t) (uint16_t) (k[1] * t * 16) << 16);
        at_pixel(k[0] ? x1 : x0, k[1] ? y1 : y0, z);
    }
    cmd(0x41);
}
static Words g_pic(256 * 192);
static void end_scene(uint32_t mode = 0) {
    cmd(0x50, mode);
    gfx3d_vblank();
    gfx3d_render(g_pic.data(), 1);
}
static uint32_t px(int x, int y) { return to_ds(g_pic[(size_t) (y * 256 + x)]); }
static const uint32_t WHITE = 0x1f3f3f3f, RED = 0x1f00003f, GREEN = 0x1f003f00, BLUE = 0x1f3f0000;

static void test_registers() {
    begin_scene();
    check(rd32(0x600) == 0x06000000, "GXSTAT after reset");
    cmd(0x10, 2);
    cmd(0x11);
    cmd(0x11);
    check((rd32(0x600) >> 8 & 31) == 2, "position stack level");
    cmd(0x12, 2);
    check((rd32(0x600) >> 8 & 31) == 0, "position stack level after pop");
    cmd(0x10, 0);
    cmd(0x11);
    check((rd32(0x600) >> 13 & 1) == 1, "projection stack level");
    cmd(0x12, 1);
    check(!(rd32(0x600) & 0xa000), "projection stack level after pop");
    cmd(0x12, 1);
    check((rd32(0x600) & 0x8000) != 0, "stack underflow sets the error flag");
    hw_g3_write(0x600, rd32(0x600) | 0x8000);
    check(!(rd32(0x600) & 0xa000), "writing bit 15 clears the error and the projection level");
    // plain write, as compiled code without the redirect would do
    cmd(0x10, 0);
    cmd(0x11);
    wr32(0x600, (rd32(0x600) & 0x3fffffff) | 0x80008000);
    check((rd32(0x600) >> 13 & 1) == 1, "level still readable after a plain write");
    cmd(0x12, rd32(0x600) >> 13 & 1);
    check(rd32(0x600) == 0x86000000, "plain GXSTAT write keeps the interrupt mode");

    // The SDK reads the current position matrix this way
    cmd(0x10, 2);
    cmd(0x15);
    cmd(0x1c, 0x1000, 0x2000, 0x3000);
    cmd(0x1b, 0x2000, 0x2000, 0x2000);
    cmd(0x10, 0);
    cmd(0x11);
    cmd(0x15);
    check(rd32(0x640) == 0x2000 && rd32(0x670) == 0x1000 && rd32(0x674) == 0x2000 && rd32(0x678) == 0x3000, "clip matrix result");
    check(rd32(0x680) == 0x1000 && rd32(0x6a0) == 0x1000, "vector matrix is not scaled");
    cmd(0x12, 1);

    // packed: mode, push, identity with a zero word at the end, as in the game
    const uint32_t packed[] = {0x00151110, 0, 0, 0x00000012, 1};
    hw_g3_write_block(0x400, packed, 5);
    check(!(rd32(0x600) & 0x8000) && (rd32(0x600) >> 13 & 1) == 0, "packed commands");

    cmd(0x10, 2);
    cmd(0x15);
    cmd(0x71, 0x08000400u, 0x0c00u);
    check(rd32(0x620) == 0x400 && rd32(0x624) == 0x800 && rd32(0x628) == 0xc00 && rd32(0x62c) == 0x1000, "position test");
    cmd(0x72, 0x1ffu | 0x200u << 10);
    check((rd32(0x630) & 0xffff) == 0xff8 && rd32(0x630) >> 16 == 0xf000, "vector test");
    cmd(0x29, 0x1f30c0u);
    cmd(0x40, 0);
    cmd(0x41);
    cmd(0x70, 0u, 0x08000000u, 0x08000800u);
    check((rd32(0x600) & 2) != 0, "box test inside");
    cmd(0x70, 0x20002000u, 0x01002000u, 0x01000100u);
    check((rd32(0x600) & 2) == 0, "box test outside");

    rect(10, 10, 20, 20, 0);
    check(rd32(0x604) == (1 | 4 << 16), "RAM counts");
    cmd(0x50, 0);
    gfx3d_vblank();
    check(rd32(0x604) == 0, "RAM counts after the swap");
}

static void test_fill() {
    begin_scene();
    rect(10, 20, 30, 40, 0);
    end_scene();
    check(px(10, 20) == WHITE && px(29, 39) == WHITE, "square covers its corners");
    check(!px(9, 20) && !px(30, 20) && !px(10, 19) && !px(10, 40), "square ends at its size");

    // two triangles share a diagonal: no hole between them
    for (int aa = 0; aa < 2; aa++) {
        begin_scene();
        wr16(0x60, aa ? 0x19 : 9);
        cmd(0x40, 0);
        at_pixel(10, 10, 0); at_pixel(10, 100, 0); at_pixel(200, 100, 0);
        at_pixel(10, 10, 0); at_pixel(200, 100, 0); at_pixel(200, 10, 0);
        end_scene();
        int holes = 0;
        for (int y = 11; y < 99; y++)
            for (int x = 11; x < 199; x++) holes += !px(x, y);
        check(!holes, aa ? "no holes along a shared edge, anti-aliased" : "no holes along a shared edge");
    }
}

static void test_depth_and_cull() {
    begin_scene();
    cmd(0x20, 0x001fu);
    rect(10, 10, 50, 50, 0);
    cmd(0x20, 0x03e0u);
    rect(20, 20, 60, 60, 100);
    cmd(0x20, 0x7c00u);
    rect(30, 30, 70, 70, -100);
    end_scene();
    check(px(25, 25) == RED && px(35, 35) == BLUE && px(55, 25) == GREEN, "nearer polygon wins");

    begin_scene();
    cmd(0x29, 0x1f0080u);
    cmd(0x40, 0);
    at_pixel(10, 10, 0); at_pixel(10, 50, 0); at_pixel(50, 50, 0);      // front
    at_pixel(100, 10, 0); at_pixel(150, 50, 0); at_pixel(100, 50, 0);   // back
    end_scene();
    check(px(12, 40) == WHITE && !px(102, 40), "back side hidden");

    begin_scene();  // attributes sent inside a list wait for the next BEGIN
    cmd(0x40, 1);
    cmd(0x29, 0x100080u);
    at_pixel(0, 0, 0); at_pixel(0, 9, 0); at_pixel(9, 9, 0); at_pixel(9, 0, 0);
    rect(20, 0, 29, 9, 0);
    end_scene();
    check(px(4, 4) == WHITE && px(24, 4) == 0x103f3f3f, "attributes are taken at BEGIN_VTXS");
}

static void test_blend() {
    begin_scene();
    cmd(0x20, 0x001fu);
    rect(0, 0, 100, 100, 0);
    cmd(0x29, 0x010f00c0u);  // alpha 15, id 1
    cmd(0x20, 0x7c00u);
    rect(50, 0, 80, 100, -10);
    rect(60, 0, 90, 100, -20);  // same id: not drawn again
    end_scene();
    const uint32_t half = (63 * 16 >> 5) | (63 * 16 >> 5) << 16 | 31u << 24;
    check(px(55, 5) == half && px(70, 5) == half && px(85, 5) == half, "translucent once per id");

    begin_scene();
    wr16(0x60, 0x000d);
    wr16(0x340, 16);
    cmd(0x29, 0x010f00c0u);
    rect(0, 0, 10, 10, 0);
    cmd(0x29, 0x011100c0u);
    rect(20, 0, 30, 10, 0);
    end_scene();
    check(!px(5, 5) && px(25, 5) >> 24 == 17, "alpha test");
}

static void test_textures() {
    uint8_t *tex = hw_vram + 0x800000;
    uint16_t *pal = (uint16_t *) (hw_vram + 0x880000);
    struct { int fmt; uint8_t data[64]; const char *name; } t[] = {
        {1, {0x00, 0xe1}, "A3I5"},     {2, {0x04}, "4 colours"},     {3, {0x10}, "16 colours"},
        {4, {0x00, 0x01}, "256 colours"}, {6, {0x00, 0xf9}, "A5I3"}, {7, {0x00, 0x00, 0x1f, 0x80}, "direct colour"},
    };
    for (auto &c : t) {  // texel 0 transparent, texel 1 red
        begin_scene();
        memcpy(tex, c.data, 64);
        pal[0] = 0x7fff;
        pal[1] = 0x001f;
        cmd(0x2a, (uint32_t) c.fmt << 26 | 1u << 29);
        rect(0, 0, 8, 8, 0, 8, 8);
        end_scene();
        check(!(px(0, 0) >> 24) && px(1, 0) == RED, c.name);
    }
    // 4x4 blocks: texels in slot 0, block info in slot 1
    begin_scene();
    hw_io[0x241] = 0x8b;
    memset(tex, 0, 64);
    tex[0] = 0xe4;
    ((uint16_t *) (tex + 0x20000))[0] = 0xc000;
    pal[0] = 0x0000;
    pal[1] = 0x001f;
    cmd(0x2a, 5u << 26);
    rect(0, 0, 8, 8, 0, 8, 8);
    end_scene();
    check(px(0, 0) == 0x1f000000 && px(1, 0) == RED && px(2, 0) == (0x1f000000 | (31 * 3 / 8 * 2 + 1)) &&
              px(3, 0) == (0x1f000000 | (31 * 5 / 8 * 2 + 1)), "4x4 blocks");

    // texel 0 red, texel 7 green
    for (int mode = 0; mode < 3; mode++) {
        begin_scene();
        memset(tex, 0, 64);
        for (int y = 0; y < 8; y++) tex[y * 8] = 1, tex[y * 8 + 7] = 2;
        pal[0] = 0x7fff;
        pal[1] = 0x001f;
        pal[2] = 0x03e0;
        cmd(0x2a, 4u << 26 | (mode ? 1u << 16 : 0) | (mode == 2 ? 1u << 18 : 0));
        rect(0, 0, 32, 8, 0, 32, 8);
        end_scene();
        uint32_t e8 = mode == 1 ? RED : GREEN, e15 = mode == 2 ? RED : GREEN;
        check(px(0, 0) == RED && px(7, 0) == GREEN && px(8, 0) == e8 && px(15, 0) == e15,
              mode == 0 ? "clamp" : mode == 1 ? "repeat" : "flip");
    }
    pal[1] = 0x7c00;  // a changed palette must be noticed
    gfx3d_render(g_pic.data(), 1);
    check(px(0, 0) == BLUE, "palette change without a new frame");
}

static void test_limits() {
    begin_scene();
    cmd(0x40, 1);
    for (int i = 0; i < 1600; i++) {
        at_pixel(0, 0, 0); at_pixel(0, 9, 0); at_pixel(9, 9, 0); at_pixel(9, 0, 0);
    }
    check((rd32(0x604) & 0xffff) == 1536 && rd32(0x604) >> 16 == 6144, "vertex limit");
    end_scene();
    begin_scene();
    cmd(0x40, 2);
    for (int i = 0; i < 2100; i++) at_pixel(i & 1 ? 9 : 0, i / 2 % 180, 0);
    check((rd32(0x604) & 0xffff) == 2048 && rd32(0x604) >> 16 == 2050, "polygon limit, strips share vertices");
    end_scene();
}

static void test_views() {
    Words v(384 * 4 * 192 * 4);
    begin_scene();
    rect(10, 20, 30, 40, 0);
    end_scene();
    for (int scale = 2; scale <= 4; scale++) {
        gfx3d_view s = {scale, 0, 1, 0};
        gfx3d_render_view(v.data(), &s);
        int bad = 0;
        for (int y = 0; y < 192 * scale; y++)
            for (int x = 0; x < 256 * scale; x++) bad += v[(size_t) (y * 256 * scale + x)] != g_pic[(size_t) (y / scale * 256 + x / scale)];
        check(!bad, "scaled square covers the same area");
    }
    // wide: a polygon that leaves the screen goes on
    begin_scene();
    cmd(0x40, 1);
    cmd(0x23, 0x1000e800u, 0u); cmd(0x23, 0xf000e800u, 0u); cmd(0x23, 0xf0001800u, 0u); cmd(0x23, 0x10001800u, 0u);
    end_scene();
    gfx3d_view s = {1, 64, 1, 0};
    gfx3d_render_view(v.data(), &s);
    int bad = 0;
    for (int y = 0; y < 192; y++)
        for (int x = 0; x < 384; x++) bad += to_ds(v[(size_t) (y * 384 + x)]) != WHITE;
    check(!bad, "wide picture shows what the DS cuts off");

    // blending: a moving square is half way, one that jumps is not blended
    begin_scene();
    rect(10, 20, 30, 40, 0);
    cmd(0x29, 0x021f00c0u);
    rect(10, 100, 30, 120, 0);
    end_scene();
    rect(200, 100, 220, 120, 0);
    cmd(0x29, 0x051f00c0u);  // another polygon id, as particles get when one before them ends
    rect(18, 20, 38, 40, 0);
    end_scene();
    gfx3d_view h = {1, 0, 0.5f, 0};
    gfx3d_render_view(v.data(), &h);
    auto at = [&](int x, int y) { return to_ds(v[(size_t) (y * 256 + x)]); };
    check(!at(13, 30) && at(15, 30) == WHITE && at(32, 30) == WHITE && !at(35, 30), "square half way between two frames");
    check(at(201, 110) == WHITE && !at(105, 110), "a jump is not blended");
    gfx3d_vblank();
    gfx3d_render_view(v.data(), &h);
    check(!at(17, 30) && at(18, 30) == WHITE, "no blending when no new frame came");
}

static void own_tests() {
    test_registers();
    test_fill();
    test_depth_and_cull();
    test_blend();
    test_textures();
    test_limits();
    test_views();
    printf("built-in: %d checks, %d failed\n", g_checks, g_failed);
}

int main(int argc, char **argv) {
    std::vector<std::string> dirs;
    bool do_bench = false, do_paths = false, do_blend = false;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--bench") {
            do_bench = true;
        } else if (a == "--blend") {
            do_blend = true;
        } else if (a == "--paths") {
            do_paths = true;
        } else if (a == "--out" && i + 1 < argc) {
            g_out = argv[++i];
        } else if (a == "--view" && i + 3 < argc) {
            g_view.scale = atoi(argv[i + 1]);
            g_view.extra = atoi(argv[i + 2]);
            g_view.blend = (float) atof(argv[i + 3]);
            i += 3;
        } else {
            while (a.size() > 1 && (a.back() == '/' || a.back() == '\\')) a.pop_back();
            dirs.push_back(a);
        }
    }
    if (dirs.empty()) own_tests();
    int total = 0;
    for (auto &d : dirs) {
        if (do_bench) bench(d);
        else if (do_paths) compare_paths(d);
        else if (do_blend) check_blend(d);
        else total += run_fixture(d) != 0;
    }
    if (!dirs.empty() && !do_bench && !do_paths && !do_blend) printf("%d of %d fixtures differ\n", total, (int) dirs.size());
    gfx3d_shutdown();
    return g_failed || total ? 1 : 0;
}
