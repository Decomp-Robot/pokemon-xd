#ifndef HSD_JOBJ_H
#define HSD_JOBJ_H

#include <types.h>

#include <dolphin/mtx.h>
#include <hsd/assert.h>
#include <hsd/class.h>
#include <hsd/fobj.h>
#include <hsd/forward.h>
#include <hsd/object.h>
#include <hsd/spline.h>

/* A scene joint whose rotation may hold Euler angles or a quaternion. */
struct _HSD_Joint {
    char *mClassName;
    u32 mJointFlags;
    _HSD_Joint *mChild;
    _HSD_Joint *mNext;
    void *mContents;
    Vec mRotate;
    Vec mScale;
    Vec mTranslate;
    MtxPtr mInverseBindMatrix;
    _HSD_RObjDesc *mRObj;
};

typedef enum {
    HSD_TRSP_OPA = 1,
    HSD_TRSP_XLU = 2,
    HSD_TRSP_TEXEDGE = 4
} HSD_TrspMask;

typedef enum HSD_JObjUpdateChannel {
    HSD_A_J_UNK0,
    HSD_A_J_ROTX,
    HSD_A_J_ROTY,
    HSD_A_J_ROTZ,
    HSD_A_J_PATH,
    HSD_A_J_TRAX,
    HSD_A_J_TRAY,
    HSD_A_J_TRAZ,
    HSD_A_J_SCAX,
    HSD_A_J_SCAY,
    HSD_A_J_SCAZ,
    HSD_A_J_NODE,
    HSD_A_J_BRANCH,
    HSD_A_J_UNK13,
    HSD_A_J_UNK14,
    HSD_A_J_UNK15,
    HSD_A_J_UNK16,
    HSD_A_J_UNK17,
    HSD_A_J_UNK18,
    HSD_A_J_UNK19,
    HSD_A_J_SETBYTE0,
    HSD_A_J_SETBYTE1,
    HSD_A_J_SETBYTE2,
    HSD_A_J_SETBYTE3,
    HSD_A_J_SETBYTE4,
    HSD_A_J_SETBYTE5,
    HSD_A_J_SETBYTE6,
    HSD_A_J_SETBYTE7,
    HSD_A_J_SETBYTE8,
    HSD_A_J_SETBYTE9,
    HSD_A_J_SETFLOAT0,
    HSD_A_J_SETFLOAT1,
    HSD_A_J_SETFLOAT2,
    HSD_A_J_SETFLOAT3,
    HSD_A_J_SETFLOAT4,
    HSD_A_J_SETFLOAT5,
    HSD_A_J_SETFLOAT6,
    HSD_A_J_SETFLOAT7,
    HSD_A_J_SETFLOAT8,
    HSD_A_J_SETFLOAT9,
    HSD_A_J_PTCL,
    HSD_A_J_SOUND,
    HSD_A_J_PTCL_TARGET,
    HSD_A_J_UNK43,
    HSD_A_J_UNK44,
    HSD_A_J_UNK45,
    HSD_A_J_UNK46,
    HSD_A_J_UNK47,
    HSD_A_J_UNK48,
    HSD_A_J_UNK49,
    HSD_A_J_MTX_COL0,
    HSD_A_J_MTX_COL1,
    HSD_A_J_MTX_COL2,
    HSD_A_J_MTX_COL3,
    HSD_A_J_MTX_DECOMPOSE,
    HSD_A_J_MTX_DECOMPOSE_ROT,
    HSD_A_J_MTX_DECOMPOSE_TRA,
    HSD_A_J_MTX_DECOMPOSE_SCA
} HSD_JObjUpdateChannel;

typedef struct _HSD_SPtcl {
    struct _HSD_SPtcl *next;
    u32 flags;
} _HSD_SPtcl;

#define HSD_SPTCL_CALLBACK_FLAGS_MASK 0x3FU
#define HSD_SPTCL_GENERATOR_INDEX_SHIFT 6
#define HSD_SPTCL_GENERATOR_INDEX_MASK 0xFFFFFFU
#define HSD_SPTCL_FLAG_PENDING 0x80000000U

