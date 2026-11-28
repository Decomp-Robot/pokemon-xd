#ifndef HSD_SHADOW_H
#define HSD_SHADOW_H

#include <types.h>
#include <dolphin/mtx.h>
#include <hsd/assert.h>
#include <hsd/forward.h>
#include <hsd/list.h>
#include <hsd/objalloc.h>

struct _HSD_Shadow {
    HSD_SList *mObjects;
    _HSD_CObj *mCObj;
    _HSD_TObj *mTObj;
    f32 mViewportLeft;
    f32 mViewportTop;
    f32 mViewportWidth;
    f32 mViewportHeight;
    u8 _1C[4];
    u8 mAlpha;
    u8 _21[7];
};

struct _HSD_ViewingRect {
    Vec mOrigin;
    Vec mRight;
    Vec mUp;
    Vec mForward;
    Vec mNormal;
    f32 mDistance;
    f32 mMaxX;
    f32 mMinX;
    f32 mMinY;
    f32 mMaxY;
    u8 mFlags;
    u8 _51[3];
};
typedef struct _HSD_ViewingRect HSD_ViewingRect;

static inline void HSD_ShadowSetAlpha(_HSD_Shadow *shadow, u8 alpha)
{
    HSD_ASSERTLINE(108, shadow);
    shadow->mAlpha = alpha;
}

#ifdef __cplusplus
extern "C" {
#endif
void HSD_ShadowInitAllocData(void);
HSD_ObjAllocData *HSD_ShadowGetAllocData(void);
_HSD_Shadow *HSD_ShadowAlloc(void);
void HSD_ShadowSetViewingRect(_HSD_Shadow *shadow, f32 x0, f32 x1, f32 y0,
                              f32 y1);
void HSD_ShadowSetDebug(BOOL debug);
void HSD_ShadowFreeTexture(_HSD_Shadow *shadow);
void HSD_ShadowDeleteObject(_HSD_Shadow *shadow, _HSD_JObj *jobj);
BOOL HSD_ShadowAddObject(_HSD_Shadow *shadow, _HSD_JObj *jobj);
void HSD_ShadowSetActive(_HSD_Shadow *shadow, BOOL active);
void HSD_ShadowCopyLightPos(_HSD_Shadow *shadow, _HSD_LObj *lobj, f32 dist);
void HSD_ShadowCopyTex(_HSD_Shadow *shadow);
void HSD_ShadowRender(_HSD_Shadow *shadow);
void HSD_ShadowSetSize(_HSD_Shadow *shadow, u16 width, u16 height);
void HSD_ViewingRectInit(HSD_ViewingRect *rect, Vec *eye, Vec *interest,
                         Vec *up, BOOL perspective);
void HSD_ViewingRectAddRect(HSD_ViewingRect *rect, Vec *point, f32 x0, f32 x1,
                            f32 y0, f32 y1);
BOOL HSD_ViewingRectCheck(HSD_ViewingRect *rect);
#ifdef __cplusplus
}
#endif

#endif
