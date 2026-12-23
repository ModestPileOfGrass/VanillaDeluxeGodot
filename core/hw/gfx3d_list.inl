// The draw list for the graphics card. Included by gfx3d.cpp. First half: notes full precision values while the game
// sends its commands. Second half: makes the list of one frame.

namespace {

// ---------------------------------------------------------------- names
// Every different name is kept once, so pointers to it stay good
const char *keep_name(const char *s) {
    enum { SLOTS = 1024 };
    struct Name { Name *next; char s[17]; };
    static Name *table[SLOTS];
    if (!s || !*s) return "";
    u32 h = 2166136261u;
    for (int i = 0; i < 16 && s[i]; i++) h = (h ^ (u8) s[i]) * 16777619u;
    for (Name *n = table[h % SLOTS]; n; n = n->next)
        if (!strncmp(n->s, s, 16)) return n->s;
    Name *n = (Name *) calloc(1, sizeof(Name));
    if (!n) return "";
    strncpy(n->s, s, 16);
    n->next = table[h % SLOTS];
    table[h % SLOTS] = n;
    return n->s;
}

struct ModelNames {   // of one model file entry, kept for good
    ModelNames *next;
    u64 key;
    int nodes, mats;
    const char *name[1];  // nodes, then materials
};
const ModelNames *names_of(const gfx3d_source_info &info, const void *model) {
    enum { SLOTS = 256 };
    static ModelNames *table[SLOTS];
    ModelNames *&slot = table[(u32) info.key % SLOTS];
    for (ModelNames *n = slot; n; n = n->next)
        if (n->key == info.key && n->nodes == info.node_count) return n;
    const int mats = imax(0, imin(info.mat_count, 256)), count = info.node_count + mats;
    ModelNames *n = (ModelNames *) calloc(1, sizeof(ModelNames) + sizeof(char *) * (size_t) count);
    if (!n) abort();
    n->key = info.key;
    n->nodes = info.node_count;
    n->mats = mats;
    for (int i = 0; i < count; i++) {
        char text[17] = "";
        bool mat = i >= info.node_count;
        if (g_track.calls->name) g_track.calls->name(model, mat, mat ? i - info.node_count : i, text);
        n->name[i] = keep_name(text);
    }
    n->next = slot;
    slot = n;
    return n;
}

// ---------------------------------------------------------------- while the game draws
DMtx to_double(const Mtx &m) {
    DMtx r;
    for (int i = 0; i < 16; i++) r.m[i] = m.m[i] / 4096.0;
    return r;
}

void track_new_list() {
    g_track.mtl = g_track.cam = g_track.model = -1;
    g_track.mtl_dirty = true;
}

void track_reset() {
    TrackState &t = g_track;
    t.proj = to_double(g.proj);
    t.pos = to_double(g.pos);
    t.vec = to_double(g.vec);
    t.tex = to_double(g.tex);
    t.s_proj = to_double(g.s_proj);
    t.s_tex = to_double(g.s_tex);
    for (int i = 0; i < 32; i++) {
        t.s_pos[i] = to_double(g.s_pos[i]);
        t.s_vec[i] = to_double(g.s_vec[i]);
    }
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 3; j++) t.light[i][j] = g.light[i].dir[j] / 512.0;
    for (int j = 0; j < 3; j++) t.col[j] = g.color[j] / 31.0f, t.base[j] = g.color[j];
    t.uv[0] = g.st[0] / 16.0f;
    t.uv[1] = g.st[1] / 16.0f;
    t.lit = 0;
    memset(&t.src, 0, sizeof t.src);
    t.src.node = t.src.mat = t.src.bone = -1;
    track_new_list();
}

void ask_source() {
    gfx3d_source &s = g_track.src;
    memset(&s, 0, sizeof s);
    s.node = s.mat = s.bone = -1;
    s.visible = 1;
    if (g_track.calls) g_track.calls->now(&s);
}

s32 track_camera(Track &l) {
    DMtx view = DIDENTITY;
    if (const s32 *v = g_track.src.view)
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 3; j++) view.m[i * 4 + j] = v[i * 3 + j] / 4096.0;
    for (int i = l.cam.n; i-- > 0;)
        if (!memcmp(&l.cam[i].view, &view, sizeof view) && !memcmp(&l.cam[i].proj, &g_track.proj, sizeof view)) return i;
    TCam &c = l.cam.add();
    c.view = view;
    c.inv = dinverse(view);
    c.proj = g_track.proj;
    return l.cam.n - 1;
}

void track_model(Track &l) {
    const gfx3d_source &s = g_track.src;
    if (!s.model) {
        g_track.model = -1;
        return;
    }
    if (g_track.model >= 0 && l.model[g_track.model].draw == s.draw) return;
    int part = 0;
    for (int i = 0; i < l.model.n; i++) part += l.model[i].res == s.model && l.model[i].object == s.object;
    TModel &m = l.model.add();
    memset((void *) &m, 0, sizeof m);
    m.res = s.model;
    m.render = s.render;
    m.draw = s.draw;
    m.object = s.object;
    m.kind = s.object_kind;
    m.part = (u16) part;
    m.cam = track_camera(l);
    m.base = g_track.pos;
    m.info.file = m.info.index = -1;
    g_track.calls->model(&s, &m.info);
    m.info.node_count = imax(0, imin(m.info.node_count, 256));
    m.names = names_of(m.info, s.model);
    m.first_bone = l.bone.n;
    for (int i = 0; i < m.info.node_count; i++) {
        TBone &b = l.bone.add();
        b.m = m.base;
        b.parent = i < 64 ? m.info.parent[i] : -1;
        b.valid = b.visible = 0;
    }
    g_track.model = l.model.n - 1;
}

void track_before(u32 cmd) {
    const bool matrix = cmd >= 0x10 && cmd <= 0x1c;
    if (!matrix && cmd != 0x40) return;
    Track &l = g_build->t;
    if (!l.on) return;
    ask_source();
    track_model(l);
    if (cmd != 0x40) return;
    const gfx3d_source &s = g_track.src;
    if (g_track.model >= 0 && s.node >= 0 && s.node < l.model[g_track.model].info.node_count)
        l.bone[l.model[g_track.model].first_bone + s.node].visible = 1;
    if (!l.g.n) return;
    const TGroup &q = l.g[l.g.n - 1];
    if (q.model != g_track.model || q.node != s.node || q.mat != s.mat || q.object != s.object) g.new_group = true;
}

void track_matrix(u32 cmd, const u32 *p) {
    TrackState &t = g_track;
    DMtx *on[2] = {nullptr, nullptr};
    switch (g.mode) {
        case 0: on[0] = &t.proj; break;
        case 1: on[0] = &t.pos; break;
        case 2: on[0] = &t.pos; on[1] = cmd == 0x1b ? nullptr : &t.vec; break;
        case 3: on[0] = &t.tex; break;
    }
    DMtx a = DIDENTITY;
    const s32 *q = (const s32 *) p;
    if (cmd == 0x16 || cmd == 0x18) {
        for (int i = 0; i < 16; i++) a.m[i] = q[i] / 4096.0;
    } else if (cmd == 0x17 || cmd == 0x19 || cmd == 0x1a) {
        for (int i = 0; i < (cmd == 0x1a ? 3 : 4); i++)
            for (int j = 0; j < 3; j++) a.m[i * 4 + j] = q[i * 3 + j] / 4096.0;
    } else if (cmd == 0x1b) {
        for (int i = 0; i < 3; i++) a.m[i * 5] = q[i] / 4096.0;
    } else if (cmd == 0x1c) {
        for (int i = 0; i < 3; i++) a.m[12 + i] = q[i] / 4096.0;
    }
    for (DMtx *m : on)
        if (m) *m = cmd <= 0x17 ? a : dmul(a, *m);
}

