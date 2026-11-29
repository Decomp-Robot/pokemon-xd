#include <GSmodelInternal.h>
#include <GSlight.h>
#include <GSlog.h>
#include <GSprim.h>
#include <hsd/cobj.h>
#include <hsd/dobj.h>
#include <hsd/jobj.h>
#include <hsd/mobj.h>
#include <hsd/shadow.h>
#include <hsd/state.h>
#include <hsd/list.h>
#include <hsd/tobj.h>
#include <dolphin/mtx.h>
#include <math.h>
#include <libc/math.h>
#include <float.h>

#define MODEL_MATERIAL_FLAG_SHADOW 0x04000000UL

static const int MODEL_SHADOW_LAYER_PASS0_FIFO_SIZE = 0;
static const int MODEL_SHADOW_LAYER_PASS1_FIFO_SIZE = 262144;
static const int MODEL_SHADOW_LAYER_MATRIX_STACK_CAPACITY = 4;
static const int MODEL_SHADOW_RECEIVER_COUNT = 5;
static const int MODEL_SHADOW_RECEIVER_MAX_CASTERS = 16;
static const int MODEL_SHADOW_SURFACE_MAX = 8;

enum ModelShadowIntersectionResult {
    MODEL_SHADOW_INTERSECT_SUCCESS,
    MODEL_SHADOW_INTERSECT_PARALLEL,
    MODEL_SHADOW_INTERSECT_COPLANAR
};

typedef struct ModelShadowReceiver {
    _GSmodel *model;
    GSlight *light;
    _GSmodel *casters[MODEL_SHADOW_RECEIVER_MAX_CASTERS];
    u32 minSize;
    u32 maxSize;
    u8 active;
    u16 token;
    _HSD_Shadow *shadow;
} ModelShadowReceiver;

ModelShadowReceiver _modelShadowReceiveList[MODEL_SHADOW_RECEIVER_COUNT];

static u8 _modelShadowMarukageAlpha;

u32 _modelShadowXsize;
u32 _modelShadowYsize;
f32 _modelShadowCutoffDist;
f32 _modelShadowBoundExpansion;
u32 _modelShadowLayerUseCount;
u32 _modelShadowActiveCount;
GStexture *_modelShadowMarukageTex;
static u8 _modelShadowCameraHeightCheck;

f32 _modelShadowMarukageDist = 350.0f;
f32 _modelShadowOffDist = 400.0f;
GSgfxLayerID modelShadowLayerID = GSGFX_LAYER_INVALID;

bool _modelShadowAddAsNewReceiver(_GSmodel *surface, _GSmodel *model,
                                  GSlight *light, GSbound *bound);
ModelShadowReceiver *_modelShadowFindValidReceiveModel(_GSmodel *surface,
                                                       _GSmodel *model,
                                                       GSlight *light,
                                                       GSbound *bound);
BOOL _modelShadowGetLightToGroundIntersect(_GSmodel *model, GSvec *intersect);
void _modelShadowSetShadowFlag(_HSD_JObj *jobj, void **argp, int index);

static inline GSvec modelShadowScaleVector(const GSvec &vector, f32 scale)
{
    return vector * scale;
}

static inline bool modelShadowHasTexture(_HSD_Shadow *shadow)
{
    _HSD_ImageDesc *image;

    if (shadow == NULL) return false;
    if (shadow->mTObj == NULL) return false;
    image = shadow->mTObj->mImageDesc;
    if (image == NULL) return false;
    if (image->image_ptr == NULL) return false;
    return true;
}

static inline void modelShadowDebugVertex(Vec position, u8 r, u8 g, u8 b, u8 a)
{
    GXPosition3f32(position.x, position.y, position.z);
    GXColor4u8(r, g, b, a);
}

static inline void modelShadowGetCasterTop(_GSmodel *caster, GSvec *top)
{
    GSvec size;

    GSboundGetWorldPosition(&caster->mBound, top);
    GSboundGetSize(&caster->mBound, &size, true, true);
    top->y += 0.5f * size.y;
}

