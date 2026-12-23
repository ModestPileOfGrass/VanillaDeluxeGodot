// 3D geometry and rendering: extra entry points beside the ones in hw.h.
//
// When to call, once per DS frame:
//   1. gfx3d_vblank() at the start of vertical blank, BEFORE the game's vblank handler. It takes a finished polygon
//      list and copies the rendering registers (DISP3DCNT, clear, fog, toon, edge), as the DS does.
//   2. gfx3d_render() after the game's vblank handler, because the game loads textures there.
// GXSTAT (0x04000600) should be written with hw_g3_write(0x600, value). A plain write to hw_io also works: it is
// noticed at the next command.
//
// Output pixels are 0xAABBGGRR. The DS has 6 bits per colour and 5 bits of alpha. Both are widened by repeating the
// top bits, so (c >> 2) and (a >> 3) give back the exact DS values.
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct gfx3d_view {
    int scale;    // 1..8
    int extra;    // extra DS pixels on the left and on the right, 0..GFX3D_MAX_EXTRA
    float blend;  // 1 = newest frame (no blending), 0 = the frame before it, between = positions in between
    int stride;   // pixels from one output line to the next, 0 = width
    // Scenery apart from objects (used by wide.cpp). still_x, still_y: how far things that stand still in the level moved
    // on the screen since the last frame, in DS pixels. blend leaves this motion out, so they are drawn in one place at
    // every blend value. shift_x, shift_y: moves the finished picture, in output pixels.
    float still_x, still_y;
    int shift_x, shift_y;
    int twin;     // 1: draw the twin list when the frame has one
} gfx3d_view;
#define GFX3D_HAS_STILL 1

// Twin list: the same frame drawn a second time with more objects (core/platform/sys_wide.cpp). Between begin and end all
// commands go to a copy of the list that is being built, without the DS limits. end puts the whole geometry unit back to
// where it was at begin. The twin is shown together with the list it was copied from.
void gfx3d_twin_begin(void);
void gfx3d_twin_end(void);

enum { GFX3D_MAX_EXTRA = 128 };

// Picture size: (256 + 2 * extra) * scale wide, 192 * scale high.
void gfx3d_render_view(uint32_t *out, const gfx3d_view *view);

// Widens the picture made by gfx3d_render. 0 = off (default), 43 = 16:9. Returns the value in use.
// Only polygons drawn in a full width viewport are shown in the extra area. The game cannot notice it.
int gfx3d_set_extra(int extra);

// 1 when the last gfx3d_vblank took a new polygon list. When 0, every blend value gives the same picture.
int gfx3d_is_new_frame(void);

// Number of threads that draw, 1..16. Default: all logical processors, at most 8.
void gfx3d_set_threads(int count);
// Stops the drawing threads. They start again on the next render. Call before unloading the library.
void gfx3d_shutdown(void);

// Save and restore for core/platform/state.h (StateModule), between two hw_step. slot: 0..31. Takes a few microseconds:
// finished polygon lists are not copied but kept as long as a slot needs them. The DS memory (hw_io, hw_vram) is saved
// by the caller. Host settings, threads, textures and finished pictures are not part of it.
void gfx3d_state_save(int slot);
void gfx3d_state_load(int slot);   // the slot stays valid
void gfx3d_state_drop(int slot);

typedef struct gfx3d_stats {
    int polygons, vertices;            // of the shown frame, as the DS counts them
    int vertex_groups, blended_groups; // groups = same matrix, texture and attributes. blended: found in both frames
    int textures;                      // decoded textures in memory
    int uses_simd;                     // 4 or 8 pixels at once
} gfx3d_stats;
void gfx3d_get_stats(gfx3d_stats *out);

