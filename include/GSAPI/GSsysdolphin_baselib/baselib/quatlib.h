#ifndef INCLUDE_GSAPI_GSSYSDOLPHIN_BASELIB_BASELIB_QUATLIB_H
#define INCLUDE_GSAPI_GSSYSDOLPHIN_BASELIB_BASELIB_QUATLIB_H

#include <GSvec.h>
#include <dolphin/mtx.h>

#ifdef __cplusplus
extern "C" {
#endif

int QuatSlerp(Quaternion *first, Quaternion *second, Quaternion *out, f32 blend);
int EulerToQuat(const GSvec *rotation, f32 *quaternion);

#ifdef __cplusplus
}
#endif

#endif
