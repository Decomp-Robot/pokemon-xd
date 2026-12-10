#include <string.h>
#include <hsd/aobj.h>
#include <hsd/assert.h>
#include <hsd/class.h>
#include <hsd/mobj.h>
#include <hsd/state.h>
#include <hsd/tev.h>
#include <hsd/texp.h>
#include <hsd/tobj.h>

static void MObjInfoInit(void);
static void MObjAmnesia(_HSD_ClassInfo *info);
static void MObjRelease(void *object);

_HSD_MObjInfo hsdMObj = { { { MObjInfoInit } } };
static _HSD_TObj *tobj_shadows;
static _HSD_TObj *tobj_toon;
static _HSD_MObj *current_mobj;
static _HSD_MObjInfo *default_class;

static void MObjInfoInit(void)
{
    hsdInitClassInfo(&hsdMObj.parent, &hsdClass, "sysdolphin_base_library", "hsd_mobj",
                     sizeof(_HSD_MObjInfo), sizeof(_HSD_MObj));
    hsdMObj.parent.release = MObjRelease;
    hsdMObj.parent.amnesia = MObjAmnesia;
    hsdMObj.setup = HSD_MObjSetup;
    hsdMObj.unset = HSD_MObjUnset;
    hsdMObj.load = MObjLoad;
    hsdMObj.makeTExp = MObjMakeTExp;
    hsdMObj.setupTev = MObjSetupTev;
    hsdMObj.update = MObjUpdateFunc;
}

static void MObjAmnesia(_HSD_ClassInfo *info)
{
    if (info == &default_class->parent) default_class = NULL;
    if (info == &hsdMObj.parent) {
        tobj_toon = NULL;
        tobj_shadows = NULL;
    }
    hsdMObj.parent.head.parent->amnesia(info);
}

static void MObjRelease(void *object)
{
    _HSD_MObj *mobj = object;

    HSD_AObjRemove(mobj->mAObj);
    hsdFreeMemPiece(mobj->mMat, sizeof(HSD_Material));
    HSD_TObjRemoveAll(mobj->mTObj);
    if (mobj->tevdesc != NULL) HSD_TExpFreeTevDesc(mobj->tevdesc);
    if (mobj->list != NULL) HSD_TExpFreeList(mobj->list, HSD_TE_ALL, 1);
    if (mobj->mPEDesc != NULL) hsdFreeMemPiece(mobj->mPEDesc, sizeof(HSD_PEDesc));
    hsdMObj.parent.head.parent->release(object);
}

void HSD_MObjDeleteShadowTexture(_HSD_TObj *tobj)
{
    _HSD_TObj **next;
    _HSD_TObj *next_tobj;

    if (tobj != NULL) {
        next = &tobj_shadows;
        while (*next != NULL) {
            if (*next == tobj) {
                *next = tobj->mNext;
                tobj->mNext = NULL;
                return;
            }
            next = &(*next)->mNext;
        }
        return;
    }

    while (tobj_shadows != NULL) {
        next_tobj = tobj_shadows->mNext;
        tobj_shadows->mNext = NULL;
        tobj_shadows = next_tobj;
    }
}

void HSD_MObjAddShadowTexture(_HSD_TObj *tobj)
{
    _HSD_TObj *it;

    HSD_ASSERTLINE(1173, tobj);
    for (it = tobj_shadows; it; it = it->mNext) {
        if (it == tobj) return;
    }
    tobj->mNext = tobj_shadows;
    tobj_shadows = tobj;
}

static HSD_Material *HSD_MaterialAlloc(void)
{
    HSD_Material *mat = hsdAllocMemPiece(sizeof(HSD_Material));

    HSD_ASSERTLINE(1126, mat);
    memset(mat, 0, sizeof(HSD_Material));
    mat->alpha = 1.0f;
    return mat;
}

static _HSD_MObj *HSD_MObjAlloc(void)
{
    _HSD_MObjInfo *info = default_class != NULL ? default_class : &hsdMObj;
    _HSD_MObj *mobj = hsdNew(&info->parent);

    HSD_ASSERTLINE(1098, mobj);
    return mobj;
}

