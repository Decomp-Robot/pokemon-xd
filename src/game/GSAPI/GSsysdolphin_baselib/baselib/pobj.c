#include <HSD.h>
#include <dolphin/gx.h>
#include <dolphin/os.h>
#include <hsd/debug.h>
#include <hsd/id.h>
#include <hsd/memory.h>
#include <hsd/mtx.h>
#include <hsd/state.h>
#include <hsd/util.h>
#include <limits.h>
#include <string.h>

static const int HSD_DISPLAY_LIST_BLOCK_SIZE = 32;
static const int HSD_MAX_POS_NRM_MTX = 10;

static void PObjInfoInit(void);
static void PObjAmnesia(HSD_ClassInfo *info);
static void PObjRelease(void *object);
static void PObjSetupMtx(HSD_PObj *pobj, Mtx vmtx, Mtx pmtx, u32 rendermode);
static int PObjLoad(HSD_PObj *pobj, HSD_PObjDesc *desc);
static void PObjUpdateFunc(void *object, u32 type, HSD_ObjData *value);

HSD_PObjInfo hsdPObj = { { { PObjInfoInit } } };

enum ShapeComponent {
    SHAPE_X,
    SHAPE_Y,
    SHAPE_Z
};

static const int XYZ_COMPONENT_COUNT = 3;

static HSD_PObjInfo *default_class = NULL;
static Vec *vertex_buffer = NULL;
static Vec *normal_buffer = NULL;
static u32 vertex_buffer_size = 0;
static u32 normal_buffer_size = 0;

static HSD_VtxDescList *prev_vtxdesclist_array = NULL;
static HSD_VtxDescList *prev_vtxdesc = NULL;

static void PObjInfoInit(void)
{
    hsdInitClassInfo(&hsdPObj.parent, &hsdClass, "sysdolphin_base_library",
                     "hsd_pobj", sizeof(HSD_PObjInfo), sizeof(HSD_PObj));
    hsdPObj.parent.release = PObjRelease;
    hsdPObj.parent.amnesia = PObjAmnesia;
    hsdPObj.disp = HSD_PObjDisp;
    hsdPObj.setup_mtx = PObjSetupMtx;
    hsdPObj.load = PObjLoad;
    hsdPObj.update = PObjUpdateFunc;
}

static void PObjAmnesia(HSD_ClassInfo *info)
{
    if (info == (HSD_ClassInfo *) default_class) {
        default_class = NULL;
    }
    if (info == &hsdPObj.parent) {
        if (_HSD_MemCheckOwn(vertex_buffer)) {
            vertex_buffer = NULL;
            vertex_buffer_size = 0;
        }
        if (_HSD_MemCheckOwn(normal_buffer)) {
            normal_buffer = NULL;
            normal_buffer_size = 0;
        }
        prev_vtxdesclist_array = NULL;
        prev_vtxdesc = NULL;
    }
    hsdPObj.parent.head.parent->amnesia(info);
}

static inline void ShapeSetFree(HSD_ShapeSet *shape_set)
{
    if (shape_set != NULL) {
        hsdFreeMemPiece(shape_set, sizeof(HSD_ShapeSet));
    }
}

static inline void ShapeSetRemove(HSD_ShapeSet *shape_set)
{
    if (shape_set == NULL) {
        return;
    }
    if (shape_set->flags & HSD_SHAPE_SET_WEIGHTS) {
        HSD_Free(shape_set->u.shape_weights);
    }
    ShapeSetFree(shape_set);
}

static inline void EnvelopeFree(HSD_Envelope *env)
{
    if (env != NULL) {
        hsdFreeMemPiece(env, sizeof(HSD_Envelope));
    }
}

static inline void EnvelopeListFree(HSD_SList *list)
{
    while (list != NULL) {
        HSD_Envelope *env = list->data;
        while (env != NULL) {
            HSD_Envelope *next = env->next;
            HSD_JObjUnrefThis(env->jobj);
            EnvelopeFree(env);
            env = next;
        }
        list = HSD_SListRemove(list);
    }
}

static void PObjRelease(void *object)
{
    HSD_PObj *pobj = object;

    if (pobj->mAObj != NULL) {
        HSD_AObjRemove(pobj->mAObj);
    }
    switch (pobj->mFlags & HSD_POBJ_TYPE_MASK) {
    case HSD_POBJ_SHAPE_ANIM:
        ShapeSetRemove(pobj->u.shape_set);
        break;
    case HSD_POBJ_ENVELOPE:
        EnvelopeListFree(pobj->u.envelope_list);
        break;
    case HSD_POBJ_SKIN:
        HSD_JObjUnrefThis(pobj->u.jobj);
        break;
    }
    hsdPObj.parent.head.parent->release(object);
}

enum HSD_PObjCullFlags {
    HSD_POBJ_CULL_NONE = 0,
    HSD_POBJ_CULL_FRONT = 0x4000,
    HSD_POBJ_CULL_BACK = 0x8000
};

static void drawShapeAnim(HSD_PObj *pobj);

static inline void setupArrayDesc(HSD_VtxDescList *desc_list)
{
    HSD_VtxDescList *desc;

    if (prev_vtxdesclist_array != desc_list) {
        for (desc = desc_list; desc->attr != GX_VA_NULL; desc++) {
            if (desc->type != GX_DIRECT) {
                GXSetArray(desc->attr, desc->base, desc->stride);
            }
        }
        prev_vtxdesclist_array = desc_list;
    }
}

static inline void setupVtxDesc(HSD_PObj *pobj)
{
    HSD_VtxDescList *desc;

    if (prev_vtxdesc != pobj->mVtxAttr) {
        GXClearVtxDesc();
        for (desc = pobj->mVtxAttr; desc->attr != GX_VA_NULL; desc++) {
            GXSetVtxDesc(desc->attr, desc->type);
            switch (desc->attr) {
            case GX_VA_PNMTXIDX:
            case GX_VA_TEX0MTXIDX:
            case GX_VA_TEX1MTXIDX:
            case GX_VA_TEX2MTXIDX:
            case GX_VA_TEX3MTXIDX:
            case GX_VA_TEX4MTXIDX:
            case GX_VA_TEX5MTXIDX:
            case GX_VA_TEX6MTXIDX:
            case GX_VA_TEX7MTXIDX:
                break;
            default:
                GXSetVtxAttrFmt(GX_VTXFMT0, desc->attr, desc->comp_cnt,
                               desc->comp_type, desc->frac);
                break;
            }
        }
        prev_vtxdesc = pobj->mVtxAttr;
    }
}

static inline void setupShapeAnimArrayDesc(HSD_VtxDescList *desc_list)
{
    HSD_VtxDescList *desc;

    for (desc = desc_list; desc->attr != GX_VA_NULL; desc++) {
        if (desc->type != GX_DIRECT) {
            switch (desc->attr) {
            case GX_VA_POS:
            case GX_VA_NRM:
            case GX_VA_NBT:
                break;
            default:
                GXSetArray(desc->attr, desc->base, desc->stride);
                break;
            }
        }
    }
    prev_vtxdesclist_array = NULL;
}

