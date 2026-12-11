#include <float.h>
#include <math.h>
#include <hsd/assert.h>
#include <hsd/cobj.h>
#include <hsd/debug.h>
#include <hsd/displayfunc.h>
#include <hsd/dobj.h>
#include <hsd/jobj.h>
#include <hsd/lobj.h>
#include <hsd/pobj.h>
#include <hsd/state.h>

void mkRBillBoardMtx(_HSD_JObj *jobj, MtxPtr srcMtx, MtxPtr dstMtx);
void mkBillBoardMtx(_HSD_JObj *jobj, MtxPtr srcMtx, MtxPtr dstMtx);
void mkHBillBoardMtx(_HSD_JObj *jobj, MtxPtr srcMtx, MtxPtr dstMtx);
void mkVBillBoardMtx(_HSD_JObj *jobj, MtxPtr srcMtx, MtxPtr dstMtx);

static HSD_JObjParticleCallback sptcl_callback;

static inline void crossWithZAxis(Vec *vec, Vec *cross)
{
    Vec axisZ = { 0.0f, 0.0f, 1.0f };

    PSVECCrossProduct(vec, &axisZ, cross);
}

void _HSD_DispForgetMemory(void)
{
}

void HSD_JObjSetSPtclCallback(HSD_JObjParticleCallback callback)
{
    sptcl_callback = callback;
}

void HSD_JObjDisp(_HSD_JObj *jobj, MtxPtr viewMtx, HSD_TrspMask trspmask,
                  u32 renderMode)
{
    Mtx positionMtx;
    u32 trsp;
    MtxPtr dispMtx;
    _HSD_SPtcl *ptcl;

    if (jobj == NULL) {
        return;
    }
    if (JOBJ_DRAWABLE(jobj)) {
        if (jobj->flags & HSD_JOBJ_FLAG_HIDDEN) {
            return;
        }
        trsp = jobj->flags & (trspmask << HSD_JOBJ_TRSP_SHIFT);
        if (trsp == 0) {
            return;
        }
        HSD_JObjSetupMatrix(jobj);
        dispMtx = viewMtx;
        if (dispMtx == NULL) {
            dispMtx = HSD_CObjGetCurrent()->viewMtx;
        }
        ((_HSD_JObjInfo *)jobj->object.class_info)->makePositionMtx(jobj, dispMtx,
                                                                      positionMtx);
        if (trsp & (HSD_TRSP_OPA << HSD_JOBJ_TRSP_SHIFT)) {
            ((_HSD_JObjInfo *)jobj->object.class_info)->dispSub(jobj, dispMtx,
                                                                 positionMtx,
                                                                 HSD_TRSP_OPA,
                                                                 renderMode);
        }
        if (trsp & (HSD_TRSP_TEXEDGE << HSD_JOBJ_TRSP_SHIFT)) {
            ((_HSD_JObjInfo *)jobj->object.class_info)->dispSub(jobj, dispMtx,
                                                                 positionMtx,
                                                                 HSD_TRSP_TEXEDGE,
                                                                 renderMode);
        }
        if (trsp & (HSD_TRSP_XLU << HSD_JOBJ_TRSP_SHIFT)) {
            ((_HSD_JObjInfo *)jobj->object.class_info)->dispSub(jobj, dispMtx,
                                                                 positionMtx,
                                                                 HSD_TRSP_XLU,
                                                                 renderMode);
        }
        return;
    }
    if (!(jobj->flags & HSD_JOBJ_FLAG_PARTICLE)) {
        return;
    }
    if (sptcl_callback == NULL) {
        return;
    }
    for (ptcl = jobj->u.particles; ptcl != NULL; ptcl = ptcl->next) {
        if (ptcl->flags & HSD_SPTCL_FLAG_PENDING) {
            sptcl_callback(0, ptcl->flags & HSD_SPTCL_CALLBACK_FLAGS_MASK,
                           (ptcl->flags >> HSD_SPTCL_GENERATOR_INDEX_SHIFT) &
                               HSD_SPTCL_GENERATOR_INDEX_MASK,
                           jobj);
        }
        ptcl->flags &= ~HSD_SPTCL_FLAG_PENDING;
    }
}

