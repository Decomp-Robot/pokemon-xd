#ifndef HSD_LIST_H
#define HSD_LIST_H

#include <hsd/objalloc.h>

typedef struct HSD_SList {
    struct HSD_SList *next;
    void *data;
} HSD_SList;

typedef struct HSD_DList {
    struct HSD_DList *next;
    struct HSD_DList *prev;
    void *data;
} HSD_DList;

#ifdef __cplusplus
extern "C" {
#endif

extern HSD_ObjAllocData d_alloc_data;
extern HSD_ObjAllocData s_alloc_data;

HSD_SList *HSD_SListRemove(HSD_SList *list);
HSD_SList *HSD_SListPrepend(HSD_SList *head, void *data);
HSD_SList *HSD_SListAlloc(void);
HSD_ObjAllocData *HSD_DListGetAllocData(void);
HSD_ObjAllocData *HSD_SListGetAllocData(void);
void HSD_ListInitAllocData(void);

#ifdef __cplusplus
}
#endif

#endif