// ================================================================ draw list for the graphics card (Deluxe)
// Everything the DS 3D unit draws in one frame, as triangles with full precision, for drawing at any size and at any
// moment between two frames. Also says what each piece IS: model file, node, material, animation, object of the game,
// and where the bones are, so that a whole model can be replaced by another one.
//
// Use, once per DS frame: gfx3d_vblank(), the game's vblank handler, then gfx3d_draw_list(). The result stays valid until
// the next call. Nothing is allocated per frame (buffers only grow). Classic pictures (gfx3d_render) are not affected.
//
// Spaces
//   world  the camera is taken out. In levels 1.0 = 1 DS pixel, x right, y UP, z to the viewer: the same numbers as the
//          game's mPos / 4096 and as wide.h (there y is down). Without a source (see below) world = eye.
//   eye    what lights and normals of the DS use. world * camera.view = eye.
//   clip   eye * camera.proj, ready for a vertex shader: x and y as usual (-w..w, y up, whole DS picture 256 x 192),
//          z from 0 (near) to w (far), SMALLER IS NEARER. For a reversed depth buffer use w - z.
//          Wide picture: multiply clip.x by 128 / (128 + extra).
//   Matrices are 16 floats that a GLSL mat4 or a Godot Projection takes as they are (four columns of four).
//   Bones are 12 floats: the x, y and z axis and the position, as a Godot Transform3D (basis columns, origin).
//
// In between: every prev_* value is the one of the last frame, for the same corner of the same thing. When there is no
// such thing (new, jumped, other scene) prev_* equals the value of now. For the moment t (0..1) use
// prev + (now - prev) * t. Blending world positions and the camera separately keeps the scenery steady.
//
// Drawing, in this order:
//   1. batches 0 .. first_soft-1: solid. Depth test LESS, depth write on. GFX3D_CUTOUT ones have holes (alpha 0).
//   2. batches first_soft .. batch_count-1: translucent, in exactly this order. The DS paints every polygon id only once
//      per pixel (stencil: draw where stencil != id + 1, then write id + 1).
//   Texture and light:   color = vertex colour after light; mode MODULATE: texel * color, alpha = texel.a * batch.alpha.
//   DECAL: mix(color, texel.rgb, texel.a), alpha = batch.alpha. TOON: color.r picks from toon[]. HIGHLIGHT: toon[] added.
//   For light per pixel use base and normal with the material instead of color, see gfx3d_material.
//   Fog, if batch.fog and list.fog_on: see gfx3d_fog.
//   The picture has alpha (levels show the 2D layers behind it): blend with premultiplied colours into a clear target.

enum { GFX3D_MODULATE, GFX3D_DECAL, GFX3D_TOON, GFX3D_HIGHLIGHT, GFX3D_SHADOW };  // batch.mode
enum { GFX3D_SOLID, GFX3D_CUTOUT, GFX3D_SOFT, GFX3D_SHADOW_MASK, GFX3D_SHADOW_DRAW };  // batch.kind
enum { GFX3D_CLAMP, GFX3D_REPEAT, GFX3D_MIRROR };  // batch.wrap_s, wrap_t
enum { GFX3D_FRONT = 1, GFX3D_BACK = 2 };  // batch.faces: which sides the game wants to see. Hidden sides are left out already

// vertex.flags
enum {
    GFX3D_V_LIT = 1,       // its colour comes from normal, lights and material; else base is the colour the game sent
    GFX3D_V_NORMAL = 2,    // normal is the model's own
    GFX3D_V_SMOOTH = 4,    // normal was worked out from the shape (option smooth_normals)
    GFX3D_V_WELDED = 8,    // moved onto a point that is almost the same (option weld)
};

// 128 bytes = 8 vec4, so the whole array can also be put into a float texture. The four words that hold bytes always
// have 0x40..0x7e in their top byte, so they are ordinary floats there.
typedef struct gfx3d_vertex {
    float clip[4];
    float prev_clip[4];
    float pos[3];          // world
    uint32_t color;        // 0x40BBGGRR: after the DS light formula, not rounded to 5 bits
    float prev_pos[3];
    uint32_t prev_color;
    float normal[3];       // world, length 1; 0 0 0 = none
    uint32_t base;         // 0x40BBGGRR: before light. Lit: the material's diffuse colour. Else the colour sent by the game
    float prev_normal[3];
    uint32_t flags;        // 0x40000000 | GFX3D_V_*
    float uv[2];           // texels, not rounded. Divide by the texture's w and h
    float prev_uv[2];      // equal to uv if the texture is another one or jumped
    float uv_rect[4];      // GFX3D_RECT batches: smallest and largest u and v of its polygon, else 0..w, 0..h
} gfx3d_vertex;

