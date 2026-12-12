#ifndef HSD_TOBJ_H
#define HSD_TOBJ_H

#include <types.h>
#include <dolphin/gx/GXEnum.h>
#include <hsd/class.h>
#include <hsd/fobj.h>
#include <hsd/forward.h>
#include <hsd/object.h>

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
    _HSD_Obj parent;
    _HSD_TObj *mNext;
    GXTexMapID mId;
    u8 _10[60];
    u32 mFlags;
    f32 mBlending;
    u8 _54[4];
    HSD_ImageDesc *mImageDesc;
    u8 _5C[8];
    _HSD_AObj *mAObj;
};

typedef void (*HSD_TObjMakeTExpCallback)(_HSD_TObj *tobj, u32 lightmap, u32 processed,
                                          _HSD_TExp **color, _HSD_TExp **alpha,
                                          _HSD_TExp **list);

typedef struct _HSD_TObjInfo {
    _HSD_ClassInfo parent;
    void (*makeMtx)(_HSD_TObj *tobj);
    int (*load)(_HSD_TObj *tobj, _HSD_TObjDesc *desc);
    HSD_TObjMakeTExpCallback makeTExp;
    HSD_AnimUpdate update;
} _HSD_TObjInfo;

#define HSD_TOBJ_METHOD(tobj) ((_HSD_TObjInfo *)(tobj)->parent.class_info)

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

enum HSD_TObjCoordMode {
    HSD_TOBJ_COORD_UV,
    HSD_TOBJ_COORD_REFLECTION,
    HSD_TOBJ_COORD_HIGHLIGHT,
    HSD_TOBJ_COORD_SHADOW,
    HSD_TOBJ_COORD_TOON,
    HSD_TOBJ_COORD_GRADATION,
    HSD_TOBJ_COORD_BACKLIGHT
};

#define HSD_TOBJ_COORD_MASK 0xFUL

enum HSD_TObjLightmapFlags {
    HSD_TOBJ_LIGHTMAP_DIFFUSE = 0x10,
    HSD_TOBJ_LIGHTMAP_SPECULAR = 0x20,
    HSD_TOBJ_LIGHTMAP_AMBIENT = 0x40,
    HSD_TOBJ_LIGHTMAP_EXT = 0x80,
    HSD_TOBJ_LIGHTMAP_DIFFUSE_AMBIENT =
        HSD_TOBJ_LIGHTMAP_DIFFUSE | HSD_TOBJ_LIGHTMAP_AMBIENT
};

enum HSD_TObjColormapMode {
    HSD_TOBJ_COLORMAP_BLEND = 0x30000,
    HSD_TOBJ_COLORMAP_MODULATE = 0x40000
};

#ifdef __cplusplus
extern "C" {
#endif
void HSD_TObjRemoveAnim(_HSD_TObj *texture);
void HSD_TObjAddAnim(_HSD_TObj *texture, _HSD_TexAnim *animation);
void HSD_TObjReqAnim(_HSD_TObj *texture, f32 frame);
void HSD_TObjAnimAll(_HSD_TObj *tobj);
void HSD_TObjReqAnimAllByFlags(_HSD_TObj *tobj, f32 frame, u32 flags);
void HSD_TObjAddAnimAll(_HSD_TObj *tobj, _HSD_TexAnim *anim);
void HSD_TObjRemoveAnimAll(_HSD_TObj *tobj);
void HSD_TObjAddNext(_HSD_TObj *tobj, _HSD_TObj *next);
void HSD_TObjRemove(_HSD_TObj *tobj);
void HSD_TObjRemoveAll(_HSD_TObj *tobj);
_HSD_TObj *HSD_TObjLoadDesc(_HSD_TObjDesc *desc);
s32 HSD_TObjAssignResources(_HSD_TObj *tobj);
void HSD_TObjSetup(_HSD_TObj *tobj);
void HSD_TObjSetupTextureCoordGen(_HSD_TObj *tobj);
HSD_TObj *_HSD_TObjGetCurrentByType(HSD_TObj *from, u32 mapping);
GXTexMtx HSD_Index2TexMtx(u32 index);
void HSD_TObjSetupVolatileTev(_HSD_TObj *tobj, u32 render_mode);
HSD_ImageDesc *HSD_ImageDescAlloc(void);
void HSD_ImageDescRemove(HSD_ImageDesc *desc);
void HSD_ImageDescFree(HSD_ImageDesc *desc);
#ifdef __cplusplus
}
#endif

#endif
