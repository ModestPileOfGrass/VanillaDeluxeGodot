// Placeholder: no save states yet, so no rollback. state_open fails.
#ifdef __wasm__
#include "state.h"
int state_open(int) { return 1; }
int state_is_open(void) { return 0; }
uint32_t state_save(void) { return 0; }
int state_load(uint32_t) { return 1; }
void state_drop_before(uint32_t) {}
void state_drop_after(uint32_t) {}
int state_restart(void) { return 1; }
int state_try_begin(void) { return 1; }
int state_try_pages(const StateTry **list) { *list = nullptr; return 0; }
void state_skip(void *, size_t) {}
#endif