typedef struct gfx3d_image {   // a better picture for a texture
    const void *pixels;        // whatever the lookup function and the renderer agreed on
    int w, h;
    uint32_t id;               // 0 = none
} gfx3d_image;

typedef struct gfx3d_texture {
    uint64_t key;          // what it looks like: gfx3d_texture_key of the pixels. The same in every run and on every PC
    uint64_t shape;        // the texels without the palette: stays the same when only colours change (fades, palettes)
    uint64_t palette;      // the colours alone, 0 = none (direct colour)
    int w, h;              // 8..1024, powers of two
    const uint32_t *pixels;  // w * h, 0xAABBGGRR, straight alpha. Transparent texels have the colour of their neighbours,
                             // so filtering leaves no dark rims. Copy them: valid until the next gfx3d_draw_list
    uint8_t format;        // DS format 1..7
    uint8_t alpha;         // 0 solid, 1 holes (alpha 0 or 255 only), 2 soft
    uint8_t is_new;        // first list with this key since it was last forgotten
    uint8_t reserved;
    gfx3d_image hd;        // from the lookup function, id 0 = none
} gfx3d_texture;

// Key of a picture: size and pixels. A transparent texel counts as 0. For tools that read the textures from the game's
// files: 5 bit colours widened with (c * 2 + (c > 0)) * 255 / 63, alpha with a * 255 / 31, both rounded down.
// Method: k = 0xcbf29ce484222325, then for w, h and every pixel value v (row by row): k = (k xor v) * 0x100000001b3,
// 64 bit without carry. (0 would become 1.)
uint64_t gfx3d_texture_key(const uint32_t *pixels, int w, int h);

typedef struct gfx3d_material {
    float diffuse[3], ambient[3], specular[3], emission[3];   // 0..1
    uint8_t light_on[4];
    float light_dir[4][3];     // world, TOWARD the light, length 1
    float light_color[4][3];
    uint8_t shine_on;          // 1: shine[] is used
    float shine[128];          // strength of the highlight for level 0..127
    float shine_power;         // about the same as pow(level, shine_power), for modern light models
    // DS formula: color = emission + for every light: light_color * (ambient + diffuse * max(0, n.l) + specular * s),
    // level = max(0, (n.l + n.z)^2 / (1 + l.z) - 1) in eye space (n.z, l.z: toward the viewer), only where n.l > 0;
    // s = level, or shine[level * 127] if shine_on. The sum is cut off at 1.
} gfx3d_material;

typedef struct gfx3d_camera {
    float view[16], prev_view[16];   // world to eye
    float proj[16], prev_proj[16];   // eye to clip (with the z of clip described above)
    uint8_t flat;                    // 1: no perspective (levels)
    uint8_t depth_is_w;              // 1: the DS compares distance (w) instead of z in this frame
} gfx3d_camera;