void modelShadowRenderDebug(void)
{
    u32 i;
    u32 j;
    _GSmodel *caster;
    GSgfxLayer *layer;
    GSvec lightPos;
    GSvec top;
    GSvec ground;

    layer = GSgfxLayerFindByID(GSGFX_LAYER_DEFAULT);
    GSprimSetup3DRender(layer);
    layer->blendMode(GSGFX_BLEND_NONE, GSGFX_BLEND_ONE, GSGFX_BLEND_ONE, true);
    layer->setRenderStateAndSelect(GSgfxVFGetPredef(GSGFX_VF_PREDEFINED_POSITION_COLOR));
    layer->zCompare(true, GSGFX_Z_COMPARE_LEQUAL);
    layer->alphaCompare(false, GSGFX_A_COMPARE_ALWAYS, 0, GSGFX_ALPHA_AND, GSGFX_A_COMPARE_ALWAYS, 0);
    layer->pixelMode(true, false, false);
    layer->mPrimitiveType = GSGFX_PRIM_LINES;
    layer->lineWidth(9, GX_TO_ZERO);

    for (i = 0; i < MODEL_SHADOW_RECEIVER_COUNT; i++) {
        if (_modelShadowReceiveList[i].model == NULL) continue;
        if (!(_modelShadowReceiveList[i].model->mFlags & MODEL_FLAG_RENDER_ENABLED)) continue;
        for (j = 0; j < MODEL_SHADOW_RECEIVER_MAX_CASTERS; j++) {
            caster = _modelShadowReceiveList[i].casters[j];
            if (caster == NULL) continue;
            if (!(caster->mFlags & MODEL_FLAG_RENDER_ENABLED)) continue;
            GSlightGetPosition(caster->mShadowLight, &lightPos);
            modelShadowGetCasterTop(caster, &top);
            _modelShadowGetLightToGroundIntersect(caster, &ground);

            layer->beginSurface(2);
            modelShadowDebugVertex(*(Vec *)&lightPos, 255, 0, 0, 255);
            modelShadowDebugVertex(*(Vec *)&top, 255, 0, 0, 255);
            layer->endSurface();

            layer->beginSurface(2);
            modelShadowDebugVertex(*(Vec *)&top, 0, 0, 255, 255);
            modelShadowDebugVertex(*(Vec *)&ground, 0, 0, 255, 255);
            layer->endSurface();
        }
    }
}

static inline void modelShadowPosition(Vec position)
{
    GSgfxFifo.f32 = position.x;
    GSgfxFifo.f32 = position.y;
    GSgfxFifo.f32 = position.z;
}
static inline void modelShadowColor(GSgfxColAu8 color)
{
    GSgfxFifo.u32 = *(u32 *)&color;
}
static inline void modelShadowTexCoord(f32 s, f32 t)
{
    GSgfxFifo.f32 = s;
    GSgfxFifo.f32 = t;
}

void modelShadowRenderMarukage(_GSmodel *model, GSgfxLayer *layer)
{
    GSvec size;
    Mtx rotation;
    GSvec min;
    GSvec max;
    GSgfxColAu8 color;
    f32 minHalfSize;
    s32 alpha;
    f32 groundY;

    GSboundGetSize(&model->mBound, &size, false, false);
    size.x *= 0.5f;
    size.z *= 0.5f;
    minHalfSize = size.x;
    if (size.z < minHalfSize) minHalfSize = size.z;

    PSMTXRotRad(rotation, 'Y', model->mRotation.y);
    PSMTXMultVec(rotation, (Vec *)&size, (Vec *)&size);
    size.x = size.x > 0.0f ? size.x : -size.x;
    size.z = size.z > 0.0f ? size.z : -size.z;
    if (size.x < minHalfSize) size.x = minHalfSize;
    if (size.z < minHalfSize) size.z = minHalfSize;

    GSboundGetWorldPosition(&model->mBound, &min);
    max = min;
    min.x = max.x - size.x;
    min.z = max.z - size.z;
    max.x += size.x;
    max.z += size.z;
    max.y = min.y = 0.2f + model->mPosition.y;

    alpha = _modelShadowMarukageAlpha;
    color.r = color.g = color.b = color.a = alpha - (alpha >> 2);

    GSprimSetup3DRender(layer);
    layer->blendMode(GSGFX_BLEND_SUBTRACT, GSGFX_BLEND_SRC_ALPHA, GSGFX_BLEND_INV_SRC_ALPHA, true);
    layer->setRenderStateAndSelect(GSgfxVFGetPredef(GSGFX_VF_PREDEFINED_POSITION_COLOR_TEXCOORD));
    layer->texSelect(0, _modelShadowMarukageTex);
    layer->zCompare(true, GSGFX_Z_COMPARE_LEQUAL);
    layer->alphaCompare(false, GSGFX_A_COMPARE_ALWAYS, 0, GSGFX_ALPHA_AND, GSGFX_A_COMPARE_ALWAYS, 0);
    layer->pixelMode(true, false, false);
    layer->mPrimitiveType = GS_GFX_PRIM_TRIANGLE_STRIP;
    layer->beginSurface(4);
    modelShadowPosition(*(Vec *)&min);
    modelShadowColor(color);
    modelShadowTexCoord(0.0f, 0.0f);
    GSgfxFifo.f32 = min.x;
    GSgfxFifo.f32 = groundY = min.y;
    GSgfxFifo.f32 = max.z;
    modelShadowColor(color);
    modelShadowTexCoord(0.0f, 1.0f);
    GSgfxFifo.f32 = max.x;
    GSgfxFifo.f32 = groundY;
    GSgfxFifo.f32 = min.z;
    modelShadowColor(color);
    modelShadowTexCoord(1.0f, 0.0f);
    modelShadowPosition(*(Vec *)&max);
    modelShadowColor(color);
    modelShadowTexCoord(1.0f, 1.0f);
    layer->endSurface();
}

