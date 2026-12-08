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

typedef enum _HSD_TEType {
    HSD_TE_U8,
    HSD_TE_U16,
    HSD_TE_U32,
    HSD_TE_F32,
    HSD_TE_F64
} HSD_TEType;

struct _HSD_TExp {
    HSD_TExpType type;
    _HSD_TExp *mNext;
};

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
_HSD_TExp *HSD_TExpFreeList(_HSD_TExp *list, HSD_TExpType type, s32 all);
void HSD_TExpFreeTevDesc(_HSD_TExpTevDesc *tevdesc);
int HSD_TExpCompile(_HSD_TExp *texp, _HSD_TExpTevDesc **tevdesc, _HSD_TExp **list);
void HSD_TExpSetupTev(_HSD_TExpTevDesc *tevdesc, _HSD_TExp *texp);
#ifdef __cplusplus
}
#endif

#endif
