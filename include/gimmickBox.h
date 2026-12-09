#ifndef GIMMICK_BOX_H
#define GIMMICK_BOX_H

#include <types.h>

struct tagPeopleWork;
struct GSvec;
struct _GSmodel;

enum GimmickBoxObjectID {
    GIMMICK_BOX_OBJ_ID_PUSH_BOX = 295961600,
    GIMMICK_BOX_OBJ_ID_PUSH_BOX_SECONDARY = 523764736
};

extern "C" {
int gimmickBoxPop();
u8 gimmickBoxIsBox(tagPeopleWork* work);
void gimmickBoxDrawString(s32 x, s32 y, const char* str);
void gimmickBoxDrawInt(s32 x, s32 y, s32 value);
void gimmickBoxDrawFloat(s32 x, s32 y, f32 value);
void gimmickBoxPushBox(tagPeopleWork* work);
f32 gimmickBoxGetFrameCount(tagPeopleWork* work, u32 animIndex);
f32 GSvecDistance(GSvec* a, GSvec* b);
u8 gimmickBoxOnBox(tagPeopleWork* work, GSvec* pos, GSvec* newPos);
u8 gimmickBoxSetKenShadowOnBoxIfOnBoxFloor(tagPeopleWork* ken, _GSmodel** receiveList, s32* receiveNum);
u8 gimmickBoxGetMotion(int* motion, u8* loop);
u8 gimmickBoxIsGimmickMoving();
f32 gimmickBoxGetBoxHeight();
void gimmickBoxFloorInit();
u8 gimmickBoxFixDistanceForPushBox(f32 dx, f32 dz, f32* reach, tagPeopleWork* work);
void gimmickSetMotion(s32 groupId, s32 peopleId, s32 motion, s32 frame, u8 loop);
}

#endif
