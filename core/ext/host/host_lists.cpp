// Lists of core/hw/gfx3d.h and core/hw/wide.h as named arrays of plain numbers (LinkArray in link.h).
// This is the only place that turns those structs into arrays. scripts/core/hd/render/hd_feed.gd reads them: the column
// numbers there must stay in the same order as here.
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "../../platform/platform.h"
#include "gfx2d.h"
#include "gfx3d.h"
#include "host.h"
#include "wide.h"

// The core may be linked without these parts (test picture, older core.lib). Then they answer "nothing".
extern "C" {
const gfx3d_list *link_no_list(void) { return nullptr; }
void link_no_enable(int) {}
void link_no_render(uint32_t *, int) {}
const WideFrame *link_no_frame(void) { return nullptr; }
int link_no_tiles(int, int, int, int, WideTile *) { return 0; }
void link_no_layer(int, int, int, int, int, uint32_t *, int) {}
void link_no_sprite(int, uint32_t *, int) {}
int link_no_state(int *) { return 0; }
void link_no_layers(int, const Gfx2dLayers *, Gfx2dLayers *) {}
void link_no_obj(const Gfx2dLayers *, int, uint32_t *, int) {}
uint64_t link_no_key(const Gfx2dLayers *, int) { return 0; }
extern const int link_zero = 0;
extern int link_zero_width;
int link_zero_width;
}
#pragma comment(linker, "/alternatename:_gfx3d_draw_list=_link_no_list")
#pragma comment(linker, "/alternatename:_gfx3d_render=_link_no_render")
#pragma comment(linker, "/alternatename:_gfx3d_list_enable=_link_no_enable")
#pragma comment(linker, "/alternatename:_gfx2d_layers=_link_no_layers")
#pragma comment(linker, "/alternatename:_gfx2d_obj_pixels=_link_no_obj")
#pragma comment(linker, "/alternatename:_gfx2d_obj_key=_link_no_key")
#pragma comment(linker, "/alternatename:_wide_frame=_link_no_frame")
#pragma comment(linker, "/alternatename:_wide_tiles=_link_no_tiles")
#pragma comment(linker, "/alternatename:_wide_layer_pixels=_link_no_layer")
#pragma comment(linker, "/alternatename:_wide_sprite_pixels=_link_no_sprite")
#pragma comment(linker, "/alternatename:_wide_wanted=_link_zero_width")
#pragma comment(linker, "/alternatename:_state_read=_link_no_state")
#pragma comment(linker, "/alternatename:_state_column_count=_link_zero")

void *host_array(LinkFrame *f, const char *name, uint32_t type, uint32_t count) {
    static const uint32_t SIZE[LINK_TYPES] = {4, 4, 8, 1, 8, 1};
    const uint32_t at = (f->blob_used + 15) & ~15u, bytes = SIZE[type] * count;
    if (f->array_count >= LINK_ARRAYS || at > LINK_BLOB || bytes > LINK_BLOB - at) {
        f->blob_full = 1;
        return nullptr;
    }
    LinkArray &a = f->array[f->array_count++];
    memset(a.name, 0, sizeof a.name);
    strncpy(a.name, name, sizeof a.name - 1);
    a.type = type;
    a.count = count;
    a.offset = at;
    f->blob_used = at + bytes;
    return f->blob + at;
}

static int32_t *ints(LinkFrame *f, const char *name, int count) { return (int32_t *) host_array(f, name, LINK_I32, (uint32_t) count); }
static float *floats(LinkFrame *f, const char *name, int count) { return (float *) host_array(f, name, LINK_F32, (uint32_t) count); }

// ---------------------------------------------------------------- 3D
// Vertices go out in the engine's own surface format, so nobody has to touch them again:
//   d3_place   per batch: all positions (3 floats), then all normals (2 x 16 bit, octahedral)
//   d3_look    per vertex: colour (4 bytes, material without light), uv (2 floats, 0..1), last position (3 floats)
//   d3_index   16 bit, counted inside the batch
struct Look { uint32_t color; float u, v, x, y, z; };
static_assert(sizeof(Look) == 24, "surface format");

