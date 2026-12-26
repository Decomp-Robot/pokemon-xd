#ifndef HSD_TEXP_H
#define HSD_TEXP_H

#include <types.h>
#include <dolphin/gx/GXEnum.h>
#include <hsd/forward.h>

typedef enum _HSD_TExpType {
    HSD_TE_ZERO,
    HSD_TE_TEV,
    HSD_TE_TEX,
    HSD_TE_RAS,
    HSD_TE_CNST,
    HSD_TE_IMM,
    HSD_TE_KONST,
    HSD_TE_ALL
} HSD_TExpType;

typedef enum _HSD_TEInput {
    HSD_TE_END,
    HSD_TE_RGB,
    HSD_TE_R,
    HSD_TE_G,
    HSD_TE_B,
    HSD_TE_A,
    HSD_TE_X,
    HSD_TE_0,
    HSD_TE_1,
    HSD_TE_1_8,
    HSD_TE_2_8,
    HSD_TE_3_8,
    HSD_TE_4_8,
    HSD_TE_5_8,
    HSD_TE_6_8,
    HSD_TE_7_8,
    HSD_TE_UNDEF = 0xFF
} HSD_TEInput;

typedef enum TevInputIndex {
    TEV_INPUT_A,
    TEV_INPUT_B,
    TEV_INPUT_C,
    TEV_INPUT_D,
    TEV_INPUT_COUNT
} TevInputIndex;

typedef enum _HSD_TEType {
    HSD_TE_U8,
    HSD_TE_U16,
    HSD_TE_U32,
    HSD_TE_F32,
    HSD_TE_F64
} HSD_TEType;

typedef struct _HSD_TExpIn {
    u8 type;
    u8 sel;
    u8 arg;
    u8 reserved;
    _HSD_TExp *texp;
} HSD_TExpIn;

#define HSD_TEXP_INPUTS_PER_CHANNEL TEV_INPUT_COUNT

typedef struct _HSD_TExpCnstNode {
    HSD_TExpType type;
    _HSD_TExp *mNext;
    const void *value;
    u8 comp;
    u8 ctype;
    u8 reg;
    u8 reg_comp;
    u8 ref;
    u8 reserved;
} HSD_TExpCnstNode;

typedef struct _HSD_TExpTevNode {
    HSD_TExpType type;
    _HSD_TExp *mNext;
    int cref;
    u8 c_dst;
    u8 cop;
    GXBool c_clamp;
    u8 cbias;
    u8 cscale;
    u8 c_range;
    u8 reserved0[2];
    int aref;
    u8 a_dst;
    u8 aop;
    GXBool a_clamp;
    u8 abias;
    u8 ascale;
    u8 a_range;
    u8 tex_swap;
    u8 ras_swap;
    u8 kcsel;
    u8 kasel;
    u8 reserved1[2];
    GXTevColorChan swap[4];
    HSD_TExpIn color_in[HSD_TEXP_INPUTS_PER_CHANNEL];
    HSD_TExpIn alpha_in[HSD_TEXP_INPUTS_PER_CHANNEL];
    _HSD_TObj *tobj;
    u8 ras_chan;
} HSD_TExpTevNode;

typedef struct _HSD_TExpHeader {
    HSD_TExpType type;
    _HSD_TExp *mNext;
} HSD_TExpHeader;

struct _HSD_TExp {
    union {
        HSD_TExpHeader head;
        HSD_TExpCnstNode cnst;
        HSD_TExpTevNode tev;
    };
};

#define HSD_TEXP_MAX_NUM 32

typedef struct _HSD_TExpDag {
    _HSD_TExp *texp;
    u8 id;
    u8 num_pred;
    u8 num_succ;
    u8 reserved;
    struct _HSD_TExpDag *pred[2 * HSD_TEXP_INPUTS_PER_CHANNEL];
} HSD_TExpDag;

