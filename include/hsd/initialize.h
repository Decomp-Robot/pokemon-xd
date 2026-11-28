#ifndef HSD_INITIALIZE_H
#define HSD_INITIALIZE_H

#include <types.h>

typedef enum _HSD_InitParameter {
    HSD_INIT_HEAP_SIZE,
    HSD_INIT_HEAP_ARENA,
    HSD_INIT_MEMORY_CALLBACKS
} HSD_InitParameter;

#ifdef __cplusplus
extern "C" {
#endif

void HSD_Init(void);
void HSD_OSInit(void);
s32 HSD_SetInitParameter(HSD_InitParameter type, ...);

void *_HSD_MemAllocDefaultCB(u32 size, s32 alignment, s32 type);
void _HSD_MemFreeDefaultCB(void *ptr);
void _HSD_MemClearDefaultCB(void);
s32 _HSD_MemGetRemainDefaultCB(void);
s32 _HSD_MemCheckOwnDefaultCB(void *ptr);

#ifdef __cplusplus
}
#endif

#endif
