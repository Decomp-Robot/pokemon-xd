#include <hsd/assert.h>
#include <hsd/class.h>
#include <hsd/texp.h>
#include <hsd/debug.h>
#include <hsd/state.h>
#include <hsd/tev.h>
#include <hsd/tobj.h>

struct _HSD_TExpTevDesc {
    HSD_TevDesc desc;
    _HSD_TObj *tobj;
};

HSD_TExpType HSD_TExpGetType(_HSD_TExp *texp)
{
    if (texp == NULL) {
        return HSD_TE_ZERO;
    }
    if (texp == HSD_TEXP_TEX) {
        return HSD_TE_TEX;
    }
    if (texp == HSD_TEXP_RAS) {
        return HSD_TE_RAS;
    }
    return texp->head.type;
}

void HSD_TExpRef(_HSD_TExp *texp, u8 sel)
{
    switch (HSD_TExpGetType(texp)) {
    case HSD_TE_TEV:
        if (sel == HSD_TE_RGB) {
            texp->tev.cref++;
        } else {
            texp->tev.aref++;
        }
        break;
    case HSD_TE_CNST:
        texp->cnst.ref++;
        break;
    }
}

void HSD_TExpUnref(_HSD_TExp *texp, u8 sel)
{
    int i;

    switch (HSD_TExpGetType(texp)) {
    case HSD_TE_TEV:
        if (sel == HSD_TE_RGB) {
            if (texp->tev.cref != 0) {
                texp->tev.cref--;
            }
        } else {
            if (texp->tev.aref != 0) {
                texp->tev.aref--;
            }
        }
        if (texp->tev.cref == 0 && texp->tev.aref == 0) {
            for (i = 0; i < HSD_TEXP_INPUTS_PER_CHANNEL; i++) {
                HSD_TExpUnref(texp->tev.color_in[i].texp, texp->tev.color_in[i].sel);
                HSD_TExpUnref(texp->tev.alpha_in[i].texp, texp->tev.alpha_in[i].sel);
            }
        }
        break;
    case HSD_TE_CNST:
        if (texp->cnst.ref != 0) {
            texp->cnst.ref--;
        }
        break;
    }
}

static inline _HSD_TExp *AllocTevExp(void)
{
    _HSD_TExp *texp = hsdAllocMemPiece(sizeof(HSD_TExpTevNode));

    HSD_ASSERTLINE(63, texp);
    return texp;
}

static inline _HSD_TExp *AllocCnstExp(void)
{
    _HSD_TExp *texp = hsdAllocMemPiece(sizeof(HSD_TExpCnstNode));

    HSD_ASSERTLINE(71, texp);
    return texp;
}

static inline void FreeExp(_HSD_TExp *texp)
{
    switch (HSD_TExpGetType(texp)) {
    case HSD_TE_TEV:
        hsdFreeMemPiece(texp, sizeof(HSD_TExpTevNode));
        break;
    case HSD_TE_CNST:
        hsdFreeMemPiece(texp, sizeof(HSD_TExpCnstNode));
        break;
    }
}

_HSD_TExp *HSD_TExpFreeList(_HSD_TExp *list, HSD_TExpType type, s32 all)
{
    _HSD_TExp **link = &list;
    _HSD_TExp *texp;
    _HSD_TExp *next;

    if (all != 0) {
        while ((texp = *link) != NULL) {
            if (type == HSD_TE_ALL || type == texp->head.type) {
                switch (texp->head.type) {
                case HSD_TE_TEV:
                    next = texp->head.mNext;
                    FreeExp(texp);
                    *link = next;
                    continue;
                case HSD_TE_CNST:
                    next = texp->head.mNext;
                    FreeExp(texp);
                    *link = next;
                    continue;
                default:
                    HSD_ASSERTLINE(220, 0);
                    break;
                }
            }
            link = &(*link)->head.mNext;
        }
    } else {
        if (type == HSD_TE_ALL || type == HSD_TE_TEV) {
            for (texp = list; texp != NULL; texp = texp->head.mNext) {
                switch (texp->head.type) {
                case HSD_TE_TEV:
                    if (texp->tev.cref == 0 && texp->tev.cref == 0) {
                        HSD_TExpUnref(texp, HSD_TE_RGB);
                        HSD_TExpUnref(texp, HSD_TE_A);
                    }
                    break;
                }
            }
        }
        while ((texp = *link) != NULL) {
            if (type == HSD_TE_ALL || type == texp->head.type) {
                switch (texp->head.type) {
                case HSD_TE_TEV:
                    if (texp->tev.cref == 0 && texp->tev.aref == 0) {
                        next = texp->head.mNext;
                        FreeExp(texp);
                        *link = next;
                        continue;
                    }
                    break;
                case HSD_TE_CNST:
                    if (texp->cnst.ref == 0) {
                        next = texp->head.mNext;
                        FreeExp(texp);
                        *link = next;
                        continue;
                    }
                    break;
                default:
                    HSD_ASSERTLINE(268, 0);
                    break;
                }
            }
            link = &(*link)->head.mNext;
        }
    }
    return list;
}

_HSD_TExp *HSD_TExpTev(_HSD_TExp **texp_list)
{
    _HSD_TExp *texp;
    int i;

    HSD_ASSERTLINE(295, texp_list);
    texp = AllocTevExp();
    memset(texp, 0xFF, sizeof(HSD_TExpTevNode));
    texp->head.type = HSD_TE_TEV;
    texp->head.mNext = *texp_list;
    *texp_list = texp;
    texp->tev.cref = 0;
    texp->tev.aref = 0;
    texp->tev.swap[0] = GX_CH_RED;
    texp->tev.swap[1] = GX_CH_GREEN;
    texp->tev.swap[2] = GX_CH_BLUE;
    texp->tev.swap[3] = GX_CH_ALPHA;
    texp->tev.tobj = NULL;
    for (i = 0; i < HSD_TEXP_INPUTS_PER_CHANNEL; i++) {
        texp->tev.color_in[i].texp = NULL;
        texp->tev.alpha_in[i].texp = NULL;
    }
    return texp;
}

