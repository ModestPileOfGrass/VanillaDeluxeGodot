Warning: truncated output (original token count: 14468)
Total output lines: 1562

// Draws a polygon list. Included by gfx3d.cpp.
//
// Two paths share the polygon rules (edges, fill, depth, blending):
//   exact:   scale 1, normal width, no blending between frames. Integer math with the DS precision, pixel for pixel.
//   precise: everything else. Same rules on a finer grid, positions and textures in floating point.
// Lines are independent of each other, so threads take small groups of lines.

namespace {

// ---------------------------------------------------------------- threads
struct Pool {
    typedef void (*Fn)(void *ctx, int index, int thread);
    enum { MAX = 16 };
    int wanted = 0, running = 0;
    Fn fn;
    void *ctx;
    volatile long next, count, busy;
    bool quit;
#ifdef _WIN32
    HANDLE thread[MAX], wake, done;
    static DWORD WINAPI entry(void *);
    long take() { return InterlockedIncrement(&next) - 1; }
#else
    pthread_t thread[MAX];
    pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t wake = PTHREAD_COND_INITIALIZER, done = PTHREAD_COND_INITIALIZER;
    int tickets;
    static void *entry(void *);
    long take() { return __sync_fetch_and_add(&next, 1); }
#endif
    void work(int id) {
        for (long i; (i = take()) < count;) fn(ctx, (int) i, id);
    }
    void start();
    void stop();
    void run(Fn f, void *c, int n);
} g_pool;

int cpu_count() {
#ifdef _WIN32
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return (int) si.dwNumberOfProcessors;
#else
    return (int) sysconf(_SC_NPROCESSORS_ONLN);
#endif
}

#ifdef _WIN32
volatile long g_thread_ids;
DWORD WINAPI Pool::entry(void *) {
    int id = (int) InterlockedIncrement(&g_thread_ids);
    for (;;) {
        WaitForSingleObject(g_pool.wake, INFINITE);
        if (g_pool.quit) return 0;
        g_pool.work(id);
        if (!InterlockedDecrement(&g_pool.busy)) SetEvent(g_pool.done);
    }
}
void Pool::start() {
    int n = wanted ? wanted : imin(cpu_count(), 8);
    n = imax(1, imin(n, MAX)) - 1;
    if (running == n) return;
    stop();
    if (!n) return;
    wake = CreateSemaphoreA(nullptr, 0, MAX, nullptr);
    done = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    quit = false;
    g_thread_ids = 0;
    for (running = 0; running < n; running++) {
        thread[running] = CreateThread(nullptr, 1 << 18, entry, nullptr, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
        if (!thread[running]) break;
    }
}
void Pool::stop() {
    if (!running) return;
    quit = true;
    ReleaseSemaphore(wake, running, nullptr);
    for (int i = 0; i < running; i++) {
        WaitForSingleObject(thread[i], INFINITE);
        CloseHandle(thread[i]);
    }
    CloseHandle(wake);
    CloseHandle(done);
    running = 0;
}
void Pool::run(Fn f, void *c, int n) {
    fn = f;
    ctx = c;
    count = n;
    next = 0;
    int helpers = imin(running, n - 1);
    if (helpers > 0) {
        busy = helpers;
        ReleaseSemaphore(wake, helpers, nullptr);
    }
    work(0);
    if (helpers <= 0) return;
    // All work is taken. Helpers that did not wake up yet (busy PC) are not needed any more: only wait for the others.
    while (WaitForSingleObject(wake, 0) == WAIT_OBJECT_0)
        if (!InterlockedDecrement(&busy)) return;
    WaitForSingleObject(done, INFINITE);
}
#else
int g_thread_ids;
void *Pool::entry(void *) {
    int id = __sync_add_and_fetch(&g_thread_ids, 1);
    for (;;) {
        pthread_mutex_lock(&g_pool.m);
        while (!g_pool.tickets && !g_pool.quit) pthread_cond_wait(&g_pool.wake, &g_pool.m);
        bool q = g_pool.quit;
        if (!q) g_pool.tickets--;
        pthread_mutex_unlock(&g_pool.m);
        if (q) return nullptr;
        g_pool.work(id);
        pthread_mutex_lock(&g_pool.m);
        if (!--g_pool.busy) pthread_cond_signal(&g_pool.done);
        pthread_mutex_unlock(&g_pool.m);
    }
}
void Pool::start() {
    int n = wanted ? wanted : imin(cpu_count(), 8);
    n = imax(1, imin(n, MAX)) - 1;
    if (running == n) return;
    stop();
    quit = false;
    tickets = 0;
    g_thread_ids = 0;
    for (running = 0; running < n; running++)
        if (pthread_create(&thread[running], nullptr, entry, nullptr)) break;
}
void Pool::stop() {
    if (!running) return;
    pthread_mutex_lock(&m);
    quit = true;
    pthread_cond_broadcast(&wake);
    pthread_mutex_unlock(&m);
    for (int i = 0; i < running; i++) pthread_join(thread[i], nullptr);
    running = 0;
}
void Pool::run(Fn f, void *c, int n) {
    fn = f;
    ctx = c;
    count = n;
    next = 0;
    int helpers = imin(running, n - 1);
    if (helpers > 0) {
        pthread_mutex_lock(&m);
        busy = helpers;
        tickets = helpers;
        pthread_cond_broadcast(&wake);
        pthread_mutex_unlock(&m);
    }
    work(0);
    if (helpers > 0) {
        pthread_mutex_lock(&m);
        busy -= tickets;  // helpers that did not wake up yet are not needed any more
        tickets = 0;
        while (busy) pthread_cond_wait(&done, &m);
        pthread_mutex_unlock(&m);
    }
}
#endif

// ---------------------------------------------------------------- texture memory
// Copies of the texture and palette slots as mapped by VRAMCNT, with a change number per KB. Decoded textures are kept
// until the memory they came from changes.
enum { TEX_SIZE = 0x80000, PAL_SIZE = 0x20000, BLOCK = 1024 };
u8 g_texmem[TEX_SIZE], g_palmem[PAL_SIZE];
u32 g_tex_change[TEX_SIZE / BLOCK], g_pal_change[PAL_SIZE / BLOCK];
u32 g_render_no;
u32 g_list_render = 0xffffffff;  // number of the last draw list: its textures must stay

bool block_differs(const u8 *a, const u8 *b) {
    typedef u64 V __attribute__((vector_size(16), aligned(1)));
    for (int i = 0; i < BLOCK; i += 64) {
        const V *p = (const V *) (a + i), *q = (const V *) (b + i);
        V d = (p[0] ^ q[0]) | (p[1] ^ q[1]) | (p[2] ^ q[2]) | (p[3] ^ q[3]);
        if (d[0] | d[1]) return true;
    }
    return false;
}

struct Bank { u16 cnt; u32 offset; };
const Bank TEX_BANK[4] = {{0x240, 0}, {0x241, 0x20000}, {0x242, 0x40000}, {0x243, 0x60000}};

// One 16 KB piece of a slot. Two banks in the same slot read as the OR of both, none reads as 0.
void sync_piece(u8 *copy, u32 *change, const u8 *const *src, int n) {
    alignas(16) u8 merged[BLOCK];
    for (int b = 0; b < 0x4000 / BLOCK; b++) {
        const u8 *s;
        if (n == 1) {
            s = src[0] + b * BLOCK;
        } else {
            memset(merged, 0, BLOCK);
            for (int k = 0; k < n; k++)
                for (int i = 0; i < BLOCK; i++) merged[i] |= src[k][b * BLOCK + i];
            s = merged;
        }
        if (block_differs(copy + b * BLOCK, s)) {
            memcpy(copy + b * BLOCK, s, BLOCK);
            change[b] = g_render_no;
        }
    }
}

void sync_texture_memory() {
    const u8 *lcdc = hw_vram + 0x800000;
    for (int piece = 0; piece < 32; piece++) {
        const u8 *src[4];
        int n = 0;
        for (const Bank &b : TEX_BANK) {
            u8 c = hw_io[b.cnt];
            if ((c & 0x87) == 0x83 && (c >> 3 & 3) == piece >> 3) src[n++] = lcdc + b.offset + (piece & 7) * 0x4000;
        }
        sync_piece(g_texmem + piece * 0x4000, g_tex_change + piece * (0x4000 / BLOCK), src, n);
    }
    for (int piece = 0; piece < 8; piece++) {
        const u8 *src[3];
        int n = 0;
        if ((hw_io[0x244] & 0x87) == 0x83 && piece < 4) src[n++] = lcdc + 0x80000 + piece * 0x4000;
        for (int f = 0; f < 2; f++) {
            u8 c = hw_io[0x245 + f];
            int slot = (c >> 3 & 1) + (c >> 4 & 1) * 4;
            if ((c & 0x87) == 0x83 && slot == piece) src[n++] = lcdc + 0x90000 + f * 0x4000;
        }
        sync_piece(g_palmem + piece * 0x4000, g_pal_change + piece * (0x4000 / BLOCK), src, n);
    }
}

// ---------------------------------------------------------------- textures
// Texel and frame colours: 6 bit r, g << 8, b << 16, 5 bit alpha << 24
inline u32 rgb6(u32 c) {
    u32 r = c & 31, gg = c >> 5 & 31, b = c >> 10 & 31;
    return (r ? r * 2 + 1 : 0) | (gg ? gg * 2 + 1 : 0) << 8 | (b ? b * 2 + 1 : 0) << 16;
}
inline u32 to_byte(u32 v) {
    u32 c = v & 0x3f3f3f, a = v >> 24;
    return c << 2 | (c >> 4 & 0x030303) | (a << 3 | a >> 2) << 24;
}

struct Texture {
    u32 tex, pal;      // key: TEXIMAGE_PARAM without wrap and transform bits, palette base
    int w, h, shift;   // w = 1 << shift
    u32 *px;
    u32 made, used;    // render numbers
    Texture *next;
    // for the draw list, see gfx3d_list.inl
    u32 *rgba;
    u32 rgba_made;
    u64 key, shape, palette;
    u8 alpha;
    s32 list_no;
};
enum { TEX_KEY_MASK = 0x3ff0ffff, TEX_HASH = 512, TEX_KEEP_BYTES = 48 << 20 };
Texture *g_tex_hash[TEX_HASH];
int g_tex_count;
size_t g_tex_bytes;

int textures_count() { return g_tex_count; }

void textures_drop(u32 older_than) {
    for (Texture *&head : g_tex_hash)
        for (Texture **p = &head; *p;) {
            Texture *t = *p;
            if (t->used >= older_than) {
                p = &t->next;
                continue;
            }
            *p = t->next;
            g_tex_bytes -= (size_t) t->w * (size_t) t->h * (t->rgba ? 8 : 4);
            g_tex_count--;
            free(t->px);
            free(t->rgba);
            free(t);
        }
}
void textures_reset() {
    textures_drop(0xffffffff);
    memset(g_tex_change, 0, sizeof g_tex_change);
    memset(g_pal_change, 0, sizeof g_pal_change);
    g_render_no = 1;
}

bool changed(const u32 *change, u32 size, u32 from, u32 len, u32 since) {
    u32 blocks = size / BLOCK, a = from / BLOCK, b = (from + len - 1) / BLOCK;
    for (u32 i = a; i <= b; i++)
        if (change[i % blocks] >= since) return true;
    return false;
}

const u8 BITS_PER_TEXEL[8] = {0, 8, 2, 4, 8, 2, 8, 16};
const u16 PAL_ENTRIES[8] = {0, 32, 4, 16, 256, 0, 8, 0};

inline u32 pal_base(const Texture &t) { return t.pal << ((t.tex >> 26 & 7) == 2 ? 3 : 4); }
inline u16 pal16(u32 a) { u16 v; memcpy(&v, g_palmem + (a & (PAL_SIZE - 1)), 2); return v; }

bool texture_stale(const Texture &t) {
    int fmt = t.tex >> 26 & 7;
    u32 addr = (t.tex & 0xffff) << 3, len = (u32) (t.w * t.h * BITS_PER_TEXEL[fmt] / 8);
    if (changed(g_tex_change, TEX_SIZE, addr, len, t.made)) return true;
    if (fmt == 5) {
        u32 info = 0x20000 + ((addr & 0x1ffff) >> 1) + (addr >= 0x40000 ? 0x10000 : 0);
        return changed(g_tex_change, TEX_SIZE, info, len / 2, t.made) || changed(g_pal_change, PAL_SIZE, pal_base(t), 0x10000, t.made);
    }
    return PAL_ENTRIES[fmt] && changed(g_pal_change, PAL_SIZE, pal_base(t), PAL_ENTRIES[fmt] * 2u, t.made);
}

u32 mix_colors(u32 a, u32 b, int wa, int wb, int shift) {
    u32 r = 0;
    for (int i = 0; i < 15; i += 5) r |= ((a >> i & 31) * (u32) wa + (b >> i & 31) * (u32) wb) >> shift << i;
    return r;
}

void decode_compressed(Texture &t) {
    const u32 addr = (t.tex & 0xffff) << 3, base = pal_base(t);
    const u32 solid = 31u << 24;
    for (int by = 0; by < t.h; by += 4)
        for (int bx = 0; bx < t.w; bx += 4) {
            u32 a = (addr + (u32) (by * (t.w >> 2) + bx)) & (TEX_SIZE - 1);
            u32 info_at = 0x20000 + ((a & 0x1fffc) >> 1) + (a >= 0x40000 ? 0x10000 : 0);
            u16 info;
            memcpy(&info, g_texmem + info_at, 2);
            u32 p = base + ((info & 0x3fffu) << 2);
            u32 c0 = pal16(p), c1 = pal16(p + 2), col[4] = {rgb6(c0) | solid, rgb6(c1) | solid, 0, 0};
            switch (info >> 14) {
                case 0: col[2] = rgb6(pal16(p + 4)) | solid; break;
                case 1: col[2] = rgb6(mix_colors(c0, c1, 1, 1, 1)) | solid; break;
                case 2: col[2] = rgb6(pal16(p + 4)) | solid; col[3] = rgb6(pal16(p + 6)) | solid; break;
                case 3: col[2] = rgb6(mix_colors(c0, c1, 5, 3, 3)) | solid; col[3] = rgb6(mix_colors(c0, c1, 3, 5, 3)) | solid; break;
            }
            for (int y = 0; y < 4; y++) {
                u32 at = (a + (u32) y) & (TEX_SIZE - 1);
                u8 v = at >= 0x20000 && at < 0x40000 ? 0 : g_texmem[at];  // slot 1 holds the block info, not texels
                for (int x = 0; x < 4; x++) t.px[(by + y) * t.w + bx + x] = col[v >> (x * 2) & 3];
            }
        }
}

void decode(Texture &t) {
    const int fmt = t.tex >> 26 & 7, n = t.w * t.h;
    const u32 addr = (t.tex & 0xffff) << 3;
    if (fmt == 5) {
        decode_compressed(t);
        return;
    }
    u32 lut[256];
    if (PAL_ENTRIES[fmt]) {
        u32 base = pal_base(t), alpha = fmt == 1 || fmt == 6 ? 0 : 31u << 24;
        for (u32 i = 0; i < PAL_ENTRIES[fmt]; i++) lut[i] = rgb6(pal16(base + i * 2)) | alpha;
        if (alpha && (t.tex & 0x20000000)) lut[0] &= 0xffffff;  // colour 0 is transparent (wire frames still show it)
        if (fmt == 1)
            for (u32 i = 256; i-- > 0;) lut[i] = (lut[i & 31] & 0xffffff) | ((i >> 3 & 0x1c) + (i >> 6)) << 24;
        if (fmt == 6)
            for (u32 i = 256; i-- > 0;) lut[i] = (lut[i & 7] & 0xffffff) | (i >> 3) << 24;
    }
    for (int i = 0; i < n; i++) {
        switch (fmt) {
            case 1: case 4: case 6: t.px[i] = lut[g_texmem[(addr + (u32) i) & (TEX_SIZE - 1)]]; break;
            case 2: t.px[i] = lut[g_texmem[(addr + (u32) (i >> 2)) & (TEX_SIZE - 1)] >> ((i & 3) * 2) & 3]; break;
            case 3: t.px[i] = lut[g_texmem[(addr + (u32) (i >> 1)) & (TEX_SIZE - 1)] >> ((i & 1) * 4) & 15]; break;
            case 7: {
                u16 c;
                memcpy(&c, g_texmem + ((addr + (u32) i * 2) & (TEX_SIZE - 1)), 2);
                t.px[i] = rgb6(c) | (c & 0x8000 ? 31u << 24 : 0);
                break;
            }
        }
    }
}

Buf<Texture *> g_to_decode;

const Texture *find_texture(u32 tex, u32 pal) {
    int fmt = tex >> 26 & 7;
    if (!fmt) return nullptr;
    tex &= TEX_KEY_MASK;
    if (fmt == 7) pal = 0;
    Texture **slot = &g_tex_hash[mix(tex, pal) % TEX_HASH], *t = *slot;
    while (t && (t->tex != tex || t->pal != pal)) t = t->next;
    if (t && t->used == g_render_no) return t;
    if (!t) {
        t = (Texture *) calloc(1, sizeof(Texture));
        if (!t) abort();
        t->tex = tex;
        t->pal = pal;
        t->shift = 3 + (int) (tex >> 20 & 7);
        t->w = 1 << t->shift;
        t->h = 8 << (tex >> 23 & 7);
        size_t bytes = (size_t) t->w * (size_t) t->h * 4;
        t->px = (u32 *) malloc(bytes);
        if (!t->px) abort();
        g_tex_bytes += bytes;
        g_tex_count++;
        t->next = *slot;
        *slot = t;
    } else if (!texture_stale(*t)) {
        t->used = g_render_no;
        return t;
    }
    t->used = g_render_no;
    t->made = g_render_no + 1;  // memory changes of this render are already in
    g_to_decode.add() = t;
    return t;
}

// ---------------------------------------------------------------- polygons ready to draw
enum { DEPTH_LESS, DEPTH_LESS_FRONT, DEPTH_EQUAL_Z, DEPTH_EQUAL_W };

struct PVert {
    s32 x, y, z, w;   // w: 16 bits, scaled per polygon
    s32 a[5];         // r g b (9 bits), s t
    float fw, fa[5];  // precise path
};

const s32 ONE = 1 << 18;  // edge positions have 18 bits of fraction

struct Edge {
    s32 a, b;        // vertices, top to bottom
    s32 y0, y1;      // of the edge
    s32 last;        // used for lines below this one
    s32 x0, xmin, xmax;
    s32 inc, bias;   // distance from x0 at line y: bias + (y - y0) * inc
    s32 xlen, ylen;
    s32 cover_inc;   // coverage step per pixel on flat edges
    s32 y_off;       // 1: values are taken one line lower
    s32 w_num, w_den, w_far;  // perspective weights
    bool neg, flat, outer, linear;
};

struct RPoly {
    s32 top, bottom;
    s32 vert, count;     // first vertex, number of vertices
    s32 left, right;     // first edge, or a vertex for one line polygons
    bool line;           // top == bottom
    u32 attr;            // polygon attributes
    u32 tex_param, pal;
    u32 pixel_attr;      // what goes in the attribute buffer
    u32 soft_id;         // the same for translucent pixels: id and flag
    const Texture *tex;
    u8 wrap_s, wrap_t;   // bit 0 repeat, bit 1 flip
    u8 mode;             // 0 modulate 1 decal 2 toon/highlight 3 shadow
    u8 depth_mode;
    u8 alpha;
    bool wire, shadow, mask, front, wbuffer, may_blend;
};

struct Scene {
    Buf<PVert> v;
    Buf<Edge> e;
    Buf<RPoly> p;
    Buf<s32> order;
    Buf<u32> keys;
    int scale, extra, w, h, stride;
    double still_x, still_y, shift_x, shift_y;  // see gfx3d_view; shift in DS pixels
    bool exact, aa, edge_mark, fog, tex_on, highlight, blend_on;
    int alpha_ref;
    int reach;           // edge marking looks this many lines up and down
    u32 clear_color, clear_depth, clear_attr;
    bool clear_image;
    u32 toon[32];
    u32 *out;
} sc;

void add_edges(int first_vert, int n, int from, int to, int dir, bool right, int bottom) {
    int cur = from, y = sc.v[first_vert + from].y;
    while (y < bottom) {
        int next = cur;
        // Same walk as the DS: go on to the next vertex as long as it is not below this line
        do {
            if (next == to && next != from) break;
            cur = next;
            next += dir;
            if (next < 0) next = n - 1;
            if (next >= n) next = 0;
        } while (y >= sc.v[first_vert + next].y && next != to);
        const PVert &a = sc.v[first_vert + cur], &b = sc.v[first_vert + next];
        if (b.y <= y) break;
        Edge &e = sc.e.add();
        e.a = first_vert + cur;
        e.b = first_vert + next;
        e.y0 = a.y;
        e.y1 = b.y;
        e.last = b.y;
        e.x0 = a.x;
        e.neg = b.x < a.x;
        if (b.x > a.x) e.xmin = a.x, e.xmax = b.x - 1;
        else if (e.neg) e.xmin = b.x, e.xmax = a.x - 1;
        else e.xmin = e.xmax = a.x;
        e.xlen = e.xmax + 1 - e.xmin;
        e.ylen = e.y1 - e.y0;
        s32 dx = e.neg ? a.x - b.x : b.x - a.x;
        if (e.ylen == e.xlen && e.xlen != 1) e.inc = ONE;
        else if (sc.exact) e.inc = dx * (ONE / e.ylen);  // the DS multiplies by 1 / height
        else e.inc = (s32) ((double) dx * ONE / e.ylen);
        e.flat = e.inc > ONE;
        e.outer = right != e.neg;
        e.bias = e.flat ? (e.outer ? e.inc - ONE / 2 : ONE / 2) : 0;
        if (e.neg && e.inc) e.bias += ONE;
        e.y_off = e.inc >= ONE && e.outer;
        e.cover_inc = e.flat ? (e.ylen << 10) / e.xlen : 0;
        e.linear = a.w == b.w && !(a.w & 0x7e);
        if ((a.w & 1) && !(b.w & 1)) e.w_num = a.w - 1, e.w_den = a.w + 1, e.w_far = b.w;
        else e.w_num = e.w_den = a.w & 0xfffe, e.w_far = b.w & 0xfffe;
        y = b.y;
        cur = next;
        from = -1;
        // continue from the vertex just reached
        from = cur;
        if (cur == to) break;
    }
    Edge &end = sc.e.add();
    end.last = 0x7fffffff;
    end.a = -1;
}

// Finishes a polygon whose vertices are the last n entries of sc.v
void add_ready(const Poly &p, int first, int n, bool front, bool wbuffer) {
    int top = 0, bottom = 0;
    for (int i = 1; i < n; i++) {
        const PVert &v = sc.v[first + i], &t = sc.v[first + top], &b = sc.v[first + bottom];
        if (v.y < t.y) top = i;
        if (v.y > b.y) bottom = i;
    }
    RPoly &r = sc.p.add();
    r.vert = first;
    r.count = n;
    r.tex_param = p.tex;
    r.pal = p.pal;
    r.top = sc.v[first + top].y;
    r.bottom = sc.v[first + bottom].y;
    r.line = r.top == r.bottom;
    r.attr = p.attr;
    r.front = front;
    r.wbuffer = wbuffer;
    r.alpha = p.attr >> 16 & 31;
    r.wire = r.alpha == 0;
    r.mode = p.attr >> 4 & 3;
    r.mask = (p.attr & 0x3f000030) == 0x30;
    r.shadow = r.mode == 3 && !r.mask;
    r.pixel_attr = (p.attr & 0x3f008000) | (front ? 0 : 0x10);
    r.soft_id = (p.attr >> 8 & 0x3f0000) | 0x400000;
    r.tex = sc.tex_on ? find_texture(p.tex, p.pal) : nullptr;
    r.wrap_s = (p.tex >> 16 & 1) | (p.tex >> 17 & 2);
    r.wrap_t = (p.tex >> 17 & 1) | (p.tex >> 18 & 2);
    int fmt = p.tex >> 26 & 7;
    r.may_blend = (r.alpha && r.alpha < 31) || (r.tex && (fmt == 1 || fmt == 6) && !(r.mode & 1));
    r.depth_mode = p.attr & 0x4000 ? (wbuffer ? DEPTH_EQUAL_W : DEPTH_EQUAL_Z) …4468 tokens truncated…  l.att[layer][x] = attr;
        return true;
    }
    put_soft(p, l, layer, x, c, z);
    if (!layer && two) put_soft(p, l, 1, x, c, z);
    return false;
}

// Shadow masks only mark where they are behind something
template <bool EX> void mask_pixel(Worker &w, const RPoly &p, Across<EX> &at, int x) {
    Line &l = w.cur;
    at.at(x);
    s32 z = at.depth();
    u32 d = l.att[0][x];
    if (!depth_ok(p.depth_mode, (s32) l.dep[0][x], z, d)) w.stencil[x] = 1;
    if (sc.aa && (d & 15) && !depth_ok(p.depth_mode, (s32) l.dep[1][x], z, l.att[1][x])) w.stencil[x] |= 2;
}

// ---------------------------------------------------------------- vector part
struct VSpan {
    float x0, len, inv, wl, wr, zl, zd, al[5], ad[5];
    bool persp, wbuffer, aa, may_blend, highlight, blend_on, soft_depth, flat_color;
    s32 flat[3];
    u32 mode, depth_mode, attr, soft_id;
    s32 alpha, alpha_ref, tw, th, tw_shift;
    u32 wrap_s, wrap_t;
    const u32 *tex, *toon;
    u32 *col, *dep, *att;
    void *self;
    void (*slow)(void *self, int x);
};

}  // namespace