void modelShadowRender(GSgfxLayer *layer)
{
    u32 i;

    for (i = 0; i < MODEL_SHADOW_RECEIVER_COUNT; i++) {
        if (_modelShadowReceiveList[i].model != NULL) {
            GSgfxTokenWaitForClearAndReset(&_modelShadowReceiveList[i].token);
            if (_modelShadowReceiveList[i].model != NULL) {
                GSgfxTokenWaitForClearAndReset(&_modelShadowReceiveList[i].model->mRenderToken);
            }
        }
    }

    if (_modelShadowActiveCount == 0) return;

    layer->clipMode(GSGFX_CLIP_ENABLED);
    layer->FlushState();
    HSD_StateInvalidate(-1);

    for (i = 0; i < MODEL_SHADOW_RECEIVER_COUNT; i++) {
        ModelShadowReceiver *receiver = &_modelShadowReceiveList[i];
        _HSD_ViewingRect rect;
        GSbound volume;
        GSvec center;
        GSvec eye;
        GSvec position;
        GSvec up;
        GSvec shadowSize;
        GSvec size;
        GSvec modelPosition;
        u32 j;
        _GSmodel *caster;
        u32 casterCount;
        f32 eyeDistance;
        HSD_SList *list;

        if (receiver->model == NULL) {
            if (modelShadowHasTexture(receiver->shadow)) {
                GSgfxRenderWaitForDrawComplete();
                HSD_ShadowFreeTexture(receiver->shadow);
            }
            receiver->active = FALSE;
            continue;
        }
        if (!(receiver->model->mFlags & MODEL_FLAG_RENDER_ENABLED)) continue;

        casterCount = 0;
        center.x = 0.0f;
        center.y = 0.0f;
        center.z = 0.0f;
        for (j = 0; j < MODEL_SHADOW_RECEIVER_MAX_CASTERS; j++) {
            caster = receiver->casters[j];
            if (caster != NULL && (caster->mFlags & MODEL_FLAG_RENDER_ENABLED)) {
                HSD_ShadowAddObject(receiver->shadow, modelGetRenderJObj(caster));
                GSboundGetWorldPosition(&caster->mBound, &position);
                PSVECAdd(&center, &position, &center);
                casterCount++;
            }
        }
        if (casterCount == 0) {
            receiver->active = FALSE;
            continue;
        }

        switch (receiver->light->mLObj->flags & HSD_LOBJ_TYPE_MASK) {
        case GSLIGHT_TYPE_INFINITE:
            HSD_CObjSetProjectionType(receiver->shadow->mCObj, HSD_COBJ_ORTHO);
            break;
        case GSLIGHT_TYPE_POINT:
        case GSLIGHT_TYPE_SPOT:
            HSD_CObjSetProjectionType(receiver->shadow->mCObj, HSD_COBJ_FRUSTUM);
            break;
        }

        if (casterCount != 0.0f) {
            PSVECScale(&center, &center, 1.0f / casterCount);
        }
        HSD_CObjSetInterest(receiver->shadow->mCObj, (Vec *)&center);
        HSD_ShadowCopyLightPos(receiver->shadow, receiver->light->mLObj, 30.0f);
        HSD_CObjSetNear(receiver->shadow->mCObj, 0.1f);
        HSD_CObjSetFar(receiver->shadow->mCObj, 3000.0f);
        eyeDistance = HSD_CObjGetEyeDistance(receiver->shadow->mCObj);
        if (fpclassify(eyeDistance) == FP_NAN || eyeDistance < 0.1f) {
            HSD_ShadowDeleteObject(receiver->shadow, NULL);
            continue;
        }

        HSD_CObjGetEyePosition(receiver->shadow->mCObj, (Vec *)&eye);
        HSD_CObjGetUpVector(receiver->shadow->mCObj, (Vec *)&up);
        HSD_ViewingRectInit(&rect, (Vec *)&eye, (Vec *)&center, (Vec *)&up,
                            (receiver->light->mLObj->flags & HSD_LOBJ_TYPE_MASK) != GSLIGHT_TYPE_INFINITE);

        for (list = receiver->shadow->mObjects; list != NULL; list = list->next) {
            caster = GSmodelSearchModelList((_HSD_JObj *)list->data);
            if (caster == NULL) continue;

            GSboundGetWorldPosition(&caster->mBound, &position);
            if (!GSboundHasAnimData(&caster->mBound)) {
                f32 extent;
                u32 k;
                f32 halfSize;

                GSboundGetSize(&caster->mBound, &size, true, true);
                extent = size.x;
                for (k = 1; k < 3; k++) {
                    if (((f32 *)&size)[k] > extent) {
                        extent = ((f32 *)&size)[k];
                    }
                }
                extent = ceil(extent);
                halfSize = _modelShadowBoundExpansion + (u32)extent;
                if (halfSize > 0.1f) {
                    HSD_ViewingRectAddRect(&rect, (Vec *)&position, halfSize, -halfSize, -halfSize, halfSize);
                }
            } else {
                f32 groundHeight;

                if (caster->mAnimFlags & MODEL_ANIM_FLAG_GROUND_ANIMATED) {
                    GSmodelGetPosition(caster, &modelPosition);
                    groundHeight = modelPosition.y;
                } else {
                    groundHeight = caster->mGroundPlane;
                }
                GSboundGetShadowVolume(&volume, groundHeight, &caster->mBound, &eye);
                GSboundGetShadowSize(&shadowSize, &volume, &eye, &center, &up);
                PSVECScale(&shadowSize, &shadowSize, 0.5f);
                HSD_ViewingRectAddRect(&rect, (Vec *)&position, shadowSize.z, -shadowSize.z,
                                       -shadowSize.x, shadowSize.x);
            }
        }

        if (HSD_ViewingRectCheck(&rect)) {
            HSD_ShadowSetViewingRect(receiver->shadow, rect.mMaxX, rect.mMinX, rect.mMinY,
                                     rect.mMaxY);
        } else {
            f32 halfSize = receiver->maxSize + _modelShadowBoundExpansion;
            if (halfSize > 0.1f) {
                HSD_ShadowSetViewingRect(receiver->shadow, halfSize, -halfSize, -halfSize, halfSize);
            }
        }

        HSD_ShadowSetAlpha(receiver->shadow, 255 - _modelShadowMarukageAlpha);
        HSD_ShadowSetSize(receiver->shadow, _modelShadowXsize, _modelShadowYsize);
        receiver->active = TRUE;

        if (!modelShadowHasTexture(receiver->shadow)) {
            GSlogWrite("*** GSmodel shadow texture memory unavailable, skipping rendering\n");
        } else {
            layer->clipMode(GSGFX_CLIP_ENABLED);
            layer->FlushState();
            HSD_ShadowRender(receiver->shadow);
            HSD_ShadowCopyTex(receiver->shadow);
            layer->InvalidateState();
            receiver->token = layer->tokenMark();
        }
        HSD_ShadowDeleteObject(receiver->shadow, NULL);
    }

    layer->mRenderFlags |= GSGFX_RENDER_FLAG_INVALIDATE_TEXTURE_CACHE;
    layer->mRenderFlags |= GSGFX_RENDER_FLAG_REFRESH_PE_CONTROL;
}