_HSD_TExp *HSD_TExpCnst(const void *value, HSD_TEInput component,
                        HSD_TEType type, _HSD_TExp **texp_list)
{
    _HSD_TExp *texp;

    HSD_ASSERTLINE(371, texp_list);
    for (texp = *texp_list; texp != NULL; texp = texp->head.mNext) {
        if (texp->head.type == HSD_TE_CNST && texp->cnst.value == value &&
            texp->cnst.comp == component) {
            HSD_ASSERTLINE(378, texp->cnst.ctype == type);
            return texp;
        }
    }
    if (component == HSD_TE_0) {
        return NULL;
    }
    texp = AllocCnstExp();
    texp->head.type = HSD_TE_CNST;
    texp->head.mNext = *texp_list;
    *texp_list = texp;
    texp->cnst.ref = 0;
    texp->cnst.value = value;
    texp->cnst.comp = component;
    texp->cnst.ctype = type;
    texp->cnst.reg = HSD_TE_UNDEF;
    texp->cnst.reg_comp = HSD_TE_UNDEF;
    texp->cnst.reserved = 0;
    return texp;
}

void HSD_TExpColorOp(_HSD_TExp *texp, GXTevOp op, GXTevBias bias,
                     GXTevScale scale, GXBool clamp)
{
    HSD_ASSERTLINE(419, texp);
    HSD_ASSERTLINE(420, HSD_TExpGetType(texp) == HSD_TE_TEV);
    texp->tev.cop = op;
    texp->tev.c_clamp = clamp != 0;
    if (op == GX_TEV_ADD || op == GX_TEV_SUB) {
        texp->tev.cbias = bias;
        texp->tev.cscale = scale;
    } else {
        texp->tev.cbias = GX_TB_ZERO;
        texp->tev.cscale = GX_CS_SCALE_1;
    }
}

void HSD_TExpColorSwap(_HSD_TExp *texp, GXTevColorChan red,
                       GXTevColorChan green, GXTevColorChan blue,
                       GXTevColorChan alpha)
{
    HSD_ASSERTLINE(443, texp);
    HSD_ASSERTLINE(444, HSD_TExpGetType(texp) == HSD_TE_TEV);
    texp->tev.swap[0] = red;
    texp->tev.swap[1] = green;
    texp->tev.swap[2] = blue;
    texp->tev.swap[3] = alpha;
}

void HSD_TExpAlphaOp(_HSD_TExp *texp, GXTevOp op, GXTevBias bias,
                     GXTevScale scale, GXBool clamp)
{
    HSD_ASSERTLINE(467, texp);
    HSD_ASSERTLINE(468, HSD_TExpGetType(texp) == HSD_TE_TEV);
    texp->tev.aop = op;
    texp->tev.a_clamp = clamp != 0;
    if (op == GX_TEV_ADD || op == GX_TEV_SUB) {
        texp->tev.abias = bias;
        texp->tev.ascale = scale;
    } else {
        texp->tev.abias = GX_TB_ZERO;
        texp->tev.ascale = GX_CS_SCALE_1;
    }
}

void HSD_TExpColorInSub(HSD_TExpTevNode *tev, HSD_TEInput sel, _HSD_TExp *exp,
                        int idx)
{
    HSD_TExpIn prev = tev->color_in[idx];
    u8 swap;
    u8 ksel;

    tev->color_in[idx].type = HSD_TExpGetType(exp);
    tev->color_in[idx].sel = sel;
    tev->color_in[idx].texp = exp;
    tev->color_in[idx].arg = HSD_TE_UNDEF;

    switch (sel) {
    case HSD_TE_0:
        tev->color_in[idx].arg = GX_CC_ZERO;
        tev->color_in[idx].type = HSD_TE_ZERO;
        tev->color_in[idx].texp = NULL;
        break;
    case HSD_TE_1:
        tev->color_in[idx].arg = GX_CC_ONE;
        tev->color_in[idx].type = HSD_TE_IMM;
        tev->color_in[idx].texp = NULL;
        break;
    case HSD_TE_4_8:
        tev->color_in[idx].arg = GX_CC_HALF;
        tev->color_in[idx].type = HSD_TE_IMM;
        tev->color_in[idx].texp = NULL;
        break;
    case HSD_TE_1_8:
    case HSD_TE_2_8:
    case HSD_TE_3_8:
    case HSD_TE_5_8:
    case HSD_TE_6_8:
    case HSD_TE_7_8:
        tev->color_in[idx].arg = GX_CC_KONST;
        switch (sel) {
        case HSD_TE_1_8:
            ksel = GX_TEV_KCSEL_1_8;
            break;
        case HSD_TE_2_8:
            ksel = GX_TEV_KCSEL_1_4;
            break;
        case HSD_TE_3_8:
            ksel = GX_TEV_KCSEL_3_8;
            break;
        case HSD_TE_5_8:
            ksel = GX_TEV_KCSEL_5_8;
            break;
        case HSD_TE_6_8:
            ksel = GX_TEV_KCSEL_3_4;
            break;
        case HSD_TE_7_8:
            ksel = GX_TEV_KCSEL_7_8;
            break;
        default:
            HSD_ASSERTLINE(531, 0);
            break;
        }
        if (tev->kcsel == HSD_TE_UNDEF) {
            tev->kcsel = ksel;
        } else if (tev->kcsel == ksel) {
            HSD_Panic(__FILE__, 536, "tev can't select multiple konst input.\n");
        }
        tev->color_in[idx].type = HSD_TE_KONST;
        break;
    default:
        switch (tev->color_in[idx].type) {
        case HSD_TE_ZERO:
            tev->color_in[idx].type = HSD_TE_ZERO;
            tev->color_in[idx].sel = HSD_TE_0;
            tev->color_in[idx].arg = GX_CC_ZERO;
            break;
        case HSD_TE_TEV:
            HSD_ASSERTLINE(552, sel == HSD_TE_RGB || sel == HSD_TE_A);
            HSD_ASSERTLINE(554, idx == 3 || sel != HSD_TE_RGB || exp->tev.c_clamp);
            HSD_ASSERTLINE(555, idx == 3 || sel != HSD_TE_A || exp->tev.a_clamp);
            HSD_TExpRef(tev->color_in[idx].texp, tev->color_in[idx].sel);
            break;
        case HSD_TE_CNST:
            tev->color_in[idx].sel = exp->cnst.comp;
            HSD_TExpRef(tev->color_in[idx].texp, tev->color_in[idx].sel);
            break;
        case HSD_TE_TEX:
            swap = HSD_TE_UNDEF;
            switch (sel) {
            case HSD_TE_RGB:
                tev->color_in[idx].arg = GX_CC_TEXC;
                swap = GX_TEV_SWAP0;
                break;
            case HSD_TE_R:
                tev->color_in[idx].arg = GX_CC_TEXC;
                swap = GX_TEV_SWAP1;
                break;
            case HSD_TE_G:
                tev->color_in[idx].arg = GX_CC_TEXC;
                swap = GX_TEV_SWAP2;
                break;
            case HSD_TE_B:
                tev->color_in[idx].arg = GX_CC_TEXC;
                swap = GX_TEV_SWAP3;
                break;
            case HSD_TE_A:
                tev->color_in[idx].arg = GX_CC_TEXA;
                break;
            default:
                HSD_ASSERTLINE(590, 0);
                break;
            }
            if (tev->tex_swap == HSD_TE_UNDEF) {
                tev->tex_swap = swap;
            } else {
                HSD_ASSERTLINE(595, swap == HSD_TE_UNDEF || tev->tex_swap == swap);
            }
            break;
        case HSD_TE_RAS:
            swap = HSD_TE_UNDEF;
            switch (sel) {
            case HSD_TE_RGB:
                tev->color_in[idx].arg = GX_CC_RASC;
                swap = GX_TEV_SWAP0;
                break;
            case HSD_TE_R:
                tev->color_in[idx].arg = GX_CC_RASC;
                swap = GX_TEV_SWAP1;
                break;
            case HSD_TE_G:
                tev->color_in[idx].arg = GX_CC_RASC;
                swap = GX_TEV_SWAP2;
                break;
            case HSD_TE_B:
                tev->color_in[idx].arg = GX_CC_RASC;
                swap = GX_TEV_SWAP3;
                break;
            case HSD_TE_A:
                tev->color_in[idx].arg = GX_CC_RASA;
                break;
            default:
                HSD_ASSERTLINE(638, 0);
                break;
            }
            if (tev->ras_swap == HSD_TE_UNDEF) {
                tev->ras_swap = swap;
            } else {
                HSD_ASSERTLINE(643, swap == HSD_TE_UNDEF || tev->ras_swap == swap);
            }
            break;
        default:
            HSD_ASSERTLINE(661, 0);
            break;
        }
        break;
    }
    HSD_TExpUnref(prev.texp, prev.sel);
}

