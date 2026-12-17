#include <math.h>
#include <string.h>
#include <dolphin/gx/GXTexture.h>
#include <dolphin/gx/GXTransform.h>
#include <dolphin/mtx.h>
#include <dolphin/os.h>
#include <hsd/aobj.h>
#include <hsd/assert.h>
#include <hsd/class.h>
#include <hsd/cobj.h>
#include <hsd/debug.h>
#include <hsd/lobj.h>
#include <hsd/memory.h>
#include <hsd/mtx.h>
#include <hsd/tev.h>
#include <hsd/texp.h>
#include <hsd/tobj.h>

#define TOBJ_SMALL_TLUT_MAX_ENTRIES 256
#define TOBJ_SCALE_EPSILON 1e-10f
#define TOBJ_TEV_CHANNEL_MAX 255.0f
#define TOBJ_BUMP_LIGHT_COUNT (GX_TG_BUMP7 - GX_TG_BUMP0 + 1)
#define TOBJ_BUMP_TEXCOORD_COUNT 2
#define TOBJ_BUMP_MAP_BUDGET_REDUCTION 2
#define TOBJ_TEV_STAGE_UNASSIGNED ((GXTevStageID)-1)
#define TOBJ_MIN_FILTER_BASE_MASK 0x1
#define TEV_CONFIG_EXPLICIT 1

void TObjInfoInit(void);
void TObjAmnesia(_HSD_ClassInfo *info);
void TObjRelease(void *object);
int TObjInit(void *object);
void TObjSetupMtx(_HSD_TObj *tobj);
void MakeTextureMtx(_HSD_TObj *tobj);
int TObjLoad(_HSD_TObj *tobj, _HSD_TObjDesc *desc);
void TObjMakeTExp(_HSD_TObj *tobj, u32 lightmap, u32 processed,
                         _HSD_TExp **color, _HSD_TExp **alpha,
                         _HSD_TExp **list);
void TObjUpdateFunc(void *object, u32 channel, HSD_ObjData *value);
void MakeColorGenTExp(u32 lightmap, _HSD_TObj *tobj,
                             _HSD_TExp **color_out, _HSD_TExp **alpha_out,
                             _HSD_TExp **list, u32 processed);

_HSD_TObjInfo hsdTObj = { { { TObjInfoInit } } };
static _HSD_TObj *tobj_head;
static _HSD_ClassInfo *default_class;

static inline void TObjLoadZeroHighlightMtx(_HSD_TObj *tobj)
{
    static Mtx zero = {
        { 0.0f, 0.0f, 0.0f, 1.0f },
        { 0.0f, 0.0f, 0.0f, 1.0f },
        { 0.0f, 0.0f, 0.0f, 0.0f }
    };

    GXLoadTexMtxImm(zero, tobj->mTexMtx, GX_MTX3x4);
}

static inline GXTexGenType TObjBumpFuncForLight(int light_index)
{
    static GXTexGenType bump_func_by_light[TOBJ_BUMP_LIGHT_COUNT] = {
        GX_TG_BUMP0, GX_TG_BUMP1, GX_TG_BUMP2, GX_TG_BUMP3,
        GX_TG_BUMP4, GX_TG_BUMP5, GX_TG_BUMP6, GX_TG_BUMP7
    };

    return bump_func_by_light[light_index];
}

static inline void TObjSetupShadowTev(_HSD_TObj *tobj)
{
    static HSD_TevDesc tevdesc = {
        NULL, TEV_CONFIG_EXPLICIT, TOBJ_TEV_STAGE_UNASSIGNED, GX_TEXCOORD_NULL,
        GX_TEXMAP_NULL, GX_COLOR_NULL,
        { { GX_TEV_ADD, GX_CC_ZERO, GX_CC_CPREV,
            GX_CC_TEXC, GX_CC_ZERO, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE,
            GX_TEVPREV, GX_TEV_ADD, GX_CA_ZERO, GX_CA_ZERO,
            GX_CA_ZERO, GX_CA_APREV, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE,
            GX_TEVPREV } },
        0, GX_TEV_SWAP0, GX_TEV_SWAP0, GX_TEV_KCSEL_1, GX_TEV_KASEL_1,
        GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA
    };

    tevdesc.stage = HSD_StateAssignTev();
    tevdesc.coord = tobj->mTexCoord;
    tevdesc.map = tobj->mId;
    HSD_SetupTevStage(&tevdesc);
}

static inline void TObjSetupBumpTev(_HSD_TObj *tobj)
{
    static HSD_TevDesc tevdesc = {
        NULL, TEV_CONFIG_EXPLICIT, TOBJ_TEV_STAGE_UNASSIGNED, GX_TEXCOORD_NULL,
        GX_TEXMAP_NULL, GX_COLOR0A0,
        { { GX_TEV_SUB, GX_CC_ZERO, GX_CC_TEXC,
            GX_CC_RASC, GX_CC_CPREV, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE,
            GX_TEVPREV, GX_TEV_SUB, GX_CA_ZERO, GX_CA_ZERO,
            GX_CA_ZERO, GX_CA_APREV, GX_CS_SCALE_1, GX_TB_ZERO, GX_TRUE,
            GX_TEVPREV } },
        0, GX_TEV_SWAP0, GX_TEV_SWAP0, GX_TEV_KCSEL_1, GX_TEV_KASEL_1,
        GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA
    };

    tevdesc.stage = HSD_StateAssignTev();
    tevdesc.coord = tobj->mTexCoord;
    tevdesc.map = tobj->mId;
    tevdesc.u.tevconf.color_op = GX_TEV_ADD;
    tevdesc.u.tevconf.alpha_op = GX_TEV_ADD;
    tevdesc.u.tevconf.color_clamp = GX_FALSE;
    HSD_SetupTevStage(&tevdesc);

    tevdesc.stage = HSD_StateAssignTev();
    tevdesc.coord = tobj->mTexCoord + 1;
    tevdesc.u.tevconf.color_op = GX_TEV_SUB;
    tevdesc.u.tevconf.alpha_op = GX_TEV_SUB;
    tevdesc.u.tevconf.color_clamp = GX_TRUE;
    HSD_SetupTevStage(&tevdesc);
}

static inline HSD_LodDesc *TObjGetLodDesc(_HSD_TObj *tobj)
{
    static HSD_LodDesc default_lod = {
        GX_LIN_MIP_LIN, 0.0f, GX_FALSE, GX_FALSE, 0, GX_ANISO_1
    };

    return tobj->mLodDesc != NULL ? tobj->mLodDesc : &default_lod;
}

void TObjInfoInit(void)
{
    hsdInitClassInfo(&hsdTObj.parent, &hsdObj, "sysdolphin_base_library",
                     "hsd_tobj", sizeof(_HSD_TObjInfo), sizeof(_HSD_TObj));
    hsdTObj.parent.init = TObjInit;
    hsdTObj.parent.release = TObjRelease;
    hsdTObj.parent.amnesia = TObjAmnesia;
    hsdTObj.load = TObjLoad;
    hsdTObj.makeTExp = TObjMakeTExp;
    hsdTObj.makeMtx = MakeTextureMtx;
    hsdTObj.update = TObjUpdateFunc;
}

void TObjAmnesia(_HSD_ClassInfo *info)
{
    if (info == default_class)
        default_class = NULL;
    if (info == &hsdTObj.parent)
        tobj_head = NULL;
    hsdTObj.parent.head.parent->amnesia(info);
}

static inline void TObjFreeTlutDesc(HSD_TlutDesc *desc)
{
    if (desc != NULL)
        hsdFreeMemPiece(desc, sizeof(HSD_TlutDesc));
}

void TObjRelease(void *object)
{
    _HSD_TObj *tobj = object;
    int i;

    HSD_AObjRemove(tobj->mAObj);
    TObjFreeTlutDesc(tobj->mTlutDesc);
    if (tobj->mTevDesc != NULL)
        hsdFreeMemPiece(tobj->mTevDesc, sizeof(HSD_TObjTevDesc));
    if (tobj->mTlutDescArray != NULL) {
        for (i = 0; tobj->mTlutDescArray[i] != NULL; i++) {
            TObjFreeTlutDesc(tobj->mTlutDescArray[i]);
        }
        HSD_Free(tobj->mTlutDescArray);
    }
    hsdTObj.parent.head.parent->release(object);
}

