#ifndef HSD_ROBJ_H
#define HSD_ROBJ_H

#include <types.h>
#include <hsd/forward.h>
#include <hsd/fobj.h>
#include <hsd/objalloc.h>

#define HSD_ROBJ_UPDATE_SHIFT 31
#define HSD_ROBJ_ANIM_MASK 0x80

typedef enum _HSD_RObjFlagMask {
    HSD_ROBJ_UPDATE_FLAG = 1U << HSD_ROBJ_UPDATE_SHIFT,
    HSD_ROBJ_TYPE_MASK = 0x70000000,
    HSD_ROBJ_SUBTYPE_MASK = 0x0FFFFFFF
} HSD_RObjFlagMask;

static const u32 HSD_ROBJ_ANY_SUBTYPE = 0;

typedef enum _HSD_RObjType {
    HSD_ROBJ_TYPE_EXP = 0x00000000,
    HSD_ROBJ_TYPE_JOBJ = 0x10000000,
    HSD_ROBJ_TYPE_LIMIT = 0x20000000,
    HSD_ROBJ_TYPE_BCEXP = 0x30000000,
    HSD_ROBJ_TYPE_IK_DATA = 0x40000000
} HSD_RObjType;

typedef enum _HSD_RObjJObjSubtype {
    HSD_ROBJ_JOBJ_POSITION = 1,
    HSD_ROBJ_JOBJ_DIRECTION,
    HSD_ROBJ_JOBJ_UP,
    HSD_ROBJ_JOBJ_ORIENTATION
} HSD_RObjJObjSubtype;

typedef enum _HSD_RObjLimitSubtype {
    HSD_ROBJ_LIMIT_ROT_X_MIN = 1,
    HSD_ROBJ_LIMIT_ROT_X_MAX,
    HSD_ROBJ_LIMIT_ROT_Y_MIN,
    HSD_ROBJ_LIMIT_ROT_Y_MAX,
    HSD_ROBJ_LIMIT_ROT_Z_MIN,
    HSD_ROBJ_LIMIT_ROT_Z_MAX,
    HSD_ROBJ_LIMIT_TRANS_X_MIN,
    HSD_ROBJ_LIMIT_TRANS_X_MAX,
    HSD_ROBJ_LIMIT_TRANS_Y_MIN,
    HSD_ROBJ_LIMIT_TRANS_Y_MAX,
    HSD_ROBJ_LIMIT_TRANS_Z_MIN,
    HSD_ROBJ_LIMIT_TRANS_Z_MAX
} HSD_RObjLimitSubtype;

typedef f32 (*HSD_ExpFunc)(f32 *args);

typedef union _HSD_ExpCode {
    HSD_ExpFunc function;
    u8 *bytes;
} HSD_ExpCode;

typedef struct _HSD_RObjIKData {
    f32 length;
    f32 twist;
} HSD_RObjIKData;

struct _HSD_RObjAnim {
    HSD_RObjAnim *mNext;
    HSD_AObjDesc *mAObjDesc;
};

typedef struct _HSD_RObjExp HSD_RObjExp;
typedef struct _HSD_RvalueDesc HSD_RvalueDesc;
typedef struct _HSD_ExpDesc HSD_ExpDesc;
typedef struct _HSD_ByteCodeExpDesc HSD_ByteCodeExpDesc;

struct _HSD_RObjExp {
    HSD_ExpCode code;
    HSD_Rvalue *rvalue;
    u32 nargs;
    u8 bytecode;
};

struct _HSD_RObj {
    HSD_RObj *mNext;
    u32 mFlags;
    union {
        HSD_JObj *jobj;
        HSD_RObjExp exp;
        f32 value;
        HSD_RObjIKData ik;
    } u;
    HSD_AObj *mAObj;
};

struct _HSD_Rvalue {
    HSD_Rvalue *mNext;
    u32 mFlags;
    HSD_JObj *jobj;
};

struct _HSD_RvalueDesc {
    u32 flags;
    HSD_Joint *joint;
};

struct _HSD_ExpDesc {
    HSD_ExpFunc func;
    HSD_RvalueDesc *rvalue;
};

struct _HSD_ByteCodeExpDesc {
    u8 *bytecode;
    HSD_RvalueDesc *rvalue;
};

struct _HSD_RObjDesc {
    HSD_RObjDesc *mNext;
    u32 mFlags;
    union {
        HSD_Joint *joint;
        HSD_ExpDesc *exp;
        HSD_ByteCodeExpDesc *bcexp;
        f32 value;
        HSD_RObjIKData *ik;
    } u;
};

static inline int HSD_RObjIsType(HSD_RObj *robj, HSD_RObjType type)
{
    return (robj->mFlags & HSD_ROBJ_TYPE_MASK) == type ? 1 : 0;
}

static inline u32 HSD_RObjGetSubtype(HSD_RObj *robj)
{
    return robj == NULL ? 0 : robj->mFlags & HSD_ROBJ_SUBTYPE_MASK;
}

#ifdef __cplusplus
extern "C" {
#endif
void HSD_RObjRemoveAll(HSD_RObj *robj);
HSD_RObj *HSD_RObjAlloc(void);
HSD_RObj *HSD_RObjLoadDesc(HSD_RObjDesc *desc);
void HSD_RObjResolveRefsAll(HSD_RObj *robj, HSD_RObjDesc *desc);
void HSD_RObjUpdateAll(HSD_RObj *robj, HSD_JObj *jobj, HSD_AnimUpdate func);
void *HSD_SetExpArgBuffer(void *ptr, u32 nitems);
s32 HSD_RObjGetGlobalPosition(HSD_RObj *robj, HSD_RObjJObjSubtype subtype, Vec *position);
void HSD_RObjAddAnimAll(HSD_RObj *robj, HSD_RObjAnim *anim);
void HSD_RObjReqAnimAll(HSD_RObj *robj, f32 frame);
void HSD_RObjReqAnimAllByFlags(HSD_RObj *robj, u32 flags, f32 frame);
void HSD_RObjAnimAll(HSD_RObj *robj);
void HSD_RObjRemoveAnimAll(HSD_RObj *robj);
void HSD_RObjRemoveAnimAllByFlags(HSD_RObj *robj, u32 flags);
HSD_RObj *HSD_RObjGetByType(HSD_RObj *robj, HSD_RObjType type, u32 sub_type);
HSD_ObjAllocData *HSD_RvalueObjGetAllocData(void);
HSD_ObjAllocData *HSD_RObjGetAllocData(void);
void HSD_RObjInitAllocData(void);
void _HSD_RObjForgetMemory(void);
#ifdef __cplusplus
}
#endif

#endif
