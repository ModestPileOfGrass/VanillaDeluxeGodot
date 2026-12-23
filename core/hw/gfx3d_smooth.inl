// Joins corners that should be one point, and works out normals for shapes that have none. Included by gfx3d_list.inl,
// inside its namespace. Both work on the finished vertices of a frame.

// Points in space by cell, so that near ones are found without comparing everything
struct PointGrid {
    Buf<s32> head, next;   // chains of entries
    float size;
    void begin(int count, float cell) {
        int slots = 256;
        while (slots < count) slots *= 2;
        head.reserve(slots);
        head.n = slots;
        for (int i = 0; i < slots; i++) head[i] = -1;
        next.reserve(count + 1);
        size = cell;
    }
    s32 cell_of(float v) const { return (s32) floorf(v / size); }
    s32 &slot(s32 x, s32 y, s32 z) { return head[(int) (mix(mix(mix(17, (u32) x), (u32) y), (u32) z) & (u32) (head.n - 1))]; }
    void put(s32 entry, const float *p) {
        s32 &h = slot(cell_of(p[0]), cell_of(p[1]), cell_of(p[2]));
        next[entry] = h;
        h = entry;
    }
    // Calls f(entry) for everything closer than limit (at most half a cell). f returns true to stop.
    template <typename F> void around(const float *p, float limit, F f) {
        s32 lo[3], hi[3];
        for (int j = 0; j < 3; j++) lo[j] = cell_of(p[j] - limit), hi[j] = cell_of(p[j] + limit);
        for (s32 x = lo[0]; x <= hi[0]; x++)
            for (s32 y = lo[1]; y <= hi[1]; y++)
                for (s32 z = lo[2]; z <= hi[2]; z++)
                    for (s32 e = slot(x, y, z); e >= 0; e = next[e]) {
                        const float *q = ls.v[e].pos;
                        if (cell_of(q[0]) != x || cell_of(q[1]) != y || cell_of(q[2]) != z) continue;  // shares the slot only
                        const float dx = q[0] - p[0], dy = q[1] - p[1], dz = q[2] - p[2];
                        if (dx * dx + dy * dy + dz * dz <= limit * limit && f(e)) return;
                    }
    }
};
PointGrid g_grid;

// How long one DS pixel is at a corner, in world units
float pixel_size(const gfx3d_vertex &v, const gfx3d_batch &b) {
    const float x = fabsf(ls.cam[b.camera].proj[0]);
    return x > 0 ? fabsf(v.clip[3]) / (x * 128) : 0;
}

// Corners from different bones that are the same point of the shape can differ by a rounded number. They become equal,
// so that no background shines through. The distance is far below what can be seen.
void weld_points() {
    float most = 0;
    for (int i = 0; i < ls.batch.n; i++) {
        const gfx3d_batch &b = ls.batch[i];
        for (int k = b.first_vertex; k < b.first_vertex + b.vertex_count; k++) most = fmaxf(most, pixel_size(ls.v[k], b));
    }
    most *= ls.opt.weld_distance;
    if (most <= 0) return;
    g_grid.begin(ls.v.n, most * 16);  // larger cells: most points only have to look into their own
    for (int i = 0; i < ls.batch.n; i++) {
        const gfx3d_batch &b = ls.batch[i];
        if (b.kind > GFX3D_CUTOUT || b.rect) continue;
        for (int k = b.first_vertex; k < b.first_vertex + b.vertex_count; k++) {
            gfx3d_vertex &v = ls.v[k];
            s32 found = -1;
            g_grid.around(v.pos, pixel_size(v, b) * ls.opt.weld_distance, [&](s32 e) { found = e; return true; });
            if (found < 0) {
                g_grid.put(k, v.pos);
                continue;
            }
            const gfx3d_vertex &q = ls.v[found];
            if (!memcmp(q.pos, v.pos, sizeof v.pos)) continue;
            memcpy(v.pos, q.pos, sizeof v.pos);
            memcpy(v.clip, q.clip, sizeof v.clip);
            memcpy(v.prev_pos, q.prev_pos, sizeof v.prev_pos);
            memcpy(v.prev_clip, q.prev_clip, sizeof v.prev_clip);
            v.flags |= GFX3D_V_WELDED;
            ls.out.welded++;
        }
    }
}