typedef struct gfx3d_batch {
    int32_t first_index, index_count;     // in list.index, triangles
    int32_t first_vertex, vertex_count;   // the vertices they use, all in one piece
    int16_t texture;       // in list.texture, -1 = none
    int16_t material;      // in list.material, -1 = no lit vertex
    int16_t camera;        // in list.camera
    int16_t model;         // in list.model, -1 = not from a model file (particles, squares made by the game)
    int16_t node, mat;     // number of the node and the material inside the model, -1 = none
    const char *node_name, *mat_name;     // "" = none
    uint32_t object;       // the game object that was drawing: WideObject.id of wide.h, 0 = unknown
    uint16_t object_kind;  // its class number
    uint8_t kind, mode;    // GFX3D_SOLID .., GFX3D_MODULATE ..
    float alpha;           // 0..1, of the polygon
    uint8_t id;            // polygon id 0..63
    uint8_t wrap_s, wrap_t;
    uint8_t faces;
    uint8_t depth_equal;   // 1: drawn onto a surface with the same depth. z is already moved a little to the viewer: use LEQUAL
    uint8_t depth_write;
    uint8_t fog;
    uint8_t wire;          // 1: only the outline is drawn
    // Hints for filtering
    uint8_t rect;          // 1: separate rectangles cut out of a texture: keep u, v inside uv_rect + half a texel
    uint8_t pixel_exact;   // 1: one texel per DS pixel and not turned: a flat picture, best with a sharp filter
    uint8_t flat;          // 1: all its triangles lie in one plane facing the viewer
    uint8_t clipped;       // 1: only visible inside clip_rect (a viewport smaller than the picture)
    int16_t clip_rect[4];  // x, y, w, h in DS pixels
    float box[4];          // on the DS picture: left, top, right, bottom in DS pixels (may reach outside)
    uint32_t order;        // place in the DS drawing order
} gfx3d_batch;

typedef struct gfx3d_bone {      // node n of a model
    float m[12], prev_m[12];     // node to world, not rounded
    const char *name;
    int16_t parent;              // -1 = none
    uint8_t valid;               // 0: the model has no such joint, m is then the model's own place
    uint8_t visible;             // the game shows the shapes of this node
} gfx3d_bone;

typedef struct gfx3d_anim {
    char kind[5];                // "J.AC" bones, "M.AM" colours, "M.TA" texture movement, "M.TP" texture change, "V.AV" visibility
    int32_t file, index;         // ROM file and number inside it, -1 = unknown
    const char *name;
    float frame, prev_frame;     // counted from 0
    int frame_count;
    float weight;                // 0..1. Two bone animations at once = the game crosses over from one to the other
} gfx3d_anim;

typedef struct gfx3d_model {     // one drawing of one model
    uint64_t key;                // number of the model, from its shapes and node names. The same in every run
    int32_t file, index;         // ROM file (game/include/main/file_ids.h) and number inside it, -1 = unknown
    const char *name;
    uint32_t object;             // see gfx3d_batch
    uint16_t object_kind;
    uint16_t part;               // 0, 1, 2 ..: n-th drawing of the same model by this object in this frame
    int16_t camera;
    uint8_t is_new;              // 1: no such drawing in the last frame
    uint8_t bone_scaling;        // 0 plain, 1 Maya (parents do not scale children), 2 Softimage
    float base[12], prev_base[12];  // where the game put the model, before any bone
    int32_t first_bone, bone_count; // in list.bone
    int32_t anim_count;
    gfx3d_anim anim[6];
} gfx3d_model;

typedef struct gfx3d_fog {       // d = DS depth 0..1: clip.z / clip.w, or clip.w / 4096 if camera.depth_is_w
    uint8_t on;                  // step = max(0, d - start) / width, density = mix of table[step], table[step + 1]
    uint8_t alpha_only;          // colour stays, only alpha changes
    float color[4];
    float start, width;
    float table[33];             // 0..1. The last value goes on
} gfx3d_fog;

typedef struct gfx3d_list {
    uint32_t frame;              // number of the polygon list. Another list always has another number, also when the
                                 // game went back to a saved state and played the same moment again
    uint8_t is_new;              // 0: the same list as at the last vblank, nothing moved
    uint8_t blend_on;            // 0: translucent polygons replace instead of blending
    uint8_t edge_on;             // outlines
    float alpha_ref;             // pixels with this alpha or less are left out
    int vertex_count, index_count, batch_count, first_soft;
    int texture_count, material_count, camera_count, model_count, bone_count;
    const gfx3d_vertex *vertex;
    const uint32_t *index;       // absolute vertex numbers
    const gfx3d_batch *batch;
    const gfx3d_texture *texture;
    const gfx3d_material *material;
    const gfx3d_camera *camera;
    const gfx3d_model *model;
    const gfx3d_bone *bone;
    float clear_color[4];        // behind everything, straight alpha
    uint8_t clear_id, clear_fog, clear_image;  // clear_image: a picture from VRAM instead, not in this list
    gfx3d_fog fog;
    uint32_t toon[32];           // 0xffBBGGRR
    uint32_t edge[8];            // by polygon id / 8
    int welded;                  // vertices moved onto an almost equal point
    int smoothed;                // vertices with a worked out normal
} gfx3d_list;

