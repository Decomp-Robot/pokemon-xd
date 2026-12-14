#include <hsd/texp.h>

#define TEV_RANGE_UNIT 256
#define TEV_RANGE_OUT_OF_BOUNDS 1
#define TEV_SCALE_ONE 2
#define TEV_INPUT_NOT_FOUND (-1)

static inline HSD_TExpIn ZeroInput(void)
{
    static HSD_TExpIn input = { HSD_TE_ZERO, HSD_TE_0, HSD_TE_UNDEF, 0, NULL };
    return input;
}

void CalcTevRange(HSD_TExpTevNode *tev);
int SimplifyByMerge(HSD_TExpTevNode *tev);
int SimplifyThis(HSD_TExpTevNode *tev);
int SimplifySrc(HSD_TExpTevNode *tev);

int HSD_TExpSimplify2(_HSD_TExp *texp)
{
    HSD_TExpTevNode *tev = (HSD_TExpTevNode *)texp;
    HSD_TExpTevNode *child;
    _HSD_TExp *exp;
    u8 sel;
    int isSimpleAdd;
    int i;

    for (i = 0; i < TEV_INPUT_COUNT; i++) {
        exp = tev->color_in[i].texp;
        sel = tev->color_in[i].sel;
        if (tev->color_in[i].type == HSD_TE_TEV && sel == HSD_TE_RGB) {
            child = &exp->tev;
            isSimpleAdd = (child->cop == GX_TEV_ADD &&
                           child->color_in[TEV_INPUT_A].sel == HSD_TE_0 &&
                           child->color_in[TEV_INPUT_B].sel == HSD_TE_0 &&
                           child->cbias == GX_TB_ZERO &&
                           child->cscale == GX_CS_SCALE_1);
            if (isSimpleAdd) {
                switch (child->color_in[TEV_INPUT_D].type) {
                case HSD_TE_KONST:
                    if (tev->kcsel == HSD_TE_UNDEF) {
                        tev->kcsel = child->kcsel;
                    } else if (tev->kcsel != child->kcsel) {
                        break;
                    }
                case HSD_TE_IMM:
                    tev->color_in[i] = child->color_in[TEV_INPUT_D];
                    HSD_TExpRef(tev->color_in[i].texp, tev->color_in[i].sel);
                    HSD_TExpUnref(exp, sel);
                    break;
                default:
                    break;
                }
            }
        }
    }
    for (i = 0; i < TEV_INPUT_COUNT; i++) {
        exp = tev->alpha_in[i].texp;
        sel = tev->alpha_in[i].sel;
        if (tev->alpha_in[i].type == HSD_TE_TEV) {
            child = &exp->tev;
            isSimpleAdd = (child->aop == GX_TEV_ADD &&
                           child->alpha_in[TEV_INPUT_A].sel == HSD_TE_0 &&
                           child->alpha_in[TEV_INPUT_B].sel == HSD_TE_0 &&
                           child->abias == GX_TB_ZERO &&
                           child->ascale == GX_CS_SCALE_1);
            if (isSimpleAdd) {
                switch (child->alpha_in[TEV_INPUT_D].type) {
                case HSD_TE_KONST:
                    if (tev->kasel == HSD_TE_UNDEF) {
                        tev->kasel = child->kasel;
                    } else if (tev->kasel != child->kasel) {
                        break;
                    }
                case HSD_TE_IMM:
                    tev->alpha_in[i] = child->alpha_in[TEV_INPUT_D];
                    HSD_TExpRef(tev->alpha_in[i].texp, tev->alpha_in[i].sel);
                    HSD_TExpUnref(exp, sel);
                    break;
                default:
                    break;
                }
            }
        }
    }
    return 0;
}

int HSD_TExpSimplify(_HSD_TExp *texp)
{
    HSD_TExpTevNode *tev = (HSD_TExpTevNode *)texp;
    int changed = 0;

    if (HSD_TExpGetType(texp) != HSD_TE_TEV) {
        return 0;
    }
    if (SimplifySrc(tev) != 0) {
        changed = 1;
    }
    if (SimplifyThis(tev) != 0) {
        changed = 1;
    }
    if (SimplifyByMerge(tev) != 0) {
        changed = 1;
    }
    CalcTevRange(tev);
    return changed;
}

static inline void CalcColorRange(HSD_TExpTevNode *tev)
{
    int range = 0;
    int i;
    if (tev->color_in[TEV_INPUT_D].sel != HSD_TE_0) {
        switch (HSD_TExpGetType(tev->color_in[TEV_INPUT_D].texp)) {
        case HSD_TE_TEV:
            if (tev->color_in[TEV_INPUT_D].sel == HSD_TE_RGB) {
                HSD_TExpTevNode *child = &tev->color_in[TEV_INPUT_D].texp->tev;

                if (child->c_clamp != GX_TRUE && child->c_range == TEV_RANGE_OUT_OF_BOUNDS) {
                    tev->c_range = TEV_RANGE_OUT_OF_BOUNDS;
                    return;
                }
                range = TEV_RANGE_UNIT;
            } else {
                HSD_TExpTevNode *child = &tev->color_in[TEV_INPUT_D].texp->tev;

                if (child->a_clamp != GX_TRUE && child->a_range == TEV_RANGE_OUT_OF_BOUNDS) {
                    tev->c_range = TEV_RANGE_OUT_OF_BOUNDS;
                    return;
                }
                range = TEV_RANGE_UNIT;
            }
            break;
        default:
            range = TEV_RANGE_UNIT;
            break;
        }
    }
    for (i = 0; i < TEV_INPUT_D; i++) {
        if (tev->color_in[i].sel != HSD_TE_0) {
            if (tev->cop == GX_TEV_SUB) {
                tev->c_range = TEV_RANGE_OUT_OF_BOUNDS;
                return;
            }
            range += TEV_RANGE_UNIT;
            break;
        }
    }
    switch (tev->cbias) {
    case GX_TB_ADDHALF:
        range += TEV_RANGE_UNIT / 2;
        break;
    case GX_TB_SUBHALF:
        tev->c_range = TEV_RANGE_OUT_OF_BOUNDS;
        return;
    default:
        break;
    }
    switch (tev->cscale) {
    case GX_CS_SCALE_2:
        range *= 2;
        break;
    case GX_CS_SCALE_4:
        range *= 4;
        break;
    case GX_CS_DIVIDE_2:
        range /= 2;
        break;
    default:
        break;
    }
    tev->c_range = (range > TEV_RANGE_UNIT);
}