int TObjInit(void *object)
{
    _HSD_TObj *tobj = object;
    int result = hsdTObj.parent.head.parent->init(object);

    if (result >= 0) {
        tobj->mTexAnimId = HSD_TOBJ_NO_TEX_ANIM_ID;
        return 0;
    }
    return result;
}

void HSD_ImageDescRemove(HSD_ImageDesc *desc)
{
    hsdFreeMemPiece(desc, sizeof(HSD_ImageDesc));
}

void HSD_ImageDescFree(HSD_ImageDesc *desc)
{
    hsdFreeMemPiece(desc, sizeof(HSD_ImageDesc));
}

HSD_ImageDesc *HSD_ImageDescAlloc(void)
{
    HSD_ImageDesc *idesc = hsdAllocMemPiece(sizeof(HSD_ImageDesc));

    HSD_ASSERTLINE(2290, idesc);
    memset(idesc, 0, sizeof(HSD_ImageDesc));
    return idesc;
}

static HSD_TObjTevDesc *TObjDupTevDesc(HSD_TObjTevDesc *src)
{
    HSD_TObjTevDesc *tev;

    if (src != NULL) {
        tev = hsdAllocMemPiece(sizeof(HSD_TObjTevDesc));
        HSD_ASSERTLINE(2247, tev);
        memset(tev, 0, sizeof(HSD_TObjTevDesc));
        memcpy(tev, src, sizeof(HSD_TObjTevDesc));
    } else {
        tev = NULL;
    }
    return tev;
}

static HSD_TlutDesc *TObjDupTlutDesc(HSD_TlutDesc *src)
{
    HSD_TlutDesc *tlut;

    if (src != NULL) {
        tlut = hsdAllocMemPiece(sizeof(HSD_TlutDesc));
        HSD_ASSERTLINE(2204, tlut);
        memset(tlut, 0, sizeof(HSD_TlutDesc));
        memcpy(tlut, src, sizeof(HSD_TlutDesc));
    } else {
        tlut = NULL;
    }
    return tlut;
}

static inline int TObjGetDiffuseLightIndex(void)
{
    u32 mask;
    int light;

    mask = HSD_LObjGetLightMaskDiffuse();
    for (light = 0; light < TOBJ_BUMP_LIGHT_COUNT; light++) {
        if ((mask & (GX_LIGHT0 << light)) != 0)
            break;
    }
    if (light >= TOBJ_BUMP_LIGHT_COUNT)
        light = 0;
    return light;
}

static inline int TObjTlutEntryCountDiffers(HSD_TlutDesc *loaded, HSD_TlutDesc *tlut)
{
    int counts_differ;

    counts_differ = 1;
    if (loaded->n_entries == tlut->n_entries)
        counts_differ = 0;
    return counts_differ;
}

_HSD_TObj *HSD_TObjAlloc(void)
{
    _HSD_TObj *new = hsdNew(default_class != NULL ? default_class
                                                  : &hsdTObj.parent);

    HSD_ASSERTLINE(2175, new);
    return new;
}

void HSD_TObjAddNext(_HSD_TObj *tobj, _HSD_TObj *next)
{
    if (tobj == NULL || next == NULL)
        return;
    next->mNext = tobj->mNext;
    tobj->mNext = next;
}

static inline void TObjRemoveObject(_HSD_TObj *tobj)
{
    if (tobj != NULL) {
        tobj->parent.class_info->release(tobj);
        tobj->parent.class_info->destroy(tobj);
    }
}

void HSD_TObjRemoveAll(_HSD_TObj *tobj)
{
    _HSD_TObj *next;

    while (tobj != NULL) {
        next = tobj->mNext;
        TObjRemoveObject(tobj);
        tobj = next;
    }
}

void HSD_TObjRemove(_HSD_TObj *tobj)
{
    TObjRemoveObject(tobj);
}

static void TObjIndexError(int line)
{
    HSD_ASSERTLINE(line, 0);
}

static inline GXTexMapID HSD_Index2TexMap(u32 index)
{
    switch (index) {
    case 0:
        return GX_TEXMAP0;
    case 1:
        return GX_TEXMAP1;
    case 2:
        return GX_TEXMAP2;
    case 3:
        return GX_TEXMAP3;
    case 4:
        return GX_TEXMAP4;
    case 5:
        return GX_TEXMAP5;
    case 6:
        return GX_TEXMAP6;
    case 7:
        return GX_TEXMAP7;
    default:
        TObjIndexError(2050);
        return GX_TEXMAP0;
    }
}

static inline GXTexCoordID HSD_Index2TexCoord(u32 index)
{
    switch (index) {
    case 0:
        return GX_TEXCOORD0;
    case 1:
        return GX_TEXCOORD1;
    case 2:
        return GX_TEXCOORD2;
    case 3:
        return GX_TEXCOORD3;
    case 4:
        return GX_TEXCOORD4;
    case 5:
        return GX_TEXCOORD5;
    case 6:
        return GX_TEXCOORD6;
    case 7:
        return GX_TEXCOORD7;
    default:
        TObjIndexError(1935);
        return GX_TEXCOORD0;
    }
}

GXTexMtx HSD_Index2TexMtx(u32 index)
{
    switch (index) {
    case 0:
        return GX_TEXMTX0;
    case 1:
        return GX_TEXMTX1;
    case 2:
        return GX_TEXMTX2;
    case 3:
        return GX_TEXMTX3;
    case 4:
        return GX_TEXMTX4;
    case 5:
        return GX_TEXMTX5;
    case 6:
        return GX_TEXMTX6;
    case 7:
        return GX_TEXMTX7;
    case 8:
        return GX_TEXMTX8;
    case 9:
        return GX_TEXMTX9;
    case 10:
        return GX_IDENTITY;
    default:
        OSReport("texmtx index exceed hardware limit (%d).\n", index);
        HSD_Panic(__FILE__, 2012, "");
        return GX_IDENTITY;
    }
}

static inline GXPTTexMtx HSD_Index2PTTexMtx(GXTexMapID id)
{
    switch (id) {
    case GX_TEXMAP0:
        return GX_PTTEXMTX0;
    case GX_TEXMAP1:
        return GX_PTTEXMTX1;
    case GX_TEXMAP2:
        return GX_PTTEXMTX2;
    case GX_TEXMAP3:
        return GX_PTTEXMTX3;
    case GX_TEXMAP4:
        return GX_PTTEXMTX4;
    case GX_TEXMAP5:
        return GX_PTTEXMTX5;
    case GX_TEXMAP6:
        return GX_PTTEXMTX6;
    case GX_TEXMAP7:
        return GX_PTTEXMTX7;
    default:
        HSD_Panic(__FILE__, 595, "unexpected texmap id.\n");
        return 0;
    }
}