static inline void setupShapeAnimVtxDesc(HSD_PObj *pobj)
{
    HSD_VtxDescList *desc;

    GXClearVtxDesc();
    for (desc = pobj->mVtxAttr; desc->attr != GX_VA_NULL; desc++) {
        switch (desc->attr) {
        case GX_VA_NRM:
        case GX_VA_POS:
        case GX_VA_NBT:
            GXSetVtxDesc(desc->attr, GX_DIRECT);
            GXSetVtxAttrFmt(GX_VTXFMT0, desc->attr, desc->comp_cnt, GX_F32, 0);
            break;
        case GX_VA_PNMTXIDX:
        case GX_VA_TEX0MTXIDX:
        case GX_VA_TEX1MTXIDX:
        case GX_VA_TEX2MTXIDX:
        case GX_VA_TEX3MTXIDX:
        case GX_VA_TEX4MTXIDX:
        case GX_VA_TEX5MTXIDX:
        case GX_VA_TEX6MTXIDX:
        case GX_VA_TEX7MTXIDX:
            GXSetVtxDesc(desc->attr, desc->type);
            break;
        default:
            GXSetVtxDesc(desc->attr, desc->type);
            GXSetVtxAttrFmt(GX_VTXFMT0, desc->attr, desc->comp_cnt,
                           desc->comp_type, desc->frac);
            break;
        }
    }
    prev_vtxdesc = NULL;
}

static inline void PObjDispSimplePrimitive(HSD_PObj *pobj)
{
    setupArrayDesc(pobj->mVtxAttr);
    setupVtxDesc(pobj);
    GXCallDisplayList(pobj->mDisplayList, pobj->mDisplayListBlocks * HSD_DISPLAY_LIST_BLOCK_SIZE);
}

static inline void PObjDispShapeAnim(HSD_PObj *pobj)
{
    setupShapeAnimArrayDesc(pobj->mVtxAttr);
    setupShapeAnimVtxDesc(pobj);
    HSD_ASSERTLINE(1913, pobj->u.shape_set);
    drawShapeAnim(pobj);
}

void HSD_PObjDisp(HSD_PObj *pobj, Mtx vmtx, Mtx pmtx, u32 rendermode)
{
    if (pobj->mFlags & HSD_POBJ_HIDDEN) {
        return;
    }

    switch (pobj->mFlags & (HSD_POBJ_CULL_FRONT | HSD_POBJ_CULL_BACK)) {
    case HSD_POBJ_CULL_NONE:
        HSD_StateSetCullMode(GX_CULL_NONE);
        break;
    case HSD_POBJ_CULL_FRONT:
        HSD_StateSetCullMode(GX_CULL_FRONT);
        break;
    case HSD_POBJ_CULL_BACK:
        HSD_StateSetCullMode(GX_CULL_BACK);
        break;
    case HSD_POBJ_CULL_FRONT | HSD_POBJ_CULL_BACK:
        return;
    }

    pobj->class_info->setup_mtx(pobj, vmtx, pmtx, rendermode);
    if ((pobj->mFlags & HSD_POBJ_TYPE_MASK) == HSD_POBJ_SHAPE_ANIM) {
        PObjDispShapeAnim(pobj);
    } else {
        PObjDispSimplePrimitive(pobj);
    }
}

typedef enum PObjSetupFlag {
    SETUP_NONE = 0,
    SETUP_NORMAL = 1 << 0,
    SETUP_REFLECTION_OR_GRADATION = 1 << 1,
    SETUP_HIGHLIGHT = 1 << 2,
    SETUP_NORMAL_PROJECTION = SETUP_REFLECTION_OR_GRADATION | SETUP_HIGHLIGHT
} PObjSetupFlag;

enum PObjJointReloadFlag {
    RELOAD_NO_JOINTS = 0,
    RELOAD_CURRENT_JOINT = 1 << 0,
    RELOAD_SHARED_JOINT = 1 << 1
};

static struct mtx_mark_t {
    void *obj;
    HSD_PObjMtxMarkState mark;
} mtx_mark[HSD_POBJ_MTX_MARK_COUNT];

static void SetupEnvelopeModelMtx(HSD_PObj *pobj, Mtx vmtx, Mtx pmtx,
                                  u32 rendermode);
static void SetupSharedVtxModelMtx(HSD_PObj *pobj, Mtx vmtx, Mtx pmtx,
                                   u32 rendermode);

static inline PObjSetupFlag GetSetupFlags(HSD_JObj *jobj)
{
    PObjSetupFlag flags = SETUP_NONE;

    if (jobj->flags & JOBJ_LIGHTING) {
        flags |= SETUP_NORMAL;
    }
    if (_HSD_TObjGetCurrentByType(NULL, HSD_TOBJ_COORD_REFLECTION)) {
        flags |= SETUP_NORMAL | SETUP_REFLECTION_OR_GRADATION;
    }
    if (_HSD_TObjGetCurrentByType(NULL, HSD_TOBJ_COORD_GRADATION)) {
        flags |= SETUP_NORMAL | SETUP_REFLECTION_OR_GRADATION;
    }
    if (_HSD_TObjGetCurrentByType(NULL, HSD_TOBJ_COORD_HIGHLIGHT)) {
        flags |= SETUP_NORMAL | SETUP_HIGHLIGHT;
    }
    return flags;
}

static inline void HSD_MtxInverseTranspose(Mtx src, Mtx dest)
{
    if (!MTXInvXpose(src, dest)) {
        MTXCopy(src, dest);
    }
}

static inline void GetMtxMark(HSD_PObjMtxMark index, void **obj, HSD_PObjMtxMarkState *mark)
{
    HSD_ASSERTLINE(1630, obj);
    HSD_ASSERTLINE(1631, mark);

    if (index < 0 || HSD_POBJ_MTX_MARK_COUNT <= index) {
        *obj = NULL;
        *mark = HSD_POBJ_MTX_MARK_NONE;
    } else {
        *obj = mtx_mark[index].obj;
        *mark = mtx_mark[index].mark;
    }
}

static inline void SetMtxMark(HSD_PObjMtxMark index, void *obj, HSD_PObjMtxMarkState mark)
{
    if (index >= HSD_POBJ_MTX_MARK_COUNT) {
        return;
    }
    if (index < 0 || index >= HSD_POBJ_MTX_MARK_COUNT) {
        mtx_mark[index].obj = obj;
        mtx_mark[index].mark = mark;
    }
}

static inline void ClearMtxMarks(void *obj, HSD_PObjMtxMarkState mark)
{
    int index;

    for (index = 0; index < HSD_POBJ_MTX_MARK_COUNT; index++) {
        mtx_mark[index].obj = obj;
        mtx_mark[index].mark = mark;
    }
}

