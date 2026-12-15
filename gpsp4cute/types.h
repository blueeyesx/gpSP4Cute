#ifndef GPSP_FILTER_TYPES_H
#define GPSP_FILTER_TYPES_H
#include <stddef.h>

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;

/* Compatibility macro required by the imported HQ2x interpolation code. */
#ifndef FORCEINLINE
#define FORCEINLINE inline
#endif

#endif
