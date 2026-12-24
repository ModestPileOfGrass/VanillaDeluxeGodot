// Complete save and restore of the running game, in memory, fast enough to do at every step.
// Used by the scheduler (ahead.h) for run-ahead and for online play, which goes back several steps and runs them again.
//
//   hw_boot(...)
//   state_open(16)                  16 = how many saves are kept
//   state_save()                    between two hw_step(). The save's number is the step the game is at: hw_frame
//   hw_step(...); hw_step(...);     whatever happens here is undone by:
//   state_load(step)                the game is at that step again. This save stays, newer ones are gone
//
// What belongs to it: all variables of the game and of every overlay, its heaps, the DS memory blocks, sound driver and
// sound hardware, the save chip, clock and message queues, the stacks and registers of the game's threads.
// What does not: finished pictures (hw_screen), the ROM, settings of the host, drawing threads, caches.
//
// How it is fast: only a few dozen of the 3000 memory pages change in a step. Pages that did not change for a while are
// write protected. The first write to one is caught, which makes the page "warm": it is compared at every save.
//
// Rules
//   - One thread owns the game: hw_boot, hw_step and state_* are called from it.
//   - Nobody else may read game memory while it runs or is being restored. Copy what you need after hw_step().
//   - Windows must not write into game memory (a file read straight into it, for example): protected pages make such a
//     call fail. Read into a buffer of your own and copy.
//   - state_close() before another hw_boot() or hw_shutdown().
#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { STATE_MAX_SAVES = 32 };

int state_open(int saves);           // after hw_boot. saves: 1..STATE_MAX_SAVES. 0 = ok
void state_close(void);              // also takes the write protection away
int state_is_open(void);
uint32_t state_save(void);           // returns its number (hw_frame). The oldest save is dropped when all places are used.
                                     // Saving again at the same step replaces the save
int state_load(uint32_t step);       // 0 = ok, 1 = there is no save of this step
int state_has(uint32_t step);
uint32_t state_newest(void);         // 0 = no save
uint32_t state_oldest(void);
void state_drop_before(uint32_t step);  // these steps are final: nobody will go back behind `step` any more
void state_drop_after(uint32_t step);   // forgets newer saves without changing the game
// The game resets the console on its way to the minigames and back (core_wants_restart, platform.h). While saves exist this
// waits for whoever owns them: call it when the step the game stands at is final and before the next one runs. Forgets all
// saves, because a state from before a reset must never come back after it, and starts the game again. hw_frame goes on.
// Returns 1 when it did, 0 when the game did not ask. Do not run further steps while core_wants_restart() is 1.
int state_restart(void);

// Called at the start of each of these calls that will do something: other processes that run the same game in step do the
// same then (core/coop/group.h). Calls that one of them makes by itself are not told.
enum { STATE_OPENED = 1, STATE_CLOSED, STATE_SAVED, STATE_LOADED, STATE_DROPPED_BEFORE, STATE_DROPPED_AFTER, STATE_RESTARTED };
extern void (*state_told)(int what, uint32_t value);

// ---------------------------------------------------------------- two PCs
// A number for what matters in the game: turn, scene, the random numbers that both players share, score, coins, lives,
// time, every running object (kind, place, speed, behaviour) and both players. No addresses, no pictures, no sound, no
// camera, no effects. Equal games on two PCs give equal numbers. Costs a few microseconds.
uint32_t state_checksum(void);
// Text of the same values, for a report after two PCs disagree. Returns the length.
int state_describe(char *out, int size);

// Equal only when both PCs run the same program file. Addresses are part of a state, so only equal programs can
// exchange one.
uint32_t state_build_id(void);
// The complete state as bytes, for repair and for joining a running game: usually 0.5 to 1.5 MB, compresses well.
// out NULL: returns how much room it needs at most. Else returns the size, 0 = did not fit.
// It includes the save chip (hw_save): whoever imports the state of somebody else must not write that into his own file.
size_t state_export(void *out, size_t room);
// 0 = ok, the game is at that step now and all saves are gone. 1 = damaged, 2 = from another program, 3 = the threads
// cannot be placed on this PC. When it is not 0 nothing was changed.
int state_import(const void *in, size_t size);

// ---------------------------------------------------------------- try something and take it back
// For work between two saves that must leave no trace (the extra drawing pass of sys_wide.cpp). Looks only at the pages that
// can have changed, a few hundred KB instead of all of the game's memory.
//   state_try_begin()                  0 = no saves are kept: the caller has to do it himself
//   ... anything that writes to the game's memory ...
//   state_try_pages(&list)             every page that may be different now, and what it was. The caller writes back what he wants
typedef struct StateTry {
    uint32_t address;                // of a whole page, 4096 bytes. Parts of it may belong to somebody else
    const uint8_t *before;           // same offsets
} StateTry;
int state_try_begin(void);
int state_try_pages(const StateTry **list);

// ---------------------------------------------------------------- memory that a part of the core adds
// Memory at a fixed address that counts as game state. Call before state_open (or from StateModule.open).
void state_add(void *begin, size_t size);
// Memory inside the ranges that must NOT go back: outputs and settings of the host.
void state_skip(void *begin, size_t size);

// A part that keeps its state itself (lists with pointers, threads beside it ...). slot: 0..STATE_MAX_SAVES-1.
//   save(slot)  remember everything the next hw_step and its lists depend on. Overwrites what the slot had
//   load(slot)  go back to it. The slot stays valid
//   drop(slot)  the slot is not needed any more (may be NULL)
//   pack        writes the state as bytes for state_export, returns the size; out NULL: returns the room it needs.
//   unpack      takes them back. Lists of pictures may be missing after that, the next step makes new ones
// The easy way for lists that never change once they are finished: remember the pointers and do not reuse a list while a
// slot points to it. Then save and load copy almost nothing.
typedef struct StateModule {
    const char *name;
    void (*open)(void);              // may be NULL
    void (*save)(int slot);
    void (*load)(int slot);
    void (*drop)(int slot);
    size_t (*pack)(void *out);       // may be NULL
    void (*unpack)(const void *in, size_t size);
} StateModule;
void state_add_module(const StateModule *module);  // the struct must stay alive

// ---------------------------------------------------------------- for tests and tuning
typedef struct StateStats {
    int pages, warm;                 // tracked pages; those compared at each save
    int changed;                     // pages copied by the last save
    int restored;                    // pages copied by the last load
    int saves;                       // kept now
    uint32_t faults;                 // caught first writes since state_open
    size_t stack_bytes;              // of the game's threads, last save
    size_t held_bytes;               // memory all saves need
    double save_us, load_us;         // time of the last call
} StateStats;
void state_get_stats(StateStats *out);
// A number for all memory right now, down to the last pointer. Slow (some milliseconds). Only for tests: use
// state_checksum() between two PCs.
uint64_t state_hash(void);
// Compares the complete state with a copy: state_copy() makes one, state_compare() describes the first differences.
void *state_copy(void);
// Returns the number of different bytes in memory, plus 1 if the threads or their stack pointers differ. What stands in the
// frames of the stacks is not compared: some gaps there hold leftovers of earlier calls, which nobody reads
// (state_test --again proves it: it exchanges them and the game goes on in the same way).
int state_compare(const void *copy, char *text, int size);
void state_copy_free(void *copy);
void state_stack_leftovers(const void *copy, int *bytes, int change);  // see host_fibers_compare
// One number per page, and one for the threads at the end. Returns how many there are.
int state_page_hashes(uint32_t *out, int max);
uint32_t state_page_address(int page);

#ifdef __cplusplus
}
#endif