static uint32_t normal_code(const float *n) {
    float x = n[0], y = n[1], z = n[2];
    const float sum = fabsf(x) + fabsf(y) + fabsf(z);
    if (sum < 1e-6f) x = y = 0, z = 1;
    else x /= sum, y /= sum, z /= sum;
    if (z < 0) {
        const float ox = (1 - fabsf(y)) * (x >= 0 ? 1.0f : -1.0f), oy = (1 - fabsf(x)) * (y >= 0 ? 1.0f : -1.0f);
        x = ox, y = oy;
    }
    const uint32_t a = (uint32_t) ((x * 0.5f + 0.5f) * 65535.0f), b = (uint32_t) ((y * 0.5f + 0.5f) * 65535.0f);
    return (a > 65535 ? 65535 : a) | (b > 65535 ? 65535 : b) << 16;
}

// In a level the game puts things up to hundreds of pixels behind each other, only to sort them: its camera has no
// perspective, so nobody sees it. A camera with perspective would. So every group of vertices that lies together in
// depth is moved as a whole: the order stays, the thickness of each thing stays, the empty distance between is pressed.
static struct Depth {
    enum { MOST = 64 };
    float from[MOST], move[MOST];
    int n;
    float shift(float z) const {
        int i = n - 1;
        while (i > 0 && z < from[i]) i--;
        return n ? move[i] : 0;
    }
} depth;

static int by_size(const void *a, const void *b) {
    const float x = *(const float *) a, y = *(const float *) b;
    return x < y ? -1 : x > y;
}

static void find_depth(const gfx3d_list *l, bool flat) {
    // The player stands at z 256, 768 in front of the game's camera. GAP: larger than a body part, smaller than a layer
    const float PLAY = -768, GAP = 14, NEAR = 5, REACH = 7, SOFT = 110;
    static float z[1 << 16];
    int n = 0;
    depth.n = 0;
    if (!flat) return;
    for (int i = 0; i < l->vertex_count && n < 1 << 16; i++) z[n++] = l->vertex[i].pos[2];
    qsort(z, (size_t) n, sizeof(float), by_size);
    for (int i = 0; i < n && depth.n < Depth::MOST;) {
        int e = i + 1;
        while (e < n && z[e] - z[e - 1] < GAP) e++;
        const float middle = (z[i] + z[e - 1]) * 0.5f, d = middle - PLAY;
        const float to = PLAY + NEAR + (d < 0 ? -1 : 1) * REACH * (1 - expf(-fabsf(d) / SOFT));
        depth.from[depth.n] = z[i];
        depth.move[depth.n++] = to - middle;
        i = e;
    }
}