float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

// Material and lights as they are now, as an entry of the list's table
void track_material(Track &l) {
    TrackState &t = g_track;
    gfx3d_material m;
    memset((void *) &m, 0, sizeof m);
    for (int c = 0; c < 3; c++) {
        m.diffuse[c] = g.dif[c] / 31.0f;
        m.ambient[c] = g.amb[c] / 31.0f;
        m.specular[c] = g.spe[c] / 31.0f;
        m.emission[c] = g.emi[c] / 31.0f;
    }
    t.cam = track_camera(l);
    const DMtx &inv = l.cam[t.cam].inv;
    for (int i = 0; i < 4; i++) {
        if (!(g.attr >> i & 1)) continue;
        m.light_on[i] = 1;
        double w[3];
        dapply(inv, t.light[i][0], t.light[i][1], t.light[i][2], 0, w, 3);
        double len = sqrt(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]);
        for (int c = 0; c < 3; c++) {
            m.light_dir[i][c] = len > 0 ? (float) (w[c] / len) : 0;
            m.light_color[i][c] = g.light[i].col[c] / 32.0f;  // the DS multiplies 5 bit numbers and divides by 32
        }
    }
    m.shine_power = 1;
    if (g.shine_on) {
        m.shine_on = 1;
        for (int i = 0; i < 128; i++) m.shine[i] = g.shine[i] / 256.0f;
        const float half = m.shine[64], full = m.shine[127];
        if (half > 0 && full > half) m.shine_power = logf(half / full) / logf(64 / 127.0f);
        else if (full > 0 && half <= 0) m.shine_power = 16;
    }
    t.mtl_dirty = false;
    t.mtl_lights = g.attr & 15;
    for (int i = l.mtl.n; i-- > 0;)
        if (!memcmp((const void *) &l.mtl[i], (const void *) &m, sizeof m)) {
            t.mtl = i;
            return;
        }
    l.mtl.add() = m;
    t.mtl = l.mtl.n - 1;
}

void track_normal(Track &l) {
    TrackState &t = g_track;
    double n[3];
    dapply(t.vec, g.normal[0] / 512.0, g.normal[1] / 512.0, g.normal[2] / 512.0, 0, n, 3);
    for (int j = 0; j < 3; j++) t.normal[j] = (float) n[j];
    if ((g.teximage >> 30) == 2)
        for (int j = 0; j < 2; j++)
            t.uv[j] = (float) (g.raw_st[j] + (g.normal[0] * t.tex.m[j] + g.normal[1] * t.tex.m[4 + j] + g.normal[2] * t.tex.m[8 + j]) / 512.0) / 16.0f;
    t.lit = 1;
    if (l.on && (t.mtl_dirty || t.mtl < 0 || t.mtl_lights != (g.attr & 15))) track_material(l);

    float col[3];
    for (int c = 0; c < 3; c++) {
        col[c] = g.emi[c] / 31.0f;
        t.base[c] = g.dif[c];
    }
    for (int i = 0; i < 4; i++) {
        if (!(g.attr >> i & 1)) continue;
        const double *d = t.light[i];
        double dot = n[0] * d[0] + n[1] * d[1] + n[2] * d[2], level = 0;
        if (dot > 0) {
            double h = dot + n[2];
            level = h * h / (1 + d[2] > 1e-6 ? 1 + d[2] : 1e-6) - 1;
            level = level < 0 ? 0 : level > 1 ? 1 : level;
        } else {
            dot = 0;
        }
        if (g.shine_on) {
            double at = level * 127;
            int k = (int) at;
            level = (g.shine[k] + (g.shine[imin(k + 1, 127)] - g.shine[k]) * (at - k)) / 256;
        }
        for (int c = 0; c < 3; c++)
            col[c] += (float) (g.light[i].col[c] / 32.0 * ((g.amb[c] + g.dif[c] * dot + g.spe[c] * level) / 31.0));
    }
    for (int c = 0; c < 3; c++) t.col[c] = clamp01(col[c]);
}

void track_vertex(Track &l) {
    TrackState &t = g_track;
    while (l.g.n < g_build->g.n) {
        TGroup &q = l.g.add();
        q.cam = track_camera(l);
        q.model = t.model;
        q.node = t.src.node;
        q.mat = t.src.mat;
        q.object = t.src.object;
        q.kind = t.src.object_kind;
    }
    const double x = g.cur[0] / 4096.0, y = g.cur[1] / 4096.0, z = g.cur[2] / 4096.0;
    double e[4], c[4];
    dapply(t.pos, x, y, z, 1, e, 4);
    dapply(t.proj, e[0], e[1], e[2], e[3], c, 4);
    TVtx &v = l.v.add();
    for (int j = 0; j < 3; j++) v.eye[j] = (float) e[j];
    for (int j = 0; j < 4; j++) v.clip[j] = (float) c[j];
    memcpy(v.uv, t.uv, sizeof v.uv);
    if ((g.teximage >> 30) == 3)
        for (int j = 0; j < 2; j++)
            v.uv[j] = (float) (g.raw_st[j] + x * t.tex.m[j] + y * t.tex.m[4 + j] + z * t.tex.m[8 + j]) / 16.0f;
    memcpy(v.col, t.col, sizeof v.col);
    memcpy(v.base, t.base, 3);
    v.lit = t.lit;
    v.mtl = t.lit ? t.mtl : -1;
    if (t.lit) memcpy(v.normal, t.normal, sizeof v.normal);
    else v.normal[0] = v.normal[1] = v.normal[2] = 0;
}

