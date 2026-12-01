#ifndef HSD_OBJALLOC_H
#define HSD_OBJALLOC_H

#include <types.h>

typedef struct HSD_ObjAllocLink HSD_ObjAllocLink;

typedef struct HSD_ObjAllocData {
    u32 num_limit_flag : 1;
    u32 heap_limit_flag : 1;
    HSD_ObjAllocLink *freehead;
    u32 allocated_count;
    u32 freed_count;
    u32 peak_count;
    u32 allocation_limit;
    u32 heap_limit_size;
    u32 heap_limit_num;
    u32 object_size;
    u32 alignment;
    struct HSD_ObjAllocData *next;
} HSD_ObjAllocData;

#ifdef __cplusplus
extern "C" {
#endif

void HSD_ObjAllocInit(HSD_ObjAllocData *data, u32 size, u32 align);
void *HSD_ObjAlloc(HSD_ObjAllocData *data);
void HSD_ObjFree(HSD_ObjAllocData *data, void *object);
void HSD_ObjSetHeap(u32 heap_size, void *heap_start);
void _HSD_ObjAllocForgetMemory(void);

#ifdef __cplusplus
}
#endif

#endif
