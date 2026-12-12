#include <hsd/robj.h>
#include <hsd/aobj.h>
#include <hsd/assert.h>
#include <hsd/bytecode.h>
#include <hsd/debug.h>
#include <hsd/fobj.h>
#include <hsd/id.h>
#include <hsd/jobj.h>
#include <hsd/memory.h>
#include <hsd/mtx.h>
#include <hsd/object.h>
#include <hsd/util.h>
#include <dolphin/os.h>
#include <math.h>
#include <string.h>

HSD_ObjAllocData robj_alloc_data;
HSD_ObjAllocData rv_alloc_data;

enum _HSD_RvalueFlag {
    HSD_RVALUE_ROT_X = 1 << 0,
    HSD_RVALUE_ROT_Y = 1 << 1,
    HSD_RVALUE_ROT_Z = 1 << 2,
    HSD_RVALUE_ROT_W = 1 << 3,
    HSD_RVALUE_TRANS_X = 1 << 4,
    HSD_RVALUE_TRANS_Y = 1 << 5,
    HSD_RVALUE_TRANS_Z = 1 << 6,
    HSD_RVALUE_SCALE_X = 1 << 7,
    HSD_RVALUE_SCALE_Y = 1 << 8,
    HSD_RVALUE_SCALE_Z = 1 << 9,
    HSD_RVALUE_UNK10 = 1 << 10,
    HSD_RVALUE_UNK11 = 1 << 11,
    HSD_RVALUE_MTX_ROT_X = 1 << 16,
    HSD_RVALUE_MTX_ROT_Y = 1 << 17,
    HSD_RVALUE_MTX_ROT_Z = 1 << 18,
    HSD_RVALUE_MTX_TRANS_X = 1 << 20,
    HSD_RVALUE_MTX_TRANS_Y = 1 << 21,
    HSD_RVALUE_MTX_TRANS_Z = 1 << 22,
    HSD_RVALUE_MTX_SCALE_X = 1 << 23,
    HSD_RVALUE_MTX_SCALE_Y = 1 << 24,
    HSD_RVALUE_MTX_SCALE_Z = 1 << 25
};

static u32 arg_buf_size;
static f32 *arg_buf;

static const u32 HSD_EXP_NARGS_UNKNOWN = (u32)-1;
static const u32 HSD_EXP_DEFAULT_ARG_COUNT = 100;
static const f32 HSD_ROBJ_NORMALIZE_BIAS = 1e-10f;
static const f32 HSD_ROBJ_UP_TOLERANCE = 1e-10f;
static const f32 HSD_ROBJ_AXIS_MIN_LENGTH = 1e-10f;
static const int HSD_MTX_TRANSLATION_COLUMN = 3;

static HSD_Rvalue *loadRvalue(HSD_RvalueDesc *desc);
static void expLoadDesc(HSD_RObjExp *exp, HSD_ExpDesc *desc);
static void bcexpLoadDesc(HSD_RObjExp *exp, HSD_ByteCodeExpDesc *desc);
static void expEvaluate(HSD_RObjExp *exp, u32 channel, void *object, HSD_AnimUpdate func);
static void resolveLimits(HSD_RObj *robj, void *obj, HSD_AnimUpdate func);
static void resolveCnsOrientation(HSD_RObj *robj, void *obj, HSD_AnimUpdate func);
static void resolveCnsDirUp(HSD_RObj *robj, HSD_JObj *jobj, HSD_AnimUpdate func);
static void HSD_RvalueResolveRefsAll(HSD_Rvalue *rvalue, HSD_RvalueDesc *rdesc);
void RObjUpdateFunc(void *object, u32 type, HSD_ObjData *value);

static inline HSD_Rvalue *allocRvalue(void)
{
    HSD_Rvalue *rvalue;

    rvalue = HSD_ObjAlloc(&rv_alloc_data);
    HSD_ASSERTLINE(1157, rvalue);
    memset(rvalue, 0, sizeof(HSD_Rvalue));
    return rvalue;
}