void track_after(u32 cmd, const u32 *p) {
    TrackState &t = g_track;
    Track &l = g_build->t;
    switch (cmd) {
        case 0x11:
            if (g.mode == 0) t.s_proj = t.proj;
            else if (g.mode == 3) t.s_tex = t.tex;
            else t.s_pos[(g.sp_pos - 1) & 31] = t.pos, t.s_vec[(g.sp_pos - 1) & 31] = t.vec;
            break;
        case 0x12:
        case 0x14:
            if (g.mode == 0) t.proj = t.s_proj;
            else if (g.mode == 3) t.tex = t.s_tex;
            else {
                u32 n = (cmd == 0x12 ? g.sp_pos : p[0]) & 31;
                t.pos = t.s_pos[n];
                t.vec = t.s_vec[n];
            }
            break;
        case 0x13:
            if (g.mode == 0) t.s_proj = t.proj;
            else if (g.mode == 3) t.s_tex = t.tex;
            else t.s_pos[p[0] & 31] = t.pos, t.s_vec[p[0] & 31] = t.vec;
            break;
        case 0x15: case 0x16: case 0x17: case 0x18: case 0x19: case 0x1a: case 0x1b: case 0x1c: track_matrix(cmd, p); break;
        case 0x20:
            for (int c = 0; c < 3; c++) t.col[c] = g.color[c] / 31.0f, t.base[c] = g.color[c];
            t.lit = 0;
            break;
        case 0x21: track_normal(l); break;
        case 0x22:
            for (int j = 0; j < 2; j++) {
                t.uv[j] = g.raw_st[j] / 16.0f;
                if ((g.teximage >> 30) == 1)
                    t.uv[j] = (float) (g.raw_st[0] * t.tex.m[j] + g.raw_st[1] * t.tex.m[4 + j] + t.tex.m[8 + j] + t.tex.m[12 + j]) / 16.0f;
            }
            break;
        case 0x23: case 0x24: case 0x25: case 0x26: case 0x27: case 0x28:
            if (l.on) track_vertex(l);
            break;
        case 0x30:
            t.mtl_dirty = true;
            if (p[0] & 0x8000) {
                for (int c = 0; c < 3; c++) t.col[c] = g.dif[c] / 31.0f, t.base[c] = g.dif[c];
                t.lit = 0;
            }
            break;
        case 0x31: case 0x33: case 0x34: t.mtl_dirty = true; break;
        case 0x32: {
            s32 d[3];
            double e[3];
            unpack_dir(p[0], d);
            dapply(t.vec, d[0] / 512.0, d[1] / 512.0, d[2] / 512.0, 0, e, 3);
            for (int j = 0; j < 3; j++) t.light[p[0] >> 30][j] = -e[j];
            t.mtl_dirty = true;
            break;
        }
        case 0x50: track_new_list(); return;
        default: break;
    }
    // While the model code works on a node, every matrix it leaves is one more step of that node's matrix
    if (cmd >= 0x11 && cmd <= 0x1c && (g.mode == 1 || g.mode == 2) && l.on && t.model >= 0 && t.src.bone >= 0) {
        const TModel &m = l.model[t.model];
        if (t.src.bone < m.info.node_count) {
            TBone &b = l.bone[m.first_bone + t.src.bone];
            b.m = t.pos;
            b.valid = 1;
        }
    }
}


// ---------------------------------------------------------------- textures as RGBA
struct SeenKey { u64 key; gfx3d_image hd; };   // every key given out so far, open addressing
SeenKey *g_seen;
int g_seen_count, g_seen_size;
gfx3d_texture_lookup g_lookup;
void *g_lookup_user;

inline u64 hash_step(u64 h, u32 v) { return (h ^ v) * 0x100000001b3ull; }
const u64 HASH_START = 0xcbf29ce484222325ull;

SeenKey *seen_slot(SeenKey *table, int size, u64 key) {
    u32 i = (u32) (key ^ key >> 32) & (u32) (size - 1);
    while (table[i].key && table[i].key != key) i = (i + 1) & (u32) (size - 1);
    return &table[i];
}

void forget_seen() {
    g_seen_count = 0;
    if (g_seen) memset((void *) g_seen, 0, sizeof(SeenKey) * (size_t) g_seen_size);
}

// The entry of a key. *is_new: it was not known yet
SeenKey *seen_key(u64 key, bool *is_new) {
    if (g_seen_count * 2 >= g_seen_size) {
        int size = g_seen_size ? g_seen_size * 2 : 1024;
        SeenKey *bigger = (SeenKey *) calloc((size_t) size, sizeof(SeenKey));
        if (!bigger) abort();
        for (int i = 0; i < g_seen_size; i++)
            if (g_seen[i].key) *seen_slot(bigger, size, g_seen[i].key) = g_seen[i];
        free(g_seen);
        g_seen = bigger;
        g_seen_size = size;
    }
    SeenKey *s = seen_slot(g_seen, g_seen_size, key);
    *is_new = !s->key;
    if (!s->key) {
        s->key = key;
        g_seen_count++;
    }
    return s;
}

inline u32 widen(u32 c) {  // frame format to bytes, over the full range
    return ((c & 63) * 255 / 63) | ((c >> 8 & 63) * 255 / 63) << 8 | ((c >> 16 & 63) * 255 / 63) << 16 | ((c >> 24) * 255 / 31) << 24;
}

// Transparent texels take the colour of the nearest solid ones, three steps far; the rest gets the average colour
void spread_colors(u32 *px, int w, int h, u8 *state) {
    u64 sum[3] = {0, 0, 0};
    int solid = 0;
    for (int i = 0; i < w * h; i++) {
        state[i] = px[i] >> 24 != 0;
        if (!state[i]) continue;
        solid++;
        for (int c = 0; c < 3; c++) sum[c] += px[i] >> (c * 8) & 255;
    }
    if (!solid || solid == w * h) return;
    const u32 average = (u32) (sum[0] / (u32) solid) | (u32) (sum[1] / (u32) solid) << 8 | (u32) (sum[2] / (u32) solid) << 16;
    for (int step = 1; step <= 3; step++)
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                const int i = y * w + x;
                if (state[i]) continue;
                u32 c[3] = {0, 0, 0}, n = 0;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++) {
                        const int nx = x + dx, ny = y + dy;
                        if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
                        const int k = ny * w + nx;
                        if (!state[k] || state[k] > step) continue;
                        for (int j = 0; j < 3; j++) c[j] += px[k] >> (j * 8) & 255;
                        n++;
                    }
                if (!n) continue;
                state[i] = (u8) (step + 1);
                px[i] = c[0] / n | c[1] / n << 8 | c[2] / n << 16;
            }
    for (int i = 0; i < w * h; i++)
        if (!state[i]) px[i] = average;
}

// Pixels, keys and kind of transparency, after the texture was decoded
void finish_texture(Texture &t) {
    if (t.rgba_made == t.made) return;
    t.rgba_made = t.made;
    const int n = t.w * t.h, fmt = t.tex >> 26 & 7;
    bool holes = false, soft = false;
    for (int i = 0; i < n; i++) {
        const u32 c = widen(t.px[i]), a = c >> 24;
        t.rgba[i] = a ? c : 0;
        holes |= a == 0;
        soft |= a && a != 255;
    }
    t.alpha = soft ? 2 : holes ? 1 : 0;
    t.key = gfx3d_texture_key(t.rgba, t.w, t.h);

    u64 shape = hash_step(hash_step(hash_step(HASH_START, (u32) fmt | (t.tex & 0x20000000)), (u32) t.w), (u32) t.h), pal = HASH_START;
    const u32 addr = (t.tex & 0xffff) << 3, bytes = (u32) (n * BITS_PER_TEXEL[fmt] / 8);
    for (u32 i = 0; i < bytes; i += 4) {
        u32 v;
        memcpy(&v, g_texmem + ((addr + i) & (TEX_SIZE - 1)), 4);
        shape = hash_step(shape, v);
    }
    if (fmt == 5) {
        const u32 info = 0x20000 + ((addr & 0x1ffff) >> 1) + (addr >= 0x40000 ? 0x10000 : 0);
        for (u32 i = 0; i < bytes / 2; i += 2) {
            u16 v;
            memcpy(&v, g_texmem + ((info + i) & (TEX_SIZE - 1)), 2);
            shape = hash_step(shape, v >> 14);
            const u32 p = pal_base(t) + ((v & 0x3fffu) << 2);
            pal = hash_step(pal, pal16(p) | (u32) pal16(p + 2) << 16);
        }
    } else {
        for (u32 i = 0; i < PAL_ENTRIES[fmt]; i++) pal = hash_step(pal, pal16(pal_base(t) + i * 2));
    }
    t.shape = shape;
    t.palette = PAL_ENTRIES[fmt] || fmt == 5 ? pal : 0;
    if (t.alpha) spread_colors(t.rgba, t.w, t.h, (u8 *) (t.rgba + n));
}