void HSD_TExpColorIn(_HSD_TExp *texp, HSD_TEInput selA, _HSD_TExp *expA,
                     HSD_TEInput selB, _HSD_TExp *expB,
                     HSD_TEInput selC, _HSD_TExp *expC,
                     HSD_TEInput selD, _HSD_TExp *expD)
{
    HSD_ASSERTLINE(724, texp);
    HSD_ASSERTLINE(725, HSD_TExpGetType(texp) == HSD_TE_TEV);
    HSD_TExpColorInSub(&texp->tev, selA, expA, TEV_INPUT_A);
    HSD_TExpColorInSub(&texp->tev, selB, expB, TEV_INPUT_B);
    HSD_TExpColorInSub(&texp->tev, selC, expC, TEV_INPUT_C);
    HSD_TExpColorInSub(&texp->tev, selD, expD, TEV_INPUT_D);
}

void HSD_TExpAlphaInSub(HSD_TExpTevNode *tev, HSD_TEInput sel, _HSD_TExp *exp,
                        int idx)
{
    HSD_TExpIn prev = tev->alpha_in[idx];
    u8 ksel;

    tev->alpha_in[idx].sel = sel;
    tev->alpha_in[idx].texp = exp;
    tev->alpha_in[idx].type = HSD_TExpGetType(exp);
    tev->alpha_in[idx].arg = HSD_TE_UNDEF;

    switch (sel) {
    case HSD_TE_0:
        tev->alpha_in[idx].type = HSD_TE_ZERO;
        tev->alpha_in[idx].arg = GX_CA_ZERO;
        tev->alpha_in[idx].texp = NULL;
        break;
    case HSD_TE_1:
    case HSD_TE_1_8:
    case HSD_TE_2_8:
    case HSD_TE_3_8:
    case HSD_TE_4_8:
    case HSD_TE_5_8:
    case HSD_TE_6_8:
    case HSD_TE_7_8:
        tev->alpha_in[idx].texp = NULL;
        tev->alpha_in[idx].arg = GX_CA_KONST;
        switch (sel) {
        case HSD_TE_1_8:
            ksel = GX_TEV_KASEL_1_8;
            break;
        case HSD_TE_2_8:
            ksel = GX_TEV_KASEL_1_4;
            break;
        case HSD_TE_3_8:
            ksel = GX_TEV_KASEL_3_8;
            break;
        case HSD_TE_4_8:
            ksel = GX_TEV_KASEL_1_2;
            break;
        case HSD_TE_5_8:
            ksel = GX_TEV_KASEL_5_8;
            break;
        case HSD_TE_6_8:
            ksel = GX_TEV_KASEL_3_4;
            break;
        case HSD_TE_7_8:
            ksel = GX_TEV_KASEL_7_8;
            break;
        default:
            ksel = GX_TEV_KASEL_1;
            break;
        }
        if (tev->kasel == HSD_TE_UNDEF) {
            tev->kasel = ksel;
        } else {
            HSD_ASSERTLINE(781, tev->kasel == ksel);
        }
        tev->alpha_in[idx].type = HSD_TE_KONST;
        break;
    default:
        switch (tev->alpha_in[idx].type) {
        case HSD_TE_ZERO:
            tev->alpha_in[idx].texp = NULL;
            tev->alpha_in[idx].type = HSD_TE_ZERO;
            tev->alpha_in[idx].sel = HSD_TE_0;
            tev->alpha_in[idx].arg = GX_CA_ZERO;
            break;
        case HSD_TE_TEV:
            HSD_ASSERTLINE(804, sel == HSD_TE_A);
            HSD_ASSERTLINE(805, idx == 3 || exp->tev.a_clamp);
            HSD_TExpRef(tev->alpha_in[idx].texp, tev->alpha_in[idx].sel);
            break;
        case HSD_TE_CNST:
            HSD_ASSERTLINE(809, sel == HSD_TE_A || sel == HSD_TE_X);
            HSD_ASSERTLINE(810, exp->cnst.comp == HSD_TE_X);
            tev->alpha_in[idx].sel = HSD_TE_X;
            HSD_TExpRef(tev->alpha_in[idx].texp, tev->alpha_in[idx].sel);
            break;
        case HSD_TE_TEX:
            HSD_ASSERTLINE(815, sel == HSD_TE_A);
            tev->alpha_in[idx].arg = GX_CA_TEXA;
            break;
        case HSD_TE_RAS:
            HSD_ASSERTLINE(819, sel == HSD_TE_A);
            tev->alpha_in[idx].arg = GX_CA_RASA;
            break;
        default:
            HSD_ASSERTLINE(823, 0);
            break;
        }
        break;
    }
    HSD_TExpUnref(prev.texp, prev.sel);
}

