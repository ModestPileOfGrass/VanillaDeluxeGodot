// Full precision copy of what the geometry commands do, for the draw list. Included by gfx3d.cpp.
// Runs beside the exact code and never changes it. Every matrix here takes the same numbers from the game, but products
// are not rounded.

struct DMtx { double m[16]; };
const DMtx DIDENTITY = {{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}};

DMtx dmul(const DMtx &a, const DMtx &b) {  // row vectors: first a, then b
    DMtx r;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) {
            double s = 0;
            for (int k = 0; k < 4; k++) s += a.m[i * 4 + k] * b.m[k * 4 + j];
            r.m[i * 4 + j] = s;
        }
    return r;
}

// Inverse of a matrix whose last column is 0 0 0 1
DMtx dinverse(const DMtx &a) {
    const double *m = a.m;
    DMtx r = DIDENTITY;
    double c0 = m[5] * m[10] - m[6] * m[9], c1 = m[6] * m[8] - m[4] * m[10], c2 = m[4] * m[9] - m[5] * m[8];
    double det = m[0] * c0 + m[1] * c1 + m[2] * c2;
    if (fabs(det) < 1e-12) return r;
    double d = 1 / det;
    r.m[0] = c0 * d;
    r.m[4] = c1 * d;
    r.m[8] = c2 * d;
    r.m[1] = (m[2] * m[9] - m[1] * m[10]) * d;
    r.m[5] = (m[0] * m[10] - m[2] * m[8]) * d;
    r.m[9] = (m[1] * m[8] - m[0] * m[9]) * d;
    r.m[2] = (m[1] * m[6] - m[2] * m[5]) * d;
    r.m[6] = (m[2] * m[4] - m[0] * m[6]) * d;
    r.m[10] = (m[0] * m[5] - m[1] * m[4]) * d;
    for (int j = 0; j < 3; j++) r.m[12 + j] = -(m[12] * r.m[j] + m[13] * r.m[4 + j] + m[14] * r.m[8 + j]);
    return r;
}

// v (x, y, z, w) times m
inline void dapply(const DMtx &m, double x, double y, double z, double w, double *r, int n) {
    for (int j = 0; j < n; j++) r[j] = x * m.m[j] + y * m.m[4 + j] + z * m.m[8 + j] + w * m.m[12 + j];
}

struct TVtx {       // beside Vtx, same index
    float eye[3], clip[4], normal[3], uv[2], col[3];
    u8 base[3], lit;
    s32 mtl;
};
struct TGroup { s32 cam, model, node, mat; u32 object; u16 kind; };  // beside Group
struct TCam { DMtx view, inv, proj; };
struct TBone { DMtx m; s32 parent; u8 valid, visible; };             // node to eye
struct TModel {
    const void *res, *render;
    u32 draw, object;
    u16 kind, part;
    s32 cam, first_bone;
    DMtx base;                 // to eye
    gfx3d_source_info info;
    const struct ModelNames *names;
};

struct Track {
    Buf<TVtx> v;
    Buf<TGroup> g;
    Buf<TCam> cam;
    Buf<gfx3d_material> mtl;
    Buf<TModel> model;
    Buf<TBone> bone;
    bool on;
    void clear(bool enable) {
        v.n = g.n = cam.n = mtl.n = model.n = bone.n = 0;
        on = enable;
    }
};

struct TrackState {
    bool wanted;
    const gfx3d_source_calls *calls;
    gfx3d_source src;
    DMtx proj, pos, vec, tex, s_proj, s_tex, s_pos[32], s_vec[32];
    double light[4][3];        // eye, toward the light
    float normal[3], uv[2], col[3];
    u8 base[3], lit;
    bool mtl_dirty;
    s32 mtl, cam, model;       // of the list being built, -1 = none
    u32 mtl_lights;
} g_track;

// Called around every command while the draw list is on, see gfx3d_list.inl
void track_before(u32 cmd);
void track_after(u32 cmd, const u32 *p);