void HSD_JObjDispSub(_HSD_JObj *jobj, MtxPtr mtx, MtxPtr positionMtx,
                     HSD_TrspMask trspmask, u32 renderMode)
{
    _HSD_DObj *dobj;
    u32 dobjMask;

    HSD_JObjSetCurrent(jobj);
    dobjMask = trspmask << HSD_DOBJ_TRSP_SHIFT;
    if (!(renderMode & RENDER_SHADOW) && (jobj->flags & HSD_JOBJ_FLAG_SPECULAR_INIT)) {
        HSD_LObjSetupSpecularInit(positionMtx);
    }
    HSD_PObjClearMtxMark(NULL, HSD_POBJ_MTX_MARK_NONE);
    for (dobj = jobj->u.mDrawable; dobj != NULL; dobj = dobj->mNext) {
        if (dobj->mFlags & HSD_DOBJ_HIDDEN) {
            continue;
        }
        if (!(dobj->mFlags & dobjMask)) {
            continue;
        }
        HSD_DObjSetCurrent(dobj);
        ((_HSD_DObjInfo *)dobj->parent.class_info)->disp(dobj, mtx, positionMtx,
                                                           renderMode);
    }
    HSD_DObjSetCurrent(NULL);
    HSD_JObjSetCurrent(NULL);
}

static inline _HSD_JObj *findEnvelopeAncestor(_HSD_JObj *jobj)
{
    _HSD_JObj *ancestor = jobj;

    HSD_ASSERTLINE(325, jobj);
    while (ancestor != NULL) {
        if (ancestor->flags & (HSD_JOBJ_FLAG_ENVELOPE | HSD_JOBJ_FLAG_ENVELOPE_PARENT)) {
            return ancestor;
        }
        ancestor = ancestor->mParent;
    }
    return NULL;
}

MtxPtr _HSD_mkEnvelopeModelNodeMtx(_HSD_JObj *jobj, MtxPtr mtx)
{
    _HSD_JObj *x;
    Mtx workMtx;

    if (jobj->flags & HSD_JOBJ_FLAG_ENVELOPE) {
        return NULL;
    }
    x = findEnvelopeAncestor(jobj);
    HSD_ASSERTLINE(405, x);
    if (x == jobj) {
        PSMTXInverse(x->envelopemtx, mtx);
    } else if (x->flags & HSD_JOBJ_FLAG_ENVELOPE) {
        HSD_MtxInverseConcat(x->mtx, jobj->mtx, mtx);
    } else {
        PSMTXConcat(x->mtx, x->envelopemtx, workMtx);
        HSD_MtxInverseConcat(workMtx, jobj->mtx, mtx);
    }
    return mtx;
}

void HSD_JObjMakePositionMtx(_HSD_JObj *jobj, MtxPtr mtx, MtxPtr positionMtx)
{
    Mtx workMtx;

    if ((jobj->flags & HSD_JOBJ_BILLBOARD_TYPE_MASK) != HSD_JOBJ_BILLBOARD_NONE) {
        PSMTXConcat(mtx, jobj->mtx, workMtx);
        switch (jobj->flags & HSD_JOBJ_BILLBOARD_TYPE_MASK) {
        case HSD_JOBJ_BILLBOARD_NORMAL:
            mkBillBoardMtx(jobj, workMtx, positionMtx);
            break;
        case HSD_JOBJ_BILLBOARD_V:
            mkVBillBoardMtx(jobj, workMtx, positionMtx);
            break;
        case HSD_JOBJ_BILLBOARD_H:
            mkHBillBoardMtx(jobj, workMtx, positionMtx);
            break;
        case HSD_JOBJ_BILLBOARD_R:
            mkRBillBoardMtx(jobj, workMtx, positionMtx);
            break;
        default:
            HSD_Panic(__FILE__, 305, "unkown type of billboard.\n");
            break;
        }
        return;
    }
    PSMTXConcat(mtx, jobj->mtx, positionMtx);
}

