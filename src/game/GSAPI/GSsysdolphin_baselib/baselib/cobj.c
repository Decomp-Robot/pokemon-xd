#include <hsd/cobj.h>
#include <hsd/cobjanim.h>
#include <hsd/mtx.h>
#include <dolphin/os.h>
#include <dolphin/gx/GXTransform.h>
#include <float.h>
#include <msl/math_inline.h>
#include <msl/math_sqrt_impl.h>

#define COBJ_UP_VECTOR_TOLERANCE 0.0001
#define COBJ_DIRTY_FLAGS (HSD_COBJ_VIEW_MATRIX_DIRTY | HSD_COBJ_INV_VIEW_MATRIX_DIRTY)

void CObjInfoInit(void);
void CObjAmnesia(_HSD_ClassInfo *info);
void CObjRelease(void *object);
int CObjInit(void *object);
int CObjLoad(_HSD_CObj *cobj, _HSD_CObjDesc *desc);
void CObjUpdateFunc(void *object, u32 channel, HSD_ObjData *value);

_HSD_CObjInfo hsdCObj = { { { CObjInfoInit } } };
_HSD_CObj *current;
_HSD_ClassInfo *default_class;

int vec_normalize_check(Vec *source, Vec *unit);
BOOL roll2upvec(_HSD_CObj *camera, f32 roll, Vec *up);
f32 upvec2roll(_HSD_CObj *camera, Vec *up);

static inline _HSD_WObj *getInterest(_HSD_CObj *cobj)
{
    HSD_ASSERTLINE(606, cobj);
    return cobj->interest;
}

static inline _HSD_WObj *getEye(_HSD_CObj *cobj)
{
    HSD_ASSERTLINE(630, cobj);
    return cobj->eyepos;
}

static inline BOOL getEyeDirection(_HSD_CObj *cobj, Vec *direction)
{
    Vec eye;
    Vec interest;

    if (cobj == NULL || cobj->eyepos == NULL || cobj->interest == NULL) {
        return FALSE;
    }

    HSD_CObjGetEyePosition(cobj, &eye);
    HSD_CObjGetInterest(cobj, &interest);
    PSVECSubtract(&interest, &eye, direction);
    return vec_normalize_check(direction, direction) == 0;
}

static inline f32 fabsf(f32 value)
{
    return fabs(value);
}

static inline void unrefWorldObject(_HSD_WObj *wobj)
{
    if (wobj && ref_DEC(wobj)) {
        hsdDelete(wobj);
    }
}

static inline void setCameraFlags(_HSD_CObj *cobj, u32 flags)
{
    if (cobj) {
        cobj->flags = (cobj->flags & COBJ_DIRTY_FLAGS) | (flags & ~COBJ_DIRTY_FLAGS);
    }
}

static inline void clearCameraFlags(_HSD_CObj *cobj, u32 flags)
{
    if (cobj) {
        cobj->flags &= ~flags;
    }
}

static inline void addCameraFlags(_HSD_CObj *cobj, u32 flags)
{
    if (cobj) {
        cobj->flags |= flags;
    }
}

static inline void setCameraScissor(_HSD_CObj *cobj, HSD_CObjScissor *scissor)
{
    if (cobj) {
        cobj->scissor = *scissor;
    }
}

static inline BOOL isViewDirty(_HSD_CObj *camera)
{
    return (camera->flags & HSD_COBJ_VIEW_MATRIX_DIRTY) ||
           (camera->eyepos && (camera->eyepos->flags & WOBJ_POSITION_DIRTY)) ||
           (camera->interest && (camera->interest->flags & WOBJ_POSITION_DIRTY));
}

static inline void CObjRemoveAnim(_HSD_CObj *camera)
{
    if (camera != NULL) {
        HSD_AObjRemove(camera->mAObj);
        camera->mAObj = NULL;
        HSD_WObjRemoveAnim(getEye(camera));
        HSD_WObjRemoveAnim(getInterest(camera));
    }
}

void HSD_CObjRemoveAnim(_HSD_CObj *camera)
{
    if (camera == NULL) {
        return;
    }
    CObjRemoveAnim(camera);
}