void HSD_TExpAlphaIn(_HSD_TExp *texp, HSD_TEInput selA, _HSD_TExp *expA,
                     HSD_TEInput selB, _HSD_TExp *expB,
                     HSD_TEInput selC, _HSD_TExp *expC,
                     HSD_TEInput selD, _HSD_TExp *expD)
{
    HSD_ASSERTLINE(854, texp);
    HSD_ASSERTLINE(855, HSD_TExpGetType(texp) == HSD_TE_TEV);
    HSD_TExpAlphaInSub(&texp->tev, selA, expA, TEV_INPUT_A);
    HSD_TExpAlphaInSub(&texp->tev, selB, expB, TEV_INPUT_B);
    HSD_TExpAlphaInSub(&texp->tev, selC, expC, TEV_INPUT_C);
    HSD_TExpAlphaInSub(&texp->tev, selD, expD, TEV_INPUT_D);
}

void HSD_TExpOrder(_HSD_TExp *texp, _HSD_TObj *tobj, GXChannelID channel)
{
    HSD_ASSERTLINE(870, texp);
    HSD_ASSERTLINE(871, HSD_TExpGetType(texp) == HSD_TE_TEV);
    texp->tev.tobj = tobj;
    if (channel == GX_COLOR_NULL) {
        texp->tev.ras_chan = GX_COLOR_NULL;
    } else {
        texp->tev.ras_chan = channel;
    }
}

int AssignColorReg(HSD_TExpTevNode *tev, int index, HSD_TExpRegInfo *reginfo)
{
    static GXTevColorArg a_in[HSD_TEXP_REG_COUNT] = {
        GX_CC_A0, GX_CC_A1, GX_CC_A2, GX_CC_APREV
    };
    static GXTevColorArg c_in[HSD_TEXP_REG_COUNT] = {
        GX_CC_C0, GX_CC_C1, GX_CC_C2, GX_CC_CPREV
    };
    HSD_TExpCnstNode *cnst = &tev->color_in[index].texp->cnst;
    int i;

    if (cnst->reg != HSD_TE_UNDEF) {
        if (cnst->reg < GX_MAX_KCOLOR) {
            return -1;
        }
        tev->color_in[index].type = HSD_TE_IMM;
        if (cnst->comp == HSD_TE_X) {
            tev->color_in[index].arg = a_in[cnst->reg - GX_MAX_KCOLOR];
        } else {
            tev->color_in[index].arg = c_in[cnst->reg - GX_MAX_KCOLOR];
        }
        return 0;
    }

    if (cnst->comp == HSD_TE_X) {
        for (i = GX_MAX_KCOLOR; i < GX_MAX_KCOLOR + HSD_TEXP_REG_COUNT; i++) {
            if (reginfo->tev[i - GX_MAX_KCOLOR].alpha == 0) {
                reginfo->tev[i - GX_MAX_KCOLOR].alpha = HSD_TEXP_ALPHA_COMPONENTS;
                cnst->reg = i;
                cnst->reg_comp = GX_CH_ALPHA;
                tev->color_in[index].type = HSD_TE_IMM;
                tev->color_in[index].arg = a_in[i - GX_MAX_KCOLOR];
                return 0;
            }
        }
    } else {
        for (i = GX_MAX_KCOLOR; i < GX_MAX_KCOLOR + HSD_TEXP_REG_COUNT; i++) {
            if (reginfo->tev[i - GX_MAX_KCOLOR].color == 0) {
                reginfo->tev[i - GX_MAX_KCOLOR].color = HSD_TEXP_COLOR_COMPONENTS;
                cnst->reg = i;
                cnst->reg_comp = GX_CH_RED;
                tev->color_in[index].type = HSD_TE_IMM;
                tev->color_in[index].arg = c_in[i - GX_MAX_KCOLOR];
                return 0;
            }
        }
    }
    return -1;
}

static inline int AssignAlphaReg(HSD_TExpTevNode *tev, int index, HSD_TExpRegInfo *reginfo)
{
    static GXTevAlphaArg in[] = {GX_CA_A0, GX_CA_A1, GX_CA_A2, GX_CA_APREV};
    HSD_TExpIn *input = &tev->alpha_in[index];
    HSD_TExpCnstNode *cnst = &input->texp->cnst;
    int i;

    if (cnst->reg != HSD_TE_UNDEF) {
        if (cnst->reg < GX_MAX_KCOLOR) {
            return -1;
        }
        input->type = HSD_TE_IMM;
        input->arg = in[cnst->reg - GX_MAX_KCOLOR];
        return 0;
    }
    for (i = GX_MAX_KCOLOR; i < GX_MAX_KCOLOR + HSD_TEXP_REG_COUNT; i++) {
        if (reginfo->tev[i - GX_MAX_KCOLOR].alpha == 0) {
            reginfo->tev[i - GX_MAX_KCOLOR].alpha = HSD_TEXP_ALPHA_COMPONENTS;
            cnst->reg = i;
            cnst->reg_comp = GX_CH_ALPHA;
            input->type = HSD_TE_IMM;
            input->arg = in[i - GX_MAX_KCOLOR];
            return 0;
        }
    }
    return -1;
}

