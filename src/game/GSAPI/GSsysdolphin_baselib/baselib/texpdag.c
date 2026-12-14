#include <string.h>
#include <hsd/texp.h>
#include <hsd/assert.h>

#define TEXP_ORDER_SCORE_LIMIT 5

void CalcDistance(_HSD_TExp **texps, int *dist, _HSD_TExp *texp, int num, int depth);
void order_dag(int num, u32 *pred_mask, u32 *reach, HSD_TExpDag *dag, int depth, int node, u32 used_mask, u32 avail_mask, int *tmp_order, int *best_score, int *best_order);
int assign_reg(int num, u32 *pred_mask, HSD_TExpDag *dag, int *order);

static inline void BuildPredecessorMasks(int num, const HSD_TExpDag *dag, u32 *pred_mask)
{
    int node;
    int pred;

    for (node = 0; node < num; node++) {
        pred_mask[node] = 0;
        for (pred = 0; pred < dag[node].num_pred; pred++) {
            pred_mask[node] |= 1U << dag[node].pred[pred]->id;
        }
    }
}

static inline void ComputeReachability(int num, const u32 *pred_mask, u32 *reach)
{
    int node;
    int pred;
    BOOL changed;

    for (node = 0; node < num; node++) {
        reach[node] = pred_mask[node];
    }

    do {
        changed = FALSE;
        for (pred = 0; pred < num; pred++) {
            u32 pred_bit = 1U << pred;
            u32 ancestors = reach[pred];

            for (node = 0; node < num; node++) {
                if (reach[node] & pred_bit) {
                    u32 previous = reach[node];
                    reach[node] |= ancestors;
                    if (previous != reach[node]) {
                        changed = TRUE;
                    }
                }
            }
        }
    } while (changed);
}

void HSD_TExpSchedule(int num, HSD_TExpDag *dag, _HSD_TExp **order, HSD_TExpRegInfo *reginfo)
{
    u32 pred_mask[HSD_TEXP_MAX_NUM];
    u32 reach[HSD_TEXP_MAX_NUM];
    int tmp_order[HSD_TEXP_MAX_NUM];
    int best_order[HSD_TEXP_MAX_NUM];
    int best_score;
    int i;
    int slot;

    best_score = TEXP_ORDER_SCORE_LIMIT;
    memset(best_order, 0, sizeof(best_order));

    BuildPredecessorMasks(num, dag, pred_mask);
    ComputeReachability(num, pred_mask, reach);

    order_dag(num, pred_mask, reach, dag, 0, 0, 0, 0, tmp_order, &best_score, best_order);

    for (i = 0; i < num; i++) {
        order[i] = dag[best_order[i]].texp;

        if (order[i]->tev.c_dst != HSD_TE_UNDEF) {
            reginfo->tev[order[i]->tev.c_dst].color = HSD_TEXP_COLOR_COMPONENTS;
            for (slot = 0; slot < HSD_TEXP_INPUTS_PER_CHANNEL; slot++) {
                if (HSD_TExpGetType(order[i]->tev.color_in[slot].texp) == HSD_TE_TEV) {
                    if (order[i]->tev.color_in[slot].sel == HSD_TE_RGB) {
                        static GXTevColorArg in[HSD_TEXP_REG_COUNT] = {
                            GX_CC_C0, GX_CC_C1, GX_CC_C2, GX_CC_CPREV
                        };
                        order[i]->tev.color_in[slot].arg =
                            in[order[i]->tev.color_in[slot].texp->tev.c_dst];
                    } else {
                        static GXTevColorArg alpha_color_reg_sel[HSD_TEXP_REG_COUNT] = {
                            GX_CC_A0, GX_CC_A1, GX_CC_A2, GX_CC_APREV
                        };
                        order[i]->tev.color_in[slot].arg =
                            alpha_color_reg_sel[order[i]->tev.color_in[slot].texp->tev.a_dst];
                    }
                }
            }
        }

        if (order[i]->tev.a_dst != HSD_TE_UNDEF) {
            reginfo->tev[order[i]->tev.a_dst].alpha = HSD_TEXP_ALPHA_COMPONENTS;
            for (slot = 0; slot < HSD_TEXP_INPUTS_PER_CHANNEL; slot++) {
                if (HSD_TExpGetType(order[i]->tev.alpha_in[slot].texp) == HSD_TE_TEV) {
                    static GXTevAlphaArg in[HSD_TEXP_REG_COUNT] = {
                        GX_CA_A0, GX_CA_A1, GX_CA_A2, GX_CA_APREV
                    };
                    order[i]->tev.alpha_in[slot].arg =
                        in[order[i]->tev.alpha_in[slot].texp->tev.a_dst];
                }
            }
        }
    }
}