static inline s32 _modelShadowFindCaster(ModelShadowReceiver *receiver, _GSmodel *model)
{
    s32 i;
    for (i = 0; i < MODEL_SHADOW_RECEIVER_MAX_CASTERS; i++) {
        if (receiver->casters[i] == model) return i;
    }
    return -1;
}

static inline bool _modelShadowAddCaster(_GSmodel *model, u32 index)
{
    GSlight *light = model->mShadowLight;
    _GSmodel *surface = model->mShadowSurfaces[index];
    ModelShadowReceiver *receiver;
    s32 slot;
    GSvec size;
    f32 maxSize;
    u32 casterSize;

    if (light == NULL) return true;
    if ((model->mScale.x + model->mScale.y + model->mScale.z) / 3.0f < 0.01f) return true;

    _modelShadowActiveCount++;
    receiver = _modelShadowFindValidReceiveModel(surface, model, light, &model->mBound);
    if (receiver != NULL) {
        if (_modelShadowFindCaster(receiver, model) != -1) return true;
        slot = _modelShadowFindCaster(receiver, NULL);
        if (slot == -1) return _modelShadowAddAsNewReceiver(surface, model, light, &model->mBound);
        if (slot < 0) return false;

        receiver->casters[slot] = model;
        GSboundGetSize(&model->mBound, &size, true, true);
        maxSize = size.x;
        if (size.y > maxSize) maxSize = size.y;
        if (size.z > maxSize) maxSize = size.z;
        casterSize = (f32)ceil(maxSize);
        if (casterSize < receiver->minSize) receiver->minSize = casterSize;
        if (casterSize > receiver->maxSize) receiver->maxSize = casterSize;
        return true;
    }
    return _modelShadowAddAsNewReceiver(surface, model, light, &model->mBound);
}