Buf<Texture *> g_to_finish;
void finish_job(void *, int i, int) {
    Texture &t = *g_to_finish[i];
    for (int k = 0; k < g_to_decode.n; k++)
        if (g_to_decode[k] == &t) decode(t);
    finish_texture(t);
}
void finish_textures() {
    for (int i = 0; i < g_to_finish.n; i++) {
        Texture &t = *g_to_finish[i];
        if (t.rgba) continue;
        const size_t n = (size_t) t.w * (size_t) t.h;
        t.rgba = (u32 *) malloc(n * 5);  // pixels, and a byte per pixel for spread_colors
        if (!t.rgba) abort();
        g_tex_bytes += n * 4;
    }
    if (!g_to_finish.n) return;
    g_pool.start();
    g_pool.run(finish_job, nullptr, g_to_finish.n);
}

}  // namespace

extern "C" uint64_t gfx3d_texture_key(const uint32_t *pixels, int w, int h) {
    u64 k = hash_step(hash_step(HASH_START, (u32) w), (u32) h);
    for (int i = 0; i < w * h; i++) k = hash_step(k, pixels[i] >> 24 ? pixels[i] : 0);
    return k ? k : 1;
}

namespace {

// ---------------------------------------------------------------- one frame
struct ListState {
    gfx3d_list_options opt = {1, 0.02f, 0, 0.5f, 1};
    Buf<gfx3d_vertex> v;
    Buf<u32> index;
    Buf<gfx3d_batch> batch;
    Buf<gfx3d_texture> tex;
    Buf<gfx3d_material> mtl;
    Buf<gfx3d_camera> cam;
    Buf<gfx3d_model> model;
    Buf<gfx3d_bone> bone;
    gfx3d_list out;

    // work space
    struct Piece {             // a polygon on its way into a batch
        s32 poly, batch;
        const Texture *tex;
        float lo[2], hi[2];    // box on the DS picture
        float z0, z1;          // depth
        float r[4];            // smallest and largest u and v
        u8 rect, flat, exact, tri;
    };
    Buf<Piece> piece;
    Buf<s32> start, sorted, mark, place;
    Buf<s32> prev_cam;
    int mark_no;
    // depth
    bool from_w;
    float near_w;
} ls;

struct BatchState {   // what must be equal inside a batch
    u32 hash;         // of the rest
    s32 tex, mtl, cam, model, node, mat;
    u32 object, attr, wrap, rect;
    u8 vp[4];
};
Buf<BatchState> g_state;

inline double cam_dot(const double *v, const DMtx &m, int row) { return v[0] * m.m[row * 4] + v[1] * m.m[row * 4 + 1] + v[2] * m.m[row * 4 + 2]; }

inline u32 pack_color(const float *c) {
    u32 r = 0x40000000;
    for (int i = 0; i < 3; i++) r |= (u32) (clamp01(c[i]) * 255 + 0.5f) << (i * 8);
    return r;
}

// Clip position on the whole picture with depth 0..w, smaller is nearer
void place_clip(const float *c, const u8 *vp, float *r) {
    r[0] = c[0];
    r[1] = c[1];
    r[3] = c[3];
    r[2] = ls.from_w ? c[3] - ls.near_w : (c[2] + c[3]) * 0.5f;
    if (vp[0] || vp[1] || vp[2] != 255 || vp[3] != 191) {
        Port p = port_of(vp);
        r[0] = c[0] * (float) p.w / 256 + c[3] * ((float) (2 * p.x + p.w) / 256 - 1);
        r[1] = c[1] * (float) p.h / 192 + c[3] * (1 - (float) (2 * p.y + p.h) / 192);
    }
}

void copy_matrix(float *out, const DMtx &m) {
    for (int i = 0; i < 16; i++) out[i] = (float) m.m[i];
}
void copy_affine(float *out, const DMtx &m) {
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 3; j++) out[i * 3 + j] = (float) m.m[i * 4 + j];
}

// The eye-to-clip matrix with the depth of place_clip
void copy_projection(float *out, const DMtx &proj) {
    DMtx m = proj;
    for (int i = 0; i < 4; i++) m.m[i * 4 + 2] = ls.from_w ? proj.m[i * 4 + 3] - (i == 3 ? ls.near_w : 0) : (proj.m[i * 4 + 2] + proj.m[i * 4 + 3]) * 0.5;
    copy_matrix(out, m);
}

// Depth by distance: with one perspective for the whole frame z / w has the same order as w. Else depth is made from w.
void choose_depth(const List &l) {
    ls.from_w = false;
    ls.near_w = 0;
    if (!l.wbuffer) return;
    const Track &t = l.t;
    bool one = true;
    for (int i = 0; i < t.cam.n; i++)
        one &= t.cam[i].proj.m[11] < 0 && !memcmp(&t.cam[i].proj, &t.cam[0].proj, sizeof(DMtx));
    if (one) return;
    float w = 1e30f;
    for (int i = 0; i < l.p.n; i++)
        for (int k = 0; k < l.p[i].n; k++) {
            float c = t.v[l.p[i].v[k]].clip[3];
            if (c > 0 && c < w) w = c;
        }
    ls.from_w = true;
    ls.near_w = w * 0.999f;
}

// Drops what can never be seen, measures the rest
bool measure(const List &l, const Poly &p, ListState::Piece &q) {
    const Track &t = l.t;
    if (!(p.attr & 0x1000))
        for (int i = 0; i < p.n; i++)
            if (l.v[p.v[i]].pos[2] > l.v[p.v[i]].pos[3]) return false;  // reaches the far plane: hidden as a whole
    int out[6] = {0, 0, 0, 0, 0, 0}, behind = 0;
    q.lo[0] = q.lo[1] = q.z0 = 1e9f;
    q.hi[0] = q.hi[1] = q.z1 = -1e9f;
    q.r[0] = q.r[1] = 1e9f;
    q.r[2] = q.r[3] = -1e9f;
    for (int i = 0; i < p.n; i++) {
        const TVtx &v = t.v[p.v[i]];
        float c[4];
        place_clip(v.clip, p.vp, c);
        const float wide = 1 + GFX3D_MAX_EXTRA / 128.0f;
        out[0] += c[0] > c[3] * wide;
        out[1] += c[0] < -c[3] * wide;
        out[2] += c[1] > c[3];
        out[3] += c[1] < -c[3];
        out[4] += c[2] > c[3];
        out[5] += c[2] < 0;
        for (int j = 0; j < 2; j++) {
            q.r[j] = fminf(q.r[j], v.uv[j]);
            q.r[2 + j] = fmaxf(q.r[2 + j], v.uv[j]);
        }
        if (c[3] <= 1e-6f) {
            behind++;
            continue;
        }
        const float x = (c[0] / c[3] + 1) * 128, y = (1 - c[1] / c[3]) * 96, z = c[2] / c[3];
        q.lo[0] = fminf(q.lo[0], x);
        q.hi[0] = fmaxf(q.hi[0], x);
        q.lo[1] = fminf(q.lo[1], y);
        q.hi[1] = fmaxf(q.hi[1], y);
        q.z0 = fminf(q.z0, z);
        q.z1 = fmaxf(q.z1, z);
    }
    for (int o : out)
        if (o == p.n) return false;
    if (behind) {  // partly behind the camera: could be anywhere
        q.lo[0] = q.lo[1] = -1000;
        q.hi[0] = q.hi[1] = 1000;
        q.z0 = 0;
        q.z1 = 1;
    }
    q.flat = q.z1 - q.z0 < 1e-6f;

    // A rectangle cut out of a texture: every corner uses the smallest or largest u and v
    const Group &gr = l.g[t.v.n ? l.v[p.v[0]].group : 0];
    q.rect = q.exact = 0;
    if (p.n == 4 && (gr.count == 4 || l.t.g[l.v[p.v[0]].group].model < 0)) {
        const float w = (float) (8 << (p.tex >> 20 & 7)), h = (float) (8 << (p.tex >> 23 & 7)), e = 0.02f;
        bool ok = q.r[0] > -e && q.r[1] > -e && q.r[2] < w + e && q.r[3] < h + e && q.r[2] - q.r[0] > e && q.r[3] - q.r[1] > e;
        for (int i = 0; i < 4 && ok; i++) {
            const float *uv = t.v[p.v[i]].uv;
            for (int j = 0; j < 2; j++) ok &= uv[j] - q.r[j] < e || q.r[2 + j] - uv[j] < e;
        }
        q.rect = ok;
        if (ok && !behind) {
            const float *a = t.v[p.v[0]].clip, *b = t.v[p.v[1]].clip, *c = t.v[p.v[2]].clip;
            const float *ua = t.v[p.v[0]].uv, *ub = t.v[p.v[1]].uv, *uc = t.v[p.v[2]].uv;
            const float px[4] = {(b[0] / b[3] - a[0] / a[3]) * 128, (a[1] / a[3] - b[1] / b[3]) * 96,
                                 (c[0] / c[3] - b[0] / b[3]) * 128, (b[1] / b[3] - c[1] / c[3]) * 96};
            const float uv[4] = {ub[0] - ua[0], ub[1] - ua[1], uc[0] - ub[0], uc[1] - ub[1]};
            q.exact = 1;
            for (int i = 0; i < 4; i++) q.exact &= fabsf(fabsf(px[i]) - fabsf(uv[i])) < 0.1f;
        }
    }
    return true;
}