typedef struct gfx3d_list_options {
    uint8_t weld;            // 1 (default): points that are equal except for rounding become equal
    float weld_distance;     // DS pixels, default 0.02. The game's models have no wider gaps: their polygons share corners
                             // across bones. Small models have real details 0.1 apart, so do not go much higher
    uint8_t smooth_normals;  // 1: normals for shapes that only have vertex colours, where the shape allows it. Default 0
    float crease;            // cosine: edges sharper than this stay sharp, default 0.5 (60 degrees)
    uint8_t merge;           // 1 (default): solid polygons with the same state become one batch where the order is free
} gfx3d_list_options;
void gfx3d_set_list_options(const gfx3d_list_options *options);  // NULL = defaults

// Switches the extra work on and off (off at start). Lists start with the next frame.
void gfx3d_list_enable(int on);
const gfx3d_list *gfx3d_draw_list(void);   // NULL while off or before the first frame

// A texture of the last list, NULL = not in it.
const gfx3d_texture *gfx3d_find_texture(uint64_t key);
// Asked once for every new key. Fill out and return 1 if there is a better picture (for example from hd.h).
typedef int (*gfx3d_texture_lookup)(void *user, const gfx3d_texture *texture, gfx3d_image *out);
void gfx3d_set_texture_lookup(gfx3d_texture_lookup lookup, void *user);  // also forgets all answers
void gfx3d_forget_textures(void);  // every texture is_new again, for a renderer that starts over

// ---------------------------------------------------------------- where a polygon comes from (game side)
// core/platform/sys_draw3d.cpp answers this (draw3d_connect(), once in hw_boot after gfx3d_reset). It only reads the
// game's own state while a model is drawn. Without it the list works too, but nothing in it has a name.
typedef struct gfx3d_source {
    const void *model;         // model resource, NULL = no model is being drawn
    const void *render;        // render object
    uint32_t draw;             // goes up with every drawn model
    int16_t node, mat;         // of the shape that is drawn now, -1 = none yet
    int16_t bone;              // node whose matrix is calculated right now, -1 = none
    uint8_t visible;           // of the node
    uint32_t object;
    uint16_t object_kind;
    const int32_t *view;       // camera matrix of the game, 12 words 20.12, NULL = unknown
} gfx3d_source;
typedef struct gfx3d_source_info {  // asked once per drawn model
    uint64_t key;
    int32_t file, index, node_count, mat_count;
    uint8_t bone_scaling;
    char name[17];
    int16_t parent[64];        // of every node, -1 = none; a parent comes before its children
    uint8_t step[64];          // the nodes in the order in which the model works them out
    int step_count;
    int anim_count;
    struct {
        const void *res;
        char kind[5], name[17];
        int32_t file, index, frame, frame_count, weight;  // frame, weight: 4096 = 1
    } anim[6];
} gfx3d_source_info;
typedef struct gfx3d_source_calls {
    void (*now)(gfx3d_source *out);                     // called often: must be quick
    void (*model)(const gfx3d_source *s, gfx3d_source_info *out);
    void (*name)(const void *model, int is_material, int number, char out[17]);
} gfx3d_source_calls;
extern void (*gfx3d_wait_vblank)(void);  // called when the program must wait for the next vertical blank. NULL = never
void gfx3d_set_source(const gfx3d_source_calls *calls);  // NULL = none. The struct must stay alive

#ifdef __cplusplus
}
#endif