static inline void SetupRigidModelMtx(Mtx pmtx)
{
    HSD_JObj *jobj;
    Mtx normal;
    PObjSetupFlag flags;

    jobj = HSD_JObjGetCurrent();

    {
        void *obj;
        HSD_PObjMtxMarkState mark;

        GetMtxMark(HSD_POBJ_MTX_MARK_POSITION, &obj, &mark);
        if (obj == jobj && (u32)mark == HSD_POBJ_MTX_MARK_VALID) {
            return;
        }
        SetMtxMark(HSD_POBJ_MTX_MARK_POSITION, jobj, HSD_POBJ_MTX_MARK_VALID);
    }

    GXSetCurrentMtx(GX_PNMTX0);
    GXLoadPosMtxImm(pmtx, GX_PNMTX0);

    flags = GetSetupFlags(jobj);

    if (flags & SETUP_NORMAL) {
        HSD_MtxInverseTranspose(pmtx, normal);
        if (jobj->flags & JOBJ_LIGHTING) {
            GXLoadNrmMtxImm(normal, GX_PNMTX0);
        }
        if (flags & SETUP_NORMAL_PROJECTION) {
            GXLoadTexMtxImm(normal, GX_TEXMTX0, GX_MTX3x4);
        }
    }
}

static void PObjSetupMtx(HSD_PObj *pobj, Mtx vmtx, Mtx pmtx, u32 rendermode)
{
    switch (pobj->mFlags & HSD_POBJ_TYPE_MASK) {
    case HSD_POBJ_SKIN:
        if (!pobj->u.jobj) {
            SetupRigidModelMtx(pmtx);
        } else {
            SetupSharedVtxModelMtx(pobj, vmtx, pmtx, rendermode);
        }
        break;
    case HSD_POBJ_SHAPE_ANIM:
        SetupRigidModelMtx(pmtx);
        break;
    case HSD_POBJ_ENVELOPE:
        SetupEnvelopeModelMtx(pobj, vmtx, pmtx, rendermode);
        break;
    }
}

static const f32 HSD_ENVELOPE_FULL_WEIGHT = 1.0f;

static void SetupEnvelopeModelMtx(HSD_PObj *pobj, Mtx vmtx, Mtx pmtx,
                                  u32 rendermode)
{
    HSD_JObj *jobj;
    HSD_SList *list;
    int index;
    MtxPtr nodeTransform;
    Mtx nodeMatrix;
    PObjSetupFlag flags;

    jobj = HSD_JObjGetCurrent();
    ClearMtxMarks(NULL, HSD_POBJ_MTX_MARK_INVALID);
    flags = GetSetupFlags(jobj);
    nodeTransform = _HSD_mkEnvelopeModelNodeMtx(jobj, nodeMatrix);

    for (index = 0, list = pobj->u.envelope_list;
         index < HSD_MAX_POS_NRM_MTX && list; list = list->next, index++) {
        Mtx blendMatrix, workMatrix;
        MtxPtr modelMatrix;
        HSD_Envelope *envelope = list->data;
        GXPosNrmMtx gxIndex = HSD_Index2PosNrmMtx(index);

        HSD_ASSERTLINE(1813, envelope);
        if (envelope->weight >= HSD_ENVELOPE_FULL_WEIGHT) {
            HSD_JObjSetupMatrix(envelope->jobj);
            if (nodeTransform) {
                MTXConcat(envelope->jobj->mtx, envelope->jobj->envelopemtx,
                          blendMatrix);
                modelMatrix = blendMatrix;
            } else {
                modelMatrix = envelope->jobj->mtx;
            }
        } else {
            blendMatrix[0][0] = blendMatrix[0][1] =
                blendMatrix[0][2] = blendMatrix[0][3] =
                blendMatrix[1][0] = blendMatrix[1][1] =
                blendMatrix[1][2] = blendMatrix[1][3] =
                blendMatrix[2][0] = blendMatrix[2][1] =
                blendMatrix[2][2] = blendMatrix[2][3] =
                0.0f;

            while (envelope) {
                HSD_JObj *jp;

                HSD_ASSERTLINE(1833, envelope->jobj);
                jp = envelope->jobj;
                HSD_JObjSetupMatrix(jp);
                HSD_ASSERTLINE(1836, jp->mtx);
                HSD_ASSERTLINE(1837, jp->envelopemtx);

                MTXConcat(jp->mtx, jp->envelopemtx, workMatrix);
                HSD_MtxScaledAdd(workMatrix, blendMatrix, blendMatrix, envelope->weight);
                envelope = envelope->next;
            }
            modelMatrix = blendMatrix;
        }
        if (nodeTransform) {
            MTXConcat(modelMatrix, nodeTransform, blendMatrix);
        }
        MTXConcat(vmtx, modelMatrix, workMatrix);
        GXLoadPosMtxImm(workMatrix, gxIndex);

        if (!(rendermode & RENDER_SHADOW) && (flags & SETUP_NORMAL)) {
            HSD_MtxInverseTranspose(workMatrix, blendMatrix);
            if (jobj->flags & JOBJ_LIGHTING) {
                GXLoadNrmMtxImm(blendMatrix, gxIndex);
            }
            if (flags & SETUP_NORMAL_PROJECTION) {
                GXLoadTexMtxImm(blendMatrix, HSD_Index2TexMtx(index), GX_MTX3x4);
            }
        }
    }
}

static void SetupSharedVtxModelMtx(HSD_PObj *pobj, Mtx vmtx, Mtx pmtx,
                                   u32 rendermode)
{
    HSD_JObj *jobj;
    Mtx normal0, normal1, sharedMatrix;
    int flags = RELOAD_NO_JOINTS;

    jobj = HSD_JObjGetCurrent();
    {
        void *obj;
        HSD_PObjMtxMarkState mark;

        GetMtxMark(HSD_POBJ_MTX_MARK_POSITION, &obj, &mark);
        if (obj != jobj && (u32)mark != HSD_POBJ_MTX_MARK_VALID) {
            flags |= RELOAD_CURRENT_JOINT;
        }

        GetMtxMark(HSD_POBJ_MTX_MARK_JOINT, &obj, &mark);
        if (obj != pobj->u.jobj && (u32)mark != HSD_POBJ_MTX_MARK_VALID) {
            flags |= RELOAD_SHARED_JOINT;
        }
    }

    if (flags == RELOAD_NO_JOINTS) {
        return;
    }

    flags |= GetSetupFlags(jobj);

    if (flags | RELOAD_CURRENT_JOINT) {
        GXSetCurrentMtx(GX_PNMTX0);
        GXLoadPosMtxImm(pmtx, GX_PNMTX0);

        if (flags & SETUP_NORMAL) {
            HSD_MtxInverseTranspose(pmtx, normal0);
            if (jobj->flags & JOBJ_LIGHTING) {
                GXLoadNrmMtxImm(normal0, GX_PNMTX0);
            }
            if (flags & SETUP_NORMAL_PROJECTION) {
                GXLoadTexMtxImm(normal0, GX_TEXMTX0, GX_MTX3x4);
            }
        }
    }
    if (flags | RELOAD_SHARED_JOINT) {
        HSD_JObjSetupMatrix(pobj->u.jobj);
        PSMTXConcat(vmtx, pobj->u.jobj->mtx, sharedMatrix);
        GXLoadPosMtxImm(sharedMatrix, GX_PNMTX1);

        if (flags & SETUP_NORMAL) {
            HSD_MtxInverseTranspose(sharedMatrix, normal1);
            if (jobj->flags & JOBJ_LIGHTING) {
                GXLoadNrmMtxImm(normal1, GX_PNMTX1);
            }
            if (flags & SETUP_NORMAL_PROJECTION) {
                GXLoadTexMtxImm(normal1, GX_TEXMTX1, GX_MTX3x4);
            }
        }
    }
}