static inline void applyCnsDirUp(Vec *dir, Vec *up, Vec *scale, HSD_JObj *jobj, HSD_AnimUpdate func)
{
    Vec side;
    HSD_ObjData value;

    if (jobj->worldScale != NULL) {
        *scale = *jobj->worldScale;
    }
    PSVECCrossProduct(dir, up, &side);
    PSVECScale(dir, dir,
               sqrtf(1.0f / (PSVECDotProduct(dir, dir) + HSD_ROBJ_NORMALIZE_BIAS)));
    PSVECScale(&side, &side,
               sqrtf(1.0f / (PSVECDotProduct(&side, &side) + HSD_ROBJ_NORMALIZE_BIAS)));
    PSVECCrossProduct(&side, dir, up);
    value.vector.x = dir->x * scale->x;
    value.vector.y = dir->y * scale->x;
    value.vector.z = dir->z * scale->x;
    func(jobj, HSD_A_J_MTX_COL0, &value);
    value.vector.x = up->x * scale->y;
    value.vector.y = up->y * scale->y;
    value.vector.z = up->z * scale->y;
    func(jobj, HSD_A_J_MTX_COL1, &value);
    value.vector.x = side.x * scale->z;
    value.vector.y = side.y * scale->z;
    value.vector.z = side.z * scale->z;
    func(jobj, HSD_A_J_MTX_COL2, &value);
    func(jobj, HSD_A_J_MTX_DECOMPOSE_ROT, NULL);
}

static inline void RObjAddAnim(HSD_RObj *robj, HSD_RObjAnim *anim)
{
    if (robj != NULL && anim != NULL) {
        if (robj->mAObj != NULL) {
            HSD_AObjRemove(robj->mAObj);
        }
        robj->mAObj = HSD_AObjLoadDesc(anim->mAObjDesc);
    }
}

static inline void RObjReqAnim(HSD_RObj *robj, f32 frame, u32 flags)
{
    if (robj != NULL && robj->mAObj != NULL && flags != 0) {
        HSD_AObjReqAnim(robj->mAObj, frame);
    }
}

static inline void RObjRemoveAnim(HSD_RObj *robj, u32 flags)
{
    if (robj != NULL && robj->mAObj != NULL && flags != 0) {
        HSD_AObjRemove(robj->mAObj);
        robj->mAObj = NULL;
    }
}

static inline void RObjAnim(HSD_RObj *robj)
{
    if (robj != NULL) {
        HSD_AObjInterpretAnim(robj->mAObj, robj, RObjUpdateFunc);
    }
}

void HSD_RObjInitAllocData(void)
{
    HSD_ObjAllocInit(&robj_alloc_data, sizeof(HSD_RObj), 4);
    HSD_ObjAllocInit(&rv_alloc_data, sizeof(HSD_Rvalue), 4);
}

HSD_ObjAllocData *HSD_RObjGetAllocData(void)
{
    return &robj_alloc_data;
}

HSD_ObjAllocData *HSD_RvalueObjGetAllocData(void)
{
    return &rv_alloc_data;
}

HSD_RObj *HSD_RObjGetByType(HSD_RObj *robj, HSD_RObjType type, u32 sub_type)
{
    HSD_RObj *rp;

    if (robj == NULL) {
        return NULL;
    }
    rp = robj;
    while (rp != NULL) {
        if ((rp->mFlags >> HSD_ROBJ_UPDATE_SHIFT) != 0 && (rp->mFlags & HSD_ROBJ_TYPE_MASK) == type &&
            (sub_type == HSD_ROBJ_ANY_SUBTYPE || sub_type == (rp->mFlags & HSD_ROBJ_SUBTYPE_MASK))) {
            return rp;
        }
        rp = rp->mNext;
    }
    return NULL;
}

void RObjUpdateFunc(void *object, u32 type, HSD_ObjData *value)
{
    HSD_RObj *robj = object;

    if (robj == NULL) {
        return;
    }
    switch (type) {
    case HSD_ROBJ_UPDATE_CHANNEL:
        if (value->scalar >= 0.5) {
            robj->mFlags |= HSD_ROBJ_UPDATE_FLAG;
        } else {
            robj->mFlags &= ~HSD_ROBJ_UPDATE_FLAG;
        }
        break;
    }
}

