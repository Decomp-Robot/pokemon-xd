#include <GSmodel.h>
#include <GSmodelInternal.h>

#include <hsd/assert.h>
#include <hsd/dobj.h>
#include <hsd/jobj.h>
#include <hsd/list.h>
#include <hsd/mtx.h>
#include <hsd/pobj.h>

#include <libc/string.h>

static const int MODEL_PARSE_MATRIX_PALETTE_SIZE = 10;

static inline void modelParseLoadRigidMatrix(GSmtx *positionMtx,
                                             GSmtx *matrixPalette)
{
    _HSD_JObj *currentJoint;
    void *markedObject;
    HSD_PObjMtxMarkState markState;

    currentJoint = HSD_JObjGetCurrent();

    HSD_PObjGetMtxMark(HSD_POBJ_MTX_MARK_POSITION, &markedObject, &markState);

    if (markedObject != currentJoint || (u32)markState != HSD_POBJ_MTX_MARK_VALID) {
        HSD_PObjSetMtxMark(HSD_POBJ_MTX_MARK_POSITION, currentJoint,
                           HSD_POBJ_MTX_MARK_VALID);

        PSMTXCopy(positionMtx->m, matrixPalette[0].m);
    }
}

static inline void modelParseLoadSharedVtxMatrix(_HSD_PObj *pobj,
                                                 GSmtx *referenceMtx,
                                                 GSmtx *positionMtx,
                                                 GSmtx *matrixPalette)
{
    _HSD_JObj *currentJoint;
    void *markedObject;
    HSD_PObjMtxMarkState markState;

    bool reloadPosition = false;
    bool reloadJoint = false;

    currentJoint = HSD_JObjGetCurrent();

    HSD_PObjGetMtxMark(HSD_POBJ_MTX_MARK_POSITION, &markedObject, &markState);
    if (markedObject != currentJoint && (u32)markState != HSD_POBJ_MTX_MARK_VALID) {
        reloadPosition = true;
    }

    HSD_PObjSetMtxMark(HSD_POBJ_MTX_MARK_POSITION, currentJoint,
                       HSD_POBJ_MTX_MARK_VALID);

    HSD_PObjGetMtxMark(HSD_POBJ_MTX_MARK_JOINT, &markedObject, &markState);
    if (markedObject != pobj->u.jobj && (u32)markState != HSD_POBJ_MTX_MARK_VALID) {
        reloadJoint = true;
    }

    HSD_PObjSetMtxMark(HSD_POBJ_MTX_MARK_JOINT, pobj->u.jobj,
                       HSD_POBJ_MTX_MARK_VALID);

    if (reloadPosition || reloadJoint) {
        if (reloadPosition) {
            PSMTXCopy(positionMtx->m, matrixPalette[0].m);
        }

        if (reloadJoint) {
            GSmtx workMtx;

            HSD_JObjSetupMatrix(pobj->u.jobj);

            PSMTXConcat(referenceMtx->m, pobj->u.jobj->mtx, workMtx.m);

            PSMTXCopy(workMtx.m, matrixPalette[1].m);
        }
    }
}

void _modelParseLoadEnvelopeMatrix(_HSD_PObj *pobj,
                                   GSmtx *referenceMtx,
                                   GSmtx *positionMtx,
                                   GSmtx *matrixPalette)
{
    _HSD_JObj *currentJoint;
    HSD_SList *node;
    int slot;
    MtxPtr nodeMtx;
    GSmtx nodeMtxStorage;
    GSmtx blendMtx;
    GSmtx workMtx;

    currentJoint = HSD_JObjGetCurrent();

    HSD_PObjClearMtxMark(NULL, HSD_POBJ_MTX_MARK_INVALID);

    nodeMtx = _HSD_mkEnvelopeModelNodeMtx(currentJoint, nodeMtxStorage.m);

    for (slot = 0, node = pobj->u.envelope_list;
         slot < MODEL_PARSE_MATRIX_PALETTE_SIZE && node != NULL;
         node = node->next, slot++) {
        HSD_Envelope *envelope;
        MtxPtr skinMtx;

        envelope = static_cast<HSD_Envelope *>(node->data);

        HSD_ASSERT(envelope);
        if (envelope->weight >= 1.0f) {
            HSD_JObjSetupMatrix(envelope->jobj);
            if (nodeMtx != NULL) {
                PSMTXConcat(envelope->jobj->mtx, envelope->jobj->envelopemtx, blendMtx.m);
                skinMtx = blendMtx.m;
            } else {
                skinMtx = envelope->jobj->mtx;
            }
        } else {
            blendMtx.m[0][0] =
            blendMtx.m[0][1] =
            blendMtx.m[0][2] =
            blendMtx.m[0][3] =
            blendMtx.m[1][0] =
            blendMtx.m[1][1] =
            blendMtx.m[1][2] =
            blendMtx.m[1][3] =
            blendMtx.m[2][0] =
            blendMtx.m[2][1] =
            blendMtx.m[2][2] =
            blendMtx.m[2][3] = 0.0f;

            while (envelope != NULL) {
                _HSD_JObj *jp;
                HSD_ASSERT(envelope->jobj);
                jp = envelope->jobj;
                HSD_JObjSetupMatrix(jp);
                HSD_ASSERT(jp->mtx);
                HSD_ASSERT(jp->envelopemtx);
                PSMTXConcat(jp->mtx, jp->envelopemtx, workMtx.m);
                HSD_MtxScaledAdd(workMtx.m, blendMtx.m, blendMtx.m, envelope->weight);
                envelope = envelope->next;
            }
            skinMtx = blendMtx.m;
        }
        if (nodeMtx != NULL) {
            PSMTXConcat(skinMtx, nodeMtx, blendMtx.m);
        }
        PSMTXConcat(referenceMtx->m, skinMtx, workMtx.m);
        PSMTXCopy(workMtx.m, matrixPalette[slot].m);
    }
}

