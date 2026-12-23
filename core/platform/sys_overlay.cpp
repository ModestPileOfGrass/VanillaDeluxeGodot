// Overlays. On the DS an overlay is loaded over another one: it gets fresh data, zeroed variables and its static
// constructors run again. Here every overlay is part of the program, so loading one restores its initial data, clears
// its variables and runs its constructors. build.py groups each overlay's data between marker symbols.
#include "platform.h"
#include "types.h"
#include "type_string_match_and_global_object_register.h"

extern "C" {
u8 **hw_overlay_initial;  // copies of the initial data
}

extern "C" {
void *malloc(__SIZE_TYPE__ size);
void *memcpy(void *dst, const void *src, __SIZE_TYPE__ size);
void *memset(void *dst, int value, __SIZE_TYPE__ size);
void *__dso_handle = 0;

// ---------------------------------------------------------------- destructors of static objects
// The compiler registers them here. They go on the SDK's own chain, newest first.
enum { MAX_DESTRUCTORS = 4096 };
static Unk0207fec0 sNodes[MAX_DESTRUCTORS];

int __cxa_atexit(void (*destructor)(void *), void *object, void *dso) {
    for (s32 i = 0; i < MAX_DESTRUCTORS; i++) {
        if (sNodes[i].mUnk_04 != 0) continue;
        __register_global_object((u32) object, (u32) destructor, &sNodes[i]);
        return 0;
    }
    hw_panic("too many static objects");
    return 1;
}

static const OverlayGroup *group_of(int id) {
    for (int i = 0; i < hw_group_count; i++)
        if (hw_groups[i].id == id) return &hw_groups[i];
    return 0;
}

static BOOL is_inside(const OverlayGroup *g, u32 object) {
    const u8 *p = (const u8 *) object;
    return (p >= g->data_begin && p < g->data_end) || (p >= g->bss_begin && p < g->bss_end);
}

void overlay_run_destructors(int id) {
    const OverlayGroup *g = group_of(id);
    if (g == NULL) return;
    for (;;) {
        Unk0207fec0 **link = &gGlobalDestructorChain;
        while (*link != NULL && !is_inside(g, (*link)->mUnk_08)) link = (Unk0207fec0 **) &(*link)->mUnk_00;
        Unk0207fec0 *node = *link;
        if (node == NULL) return;
        *link = (Unk0207fec0 *) node->mUnk_00;
        void (*destructor)(u32) = (void (*)(u32)) node->mUnk_04;
        u32 object = node->mUnk_08;
        node->mUnk_04 = 0;  // free again
        destructor(object);
    }
}

// ---------------------------------------------------------------- data
static void restore(int index) {
    const OverlayGroup *g = &hw_groups[index];
    memcpy(g->data_begin, hw_overlay_initial[index], g->data_end - g->data_begin);
    memset(g->bss_begin, 0, g->bss_end - g->bss_begin);
}

void overlays_boot(void) {
    if (hw_overlay_initial == NULL) {
        hw_overlay_initial = (u8 **) malloc(hw_group_count * sizeof *hw_overlay_initial);
        for (int i = 0; i < hw_group_count; i++) {
            __SIZE_TYPE__ size = hw_groups[i].data_end - hw_groups[i].data_begin;
            hw_overlay_initial[i] = (u8 *) malloc(size);
            memcpy(hw_overlay_initial[i], hw_groups[i].data_begin, size);
        }
        return;
    }
    for (int i = 0; i < hw_group_count; i++) restore(i);
    memset(sNodes, 0, sizeof sNodes);
}

void overlay_restore(int id) {
    for (int i = 0; i < hw_group_count; i++) {
        if (hw_groups[i].id != id) continue;
        // Objects of the last use whose destructors never ran must not run later on fresh data.
        for (Unk0207fec0 **link = &gGlobalDestructorChain; *link != NULL;) {
            Unk0207fec0 *node = *link;
            if (is_inside(&hw_groups[i], node->mUnk_08)) {
                *link = (Unk0207fec0 *) node->mUnk_00;
                node->mUnk_04 = 0;
            } else {
                link = (Unk0207fec0 **) &node->mUnk_00;
            }
        }
        restore(i);
        return;
    }
}

void overlay_run_constructors(int id) {
    const OverlayGroup *g = group_of(id);
    if (g == NULL) return;
    for (void (**c)(void) = g->ctors_begin; c < g->ctors_end; c++)
        if (*c != NULL) (*c)();
}

}  // extern "C"