void HSD_PObjGetMtxMark(HSD_PObjMtxMark index, void **obj, HSD_PObjMtxMarkState *mark)
{
    GetMtxMark(index, obj, mark);
}

void HSD_PObjSetMtxMark(HSD_PObjMtxMark index, void *obj, HSD_PObjMtxMarkState mark)
{
    SetMtxMark(index, obj, mark);
}

void HSD_PObjClearMtxMark(void *obj, HSD_PObjMtxMarkState mark)
{
    ClearMtxMarks(obj, mark);
}

enum GXPrimitiveHeader {
    GX_PRIMITIVE_OPCODE,
    GX_PRIMITIVE_COUNT_HIGH,
    GX_PRIMITIVE_COUNT_LOW
};

static const int GX_PRIMITIVE_HEADER_SIZE = sizeof(u8) + sizeof(u16);

enum ShapeIndexByte {
    SHAPE_INDEX_HIGH_BYTE,
    SHAPE_INDEX_LOW_BYTE
};

enum GXDirectColorTailByte {
    GX_COLOR_TAIL_FIRST,
    GX_COLOR_TAIL_SECOND,
    GX_COLOR_TAIL_THIRD
};

static const int XY_COMPONENT_COUNT = 2;
static const int ST_COMPONENT_COUNT = 2;
static const int GX_PACKED_COLOR_24_SIZE = 3;
static const int TRIANGLE_VERTEX_COUNT = 3;
static const int QUAD_VERTEX_COUNT = 4;
static const int TRIANGLES_PER_QUAD = 2;

enum NbtVectorIndex {
    NBT_NORMAL,
    NBT_BINORMAL,
    NBT_TANGENT
};

static const int NBT_VECTOR_COUNT = 3;
static const int NBT_COMPONENT_COUNT = NBT_VECTOR_COUNT * XYZ_COMPONENT_COUNT;

enum ShapeTableIndex {
    SHAPE_BASE,
    SHAPE_FIRST_DELTA
};

static const u32 HSD_DEFAULT_MAX_SHAPE_VERTICES = 2000;
static const u32 HSD_DEFAULT_MAX_SHAPE_NORMALS = 2000;

#define pobj_min(a, b) ((a) < (b) ? (a) : (b))
#define pobj_max(a, b) ((a) > (b) ? (a) : (b))

static void get_shape_vertex_xyz(HSD_ShapeSet *shape_set, int shape_id, int index, Vec *xyz);
static void get_shape_normal_xyz(HSD_ShapeSet *shape_set, int shape_id, int index, Vec *xyz);
static void get_shape_nbt_xyz(HSD_ShapeSet *shape_set, int shape_id, int index, f32 *xyz);

static void interpretShapeAnimDisplayList(HSD_PObj *pobj, Vec *vertex, Vec *normal);

static void drawShapeAnim(HSD_PObj *pobj)
{
    HSD_ShapeSet *shape_set = pobj->u.shape_set;
    f32 blend;
    int shape_id, i;
    int blend_nbt;
    const f64 min_weight = 0.0;
    const f64 max_interpolation_weight = 1.0;

    if (vertex_buffer_size == 0) {
        vertex_buffer_size = HSD_DEFAULT_MAX_SHAPE_VERTICES;
        vertex_buffer = HSD_Alloc(vertex_buffer_size * sizeof(Vec));
    }
    HSD_ASSERTLINE(1382, vertex_buffer_size >= shape_set->nb_vertex_index);
    if (shape_set->normal_desc && normal_buffer_size == 0) {
        normal_buffer_size = HSD_DEFAULT_MAX_SHAPE_NORMALS;
        normal_buffer = HSD_Alloc(normal_buffer_size * sizeof(Vec));
    }

    if (shape_set->normal_desc) {
        if (shape_set->normal_desc->attr == GX_VA_NRM) {
            HSD_ASSERTLINE(1391, normal_buffer_size >= shape_set->nb_normal_index);
            blend_nbt = 0;
        } else {
            HSD_ASSERTLINE(1394, normal_buffer_size >= shape_set->nb_normal_index * 3);
            blend_nbt = 1;
        }
    }

    if (shape_set->flags & HSD_SHAPE_SET_AVERAGE) {
        blend = shape_set->u.shape_position;
        shape_id = pobj_min(pobj_max(0, (int) blend), shape_set->nb_shape - 1);
        blend = pobj_min(pobj_max(min_weight, blend - shape_id),
                         max_interpolation_weight);
        for (i = 0; i < shape_set->nb_vertex_index; i++) {
            Vec first, second;

            get_shape_vertex_xyz(shape_set, shape_id, i, &first);
            get_shape_vertex_xyz(
                shape_set, pobj_min(shape_id + 1, shape_set->nb_shape - 1), i,
                &second);
            vertex_buffer[i].x =
                (second.x - first.x) * blend + first.x;
            vertex_buffer[i].y =
                (second.y - first.y) * blend + first.y;
            vertex_buffer[i].z =
                (second.z - first.z) * blend + first.z;
        }
        if (shape_set->nb_normal_index) {
            if (blend_nbt) {
                for (i = 0; i < shape_set->nb_normal_index; i++) {
                    f32 first[NBT_COMPONENT_COUNT], second[NBT_COMPONENT_COUNT];
                    int j, normal_offset = i * NBT_COMPONENT_COUNT;

                    get_shape_nbt_xyz(shape_set, shape_id, i, first);
                    get_shape_nbt_xyz(
                        shape_set,
                        pobj_min(shape_id + 1, shape_set->nb_shape - 1), i,
                        second);
                    for (j = 0; j < NBT_COMPONENT_COUNT; j++) {
                        ((f32 *)normal_buffer + normal_offset)[j] =
                            (second[j] - first[j]) * blend + first[j];
                    }
                }
            } else {
                for (i = 0; i < shape_set->nb_normal_index; i++) {
                    Vec first, second;

                    get_shape_normal_xyz(shape_set, shape_id, i, &first);
                    get_shape_normal_xyz(
                        shape_set,
                        pobj_min(shape_id + 1, shape_set->nb_shape - 1), i,
                        &second);
                    normal_buffer[i].x =
                        (second.x - first.x) * blend + first.x;
                    normal_buffer[i].y =
                        (second.y - first.y) * blend + first.y;
                    normal_buffer[i].z =
                        (second.z - first.z) * blend + first.z;
                }
            }
        }
    } else {
        int j;
        f32 *weights = shape_set->u.shape_weights;

        for (i = 0; i < shape_set->nb_vertex_index; i++) {
            get_shape_vertex_xyz(shape_set, SHAPE_BASE, i, &vertex_buffer[i]);
            for (j = 0; j < shape_set->nb_shape; j++) {
                f32 weight = pobj_max(min_weight, weights[j]);
                Vec delta;

                get_shape_vertex_xyz(shape_set, j + SHAPE_FIRST_DELTA, i, &delta);
                vertex_buffer[i].x += delta.x * weight;
                vertex_buffer[i].y += delta.y * weight;
                vertex_buffer[i].z += delta.z * weight;
            }
        }
        if (shape_set->nb_normal_index) {
            if (blend_nbt) {
                for (i = 0; i < shape_set->nb_normal_index; i++) {
                    int normal_offset = i * NBT_COMPONENT_COUNT;
                    get_shape_nbt_xyz(shape_set, SHAPE_BASE, i,
                                      (f32 *)normal_buffer + normal_offset);
                    for (j = 0; j < shape_set->nb_shape; j++) {
                        f32 weight = pobj_max(min_weight, weights[j]);
                        f32 delta[NBT_COMPONENT_COUNT];
                        int k;

                        get_shape_nbt_xyz(shape_set, j + SHAPE_FIRST_DELTA, i, delta);
                        for (k = 0; k < NBT_COMPONENT_COUNT; k++) {
                            ((f32 *)normal_buffer + normal_offset)[k] += delta[k] * weight;
                        }
                    }
                }
            } else {
                for (i = 0; i < shape_set->nb_normal_index; i++) {
                    get_shape_normal_xyz(shape_set, SHAPE_BASE, i, &normal_buffer[i]);
                    for (j = 0; j < shape_set->nb_shape; j++) {
                        f32 weight = pobj_max(min_weight, weights[j]);
                        Vec delta;

                        get_shape_normal_xyz(shape_set, j + SHAPE_FIRST_DELTA, i, &delta);
                        normal_buffer[i].x += delta.x * weight;
                        normal_buffer[i].y += delta.y * weight;
                        normal_buffer[i].z += delta.z * weight;
                    }
                }
            }
        }
    }
    interpretShapeAnimDisplayList(pobj, vertex_buffer, normal_buffer);
}