// Shapes that may get normals: solid surfaces coloured by hand. Not pictures on a card (a tree, a flower: a square with
// holes in it), whose own direction says nothing about the shape they show, and nothing that lies flat on the screen.
bool wants_normals(const gfx3d_batch &b) {
    return b.kind <= GFX3D_CUTOUT && !(b.rect && b.kind == GFX3D_CUTOUT) && !b.wire && !b.flat && b.material < 0;
}

// A corner gets the average of all surfaces that meet in its point and are not turned away more than the crease allows.
// In these batches every polygon has corners of its own (see build_draw_list), so sharp edges can stay sharp.
void smooth_normals() {
    struct Face { float n[3], area; };
    static Buf<Face> face;       // by triangle
    static Buf<s32> face_of;     // by vertex
    face.n = 0;
    face_of.reserve(ls.v.n + 1);
    float limit = 0;
    for (int i = 0; i < ls.batch.n; i++) {
        const gfx3d_batch &b = ls.batch[i];
        if (!wants_normals(b)) continue;
        for (int k = b.first_vertex; k < b.first_vertex + b.vertex_count; k++) limit = fmaxf(limit, pixel_size(ls.v[k], b) * 0.05f);
    }
    if (limit <= 0) return;
    g_grid.begin(ls.v.n, limit * 2);
    for (int i = 0; i < ls.batch.n; i++) {
        const gfx3d_batch &b = ls.batch[i];
        if (!wants_normals(b)) continue;
        for (int k = b.first_index; k < b.first_index + b.index_count; k += 3) {
            const gfx3d_vertex *v[3];
            for (int j = 0; j < 3; j++) v[j] = &ls.v[(int) ls.index[k + j]];
            float a[3], c[3];
            for (int j = 0; j < 3; j++) a[j] = v[1]->pos[j] - v[0]->pos[j], c[j] = v[2]->pos[j] - v[0]->pos[j];
            Face f;
            f.n[0] = a[1] * c[2] - a[2] * c[1];
            f.n[1] = a[2] * c[0] - a[0] * c[2];
            f.n[2] = a[0] * c[1] - a[1] * c[0];
            f.area = sqrtf(f.n[0] * f.n[0] + f.n[1] * f.n[1] + f.n[2] * f.n[2]);
            // toward the viewer: counterclockwise on the picture is the front
            const float *p = v[0]->clip, *q = v[1]->clip, *r = v[2]->clip;
            const float turn = p[0] * (q[1] * r[3] - r[1] * q[3]) - p[1] * (q[0] * r[3] - r[0] * q[3]) + p[3] * (q[0] * r[1] - r[0] * q[1]);
            const float side = f.area > 0 ? (turn < 0 ? -1 : 1) / f.area : 0;
            for (float &n : f.n) n *= side;
            for (int j = 0; j < 3; j++) face_of[(int) ls.index[k + j]] = face.n;
            face.add() = f;
        }
        for (int k = b.first_vertex; k < b.first_vertex + b.vertex_count; k++) g_grid.put(k, ls.v[k].pos);
    }
    for (int i = 0; i < ls.batch.n; i++) {
        const gfx3d_batch &b = ls.batch[i];
        if (!wants_normals(b)) continue;
        for (int k = b.first_vertex; k < b.first_vertex + b.vertex_count; k++) {
            gfx3d_vertex &v = ls.v[k];
            if (v.flags & GFX3D_V_NORMAL) continue;
            const Face &own = face[face_of[k]];
            float sum[3] = {0, 0, 0};
            g_grid.around(v.pos, pixel_size(v, b) * 0.05f, [&](s32 e) {
                const Face &f = face[face_of[e]];
                if (f.n[0] * own.n[0] + f.n[1] * own.n[1] + f.n[2] * own.n[2] >= ls.opt.crease)
                    for (int j = 0; j < 3; j++) sum[j] += f.n[j] * f.area;
                return false;
            });
            const float len = sqrtf(sum[0] * sum[0] + sum[1] * sum[1] + sum[2] * sum[2]);
            if (len <= 0) continue;
            for (int j = 0; j < 3; j++) v.normal[j] = v.prev_normal[j] = sum[j] / len;
            v.flags |= GFX3D_V_SMOOTH;
            ls.out.smoothed++;
        }
    }
}