int HSD_TExpMakeDag(_HSD_TExp *root, HSD_TExpDag *dag)
{
    HSD_TExpDag *predecessor;
    _HSD_TExp *texps[HSD_TEXP_MAX_NUM];
    int dist[HSD_TEXP_MAX_NUM];
    int count;
    int j;
    int num;
    int i;
    int l;
    _HSD_TExp *tmp_texp;
    _HSD_TExp *texp;
    _HSD_TExp *node_texp;
    HSD_TExpDag *node;
    int tmp_dist;

    HSD_ASSERTLINE(238, HSD_TExpGetType(root) == HSD_TE_TEV);

    count = 0;
    texps[count++] = root;

    for (j = 0; j < count; j++) {
        HSD_ASSERTLINE(246, j<HSD_TEXP_MAX_NUM);
        texp = texps[j];
        for (i = 0; i < HSD_TEXP_INPUTS_PER_CHANNEL; i++) {
            if (texp->tev.color_in[i].type == HSD_TE_TEV) {
                for (l = 0; l < count; l++) {
                    if (texps[l] == texp->tev.color_in[i].texp) {
                        break;
                    }
                }
                if (l >= count) {
                    texps[count++] = texp->tev.color_in[i].texp;
                }
            }
        }
        for (i = 0; i < HSD_TEXP_INPUTS_PER_CHANNEL; i++) {
            if (texp->tev.alpha_in[i].type == HSD_TE_TEV) {
                for (l = 0; l < count; l++) {
                    if (texps[l] == texp->tev.alpha_in[i].texp) {
                        break;
                    }
                }
                if (l >= count) {
                    texps[count++] = texp->tev.alpha_in[i].texp;
                }
            }
        }
    }

    num = count;

    for (count = 0; count < num; count++) {
        dist[count] = -1;
    }

    CalcDistance(texps, dist, texps[0], num, 0);

    for (j = 0; j < num; j++) {
        for (i = j + 1; i < num; i++) {
            if (dist[i - 1] > dist[i]) {
                tmp_texp = texps[i - 1];
                texps[i - 1] = texps[i];
                texps[i] = tmp_texp;
                tmp_dist = dist[i - 1];
                dist[i - 1] = dist[i];
                dist[i] = tmp_dist;
            }
        }
    }

    for (j = num - 1; j >= 0; j--) {
        node = &dag[j];
        node_texp = texps[j];
        node->id = j;
        node->num_succ = 0;
        node->num_pred = 0;
        node->texp = node_texp;

        for (i = 0; i < HSD_TEXP_INPUTS_PER_CHANNEL; i++) {
            if (node_texp->tev.color_in[i].type == HSD_TE_TEV) {
                for (l = j; l < num; l++) {
                    if (node_texp->tev.color_in[i].texp == texps[l]) {
                        predecessor = &dag[l];
                        for (l = 0; l < node->num_pred; l++) {
                            if (node->pred[l] == predecessor) {
                                break;
                            }
                        }
                        if (l >= node->num_pred) {
                            node->pred[node->num_pred++] = predecessor;
                            predecessor->num_succ++;
                        }
                        break;
                    }
                }
                HSD_ASSERTLINE(325, l < num);
            }
        }

        for (i = 0; i < HSD_TEXP_INPUTS_PER_CHANNEL; i++) {
            if (node_texp->tev.alpha_in[i].type == HSD_TE_TEV) {
                for (l = j; l < num; l++) {
                    if (node_texp->tev.alpha_in[i].texp == texps[l]) {
                        predecessor = &dag[l];
                        for (l = 0; l < node->num_pred; l++) {
                            if (node->pred[l] == predecessor) {
                                break;
                            }
                        }
                        if (l >= node->num_pred) {
                            node->pred[node->num_pred++] = predecessor;
                            predecessor->num_succ++;
                        }
                        break;
                    }
                }
                HSD_ASSERTLINE(347, l < num);
            }
        }
    }

    return num;
}

