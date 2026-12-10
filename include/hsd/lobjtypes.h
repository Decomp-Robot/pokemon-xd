#ifndef HSD_LOBJ_TYPES_H
#define HSD_LOBJ_TYPES_H

#include <types.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/mtx.h>
#include <hsd/aobj.h>
#include <hsd/cobjtypes.h>
#include <hsd/class.h>
#include <hsd/wobj.h>

typedef enum HSD_LObjType {
    HSD_LOBJ_AMBIENT,
    HSD_LOBJ_INFINITE,
    HSD_LOBJ_POINT,
    HSD_LOBJ_SPOT
} HSD_LObjType;

enum HSD_LObjFlags {
    HSD_LOBJ_TYPE_MASK = 0x3,
    HSD_LOBJ_DIFFUSE = 0x4,
    HSD_LOBJ_SPECULAR = 0x8,
    HSD_LOBJ_ALPHA = 0x10,
    HSD_LOBJ_NO_SETUP = 0x20,
    HSD_LOBJ_ATTN_ENABLED = 0x40,
    HSD_LOBJ_DIFFUSE_DIRTY = 0x80,
    HSD_LOBJ_SPECULAR_DIRTY = 0x100
};

#define HSD_LOBJ_DESC_RAW_ATTN 1

enum HSD_LObjAnimChannel {
    HSD_A_L_COLOR_R = 9,
    HSD_A_L_COLOR_G,
    HSD_A_L_COLOR_B,
    HSD_A_L_VISIBILITY,
    HSD_A_L_ATTN_A0,
    HSD_A_L_ATTN_A1,
    HSD_A_L_ATTN_A2,
    HSD_A_L_ATTN_K0,
    HSD_A_L_ATTN_K1,
    HSD_A_L_ATTN_K2,
    HSD_A_L_SPOT_CUTOFF,
    HSD_A_L_REF_DISTANCE,
    HSD_A_L_REF_BRIGHTNESS,
    HSD_A_L_COLOR_A
};

typedef struct _HSD_LObjAttnCoef {
    f32 a0;
    f32 a1;
    f32 a2;
    f32 k0;
    f32 k1;
    f32 k2;
} _HSD_LObjAttnCoef;

typedef struct _HSD_LObjDistAttn {
    f32 refBrightness;
    f32 refDistance;
    GXDistAttnFn distFn;
} _HSD_LObjDistAttn;

typedef struct _HSD_LObjSpotAttn {
    f32 cutoff;
    GXSpotFn spotFn;
    _HSD_LObjDistAttn dist;
} _HSD_LObjSpotAttn;

typedef union _HSD_LObjAttn {
    _HSD_LObjAttnCoef coef;
    _HSD_LObjSpotAttn spot;
} _HSD_LObjAttn;

struct _HSD_LObjDesc {
    const char *className;
    _HSD_LObjDesc *next;
    u16 flags;
    u16 attenuationFlags;
    GXColor color;
    _HSD_WObjDesc *position;
    _HSD_WObjDesc *interest;
    f32 *attenuation;
};

struct _HSD_LObjAnimAll {
    _HSD_LObjAnimAll *next;
    _HSD_AObjDesc *aobjdesc;
    _HSD_WObjAnim *position;
    _HSD_WObjAnim *interest;
};

typedef struct _HSD_LObjInfo {
    _HSD_ClassInfo head;
    int (*load)(_HSD_LObj *lobj, _HSD_LObjDesc *desc);
    HSD_AnimUpdate update;
} _HSD_LObjInfo;

struct _HSD_LObj {
    _HSD_ClassInfo *classInfo;
    u16 referenceCount;
    u16 reserved;
    u16 flags;
    u16 priority;
    _HSD_LObj *next;
    GXColor color;
    GXColor currentColor;
    _HSD_WObj *position;
    _HSD_WObj *interest;
    _HSD_LObjAttn attenuation;
    f32 shininess;
    Vec direction;
    _HSD_AObj *mAObj;
    GXLightID lightID;
    GXLightObj lightObj;
    GXLightID specularID;
    GXLightObj specularObj;
};

#endif