void HSD_RObjAnimAll(HSD_RObj *robj)
{
    HSD_RObj *rp;

    if (robj == NULL) {
        return;
    }
    rp = robj;
    while (rp != NULL) {
        RObjAnim(rp);
        rp = rp->mNext;
    }
}

void HSD_RObjRemoveAnimAllByFlags(HSD_RObj *robj, u32 flags)
{
    flags &= HSD_ROBJ_ANIM_MASK;
    if (robj == NULL) {
        return;
    }
    while (robj != NULL) {
        RObjRemoveAnim(robj, flags);
        robj = robj->mNext;
    }
}

void HSD_RObjRemoveAnimAll(HSD_RObj *robj)
{
    HSD_RObj *rp = robj;

    if (rp == NULL) {
        return;
    }
    while (rp != NULL) {
        RObjRemoveAnim(rp, HSD_ROBJ_ANIM_MASK);
        rp = rp->mNext;
    }
}

void HSD_RObjReqAnimAllByFlags(HSD_RObj *robj, u32 flags, f32 frame)
{
    flags &= HSD_ROBJ_ANIM_MASK;
    if (robj == NULL) {
        return;
    }
    while (robj != NULL) {
        RObjReqAnim(robj, frame, flags);
        robj = robj->mNext;
    }
}

void HSD_RObjReqAnimAll(HSD_RObj *robj, f32 frame)
{
    HSD_RObj *rp = robj;

    if (rp == NULL) {
        return;
    }
    while (rp != NULL) {
        RObjReqAnim(rp, frame, HSD_ROBJ_ANIM_MASK);
        rp = rp->mNext;
    }
}

void HSD_RObjAddAnimAll(HSD_RObj *robj, HSD_RObjAnim *anim)
{
    HSD_RObj *rp;
    HSD_RObjAnim *ap;

    if (robj == NULL || anim == NULL) {
        return;
    }
    rp = robj;
    ap = anim;
    while (rp != NULL && ap != NULL) {
        RObjAddAnim(rp, ap);
        rp = rp->mNext;
        ap = ap->mNext;
    }
}

s32 HSD_RObjGetGlobalPosition(HSD_RObj *robj, HSD_RObjJObjSubtype subtype, Vec *position)
{
    Vec pos = {0.0f, 0.0f, 0.0f};
    HSD_RObj *rp;
    s32 count;

    count = 0;
    if (robj == NULL) {
        return 0;
    }
    for (rp = robj; rp != NULL; rp = rp->mNext) {
        if (HSD_RObjIsType(rp, HSD_ROBJ_TYPE_JOBJ) &&
            (rp->mFlags & HSD_ROBJ_UPDATE_FLAG) != 0 &&
            subtype == HSD_RObjGetSubtype(rp)) {
            HSD_ASSERTLINE(498, rp->u.jobj);
            HSD_JObjSetupMatrix(rp->u.jobj);
            pos.x += rp->u.jobj->mtx[0][HSD_MTX_TRANSLATION_COLUMN];
            pos.y += rp->u.jobj->mtx[1][HSD_MTX_TRANSLATION_COLUMN];
            pos.z += rp->u.jobj->mtx[2][HSD_MTX_TRANSLATION_COLUMN];
            count++;
        }
    }
    if (count != 0) {
        f32 scale;

        scale = 1.0f / (f32)count;
        position->x = scale * pos.x;
        position->y = scale * pos.y;
        position->z = scale * pos.z;
    }
    return count;
}

