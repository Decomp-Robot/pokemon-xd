#ifndef HSD_SHADOW_H
#define HSD_SHADOW_H

#include <hsd/objalloc.h>

#ifdef __cplusplus
extern "C" {
#endif

void HSD_ShadowInitAllocData(void);
HSD_ObjAllocData *HSD_ShadowGetAllocData(void);

#ifdef __cplusplus
}
#endif

#endif