#undef pobj_min
#undef pobj_max

static void interpretShapeAnimDisplayList(HSD_PObj *pobj, Vec *vertex, Vec *normal)
{
    u8 *display = pobj->mDisplayList;
    int length = pobj->mDisplayListBlocks * HSD_DISPLAY_LIST_BLOCK_SIZE;
    int bytes_read = 0;

    while (bytes_read + GX_PRIMITIVE_HEADER_SIZE < length) {
        int vertex_count = (display[GX_PRIMITIVE_COUNT_HIGH] << CHAR_BIT) |
                           display[GX_PRIMITIVE_COUNT_LOW];
        int offset = GX_PRIMITIVE_HEADER_SIZE;
        int vertex_id, attr_id;

        if ((display[GX_PRIMITIVE_OPCODE] & GX_OPCODE_MASK) == GX_NOP) {
            break;
        }
        GXBegin((GXPrimitive) (display[GX_PRIMITIVE_OPCODE] & GX_OPCODE_MASK),
                (GXVtxFmt) (display[GX_PRIMITIVE_OPCODE] & GX_VAT_MASK), vertex_count);
        for (vertex_id = 0; vertex_id < vertex_count; vertex_id++) {
            attr_id = 0;
            while (1) {
                HSD_VtxDescList *desc = &pobj->mVtxAttr[attr_id];
                u16 attr_value;

                if (desc->attr == GX_VA_NULL) {
                    break;
                }
                attr_value = display[offset++];
                switch (desc->attr) {
                case GX_VA_PNMTXIDX:
                case GX_VA_TEX0MTXIDX:
                case GX_VA_TEX1MTXIDX:
                case GX_VA_TEX2MTXIDX:
                case GX_VA_TEX3MTXIDX:
                case GX_VA_TEX4MTXIDX:
                case GX_VA_TEX5MTXIDX:
                case GX_VA_TEX6MTXIDX:
                case GX_VA_TEX7MTXIDX:
                    GXTexCoord1u8(attr_value);
                    break;

                case GX_VA_POS:
                    if (desc->type == GX_INDEX16) {
                        attr_value = (attr_value << CHAR_BIT) | display[offset++];
                    }
                    GXPosition3f32(vertex[attr_value].x, vertex[attr_value].y,
                                   vertex[attr_value].z);
                    break;

                case GX_VA_NRM:
                    if (desc->type == GX_INDEX16) {
                        attr_value = (attr_value << CHAR_BIT) | display[offset++];
                    }
                    GXNormal3f32(normal[attr_value].x, normal[attr_value].y,
                                 normal[attr_value].z);
                    break;

                case GX_VA_NBT:
                    if (desc->type == GX_INDEX16) {
                        attr_value = (attr_value << CHAR_BIT) | display[offset++];
                    }
                    attr_value *= NBT_VECTOR_COUNT;
                    GXNormal3f32(normal[attr_value + NBT_NORMAL].x,
                                 normal[attr_value + NBT_NORMAL].y,
                                 normal[attr_value + NBT_NORMAL].z);
                    GXNormal3f32(normal[attr_value + NBT_BINORMAL].x,
                                 normal[attr_value + NBT_BINORMAL].y,
                                 normal[attr_value + NBT_BINORMAL].z);
                    GXNormal3f32(normal[attr_value + NBT_TANGENT].x,
                                 normal[attr_value + NBT_TANGENT].y,
                                 normal[attr_value + NBT_TANGENT].z);
                    break;

                case GX_VA_TEX0:
                case GX_VA_TEX1:
                case GX_VA_TEX2:
                case GX_VA_TEX3:
                case GX_VA_TEX4:
                case GX_VA_TEX5:
                case GX_VA_TEX6:
                case GX_VA_TEX7:
                    if (desc->type == GX_INDEX16) {
                        attr_value = (attr_value << CHAR_BIT) | display[offset++];
                        GXTexCoord1x16(attr_value);
                    } else {
                        GXTexCoord1x8(attr_value);
                    }
                    break;

                case GX_VA_CLR0:
                case GX_VA_CLR1:
                    if (desc->type == GX_INDEX16) {
                        attr_value = (attr_value << CHAR_BIT) | display[offset++];
                        GXColor1x16(attr_value);
                    } else if (desc->type == GX_INDEX8) {
                        GXColor1x8(attr_value);
                    } else {
                        switch (desc->comp_type) {
                        case GX_RGB565:
                        case GX_RGBA4:
                            GXColor1u16((attr_value << CHAR_BIT) | display[offset++]);
                            break;
                        case GX_RGB8:
                        case GX_RGBA6:
                            GXColor3u8(attr_value, display[offset + GX_COLOR_TAIL_FIRST],
                                       display[offset + GX_COLOR_TAIL_SECOND]);
                            offset += GX_PACKED_COLOR_24_SIZE - sizeof(u8);
                            break;
                        case GX_RGBA8:
                        case GX_RGBX8:
                            GXColor4u8(attr_value, display[offset + GX_COLOR_TAIL_FIRST],
                                       display[offset + GX_COLOR_TAIL_SECOND],
                                       display[offset + GX_COLOR_TAIL_THIRD]);
                            offset += sizeof(u32) - sizeof(u8);
                            break;
                        }
                    }
                    break;
                default:
                    if (desc->type == GX_INDEX16) {
                        offset++;
                    }
                    OSReport("attr(%d) is not supported by sysdolphin\n",
                             desc->attr);
                    break;
                }
                attr_id++;
            }
        }
        GXEnd();
        bytes_read += offset;
        display += offset;
    }
}

