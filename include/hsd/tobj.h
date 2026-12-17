#ifndef HSD_TOBJ_H
#define HSD_TOBJ_H

#include <types.h>
#include <dolphin/gx/GXEnum.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/mtx.h>
#include <hsd/texp.h>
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

typedef struct _HSD_TlutDesc {
    void *lut;
    GXTlutFmt fmt;
    u32 tlut_name;
    u16 n_entries;
    u16 _pad;
} HSD_TlutDesc;

typedef struct _HSD_LodDesc {
    GXTexFilter minFilter;
    f32 lodBias;
    GXBool biasClamp;
    GXBool doEdgeLOD;
    u16 _pad;
    GXAnisotropy maxAniso;
} HSD_LodDesc;

typedef struct _HSD_TObjTevDesc {
    u8 color_op;
    u8 alpha_op;
    u8 color_bias;
    u8 alpha_bias;
    u8 color_scale;
    u8 alpha_scale;
    u8 color_clamp;
    u8 alpha_clamp;
    u8 color_in[TEV_INPUT_COUNT];
    u8 alpha_in[TEV_INPUT_COUNT];
    GXColor cnst[3];
    u32 flags;
} HSD_TObjTevDesc;

typedef struct _HSD_TObjRotation {
    Vec angles;
    u32 _pad;
} HSD_TObjRotation;

struct _HSD_TObj {
    _HSD_Obj parent;
    _HSD_TObj *mNext;
    GXTexMapID mId;
    GXTexGenSrc mTexGenSrc;
    u32 mTexMtx;
    HSD_TObjRotation mRotate;
    Vec mScale;
    Vec mTranslate;
    GXTexWrapMode mWrapS;
    GXTexWrapMode mWrapT;
    u8 repeat_s;
    u8 repeat_t;
    u16 mTexAnimId;
    u32 mFlags;
    f32 mBlending;
    GXTexFilter mMagFilter;
    HSD_ImageDesc *mImageDesc;
    HSD_TlutDesc *mTlutDesc;
    HSD_LodDesc *mLodDesc;
    _HSD_AObj *mAObj;
    HSD_ImageDesc **imagetbl;
    HSD_TlutDesc **mTlutDescArray;
    u8 mTlutIndex;
    Mtx mMtx;
    GXTexCoordID mTexCoord;
    HSD_TObjTevDesc *mTevDesc;
};

struct _HSD_TexAnim {
    struct _HSD_TexAnim *next;
    s32 id;
    _HSD_AObjDesc *aobjdesc;
    HSD_ImageDesc **imagetbl;
    HSD_TlutDesc **tlutTable;
    u16 _pad14;
    u16 tlutCount;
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
    u32 mTexAnimId;
    GXTexGenSrc mTexGenSrc;
    f32 mRotate[3];
    Vec mScale;
    Vec mTranslate;
    GXTexWrapMode mWrapS;
    GXTexWrapMode mWrapT;
    u8 repeat_s;
    u8 repeat_t;
    u8 mPadding[2];
    u32 mFlags;
    f32 mBlending;
    GXTexFilter mMagFilter;
    HSD_ImageDesc *mImageDesc;
    HSD_TlutDesc *mTlutDesc;
    HSD_LodDesc *mLodDesc;
    HSD_TObjTevDesc *mTevDesc;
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
    HSD_TOBJ_LIGHTMAP_SHADOW = 0x100,
    HSD_TOBJ_LIGHTMAP_DIFFUSE_AMBIENT =
        HSD_TOBJ_LIGHTMAP_DIFFUSE | HSD_TOBJ_LIGHTMAP_AMBIENT
};

#define HSD_TOBJ_LIGHTMAP_MASK                                              \
    (HSD_TOBJ_LIGHTMAP_DIFFUSE_AMBIENT | HSD_TOBJ_LIGHTMAP_SPECULAR |         \
     HSD_TOBJ_LIGHTMAP_EXT | HSD_TOBJ_LIGHTMAP_SHADOW)

#define HSD_TOBJ_COLORMAP_SHIFT 16
#define HSD_TOBJ_COLORMAP_MASK (0xFUL << HSD_TOBJ_COLORMAP_SHIFT)

enum HSD_TObjColormapMode {
    HSD_TOBJ_COLORMAP_PASS_DEFAULT = 0 << HSD_TOBJ_COLORMAP_SHIFT,
    HSD_TOBJ_COLORMAP_LERP_TEX_ALPHA = 1 << HSD_TOBJ_COLORMAP_SHIFT,
    HSD_TOBJ_COLORMAP_LERP_TEX_COLOR = 2 << HSD_TOBJ_COLORMAP_SHIFT,
    HSD_TOBJ_COLORMAP_BLEND = 3 << HSD_TOBJ_COLORMAP_SHIFT,
    HSD_TOBJ_COLORMAP_MODULATE = 4 << HSD_TOBJ_COLORMAP_SHIFT,
    HSD_TOBJ_COLORMAP_REPLACE = 5 << HSD_TOBJ_COLORMAP_SHIFT,
    HSD_TOBJ_COLORMAP_PASS = 6 << HSD_TOBJ_COLORMAP_SHIFT,
    HSD_TOBJ_COLORMAP_ADD = 7 << HSD_TOBJ_COLORMAP_SHIFT,
    HSD_TOBJ_COLORMAP_SUBTRACT = 8 << HSD_TOBJ_COLORMAP_SHIFT
};