int AssignColorKonst(HSD_TExpTevNode *tev, int index, HSD_TExpRegInfo *reginfo)
{
    static GXTevKColorSel xsel[GX_MAX_KCOLOR][4] = {
        { GX_TEV_KCSEL_K0_R, GX_TEV_KCSEL_K0_G, GX_TEV_KCSEL_K0_B, GX_TEV_KCSEL_K0_A },
        { GX_TEV_KCSEL_K1_R, GX_TEV_KCSEL_K1_G, GX_TEV_KCSEL_K1_B, GX_TEV_KCSEL_K1_A },
        { GX_TEV_KCSEL_K2_R, GX_TEV_KCSEL_K2_G, GX_TEV_KCSEL_K2_B, GX_TEV_KCSEL_K2_A },
        { GX_TEV_KCSEL_K3_R, GX_TEV_KCSEL_K3_G, GX_TEV_KCSEL_K3_B, GX_TEV_KCSEL_K3_A }
    };
    static GXTevKColorSel csel[GX_MAX_KCOLOR] = {
        GX_TEV_KCSEL_K0, GX_TEV_KCSEL_K1, GX_TEV_KCSEL_K2, GX_TEV_KCSEL_K3
    };
    HSD_TExpCnstNode *cnst = &tev->color_in[index].texp->cnst;
    int i;

    if (cnst->reg != HSD_TE_UNDEF) {
        if (cnst->reg >= GX_MAX_KCOLOR) {
            return -1;
        }
        if (cnst->comp == HSD_TE_X) {
            tev->kcsel = xsel[cnst->reg][cnst->reg_comp];
            tev->color_in[index].type = HSD_TE_KONST;
            tev->color_in[index].arg = GX_CC_KONST;
        } else {
            tev->kcsel = csel[cnst->reg];
            tev->color_in[index].type = HSD_TE_KONST;
            tev->color_in[index].arg = GX_CC_KONST;
        }
        return 0;
    }

    if (cnst->comp == HSD_TE_X) {
        for (i = 1; i < GX_MAX_KCOLOR; i++) {
            if (reginfo->konst[i].alpha == 0) {
                reginfo->konst[i].alpha = HSD_TEXP_ALPHA_COMPONENTS;
                cnst->reg = i;
                cnst->reg_comp = GX_CH_ALPHA;
                tev->kcsel = xsel[cnst->reg][cnst->reg_comp];
                tev->color_in[index].type = HSD_TE_KONST;
                tev->color_in[index].arg = GX_CC_KONST;
                return 0;
            }
        }
        for (i = 0; i < GX_MAX_KCOLOR; i++) {
            if (reginfo->konst[i].color < HSD_TEXP_COLOR_COMPONENTS) {
                cnst->reg = i;
                cnst->reg_comp = reginfo->konst[i].color++;
                tev->kcsel = xsel[cnst->reg][cnst->reg_comp];
                tev->color_in[index].type = HSD_TE_KONST;
                tev->color_in[index].arg = GX_CC_KONST;
                return 0;
            }
        }
    } else {
        for (i = 0; i < GX_MAX_KCOLOR; i++) {
            if (reginfo->konst[i].color == 0) {
                reginfo->konst[i].color = HSD_TEXP_COLOR_COMPONENTS;
                cnst->reg = i;
                cnst->reg_comp = GX_CH_RED;
                tev->kcsel = csel[cnst->reg];
                tev->color_in[index].type = HSD_TE_KONST;
                tev->color_in[index].arg = GX_CC_KONST;
                return 0;
            }
        }
    }
    return -1;
}

int AssignAlphaKonst(HSD_TExpTevNode *tev, int index, HSD_TExpRegInfo *reginfo)
{
    static GXTevKAlphaSel sel[GX_MAX_KCOLOR][4] = {
        { GX_TEV_KASEL_K0_R, GX_TEV_KASEL_K0_G, GX_TEV_KASEL_K0_B, GX_TEV_KASEL_K0_A },
        { GX_TEV_KASEL_K1_R, GX_TEV_KASEL_K1_G, GX_TEV_KASEL_K1_B, GX_TEV_KASEL_K1_A },
        { GX_TEV_KASEL_K2_R, GX_TEV_KASEL_K2_G, GX_TEV_KASEL_K2_B, GX_TEV_KASEL_K2_A },
        { GX_TEV_KASEL_K3_R, GX_TEV_KASEL_K3_G, GX_TEV_KASEL_K3_B, GX_TEV_KASEL_K3_A }
    };
    HSD_TExpCnstNode *cnst = &tev->alpha_in[index].texp->cnst;
    int i;

    if (cnst->reg != HSD_TE_UNDEF) {
        if (cnst->reg >= GX_MAX_KCOLOR) {
            return -1;
        }
        tev->kasel = sel[cnst->reg][cnst->reg_comp];
        tev->alpha_in[index].type = HSD_TE_KONST;
        tev->alpha_in[index].arg = GX_CA_KONST;
        return 0;
    }

    for (i = 1; i < GX_MAX_KCOLOR; i++) {
        if (reginfo->konst[i].alpha == 0) {
            reginfo->konst[i].alpha = HSD_TEXP_ALPHA_COMPONENTS;
            cnst->reg = i;
            cnst->reg_comp = GX_CH_ALPHA;
            tev->kasel = sel[cnst->reg][cnst->reg_comp];
            tev->alpha_in[index].type = HSD_TE_KONST;
            tev->alpha_in[index].arg = GX_CA_KONST;
            return 0;
        }
    }

    for (i = 0; i < GX_MAX_KCOLOR; i++) {
        if (reginfo->konst[i].color < HSD_TEXP_COLOR_COMPONENTS) {
            cnst->reg = i;
            cnst->reg_comp = reginfo->konst[i].color++;
            tev->kasel = sel[cnst->reg][cnst->reg_comp];
            tev->alpha_in[index].type = HSD_TE_KONST;
            tev->alpha_in[index].arg = GX_CA_KONST;
            return 0;
        }
    }
    return -1;
}

static inline int IsThroughColor(HSD_TExpTevNode *tev)
{
    return tev->cop == GX_TEV_ADD &&
           tev->color_in[TEV_INPUT_A].sel == HSD_TE_0 &&
           tev->color_in[TEV_INPUT_B].sel == HSD_TE_0 &&
           tev->cbias == GX_TB_ZERO && tev->cscale == GX_CS_SCALE_1;
}

static inline int IsThroughAlpha(HSD_TExpTevNode *tev)
{
    return tev->aop == GX_TEV_ADD &&
           tev->alpha_in[TEV_INPUT_A].sel == HSD_TE_0 &&
           tev->alpha_in[TEV_INPUT_B].sel == HSD_TE_0 &&
           tev->abias == GX_TB_ZERO && tev->ascale == GX_CS_SCALE_1;
}

