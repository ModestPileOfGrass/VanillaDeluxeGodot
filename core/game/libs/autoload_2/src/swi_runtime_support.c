#include "swi_runtime_support.h"
#include "swi_calls_and_byte_io.h"

void ExitViaSwi(void) {
    SwiCall24();
}
