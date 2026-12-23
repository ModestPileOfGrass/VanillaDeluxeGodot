// Tells the 3D draw list (core/hw/gfx3d.h) which model, node, material, animation and object a polygon belongs to.
// Only reads the game's own state while NNS_G3dDraw runs; nothing in the game had to be changed for it.
#include "gfx3d.h"
#include "types.h"
#include "model_draw_state.h"
#include "model_material_set.h"
#include "model_set_and_texture_getters.h"
#include "render_object_resources_5.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_3/model_render_state.h"
#include "main/remembered_game_state.h"
#include "linked_list_ops.h"
#include "main/file_slot.h"
#include "main/frame_counter.h"

// Set by the game side of wide.h while an object draws. Missing = every object is "unknown".
extern "C" __attribute__((weak)) uint32_t wide_drawing_id;
extern "C" __attribute__((weak)) uint16_t wide_drawing_kind;

extern "C" u8 hw_main_arena[0x2afe20];  // sys_boot.cpp: all files the game loads are in here

namespace {

struct Drawing {              // the model that is being drawn
    const NNSG3dRenderObj *obj;
    const u8 *command;        // how far it is
    u32 number;
} sNow;

// A resource (model or animation) inside its file
struct Found {
    const void *res;
    u32 check;                // of the first bytes, notices another file at the same address
    const NNSG3dResFileHeader *file;
    s32 fileId, index;
    char name[17];
    u64 key;
};
Found sCache[512];

const u32 kFileMarks[] = {0x30444d42, 0x30414342, 0x30415442, 0x30505442, 0x30414d42, 0x30415642};  // BMD0 BCA0 BTA0 BTP0 BMA0 BVA0

NNSG3dResDictEntryHeader *entries_of(const NNSG3dResDict *dict) { return PTR_AT(NNSG3dResDictEntryHeader, dict, dict->mOfsEntry); }

void copy_name(const NNSG3dResDict *dict, u32 index, char *out) {
    out[0] = 0;
    if (index >= dict->mNumEntry) return;
    const NNSG3dResDictEntryHeader *e = entries_of(dict);
    const char *s = PTR_AT(char, e, e->mOfsName + index * 16);
    int i = 0;
    for (; i < 16 && s[i]; i++) out[i] = s[i];
    out[i] = 0;
}

s32 file_id_of(const void *file) {
    for (u32 set = 0; set < 2; set++) {
        const FileSlot *slots = set ? gAlternateFileSlots : gFileSlots;
        for (u32 i = 0; i < 128; i++) {
            const u8 *data = (const u8 *) slots[i].mData;
            if (data != NULL && slots[i].mId != 0xffff && (const u8 *) file >= data && (const u8 *) file < data + slots[i].mSize)
                return slots[i].mId;
        }
    }
    return -1;
}

u32 quick_check(const void *res) {
    const u32 *w = (const u32 *) res;
    u32 h = 0;
    for (u32 i = 0; i < 16; i++) h = (h ^ w[i]) * 0x9e3779b1;  // sizes, offsets and counts; the game never changes them
    return h ^ h >> 15;
}

// Finds the file around a resource by its mark, and the entry of the file's directory that points to the resource.
const Found &find_resource(const void *res) {
    Found &f = sCache[((u32) res >> 2 ^ (u32) res >> 11) & 511];
    const u32 check = quick_check(res);
    if (f.res == res && f.check == check) return f;
    __builtin_memset(&f, 0, sizeof f);
    f.res = res;
    f.check = check;
    f.fileId = f.index = -1;
    const u32 *p = (const u32 *) res;
    if ((const u8 *) res < hw_main_arena || (const u8 *) res >= hw_main_arena + sizeof hw_main_arena) return f;
    for (u32 back = 4; back < 0x20000; back++) {
        const u32 *q = p - back;
        if ((const u8 *) q < hw_main_arena) break;
        BOOL mark = FALSE;
        for (u32 m : kFileMarks) mark |= *q == m;
        if (!mark) continue;
        const NNSG3dResFileHeader *file = (const NNSG3dResFileHeader *) q;
        if (file->mByteOrder != 0xfeff || file->mHeaderSize != 0x10 || file->mFileSize <= back * 4) break;
        f.file = file;
        const NNSG3dResMdlSet *set = NNS_G3dGetMdlSet(file);  // all these files start with one directory like this
        const NNSG3dResDictEntryHeader *e = entries_of(&set->mDict);
        for (u32 i = 0; i < set->mDict.mNumEntry; i++)
            if ((const u8 *) set + *(const u32 *) (e->mData + e->mSizeUnit * i) == (const u8 *) res) {
                f.index = i;
                copy_name(&set->mDict, i, f.name);
            }
        f.fileId = file_id_of(file);
        break;
    }
    return f;
}

// Number of a model from its shapes, which the game never changes
u64 model_key(const NNSG3dResMdl *mdl) {
    u64 k = 0xcbf29ce484222325ULL;
    const u32 end = mdl->mOfsEvpMtx > mdl->mOfsShp ? mdl->mOfsEvpMtx : mdl->mSize;
    for (u32 i = mdl->mOfsShp; i + 4 <= end; i += 4) k = (k ^ *PTR_AT(u32, mdl, i)) * 0x100000001b3ULL;
    return k != 0 ? k : 1;
}

// The nodes in the order of the model's own commands, with their parents
void read_nodes(const NNSG3dResMdl *mdl, gfx3d_source_info *out) {
    for (s16 &p : out->parent) p = -1;
    const u8 *c = PTR_AT(u8, mdl, mdl->mOfsSbc), *end = PTR_AT(u8, mdl, mdl->mOfsMat);
    while (c < end) {
        const u32 op = *c & 0x1f, more = (*c >> 5 & 1) + (*c >> 6 & 1);
        switch (op) {
            case 1: return;
            case 2: c += 3; break;                 // node
            case 3: case 4: case 5: c += 2; break;  // matrix, material, shape
            case 6:                                // joint: node, parent
                if (c[1] < 64 && out->step_count < 64) {
                    out->parent[c[1]] = c[2] == c[1] || c[2] >= 64 ? -1 : c[2];
                    out->step[out->step_count++] = c[1];
                }
                c += 4 + more;
                break;
            case 7: case 8: c += 2 + more; break;   // billboards
            case 9: c += (c[2] + 1) * 3; break;     // mixed matrix
            case 10: c += 9; break;
            case 12: case 13: c += 3; break;
            default: c++; break;
        }
    }
}

void draw_now(gfx3d_source *out) {
    out->view = (const int32_t *) &NNS_G3dGlb.mCameraMtx;
    if (&wide_drawing_id != NULL) out->object = wide_drawing_id;
    else if (gLoopProcNumber == 5 && gCurrentObject != NULL && gCurrentObject->mOwner != NULL) {  // 5 = the game's list of draw calls is running
        out->object = gCurrentObject->mOwner->mId;
        out->object_kind = gCurrentObject->mOwner->mKindNumber;
    }
    if (&wide_drawing_kind != NULL) out->object_kind = wide_drawing_kind;
    const NNSG3dRS *rs = NNS_G3dRS;
    if (rs == NULL || rs->mRenderObj == NULL || rs->mC == NULL) {
        sNow.obj = NULL;
        return;
    }
    if (sNow.obj != rs->mRenderObj || rs->mC < sNow.command) sNow.number++;  // the same object again starts over
    sNow.obj = rs->mRenderObj;
    sNow.command = rs->mC;
    out->model = rs->mRenderObj->mResMdl;
    out->render = rs->mRenderObj;
    out->draw = sNow.number;
    if (rs->mFlag & 4) out->node = rs->mCurrentNode;
    if (rs->mFlag & 8) out->mat = rs->mCurrentMat;
    out->visible = rs->mFlag & 1;
    if ((*rs->mC & 0x1f) == 6) out->bone = rs->mC[1];  // working on a joint
}

void draw_model(const gfx3d_source *s, gfx3d_source_info *out) {
    const NNSG3dResMdl *mdl = (const NNSG3dResMdl *) s->model;
    const NNSG3dRenderObj *obj = (const NNSG3dRenderObj *) s->render;
    Found &f = const_cast<Found &>(find_resource(mdl));
    if (f.key == 0) f.key = model_key(mdl);
    out->key = f.key;
    out->file = f.fileId;
    out->index = f.index;
    __builtin_memcpy(out->name, f.name, sizeof out->name);
    out->node_count = mdl->mInfo.mNumNode;
    out->mat_count = mdl->mInfo.mNumMat;
    out->bone_scaling = mdl->mInfo.mScalingRule;
    read_nodes(mdl, out);
    const NNSG3dAnmObj *lists[3] = {obj->mAnmJnt, obj->mAnmMat, obj->mAnmVis};
    for (const NNSG3dAnmObj *a : lists)
        for (; a != NULL && out->anim_count < 6; a = a->mNext) {
            if (a->mResAnm == NULL) continue;
            const AnimationResource *res = (const AnimationResource *) a->mResAnm;
            const Found &r = find_resource(res);
            auto &o = out->anim[out->anim_count++];
            o.res = res;
            o.kind[0] = res->mCategory0;
            o.kind[1] = '.';
            o.kind[2] = res->mCategory1 & 0xff;
            o.kind[3] = res->mCategory1 >> 8;
            o.kind[4] = 0;
            __builtin_memcpy(o.name, r.name, sizeof o.name);
            o.file = r.fileId;
            o.index = r.index;
            o.frame = a->mFrame;
            o.frame_count = res->mFrameCount;
            o.weight = a->mRatio;
        }
}

void draw_name(const void *model, int is_material, int number, char out[17]) {
    const NNSG3dResMdl *mdl = (const NNSG3dResMdl *) model;
    copy_name(is_material ? &PTR_AT(NNSG3dResMat, mdl, mdl->mOfsMat)->mDict : &mdl->mNodeInfo, number, out);
}

const gfx3d_source_calls kCalls = {draw_now, draw_model, draw_name};

}  // namespace

// Call once after gfx3d_reset, in hw_boot.
extern "C" void draw3d_connect(void) {
    __builtin_memset(sCache, 0, sizeof sCache);
    __builtin_memset(&sNow, 0, sizeof sNow);
    gfx3d_set_source(&kCalls);
    gfx3d_wait_vblank = hw_wait_vblank;
}
