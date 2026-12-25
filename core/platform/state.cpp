// Complete save and restore of the running game. See state.h.
//
// Every tracked page has a copy ("shadow") that holds what the page was at the newest save. A new save looks only at the
// warm pages: where the page differs from its shadow, the old shadow goes into the save's list of changes and a new copy
// is made. Going back walks these lists from the newest save to the wanted one and copies each touched page once.
#ifdef _WIN32  // other targets: see state_wasm.cpp
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <emmintrin.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "host_fiber.h"
#include "platform.h"
#include "state.h"

extern "C" unsigned char hw_begin_data_own[], hw_end_data_own[], hw_begin_bss_own[], hw_end_bss_own[];
extern "C" uint32_t hw_screen3d[192][256];
extern "C" uint8_t **hw_overlay_initial;

// The drawing parts keep their lists themselves, see gfx3d.h and wide.h. A part without these functions gets empty ones.
extern "C" {
void gfx3d_state_save(int slot);
void gfx3d_state_load(int slot);
void gfx3d_state_drop(int slot);
void gfx2d_state_save(int slot);
void gfx2d_state_load(int slot);
void gfx2d_state_drop(int slot);
void wide_state_save(int slot);
void wide_state_load(int slot);
void wide_state_drop(int slot);
void wide_state_skip(void);
void __cdecl state_no_skip(void) {}
void __cdecl state_no_module(int slot) { (void) slot; }
}
#pragma comment(linker, "/alternatename:_gfx3d_state_save=_state_no_module")
#pragma comment(linker, "/alternatename:_gfx3d_state_load=_state_no_module")
#pragma comment(linker, "/alternatename:_gfx3d_state_drop=_state_no_module")
#pragma comment(linker, "/alternatename:_gfx2d_state_save=_state_no_module")
#pragma comment(linker, "/alternatename:_gfx2d_state_load=_state_no_module")
#pragma comment(linker, "/alternatename:_gfx2d_state_drop=_state_no_module")
#pragma comment(linker, "/alternatename:_wide_state_save=_state_no_module")
#pragma comment(linker, "/alternatename:_wide_state_load=_state_no_module")
#pragma comment(linker, "/alternatename:_wide_state_drop=_state_no_module")
#pragma comment(linker, "/alternatename:_wide_state_skip=_state_no_skip")