int TExpAssignReg(_HSD_TExp *texp, HSD_TExpRegInfo *reginfo)
{
    HSD_TExpTevNode *tev = (HSD_TExpTevNode *)texp;
    int i;
    int val;

    if (tev->cref > 0) {
        if (tev->kcsel != HSD_TE_UNDEF) {
            for (i = 0; i < HSD_TEXP_INPUTS_PER_CHANNEL; i++) {
                if (tev->color_in[i].type == HSD_TE_CNST) {
                    val = AssignColorReg(tev, i, reginfo);
                    if (val < 0) {
                        HSD_ASSERTLINE(1180, val >= 0);
                        return val;
                    }
                }
            }
        } else if (IsThroughColor(tev) &&
                   tev->color_in[TEV_INPUT_D].type == HSD_TE_CNST) {
            val = AssignColorReg(tev, TEV_INPUT_D, reginfo);
            if (val < 0) {
                val = AssignColorKonst(tev, TEV_INPUT_D, reginfo);
                if (val < 0) {
                    HSD_ASSERTLINE(1192, val >= 0);
                    return val;
                }
            }
        } else {
            for (i = 0; i < HSD_TEXP_INPUTS_PER_CHANNEL; i++) {
                if (tev->color_in[i].type == HSD_TE_CNST) {
                    val = AssignColorKonst(tev, i, reginfo);
                    if (val < 0) {
                        val = AssignColorReg(tev, i, reginfo);
                        if (val < 0) {
                            HSD_ASSERTLINE(1205, val >= 0);
                            return val;
                        }
                    }
                }
            }
            for (; i < HSD_TEXP_INPUTS_PER_CHANNEL; i++) {
                if (tev->color_in[i].type == HSD_TE_CNST) {
                    val = AssignColorReg(tev, i, reginfo);
                    if (val < 0) {
                        HSD_ASSERTLINE(1214, val >= 0);
                        return val;
                    }
                }
            }
        }
    }

    if (tev->aref > 0) {
        if (tev->kasel != HSD_TE_UNDEF) {
            for (i = 0; i < HSD_TEXP_INPUTS_PER_CHANNEL; i++) {
                if (tev->alpha_in[i].type == HSD_TE_CNST) {
                    val = AssignAlphaReg(tev, i, reginfo);
                    if (val < 0) {
                        HSD_ASSERTLINE(1230, val >= 0);
                        return val;
                    }
                }
            }
        } else if (IsThroughAlpha(tev) &&
                   tev->alpha_in[TEV_INPUT_D].type == HSD_TE_CNST) {
            val = AssignAlphaReg(tev, TEV_INPUT_D, reginfo);
            if (val < 0) {
                val = AssignAlphaKonst(tev, TEV_INPUT_D, reginfo);
                if (val < 0) {
                    HSD_ASSERTLINE(1242, val >= 0);
                    return val;
                }
            }
        } else {
            for (i = 0; i < HSD_TEXP_INPUTS_PER_CHANNEL; i++) {
                if (tev->alpha_in[i].type == HSD_TE_CNST) {
                    val = AssignAlphaKonst(tev, i, reginfo);
                    if (val < 0) {
                        val = AssignAlphaReg(tev, i, reginfo);
                        if (val < 0) {
                            HSD_ASSERTLINE(1255, val >= 0);
                            return val;
                        }
                    }
                }
            }
            for (; i < HSD_TEXP_INPUTS_PER_CHANNEL; i++) {
                if (tev->alpha_in[i].type == HSD_TE_CNST) {
                    val = AssignAlphaReg(tev, i, reginfo);
                    if (val < 0) {
                        HSD_ASSERTLINE(1264, val >= 0);
                        return val;
                    }
                }
            }
        }
    }
    return 0;
}

