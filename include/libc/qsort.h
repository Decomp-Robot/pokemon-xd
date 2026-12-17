#ifndef LIBC_QSORT_H
#define LIBC_QSORT_H

#include <libc/stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void qsort(void *base, size_t count, size_t elementSize,
           int (*compare)(const void *, const void *));

#ifdef __cplusplus
}
#endif

#endif