static void pack_3d(LinkFrame *f, const gfx3d_list *l) {
    find_depth(l, !l->camera_count || l->camera[0].flat);
    // d3_info: frame, new list, batches, first soft batch, 1 = no perspective, vertices
    if (int32_t *o = ints(f, "d3_info", 6)) {
        o[0] = (int32_t) l->frame, o[1] = l->is_new, o[2] = l->batch_count, o[3] = l->first_soft;
        o[4] = l->camera_count ? l->camera[0].flat : 1, o[5] = l->vertex_count;
    }
    // d3_batch, 20 numbers each: place offset, look offset, index offset (bytes), vertices, indices, texture, kind, mode,
    // wrap s, wrap t, model, camera, object, object kind, polygon id, depth write, depth equal, flags, order, lit
    // flags: 1 rect, 2 pixel exact, 4 flat, 8 wire, 16 clipped
    enum { BATCH = 20 };
    int32_t *b = ints(f, "d3_batch", l->batch_count * BATCH);
    float *bf = floats(f, "d3_batch_f", l->batch_count * 8);  // alpha, box left top right bottom, material rgb diffuse
    uint8_t *place = (uint8_t *) host_array(f, "d3_place", LINK_U8, (uint32_t) l->vertex_count * 16);
    Look *look = (Look *) host_array(f, "d3_look", LINK_U8, (uint32_t) l->vertex_count * sizeof(Look));
    uint16_t *index = (uint16_t *) host_array(f, "d3_index", LINK_U8, (uint32_t) l->index_count * 2);
    if (!b || !bf || !place || !look || !index) return;
    uint32_t place_at = 0, look_at = 0, index_at = 0;
    for (int i = 0; i < l->batch_count; i++, b += BATCH, bf += 8) {
        const gfx3d_batch &q = l->batch[i];
        const gfx3d_texture *t = q.texture >= 0 ? &l->texture[q.texture] : nullptr;
        const float tu = t ? 1.0f / (float) t->w : 0, tv = t ? 1.0f / (float) t->h : 0;
        const int n = q.vertex_count > 65535 ? 0 : q.vertex_count, flags = q.rect | q.pixel_exact << 1 | q.flat << 2 | q.wire << 3 | q.clipped << 4;
        int lit = 0;
        float *pos = (float *) (place + place_at);
        uint32_t *nor = (uint32_t *) (place + place_at + (uint32_t) n * 12);
        for (int k = 0; k < n; k++) {
            const gfx3d_vertex &v = l->vertex[q.first_vertex + k];
            const float move = depth.shift(v.pos[2]);
            memcpy(pos + k * 3, v.pos, 12);
            pos[k * 3 + 2] += move;
            nor[k] = normal_code(v.normal);
            Look &o = look[look_at / sizeof(Look) + (uint32_t) k];
            o.color = (v.base & 0xffffff) | (uint32_t) (q.alpha * 255.0f + 0.5f) << 24;
            o.u = v.uv[0] * tu, o.v = v.uv[1] * tv;
            o.x = v.prev_pos[0], o.y = v.prev_pos[1], o.z = v.prev_pos[2] + move;
            lit += (v.flags & GFX3D_V_LIT) != 0;
        }
        const int count = n ? q.index_count : 0;
        for (int k = 0; k < count; k++) index[index_at / 2 + (uint32_t) k] = (uint16_t) (l->index[q.first_index + k] - (uint32_t) q.first_vertex);
        const int32_t row[BATCH] = {(int32_t) place_at, (int32_t) look_at, (int32_t) index_at, n, count, q.texture, q.kind, q.mode, q.wrap_s, q.wrap_t,
                                    q.model, q.camera, (int32_t) q.object, q.object_kind, q.id, q.depth_write, q.depth_equal, flags, (int32_t) q.order, lit * 2 > n};
        memcpy(b, row, sizeof row);
        const gfx3d_material *m = q.material >= 0 ? &l->material[q.material] : nullptr;
        const float frow[8] = {q.alpha, q.box[0], q.box[1], q.box[2], q.box[3], m ? m->diffuse[0] : 1, m ? m->diffuse[1] : 1, m ? m->diffuse[2] : 1};
        memcpy(bf, frow, sizeof frow);
        place_at += (uint32_t) n * 16, look_at += (uint32_t) n * sizeof(Look), index_at += (uint32_t) count * 2;
    }

    // d3_tex: key, shape, palette. d3_tex_i: w, h, format, alpha kind, offset in d3_pixels or -1 (sent before)
    int64_t *key = (int64_t *) host_array(f, "d3_tex", LINK_I64, (uint32_t) l->texture_count * 3);
    int32_t *ti = ints(f, "d3_tex_i", l->texture_count * 5);
    uint32_t bytes = 0;
    for (int i = 0; i < l->texture_count; i++)
        if (l->texture[i].is_new) bytes += (uint32_t) (l->texture[i].w * l->texture[i].h) * 4;
    uint8_t *px = (uint8_t *) host_array(f, "d3_pixels", LINK_U8, bytes);
    uint32_t at = 0;
    for (int i = 0; key && ti && i < l->texture_count; i++) {
        const gfx3d_texture &t = l->texture[i];
        const int64_t k[3] = {(int64_t) t.key, (int64_t) t.shape, (int64_t) t.palette};
        memcpy(key + i * 3, k, sizeof k);
        const bool send = t.is_new && px;
        const int32_t row[5] = {t.w, t.h, t.format, t.alpha, send ? (int32_t) at : -1};
        memcpy(ti + i * 5, row, sizeof row);
        if (send) {
            memcpy(px + at, t.pixels, (size_t) (t.w * t.h) * 4);
            at += (uint32_t) (t.w * t.h) * 4;
        }
    }

    // Models, for whoever draws a better one instead.
    // d3_model, 12 numbers: file, index, object, object kind, part, new, first bone, bones, animations, bone scaling, camera, 0
    // d3_model_key: key. d3_model_f: base (12 floats: x, y, z axis, position), last base
    // d3_bone_f: place now, last place (24 floats per bone). d3_bone: parent, valid, visible
    // d3_anim: per model 6 x (kind as 4 letters, file, index, frames), d3_anim_f: 6 x (frame, last frame, weight)
    // d3_names: one line per model: name, then node names, separated by tabs
    int32_t *m = ints(f, "d3_model", l->model_count * 12);
    int64_t *mk = (int64_t *) host_array(f, "d3_model_key", LINK_I64, (uint32_t) l->model_count);
    float *mf = floats(f, "d3_model_f", l->model_count * 24);
    int32_t *a = ints(f, "d3_anim", l->model_count * 24);
    float *af = floats(f, "d3_anim_f", l->model_count * 18);
    for (int i = 0; m && mk && mf && a && af && i < l->model_count; i++, m += 12, mf += 24) {
        const gfx3d_model &q = l->model[i];
        const int32_t row[12] = {q.file, q.index, (int32_t) q.object, q.object_kind, q.part, q.is_new, q.first_bone, q.bone_count, q.anim_count, q.bone_scaling, q.camera, 0};
        memcpy(m, row, sizeof row);
        mk[i] = (int64_t) q.key;
        memcpy(mf, q.base, 48);
        memcpy(mf + 12, q.prev_base, 48);
        for (int k = 0; k < 6; k++, a += 4, af += 3) {
            memset(a, 0, 16), memset(af, 0, 12);
            if (k >= q.anim_count) continue;
            memcpy(a, q.anim[k].kind, 4);
            a[1] = q.anim[k].file, a[2] = q.anim[k].index, a[3] = q.anim[k].frame_count;
            af[0] = q.anim[k].frame, af[1] = q.anim[k].prev_frame, af[2] = q.anim[k].weight;
        }
    }
    float *bone = floats(f, "d3_bone_f", l->bone_count * 24);
    int32_t *bi = ints(f, "d3_bone", l->bone_count * 3);
    for (int i = 0; bone && bi && i < l->bone_count; i++, bone += 24, bi += 3) {
        memcpy(bone, l->bone[i].m, 48);
        memcpy(bone + 12, l->bone[i].prev_m, 48);
        bi[0] = l->bone[i].parent, bi[1] = l->bone[i].valid, bi[2] = l->bone[i].visible;
    }
    static char names[1 << 16];
    size_t n = 0;
    auto text = [&](const char *s, char end) {
        for (; s && *s && n < sizeof names - 2; s++) names[n++] = *s;
        names[n++] = end;
    };
    for (int i = 0; i < l->model_count && n < sizeof names - 2000; i++) {
        text(l->model[i].name, '\t');
        for (int k = 0; k < l->model[i].bone_count && n < sizeof names - 100; k++) text(l->bone[l->model[i].first_bone + k].name, '\t');
        names[n - 1] = '\n';
    }
    names[n] = 0;
    if (char *o = (char *) host_array(f, "d3_names", LINK_TEXT, (uint32_t) n + 1)) memcpy(o, names, n + 1);
}