void HSD_CObjAddAnim(_HSD_CObj *camera, _HSD_CameraAnim *animation)
{
    if (camera == NULL) {
        return;
    }
    if (animation == NULL) {
        return;
    }
    if (camera->mAObj != NULL) {
        HSD_AObjRemove(camera->mAObj);
    }
    camera->mAObj = HSD_AObjLoadDesc(animation->aobjdesc);
    HSD_WObjAddAnim(getEye(camera), animation->eyepos_anim);
    HSD_WObjAddAnim(getInterest(camera), animation->interest_anim);
}

void CObjUpdateFunc(void *object, u32 channel, HSD_ObjData *value)
{
    _HSD_CObj *camera = object;
    Vec position;

    if (camera == NULL) {
        return;
    }
    switch (channel) {
    case HSD_A_C_EYE_X:
        HSD_CObjGetEyePosition(camera, &position);
        position.x = value->scalar;
        HSD_CObjSetEyePosition(camera, &position);
        break;
    case HSD_A_C_EYE_Y:
        HSD_CObjGetEyePosition(camera, &position);
        position.y = value->scalar;
        HSD_CObjSetEyePosition(camera, &position);
        break;
    case HSD_A_C_EYE_Z:
        HSD_CObjGetEyePosition(camera, &position);
        position.z = value->scalar;
        HSD_CObjSetEyePosition(camera, &position);
        break;
    case HSD_A_C_INTEREST_X:
        HSD_CObjGetInterest(camera, &position);
        position.x = value->scalar;
        HSD_CObjSetInterest(camera, &position);
        break;
    case HSD_A_C_INTEREST_Y:
        HSD_CObjGetInterest(camera, &position);
        position.x = value->scalar;
        HSD_CObjSetInterest(camera, &position);
        break;
    case HSD_A_C_INTEREST_Z:
        HSD_CObjGetInterest(camera, &position);
        position.x = value->scalar;
        HSD_CObjSetInterest(camera, &position);
        break;
    case HSD_A_C_ROLL:
        HSD_CObjSetRoll(camera, value->scalar);
        break;
    case HSD_A_C_FOV:
        HSD_CObjSetFov(camera, value->scalar);
        break;
    case HSD_A_C_NEAR:
        HSD_CObjSetNear(camera, value->scalar);
        break;
    case HSD_A_C_FAR:
        HSD_CObjSetFar(camera, value->scalar);
        break;
    }
}

void HSD_CObjAnim(_HSD_CObj *camera)
{
    if (camera == NULL) {
        return;
    }
    HSD_AObjInterpretAnim(camera->mAObj, camera,
                          ((_HSD_CObjInfo *)camera->classInfo)->update);
    HSD_WObjInterpretAnim(camera->eyepos);
    HSD_WObjInterpretAnim(camera->interest);
}

static inline void CObjReqAnim(_HSD_CObj *camera, f32 frame)
{
    if (camera != NULL) {
        HSD_AObjReqAnim(camera->mAObj, frame);
        HSD_WObjReqAnim(camera->eyepos, frame);
        HSD_WObjReqAnim(camera->interest, frame);
    }
}

void HSD_CObjReqAnim(_HSD_CObj *camera, f32 frame)
{
    if (camera == NULL) {
        return;
    }
    CObjReqAnim(camera, frame);
}

int HSD_CObjMakeProjectionMtx(_HSD_CObj *camera, Mtx44 matrix)
{
    GXProjectionType type;

    current = camera;
    switch (camera->projectionType) {
    case HSD_COBJ_PERSPECTIVE:
        type = GX_PERSPECTIVE;
        C_MTXPerspective(matrix, camera->projection.perspective.fov,
                         camera->projection.perspective.aspect,
                         camera->nearPlane, camera->farPlane);
        break;
    case HSD_COBJ_FRUSTUM:
        type = GX_PERSPECTIVE;
        C_MTXFrustum(matrix, camera->projection.frustum.top,
                     camera->projection.frustum.bottom,
                     camera->projection.frustum.left,
                     camera->projection.frustum.right,
                     camera->nearPlane, camera->farPlane);
        break;
    case HSD_COBJ_ORTHO:
        type = GX_ORTHOGRAPHIC;
        C_MTXOrtho(matrix, camera->projection.ortho.top,
                   camera->projection.ortho.bottom,
                   camera->projection.ortho.left,
                   camera->projection.ortho.right,
                   camera->nearPlane, camera->farPlane);
        break;
    }
    return type;
}