static inline void decode_u8_xyz(const u8 *src, Vec *dst, int scale)
{
    dst->x = (f32) src[SHAPE_X] / scale;
    dst->y = (f32) src[SHAPE_Y] / scale;
    dst->z = (f32) src[SHAPE_Z] / scale;
}

static inline void decode_s8_xyz(const s8 *src, Vec *dst, int scale)
{
    dst->x = (f32) src[SHAPE_X] / scale;
    dst->y = (f32) src[SHAPE_Y] / scale;
    dst->z = (f32) src[SHAPE_Z] / scale;
}

static inline void decode_u16_xyz(const u16 *src, Vec *dst, int scale)
{
    dst->x = (f32) src[SHAPE_X] / scale;
    dst->y = (f32) src[SHAPE_Y] / scale;
    dst->z = (f32) src[SHAPE_Z] / scale;
}

static inline void decode_s16_xyz(const s16 *src, Vec *dst, int scale)
{
    dst->x = (f32) src[SHAPE_X] / scale;
    dst->y = (f32) src[SHAPE_Y] / scale;
    dst->z = (f32) src[SHAPE_Z] / scale;
}

static void get_shape_nbt_xyz(HSD_ShapeSet* shape_set, int shape_id,
                              int record_index,
                              f32 dst[NBT_COMPONENT_COUNT])
{
    u8* index_array = shape_set->normal_index[shape_id];
    int i, index;
    void* packed;

    HSD_ASSERTLINE(1196, shape_set->normal_desc->attr == GX_VA_NBT);

    if (shape_set->normal_desc->type == GX_INDEX16) {
        index = index_array[record_index * sizeof(u16) + SHAPE_INDEX_HIGH_BYTE];
        index = (index << CHAR_BIT) +
                index_array[record_index * sizeof(u16) + SHAPE_INDEX_LOW_BYTE];
    } else {
        index = index_array[record_index];
    }

    HSD_ASSERTLINE(1205, shape_set->normal_desc->comp_cnt == GX_NRM_XYZ);

    packed = (u8*) shape_set->normal_desc->base +
             index * shape_set->normal_desc->stride;

    if (shape_set->normal_desc->comp_type == GX_F32) {
        memcpy(dst, packed, sizeof(f32[NBT_COMPONENT_COUNT]));
    } else {
        int scale = 1 << shape_set->normal_desc->frac;
        switch (shape_set->normal_desc->comp_type) {
        case GX_U8:
            for (i = 0; i < NBT_COMPONENT_COUNT; i++) {
                dst[i] = (f32) ((u8*) packed)[i] / scale;
            }
            break;
        case GX_S8:
            for (i = 0; i < NBT_COMPONENT_COUNT; i++) {
                dst[i] = (f32) ((s8*) packed)[i] / scale;
            }
            break;
        case GX_U16:
            for (i = 0; i < NBT_COMPONENT_COUNT; i++) {
                dst[i] = (f32) ((u16*) packed)[i] / scale;
            }
            break;
        case GX_S16:
            for (i = 0; i < NBT_COMPONENT_COUNT; i++) {
                dst[i] = (f32) ((s16*) packed)[i] / scale;
            }
            break;
        default:
            HSD_Panic(__FILE__, 1236, "unexpected normal type.");
        }
    }
}

static void get_shape_normal_xyz(HSD_ShapeSet *shape_set, int shape_id,
                                 int record_index, Vec *dst)
{
    u8* index_array = shape_set->normal_index[shape_id];
    int index;
    void* packed;

    if (shape_set->normal_desc->type == GX_INDEX16) {
        index = index_array[record_index * sizeof(u16) + SHAPE_INDEX_HIGH_BYTE];
        index = (index << CHAR_BIT) +
                index_array[record_index * sizeof(u16) + SHAPE_INDEX_LOW_BYTE];
    } else {
        index = index_array[record_index];
    }

    HSD_ASSERTLINE(1140, shape_set->normal_desc->comp_cnt == GX_NRM_XYZ);
    packed = (u8*) shape_set->normal_desc->base +
             index * shape_set->normal_desc->stride;

    if (shape_set->normal_desc->comp_type == GX_F32) {
        memcpy(dst, packed, sizeof(Vec));
    } else {
        int scale = 1 << shape_set->normal_desc->frac;
        switch (shape_set->normal_desc->comp_type) {
        case GX_U8:
            decode_u8_xyz(packed, dst, scale);
            break;
        case GX_S8:
            decode_s8_xyz(packed, dst, scale);
            break;
        case GX_U16:
            decode_u16_xyz(packed, dst, scale);
            break;
        case GX_S16:
            decode_s16_xyz(packed, dst, scale);
            break;
        default:
            HSD_Panic(__FILE__, 1183, "unexpected normal type.");
        }
    }
}

static void get_shape_vertex_xyz(HSD_ShapeSet *shape_set, int shape_id,
                                 int record_index, Vec *dst)
{
    u8* index_array = shape_set->vertex_index[shape_id];
    int index;
    void* packed;

    if (shape_set->vertex_desc->type == GX_INDEX16) {
        index = index_array[record_index * sizeof(u16) + SHAPE_INDEX_HIGH_BYTE];
        index = (index << CHAR_BIT) +
                index_array[record_index * sizeof(u16) + SHAPE_INDEX_LOW_BYTE];
    } else {
        index = index_array[record_index];
    }

    HSD_ASSERTLINE(1077, shape_set->vertex_desc->comp_cnt == GX_POS_XYZ);
    packed = (u8*) shape_set->vertex_desc->base +
             index * shape_set->vertex_desc->stride;

    if (shape_set->vertex_desc->comp_type == GX_F32) {
        memcpy(dst, packed, sizeof(Vec));
    } else {
        int scale = 1 << shape_set->vertex_desc->frac;
        switch (shape_set->vertex_desc->comp_type) {
        case GX_U8:
            decode_u8_xyz(packed, dst, scale);
            break;

        case GX_S8:
            decode_s8_xyz(packed, dst, scale);
            break;

        case GX_U16:
            decode_u16_xyz(packed, dst, scale);
            break;

        case GX_S16:
            decode_s16_xyz(packed, dst, scale);
            break;

        default:
            HSD_Panic(__FILE__, 1120, "unexpected vertex type.\n");
        }
    }
}

void HSD_ClearVtxDesc(void)
{
    GXClearVtxDesc();
    prev_vtxdesclist_array = NULL;
    prev_vtxdesc = NULL;
}

