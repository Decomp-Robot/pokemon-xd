#include <math.h>
#include <float.h>
#include <hsd/assert.h>
#include <hsd/cobj.h>
#include <hsd/debug.h>
#include <dolphin/os.h>
#include <hsd/lobj.h>
#include <hsd/list.h>
#include <hsd/object.h>
#include <hsd/wobj.h>
#include <dolphin/gx/GXLighting.h>

static const int LOBJ_HW_LIGHT_COUNT = 8;
static const int LOBJ_AMBIENT_INDEX = LOBJ_HW_LIGHT_COUNT;
static const int LOBJ_ACTIVE_LIGHT_COUNT = LOBJ_AMBIENT_INDEX + 1;

void LObjRelease(void *object);
void LObjAmnesia(_HSD_ClassInfo *info);
int LObjLoad(_HSD_LObj *lobj, _HSD_LObjDesc *desc);
void LObjUpdateFunc(void *object, u32 type, HSD_ObjData *value);
void LObjInfoInit(void);

_HSD_LObjInfo hsdLObj = { { { LObjInfoInit } } };
static u32 lightmask_alpha;
static u32 lightmask_attnfunc;
static u32 lightmask_specular;
static u32 lightmask_diffuse;
static u32 nb_active_lights;
static HSD_SList *current_lights;
static _HSD_LObjInfo *default_class;
static _HSD_LObj *active_lights[LOBJ_ACTIVE_LIGHT_COUNT];

static inline int LObjNormalizeVector(Vec *src, Vec *dst)
{
    if (!src || !dst) {
        return -1;
    } else if (fabs(src->x) <= FLT_MIN && fabs(src->y) <= FLT_MIN &&
               fabs(src->z) <= FLT_MIN) {
        return -1;
    } else {
        PSVECNormalize(src, dst);
        return 0;
    }
}

static inline void LObjGetLightVectorCore(_HSD_LObj *lobj, Vec *position, Vec *interest, Vec *out)
{
    BOOL useDefault;

    *position = (Vec){ 0.0f, 0.0f, 0.0f };
    *interest = (Vec){ 0.0f, 0.0f, 0.0f };
    if (lobj == NULL) {
        return;
    }
    HSD_LObjGetPosition(lobj, position);
    HSD_LObjGetInterest(lobj, interest);

    PSVECSubtract(interest, position, out);
    useDefault = LObjNormalizeVector(out, out);
    if (useDefault) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 1.0f;
    }
}

static inline void LObjGetLightVectorSetup(_HSD_LObj *lobj, Vec *out)
{
    Vec position;
    Vec interest;

    LObjGetLightVectorCore(lobj, &position, &interest, out);
}


void LObjInfoInit(void)
{
    hsdInitClassInfo(&hsdLObj.head, &hsdObj, "sysdolphin_base_library", "hsd_lobj",
                     sizeof(_HSD_LObjInfo), sizeof(_HSD_LObj));
    hsdLObj.head.release = LObjRelease;
    hsdLObj.head.amnesia = LObjAmnesia;
    hsdLObj.load = LObjLoad;
    hsdLObj.update = LObjUpdateFunc;
}

void LObjAmnesia(_HSD_ClassInfo *info)
{
    if (info == &default_class->head) {
        default_class = NULL;
    }
    if (info == &hsdLObj.head) {
        current_lights = NULL;
    }
    hsdLObj.head.head.parent->amnesia(info);
}

static inline void LObjReleaseWObj(_HSD_WObj *wobj)
{
    int release;

    if (wobj == NULL) {
        return;
    }
    release = HSD_OBJ(wobj)->ref_count == HSD_OBJ_NOREF;
    if (release) {
        release = HSD_OBJ(wobj)->ref_count == HSD_OBJ_NOREF;
    } else {
        release = HSD_OBJ(wobj)->ref_count-- == 0;
    }
    if (release) {
        if (wobj != NULL) {
            wobj->class_info->parent.release(wobj);
            wobj->class_info->parent.destroy(wobj);
        }
    }
}

void LObjRelease(void *object)
{
    _HSD_LObj *lobj = (_HSD_LObj *)object;

    HSD_AObjRemove(lobj->mAObj);

    LObjReleaseWObj(lobj != NULL ? lobj->position : NULL);
    LObjReleaseWObj(lobj != NULL ? lobj->interest : NULL);

    hsdLObj.head.head.parent->release(object);
}

void HSD_LObjAddAnimAll(_HSD_LObj *lobj, _HSD_LObjAnimAll *animation)
{
    _HSD_LObj *curLobj;
    _HSD_LObjAnimAll *curAnim;

    if (lobj == NULL) {
        return;
    }

    curLobj = lobj;
    curAnim = animation;
    while (curLobj != NULL) {
        if (curLobj != NULL && curAnim != NULL) {
            if (curLobj->mAObj != NULL) {
                HSD_AObjRemove(curLobj->mAObj);
            }
            curLobj->mAObj = HSD_AObjLoadDesc(curAnim->aobjdesc);
            HSD_WObjAddAnim(curLobj != NULL ? curLobj->position : NULL,
                            curAnim->position);
            HSD_WObjAddAnim(curLobj != NULL ? curLobj->interest : NULL,
                            curAnim->interest);
        }
        curLobj = curLobj != NULL ? curLobj->next : NULL;
        curAnim = curAnim != NULL ? curAnim->next : NULL;
    }
}

