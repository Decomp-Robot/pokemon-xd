#ifndef HSD_MOBJ_H
#define HSD_MOBJ_H

#include <types.h>
#include <hsd/class.h>
#include <hsd/forward.h>
#include <hsd/state.h>
#include <hsd/tobj.h>
#include <hsd/texp.h>

struct _HSD_MatAnim {
    _HSD_MatAnim *mNext;
    _HSD_AObjDesc *mAnimation;
    _HSD_TexAnim *mTexAnim;
};

typedef struct _HSD_Material {
    u8 _00[12];
    f32 alpha;
} HSD_Material;

struct _HSD_MObj {
    u8 _00[4];
    u32 mFlags;
    _HSD_TObj *mTObj;
    HSD_Material *mMat;
    HSD_PEDesc *mPEDesc;
    _HSD_AObj *mAObj;
    u8 _18[8];
};

struct _HSD_MObjDesc;

typedef int (*HSD_MObjLoadCallback)(_HSD_MObj *mobj, _HSD_MObjDesc *desc);
typedef _HSD_TExp *(*HSD_MObjMakeTExpCallback)(_HSD_MObj *mobj,
                                               _HSD_TObj *tobj,
                                               _HSD_TExp **list);

struct _HSD_MObjInfo {
    _HSD_ClassInfo parent;
    u8 _3C[4];
    HSD_MObjLoadCallback load;
    HSD_MObjMakeTExpCallback makeTExp;
    u8 _48[12];
};

#ifdef __cplusplus
extern "C" {
#endif
extern _HSD_MObjInfo hsdMObj;

void HSD_MObjSetDefaultClass(_HSD_MObjInfo *classInfo);
void HSD_MObjCompileTev(_HSD_MObj *mobj);
void HSD_MObjSetAlpha(_HSD_MObj *mobj, f32 alpha);
void HSD_MObjClearFlags(_HSD_MObj *mobj, u32 flags);
void HSD_MObjSetFlags(_HSD_MObj *mobj, u32 flags);
u32 HSD_MObjGetFlags(_HSD_MObj *mobj);
_HSD_TObj *HSD_MObjGetTObj(_HSD_MObj *mobj);
void HSD_MObjAddTObjNext(_HSD_MObj *mobj, _HSD_TObj *tobj,
                         _HSD_TObj *next);
void HSD_MObjAddTObj(_HSD_MObj *mobj, _HSD_TObj *tobj);
#ifdef __cplusplus
}
#endif

#endif