void CalcTevRange(HSD_TExpTevNode *tev)
{
    int range;
    int i;

    CalcColorRange(tev);
    range = 0;
    if (tev->alpha_in[TEV_INPUT_D].sel != HSD_TE_0) {
        switch (HSD_TExpGetType(tev->alpha_in[TEV_INPUT_D].texp)) {
        case HSD_TE_TEV: {
            HSD_TExpTevNode *child = &tev->alpha_in[TEV_INPUT_D].texp->tev;

            if (child->a_clamp != GX_TRUE && child->a_range == TEV_RANGE_OUT_OF_BOUNDS) {
                tev->a_range = TEV_RANGE_OUT_OF_BOUNDS;
                return;
            }
            range = TEV_RANGE_UNIT;
            break;
        }
        default:
            range = TEV_RANGE_UNIT;
            break;
        }
    }
    for (i = 0; i < TEV_INPUT_D; i++) {
        if (tev->alpha_in[i].sel != HSD_TE_0) {
            if (tev->aop == GX_TEV_SUB) {
                tev->a_range = TEV_RANGE_OUT_OF_BOUNDS;
                return;
            }
            range += TEV_RANGE_UNIT;
            break;
        }
    }
    switch (tev->abias) {
    case GX_TB_ADDHALF:
        range += TEV_RANGE_UNIT / 2;
        break;
    case GX_TB_SUBHALF:
        tev->a_range = TEV_RANGE_OUT_OF_BOUNDS;
        return;
    default:
        break;
    }
    switch (tev->ascale) {
    case GX_CS_SCALE_2:
        range *= 2;
        break;
    case GX_CS_SCALE_4:
        range *= 4;
        break;
    case GX_CS_DIVIDE_2:
        range /= 2;
        break;
    default:
        break;
    }
    tev->a_range = (range > TEV_RANGE_UNIT);
}

static inline int HasConstant(const HSD_TExpIn *in)
{
    return in[TEV_INPUT_A].type == HSD_TE_CNST || in[TEV_INPUT_B].type == HSD_TE_CNST ||
           in[TEV_INPUT_C].type == HSD_TE_CNST || in[TEV_INPUT_D].type == HSD_TE_CNST;
}

static inline int OrderConflict(HSD_TExpTevNode *a, HSD_TExpTevNode *b)
{
    if (a->tobj != NULL && b->tobj != NULL && a->tobj != b->tobj) {
        return 1;
    }
    if (a->ras_chan != GX_COLOR_NULL && b->ras_chan != GX_COLOR_NULL && a->ras_chan != b->ras_chan) {
        return 1;
    }
    return 0;
}

#define INHERIT_ORDER(tev, other) \
    do { \
        if ((tev)->tobj == NULL) { \
            (tev)->tobj = (other)->tobj; \
        } \
        if ((tev)->ras_chan == GX_COLOR_NULL) { \
            (tev)->ras_chan = (other)->ras_chan; \
        } \
        if ((tev)->tex_swap == HSD_TE_UNDEF) { \
            (tev)->tex_swap = (other)->tex_swap; \
        } \
        if ((tev)->ras_swap == HSD_TE_UNDEF) { \
            (tev)->ras_swap = (other)->ras_swap; \
        } \
    } while (0)

static inline int BiasValue(GXTevBias bias)
{
    int value;

    switch (bias) {
    case GX_TB_ADDHALF:
        value = 1;
        break;
    case GX_TB_SUBHALF:
        value = -1;
        break;
    default:
        value = 0;
        break;
    }
    return value;
}

static inline int ScaleValue(GXTevScale scale)
{
    int value;

    switch (scale) {
    case GX_CS_SCALE_1:
        value = TEV_SCALE_ONE;
        break;
    case GX_CS_SCALE_2:
        value = TEV_SCALE_ONE * 2;
        break;
    case GX_CS_SCALE_4:
        value = TEV_SCALE_ONE * 4;
        break;
    case GX_CS_DIVIDE_2:
        value = TEV_SCALE_ONE / 2;
        break;
    default:
        value = TEV_SCALE_ONE;
        break;
    }
    return value;
}

static inline int ScaleProduct(GXTevScale a, GXTevScale b)
{
    return ScaleValue(a) * ScaleValue(b) / TEV_SCALE_ONE;
}

static inline int EncodeBias(int value, GXTevBias *encoded)
{
    switch (value) {
    case 0:
        *encoded = GX_TB_ZERO;
        return 1;
    case 1:
        *encoded = GX_TB_ADDHALF;
        return 1;
    case -1:
        *encoded = GX_TB_SUBHALF;
        return 1;
    default:
        return 0;
    }
}

static inline int EncodeScale(int value, GXTevScale *encoded)
{
    switch (value) {
    case TEV_SCALE_ONE / 2:
        *encoded = GX_CS_DIVIDE_2;
        break;
    case TEV_SCALE_ONE:
        *encoded = GX_CS_SCALE_1;
        break;
    case TEV_SCALE_ONE * 2:
        *encoded = GX_CS_SCALE_2;
        break;
    case TEV_SCALE_ONE * 4:
        *encoded = GX_CS_SCALE_4;
        break;
    default:
        return 0;
    }
    return 1;
}