static void resolveCnsDirUp(HSD_RObj *robj, HSD_JObj *jobj, HSD_AnimUpdate func)
{
    Vec scale = {1.0f, 1.0f, 1.0f};
    Vec up = {0.0f, 1.0f, 0.0f};
    Vec dir;
    Vec jpos;
    s32 count;

    count = HSD_RObjGetGlobalPosition(robj, HSD_ROBJ_JOBJ_DIRECTION, &dir);
    if (count == 0) {
        return;
    }
    jpos.x = jobj->mtx[0][HSD_MTX_TRANSLATION_COLUMN];
    jpos.y = jobj->mtx[1][HSD_MTX_TRANSLATION_COLUMN];
    jpos.z = jobj->mtx[2][HSD_MTX_TRANSLATION_COLUMN];
    PSVECSubtract(&dir, &jpos, &dir);
    count = HSD_RObjGetGlobalPosition(robj, HSD_ROBJ_JOBJ_UP, &up);
    if (count != 0) {
        PSVECSubtract(&up, &jpos, &up);
    } else if (fabs(1.0f - PSVECDotProduct(&dir, &up)) < HSD_ROBJ_UP_TOLERANCE) {
        up.x = 0.0f;
        up.y = 0.0f;
        up.z = 1.0f;
    }
    applyCnsDirUp(&dir, &up, &scale, jobj, func);
}

static void resolveCnsOrientation(HSD_RObj *robj, void *obj, HSD_AnimUpdate func)
{
    HSD_RObj *rp;
    Mtx matrix;
    const HSD_JObj *jobj;
    static HSD_JObjUpdateChannel type[] = {
        HSD_A_J_MTX_COL0, HSD_A_J_MTX_COL1, HSD_A_J_MTX_COL2
    };
    s32 i;

    HSD_ASSERTLINE(630, obj);
    jobj = obj;
    rp = HSD_RObjGetByType(robj, HSD_ROBJ_TYPE_JOBJ, HSD_ROBJ_JOBJ_ORIENTATION);
    if (rp == NULL) {
        return;
    }
    HSD_JObjGetMatrix(rp->u.jobj, matrix);
    for (i = 0; i < (s32)(sizeof(type) / sizeof(type[0])); i++) {
        HSD_ObjData value;
        f32 scale;

        value.vector.x = matrix[0][i];
        value.vector.y = matrix[1][i];
        value.vector.z = matrix[2][i];
        scale = PSVECMag(&value.vector);
        if (scale > HSD_ROBJ_AXIS_MIN_LENGTH) {
            scale = 1.0f / scale;
        }
        scale *= sqrtf(jobj->mtx[1][i] * jobj->mtx[1][i] +
                       jobj->mtx[0][i] * jobj->mtx[0][i] +
                       jobj->mtx[2][i] * jobj->mtx[2][i]);
        value.vector.x *= scale;
        value.vector.y *= scale;
        value.vector.z *= scale;
        func(obj, type[i], &value);
    }
    func(obj, HSD_A_J_MTX_DECOMPOSE_ROT, NULL);
}

