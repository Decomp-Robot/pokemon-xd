#ifndef HSD_MOBJ_H
#define HSD_MOBJ_H

#include <dolphin/gx/GXStruct.h>
#include <hsd/aobj.h>
#include <hsd/class.h>
#include <hsd/fobj.h>
#include <hsd/forward.h>
#include <hsd/state.h>
#include <hsd/texp.h>
#include <hsd/tobj.h>

enum HSD_MObjAnimChannel {
    HSD_A_M_UNK0,
    HSD_A_M_AMBIENT_R,
    HSD_A_M_AMBIENT_G,
    HSD_A_M_AMBIENT_B,
    HSD_A_M_DIFFUSE_R,
    HSD_A_M_DIFFUSE_G,
    HSD_A_M_DIFFUSE_B,
    HSD_A_M_SPECULAR_R,
    HSD_A_M_SPECULAR_G,
    HSD_A_M_SPECULAR_B,
    HSD_A_M_ALPHA,
    HSD_A_M_PE_REF0,
    HSD_A_M_PE_REF1,
    HSD_A_M_PE_DSTALPHA
};

typedef struct _HSD_Material {
    GXColor ambient;
    GXColor diffuse;
    GXColor specular;
    f32 alpha;
    f32 shininess;
} HSD_Material;

struct _HSD_MatAnim {
    struct _HSD_MatAnim *mNext;
    _HSD_AObjDesc *mAnimation;
    _HSD_TexAnim *mTexAnim;
};

typedef struct _HSD_MObjDesc {
    const char *className;
    u32 mFlags;
    _HSD_TObjDesc *tobjdesc;
    HSD_Material *material;
    u32 unused;
    HSD_PEDesc *pedesc;
} _HSD_MObjDesc;

struct _HSD_MObj {
    _HSD_Class parent;
    u32 mFlags;
    _HSD_TObj *mTObj;
    HSD_Material *mMat;
    HSD_PEDesc *mPEDesc;
    _HSD_AObj *mAObj;
    _HSD_TExpTevDesc *tevdesc;
    _HSD_TExp *list;
};

typedef int (*HSD_MObjLoadCallback)(_HSD_MObj *mobj, _HSD_MObjDesc *desc);
typedef _HSD_TExp *(*HSD_MObjMakeTExpCallback)(_HSD_MObj *mobj, _HSD_TObj *tobj, _HSD_TExp **list);
typedef void (*HSD_MObjSetupCallback)(_HSD_MObj *mobj, u32 render_mode);

struct _HSD_MObjInfo {
    _HSD_ClassInfo parent;
    HSD_MObjSetupCallback setup;
    HSD_MObjLoadCallback load;
    HSD_MObjMakeTExpCallback makeTExp;
    void (*setupTev)(_HSD_MObj *mobj, _HSD_TObj *tobj, u32 render_mode);
    HSD_AnimUpdate update;
    void (*unset)(_HSD_MObj *mobj, u32 render_mode);
};

#define HSD_MOBJ_METHOD(mobj) ((_HSD_MObjInfo *)(mobj)->parent.class_info)

#define HSD_MOBJ_BLEND_SHIFT 16

#ifdef __cplusplus
extern "C" {
#endif

extern _HSD_MObjInfo hsdMObj;

void HSD_MObjSetDefaultClass(_HSD_MObjInfo *info);
void HSD_MObjCompileTev(_HSD_MObj *mobj);
_HSD_MObj *HSD_MObjLoadDesc(_HSD_MObjDesc *desc);
void HSD_MObjSetAlpha(_HSD_MObj *mobj, f32 alpha);
void HSD_MObjClearFlags(_HSD_MObj *mobj, u32 flags);
void HSD_MObjSetFlags(_HSD_MObj *mobj, u32 flags);
u32 HSD_MObjGetFlags(_HSD_MObj *mobj);
_HSD_TObj *HSD_MObjGetTObj(_HSD_MObj *mobj);
void HSD_MObjAddTObjNext(_HSD_MObj *mobj, _HSD_TObj *tobj, _HSD_TObj *next);
void HSD_MObjAddTObj(_HSD_MObj *mobj, _HSD_TObj *tobj);
void HSD_MObjRemove(_HSD_MObj *mobj);
void HSD_MObjDeleteShadowTexture(_HSD_TObj *tobj);
void HSD_MObjAddShadowTexture(_HSD_TObj *tobj);
void HSD_MObjSetup(_HSD_MObj *mobj, u32 render_mode);
void MObjSetupTev(_HSD_MObj *mobj, _HSD_TObj *tobj, u32 render_mode);
_HSD_TExp *MObjMakeTExp(_HSD_MObj *mobj, _HSD_TObj *tobj, _HSD_TExp **list);
int MObjLoad(_HSD_MObj *mobj, _HSD_MObjDesc *desc);
void HSD_MObjAnim(_HSD_MObj *mobj);
void MObjUpdateFunc(void *object, u32 type, HSD_ObjData *value);
void HSD_MObjReqAnimByFlags(_HSD_MObj *mobj, f32 frame, enum HSD_AnimFlags flags);
void HSD_MObjAddAnim(_HSD_MObj *mobj, struct _HSD_MatAnim *anim);
void HSD_MObjRemoveAnimByFlags(_HSD_MObj *mobj, enum HSD_AnimFlags flags);
void HSD_MObjUnset(_HSD_MObj *mobj, u32 render_mode);
void HSD_MObjSetCurrent(_HSD_MObj *mobj);

#ifdef __cplusplus
}
#endif

#endif