void HSD_MObjRemove(_HSD_MObj *mobj)
{
    if (mobj == NULL) return;
    mobj->parent.class_info->release(mobj);
    mobj->parent.class_info->destroy(mobj);
}

void HSD_MObjAddTObjNext(_HSD_MObj *mobj, _HSD_TObj *tobj, _HSD_TObj *next)
{
    if (mobj == NULL || tobj == NULL || next == NULL) return;
    HSD_TObjAddNext(tobj, next);
}

void HSD_MObjAddTObj(_HSD_MObj *mobj, _HSD_TObj *tobj)
{
    if (mobj == NULL || tobj == NULL) return;
    tobj->mNext = mobj->mTObj;
    mobj->mTObj = tobj;
}

_HSD_TObj *HSD_MObjGetTObj(_HSD_MObj *mobj)
{
    if (mobj == NULL) return NULL;
    return mobj->mTObj;
}

void HSD_MObjSetAlpha(_HSD_MObj *mobj, f32 alpha)
{
    if (mobj == NULL || mobj->mMat == NULL) return;
    mobj->mMat->alpha = alpha;
}

void HSD_MObjUnset(_HSD_MObj *mobj, u32 render_mode)
{
    HSD_TObjSetup(NULL);
}

void HSD_MObjSetup(_HSD_MObj *mobj, u32 render_mode)
{
    _HSD_TObj *tobj;
    _HSD_TObj **last_shadow;
    u32 material_flags;

    HSD_StateInitTev();
    material_flags = mobj->mFlags;
    HSD_SetMaterialColor(mobj->mMat->ambient, mobj->mMat->diffuse,
                         mobj->mMat->specular, mobj->mMat->alpha);
    if ((material_flags & RENDER_SPECULAR) != 0) HSD_SetMaterialShininess(mobj->mMat->shininess);

    tobj = mobj->mTObj;
    last_shadow = NULL;
    if ((material_flags & RENDER_SHADOW) != 0 && tobj_shadows != NULL) {
        last_shadow = &tobj;
        while (*last_shadow != NULL) last_shadow = &(*last_shadow)->mNext;
        *last_shadow = tobj_shadows;
    }
    if ((material_flags & RENDER_TOON) != 0 && tobj_toon != NULL && tobj_toon->mImageDesc != NULL) {
        tobj_toon->mNext = tobj;
        tobj = tobj_toon;
    }
    HSD_TObjSetup(tobj);
    HSD_TObjSetupTextureCoordGen(tobj);
    HSD_MOBJ_METHOD(mobj)->setupTev(mobj, tobj, material_flags);
    HSD_SetupRenderModeWithCustomPE(material_flags, mobj->mPEDesc);
    if (last_shadow != NULL) *last_shadow = NULL;
}

void MObjSetupTev(_HSD_MObj *mobj, _HSD_TObj *tobj, u32 render_mode)
{
    HSD_ASSERTLINE(798, mobj->tevdesc);
    HSD_TExpSetupTev(mobj->tevdesc, mobj->list);
    HSD_TObjSetupVolatileTev(tobj, render_mode);
}

void HSD_MObjCompileTev(_HSD_MObj *mobj)
{
    _HSD_TObj *tobj;
    _HSD_TObj **last = NULL;
    _HSD_TExp *texp;

    if (mobj == NULL) return;
    if (mobj->tevdesc != NULL) {
        HSD_TExpFreeTevDesc(mobj->tevdesc);
        mobj->tevdesc = NULL;
    }
    if (mobj->list != NULL) {
        HSD_TExpFreeList(mobj->list, HSD_TE_ALL, 1);
        mobj->list = NULL;
    }
    tobj = mobj->mTObj;
    if ((mobj->mFlags & RENDER_SHADOW) != 0 && tobj_shadows != NULL) {
        last = &tobj;
        while (*last != NULL) last = &(*last)->mNext;
        *last = tobj_shadows;
    }
    if ((mobj->mFlags & RENDER_TOON) != 0 && tobj_toon != NULL && tobj_toon->mImageDesc != NULL) {
        tobj_toon->mNext = tobj;
        tobj = tobj_toon;
    }
    HSD_TObjAssignResources(tobj);
    texp = HSD_MOBJ_METHOD(mobj)->makeTExp(mobj, tobj, &mobj->list);
    HSD_TExpCompile(texp, &mobj->tevdesc, &mobj->list);
    if (last != NULL) *last = NULL;
}