void HSD_CObjSetupViewingMtx(_HSD_CObj *camera)
{
    Vec eyePosition;
    Vec up;
    Vec interest;

    if (camera->flags & HSD_COBJ_USER_MATRIX) {
        return;
    }
    if (!isViewDirty(camera)) {
        return;
    }
    HSD_CObjGetEyePosition(camera, &eyePosition);
    if (!HSD_CObjGetUpVector(camera, &up)) {
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
    }
    HSD_CObjGetInterest(camera, &interest);
    C_MTXLookAt(camera->viewMtx, &eyePosition, &up, &interest);
    camera->eyepos->flags &= ~WOBJ_POSITION_DIRTY;
    camera->interest->flags &= ~WOBJ_POSITION_DIRTY;
    clearCameraFlags(camera, HSD_COBJ_VIEW_MATRIX_DIRTY);
    addCameraFlags(camera, HSD_COBJ_INV_VIEW_MATRIX_DIRTY);
}

int HSD_CObjSetCurrent(_HSD_CObj *camera)
{
    Mtx44 matrix;

    if (camera == NULL) {
        return 0;
    }
    GXSetProjection(matrix, HSD_CObjMakeProjectionMtx(camera, matrix));
    HSD_CObjSetupViewingMtx(camera);
    return 1;
}

void HSD_CObjGetInterest(_HSD_CObj *cobj, Vec *position)
{
    HSD_ASSERTLINE(654, cobj);
    HSD_WObjGetPosition(getInterest(cobj), (_HSD_Vec3 *)position);
}

void HSD_CObjSetInterest(_HSD_CObj *cobj, Vec *position)
{
    HSD_ASSERTLINE(666, cobj);
    HSD_WObjSetPosition(getInterest(cobj), (_HSD_Vec3 *)position);
}

void HSD_CObjGetEyePosition(_HSD_CObj *cobj, Vec *position)
{
    HSD_ASSERTLINE(678, cobj);
    HSD_WObjGetPosition(getEye(cobj), (_HSD_Vec3 *)position);
}

void HSD_CObjSetEyePosition(_HSD_CObj *cobj, Vec *position)
{
    HSD_ASSERTLINE(690, cobj);
    HSD_WObjSetPosition(getEye(cobj), (_HSD_Vec3 *)position);
}

f32 HSD_CObjGetEyeDistance(_HSD_CObj *cobj)
{
    Vec eye;
    Vec interest;
    Vec difference;

    if (!cobj) {
        return 0.0f;
    }
    HSD_ASSERTLINE(737, cobj->eyepos);
    HSD_ASSERTLINE(738, cobj->interest);
    HSD_CObjGetEyePosition(cobj, &eye);
    HSD_CObjGetInterest(cobj, &interest);
    PSVECSubtract(&interest, &eye, &difference);
    return PSVECMag(&difference);
}

f32 upvec2roll(_HSD_CObj *camera, Vec *up)
{
    static Vec orig = { 0.0f, 0.0f, 0.0f };
    static Vec uy = { 0.0f, 1.0f, 0.0f };
    Mtx view;
    Vec viewUp;
    Vec direction;
    f32 y, x;

    if (!getEyeDirection(camera, &direction)) {
        return 0.0f;
    }
    if (1.0f - fabsf(PSVECDotProduct(up, &direction)) < FLT_MIN) {
        return 0.0f;
    }
    C_MTXLookAt(view, &orig, &uy, &direction);
    PSMTXMultVecSR(view, up, &viewUp);
    y = -viewUp.x;
    x = viewUp.y;
    if (x == 0.0f) {
        return y >= 0.0f ? M_PI / 2.0f : -M_PI / 2.0f;
    }
    return atan2(y, x);
}

