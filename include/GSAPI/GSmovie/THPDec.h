#ifndef THP_DEC_H
#define THP_DEC_H

#include <dolphin/types.h>

#ifdef __cplusplus
extern "C" {
#endif

BOOL THPInit(void);
s32 THPVideoDecode(void *src, void *yBuffer, void *uBuffer, void *vBuffer, void *workBuffer);

#ifdef __cplusplus
}
#endif

#endif
