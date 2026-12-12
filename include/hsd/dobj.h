#ifndef HSD_DOBJ_H
#define HSD_DOBJ_H

#include <types.h>
#include <dolphin/mtx.h>
#include <hsd/forward.h>
#include <hsd/class.h>
#include <hsd/jobj.h>
#include <hsd/pobj.h>

struct _HSD_DObj {
    _HSD_Class parent;
    _HSD_DObj *mNext;
    _HSD_MObj *mMaterial;
    _HSD_PObj *mPrimitive;
    _HSD_AObj *mAObj;
    u32 mFlags;
};

typedef struct _HSD_DObjDesc _HSD_DObjDesc;
typedef struct _HSD_DObjDesc HSD_DObjDesc;

struct _HSD_DObjDesc {
    const char *className;
    _HSD_DObjDesc *next;
    _HSD_MObjDesc *material;
    _HSD_PObjDesc *primitive;
};

typedef struct _HSD_DObjShapeAnim _HSD_DObjShapeAnim;
typedef struct _HSD_DObjShapeAnim HSD_DObjShapeAnim;

struct _HSD_DObjShapeAnim {
    _HSD_DObjShapeAnim *mNext;
    HSD_ShapeAnim *mShapeAnim;
};

typedef struct _HSD_DObjInfo _HSD_DObjInfo;
typedef struct _HSD_DObjInfo HSD_DObjInfo;

typedef void (*HSD_DObjDispFunc)(_HSD_DObj *dobj, Mtx mtx, Mtx mtx2, u32 flags);
typedef int (*HSD_DObjLoadFunc)(_HSD_DObj *dobj, _HSD_DObjDesc *desc);

struct _HSD_DObjInfo {
    _HSD_ClassInfo parent;
    HSD_DObjDispFunc disp;
    HSD_DObjLoadFunc load;
    HSD_AnimUpdate update;
};

#define HSD_DOBJ_METHOD(dobj) ((_HSD_DObjInfo *)(dobj)->parent.class_info)

#define HSD_DOBJ_HIDDEN 0x1
#define HSD_DOBJ_TRSP_SHIFT 1
#define HSD_DOBJ_TRSP_MASK ((HSD_TRSP_OPA | HSD_TRSP_XLU | HSD_TRSP_TEXEDGE) << HSD_DOBJ_TRSP_SHIFT)

#ifdef __cplusplus
extern "C" {
#endif
extern _HSD_DObjInfo hsdDObj;

void HSD_DObjSetCurrent(_HSD_DObj *dobj);
void HSD_DObjDisp(_HSD_DObj *dobj, Mtx mtx, Mtx mtx2, u32 flags);
void HSD_DObjCountVertices(_HSD_DObj *dobj, u32 *vertices, u32 *polygons);
void HSD_DObjResolveRefsAll(_HSD_DObj *dobj, _HSD_DObjDesc *desc);
void HSD_DObjRemoveAll(_HSD_DObj *dobj);
_HSD_DObj *HSD_DObjLoadDesc(_HSD_DObjDesc *desc);
void HSD_DObjAnimAll(_HSD_DObj *dobj);
void HSD_DObjReqAnimAllByFlags(_HSD_DObj *dobj, enum HSD_AnimFlags flags, f32 frame);
void HSD_DObjAddAnimAll(_HSD_DObj *dobj, _HSD_MatAnim *mat_anim, _HSD_DObjShapeAnim *shape_anim);
void HSD_DObjRemoveAnimAllByFlags(_HSD_DObj *dobj, enum HSD_AnimFlags flags);
#ifdef __cplusplus
}
#endif

#endif