BOOL roll2upvec(_HSD_CObj *camera, f32 roll, Vec *up)
{
    Vec direction;
    Vec baseUp;
    Vec rotatedUp;
    Mtx rotation;
    f32 verticalMagnitude;

    if (!getEyeDirection(camera, &direction)) {
        return FALSE;
    }

    verticalMagnitude = fabsf(direction.y);
    if (1.0 - verticalMagnitude < COBJ_UP_VECTOR_TOLERANCE) {
        baseUp.x = sqrtf(direction.y * direction.y +
                         direction.z * direction.z);
        baseUp.y = direction.y * (-direction.x / baseUp.x);
        baseUp.z = direction.z * (-direction.x / baseUp.x);
    } else {
        baseUp.y = sqrtf(direction.x * direction.x +
                         direction.z * direction.z);
        baseUp.x = direction.x * (-direction.y / baseUp.y);
        baseUp.z = direction.z * (-direction.y / baseUp.y);
    }

    PSMTXRotAxisRad(rotation, &direction, -roll);
    PSMTXMultVecSR(rotation, &baseUp, &rotatedUp);
    PSVECNormalize(&rotatedUp, up);
    return TRUE;
}

BOOL HSD_CObjGetUpVector(_HSD_CObj *cobj, Vec *up)
{
    if (!cobj || !up) {
        return FALSE;
    }
    if (cobj->flags & HSD_COBJ_USE_UP_VECTOR) {
        *up = cobj->orientation.up;
        return TRUE;
    }
    return roll2upvec(cobj, cobj->orientation.roll, up);
}

void HSD_CObjSetUpVector(_HSD_CObj *camera, Vec *up)
{
    if (!camera || !up) {
        return;
    }
    if (camera->flags & HSD_COBJ_USE_UP_VECTOR) {
        Vec unit;
        if (vec_normalize_check(up, &unit) != 0) {
            OSReport("illegal up vector.");
            HSD_ASSERTLINE(882, 0);
        }
        if (camera->orientation.up.x != unit.x ||
            camera->orientation.up.y != unit.y ||
            camera->orientation.up.z != unit.z) {
            HSD_CObjSetMtxDirty(camera);
            camera->orientation.up = unit;
        }
    } else {
        HSD_CObjSetRoll(camera, upvec2roll(camera, up));
    }
}

void HSD_CObjSetMtxDirty(_HSD_CObj *camera)
{
    camera->flags |= COBJ_DIRTY_FLAGS;
}

void HSD_CObjGetViewingMtx(_HSD_CObj *cobj, Mtx view)
{
    PSMTXCopy(HSD_CObjGetViewingMtxPtr(cobj), view);
}

MtxPtr HSD_CObjGetInvViewingMtxPtrDirect(_HSD_CObj *cobj)
{
    if (cobj->flags & HSD_COBJ_INV_VIEW_MATRIX_DIRTY) {
        if (cobj->inverseViewMtx == NULL) {
            cobj->inverseViewMtx = HSD_MtxAlloc();
        }
        PSMTXInverse(cobj->viewMtx, *cobj->inverseViewMtx);
        clearCameraFlags(cobj, HSD_COBJ_INV_VIEW_MATRIX_DIRTY);
    }
    return *cobj->inverseViewMtx;
}

MtxPtr HSD_CObjGetViewingMtxPtr(_HSD_CObj *camera)
{
    HSD_CObjSetupViewingMtx(camera);
    return camera->viewMtx;
}

int vec_normalize_check(Vec *source, Vec *unit)
{
    if (!source || !unit) {
        return -1;
    }
    if (fabs(source->x) <= FLT_MIN && fabs(source->y) <= FLT_MIN &&
        fabs(source->z) <= FLT_MIN) {
        return -1;
    }
    PSVECNormalize(source, unit);
    return 0;
}

void HSD_CObjSetRoll(_HSD_CObj *camera, f32 roll)
{
    if (camera == NULL) {
        return;
    }
    if (camera->flags & HSD_COBJ_USE_UP_VECTOR) {
        Vec up;
        roll2upvec(camera, roll, &up);
        HSD_CObjSetUpVector(camera, &up);
    } else {
        if (camera->orientation.roll != roll) {
            HSD_CObjSetMtxDirty(camera);
        }
        camera->orientation.roll = roll;
    }
}

void HSD_CObjSetFov(_HSD_CObj *camera, f32 fov)
{
    if (camera == NULL || camera->projectionType != HSD_COBJ_PERSPECTIVE) {
        return;
    }
    camera->projection.perspective.fov = fov;
}

void HSD_CObjSetAspect(_HSD_CObj *camera, f32 aspect)
{
    if (camera == NULL || camera->projectionType != HSD_COBJ_PERSPECTIVE) {
        return;
    }
    camera->projection.perspective.aspect = aspect;
}