// ---------------------------------------------------------------- batches
bool same_state(const BatchState &a, const BatchState &b) { return a.hash == b.hash && !memcmp((const void *) &a, (const void *) &b, sizeof a); }

// Solid polygons may change places unless one could hide the other only because it came first: equal depth
bool tied(const gfx3d_batch &b, float z0, float z1, const ListState::Piece &q, bool equal) {
    if (q.hi[0] <= b.box[0] || q.lo[0] >= b.box[2] || q.hi[1] <= b.box[1] || q.lo[1] >= b.box[3]) return false;
    if (q.z1 < z0 - 1e-5f || q.z0 > z1 + 1e-5f) return false;
    return equal || b.depth_equal || q.flat || b.flat;
}

struct DepthRange { float z0, z1; };
Buf<DepthRange> g_range;

int batch_for(const List &l, ListState::Piece &q, int order) {
    const Poly &p = l.p[q.poly];
    const Vtx &first = l.v[p.v[0]];
    const TGroup &from = l.t.g[first.group];
    const int mode = p.attr >> 4 & 3, alpha = p.attr >> 16 & 31, fmt = p.tex >> 26 & 7;
    const bool soft = (alpha && alpha < 31) || fmt == 1 || fmt == 6;
    BatchState s;
    memset((void *) &s, 0, sizeof s);
    s.tex = q.tex ? q.tex->list_no : -1;
    s.mtl = -1;
    for (int i = 0; i < p.n; i++)
        if (l.t.v[p.v[i]].mtl >= 0) s.mtl = l.t.v[p.v[i]].mtl;
    s.cam = from.cam;
    s.model = from.model;
    s.node = from.node;
    s.mat = from.mat;
    s.object = from.object;
    s.attr = p.attr & 0x3f1fc8f0;                 // not: lights (in the material), far and one dot rules
    s.wrap = p.tex >> 16 & 15;
    s.rect = q.rect | q.exact << 1;
    memcpy(s.vp, p.vp, 4);
    const u32 *words = (const u32 *) (const void *) &s;
    u32 hash = 1;
    for (size_t i = 1; i < sizeof s / 4; i++) hash = mix(hash, words[i]);
    s.hash = hash;

    const bool equal = p.attr & 0x4000;
    if (soft || mode == 3 || !ls.opt.merge) {
        const bool part_begun = soft ? ls.batch.n > ls.out.first_soft : ls.batch.n > 0;
        if (part_begun && same_state(g_state[ls.batch.n - 1], s)) return ls.batch.n - 1;
    } else {
        for (int i = ls.batch.n; i-- > 0;) {
            if (same_state(g_state[i], s)) return i;
            if (tied(ls.batch[i], g_range[i].z0, g_range[i].z1, q, equal)) break;
        }
    }
    g_state.add() = s;
    DepthRange &r = g_range.add();
    r.z0 = 1e9f;
    r.z1 = -1e9f;
    gfx3d_batch &b = ls.batch.add();
    memset((void *) &b, 0, sizeof b);
    b.texture = (s16) s.tex;
    b.material = (s16) s.mtl;
    b.camera = (s16) s.cam;
    b.model = (s16) s.model;
    b.node = (s16) s.node;
    b.mat = (s16) s.mat;
    b.node_name = b.mat_name = "";
    if (s.model >= 0) {
        const ModelNames *n = l.t.model[s.model].names;
        if (s.node >= 0 && s.node < n->nodes) b.node_name = n->name[s.node];
        if (s.mat >= 0 && s.mat < n->mats) b.mat_name = n->name[n->nodes + s.mat];
    }
    b.object = from.object;
    b.object_kind = from.kind;
    b.mode = (u8) (mode == 2 && (g_regs.cnt & 2) ? GFX3D_HIGHLIGHT : mode == 3 ? GFX3D_SHADOW : mode == 2 ? GFX3D_TOON : mode);
    b.wire = alpha == 0;
    b.alpha = alpha ? alpha / 31.0f : 1;
    b.id = p.attr >> 24 & 63;
    b.kind = (u8) (mode == 3 ? (b.id ? GFX3D_SHADOW_DRAW : GFX3D_SHADOW_MASK) : soft ? GFX3D_SOFT : q.tex && q.tex->alpha ? GFX3D_CUTOUT : GFX3D_SOLID);
    b.wrap_s = (u8) (!(s.wrap & 1) ? GFX3D_CLAMP : s.wrap & 4 ? GFX3D_MIRROR : GFX3D_REPEAT);
    b.wrap_t = (u8) (!(s.wrap & 2) ? GFX3D_CLAMP : s.wrap & 8 ? GFX3D_MIRROR : GFX3D_REPEAT);
    b.faces = (u8) ((p.attr >> 7 & 1) * GFX3D_FRONT | (p.attr >> 6 & 1) * GFX3D_BACK);
    b.depth_equal = equal;
    b.depth_write = mode == 3 ? 0 : !soft || (p.attr & 0x800);
    b.fog = p.attr >> 15 & 1;
    b.rect = q.rect;
    b.pixel_exact = q.exact;
    b.flat = 1;
    const Port port = port_of(p.vp);
    b.clipped = port.x != 0 || port.y != 0 || port.w != 256 || port.h != 192;
    b.clip_rect[0] = (s16) port.x;
    b.clip_rect[1] = (s16) port.y;
    b.clip_rect[2] = (s16) port.w;
    b.clip_rect[3] = (s16) port.h;
    b.box[0] = b.box[1] = 1e9f;
    b.box[2] = b.box[3] = -1e9f;
    b.order = (u32) order;
    return ls.batch.n - 1;
}