// ---------------------------------------------------------------- the level
static double px(wide_fx v) { return v / 4096.0; }

// w_sprite: 24 numbers per sprite, front to back. The last but one: offset of its picture in w_sprite_pixels, -1 = sent
// before. w_sprite_key: equal = equal pixels
static uint64_t sent[4096];  // pictures the display already has, by their key
static void pack_sprites(LinkFrame *f, int count, const WideSprite *q, void (*pixels)(int, uint32_t *, int)) {
    int64_t *key = (int64_t *) host_array(f, "w_sprite_key", LINK_I64, (uint32_t) count);
    int32_t *s = ints(f, "w_sprite", count * 24);
    if (!key || !s) return;
    static uint32_t picture[128 * 64 * 64];
    uint32_t used = 0;
    for (int i = 0; i < count; i++, q++, s += 24) {
        key[i] = (int64_t) q->picture;
        int32_t at = -1;
        uint32_t place = (uint32_t) (q->picture * 0x9e3779b97f4a7c15ull >> 52);
        for (int k = 0; k < 8 && sent[place] && sent[place] != q->picture; k++) place = (place + 1) & 4095;
        if (sent[place] != q->picture && used + 64 * 64 <= sizeof picture / 4) {
            sent[place] = q->picture;
            pixels(i, picture + used, q->w);
            at = (int32_t) used * 4;
            used += (uint32_t) q->w * q->h;
        }
        const int32_t row[24] = {(int32_t) q->id, (int32_t) q->object, q->kind, q->part, (int32_t) q->flags, q->x, q->y, q->prev_x, q->prev_y, q->w, q->h, q->box_w, q->box_h,
                                 q->priority, q->palette, q->alpha, q->tile, q->pa, q->pb, q->pc, q->pd, q->slot, at, 0};
        memcpy(s, row, sizeof row);
    }
    if (uint8_t *o = (uint8_t *) host_array(f, "w_sprite_pixels", LINK_U8, used * 4)) memcpy(o, picture, used * 4);
}