void CalcDistance(_HSD_TExp **texps, int *dist, _HSD_TExp *texp, int num, int depth)
{
    int i;

    for (i = 0; i < num; i++) {
        if (texps[i] == texp) {
            if (dist[i] < depth) {
                dist[i] = depth;
                for (i = 0; i < HSD_TEXP_INPUTS_PER_CHANNEL; i++) {
                    if (texp->tev.color_in[i].type == HSD_TE_TEV) {
                        CalcDistance(texps, dist, texp->tev.color_in[i].texp, num, depth + 1);
                    }
                    if (texp->tev.alpha_in[i].type == HSD_TE_TEV) {
                        CalcDistance(texps, dist, texp->tev.alpha_in[i].texp, num, depth + 1);
                    }
                }
            }
            break;
        }
    }
}

void order_dag(int num, u32 *pred_mask, u32 *reach, HSD_TExpDag *dag, int depth, int node, u32 used_mask, u32 avail_mask, int *tmp_order, int *best_score, int *best_order)
{
    int score;
    u32 deps;
    u32 reach_union;
    int i;

    used_mask |= 1U << node;
    avail_mask = avail_mask & ~(1U << node);
    tmp_order[depth] = (u8)node;

    if (++depth == num) {
        score = assign_reg(num, pred_mask, dag, tmp_order);
        if (score < *best_score) {
            *best_score = score;
            for (i = 0; i < num; i++) {
                best_order[i] = tmp_order[i];
            }
        }
        return;
    }

    deps = avail_mask | pred_mask[node];
    reach_union = 0;
    for (i = 0; i < num; i++) {
        if (deps & (1U << i)) {
            reach_union |= reach[i];
        }
    }
    avail_mask = deps & ~reach_union;

    if (dag[node].num_pred == 1 && (avail_mask & pred_mask[node]) != 0) {
        order_dag(num, pred_mask, reach, dag, depth, dag[node].pred[0]->id, used_mask, avail_mask, tmp_order, best_score, best_order);
        return;
    }

    for (i = 0; i < num; i++) {
        if (avail_mask & (1U << i)) {
            order_dag(num, pred_mask, reach, dag, depth, i, used_mask, avail_mask, tmp_order, best_score, best_order);
        }
    }
}

int assign_reg(int num, u32 *pred_mask, HSD_TExpDag *dag, int *order)
{
    u8 color_use[HSD_TEXP_REG_COUNT] = { 0, 0, 0, 0 };
    u8 alpha_use[HSD_TEXP_REG_COUNT] = { 0, 0, 0, 0 };
    _HSD_TExp *texp;
    HSD_TExpTevNode *output;
    int idx;
    int i;
    int j;
    int k;
    int color_min;
    int alpha_min;

    color_min = HSD_TEXP_REG_COUNT;
    alpha_min = HSD_TEXP_REG_COUNT;

    for (i = num - 1; i >= 0; i--) {
        idx = order[i];
        texp = dag[idx].texp;

        for (j = 0; j < HSD_TEXP_INPUTS_PER_CHANNEL; j++) {
            if (HSD_TExpGetType(texp->tev.color_in[j].texp) == HSD_TE_TEV) {
                if (texp->tev.color_in[j].sel == HSD_TE_RGB) {
                    color_use[texp->tev.color_in[j].texp->tev.c_dst]--;
                } else {
                    alpha_use[texp->tev.color_in[j].texp->tev.a_dst]--;
                }
            }
            if (HSD_TExpGetType(texp->tev.alpha_in[j].texp) == HSD_TE_TEV) {
                alpha_use[texp->tev.alpha_in[j].texp->tev.a_dst]--;
            }
        }

        output = &dag[idx].texp->tev;

        if (output->cref > 0) {
            for (k = HSD_TEXP_REG_PREV; k >= HSD_TEXP_REG0; k--) {
                if (color_use[k] == 0) {
                    color_use[k] = output->cref;
                    output->c_dst = k;
                    if (color_min > k) {
                        color_min = k;
                    }
                    break;
                }
            }
        }

        if (output->aref > 0) {
            for (k = HSD_TEXP_REG_PREV; k >= HSD_TEXP_REG0; k--) {
                if (alpha_use[k] == 0) {
                    alpha_use[k] = output->aref;
                    output->a_dst = k;
                    if (alpha_min > k) {
                        alpha_min = k;
                    }
                    break;
                }
            }
        }
    }

    return (HSD_TEXP_REG_COUNT - color_min) + (HSD_TEXP_REG_COUNT - alpha_min);
}