namespace {
#define VW 4
#define VNAME v4
#include "gfx3d_simd.inl"
#undef VW
#undef VNAME
#ifdef __wasm__
namespace v8 = v4;  // no 8-wide path: simd_width() never returns 8 here
#else
#pragma clang attribute push(__attribute__((target("avx2"))), apply_to = function)
#define VW 8
#define VNAME v8
#include "gfx3d_simd.inl"
#undef VW
#undef VNAME
#pragma clang attribute pop
#endif

#ifdef __wasm__
int g_simd;
int simd_width() {
    if (!g_simd) g_simd = 4;
    return g_simd;
}
#else
void cpuid(u32 leaf, u32 *r) {
    __asm__ volatile("cpuid" : "=a"(r[0]), "=b"(r[1]), "=c"(r[2]), "=d"(r[3]) : "a"(leaf), "c"(0));
}
int g_simd;
int simd_width() {
    if (g_simd) return g_simd;
    u32 r[4], lo, hi;
    g_simd = 4;
    cpuid(0, r);
    const u32 leaves = r[0];
    cpuid(1, r);
    if (leaves >= 7 && (r[2] >> 27 & 1) && (r[2] >> 28 & 1)) {  // AVX, and the system saves its registers
        __asm__ volatile("xgetbv" : "=a"(lo), "=d"(hi) : "c"(0));
        cpuid(7, r);
        if ((lo & 6) == 6 && (r[1] >> 5 & 1)) g_simd = 8;
    }
    return g_simd;
}
#endif

// ---------------------------------------------------------------- one polygon on one line
struct SlowArg { Worker *w; const RPoly *p; Across<false> *at; };
void slow_pixel(void *self, int x) {
    SlowArg *s = (SlowArg *) self;
    do_pixel<false>(*s->w, *s->p, *s->at, x, 0, 31);
}

void inside_vector(Worker &w, const RPoly &p, Across<false> &at, const Ends &l, const Ends &r, int x, int end) {
    VSpan s;
    s.x0 = (float) at.x0;
    s.len = (float) at.len;
    s.inv = at.inv;
    s.wl = l.fw;
    s.wr = r.fw;
    s.persp = !at.linear;
    s.zl = l.fz;
    s.zd = r.fz - l.fz;
    s.flat_color = true;
    for (int i = 0; i < 5; i++) {
        s.al[i] = l.fa[i] + (i < 3 ? 0.01f : 0.015f);
        s.ad[i] = r.fa[i] - l.fa[i];
        if (i < 3) {
            s.flat_color &= s.ad[i] == 0;
            s.flat[i] = (s32) s.al[i] >> 3;
        }
    }
    s.wbuffer = p.wbuffer;
    s.aa = sc.aa;
    s.may_blend = p.may_blend;
    s.highlight = sc.highlight;
    s.blend_on = sc.blend_on;
    s.soft_depth = p.attr & 0x800;
    s.mode = p.mode;
    s.depth_mode = p.depth_mode;
    s.attr = p.pixel_attr;
    s.soft_id = p.soft_id;
    s.alpha = p.alpha;
    s.alpha_ref = sc.alpha_ref;
    s.tex = p.tex ? p.tex->px : nullptr;
    s.tw = p.tex ? p.tex->w : 0;
    s.th = p.tex ? p.tex->h : 0;
    s.tw_shift = p.tex ? p.tex->shift : 0;
    s.wrap_s = p.wrap_s;
    s.wrap_t = p.wrap_t;
    s.toon = sc.toon;
    s.col = w.cur.col[0];
    s.dep = w.cur.dep[0];
    s.att = w.cur.att[0];
    SlowArg arg = {&w, &p, &at};
    s.self = &arg;
    s.slow = slow_pixel;
    if (g_simd == 8) v8::inside(s, x, end);
    else v4::inside(s, x, end);
}

template <bool EX> void poly_line(Worker &w, const RPoly &p, int y) {
    const Edge *el = nullptr, *er = nullptr;
    Ends vl, vr;
    s32 xl, xr, bl_x = 0, br_x = 0;
    if (p.line) {
        const PVert &a = sc.v[p.left], &b = sc.v[p.right];
        xl = a.x;
        xr = b.x;
        vertex_values(a, vl);
        vertex_values(b, vr);
    } else {
        for (el = &sc.e[p.left]; y >= el->last; el++) {}
        for (er = &sc.e[p.right]; y >= er->last; er++) {}
        if (el->a < 0 || er->a < 0) return;
        xl = edge_x(*el, edge_pos(*el, y));
        xr = edge_x(*er, edge_pos(*er, y));
        edge_values<EX>(*el, y, p.wbuffer, vl);
        edge_values<EX>(*er, y, p.wbuffer, vr);
        bl_x = sc.v[el->b].x;
        br_x = sc.v[er->b].x;
    }
    const s32 il = el ? el->inc : 0, ir = er ? er->inc : 0;
    // An upright right edge does not include its own column
    if (!ir && (il || xl != xr) && xr) xr--;

    const bool swapped = xl > xr;  // the edges cross
    s32 len_l, len_r;
    u32 cov_l, cov_r;
    if (swapped) {
        edge_cover(er, y, true, true, &len_l, &cov_l);
        edge_cover(el, y, false, true, &len_r, &cov_r);
        s32 t = xl;
        xl = xr;
        xr = t;
        Ends tv = vl;
        vl = vr;
        vr = tv;
    } else {
        edge_cover(el, y, false, false, &len_l, &cov_l);
        edge_cover(er, y, true, false, &len_r, &cov_r);
    }
    if (xl >= sc.w) return;

    // Which edges are drawn. Always both with anti-aliasing, edge marking, blended and wire frame polygons.
    bool fill_l = true, fill_r = true;
    if (p.alpha && (p.alpha == 31 || !sc.blend_on) && !sc.aa && !sc.edge_mark) {
        const bool flat_l = el && el->flat, flat_r = er && er->flat, neg_l = el && el->neg, neg_r = er && er->neg;
        const bool last = !p.line && y == p.bottom - 1 && bl_x != br_x;
        if (swapped) {
            fill_l = neg_r || !flat_r || (last && flat_r);
            fill_r = (!neg_l && flat_l) || (!(neg_l && flat_l) && !ir) || (last && flat_l);
        } else {
            fill_l = neg_l || !flat_l || (last && flat_l) || (il == ir && xl + len_l == xr + 1);
            fill_r = (!neg_r && flat_r) || !ir || (last && flat_r);
        }
    }

    u32 yedge = 0;
    if (y == p.top) yedge = 4;
    else if (y == p.bottom - 1) yedge = 8;

    const s32 end = xr + 1, stop = imin(end, sc.w);
    Across<EX> at;
    at.start(p, xl, end, vl, vr);
    const s32 left_end = imin(xl + len_l, stop), right_start = imin(end - len_r, stop);
    s32 x = imax(xl, 0);

    if (p.mask) {
        if (!w.mask_before) memset(w.stencil, 0, (size_t) sc.w);
        w.mask_before = true;
        if ((p.wire ? 31 : p.alpha) <= sc.alpha_ref) return;
        if (!fill_l) x = imax(x, left_end);
        for (; x < left_end; x++) mask_pixel<EX>(w, p, at, x);
        if (p.wire && !yedge) x = imax(x, right_start);
        for (; x < right_start; x++) mask_pixel<EX>(w, p, at, x);
        if (fill_r) for (; x < stop; x++) mask_pixel<EX>(w, p, at, x);
        return;
    }
    w.mask_before = false;

    // GUESS: on flat edges the coverage goes on only after a pixel that was drawn. This is what melonDS does and all
    // recorded frames need it; not known for the real console.
    if (fill_l) {
        u32 pos = cov_l >> 12 & 0x3ff;
        if (pos == 0x3ff) pos = 0;
        for (; x < left_end; x++) {
            u32 c = cov_l >> 31 ? (u32) imin((int) (pos >> 5), 31) : cov_l;
            if (do_pixel<EX>(w, p, at, x, yedge | 1, c)) pos += cov_l & 0x3ff;
        }
    } else {
        x = imax(x, left_end);
    }

    if (p.wire && !yedge) {
        x = imax(x, right_start);
    } else if (!EX && !yedge && !p.shadow && !p.wire && g_simd > 1) {
        if (x < right_start) {
            inside_vector(w, p, (Across<false> &) at, vl, vr, x, right_start);
            x = right_start;
        }
    } else {
        for (; x < right_start; x++) do_pixel<EX>(w, p, at, x, yedge, 31);
    }

    if (fill_r) {
        u32 pos = cov_r >> 12 & 0x3ff;
        if (pos == 0x3ff) pos = 0;
        for (; x < stop; x++) {
            u32 c = cov_r >> 31 ? (u32) imax(31 - (int) (pos >> 5), 0) : cov_r;
            if (do_pixel<EX>(w, p, at, x, yedge | 2, c)) pos += cov_r & 0x3ff;
        }
    }
}

// ---------------------------------------------------------------- lines
void clear_line(Line &l, int y) {
    const int n = sc.w, pad = sc.reach;
    if (sc.clear_image) {
        int ty = ((y / sc.scale) + (g_regs.clear_offset >> 8)) & 0xff;
        for (int x = 0; x < n; x++) {
            int dsx = x / sc.scale - sc.extra;
            int at = ty << 9 | ((dsx + (g_regs.clear_offset & 0xff)) & 0xff) << 1;
            u16 c, z;
            memcpy(&c, g_texmem + 0x40000 + at, 2);
            memcpy(&z, g_texmem + 0x60000 + at, 2);
            l.col[0][x] = rgb6(c) | (c & 0x8000 ? 31u << 24 : 0);
            l.dep[0][x] = (z & 0x7fffu) * 0x200 + 0x1ff;
            l.att[0][x] = (sc.clear_attr & 0x3f000000) | (z & 0x8000);
        }
    } else if (g_simd == 8) {
        v8::fill(l.col[0], sc.clear_color, n);
        v8::fill(l.dep[0], sc.clear_depth, n);
        v8::fill(l.att[0], sc.clear_attr, n);
    } else {
        v4::fill(l.col[0], sc.clear_color, n);
        v4::fill(l.dep[0], sc.clear_depth, n);
        v4::fill(l.att[0], sc.clear_attr, n);
    }
    for (int i = 1; i <= pad; i++) {  // outside the screen, seen by edge marking
        l.dep[0][-i] = l.dep[0][n - 1 + i] = sc.clear_depth;
        l.att[0][-i] = l.att[0][n - 1 + i] = sc.clear_attr;
    }
}

void row(const Worker &w, int y, Line &l) {
    u32 *base = w.mem + (size_t) ((y + w.rows) % w.rows) * 6 * (size_t) w.row_len + 32;
    for (int k = 0; k < 2; k++) {
        l.col[k] = base + k * w.row_len;
        l.dep[k] = base + (2 + k) * w.row_len;
        l.att[k] = base + (4 + k) * w.row_len;
    }
}

void mark_edges(const Worker &w, Line &l, int y) {
    const int d = sc.reach;
    Line up, down;
    row(w, y - d, up);
    row(w, y + d, down);
    const bool has_up = y - d >= 0, has_down = y + d < sc.h;
    for (int x = 0; x < sc.w; x++) {
        u32 a = l.att[0][x];
        // Above scale 1 the mark is as thick as a DS pixel, so it reaches pixels that are not on the edge itself
        if (d == 1 && !(a & 15)) continue;
        const u32 id = a >> 24, z = l.dep[0][x];
        const u32 n_att[4] = {l.att[0][x - d], l.att[0][x + d], has_up ? up.att[0][x] : sc.clear_attr, has_down ? down.att[0][x] : sc.clear_attr};
        const u32 n_dep[4] = {l.dep[0][x - d], l.dep[0][x + d], has_up ? up.dep[0][x] : sc.clear_depth, has_down ? down.dep[0][x] : sc.clear_depth};
        for (int k = 0; k < 4; k++)
            if (n_att[k] >> 24 != id && z < n_dep[k]) {
                l.col[0][x] = rgb6(g_regs.edge[id >> 3 & 7]) | (l.col[0][x] & 0xff000000);
                l.att[0][x] = (a & ~0x1f00u) | 0x1000;
                break;
            }
    }
}

u32 fog_density(u32 z) {
    u32 start = g_regs.fog_offset * 0x200u;
    int i = 0;
    u32 frac = 0;
    if (z >= start) {
        z = (z - start) >> 2 << (g_regs.cnt >> 8 & 15);
        i = (int) (z >> 17);
        frac = z & 0x1ffff;
        if (i >= 32) i = 32, frac = 0;
    }
    // entry 0 is the density up to the first step, the last one continues
    u32 a = g_regs.fog[i ? i - 1 : 0], b = g_regs.fog[imin(i, 31)];
    u32 d = (a * (0x20000 - frac) + b * frac) >> 17;
    return d >= 127 ? 128 : d;
}

void add_fog(Line &l) {
    const u32 fog = rgb6(g_regs.fog_color), fa = g_regs.fog_color >> 16 & 31;
    const bool only_alpha = g_regs.cnt & 0x40;
    u32 last_z = 0xffffffff, d = 0;
    for (int x = 0; x < sc.w; x++)
        for (int k = 0; k < 2; k++) {
            if (k && !(sc.aa && (l.att[0][x] & 15))) break;
            if (!(l.att[k][x] & 0x8000)) continue;
            if (l.dep[k][x] != last_z) d = fog_density(last_z = l.dep[k][x]);
            u32 c = l.col[k][x], r = c & 0xffffff;
            if (!only_alpha) {
                r = 0;
                for (int i = 0; i < 24; i += 8) r |= ((fog >> i & 63) * d + (c >> i & 63) * (128 - d)) >> 7 << i;
            }
            l.col[k][x] = r | (fa * d + (c >> 24) * (128 - d)) >> 7 << 24;
        }
}

void smooth_edges(Line &l) {
    for (int x = 0; x < sc.w; x++) {
        u32 a = l.att[0][x];
        if (!(a & 15)) continue;
        u32 cov = a >> 8 & 31;
        if (cov == 31) continue;
        u32 top = l.col[0][x], low = l.col[1][x];
        if (!cov) {
            l.col[0][x] = low;
            continue;
        }
        cov++;
        u32 r = top & 0xffffff, la = low >> 24;
        if (la) {
            r = 0;
            for (int i = 0; i < 24; i += 8) r |= ((top >> i & 63) * cov + (low >> i & 63) * (32 - cov)) >> 5 << i;
        }
        l.col[0][x] = r | ((top >> 24) * cov + la * (32 - cov)) >> 5 << 24;
    }
}

Worker g_worker[Pool::MAX];
int g_band_lines;
Buf<s32> g_band_first, g_band_poly;  // polygons that touch each group of lines, in draw order

void draw_line(Worker &w, int y, int band) {
    Line &l = w.cur;
    row(w, y, l);
    clear_line(l, y);
    w.mask_before = false;
    memset(w.stencil, 0, (size_t) sc.w);  // GUESS: a shadow without a mask on its line draws nothing
    const s32 *p = g_band_poly.p + g_band_first[band], *e = g_band_poly.p + g_band_first[band + 1];
    for (; p < e; p++) {
        const RPoly &r = sc.p[*p];
        if (y < r.top || y >= r.bottom) continue;
        if (sc.exact) poly_line<true>(w, r, y);
        else poly_line<false>(w, r, y);
    }
}

void band_job(void *, int band, int thread) {
    Worker &w = g_worker[thread];
    const int y0 = band * g_band_lines, y1 = imin(y0 + g_band_lines, sc.h), more = sc.edge_mark ? sc.reach : 0;
    int drawn = imax(0, y0 - more);
    for (int y = y0; y < y1; y++) {
        for (; drawn <= imin(y + more, sc.h - 1); drawn++) draw_line(w, drawn, band);
        Line l;
        row(w, y, l);
        if (sc.edge_mark) mark_edges(w, l, y);
        if (sc.fog) add_fog(l);
        if (sc.aa) smooth_edges(l);
        u32 *out = sc.out + (size_t) y * (size_t) sc.stride;
        if (g_simd == 8) v8::to_bytes(l.col[0], out, sc.w);
        else v4::to_bytes(l.col[0], out, sc.w);
    }
}

void decode_job(void *, int i, int) { decode(*g_to_decode[i]); }

void prepare_workers() {
    int rows = sc.edge_mark ? 2 * sc.reach + 1 : 1, len = (sc.w + 64 + 15) & ~15;
    for (int i = 0; i <= g_pool.running; i++) {
        Worker &w = g_worker[i];
        if (!w.mem || w.rows < rows || w.row_len < len) {
            free(w.mem);
            free(w.stencil);
            w.rows = imax(rows, w.rows);
            w.row_len = imax(len, w.row_len);
            w.mem = (u32 *) malloc((size_t) w.rows * 6 * (size_t) w.row_len * 4 + 256);
            w.stencil = (u8 *) malloc((size_t) w.row_len);
            if (!w.mem || !w.stencil) abort();
        }
    }
}

// Opaque polygons first, sorted by bottom line then top line. Translucent ones after them, sorted too unless the
// game asked for its own order.
void sort_polygons(const List &l) {
    static Buf<s32> tmp;
    const int n = sc.order.n;
    tmp.reserve(n + 1);
    int at = 0;
    for (int soft = 0; soft < 2; soft++) {
        int first = at;
        for (int i = 0; i < n; i++)
            if ((int) (sc.keys[i] >> 16) == soft) sc.order[at++] = i;
        if (soft && l.manual_sort) break;
        for (int shift = 0; shift < 16; shift += 8) {
            int count[257] = {0};
            for (int i = first; i < at; i++) count[(sc.keys[sc.order[i]] >> shift & 255) + 1]++;
            for (int i = 0; i < 256; i++) count[i + 1] += count[i];
            for (int i = first; i < at; i++) tmp[first + count[sc.keys[sc.order[i]] >> shift & 255]++] = sc.order[i];
            memcpy(sc.order.p + first, tmp.p + first, (size_t) (at - first) * sizeof(s32));
        }
    }
}

void render(u32 *out, const gfx3d_view &view) {
    const Regs &r = g_regs;
    simd_width();
    sc.scale = view.scale;
    sc.extra = view.extra;
    sc.still_x = view.still_x, sc.still_y = view.still_y;
    sc.shift_x = (double) view.shift_x / view.scale, sc.shift_y = (double) view.shift_y / view.scale;
    sc.w = (256 + 2 * view.extra) * view.scale;
    sc.h = 192 * view.scale;
    sc.stride = view.stride;
    sc.out = out;
    if (!r.enabled) {
        for (int y = 0; y < sc.h; y++) memset(out + (size_t) y * (size_t) sc.stride, 0, (size_t) sc.w * 4);
        return;
    }
    sc.exact = view.scale == 1 && !view.extra && view.blend >= 1 && !view.shift_x && !view.shift_y;
    sc.tex_on = r.cnt & 1;
    sc.highlight = r.cnt & 2;
    sc.alpha_ref = r.cnt & 4 ? r.alpha_ref : 0;
    sc.blend_on = r.cnt & 8;
    sc.aa = r.cnt & 0x10;
    sc.edge_mark = r.cnt & 0x20;
    sc.fog = r.cnt & 0x80;
    sc.clear_image = r.cnt & 0x4000;
    sc.reach = view.scale;
    sc.clear_color = rgb6(r.clear_color) | (r.clear_color >> 16 & 31) << 24;
    sc.clear_depth = r.clear_depth * 0x200u + 0x1ff;
    sc.clear_attr = r.clear_color & 0x3f008000;
    for (int i = 0; i < 32; i++) sc.toon[i] = rgb6(r.toon[i]);

    g_render_no++;
    sync_texture_memory();
    g_to_decode.n = 0;
    sc.v.n = sc.e.n = sc.p.n = sc.order.n = sc.keys.n = 0;
    const List &l = *g_shown;
    for (int i = 0; i < l.p.n; i++) {
        const Poly &p = l.p[i];
        if (sc.exact ? !(p.flags & PF_SHOWN) || !setup_exact(l, p) : !setup_precise(l, *g_last, p, view.blend)) continue;
        const RPoly &q = sc.p[sc.p.n - 1];
        u32 key = p.key;
        // Polygons outside the DS picture have no key yet
        if (!(p.flags & PF_SHOWN)) key = (u32) (imin(q.bottom / sc.scale, 255) << 8 | q.top / sc.scale);
        int fmt = p.tex >> 26 & 7, alpha = p.attr >> 16 & 31;
        bool soft = (alpha && alpha < 31) || fmt == 1 || fmt == 6;
        sc.keys.add() = key | (u32) soft << 16;
        sc.order.add() = 0;
    }
    sort_polygons(l);

    g_band_lines = 4 * view.scale;
    const int bands = sc.h / g_band_lines, more = sc.edge_mark ? sc.reach : 0;
    g_band_first.n = g_band_poly.n = 0;
    for (int b = 0; b < bands; b++) {
        g_band_first.add() = g_band_poly.n;
        const int y0 = b * g_band_lines - more, y1 = (b + 1) * g_band_lines + more;
        for (int i = 0; i < sc.order.n; i++) {
            const RPoly &q = sc.p[sc.order[i]];
            if (q.top < y1 && q.bottom > y0) g_band_poly.add() = sc.order[i];
        }
    }
    g_band_first.add() = g_band_poly.n;

    g_pool.start();
    prepare_workers();
    if (g_to_decode.n) g_pool.run(decode_job, nullptr, g_to_decode.n);
    g_pool.run(band_job, nullptr, bands);
    if (g_tex_bytes > TEX_KEEP_BYTES) textures_drop(g_list_render < g_render_no - 1 ? g_list_render : g_render_no - 1);
}

}  // namespace