// Without wide_frame() (its game side is not there yet): the sprites of the picture, straight from the 2D unit.
// GUESS: what lies in the top 16 lines are the counters.
static Gfx2dLayers layers[2];
static int layers_now;
static void layer_sprite(int i, uint32_t *out, int pitch) {
    int n = -1;
    for (int k = 0; k < layers[layers_now].obj_count; k++)
        if (layers[layers_now].obj[k].mode != GFX2D_OBJ_WINDOW && ++n == i) return gfx2d_obj_pixels(&layers[layers_now], k, out, pitch);
}
static void pack_plain_sprites(LinkFrame *f) {
    static bool any;
    const int last = layers_now;
    layers_now ^= 1;
    gfx2d_layers(0, any ? &layers[last] : nullptr, &layers[layers_now]);
    any = true;
    static WideSprite list[128];
    int n = 0;
    const Gfx2dLayers &l = layers[layers_now];
    for (int k = 0; k < l.obj_count; k++) {
        const Gfx2dObj &o = l.obj[k];
        if (o.mode == GFX2D_OBJ_WINDOW) continue;
        WideSprite &s = list[n++];
        s = WideSprite{};
        s.flags = (o.y < 16 ? WIDE_SPR_SCREEN : 0) | (o.jump ? WIDE_SPR_JUMP : 0) | (o.affine ? WIDE_SPR_AFFINE : 0) | (o.hflip ? WIDE_SPR_HFLIP : 0) |
                  (o.vflip ? WIDE_SPR_VFLIP : 0) | (o.mode == GFX2D_OBJ_BLEND ? WIDE_SPR_BLEND : 0);
        s.x = o.x * 4096, s.y = o.y * 4096, s.prev_x = o.prev_x * 4096, s.prev_y = o.prev_y * 4096;
        s.w = o.w, s.h = o.h, s.box_w = o.box_w, s.box_h = o.box_h;
        s.priority = o.priority, s.palette = o.palette, s.alpha = o.alpha, s.slot = o.slot;
        s.pa = o.pa, s.pb = o.pb, s.pc = o.pc, s.pd = o.pd;
        s.picture = gfx2d_obj_key(&l, k);
    }
    pack_sprites(f, n, list, layer_sprite);
}