static void resolveLimits(HSD_RObj *robj, void *obj, HSD_AnimUpdate func)
{
    HSD_JObj *const jobj = obj;
    HSD_RObj *rp;
    BOOL updateMtx;
    HSD_RObjLimitSubtype subtype;

    updateMtx = FALSE;
    HSD_ASSERTLINE(670, jobj);
    for (rp = robj; rp != NULL; rp = rp->mNext) {
        if (HSD_RObjIsType(rp, HSD_ROBJ_TYPE_LIMIT)) {
            break;
        }
    }
    if (rp == NULL) {
        return;
    }
    for (rp = robj; rp != NULL; rp = rp->mNext) {
        if (!HSD_RObjIsType(rp, HSD_ROBJ_TYPE_LIMIT)) {
            continue;
        }
        subtype = rp->mFlags & HSD_ROBJ_SUBTYPE_MASK;
        switch (subtype) {
        case HSD_ROBJ_LIMIT_ROT_X_MIN:
            if (jobj->mRotate[0] < rp->u.value) {
                jobj->mRotate[0] = rp->u.value;
            }
            break;
        case HSD_ROBJ_LIMIT_ROT_X_MAX:
            if (jobj->mRotate[0] > rp->u.value) {
                jobj->mRotate[0] = rp->u.value;
            }
            break;
        case HSD_ROBJ_LIMIT_ROT_Y_MIN:
            if (jobj->mRotate[1] < rp->u.value) {
                jobj->mRotate[1] = rp->u.value;
            }
            break;
        case HSD_ROBJ_LIMIT_ROT_Y_MAX:
            if (jobj->mRotate[1] > rp->u.value) {
                jobj->mRotate[1] = rp->u.value;
            }
            break;
        case HSD_ROBJ_LIMIT_ROT_Z_MIN:
            if (jobj->mRotate[2] < rp->u.value) {
                jobj->mRotate[2] = rp->u.value;
            }
            break;
        case HSD_ROBJ_LIMIT_ROT_Z_MAX:
            if (jobj->mRotate[2] > rp->u.value) {
                jobj->mRotate[2] = rp->u.value;
            }
            break;
        case HSD_ROBJ_LIMIT_TRANS_X_MIN:
            if (jobj->mTrans[0] < rp->u.value) {
                jobj->mTrans[0] = rp->u.value;
            }
            break;
        case HSD_ROBJ_LIMIT_TRANS_X_MAX:
            if (jobj->mTrans[0] > rp->u.value) {
                jobj->mTrans[0] = rp->u.value;
            }
            break;
        case HSD_ROBJ_LIMIT_TRANS_Y_MIN:
            if (jobj->mTrans[1] < rp->u.value) {
                jobj->mTrans[1] = rp->u.value;
            }
            break;
        case HSD_ROBJ_LIMIT_TRANS_Y_MAX:
            if (jobj->mTrans[1] > rp->u.value) {
                jobj->mTrans[1] = rp->u.value;
            }
            break;
        case HSD_ROBJ_LIMIT_TRANS_Z_MIN:
            if (jobj->mTrans[2] < rp->u.value) {
                jobj->mTrans[2] = rp->u.value;
            }
            break;
        case HSD_ROBJ_LIMIT_TRANS_Z_MAX:
            if (jobj->mTrans[2] > rp->u.value) {
                jobj->mTrans[2] = rp->u.value;
            }
            break;
        default:
            continue;
        }
        updateMtx = TRUE;
    }
    if (updateMtx) {
        HSD_JObjMakeMatrix(jobj);
    }
}

void HSD_RObjUpdateAll(HSD_RObj *robj, HSD_JObj *jobj, HSD_AnimUpdate func)
{
    HSD_RObj *rp;
    HSD_ObjData value;
    s32 count;

    if (robj == NULL) {
        return;
    }
    count = HSD_RObjGetGlobalPosition(robj, HSD_ROBJ_JOBJ_POSITION, &value.vector);
    if (count != 0) {
        func(jobj, HSD_A_J_MTX_COL3, &value);
        func(jobj, HSD_A_J_MTX_DECOMPOSE_TRA, NULL);
    }
    resolveCnsDirUp(robj, jobj, func);
    resolveCnsOrientation(robj, jobj, func);
    resolveLimits(robj, jobj, func);
    for (rp = robj; rp != NULL; rp = rp->mNext) {
        if (HSD_RObjIsType(rp, HSD_ROBJ_TYPE_EXP) &&
            (rp->mFlags & HSD_ROBJ_UPDATE_FLAG) != 0) {
            expEvaluate(&rp->u.exp, rp->mFlags & HSD_ROBJ_SUBTYPE_MASK, jobj, func);
        }
    }
}

static inline void resolveRObjRefs(HSD_RObj *robj, HSD_RObjDesc *desc)
{
    if (robj != NULL && desc != NULL) {
        switch (robj->mFlags & HSD_ROBJ_TYPE_MASK) {
        case HSD_ROBJ_TYPE_JOBJ:
            HSD_JObjUnrefThis(robj->u.jobj);
            robj->u.jobj = HSD_IDGetDataFromTable(NULL, (u32)desc->u.joint, NULL);
            HSD_ASSERTLINE(816, robj->u.jobj);
            if (robj->u.jobj != NULL) {
                iref_INC(robj->u.jobj);
            }
            break;
        case HSD_ROBJ_TYPE_EXP:
            HSD_RvalueResolveRefsAll(robj->u.exp.rvalue, desc->u.exp->rvalue);
            break;
        default:
            break;
        }
    }
}

void HSD_RObjResolveRefsAll(HSD_RObj *robj, HSD_RObjDesc *desc)
{
    while (robj != NULL && desc != NULL) {
        resolveRObjRefs(robj, desc);
        robj = robj->mNext;
        desc = desc->mNext;
    }
}

