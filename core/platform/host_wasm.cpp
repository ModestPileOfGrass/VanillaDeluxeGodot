// The WebAssembly side, a first version so the module links. Not yet here: the DS's rules for x / 0 and for address 0.
#ifdef __wasm__
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "platform.h"

void *operator new(__SIZE_TYPE__ size) { return malloc(size); }

extern "C" {
void (*hw_panic_hook)(const char *text);
void host_reserve_hardware_range(void) {}  // TODO: keep the module's data out of 0x04000000 to 0x07ffffff
void host_install_division_fix(void) {}    // TODO: WebAssembly traps on x / 0, the DS does not
void host_name_of(const void *address, char *out, int size) { snprintf(out, size, "%p", address); }
void hw_log(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    fprintf(stderr, "[core %u] ", (unsigned) hw_frame);
    vfprintf(stderr, fmt, a);
    fputc('\n', stderr);
    va_end(a);
}
void hw_panic(const char *fmt, ...) {
    char text[1024];
    va_list a;
    va_start(a, fmt);
    vsnprintf(text, sizeof text, fmt, a);
    va_end(a);
    if (hw_panic_hook) hw_panic_hook(text);
    fprintf(stderr, "panic: %s\n", text);
    abort();
}
void host_clock(int out[7]) {
    const time_t now = time(nullptr);
    const struct tm *t = localtime(&now);
    const int v[7] = {t->tm_year + 1900, t->tm_mon + 1, t->tm_mday, t->tm_wday, t->tm_hour, t->tm_min, t->tm_sec};
    for (int i = 0; i < 7; i++) out[i] = v[i];
}
}
#endif