static inline void modelShadowClearReceivers(void)
{
    u32 i;
    u32 j;
    for (i = 0; i < MODEL_SHADOW_RECEIVER_COUNT; i++) {
        _modelShadowReceiveList[i].active = 0;
        _modelShadowReceiveList[i].model = NULL;
        _modelShadowReceiveList[i].token = 0;
        for (j = 0; j < MODEL_SHADOW_RECEIVER_MAX_CASTERS; j++) {
            _modelShadowReceiveList[i].casters[j] = NULL;
        }
    }
}

void modelShadowUpdate(void)
{
    u32 k;
    _GSmodel *model;

    GSgfxProjectSetupParameters();
    modelShadowClearReceivers();
    _modelShadowActiveCount = 0;
    for (model = _modelTopPtr; model != NULL; model = model->mNext) {
        bool update;

        if (model->mShadowSurfaceCount == 0) continue;
        model->mFlags &= ~MODEL_FLAG_RENDER_MARUKAGE;
        if (!(model->mFlags & MODEL_FLAG_VISIBLE)) continue;

        update = false;
        if (model->mFlags & MODEL_FLAG_SHADOW_ENABLED) {
            if (model->mFlags & MODEL_FLAG_FRAME_VISIBLE) {
                update = true;
            } else {
                GSvec lightPosition;
                GSvec position;
                f32 groundHeight;
                GSbound shadowVolume;

                GSlightGetPosition(model->mShadowLight, &lightPosition);
                if (model->mAnimFlags & MODEL_ANIM_FLAG_GROUND_ANIMATED) {
                    GSmodelGetPosition(model, &position);
                    groundHeight = position.y;
                } else {
                    groundHeight = model->mGroundPlane;
                }
                GSboundGetShadowVolume(&shadowVolume, groundHeight, &model->mBound, &lightPosition);
                if (GSboundIsInViewFast(&shadowVolume)) {
                    update = true;
                    GSmodelUpdateAnimation(model);
                    modelUpdateAttachments(model);
                    modelUpdateTransform(model);
                    modelApplyPartAnimMixes(model);
                }
            }
        }
        if (!update) continue;

        if (_modelShadowCameraHeightCheck == 1) {
            _GScamera *camera = model->mRenderCamera;
            f32 cameraHeight;
            if (camera == NULL) camera = GScameraGetActiveCamera();
            if (camera == NULL) cameraHeight = 0.0f;
            else cameraHeight = camera->mPosition.y;
            if (cameraHeight < 20.0f + model->mPosition.y) {
                model->mFlags |= MODEL_FLAG_RENDER_MARUKAGE;
                continue;
            }
        }

        f32 distance = GSmodelGetDistanceFromCamera(model);

        if (distance < _modelShadowOffDist) {
            if (_modelShadowMarukageTex != NULL && distance >= _modelShadowMarukageDist) {
                model->mFlags |= MODEL_FLAG_RENDER_MARUKAGE;
            } else {
                for (k = 0; k < model->mShadowSurfaceCount; k++) {
                    if (!_modelShadowAddCaster(model, k)) {
                        model->mFlags |= MODEL_FLAG_RENDER_MARUKAGE;
                    }
                }
            }
        }
    }
}