int SimplifyByMerge(HSD_TExpTevNode *tev)
{
    int simplified = 0;
    int changed;
    GXTevBias newBias;
    GXTevScale newScale;
    u8 aSel;
    u8 aType;
    _HSD_TExp *a;
    _HSD_TExp *child;
    HSD_TExpIn tmpInput;
    u8 dSel;
    u8 childSel;
    int biasSum;
    int i;

    do {
        changed = 0;
        if ((tev->cop == GX_TEV_ADD || tev->cop == GX_TEV_SUB) &&
            tev->color_in[TEV_INPUT_C].sel == HSD_TE_0) {
            aType = tev->color_in[TEV_INPUT_A].type;
            child = a = tev->color_in[TEV_INPUT_A].texp;
            aSel = tev->color_in[TEV_INPUT_A].sel;
            childSel = tev->color_in[TEV_INPUT_A].sel;
            if (aType != HSD_TE_TEV || aSel != HSD_TE_RGB || a->tev.c_range != 0 ||
                a->tev.color_in[TEV_INPUT_D].sel != HSD_TE_0 || OrderConflict(tev, &child->tev) ||
                (HasConstant(tev->color_in) && HasConstant(child->tev.color_in))) {
                dSel = tev->color_in[TEV_INPUT_D].sel;
                child = tev->color_in[TEV_INPUT_D].texp;
                childSel = dSel;
                if (tev->cop != GX_TEV_ADD ||
                    tev->color_in[TEV_INPUT_D].type != HSD_TE_TEV ||
                    dSel != HSD_TE_RGB ||
                    child->tev.c_range != 0 ||
                    child->tev.color_in[TEV_INPUT_D].sel != HSD_TE_0 ||
                    OrderConflict(tev, &child->tev) ||
                    (HasConstant(tev->color_in) && HasConstant(child->tev.color_in))) {
                    goto tryColorOutput;
                }
                if (aType == HSD_TE_TEV) {
                    if (aSel == HSD_TE_RGB) {
                        if (a->tev.c_range != 0 && a->tev.c_clamp != GX_TRUE) {
                            goto tryColorOutput;
                        }
                    } else if (a->tev.a_range != 0 && a->tev.a_clamp != GX_TRUE) {
                        goto tryColorOutput;
                    }
                }
                tmpInput = tev->color_in[TEV_INPUT_A];
                tev->color_in[TEV_INPUT_A] = tev->color_in[TEV_INPUT_D];
                tev->color_in[TEV_INPUT_D] = tmpInput;
            }
            if (child->tev.cscale == GX_CS_SCALE_1) {
                GXTevOp parentOp;
                GXTevBias parentBias;

                parentBias = tev->cbias;
                parentOp = tev->cop;
                switch (child->tev.cbias) {
                case GX_TB_ADDHALF:
                    biasSum = 1;
                    break;
                case GX_TB_SUBHALF:
                    biasSum = -1;
                    break;
                default:
                    biasSum = 0;
                    break;
                }
                if (parentOp == GX_TEV_SUB) {
                    biasSum = -biasSum;
                }
                switch (parentBias) {
                case GX_TB_ADDHALF:
                    biasSum++;
                    break;
                case GX_TB_SUBHALF:
                    biasSum--;
                    break;
                default:
                    break;
                }
                if (!EncodeBias(biasSum, &newBias)) {
                    goto tryColorOutput;
                }
                newScale = tev->cscale;
            } else {
                if (tev->color_in[TEV_INPUT_D].sel != HSD_TE_0 ||
                    tev->cbias != GX_TB_ZERO ||
                    !EncodeScale(ScaleProduct(tev->cscale, child->tev.cscale), &newScale)) {
                    goto tryColorOutput;
                }
                newBias = child->tev.cbias;
            }
            if (tev->cop == GX_TEV_SUB) {
                tev->cop = (child->tev.cop == GX_TEV_ADD) ? GX_TEV_SUB : GX_TEV_ADD;
            } else {
                tev->cop = child->tev.cop;
            }
            for (i = 0; i < TEV_INPUT_D; i++) {
                tev->color_in[i] = child->tev.color_in[i];
                HSD_TExpRef(tev->color_in[i].texp, tev->color_in[i].sel);
            }
            tev->cbias = newBias;
            tev->cscale = newScale;
            HSD_TExpUnref(child, childSel);
            INHERIT_ORDER(tev, &child->tev);
            changed = 1;
        }

    tryColorOutput:
        child = tev->color_in[TEV_INPUT_D].texp;
        dSel = tev->color_in[TEV_INPUT_D].sel;
        if (tev->color_in[TEV_INPUT_D].type == HSD_TE_TEV && dSel == HSD_TE_RGB &&
            !OrderConflict(tev, &child->tev) &&
            !(HasConstant(tev->color_in) && HasConstant(child->tev.color_in))) {
            if (child->tev.c_range != 0 && child->tev.c_clamp == GX_TRUE) {
                if (tev->color_in[TEV_INPUT_A].sel == HSD_TE_0 &&
                    tev->color_in[TEV_INPUT_C].sel == HSD_TE_0 &&
                    tev->cbias == GX_TB_ZERO &&
                    tev->cscale != GX_CS_DIVIDE_2 &&
                    EncodeScale(ScaleProduct(tev->cscale, child->tev.cscale), &newScale)) {
                    changed = 1;
                    tev->cbias = child->tev.cbias;
                    tev->cscale = newScale;
                    if (tev->c_clamp != GX_TRUE) {
                        tev->c_clamp = child->tev.c_clamp;
                    }
                    INHERIT_ORDER(tev, &child->tev);
                    for (i = 0; i < TEV_INPUT_COUNT; i++) {
                        _HSD_TExp *oldExp = tev->color_in[i].texp;
                        u8 oldSel = tev->color_in[i].sel;
                        tev->color_in[i] = child->tev.color_in[i];
                        HSD_TExpRef(tev->color_in[i].texp, tev->color_in[i].sel);
                        HSD_TExpUnref(oldExp, oldSel);
                    }
                }
            } else if (tev->aop == HSD_TE_UNDEF || tev->aop == GX_TEV_COMP_A8_GT ||
                       tev->aop == GX_TEV_COMP_A8_EQ || tev->aop <= GX_TEV_SUB ||
                       (child->tev.color_in[TEV_INPUT_A].sel == HSD_TE_0 &&
                        child->tev.color_in[TEV_INPUT_B].sel == HSD_TE_0 &&
                        child->tev.color_in[TEV_INPUT_C].sel == HSD_TE_0)) {
                if (child->tev.cscale == GX_CS_SCALE_1) {
                    GXTevBias parentBias;

                    if (!((tev->color_in[TEV_INPUT_A].sel == HSD_TE_0 && tev->color_in[TEV_INPUT_C].sel == HSD_TE_0) ||
                          (child->tev.color_in[TEV_INPUT_A].sel == HSD_TE_0 &&
                           child->tev.color_in[TEV_INPUT_C].sel == HSD_TE_0))) {
                        goto tryAlphaInputs;
                    }
                    parentBias = tev->cbias;
                    biasSum = BiasValue(child->tev.cbias);
                    switch (parentBias) {
                    case GX_TB_ADDHALF:
                        biasSum++;
                        break;
                    case GX_TB_SUBHALF:
                        biasSum--;
                        break;
                    default:
                        break;
                    }
                    if (!EncodeBias(biasSum, &newBias)) {
                        goto tryAlphaInputs;
                    }
                    newScale = tev->cscale;
                } else {
                    if (tev->color_in[TEV_INPUT_A].sel != HSD_TE_0 ||
                        tev->color_in[TEV_INPUT_B].sel != HSD_TE_0 ||
                        tev->color_in[TEV_INPUT_C].sel != HSD_TE_0 ||
                        tev->cbias != GX_TB_ZERO ||
                        !EncodeScale(ScaleProduct(tev->cscale, child->tev.cscale), &newScale)) {
                        goto tryAlphaInputs;
                    }
                    newBias = child->tev.cbias;
                }
                tev->color_in[TEV_INPUT_D] = child->tev.color_in[TEV_INPUT_D];
                changed = 1;
                HSD_TExpRef(tev->color_in[TEV_INPUT_D].texp, tev->color_in[TEV_INPUT_D].sel);
                tev->cbias = newBias;
                tev->cscale = newScale;
                INHERIT_ORDER(tev, &child->tev);
                if (!(child->tev.color_in[TEV_INPUT_A].sel == HSD_TE_0 &&
                      child->tev.color_in[TEV_INPUT_B].sel == HSD_TE_0 &&
                      child->tev.color_in[TEV_INPUT_C].sel == HSD_TE_0)) {
                    for (i = 0; i < TEV_INPUT_D; i++) {
                        _HSD_TExp *oldExp = tev->color_in[i].texp;
                        u8 oldSel = tev->color_in[i].sel;
                        tev->color_in[i] = child->tev.color_in[i];
                        HSD_TExpRef(tev->color_in[i].texp, tev->color_in[i].sel);
                        HSD_TExpUnref(oldExp, oldSel);
                    }
                }
                HSD_TExpUnref(child, dSel);
            }
        }

    tryAlphaInputs:
        if ((tev->aop == GX_TEV_ADD || tev->aop == GX_TEV_SUB) &&
            tev->alpha_in[TEV_INPUT_C].sel == HSD_TE_0) {
            aType = tev->alpha_in[TEV_INPUT_A].type;
            child = a = tev->alpha_in[TEV_INPUT_A].texp;
            childSel = tev->alpha_in[TEV_INPUT_A].sel;
            if (aType != HSD_TE_TEV || a->tev.a_range != 0 ||
                a->tev.alpha_in[TEV_INPUT_D].sel != HSD_TE_0 || OrderConflict(tev, &child->tev) ||
                (HasConstant(tev->alpha_in) && HasConstant(child->tev.alpha_in))) {
                child = tev->alpha_in[TEV_INPUT_D].texp;
                dSel = tev->alpha_in[TEV_INPUT_D].sel;
                childSel = dSel;
                if (tev->aop != GX_TEV_ADD ||
                    tev->alpha_in[TEV_INPUT_D].type != HSD_TE_TEV ||
                    child->tev.a_range != 0 ||
                    child->tev.alpha_in[TEV_INPUT_D].sel != HSD_TE_0 ||
                    OrderConflict(tev, &child->tev) ||
                    (HasConstant(child->tev.alpha_in) && HasConstant(child->tev.alpha_in)) ||
                    (aType == HSD_TE_TEV && a->tev.a_range != 0 && a->tev.a_clamp != GX_TRUE)) {
                    goto tryAlphaOutput;
                }
                tmpInput = tev->alpha_in[TEV_INPUT_A];
                tev->alpha_in[TEV_INPUT_A] = tev->alpha_in[TEV_INPUT_D];
                tev->alpha_in[TEV_INPUT_D] = tmpInput;
            }
            if (child->tev.ascale == GX_CS_SCALE_1) {
                GXTevOp parentOp;
                GXTevBias parentBias;

                parentBias = tev->abias;
                parentOp = tev->aop;
                switch (child->tev.abias) {
                case GX_TB_ADDHALF:
                    biasSum = 1;
                    break;
                case GX_TB_SUBHALF:
                    biasSum = -1;
                    break;
                default:
                    biasSum = 0;
                    break;
                }
                if (parentOp == GX_TEV_SUB) {
                    biasSum = -biasSum;
                }
                switch (parentBias) {
                case GX_TB_ADDHALF:
                    biasSum++;
                    break;
                case GX_TB_SUBHALF:
                    biasSum--;
                    break;
                default:
                    break;
                }
                if (!EncodeBias(biasSum, &newBias)) {
                    goto tryAlphaOutput;
                }
                newScale = tev->ascale;
            } else {
                if (tev->alpha_in[TEV_INPUT_D].sel != HSD_TE_0 ||
                    tev->abias != GX_TB_ZERO ||
                    !EncodeScale(ScaleProduct(tev->ascale, child->tev.ascale), &newScale)) {
                    goto tryAlphaOutput;
                }
                newBias = child->tev.abias;
            }
            if (tev->aop == GX_TEV_SUB) {
                tev->aop = (child->tev.aop == GX_TEV_ADD) ? GX_TEV_SUB : GX_TEV_ADD;
            } else {
                tev->aop = child->tev.aop;
            }
            for (i = 0; i < TEV_INPUT_D; i++) {
                tev->alpha_in[i] = child->tev.alpha_in[i];
                HSD_TExpRef(tev->alpha_in[i].texp, tev->alpha_in[i].sel);
            }
            tev->abias = newBias;
            tev->ascale = newScale;
            HSD_TExpUnref(child, childSel);
            INHERIT_ORDER(tev, &child->tev);
            changed = 1;
        }

    tryAlphaOutput:
        child = tev->alpha_in[TEV_INPUT_D].texp;
        dSel = tev->alpha_in[TEV_INPUT_D].sel;
        if (tev->alpha_in[TEV_INPUT_D].type == HSD_TE_TEV &&
            !OrderConflict(tev, &child->tev) &&
            !(HasConstant(tev->alpha_in) && HasConstant(child->tev.alpha_in))) {
            if (child->tev.a_range != 0 && child->tev.a_clamp == GX_TRUE) {
                if (tev->alpha_in[TEV_INPUT_A].sel == HSD_TE_0 &&
                    tev->alpha_in[TEV_INPUT_C].sel == HSD_TE_0 &&
                    tev->abias == GX_TB_ZERO &&
                    tev->ascale != GX_CS_DIVIDE_2 &&
                    EncodeScale(ScaleProduct(tev->ascale, child->tev.ascale), &newScale)) {
                    changed = 1;
                    tev->abias = child->tev.abias;
                    tev->ascale = newScale;
                    if (tev->a_clamp != GX_TRUE) {
                        tev->a_clamp = child->tev.a_clamp;
                    }
                    INHERIT_ORDER(tev, &child->tev);
                    for (i = 0; i < TEV_INPUT_COUNT; i++) {
                        _HSD_TExp *oldExp = tev->alpha_in[i].texp;
                        u8 oldSel = tev->alpha_in[i].sel;
                        tev->alpha_in[i] = child->tev.alpha_in[i];
                        HSD_TExpRef(tev->alpha_in[i].texp, tev->alpha_in[i].sel);
                        HSD_TExpUnref(oldExp, oldSel);
                    }
                }
            } else {
                if (child->tev.ascale == GX_CS_SCALE_1) {
                    GXTevBias parentBias;

                    if (!((tev->alpha_in[TEV_INPUT_A].sel == HSD_TE_0 && tev->alpha_in[TEV_INPUT_C].sel == HSD_TE_0) ||
                          (child->tev.alpha_in[TEV_INPUT_A].sel == HSD_TE_0 &&
                           child->tev.alpha_in[TEV_INPUT_C].sel == HSD_TE_0))) {
                        goto finishPass;
                    }
                    parentBias = tev->abias;
                    biasSum = BiasValue(child->tev.abias);
                    switch (parentBias) {
                    case GX_TB_ADDHALF:
                        biasSum++;
                        break;
                    case GX_TB_SUBHALF:
                        biasSum--;
                        break;
                    default:
                        break;
                    }
                    if (!EncodeBias(biasSum, &newBias)) {
                        goto finishPass;
                    }
                    newScale = tev->ascale;
                } else {
                    if (tev->alpha_in[TEV_INPUT_A].sel != HSD_TE_0 ||
                        tev->alpha_in[TEV_INPUT_B].sel != HSD_TE_0 ||
                        tev->alpha_in[TEV_INPUT_C].sel != HSD_TE_0 ||
                        tev->abias != GX_TB_ZERO ||
                        !EncodeScale(ScaleProduct(tev->ascale, child->tev.ascale), &newScale)) {
                        goto finishPass;
                    }
                    newBias = child->tev.abias;
                }
                tev->alpha_in[TEV_INPUT_D] = child->tev.alpha_in[TEV_INPUT_D];
                changed = 1;
                HSD_TExpRef(tev->alpha_in[TEV_INPUT_D].texp, tev->alpha_in[TEV_INPUT_D].sel);
                tev->abias = newBias;
                tev->ascale = newScale;
                INHERIT_ORDER(tev, &child->tev);
                if (!(child->tev.alpha_in[TEV_INPUT_A].sel == HSD_TE_0 &&
                      child->tev.alpha_in[TEV_INPUT_B].sel == HSD_TE_0 &&
                      child->tev.alpha_in[TEV_INPUT_C].sel == HSD_TE_0)) {
                    for (i = 0; i < TEV_INPUT_D; i++) {
                        _HSD_TExp *oldExp = tev->alpha_in[i].texp;
                        u8 oldSel = tev->alpha_in[i].sel;
                        tev->alpha_in[i] = child->tev.alpha_in[i];
                        HSD_TExpRef(tev->alpha_in[i].texp, tev->alpha_in[i].sel);
                        HSD_TExpUnref(oldExp, oldSel);
                    }
                }
                HSD_TExpUnref(child, dSel);
            }
        }

    finishPass:
        if (changed != 0) {
            simplified = 1;
        }
    } while (changed != 0);
    return simplified;
}