static inline void PObjCountVertices(HSD_PObj *pobj, u32 *vertices, u32 *polygons)
{
    GXPrimitive primitive;
    HSD_VtxDescList *desc;
    u8 *display;
    int element_size;
    int vertex_size = 0;
    int display_size;
    GXAttr attr;

    for (desc = pobj->mVtxAttr; (attr = desc->attr) != GX_VA_NULL; desc++) {
        switch (desc->type) {
        case GX_INDEX8:
            vertex_size += sizeof(u8);
            break;
        case GX_INDEX16:
            vertex_size += sizeof(u16);
            break;
        case GX_DIRECT:
            if (attr == GX_VA_CLR0 || attr == GX_VA_CLR1) {
                switch (desc->comp_type) {
                case GX_RGB565:
                case GX_RGBA4:
                    element_size = sizeof(u16);
                    break;
                case GX_RGB8:
                case GX_RGBA6:
                    element_size = GX_PACKED_COLOR_24_SIZE;
                    break;
                case GX_RGBX8:
                case GX_RGBA8:
                    element_size = sizeof(u32);
                    break;
                }
            } else {
                switch (desc->comp_type) {
                case GX_U8:
                case GX_S8:
                    element_size = sizeof(u8);
                    break;
                case GX_U16:
                case GX_S16:
                    element_size = sizeof(u16);
                    break;
                case GX_F32:
                    element_size = sizeof(f32);
                    break;
                default:
                    return;
                }
            }
            switch (attr) {
            case GX_VA_PNMTXIDX:
                vertex_size += sizeof(u8);
                break;
            case GX_VA_POS:
                if (desc->comp_cnt == GX_POS_XY) {
                    vertex_size += XY_COMPONENT_COUNT * element_size;
                } else {
                    vertex_size += XYZ_COMPONENT_COUNT * element_size;
                }
                break;
            case GX_VA_NRM:
                if (desc->comp_cnt == GX_NRM_XYZ) {
                    vertex_size += XYZ_COMPONENT_COUNT * element_size;
                }
                break;
            case GX_VA_CLR0:
            case GX_VA_CLR1:
                vertex_size += element_size;
                break;
            case GX_VA_TEX0:
            case GX_VA_TEX1:
            case GX_VA_TEX2:
            case GX_VA_TEX3:
            case GX_VA_TEX4:
            case GX_VA_TEX5:
            case GX_VA_TEX6:
            case GX_VA_TEX7:
                if (desc->comp_cnt == GX_TEX_S) {
                    vertex_size += element_size;
                } else {
                    vertex_size += ST_COMPONENT_COUNT * element_size;
                }
                break;
            default:
                return;
            }
            break;
        }
    }

    display = pobj->mDisplayList;
    display_size = pobj->mDisplayListBlocks * HSD_DISPLAY_LIST_BLOCK_SIZE;
    if (display != NULL) {
        int offset = 0;

        while (offset < display_size) {
            primitive = display[offset++] & GX_OPCODE_MASK;
            if (primitive != GX_NOP) {
                u32 count = ((u16)display[offset] << CHAR_BIT) +
                            display[offset + (GX_PRIMITIVE_COUNT_LOW -
                                              GX_PRIMITIVE_COUNT_HIGH)];
                *vertices += count;
                offset += count * vertex_size + sizeof(u16);
                switch (primitive) {
                case GX_TRIANGLES:
                    *polygons += count / TRIANGLE_VERTEX_COUNT;
                    break;
                case GX_TRIANGLESTRIP:
                case GX_TRIANGLEFAN:
                    *polygons += count - (TRIANGLE_VERTEX_COUNT - 1);
                    break;
                case GX_QUADS:
                    *polygons += count / (QUAD_VERTEX_COUNT / TRIANGLES_PER_QUAD);
                    break;
                }
            }
        }
    }
}

static inline void PObjCountVerticesAll(HSD_PObj *pobj, u32 *vertices, u32 *polygons)
{
    u32 vertex_count, polygon_count;

    polygon_count = vertex_count = 0;

    for (; pobj != NULL; pobj = pobj->mNext) {
        PObjCountVertices(pobj, &vertex_count, &polygon_count);
    }

    *vertices = vertex_count;
    *polygons = polygon_count;
}

void HSD_PObjCountVertices(HSD_PObj *pobj, u32 *vertices, u32 *polygons)
{
    u32 vertex_count, polygon_count;

    PObjCountVerticesAll(pobj, &vertex_count, &polygon_count);

    if (vertices != NULL) {
        *vertices = vertex_count;
    }
    if (polygons != NULL) {
        *polygons = polygon_count;
    }
}

static inline void resolveEnvelope(HSD_SList *list, HSD_EnvelopeDesc **edesc_p)
{
    if (list == NULL || edesc_p == NULL) {
        return;
    }

    for (; list != NULL && *edesc_p != NULL; list = list->next, edesc_p++) {
        HSD_Envelope *env = list->data;
        HSD_EnvelopeDesc *edesc = *edesc_p;

        while (env != NULL && edesc->joint != NULL) {
            HSD_JObjUnrefThis(env->jobj);
            env->jobj = HSD_IDGetDataFromTable(NULL, (u32)edesc->joint, NULL);
            HSD_ASSERTLINE(709, env->jobj);
            HSD_JObjRefThis(env->jobj);
            env = env->next;
            edesc++;
        }
    }
}

static inline void PObjResolveRefs(HSD_PObj *pobj, HSD_PObjDesc *desc)
{
    if (pobj == NULL || desc == NULL) {
        return;
    }
    switch (pobj->mFlags & HSD_POBJ_TYPE_MASK) {
    case HSD_POBJ_ENVELOPE:
        resolveEnvelope(pobj->u.envelope_list, desc->u.envelope_p);
        break;
    case HSD_POBJ_SKIN:
        HSD_JObjUnrefThis(pobj->u.jobj);
        pobj->u.jobj = NULL;
        if (desc->u.joint != NULL) {
            pobj->u.jobj = HSD_IDGetDataFromTable(NULL, (u32)desc->u.joint, NULL);
            HSD_ASSERTLINE(736, pobj->u.jobj);
            HSD_JObjRefThis(pobj->u.jobj);
        }
        break;
    }
}

void HSD_PObjResolveRefsAll(HSD_PObj *pobj, HSD_PObjDesc *desc)
{
    for (; pobj != NULL && desc != NULL; pobj = pobj->mNext, desc = desc->next) {
        PObjResolveRefs(pobj, desc);
    }
}

static inline void PObjRemove(HSD_PObj *pobj)
{
    if (pobj != NULL) {
        pobj->class_info->parent.release(pobj);
        pobj->class_info->parent.destroy(pobj);
    }
}

void HSD_PObjRemoveAll(HSD_PObj *pobj)
{
    while (pobj != NULL) {
        HSD_PObj *next = pobj->mNext;
        PObjRemove(pobj);
        pobj = next;
    }
}

void HSD_PObjSetDefaultClass(HSD_PObjInfo *info)
{
    if (info != NULL) {
        HSD_ASSERT(hsdIsDescendantOf(info, &hsdPObj));
    }
    default_class = info;
}

static inline HSD_PObj *PObjAlloc(void)
{
    HSD_PObj *pobj = hsdNew(default_class != NULL
                               ? &default_class->parent : &hsdPObj.parent);

    HSD_ASSERTLINE(676, pobj);
    return pobj;
}

HSD_PObj *HSD_PObjLoadDesc(HSD_PObjDesc *desc)
{
    if (desc != NULL) {
        HSD_PObj *pobj;
        HSD_ClassInfo *info;

        if (desc->class_name == NULL || (info = hsdSearchClassInfo(desc->class_name)) == NULL) {
            pobj = PObjAlloc();
        } else {
            pobj = hsdNew(info);
            HSD_ASSERTLINE(578, pobj);
        }
        pobj->class_info->load(pobj, desc);
        return pobj;
    } else {
        return NULL;
    }
}