extern "C" {

void GSmodelSetShadowToCameraHeightCheck(bool check)
{
    _modelShadowCameraHeightCheck = check;
}

void GSmodelSetGroundPlane(_GSmodel *model, f32 height, bool animated)
{
    model->mGroundPlane = height;
    if (animated) model->mAnimFlags |= MODEL_ANIM_FLAG_GROUND_ANIMATED;
    else model->mAnimFlags &= ~MODEL_ANIM_FLAG_GROUND_ANIMATED;
}

void GSmodelSetMarukageTexture(GStexture *texture)
{
    _modelShadowMarukageTex = texture;
    GStextureSetFilter(texture, GS_TEXTURE_FILTER_LINEAR, GS_TEXTURE_FILTER_LINEAR,
                       GS_TEXTURE_MIP_FILTER_NONE);
}

void GSmodelSetShadowDistLimits(f32 marukageDistance, f32 offDistance)
{
    _modelShadowMarukageDist = marukageDistance;
    _modelShadowOffDist = offDistance;
}

void GSmodelFreeAllShadowTextures(void)
{
    u32 i;
    for (i = 0; i < MODEL_SHADOW_RECEIVER_COUNT; i++) {
        if (modelShadowHasTexture(_modelShadowReceiveList[i].shadow)) {
            GSgfxRenderWaitForDrawComplete();
            HSD_ShadowFreeTexture(_modelShadowReceiveList[i].shadow);
        }
        HSD_ShadowSetActive(_modelShadowReceiveList[i].shadow, FALSE);
        _modelShadowReceiveList[i].active = 0;
    }
}

void GSmodelSetShadowBoundExpansion(f32 expansion)
{
    _modelShadowBoundExpansion = expansion;
}

void GSmodelSetShadowCutoffDist(f32 distance)
{
    _modelShadowCutoffDist = distance * distance;
}

void GSmodelSetShadowDebug(bool enabled)
{
    HSD_ShadowSetDebug(enabled);
}

void GSmodelSetShadowTextureSize(s32 width, s32 height)
{
    if (width & 1) width++;
    if (height & 1) height++;
    if (width < 2 || height < 2) return;
    if (width > 640) width = 640;
    if (height > 528) height = 528;
    _modelShadowXsize = width;
    _modelShadowYsize = height;
}

void GSmodelSetShadowLight(_GSmodel *model, GSlight *light)
{
    if (light != NULL && (light->mLObj->flags & HSD_LOBJ_TYPE_MASK) == GSLIGHT_TYPE_AMBIENT) {
        light = NULL;
    }
    model->mShadowLight = light;
}

void GSmodelSetShadowSurface(_GSmodel *model, s32 count, _GSmodel **surfaces)
{
    if (count < 0 || count > MODEL_SHADOW_SURFACE_MAX) return;
    if (count == 0 || surfaces == NULL) {
        if (model->mShadowSurfaces != NULL) {
            GSmemFree(model->mShadowSurfaces);
            model->mShadowSurfaceCount = 0;
            model->mShadowSurfaces = NULL;
            if (--_modelShadowLayerUseCount == 0) {
                GSgfxLayerConfig::Remove(modelShadowLayerID);
                modelShadowLayerID = GSGFX_LAYER_INVALID;
            }
        }
        return;
    }
    if (model->mShadowSurfaces == NULL) {
        model->mShadowSurfaces = (_GSmodel **)GSmemAlloc(MODEL_SHADOW_SURFACE_MAX * sizeof(_GSmodel *));
        model->mShadowSurfaceCount = 0;
        if (_modelShadowLayerUseCount == 0) {
            modelShadowLayerID = GSgfxLayerConfig::Add((char *)"model shadow",
                                                       MODEL_SHADOW_LAYER_PASS0_FIFO_SIZE,
                                                       MODEL_SHADOW_LAYER_PASS1_FIFO_SIZE,
                                                       MODEL_SHADOW_LAYER_MATRIX_STACK_CAPACITY,
                                                       GS_GFX_LAYER_NORMAL, false, false, false,
                                                       GSGFX_LAYER_INVALID, GS_LAYER_INSERT_FIRST);
        }
        _modelShadowLayerUseCount++;
    }
    model->mShadowSurfaceCount = count;
    memcpy(model->mShadowSurfaces, surfaces, model->mShadowSurfaceCount * sizeof(_GSmodel *));
}

void GSmodelClearShadowFlags(_GSmodel *model, u32 flags)
{
    if (flags & GS_MODEL_SHADOW_ENABLED) model->mFlags &= ~MODEL_FLAG_SHADOW_ENABLED;
    if (flags & GS_MODEL_SHADOW_UPDATED) model->mFlags &= ~MODEL_FLAG_SHADOW_UPDATED;
}

void GSmodelSetShadowFlags(_GSmodel *model, u32 flags)
{
    if (flags & GS_MODEL_SHADOW_ENABLED) model->mFlags |= MODEL_FLAG_SHADOW_ENABLED;
    if (flags & GS_MODEL_SHADOW_UPDATED) model->mFlags |= MODEL_FLAG_SHADOW_UPDATED;
}

}

static inline bool modelShadowIsReceiver(_GSmodel *model)
{
    for (u32 i = 0; i < MODEL_SHADOW_RECEIVER_COUNT; i++) {
        if (_modelShadowReceiveList[i].model == model) return true;
    }
    return false;
}