static void pack_wide(LinkFrame *f, const WideFrame *w) {
    // w_info: turn, flags, scene, world, level, area, zone, tileset, backdrop, tile x, tile y, tile columns, tile rows,
    // changes, objects, sprites, bands
    const int32_t info[17] = {(int32_t) w->turn, (int32_t) w->flags, w->scene, w->world, w->level, w->area, w->zone, w->tileset, (int32_t) w->backdrop,
                              w->tile_x, w->tile_y, w->tile_cols, w->tile_rows, w->change_count, w->object_count, w->sprite_count, w->band_count};
    if (int32_t *o = ints(f, "w_info", 17)) memcpy(o, info, sizeof info);
    // w_camera: x, y, last x, last y, zoom, last zoom, left, right, top, bottom, room left, room right, shake x, shake y
    if (double *o = (double *) host_array(f, "w_camera", LINK_F64, 14)) {
        const WideCamera &c = w->camera;
        const double v[14] = {px(c.x), px(c.y), px(c.prev_x), px(c.prev_y), px(c.zoom), px(c.prev_zoom), px(c.left), px(c.right), px(c.top),
                              px(c.bottom), (double) c.room_left, (double) c.room_right, (double) c.shake_x, (double) c.shake_y};
        memcpy(o, v, sizeof v);
    }
    // w_tile: per cell tile number, block | flags << 8, behaviour
    const int cells = w->tile ? w->tile_cols * w->tile_rows : 0;
    if (int32_t *o = ints(f, "w_tile", cells * 3))
        for (int i = 0; i < cells; i++, o += 3) o[0] = w->tile[i].tile, o[1] = w->tile[i].block | w->tile[i].flags << 8, o[2] = (int32_t) w->tile[i].behaviour;
    // w_change: cell x, y, from, to
    const int changes = w->change_count < 0 ? 0 : w->change_count;
    if (int32_t *o = ints(f, "w_change", changes * 4))
        for (int i = 0; i < changes; i++, o += 4) o[0] = w->change[i].tx, o[1] = w->change[i].ty, o[2] = w->change[i].from, o[3] = w->change[i].to;
    // w_object: 36 numbers per object. Positions and speeds in 1/4096 pixel, angles 65536 = full turn
    if (int32_t *o = ints(f, "w_object", w->object_count * 36))
        for (int i = 0; i < w->object_count; i++, o += 36) {
            const WideObject &q = w->object[i];
            const int32_t row[36] = {(int32_t) q.id, q.kind, q.order, (int32_t) q.param, (int32_t) q.flags, q.x, q.y, q.z, q.prev_x, q.prev_y, q.prev_z, q.vx, q.vy,
                                     q.rot_x, q.rot_y, q.rot_z, q.prev_rot_x, q.prev_rot_y, q.prev_rot_z, q.scale_x, q.scale_y, q.scale_z, q.facing, q.slot,
                                     q.power, q.behaviour, q.step, (int32_t) (uintptr_t) q.action, q.half_w, q.half_h, (int32_t) (uintptr_t) q.model,
                                     q.animation, q.anim_frame, q.first_sprite, q.sprite_count, 0};
            memcpy(o, row, sizeof row);
        }
    pack_sprites(f, w->sprite_count, w->sprite, wide_sprite_pixels);
    // w_layer: 16 numbers per background: shown, kind, priority, wrap, is level, by line, w, h, art, palette, follow, x, y,
    // last x, last y, version
    if (int32_t *o = ints(f, "w_layer", 4 * 16))
        for (int i = 0; i < 4; i++, o += 16) {
            const WideLayer &q = w->layer[i];
            const int32_t row[16] = {q.shown, q.kind, q.priority, q.wrap, q.is_level, q.by_line, q.w, q.h, q.art, q.art_palette, q.follow, q.x, q.y, q.prev_x, q.prev_y,
                                     (int32_t) q.version};
            memcpy(o, row, sizeof row);
        }
    // w_wipe: active, closing, mode, shape, character, level, last level, x, y, brightness of the picture (-16..16)
    const WideWipe &p = w->wipe;
    const int32_t wipe[10] = {p.active, p.closing, p.mode, p.shape, p.character, p.level, p.prev_level, p.x, p.y, w->band_count ? w->band[0].master : 0};
    if (int32_t *o = ints(f, "w_wipe", 10)) memcpy(o, wipe, sizeof wipe);
}

