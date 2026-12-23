// Included before every game source file. Covers the differences between the original compiler and Clang, and the
// redirection of hardware addresses.
#pragma once

#include "hw.h"

// The original compiler's test for a pragma or option. Headers test only dont_inline; build.py sets it per file.
#ifdef CORE_DONT_INLINE
#define __option(x) 1
#else
#define __option(x) 0
#endif

// A raw DS hardware or shared memory address as a pointer or as a number.
#define HW_PTR(address) (hw_ptr(address))
#define HW_ADDR(address) ((unsigned int) hw_ptr(address))

// The game has its own versions of these C functions. Other names keep them apart from the PC's C runtime.
#define abort msl_abort
#define exit msl_exit
#define fflush msl_fflush
#define memcmp msl_memcmp
#define raise msl_raise
#define strcpy msl_strcpy
#define strlen msl_strlen
