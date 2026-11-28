#ifndef INCLUDE_APP_TABLERES_TABLERESBIOS_H
#define INCLUDE_APP_TABLERES_TABLERESBIOS_H

#include <types.h>

#ifdef __cplusplus
extern "C" {
#endif

void* tableResBiosGetResPtr(u32 index);
u32 tableResBiosGetCommonScriptIndex(void);

#ifdef __cplusplus
}
#endif

#endif
