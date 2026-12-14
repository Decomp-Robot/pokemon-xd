#include <GSmaterial.h>
#include <GSlog.h>
#include <GSgfx.h>
#include <GStexture.h>
#include <HSD.h>

struct GSmaterialMObj {
    _HSD_MObj mobj;
    GSmaterial *gsmat;
};

extern "C" {
void _GSmaterialObjInit(void);
_HSD_TExp *_matGSmatObjMakeTExp(_HSD_MObj *mobj, _HSD_TObj *tobj,
                                 _HSD_TExp **list);
void _matGSmatEnableEnvMapExt(GSmaterial *material);
int _matGSmatObjLoad(_HSD_MObj *mobj, _HSD_MObjDesc *desc);

_HSD_MObjInfo _matGSmatObj = {{{_GSmaterialObjInit}}};

void GSmaterialResetTexture(GSmaterial *material)
{
    if (material->mImageDesc != GS_MATERIAL_IMAGEDESC_NONE) {
        HSD_ImageDesc *image = material->mMaterial->mTObj->mImageDesc;
        material->mMaterial->mTObj->mImageDesc = material->mImageDesc;
        HSD_ImageDescRemove(image);
        material->mImageDesc = GS_MATERIAL_IMAGEDESC_NONE;
    }
}

void GSmaterialGetTexture(GSmaterial *material, GStexture *texture)
{
    HSD_ImageDesc *image;

    if (material->mImageDesc != GS_MATERIAL_IMAGEDESC_NONE) {
        image = material->mImageDesc;
    } else {
        image = material->mMaterial->mTObj->mImageDesc;
    }
    texture->mInUse = 0;
    if (image != NULL) {
        GStextureCreateFromMemory(
            texture, image->width, image->height, image->image_ptr,
            GXFmtToGStextureFmt(image->format), GS_TEXTURE_TLUT_FORMAT_NONE,
            image->mipmap);
    }
}

void GSmaterialSetTexture(GSmaterial *material, GStexture *texture)
{
    HSD_ImageDesc *image;

    if (material->mImageDesc == GS_MATERIAL_IMAGEDESC_NONE) {
        material->mImageDesc = material->mMaterial->mTObj->mImageDesc;
        image = HSD_ImageDescAlloc();
    } else {
        image = material->mMaterial->mTObj->mImageDesc;
    }
    if (image != NULL) {
        image->image_ptr = GStextureLockImage(texture, 0);
        image->width = GStextureGetXsize(texture);
        image->height = GStextureGetYsize(texture);
        image->format = GStextureGetGXformat(texture, 1);
        image->mipmap = GStextureGetMiplevels(texture) != 0;
        image->minLOD = 0.0f;
        image->maxLOD = 0.0f;
        GStextureUnlockImage(texture);
        material->mMaterial->mTObj->mImageDesc = image;
    }
}

void GSmaterialGetModulate(GSmaterial *material, GScolor *color)
{
    color->channels.r = material->mModulate.channels.r;
    color->channels.g = material->mModulate.channels.g;
    color->channels.b = material->mModulate.channels.b;
    color->channels.a = material->mModulate.channels.a;
}

static const f32 GS_MATERIAL_ALPHA_MAX = 255.0f;

void GSmaterialResetAlpha(GSmaterial *material)
{
    HSD_MObjSetAlpha(material->mMaterial, material->mSavedAlpha / GS_MATERIAL_ALPHA_MAX);
}

void GSmaterialStoreAlpha(GSmaterial *material)
{
    material->mSavedAlpha = (u8)(material->mMaterial->mMat->alpha * GS_MATERIAL_ALPHA_MAX);
}

void GSmaterialSetEnvMapBlendValue(GSmaterial *material, f32 blend)
{
    _HSD_TObj *envMapTexture = material->mEnvMapTexture;

    material->mEnvMapBlend = blend;
    if (envMapTexture != NULL) {
        envMapTexture->mBlending = blend;
    }
}

void GSmaterialSetEnvMapParams(GSmaterial *material, s32 mode, s32 type,
                               GStexture *texture, f32 blend)
{
    material->mEnvMapMode = mode;
    material->mEnvMapType = type;
    material->mEnvMapBlend = blend;
    material->mEnvMapSource = texture;
}

void GSmaterialSetModulate(GSmaterial *material, GScolor *color)
{
    material->mModulate.channels.r = color->channels.r;
    material->mModulate.channels.g = color->channels.g;
    material->mModulate.channels.b = color->channels.b;
    material->mModulate.channels.a = color->channels.a;
}

void GSmaterialSetColorChannels(GSmaterial *material, GScolor *color)
{
    material->mColorChannels[0] = color->channels.r;
    material->mColorChannels[1] = color->channels.g;
    material->mColorChannels[2] = color->channels.b;
    material->mColorChannels[3] = color->channels.a;
}

void GSmaterialSetAlpha(GSmaterial *material, f32 alpha)
{
    HSD_MObjSetAlpha(material->mMaterial, alpha);
}

u16 GSmaterialGetEnabledExtensions(GSmaterial *material)
{
    return material->mEnabledExtensions;
}

static inline void disableEnvMapExtension(GSmaterial *material)
{
    _HSD_MObj *mobj = material->mMaterial;
    _HSD_TObj *envTObj = material->mEnvMapTexture;
    _HSD_TObj *tobj = mobj->mTObj;
    HSD_ImageDesc *envImage = material->mEnvMapImage;

    if (tobj != NULL && envTObj != NULL) {
        if (tobj == envTObj) {
            mobj->mTObj = envTObj->mNext;
        } else {
            while (tobj != NULL) {
                if (tobj->mNext == envTObj) {
                    tobj->mNext = envTObj->mNext;
                }
                tobj = tobj->mNext;
            }
        }
        if (envImage != NULL) {
            HSD_ImageDescRemove(envImage);
        }
        if (envTObj != NULL) {
            HSD_TObjRemove(envTObj);
        }
    }
    material->mEnvMapSource = NULL;
}

void GSmaterialDisableExtension(GSmaterial *material, u32 extension)
{
    u32 disabled = extension & material->mEnabledExtensions;
    _HSD_MObj *mobj = material->mMaterial;

    if ((disabled & GS_MATERIAL_EXT_MODULATION) != 0) {
        material->mModulate.channels.a = 127;
        material->mModulate.channels.b = 127;
        material->mModulate.channels.g = 127;
        material->mModulate.channels.r = 127;
    }
    if ((disabled & GS_MATERIAL_EXT_COLOR_SWAP) != 0) {
        material->mColorChannels[0] = GX_CH_RED;
        material->mColorChannels[1] = GX_CH_GREEN;
        material->mColorChannels[2] = GX_CH_BLUE;
        material->mColorChannels[3] = GX_CH_ALPHA;
    }
    if ((disabled & GS_MATERIAL_EXT_ENV_MAP) != 0) {
        disableEnvMapExtension(material);
    }
    material->mEnabledExtensions &= ~disabled;
    if (material->mEnabledExtensions == 0) {
        ((GSmaterialMObj *)mobj)->gsmat = NULL;
    }
    HSD_MObjCompileTev(mobj);
}

void GSmaterialEnableExtension(GSmaterial *material, u32 extension)
{
    u32 enabled = extension & ~material->mEnabledExtensions;
    _HSD_MObj *mobj = material->mMaterial;

    if (enabled != 0) {
        ((GSmaterialMObj *)mobj)->gsmat = material;
        if ((enabled & GS_MATERIAL_EXT_ENV_MAP) != 0) {
            _matGSmatEnableEnvMapExt(material);
        }
        material->mEnabledExtensions |= enabled;
        HSD_MObjCompileTev(mobj);
    }
}

u32 GSmaterialGetFlags(GSmaterial *material)
{
    u32 hsdFlags = HSD_MObjGetFlags(material->mMaterial);
    u32 flags = 0;

    if ((hsdFlags & RENDER_DIFFUSE_MAT) != 0) {
        flags |= GS_MATERIAL_RENDER_CONSTANT;
    }
    if ((hsdFlags & RENDER_DIFFUSE_VTX) != 0) {
        flags |= GS_MATERIAL_RENDER_VERTEX;
    }
    if ((hsdFlags & RENDER_DIFFUSE) != 0) {
        flags |= GS_MATERIAL_RENDER_DIFFUSE;
    }
    if ((hsdFlags & RENDER_SPECULAR) != 0) {
        flags |= GS_MATERIAL_RENDER_SPECULAR;
    }
    if ((hsdFlags & RENDER_XLU) != 0) {
        flags |= GS_MATERIAL_RENDER_XLU;
    }
    if ((hsdFlags & RENDER_ALPHA_MAT) != 0) {
        flags |= GS_MATERIAL_RENDER_ALPHA_MATERIAL;
    }
    if ((hsdFlags & RENDER_ALPHA_VTX) != 0) {
        flags |= GS_MATERIAL_RENDER_ALPHA_VERTEX;
    }
    return flags;
}

void GSmaterialResetPEdescr(GSmaterial *material)
{
    HSD_PEDesc *savedPE = material->mPEDesc;

    if (savedPE != GS_MATERIAL_PEDESC_NONE) {
        material->mMaterial->mPEDesc = savedPE;
        material->mPEDesc = GS_MATERIAL_PEDESC_NONE;
    }
}

void GSmaterialSetPEdescr(GSmaterial *material, HSD_PEDesc *descriptor)
{
    if (material->mPEDesc == GS_MATERIAL_PEDESC_NONE) {
        material->mPEDesc = material->mMaterial->mPEDesc;
    } else {
        GSlogWrite("GSmaterialSetPEdescr: Warning: already using a custom description!\n");
    }
    material->mMaterial->mPEDesc = descriptor;
}

void GSmaterialResetFlags(GSmaterial *material)
{
    HSD_MObjClearFlags(material->mMaterial,
                       RENDER_XLU | RENDER_ALPHA_MASK | RENDER_DIFFUSE_MASK |
                           RENDER_DIFFUSE | RENDER_SPECULAR);
    HSD_MObjSetFlags(material->mMaterial, material->mSavedFlags);
    HSD_MObjCompileTev(material->mMaterial);
}

void GSmaterialSetFlags(GSmaterial *material, u32 flags)
{
    u32 hsdFlags;

    material->mSavedFlags = HSD_MObjGetFlags(material->mMaterial);
    HSD_MObjClearFlags(material->mMaterial,
                       RENDER_XLU | RENDER_ALPHA_MASK | RENDER_DIFFUSE_MASK |
                           RENDER_DIFFUSE | RENDER_SPECULAR);
    hsdFlags = 0;
    if ((flags & GS_MATERIAL_RENDER_CONSTANT) != 0) {
        hsdFlags |= RENDER_DIFFUSE_MAT;
    }
    if ((flags & GS_MATERIAL_RENDER_VERTEX) != 0) {
        hsdFlags |= RENDER_DIFFUSE_VTX;
    }
    if ((flags & GS_MATERIAL_RENDER_DIFFUSE) != 0) {
        hsdFlags |= RENDER_DIFFUSE;
    }
    if ((flags & GS_MATERIAL_RENDER_SPECULAR) != 0) {
        hsdFlags |= RENDER_SPECULAR;
    }
    if ((flags & GS_MATERIAL_RENDER_XLU) != 0) {
        hsdFlags |= RENDER_XLU;
    }
    if ((flags & GS_MATERIAL_RENDER_ALPHA_MATERIAL) != 0) {
        hsdFlags |= RENDER_ALPHA_MAT;
    }
    if ((flags & GS_MATERIAL_RENDER_ALPHA_VERTEX) != 0) {
        hsdFlags |= RENDER_ALPHA_VTX;
    }
    HSD_MObjSetFlags(material->mMaterial, hsdFlags);
    HSD_MObjCompileTev(material->mMaterial);
}

void GSmaterialInit(void)
{
    HSD_MObjSetDefaultClass(&_matGSmatObj);
}

void _GSmaterialObjInit(void)
{
    hsdInitClassInfo(&_matGSmatObj.parent, &hsdMObj.parent,
                     "GSmaterial MObj", "GSmaterial MObj",
                     sizeof(_HSD_MObjInfo), sizeof(GSmaterialMObj));
    _matGSmatObj.load = _matGSmatObjLoad;
    _matGSmatObj.makeTExp = _matGSmatObjMakeTExp;
}

_HSD_TExp *_matGSmatObjMakeTExp(_HSD_MObj *mobj, _HSD_TObj *tobj,
                                 _HSD_TExp **list)
{
    _HSD_TExp *node;
    _HSD_TExp *texp;
    GSmaterial *material;

    texp = hsdMObj.makeTExp(mobj, tobj, list);
    material = ((GSmaterialMObj *)mobj)->gsmat;

    if (material == NULL) {
        return texp;
    }
    if ((material->mEnabledExtensions & GS_MATERIAL_EXT_COLOR_SWAP) != 0) {
        node = texp;
        while (node != NULL) {
            if (HSD_TExpGetType(node) == HSD_TE_TEV) {
                HSD_TExpColorSwap(node,
                                  (GXTevColorChan)material->mColorChannels[0],
                                  (GXTevColorChan)material->mColorChannels[1],
                                  (GXTevColorChan)material->mColorChannels[2],
                                  (GXTevColorChan)material->mColorChannels[3]);
            }
            node = node->head.mNext;
        }
    }
    if ((material->mEnabledExtensions & GS_MATERIAL_EXT_MODULATION) != 0) {
        _HSD_TExp *color;
        _HSD_TExp *tev;
        _HSD_TExp *alpha;

        color = HSD_TExpCnst(&material->mModulate, HSD_TE_RGB, HSD_TE_U8, list);
        alpha = HSD_TExpCnst(&material->mModulate.channels.a, HSD_TE_X, HSD_TE_U8, list);
        tev = HSD_TExpTev(list);

        HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, GX_TRUE);
        HSD_TExpColorIn(tev, HSD_TE_END, NULL, HSD_TE_RGB, color,
                         HSD_TE_RGB, texp, HSD_TE_END, NULL);
        HSD_TExpAlphaOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpAlphaIn(tev, HSD_TE_END, NULL, HSD_TE_A, alpha,
                         HSD_TE_A, texp, HSD_TE_END, NULL);
        texp = tev;
    }
    return texp;
}

