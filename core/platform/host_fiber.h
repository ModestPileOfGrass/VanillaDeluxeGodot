// Copies of all game stacks, for state.cpp. Only while the host runs (between two hw_step). The rest of the fiber
// functions is in platform.h.
#pragma once
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
size_t host_fibers_size(void);          // bytes that host_fibers_save needs now
size_t host_fibers_save(void *out);
void host_fibers_load(const void *in);  // threads that did not exist then are gone, ended ones are back
int host_fibers_fit(const void *in);    // 1 = a copy from another PC can be loaded here
#ifdef __cplusplus
}
#endif