void TExp2TevDesc(_HSD_TExp *texp, _HSD_TExpTevDesc *desc,
                  int *init_cprev, int *init_aprev)
{
    static GXTevRegID dst[] = {
        GX_TEVREG0, GX_TEVREG1, GX_TEVREG2, GX_TEVPREV
    };
    HSD_TExpTevNode *tev = &texp->tev;
    HSD_TevDesc *tevdesc = &desc->desc;

    HSD_ASSERTLINE(1320, texp);
    HSD_ASSERTLINE(1321, desc);
    HSD_ASSERTLINE(1322, HSD_TExpGetType(texp) == HSD_TE_TEV);

    tevdesc->next = NULL;
    tevdesc->flags = 1;
    desc->tobj = tev->tobj;
    if (tev->tobj == NULL) {
        tevdesc->coord = GX_TEXCOORD_NULL;
        tevdesc->map = GX_TEXMAP_NULL;
    }

    tevdesc->color = tev->ras_chan == HSD_TE_UNDEF
        ? GX_COLOR_NULL : (GXChannelID) tev->ras_chan;
    tevdesc->ras_swap = tev->ras_swap == HSD_TE_UNDEF
        ? GX_TEV_SWAP0 : (GXTevSwapSel) tev->ras_swap;
    tevdesc->tex_swap = tev->tex_swap == HSD_TE_UNDEF
        ? GX_TEV_SWAP0 : (GXTevSwapSel) tev->tex_swap;
    tevdesc->kcsel = tev->kcsel == HSD_TE_UNDEF
        ? GX_TEV_KCSEL_1 : (GXTevKColorSel) tev->kcsel;
    tevdesc->kasel = tev->kasel == HSD_TE_UNDEF
        ? GX_TEV_KASEL_1 : (GXTevKAlphaSel) tev->kasel;

    tevdesc->swap_r = tev->swap[0] == HSD_TE_UNDEF ? GX_CH_RED : tev->swap[0];
    tevdesc->swap_g = tev->swap[1] == HSD_TE_UNDEF ? GX_CH_GREEN : tev->swap[1];
    tevdesc->swap_b = tev->swap[2] == HSD_TE_UNDEF ? GX_CH_BLUE : tev->swap[2];
    tevdesc->swap_a = tev->swap[3] == HSD_TE_UNDEF ? GX_CH_ALPHA : tev->swap[3];

    if (tev->cop == HSD_TE_UNDEF ||
        (tev->cref == 0 &&
         tev->aop != GX_TEV_COMP_R8_GT && tev->aop != GX_TEV_COMP_R8_EQ &&
         tev->aop != GX_TEV_COMP_GR16_GT && tev->aop != GX_TEV_COMP_GR16_EQ &&
         tev->aop != GX_TEV_COMP_BGR24_GT && tev->aop != GX_TEV_COMP_BGR24_EQ)) {
        tevdesc->u.tevconf.color_op = GX_TEV_ADD;
        tevdesc->u.tevconf.color_a = GX_CC_ZERO;
        tevdesc->u.tevconf.color_b = GX_CC_ZERO;
        tevdesc->u.tevconf.color_c = GX_CC_ZERO;
        if (*init_cprev) {
            *init_cprev = FALSE;
            tevdesc->u.tevconf.color_d = GX_CC_ZERO;
        } else {
            tevdesc->u.tevconf.color_d = GX_CC_CPREV;
        }
        tevdesc->u.tevconf.color_scale = GX_CS_SCALE_1;
        tevdesc->u.tevconf.color_bias = GX_TB_ZERO;
        tevdesc->u.tevconf.color_clamp = GX_FALSE;
        tevdesc->u.tevconf.color_reg = GX_TEVPREV;
    } else {
        tevdesc->u.tevconf.color_op = tev->cop;
        tevdesc->u.tevconf.color_a = tev->color_in[TEV_INPUT_A].arg == HSD_TE_UNDEF
            ? GX_CC_ZERO : (GXTevColorArg) tev->color_in[TEV_INPUT_A].arg;
        tevdesc->u.tevconf.color_b = tev->color_in[TEV_INPUT_B].arg == HSD_TE_UNDEF
            ? GX_CC_ZERO : (GXTevColorArg) tev->color_in[TEV_INPUT_B].arg;
        tevdesc->u.tevconf.color_c = tev->color_in[TEV_INPUT_C].arg == HSD_TE_UNDEF
            ? GX_CC_ZERO : (GXTevColorArg) tev->color_in[TEV_INPUT_C].arg;
        tevdesc->u.tevconf.color_d = tev->color_in[TEV_INPUT_D].arg == HSD_TE_UNDEF
            ? GX_CC_ZERO : (GXTevColorArg) tev->color_in[TEV_INPUT_D].arg;
        tevdesc->u.tevconf.color_scale = tev->cscale == HSD_TE_UNDEF
            ? GX_CS_SCALE_1 : (GXTevScale) tev->cscale;
        tevdesc->u.tevconf.color_bias = tev->cbias == HSD_TE_UNDEF
            ? GX_TB_ZERO : (GXTevBias) tev->cbias;
        tevdesc->u.tevconf.color_clamp = tev->c_clamp != 0;
        HSD_ASSERTLINE(1393, tev->c_dst != HSD_TE_UNDEF);
        tevdesc->u.tevconf.color_reg = dst[tev->c_dst];
        if (tevdesc->u.tevconf.color_reg == GX_TEVPREV) {
            *init_cprev = FALSE;
        }
    }

    if (tev->aop == HSD_TE_UNDEF || tev->aref == 0) {
        tevdesc->u.tevconf.alpha_op = GX_TEV_ADD;
        tevdesc->u.tevconf.alpha_a = GX_CA_ZERO;
        tevdesc->u.tevconf.alpha_b = GX_CA_ZERO;
        tevdesc->u.tevconf.alpha_c = GX_CA_ZERO;
        if (*init_aprev) {
            *init_aprev = FALSE;
            tevdesc->u.tevconf.alpha_d = GX_CA_ZERO;
        } else {
            tevdesc->u.tevconf.alpha_d = GX_CA_APREV;
        }
        tevdesc->u.tevconf.alpha_scale = GX_CS_SCALE_1;
        tevdesc->u.tevconf.alpha_bias = GX_TB_ZERO;
        tevdesc->u.tevconf.alpha_clamp = GX_FALSE;
        tevdesc->u.tevconf.alpha_reg = GX_TEVPREV;
    } else {
        tevdesc->u.tevconf.alpha_op = tev->aop;
        tevdesc->u.tevconf.alpha_a = tev->alpha_in[TEV_INPUT_A].arg == HSD_TE_UNDEF
            ? GX_CA_ZERO : (GXTevAlphaArg) tev->alpha_in[TEV_INPUT_A].arg;
        tevdesc->u.tevconf.alpha_b = tev->alpha_in[TEV_INPUT_B].arg == HSD_TE_UNDEF
            ? GX_CA_ZERO : (GXTevAlphaArg) tev->alpha_in[TEV_INPUT_B].arg;
        tevdesc->u.tevconf.alpha_c = tev->alpha_in[TEV_INPUT_C].arg == HSD_TE_UNDEF
            ? GX_CA_ZERO : (GXTevAlphaArg) tev->alpha_in[TEV_INPUT_C].arg;
        tevdesc->u.tevconf.alpha_d = tev->alpha_in[TEV_INPUT_D].arg == HSD_TE_UNDEF
            ? GX_CA_ZERO : (GXTevAlphaArg) tev->alpha_in[TEV_INPUT_D].arg;
        tevdesc->u.tevconf.alpha_scale = tev->ascale == HSD_TE_UNDEF
            ? GX_CS_SCALE_1 : (GXTevScale) tev->ascale;
        tevdesc->u.tevconf.alpha_bias = tev->abias == HSD_TE_UNDEF
            ? GX_TB_ZERO : (GXTevBias) tev->abias;
        tevdesc->u.tevconf.alpha_clamp = tev->a_clamp != 0;
        HSD_ASSERTLINE(1429, tev->a_dst != HSD_TE_UNDEF);
        tevdesc->u.tevconf.alpha_reg = dst[tev->a_dst];
        if (tevdesc->u.tevconf.alpha_reg == GX_TEVPREV) {
            *init_aprev = FALSE;
        }
    }

    tevdesc->unknown_60 = 0;
}

