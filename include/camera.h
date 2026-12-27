#ifndef CAMERA_H
#define CAMERA_H

#include <types.h>
#include <bool.h>
#include <app/camera/CameraType.h>

struct GSvec;

#ifdef __cplusplus
extern "C" {
#endif
u8 cameraWaitSyncAnime(u8 wait);

u8 cameraSetType(u8 type);
u8 cameraGetType(void);
void cameraResetFloor(void);
u8 battleCameraIsSimple(void);
void battleCameraStop(void);
void battleCameraStartRandom(s32 mode);
void battleCameraStartWaza(struct WazaSequence *waza);
void cameraGetPosition(struct GSvec *position);
void cameraSetPosition(struct GSvec *position);
void cameraGetRotation(struct GSvec *rotation);
void cameraSetRotation(struct GSvec *rotation);
void cameraGetTargetPos(struct GSvec *target);
void cameraSetTargetPos(struct GSvec *target);
void cameraGetTargetOfs(struct GSvec *offset);
void cameraSetTargetOfs(struct GSvec *offset);
void cameraSetFov(f32 fov);
void cameraPlayAnime(u32 groupID, u32 resourceID, f32 frame, bool loop);

#ifdef __cplusplus
}
#endif

#endif