_HSD_TExp *MObjMakeTExp(_HSD_MObj *mobj, _HSD_TObj *tobj, _HSD_TExp **list)
{
    static u8 default_alpha = 255;
    _HSD_TExp *tev;
    _HSD_TObj *tobj_tev = NULL;
    _HSD_TObj *it;
    enum HSD_RenderModeFlags diffuse_mode;
    u32 processed = 0;
    u32 alpha_mode;
    _HSD_TExp *cnst;
    _HSD_TExp *color;
    _HSD_TExp *specular;
    _HSD_TExp *specular_list;
    _HSD_TExp *combined;
    _HSD_TExp *alpha;

    HSD_ASSERTLINE(395, list);
    *list = NULL;

    for (it = tobj; it; it = it->mNext) {
        if ((it->mFlags & HSD_TOBJ_COORD_MASK) == HSD_TOBJ_COORD_TOON) {
            tobj_tev = it;
        }
    }

    diffuse_mode = mobj->mFlags & RENDER_DIFFUSE_MASK;
    if (diffuse_mode == 0) diffuse_mode = RENDER_DIFFUSE_MAT;
    alpha_mode = mobj->mFlags & RENDER_ALPHA_MASK;
    if (alpha_mode == 0) alpha_mode = diffuse_mode << RENDER_ALPHA_SHIFT;

    tev = HSD_TExpTev(list);

    if ((mobj->mFlags & RENDER_DIFFUSE) != 0) {
        switch (diffuse_mode) {
        case RENDER_DIFFUSE_VTX:
            HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpColorIn(tev, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL,
                            HSD_TE_1, NULL);
            break;
        default:
            cnst = HSD_TExpCnst(&mobj->mMat->diffuse, HSD_TE_RGB, HSD_TE_U8, list);
            HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpColorIn(tev, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL,
                            HSD_TE_RGB, cnst);
            break;
        }
        switch (alpha_mode) {
        case RENDER_ALPHA_VTX:
            cnst = HSD_TExpCnst(&default_alpha, HSD_TE_X, HSD_TE_U8, list);
            HSD_TExpAlphaOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpAlphaIn(tev, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL,
                            HSD_TE_X, cnst);
            break;
        default:
            cnst = HSD_TExpCnst(&mobj->mMat->alpha, HSD_TE_X, HSD_TE_F32, list);
            HSD_TExpAlphaOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpAlphaIn(tev, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL,
                            HSD_TE_X, cnst);
            break;
        }
    } else {
        switch (diffuse_mode) {
        case RENDER_DIFFUSE_MAT:
            cnst = HSD_TExpCnst(&mobj->mMat->diffuse, HSD_TE_RGB, HSD_TE_U8, list);
            HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpColorIn(tev, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL,
                            HSD_TE_RGB, cnst);
            break;
        case RENDER_DIFFUSE_VTX:
            HSD_TExpOrder(tev, tobj_tev, GX_COLOR0A0);
            HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpColorIn(tev, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL,
                            HSD_TE_RGB,
                            tobj_tev ? HSD_TEXP_TEX : HSD_TEXP_RAS);
            break;
        default:
            cnst = HSD_TExpCnst(&mobj->mMat->diffuse, HSD_TE_RGB, HSD_TE_U8, list);
            HSD_TExpOrder(tev, tobj_tev, GX_COLOR0A0);
            HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpColorIn(tev, HSD_TE_RGB,
                            tobj_tev ? HSD_TEXP_TEX : HSD_TEXP_RAS,
                            HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_RGB, cnst);
            break;
        }

        switch (alpha_mode) {
        case RENDER_ALPHA_MAT:
            cnst = HSD_TExpCnst(&mobj->mMat->alpha, HSD_TE_X, HSD_TE_F32, list);
            HSD_TExpAlphaOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpAlphaIn(tev, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL,
                            HSD_TE_X, cnst);
            break;
        case RENDER_ALPHA_VTX:
            HSD_TExpOrder(tev, tobj_tev, GX_COLOR0A0);
            HSD_TExpAlphaOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpAlphaIn(tev, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL,
                            HSD_TE_A, HSD_TEXP_RAS);
            break;
        default:
            cnst = HSD_TExpCnst(&mobj->mMat->alpha, HSD_TE_X, HSD_TE_F32, list);
            HSD_TExpOrder(tev, tobj_tev, GX_COLOR0A0);
            HSD_TExpAlphaOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpAlphaIn(tev, HSD_TE_0, NULL, HSD_TE_A, HSD_TEXP_RAS,
                            HSD_TE_X, cnst, HSD_TE_0, NULL);
            break;
        }
    }

    color = tev;
    alpha = tev;
    for (it = tobj; it; it = it->mNext) {
        if ((it->mFlags & HSD_TOBJ_LIGHTMAP_DIFFUSE_AMBIENT) != 0 && it->mId != GX_TEXMAP_NULL) {
            HSD_TOBJ_METHOD(it)->makeTExp(it, HSD_TOBJ_LIGHTMAP_DIFFUSE_AMBIENT, 0,
                                            &color, &alpha, list);
        }
    }
    processed |= HSD_TOBJ_LIGHTMAP_DIFFUSE_AMBIENT;

    if ((mobj->mFlags & RENDER_DIFFUSE) != 0) {
        if ((alpha_mode & RENDER_ALPHA_VTX) != 0) {
            tev = HSD_TExpTev(list);
            HSD_TExpOrder(tev, NULL, GX_COLOR1A1);
            HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpColorIn(tev, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL,
                            HSD_TE_RGB, color);
            HSD_TExpAlphaOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpAlphaIn(tev, HSD_TE_A, alpha, HSD_TE_0, NULL,
                            HSD_TE_A, HSD_TEXP_RAS, HSD_TE_0, NULL);
            color = tev;
            alpha = tev;
        }
        tev = HSD_TExpTev(list);
        if (tobj_tev) {
            HSD_TExpOrder(tev, tobj_tev, GX_COLOR0A0);
            HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpColorIn(tev, HSD_TE_0, NULL, HSD_TE_RGB, color,
                            HSD_TE_RGB, HSD_TEXP_TEX, HSD_TE_0, NULL);
        } else {
            HSD_TExpOrder(tev, NULL, GX_COLOR0A0);
            HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpColorIn(tev, HSD_TE_0, NULL, HSD_TE_RGB, color,
                            HSD_TE_RGB, HSD_TEXP_RAS, HSD_TE_0, NULL);
        }
        color = tev;
        if ((alpha_mode & RENDER_ALPHA_VTX) != 0) {
            HSD_TExpAlphaOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpAlphaIn(tev, HSD_TE_0, NULL, HSD_TE_A, alpha,
                            HSD_TE_A, HSD_TEXP_RAS, HSD_TE_0, NULL);
        } else {
            HSD_TExpAlphaOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
            HSD_TExpAlphaIn(tev, HSD_TE_A, alpha, HSD_TE_0, NULL,
                            HSD_TE_A, HSD_TEXP_RAS, HSD_TE_0, NULL);
        }
        alpha = tev;
    }

    if ((mobj->mFlags & RENDER_SPECULAR) != 0) {
        cnst = HSD_TExpCnst(&mobj->mMat->specular, HSD_TE_RGB, HSD_TE_U8, list);
        specular_list = HSD_TExpTev(list);
        HSD_TExpColorOp(specular_list, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpColorIn(specular_list, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL,
                        HSD_TE_RGB, cnst);
        specular = specular_list;
        for (it = tobj; it; it = it->mNext) {
            if ((it->mFlags & HSD_TOBJ_LIGHTMAP_SPECULAR) != 0 && it->mId != GX_TEXMAP_NULL) {
                HSD_TOBJ_METHOD(it)->makeTExp(it, HSD_TOBJ_LIGHTMAP_SPECULAR, processed,
                                                &specular, &alpha, list);
            }
        }
        processed |= HSD_TOBJ_LIGHTMAP_SPECULAR;
        tev = HSD_TExpTev(list);
        HSD_TExpOrder(tev, NULL, GX_COLOR1A1);
        HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpColorIn(tev, HSD_TE_0, NULL, HSD_TE_RGB, specular,
                        HSD_TE_RGB, HSD_TEXP_RAS, HSD_TE_0, NULL);
        specular = tev;
        tev = HSD_TExpTev(list);
        HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpColorIn(tev, HSD_TE_RGB, specular, HSD_TE_0, NULL, HSD_TE_0, NULL,
                        HSD_TE_RGB, color);
        color = tev;
    }

    combined = color;
    for (it = tobj; it; it = it->mNext) {
        if ((it->mFlags & HSD_TOBJ_LIGHTMAP_EXT) != 0 && it->mId != GX_TEXMAP_NULL) {
            HSD_TOBJ_METHOD(it)->makeTExp(it, HSD_TOBJ_LIGHTMAP_EXT, processed,
                                            &combined, &alpha, list);
        }
    }

    if (combined != alpha || HSD_TExpGetType(combined) != HSD_TE_TEV ||
        HSD_TExpGetType(alpha) != HSD_TE_TEV) {
        tev = HSD_TExpTev(list);
        HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpColorIn(tev, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL,
                        HSD_TE_RGB, combined);
        HSD_TExpAlphaOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpAlphaIn(tev, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL,
                        HSD_TE_A, alpha);
        return tev;
    }
    return combined;
}

_HSD_MObj *HSD_MObjLoadDesc(_HSD_MObjDesc *desc)
{
    _HSD_MObjInfo *info;
    _HSD_MObj *mobj;

    if (desc != NULL) {
        if (desc->className == NULL ||
            (info = (_HSD_MObjInfo *)hsdSearchClassInfo(desc->className)) == NULL)
        {
            mobj = HSD_MObjAlloc();
        } else {
            mobj = hsdNew(&info->parent);
            HSD_ASSERTLINE(373, mobj);
        }
        HSD_MOBJ_METHOD(mobj)->load(mobj, desc);
        HSD_MObjCompileTev(mobj);
        return mobj;
    }
    return NULL;
}

void HSD_MObjSetDefaultClass(_HSD_MObjInfo *info)
{
    if (info != NULL) {
        HSD_ASSERTLINE(334, hsdIsDescendantOf(info, &hsdMObj));
    }
    default_class = info;
}

int MObjLoad(_HSD_MObj *mobj, _HSD_MObjDesc *desc)
{
    mobj->mFlags = desc->mFlags;
    mobj->mTObj = HSD_TObjLoadDesc(desc->tobjdesc);
    mobj->mMat = HSD_MaterialAlloc();
    memcpy(mobj->mMat, desc->material, sizeof(HSD_Material));
    mobj->mFlags |= RENDER_TOON;
    if (desc->pedesc != NULL) {
        mobj->mPEDesc = hsdAllocMemPiece(sizeof(HSD_PEDesc));
        memcpy(mobj->mPEDesc, desc->pedesc, sizeof(HSD_PEDesc));
    }
    mobj->mAObj = NULL;
    return 0;
}

void HSD_MObjAnim(_HSD_MObj *mobj)
{
    if (mobj == NULL) return;
    HSD_AObjInterpretAnim(mobj->mAObj, mobj, HSD_MOBJ_METHOD(mobj)->update);
    HSD_TObjAnimAll(mobj->mTObj);
}

#define MOBJ_CLAMP_UNIT(v) \
    ((v) <= 0.0f ? 0.0f : ((v) >= 1.0f ? 1.0f : (v)))
#define MOBJ_UNIT_TO_BYTE(v) ((u8)(255.0f * MOBJ_CLAMP_UNIT(v)))

void MObjUpdateFunc(void *object, u32 type, HSD_ObjData *value)
{
    _HSD_MObj *mobj = object;

    if (mobj == NULL) return;
    switch (type) {
    case HSD_A_M_AMBIENT_R:
        if (mobj->mMat != NULL) mobj->mMat->ambient.r = MOBJ_UNIT_TO_BYTE(value->scalar);
        break;
    case HSD_A_M_AMBIENT_G:
        if (mobj->mMat != NULL) mobj->mMat->ambient.g = MOBJ_UNIT_TO_BYTE(value->scalar);
        break;
    case HSD_A_M_AMBIENT_B:
        if (mobj->mMat != NULL) mobj->mMat->ambient.b = MOBJ_UNIT_TO_BYTE(value->scalar);
        break;
    case HSD_A_M_DIFFUSE_R:
        if (mobj->mMat != NULL) mobj->mMat->diffuse.r = MOBJ_UNIT_TO_BYTE(value->scalar);
        break;
    case HSD_A_M_DIFFUSE_G:
        if (mobj->mMat != NULL) mobj->mMat->diffuse.g = MOBJ_UNIT_TO_BYTE(value->scalar);
        break;
    case HSD_A_M_DIFFUSE_B:
        if (mobj->mMat != NULL) mobj->mMat->diffuse.b = MOBJ_UNIT_TO_BYTE(value->scalar);
        break;
    case HSD_A_M_ALPHA:
        if (mobj->mMat != NULL) mobj->mMat->alpha = MOBJ_CLAMP_UNIT(1.0f - value->scalar);
        break;
    case HSD_A_M_SPECULAR_R:
        if (mobj->mMat != NULL) mobj->mMat->specular.r = MOBJ_UNIT_TO_BYTE(value->scalar);
        break;
    case HSD_A_M_SPECULAR_G:
        if (mobj->mMat != NULL) mobj->mMat->specular.g = MOBJ_UNIT_TO_BYTE(value->scalar);
        break;
    case HSD_A_M_SPECULAR_B:
        if (mobj->mMat != NULL) mobj->mMat->specular.b = MOBJ_UNIT_TO_BYTE(value->scalar);
        break;
    case HSD_A_M_PE_REF0:
        if (mobj->mPEDesc != NULL) mobj->mPEDesc->ref0 = MOBJ_UNIT_TO_BYTE(value->scalar);
        break;
    case HSD_A_M_PE_REF1:
        if (mobj->mPEDesc != NULL) mobj->mPEDesc->ref1 = MOBJ_UNIT_TO_BYTE(value->scalar);
        break;
    case HSD_A_M_PE_DSTALPHA:
        if (mobj->mPEDesc != NULL) mobj->mPEDesc->dstAlpha = MOBJ_UNIT_TO_BYTE(value->scalar);
        break;
    }
}

void HSD_MObjReqAnimByFlags(_HSD_MObj *mobj, f32 frame, enum HSD_AnimFlags flags)
{
    if (mobj == NULL) return;
    if (flags & HSD_MOBJ_ANIM) HSD_AObjReqAnim(mobj->mAObj, frame);
    HSD_TObjReqAnimAllByFlags(mobj->mTObj, frame, flags);
}

void HSD_MObjAddAnim(_HSD_MObj *mobj, _HSD_MatAnim *anim)
{
    if (mobj == NULL) return;
    if (anim == NULL) return;
    if (mobj->mAObj != NULL) HSD_AObjRemove(mobj->mAObj);
    mobj->mAObj = HSD_AObjLoadDesc(anim->mAnimation);
    HSD_TObjAddAnimAll(mobj->mTObj, anim->mTexAnim);
}

void HSD_MObjRemoveAnimByFlags(_HSD_MObj *mobj, enum HSD_AnimFlags flags)
{
    if (mobj == NULL) return;
    if (flags & HSD_MOBJ_ANIM) {
        HSD_AObjRemove(mobj->mAObj);
        mobj->mAObj = NULL;
    }
    if (flags & HSD_TOBJ_ANIM) HSD_TObjRemoveAnimAll(mobj->mTObj);
}

void HSD_MObjClearFlags(_HSD_MObj *mobj, u32 flags)
{
    if (mobj != NULL) mobj->mFlags &= ~flags;
}

void HSD_MObjSetFlags(_HSD_MObj *mobj, u32 flags)
{
    if (mobj != NULL) mobj->mFlags |= flags;
}

u32 HSD_MObjGetFlags(_HSD_MObj *mobj)
{
    return mobj != NULL ? mobj->mFlags : 0;
}

void HSD_MObjSetCurrent(_HSD_MObj *mobj)
{
    current_mobj = mobj;
}