void modelShadowPrepare(_GSmodel *model, bool prepare)
{
    u32 i;
    if (modelShadowIsReceiver(model)) {
        _HSD_JObj *jobj = modelGetRenderJObj(model);
        if (!prepare) {
            HSD_JObjWalkTree(jobj, _modelShadowSetShadowFlag, (void **)0);
        } else {
            HSD_JObjWalkTree(jobj, _modelShadowSetShadowFlag, (void **)1);
        }
        for (i = 0; i < MODEL_SHADOW_RECEIVER_COUNT; i++) {
            ModelShadowReceiver *receiver = &_modelShadowReceiveList[i];
            if (receiver->active != 0 && receiver->model == model) {
                HSD_ShadowSetActive(receiver->shadow, prepare);
            }
        }
    }
}

void modelShadowFreeModelList(_GSmodel *model)
{
    if (model->mShadowSurfaces != NULL) {
        GSmemFree(model->mShadowSurfaces);
        model->mShadowSurfaceCount = 0;
        model->mShadowSurfaces = NULL;
        if (--_modelShadowLayerUseCount == 0) {
            GSgfxLayerConfig::Remove(modelShadowLayerID);
            modelShadowLayerID = GSGFX_LAYER_INVALID;
        }
    }
}

void modelShadowInit(void)
{
    u32 i;
    _modelShadowMarukageAlpha = 128;
    _modelShadowXsize = 384;
    _modelShadowYsize = 384;
    _modelShadowCutoffDist = 0.0f;
    _modelShadowBoundExpansion = 0.0f;
    for (i = 0; i < MODEL_SHADOW_RECEIVER_COUNT; i++) {
        ModelShadowReceiver *receiver = &_modelShadowReceiveList[i];
        receiver->active = 0;
        receiver->shadow = HSD_ShadowAlloc();
        HSD_ShadowSetActive(receiver->shadow, FALSE);
        receiver->model = NULL;
        receiver->token = 0;
    }
}

static inline BOOL modelShadowIsJoint(_HSD_JObj *jobj)
{
    if (jobj->flags & (HSD_JOBJ_FLAG_PARTICLE | HSD_JOBJ_FLAG_SPLINE)) {
        return FALSE;
    }
    return TRUE;
}

void _modelShadowSetShadowFlag(_HSD_JObj *jobj, void **argp, int index)
{
    bool enable = argp != NULL;
    _HSD_MObj *mobj;
    _HSD_DObj *dobj;
    if (modelShadowIsJoint(jobj) == FALSE) return;
    for (dobj = jobj->u.mDrawable; dobj != NULL; dobj = dobj->mNext) {
        mobj = dobj->mMaterial;
        if (mobj == NULL) continue;
        if (enable) mobj->mFlags |= MODEL_MATERIAL_FLAG_SHADOW;
        else mobj->mFlags &= ~MODEL_MATERIAL_FLAG_SHADOW;
    }
}

static inline u32 modelShadowGetSizeLimit(const GSvec *size)
{
    f32 extent = size->x;
    if (size->y > extent) extent = size->y;
    if (size->z > extent) extent = size->z;
    extent = ceil(extent);
    return (u32)extent;
}

static inline u32 modelShadowGetBoundSize(GSbound *bound)
{
    GSvec size;
    GSboundGetSize(bound, &size, true, true);
    return modelShadowGetSizeLimit(&size);
}

static inline ModelShadowReceiver *modelShadowFindUnusedReceiver(void)
{
    for (u32 i = 0; i < MODEL_SHADOW_RECEIVER_COUNT; i++) {
        ModelShadowReceiver *receiver = &_modelShadowReceiveList[i];
        if (receiver->model == NULL) return receiver;
    }
    return NULL;
}

