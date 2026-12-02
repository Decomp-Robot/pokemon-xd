#ifndef HSD_FOG_H
#define HSD_FOG_H

#include <types.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/mtx.h>

#include <hsd/forward.h>

enum HSD_FogAdjFlags {
    HSD_FOGADJ_FLAG_NONE = 0,
    HSD_FOGADJ_FLAG_CENTER = 0x1,
    HSD_FOGADJ_FLAG_WIDTH = 0x2,
    HSD_FOGADJ_FLAG_MTX = 0x4,
    HSD_FOGADJ_FLAG_ANY = HSD_FOGADJ_FLAG_CENTER | HSD_FOGADJ_FLAG_WIDTH | HSD_FOGADJ_FLAG_MTX
};

struct _HSD_FogAdj {
    u8 objectHeader[8];
    enum HSD_FogAdjFlags flags;
    s16 center;
    u16 width;
    Mtx44 mtx;
};

struct _HSD_Fog {
    u8 objectHeader[8];
    GXFogType type;
    HSD_FogAdj *adjust;
    f32 start;
    f32 end;
    GXColor color;
    HSD_AObj *mAObj;
};

#ifdef __cplusplus
extern "C" {
#endif
void HSD_FogSet(HSD_Fog *fog);
#ifdef __cplusplus
}
#endif

#endif
