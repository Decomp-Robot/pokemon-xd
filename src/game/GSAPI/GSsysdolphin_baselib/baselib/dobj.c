#include <dolphin/os.h>
#include <hsd/assert.h>
#include <hsd/debug.h>
#include <hsd/dobj.h>
#include <hsd/jobj.h>
#include <hsd/mobj.h>
#include <hsd/state.h>

void DObjInfoInit(void);
void DObjAmnesia(_HSD_ClassInfo *info);
void DObjRelease(void *object);
int DObjLoad(_HSD_DObj *dobj, _HSD_DObjDesc *desc);

_HSD_DObjInfo hsdDObj = { { { DObjInfoInit } } };
static _HSD_DObj *current_dobj;
static _HSD_DObjInfo *default_class;

void DObjInfoInit(void)
{
    hsdInitClassInfo(&hsdDObj.parent, &hsdClass, "sysdolphin_base_library", "hsd_dobj",
                     sizeof(_HSD_DObjInfo), sizeof(_HSD_DObj));
    hsdDObj.parent.release = DObjRelease;
    hsdDObj.parent.amnesia = DObjAmnesia;
    hsdDObj.disp = HSD_DObjDisp;
    hsdDObj.load = DObjLoad;
}

void DObjAmnesia(_HSD_ClassInfo *info)
{
    if (info == &default_class->parent) default_class = NULL;
    hsdDObj.parent.head.parent->amnesia(info);
}

void DObjRelease(void *object)
{
    _HSD_DObj *dobj = object;

    HSD_MObjRemove(dobj->mMaterial);
    HSD_PObjRemoveAll(dobj->mPrimitive);
    HSD_AObjRemove(dobj->mAObj);
    hsdDObj.parent.head.parent->release(object);
}

void HSD_DObjDisp(_HSD_DObj *dobj, Mtx mtx, Mtx mtx2, u32 flags)
{
    _HSD_PObj *pobj;

    HSD_MObjSetCurrent(dobj->mMaterial);
    if (!(flags & RENDER_SHADOW)) {
        HSD_MOBJ_METHOD(dobj->mMaterial)->setup(dobj->mMaterial, flags);
    }
    for (pobj = dobj->mPrimitive; pobj != NULL; pobj = pobj->mNext) {
        pobj->class_info->disp(pobj, mtx, mtx2, flags);
    }
    if (!(flags & RENDER_SHADOW)) {
        HSD_MOBJ_METHOD(dobj->mMaterial)->unset(dobj->mMaterial, flags);
    }
    HSD_MObjSetCurrent(NULL);
}

void HSD_DObjCountVertices(_HSD_DObj *dobj, u32 *vertices, u32 *polygons)
{
    u32 nb_vertices = 0;
    u32 nb_polygons = 0;

    while (dobj != NULL) {
        u32 vertex_count;
        u32 polygon_count;

        HSD_PObjCountVertices(dobj->mPrimitive, &vertex_count, &polygon_count);
        nb_vertices += vertex_count;
        nb_polygons += polygon_count;
        dobj = dobj->mNext;
    }
    if (vertices != NULL) *vertices = nb_vertices;
    if (polygons != NULL) *polygons = nb_polygons;
}

static inline void DObjResolveRefs(_HSD_DObj *dobj, _HSD_DObj *dobj2)
{
    if (dobj != NULL && dobj2 != NULL) {
        HSD_PObjResolveRefsAll(dobj->mPrimitive, dobj2->mPrimitive);
    }
}

void HSD_DObjResolveRefsAll(_HSD_DObj *dobj, _HSD_DObj *dobj2)
{
    while (dobj != NULL && dobj2 != NULL) {
        DObjResolveRefs(dobj, dobj2);
        dobj = dobj->mNext;
        dobj2 = dobj2->mNext;
    }
}

static inline void DObjRemove(_HSD_DObj *dobj)
{
    if (dobj != NULL) {
        dobj->parent.class_info->release(dobj);
        dobj->parent.class_info->destroy(dobj);
    }
}

void HSD_DObjRemoveAll(_HSD_DObj *dobj)
{
    _HSD_DObj *next_dobj;

    while (dobj != NULL) {
        next_dobj = dobj->mNext;
        DObjRemove(dobj);
        dobj = next_dobj;
    }
}

_HSD_DObj *HSD_DObjLoadDesc(_HSD_DObjDesc *desc)
{
    _HSD_DObj *dobj;
    _HSD_ClassInfo *info;

    if (desc == NULL) return NULL;
    if (desc->className == NULL || (info = hsdSearchClassInfo(desc->className)) == NULL) {
        dobj = hsdNew(default_class != NULL ? &default_class->parent : &hsdDObj.parent);
        HSD_ASSERTLINE(532, dobj);
    } else {
        dobj = hsdNew(info);
        HSD_ASSERTLINE(385, dobj);
    }
    HSD_DOBJ_METHOD(dobj)->load(dobj, desc);
    return dobj;
}

static inline void DObjSetTrspFlags(_HSD_DObj *dobj, HSD_TrspMask trsp)
{
    if (dobj != NULL) {
        dobj->mFlags = (dobj->mFlags & ~HSD_DOBJ_TRSP_MASK) | (trsp << HSD_DOBJ_TRSP_SHIFT);
    }
}

