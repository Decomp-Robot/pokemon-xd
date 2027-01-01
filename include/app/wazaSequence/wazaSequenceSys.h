#ifndef WAZA_SEQUENCE_SYS_H
#define WAZA_SEQUENCE_SYS_H

#include <sequence.h>

struct _GSmodel;

enum CameraShakeModelIndex {
    CAMERA_SHAKE_MODEL_X_LOW,
    CAMERA_SHAKE_MODEL_X_MEDIUM,
    CAMERA_SHAKE_MODEL_X_HIGH,
    CAMERA_SHAKE_MODEL_Y_LOW,
    CAMERA_SHAKE_MODEL_Y_MEDIUM,
    CAMERA_SHAKE_MODEL_Y_HIGH,
    CAMERA_SHAKE_MODEL_Z_LOW,
    CAMERA_SHAKE_MODEL_Z_MEDIUM,
    CAMERA_SHAKE_MODEL_Z_HIGH,
    CAMERA_SHAKE_MODEL_COUNT
};

#ifdef __cplusplus
class WazaSequence;
class ModelSequence;

extern "C" {
#endif
void wazaSequenceSysFreeAllWaza(void);
unsigned long wazaSequenceSysGetResID(void);
void wazaSequenceSysEnableLayerChange(void);
extern struct _GSmodel *gCameraShakeModels[CAMERA_SHAKE_MODEL_COUNT];
extern struct _GSmodel *gCameraShakeModel;
#ifdef __cplusplus
}

extern WazaSequence *g_LastStartedWaza;
extern bool wazaLayerChangeEnabled;

f32 wazaSequenceSysNullGetWazaTime(WazaSequence *waza, u8 type);
f32 wazaSequenceSysGetWazaTime(ModelSequence *sequence, WazaSequence *waza, u8 type);
void wazaSequenceSysApplyStop(void);
void wazaSequenceSysFreeWazaResource(WazaSequence *waza);
void wazaSequenceSysResetAnimationExcept(ModelSequence *keep);
void *wazaSequenceSysLoadResource(unsigned long group, unsigned long resourceID);
struct GSlight;
GSlight *wazaSequenceSysGetModelShadowLight(void);
u32 wazaSequenceSysGetModelShadowCount(void);
struct _GSmodel **wazaSequenceSysGetModelShadowList(void);
#endif

#endif