static inline f32 columnLength(MtxPtr mtx, int col)
{
    return sqrtf(mtx[0][col] * mtx[0][col] + mtx[1][col] * mtx[1][col] +
                 mtx[2][col] * mtx[2][col]);
}

void mkRBillBoardMtx(_HSD_JObj *jobj, MtxPtr srcMtx, MtxPtr dstMtx)
{
    Mtx rotMtx;
    Mtx scaleMtx;
    f32 xScale;
    f32 yScale;
    f32 zScale;

    xScale = columnLength(srcMtx, 0);
    yScale = columnLength(srcMtx, 1);
    zScale = columnLength(srcMtx, 2);
    PSMTXScale(scaleMtx, xScale, yScale, zScale);
    PSMTXRotRad(rotMtx, 'z', jobj->mRotate[2]);
    rotMtx[0][3] = srcMtx[0][3];
    rotMtx[1][3] = srcMtx[1][3];
    rotMtx[2][3] = srcMtx[2][3];
    PSMTXConcat(rotMtx, scaleMtx, dstMtx);
}

void mkBillBoardMtx(_HSD_JObj *jobj, MtxPtr srcMtx, MtxPtr dstMtx)
{
    Vec cross;
    Vec vec;
    Vec axis;
    Vec trans;
    f32 xScale;
    f32 yScale;
    f32 zScale;
    f32 xMag;

    xScale = columnLength(srcMtx, 0);
    zScale = columnLength(srcMtx, 2);
    vec.x = srcMtx[0][1];
    vec.y = srcMtx[1][1];
    vec.z = srcMtx[2][1];
    yScale = PSVECMag(&vec);
    trans.x = srcMtx[0][3];
    trans.y = srcMtx[1][3];
    trans.z = srcMtx[2][3];
    if (jobj->flags & HSD_JOBJ_FLAG_BILLBOARD_FROM_POSITION) {
        PSVECScale(&trans, &axis, -1.0f / (PSVECMag(&trans) + __float_epsilon[0]));
    } else {
        axis.x = 0.0f;
        axis.y = 0.0f;
        axis.z = 1.0f;
    }
    PSVECScale(&vec, &vec, 1.0f / (yScale + __float_epsilon[0]));
    PSVECCrossProduct(&vec, &axis, &cross);
    xMag = PSVECMag(&cross);
    if (xMag >= __float_epsilon[0]) {
        xScale /= xMag;
        PSVECCrossProduct(&axis, &cross, &vec);
        yScale /= (PSVECMag(&vec) + __float_epsilon[0]);
    } else {
        vec.y = sqrtf(axis.x * axis.x + axis.z * axis.z) + __float_epsilon[0];
        vec.x = axis.x * (-axis.y / vec.y);
        vec.z = axis.z * (-axis.y / vec.y);
        PSVECCrossProduct(&vec, &axis, &cross);
        xScale /= (PSVECMag(&cross) + __float_epsilon[0]);
    }
    dstMtx[0][0] = xScale * cross.x;
    dstMtx[1][0] = xScale * cross.y;
    dstMtx[2][0] = xScale * cross.z;
    dstMtx[0][1] = yScale * vec.x;
    dstMtx[1][1] = yScale * vec.y;
    dstMtx[2][1] = yScale * vec.z;
    dstMtx[0][2] = zScale * axis.x;
    dstMtx[1][2] = zScale * axis.y;
    dstMtx[2][2] = zScale * axis.z;
    dstMtx[0][3] = trans.x;
    dstMtx[1][3] = trans.y;
    dstMtx[2][3] = trans.z;
}