int DObjLoad(_HSD_DObj *dobj, _HSD_DObjDesc *desc)
{
    _HSD_DObjDesc *next_desc = desc->next;
    _HSD_DObj *next_dobj;

    if (next_desc == NULL) {
        next_dobj = NULL;
    } else {
        _HSD_ClassInfo *info;

        if (next_desc->className == NULL || (info = hsdSearchClassInfo(next_desc->className)) == NULL) {
            _HSD_DObj *dobj = hsdNew(default_class != NULL ? &default_class->parent : &hsdDObj.parent);
            HSD_ASSERTLINE(532, dobj);
            next_dobj = dobj;
        } else {
            _HSD_DObj *dobj = hsdNew(info);
            HSD_ASSERTLINE(385, dobj);
            next_dobj = dobj;
        }
        HSD_DOBJ_METHOD(next_dobj)->load(next_dobj, next_desc);
    }
    dobj->mNext = next_dobj;
    dobj->mMaterial = HSD_MObjLoadDesc(desc->material);
    dobj->mPrimitive = HSD_PObjLoadDesc(desc->primitive);
    if (dobj->mMaterial != NULL) {
        _HSD_MObj *mobj = dobj->mMaterial;

        switch (mobj->mFlags & (RENDER_ALPHA_MASK << HSD_MOBJ_BLEND_SHIFT)) {
        case 0:
            DObjSetTrspFlags(dobj, HSD_TRSP_OPA);
            break;
        case RENDER_ALPHA_VTX << HSD_MOBJ_BLEND_SHIFT:
            DObjSetTrspFlags(dobj, HSD_TRSP_TEXEDGE);
            break;
        case RENDER_ALPHA_MASK << HSD_MOBJ_BLEND_SHIFT:
            DObjSetTrspFlags(dobj, HSD_TRSP_XLU);
            break;
        default:
            OSReport("mobj has unexpected blending flags (0x%x).", mobj->mFlags);
            HSD_Panic(__FILE__, 319, "");
            break;
        }
    }
    return 0;
}

static inline void DObjAnim(_HSD_DObj *dobj)
{
    if (dobj != NULL) {
        HSD_AObjInterpretAnim(dobj->mAObj, dobj, HSD_DOBJ_METHOD(dobj)->update);
        HSD_PObjAnimAll(dobj->mPrimitive);
        HSD_MObjAnim(dobj->mMaterial);
    }
}

void HSD_DObjAnimAll(_HSD_DObj *dobj)
{
    _HSD_DObj *cur_dobj;

    if (dobj != NULL) {
        for (cur_dobj = dobj; cur_dobj != NULL; cur_dobj = cur_dobj->mNext) {
            DObjAnim(cur_dobj);
        }
    }
}

static inline void DObjReqAnimByFlags(_HSD_DObj *dobj, enum HSD_AnimFlags flags, f32 frame)
{
    if (dobj != NULL) {
        HSD_PObjReqAnimAllByFlags(dobj->mPrimitive, flags, frame);
        HSD_MObjReqAnimByFlags(dobj->mMaterial, frame, flags);
    }
}

void HSD_DObjReqAnimAllByFlags(_HSD_DObj *dobj, enum HSD_AnimFlags flags, f32 frame)
{
    _HSD_DObj *cur_dobj;

    if (dobj != NULL) {
        for (cur_dobj = dobj; cur_dobj != NULL; cur_dobj = cur_dobj->mNext) {
            DObjReqAnimByFlags(cur_dobj, flags, frame);
        }
    }
}

static inline void DObjAddAnim(_HSD_DObj *dobj, _HSD_MatAnim *mat_anim, _HSD_DObjShapeAnim *shape_anim)
{
    if (dobj != NULL) {
        HSD_PObjAddAnimAll(dobj->mPrimitive, shape_anim != NULL ? shape_anim->mShapeAnim : NULL);
        HSD_MObjAddAnim(dobj->mMaterial, mat_anim);
    }
}

void HSD_DObjAddAnimAll(_HSD_DObj *dobj, _HSD_MatAnim *mat_anim, _HSD_DObjShapeAnim *shape_anim)
{
    if (dobj != NULL) {
        _HSD_DObj *cur_dobj = dobj;
        _HSD_MatAnim *cur_mat_anim = mat_anim;
        _HSD_DObjShapeAnim *cur_shape_anim = shape_anim;

        while (cur_dobj != NULL) {
            DObjAddAnim(cur_dobj, cur_mat_anim, cur_shape_anim);
            cur_dobj = cur_dobj->mNext;
            cur_mat_anim = cur_mat_anim != NULL ? cur_mat_anim->mNext : NULL;
            cur_shape_anim = cur_shape_anim != NULL ? cur_shape_anim->mNext : NULL;
        }
    }
}

static inline void DObjRemoveAnimByFlags(_HSD_DObj *dobj, enum HSD_AnimFlags flags)
{
    if (dobj != NULL) {
        if ((u32)flags & HSD_DOBJ_ANIM) {
            HSD_AObjRemove(dobj->mAObj);
            dobj->mAObj = NULL;
        }
        HSD_PObjRemoveAnimAllByFlags(dobj->mPrimitive, flags);
        HSD_MObjRemoveAnimByFlags(dobj->mMaterial, flags);
    }
}

void HSD_DObjRemoveAnimAllByFlags(_HSD_DObj *dobj, enum HSD_AnimFlags flags)
{
    _HSD_DObj *cur_dobj;

    if (dobj != NULL) {
        for (cur_dobj = dobj; cur_dobj != NULL; cur_dobj = cur_dobj->mNext) {
            DObjRemoveAnimByFlags(cur_dobj, flags);
        }
    }
}

void HSD_DObjSetCurrent(_HSD_DObj *dobj)
{
    current_dobj = dobj;
}