f32 HSD_CObjGetNear(_HSD_CObj *camera)
{
    if (camera == NULL) {
        return 0.0f;
    }
    return camera->nearPlane;
}

void HSD_CObjSetNear(_HSD_CObj *camera, f32 nearPlane)
{
    if (camera == NULL) {
        return;
    }
    camera->nearPlane = nearPlane;
}

f32 HSD_CObjGetFar(_HSD_CObj *camera)
{
    if (camera == NULL) {
        return 0.0f;
    }
    return camera->farPlane;
}

void HSD_CObjSetFar(_HSD_CObj *camera, f32 farPlane)
{
    if (camera == NULL) {
        return;
    }
    camera->farPlane = farPlane;
}

void HSD_CObjSetScissorx4(_HSD_CObj *camera, u16 left, u16 right, u16 top,
                          u16 bottom)
{
    if (camera == NULL) {
        return;
    }
    camera->scissor.left = left;
    camera->scissor.right = right;
    camera->scissor.top = top;
    camera->scissor.bottom = bottom;
}

void HSD_CObjSetViewportfx4(_HSD_CObj *camera, f32 left, f32 right, f32 top,
                            f32 bottom)
{
    if (camera == NULL) {
        return;
    }
    camera->viewportLeft = left;
    camera->viewportRight = right;
    camera->viewportTop = top;
    camera->viewportBottom = bottom;
}

int HSD_CObjGetProjectionType(_HSD_CObj *camera)
{
    if (camera == NULL) {
        return HSD_COBJ_PERSPECTIVE;
    }
    return camera->projectionType;
}

void HSD_CObjSetProjectionType(_HSD_CObj *camera, u8 type)
{
    if (camera == NULL) {
        return;
    }
    camera->projectionType = type;
}

void HSD_CObjSetPerspective(_HSD_CObj *camera, f32 fov, f32 aspect)
{
    if (camera == NULL) {
        return;
    }
    camera->projectionType = HSD_COBJ_PERSPECTIVE;
    camera->projection.perspective.fov = fov;
    camera->projection.perspective.aspect = aspect;
}

void HSD_CObjSetFrustum(_HSD_CObj *camera, f32 top, f32 bottom, f32 left,
                        f32 right)
{
    if (camera == NULL) {
        return;
    }
    camera->projectionType = HSD_COBJ_FRUSTUM;
    camera->projection.frustum.top = top;
    camera->projection.frustum.bottom = bottom;
    camera->projection.frustum.left = left;
    camera->projection.frustum.right = right;
}

void HSD_CObjSetOrtho(_HSD_CObj *camera, f32 top, f32 bottom, f32 left,
                      f32 right)
{
    if (camera == NULL) {
        return;
    }
    camera->projectionType = HSD_COBJ_ORTHO;
    camera->projection.ortho.top = top;
    camera->projection.ortho.bottom = bottom;
    camera->projection.ortho.left = left;
    camera->projection.ortho.right = right;
}

void HSD_CObjGetPerspective(_HSD_CObj *camera, f32 *fov, f32 *aspect)
{
    if (camera == NULL || camera->projectionType != HSD_COBJ_PERSPECTIVE) {
        return;
    }
    if (fov != NULL) {
        *fov = camera->projection.perspective.fov;
    }
    if (aspect != NULL) {
        *aspect = camera->projection.perspective.aspect;
    }
}

void HSD_CObjGetOrtho(_HSD_CObj *camera, f32 *top, f32 *bottom, f32 *left,
                      f32 *right)
{
    if (camera == NULL || camera->projectionType != HSD_COBJ_ORTHO) {
        return;
    }
    if (top != NULL) {
        *top = camera->projection.ortho.top;
    }
    if (bottom != NULL) {
        *bottom = camera->projection.ortho.bottom;
    }
    if (left != NULL) {
        *left = camera->projection.ortho.left;
    }
    if (right != NULL) {
        *right = camera->projection.ortho.right;
    }
}

_HSD_CObj *HSD_CObjGetCurrent(void)
{
    return current;
}

_HSD_CObj *HSD_CObjAlloc(void)
{
    _HSD_CObj *cobj = hsdNew(default_class ? default_class : &hsdCObj.parent);

    HSD_ASSERTLINE(1842, cobj);
    return cobj;
}

