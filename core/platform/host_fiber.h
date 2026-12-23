// Copies of all game stacks, for state.cpp. Only while the host runs (between two hw_step). The rest of the fiber
// functions is in platform.h.
#pragma once
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
size_t host_fibers_size(void);          // bytes that host_fibers_save needs now
size_t host_fibers_save(void *out);
void host_fibers_load(const void *in);  // threads that did not exist then are gone, ended ones are back
// Compares the stacks with a copy. Returns 1 when the threads or their stack pointers are others. *leftovers: how many bytes
// differ in the frames. Those are gaps that the compiler never reads: they hold what earlier calls left below the pointer.
// tests: change = 1 writes these bytes of the copy into the stacks.
int host_fibers_compare(const void *copy, int *leftovers, int change);
int host_fibers_fit(const void *in);    // 1 = a copy from another PC can be loaded here
// tests: random bytes below every stack pointer, where only leftovers are. The game must not notice.
void host_fibers_poison(uint32_t seed);
uint32_t host_fibers_sum(void);          // threads and stack pointers as one number
#ifdef __cplusplus
}
#endif