static inline void dumpObjAlloc(HSD_ObjAllocData *data, const char *message)
{
}

HSD_RObj *HSD_RObjLoadDesc(HSD_RObjDesc *desc)
{
    HSD_RObj *robj;

    if (desc != NULL) {
        robj = HSD_RObjAlloc();
        robj->mNext = HSD_RObjLoadDesc(desc->mNext);
        robj->mFlags = desc->mFlags;
        switch (robj->mFlags & HSD_ROBJ_TYPE_MASK) {
        case HSD_ROBJ_TYPE_LIMIT: {
            HSD_RObjLimitSubtype subtype;

            subtype = robj->mFlags & HSD_ROBJ_SUBTYPE_MASK;
            switch (subtype) {
            case HSD_ROBJ_LIMIT_ROT_X_MIN:
            case HSD_ROBJ_LIMIT_ROT_X_MAX:
            case HSD_ROBJ_LIMIT_ROT_Y_MIN:
            case HSD_ROBJ_LIMIT_ROT_Y_MAX:
            case HSD_ROBJ_LIMIT_ROT_Z_MIN:
            case HSD_ROBJ_LIMIT_ROT_Z_MAX:
                robj->u.value = MTXDegToRad(desc->u.value);
                break;
            default:
                robj->u.value = desc->u.value;
                break;
            }
            break;
        }
        case HSD_ROBJ_TYPE_JOBJ:
            break;
        case HSD_ROBJ_TYPE_EXP:
            expLoadDesc(&robj->u.exp, desc->u.exp);
            break;
        case HSD_ROBJ_TYPE_BCEXP:
            bcexpLoadDesc(&robj->u.exp, desc->u.bcexp);
            robj->mFlags &= ~HSD_ROBJ_TYPE_MASK;
            break;
        case HSD_ROBJ_TYPE_IK_DATA:
            robj->u.ik.length = desc->u.ik->length;
            robj->u.ik.twist = desc->u.ik->twist;
            break;
        default:
            HSD_Panic(__FILE__, 893, "unexpected type of robj.\n");
            break;
        }
        return robj;
    }
    return NULL;
}

static inline void removeRvalue(HSD_Rvalue *rvalue)
{
    if (rvalue != NULL) {
        HSD_JObjUnrefThis(rvalue->jobj);
        HSD_ObjFree(&rv_alloc_data, rvalue);
    }
}

static inline void removeRvalues(HSD_Rvalue *rvalue)
{
    HSD_Rvalue *next;

    while (rvalue != NULL) {
        next = rvalue->mNext;
        removeRvalue(rvalue);
        rvalue = next;
    }
}

static inline void removeRObj(HSD_RObj *robj)
{
    if (robj != NULL) {
        switch (robj->mFlags & HSD_ROBJ_TYPE_MASK) {
        case HSD_ROBJ_TYPE_JOBJ:
            HSD_JObjUnrefThis(robj->u.jobj);
            break;
        case HSD_ROBJ_TYPE_EXP:
            removeRvalues(robj->u.exp.rvalue);
            break;
        default:
            break;
        }
        HSD_AObjRemove(robj->mAObj);
        HSD_ObjFree(&robj_alloc_data, robj);
    }
}

void HSD_RObjRemoveAll(HSD_RObj *robj)
{
    HSD_RObj *next;

    while (robj != NULL) {
        next = robj->mNext;
        removeRObj(robj);
        robj = next;
    }
}

HSD_RObj *HSD_RObjAlloc(void)
{
    HSD_RObj *new;

    new = HSD_ObjAlloc(&robj_alloc_data);
    dumpObjAlloc(&robj_alloc_data, "robj: alloc");
    HSD_ASSERTLINE(965, new);
    memset(new, 0, sizeof(HSD_RObj));
    return new;
}

void *HSD_SetExpArgBuffer(void *ptr, u32 nitems)
{
    void *old;

    old = arg_buf;
    HSD_ASSERTLINE(1021, (ptr && nitems) || !ptr);
    arg_buf = ptr;
    arg_buf_size = nitems;
    return old;
}

