#ifndef HSD_DISPLAYFUNC_H
#define HSD_DISPLAYFUNC_H

#include <hsd/jobj.h>

#ifdef __cplusplus
extern "C" {
#endif

void _HSD_DispForgetMemory(void);
void HSD_JObjDisp(_HSD_JObj *jobj, MtxPtr viewMtx, HSD_TrspMask trspmask,
                  u32 renderMode);
void HSD_JObjDispSub(_HSD_JObj *jobj, MtxPtr mtx, MtxPtr positionMtx,
                     HSD_TrspMask trspmask, u32 renderMode);

#ifdef __cplusplus
}
#endif

#endif