typedef enum _HSD_TExpRegSlot {
    HSD_TEXP_REG0,
    HSD_TEXP_REG1,
    HSD_TEXP_REG2,
    HSD_TEXP_REG_PREV,
    HSD_TEXP_REG_COUNT
} HSD_TExpRegSlot;

#define HSD_TEXP_COLOR_COMPONENTS 3
#define HSD_TEXP_ALPHA_COMPONENTS 1

typedef struct _HSD_TExpRegUse {
    u8 color;
    u8 alpha;
} HSD_TExpRegUse;

typedef struct _HSD_TExpRegInfo {
    u8 unknown_before_regs[12];
    HSD_TExpRegUse konst[GX_MAX_KCOLOR];
    HSD_TExpRegUse tev[HSD_TEXP_REG_COUNT];
    u8 unknown_after_regs[16];
} HSD_TExpRegInfo;

typedef struct _HSD_TExpTevDesc _HSD_TExpTevDesc;

#define HSD_TEXP_TEX ((_HSD_TExp *)-1)
#define HSD_TEXP_RAS ((_HSD_TExp *)-2)

#ifdef __cplusplus
extern "C" {
#endif
HSD_TExpType HSD_TExpGetType(_HSD_TExp *texp);
void HSD_TExpOrder(_HSD_TExp *texp, _HSD_TObj *tobj, GXChannelID channel);
void HSD_TExpColorSwap(_HSD_TExp *texp, GXTevColorChan red,
                       GXTevColorChan green, GXTevColorChan blue,
                       GXTevColorChan alpha);
_HSD_TExp *HSD_TExpCnst(const void *value, HSD_TEInput component,
                        HSD_TEType valueType, _HSD_TExp **list);
_HSD_TExp *HSD_TExpTev(_HSD_TExp **list);
void HSD_TExpColorOp(_HSD_TExp *texp, GXTevOp op, GXTevBias bias,
                     GXTevScale scale, GXBool clamp);
void HSD_TExpAlphaOp(_HSD_TExp *texp, GXTevOp op, GXTevBias bias,
                     GXTevScale scale, GXBool clamp);
void HSD_TExpColorIn(_HSD_TExp *texp, HSD_TEInput selA, _HSD_TExp *expA,
                     HSD_TEInput selB, _HSD_TExp *expB,
                     HSD_TEInput selC, _HSD_TExp *expC,
                     HSD_TEInput selD, _HSD_TExp *expD);
void HSD_TExpAlphaIn(_HSD_TExp *texp, HSD_TEInput selA, _HSD_TExp *expA,
                     HSD_TEInput selB, _HSD_TExp *expB,
                     HSD_TEInput selC, _HSD_TExp *expC,
                     HSD_TEInput selD, _HSD_TExp *expD);
void HSD_TExpRef(_HSD_TExp *texp, u8 sel);
void HSD_TExpUnref(_HSD_TExp *texp, u8 sel);
int HSD_TExpSimplify(_HSD_TExp *texp);
int HSD_TExpSimplify2(_HSD_TExp *texp);
_HSD_TExp *HSD_TExpFreeList(_HSD_TExp *list, HSD_TExpType type, s32 all);
void HSD_TExpFreeTevDesc(_HSD_TExpTevDesc *tevdesc);
int HSD_TExpMakeDag(_HSD_TExp *root, HSD_TExpDag *dag);
void HSD_TExpSchedule(int num, HSD_TExpDag *dag, _HSD_TExp **order, HSD_TExpRegInfo *reginfo);
int HSD_TExpCompile(_HSD_TExp *texp, _HSD_TExpTevDesc **tevdesc, _HSD_TExp **list);
void HSD_TExpSetReg(HSD_TExpCnstNode *clist);
void HSD_TExpSetupTev(_HSD_TExpTevDesc *tevdesc, _HSD_TExp *texp);
#ifdef __cplusplus
}
#endif

#endif