int CObjLoad(_HSD_CObj *cobj, _HSD_CObjDesc *desc)
{
    static Vec y_axis = { 0.0f, 1.0f, 0.0f };
    HSD_CObjPerspectiveDesc *perspective;
    HSD_CObjVolumeDesc *volume;

    cobj->flags = desc->flags;
    setCameraFlags(cobj, desc->flags);

    if (cobj) {
        cobj->viewportLeft = desc->viewportLeft;
        cobj->viewportRight = desc->viewportRight;
        cobj->viewportTop = desc->viewportTop;
        cobj->viewportBottom = desc->viewportBottom;
    }
    setCameraScissor(cobj, &desc->scissor);

    HSD_WObjInit(cobj->eyepos, desc->eye);
    HSD_WObjInit(cobj->interest, desc->interest);
    HSD_CObjSetNear(cobj, desc->nearPlane);
    HSD_CObjSetFar(cobj, desc->farPlane);

    if (desc->flags & HSD_COBJ_USE_UP_VECTOR) {
        if (desc->up) {
            HSD_CObjSetUpVector(cobj, desc->up);
        } else {
            HSD_CObjSetUpVector(cobj, &y_axis);
        }
    } else {
        HSD_CObjSetRoll(cobj, desc->roll);
    }

    switch (desc->projectionType) {
    case HSD_COBJ_PERSPECTIVE:
        perspective = (HSD_CObjPerspectiveDesc *)desc;
        HSD_CObjSetPerspective(cobj, perspective->fov, perspective->aspect);
        break;
    case HSD_COBJ_ORTHO:
        volume = (HSD_CObjVolumeDesc *)desc;
        HSD_CObjSetOrtho(cobj, volume->top, volume->bottom,
                         volume->left, volume->right);
        break;
    case HSD_COBJ_FRUSTUM:
        volume = (HSD_CObjVolumeDesc *)desc;
        HSD_CObjSetFrustum(cobj, volume->top, volume->bottom,
                           volume->left, volume->right);
        break;
    default:
        HSD_ASSERTLINE(1888, 0);
        break;
    }
    return 0;
}

_HSD_CObj *HSD_CObjLoadDesc(_HSD_CObjDesc *desc)
{
    _HSD_CObj *cobj;
    _HSD_ClassInfo *info;

    if (desc) {
        if (!desc->className || !(info = hsdSearchClassInfo(desc->className))) {
            cobj = HSD_CObjAlloc();
        } else {
            cobj = hsdNew(info);
            HSD_ASSERTLINE(1927, cobj);
        }
        ((_HSD_CObjInfo *)cobj->classInfo)->load(cobj, desc);
        return cobj;
    }
    return NULL;
}

int CObjInit(void *object)
{
    _HSD_CObj *cobj = object;
    int result = hsdCObj.parent.head.parent->init(object);

    if (result < 0) {
        return result;
    }
    if (cobj) {
        HSD_CObjSetMtxDirty(cobj);
    }
    cobj->eyepos = HSD_WObjAlloc();
    cobj->interest = HSD_WObjAlloc();
    return 0;
}

void CObjRelease(void *object)
{
    _HSD_CObj *cobj = object;

    HSD_AObjRemove(cobj->mAObj);
    unrefWorldObject(getEye(cobj));
    unrefWorldObject(getInterest(cobj));
    if (cobj->inverseViewMtx) {
        HSD_MtxFree(*cobj->inverseViewMtx);
    }
    hsdCObj.parent.head.parent->release(object);
}

void CObjAmnesia(_HSD_ClassInfo *info)
{
    if (info == default_class) {
        default_class = NULL;
    }
    if (info == &hsdCObj.parent) {
        current = NULL;
    }
    hsdCObj.parent.head.parent->amnesia(info);
}

void CObjInfoInit(void)
{
    hsdInitClassInfo(&hsdCObj.parent, &hsdObj,
                     "sysdolphin_base_library", "hsd_cobj",
                     sizeof(_HSD_CObjInfo), sizeof(_HSD_CObj));
    hsdCObj.parent.init = CObjInit;
    hsdCObj.parent.release = CObjRelease;
    hsdCObj.parent.amnesia = CObjAmnesia;
    hsdCObj.load = CObjLoad;
    hsdCObj.update = CObjUpdateFunc;
}
