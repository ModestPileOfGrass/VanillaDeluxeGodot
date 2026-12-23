// Lists of core/hw/gfx3d.h and core/hw/wide.h as named arrays of plain numbers (LinkArray in link.h).
// This is the only place that turns those structs into arrays. The meaning of every column is written next to it, and
// scripts/core/hd/render/hd_feed.gd has the same names.
#include <string.h>
#include "host.h"

void *host_array(LinkFrame *f, const char *name, uint32_t type, uint32_t count) {
    static const uint32_t SIZE[LINK_TYPES] = {4, 4, 8, 1, 8, 1};
    const uint32_t at = (f->blob_used + 15) & ~15u, bytes = SIZE[type] * count;
    if (f->array_count >= LINK_ARRAYS || at > LINK_BLOB || bytes > LINK_BLOB - at) {
        f->blob_full = 1;
        return nullptr;
    }
    LinkArray &a = f->array[f->array_count++];
    strncpy(a.name, name, sizeof a.name - 1);
    a.type = type;
    a.count = count;
    a.offset = at;
    f->blob_used = at + bytes;
    return f->blob + at;
}

void host_lists_want(const LinkCommand *c) { (void) c; }

void host_lists_pack(LinkFrame *f, uint32_t want) {
    (void) want;
    f->array_count = f->blob_used = f->blob_full = 0;
}

int host_query(const LinkCommand *c) {
    (void) c;
    return -1;
}
