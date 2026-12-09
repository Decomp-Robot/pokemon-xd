#ifndef HSD_FOBJ_H
#define HSD_FOBJ_H

#include <types.h>
#include <dolphin/mtx.h>
#include <hsd/forward.h>
#include <hsd/objalloc.h>

typedef union _HSD_ObjData {
    f32 scalar;
    s32 integer;
    Vec vector;
} HSD_ObjData;

typedef void (*HSD_AnimUpdate)(void *object, u32 channel, HSD_ObjData *value);

typedef enum _HSD_AnimChannel {
    HSD_ROBJ_UPDATE_CHANNEL = 1
} HSD_AnimChannel;

typedef enum _FObjLoadState {
    FOBJ_LOAD_NONE,
    FOBJ_LOAD_DATA0,
    FOBJ_LOAD_DATA,
    FOBJ_LOAD_WAIT,
    FOBJ_LOAD_FRAME,
    FOBJ_LOAD_NEXT,
    FOBJ_LOAD_END
} FObjLoadState;

struct _HSD_FObj {
    HSD_FObj *next;
    u8 *ad;
    u8 *bd;
    u32 size;
    u8 flags;
    u8 op;
    u8 op_intrp;
    u8 chan;
    u8 mode;
    u8 slope_mode;
    u16 nb_pack;
    s16 start;
    u16 pack;
    f32 frame;
    f32 a;
    f32 b;
    f32 s;
    f32 t;
};

struct _HSD_FObjDesc {
    HSD_FObjDesc *next;
    u32 size;
    f32 start;
    u8 chan;
    u8 mode;
    u8 slope_mode;
    u8 *data;
};

#ifdef __cplusplus
extern "C" {
#endif
void HSD_FObjInitAllocData(void);
HSD_ObjAllocData *HSD_FObjGetAllocData(void);
HSD_FObj *HSD_FObjAlloc(void);
void HSD_FObjFree(HSD_FObj *fobj);
void HSD_FObjRemoveAll(HSD_FObj *fobj);
void HSD_FObjRemove(HSD_FObj *fobj);
HSD_FObj *HSD_FObjLoadDesc(HSD_FObjDesc *desc);
FObjLoadState FObjLoadData(HSD_FObj *fobj);
void HSD_FObjInterpretAnim(HSD_FObj *fobj, void *object,
                           HSD_AnimUpdate update, f32 rate);
void HSD_FObjStopAnimAll(HSD_FObj *fobj, void *object,
                         HSD_AnimUpdate update, f32 rate);
void HSD_FObjReqAnimAll(HSD_FObj *fobj, f32 frame);
void HSD_FObjInterpretAnimAll(HSD_FObj *fobj, void *object,
                              HSD_AnimUpdate update, f32 rate);
#ifdef __cplusplus
}
#endif

#endif