#define HSD_TOBJ_ALPHAMAP_SHIFT 20
#define HSD_TOBJ_ALPHAMAP_MASK (0xFUL << HSD_TOBJ_ALPHAMAP_SHIFT)

enum HSD_TObjAlphamapMode {
    HSD_TOBJ_ALPHAMAP_PASS_DEFAULT = 0 << HSD_TOBJ_ALPHAMAP_SHIFT,
    HSD_TOBJ_ALPHAMAP_LERP_TEX_ALPHA = 1 << HSD_TOBJ_ALPHAMAP_SHIFT,
    HSD_TOBJ_ALPHAMAP_BLEND = 2 << HSD_TOBJ_ALPHAMAP_SHIFT,
    HSD_TOBJ_ALPHAMAP_MODULATE = 3 << HSD_TOBJ_ALPHAMAP_SHIFT,
    HSD_TOBJ_ALPHAMAP_REPLACE = 4 << HSD_TOBJ_ALPHAMAP_SHIFT,
    HSD_TOBJ_ALPHAMAP_PASS = 5 << HSD_TOBJ_ALPHAMAP_SHIFT,
    HSD_TOBJ_ALPHAMAP_ADD = 6 << HSD_TOBJ_ALPHAMAP_SHIFT,
    HSD_TOBJ_ALPHAMAP_SUBTRACT = 7 << HSD_TOBJ_ALPHAMAP_SHIFT
};

#define HSD_TOBJ_BUMP 0x01000000UL
#define HSD_TOBJ_MTX_DIRTY 0x80000000UL

#define HSD_TOBJ_TEV_COLOR_ENABLE 0x40000000UL
#define HSD_TOBJ_TEV_ALPHA_ENABLE 0x80000000UL

enum HSD_TObjTevColorInput {
    HSD_TOBJ_TEV_COLOR_CNST0_RGB = 128,
    HSD_TOBJ_TEV_COLOR_CNST0_R,
    HSD_TOBJ_TEV_COLOR_CNST0_G,
    HSD_TOBJ_TEV_COLOR_CNST0_B,
    HSD_TOBJ_TEV_COLOR_CNST0_A,
    HSD_TOBJ_TEV_COLOR_CNST1_RGB,
    HSD_TOBJ_TEV_COLOR_CNST1_A,
    HSD_TOBJ_TEV_COLOR_CNST2_RGB,
    HSD_TOBJ_TEV_COLOR_CNST2_A
};

enum HSD_TObjTevAlphaInput {
    HSD_TOBJ_TEV_ALPHA_CNST0_R = 64,
    HSD_TOBJ_TEV_ALPHA_CNST0_G,
    HSD_TOBJ_TEV_ALPHA_CNST0_B,
    HSD_TOBJ_TEV_ALPHA_CNST0_A,
    HSD_TOBJ_TEV_ALPHA_CNST1_A,
    HSD_TOBJ_TEV_ALPHA_CNST2_A
};

#define HSD_TOBJ_BASE_TLUT 0xFF
#define HSD_TOBJ_NO_TEX_ANIM_ID 0xFFFF

enum HSD_TObjAnimChannel {
    HSD_TOBJ_ANIM_CH_NOOP,
    HSD_TOBJ_ANIM_CH_IMAGE_INDEX,
    HSD_TOBJ_ANIM_CH_TRANSLATE_S,
    HSD_TOBJ_ANIM_CH_TRANSLATE_T,
    HSD_TOBJ_ANIM_CH_SCALE_S,
    HSD_TOBJ_ANIM_CH_SCALE_T,
    HSD_TOBJ_ANIM_CH_ROTATE_X,
    HSD_TOBJ_ANIM_CH_ROTATE_Y,
    HSD_TOBJ_ANIM_CH_ROTATE_Z,
    HSD_TOBJ_ANIM_CH_BLEND,
    HSD_TOBJ_ANIM_CH_TLUT_INDEX,
    HSD_TOBJ_ANIM_CH_LOD_BIAS,
    HSD_TOBJ_ANIM_CH_CNST0_R,
    HSD_TOBJ_ANIM_CH_CNST0_G,
    HSD_TOBJ_ANIM_CH_CNST0_B,
    HSD_TOBJ_ANIM_CH_CNST0_A,
    HSD_TOBJ_ANIM_CH_CNST1_R,
    HSD_TOBJ_ANIM_CH_CNST1_G,
    HSD_TOBJ_ANIM_CH_CNST1_B,
    HSD_TOBJ_ANIM_CH_CNST1_A,
    HSD_TOBJ_ANIM_CH_CNST2_R,
    HSD_TOBJ_ANIM_CH_CNST2_G,
    HSD_TOBJ_ANIM_CH_CNST2_B,
    HSD_TOBJ_ANIM_CH_CNST2_A,
    HSD_TOBJ_ANIM_CH_BLEND_ALT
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
_HSD_TObj *_HSD_TObjGetCurrentByType(_HSD_TObj *from, u32 mapping);
GXTexMtx HSD_Index2TexMtx(u32 index);
void HSD_TObjSetupVolatileTev(_HSD_TObj *tobj, u32 render_mode);
HSD_ImageDesc *HSD_ImageDescAlloc(void);
void HSD_ImageDescRemove(HSD_ImageDesc *desc);
void HSD_ImageDescFree(HSD_ImageDesc *desc);
_HSD_TObj *HSD_TObjAlloc(void);
extern _HSD_TObjInfo hsdTObj;
#ifdef __cplusplus
}
#endif

#endif