_HSD_LObj *HSD_LObjLoadDesc(_HSD_LObjDesc *desc)
{
    _HSD_LObj *lobj;
    _HSD_LObj **p = &lobj;
    _HSD_ClassInfo *class_info;

    while (desc != NULL) {
        if (desc->className == NULL ||
            (class_info = hsdSearchClassInfo(desc->className)) == NULL) {
            _HSD_LObj *new = hsdNew(default_class != NULL ? &default_class->head
                                                          : &hsdLObj.head);
            HSD_ASSERTLINE(1500, new);
            *p = new;
        } else {
            *p = hsdNew(class_info);
            HSD_ASSERTLINE(1666, *p);
        }
        ((_HSD_LObjInfo *)(*p)->classInfo)->load(*p, desc);
        p = &(*p)->next;
        desc = desc->next;
    }
    *p = NULL;
    return lobj;
}

int LObjLoad(_HSD_LObj *lobj, _HSD_LObjDesc *desc)
{
    _HSD_WObj *wobj;
    u16 flags;

    lobj->color = desc->color;
    flags = desc->flags;
    if (lobj != NULL) {
        lobj->flags |= flags;
    }

    switch (desc->flags & HSD_LOBJ_TYPE_MASK) {
    case HSD_LOBJ_AMBIENT:
        break;

    case HSD_LOBJ_INFINITE:
        wobj = HSD_WObjLoadDesc(desc->position);
        if (lobj != NULL) {
            LObjReleaseWObj(lobj->position);
            lobj->position = wobj;
        }
        break;

    case HSD_LOBJ_POINT:
        wobj = HSD_WObjLoadDesc(desc->position);
        if (lobj != NULL) {
            LObjReleaseWObj(lobj->position);
            lobj->position = wobj;
        }

        if (desc->attenuationFlags & HSD_LOBJ_DESC_RAW_ATTN) {
            if (lobj != NULL) {
                lobj->flags |= HSD_LOBJ_ATTN_ENABLED;
            }
            {
                _HSD_LObjAttnCoef *attenuation = (_HSD_LObjAttnCoef *)desc->attenuation;
                f32 k0, k1, k2;
                k2 = attenuation->k2;
                k1 = attenuation->k1;
                k0 = attenuation->k0;
                if (lobj != NULL) {
                    lobj->attenuation.coef.k0 = k0;
                    lobj->attenuation.coef.k1 = k1;
                    lobj->attenuation.coef.k2 = k2;
                }
            }
        } else {
            {
                _HSD_LObjDistAttn *attenuation = (_HSD_LObjDistAttn *)desc->attenuation;
                GXDistAttnFn distFn;
                f32 refDistance, refBrightness;
                distFn = attenuation->distFn;
                refBrightness = attenuation->refBrightness;
                refDistance = attenuation->refDistance;
                if (lobj != NULL) {
                    lobj->attenuation.spot.dist.refDistance = refDistance;
                    lobj->attenuation.spot.dist.refBrightness = refBrightness;
                    lobj->attenuation.spot.dist.distFn = distFn;
                }
            }
        }
        break;

    case HSD_LOBJ_SPOT:
        wobj = HSD_WObjLoadDesc(desc->position);
        if (lobj != NULL) {
            LObjReleaseWObj(lobj->position);
            lobj->position = wobj;
        }

        wobj = HSD_WObjLoadDesc(desc->interest);
        if (lobj != NULL) {
            LObjReleaseWObj(lobj->interest);
            lobj->interest = wobj;
        }

        if (desc->attenuationFlags & HSD_LOBJ_DESC_RAW_ATTN) {
            if (lobj != NULL) {
                lobj->flags |= HSD_LOBJ_ATTN_ENABLED;
            }
            {
                _HSD_LObjAttnCoef *attenuation = (_HSD_LObjAttnCoef *)desc->attenuation;
                f32 a0, a1, a2, k0, k1, k2;
                k2 = attenuation->k2;
                k1 = attenuation->k1;
                k0 = attenuation->k0;
                a2 = attenuation->a2;
                a1 = attenuation->a1;
                a0 = attenuation->a0;
                if (lobj != NULL) {
                    lobj->attenuation.coef.a0 = a0;
                    lobj->attenuation.coef.a1 = a1;
                    lobj->attenuation.coef.a2 = a2;
                }
                if (lobj != NULL) {
                    lobj->attenuation.coef.k0 = k0;
                    lobj->attenuation.coef.k1 = k1;
                    lobj->attenuation.coef.k2 = k2;
                }
            }
        } else {
            {
                _HSD_LObjSpotAttn *attenuation = (_HSD_LObjSpotAttn *)desc->attenuation;
                GXDistAttnFn distFn;
                f32 refDistance, refBrightness;
                distFn = attenuation->dist.distFn;
                refBrightness = attenuation->dist.refBrightness;
                refDistance = attenuation->dist.refDistance;
                if (lobj != NULL) {
                    lobj->attenuation.spot.dist.refDistance = refDistance;
                    lobj->attenuation.spot.dist.refBrightness = refBrightness;
                    lobj->attenuation.spot.dist.distFn = distFn;
                }
            }
            {
                _HSD_LObjSpotAttn *attenuation = (_HSD_LObjSpotAttn *)desc->attenuation;
                GXSpotFn spotFn;
                f32 cutoff;
                spotFn = attenuation->spotFn;
                cutoff = attenuation->cutoff;
                if (lobj != NULL) {
                    lobj->attenuation.spot.cutoff = cutoff;
                    lobj->attenuation.spot.spotFn = spotFn;
                }
            }
        }
        break;

    default:
        OSReport("unexpected lightdesc flags (%x)\n", desc->flags);
        HSD_Panic(__FILE__, 1632, "");
        break;
    }
    return 0;
}