void mkHBillBoardMtx(_HSD_JObj *jobj, MtxPtr srcMtx, MtxPtr dstMtx)
{
    Vec vec;
    Vec axis;
    Vec cross;
    Vec norm;
    f32 xTrans;
    f32 yTrans;
    f32 zTrans;
    f32 yScale;
    f32 zScale;
    f32 crossMag;

    xTrans = srcMtx[0][3];
    yTrans = srcMtx[1][3];
    zTrans = srcMtx[2][3];
    vec.x = srcMtx[0][0];
    vec.y = srcMtx[1][0];
    vec.z = srcMtx[2][0];
    PSVECScale(&vec, &norm, 1.0f / (PSVECMag(&vec) + __float_epsilon[0]));
    yScale = columnLength(srcMtx, 1);
    zScale = columnLength(srcMtx, 2);
    if (jobj->flags & HSD_JOBJ_FLAG_BILLBOARD_FROM_POSITION) {
        axis.y = sqrtf(xTrans * xTrans + zTrans * zTrans) + __float_epsilon[0];
        axis.x = xTrans * (-yTrans / axis.y);
        axis.z = zTrans * (-yTrans / axis.y);
        PSVECNormalize(&axis, &axis);
    } else {
        axis.x = 0.0f;
        axis.y = 1.0f;
        axis.z = 0.0f;
    }
    PSVECCrossProduct(&norm, &axis, &cross);
    crossMag = PSVECMag(&cross);
    if (!(crossMag < __float_epsilon[0])) {
        zScale /= crossMag;
        PSVECCrossProduct(&cross, &norm, &axis);
        yScale /= (PSVECMag(&axis) + __float_epsilon[0]);
        dstMtx[0][0] = vec.x;
        dstMtx[1][0] = vec.y;
        dstMtx[2][0] = vec.z;
        dstMtx[0][1] = yScale * axis.x;
        dstMtx[1][1] = yScale * axis.y;
        dstMtx[2][1] = yScale * axis.z;
        dstMtx[0][2] = zScale * cross.x;
        dstMtx[1][2] = zScale * cross.y;
        dstMtx[2][2] = zScale * cross.z;
        dstMtx[0][3] = xTrans;
        dstMtx[1][3] = yTrans;
        dstMtx[2][3] = zTrans;
    } else {
        PSMTXCopy(srcMtx, dstMtx);
    }
}

void mkVBillBoardMtx(_HSD_JObj *jobj, MtxPtr srcMtx, MtxPtr dstMtx)
{
    Vec trans;
    Vec cross;
    Vec vec;
    Vec axis;
    Vec norm;
    f32 xScale;
    f32 zScale;
    f32 crossMag;

    trans.x = srcMtx[0][3];
    trans.y = srcMtx[1][3];
    trans.z = srcMtx[2][3];
    vec.x = srcMtx[0][1];
    vec.y = srcMtx[1][1];
    vec.z = srcMtx[2][1];
    PSVECScale(&vec, &norm, 1.0f / (PSVECMag(&vec) + __float_epsilon[0]));
    xScale = columnLength(srcMtx, 0);
    zScale = columnLength(srcMtx, 2);
    if (jobj->flags & HSD_JOBJ_FLAG_BILLBOARD_FROM_POSITION) {
        PSVECScale(&trans, &axis, -1.0f / (PSVECMag(&trans) + __float_epsilon[0]));
        PSVECCrossProduct(&norm, &axis, &cross);
    } else {
        crossWithZAxis(&norm, &cross);
    }
    crossMag = PSVECMag(&cross);
    if (!(crossMag < __float_epsilon[0])) {
        xScale /= crossMag;
        PSVECCrossProduct(&cross, &norm, &axis);
        zScale /= (PSVECMag(&axis) + __float_epsilon[0]);
        dstMtx[0][0] = xScale * cross.x;
        dstMtx[1][0] = xScale * cross.y;
        dstMtx[2][0] = xScale * cross.z;
        dstMtx[0][1] = vec.x;
        dstMtx[1][1] = vec.y;
        dstMtx[2][1] = vec.z;
        dstMtx[0][2] = zScale * axis.x;
        dstMtx[1][2] = zScale * axis.y;
        dstMtx[2][2] = zScale * axis.z;
        dstMtx[0][3] = trans.x;
        dstMtx[1][3] = trans.y;
        dstMtx[2][3] = trans.z;
    } else {
        PSMTXCopy(srcMtx, dstMtx);
    }
}