static inline HSD_ShapeSet *ShapeSetAlloc(void)
{
    HSD_ShapeSet *shape_set = hsdAllocMemPiece(sizeof(HSD_ShapeSet));

    HSD_ASSERTLINE(481, shape_set);
    memset(shape_set, 0, sizeof(HSD_ShapeSet));
    return shape_set;
}

static inline HSD_ShapeSet *loadShapeSetDesc(HSD_ShapeSetDesc *desc)
{
    int i;
    HSD_ShapeSet *shape_set = ShapeSetAlloc();

    shape_set->flags = desc->flags;
    shape_set->nb_shape = desc->nb_shape;
    shape_set->nb_vertex_index = desc->nb_vertex_index;
    shape_set->vertex_desc = desc->vertex_desc;
    shape_set->vertex_index = desc->vertex_index;
    shape_set->nb_normal_index = desc->nb_normal_index;
    shape_set->normal_desc = desc->normal_desc;
    shape_set->normal_index = desc->normal_index;

    if (shape_set->flags & HSD_SHAPE_SET_WEIGHTS) {
        shape_set->u.shape_weights = HSD_Alloc(shape_set->nb_shape * sizeof(f32));
        for (i = 0; i < shape_set->nb_shape; i++) {
            shape_set->u.shape_weights[i] = 0.0f;
        }
    } else {
        shape_set->u.shape_position = 0.0f;
    }
    return shape_set;
}

static inline HSD_Envelope *EnvelopeAlloc(void)
{
    HSD_Envelope *envelope = hsdAllocMemPiece(sizeof(HSD_Envelope));
    HSD_ASSERTLINE(424, envelope);
    memset(envelope, 0, sizeof(HSD_Envelope));
    return envelope;
}

static inline HSD_SList *loadEnvelopeDesc(HSD_EnvelopeDesc **edesc_p)
{
    HSD_SList *list = NULL;
    HSD_SList **list_p = &list;

    if (edesc_p == NULL) {
        return NULL;
    }
    while (*edesc_p != NULL) {
        HSD_Envelope *envelope = NULL;
        HSD_Envelope **env_p = &envelope;
        HSD_EnvelopeDesc *edesc = *edesc_p;

        while (edesc->joint != NULL) {
            *env_p = EnvelopeAlloc();
            (*env_p)->weight = edesc->weight;
            env_p = &(*env_p)->next;
            edesc++;
        }
        *list_p = HSD_SListAlloc();
        (*list_p)->data = envelope;
        list_p = &(*list_p)->next;
        edesc_p++;
    }
    return list;
}

static int PObjLoad(HSD_PObj *pobj, HSD_PObjDesc *desc)
{
    pobj->mNext = HSD_PObjLoadDesc(desc->next);
    pobj->mVtxAttr = desc->verts;
    pobj->mFlags = desc->flags;
    pobj->mDisplayListBlocks = desc->n_display;
    pobj->mDisplayList = desc->display;

    switch (pobj->mFlags & HSD_POBJ_TYPE_MASK) {
    case HSD_POBJ_SHAPE_ANIM:
        pobj->u.shape_set = loadShapeSetDesc(desc->u.shape_set);
        break;
    case HSD_POBJ_ENVELOPE:
        pobj->u.envelope_list = loadEnvelopeDesc(desc->u.envelope_p);
        break;
    case HSD_POBJ_SKIN:
        break;
    default:
        HSD_Panic(__FILE__, 553, "pobj: unexected type.\n");
        break;
    }
    return 0;
}

static inline void PObjAnim(HSD_PObj *pobj)
{
    if (pobj) {
        HSD_AObjInterpretAnim(pobj->mAObj, pobj, pobj->class_info->update);
    }
}

void HSD_PObjAnimAll(HSD_PObj *pobj)
{
    HSD_PObj *cur;

    if (pobj) {
        for (cur = pobj; cur; cur = cur->mNext) {
            PObjAnim(cur);
        }
    }
}

static void PObjUpdateFunc(void *object, u32 type, HSD_ObjData *value)
{
    HSD_PObj *pobj = object;

    if (pobj && (pobj->mFlags & HSD_POBJ_TYPE_MASK) == HSD_POBJ_SHAPE_ANIM) {
        HSD_ShapeSet *shape = pobj->u.shape_set;
        if (shape->flags & HSD_SHAPE_SET_WEIGHTS) {
            shape->u.shape_weights[type - HSD_SHAPE_WEIGHT_CHANNEL_BASE] = value->scalar;
        } else {
            shape->u.shape_position = value->scalar;
        }
    }
}

static inline void PObjReqAnimByFlags(HSD_PObj *pobj, enum HSD_AnimFlags flags, f32 frame)
{
    if (pobj && ((u32)flags & HSD_POBJ_ANIM)) {
        HSD_AObjReqAnim(pobj->mAObj, frame);
    }
}

void HSD_PObjReqAnimAllByFlags(HSD_PObj *pobj, enum HSD_AnimFlags flags, f32 frame)
{
    HSD_PObj *cur;

    if (pobj) {
        for (cur = pobj; cur; cur = cur->mNext) {
            PObjReqAnimByFlags(cur, flags, frame);
        }
    }
}

static inline void PObjAddAnim(HSD_PObj *pobj, HSD_ShapeAnim *shape_anim)
{
    if (pobj) {
        if (pobj->mAObj) {
            HSD_AObjRemove(pobj->mAObj);
        }
        pobj->mAObj = HSD_AObjLoadDesc(shape_anim->aobjdesc);
    }
}

void HSD_PObjAddAnimAll(HSD_PObj *pobj, HSD_ShapeAnim *shape_anim)
{
    HSD_PObj *cur;
    HSD_ShapeAnim *anim;

    if (!pobj || !shape_anim) {
        return;
    }

    cur = pobj;
    anim = shape_anim;
    while (cur) {
        PObjAddAnim(cur, anim);
        cur = cur->mNext;
        anim = anim ? anim->next : NULL;
    }
}

static inline void PObjRemoveAnimByFlags(HSD_PObj *pobj, enum HSD_AnimFlags flags)
{
    if (pobj && ((u32)flags & HSD_POBJ_ANIM)) {
        HSD_AObjRemove(pobj->mAObj);
        pobj->mAObj = NULL;
    }
}

void HSD_PObjRemoveAnimAllByFlags(HSD_PObj *pobj, enum HSD_AnimFlags flags)
{
    HSD_PObj *cur;

    if (pobj) {
        for (cur = pobj; cur; cur = cur->mNext) {
            PObjRemoveAnimByFlags(cur, flags);
        }
    }
}

void *HSD_SetNormalBuffer(void *buffer, u32 count)
{
    Vec *old = normal_buffer;

    normal_buffer_size = count;
    normal_buffer = buffer;
    return old;
}

void *HSD_SetVertexBuffer(void *buffer, u32 count)
{
    Vec *old = vertex_buffer;

    vertex_buffer_size = count;
    vertex_buffer = buffer;
    return old;
}