static void expEvaluate(HSD_RObjExp *exp, u32 channel, void *object, HSD_AnimUpdate func)
{
    s32 count;
    HSD_Rvalue *rvalue;
    f32 *arg;
    s32 mask;
    HSD_JObj *jobj;
    Vec scale;
    Quaternion rotation;
    HSD_ObjData result;

    if (exp->nargs == HSD_EXP_NARGS_UNKNOWN) {
        count = 0;
        for (rvalue = exp->rvalue; rvalue != NULL; rvalue = rvalue->mNext) {
            count += HSD_GetNbBits(rvalue->mFlags);
        }
        exp->nargs = count;
    }
    if (arg_buf == NULL) {
        if (arg_buf_size == 0) {
            arg_buf_size = HSD_EXP_DEFAULT_ARG_COUNT;
        }
        arg_buf = HSD_Alloc(arg_buf_size * sizeof(f32));
    }
    if (arg_buf_size < exp->nargs) {
        OSReport("Number of argment of expression exceeds the argument buffer\n"
                 "size. (requested num of arg %d, allocated %d)\n",
                 exp->nargs, arg_buf_size);
        HSD_Panic(__FILE__, 1051, "");
    }
    arg = arg_buf;
    for (rvalue = exp->rvalue; rvalue != NULL; rvalue = rvalue->mNext) {
        jobj = rvalue->jobj;
        HSD_ASSERTLINE(1060, jobj);
        HSD_JObjSetupMatrix(rvalue->jobj);
        for (mask = 1; mask != 0 && mask <= rvalue->mFlags; mask <<= 1) {
            switch (rvalue->mFlags & mask) {
            case HSD_RVALUE_ROT_X:
                *arg++ = MTXRadToDeg(jobj->mRotate[0]);
                break;
            case HSD_RVALUE_ROT_Y:
                *arg++ = MTXRadToDeg(jobj->mRotate[1]);
                break;
            case HSD_RVALUE_ROT_Z:
                *arg++ = MTXRadToDeg(jobj->mRotate[2]);
                break;
            case HSD_RVALUE_TRANS_X:
                *arg++ = jobj->mTrans[0];
                break;
            case HSD_RVALUE_TRANS_Y:
                *arg++ = jobj->mTrans[1];
                break;
            case HSD_RVALUE_TRANS_Z:
                *arg++ = jobj->mTrans[2];
                break;
            case HSD_RVALUE_SCALE_X:
                *arg++ = jobj->mScale[0];
                break;
            case HSD_RVALUE_SCALE_Y:
                *arg++ = jobj->mScale[1];
                break;
            case HSD_RVALUE_SCALE_Z:
                *arg++ = jobj->mScale[2];
                break;
            case HSD_RVALUE_MTX_ROT_X:
                HSD_MtxGetRotation(jobj->mtx, &rotation);
                *arg++ = MTXRadToDeg(rotation.x);
                break;
            case HSD_RVALUE_MTX_ROT_Y:
                HSD_MtxGetRotation(jobj->mtx, &rotation);
                *arg++ = MTXRadToDeg(rotation.y);
                break;
            case HSD_RVALUE_MTX_ROT_Z:
                HSD_MtxGetRotation(jobj->mtx, &rotation);
                *arg++ = MTXRadToDeg(rotation.z);
                break;
            case HSD_RVALUE_MTX_TRANS_X:
                *arg++ = jobj->mtx[0][HSD_MTX_TRANSLATION_COLUMN];
                break;
            case HSD_RVALUE_MTX_TRANS_Y:
                *arg++ = jobj->mtx[1][HSD_MTX_TRANSLATION_COLUMN];
                break;
            case HSD_RVALUE_MTX_TRANS_Z:
                *arg++ = jobj->mtx[2][HSD_MTX_TRANSLATION_COLUMN];
                break;
            case HSD_RVALUE_MTX_SCALE_X:
                HSD_MtxGetScale(jobj->mtx, &scale);
                *arg++ = scale.x;
                break;
            case HSD_RVALUE_MTX_SCALE_Y:
                HSD_MtxGetScale(jobj->mtx, &scale);
                *arg++ = scale.y;
                break;
            case HSD_RVALUE_MTX_SCALE_Z:
                HSD_MtxGetScale(jobj->mtx, &scale);
                *arg++ = scale.z;
                break;
            case HSD_RVALUE_ROT_W:
            case HSD_RVALUE_UNK10:
            case HSD_RVALUE_UNK11:
            default:
                break;
            }
        }
    }
    if (exp->bytecode != 0) {
        result.scalar = HSD_ByteCodeEval(exp->code.bytes, arg_buf, exp->nargs);
    } else {
        result.scalar = exp->code.function(arg_buf);
    }
    if (channel == HSD_A_J_ROTX || channel == HSD_A_J_ROTY || channel == HSD_A_J_ROTZ) {
        result.scalar = MTXDegToRad(result.scalar);
    }
    func(object, channel, &result);
}

