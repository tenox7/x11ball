/* config.h - types and portability macros. ANSI C89. */

#ifndef CONFIG_H
#define CONFIG_H

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

/* SunOS 4 stdio.h lacks these (C89 has them there). */
#ifndef SEEK_SET
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#endif

/* SunOS 4 libc has no memmove. Its bcopy copies overlapping areas. */
#if defined(sun) && !defined(__SVR4) && !defined(__svr4__)
void bcopy();
#define memmove(d, s, n) bcopy((char *)(s), (char *)(d), (int)(n))
#endif

/* int is 32 bits and short is 16 bits on every target. long can be 64 bits
   (Alpha, Itanium and x86-64 Unix), so it is not used for file data. */
typedef unsigned char u8;
typedef signed char i8;
typedef unsigned short u16;
typedef short i16;
typedef unsigned int u32;
typedef int i32;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

/* Float math. C89 has only the double functions. A C99 compiler can define
   X11B_FLOATMATH to use the float functions, as C++ <cmath> does for a float
   argument: the test build does, so that it gives the same numbers as the
   C++ game. Use these macros for a float argument, and the double functions
   for a double argument. */
#ifdef X11B_FLOATMATH
#define FSQRT(x) sqrtf(x)
#define FSIN(x) sinf(x)
#define FCOS(x) cosf(x)
#define FTAN(x) tanf(x)
#define FASIN(x) asinf(x)
#define FACOS(x) acosf(x)
#define FATAN(x) atanf(x)
#define FATAN2(y, x) atan2f(y, x)
#define FEXP(x) expf(x)
#define FLOG(x) logf(x)
#define FLOG10(x) log10f(x)
#define FPOW(x, y) powf(x, y)
#define FFMOD(x, y) fmodf(x, y)
#define FFABS(x) fabsf(x)
#define FFLOOR(x) floorf(x)
#define FCEIL(x) ceilf(x)
#else
#define FSQRT(x) ((float)sqrt((double)(x)))
#define FSIN(x) ((float)sin((double)(x)))
#define FCOS(x) ((float)cos((double)(x)))
#define FTAN(x) ((float)tan((double)(x)))
#define FASIN(x) ((float)asin((double)(x)))
#define FACOS(x) ((float)acos((double)(x)))
#define FATAN(x) ((float)atan((double)(x)))
#define FATAN2(y, x) ((float)atan2((double)(y), (double)(x)))
#define FEXP(x) ((float)exp((double)(x)))
#define FLOG(x) ((float)log((double)(x)))
#define FLOG10(x) ((float)log10((double)(x)))
#define FPOW(x, y) ((float)pow((double)(x), (double)(y)))
#define FFMOD(x, y) ((float)fmod((double)(x), (double)(y)))
#define FFABS(x) ((float)fabs((double)(x)))
#define FFLOOR(x) ((float)floor((double)(x)))
#define FCEIL(x) ((float)ceil((double)(x)))
#endif

/* round() is C99: these round half away from zero, as round() does. */
#define DROUND(x) ((x) >= 0.0 ? floor((x) + 0.5) : ceil((x) - 0.5))
#define FROUND(x) ((float)DROUND((double)(x)))

#define PI_F 3.14159265358979323846f

#endif