void HSD_TExpSetReg(HSD_TExpCnstNode *clist)
{
    u32 change = 0;
    GXColor reg[GX_MAX_KCOLOR + HSD_TEXP_REG_COUNT];
    int i;

    for (; clist != NULL; clist = (HSD_TExpCnstNode *)clist->mNext) {
        HSD_ASSERTLINE(1453, clist->type == HSD_TE_CNST);
        if (clist->reg < GX_MAX_KCOLOR + HSD_TEXP_REG_COUNT) {
            change |= 1 << clist->reg;
            if (clist->comp == HSD_TE_RGB) {
                switch (clist->ctype) {
                case HSD_TE_U8: {
                    GXColor color = *(const GXColor *)clist->value;
                    color.a = reg[clist->reg].a;
                    reg[clist->reg] = color;
                    break;
                }
                case HSD_TE_U32: {
                    const u32 *value = clist->value;
                    reg[clist->reg].r = value[0] < 256 ? value[0] : 255;
                    reg[clist->reg].g = value[1] < 256 ? value[1] : 255;
                    reg[clist->reg].b = value[2] < 256 ? value[2] : 255;
                    break;
                }
                default: {
                    int r, g, b;

                    switch (clist->ctype) {
                    case HSD_TE_U16: {
                        const u16 *value = clist->value;
                        r = value[0];
                        g = value[1];
                        b = value[2];
                        break;
                    }
                    case HSD_TE_F32: {
                        const f32 *value = clist->value;
                        r = 255.0F * value[0];
                        g = 255.0F * value[1];
                        b = 255.0F * value[2];
                        break;
                    }
                    default: {
                        const f64 *value = clist->value;
                        r = 255.0 * value[0];
                        g = 255.0 * value[1];
                        b = 255.0 * value[2];
                        break;
                    }
                    }
                    reg[clist->reg].r = r > 255 ? 255 : r < 0 ? 0 : r;
                    reg[clist->reg].g = g > 255 ? 255 : g < 0 ? 0 : g;
                    reg[clist->reg].b = b > 255 ? 255 : b < 0 ? 0 : b;
                    break;
                }
                }
            } else {
                u8 val;
                int level;

                switch (clist->ctype) {
                case HSD_TE_U8:
                    val = *(const u8 *)clist->value;
                    break;
                case HSD_TE_U16:
                    level = *(const u16 *)clist->value;
                    val = level > 255 ? 255 : level < 0 ? 0 : level;
                    break;
                case HSD_TE_U32:
                    level = *(const u32 *)clist->value;
                    val = level > 255 ? 255 : level < 0 ? 0 : level;
                    break;
                case HSD_TE_F32:
                    level = 255.0F * *(const f32 *)clist->value;
                    val = level > 255 ? 255 : level < 0 ? 0 : level;
                    break;
                default:
                    level = 255.0 * *(const f64 *)clist->value;
                    val = level > 255 ? 255 : level < 0 ? 0 : level;
                    break;
                }
                if (clist->reg < GX_MAX_KCOLOR) {
                    switch (clist->reg_comp) {
                    case GX_CH_RED:
                        reg[clist->reg].r = val;
                        break;
                    case GX_CH_GREEN:
                        reg[clist->reg].g = val;
                        break;
                    case GX_CH_BLUE:
                        reg[clist->reg].b = val;
                        break;
                    default:
                        reg[clist->reg].a = val;
                        break;
                    }
                } else if (clist->reg_comp == GX_CH_ALPHA) {
                    reg[clist->reg].a = val;
                } else {
                    reg[clist->reg].b = reg[clist->reg].g = reg[clist->reg].r = val;
                }
            }
        }
    }

    if (change != 0) {
        GXPixModeSync();
        for (i = 0; i < GX_MAX_KCOLOR; i++) {
            static GXTevKColorID id[] = { GX_KCOLOR0, GX_KCOLOR1, GX_KCOLOR2, GX_KCOLOR3 };
            if (change & (1 << i)) {
                GXSetTevKColor(id[i], reg[i]);
            }
        }
        for (i = GX_MAX_KCOLOR; i < GX_MAX_KCOLOR + HSD_TEXP_REG_PREV; i++) {
            static GXTevRegID id[] = { GX_TEVREG0, GX_TEVREG1, GX_TEVREG2 };
            if (change & (1 << i)) {
                GXSetTevColor(id[i - GX_MAX_KCOLOR], reg[i]);
            }
        }
        HSD_StateInvalidate(HSD_STATE_TEV_REGISTER);
        GXPixModeSync();
    }
}

void HSD_TExpSetupTev(_HSD_TExpTevDesc *tevdesc, _HSD_TExp *texp)
{
    HSD_TExpSetReg((HSD_TExpCnstNode *)texp);
    while (tevdesc != NULL) {
        if (tevdesc->tobj != NULL) {
            tevdesc->desc.map = tevdesc->tobj->mId;
            tevdesc->desc.coord = tevdesc->tobj->mTexCoord;
        }
        HSD_StateAssignTev();
        HSD_SetupTevStage(&tevdesc->desc);
        tevdesc = (_HSD_TExpTevDesc *)tevdesc->desc.next;
    }
}

int HSD_TExpCompile(_HSD_TExp *texp, _HSD_TExpTevDesc **tevdesc, _HSD_TExp **texp_list)
{
    HSD_TExpDag dag[HSD_TEXP_MAX_NUM];
    _HSD_TExp *order[HSD_TEXP_MAX_NUM];
    HSD_TExpRegInfo reginfo;
    int init_cprev = TRUE;
    int init_aprev = TRUE;
    int num;
    int i;
    int val;
    _HSD_TExpTevDesc *tdesc;

    HSD_ASSERTLINE(1655, tevdesc);
    HSD_ASSERTLINE(1656, texp_list);

    memset(&reginfo, 0, sizeof(reginfo));
    HSD_TExpRef(texp, HSD_TE_RGB);
    HSD_TExpRef(texp, HSD_TE_A);
    HSD_TExpSimplify(texp);

    num = HSD_TExpMakeDag(texp, dag);
    HSD_TExpSchedule(num, dag, order, &reginfo);
    for (i = 0; i < num; i++) {
        val = TExpAssignReg(order[i], &reginfo);
        HSD_ASSERTLINE(1688, val >= 0);
    }
    for (i = num - 1; i >= 0; i--) {
        HSD_TExpSimplify2(order[i]);
    }

    num = HSD_TExpMakeDag(texp, dag);
    HSD_TExpSchedule(num, dag, order, &reginfo);
    *tevdesc = NULL;
    for (i = 0; i < num; i++) {
        tdesc = hsdAllocMemPiece(sizeof(_HSD_TExpTevDesc));
        tdesc->desc.stage = HSD_Index2TevStage(i);
        TExp2TevDesc(order[num - i - 1], tdesc, &init_cprev, &init_aprev);
        tdesc->desc.next = (HSD_TevDesc *)*tevdesc;
        *tevdesc = tdesc;
    }

    *texp_list = HSD_TExpFreeList(*texp_list, HSD_TE_TEV, TRUE);
    *texp_list = HSD_TExpFreeList(*texp_list, HSD_TE_CNST, FALSE);
    return num;
}

void HSD_TExpFreeTevDesc(_HSD_TExpTevDesc *tevdesc)
{
    _HSD_TExpTevDesc *next;

    while (tevdesc != NULL) {
        next = (_HSD_TExpTevDesc *)tevdesc->desc.next;
        hsdFreeMemPiece(tevdesc, sizeof(_HSD_TExpTevDesc));
        tevdesc = next;
    }
}