int SimplifyThis(HSD_TExpTevNode *tev)
{
    int simplified = 0;
    HSD_TExpIn *in;
    int changed;
    int i;
    int colorTex;
    int alphaTex;
    int colorRas;
    int alphaRas;

    do {
        colorTex = TEV_INPUT_NOT_FOUND;
        alphaTex = TEV_INPUT_NOT_FOUND;
        colorRas = TEV_INPUT_NOT_FOUND;
        alphaRas = TEV_INPUT_NOT_FOUND;
        for (i = 0; i < TEV_INPUT_COUNT; i++) {
            switch (tev->color_in[i].type) {
            case HSD_TE_TEX:
                colorTex = i;
                break;
            case HSD_TE_RAS:
                colorRas = i;
                break;
            default:
                break;
            }
            switch (tev->alpha_in[i].type) {
            case HSD_TE_TEX:
                alphaTex = i;
                break;
            case HSD_TE_RAS:
                alphaRas = i;
                break;
            default:
                break;
            }
        }
        if (colorTex == TEV_INPUT_NOT_FOUND && alphaTex == TEV_INPUT_NOT_FOUND) {
            tev->tobj = NULL;
            tev->tex_swap = HSD_TE_UNDEF;
        }
        if (colorRas == TEV_INPUT_NOT_FOUND && alphaRas == TEV_INPUT_NOT_FOUND) {
            tev->ras_chan = GX_COLOR_NULL;
            tev->ras_swap = HSD_TE_UNDEF;
        }
        changed = 0;

        if (tev->aop == HSD_TE_UNDEF || tev->aop == GX_TEV_COMP_A8_GT ||
            tev->aop == GX_TEV_COMP_A8_EQ || tev->aop == GX_TEV_ADD ||
            tev->aop == GX_TEV_SUB) {
            if (tev->cop != HSD_TE_UNDEF && tev->cref == 0) {
                tev->cop = HSD_TE_UNDEF;
                for (i = 0; i < TEV_INPUT_COUNT; i++) {
                    in = &tev->color_in[i];
                    HSD_TExpUnref(in->texp, in->sel);
                    *in = ZeroInput();
                }
                changed = 1;
            }
            switch (tev->cop) {
            case GX_TEV_ADD:
            case GX_TEV_SUB:
                if (tev->color_in[TEV_INPUT_C].sel == HSD_TE_0) {
                    if (tev->color_in[TEV_INPUT_B].sel != HSD_TE_0) {
                        HSD_TExpUnref(tev->color_in[TEV_INPUT_B].texp, tev->color_in[TEV_INPUT_B].sel);
                        tev->color_in[TEV_INPUT_B] = ZeroInput();
                        changed = 1;
                    }
                    if (tev->cop == GX_TEV_ADD && tev->color_in[TEV_INPUT_D].sel == HSD_TE_0) {
                        tev->color_in[TEV_INPUT_D] = tev->color_in[TEV_INPUT_A];
                        tev->color_in[TEV_INPUT_A] = ZeroInput();
                        tev->c_clamp = GX_TRUE;
                        changed = 1;
                    }
                }
                if (tev->color_in[TEV_INPUT_C].sel == HSD_TE_1) {
                    if (tev->color_in[TEV_INPUT_A].sel != HSD_TE_0) {
                        HSD_TExpUnref(tev->color_in[TEV_INPUT_A].texp, tev->color_in[TEV_INPUT_A].sel);
                        tev->color_in[TEV_INPUT_A] = ZeroInput();
                        changed = 1;
                    }
                    if (tev->cop == GX_TEV_ADD && tev->color_in[TEV_INPUT_D].sel == HSD_TE_0) {
                        tev->color_in[TEV_INPUT_D] = tev->color_in[TEV_INPUT_B];
                        tev->color_in[TEV_INPUT_B] = ZeroInput();
                        tev->color_in[TEV_INPUT_C] = ZeroInput();
                        changed = 1;
                    }
                }
                if (tev->color_in[TEV_INPUT_A].sel == HSD_TE_0 && tev->color_in[TEV_INPUT_B].sel == HSD_TE_1) {
                    tev->color_in[TEV_INPUT_A] = tev->color_in[TEV_INPUT_C];
                    tev->color_in[TEV_INPUT_B] = ZeroInput();
                    tev->color_in[TEV_INPUT_C] = ZeroInput();
                    changed = 1;
                }
                if (tev->color_in[TEV_INPUT_A].sel == HSD_TE_0 && tev->color_in[TEV_INPUT_B].sel == HSD_TE_0 &&
                    tev->color_in[TEV_INPUT_D].sel == HSD_TE_0 && tev->cbias == GX_TB_ZERO) {
                    tev->cop = HSD_TE_UNDEF;
                    HSD_TExpUnref(tev->color_in[TEV_INPUT_C].texp, tev->color_in[TEV_INPUT_C].sel);
                    tev->color_in[TEV_INPUT_C] = ZeroInput();
                    changed = 1;
                }
                break;
            case GX_TEV_COMP_R8_GT:
            case GX_TEV_COMP_GR16_GT:
            case GX_TEV_COMP_BGR24_GT:
            case GX_TEV_COMP_RGB8_GT:
                if (tev->color_in[TEV_INPUT_C].sel == HSD_TE_0) {
                    tev->cop = GX_TEV_ADD;
                    HSD_TExpUnref(tev->color_in[TEV_INPUT_A].texp, tev->color_in[TEV_INPUT_A].sel);
                    tev->color_in[TEV_INPUT_A] = ZeroInput();
                    HSD_TExpUnref(tev->color_in[TEV_INPUT_B].texp, tev->color_in[TEV_INPUT_B].sel);
                    tev->color_in[TEV_INPUT_B] = ZeroInput();
                    changed = 1;
                } else if (tev->color_in[TEV_INPUT_A].sel == HSD_TE_0) {
                    tev->cop = GX_TEV_ADD;
                    HSD_TExpUnref(tev->color_in[TEV_INPUT_B].texp, tev->color_in[TEV_INPUT_B].sel);
                    tev->color_in[TEV_INPUT_B] = ZeroInput();
                    HSD_TExpUnref(tev->color_in[TEV_INPUT_C].texp, tev->color_in[TEV_INPUT_C].sel);
                    tev->color_in[TEV_INPUT_C] = ZeroInput();
                    changed = 1;
                }
                break;
            case GX_TEV_COMP_R8_EQ:
            case GX_TEV_COMP_GR16_EQ:
            case GX_TEV_COMP_BGR24_EQ:
            case GX_TEV_COMP_RGB8_EQ:
                if (tev->color_in[TEV_INPUT_C].sel == HSD_TE_0) {
                    tev->cop = GX_TEV_ADD;
                    HSD_TExpUnref(tev->color_in[TEV_INPUT_A].texp, tev->color_in[TEV_INPUT_A].sel);
                    tev->color_in[TEV_INPUT_A] = ZeroInput();
                    HSD_TExpUnref(tev->color_in[TEV_INPUT_B].texp, tev->color_in[TEV_INPUT_B].sel);
                    tev->color_in[TEV_INPUT_B] = ZeroInput();
                    changed = 1;
                } else if (tev->color_in[TEV_INPUT_A].sel == HSD_TE_0 &&
                           tev->color_in[TEV_INPUT_B].sel == HSD_TE_0) {
                    tev->cop = GX_TEV_ADD;
                    tev->color_in[TEV_INPUT_A] = tev->color_in[TEV_INPUT_C];
                    tev->color_in[TEV_INPUT_C] = ZeroInput();
                    changed = 1;
                }
                break;
            default:
                break;
            }
        }

        if (tev->aop != HSD_TE_UNDEF && tev->aref == 0) {
            tev->aop = HSD_TE_UNDEF;
            for (i = 0; i < TEV_INPUT_COUNT; i++) {
                in = &tev->alpha_in[i];
                HSD_TExpUnref(in->texp, in->sel);
                *in = ZeroInput();
            }
            changed = 1;
        }
        switch (tev->aop) {
        case GX_TEV_ADD:
        case GX_TEV_SUB:
            if (tev->alpha_in[TEV_INPUT_C].sel == HSD_TE_0) {
                if (tev->alpha_in[TEV_INPUT_B].sel != HSD_TE_0) {
                    HSD_TExpUnref(tev->alpha_in[TEV_INPUT_B].texp, tev->alpha_in[TEV_INPUT_B].sel);
                    tev->alpha_in[TEV_INPUT_B] = ZeroInput();
                    changed = 1;
                }
                if (tev->aop == GX_TEV_ADD && tev->alpha_in[TEV_INPUT_D].sel == HSD_TE_0) {
                    tev->alpha_in[TEV_INPUT_D] = tev->alpha_in[TEV_INPUT_A];
                    tev->alpha_in[TEV_INPUT_A] = ZeroInput();
                    changed = 1;
                }
            }
            if (tev->alpha_in[TEV_INPUT_C].sel == HSD_TE_1) {
                if (tev->alpha_in[TEV_INPUT_A].sel != HSD_TE_0) {
                    HSD_TExpUnref(tev->alpha_in[TEV_INPUT_A].texp, tev->alpha_in[TEV_INPUT_A].sel);
                    tev->alpha_in[TEV_INPUT_A] = ZeroInput();
                    changed = 1;
                }
                if (tev->aop == GX_TEV_ADD && tev->alpha_in[TEV_INPUT_D].sel == HSD_TE_0) {
                    tev->alpha_in[TEV_INPUT_D] = tev->alpha_in[TEV_INPUT_B];
                    tev->alpha_in[TEV_INPUT_B] = ZeroInput();
                    tev->alpha_in[TEV_INPUT_C] = ZeroInput();
                    changed = 1;
                }
            }
            if (tev->alpha_in[TEV_INPUT_A].sel == HSD_TE_0 && tev->alpha_in[TEV_INPUT_B].sel == HSD_TE_0 &&
                tev->alpha_in[TEV_INPUT_D].sel == HSD_TE_0) {
                tev->aop = HSD_TE_UNDEF;
                changed = 1;
            }
            break;
        case GX_TEV_COMP_R8_GT:
        case GX_TEV_COMP_R8_EQ:
        case GX_TEV_COMP_GR16_GT:
        case GX_TEV_COMP_GR16_EQ:
        case GX_TEV_COMP_BGR24_GT:
        case GX_TEV_COMP_BGR24_EQ:
            if (tev->alpha_in[TEV_INPUT_C].sel == HSD_TE_0) {
                tev->aop = GX_TEV_ADD;
                HSD_TExpUnref(tev->alpha_in[TEV_INPUT_A].texp, tev->alpha_in[TEV_INPUT_A].sel);
                tev->alpha_in[TEV_INPUT_A] = ZeroInput();
                HSD_TExpUnref(tev->alpha_in[TEV_INPUT_B].texp, tev->alpha_in[TEV_INPUT_B].sel);
                tev->alpha_in[TEV_INPUT_B] = ZeroInput();
                changed = 1;
            }
            break;
        case GX_TEV_COMP_A8_GT:
            if (tev->alpha_in[TEV_INPUT_C].sel == HSD_TE_0) {
                tev->aop = GX_TEV_ADD;
                HSD_TExpUnref(tev->alpha_in[TEV_INPUT_A].texp, tev->alpha_in[TEV_INPUT_A].sel);
                tev->alpha_in[TEV_INPUT_A] = ZeroInput();
                HSD_TExpUnref(tev->alpha_in[TEV_INPUT_B].texp, tev->alpha_in[TEV_INPUT_B].sel);
                tev->alpha_in[TEV_INPUT_B] = ZeroInput();
                changed = 1;
            } else if (tev->alpha_in[TEV_INPUT_A].sel == HSD_TE_0) {
                tev->aop = GX_TEV_ADD;
                HSD_TExpUnref(tev->alpha_in[TEV_INPUT_B].texp, tev->alpha_in[TEV_INPUT_B].sel);
                tev->alpha_in[TEV_INPUT_B] = ZeroInput();
                HSD_TExpUnref(tev->alpha_in[TEV_INPUT_C].texp, tev->alpha_in[TEV_INPUT_C].sel);
                tev->alpha_in[TEV_INPUT_C] = ZeroInput();
                changed = 1;
            }
            break;
        case GX_TEV_COMP_A8_EQ:
            if (tev->alpha_in[TEV_INPUT_C].sel == HSD_TE_0) {
                tev->aop = GX_TEV_ADD;
                HSD_TExpUnref(tev->alpha_in[TEV_INPUT_A].texp, tev->alpha_in[TEV_INPUT_A].sel);
                tev->alpha_in[TEV_INPUT_A] = ZeroInput();
                HSD_TExpUnref(tev->alpha_in[TEV_INPUT_B].texp, tev->alpha_in[TEV_INPUT_B].sel);
                tev->alpha_in[TEV_INPUT_B] = ZeroInput();
                changed = 1;
            } else if (tev->alpha_in[TEV_INPUT_A].sel == HSD_TE_0 &&
                       tev->alpha_in[TEV_INPUT_B].sel == HSD_TE_0) {
                tev->aop = GX_TEV_ADD;
                tev->alpha_in[TEV_INPUT_A] = tev->alpha_in[TEV_INPUT_C];
                tev->alpha_in[TEV_INPUT_C] = ZeroInput();
                changed = 1;
            }
            break;
        default:
            break;
        }
        if (changed != 0) {
            simplified = 1;
        }
    } while (changed != 0);
    return simplified;
}