BOOL HSD_LObjGetInterest(_HSD_LObj *lobj, Vec *interest)
{
    if (lobj != NULL && lobj->interest != NULL) {
        HSD_WObjGetPosition(lobj->interest, (_HSD_Vec3 *)interest);
        return TRUE;
    }
    return FALSE;
}

void HSD_LObjSetInterest(_HSD_LObj *lobj, Vec *interest)
{
    HSD_ASSERTLINE(1427, lobj);
    if (lobj->interest == NULL) {
        lobj->interest = HSD_WObjAlloc();
        HSD_ASSERTLINE(1430, lobj->interest);
    }
    HSD_WObjSetPosition(lobj->interest, (_HSD_Vec3 *)interest);
}

BOOL HSD_LObjGetPosition(_HSD_LObj *lobj, Vec *position)
{
    if (lobj != NULL && lobj->position != NULL) {
        HSD_WObjGetPosition(lobj->position, (_HSD_Vec3 *)position);
        return TRUE;
    }
    return FALSE;
}

void HSD_LObjSetPosition(_HSD_LObj *lobj, Vec *position)
{
    HSD_ASSERTLINE(1391, lobj);
    if (lobj->position == NULL) {
        lobj->position = HSD_WObjAlloc();
        HSD_ASSERTLINE(1394, lobj->position);
    }
    HSD_WObjSetPosition(lobj->position, (_HSD_Vec3 *)position);
}

void HSD_LObjGetColor(_HSD_LObj *lobj, GXColor *color)
{
    *color = lobj->color;
}

void HSD_LObjSetColor(_HSD_LObj *lobj, GXColor color)
{
    lobj->color = color;
}

_HSD_LObj *HSD_LObjGetCurrentByType(HSD_LObjType type)
{
    u32 typeBits = (u32)type & HSD_LOBJ_TYPE_MASK;
    HSD_SList *list;
    for (list = current_lights; list != NULL; list = list->next) {
        _HSD_LObj *lobj = (_HSD_LObj *)list->data;
        if (typeBits == (lobj->flags & HSD_LOBJ_TYPE_MASK)) {
            return lobj;
        }
    }
    return NULL;
}

static int LObjGetActiveIndex(GXLightID light_id)
{
    int index;

    switch (light_id) {
    case GX_LIGHT0: index = 0; break;
    case GX_LIGHT1: index = 1; break;
    case GX_LIGHT2: index = 2; break;
    case GX_LIGHT3: index = 3; break;
    case GX_LIGHT4: index = 4; break;
    case GX_LIGHT5: index = 5; break;
    case GX_LIGHT6: index = 6; break;
    case GX_LIGHT7: index = 7; break;
    case GX_MAX_LIGHT: index = LOBJ_AMBIENT_INDEX; break;
    default:
        HSD_ASSERTLINE(1192, 0);
        break;
    }
    return index;
}

static inline int LObjUnrefLight(_HSD_LObj *lobj)
{
    int noRef = lobj->referenceCount == HSD_OBJ_NOREF;

    if (noRef) {
        return noRef;
    }
    return lobj->referenceCount-- == 0;
}

static inline void LObjReleaseLight(_HSD_LObj *lobj)
{
    int release;

    if (lobj == NULL) {
        return;
    }
    release = LObjUnrefLight(lobj);
    if (release) {
        if (lobj != NULL) {
            lobj->classInfo->release(lobj);
            lobj->classInfo->destroy(lobj);
        }
    }
}

void HSD_LObjDeleteCurrentAll(_HSD_LObj *lobj)
{
    HSD_SList **slot;
    HSD_SList *node;
    int i;

    if (lobj != NULL) {
        for (; lobj != NULL; lobj = lobj->next) {
            if (lobj != NULL) {
                slot = &current_lights;
                while ((node = *slot) != NULL) {
                    if (node->data == lobj) {
                        for (i = 0; i < LOBJ_ACTIVE_LIGHT_COUNT; i++) {
                            if (lobj == active_lights[i]) {
                                active_lights[i] = NULL;
                            }
                        }
                        *slot = HSD_SListRemove(*slot);
                        LObjReleaseLight(lobj);
                        break;
                    }
                    slot = &node->next;
                }
            }
        }
        return;
    }

    for (i = 0; i < LOBJ_ACTIVE_LIGHT_COUNT; i++) {
        active_lights[i] = NULL;
    }
    nb_active_lights = 0;

    while (current_lights != NULL) {
        _HSD_LObj *light = (_HSD_LObj *)current_lights->data;
        LObjReleaseLight(light);
        current_lights = HSD_SListRemove(current_lights);
    }
}

static inline void LObjRemoveCurrentLight(_HSD_LObj *lobj)
{
    HSD_SList **slot;
    HSD_SList *node;
    int i;

    if (lobj != NULL) {
        slot = &current_lights;
        while ((node = *slot) != NULL) {
            if (node->data == lobj) {
                for (i = 0; i < LOBJ_ACTIVE_LIGHT_COUNT; i++) {
                    if (lobj == active_lights[i]) {
                        active_lights[i] = NULL;
                    }
                }
                *slot = HSD_SListRemove(*slot);
                LObjReleaseLight(lobj);
                break;
            }
            slot = &node->next;
        }
    }
}