bool _modelShadowAddAsNewReceiver(_GSmodel *surface, _GSmodel *model,
                                  GSlight *light, GSbound *bound)
{
    GSvec initialSize;
    u32 i;
    ModelShadowReceiver *receiver = modelShadowFindUnusedReceiver();
    if (receiver == NULL) {
        receiver = _modelShadowFindValidReceiveModel(surface, model, light, NULL);
        if (receiver != NULL) {
            _GSmodel *caster;
            for (i = 0; i < MODEL_SHADOW_RECEIVER_MAX_CASTERS; i++) {
                caster = receiver->casters[i];
                if (caster != NULL &&
                    (caster->mFlags & MODEL_FLAG_SHADOW_UPDATED)) {
                    receiver = NULL;
                    break;
                }
            }
        }
        if (receiver == NULL) {
            _GSmodel *caster;
            bool usable = false;
            for (i = 0; i < MODEL_SHADOW_RECEIVER_COUNT; i++) {
                receiver = &_modelShadowReceiveList[i];
                if (receiver->model == surface) {
                    usable = true;
                    for (u32 j = 0; j < MODEL_SHADOW_RECEIVER_MAX_CASTERS; j++) {
                        caster = receiver->casters[i];
                        if (caster != NULL &&
                            (caster->mFlags & MODEL_FLAG_SHADOW_UPDATED)) {
                            usable = false;
                            break;
                        }
                    }
                    if (usable) break;
                }
            }
            if (!usable) return false;
        }
        s32 slot = _modelShadowFindCaster(receiver, model);
        if (slot != -1) return true;
        slot = _modelShadowFindCaster(receiver, NULL);
        if (slot < 0) return false;
        receiver->casters[slot] = model;
        GSvec casterSize;
        GSboundGetSize(bound, &casterSize, true, true);
        u32 boundSize = modelShadowGetSizeLimit(&casterSize);
        if (boundSize < receiver->minSize) receiver->minSize = boundSize;
        if (boundSize > receiver->maxSize) receiver->maxSize = boundSize;
        return true;
    } else {
        receiver->model = surface;
        receiver->light = light;
        GSboundGetSize(bound, &initialSize, true, true);
        receiver->minSize = receiver->maxSize = modelShadowGetSizeLimit(&initialSize);
        receiver->casters[0] = model;
        return true;
    }
}

ModelShadowReceiver *_modelShadowFindValidReceiveModel(_GSmodel *surface,
                                                       _GSmodel *model,
                                                       GSlight *light,
                                                       GSbound *bound)
{
    for (u32 i = 0; i < MODEL_SHADOW_RECEIVER_COUNT; i++) {
        ModelShadowReceiver *receiver = &_modelShadowReceiveList[i];
        if (receiver->model != surface || receiver->light != light) continue;
        if (bound != NULL) {
            u32 size = modelShadowGetBoundSize(bound);
            if (size < receiver->minSize && size < receiver->maxSize / 3) continue;
            if (size > receiver->maxSize && size > receiver->minSize * 3) continue;
        }
        if (_modelShadowCutoffDist > 0.0f) {
            GSvec position;
            u32 casterIndex;
            bool withinCutoff = true;
            GSboundGetWorldPosition(&model->mBound, &position);
            for (casterIndex = 0; casterIndex < MODEL_SHADOW_RECEIVER_MAX_CASTERS; casterIndex++) {
                if (receiver->casters[casterIndex] != NULL) {
                    GSvec casterPosition;
                    GSboundGetWorldPosition(&receiver->casters[casterIndex]->mBound, &casterPosition);
                    if (PSVECSquareDistance((Vec *)&position, (Vec *)&casterPosition) > _modelShadowCutoffDist) {
                        withinCutoff = false;
                        casterIndex = MODEL_SHADOW_RECEIVER_MAX_CASTERS;
                    }
                }
            }
            if (!withinCutoff) continue;
        }
        return receiver;
    }
    return NULL;
}

BOOL _modelShadowGetLightToGroundIntersect(_GSmodel *model, GSvec *intersect)
{
    GSvec lightPosition, centerTop, size;
    GSvec scaledDirection, offset, direction, groundNormal, groundPoint;
    GSlightGetPosition(model->mShadowLight, &lightPosition);
    GSboundGetWorldPosition(&model->mBound, &centerTop);
    GSboundGetSize(&model->mBound, &size, true, true);
    centerTop.y += 0.5f * size.y;

    groundPoint.set(0.0f, model->mPosition.y, 0.0f);
    groundNormal.set(0.0f, -1.0f, 0.0f);
    direction = lightPosition - centerTop;
    offset = centerTop - groundPoint;
    f32 denominator = PSVECDotProduct(&groundNormal, &direction);
    f32 numerator = PSVECDotProduct(&groundNormal, &offset);
    ModelShadowIntersectionResult result;
    if ((denominator > 0.0f ? denominator : -denominator) < __float_epsilon[0]) {
        if (numerator == 0.0f)
            result = MODEL_SHADOW_INTERSECT_COPLANAR;
        else
            result = MODEL_SHADOW_INTERSECT_PARALLEL;
    } else {
        scaledDirection = modelShadowScaleVector(direction, numerator / denominator);
        *intersect = centerTop - scaledDirection;
        result = MODEL_SHADOW_INTERSECT_SUCCESS;
    }
    return result == MODEL_SHADOW_INTERSECT_SUCCESS;
}