int SimplifySrc(HSD_TExpTevNode *tev)
{
    int changed = 0;
    u8 alphaSel;
    _HSD_TExp *alphaExp;
    HSD_TExpTevNode *child;
    u8 sel;
    _HSD_TExp *exp;
    int i;

    for (i = 0; i < TEV_INPUT_COUNT; i++) {
        if (tev->color_in[i].type == HSD_TE_TEV) {
            exp = tev->color_in[i].texp;
            sel = tev->color_in[i].sel;
            if (HSD_TExpSimplify(exp) != 0) {
                changed = 1;
            }
            child = &exp->tev;
            if (sel == HSD_TE_RGB) {
                switch (child->cop) {
                case HSD_TE_UNDEF:
                    HSD_TExpUnref(exp, sel);
                    tev->color_in[i] = ZeroInput();
                    changed = 1;
                    break;
                case GX_TEV_ADD:
                    if (child->color_in[TEV_INPUT_A].sel == HSD_TE_0 &&
                        child->color_in[TEV_INPUT_B].sel == HSD_TE_0 &&
                        child->cbias == GX_TB_ZERO &&
                        child->cscale == GX_CS_SCALE_1) {
                        switch (child->color_in[TEV_INPUT_D].type) {
                        case HSD_TE_IMM:
                            tev->color_in[i] = child->color_in[TEV_INPUT_D];
                            HSD_TExpRef(tev->color_in[i].texp, tev->color_in[i].sel);
                            HSD_TExpUnref(exp, sel);
                            changed = 1;
                            break;
                        case HSD_TE_TEV:
                            if (!(i == TEV_INPUT_D && child->c_clamp != GX_FALSE &&
                                  child->c_range == TEV_RANGE_OUT_OF_BOUNDS)) {
                                tev->color_in[i] = child->color_in[TEV_INPUT_D];
                                HSD_TExpRef(tev->color_in[i].texp, tev->color_in[i].sel);
                                HSD_TExpUnref(exp, sel);
                                changed = 1;
                            }
                            break;
                        case HSD_TE_TEX:
                            if (tev->tobj == NULL || tev->tobj == child->tobj) {
                                if (tev->tex_swap == HSD_TE_UNDEF ||
                                    child->tex_swap == HSD_TE_UNDEF ||
                                    tev->tex_swap == child->tex_swap) {
                                    tev->color_in[i] = child->color_in[TEV_INPUT_D];
                                    tev->tobj = child->tobj;
                                    if (tev->tex_swap == HSD_TE_UNDEF) {
                                        tev->tex_swap = child->tex_swap;
                                    }
                                    HSD_TExpUnref(exp, sel);
                                    changed = 1;
                                }
                            }
                            break;
                        case HSD_TE_RAS:
                            if (tev->ras_chan == GX_COLOR_NULL ||
                                tev->ras_chan == child->ras_chan) {
                                if (tev->ras_swap == HSD_TE_UNDEF ||
                                    child->ras_swap == HSD_TE_UNDEF ||
                                    tev->ras_swap == child->ras_swap) {
                                    tev->color_in[i] = child->color_in[TEV_INPUT_D];
                                    tev->ras_chan = child->ras_chan;
                                    if (tev->ras_swap == HSD_TE_UNDEF) {
                                        tev->ras_swap = child->ras_swap;
                                    }
                                    HSD_TExpUnref(exp, sel);
                                    changed = 1;
                                }
                            }
                            break;
                        default:
                            break;
                        }
                    }
                    break;
                default:
                    break;
                }
            } else {
                switch (child->aop) {
                case HSD_TE_UNDEF:
                    HSD_TExpUnref(exp, sel);
                    tev->color_in[i] = ZeroInput();
                    changed = 1;
                    break;
                case GX_TEV_ADD:
                default:
                    break;
                }
            }
        }
    }
    for (i = 0; i < TEV_INPUT_COUNT; i++) {
        if (tev->alpha_in[i].type == HSD_TE_TEV) {
            HSD_TExpTevNode *alphaChild;

            alphaExp = tev->alpha_in[i].texp;
            alphaSel = tev->alpha_in[i].sel;
            HSD_TExpSimplify(alphaExp);
            alphaChild = &alphaExp->tev;
            switch (alphaChild->aop) {
            case HSD_TE_UNDEF:
                HSD_TExpUnref(alphaExp, alphaSel);
                tev->alpha_in[i] = ZeroInput();
                changed = 1;
                break;
            case GX_TEV_ADD:
                if (alphaChild->alpha_in[TEV_INPUT_A].sel == HSD_TE_0 &&
                    alphaChild->alpha_in[TEV_INPUT_B].sel == HSD_TE_0 &&
                    alphaChild->abias == GX_TB_ZERO &&
                    alphaChild->ascale == GX_CS_SCALE_1) {
                    switch (alphaChild->alpha_in[TEV_INPUT_D].type) {
                    case HSD_TE_IMM:
                        tev->alpha_in[i] = alphaChild->alpha_in[TEV_INPUT_D];
                        HSD_TExpRef(tev->alpha_in[i].texp, tev->alpha_in[i].sel);
                        HSD_TExpUnref(alphaExp, alphaSel);
                        changed = 1;
                    case HSD_TE_TEV:
                        if (!(i == TEV_INPUT_D && alphaChild->a_clamp != GX_FALSE &&
                              alphaChild->a_range == TEV_RANGE_OUT_OF_BOUNDS)) {
                            tev->alpha_in[i] = alphaChild->alpha_in[TEV_INPUT_D];
                            HSD_TExpRef(tev->alpha_in[i].texp, tev->alpha_in[i].sel);
                            HSD_TExpUnref(alphaExp, alphaSel);
                            changed = 1;
                        }
                        break;
                    case HSD_TE_TEX:
                        if (tev->tobj == NULL || tev->tobj == alphaChild->tobj) {
                            tev->alpha_in[i] = alphaChild->alpha_in[TEV_INPUT_D];
                            tev->tobj = alphaChild->tobj;
                            HSD_TExpUnref(alphaExp, alphaSel);
                            changed = 1;
                        }
                        break;
                    case HSD_TE_RAS:
                        if (tev->ras_chan == GX_COLOR_NULL ||
                            tev->ras_chan == alphaChild->ras_chan) {
                            tev->alpha_in[i] = alphaChild->alpha_in[TEV_INPUT_D];
                            tev->ras_chan = alphaChild->ras_chan;
                            HSD_TExpUnref(alphaExp, alphaSel);
                            changed = 1;
                        }
                        break;
                    default:
                        break;
                    }
                }
                break;
            default:
                break;
            }
        }
    }
    return changed;
}
