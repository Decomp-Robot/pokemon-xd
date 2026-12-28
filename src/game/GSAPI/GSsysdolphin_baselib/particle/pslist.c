#include <GSAPI/GSsysdolphin_baselib/particle/particle.h>
#include <hsd/memory.h>
#include <hsd/assert.h>
#include <string.h>

#define PS_SORT_BUCKET(flags) \
    ((((flags) >> PS_SORT_ORDER_SHIFT) & \
      (PS_SORT_ORDER_MASK >> PS_SORT_ORDER_SHIFT)) + \
     ((((flags) & PS_FLAG_Z_WRITE) >> PS_Z_WRITE_SHIFT) ^ 1) * PS_SORT_ORDER_COUNT)

_psParticle *activeParticle[PS_NUM_LINK];
BOOL sortDirty[PS_NUM_LINK];
_psParticle *activeParticleXLU[PS_NUM_LINK];
_psParticle *freeParticle;

int _psLinkInit(int count)
{
    int linkNo;
    int remaining;
    _psParticle *pp;

    for (linkNo = 0; linkNo < PS_NUM_LINK; linkNo++) {
        activeParticle[linkNo] = NULL;
        sortDirty[linkNo] = FALSE;
        activeParticleXLU[linkNo] = NULL;
    }
    freeParticle = NULL;

    for (remaining = count - 1; remaining >= 0; remaining--) {
        pp = HSD_Alloc(sizeof(_psParticle));
        memset(pp, 0, sizeof(_psParticle));
        if (pp == NULL)
            return -1;
        pp->next = freeParticle;
        freeParticle = pp;
    }
    return remaining;
}

void _psListClear(void)
{
    _psParticle *pp, *next;
    int linkNo;

    for (pp = freeParticle; pp != NULL; pp = next) {
        next = pp->next;
        HSD_Free(pp);
    }
    freeParticle = NULL;

    for (linkNo = 0; linkNo < PS_NUM_LINK; linkNo++) {
        for (pp = activeParticle[linkNo]; pp != NULL; pp = next) {
            next = pp->next;
            HSD_Free(pp);
        }
        activeParticle[linkNo] = NULL;
        sortDirty[linkNo] = FALSE;
        activeParticleXLU[linkNo] = NULL;
    }
}

_psParticle *_psListNew(_psParticle *parent, int linkNo)
{
    _psParticle *pp;

    if (freeParticle == NULL) {
        freeParticle = HSD_Alloc(sizeof(_psParticle));
        memset(freeParticle, 0, sizeof(_psParticle));
    }
    pp = freeParticle;
    if (pp == NULL)
        return NULL;

    numActiveParticles++;
    if (numActiveParticles > numPeakParticles)
        numPeakParticles = numActiveParticles;
    freeParticle = pp->next;
    if (parent == NULL) {
        pp->next = activeParticle[linkNo];
        activeParticle[linkNo] = pp;
    } else {
        pp->next = parent->next;
        parent->next = pp;
    }
    sortDirty[linkNo] = TRUE;
    return pp;
}

void _psListDelete(_psParticle *pp, _psParticle *parent)
{
    sortDirty[pp->linkNo] = TRUE;
    if (parent == NULL) {
        HSD_ASSERTLINE(136, activeParticle[pp->linkNo] == pp);
        activeParticle[pp->linkNo] = pp->next;
    } else {
        HSD_ASSERTLINE(139, parent->next == pp);
        parent->next = pp->next;
    }
    pp->next = freeParticle;
    freeParticle = pp;
    numActiveParticles--;
}

_psParticle *_psListGetFirst(int linkNo)
{
    HSD_ASSERTLINE(152, linkNo >= 0 && linkNo < PS_NUM_LINK);
    return activeParticle[linkNo];
}

_psParticle *particleSort(int linkNo, _psParticle **zWriteHead,
                          _psParticle **xluHead)
{
    struct {
        _psParticle *head;
        _psParticle *tail;
    } bucket[2 * PS_SORT_ORDER_COUNT];
    _psParticle *pp = activeParticle[linkNo];
    _psParticle *next;
    _psParticle *head, *zWriteFirst, *xluFirst, *zWriteLast, *xluLast;
    int bucketIndex, order;

    if (!sortDirty[linkNo]) {
        if (pp == NULL) {
            *zWriteHead = NULL;
            *xluHead = NULL;
            return NULL;
        }
        if (pp->flags & PS_FLAG_Z_WRITE)
            *zWriteHead = pp;
        else
            *zWriteHead = NULL;
        *xluHead = activeParticleXLU[linkNo];
        return pp;
    }
    sortDirty[linkNo] = FALSE;
    if (pp == NULL) {
        activeParticleXLU[linkNo] = NULL;
        *zWriteHead = NULL;
        *xluHead = NULL;
        return NULL;
    }

    /* Append runs with the same bucket key without changing their order. */
    memset(bucket, 0, sizeof(bucket));
    bucketIndex = PS_SORT_BUCKET(pp->flags);
    bucket[bucketIndex].head = pp;
    for (next = pp->next; next != NULL; next = next->next) {
        if ((pp->flags ^ next->flags) & (PS_SORT_ORDER_MASK | PS_FLAG_Z_WRITE)) {
            bucket[bucketIndex].tail = pp;
            bucketIndex = PS_SORT_BUCKET(next->flags);
            if (bucket[bucketIndex].head == NULL)
                bucket[bucketIndex].head = next;
            else
                bucket[bucketIndex].tail->next = next;
        }
        pp = next;
    }
    bucket[bucketIndex].tail = pp;

    zWriteLast = NULL;
    zWriteFirst = NULL;
    xluLast = NULL;
    xluFirst = NULL;
    for (order = 0; order < PS_SORT_ORDER_COUNT; order++) {
        if (bucket[order].head != NULL) {
            if (zWriteFirst == NULL)
                zWriteFirst = bucket[order].head;
            else
                zWriteLast->next = bucket[order].head;
            zWriteLast = bucket[order].tail;
        }
    }
    for (order = PS_SORT_ORDER_COUNT; order < 2 * PS_SORT_ORDER_COUNT; order++) {
        if (bucket[order].head != NULL) {
            if (xluFirst == NULL)
                xluFirst = bucket[order].head;
            else
                xluLast->next = bucket[order].head;
            xluLast = bucket[order].tail;
        }
    }

    head = NULL;
    if (zWriteLast != NULL) {
        head = zWriteFirst;
        zWriteLast->next = xluFirst;
    }
    if (xluLast != NULL) {
        if (head == NULL)
            head = xluFirst;
        xluLast->next = NULL;
    }
    activeParticle[linkNo] = head;
    activeParticleXLU[linkNo] = xluFirst;
    *zWriteHead = zWriteFirst;
    *xluHead = xluFirst;
    return head;
}
