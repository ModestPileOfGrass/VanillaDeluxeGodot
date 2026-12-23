#include "abort_forwarder.h"
#include "exit_abort_and_flush.h"

void ForwardToAbort(void) {
    abort();
}
