#ifndef HSD_COBJ_ANIM_H
#define HSD_COBJ_ANIM_H

#include <types.h>
#include <hsd/aobj.h>
#include <hsd/wobj.h>

enum HSD_CObjAnimChannel {
    HSD_A_C_EYE_X = 1,
    HSD_A_C_EYE_Y,
    HSD_A_C_EYE_Z,
    HSD_A_C_INTEREST_X = 5,
    HSD_A_C_INTEREST_Y,
    HSD_A_C_INTEREST_Z,
    HSD_A_C_ROLL = 9,
    HSD_A_C_FOV,
    HSD_A_C_NEAR,
    HSD_A_C_FAR
};

struct _HSD_CameraAnim {
    _HSD_AObjDesc *aobjdesc;
    _HSD_WObjAnim *eyepos_anim;
    _HSD_WObjAnim *interest_anim;
};

#endif