void HSD_TObjSetup(_HSD_TObj *tobj)
{
    GXTexObj texobj;
    GXTlutObj tlutobj;
    HSD_TlutDesc *loaded[GX_MAX_TEXMAP];
    HSD_LodDesc *lod;
    int num_loaded = 0;
    u32 next_tlut_small = GX_TLUT0;
    u32 next_tlut_large = GX_BIGTLUT0;
    HSD_ImageDesc *imagedesc;
    GXTexFilter min_filt;
    HSD_TlutDesc *tlut;
    _HSD_TObj *it;
    s32 texgen_count;
    int i;

    tobj_head = tobj;
    if (tobj == NULL)
        return;

    texgen_count = HSD_TObjAssignResources(tobj);
    if (texgen_count > 0)
        HSD_StateRegisterTexGen(HSD_Index2TexCoord(texgen_count - 1));

    for (it = tobj; it != NULL; it = it->mNext) {
        imagedesc = it->mImageDesc;
        if (it->mId == GX_TEXMAP_NULL)
            continue;

        TObjSetupMtx(it);

        HSD_ASSERTLINE(1713, imagedesc);
        HSD_ASSERTLINE(1714, imagedesc->image_ptr);

        lod = TObjGetLodDesc(it);
        min_filt = lod->minFilter;

        switch (imagedesc->format) {
        case GX_TF_C4:
        case GX_TF_C8:
        case GX_TF_C14X2:
            if (it->mTlutIndex != HSD_TOBJ_BASE_TLUT)
                tlut = it->mTlutDescArray[it->mTlutIndex];
            else
                tlut = it->mTlutDesc;
            HSD_ASSERTLINE(1730, tlut);
            for (i = 0; i < num_loaded; i++) {
                if (!TObjTlutEntryCountDiffers(loaded[i], tlut))
                    break;
            }
            if (i < num_loaded) {
                tlut->tlut_name = loaded[i]->tlut_name;
            } else if (num_loaded < GX_MAX_TEXMAP) {
                if (tlut->n_entries > TOBJ_SMALL_TLUT_MAX_ENTRIES)
                    tlut->tlut_name = next_tlut_large++;
                else
                    tlut->tlut_name = next_tlut_small++;
                GXInitTlutObj(&tlutobj, tlut->lut, tlut->fmt, tlut->n_entries);
                GXLoadTlut(&tlutobj, tlut->tlut_name);
                loaded[num_loaded++] = tlut;
            } else {
                tlut->tlut_name = GX_TLUT0;
            }
            GXInitTexObjCI(&texobj, imagedesc->image_ptr, imagedesc->width,
                           imagedesc->height, imagedesc->format, it->mWrapS,
                           it->mWrapT, imagedesc->mipmap != 0, tlut->tlut_name);
            if (min_filt == GX_LIN_MIP_LIN)
                min_filt = GX_LIN_MIP_NEAR;
            break;
        case GX_TF_I4:
        case GX_TF_I8:
        case GX_TF_IA4:
        case GX_TF_IA8:
        case GX_TF_RGB565:
        case GX_TF_RGB5A3:
        case GX_TF_RGBA8:
        case GX_TF_CMPR:
            GXInitTexObj(&texobj, imagedesc->image_ptr, imagedesc->width,
                         imagedesc->height, imagedesc->format, it->mWrapS,
                         it->mWrapT, imagedesc->mipmap != 0);
            break;
        default:
            HSD_ASSERTLINE(1790, 0);
            break;
        }

        if (imagedesc->mipmap == 0)
            min_filt &= TOBJ_MIN_FILTER_BASE_MASK;
        GXInitTexObjLOD(&texobj, min_filt, it->mMagFilter, imagedesc->minLOD,
                        imagedesc->maxLOD, lod->lodBias, lod->biasClamp,
                        lod->doEdgeLOD, lod->maxAniso);
        GXLoadTexObj(&texobj, it->mId);
    }
}

s32 HSD_TObjAssignResources(_HSD_TObj *tobj)
{
    u32 texmap_cnt = 0;
    u32 texgen_cnt = 0;
    u32 texmap_limit = GX_MAX_TEXMAP;
    _HSD_TObj *bump = NULL;
    _HSD_TObj *toon = NULL;
    _HSD_TObj *it;
    enum HSD_TObjCoordMode mode;

    if (tobj == NULL)
        return 0;

    for (it = tobj; it != NULL; it = it->mNext) {
        if ((it->mFlags & HSD_TOBJ_COORD_MASK) == HSD_TOBJ_COORD_TOON)
            toon = it;
        else if (it->mFlags & HSD_TOBJ_BUMP)
            bump = it;
    }
    if (toon != NULL)
        texmap_limit = GX_MAX_TEXMAP - 1;
    if (bump != NULL)
        texmap_limit -= TOBJ_BUMP_MAP_BUDGET_REDUCTION;

    for (it = tobj; it != NULL; it = it->mNext) {
        if ((it->mFlags & HSD_TOBJ_COORD_MASK) == HSD_TOBJ_COORD_TOON) {
            if (it != toon)
                it->mId = GX_TEXMAP_NULL;
            continue;
        }
        if (it->mFlags & HSD_TOBJ_BUMP) {
            if (it != bump)
                it->mId = GX_TEXMAP_NULL;
            continue;
        }
        if (texmap_cnt < texmap_limit) {
            it->mId = HSD_Index2TexMap(texmap_cnt++);
            it->mTexMtx = HSD_Index2PTTexMtx(it->mId);
            mode = it->mFlags & HSD_TOBJ_COORD_MASK;
            switch (mode) {
            case HSD_TOBJ_COORD_REFLECTION:
            case HSD_TOBJ_COORD_HIGHLIGHT:
            case HSD_TOBJ_COORD_SHADOW:
            case HSD_TOBJ_COORD_GRADATION:
            case HSD_TOBJ_COORD_BACKLIGHT:
                it->mTexCoord = HSD_Index2TexCoord(texgen_cnt++);
                break;
            default:
                break;
            }
        } else {
            it->mId = GX_TEXMAP_NULL;
        }
    }

    for (it = tobj; it != NULL; it = it->mNext) {
        if (it->mId == GX_TEXMAP_NULL)
            continue;
        if (it->mFlags & HSD_TOBJ_BUMP)
            continue;
        mode = it->mFlags & HSD_TOBJ_COORD_MASK;
        switch (mode) {
        case HSD_TOBJ_COORD_UV:
            it->mTexCoord = HSD_Index2TexCoord(texgen_cnt++);
            break;
        default:
            break;
        }
    }

    if (bump != NULL) {
        bump->mId = HSD_Index2TexMap(texmap_cnt++);
        bump->mTexMtx = GX_TEXMTX9;
        bump->mTexCoord = HSD_Index2TexCoord(texgen_cnt);
        texgen_cnt += TOBJ_BUMP_TEXCOORD_COUNT;
    }

    if (toon != NULL) {
        toon->mId = HSD_Index2TexMap(texmap_cnt);
        toon->mTexCoord = HSD_Index2TexCoord(texgen_cnt++);
    }
    return texgen_cnt;
}

