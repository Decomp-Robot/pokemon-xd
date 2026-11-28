#ifndef HSD_MEMORY_H
#define HSD_MEMORY_H

#include <types.h>

typedef void *(*HSD_MemAllocFunc)(u32 size, s32 alignment, s32 type);
typedef void (*HSD_MemFreeFunc)(void *ptr);
typedef void (*HSD_MemClearFunc)(void);
typedef s32 (*HSD_MemGetRemainFunc)(void);
typedef s32 (*HSD_MemCheckOwnFunc)(void *ptr);

typedef struct _HSD_MemCallbacks {
    HSD_MemAllocFunc alloc;
    HSD_MemFreeFunc free;
    HSD_MemClearFunc clear;
    HSD_MemGetRemainFunc get_remain;
    HSD_MemCheckOwnFunc check_own;
} HSD_MemCallbacks;

#ifdef __cplusplus
extern "C" {
#endif

void _HSD_MemSetCallbacks(HSD_MemCallbacks *callbacks, u32 size);
s32 _HSD_MemCheckOwn(void *memory);
void *HSD_Alloc(u32 size);
void HSD_Free(void *ptr);

#ifdef __cplusplus
}
#endif

#endif