extern "C" void gfx3d_set_threads(int count) {
    Locked lock;
    g_pool.wanted = count <= 0 ? 0 : imin(count, Pool::MAX);
}

extern "C" void gfx3d_shutdown(void) {
    Locked lock;
    g_pool.stop();
}

// For the test program: pixels drawn at once at scale 2 and up. 8, 4, or 1 for the plain code; 0 = best for this PC.
extern "C" void gfx3d_debug_vector_width(int width) {
    g_simd = 0;
    if (width && width < simd_width()) g_simd = width;
}

// For the test program: the polygons of the last exact picture in draw order. Per polygon: vertex count, attributes,
// texture, palette, flags (1 front, 2 translucent, 4 w buffer, 8 shadow mask, 16 shadow), then x y z w r g b s t for
// every vertex. Returns the number of polygons.
extern "C" int gfx3d_debug_polygons(int32_t *out, int max_words) {
    int at = 0, n = 0;
    for (; n < sc.order.n; n++) {
        const RPoly &r = sc.p[sc.order[n]];
        if (at + 5 + r.count * 9 > max_words) break;
        out[at++] = r.count;
        out[at++] = (s32) r.attr;
        out[at++] = (s32) r.tex_param;
        out[at++] = (s32) r.pal;
        out[at++] = r.front | (s32) (sc.keys[sc.order[n]] >> 16) << 1 | r.wbuffer << 2 | r.mask << 3 | r.shadow << 4;
        for (int i = 0; i < r.count; i++) {
            const PVert &v = sc.v[r.vert + i];
            out[at++] = v.x;
            out[at++] = v.y;
            out[at++] = v.z;
            out[at++] = v.w;
            for (int k = 0; k < 5; k++) out[at++] = v.a[k];
        }
    }
    return n;
}