// ---------------------------------------------------------------- vertices
struct Before {              // the last frame, for blending
    const List *l;           // NULL = nothing to blend with
};

struct Corner { s32 vi, piece; };
Buf<Corner> g_corner;            // what every vertex of the list is made from
const List *g_corner_list;
Before g_corner_before;

void make_vertex(const List &l, const Before &before, const Poly &p, s32 vi, const ListState::Piece &q, gfx3d_vertex &o) {
    const TVtx &v = l.t.v[vi];
    const Group &gr = l.g[l.v[vi].group];
    const TCam &cam = l.t.cam[l.t.g[l.v[vi].group].cam];
    place_clip(v.clip, p.vp, o.clip);
    if (p.attr & 0x4000) o.clip[2] = fmaxf(0, o.clip[2] - o.clip[3] / 32768);
    double w[3];
    dapply(cam.inv, v.eye[0], v.eye[1], v.eye[2], 1, w, 3);
    for (int j = 0; j < 3; j++) o.pos[j] = (float) w[j];
    o.color = pack_color(v.col);
    const float base[3] = {v.base[0] / 31.0f, v.base[1] / 31.0f, v.base[2] / 31.0f};
    o.base = pack_color(base);
    o.flags = 0x40000000 | (v.lit ? GFX3D_V_LIT : 0);
    auto turn_normal = [](const DMtx &inv, const float *n, float *r) {
        double d[3];
        dapply(inv, n[0], n[1], n[2], 0, d, 3);
        const double len = sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        for (int j = 0; j < 3; j++) r[j] = len > 1e-9 ? (float) (d[j] / len) : 0;
        return len > 1e-9;
    };
    if (turn_normal(cam.inv, v.normal, o.normal)) o.flags |= GFX3D_V_NORMAL;
    o.uv[0] = v.uv[0];
    o.uv[1] = v.uv[1];
    const float tw = q.tex ? (float) q.tex->w : 0, th = q.tex ? (float) q.tex->h : 0;
    o.uv_rect[0] = q.rect ? q.r[0] : 0;
    o.uv_rect[1] = q.rect ? q.r[1] : 0;
    o.uv_rect[2] = q.rect ? q.r[2] : tw;
    o.uv_rect[3] = q.rect ? q.r[3] : th;

    memcpy(o.prev_clip, o.clip, sizeof o.clip);
    memcpy(o.prev_pos, o.pos, sizeof o.pos);
    memcpy(o.prev_normal, o.normal, sizeof o.normal);
    memcpy(o.prev_uv, o.uv, sizeof o.uv);
    o.prev_color = o.color;
    if (before.l && gr.prev >= 0) {
        const List &b = *before.l;
        const s32 bi = b.g[gr.prev].first + (vi - gr.first);
        const TVtx &u = b.t.v[bi];
        const s32 bcam = b.t.g[gr.prev].cam;
        const TCam &old = b.t.cam[bcam];
        place_clip(u.clip, p.vp, o.prev_clip);
        if (p.attr & 0x4000) o.prev_clip[2] = fmaxf(0, o.prev_clip[2] - o.prev_clip[3] / 32768);
        dapply(old.inv, u.eye[0], u.eye[1], u.eye[2], 1, w, 3);
        for (int j = 0; j < 3; j++) o.prev_pos[j] = (float) w[j];
        if (o.flags & GFX3D_V_NORMAL) turn_normal(old.inv, u.normal, o.prev_normal);
        o.prev_color = pack_color(u.col);
        if (gr.same_tex)
            for (int j = 0; j < 2; j++) {
                float d = u.uv[j] - v.uv[j];
                if (p.tex >> (16 + j) & 1) {
                    const float period = (float) (8 << (p.tex >> (20 + j * 3) & 7)) * (p.tex >> (18 + j) & 1 ? 2 : 1);
                    d -= floorf(d / period + 0.5f) * period;
                }
                if (fabsf(d) <= 16) o.prev_uv[j] = v.uv[j] + d;
            }
    }
}

enum { CORNERS_PER_JOB = 256 };
void corner_job(void *, int job, int) {
    const int from = job * CORNERS_PER_JOB, to = imin(from + CORNERS_PER_JOB, g_corner.n);
    for (int i = from; i < to; i++) {
        const ListState::Piece &q = ls.piece[g_corner[i].piece];
        make_vertex(*g_corner_list, g_corner_before, g_corner_list->p[q.poly], g_corner[i].vi, q, ls.v[i]);
    }
}
void make_vertices(const List &l, const Before &before) {
    ls.v.reserve(g_corner.n + 1);
    ls.v.n = g_corner.n;
    g_corner_list = &l;
    g_corner_before = before;
    const int jobs = (g_corner.n + CORNERS_PER_JOB - 1) / CORNERS_PER_JOB;
    if (jobs > 1) g_pool.start();
    g_pool.run(corner_job, nullptr, jobs);
    if (!before.l) return;
    for (int i = 0; i < l.g.n; i++) {
        s32 &c = ls.prev_cam[l.t.g[i].cam];
        if (c < 0 && l.g[i].prev >= 0) c = before.l->t.g[l.g[i].prev].cam;
    }
}

// Splits a square into two triangles that do not cover anything twice
void emit_square(const s32 *v, const List &l, const Poly &p) {
    float x[4], y[4];
    bool safe = true;
    for (int i = 0; i < 4; i++) {
        const float *c = l.t.v[p.v[i]].clip;
        safe &= c[3] > 1e-6f;
        x[i] = safe ? c[0] / c[3] : 0;
        y[i] = safe ? c[1] / c[3] : 0;
    }
    auto area = [&](int a, int b, int c) { return (x[b] - x[a]) * (y[c] - y[a]) - (x[c] - x[a]) * (y[b] - y[a]); };
    int split = 0;
    if (safe && area(0, 1, 2) * area(0, 2, 3) < 0 && area(1, 2, 3) * area(1, 3, 0) > 0) split = 1;  // a dent at 1 or 3
    static const u8 T[2][6] = {{0, 1, 2, 0, 2, 3}, {1, 2, 3, 1, 3, 0}};
    for (u8 k : T[split]) ls.index.add() = (u32) v[k];
}

// ---------------------------------------------------------------- models
// A joint without any movement of its own sends no matrix command: it is where its parent is
void fill_bones(Track &t) {
    for (int i = 0; i < t.model.n; i++) {
        const TModel &m = t.model[i];
        TBone *b = &t.bone[m.first_bone];
        for (int k = 0; k < m.info.step_count; k++) {
            const int n = m.info.step[k];
            if (n >= m.info.node_count || b[n].valid) continue;
            const s32 p = b[n].parent;
            if (p >= 0 && p < m.info.node_count) b[n].m = b[p].m;
            b[n].valid = 1;
        }
    }
}