typedef void (*HSD_JObjParticleCallback)(int type, int flags, int generatorIndex,
                                        _HSD_JObj *jobj);
typedef void (*HSD_JObjParticleTargetCallback)(_HSD_JObj *jobj, int id);

typedef int (*HSD_JObjLoadFunc)(_HSD_JObj *jobj, _HSD_Joint *desc,
                               _HSD_JObj *parent);

typedef struct _HSD_JObjInfo {
    _HSD_ClassInfo parent;
    HSD_JObjLoadFunc load;
    void (*makeMatrix)(_HSD_JObj *jobj);
    void (*makePositionMtx)(_HSD_JObj *jobj, MtxPtr mtx, MtxPtr positionMtx);
    void (*dispSub)(_HSD_JObj *jobj, MtxPtr mtx, MtxPtr positionMtx,
                    HSD_TrspMask trspmask, u32 renderMode);
    void (*releaseChild)(_HSD_JObj *jobj);
    HSD_AnimUpdate update;
} _HSD_JObjInfo;

struct _HSD_JObj {
    HSD_Obj object;
    _HSD_JObj *next;     // 0x08: next sibling in the joint list.
    _HSD_JObj *mParent;  // 0x0C: parent joint.
    _HSD_JObj *child;    // 0x10: first child joint.
    u32 flags;     // 0x14: transform flags (see the HSD_JOBJ_FLAG_* below).
    union {
        _HSD_DObj *mDrawable;
        HSD_Spline *spline;
        _HSD_SPtcl *particles;
    } u;
    f32 mRotate[4]; // 0x1C: Euler angles, later a quaternion.
    f32 mScale[3];  // 0x2C: joint scale.
    f32 mTrans[3];  // 0x38: joint translation.
    Mtx mtx;
    Vec *worldScale;
    MtxPtr envelopemtx;
    _HSD_AObj *mAObj;    // 0x7C: animation object driving the joint.
    _HSD_RObj *mRObj;
};

typedef enum _HSD_JObjBillboardType {
    HSD_JOBJ_BILLBOARD_NONE = 0,
    HSD_JOBJ_BILLBOARD_NORMAL = 0x00000200,
    HSD_JOBJ_BILLBOARD_V = 0x00000400,
    HSD_JOBJ_BILLBOARD_H = 0x00000600,
    HSD_JOBJ_BILLBOARD_R = 0x00000800
} HSD_JObjBillboardType;

#define HSD_JOBJ_FLAG_ENVELOPE_PARENT 0x00000001U
#define HSD_JOBJ_FLAG_ENVELOPE 0x00000002U
#define HSD_JOBJ_BILLBOARD_TYPE_MASK 0x00000E00U
#define HSD_JOBJ_FLAG_BILLBOARD_FROM_POSITION 0x00002000U
#define HSD_JOBJ_FLAG_SPECULAR_INIT 0x00010000U
#define HSD_JOBJ_TYPE_MASK 0x00600000
#define HSD_JOBJ_FLAG_USER_DEFINED_MTX 0x00800000
#define HSD_JOBJ_FLAG_MTX_DIRTY 0x00000040
#define JOBJ_USE_QUATERNION 0x00020000
#define HSD_JOBJ_STATE_EULER_QUAT JOBJ_USE_QUATERNION
#define HSD_JOBJ_FLAG_EULER_QUAT JOBJ_USE_QUATERNION
#define HSD_JOBJ_TRAVERSAL_BARRIER 0x00001000
#define HSD_JOBJ_FLAG_PARTICLE 0x00000020
#define HSD_JOBJ_FLAG_HIDDEN 0x00000010
#define HSD_JOBJ_FLAG_SPLINE 0x00004000
#define HSD_JOBJ_FLAG_MTX_INDEP_PARENT 0x01000000
#define HSD_JOBJ_FLAG_MTX_INDEP_SRT 0x02000000
#define HSD_JOBJ_TRSP_SHIFT 18
#define HSD_JOBJ_CHILD_TRSP_SHIFT 28
#define JOBJ_DRAWABLE(jobj) ((jobj)->flags & (HSD_JOBJ_FLAG_SPLINE | HSD_JOBJ_FLAG_PARTICLE) ? FALSE : TRUE)

