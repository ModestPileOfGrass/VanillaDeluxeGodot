// Placeholder: no minigames with several consoles yet.
#ifdef __wasm__
#include "group.h"
int group_running(void) { return 0; }
void group_before_step(const CoopPad *) {}
void group_after_step(void) {}
int group_exchange(const void *, uint32_t, uint8_t (*)[64]) { return 0; }
uint64_t group_hash(void) { return 0; }
#endif