static inline void modelParsePObjDisp(_HSD_PObj *pobj, GSmtx *referenceMtx,
                                      GSmtx *positionMtx, bool buildMatrixPalette,
                                      GSmodelParseCb callback, void *userContext)
{
    static GSmtx mtxStack[MODEL_PARSE_MATRIX_PALETTE_SIZE];

    if (pobj->mFlags & HSD_POBJ_HIDDEN) {
        return;
    }
    if (buildMatrixPalette) {
        switch (pobj->mFlags & HSD_POBJ_TYPE_MASK) {
        case HSD_POBJ_SKIN:
            if (pobj->u.jobj == NULL) {
                modelParseLoadRigidMatrix(positionMtx, mtxStack);
            } else {
                modelParseLoadSharedVtxMatrix(pobj, referenceMtx, positionMtx, mtxStack);
            }
            break;
        case HSD_POBJ_SHAPE_ANIM:
            modelParseLoadRigidMatrix(positionMtx, mtxStack);
            break;
        case HSD_POBJ_ENVELOPE:
            _modelParseLoadEnvelopeMatrix(pobj, referenceMtx, positionMtx, mtxStack);
            break;
        }
    }
    if ((pobj->mFlags & HSD_POBJ_TYPE_MASK) == HSD_POBJ_SHAPE_ANIM) {
        callback(pobj, referenceMtx, positionMtx, NULL, userContext);
    } else if (callback != NULL) {
        if (buildMatrixPalette) {
            callback(pobj, referenceMtx, positionMtx, mtxStack, userContext);
        } else {
            callback(pobj, referenceMtx, positionMtx, NULL, userContext);
        }
    }
}

void _modelParseDObjDisp(_HSD_DObj *dobj, GSmtx *referenceMtx, GSmtx *positionMtx,
                         bool buildMatrixPalette, GSmodelParseCb callback, void *userContext)
{
    _HSD_PObj *pobj;

    for (pobj = dobj->mPrimitive; pobj != NULL; pobj = pobj->mNext) {
        modelParsePObjDisp(pobj, referenceMtx, positionMtx, buildMatrixPalette,
                           callback, userContext);
    }
}

void _modelParseJObjDispSub(_HSD_JObj *jobj, GSmtx *referenceMtx, GSmtx *positionMtx,
                            HSD_TrspMask passMask, bool buildMatrixPalette, GSmodelParseCb callback,
                            void *userContext)
{
    _HSD_DObj *dobj;
    u32 dobjMask;

    HSD_JObjSetCurrent(jobj);
    dobjMask = passMask << HSD_DOBJ_TRSP_SHIFT;
    HSD_PObjClearMtxMark(NULL, HSD_POBJ_MTX_MARK_NONE);

    for (dobj = jobj->u.mDrawable; dobj != NULL; dobj = dobj->mNext) {
        if (!(dobj->mFlags & HSD_DOBJ_HIDDEN) && (dobj->mFlags & dobjMask)) {
            HSD_DObjSetCurrent(dobj);
            _modelParseDObjDisp(dobj, referenceMtx, positionMtx, buildMatrixPalette,
                                callback, userContext);
        }
    }
    HSD_DObjSetCurrent(NULL);
    HSD_JObjSetCurrent(NULL);
}