void _matGSmatEnableEnvMapExt(GSmaterial *material)
{
    _HSD_TObj *tobj;
    GStexture *texture = material->mEnvMapSource;
    _HSD_MObj *mobj;
    HSD_ImageDesc *image;
    _HSD_TObj *envTObj;

    if (texture != NULL) {
        mobj = material->mMaterial;
        static _HSD_TObjDesc tobjdesc = {
            NULL, NULL, 0, GX_TG_TEX0, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f},
            {0.0f, 0.0f, 0.0f}, GX_CLAMP, GX_CLAMP, 1, 1, {0, 0}, 0, 0.5f, GX_LINEAR, NULL,
            NULL, NULL, NULL
        };

        image = HSD_ImageDescAlloc();
        tobjdesc.mFlags = HSD_TOBJ_LIGHTMAP_EXT;
        tobjdesc.mBlending = material->mEnvMapBlend;
        switch (material->mEnvMapMode) {
        case GS_MATERIAL_ENV_MODE_GRADATION:
            tobjdesc.mFlags |= HSD_TOBJ_COORD_GRADATION;
            break;
        case GS_MATERIAL_ENV_MODE_REFLECTION:
            tobjdesc.mFlags |= HSD_TOBJ_COORD_REFLECTION;
            break;
        case GS_MATERIAL_ENV_MODE_BACKLIGHT:
        default:
            tobjdesc.mFlags |= HSD_TOBJ_COORD_BACKLIGHT;
            break;
        }
        if (material->mEnvMapType == GS_MATERIAL_ENV_MAP_MODULATE) {
            tobjdesc.mFlags |= HSD_TOBJ_COLORMAP_MODULATE;
        } else {
            tobjdesc.mFlags |= HSD_TOBJ_COLORMAP_BLEND;
        }
        image->image_ptr = GStextureLockImage(texture, 0);
        image->width = GStextureGetXsize(texture);
        image->height = GStextureGetYsize(texture);
        image->format = GStextureGetGXformat(texture, 1);
        switch (image->format) {
        case GX_TF_I4:
        case GX_TF_I8:
        case GX_TF_IA4:
        case GX_TF_IA8:
        case GX_TF_RGB565:
        case GX_TF_RGB5A3:
        case GX_TF_RGBA8:
        case GX_TF_CMPR:
            break;
        default:
            GSlogWrite("GSmaterial: Unsupported texture format for environment map!\n");
            HSD_ImageDescRemove(image);
            HSD_ImageDescFree(image);
            GSmaterialDisableExtension(material, GS_MATERIAL_EXT_ENV_MAP);
            return;
        }
        image->mipmap = GStextureGetMiplevels(texture) != 0;
        image->minLOD = 0.0f;
        image->maxLOD = 0.0f;
        tobjdesc.mImageDesc = image;
        envTObj = HSD_TObjLoadDesc(&tobjdesc);
        tobj = HSD_MObjGetTObj(mobj);
        if (tobj != NULL) {
            while (tobj->mNext != NULL) {
                tobj = tobj->mNext;
            }
            HSD_MObjAddTObjNext(mobj, tobj, envTObj);
        } else {
            HSD_MObjAddTObj(mobj, envTObj);
        }
        material->mEnvMapTexture = envTObj;
        material->mEnvMapImage = image;
        GStextureUnlockImage(texture);
        return;
    }
    GSlogWrite("GSmaterial: Error creating environment map: no texture defined!\n");
    GSmaterialDisableExtension(material, GS_MATERIAL_EXT_ENV_MAP);
}

int _matGSmatObjLoad(_HSD_MObj *mobj, _HSD_MObjDesc *desc)
{
    int result = hsdMObj.load(mobj, desc);

    if (result != 0) {
        return result;
    }
    ((GSmaterialMObj *)mobj)->gsmat = NULL;
    return 0;
}
}