// d3_mask: 256 x 192 bytes, not 0 = this pixel of the DS picture shows a 3D model. d3_color: its colours without the 2D
// layers. Drawn by the exact Classic renderer.
static void pack_masks(LinkFrame *f) {
    static uint32_t picture[192 * 256];
    if (uint8_t *o = (uint8_t *) host_array(f, "d3_mask", LINK_U8, 192 * 256)) {
        gfx3d_render(picture, 1);
        for (int i = 0; i < 192 * 256; i++) o[i] = picture[i] >> 24;
    }
    if (uint8_t *o = (uint8_t *) host_array(f, "d3_color", LINK_U8, 192 * 256 * 4)) memcpy(o, picture, sizeof picture);
}

// ----------------------------------------------------------------
static const bool scene_has_layers = state_column_count > 0;  // false in the test picture core
void host_lists_want(const LinkCommand *c) {
    static int on = -1;
    const int want = (c->want & LINK_LIST_3D) != 0;
    if (want != on) gfx3d_list_enable(on = want);
    wide_wanted = c->want & LINK_LIST_WIDE ? c->wide_width : 0;
}

void host_lists_pack(LinkFrame *f, uint32_t want) {
    f->array_count = f->blob_used = f->blob_full = 0;
    if (want & LINK_LIST_WIDE) {
        if (const WideFrame *w = wide_frame()) pack_wide(f, w);
        else if (scene_has_layers) pack_plain_sprites(f);
        // state: the columns of state_columns in core/platform/sys_state.cpp
        int values[64] = {};
        if (state_column_count > 0 && state_column_count <= 64) {
            const int player = state_read(values);
            if (int32_t *o = ints(f, "state", state_column_count + 1)) {
                memcpy(o, values, (size_t) state_column_count * 4);
                o[state_column_count] = player;
            }
        }
    }
    if (want & LINK_LIST_3D)
        if (const gfx3d_list *l = gfx3d_draw_list()) pack_3d(f, l);
    if (want & LINK_MASKS && scene_has_layers) pack_masks(f);
}

int host_query(const LinkCommand *c) {
    LinkArray &r = host_link->reply;
    r = LinkArray{};
    const int32_t *a = c->arg + 1;
    const uint32_t room = sizeof host_link->reply_blob;
    uint32_t *out = (uint32_t *) host_link->reply_blob;
    int w = 0, h = 0;
    switch ((uint32_t) c->arg[0]) {
        case LINK_ASK_TILES: {
            w = a[2], h = a[3];
            static WideTile tile[1 << 15];
            if (w < 1 || h < 1 || w > (1 << 15) / h || !wide_tiles(a[0], a[1], w, h, tile)) return 1;
            for (int i = 0; i < w * h; i++)
                out[i * 3] = tile[i].tile, out[i * 3 + 1] = tile[i].block | (uint32_t) tile[i].flags << 8, out[i * 3 + 2] = tile[i].behaviour;
            r.type = LINK_I32, r.count = (uint32_t) (w * h * 3);
            break;
        }
        case LINK_ASK_LAYER_PIXELS:
            w = a[3], h = a[4];
            if (!wide_frame() || a[0] < 0 || a[0] > 3 || w < 1 || h < 1 || (uint32_t) w > room / 4 / (uint32_t) h) return 1;
            wide_layer_pixels(a[0], a[1], a[2], w, h, out, w);
            r.type = LINK_U8, r.count = (uint32_t) (w * h * 4);
            break;
        case LINK_ASK_SPRITE_PIXELS: {
            const WideFrame *q = wide_frame();
            if (!q || a[0] < 0 || a[0] >= q->sprite_count) return 1;
            w = q->sprite[a[0]].w, h = q->sprite[a[0]].h;
            wide_sprite_pixels(a[0], out, w);
            r.type = LINK_U8, r.count = (uint32_t) (w * h * 4);
            break;
        }
        default: return 1;
    }
    host_link->reply_w = w, host_link->reply_h = h;
    return 0;
}