void TObjMakeTExp(_HSD_TObj *tobj, u32 lightmap, u32 processed,
                         _HSD_TExp **color, _HSD_TExp **alpha,
                         _HSD_TExp **list)
{
    _HSD_TExp *tev;
    int prev_processed = (processed & (tobj->mFlags & HSD_TOBJ_LIGHTMAP_MASK)) != 0;
    _HSD_TExp *color_gen = HSD_TEXP_TEX;
    _HSD_TExp *alpha_gen = HSD_TEXP_TEX;
    _HSD_TExp *cnst;

    tev = HSD_TExpTev(list);

    if (tobj->mTevDesc != NULL &&
        (tobj->mTevDesc->flags & (HSD_TOBJ_TEV_COLOR_ENABLE | HSD_TOBJ_TEV_ALPHA_ENABLE)) != 0)
        MakeColorGenTExp(lightmap, tobj, &color_gen, &alpha_gen, list,
                         prev_processed);

    HSD_TExpOrder(tev, tobj, GX_COLOR_NULL);

    switch (tobj->mFlags & HSD_TOBJ_COLORMAP_MASK) {
    case HSD_TOBJ_COLORMAP_LERP_TEX_ALPHA:
        HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpColorIn(tev, HSD_TE_RGB, *color, HSD_TE_RGB, color_gen,
                        HSD_TE_A, alpha_gen, HSD_TE_0, NULL);
        break;
    case HSD_TOBJ_COLORMAP_LERP_TEX_COLOR:
        HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpColorIn(tev, HSD_TE_RGB, *color, HSD_TE_RGB, color_gen,
                        HSD_TE_RGB, color_gen, HSD_TE_0, NULL);
        break;
    case HSD_TOBJ_COLORMAP_BLEND:
        cnst = HSD_TExpCnst(&tobj->mBlending, HSD_TE_X, HSD_TE_F32, list);
        HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpColorIn(tev, HSD_TE_RGB, *color, HSD_TE_RGB, color_gen,
                        HSD_TE_X, cnst, HSD_TE_0, NULL);
        break;
    case HSD_TOBJ_COLORMAP_MODULATE:
        HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpColorIn(tev, HSD_TE_0, NULL, HSD_TE_RGB, *color, HSD_TE_RGB,
                        color_gen, HSD_TE_0, NULL);
        break;
    case HSD_TOBJ_COLORMAP_REPLACE:
        HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpColorIn(tev, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL,
                        HSD_TE_RGB, color_gen);
        break;
    case HSD_TOBJ_COLORMAP_PASS:
    case HSD_TOBJ_COLORMAP_PASS_DEFAULT:
        HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpColorIn(tev, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL,
                        HSD_TE_RGB, *color);
        break;
    case HSD_TOBJ_COLORMAP_ADD:
        HSD_TExpColorOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpColorIn(tev, HSD_TE_RGB, color_gen, HSD_TE_0, NULL, HSD_TE_0,
                        NULL, HSD_TE_RGB, *color);
        break;
    case HSD_TOBJ_COLORMAP_SUBTRACT:
        HSD_TExpColorOp(tev, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpColorIn(tev, HSD_TE_RGB, color_gen, HSD_TE_0, NULL, HSD_TE_0,
                        NULL, HSD_TE_RGB, *color);
        break;
    default:
        HSD_ASSERTLINE(1503, 0);
        break;
    }
    *color = tev;
    if (prev_processed)
        return;

    switch (tobj->mFlags & HSD_TOBJ_ALPHAMAP_MASK) {
    case HSD_TOBJ_ALPHAMAP_LERP_TEX_ALPHA:
        HSD_TExpAlphaOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpAlphaIn(tev, HSD_TE_A, *alpha, HSD_TE_A, alpha_gen, HSD_TE_A,
                        alpha_gen, HSD_TE_0, NULL);
        break;
    case HSD_TOBJ_ALPHAMAP_BLEND:
        cnst = HSD_TExpCnst(&tobj->mBlending, HSD_TE_X, HSD_TE_F32, list);
        HSD_TExpAlphaOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpAlphaIn(tev, HSD_TE_A, *alpha, HSD_TE_A, alpha_gen, HSD_TE_X,
                        cnst, HSD_TE_0, NULL);
        break;
    case HSD_TOBJ_ALPHAMAP_MODULATE:
        HSD_TExpAlphaOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpAlphaIn(tev, HSD_TE_0, NULL, HSD_TE_A, *alpha, HSD_TE_A,
                        alpha_gen, HSD_TE_0, NULL);
        break;
    case HSD_TOBJ_ALPHAMAP_REPLACE:
        HSD_TExpAlphaOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpAlphaIn(tev, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL,
                        HSD_TE_A, alpha_gen);
        break;
    case HSD_TOBJ_ALPHAMAP_PASS:
    case HSD_TOBJ_ALPHAMAP_PASS_DEFAULT:
        HSD_TExpAlphaOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpAlphaIn(tev, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0, NULL,
                        HSD_TE_A, *alpha);
        break;
    case HSD_TOBJ_ALPHAMAP_ADD:
        HSD_TExpAlphaOp(tev, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpAlphaIn(tev, HSD_TE_A, alpha_gen, HSD_TE_0, NULL, HSD_TE_0,
                        NULL, HSD_TE_A, *alpha);
        break;
    case HSD_TOBJ_ALPHAMAP_SUBTRACT:
        HSD_TExpAlphaOp(tev, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE);
        HSD_TExpAlphaIn(tev, HSD_TE_A, alpha_gen, HSD_TE_0, NULL, HSD_TE_0,
                        NULL, HSD_TE_A, *alpha);
        break;
    default:
        HSD_ASSERTLINE(1561, 0);
        break;
    }
    *alpha = tev;
}

void MakeColorGenTExp(u32 lightmap, _HSD_TObj *tobj,
                             _HSD_TExp **color_out, _HSD_TExp **alpha_out,
                             _HSD_TExp **list, u32 processed)
{
    HSD_TObjTevDesc *desc = tobj->mTevDesc;
    const u8 *color_selectors = desc->color_in;
    const u8 *alpha_selectors = desc->alpha_in;
    int i;
    _HSD_TExp *const0_rgb;
    _HSD_TExp *const0_r;
    _HSD_TExp *const0_g;
    _HSD_TExp *const0_b;
    _HSD_TExp *const0_a;
    _HSD_TExp *const1_rgb;
    _HSD_TExp *const1_a;
    _HSD_TExp *const2_rgb;
    _HSD_TExp *const2_a;
    _HSD_TExp *const_stage;
    _HSD_TExp *tev;
    int needs_const0_rgb = 0;
    int needs_const0_r = 0;
    int needs_const0_g = 0;
    int needs_const0_b = 0;
    int needs_const0_a = 0;
    int needs_const1_rgb = 0;
    int needs_const1_a = 0;
    int needs_const2_rgb = 0;
    int needs_const2_a = 0;

    for (i = 0; i < TEV_INPUT_COUNT; i++) {
        switch (color_selectors[i]) {
        case HSD_TOBJ_TEV_COLOR_CNST0_RGB:
            needs_const0_rgb = 1;
            break;
        case HSD_TOBJ_TEV_COLOR_CNST0_R:
            needs_const0_r = 1;
            break;
        case HSD_TOBJ_TEV_COLOR_CNST0_G:
            needs_const0_g = 1;
            break;
        case HSD_TOBJ_TEV_COLOR_CNST0_B:
            needs_const0_b = 1;
            break;
        case HSD_TOBJ_TEV_COLOR_CNST0_A:
            needs_const0_a = 1;
            break;
        case HSD_TOBJ_TEV_COLOR_CNST1_RGB:
            needs_const1_rgb = 1;
            break;
        case HSD_TOBJ_TEV_COLOR_CNST1_A:
            needs_const1_a = 1;
            break;
        case HSD_TOBJ_TEV_COLOR_CNST2_RGB:
            needs_const2_rgb = 1;
            break;
        case HSD_TOBJ_TEV_COLOR_CNST2_A:
            needs_const2_a = 1;
            break;
        }
    }

    for (i = 0; i < TEV_INPUT_COUNT; i++) {
        switch (alpha_selectors[i]) {
        case HSD_TOBJ_TEV_ALPHA_CNST0_R:
            needs_const0_r = 1;
            break;
        case HSD_TOBJ_TEV_ALPHA_CNST0_G:
            needs_const0_g = 1;
            break;
        case HSD_TOBJ_TEV_ALPHA_CNST0_B:
            needs_const0_b = 1;
            break;
        case HSD_TOBJ_TEV_ALPHA_CNST0_A:
            needs_const0_a = 1;
            break;
        case HSD_TOBJ_TEV_ALPHA_CNST1_A:
            needs_const1_a = 1;
            break;
        case HSD_TOBJ_TEV_ALPHA_CNST2_A:
            needs_const2_a = 1;
            break;
        }
    }

    if (needs_const0_rgb)
        const0_rgb = HSD_TExpCnst(&tobj->mTevDesc->cnst[0], HSD_TE_RGB, HSD_TE_U8, list);
    if (needs_const0_r)
        const0_r = HSD_TExpCnst(&tobj->mTevDesc->cnst[0].r, HSD_TE_X, HSD_TE_U8, list);
    if (needs_const0_g)
        const0_g = HSD_TExpCnst(&tobj->mTevDesc->cnst[0].g, HSD_TE_X, HSD_TE_U8, list);
    if (needs_const0_b)
        const0_b = HSD_TExpCnst(&tobj->mTevDesc->cnst[0].b, HSD_TE_X, HSD_TE_U8, list);
    if (needs_const0_a)
        const0_a = HSD_TExpCnst(&tobj->mTevDesc->cnst[0].a, HSD_TE_X, HSD_TE_U8, list);
    if (needs_const1_rgb)
        const1_rgb = HSD_TExpCnst(&tobj->mTevDesc->cnst[1], HSD_TE_RGB, HSD_TE_U8, list);
    if (needs_const1_a)
        const1_a = HSD_TExpCnst(&tobj->mTevDesc->cnst[1].a, HSD_TE_X, HSD_TE_U8, list);
    if (needs_const2_rgb)
        const2_rgb = HSD_TExpCnst(&tobj->mTevDesc->cnst[2], HSD_TE_RGB, HSD_TE_U8, list);
    if (needs_const2_a)
        const2_a = HSD_TExpCnst(&tobj->mTevDesc->cnst[2].a, HSD_TE_X, HSD_TE_U8, list);

    tev = HSD_TExpTev(list);
    HSD_TExpOrder(tev, tobj, GX_COLOR_NULL);

    if (desc->flags & HSD_TOBJ_TEV_COLOR_ENABLE) {
        HSD_TEInput sel[TEV_INPUT_COUNT];
        _HSD_TExp *exp[TEV_INPUT_COUNT];
        int i;

        for (i = 0; i < TEV_INPUT_COUNT; i++) {
            switch (color_selectors[i]) {
            case GX_CC_ZERO:
                sel[i] = HSD_TE_0;
                exp[i] = NULL;
                break;
            case GX_CC_ONE:
                sel[i] = HSD_TE_1;
                exp[i] = NULL;
                break;
            case GX_CC_HALF:
                sel[i] = HSD_TE_4_8;
                exp[i] = NULL;
                break;
            case GX_CC_TEXC:
                sel[i] = HSD_TE_RGB;
                exp[i] = HSD_TEXP_TEX;
                break;
            case GX_CC_TEXA:
                sel[i] = HSD_TE_A;
                exp[i] = HSD_TEXP_TEX;
                break;
            case HSD_TOBJ_TEV_COLOR_CNST0_RGB:
                sel[i] = HSD_TE_RGB;
                exp[i] = const0_rgb;
                break;
            case HSD_TOBJ_TEV_COLOR_CNST0_R:
                sel[i] = HSD_TE_X;
                exp[i] = const0_r;
                break;
            case HSD_TOBJ_TEV_COLOR_CNST0_G:
                sel[i] = HSD_TE_X;
                exp[i] = const0_g;
                break;
            case HSD_TOBJ_TEV_COLOR_CNST0_B:
                sel[i] = HSD_TE_X;
                exp[i] = const0_b;
                break;
            case HSD_TOBJ_TEV_COLOR_CNST0_A:
                sel[i] = HSD_TE_X;
                exp[i] = const0_a;
                break;
            case HSD_TOBJ_TEV_COLOR_CNST1_RGB:
                const_stage = HSD_TExpTev(list);
                HSD_TExpOrder(const_stage, NULL, GX_COLOR_NULL);
                HSD_TExpColorOp(const_stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                                GX_TRUE);
                HSD_TExpColorIn(const_stage, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0,
                                NULL, HSD_TE_RGB, const1_rgb);
                sel[i] = HSD_TE_RGB;
                exp[i] = const_stage;
                break;
            case HSD_TOBJ_TEV_COLOR_CNST1_A:
                const_stage = HSD_TExpTev(list);
                HSD_TExpOrder(const_stage, NULL, GX_COLOR_NULL);
                HSD_TExpColorOp(const_stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                                GX_TRUE);
                HSD_TExpColorIn(const_stage, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0,
                                NULL, HSD_TE_X, const1_a);
                sel[i] = HSD_TE_RGB;
                exp[i] = const_stage;
                break;
            case HSD_TOBJ_TEV_COLOR_CNST2_RGB:
                const_stage = HSD_TExpTev(list);
                HSD_TExpOrder(const_stage, NULL, GX_COLOR_NULL);
                HSD_TExpColorOp(const_stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                                GX_TRUE);
                HSD_TExpColorIn(const_stage, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0,
                                NULL, HSD_TE_RGB, const2_rgb);
                sel[i] = HSD_TE_RGB;
                exp[i] = const_stage;
                break;
            case HSD_TOBJ_TEV_COLOR_CNST2_A:
                const_stage = HSD_TExpTev(list);
                HSD_TExpOrder(const_stage, NULL, GX_COLOR_NULL);
                HSD_TExpColorOp(const_stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                                GX_TRUE);
                HSD_TExpColorIn(const_stage, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0,
                                NULL, HSD_TE_X, const2_a);
                sel[i] = HSD_TE_RGB;
                exp[i] = const_stage;
                break;
            default:
                HSD_ASSERTLINE(1322, 0);
                break;
            }
        }
        HSD_TExpColorOp(tev, desc->color_op, desc->color_bias,
                        desc->color_scale, desc->color_clamp);
        HSD_TExpColorIn(tev, sel[TEV_INPUT_A], exp[TEV_INPUT_A],
                        sel[TEV_INPUT_B], exp[TEV_INPUT_B],
                        sel[TEV_INPUT_C], exp[TEV_INPUT_C],
                        sel[TEV_INPUT_D], exp[TEV_INPUT_D]);
        *color_out = tev;
    }

    if (desc->flags & HSD_TOBJ_TEV_ALPHA_ENABLE) {
        HSD_TEInput sel[TEV_INPUT_COUNT];
        _HSD_TExp *exp[TEV_INPUT_COUNT];
        int i;

        for (i = 0; i < TEV_INPUT_COUNT; i++) {
            switch (alpha_selectors[i]) {
            case GX_CA_ZERO:
                sel[i] = HSD_TE_0;
                exp[i] = NULL;
                break;
            case GX_CA_TEXA:
                sel[i] = HSD_TE_A;
                exp[i] = HSD_TEXP_TEX;
                break;
            case HSD_TOBJ_TEV_ALPHA_CNST0_R:
                sel[i] = HSD_TE_X;
                exp[i] = const0_r;
                break;
            case HSD_TOBJ_TEV_ALPHA_CNST0_G:
                sel[i] = HSD_TE_X;
                exp[i] = const0_g;
                break;
            case HSD_TOBJ_TEV_ALPHA_CNST0_B:
                sel[i] = HSD_TE_X;
                exp[i] = const0_b;
                break;
            case HSD_TOBJ_TEV_ALPHA_CNST0_A:
                sel[i] = HSD_TE_X;
                exp[i] = const0_a;
                break;
            case HSD_TOBJ_TEV_ALPHA_CNST1_A:
                const_stage = HSD_TExpTev(list);
                HSD_TExpOrder(const_stage, NULL, GX_COLOR_NULL);
                HSD_TExpAlphaOp(const_stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                                GX_TRUE);
                HSD_TExpAlphaIn(const_stage, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0,
                                NULL, HSD_TE_X, const1_a);
                sel[i] = HSD_TE_A;
                exp[i] = const_stage;
                break;
            case HSD_TOBJ_TEV_ALPHA_CNST2_A:
                const_stage = HSD_TExpTev(list);
                HSD_TExpOrder(const_stage, NULL, GX_COLOR_NULL);
                HSD_TExpAlphaOp(const_stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                                GX_TRUE);
                HSD_TExpAlphaIn(const_stage, HSD_TE_0, NULL, HSD_TE_0, NULL, HSD_TE_0,
                                NULL, HSD_TE_X, const2_a);
                sel[i] = HSD_TE_A;
                exp[i] = const_stage;
                break;
            default:
                HSD_ASSERTLINE(1395, 0);
                break;
            }
        }
        HSD_TExpAlphaOp(tev, desc->alpha_op, desc->alpha_bias,
                        desc->alpha_scale, desc->alpha_clamp);
        HSD_TExpAlphaIn(tev, sel[TEV_INPUT_A], exp[TEV_INPUT_A],
                        sel[TEV_INPUT_B], exp[TEV_INPUT_B],
                        sel[TEV_INPUT_C], exp[TEV_INPUT_C],
                        sel[TEV_INPUT_D], exp[TEV_INPUT_D]);
        *alpha_out = tev;
    }
}

void HSD_TObjSetupVolatileTev(_HSD_TObj *tobj, u32 render_mode)
{
    _HSD_TObj *cur;

    for (; tobj != NULL; tobj = tobj->mNext) {
        if (tobj->mId == GX_TEXMAP_NULL)
            continue;
        if (tobj->mFlags & HSD_TOBJ_BUMP)
            TObjSetupBumpTev(tobj);
        if (tobj->mFlags & HSD_TOBJ_LIGHTMAP_SHADOW) {
            cur = tobj;
            while (cur != NULL &&
                   (cur->mFlags & HSD_TOBJ_COORD_MASK) == HSD_TOBJ_COORD_SHADOW) {
                TObjSetupShadowTev(cur);
                cur = cur->mNext;
            }
            return;
        }
    }
}

static inline void TObjSetupTexGen(_HSD_TObj *tobj,
                                   enum HSD_TObjCoordMode mode, u32 bump_enabled)
{
    switch (mode) {
    case HSD_TOBJ_COORD_SHADOW:
        GXSetTexCoordGen2(tobj->mTexCoord, GX_TG_MTX3x4, GX_TG_POS,
                          GX_PNMTX0, GX_FALSE, tobj->mTexMtx);
        break;
    case HSD_TOBJ_COORD_REFLECTION:
    case HSD_TOBJ_COORD_HIGHLIGHT:
    case HSD_TOBJ_COORD_GRADATION:
        GXSetTexCoordGen2(tobj->mTexCoord, GX_TG_MTX3x4, GX_TG_NRM,
                          GX_TEXMTX0, GX_TRUE, tobj->mTexMtx);
        break;
    case HSD_TOBJ_COORD_BACKLIGHT:
        GXSetTexCoordGen2(tobj->mTexCoord, GX_TG_MTX3x4, GX_TG_POS,
                          GX_IDENTITY, GX_TRUE, tobj->mTexMtx);
        break;
    default:
        if (bump_enabled)
            GXSetTexCoordGen2(tobj->mTexCoord, GX_TG_MTX2x4,
                              tobj->mTexGenSrc, tobj->mTexMtx, GX_FALSE,
                              GX_PTIDENTITY);
        else
            GXSetTexCoordGen2(tobj->mTexCoord, GX_TG_MTX2x4,
                              tobj->mTexGenSrc, GX_IDENTITY, GX_FALSE,
                              tobj->mTexMtx);
        break;
    }
}

void HSD_TObjSetupTextureCoordGen(_HSD_TObj *tobj)
{
    GXTexGenSrc src;
    u32 flags;
    u32 bump_enabled;
    int light_index;

    for (; tobj != NULL; tobj = tobj->mNext) {
        if (tobj->mId == GX_TEXMAP_NULL)
            continue;
        flags = tobj->mFlags;
        bump_enabled = flags & HSD_TOBJ_BUMP;
        if (bump_enabled) {
            TObjSetupTexGen(tobj, flags & HSD_TOBJ_COORD_MASK, bump_enabled);
            light_index = TObjGetDiffuseLightIndex();

            switch (tobj->mTexCoord) {
            case GX_TEXCOORD0:
                src = GX_TG_TEXCOORD0;
                break;
            case GX_TEXCOORD1:
                src = GX_TG_TEXCOORD1;
                break;
            case GX_TEXCOORD2:
                src = GX_TG_TEXCOORD2;
                break;
            case GX_TEXCOORD3:
                src = GX_TG_TEXCOORD3;
                break;
            case GX_TEXCOORD4:
                src = GX_TG_TEXCOORD4;
                break;
            case GX_TEXCOORD5:
                src = GX_TG_TEXCOORD5;
                break;
            case GX_TEXCOORD6:
                src = GX_TG_TEXCOORD6;
                break;
            case GX_TEXCOORD7:
            default:
                HSD_ASSERTLINE(1873, 0);
                src = GX_TG_TEXCOORD0;
                break;
            }
            GXSetTexCoordGen2(tobj->mTexCoord + 1, TObjBumpFuncForLight(light_index),
                              src, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        } else {
            if ((flags & HSD_TOBJ_COORD_MASK) == HSD_TOBJ_COORD_TOON) {
                GXSetTexCoordGen2(tobj->mTexCoord, GX_TG_SRTG,
                                  tobj->mTexGenSrc, GX_IDENTITY, GX_FALSE,
                                  GX_PTIDENTITY);
            } else {
                TObjSetupTexGen(tobj, flags & HSD_TOBJ_COORD_MASK, bump_enabled);
            }
        }
    }
}

static inline void TObjMakeReflectionMtx(Mtx out, Mtx in)
{
    int i;

    for (i = 0; i < 3; i++) {
        out[i][0] = 0.5f * in[i][0];
        out[i][1] = -0.5f * in[i][1];
        out[i][2] = 0.0f;
        out[i][3] = 0.5f * in[i][0] + 0.5f * in[i][1] + in[i][2] + in[i][3];
    }
}

void TObjSetupMtx(_HSD_TObj *tobj)
{
    if ((tobj->mFlags & HSD_TOBJ_COORD_MASK) == HSD_TOBJ_COORD_TOON)
        return;

    if (tobj->mFlags & HSD_TOBJ_MTX_DIRTY) {
        HSD_TOBJ_METHOD(tobj)->makeMtx(tobj);
        tobj->mFlags &= ~HSD_TOBJ_MTX_DIRTY;
    }

    switch (tobj->mFlags & HSD_TOBJ_COORD_MASK) {
    case HSD_TOBJ_COORD_REFLECTION: {
        Mtx out;

        TObjMakeReflectionMtx(out, tobj->mMtx);
        GXLoadTexMtxImm(out, tobj->mTexMtx, GX_MTX3x4);
        break;
    }
    case HSD_TOBJ_COORD_GRADATION: {
        Mtx out;
        Mtx proj;
        _HSD_CObj *cobj;

        cobj = HSD_CObjGetCurrent();
        TObjMakeReflectionMtx(out, tobj->mMtx);
        switch (HSD_CObjGetProjectionType(cobj)) {
        case HSD_COBJ_PERSPECTIVE:
            C_MTXLightPerspective(proj, cobj->projection.perspective.fov,
                                  cobj->projection.perspective.aspect, 0.5f,
                                  -0.5f, 0.5f, 0.5f);
            break;
        case HSD_COBJ_FRUSTUM:
            C_MTXLightFrustum(proj, cobj->projection.frustum.top,
                              cobj->projection.frustum.bottom,
                              cobj->projection.frustum.left,
                              cobj->projection.frustum.right,
                              cobj->nearPlane, 0.5f, -0.5f, 0.5f, 0.5f);
            break;
        case HSD_COBJ_ORTHO:
        default:
            C_MTXLightOrtho(proj, cobj->projection.ortho.top,
                            cobj->projection.ortho.bottom,
                            cobj->projection.ortho.left,
                            cobj->projection.ortho.right, 0.5f, -0.5f, 0.5f,
                            0.5f);
            break;
        }
        PSMTXConcat(out, proj, out);
        GXLoadTexMtxImm(out, tobj->mTexMtx, GX_MTX3x4);
        break;
    }
    case HSD_TOBJ_COORD_BACKLIGHT: {
        Mtx matrix;

        matrix[0][0] = 1.0f;
        matrix[0][1] = 0.0f;
        matrix[0][2] = 0.0f;
        matrix[0][3] = 0.0f;
        matrix[1][0] = 0.0f;
        matrix[1][1] = 1.0f;
        matrix[1][2] = 0.0f;
        matrix[1][3] = 0.0f;
        matrix[2][0] = matrix[2][1] = matrix[2][2] = 0.0f;
        matrix[2][3] = 1.0f;

        GXLoadTexMtxImm(matrix, tobj->mTexMtx, GX_MTX3x4);
        break;
    }
    case HSD_TOBJ_COORD_HIGHLIGHT: {
        Mtx out;
        Vec view_vec;
        Vec light_vec;
        _HSD_CObj *cobj;
        _HSD_LObj *lobj;

        lobj = HSD_LObjGetCurrentByType(HSD_LOBJ_INFINITE);
        if (lobj != NULL) {
            cobj = HSD_CObjGetCurrent();
            HSD_ASSERTLINE(781, cobj);
            HSD_LObjGetLightVector(lobj, &view_vec);
            PSMTXMultVecSR(cobj->viewMtx, &view_vec, &view_vec);
            view_vec.z += -1.0f;
            PSVECNormalize(&view_vec, &light_vec);
            light_vec.x *= -0.5;
            light_vec.y *= -0.5;
            light_vec.z *= -0.5;
            out[0][0] = tobj->mMtx[0][0] * light_vec.x;
            out[0][1] = tobj->mMtx[0][0] * light_vec.y;
            out[0][2] = tobj->mMtx[0][0] * light_vec.z;
            out[0][3] = 0.5f * tobj->mMtx[0][0] + tobj->mMtx[0][3];
            out[1][0] = tobj->mMtx[1][0] * light_vec.x;
            out[1][1] = tobj->mMtx[1][0] * light_vec.y;
            out[1][2] = tobj->mMtx[1][0] * light_vec.z;
            out[1][3] = 0.5f * tobj->mMtx[1][0] + tobj->mMtx[1][3];
            out[2][0] = out[2][1] = out[2][2] = 0.0f;
            out[2][3] = 1.0f;
            GXLoadTexMtxImm(out, tobj->mTexMtx, GX_MTX3x4);
        } else {
            TObjLoadZeroHighlightMtx(tobj);
        }
        break;
    }
    case HSD_TOBJ_COORD_SHADOW: {
        Mtx out;

        PSMTXConcat(tobj->mMtx,
                    HSD_CObjGetInvViewingMtxPtrDirect(HSD_CObjGetCurrent()),
                    out);
        GXLoadTexMtxImm(out, tobj->mTexMtx, GX_MTX3x4);
        break;
    }
    default:
        if (tobj->mFlags & HSD_TOBJ_BUMP)
            GXLoadTexMtxImm(tobj->mMtx, tobj->mTexMtx, GX_MTX2x4);
        else
            GXLoadTexMtxImm(tobj->mMtx, tobj->mTexMtx, GX_MTX3x4);
        break;
    }
}

void MakeTextureMtx(_HSD_TObj *tobj)
{
    Mtx transform;
    HSD_TObjRotation rotation;
    f32 scaleS;
    f32 scaleT;
    f32 scaleZ;
    f32 mirrorOffsetT;

    HSD_ASSERTLINE(610, tobj->repeat_s && tobj->repeat_t);

    if ((f32)fabs(tobj->mScale.x) < TOBJ_SCALE_EPSILON)
        scaleS = 0.0f;
    else
        scaleS = tobj->repeat_s / tobj->mScale.x;
    if ((f32)fabs(tobj->mScale.y) < TOBJ_SCALE_EPSILON)
        scaleT = 0.0f;
    else
        scaleT = tobj->repeat_t / tobj->mScale.y;
    scaleZ = tobj->mScale.z;

    rotation.angles.x = tobj->mRotate.angles.x;
    rotation.angles.y = tobj->mRotate.angles.y;
    rotation.angles.z = -tobj->mRotate.angles.z;

    if (tobj->mWrapT == GX_MIRROR)
        mirrorOffsetT = 1.0f / (tobj->repeat_t / tobj->mScale.y);
    else
        mirrorOffsetT = 0.0f;

    PSMTXTrans(tobj->mMtx, -tobj->mTranslate.x,
               -(tobj->mTranslate.y + mirrorOffsetT), tobj->mTranslate.z);
    HSD_MkRotationMtx(transform, &rotation.angles);
    PSMTXConcat(transform, tobj->mMtx, tobj->mMtx);
    PSMTXScale(transform, scaleS, scaleT, scaleZ);
    PSMTXConcat(transform, tobj->mMtx, tobj->mMtx);
}

_HSD_TObj *_HSD_TObjGetCurrentByType(_HSD_TObj *from, u32 mapping)
{
    _HSD_TObj *cur;

    if (from == NULL)
        cur = tobj_head;
    else
        cur = from->mNext;

    while (cur != NULL) {
        if ((cur->mFlags & HSD_TOBJ_COORD_MASK) == mapping)
            return cur;
        cur = cur->mNext;
    }
    return NULL;
}

static inline _HSD_TObj *TObjAllocFromDesc(_HSD_TObjDesc *desc)
{
    _HSD_ClassInfo *info;
    _HSD_TObj *tobj;

    if (desc->mClassName == NULL ||
        (info = hsdSearchClassInfo(desc->mClassName)) == NULL) {
        _HSD_TObj *new = hsdNew(default_class != NULL
                                    ? default_class
                                    : &hsdTObj.parent);
        HSD_ASSERTLINE(2175, new);
        tobj = new;
    } else {
        tobj = hsdNew(info);
        HSD_ASSERTLINE(488, tobj);
    }
    return tobj;
}

_HSD_TObj *HSD_TObjLoadDesc(_HSD_TObjDesc *desc)
{
    _HSD_TObj *tobj;

    if (desc != NULL) {
        tobj = TObjAllocFromDesc(desc);
        HSD_TOBJ_METHOD(tobj)->load(tobj, desc);
        return tobj;
    }
    return NULL;
}

static inline void TObjLoadFromDesc(_HSD_TObj *tobj, _HSD_TObjDesc *desc)
{
    tobj->mTexAnimId = desc->mTexAnimId;
    tobj->mTexGenSrc = desc->mTexGenSrc;
    tobj->mTexMtx = GX_IDENTITY;
    tobj->mRotate.angles.x = desc->mRotate[0];
    tobj->mRotate.angles.y = desc->mRotate[1];
    tobj->mRotate.angles.z = desc->mRotate[2];
    tobj->mScale = desc->mScale;
    tobj->mTranslate = desc->mTranslate;
    tobj->mWrapS = desc->mWrapS;
    tobj->mWrapT = desc->mWrapT;
    tobj->repeat_s = desc->repeat_s;
    tobj->repeat_t = desc->repeat_t;
    tobj->mFlags = desc->mFlags;
    tobj->mBlending = desc->mBlending;
    tobj->mMagFilter = desc->mMagFilter;
    tobj->mImageDesc = desc->mImageDesc;

    tobj->mTlutDesc = TObjDupTlutDesc(desc->mTlutDesc);

    tobj->mLodDesc = desc->mLodDesc;
    tobj->mAObj = NULL;
    tobj->mFlags |= HSD_TOBJ_MTX_DIRTY;
    tobj->mTlutIndex = HSD_TOBJ_BASE_TLUT;

    tobj->mTevDesc = TObjDupTevDesc(desc->mTevDesc);
}

int TObjLoad(_HSD_TObj *tobj, _HSD_TObjDesc *desc)
{
    tobj->mNext = HSD_TObjLoadDesc(desc->mNext);

    TObjLoadFromDesc(tobj, desc);
    return 0;
}

static inline void TObjInterpretAnim(_HSD_TObj *tobj)
{
    if (tobj != NULL)
        HSD_AObjInterpretAnim(tobj->mAObj, tobj, HSD_TOBJ_METHOD(tobj)->update);
}

void HSD_TObjAnimAll(_HSD_TObj *tobj)
{
    _HSD_TObj *cur;

    if (tobj != NULL) {
        for (cur = tobj; cur != NULL; cur = cur->mNext) {
            TObjInterpretAnim(cur);
        }
    }
}

static inline f32 TObjClamp01(f32 x)
{
    if (x <= 0.0f)
        return 0.0f;
    if (x >= 1.0f)
        return 1.0f;
    return x;
}

void TObjUpdateFunc(void *object, u32 channel, HSD_ObjData *value)
{
    _HSD_TObj *tobj = object;
    HSD_ImageDesc *idesc;

    if (tobj == NULL)
        return;

    switch (channel) {
    case HSD_TOBJ_ANIM_CH_NOOP:
        break;
    case HSD_TOBJ_ANIM_CH_IMAGE_INDEX:
        HSD_ASSERTLINE(278, tobj->imagetbl);
        idesc = tobj->imagetbl[(int)value->scalar];
        if (idesc != NULL)
            tobj->mImageDesc = idesc;
        break;
    case HSD_TOBJ_ANIM_CH_TLUT_INDEX:
        if (tobj->mTlutDescArray != NULL)
            tobj->mTlutIndex = value->scalar;
        break;
    case HSD_TOBJ_ANIM_CH_BLEND:
        tobj->mBlending = TObjClamp01(value->scalar);
        break;
    case HSD_TOBJ_ANIM_CH_ROTATE_X:
        tobj->mRotate.angles.x = value->scalar;
        goto UpdateMtx;
    case HSD_TOBJ_ANIM_CH_ROTATE_Y:
        tobj->mRotate.angles.y = value->scalar;
        goto UpdateMtx;
    case HSD_TOBJ_ANIM_CH_ROTATE_Z:
        tobj->mRotate.angles.z = value->scalar;
        goto UpdateMtx;
    case HSD_TOBJ_ANIM_CH_TRANSLATE_S:
        tobj->mTranslate.x = value->scalar;
        goto UpdateMtx;
    case HSD_TOBJ_ANIM_CH_TRANSLATE_T:
        tobj->mTranslate.y = value->scalar;
        goto UpdateMtx;
    case HSD_TOBJ_ANIM_CH_SCALE_S:
        tobj->mScale.x = value->scalar;
        goto UpdateMtx;
    case HSD_TOBJ_ANIM_CH_SCALE_T:
        tobj->mScale.y = value->scalar;
    UpdateMtx:
        tobj->mFlags |= HSD_TOBJ_MTX_DIRTY;
        break;
    case HSD_TOBJ_ANIM_CH_LOD_BIAS:
        if (tobj->mLodDesc != NULL)
            tobj->mLodDesc->lodBias = value->scalar;
        break;
    case HSD_TOBJ_ANIM_CH_CNST0_R:
        if (tobj->mTevDesc != NULL)
            tobj->mTevDesc->cnst[0].r =
                TObjClamp01(value->scalar) * TOBJ_TEV_CHANNEL_MAX;
        break;
    case HSD_TOBJ_ANIM_CH_CNST0_G:
        if (tobj->mTevDesc != NULL)
            tobj->mTevDesc->cnst[0].g =
                TObjClamp01(value->scalar) * TOBJ_TEV_CHANNEL_MAX;
        break;
    case HSD_TOBJ_ANIM_CH_CNST0_B:
        if (tobj->mTevDesc != NULL)
            tobj->mTevDesc->cnst[0].b =
                TObjClamp01(value->scalar) * TOBJ_TEV_CHANNEL_MAX;
        break;
    case HSD_TOBJ_ANIM_CH_CNST0_A:
        if (tobj->mTevDesc != NULL)
            tobj->mTevDesc->cnst[0].a =
                TObjClamp01(value->scalar) * TOBJ_TEV_CHANNEL_MAX;
        break;
    case HSD_TOBJ_ANIM_CH_CNST1_R:
        if (tobj->mTevDesc != NULL)
            tobj->mTevDesc->cnst[1].r =
                TObjClamp01(value->scalar) * TOBJ_TEV_CHANNEL_MAX;
        break;
    case HSD_TOBJ_ANIM_CH_CNST1_G:
        if (tobj->mTevDesc != NULL)
            tobj->mTevDesc->cnst[1].g =
                TObjClamp01(value->scalar) * TOBJ_TEV_CHANNEL_MAX;
        break;
    case HSD_TOBJ_ANIM_CH_CNST1_B:
        if (tobj->mTevDesc != NULL)
            tobj->mTevDesc->cnst[1].b =
                TObjClamp01(value->scalar) * TOBJ_TEV_CHANNEL_MAX;
        break;
    case HSD_TOBJ_ANIM_CH_CNST1_A:
        if (tobj->mTevDesc != NULL)
            tobj->mTevDesc->cnst[1].a =
                TObjClamp01(value->scalar) * TOBJ_TEV_CHANNEL_MAX;
        break;
    case HSD_TOBJ_ANIM_CH_CNST2_R:
        if (tobj->mTevDesc != NULL)
            tobj->mTevDesc->cnst[2].r =
                TObjClamp01(value->scalar) * TOBJ_TEV_CHANNEL_MAX;
        break;
    case HSD_TOBJ_ANIM_CH_CNST2_G:
        if (tobj->mTevDesc != NULL)
            tobj->mTevDesc->cnst[2].g =
                TObjClamp01(value->scalar) * TOBJ_TEV_CHANNEL_MAX;
        break;
    case HSD_TOBJ_ANIM_CH_CNST2_B:
        if (tobj->mTevDesc != NULL)
            tobj->mTevDesc->cnst[2].b =
                TObjClamp01(value->scalar) * TOBJ_TEV_CHANNEL_MAX;
        break;
    case HSD_TOBJ_ANIM_CH_CNST2_A:
        if (tobj->mTevDesc != NULL)
            tobj->mTevDesc->cnst[2].a =
                TObjClamp01(value->scalar) * TOBJ_TEV_CHANNEL_MAX;
        break;
    case HSD_TOBJ_ANIM_CH_BLEND_ALT:
        tobj->mBlending = TObjClamp01(value->scalar);
        break;
    default:
        break;
    }
}

static inline void TObjReqAnimByFlags(_HSD_TObj *tobj, f32 frame, u32 flags)
{
    if (tobj != NULL && (flags & HSD_TOBJ_ANIM) != 0)
        HSD_AObjReqAnim(tobj->mAObj, frame);
}

void HSD_TObjReqAnim(_HSD_TObj *tobj, f32 frame)
{
    TObjReqAnimByFlags(tobj, frame, HSD_TOBJ_ANIM);
}

void HSD_TObjReqAnimAllByFlags(_HSD_TObj *tobj, f32 frame, u32 flags)
{
    _HSD_TObj *cur;

    if (tobj != NULL) {
        cur = tobj;
        for (; cur != NULL; cur = cur->mNext) {
            TObjReqAnimByFlags(cur, frame, flags);
        }
    }
}

static inline _HSD_TexAnim *TObjFindTexAnim(_HSD_TexAnim *anim, u16 id)
{
    for (; anim != NULL; anim = anim->next) {
        if (anim->id == id)
            return anim;
    }
    return NULL;
}

static inline void TObjAddAnimOne(_HSD_TObj *tobj, _HSD_TexAnim *node)
{
    int i;
    HSD_TlutDesc *elem;

    if (tobj->mAObj != NULL)
        HSD_AObjRemove(tobj->mAObj);
    tobj->mAObj = HSD_AObjLoadDesc(node->aobjdesc);
    tobj->imagetbl = node->imagetbl;

    if (tobj->mTlutDescArray != NULL) {
        for (i = 0; tobj->mTlutDescArray[i] != NULL; i++) {
            TObjFreeTlutDesc(tobj->mTlutDescArray[i]);
        }
        HSD_Free(tobj->mTlutDescArray);
    }

    if (node->tlutCount != 0) {
        tobj->mTlutDescArray = HSD_Alloc((node->tlutCount + 1) * sizeof(HSD_TlutDesc *));
        for (i = 0; i < node->tlutCount; i++) {
            elem = node->tlutTable[i];
            tobj->mTlutDescArray[i] = TObjDupTlutDesc(elem);
        }
        tobj->mTlutDescArray[i] = NULL;
    } else {
        tobj->mTlutDescArray = NULL;
    }
    tobj->mTlutIndex = HSD_TOBJ_BASE_TLUT;
}

static inline void TObjAddAnim(_HSD_TObj *tobj, _HSD_TexAnim *anim)
{
    _HSD_TexAnim *node;

    if (tobj == NULL)
        return;
    node = TObjFindTexAnim(anim, tobj->mTexAnimId);
    if (node != NULL)
        TObjAddAnimOne(tobj, node);
}

void HSD_TObjAddAnimAll(_HSD_TObj *tobj, _HSD_TexAnim *anim)
{
    _HSD_TObj *cur;

    if (tobj != NULL) {
        for (cur = tobj; cur != NULL; cur = cur->mNext) {
            TObjAddAnim(cur, anim);
        }
    }
}

void HSD_TObjAddAnim(_HSD_TObj *tobj, _HSD_TexAnim *anim)
{
    TObjAddAnim(tobj, anim);
}

static inline void TObjRemoveAnim(_HSD_TObj *tobj)
{
    if (tobj != NULL) {
        HSD_AObjRemove(tobj->mAObj);
        tobj->mAObj = NULL;
    }
}

void HSD_TObjRemoveAnimAll(_HSD_TObj *tobj)
{
    _HSD_TObj *cur;

    if (tobj != NULL) {
        for (cur = tobj; cur != NULL; cur = cur->mNext) {
            TObjRemoveAnim(cur);
        }
    }
}

void HSD_TObjRemoveAnim(_HSD_TObj *tobj)
{
    TObjRemoveAnim(tobj);
}