void export_models(const List &l, const List *before) {
    ls.model.n = ls.bone.n = 0;
    for (int i = 0; i < l.t.model.n; i++) {
        const TModel &m = l.t.model[i];
        const TCam &cam = l.t.cam[m.cam];
        const TModel *old = nullptr;
        if (before)
            for (int k = 0; k < before->t.model.n && !old; k++) {
                const TModel &o = before->t.model[k];
                if (o.res == m.res && o.object == m.object && o.part == m.part && o.info.key == m.info.key) old = &o;
            }
        gfx3d_model &o = ls.model.add();
        memset((void *) &o, 0, sizeof o);
        copy_affine(o.base, dmul(m.base, cam.inv));
        if (old) {
            copy_affine(o.prev_base, dmul(old->base, before->t.cam[old->cam].inv));
            // farther than a movement can be: a jump
            double a[4], b[4];
            dapply(dmul(m.base, cam.proj), 0, 0, 0, 1, a, 4);
            dapply(dmul(old->base, before->t.cam[old->cam].proj), 0, 0, 0, 1, b, 4);
            if (a[3] > 0 && b[3] > 0 && (fabs(a[0] / a[3] - b[0] / b[3]) * 128 > JUMP * 2 || fabs(a[1] / a[3] - b[1] / b[3]) * 96 > JUMP * 2)) old = nullptr;
        }
        if (!old) memcpy(o.prev_base, o.base, sizeof o.base);
        o.key = m.info.key;
        o.file = m.info.file;
        o.index = m.info.index;
        o.name = keep_name(m.info.name);
        o.object = m.object;
        o.object_kind = m.kind;
        o.part = m.part;
        o.camera = (s16) m.cam;
        o.is_new = !old;
        o.bone_scaling = m.info.bone_scaling;
        o.first_bone = ls.bone.n;
        o.bone_count = m.info.node_count;
        for (int k = 0; k < m.info.node_count; k++) {
            const TBone &t = l.t.bone[m.first_bone + k];
            gfx3d_bone &b = ls.bone.add();
            copy_affine(b.m, dmul(t.m, cam.inv));
            memcpy(b.prev_m, b.m, sizeof b.m);
            if (old && t.valid) {
                const TBone &u = before->t.bone[old->first_bone + k];
                if (u.valid) copy_affine(b.prev_m, dmul(u.m, before->t.cam[old->cam].inv));
            }
            b.name = k < m.names->nodes ? m.names->name[k] : "";
            b.parent = (s16) t.parent;
            b.valid = t.valid;
            b.visible = t.visible;
        }
        o.anim_count = imax(0, imin(m.info.anim_count, 6));
        for (int k = 0; k < o.anim_count; k++) {
            gfx3d_anim &a = o.anim[k];
            const auto &s = m.info.anim[k];
            memcpy(a.kind, s.kind, 5);
            a.file = s.file;
            a.index = s.index;
            a.name = keep_name(s.name);
            a.frame = a.prev_frame = (float) s.frame / 4096;
            a.frame_count = s.frame_count;
            a.weight = (float) s.weight / 4096;
            if (!old) continue;
            for (int j = 0; j < old->info.anim_count && j < 6; j++)
                if (old->info.anim[j].res == s.res) {
                    const float f = (float) old->info.anim[j].frame / 4096;
                    if (fabsf(a.frame - f) <= 4) a.prev_frame = f;  // not when it starts over
                }
        }
    }
}

// ---------------------------------------------------------------- putting it together
void take_texture(const Texture *t) {
    Texture &x = *const_cast<Texture *>(t);
    if (x.list_no >= 0) return;
    for (int i = 0; i < ls.tex.n; i++)
        if (ls.tex[i].key == x.key && ls.tex[i].w == x.w && ls.tex[i].h == x.h) {
            x.list_no = i;
            return;
        }
    x.list_no = ls.tex.n;
    gfx3d_texture &o = ls.tex.add();
    memset((void *) &o, 0, sizeof o);
    o.key = x.key;
    o.shape = x.shape;
    o.palette = x.palette;
    o.w = x.w;
    o.h = x.h;
    o.pixels = x.rgba;
    o.format = x.tex >> 26 & 7;
    o.alpha = x.alpha;
    bool is_new;
    SeenKey *s = seen_key(x.key, &is_new);
    o.is_new = is_new;
    if (is_new && g_lookup && !g_lookup(g_lookup_user, &o, &s->hd)) memset((void *) &s->hd, 0, sizeof s->hd);
    o.hd = s->hd;
}

void export_frame_settings(const List &l) {
    gfx3d_list &o = ls.out;
    const Regs &r = g_regs;
    o.frame = l.number;
    o.is_new = g_new_frame;
    o.blend_on = r.cnt >> 3 & 1;
    o.edge_on = r.cnt >> 5 & 1;
    o.alpha_ref = r.cnt & 4 ? r.alpha_ref / 31.0f : 0;
    const u32 c = widen(rgb6(r.clear_color) | (r.clear_color >> 16 & 31) << 24);
    for (int i = 0; i < 4; i++) o.clear_color[i] = (float) (c >> (i * 8) & 255) / 255;
    o.clear_id = r.clear_color >> 24 & 63;
    o.clear_fog = r.clear_color >> 15 & 1;
    o.clear_image = r.cnt >> 14 & 1;
    gfx3d_fog &f = o.fog;
    f.on = r.cnt >> 7 & 1;
    f.alpha_only = r.cnt >> 6 & 1;
    const u32 fc = widen(rgb6(r.fog_color) | (r.fog_color >> 16 & 31) << 24);
    for (int i = 0; i < 4; i++) f.color[i] = (float) (fc >> (i * 8) & 255) / 255;
    f.start = r.fog_offset / 32768.0f;
    f.width = (float) (1 << 19) / (float) (1 << (r.cnt >> 8 & 15)) / (float) (1 << 24);
    for (int i = 0; i < 33; i++) f.table[i] = r.fog[imax(0, i - 1)] >= 127 ? 1 : r.fog[imax(0, i - 1)] / 128.0f;
    for (int i = 0; i < 32; i++) o.toon[i] = widen(rgb6(r.toon[i])) | 0xff000000;
    for (int i = 0; i < 8; i++) o.edge[i] = widen(rgb6(r.edge[i])) | 0xff000000;
    ls.cam.n = 0;
    for (int i = 0; i < l.t.cam.n; i++) {
        gfx3d_camera &k = ls.cam.add();
        const TCam &a = l.t.cam[i];
        copy_matrix(k.view, a.view);
        copy_projection(k.proj, a.proj);
        memcpy(k.prev_view, k.view, sizeof k.view);
        memcpy(k.prev_proj, k.proj, sizeof k.proj);
        k.flat = a.proj.m[3] == 0 && a.proj.m[7] == 0 && a.proj.m[11] == 0;
        k.depth_is_w = l.wbuffer;
    }
}

#include "gfx3d_smooth.inl"