static f32 dummy_func(f32 *args)
{
    return 0.0f;
}

static HSD_Rvalue *loadRvalue(HSD_RvalueDesc *desc)
{
    HSD_Rvalue *head;
    HSD_Rvalue **next;

    head = NULL;
    next = &head;
    if (desc == NULL) {
        return NULL;
    }
    while (desc->joint != NULL) {
        *next = allocRvalue();
        (*next)->mFlags = desc->flags;
        desc++;
        next = &(*next)->mNext;
    }
    return head;
}

static void expLoadDesc(HSD_RObjExp *exp, HSD_ExpDesc *desc)
{
    memset(exp, 0, sizeof(HSD_RObjExp));
    if (desc == NULL) {
        return;
    }
    if (desc->func != NULL) {
        exp->code.function = desc->func;
    } else {
        exp->code.function = dummy_func;
    }
    exp->rvalue = loadRvalue(desc->rvalue);
    exp->nargs = HSD_EXP_NARGS_UNKNOWN;
}

static void bcexpLoadDesc(HSD_RObjExp *exp, HSD_ByteCodeExpDesc *desc)
{
    memset(exp, 0, sizeof(HSD_RObjExp));
    if (desc == NULL) {
        return;
    }
    if (desc->bytecode != NULL) {
        exp->code.bytes = desc->bytecode;
    } else {
        exp->code.bytes = NULL;
    }
    exp->rvalue = loadRvalue(desc->rvalue);
    exp->nargs = HSD_EXP_NARGS_UNKNOWN;
    exp->bytecode = 1;
}

static void HSD_RvalueResolveRefs(HSD_Rvalue *rvalue, HSD_RvalueDesc *rdesc)
{
    if (rvalue != NULL && rdesc != NULL) {
        HSD_JObjUnrefThis(rvalue->jobj);
        rvalue->jobj = HSD_IDGetDataFromTable(NULL, (u32)rdesc->joint, NULL);
        HSD_ASSERTLINE(1266, rvalue->jobj);
        if (rvalue->jobj != NULL) {
            iref_INC(rvalue->jobj);
        }
    }
}

static void HSD_RvalueResolveRefsAll(HSD_Rvalue *rvalue, HSD_RvalueDesc *rdesc)
{
    if (rdesc == NULL) {
        return;
    }
    for (; rvalue != NULL && rdesc->joint != NULL; rvalue = rvalue->mNext, rdesc++) {
        HSD_RvalueResolveRefs(rvalue, rdesc);
    }
}

static void HSD_RObjSetConstraintObj(HSD_RObj *robj, void *object)
{
    if (robj != NULL) {
        if (robj->u.jobj != NULL) {
            HSD_JObjUnrefThis(robj->u.jobj);
            robj->u.jobj = NULL;
        }
        if (object != NULL &&
            hsdIsDescendantOf(HSD_OBJ(object)->class_info, &hsdJObj.parent)) {
            robj->u.jobj = object;
            iref_INC(object);
        } else {
            OSReport("constraint only support jobj target.\n");
        }
    }
}

void _HSD_RObjForgetMemory(void)
{
    if (_HSD_MemCheckOwn(arg_buf) != 0) {
        arg_buf = NULL;
        arg_buf_size = 0;
    }
}