void _modelParseJObjDispDObj(_HSD_JObj *jobj, GSmtx *referenceMtx, HSD_TrspMask passMask,
                             bool buildMatrixPalette, GSmodelParseCb callback, void *userContext)
{
    GSmtx positionMtx;
    u32 jointPasses;

    if (jobj->flags & HSD_JOBJ_FLAG_HIDDEN) {
        return;
    }
    jointPasses = jobj->flags & (passMask << HSD_JOBJ_TRSP_SHIFT);
    if (jointPasses == 0) {
        return;
    }
    HSD_JObjSetupMatrix(jobj);
    if (referenceMtx == NULL) {
        static GSmtx foo;

        memcpy(&foo, mtxIdent, sizeof(foo));
        referenceMtx = &foo;
    }
    HSD_JObjMakePositionMtx(jobj, referenceMtx->m, positionMtx.m);

    if (jointPasses & (HSD_TRSP_OPA << HSD_JOBJ_TRSP_SHIFT)) {
        _modelParseJObjDispSub(jobj, referenceMtx, &positionMtx, HSD_TRSP_OPA,
                              buildMatrixPalette, callback, userContext);
    }
    if (jointPasses & (HSD_TRSP_TEXEDGE << HSD_JOBJ_TRSP_SHIFT)) {
        _modelParseJObjDispSub(jobj, referenceMtx, &positionMtx, HSD_TRSP_TEXEDGE,
                              buildMatrixPalette, callback, userContext);
    }
    if (jointPasses & (HSD_TRSP_XLU << HSD_JOBJ_TRSP_SHIFT)) {
        _modelParseJObjDispSub(jobj, referenceMtx, &positionMtx, HSD_TRSP_XLU,
                              buildMatrixPalette, callback, userContext);
    }
}

void _modelParseJObjDisp(_HSD_JObj *jobj, GSmtx *referenceMtx, HSD_TrspMask passMask,
                         bool buildMatrixPalette, GSmodelParseCb callback, void *userContext)
{
    if (jobj != NULL && JOBJ_DRAWABLE(jobj)) {
        _modelParseJObjDispDObj(jobj, referenceMtx, passMask, buildMatrixPalette,
                                callback, userContext);
    }
}

void _modelParseSetupInstanceMtx(GSmtx *referenceMtx, _HSD_JObj *jobj, GSmtx *instanceMtx)
{
    HSD_JObjSetupMatrix(jobj);
    HSD_JObjSetupMatrix(jobj->child);

    PSMTXInverse(jobj->child->mtx, instanceMtx->m);
    PSMTXConcat(jobj->mtx, instanceMtx->m, instanceMtx->m);
    if (referenceMtx) {
        PSMTXConcat(referenceMtx->m, instanceMtx->m, instanceMtx->m);
    }
}

void _modelParseJObjDispAll(_HSD_JObj *jobj, GSmtx *referenceMtx, HSD_TrspMask passMask,
                            bool buildMatrixPalette, GSmodelParseCb callback, void *userContext)
{
    if (jobj == NULL) {
        return;
    }
    if (jobj->flags & HSD_JOBJ_TRAVERSAL_BARRIER) {
        if (jobj->flags & HSD_JOBJ_FLAG_HIDDEN) {
            return;
        }
        GSmtx instanceMtx;
        _modelParseSetupInstanceMtx(referenceMtx, jobj, &instanceMtx);
        _modelParseJObjDispAll(jobj->child, &instanceMtx, passMask,
                               buildMatrixPalette, callback, userContext);
        return;
    }
    if (jobj->flags & (passMask << HSD_JOBJ_TRSP_SHIFT)) {
        _modelParseJObjDisp(jobj, referenceMtx, passMask, buildMatrixPalette,
                            callback, userContext);
    }
    if (jobj->flags & (passMask << HSD_JOBJ_CHILD_TRSP_SHIFT)) {
        for (jobj = jobj->child; jobj != NULL; jobj = jobj->next) {
            _modelParseJObjDispAll(jobj, referenceMtx, passMask, buildMatrixPalette,
                                   callback, userContext);
        }
    }
}

void GSmodelParse(_GSmodel *model, bool buildMatrixPalette, GSmodelParseCb callback, void *userContext)
{
    _modelParseJObjDispAll(modelGetRenderJObj(model), NULL,
                          (HSD_TrspMask)(HSD_TRSP_OPA | HSD_TRSP_XLU | HSD_TRSP_TEXEDGE),
                          buildMatrixPalette, callback, userContext);
}