namespace {

int sTelling;                // one call inside another one is not told
struct Told {
    Told(int what, uint32_t value) {
        if (state_told && sTelling == 0) state_told(what, value);
        sTelling++;
    }
    ~Told() { sTelling--; }
};

const StateModule GFX3D = {"gfx3d", nullptr, gfx3d_state_save, gfx3d_state_load, gfx3d_state_drop, nullptr, nullptr};
const StateModule GFX2D = {"gfx2d", nullptr, gfx2d_state_save, gfx2d_state_load, gfx2d_state_drop, nullptr, nullptr};
const StateModule WIDE = {"wide", nullptr, wide_state_save, wide_state_load, wide_state_drop, nullptr, nullptr};


enum : uint32_t {
    PAGE = 4096,
    MAX_RANGES = 256,
    MAX_MODULES = 16,
    CALM = 40,       // saves without a change until a page is protected again
    BUSY = 3,        // after so many changes in a row a page counts as changed without a look ...
    LOOK = 15,       // ... except at every 16th save
    MAX_RUN = 64,    // pages opened at once when the game writes one page after the other (loading)
    NO_PAGE = 0xffffffff,
};

struct Range { uint32_t begin, end; };

// A part of one memory page. Nearly always the whole page; pages at the edge of a range have less, or several parts.
struct Piece { uint32_t address; uint16_t size; };

struct Page {
    uint32_t address;
    uint32_t first;      // piece
    uint8_t *shadow;     // PAGE bytes, same offsets as the page
    uint16_t pieces;
    uint8_t warm;        // 0 = write protected
    uint8_t calm;        // saves without a change
    uint8_t busy;        // changes in a row
    uint8_t whole;       // one piece that is the full page
    uint8_t mark;        // used while loading
};

struct Change { uint32_t page; uint8_t *old; };

struct Save {
    uint32_t number;     // step
    Change *change;      // what the pages were at the save before this one
    int changes, room;
    uint8_t *stacks;
    size_t stacks_size, stacks_room;
};

Range sAdded[MAX_RANGES], sSkipped[MAX_RANGES];
int sAddedCount, sSkippedCount;
const StateModule *sModule[MAX_MODULES];
int sModules;

bool sOpen;
Page *sPage;
int sPages;
Piece *sPiece;
int sPieces;
uint32_t *sPageOf;       // address / PAGE -> page number + 1. The program uses only the lower 2 GB
uint32_t *sWarm;
volatile long sWarmCount;
uint8_t *sShadows;       // one block for the first copies
Save sSave[STATE_MAX_SAVES];
int sKeep;
int sOrder[STATE_MAX_SAVES], sCount;  // places of the saves in sSave, oldest first
uint32_t sLastFault, sRun;
StateStats sStats;
volatile long sLock;
void *sHandler;

double now_us() {
    static LARGE_INTEGER rate;
    LARGE_INTEGER t;
    if (!rate.QuadPart) QueryPerformanceFrequency(&rate);
    QueryPerformanceCounter(&t);
    return (double) t.QuadPart * 1e6 / (double) rate.QuadPart;
}

void *need(void *p) {
    if (!p) hw_panic("no memory to save the game");
    return p;
}

// ---------------------------------------------------------------- copies of pages
struct Free { Free *next; };
Free *sFree;
size_t sHeld;

uint8_t *take_copy() {
    if (!sFree) {
        enum { MANY = 64 };
        uint8_t *block = (uint8_t *) need(VirtualAlloc(nullptr, MANY * PAGE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
        for (int i = 0; i < MANY; i++) {
            Free *f = (Free *) (block + i * PAGE);
            f->next = sFree;
            sFree = f;
        }
        sHeld += MANY * PAGE;
    }
    Free *f = sFree;
    sFree = f->next;
    return (uint8_t *) f;
}

void give_copy(uint8_t *p) {
    Free *f = (Free *) p;
    f->next = sFree;
    sFree = f;
}

inline void copy_page(void *to, const void *from) {
    __m128i *d = (__m128i *) to;
    const __m128i *s = (const __m128i *) from;
    for (int i = 0; i < 256; i += 4) {
        __m128i a = _mm_load_si128(s + i), b = _mm_load_si128(s + i + 1), c = _mm_load_si128(s + i + 2), e = _mm_load_si128(s + i + 3);
        _mm_store_si128(d + i, a);
        _mm_store_si128(d + i + 1, b);
        _mm_store_si128(d + i + 2, c);
        _mm_store_si128(d + i + 3, e);
    }
}

inline bool same_page(const void *a, const void *b) {
    const __m128i *p = (const __m128i *) a, *q = (const __m128i *) b;
    for (int i = 0; i < 256; i += 8) {
        __m128i x = _mm_cmpeq_epi8(_mm_load_si128(p + i), _mm_load_si128(q + i));
        for (int k = 1; k < 8; k++) x = _mm_and_si128(x, _mm_cmpeq_epi8(_mm_load_si128(p + i + k), _mm_load_si128(q + i + k)));
        if (_mm_movemask_epi8(x) != 0xffff) return false;
    }
    return true;
}

bool same(const Page &p) {
    if (p.busy >= BUSY) return false;  // very likely. Copying a page that did not change does no harm
    if (p.whole) return same_page((const void *) p.address, p.shadow);
    for (int i = 0; i < p.pieces; i++) {
        const Piece &e = sPiece[p.first + i];
        if (memcmp((const void *) e.address, p.shadow + (e.address - p.address), e.size)) return false;
    }
    return true;
}

void to_copy(const Page &p, uint8_t *copy) {
    if (p.whole) return copy_page(copy, (const void *) p.address);
    for (int i = 0; i < p.pieces; i++) {
        const Piece &e = sPiece[p.first + i];
        memcpy(copy + (e.address - p.address), (const void *) e.address, e.size);
    }
}

void from_copy(const Page &p, const uint8_t *copy) {
    if (p.whole) return copy_page((void *) p.address, copy);
    for (int i = 0; i < p.pieces; i++) {
        const Piece &e = sPiece[p.first + i];
        memcpy((void *) e.address, copy + (e.address - p.address), e.size);
    }
}

// ---------------------------------------------------------------- write protection
void protect(uint32_t address, uint32_t size, bool on) {
    DWORD old;
    if (!VirtualProtect((void *) address, size, on ? PAGE_READONLY : PAGE_READWRITE, &old))
        hw_panic("cannot change the protection of %08x (%lu)", address, GetLastError());
}

void warm_up(uint32_t n) {
    Page &p = sPage[n];
    p.calm = p.busy = 0;
    if (p.warm) return;
    p.warm = 1;
    sWarm[sWarmCount++] = n;
}

// The first write to a protected page ends up here, on whatever thread did it.
LONG CALLBACK on_fault(EXCEPTION_POINTERS *e) {
    const EXCEPTION_RECORD *r = e->ExceptionRecord;
    if (r->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || r->ExceptionInformation[0] != 1 || !sOpen) return EXCEPTION_CONTINUE_SEARCH;
    const uint32_t address = (uint32_t) r->ExceptionInformation[1];
    if (address >= 0x80000000) return EXCEPTION_CONTINUE_SEARCH;
    const uint32_t n = sPageOf[address / PAGE];
    if (!n) return EXCEPTION_CONTINUE_SEARCH;
    while (InterlockedExchange(&sLock, 1)) YieldProcessor();
    const uint32_t first = n - 1;
    if (!sPage[first].warm) {
        // Writing one page after the other: open more of them each time.
        sRun = first == sLastFault ? (sRun < MAX_RUN ? sRun * 2 : MAX_RUN) : 1;
        uint32_t count = 0;
        while (count < sRun && first + count < (uint32_t) sPages && !sPage[first + count].warm &&
               sPage[first + count].address == sPage[first].address + count * PAGE) count++;
        protect(sPage[first].address, count * PAGE, false);
        for (uint32_t i = 0; i < count; i++) warm_up(first + i);
        sLastFault = first + count;
        sStats.faults++;
    }
    InterlockedExchange(&sLock, 0);
    host_low_memory_goes_on(e->ContextRecord);
    return EXCEPTION_CONTINUE_EXECUTION;
}

// ---------------------------------------------------------------- the list of pages
int compare_range(const void *a, const void *b) {
    const Range *x = (const Range *) a, *y = (const Range *) b;
    return x->begin < y->begin ? -1 : x->begin > y->begin;
}

void add_range(Range *list, int *count, uint32_t begin, uint32_t end) {
    if (begin >= end) return;
    if (*count >= (int) MAX_RANGES) hw_panic("too many state ranges");
    list[(*count)++] = {begin, end};
}

void add_block(const void *begin, const void *end) {
    add_range(sAdded, &sAddedCount, (uint32_t) (UINT_PTR) begin, (uint32_t) (UINT_PTR) end);
}

void find_pages(const Range *range, int count) {
    int pages = 0, pieces = 0;
    for (int pass = 0; pass < 2; pass++) {
        pages = pieces = 0;
        uint32_t last = NO_PAGE;
        for (int i = 0; i < count; i++) {
            for (uint32_t a = range[i].begin; a < range[i].end;) {
                const uint32_t page = a & ~(PAGE - 1);
                uint32_t end = page + PAGE;
                if (end > range[i].end) end = range[i].end;
                if (page != last) {
                    last = page;
                    if (pass) {
                        Page &p = sPage[pages];
                        p.address = page;
                        p.first = (uint32_t) pieces;
                        sPageOf[page / PAGE] = (uint32_t) pages + 1;
                    }
                    pages++;
                }
                if (pass) {
                    sPiece[pieces].address = a;
                    sPiece[pieces].size = (uint16_t) (end - a);
                    Page &p = sPage[pages - 1];
                    p.pieces++;
                    p.whole = end - a == PAGE;
                }
                pieces++;
                a = end;
            }
        }
        if (!pass) {
            sPage = (Page *) need(calloc((size_t) pages, sizeof(Page)));
            sPiece = (Piece *) need(calloc((size_t) pieces, sizeof(Piece)));
            sWarm = (uint32_t *) need(calloc((size_t) pages, sizeof(uint32_t)));
        }
    }
    sPages = pages;
    sPieces = pieces;
}

// Ranges without the skipped parts, sorted and joined
int final_ranges(Range *out, int room) {
    qsort(sAdded, (size_t) sAddedCount, sizeof(Range), compare_range);
    qsort(sSkipped, (size_t) sSkippedCount, sizeof(Range), compare_range);
    int n = 0;
    uint32_t done = 0;
    for (int i = 0; i < sAddedCount; i++) {
        uint32_t a = sAdded[i].begin > done ? sAdded[i].begin : done;
        const uint32_t end = sAdded[i].end;
        for (int k = 0; k <= sSkippedCount && a < end; k++) {
            const uint32_t stop = k < sSkippedCount && sSkipped[k].begin < end ? sSkipped[k].begin : end;
            if (stop > a) {
                if (n && out[n - 1].end == a) out[n - 1].end = stop;
                else if (n < room) out[n++] = {a, stop};
                else hw_panic("too many state ranges");
                a = stop;
            }
            if (k < sSkippedCount && sSkipped[k].begin <= a && sSkipped[k].end > a) a = sSkipped[k].end;
        }
        if (end > done) done = end;
    }
    return n;
}

uint64_t mix(uint64_t h, const uint8_t *p, size_t size) {
    size_t i = 0;
    uint64_t v;
    for (; i + 8 <= size; i += 8) {
        memcpy(&v, p + i, 8);
        h = (h ^ v) * 0x9e3779b97f4a7c15ull;
        h ^= h >> 29;
    }
    for (; i < size; i++) h = (h ^ p[i]) * 0x100000001b3ull;
    return h;
}

Save &save_at(int i) { return sSave[sOrder[i]]; }

int find_save(uint32_t step) {
    for (int i = sCount - 1; i >= 0; i--)
        if (save_at(i).number == step) return i;
    return -1;
}

void drop_slot(int slot) {
    for (int i = 0; i < sModules; i++)
        if (sModule[i]->drop) sModule[i]->drop(slot);
}

void forget_changes(Save &s) {
    for (int i = 0; i < s.changes; i++) give_copy(s.change[i].old);
    s.changes = 0;
}

void drop_oldest() {
    drop_slot(sOrder[0]);
    forget_changes(save_at(0));
    for (int i = 1; i < sCount; i++) sOrder[i - 1] = sOrder[i];
    // The next one's list leads back to the dropped one: nobody needs it.
    if (--sCount) forget_changes(save_at(0));
}

int free_slot() {
    for (int slot = 0; slot < STATE_MAX_SAVES; slot++) {
        bool used = false;
        for (int i = 0; i < sCount; i++) used |= sOrder[i] == slot;
        if (!used) return slot;
    }
    return 0;
}

bool is_first_copy(const uint8_t *p) { return p >= sShadows && p < sShadows + (size_t) sPages * PAGE; }

}  // namespace

extern "C" {

void (*state_told)(int what, uint32_t value);

void state_add(void *begin, size_t size) { add_block(begin, (uint8_t *) begin + size); }

void state_skip(void *begin, size_t size) {
    add_range(sSkipped, &sSkippedCount, (uint32_t) (UINT_PTR) begin, (uint32_t) (UINT_PTR) begin + (uint32_t) size);
}

void state_add_module(const StateModule *module) {
    for (int i = 0; i < sModules; i++)
        if (sModule[i] == module) return;
    if (sModules >= (int) MAX_MODULES) hw_panic("too many state modules");
    sModule[sModules++] = module;
}

int state_is_open(void) { return sOpen; }
uint32_t state_newest(void) { return sCount ? save_at(sCount - 1).number : 0; }
uint32_t state_oldest(void) { return sCount ? save_at(0).number : 0; }
int state_has(uint32_t step) { return find_save(step) >= 0; }

int state_open(int saves) {
    if (saves < 1 || saves > STATE_MAX_SAVES) return 1;
    const Told told(STATE_OPENED, (uint32_t) saves);
    state_close();
    state_add_module(&GFX2D);
    state_add_module(&GFX3D);
    state_add_module(&WIDE);
    for (int i = 0; i < sModules; i++)
        if (sModule[i]->open) sModule[i]->open();
    for (int i = 0; i < hw_group_count; i++) {
        add_block(hw_groups[i].data_begin, hw_groups[i].data_end);
        add_block(hw_groups[i].bss_begin, hw_groups[i].bss_end);
    }
    add_block(hw_begin_data_own, hw_end_data_own);
    add_block(hw_begin_bss_own, hw_end_bss_own);
    // Outputs, and settings that the host may change at any time
    state_skip(hw_screen, sizeof hw_screen);
    state_skip(hw_screen3d, sizeof hw_screen3d);
    state_skip(&hw_top_is_main, sizeof hw_top_is_main);
    state_skip(&hw_no_draw, sizeof hw_no_draw);
    state_skip(&hw_fixed_clock, sizeof hw_fixed_clock);
    state_skip(&snd_muted, sizeof snd_muted);
    state_skip(&snd_direct, sizeof snd_direct);
    state_skip(snd_gain, sizeof snd_gain);
    // Addresses of the host's own memory. They never change, but are others on another PC
    state_skip(&hw_rom, sizeof hw_rom);
    state_skip(&hw_overlay_initial, sizeof hw_overlay_initial);
    wide_state_skip();

    static Range range[MAX_RANGES * 2];
    const int count = final_ranges(range, MAX_RANGES * 2);
    sPageOf = (uint32_t *) need(VirtualAlloc(nullptr, 0x80000000u / PAGE * 4, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    find_pages(range, count);
    sShadows = (uint8_t *) need(VirtualAlloc(nullptr, (size_t) sPages * PAGE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    for (int i = 0; i < sPages; i++) {
        sPage[i].shadow = sShadows + (size_t) i * PAGE;
        to_copy(sPage[i], sPage[i].shadow);
    }
    memset(&sStats, 0, sizeof sStats);
    sKeep = saves;
    sCount = 0;
    sWarmCount = 0;
    sLastFault = NO_PAGE;
    if (!sHandler) sHandler = AddVectoredExceptionHandler(1, on_fault);
    sOpen = true;
    for (int i = 0; i < sPages;) {
        int n = 1;
        while (i + n < sPages && sPage[i + n].address == sPage[i].address + (uint32_t) n * PAGE) n++;
        protect(sPage[i].address, (uint32_t) n * PAGE, true);
        i += n;
    }
    return 0;
}

void state_close(void) {
    if (!sOpen) return;
    const Told told(STATE_CLOSED, 0);
    for (int i = 0; i < sPages; i++)
        if (!sPage[i].warm) protect(sPage[i].address, PAGE, false);
    sOpen = false;
    if (sHandler) RemoveVectoredExceptionHandler(sHandler);
    sHandler = nullptr;
    while (sCount) drop_oldest();
    for (Save &s : sSave) {
        free((void *) s.change);
        free(s.stacks);
        memset((void *) &s, 0, sizeof s);
    }
    // Copies stay in the free list for the next time, except those in the block of first copies, which goes away.
    for (int i = 0; i < sPages; i++)
        if (!is_first_copy(sPage[i].shadow)) give_copy(sPage[i].shadow);
    for (Free **f = &sFree; *f;) {
        if (is_first_copy((const uint8_t *) *f)) *f = (*f)->next;
        else f = &(*f)->next;
    }
    VirtualFree(sShadows, 0, MEM_RELEASE);
    VirtualFree(sPageOf, 0, MEM_RELEASE);
    free(sPage);
    free(sPiece);
    free(sWarm);
    sShadows = nullptr;
    sPage = nullptr;
    sPiece = nullptr;
    sWarm = sPageOf = nullptr;
    sPages = sPieces = 0;
    sWarmCount = 0;
    sAddedCount = sSkippedCount = 0;
}

uint32_t state_save(void) {
    if (!sOpen) return 0;
    const Told told(STATE_SAVED, hw_frame);
    const double t = now_us();
    const uint32_t number = hw_frame;
    if (sCount && state_newest() >= number) state_drop_after(number - 1);
    while (sCount >= sKeep) drop_oldest();
    const int slot = free_slot();
    Save &s = sSave[slot];
    s.number = number;
    s.changes = 0;
    if (s.room < sWarmCount) {
        s.room = sWarmCount + 64;
        s.change = (Change *) need(realloc((void *) s.change, (size_t) s.room * sizeof(Change)));
    }
    int kept = 0;
    uint32_t cold = 0, cold_count = 0;  // neighbours are protected with one call
    const int count = sWarmCount;
    for (int i = 0; i < count; i++) {
        const uint32_t n = sWarm[i];
        Page &p = sPage[n];
        if (p.busy >= BUSY && ((number + n) & LOOK) == 0) p.busy = 0;
        if (!same(p)) {
            if (p.busy < BUSY) p.busy++;
            uint8_t *copy = take_copy();
            to_copy(p, copy);
            s.change[s.changes++] = {n, p.shadow};
            p.shadow = copy;
            p.calm = 0;
            sWarm[kept++] = n;
            continue;
        }
        p.busy = 0;
        if (++p.calm < CALM) {
            sWarm[kept++] = n;
            continue;
        }
        p.warm = 0;
        if (cold_count && cold + cold_count == n && p.address == sPage[cold].address + cold_count * PAGE) {
            cold_count++;
        } else {
            if (cold_count) protect(sPage[cold].address, cold_count * PAGE, true);
            cold = n;
            cold_count = 1;
        }
    }
    if (cold_count) protect(sPage[cold].address, cold_count * PAGE, true);
    sWarmCount = kept;
    sStats.changed = s.changes;
    if (!sCount) forget_changes(s);  // nothing before it
    const size_t size = host_fibers_size();
    if (size > s.stacks_room) {
        s.stacks_room = size + PAGE;
        s.stacks = (uint8_t *) need(realloc(s.stacks, s.stacks_room));
    }
    s.stacks_size = host_fibers_save(s.stacks);
    sOrder[sCount++] = slot;
    for (int i = 0; i < sModules; i++) sModule[i]->save(slot);
    sStats.stack_bytes = s.stacks_size;
    sStats.save_us = now_us() - t;
    return number;
}

int state_load(uint32_t step) {
    if (!sOpen) return 1;
    const int wanted = find_save(step);
    if (wanted < 0) return 1;
    const Told told(STATE_LOADED, step);
    const double t = now_us();
    static uint32_t *list;
    static int room;
    if (room < sPages) {
        room = sPages;
        list = (uint32_t *) need(realloc(list, (size_t) room * 4));
    }
    int count = 0;
    // What changed since the newest save
    for (int i = 0; i < sWarmCount; i++) {
        Page &p = sPage[sWarm[i]];
        if (same(p)) continue;
        p.mark = 1;
        list[count++] = sWarm[i];
    }
    // What changed between the wanted save and the newest one
    for (; sCount - 1 > wanted; sCount--) {
        Save &s = save_at(sCount - 1);
        for (int i = 0; i < s.changes; i++) {
            Page &p = sPage[s.change[i].page];
            give_copy(p.shadow);
            p.shadow = s.change[i].old;
            if (p.mark) continue;
            p.mark = 1;
            list[count++] = s.change[i].page;
        }
        s.changes = 0;
        drop_slot(sOrder[sCount - 1]);
    }
    for (int i = 0; i < count; i++) {
        Page &p = sPage[list[i]];
        if (!p.warm) {  // protected again since it changed
            protect(p.address, PAGE, false);
            warm_up(list[i]);
        }
        from_copy(p, p.shadow);
        p.mark = 0;
        p.calm = 0;
    }
    host_fibers_load(save_at(wanted).stacks);
    for (int i = 0; i < sModules; i++) sModule[i]->load(sOrder[wanted]);
    sStats.restored = count;
    sStats.load_us = now_us() - t;
    return 0;
}

// ---------------------------------------------------------------- try something and take it back
// A protected page is what its shadow says (that is what "protected" means here), so only the warm ones need a copy.
static uint8_t *sTry;
static StateTry *sTryList;
static int sTryRoom, sTryCount;
static uint8_t *sTryEdge;     // pages of which only a part belongs to the state

int state_try_begin(void) {
    if (!sOpen) return 0;
    if (sTryRoom < sWarmCount) {
        if (sTry) VirtualFree(sTry, 0, MEM_RELEASE);
        sTryRoom = sWarmCount + 256;
        sTry = (uint8_t *) need(VirtualAlloc(nullptr, (size_t) sTryRoom * PAGE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    }
    sTryCount = sWarmCount;
    for (int i = 0; i < sTryCount; i++) copy_page(sTry + (size_t) i * PAGE, (const void *) sPage[sWarm[i]].address);
    return 1;
}

int state_try_pages(const StateTry **list) {
    static int room;
    const int count = sWarmCount;   // pages that woke up meanwhile were added at the end
    if (room < count) {
        room = count + 256;
        sTryList = (StateTry *) need(realloc(sTryList, (size_t) room * sizeof(StateTry)));
    }
    int edges = 0;
    for (int i = 0; i < count; i++) {
        const Page &p = sPage[sWarm[i]];
        sTryList[i].address = p.address;
        sTryList[i].before = i < sTryCount ? sTry + (size_t) i * PAGE : p.shadow;
        if (i < sTryCount || p.whole) continue;
        if (!sTryEdge) sTryEdge = (uint8_t *) need(VirtualAlloc(nullptr, MAX_RANGES * 4 * PAGE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
        if (edges >= (int) MAX_RANGES * 4) hw_panic("too many state edges");
        uint8_t *copy = sTryEdge + (size_t) edges++ * PAGE;   // the shadow knows nothing about the other parts
        copy_page(copy, (const void *) p.address);
        for (int k = 0; k < p.pieces; k++) {
            const Piece &e = sPiece[p.first + k];
            memcpy(copy + (e.address - p.address), p.shadow + (e.address - p.address), e.size);
        }
        sTryList[i].before = copy;
    }
    *list = sTryList;
    return count;
}

void state_drop_before(uint32_t step) {
    if (!sCount || save_at(0).number >= step) return;
    const Told told(STATE_DROPPED_BEFORE, step);
    while (sCount && save_at(0).number < step) drop_oldest();
}

void state_drop_after(uint32_t step) {
    if (!sCount || state_newest() <= step) return;
    const Told told(STATE_DROPPED_AFTER, step);
    for (; sCount && state_newest() > step; sCount--) {
        Save &s = save_at(sCount - 1);
        for (int i = 0; i < s.changes; i++) {
            const uint32_t k = s.change[i].page;
            Page &p = sPage[k];
            give_copy(p.shadow);
            p.shadow = s.change[i].old;
            if (!p.warm) {  // it differs from its shadow now, so the next save must look at it
                protect(p.address, PAGE, false);
                warm_up(k);
            }
        }
        s.changes = 0;
        drop_slot(sOrder[sCount - 1]);
    }
}

// ---------------------------------------------------------------- the state as bytes
// Header, then for every page one word of flags for each 64 words (which words are not 0) and those words, then the
// threads, then the modules. Pages that are all zero are not written.
namespace {
struct Header {
    uint32_t magic, build, step, size, check;
    uint32_t pages, stacks, modules;
};
const uint32_t MAGIC = 0x31534456;  // "VDS1"

uint32_t check_sum(const uint8_t *p, size_t size) {
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < size; i++) {
        a += p[i];
        b += a;
    }
    return b * 65599u + a;
}
}  // namespace

uint32_t state_build_id(void) {
    static uint32_t id;
    if (id) return id;
    // The program itself: its code, as the linker wrote it. Addresses are fixed (build.py), so it is not changed at start.
    const uint8_t *self = (const uint8_t *) GetModuleHandleW(nullptr);
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCWSTR) (const void *) &state_build_id, (HMODULE *) &self);
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *) (self + ((const IMAGE_DOS_HEADER *) self)->e_lfanew);
    const IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    uint64_t h = mix(1, (const uint8_t *) &self, sizeof self);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++)
        if (!memcmp(sec[i].Name, ".text", 6)) h = mix(h, self + sec[i].VirtualAddress, sec[i].Misc.VirtualSize);
    h = mix(h, (const uint8_t *) sPiece, (size_t) sPieces * sizeof(Piece));
    id = (uint32_t) (h >> 32) | 1;
    return id;
}

size_t state_export(void *out, size_t room) {
    size_t most = sizeof(Header) + (size_t) sPages * (4 + PAGE / 32 + PAGE) + host_fibers_size() + 16;
    for (int i = 0; i < sModules; i++) most += 8 + (sModule[i]->pack ? sModule[i]->pack(nullptr) : 0);
    if (!out) return most;
    if (!sOpen || room < most) return 0;  // simple and safe: the caller asked how much there may be
    Header h = {MAGIC, state_build_id(), hw_frame, 0, 0, 0, 0, 0};
    uint8_t *p = (uint8_t *) out + sizeof h;
    alignas(16) static uint32_t word[PAGE / 4];
    for (int i = 0; i < sPages; i++) {
        memset(word, 0, sizeof word);
        to_copy(sPage[i], (uint8_t *) word);
        uint32_t *start = (uint32_t *) p, *flags = start + 1, any = 0;
        uint32_t *to = flags + PAGE / 128;
        for (uint32_t f = 0; f < PAGE / 128; f++) {
            uint32_t bits = 0;
            for (int k = 0; k < 32; k++)
                if (word[f * 32 + k]) {
                    bits |= 1u << k;
                    *to++ = word[f * 32 + k];
                }
            flags[f] = bits;
            any |= bits;
        }
        if (!any) continue;
        *start = (uint32_t) i;
        h.pages++;
        p = (uint8_t *) to;
    }
    h.stacks = (uint32_t) host_fibers_save(p);
    p += (h.stacks + 3) & ~3u;
    for (int i = 0; i < sModules; i++) {
        const uint32_t size = sModule[i]->pack ? (uint32_t) sModule[i]->pack(p + 4) : 0;
        memcpy(p, &size, 4);
        p += 4 + ((size + 3) & ~3u);
        h.modules++;
    }
    h.size = (uint32_t) (p - (uint8_t *) out);
    h.check = check_sum((uint8_t *) out + sizeof h, h.size - sizeof h);
    memcpy(out, &h, sizeof h);
    return h.size;
}

int state_import(const void *in, size_t size) {
    Header h;
    if (!sOpen || size < sizeof h) return 1;
    memcpy(&h, in, sizeof h);
    if (h.magic != MAGIC || h.size != size || check_sum((const uint8_t *) in + sizeof h, size - sizeof h) != h.check) return 1;
    if (h.build != state_build_id() || h.modules != (uint32_t) sModules) return 2;
    // The threads first: only they can fail.
    const uint8_t *p = (const uint8_t *) in + sizeof h;
    for (uint32_t i = 0; i < h.pages; i++) {
        const uint32_t *flags = (const uint32_t *) p + 1;
        int words = 0;
        for (uint32_t f = 0; f < PAGE / 128; f++) words += __builtin_popcount(flags[f]);
        p = (const uint8_t *) (flags + PAGE / 128 + words);
    }
    const uint8_t *stacks = p;
    if (!host_fibers_fit(stacks)) return 3;
    while (sCount) drop_oldest();
    p = (const uint8_t *) in + sizeof h;
    alignas(16) static uint32_t word[PAGE / 4];
    uint32_t left = h.pages;
    for (int i = 0; i < sPages; i++) {
        memset(word, 0, sizeof word);
        if (left && *(const uint32_t *) p == (uint32_t) i) {
            const uint32_t *flags = (const uint32_t *) p + 1, *from = flags + PAGE / 128;
            for (uint32_t f = 0; f < PAGE / 128; f++)
                for (uint32_t bits = flags[f]; bits; bits &= bits - 1) word[f * 32 + (uint32_t) __builtin_ctz(bits)] = *from++;
            p = (const uint8_t *) from;
            left--;
        }
        Page &g = sPage[i];
        g.busy = 0;
        bool equal = true;
        for (int k = 0; k < g.pieces && equal; k++) {
            const Piece &e = sPiece[g.first + k];
            equal = !memcmp((const void *) e.address, (const uint8_t *) word + (e.address - g.address), e.size);
        }
        if (equal) continue;
        if (!g.warm) {
            protect(g.address, PAGE, false);
            warm_up((uint32_t) i);
        }
        from_copy(g, (const uint8_t *) word);
    }
    host_fibers_load(stacks);
    p = stacks + ((h.stacks + 3) & ~3u);
    for (int i = 0; i < sModules; i++) {
        uint32_t n;
        memcpy(&n, p, 4);
        if (sModule[i]->unpack && n) sModule[i]->unpack(p + 4, n);
        p += 4 + ((n + 3) & ~3u);
    }
    return 0;
}

int state_restart(void) {
    if (!core_wants_restart()) return 0;
    const Told told(STATE_RESTARTED, 0);
    state_drop_after(0);
    core_restart();
    return 1;
}

void state_get_stats(StateStats *out) {
    *out = sStats;
    out->pages = sPages;
    out->warm = sWarmCount;
    out->saves = sCount;
    out->held_bytes = sHeld + (size_t) sPages * PAGE;
}

// ---------------------------------------------------------------- tests
void *state_copy(void) {
    const size_t pages = (size_t) sPages * PAGE;
    uint8_t *c = (uint8_t *) need(VirtualAlloc(nullptr, pages + host_fibers_size(), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    for (int i = 0; i < sPages; i++) to_copy(sPage[i], c + (size_t) i * PAGE);
    host_fibers_save(c + pages);
    return c;
}

void state_copy_free(void *copy) {
    if (copy) VirtualFree(copy, 0, MEM_RELEASE);
}

int state_compare(const void *copy, char *text, int size) {
    const uint8_t *c = (const uint8_t *) copy;
    int bytes = 0, shown = 0, at = 0;
    if (size > 0) text[0] = 0;
    for (int i = 0; i < sPages; i++) {
        const Page &p = sPage[i];
        for (int k = 0; k < p.pieces; k++) {
            const Piece &e = sPiece[p.first + k];
            const uint8_t *x = (const uint8_t *) e.address, *y = c + (size_t) i * PAGE + (e.address - p.address);
            if (!memcmp(x, y, e.size)) continue;
            for (int b = 0; b < e.size; b++) {
                if (x[b] == y[b]) continue;
                bytes++;
                if (shown < 8 && (b == 0 || x[b - 1] == y[b - 1]) && at < size - 300) {
                    char name[200];
                    host_name_of(x + b, name, sizeof name);
                    at += snprintf(text + at, (size_t) (size - at), "%s%s %02x was %02x", at ? "; " : "", name, x[b], y[b]);
                    shown++;
                }
            }
        }
    }
    int leftovers;
    if (host_fibers_compare(c + (size_t) sPages * PAGE, &leftovers, 0)) {
        bytes++;
        if (at < size) at += snprintf(text + at, (size_t) (size - at), "%sother threads or stack pointers", at ? "; " : "");
    }
    return bytes;
}

void state_stack_leftovers(const void *copy, int *bytes, int change) {
    host_fibers_compare((const uint8_t *) copy + (size_t) sPages * PAGE, bytes, change);
}

int state_page_hashes(uint32_t *out, int max) {
    for (int i = 0; i < sPages && i < max; i++) {
        uint64_t h = 0;
        for (int k = 0; k < sPage[i].pieces; k++) {
            const Piece &e = sPiece[sPage[i].first + k];
            h = mix(h, (const uint8_t *) e.address, e.size);
        }
        out[i] = (uint32_t) (h >> 32) ^ (uint32_t) h;
    }
    if (sPages < max) {
        out[sPages] = host_fibers_sum();
    }
    return sPages + 1;
}

uint32_t state_page_address(int page) { return page < sPages ? sPage[page].address : 0; }

uint64_t state_hash(void) {
    const int n = sPages + 1;
    uint32_t *h = (uint32_t *) need(malloc((size_t) n * 4));
    state_page_hashes(h, n);
    const uint64_t r = mix(0x243f6a8885a308d3ull, (const uint8_t *) h, (size_t) n * 4);
    free(h);
    return r;
}

}  // extern "C"
#endif
