#ifndef HSD_TOBJ_H
#define HSD_TOBJ_H

#include <types.h>
#include <dolphin/gx/GXEnum.h>
#include <hsd/forward.h>

typedef struct _HSD_ImageDesc {
    void *image_ptr;
    u16 width;
    u16 height;
    GXTexFmt format;
    u32 mipmap;
    f32 minLOD;
    f32 maxLOD;
} HSD_ImageDesc;

struct _HSD_TObj {
    u8 _00[8];
    _HSD_TObj *mNext;
    u8 _0C[68];
    f32 mBlending;
    u8 _54[4];
    HSD_ImageDesc *mImageDesc;
    u8 _5C[8];
    _HSD_AObj *mAObj;
};

typedef struct _HSD_TObjDesc {
    const char *mClassName;
    struct _HSD_TObjDesc *mNext;
    u32 mId;
    GXTexGenSrc mTexGenSrc;
    f32 mRotate[3];
    f32 mScale[3];
    f32 mTranslate[3];
    GXTexWrapMode mWrapS;
    GXTexWrapMode mWrapT;
    u8 mRepeatS;
    u8 mRepeatT;
    u8 mPadding[2];
    u32 mFlags;
    f32 mBlending;
    GXTexFilter mMagFilter;
    HSD_ImageDesc *mImageDesc;
    void *mTlutDesc;
    void *mLodDesc;
    void *mTevDesc;
} HSD_TObjDesc;

enum HSD_TObjFlag {
    HSD_TOBJ_COORD_REFLECTION = 1,
    HSD_TOBJ_COORD_GRADATION = 5,
    HSD_TOBJ_COORD_BACKLIGHT = 6,
    HSD_TOBJ_LIGHTMAP_EXT = 0x80,
    HSD_TOBJ_COLORMAP_BLEND = 0x30000,
    HSD_TOBJ_COLORMAP_MODULATE = 0x40000
};

#ifdef __cplusplus
extern "C" {
#endif
void HSD_TObjRemoveAnim(_HSD_TObj *texture);
void HSD_TObjAddAnim(_HSD_TObj *texture, _HSD_TexAnim *animation);
void HSD_TObjReqAnim(_HSD_TObj *texture, f32 frame);
void HSD_TObjAddNext(_HSD_TObj *tobj, _HSD_TObj *next);
void HSD_TObjRemove(_HSD_TObj *tobj);
_HSD_TObj *HSD_TObjLoadDesc(_HSD_TObjDesc *desc);
HSD_ImageDesc *HSD_ImageDescAlloc(void);
void HSD_ImageDescRemove(HSD_ImageDesc *desc);
void HSD_ImageDescFree(HSD_ImageDesc *desc);
#ifdef __cplusplus
}
#endif

#endif