static const u32 JOBJ_LIGHTING = 0x00000080U;

#ifdef __cplusplus
extern "C" {
#endif
extern _HSD_JObjInfo hsdJObj;

void HSD_JObjReqAnim(_HSD_JObj *joint, f32 frame);
void HSD_JObjWalkTree(_HSD_JObj *joint, void (*callback)(_HSD_JObj *, void **, int), void **arg);
void HSD_JObjUnref(_HSD_JObj *jobj);
void HSD_JObjUnrefThis(_HSD_JObj *jobj);

static inline void HSD_JObjRef(_HSD_JObj *jobj)
{
    if (jobj) {
        HSD_ObjRef(jobj);
    }
}

static inline void HSD_JObjRefThis(_HSD_JObj *jobj)
{
    if (jobj) {
        iref_INC(jobj);
    }
}

/* First child joint, or no joint if there is no parent to look it up on. */
static inline _HSD_JObj *HSD_JObjGetChild(_HSD_JObj *jobj)
{
    if (jobj == NULL) {
        return NULL;
    }
    return jobj->child;
}

/* Next sibling joint, or no joint if there is no joint to look it up on. */
static inline _HSD_JObj *HSD_JObjGetNext(_HSD_JObj *jobj)
{
    if (jobj == NULL) {
        return NULL;
    }
    return jobj->next;
}

_HSD_JObj *HSD_JObjLoadJoint(_HSD_Joint *joint);
_HSD_JObj *HSD_JObjAlloc(void);
_HSD_JObj *HSD_JObjRemove(_HSD_JObj *jobj);
void HSD_JObjAddChild(_HSD_JObj *jobj, _HSD_JObj *child);
void HSD_JObjAddNext(_HSD_JObj *jobj, _HSD_JObj *next);
u32 HSD_JObjGetFlags(_HSD_JObj *jobj);
void HSD_JObjAnim(_HSD_JObj *jobj);
void HSD_JObjClearFlags(_HSD_JObj *jobj, u32 flags);
void HSD_JObjSetFlags(_HSD_JObj *jobj, u32 flags);
void HSD_JObjSetMtxDirtySub(_HSD_JObj *jobj);
void HSD_JObjMakeMatrix(HSD_JObj *jobj);
void HSD_JObjSetupMatrixSub(_HSD_JObj *jobj);
void HSD_JObjMakePositionMtx(_HSD_JObj *jobj, MtxPtr mtx, MtxPtr positionMtx);
_HSD_JObj *HSD_JObjGetCurrent(void);
void HSD_JObjSetCurrent(_HSD_JObj *jobj);
MtxPtr _HSD_mkEnvelopeModelNodeMtx(_HSD_JObj *jobj, MtxPtr mtx);
void HSD_JObjSetSPtclCallback(HSD_JObjParticleCallback callback);
void HSD_JObjSetDPtclCallback(HSD_JObjParticleCallback callback);
void HSD_JObjSetPtclTargetCallback(HSD_JObjParticleTargetCallback callback);

/* Tests the dirty flag for an automatically computed transform. */
#line 603 "jobj.h"
static inline int HSD_JObjMtxIsDirty(_HSD_JObj *jobj)
{
    HSD_ASSERT(jobj);
    return !(jobj->flags & HSD_JOBJ_FLAG_USER_DEFINED_MTX) &&
           (jobj->flags & HSD_JOBJ_FLAG_MTX_DIRTY);
}

/* Marks an automatically updated joint transform for recomputation. */
static inline void HSD_JObjSetMtxDirty(_HSD_JObj *jobj)
{
    if (jobj == NULL) {
        return;
    }
    if (HSD_JObjMtxIsDirty(jobj)) {
        return;
    }
    HSD_JObjSetMtxDirtySub(jobj);
}

#line 746 "jobj.h"
static inline f32 HSD_JObjGetRotationX(_HSD_JObj *jobj)
{
    HSD_ASSERT(jobj);
    return jobj->mRotate[0];
}

#line 760 "jobj.h"
static inline f32 HSD_JObjGetRotationY(_HSD_JObj *jobj)
{
    HSD_ASSERT(jobj);
    return jobj->mRotate[1];
}

#line 774 "jobj.h"
static inline f32 HSD_JObjGetRotationZ(_HSD_JObj *jobj)
{
    HSD_ASSERT(jobj);
    return jobj->mRotate[2];
}

#line 897 "jobj.h"
static inline f32 HSD_JObjGetScaleX(_HSD_JObj *jobj)
{
    HSD_ASSERT(jobj);
    return jobj->mScale[0];
}

#line 909 "jobj.h"
static inline f32 HSD_JObjGetScaleY(_HSD_JObj *jobj)
{
    HSD_ASSERT(jobj);
    return jobj->mScale[1];
}

#line 921 "jobj.h"
static inline f32 HSD_JObjGetScaleZ(_HSD_JObj *jobj)
{
    HSD_ASSERT(jobj);
    return jobj->mScale[2];
}

#line 674 "jobj.h"
static inline void HSD_JObjSetRotationX(_HSD_JObj *jobj, f32 value)
{
    HSD_ASSERT(jobj);
    HSD_ASSERT(!(jobj->flags & JOBJ_USE_QUATERNION));
    jobj->mRotate[0] = value;
    if (!(jobj->flags & HSD_JOBJ_FLAG_MTX_INDEP_SRT)) HSD_JObjSetMtxDirty(jobj);
}

#line 694 "jobj.h"
static inline void HSD_JObjSetRotationY(_HSD_JObj *jobj, f32 value)
{
    HSD_ASSERT(jobj);
    HSD_ASSERT(!(jobj->flags & JOBJ_USE_QUATERNION));
    jobj->mRotate[1] = value;
    if (!(jobj->flags & HSD_JOBJ_FLAG_MTX_INDEP_SRT)) HSD_JObjSetMtxDirty(jobj);
}

#line 714 "jobj.h"
static inline void HSD_JObjSetRotationZ(_HSD_JObj *jobj, f32 value)
{
    HSD_ASSERT(jobj);
    HSD_ASSERT(!(jobj->flags & JOBJ_USE_QUATERNION));
    jobj->mRotate[2] = value;
    if (!(jobj->flags & HSD_JOBJ_FLAG_MTX_INDEP_SRT)) HSD_JObjSetMtxDirty(jobj);
}

inline void HSD_JObjAddTx(_HSD_JObj *jobj, f32 value)
{
    HSD_ASSERTLINE(1109, jobj);
    jobj->mTrans[0] += value;
    if (!(jobj->flags & HSD_JOBJ_FLAG_MTX_INDEP_SRT)) HSD_JObjSetMtxDirty(jobj);
}

inline void HSD_JObjAddTy(_HSD_JObj *jobj, f32 value)
{
    HSD_ASSERTLINE(1120, jobj);
    jobj->mTrans[1] += value;
    if (!(jobj->flags & HSD_JOBJ_FLAG_MTX_INDEP_SRT)) HSD_JObjSetMtxDirty(jobj);
}

inline void HSD_JObjAddTz(_HSD_JObj *jobj, f32 value)
{
    HSD_ASSERTLINE(1131, jobj);
    jobj->mTrans[2] += value;
    if (!(jobj->flags & HSD_JOBJ_FLAG_MTX_INDEP_SRT)) HSD_JObjSetMtxDirty(jobj);
}

static inline void HSD_JObjSetupMatrix(_HSD_JObj *jobj)
{
    if (!jobj || HSD_JObjMtxIsDirty(jobj) == 0) return;
    HSD_JObjSetupMatrixSub(jobj);
}

#line 1146 "jobj.h"
static inline void HSD_JObjGetMatrix(_HSD_JObj *jobj, Mtx matrix)
{
    HSD_ASSERT(jobj);
    HSD_JObjSetupMatrix(jobj);
    PSMTXCopy(jobj->mtx, matrix);
}

#line 1171 "jobj.h"
static inline void HSD_JObjSetMatrix(_HSD_JObj *jobj, Mtx mtx)
{
    HSD_ASSERT(jobj);
    HSD_ASSERT(mtx);
    PSMTXCopy(mtx, jobj->mtx);
    jobj->flags |= HSD_JOBJ_FLAG_USER_DEFINED_MTX |
                     HSD_JOBJ_FLAG_MTX_INDEP_PARENT |
                     HSD_JOBJ_FLAG_MTX_INDEP_SRT;
    HSD_JObjSetMtxDirty(jobj);
}

#line 1197 "jobj.h"
static inline void HSD_JObjClearMatrix(_HSD_JObj *jobj)
{
    HSD_ASSERT(jobj);
    jobj->flags &= ~(HSD_JOBJ_FLAG_USER_DEFINED_MTX |
                     HSD_JOBJ_FLAG_MTX_INDEP_PARENT |
                     HSD_JOBJ_FLAG_MTX_INDEP_SRT);
    HSD_JObjSetMtxDirty(jobj);
}

#line 847 "jobj.h"
static inline void HSD_JObjGetScale(_HSD_JObj *jobj, Vec *scale)
{
    HSD_ASSERT(jobj);
    HSD_ASSERT(scale);
    scale->x = jobj->mScale[0];
    scale->y = jobj->mScale[1];
    scale->z = jobj->mScale[2];
}
#line 788 "jobj.h"
static inline void HSD_JObjSetScale(_HSD_JObj *jobj, const Vec *scale)
{
    HSD_ASSERT(jobj);
    HSD_ASSERT(scale);
    jobj->mScale[0] = scale->x;
    jobj->mScale[1] = scale->y;
    jobj->mScale[2] = scale->z;
    if (jobj->flags & HSD_JOBJ_FLAG_MTX_INDEP_SRT) {
        return;
    }
    HSD_JObjSetMtxDirty(jobj);
}
#line 994 "jobj.h"
static inline void HSD_JObjGetTranslation(_HSD_JObj *jobj, Vec *translate)
{
    HSD_ASSERT(jobj);
    HSD_ASSERT(translate);
    translate->x = jobj->mTrans[0];
    translate->y = jobj->mTrans[1];
    translate->z = jobj->mTrans[2];
}
#line 935 "jobj.h"
static inline void HSD_JObjSetTranslation(_HSD_JObj *jobj, const Vec *translate)
{
    HSD_ASSERT(jobj);
    HSD_ASSERT(translate);
    jobj->mTrans[0] = translate->x;
    jobj->mTrans[1] = translate->y;
    jobj->mTrans[2] = translate->z;
    if (jobj->flags & HSD_JOBJ_FLAG_MTX_INDEP_SRT) {
        return;
    }
    HSD_JObjSetMtxDirty(jobj);
}
#line 731 "jobj.h"
static inline void HSD_JObjGetRotation(_HSD_JObj *jobj, Quaternion *rotate)
{
    HSD_ASSERT(jobj);
    HSD_ASSERT(rotate);
    rotate->x = jobj->mRotate[0];
    rotate->y = jobj->mRotate[1];
    rotate->z = jobj->mRotate[2];
    rotate->w = jobj->mRotate[3];
}
#line 654 "jobj.h"
static inline void HSD_JObjSetRotation(_HSD_JObj *jobj, const Quaternion *rotate)
{
    HSD_ASSERT(jobj);
    HSD_ASSERT(rotate);
    jobj->mRotate[0] = rotate->x;
    jobj->mRotate[1] = rotate->y;
    jobj->mRotate[2] = rotate->z;
    jobj->mRotate[3] = rotate->w;
    if (jobj->flags & HSD_JOBJ_FLAG_MTX_INDEP_SRT) {
        return;
    }
    HSD_JObjSetMtxDirty(jobj);
}

void HSD_JObjCountVertices(_HSD_JObj *joint, u32 *vertices, u32 *polygons);
void HSD_JObjDispAll(_HSD_JObj *joint, f32 (*viewMatrix)[4], u32 flags, u32 renderMode);

#ifdef __cplusplus
}
#endif

#endif
