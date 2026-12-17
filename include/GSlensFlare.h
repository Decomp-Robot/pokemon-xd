#ifndef GS_LENS_FLARE_H
#define GS_LENS_FLARE_H

#include <bool.h>
#include <types.h>
#include <GSvec.h>

#ifdef __cplusplus
extern "C" {
#endif

void GSlensFlareInit(void);
u32 GSlensFlareLoad(void *data);
void GSlensFlareFree(u32 handle);
void GSlensFlareSetVisible(u32 handle, bool visible);
void GSlensFlareSetSunPosition(u32 handle, GSvec *position);

#ifdef __cplusplus
}
#endif

#endif
