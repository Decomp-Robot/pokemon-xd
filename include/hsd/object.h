#ifndef HSD_OBJECT_H
#define HSD_OBJECT_H

#include <types.h>
#include <hsd/forward.h>
#include <hsd/assert.h>

struct _HSD_Obj {
    _HSD_ClassInfo *class_info;
    u16 ref_count;
    u16 ref_count_individual;
};

#define HSD_OBJ(o) ((_HSD_Obj *)(o))
#define HSD_OBJ_NOREF 0xFFFF

static inline void HSD_ObjRef(void *o)
{
    ++HSD_OBJ(o)->ref_count;
    HSD_ASSERTLINE(93, HSD_OBJ(o)->ref_count != HSD_OBJ_NOREF);
}

static inline int ref_DEC(void *o)
{
    int noRef = HSD_OBJ(o)->ref_count == HSD_OBJ_NOREF;

    if (noRef)
        return noRef;
    return HSD_OBJ(o)->ref_count-- == 0;
}

static inline void iref_INC(void *o)
{
    ++HSD_OBJ(o)->ref_count_individual;
    HSD_ASSERTLINE(158, HSD_OBJ(o)->ref_count_individual != 0);
}

#endif
