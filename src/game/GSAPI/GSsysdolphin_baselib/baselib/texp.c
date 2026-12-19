#include <hsd/texp.h>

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