const gfx3d_list *build_draw_list() {
    List &l = *g_shown;
    if (!l.t.on || l.t.v.n != l.v.n) return nullptr;
    const bool can_blend = g_new_frame && g_last != g_shown && g_last->t.on && g_last->t.v.n == g_last->v.n;
    if (can_blend && l.linked != g_last->number) link_frames(*g_last, l);
    const Before before = {can_blend ? g_last : nullptr};

    g_render_no++;
    sync_texture_memory();
    g_to_decode.n = 0;
    ls.piece.n = ls.tex.n = ls.v.n = g_corner.n = ls.index.n = ls.batch.n = g_state.n = g_range.n = 0;
    sc.keys.n = sc.order.n = 0;
    sc.tex_on = g_regs.cnt & 1;
    choose_depth(l);
    ls.prev_cam.n = 0;
    for (int i = 0; i < l.t.cam.n; i++) ls.prev_cam.add() = -1;

    if (g_regs.enabled)
        for (int i = 0; i < l.p.n; i++) {
            const Poly &p = l.p[i];
            ListState::Piece q;
            memset((void *) &q, 0, sizeof q);
            q.poly = i;
            if (!measure(l, p, q)) continue;
            q.tex = sc.tex_on ? find_texture(p.tex, p.pal) : nullptr;
            const int alpha = p.attr >> 16 & 31, fmt = p.tex >> 26 & 7;
            const bool soft = (alpha && alpha < 31) || fmt == 1 || fmt == 6;
            u32 key = p.key;
            if (!(p.flags & PF_SHOWN)) key = (u32) imax(0, imin((int) q.hi[1], 192)) << 8 | (u32) imax(0, imin((int) q.lo[1], 192));
            ls.piece.add() = q;
            sc.keys.add() = key | (u32) soft << 16;
            sc.order.add() = 0;
        }
    for (int i = 0; i < ls.piece.n; i++)
        if (ls.piece[i].tex) const_cast<Texture *>(ls.piece[i].tex)->list_no = -1;
    g_to_finish.n = 0;
    for (int i = 0; i < ls.piece.n; i++) {
        Texture *t = const_cast<Texture *>(ls.piece[i].tex);
        if (!t || t->rgba_made == t->made || t->list_no == -2) continue;
        t->list_no = -2;  // noted
        g_to_finish.add() = t;
    }
    finish_textures();
    sort_polygons(l);

    // which batch each polygon goes to
    ls.out.first_soft = 0x7fffffff;
    for (int i = 0; i < sc.order.n; i++) {
        ListState::Piece &q = ls.piece[sc.order[i]];
        if (q.tex) take_texture(q.tex);
        if (sc.keys[sc.order[i]] >> 16 && ls.out.first_soft == 0x7fffffff) ls.out.first_soft = ls.batch.n;
        q.batch = batch_for(l, q, i);
        gfx3d_batch &b = ls.batch[q.batch];
        DepthRange &r = g_range[q.batch];
        for (int j = 0; j < 2; j++) {
            b.box[j] = fminf(b.box[j], q.lo[j]);
            b.box[2 + j] = fmaxf(b.box[2 + j], q.hi[j]);
        }
        r.z0 = fminf(r.z0, q.z0);
        r.z1 = fmaxf(r.z1, q.z1);
        b.flat &= q.flat;
        b.index_count++;  // polygons for now
    }
    if (ls.out.first_soft > ls.batch.n) ls.out.first_soft = ls.batch.n;

    // polygons in batch order
    ls.start.reserve(ls.batch.n + 1);
    int at = 0;
    for (int i = 0; i < ls.batch.n; i++) {
        ls.start[i] = at;
        at += ls.batch[i].index_count;
    }
    ls.sorted.reserve(sc.order.n + 1);
    for (int i = 0; i < sc.order.n; i++) ls.sorted[ls.start[ls.piece[sc.order[i]].batch]++] = sc.order[i];

    // vertices and triangles
    if (ls.mark.cap < l.v.n) {
        const int old = ls.mark.cap;
        ls.mark.reserve(l.v.n);
        memset(ls.mark.p + old, 0, sizeof(s32) * (size_t) (ls.mark.cap - old));
        ls.place.reserve(l.v.n);
    }
    at = 0;
    for (int i = 0; i < ls.batch.n; i++) {
        gfx3d_batch &b = ls.batch[i];
        const int polys = b.index_count;
        b.first_vertex = g_corner.n;
        b.first_index = ls.index.n;
        if (++ls.mark_no == 0x7fffffff) {
            memset(ls.mark.p, 0, sizeof(s32) * (size_t) ls.mark.cap);
            ls.mark_no = 1;
        }
        for (int k = 0; k < polys; k++, at++) {
            const ListState::Piece &q = ls.piece[ls.sorted[at]];
            const Poly &p = l.p[q.poly];
            const bool own_corners = q.rect || (ls.opt.smooth_normals && wants_normals(b));
            s32 v[4];
            for (int c = 0; c < p.n; c++) {
                const s32 vi = p.v[c];
                if (!own_corners && ls.mark[vi] == ls.mark_no) {
                    v[c] = ls.place[vi];
                    continue;
                }
                v[c] = g_corner.n;
                Corner &made = g_corner.add();
                made.vi = vi;
                made.piece = ls.sorted[at];
                ls.mark[vi] = ls.mark_no;
                ls.place[vi] = v[c];
            }
            if (p.n == 4) emit_square(v, l, p);
            else for (int c = 0; c < 3; c++) ls.index.add() = (u32) v[c];
        }
        b.vertex_count = g_corner.n - b.first_vertex;
        b.index_count = ls.index.n - b.first_index;
    }

    make_vertices(l, before);

    gfx3d_list &o = ls.out;
    o.welded = o.smoothed = 0;
    export_frame_settings(l);
    if (ls.opt.weld) weld_points();
    if (ls.opt.smooth_normals) smooth_normals();
    if (before.l)
        for (int i = 0; i < ls.cam.n; i++) {
            if (ls.prev_cam[i] < 0) continue;
            const TCam &old = before.l->t.cam[ls.prev_cam[i]];
            copy_matrix(ls.cam[i].prev_view, old.view);
            copy_projection(ls.cam[i].prev_proj, old.proj);
        }
    fill_bones(l.t);
    export_models(l, before.l);
    ls.mtl.n = 0;
    for (int i = 0; i < l.t.mtl.n; i++) ls.mtl.add() = l.t.mtl[i];

    o.vertex_count = ls.v.n;
    o.index_count = ls.index.n;
    o.batch_count = ls.batch.n;
    o.texture_count = ls.tex.n;
    o.material_count = ls.mtl.n;
    o.camera_count = ls.cam.n;
    o.model_count = ls.model.n;
    o.bone_count = ls.bone.n;
    o.vertex = ls.v.p;
    o.index = ls.index.p;
    o.batch = ls.batch.p;
    o.texture = ls.tex.p;
    o.material = ls.mtl.p;
    o.camera = ls.cam.p;
    o.model = ls.model.p;
    o.bone = ls.bone.p;
    g_list_render = g_render_no;
    if (g_tex_bytes > TEX_KEEP_BYTES) textures_drop(g_render_no);
    return &o;
}

}  // namespace

extern "C" void gfx3d_list_enable(int on) {
    if (!g_build) gfx3d_reset();
    if (on && !g_track.wanted) track_reset();
    g_track.wanted = on != 0;
    if (!on) g_list_render = 0xffffffff;
}

extern "C" void gfx3d_set_source(const gfx3d_source_calls *calls) {
    g_track.calls = calls && calls->now && calls->model ? calls : nullptr;
    g_track.model = -1;
}

extern "C" void gfx3d_set_list_options(const gfx3d_list_options *options) {
    Locked lock;
    static const gfx3d_list_options normal = {1, 0.02f, 0, 0.5f, 1};
    ls.opt = options ? *options : normal;
}

extern "C" const gfx3d_list *gfx3d_draw_list(void) {
    if (!g_shown || !g_track.wanted) return nullptr;
    UseTwin use(true);  // everything the wide picture shows, if there is such a list
    Locked lock;
    return build_draw_list();
}

extern "C" const gfx3d_texture *gfx3d_find_texture(uint64_t key) {
    for (int i = 0; i < ls.tex.n; i++)
        if (ls.tex[i].key == key) return &ls.tex[i];
    return nullptr;
}

extern "C" void gfx3d_set_texture_lookup(gfx3d_texture_lookup lookup, void *user) {
    Locked lock;
    g_lookup = lookup;
    g_lookup_user = user;
    forget_seen();
}

extern "C" void gfx3d_forget_textures(void) {
    Locked lock;
    forget_seen();
}