static inline void LObjInsertCurrentLight(_HSD_LObj *lobj)
{
    HSD_SList **slot;

    slot = &current_lights;
    while (*slot != NULL) {
        if (LObjLightPriority((_HSD_LObj *)(*slot)->data) >
            LObjLightPriority(lobj)) {
            break;
        }
        slot = &(*slot)->next;
    }
    *slot = HSD_SListPrepend(*slot, lobj);
}

void HSD_LObjAddCurrentAll(_HSD_LObj *lobj)
{
    HSD_SList **slot;
    HSD_SList *node;

    for (; lobj != NULL; lobj = lobj->next) {
        if (lobj != NULL) {
            for (node = current_lights; node != NULL; node = node->next) {
                if (node->data == lobj) {
                    LObjRemoveCurrentLight(lobj);
                    break;
                }
            }
            if (lobj != NULL) {
                HSD_ObjRef(lobj);
            }
            LObjInsertCurrentLight(lobj);
        }
    }
}

static inline int LObjGetNbActive(void)
{
    return nb_active_lights;
}

static inline _HSD_LObj *LObjGetActiveLight(int index)
{
    if (index >= 0 && index < LOBJ_HW_LIGHT_COUNT) {
        return active_lights[index];
    }
    return NULL;
}

static inline void LObjSetupSpecularLight(_HSD_LObj *lobj, MtxPtr vmtx, GXLightID lightID)
{
    const f32 defaultShininess = 50.0f;
    f32 halfShininess;

    lobj->specularID = lightID;
    if (lightID != GX_LIGHT_NULL) {
        GXInitLightColor(&lobj->specularObj, lobj->color);
        lobj->shininess = defaultShininess;
        halfShininess = lobj->shininess / 2.0f;
        GXInitLightAttn(&lobj->specularObj, 0.0f, 0.0f, 1.0f,
                        halfShininess, 0.0f, 1.0f - halfShininess);
        switch ((lobj->flags & HSD_LOBJ_TYPE_MASK)) {
        case HSD_LOBJ_POINT:
        case HSD_LOBJ_SPOT:
            HSD_LObjGetPosition(lobj, &lobj->direction);
            PSMTXMultVec(vmtx, &lobj->direction, &lobj->direction);
            break;
        case HSD_LOBJ_INFINITE:
            LObjGetLightVectorSetup(lobj, &lobj->direction);
            PSMTXMultVecSR(vmtx, &lobj->direction, &lobj->direction);
            PSVECNormalize(&lobj->direction, &lobj->direction);
            break;
        default:
            HSD_ASSERTLINE(704, 0);
        }
        lobj->flags |= HSD_LOBJ_SPECULAR_DIRTY;
        lightmask_specular |= lightID;
    }
}

static inline void LObjInitLightColor(_HSD_LObj *lobj, GXColor color)
{
    GXInitLightColor(&lobj->lightObj, color);
}

static inline GXLightID LObjLightIDByIndex(int lightIndex)
{
    GXLightID lightID;
    switch (lightIndex) {
    case 0: lightID = GX_LIGHT0; break;
    case 1: lightID = GX_LIGHT1; break;
    case 2: lightID = GX_LIGHT2; break;
    case 3: lightID = GX_LIGHT3; break;
    case 4: lightID = GX_LIGHT4; break;
    case 5: lightID = GX_LIGHT5; break;
    case 6: lightID = GX_LIGHT6; break;
    case 7: lightID = GX_LIGHT7; break;
    case LOBJ_AMBIENT_INDEX: lightID = GX_MAX_LIGHT; break;
    default: lightID = GX_LIGHT_NULL; break;
    }
    return lightID;
}

static inline void LObjAssignLight(_HSD_LObj *lobj, HSD_LObjType type,
                                   _HSD_LObj **ambientSlot)
{
    int lightIndex;

    if ((u32)type == HSD_LOBJ_AMBIENT) {
        lightIndex = LOBJ_AMBIENT_INDEX;
        if (*ambientSlot != NULL) {
            return;
        }
    } else {
        lightIndex = nb_active_lights;
        nb_active_lights++;
    }
    active_lights[lightIndex] = lobj;
    lobj->lightID = LObjLightIDByIndex(lightIndex);
}

