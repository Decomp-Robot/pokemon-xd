#ifndef HSD_COBJ_TYPES_H
#define HSD_COBJ_TYPES_H

#include <types.h>
#include <dolphin/mtx.h>
#include <hsd/forward.h>
#include <hsd/wobj.h>

typedef struct _HSD_CObjScissor {
    u16 left;
    u16 right;
    u16 top;
    u16 bottom;
} HSD_CObjScissor;

struct _HSD_CObjDesc {
    const char *className;
    u16 flags;
    u16 projectionType;
    s16 viewportLeft;
    s16 viewportRight;
    s16 viewportTop;
    s16 viewportBottom;
    HSD_CObjScissor scissor;
    _HSD_WObjDesc *eye;
    _HSD_WObjDesc *interest;
    f32 roll;
    Vec *up;
    f32 nearPlane;
    f32 farPlane;
};

typedef struct _HSD_CObjPerspectiveDesc {
    _HSD_CObjDesc common;
    f32 fov;
    f32 aspect;
} HSD_CObjPerspectiveDesc;

typedef struct _HSD_CObjVolumeDesc {
    _HSD_CObjDesc common;
    f32 top;
    f32 bottom;
    f32 left;
    f32 right;
} HSD_CObjVolumeDesc;

#endif
