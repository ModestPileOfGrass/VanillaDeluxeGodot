#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// Number bases the formatter converts in.
enum {
    FORMAT_BASE_OCTAL = 8,
    FORMAT_BASE_DECIMAL = 10,
    FORMAT_BASE_HEX = 16,
};

// memset lives here, with a size_t size, so that small memset(p, 0, n) calls are written out inline as stores or a
// byte loop.
typedef __SIZE_TYPE__ size_t;  // PORT: unsigned int on 32-bit PC

// Output cursor of the formatter: room left, next write position, start of the output.
typedef struct dst_string {
    /* 00 */ size_t mLen;  // bytes still free; string_put_char stores only while this is nonzero
    /* 04 */ char *mCur; // next write position; moves on for every byte, stored or not
    /* 08 */ char *mBase; // start of the output (dst)
} dst_string;

int OS_VSNPrintf(char *dst, size_t len, const char *fmt, char *args);
int OS_VSPrintf(char *dst, const char *fmt, char *args);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int OS_SPrintf(char *dst, const char *fmt, ...);

#ifdef __cplusplus
}
#endif

typedef struct dst_string dst_string;

#ifdef __cplusplus
extern "C" {
#endif

void string_put_string(dst_string *str, const char *src, int len);
void string_fill_char(dst_string *str, char character, int len);
void string_put_char(dst_string *str, char character);

#ifdef __cplusplus
}
#endif