void HSD_LObjSetupInit(_HSD_CObj *camera)
{
    HSD_LObjType type;
    _HSD_LObj **lights;
    MtxPtr vmtx;
    int nb;
    int nbLights;
    int i;
    int j;
    _HSD_LObj *lobj;
    u32 kindFlags;
    int k;
    HSD_SList *list;
    GXDistAttnFn distanceFunc;
    GXSpotFn spotFunc;
    GXLightID lightID;

    lights = active_lights;
    lightmask_diffuse = 0;
    nb = 0;
    for (i = 0; i < LOBJ_ACTIVE_LIGHT_COUNT; i++) {
        lights[i] = NULL;
    }
    lightmask_specular = 0;
    lightmask_attnfunc = 0;
    lightmask_alpha = 0;
    nb_active_lights = 0;
    vmtx = camera->viewMtx;
    for (list = current_lights; nb < LOBJ_HW_LIGHT_COUNT && list != NULL; list = list->next) {
        lobj = (_HSD_LObj *)list->data;
        if (lobj == NULL || (lobj->flags & HSD_LOBJ_NO_SETUP)) {
            continue;
        }
        type = (HSD_LObjType)(lobj->flags & HSD_LOBJ_TYPE_MASK);
        kindFlags = lobj->flags & (HSD_LOBJ_DIFFUSE | HSD_LOBJ_SPECULAR | HSD_LOBJ_ALPHA);
        if (kindFlags == 0) {
            continue;
        }

        LObjAssignLight(lobj, type, &lights[LOBJ_AMBIENT_INDEX]);
        nb = nb_active_lights;
        lobj->specularID = GX_LIGHT_NULL;

        switch (type) {
        case HSD_LOBJ_AMBIENT:
            continue;
        case HSD_LOBJ_INFINITE: {
            const f32 infiniteLightDistance = 1048576.0f;
            Vec position;
            HSD_LObjGetPosition(lobj, &position);
            position.x *= infiniteLightDistance;
            position.y *= infiniteLightDistance;
            position.z *= infiniteLightDistance;
            PSMTXMultVec(vmtx, &position, &position);
            if (lobj->flags & HSD_LOBJ_DIFFUSE) {
                GXInitLightPos(&lobj->lightObj, position.x, position.y, position.z);
                GXInitLightAttn(&lobj->lightObj, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
            }
            if (lobj->flags & HSD_LOBJ_SPECULAR) {
                GXInitLightPos(&lobj->specularObj, position.x, position.y, position.z);
            }
            break;
        }

        case HSD_LOBJ_POINT: {
            Vec position;
            f32 refDistance;
            f32 refBrightness;
            GXInitLightColor(&lobj->lightObj, lobj->color);
            lobj->currentColor = lobj->color;
            HSD_LObjGetPosition(lobj, &position);
            PSMTXMultVec(vmtx, &position, &position);
            GXInitLightPos(&lobj->lightObj, position.x, position.y, position.z);
            GXInitLightPos(&lobj->specularObj, position.x, position.y, position.z);
            if (lobj->flags & HSD_LOBJ_ATTN_ENABLED) {
                GXInitLightAttn(&lobj->lightObj, 1.0f, 0.0f, 0.0f,
                                lobj->attenuation.coef.k0, lobj->attenuation.coef.k1,
                                lobj->attenuation.coef.k2);
            } else {
                refDistance = lobj->attenuation.spot.dist.refDistance;
                refBrightness = lobj->attenuation.spot.dist.refBrightness;
                distanceFunc = lobj->attenuation.spot.dist.distFn;
                if (refDistance < __float_epsilon[0]) {
                    refDistance = __float_epsilon[0];
                }
                if (refBrightness < __float_epsilon[0]) {
                    refBrightness = __float_epsilon[0];
                }
                GXInitLightDistAttn(&lobj->lightObj, refDistance, refBrightness,
                                    distanceFunc);
                GXInitLightSpot(&lobj->lightObj, 0.0f, GX_SP_OFF);
                GXInitLightDistAttn(&lobj->specularObj, refDistance, refBrightness,
                                    distanceFunc);
            }
            break;
        }

        case HSD_LOBJ_SPOT: {
            Vec direction;
            Vec position;
            f32 cutoff;
            f32 refDistance;
            f32 refBrightness;
            HSD_LObjGetPosition(lobj, &position);
            PSMTXMultVec(vmtx, &position, &position);
            LObjGetLightVectorSetup(lobj, &direction);
            PSMTXMultVecSR(vmtx, &direction, &direction);
            PSVECNormalize(&direction, &direction);
            GXInitLightPos(&lobj->lightObj, position.x, position.y, position.z);
            GXInitLightPos(&lobj->specularObj, position.x, position.y, position.z);
            GXInitLightDir(&lobj->lightObj, direction.x, direction.y, direction.z);
            if (lobj->flags & HSD_LOBJ_ATTN_ENABLED) {
                GXInitLightAttn(&lobj->lightObj,
                                lobj->attenuation.coef.a0, lobj->attenuation.coef.a1,
                                lobj->attenuation.coef.a2, lobj->attenuation.coef.k0,
                                lobj->attenuation.coef.k1, lobj->attenuation.coef.k2);
            } else {
                refDistance = lobj->attenuation.spot.dist.refDistance;
                refBrightness = lobj->attenuation.spot.dist.refBrightness;
                cutoff = lobj->attenuation.spot.cutoff;
                spotFunc = lobj->attenuation.spot.spotFn;
                distanceFunc = lobj->attenuation.spot.dist.distFn;
                if (refDistance < __float_epsilon[0]) {
                    refDistance = __float_epsilon[0];
                }
                if (refBrightness < __float_epsilon[0]) {
                    refBrightness = __float_epsilon[0];
                }
                GXInitLightDistAttn(&lobj->lightObj, refDistance, refBrightness,
                                    distanceFunc);
                GXInitLightDistAttn(&lobj->specularObj, refDistance, refBrightness,
                                    distanceFunc);
                GXInitLightSpot(&lobj->lightObj, cutoff, spotFunc);
            }
            break;
        }
        }

        if (kindFlags & (HSD_LOBJ_DIFFUSE | HSD_LOBJ_ALPHA)) {
            GXInitLightColor(&lobj->lightObj, lobj->color);
            lobj->currentColor = lobj->color;
            lobj->flags |= HSD_LOBJ_DIFFUSE_DIRTY;
            switch ((lobj->flags & HSD_LOBJ_TYPE_MASK)) {
            case HSD_LOBJ_INFINITE:
                break;
            case HSD_LOBJ_POINT:
            case HSD_LOBJ_SPOT:
                lightmask_attnfunc |= lobj->lightID;
                break;
            default:
                HSD_ASSERTLINE(664, 0);
            }
            if (lobj->flags & HSD_LOBJ_DIFFUSE) {
                lightmask_diffuse |= lobj->lightID;
            }
            if (lobj->flags & HSD_LOBJ_ALPHA) {
                lightmask_alpha |= lobj->lightID;
            }
        } else if (kindFlags & HSD_LOBJ_SPECULAR) {
            LObjSetupSpecularLight(lobj, vmtx, lobj->lightID);
        }
    }

    if (lights[LOBJ_AMBIENT_INDEX] == NULL) {
        _HSD_LObj **ambientSlot = &lights[LOBJ_AMBIENT_INDEX];
        for (; list != NULL; list = list->next) {
            lobj = (_HSD_LObj *)list->data;
            if (lobj != NULL && !(lobj->flags & HSD_LOBJ_NO_SETUP) &&
                (lobj->flags & HSD_LOBJ_TYPE_MASK) == HSD_LOBJ_AMBIENT &&
                (lobj->flags & (HSD_LOBJ_DIFFUSE | HSD_LOBJ_ALPHA))) {
                type = (HSD_LObjType)(lobj->flags & HSD_LOBJ_TYPE_MASK);
                LObjAssignLight(lobj, type, ambientSlot);
                break;
            }
        }
    }

    nbLights = LObjGetNbActive();
    for (k = 0; nb < LOBJ_HW_LIGHT_COUNT && k < nbLights; k++) {
        lobj = LObjGetActiveLight(k);
        if (lobj == NULL) {
            continue;
        }
        if (!(lobj->flags & HSD_LOBJ_SPECULAR)) {
            continue;
        }
        if (lobj->flags & (HSD_LOBJ_DIFFUSE | HSD_LOBJ_ALPHA)) {
            int lightIndex = nb++;
            lightID = LObjLightIDByIndex(lightIndex);
            LObjSetupSpecularLight(lobj, vmtx, lightID);
        }
    }

    for (j = 0; j < nbLights; j++) {
        lobj = LObjGetActiveLight(j);
        if (lobj != NULL) {
            GXColor color = lobj->color;
            f32 shininess = lobj->shininess;
            if ((lobj->flags & HSD_LOBJ_NO_SETUP) == 0 &&
                (lobj->flags & HSD_LOBJ_TYPE_MASK) != HSD_LOBJ_AMBIENT) {
                if ((lobj->flags & (HSD_LOBJ_DIFFUSE | HSD_LOBJ_ALPHA)) != 0) {
                    if (lobj->currentColor.r != color.r ||
                        lobj->currentColor.g != color.g ||
                        lobj->currentColor.b != color.b ||
                        lobj->currentColor.a != color.a) {
                        LObjInitLightColor(lobj, color);
                        lobj->currentColor = color;
                        lobj->flags |= HSD_LOBJ_DIFFUSE_DIRTY;
                    }
                    if (lobj->flags & HSD_LOBJ_DIFFUSE_DIRTY) {
                        GXLoadLightObjImm(&lobj->lightObj, lobj->lightID);
                        lobj->flags &= ~HSD_LOBJ_DIFFUSE_DIRTY;
                    }
                }
                if (lobj->specularID != GX_LIGHT_NULL) {
                    if (lobj->shininess != shininess) {
                        lobj->shininess = shininess;
                        GXInitLightAttn(&lobj->specularObj, 0.0f, 0.0f, 1.0f,
                                        shininess / 2.0f, 0.0f, 1.0f - shininess / 2.0f);
                        lobj->flags |= HSD_LOBJ_SPECULAR_DIRTY;
                    }
                    if (lobj->flags & HSD_LOBJ_SPECULAR_DIRTY) {
                        GXLoadLightObjImm(&lobj->specularObj, lobj->specularID);
                        lobj->flags &= ~HSD_LOBJ_SPECULAR_DIRTY;
                    }
                }
            }
        }
    }
}

static inline BOOL LObjNormalizePosition(Vec *position, Vec *viewVec)
{
    double ax;
    double ay;
    double az;

    ax = fabs(position->x);
    if (ax <= FLT_MIN) {
        ay = fabs(position->y);
        if (ay <= FLT_MIN) {
            az = fabs(position->z);
            if (az <= FLT_MIN) {
                return -1;
            }
        }
    }
    PSVECNormalize(position, viewVec);
    return 0;
}

static inline void LObjSetupSpecularDir(_HSD_LObj *lobj, Vec *position, Vec *viewVec, Vec *dir)
{
    Vec tmpVec;
    BOOL useDefault;

    switch (lobj->flags & HSD_LOBJ_TYPE_MASK) {
    case HSD_LOBJ_POINT:
    case HSD_LOBJ_SPOT:
        PSVECSubtract(position, &lobj->direction, &tmpVec);
        if (fabs(tmpVec.x) <= FLT_MIN && fabs(tmpVec.y) <= FLT_MIN &&
            fabs(tmpVec.z) <= FLT_MIN) {
            useDefault = -1;
        } else {
            PSVECNormalize(&tmpVec, &tmpVec);
            useDefault = 0;
        }
        if (!useDefault) {
            PSVECAdd(&tmpVec, viewVec, dir);
        } else {
            dir->x = 0.0f;
            dir->y = 0.0f;
            dir->z = 1.0f;
            return;
        }
        break;
    case HSD_LOBJ_INFINITE:
        PSVECAdd(&lobj->direction, viewVec, dir);
        break;
    default:
        HSD_ASSERTLINE(634, 0);
        break;
    }

    if (fabs(dir->x) <= FLT_MIN && fabs(dir->y) <= FLT_MIN &&
        fabs(dir->z) <= FLT_MIN) {
        useDefault = -1;
    } else {
        PSVECNormalize(dir, dir);
        useDefault = 0;
    }
    if (useDefault) {
        dir->x = 0.0f;
        dir->y = 0.0f;
        dir->z = 1.0f;
    }
}

void HSD_LObjSetupSpecularInit(Mtx mtx)
{
    Vec viewVec;
    Vec position;
    Vec dir;
    int nb;
    BOOL useDefault;
    _HSD_LObj *lobj;
    int i;

    position.x = mtx[0][3];
    position.y = mtx[1][3];
    position.z = mtx[2][3];
    useDefault = LObjNormalizePosition(&position, &viewVec);
    if (useDefault) {
        viewVec.x = 0.0f;
        viewVec.y = 0.0f;
        viewVec.z = -1.0f;
    }

    nb = LObjGetNbActive();
    for (i = 0; i < nb; i++) {
        lobj = LObjGetActiveLight(i);

        if (lobj->specularID == GX_LIGHT_NULL) {
            continue;
        }

        LObjSetupSpecularDir(lobj, &position, &viewVec, &dir);
        GXInitLightDir(&lobj->specularObj, dir.x, dir.y, dir.z);
        lobj->flags |= HSD_LOBJ_SPECULAR_DIRTY;
    }
}

void HSD_LObjSetup(_HSD_LObj *lobj, GXColor color, f32 shininess)
{
    u16 flags = lobj->flags;

    if ((flags & HSD_LOBJ_NO_SETUP) || !(flags & HSD_LOBJ_TYPE_MASK)) {
        return;
    }

    if (flags & (HSD_LOBJ_DIFFUSE | HSD_LOBJ_ALPHA)) {
        if (lobj->currentColor.r != color.r || lobj->currentColor.g != color.g ||
            lobj->currentColor.b != color.b || lobj->currentColor.a != color.a) {
            GXInitLightColor(&lobj->lightObj, color);
            lobj->currentColor = color;
            lobj->flags |= HSD_LOBJ_DIFFUSE_DIRTY;
        }
        if (lobj->flags & HSD_LOBJ_DIFFUSE_DIRTY) {
            GXLoadLightObjImm(&lobj->lightObj, lobj->lightID);
            lobj->flags &= ~HSD_LOBJ_DIFFUSE_DIRTY;
        }
    }

    if (lobj->specularID != GX_LIGHT_NULL) {
        if (lobj->shininess != shininess) {
            lobj->shininess = shininess;
            GXInitLightAttn(&lobj->specularObj, 0.0f, 0.0f, 1.0f,
                            shininess / 2.0f, 0.0f, 1.0f - shininess / 2.0f);
            lobj->flags |= HSD_LOBJ_SPECULAR_DIRTY;
        }
        if (lobj->flags & HSD_LOBJ_SPECULAR_DIRTY) {
            GXLoadLightObjImm(&lobj->specularObj, lobj->specularID);
            lobj->flags &= ~HSD_LOBJ_SPECULAR_DIRTY;
        }
    }
}

void HSD_LObjGetLightVector(_HSD_LObj *lobj, Vec *out)
{
    Vec position;
    Vec interest;

    LObjGetLightVectorCore(lobj, &position, &interest, out);
}

static inline _HSD_WObj *LObjGetPositionWObj(_HSD_LObj *lobj)
{
    return lobj != NULL ? lobj->position : NULL;
}

static inline _HSD_WObj *LObjGetInterestWObj(_HSD_LObj *lobj)
{
    return lobj != NULL ? lobj->interest : NULL;
}

static inline void LObjReqAnim(_HSD_LObj *lobj, f32 frame)
{
    if (lobj != NULL) {
        HSD_AObjReqAnim(lobj->mAObj, frame);
        HSD_WObjReqAnim(LObjGetPositionWObj(lobj), frame);
        HSD_WObjReqAnim(LObjGetInterestWObj(lobj), frame);
    }
}

void HSD_LObjReqAnimAll(_HSD_LObj *lobj, f32 frame)
{
    _HSD_LObj *cur;

    if (lobj != NULL) {
        for (cur = lobj; cur != NULL; cur = cur->next) {
            LObjReqAnim(cur, frame);
        }
    }
}

void HSD_LObjReqAnim(_HSD_LObj *lobj, f32 frame)
{
    LObjReqAnim(lobj, frame);
}

static inline void LObjAnim(_HSD_LObj *lobj)
{
    if (lobj != NULL) {
        HSD_AObjInterpretAnim(lobj->mAObj, lobj,
                              ((_HSD_LObjInfo *)lobj->classInfo)->update);
        HSD_WObjInterpretAnim(LObjGetPositionWObj(lobj));
        HSD_WObjInterpretAnim(LObjGetInterestWObj(lobj));
    }
}

void HSD_LObjAnimAll(_HSD_LObj *lobj)
{
    _HSD_LObj *cur;

    if (lobj != NULL) {
        for (cur = lobj; cur != NULL; cur = cur->next) {
            LObjAnim(cur);
        }
    }
}

void HSD_LObjAnim(_HSD_LObj *lobj)
{
    LObjAnim(lobj);
}

#define LOBJ_CLAMP_COLOR(v) \
    ((u8)((((v) <= 0.0f) ? 0.0f : (((v) >= 1.0f) ? 1.0f : (v))) * 255.0f))

void LObjUpdateFunc(void *object, u32 type, HSD_ObjData *value)
{
    _HSD_LObj *lobj = (_HSD_LObj *)object;

    if (lobj == NULL) {
        return;
    }
    switch (type) {
    case HSD_A_L_VISIBILITY:
        if (value->scalar >= 0.5) {
            lobj->flags &= ~HSD_LOBJ_NO_SETUP;
        } else {
            lobj->flags |= HSD_LOBJ_NO_SETUP;
        }
        break;
    case HSD_A_L_ATTN_A0:
    case HSD_A_L_SPOT_CUTOFF:
        if (lobj->flags & HSD_LOBJ_ATTN_ENABLED) {
            lobj->attenuation.coef.a0 = value->scalar;
        } else {
            lobj->attenuation.spot.cutoff = value->scalar;
        }
        break;
    case HSD_A_L_ATTN_A1:
    case HSD_A_L_REF_DISTANCE:
        if (lobj->flags & HSD_LOBJ_ATTN_ENABLED) {
            lobj->attenuation.coef.a1 = value->scalar;
        } else {
            lobj->attenuation.spot.dist.refDistance = value->scalar;
        }
        break;
    case HSD_A_L_ATTN_A2:
    case HSD_A_L_REF_BRIGHTNESS:
        if (lobj->flags & HSD_LOBJ_ATTN_ENABLED) {
            lobj->attenuation.coef.a2 = value->scalar;
        } else {
            lobj->attenuation.spot.dist.refBrightness = value->scalar;
        }
        break;
    case HSD_A_L_ATTN_K0:
        if (lobj->flags & HSD_LOBJ_ATTN_ENABLED) {
            lobj->attenuation.coef.k0 = value->scalar;
        }
        break;
    case HSD_A_L_ATTN_K1:
        if (lobj->flags & HSD_LOBJ_ATTN_ENABLED) {
            lobj->attenuation.coef.k1 = value->scalar;
        }
        break;
    case HSD_A_L_ATTN_K2:
        if (lobj->flags & HSD_LOBJ_ATTN_ENABLED) {
            lobj->attenuation.coef.k2 = value->scalar;
        }
        break;
    case HSD_A_L_COLOR_R:
        lobj->color.r = LOBJ_CLAMP_COLOR(value->scalar);
        break;
    case HSD_A_L_COLOR_G:
        lobj->color.g = LOBJ_CLAMP_COLOR(value->scalar);
        break;
    case HSD_A_L_COLOR_B:
        lobj->color.b = LOBJ_CLAMP_COLOR(value->scalar);
        break;
    case HSD_A_L_COLOR_A:
        lobj->color.a = LOBJ_CLAMP_COLOR(value->scalar);
        break;
    }
}

static inline void LObjRemoveAnim(_HSD_LObj *lobj)
{
    if (lobj != NULL) {
        HSD_AObjRemove(lobj->mAObj);
        lobj->mAObj = NULL;
        HSD_WObjRemoveAnim(LObjGetPositionWObj(lobj));
        HSD_WObjRemoveAnim(LObjGetInterestWObj(lobj));
    }
}

void HSD_LObjRemoveAnimAll(_HSD_LObj *lobj)
{
    _HSD_LObj *inner, *outer;

    if (lobj != NULL) {
        for (outer = lobj; outer != NULL; outer = outer->next) {
            if (outer != NULL) {
                for (inner = outer; inner != NULL; inner = inner->next) {
                    LObjRemoveAnim(inner);
                }
            }
        }
    }
}

_HSD_LObj *HSD_LObjGetActiveByIndex(int index)
{
    if (index >= 0 && index < LOBJ_HW_LIGHT_COUNT) {
        return active_lights[index];
    }
    return NULL;
}

_HSD_LObj *HSD_LObjGetActiveByID(GXLightID light_id)
{
    int index = LObjGetActiveIndex(light_id);

    if (index >= 0 && index < LOBJ_ACTIVE_LIGHT_COUNT) {
        return active_lights[index];
    }
    return NULL;
}

int HSD_LObjGetNbActive(void)
{
    return nb_active_lights;
}

u32 HSD_LObjGetLightMaskSpecular(void)
{
    return lightmask_specular;
}

u32 HSD_LObjGetLightMaskAlpha(void)
{
    return lightmask_alpha;
}

u32 HSD_LObjGetLightMaskAttnFunc(void)
{
    return lightmask_attnfunc;
}

u32 HSD_LObjGetLightMaskDiffuse(void)
{
    return lightmask_diffuse;
}

void HSD_LObjClearFlags(_HSD_LObj *lobj, u16 flags)
{
    if (lobj == NULL) {
        return;
    }
    lobj->flags &= ~flags;
}

void HSD_LObjSetFlags(_HSD_LObj *lobj, u16 flags)
{
    if (lobj == NULL) {
        return;
    }
    lobj->flags |= flags;
}

u16 HSD_LObjGetFlags(_HSD_LObj *lobj)
{
    if (lobj != NULL) {
        return lobj->flags;
    }
    return 0;
}
