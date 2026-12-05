#include <string.h>
#include <GSmemman.h>
#include <hsd/assert.h>
#include <hsd/list.h>

static HSD_SList *HSD_SListPrependList(HSD_SList *list, HSD_SList *prev)
{
    HSD_ASSERTLINE(231, prev);
    prev->next = list;
    return prev;
}

HSD_SList *HSD_SListRemove(HSD_SList *list)
{
    GSmemPoolAllocator *pool;
    HSD_SList *next;

    if (list != NULL) {
        next = list->next;
        pool = GSmemGetSysdolAllocator(sizeof(HSD_SList));
        if (pool != NULL && GSmemIsRegistrationPool(pool, list)) {
            GSmemFreePool(pool, list);
        } else {
            HSD_ObjFree(&s_alloc_data, list);
        }
        return next;
    }
    return NULL;
}

HSD_SList *HSD_SListPrepend(HSD_SList *head, void *data)
{
    HSD_SList *list;
    GSmemPoolAllocator *pool;

    pool = GSmemGetSysdolAllocator(sizeof(HSD_SList));
    if (pool != NULL && GSmemGetFreePool(pool) != 0) {
        list = GSmemAllocPool(pool);
        HSD_ASSERTLINE(88, list);
    } else {
        list = HSD_ObjAlloc(&s_alloc_data);
        HSD_ASSERTLINE(96, list);
        memset(list, 0, sizeof(HSD_SList));
    }
    list->data = data;
    return HSD_SListPrependList(head, list);
}

HSD_SList *HSD_SListAlloc(void)
{
    HSD_SList *list;
    GSmemPoolAllocator *pool;

    pool = GSmemGetSysdolAllocator(sizeof(HSD_SList));
    if (pool != NULL && GSmemGetFreePool(pool) != 0) {
        list = GSmemAllocPool(pool);
        HSD_ASSERTLINE(88, list);
        return list;
    }
    list = HSD_ObjAlloc(&s_alloc_data);
    HSD_ASSERTLINE(96, list);
    memset(list, 0, sizeof(HSD_SList));
    return list;
}

HSD_ObjAllocData d_alloc_data;

HSD_ObjAllocData *HSD_DListGetAllocData(void)
{
    return &d_alloc_data;
}

HSD_ObjAllocData s_alloc_data;

HSD_ObjAllocData *HSD_SListGetAllocData(void)
{
    return &s_alloc_data;
}

void HSD_ListInitAllocData(void)
{
    HSD_ObjAllocInit(&s_alloc_data, sizeof(HSD_SList), 4);
    HSD_ObjAllocInit(&d_alloc_data, sizeof(HSD_DList), 4);
}
