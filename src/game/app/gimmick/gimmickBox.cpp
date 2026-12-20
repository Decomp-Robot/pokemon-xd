#include <types.h>
#include <GSvec.h>
#include <GSmsg.h>
#include <GSlog.h>
#include <GScolsys2.h>
#include <GSmodel.h>
#include <GSinput.h>
#include <GSthread.h>
#include <sound.h>
#include <time.h>
#include <dbgMenu.h>
#include <people.h>
#include <peopleInfoBios.h>
#include <peopleCollision.h>
#include <peopleWalkList.h>
#include <peopleTalk.h>
#include <heroMove.h>
#include <app/camera/camera.h>
#include <app/camera/CameraType.h>
#include <dolphin/pad.h>
#include <GSgfxVideo.h>
#include <gimmickBox.h>
#include <cmath.h>
#include <stdio.h>

enum M_STICK_DIRECTION {
    M_STICK_DIRECTION_NONE = 0,
    M_STICK_DIRECTION_LEFT = 1,
    M_STICK_DIRECTION_RIGHT = 2,
    M_STICK_DIRECTION_BACK = 3,
    M_STICK_DIRECTION_FRONT = 4
};

enum GimmickBoxAnimation {
    GIMMICK_BOX_ANIM_PUSH_START = 31,
    GIMMICK_BOX_ANIM_PUSH,
    GIMMICK_BOX_ANIM_PUSH_END,
    GIMMICK_BOX_ANIM_JUMP
};

enum GimmickBoxFloorState {
    GIMMICK_BOX_FLOOR_NONE = 0,
    GIMMICK_BOX_FLOOR_PUSH = 1,
    GIMMICK_BOX_FLOOR_SECONDARY = 2
};

enum GimmickBoxEdgeFlag {
    GIMMICK_BOX_EDGE_NEG_Z = 0x01,
    GIMMICK_BOX_EDGE_POS_Z = 0x02,
    GIMMICK_BOX_EDGE_NEG_X = 0x04,
    GIMMICK_BOX_EDGE_POS_X = 0x08,
    GIMMICK_BOX_EDGE_NEG_X_NEG_Z = 0x10,
    GIMMICK_BOX_EDGE_POS_X_NEG_Z = 0x20,
    GIMMICK_BOX_EDGE_NEG_X_POS_Z = 0x40,
    GIMMICK_BOX_EDGE_POS_X_POS_Z = 0x80,
    GIMMICK_BOX_EDGE_ALL = 0xFF
};

static const u32 GIMMICK_BOX_HERO_ID = 100;
static const u32 GIMMICK_BOX_PUSH_FLAG = 0x100000;
static const s32 GIMMICK_BOX_PUSH_SOUND = 1378;
static const f64 GIMMICK_BOX_PI = 3.141592653589793;
static const f32 GIMMICK_BOX_FULL_TURN = (f32)(2.0 * GIMMICK_BOX_PI);
static const f64 GIMMICK_BOX_OCTANT_ANGLE = GIMMICK_BOX_PI / 4.0;
static const f64 GIMMICK_BOX_HALF_OCTANT_ANGLE = GIMMICK_BOX_OCTANT_ANGLE / 2.0;
static const f32 GIMMICK_BOX_BACK_DIAGONAL_ANGLE = (f32)(3.0 * GIMMICK_BOX_OCTANT_ANGLE);
static const f32 GIMMICK_BOX_EPSILON = 0.00001f;
static const f32 GIMMICK_BOX_HEIGHT = 10.0f;
static const f32 GIMMICK_BOX_PUSH_ALIGN_STEP = 0.5f;
static const f32 GIMMICK_BOX_TURN_SPEED = 0.1f;
static const f32 GIMMICK_BOX_PUSH_YAW_TOLERANCE = 0.1f;
static const f32 GIMMICK_BOX_JUMP_CLEARANCE = 6.0f;
static const f32 GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE = 3.0f;
static const f32 GIMMICK_BOX_JUMP_SEARCH_LIMIT_DEG = 90.0f;
static const f32 GIMMICK_BOX_DEG_TO_RAD = (f32)(GIMMICK_BOX_PI / 180.0);
static const f32 GIMMICK_BOX_CORNER_PROBE_HALF_EXTENT = 4.0f;
static const f32 GIMMICK_BOX_SHADOW_RECEIVER_RANGE = 20.0f;
static const s32 GIMMICK_BOX_DEBUG_CELL_SIZE = 13;
static const s32 GIMMICK_BOX_DEBUG_MARGIN = 20;
static const f32 GIMMICK_BOX_ANIM_FRAME_RATE = 30.0f;
static const s32 GIMMICK_BOX_SHADOW_RECEIVER_CAPACITY = 7;
static const s32 GIMMICK_BOX_LEFT_STICK_MAX = 56;
static const s32 GIMMICK_BOX_RIGHT_STICK_RANGE = 44;
static const s32 GIMMICK_BOX_RIGHT_STICK_DEAD_ZONE = 16;
static const f32 GIMMICK_BOX_DIAGONAL_FACTOR = 0.701f;
static const f32 GIMMICK_BOX_STICK_RANGE = 28.0f;

struct GimmickBoxPushData {
    GimmickBoxPushData() {
        mActive = 0;
        mPushStartFrame = 10.0f;
        mPushEndFrame = 10.0f;
        mJumpFrameCount = 20.0f;
        mWalkFrameCount = 16.0f;
        mPeopleRadius = 4.0f;
        mBoxRadius = 7.5f;
        mBoxRadiusDouble = 2.0f * mBoxRadius;
        mBoxRadiusOffset = 4.0f + mBoxRadius;
        mPeopleNum = 64;
        mJumpAngle = 0.0f;
    }

    u8                   mActive;
    u8                   mPadding[7];
    GSvec                mPos;
    GSvec                mKenPos;
    GSvec                mKenRot;
    f32                  mPushStartMotionFrame;
    f32                  mPushMotionFrame;
    f32                  mPushEndMotionFrame;
    f32                  mJumpFrame;
    f32                  mWalkMotionFrame;
    tagPeopleWork*       mWork;
    tagPeopleInfoBios*   mBios;
    tagPeopleWork*       mPushWork;
    M_STICK_DIRECTION    mDirection;
    GSvec                mTargetPos;
    f32                  mMoveDistance;
    f32                  mPushStartFrame;
    f32                  mPushEndFrame;
    f32                  mJumpFrameCount;
    f32                  mWalkFrameCount;
    f32                  mJumpY[50];
    f32                  mPeopleRadius;
    f32                  mBoxRadius;
    f32                  mBoxRadiusDouble;
    f32                  mBoxRadiusOffset;
    s32                  mPeopleNum;
    u8                   mPushing;
    u8                   mWalking;
    u8                   mPushStarting;
    u8                   mJumping;
    GimmickBoxFloorState mFloorState;
    f32                  mJumpBaseY;
    f32                  mJumpAngle;
};

GimmickBoxPushData pd;

f32 m_radius_fix = 1.0f;
f32 m_radius_fix2 = 1.0f;

static u8 pushSePlayed;

void _gimmickBoxSetBoxDirection(f32 dx, f32 dz);
void _gimmickBoxGetDirection(M_STICK_DIRECTION direction, f32* x, f32* z, f32* angle);
M_STICK_DIRECTION _gimmickBoxCheckStickDirection();
u8 _gimmickBoxCanBoxMove(GSvec* from, GSvec* to);
f32 _gimmickBoxGetFixDistanceBoxAndPeople(f32 dx, f32 dz);
u8 _gimmickBoxAllowAcrossPrevention(s32 limit);
void _gimmickBoxReadyAndMoveBox(tagPeopleWork* work);
void _gimmickBoxJump();
u8 _gimmickBoxWalkMotion();
void _gimmickBoxRotateToAngle(f32 targetYaw, f32 speed);
u8 _gimmickBoxTranslateKenToBoxPushPosition();
u8 _gimmickBoxPushStartMotion();
u8 _gimmickBoxPushEndMotion();
u8 _gimmickBoxJumpMotion();
u8 _gimmickBoxIsOnBoxPos(GSvec* pos);
u8 _gimmickBoxIsJumpOK(GSvec* pos);
u8 _gimmickBoxCanJump(f32 angle, u8* edgeFlags);
void _gimmickBoxSetJumpPosYs();
s32 _gimmickBoxGetPeopleNum();
u8 _gimmickBoxInit();
f32 adjust2PI(f32 angle);
f32 adjustNear8(f32 angle);
void _gimmickBoxPushBoxComplete();
u8 _gimmickBoxRoatateKenToBoxPushRotationReady();
u8 _gimmickBoxRoatateKenToBoxPushRotation();
void _gimmickBoxSetBoxAndKenToPushPosition(tagPeopleWork* work, f32 x, f32 z);
void _gimmickBoxMoveBox(tagPeopleWork* work);

int gimmickBoxPop() {
    gimmickBoxFloorInit();
    return 1;
}

u8 gimmickBoxIsBox(tagPeopleWork* work) {
    if (!gimmickBoxIsPushBoxFloor()) {
        return 0;
    }
    if (work == NULL) {
        return 0;
    }
    if (work->state.infoId == GIMMICK_BOX_OBJ_ID_PUSH_BOX) {
        return 1;
    }
    return 0;
}

void _gimmickBoxSetJumpPosYs() {
    f32 t;
    f32 y;
    f32 base = GIMMICK_BOX_HEIGHT / 3.0f;
    for (s32 i = 0; i < pd.mJumpFrameCount; i++) {
        if (i <= 3) {
            pd.mJumpY[i] = GIMMICK_BOX_HEIGHT;
        } else if (i <= 12) {
            s32 num = 9;
            s32 ofs = i - 3;
            t = -0.5f + 1.5f * ofs / (num - 1);
            y = (GIMMICK_BOX_HEIGHT + base) - GIMMICK_BOX_HEIGHT * (t * t) / 0.75f;
            pd.mJumpY[i] = y;
        } else {
            t = 25.0f / 22.0f;
            y = (GIMMICK_BOX_HEIGHT + base) - GIMMICK_BOX_HEIGHT * (t * t) / 0.75f;
            pd.mJumpY[i] = y;
        }
    }
}

void gimmickBoxDrawString(s32 x, s32 y, const char* str) {
    GSprint(dbgMenuGetLayerID(), x * GIMMICK_BOX_DEBUG_CELL_SIZE + GIMMICK_BOX_DEBUG_MARGIN,
            y * GIMMICK_BOX_DEBUG_CELL_SIZE + GIMMICK_BOX_DEBUG_MARGIN, -1, str);
}

void gimmickBoxDrawInt(s32 x, s32 y, s32 value) {
    char buf[1024];
    sprintf(buf, "%d", value);
    GSprint(dbgMenuGetLayerID(), x * GIMMICK_BOX_DEBUG_CELL_SIZE + GIMMICK_BOX_DEBUG_MARGIN,
            y * GIMMICK_BOX_DEBUG_CELL_SIZE + GIMMICK_BOX_DEBUG_MARGIN, -1, buf);
}

void gimmickBoxDrawFloat(s32 x, s32 y, f32 value) {
    char buf[1024];
    sprintf(buf, "%f", value);
    GSprint(dbgMenuGetLayerID(), x * GIMMICK_BOX_DEBUG_CELL_SIZE + GIMMICK_BOX_DEBUG_MARGIN,
            y * GIMMICK_BOX_DEBUG_CELL_SIZE + GIMMICK_BOX_DEBUG_MARGIN, -1, buf);
}

u8 gimmickBoxIsPushBoxFloor() {
    if (pd.mFloorState == GIMMICK_BOX_FLOOR_PUSH) {
        return 1;
    }
    return 0;
}

u8 _gimmickBoxBoxMoveStart(tagPeopleWork* work, f32 dx, f32 dz) {
    f32 x;
    f32 z;

    peopleBiosGetPos(work, &pd.mPos);
    _gimmickBoxSetBoxDirection(dx, dz);
    _gimmickBoxGetDirection(pd.mDirection, &x, &z, NULL);
    pd.mTargetPos.x = pd.mPos.x + x * pd.mBoxRadiusDouble;
    pd.mTargetPos.z = pd.mPos.z + z * pd.mBoxRadiusDouble;
    pd.mMoveDistance = 0.0f;
    if (pd.mDirection == _gimmickBoxCheckStickDirection() && _gimmickBoxCanBoxMove(&pd.mPos, &pd.mTargetPos)) {
        pd.mPushWork = work;
        return 1;
    }
    return 0;
}

u8 gimmickBoxFixDistanceForPushBox(f32 dx, f32 dz, f32* reach, tagPeopleWork* work) {
    f32 absX;
    f32 absZ;
    bool touching;

    if (work->state.infoId != GIMMICK_BOX_OBJ_ID_PUSH_BOX) {
        return 0;
    }

    absX = std::fabsf(dx);
    absZ = std::fabsf(dz);
    if (absX > pd.mBoxRadius && absZ > pd.mBoxRadius) {
        *reach = _gimmickBoxGetFixDistanceBoxAndPeople(dx, dz);
        return _gimmickBoxAllowAcrossPrevention(3);
    }

    touching = false;
    if (absX < absZ) {
        *reach = std::sqrtf(*reach * *reach + dx * dx);
        if (absZ < pd.mBoxRadius + pd.mPeopleRadius) {
            touching = true;
        }
    } else {
        *reach = std::sqrtf(*reach * *reach + dz * dz);
        if (absX < pd.mBoxRadius + pd.mPeopleRadius) {
            touching = true;
        }
    }

    if (pd.mKenPos.y <= 2.0f && pd.mPushWork == NULL) {
        if (*reach > std::sqrtf(dx * dx + dz * dz)) {
            _gimmickBoxBoxMoveStart(work, dx, dz);
        }
    }
    return 1;
}

void gimmickBoxPushBox(tagPeopleWork* work) {
    if (pd.mFloorState == GIMMICK_BOX_FLOOR_PUSH && work == pd.mWork) {
        peopleBiosGetPos(pd.mWork, &pd.mKenPos);
        if (pd.mPushWork != NULL) {
            for (s32 i = 0; i < pd.mPeopleNum; i++) {
                tagPeopleWork* people = peopleBiosGetWorkPtr(i);
                if (people == NULL) {
                    break;
                }
                if (peopleBiosCheckFlag(people, GIMMICK_BOX_PUSH_FLAG) && people == pd.mPushWork) {
                    _gimmickBoxReadyAndMoveBox(people);
                    break;
                }
            }
        }
        _gimmickBoxJump();
    }
}

u8 _gimmickBoxTranslateKenToBoxPushPosition() {
    f32 x;
    f32 z;
    u8 arrived;

    _gimmickBoxGetDirection(pd.mDirection, &x, &z, NULL);
    arrived = 0;
    if (0.0f == x) {
        if (pd.mKenPos.x < pd.mPos.x - GIMMICK_BOX_PUSH_ALIGN_STEP) {
            pd.mKenPos.x += GIMMICK_BOX_PUSH_ALIGN_STEP;
        } else if (pd.mKenPos.x > GIMMICK_BOX_PUSH_ALIGN_STEP + pd.mPos.x) {
            pd.mKenPos.x -= GIMMICK_BOX_PUSH_ALIGN_STEP;
        } else {
            pd.mKenPos.x = pd.mPos.x;
            arrived = 1;
        }
        pd.mKenPos.z = pd.mPos.z - z * pd.mBoxRadiusOffset;
    } else {
        if (pd.mKenPos.z < pd.mPos.z - GIMMICK_BOX_PUSH_ALIGN_STEP) {
            pd.mKenPos.z += GIMMICK_BOX_PUSH_ALIGN_STEP;
        } else if (pd.mKenPos.z > GIMMICK_BOX_PUSH_ALIGN_STEP + pd.mPos.z) {
            pd.mKenPos.z -= GIMMICK_BOX_PUSH_ALIGN_STEP;
        } else {
            pd.mKenPos.z = pd.mPos.z;
            arrived = 1;
        }
        pd.mKenPos.x = pd.mPos.x - x * pd.mBoxRadiusOffset;
    }
    pd.mWalking = 1;
    pd.mPushing = 0;
    pd.mKenPos.y = GScolsys2HumanGetWalkHighest(&pd.mKenPos);
    peopleBiosSetPos(pd.mWork, &pd.mKenPos);
    if (!arrived) {
        _gimmickBoxWalkMotion();
    }
    return arrived;
}

u8 _gimmickBoxRoatateKenToBoxPushRotationReady() {
    switch (pd.mDirection) {
    case M_STICK_DIRECTION_BACK:
        if (pd.mKenPos.x < pd.mPos.x - GIMMICK_BOX_PUSH_ALIGN_STEP) {
            _gimmickBoxRotateToAngle((f32)(GIMMICK_BOX_PI / 2.0), GIMMICK_BOX_TURN_SPEED);
        } else if (pd.mKenPos.x > GIMMICK_BOX_PUSH_ALIGN_STEP + pd.mPos.x) {
            _gimmickBoxRotateToAngle((f32)(-GIMMICK_BOX_PI / 2.0), GIMMICK_BOX_TURN_SPEED);
        } else {
            pd.mWalkMotionFrame = GSmodelGetAnimFrame(peopleBiosGetModelPtr(pd.mWork));
        }
        break;
    case M_STICK_DIRECTION_FRONT:
        if (pd.mKenPos.x < pd.mPos.x - GIMMICK_BOX_PUSH_ALIGN_STEP) {
            _gimmickBoxRotateToAngle((f32)(GIMMICK_BOX_PI / 2.0), GIMMICK_BOX_TURN_SPEED);
        } else if (pd.mKenPos.x > GIMMICK_BOX_PUSH_ALIGN_STEP + pd.mPos.x) {
            _gimmickBoxRotateToAngle((f32)(-GIMMICK_BOX_PI / 2.0), GIMMICK_BOX_TURN_SPEED);
        } else {
            pd.mWalkMotionFrame = GSmodelGetAnimFrame(peopleBiosGetModelPtr(pd.mWork));
        }
        break;
    case M_STICK_DIRECTION_LEFT:
        if (pd.mKenPos.z < pd.mPos.z - GIMMICK_BOX_PUSH_ALIGN_STEP) {
            _gimmickBoxRotateToAngle(0.0f, GIMMICK_BOX_TURN_SPEED);
        } else if (pd.mKenPos.z > GIMMICK_BOX_PUSH_ALIGN_STEP + pd.mPos.z) {
            _gimmickBoxRotateToAngle((f32)GIMMICK_BOX_PI, GIMMICK_BOX_TURN_SPEED);
        } else {
            pd.mWalkMotionFrame = GSmodelGetAnimFrame(peopleBiosGetModelPtr(pd.mWork));
        }
        break;
    case M_STICK_DIRECTION_RIGHT:
        if (pd.mKenPos.z < pd.mPos.z - GIMMICK_BOX_PUSH_ALIGN_STEP) {
            _gimmickBoxRotateToAngle(0.0f, GIMMICK_BOX_TURN_SPEED);
        } else if (pd.mKenPos.z > GIMMICK_BOX_PUSH_ALIGN_STEP + pd.mPos.z) {
            _gimmickBoxRotateToAngle((f32)GIMMICK_BOX_PI, GIMMICK_BOX_TURN_SPEED);
        } else {
            pd.mWalkMotionFrame = GSmodelGetAnimFrame(peopleBiosGetModelPtr(pd.mWork));
        }
        break;
    }
    return 1;
}

static u8 _gimmickBoxRoatateKenToBoxJumpRotation() {
    f32 targetAngle;
    _gimmickBoxGetDirection(pd.mDirection, NULL, NULL, &targetAngle);
    peopleBiosGetRot(pd.mWork, &pd.mKenRot);
    f32 angleDiff = pd.mKenRot.y - targetAngle;
    if (angleDiff <= GIMMICK_BOX_EPSILON && angleDiff >= -GIMMICK_BOX_EPSILON) {
        pd.mKenRot.y = targetAngle;
        peopleSetRot(PEOPLE_GROUP_GLOBAL, GIMMICK_BOX_HERO_ID, &pd.mKenRot);
        return 1;
    }
    peopleRotateToAngle(PEOPLE_GROUP_GLOBAL, GIMMICK_BOX_HERO_ID, targetAngle, GIMMICK_BOX_TURN_SPEED);
    return 0;
}

u8 _gimmickBoxRoatateKenToBoxPushRotation() {
    f32 angle;

    _gimmickBoxGetDirection(pd.mDirection, NULL, NULL, &angle);
    _gimmickBoxRotateToAngle(angle, GIMMICK_BOX_TURN_SPEED);
    if (std::fabsf(pd.mWork->state.yaw - angle) < GIMMICK_BOX_PUSH_YAW_TOLERANCE) {
        peopleGetRot(PEOPLE_GROUP_GLOBAL, GIMMICK_BOX_HERO_ID, &pd.mKenRot);
        pd.mKenRot.y = angle;
        peopleSetRot(PEOPLE_GROUP_GLOBAL, GIMMICK_BOX_HERO_ID, &pd.mKenRot);
        return 1;
    }
    return 0;
}

void _gimmickBoxPushBoxComplete() {
    pd.mPushWork = NULL;
    pd.mWalking = 0;
    pd.mPushStarting = 0;
    pd.mPushing = 0;
    pd.mPushStartMotionFrame = 0.0f;
    pd.mPushMotionFrame = 0.0f;
    pd.mPushEndMotionFrame = 0.0f;
    pd.mWalkMotionFrame = 0.0f;
    pushSePlayed = 0;
    peopleSetMotionType(pd.mWork, PEOPLE_MOTION_WAIT);
}

void _gimmickBoxSetBoxAndKenToPushPosition(tagPeopleWork* work, f32 x, f32 z) {
    pd.mKenPos.x = pd.mPos.x - x * pd.mBoxRadiusOffset;
    pd.mKenPos.z = pd.mPos.z - z * pd.mBoxRadiusOffset;
    pd.mKenPos.y = GScolsys2HumanGetWalkHighest(&pd.mKenPos);
    peopleBiosSetPos(work, &pd.mPos);
    peopleBiosSetPos(pd.mWork, &pd.mKenPos);
}

void _gimmickBoxMoveBox(tagPeopleWork* work) {
    f32 x;
    f32 z;
    f32 step;

    _gimmickBoxGetDirection(pd.mDirection, &x, &z, NULL);
    step = GIMMICK_BOX_ANIM_FRAME_RATE * timeGetLastFrameTime() / GSgfxVideoGetVsyncRate();
    pd.mPos.x += step * (0.25f * x);
    pd.mPos.z += step * (0.25f * z);
    pd.mMoveDistance += 0.25f * step;
    if (!pushSePlayed) {
        soundOpenPlay(GIMMICK_BOX_PUSH_SOUND, 0, 100);
        pushSePlayed = 1;
    }
    if (pd.mMoveDistance >= pd.mBoxRadiusDouble) {
        pd.mPos.x = pd.mTargetPos.x;
        pd.mPos.z = pd.mTargetPos.z;
        peopleBiosSetPos(work, &pd.mPos);
        if (_gimmickBoxPushEndMotion()) {
            _gimmickBoxPushBoxComplete();
        }
    } else {
        gimmickSetMotion(PEOPLE_GROUP_GLOBAL, GIMMICK_BOX_HERO_ID, GIMMICK_BOX_ANIM_PUSH, pd.mPushMotionFrame, 1);
        pd.mPushMotionFrame += GIMMICK_BOX_ANIM_FRAME_RATE * timeGetLastFrameTime() / GSgfxVideoGetVsyncRate();
        pd.mWalking = 0;
        pd.mPushing = 1;
    }
    _gimmickBoxSetBoxAndKenToPushPosition(work, x, z);
}

void _gimmickBoxReadyAndMoveBox(tagPeopleWork* work) {
    if (work->model == NULL) {
        return;
    }
    peopleBiosGetPos(pd.mWork, &pd.mKenPos);
    peopleBiosGetPos(work, &pd.mPos);
    if (_gimmickBoxRoatateKenToBoxPushRotationReady()) {
        if (_gimmickBoxTranslateKenToBoxPushPosition() && _gimmickBoxRoatateKenToBoxPushRotation() && _gimmickBoxPushStartMotion()) {
            _gimmickBoxMoveBox(work);
        }
        GSthreadSwitch();
    }
}

u8 _gimmickBoxWalkMotion() {
    peopleSetMotion(PEOPLE_GROUP_GLOBAL, GIMMICK_BOX_HERO_ID, PEOPLE_ANIM_WALK, pd.mWalkMotionFrame, 1);
    pd.mWalkMotionFrame += GIMMICK_BOX_ANIM_FRAME_RATE * timeGetLastFrameTime() / GSgfxVideoGetVsyncRate();
    return 0;
}

u8 _gimmickBoxPushStartMotion() {
    if (pd.mPushStartMotionFrame < pd.mPushStartFrame) {
        gimmickSetMotion(PEOPLE_GROUP_GLOBAL, GIMMICK_BOX_HERO_ID, GIMMICK_BOX_ANIM_PUSH_START, pd.mPushStartMotionFrame, 0);
        pd.mPushStartMotionFrame += GIMMICK_BOX_ANIM_FRAME_RATE * timeGetLastFrameTime() / GSgfxVideoGetVsyncRate();
        return 0;
    }
    return 1;
}

u8 _gimmickBoxPushEndMotion() {
    if (pd.mPushEndMotionFrame < pd.mPushEndFrame) {
        gimmickSetMotion(PEOPLE_GROUP_GLOBAL, GIMMICK_BOX_HERO_ID, GIMMICK_BOX_ANIM_PUSH_END, pd.mPushEndMotionFrame, 0);
        pd.mPushEndMotionFrame += GIMMICK_BOX_ANIM_FRAME_RATE * timeGetLastFrameTime() / GSgfxVideoGetVsyncRate();
        return 0;
    }
    return 1;
}

void _gimmickBoxGetDirection(M_STICK_DIRECTION direction, f32* x, f32* z, f32* angle) {
    f32 dirX = 0.0f;
    f32 dirZ = 0.0f;
    f32 dirAngle = 0.0f;

    switch (direction) {
    case M_STICK_DIRECTION_BACK:
        dirZ = -1.0f;
        dirAngle = (f32)GIMMICK_BOX_PI;
        break;
    case M_STICK_DIRECTION_FRONT:
        dirZ = 1.0f;
        dirAngle = 0.0f;
        break;
    case M_STICK_DIRECTION_RIGHT:
        dirX = 1.0f;
        dirAngle = (f32)(GIMMICK_BOX_PI / 2.0);
        break;
    case M_STICK_DIRECTION_LEFT:
        dirX = -1.0f;
        dirAngle = (f32)(-GIMMICK_BOX_PI / 2.0);
        break;
    }

    if (x) {
        *x = dirX;
    }
    if (z) {
        *z = dirZ;
    }
    if (angle) {
        *angle = dirAngle;
    }
}

static f32 adjustPiToPi(f32 angle) {
    angle = std::fmodf(GIMMICK_BOX_FULL_TURN + angle, GIMMICK_BOX_FULL_TURN);
    if (angle > (f32)GIMMICK_BOX_PI) {
        angle -= GIMMICK_BOX_FULL_TURN;
    }
    return angle;
}

static M_STICK_DIRECTION _gimmickBoxGetDirectionByAngle(f32 angle) {
    angle = adjustPiToPi(angle);
    const f32 absAngle = std::fabsf(angle);
    M_STICK_DIRECTION direction = M_STICK_DIRECTION_NONE;
    if (absAngle <= (f32)GIMMICK_BOX_OCTANT_ANGLE) {
        direction = M_STICK_DIRECTION_FRONT;
    } else if (angle > 0.0f && angle <= GIMMICK_BOX_BACK_DIAGONAL_ANGLE) {
        direction = M_STICK_DIRECTION_RIGHT;
    } else if (angle < 0.0f && -angle <= GIMMICK_BOX_BACK_DIAGONAL_ANGLE) {
        direction = M_STICK_DIRECTION_LEFT;
    } else if (absAngle >= GIMMICK_BOX_BACK_DIAGONAL_ANGLE) {
        direction = M_STICK_DIRECTION_BACK;
    }
    return direction;
}

u8 _gimmickBoxCanBoxMove(GSvec* from, GSvec* to) {
    if ((u8)GScolsys2HitNpcCollision(from, to, pd.mBoxRadius - 0.1f, NULL)) {
        return 0;
    }
    if (GScolsys2HumanGetWalkHighest(to) >= 0.1f) {
        return 0;
    }
    u8 canMove = 1;
    for (s32 i = 0; i < pd.mPeopleNum; i++) {
        tagPeopleWork* work = peopleBiosGetWorkPtr(i);
        if (work->state.infoId == GIMMICK_BOX_OBJ_ID_PUSH_BOX && work->model != NULL) {
            if (to->x == peopleBiosGetPosPtr(work)->x && to->z == peopleBiosGetPosPtr(work)->z) {
                canMove = 0;
            }
        }
    }
    return canMove;
}

f32 _gimmickBoxGetFixDistanceBoxAndPeople(f32 x, f32 z) {
    f32 cornerX;
    f32 cornerZ;
    if (x < 0.0f) {
        cornerX = -pd.mBoxRadius;
    } else {
        cornerX = pd.mBoxRadius;
    }
    if (z < 0.0f) {
        cornerZ = -pd.mBoxRadius;
    } else {
        cornerZ = pd.mBoxRadius;
    }
    f32 dx = x - cornerX;
    f32 dz = z - cornerZ;
    f32 dist = std::sqrtf((dx * dx) + (dz * dz));
    if (0.0f == dist) {
        dist = 1.0f;
    }
    f32 ofsX = dx * pd.mPeopleRadius / dist;
    f32 ofsZ = dz * pd.mPeopleRadius / dist;
    f32 fixX = cornerX + ofsX;
    f32 fixZ = cornerZ + ofsZ;
    return std::sqrtf((fixX * fixX) + (fixZ * fixZ));
}

void _gimmickBoxSetBoxDirection(f32 dx, f32 dz) {
    if (std::fabsf(dx) > std::fabsf(dz)) {
        if (dx > 0.0f) {
            pd.mDirection = M_STICK_DIRECTION_LEFT;
        } else {
            pd.mDirection = M_STICK_DIRECTION_RIGHT;
        }
    } else {
        if (dz > 0.0f) {
            pd.mDirection = M_STICK_DIRECTION_BACK;
        } else {
            pd.mDirection = M_STICK_DIRECTION_FRONT;
        }
    }
}

f32 gimmickBoxGetFrameCount(tagPeopleWork* work, u32 animIndex) {
    _GSmodel* model = work->model;
    f32 frameCount;
    GSmodelSetAnimIndex(model, animIndex);
    GSmodelGetFrameCount(model, &frameCount, NULL);
    return frameCount;
}

u8 _gimmickBoxInit() {
    pd.mWork = peopleSearchID(peopleGetHumanID(PEOPLE_GROUP_GLOBAL, GIMMICK_BOX_HERO_ID));
    if (!pd.mWork) {
        return 0;
    }
    pd.mBios = peopleInfoBiosGetPtr(pd.mWork->state.infoId);
    pd.mPushWork = NULL;
    pd.mMoveDistance = 0.0f;
    pd.mPos.y = 0.0f;
    pd.mKenPos.y = 0.0f;
    pd.mPushing = 0;
    pd.mWalking = 0;
    pd.mPushStarting = 0;
    pd.mJumping = 0;
    pd.mPushStartMotionFrame = 0.0f;
    pd.mPushMotionFrame = 0.0f;
    pd.mPushEndMotionFrame = 0.0f;
    pd.mJumpFrame = 0.0f;
    pd.mWalkMotionFrame = 0.0f;
    pd.mPushStartFrame = gimmickBoxGetFrameCount(pd.mWork, GIMMICK_BOX_ANIM_PUSH_START);
    pd.mPushEndFrame = gimmickBoxGetFrameCount(pd.mWork, GIMMICK_BOX_ANIM_PUSH_END);
    pd.mJumpFrameCount = gimmickBoxGetFrameCount(pd.mWork, GIMMICK_BOX_ANIM_JUMP);
    pd.mWalkFrameCount = gimmickBoxGetFrameCount(pd.mWork, PEOPLE_ANIM_WALK);
    pd.mPeopleRadius = peopleInfoBiosGetColBallSize(pd.mBios);
    pd.mBoxRadius = peopleInfoBiosGetColBallSize(peopleInfoBiosGetPtr(GIMMICK_BOX_OBJ_ID_PUSH_BOX));
    pd.mBoxRadiusDouble = 2.0f * pd.mBoxRadius;
    pd.mBoxRadiusOffset = 4.0f + pd.mBoxRadius;
    _gimmickBoxSetJumpPosYs();
    pd.mPeopleNum = _gimmickBoxGetPeopleNum();
    return 1;
}

static const bool GIMMICK_BOX_JUMP_DEBUG_CHECK = false;

u8 _gimmickBoxIsJumpOK(GSvec* pos) {
    if (GIMMICK_BOX_JUMP_DEBUG_CHECK) {
        GSvec checkPos = *pos;
        checkPos.y += GIMMICK_BOX_HEIGHT;
        if (_gimmickBoxIsOnBoxPos(&checkPos)) {
            return 1;
        }
    }
    if (GScolsys2HumanGetWalkHighest(pos) <= 2.0f && !_gimmickBoxIsOnBoxPos(pos)) {
        return 1;
    }
    return 0;
}

void _gimmickBoxJump() {
    if (pd.mJumping == 0) {
        peopleBiosGetPos(pd.mWork, &pd.mKenPos);
        if (pd.mKenPos.y < GIMMICK_BOX_HEIGHT) {
            return;
        }

        GSvec rot;
        peopleBiosGetRot(pd.mWork, &rot);
        u8 jumpFlags = 0;
        bool stop = GSvecDistance(peopleBiosGetPrevPosPtr(pd.mWork), peopleBiosGetPosPtr(pd.mWork)) < GIMMICK_BOX_EPSILON &&
                    GSvecDistance(peopleBiosGetPrevPosPtr(pd.mWork), peopleBiosGetPosPtr(pd.mWork)) > -GIMMICK_BOX_EPSILON;
        f32 ang;
        static f32 angle;
        if (stop) {
            ang = rot.y;
        } else {
            ang = peopleVecCalcRotY(peopleBiosGetPrevPosPtr(pd.mWork), peopleBiosGetPosPtr(pd.mWork), 0.0f);
        }
        angle = ang;

        f32 radius;
        tagPeopleInfoBios* info = peopleInfoBiosGetPtr(pd.mWork->state.infoId);
        if (info != NULL) {
            radius = peopleInfoBiosGetColBallSize(info);
        } else {
            radius = 3.5f;
        }

        GSvec pos;
        GSvec checkPos;
        bool canJump = false;
        u8 edgeFlags = 0;
        f32 frameRate = GIMMICK_BOX_ANIM_FRAME_RATE * timeGetLastFrameTime() / GSgfxVideoGetVsyncRate();

        GSvec frontPos;
        f32 s = std::sinf(ang);
        f32 c = std::cosf(ang);
        peopleBiosGetPos(pd.mWork, &pd.mKenPos);
        frontPos = pd.mKenPos;
        frontPos.x += s * pd.mWork->state.selectedMoveSpeed;
        frontPos.z += c * pd.mWork->state.selectedMoveSpeed;

        GSvec prevPos(*peopleBiosGetPrevPosPtr(pd.mWork));
        checkPos = frontPos;
        prevPos.y += GIMMICK_BOX_JUMP_CLEARANCE;
        checkPos.y += GIMMICK_BOX_JUMP_CLEARANCE;

        f32 kenY = pd.mKenPos.y;
        pd.mKenPos.y = kenY;
        if ((u8)GScolsys2HitCollision(&prevPos, &checkPos, pd.mPeopleRadius * m_radius_fix2, &pd.mKenPos)) {
            pd.mKenPos.y = kenY;
            return;
        }
        pd.mKenPos.y = kenY;

        static f32 fix_rr = radius * m_radius_fix;
        bool heightOK;
        u8 onBox;

        checkPos = pd.mKenPos;
        checkPos.x -= fix_rr;
        checkPos.y = pd.mKenPos.y;
        checkPos.y = GScolsys2HumanGetWalkHighest(&checkPos);
        heightOK = std::fabsf(pd.mKenPos.y - checkPos.y - GIMMICK_BOX_HEIGHT) < GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE;
        checkPos.y = GIMMICK_BOX_HEIGHT;
        onBox = _gimmickBoxIsOnBoxPos(&checkPos);
        if (heightOK && !onBox) {
            canJump = true;
            edgeFlags |= GIMMICK_BOX_EDGE_NEG_X;
        }

        checkPos = pd.mKenPos;
        checkPos.x += fix_rr;
        checkPos.y = pd.mKenPos.y;
        checkPos.y = GScolsys2HumanGetWalkHighest(&checkPos);
        heightOK = std::fabsf(pd.mKenPos.y - checkPos.y - GIMMICK_BOX_HEIGHT) < GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE;
        checkPos.y = GIMMICK_BOX_HEIGHT;
        onBox = _gimmickBoxIsOnBoxPos(&checkPos);
        if (heightOK && !onBox) {
            canJump = true;
            edgeFlags |= GIMMICK_BOX_EDGE_POS_X;
        }

        checkPos = pd.mKenPos;
        checkPos.z -= fix_rr;
        checkPos.y = pd.mKenPos.y;
        checkPos.y = GScolsys2HumanGetWalkHighest(&checkPos);
        heightOK = std::fabsf(pd.mKenPos.y - checkPos.y - GIMMICK_BOX_HEIGHT) < GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE;
        checkPos.y = GIMMICK_BOX_HEIGHT;
        onBox = _gimmickBoxIsOnBoxPos(&checkPos);
        if (heightOK && !onBox) {
            canJump = true;
            edgeFlags |= GIMMICK_BOX_EDGE_NEG_Z;
        }

        checkPos = pd.mKenPos;
        checkPos.z += fix_rr;
        checkPos.y = pd.mKenPos.y;
        checkPos.y = GScolsys2HumanGetWalkHighest(&checkPos);
        heightOK = std::fabsf(pd.mKenPos.y - checkPos.y - GIMMICK_BOX_HEIGHT) < GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE;
        checkPos.y = GIMMICK_BOX_HEIGHT;
        onBox = _gimmickBoxIsOnBoxPos(&checkPos);
        if (heightOK && !onBox) {
            canJump |= 1;
            edgeFlags |= GIMMICK_BOX_EDGE_POS_Z;
        }

        f32 diag = GIMMICK_BOX_DIAGONAL_FACTOR * fix_rr;

        checkPos = pd.mKenPos;
        checkPos.x -= diag;
        checkPos.z -= diag;
        checkPos.y = pd.mKenPos.y;
        checkPos.y = GScolsys2HumanGetWalkHighest(&checkPos);
        heightOK = std::fabsf(pd.mKenPos.y - checkPos.y - GIMMICK_BOX_HEIGHT) < GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE;
        checkPos.y = GIMMICK_BOX_HEIGHT;
        onBox = _gimmickBoxIsOnBoxPos(&checkPos);
        if (heightOK && !onBox) {
            canJump = true;
            edgeFlags |= GIMMICK_BOX_EDGE_NEG_X_NEG_Z;
        }

        checkPos = pd.mKenPos;
        checkPos.x += diag;
        checkPos.z -= diag;
        checkPos.y = pd.mKenPos.y;
        checkPos.y = GScolsys2HumanGetWalkHighest(&checkPos);
        heightOK = std::fabsf(pd.mKenPos.y - checkPos.y - GIMMICK_BOX_HEIGHT) < GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE;
        checkPos.y = GIMMICK_BOX_HEIGHT;
        onBox = _gimmickBoxIsOnBoxPos(&checkPos);
        if (heightOK && !onBox) {
            canJump = true;
            edgeFlags |= GIMMICK_BOX_EDGE_POS_X_NEG_Z;
        }

        checkPos = pd.mKenPos;
        checkPos.x -= diag;
        checkPos.z += diag;
        checkPos.y = pd.mKenPos.y;
        checkPos.y = GScolsys2HumanGetWalkHighest(&checkPos);
        heightOK = std::fabsf(pd.mKenPos.y - checkPos.y - GIMMICK_BOX_HEIGHT) < GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE;
        checkPos.y = GIMMICK_BOX_HEIGHT;
        onBox = _gimmickBoxIsOnBoxPos(&checkPos);
        if (heightOK && !onBox) {
            canJump = true;
            edgeFlags |= GIMMICK_BOX_EDGE_NEG_X_POS_Z;
        }

        checkPos = pd.mKenPos;
        checkPos.x += diag;
        checkPos.z += diag;
        checkPos.y = pd.mKenPos.y;
        checkPos.y = GScolsys2HumanGetWalkHighest(&checkPos);
        heightOK = std::fabsf(pd.mKenPos.y - checkPos.y - GIMMICK_BOX_HEIGHT) < GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE;
        checkPos.y = GIMMICK_BOX_HEIGHT;
        onBox = _gimmickBoxIsOnBoxPos(&checkPos);
        if (heightOK && !onBox) {
            canJump = true;
            edgeFlags |= GIMMICK_BOX_EDGE_POS_X_POS_Z;
        }

        if (heightOK && !onBox) {
            canJump = true;
        }

        if (!canJump) {
            return;
        }

        u8 direction = 0;
        if (!_gimmickBoxCanJump(ang, &direction)) {
            ang = adjustNear8(ang);
            f32 baseAngle = ang;
            if (!_gimmickBoxCanJump(ang, &direction)) {
                static f32 step_fix = 1.0f;
                for (f32 deg = step_fix; deg <= GIMMICK_BOX_JUMP_SEARCH_LIMIT_DEG; deg += step_fix) {
                    ang = adjust2PI(baseAngle - GIMMICK_BOX_DEG_TO_RAD * deg);
                    if (!_gimmickBoxCanJump(ang, &direction)) {
                        ang = adjust2PI(baseAngle + GIMMICK_BOX_DEG_TO_RAD * deg);
                        if (!_gimmickBoxCanJump(ang, &direction)) {
                            continue;
                        }
                    }
                    goto startJump;
                }
                GSvecCopy(peopleBiosGetPosPtr(pd.mWork), peopleBiosGetPrevPosPtr(pd.mWork));
                pd.mWork->state.moveSpeed = 0.0f;
                peopleUpdateAnimation(pd.mWork, true);
                return;
            }
        }
    startJump:
        pd.mJumpAngle = ang;
        pd.mJumpFrame = 0.0f;
        pd.mJumping = 1;
        pd.mJumpBaseY = pd.mKenPos.y;
        peopleSetFlagOn(PEOPLE_GROUP_GLOBAL, GIMMICK_BOX_HERO_ID, PEOPLE_FLAG_MOVING);
        peopleRotateToAngle(PEOPLE_GROUP_GLOBAL, GIMMICK_BOX_HERO_ID, ang, 1.0f);
    }

    if (_gimmickBoxJumpMotion()) {
        pd.mJumping = 0;
        peopleSetFlagOff(PEOPLE_GROUP_GLOBAL, GIMMICK_BOX_HERO_ID, PEOPLE_FLAG_MOVING);
        peopleSetPos(PEOPLE_GROUP_GLOBAL, GIMMICK_BOX_HERO_ID, &pd.mKenPos);
        peopleSetMotionType(pd.mWork, PEOPLE_MOTION_WAIT);
    }
}

f32 GSvecDistance(GSvec* a, GSvec* b) {
    return C_VECDistance((Vec*)a, (Vec*)b);
}

u8 _gimmickBoxJumpMotion() {
    f32 step;
    f32 dirX;
    f32 dirZ;
    f32 angle;
    f32 speed;
    f32 frontHeight;
    f32 height;
    f32 kenY;

    peopleBiosGetPos(pd.mWork, &pd.mKenPos);
    kenY = pd.mKenPos.y;
    GScolsys2HitCollision(peopleBiosGetPosPtr(pd.mWork), peopleBiosGetPrevPosPtr(pd.mWork),
                          pd.mPeopleRadius * m_radius_fix2, &pd.mKenPos);
    pd.mKenPos.y = kenY;

    if (pd.mJumping) {
        s32 anim;
        s32 blendAnim;
        GSmodelGetAnimIndex(pd.mWork->model, (u32*)&anim, (u32*)&blendAnim);
        if (anim == GIMMICK_BOX_ANIM_JUMP && blendAnim == GS_MODEL_NO_BLEND_INDEX &&
            GSmodelHasAnimationEnded(pd.mWork->model)) {
            pd.mJumpFrame = pd.mJumpFrameCount;
            return 1;
        }

        step = GIMMICK_BOX_ANIM_FRAME_RATE * timeGetLastFrameTime() / GSgfxVideoGetVsyncRate();
        angle = pd.mJumpAngle;
        dirX = std::sinf(angle);
        dirZ = std::cosf(angle);
        peopleGetPos(PEOPLE_GROUP_GLOBAL, GIMMICK_BOX_HERO_ID, &pd.mKenPos);
        speed = 8.0f / 9.0f;

        GSvec front(pd.mKenPos);
        front.x += dirX;
        front.z += dirZ;
        frontHeight = GScolsys2HumanGetWalkHighest(&front);

        if ((s32)pd.mJumpFrame > 3 && (s32)pd.mJumpFrame <= 12) {
            pd.mKenPos.x += (step * (dirX * speed));
            pd.mKenPos.z += (step * (dirZ * speed));
        }
        pd.mKenPos.y = pd.mJumpY[(s32)pd.mJumpFrame] + pd.mJumpBaseY - GIMMICK_BOX_HEIGHT;
        if (pd.mKenPos.y < frontHeight) {
            pd.mKenPos.y = frontHeight;
        }
        height = GScolsys2HumanGetWalkHighest(&pd.mKenPos);
        if (pd.mKenPos.y < height) {
            pd.mKenPos.y = height;
        }
        peopleSetPos(PEOPLE_GROUP_GLOBAL, GIMMICK_BOX_HERO_ID, &pd.mKenPos);
        gimmickSetMotion(PEOPLE_GROUP_GLOBAL, GIMMICK_BOX_HERO_ID, GIMMICK_BOX_ANIM_JUMP, pd.mJumpFrame, 0);
        pd.mJumpFrame += step;
        return 0;
    }
    return 1;
}

u8 _gimmickBoxIsOnBox(f32 x, f32 z, f32 margin, f32 boxX, f32 boxZ) {
    f32 dx;
    f32 dz;
    f32 range;
    f32 limit;
    f32 absX;
    f32 absZ;
    f32 dist;

    dx = x - boxX;
    dz = z - boxZ;
    absX = std::fabsf(dx);
    absZ = std::fabsf(dz);
    if (absX > pd.mBoxRadius && absZ > pd.mBoxRadius) {
        limit = _gimmickBoxGetFixDistanceBoxAndPeople(dx, dz);
    } else {
        range = margin + pd.mBoxRadius;
        if (absX < absZ) {
            limit = std::sqrtf((range * range) + (dx * dx));
        } else {
            limit = std::sqrtf((range * range) + (dz * dz));
        }
    }
    dist = std::sqrtf((dx * dx) + (dz * dz));
    if (dist >= limit) {
        return 0;
    }
    return 1;
}

u8 gimmickBoxOnBox(tagPeopleWork* work, GSvec* pos, GSvec* newPos) {
    if (pd.mFloorState == GIMMICK_BOX_FLOOR_PUSH && work == pd.mWork && pos->y - GIMMICK_BOX_HEIGHT < GIMMICK_BOX_EPSILON &&
        pos->y - GIMMICK_BOX_HEIGHT > -GIMMICK_BOX_EPSILON) {
        for (s32 i = 0; i < pd.mPeopleNum; i++) {
            tagPeopleWork* box = peopleBiosGetWorkPtr(i);
            if (box != NULL && box->model != NULL && box->state.infoId == GIMMICK_BOX_OBJ_ID_PUSH_BOX) {
                if (_gimmickBoxIsOnBox(newPos->x, newPos->z, 0.0f, peopleBiosGetPosPtr(box)->x,
                                       peopleBiosGetPosPtr(box)->z)) {
                    newPos->y = GIMMICK_BOX_HEIGHT;
                    return 1;
                }
            }
        }
    }
    return 0;
}

u8 _gimmickBoxIsOnBoxPos(GSvec* pos) {
    if (GIMMICK_BOX_HEIGHT == pos->y) {
        for (s32 i = 0; i < pd.mPeopleNum; i++) {
            tagPeopleWork* box = peopleBiosGetWorkPtr(i);
            if (box != NULL && box->model != NULL && box->state.infoId == GIMMICK_BOX_OBJ_ID_PUSH_BOX) {
                if (_gimmickBoxIsOnBox(pos->x, pos->z, 0.0f, peopleBiosGetPosPtr(box)->x,
                                       peopleBiosGetPosPtr(box)->z)) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

u8 _gimmickBoxAllowAcrossPrevention(s32 limit) {
    peopleBiosGetPos(pd.mWork, &pd.mKenPos);

    GSvec leftFront(pd.mKenPos);
    GSvec rightFront(pd.mKenPos);
    GSvec leftBack(pd.mKenPos);
    GSvec rightBack(pd.mKenPos);

    leftFront.x -= GIMMICK_BOX_CORNER_PROBE_HALF_EXTENT;
    leftFront.z += GIMMICK_BOX_CORNER_PROBE_HALF_EXTENT;
    rightFront.x += GIMMICK_BOX_CORNER_PROBE_HALF_EXTENT;
    rightFront.z += GIMMICK_BOX_CORNER_PROBE_HALF_EXTENT;
    leftBack.x -= GIMMICK_BOX_CORNER_PROBE_HALF_EXTENT;
    leftBack.z -= GIMMICK_BOX_CORNER_PROBE_HALF_EXTENT;
    rightBack.x += GIMMICK_BOX_CORNER_PROBE_HALF_EXTENT;
    rightBack.z -= GIMMICK_BOX_CORNER_PROBE_HALF_EXTENT;

    s32 count = 0;
    if (!_gimmickBoxIsJumpOK(&leftFront)) {
        count++;
    }
    if (!_gimmickBoxIsJumpOK(&rightFront)) {
        count++;
    }
    if (!_gimmickBoxIsJumpOK(&leftBack)) {
        count++;
    }
    if (!_gimmickBoxIsJumpOK(&rightBack)) {
        count++;
    }

    if (count >= limit) {
        return 1;
    }
    return 0;
}

u8 _gimmickBoxCanJump(f32 angle, u8* edgeFlags) {
    GSvec checkPos;
    f32 speed = GIMMICK_BOX_ANIM_FRAME_RATE * timeGetLastFrameTime() / GSgfxVideoGetVsyncRate();
    GSvec nextPos;
    f32 sinAngle = std::sinf(angle);
    f32 cosAngle = std::cosf(angle);

    nextPos = pd.mKenPos;
    nextPos.x += (speed * (8.0f * sinAngle));
    nextPos.z += (speed * (8.0f * cosAngle));

    peopleBiosGetPos(pd.mWork, &pd.mKenPos);
    GSvec kenPos(pd.mKenPos);
    checkPos = nextPos;
    kenPos.y += GIMMICK_BOX_JUMP_CLEARANCE;
    checkPos.y += GIMMICK_BOX_JUMP_CLEARANCE;

    f32 kenY = pd.mKenPos.y;
    if ((u8)GScolsys2HitCollision(&kenPos, &checkPos, pd.mPeopleRadius * m_radius_fix2, &pd.mKenPos)) {
        pd.mKenPos.y = kenY;
        return 0;
    }
    pd.mKenPos.y = kenY;

    u8 canJump = 1;
    *edgeFlags = 0;

    f32 radius = pd.mPeopleRadius * m_radius_fix;
    f32 diagonal = GIMMICK_BOX_DIAGONAL_FACTOR * radius;
    bool isLevel;
    u8 isOnBox;

    checkPos = nextPos;
    checkPos.x -= radius;
    checkPos.y = pd.mKenPos.y;
    checkPos.y = GScolsys2HumanGetWalkHighest(&checkPos);
    isLevel = std::fabsf(pd.mKenPos.y - checkPos.y - GIMMICK_BOX_HEIGHT) < GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE;
    checkPos.y = GIMMICK_BOX_HEIGHT;
    isOnBox = _gimmickBoxIsOnBoxPos(&checkPos);
    if (isLevel && !isOnBox) {
        *edgeFlags |= GIMMICK_BOX_EDGE_NEG_X;
    } else {
        canJump = 0;
    }

    checkPos = nextPos;
    checkPos.x += radius;
    checkPos.y = pd.mKenPos.y;
    checkPos.y = GScolsys2HumanGetWalkHighest(&checkPos);
    isLevel = std::fabsf(pd.mKenPos.y - checkPos.y - GIMMICK_BOX_HEIGHT) < GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE;
    checkPos.y = GIMMICK_BOX_HEIGHT;
    isOnBox = _gimmickBoxIsOnBoxPos(&checkPos);
    if (isLevel && !isOnBox) {
        *edgeFlags |= GIMMICK_BOX_EDGE_POS_X;
    } else {
        canJump = 0;
    }

    checkPos = nextPos;
    checkPos.z -= radius;
    checkPos.y = pd.mKenPos.y;
    checkPos.y = GScolsys2HumanGetWalkHighest(&checkPos);
    isLevel = std::fabsf(pd.mKenPos.y - checkPos.y - GIMMICK_BOX_HEIGHT) < GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE;
    checkPos.y = GIMMICK_BOX_HEIGHT;
    isOnBox = _gimmickBoxIsOnBoxPos(&checkPos);
    if (isLevel && !isOnBox) {
        *edgeFlags |= GIMMICK_BOX_EDGE_NEG_Z;
    } else {
        canJump = 0;
    }

    checkPos = nextPos;
    checkPos.z += radius;
    checkPos.y = pd.mKenPos.y;
    checkPos.y = GScolsys2HumanGetWalkHighest(&checkPos);
    isLevel = std::fabsf(pd.mKenPos.y - checkPos.y - GIMMICK_BOX_HEIGHT) < GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE;
    checkPos.y = GIMMICK_BOX_HEIGHT;
    isOnBox = _gimmickBoxIsOnBoxPos(&checkPos);
    if (isLevel && !isOnBox) {
        *edgeFlags |= GIMMICK_BOX_EDGE_POS_Z;
    } else {
        canJump = 0;
    }

    checkPos = nextPos;
    checkPos.x -= diagonal;
    checkPos.z -= diagonal;
    checkPos.y = pd.mKenPos.y;
    checkPos.y = GScolsys2HumanGetWalkHighest(&checkPos);
    isLevel = std::fabsf(pd.mKenPos.y - checkPos.y - GIMMICK_BOX_HEIGHT) < GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE;
    checkPos.y = GIMMICK_BOX_HEIGHT;
    isOnBox = _gimmickBoxIsOnBoxPos(&checkPos);
    if (isLevel && !isOnBox) {
        *edgeFlags |= GIMMICK_BOX_EDGE_NEG_X_NEG_Z;
    } else {
        canJump = 0;
    }

    checkPos = nextPos;
    checkPos.x += diagonal;
    checkPos.z -= diagonal;
    checkPos.y = pd.mKenPos.y;
    checkPos.y = GScolsys2HumanGetWalkHighest(&checkPos);
    isLevel = std::fabsf(pd.mKenPos.y - checkPos.y - GIMMICK_BOX_HEIGHT) < GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE;
    checkPos.y = GIMMICK_BOX_HEIGHT;
    isOnBox = _gimmickBoxIsOnBoxPos(&checkPos);
    if (isLevel && !isOnBox) {
        *edgeFlags |= GIMMICK_BOX_EDGE_POS_X_NEG_Z;
    } else {
        canJump = 0;
    }

    checkPos = nextPos;
    checkPos.x -= diagonal;
    checkPos.z += diagonal;
    checkPos.y = pd.mKenPos.y;
    checkPos.y = GScolsys2HumanGetWalkHighest(&checkPos);
    isLevel = std::fabsf(pd.mKenPos.y - checkPos.y - GIMMICK_BOX_HEIGHT) < GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE;
    checkPos.y = GIMMICK_BOX_HEIGHT;
    isOnBox = _gimmickBoxIsOnBoxPos(&checkPos);
    if (isLevel && !isOnBox) {
        *edgeFlags |= GIMMICK_BOX_EDGE_NEG_X_POS_Z;
    } else {
        canJump = 0;
    }

    checkPos = nextPos;
    checkPos.x += diagonal;
    checkPos.z += diagonal;
    checkPos.y = pd.mKenPos.y;
    checkPos.y = GScolsys2HumanGetWalkHighest(&checkPos);
    isLevel = std::fabsf(pd.mKenPos.y - checkPos.y - GIMMICK_BOX_HEIGHT) < GIMMICK_BOX_JUMP_HEIGHT_TOLERANCE;
    checkPos.y = GIMMICK_BOX_HEIGHT;
    isOnBox = _gimmickBoxIsOnBoxPos(&checkPos);
    if (isLevel && !isOnBox) {
        *edgeFlags |= GIMMICK_BOX_EDGE_POS_X_POS_Z;
    } else {
        canJump = 0;
    }

    if (*edgeFlags == GIMMICK_BOX_EDGE_ALL) {
        return 1;
    }
    return 0;
}

s32 _gimmickBoxGetPeopleNum() {
    for (s32 i = 0; i < peopleBiosGetMaxNum(); i++) {
        tagPeopleWork* work = peopleBiosGetWorkPtr(i);
        if (work == NULL) {
            return i;
        }
    }
    return peopleBiosGetMaxNum();
}

u8 gimmickBoxSetKenShadowOnBoxIfOnBoxFloor(tagPeopleWork* ken, _GSmodel** receiveList, s32* receiveNum) {
    if (pd.mFloorState == GIMMICK_BOX_FLOOR_NONE) {
        return 0;
    }
    if (ken->state.infoId != heroMoveGetKenObjID()) {
        return 0;
    }

    u8 found = 0;
    for (s32 i = 0; i < pd.mPeopleNum; i++) {
        tagPeopleWork* work = peopleBiosGetWorkPtr(i);
        if (work == NULL || !work->active) {
            continue;
        }
        if (ken == NULL || ken->model == NULL || work == NULL || work->model == NULL) {
            continue;
        }

        f32 dx = std::fabsf(peopleBiosGetPosPtr(ken)->x - peopleBiosGetPosPtr(work)->x);
        f32 dz = std::fabsf(peopleBiosGetPosPtr(ken)->z - peopleBiosGetPosPtr(work)->z);
        bool isNear = dx < GIMMICK_BOX_SHADOW_RECEIVER_RANGE && dz < GIMMICK_BOX_SHADOW_RECEIVER_RANGE;
        if (!isNear) {
            continue;
        }
        if (work->state.infoId != GIMMICK_BOX_OBJ_ID_PUSH_BOX && work->state.infoId != GIMMICK_BOX_OBJ_ID_PUSH_BOX_SECONDARY) {
            continue;
        }

        _GSmodel* model = peopleBiosGetModelPtr(work);
        if (model == NULL) {
            continue;
        }
        if (*receiveNum < GIMMICK_BOX_SHADOW_RECEIVER_CAPACITY) {
            (*receiveNum)++;
        } else {
            GSlogWrite("gimmickBox.cpp : receiveList over flow.\n");
        }
        receiveList[*receiveNum - 1] = model;
        found = 1;
    }
    return found;
}

u8 gimmickBoxGetMotion(int* motion, u8* loop) {
    if (pd.mFloorState == GIMMICK_BOX_FLOOR_PUSH) {
        if (pd.mPushStarting) {
            *motion = GIMMICK_BOX_ANIM_PUSH_START;
            *loop = 0;
            return 1;
        }
        if (pd.mPushing) {
            *motion = GIMMICK_BOX_ANIM_PUSH;
            *loop = 1;
            return 1;
        }
        if (pd.mWalking) {
            *motion = PEOPLE_ANIM_WALK;
            *loop = 0;
            return 1;
        }
    }
    return 0;
}

u8 gimmickBoxIsGimmickMoving() {
    if (pd.mFloorState == GIMMICK_BOX_FLOOR_PUSH) {
        if (pd.mPushing || pd.mWalking || pd.mJumping) {
            return 1;
        }
    }
    return 0;
}

f32 gimmickBoxGetBoxHeight() {
    return GIMMICK_BOX_HEIGHT;
}

M_STICK_DIRECTION _gimmickBoxCheckStickDirection() {
    HEROMOVE_MEMBER leader = heroMoveGetLeader();
    f32 length = 0.0f;
    f32 angle;
    f32 x;
    f32 y;
    f32 ratio;
    f32 slope;

    s8 stickX = GSinputGetLeftStickXData(GS_INPUT_PORT_1, 1);
    s8 stickY = GSinputGetLeftStickYData(GS_INPUT_PORT_1, 1);
    s8 rawX = GSinputGetLeftStickXData(GS_INPUT_PORT_1, 0);
    s8 rawY = GSinputGetLeftStickYData(GS_INPUT_PORT_1, 0);

    if (stickX == 0 && stickY == 0) {
        if (GSinputButtonsPressed(GS_INPUT_PORT_1) & PAD_BUTTON_UP) {
            stickY = -GIMMICK_BOX_LEFT_STICK_MAX;
        }
        if (GSinputButtonsPressed(GS_INPUT_PORT_1) & PAD_BUTTON_DOWN) {
            stickY = GIMMICK_BOX_LEFT_STICK_MAX;
        }
        if (GSinputButtonsPressed(GS_INPUT_PORT_1) & PAD_BUTTON_LEFT) {
            stickX = -GIMMICK_BOX_LEFT_STICK_MAX;
        }
        if (GSinputButtonsPressed(GS_INPUT_PORT_1) & PAD_BUTTON_RIGHT) {
            stickX = GIMMICK_BOX_LEFT_STICK_MAX;
        }
        rawX = stickX;
        rawY = stickY;
    }

    if (cameraGetType() != CAMERA_PAD_MOVE && cameraGetType() != CAMERA_PAD_ROTATE && stickX == 0 && stickY == 0 && rawX == 0 && rawY == 0) {
        stickX = GSinputGetRightStickXData(GS_INPUT_PORT_1, 1);
        if ((stickX < 0 ? -stickX : stickX) < GIMMICK_BOX_RIGHT_STICK_DEAD_ZONE) {
            stickX = 0;
        }
        stickY = GSinputGetRightStickYData(GS_INPUT_PORT_1, 1);
        if ((stickY < 0 ? -stickY : stickY) < GIMMICK_BOX_RIGHT_STICK_DEAD_ZONE) {
            stickY = 0;
        }
        rawX = GSinputGetRightStickXData(GS_INPUT_PORT_1, 0);
        if ((rawX < 0 ? -rawX : rawX) < GIMMICK_BOX_RIGHT_STICK_DEAD_ZONE) {
            rawX = 0;
        }
        rawY = GSinputGetRightStickYData(GS_INPUT_PORT_1, 0);
        if ((rawY < 0 ? -rawY : rawY) < GIMMICK_BOX_RIGHT_STICK_DEAD_ZONE) {
            rawY = 0;
        }
        stickX = stickX * GIMMICK_BOX_LEFT_STICK_MAX / GIMMICK_BOX_RIGHT_STICK_RANGE;
        stickY = stickY * GIMMICK_BOX_LEFT_STICK_MAX / GIMMICK_BOX_RIGHT_STICK_RANGE;
        rawX = rawX * GIMMICK_BOX_LEFT_STICK_MAX / GIMMICK_BOX_RIGHT_STICK_RANGE;
        rawY = rawY * GIMMICK_BOX_LEFT_STICK_MAX / GIMMICK_BOX_RIGHT_STICK_RANGE;
    }

    if (stickX != 0 || stickY != 0) {
        if (stickX > GIMMICK_BOX_LEFT_STICK_MAX) {
            stickX = GIMMICK_BOX_LEFT_STICK_MAX;
        } else if (stickX < -GIMMICK_BOX_LEFT_STICK_MAX) {
            stickX = -GIMMICK_BOX_LEFT_STICK_MAX;
        }
        if (stickY > GIMMICK_BOX_LEFT_STICK_MAX) {
            stickY = GIMMICK_BOX_LEFT_STICK_MAX;
        } else if (stickY < -GIMMICK_BOX_LEFT_STICK_MAX) {
            stickY = -GIMMICK_BOX_LEFT_STICK_MAX;
        }

        x = (f32)(stickX > 0 ? stickX : -stickX) / GIMMICK_BOX_STICK_RANGE;
        y = (f32)(stickY > 0 ? stickY : -stickY) / GIMMICK_BOX_STICK_RANGE;
        length = std::sqrtf((x * x) + (y * y));
        if (length > 2.0f) {
            length = 2.0f;
        }

        if (rawX <= -2 || rawX >= 2 || rawY <= -2 || rawY >= 2) {
            if (y < 0.001f) {
                slope = (f32)(GIMMICK_BOX_PI / 2.0);
            } else {
                ratio = x / y;
                if (ratio > 5.0f) {
                    ratio = 5.0f;
                }
                slope = (f32)(GIMMICK_BOX_PI / 2.0) * std::sinf(ratio / (f32)(10.0 / GIMMICK_BOX_PI));
            }

            if (stickY >= 0) {
                angle = slope;
            } else {
                angle = (f32)GIMMICK_BOX_PI - slope;
            }
            if (stickX < 0) {
                if (stickY >= 0) {
                    angle = (f32)GIMMICK_BOX_PI + ((f32)GIMMICK_BOX_PI - slope);
                } else {
                    angle = (f32)GIMMICK_BOX_PI + slope;
                }
            }
        }
    }

    if (length == 0.0f) {
        return M_STICK_DIRECTION_NONE;
    }
    if (angle < (f32)(GIMMICK_BOX_PI / 8.0) || angle > (f32)(15.0 * GIMMICK_BOX_PI / 8.0)) {
        return M_STICK_DIRECTION_FRONT;
    }
    if (angle > (f32)(3.0 * GIMMICK_BOX_PI / 8.0) && angle < (f32)(5.0 * GIMMICK_BOX_PI / 8.0)) {
        return M_STICK_DIRECTION_RIGHT;
    }
    if (angle > (f32)(7.0 * GIMMICK_BOX_PI / 8.0) && angle < (f32)(9.0 * GIMMICK_BOX_PI / 8.0)) {
        return M_STICK_DIRECTION_BACK;
    }
    if (angle > (f32)(11.0 * GIMMICK_BOX_PI / 8.0) && angle < (f32)(13.0 * GIMMICK_BOX_PI / 8.0)) {
        return M_STICK_DIRECTION_LEFT;
    }
    return M_STICK_DIRECTION_NONE;
}

void gimmickBoxFloorInit() {
    pd.mFloorState = GIMMICK_BOX_FLOOR_NONE;
    pd.mPeopleNum = peopleBiosGetMaxNum();
    for (s32 i = 0; i < pd.mPeopleNum; i++) {
        tagPeopleWork* work = peopleBiosGetWorkPtr(i);
        if (work == NULL) {
            break;
        }
        if (work->active) {
            if (work->state.infoId == GIMMICK_BOX_OBJ_ID_PUSH_BOX) {
                peopleBiosSetFlags(work, GIMMICK_BOX_PUSH_FLAG);
                if (_gimmickBoxInit()) {
                    pd.mFloorState = GIMMICK_BOX_FLOOR_PUSH;
                }
            } else if (work->state.infoId == GIMMICK_BOX_OBJ_ID_PUSH_BOX_SECONDARY) {
                pd.mFloorState = GIMMICK_BOX_FLOOR_SECONDARY;
            }
        }
    }
}

void gimmickSetMotion(s32 groupId, s32 peopleId, s32 motion, s32 frame, u8 loop) {
    if (frame == 0 && motion != PEOPLE_ANIM_WALK && motion >= 0) {
        tagPeopleWork* work = peopleSearchID(peopleGetHumanID(groupId, peopleId));
        if (work != NULL) {
            _GSmodel* model = peopleBiosGetModelPtr(work);
            if (model != NULL) {
                work->state.motion = motion;
                work->state.blendFactorStep = 0.0f;
                GSmodelSetAnimIndex(model, motion);
                GSmodelSetAnimFrame(model, frame);
                GSmodelSetAnimRate(model, 0.5f);
                GSmodelSetTexAnimIndex(model, motion);
                GSmodelSetTexAnimFrame(model, frame);
                GSmodelSetTexAnimRate(model, 0.5f);
                if (loop) {
                    GSmodelSetAnimType(model, GS_MODEL_ANIM_LOOP);
                } else {
                    GSmodelSetAnimType(model, GS_MODEL_ANIM_ONCE);
                }
                if (frame == 0) {
                    GSmodelStartAnimation(model);
                }
            }
        }
    }
}

void _gimmickBoxRotateToAngle(f32 targetYaw, f32 speed) {
    pd.mWork->state.rotateToAngleActive = true;
    pd.mWork->state.yaw = targetYaw;
    pd.mWork->state.rotateSpeed = speed;
}

f32 adjust2PI(f32 angle) {
    return std::fmodf(GIMMICK_BOX_FULL_TURN + angle, GIMMICK_BOX_FULL_TURN);
}

f32 adjustNear8(f32 angle) {
    angle = adjust2PI(angle);
    if (angle < (f32)GIMMICK_BOX_HALF_OCTANT_ANGLE || angle > (f32)(15.0 * GIMMICK_BOX_HALF_OCTANT_ANGLE)) {
        return 0.0f;
    }
    if (angle > (f32)(13.0 * GIMMICK_BOX_HALF_OCTANT_ANGLE)) {
        return (f32)(7.0 * GIMMICK_BOX_OCTANT_ANGLE);
    }
    if (angle > (f32)(11.0 * GIMMICK_BOX_HALF_OCTANT_ANGLE)) {
        return (f32)(6.0 * GIMMICK_BOX_OCTANT_ANGLE);
    }
    if (angle > (f32)(9.0 * GIMMICK_BOX_HALF_OCTANT_ANGLE)) {
        return (f32)(5.0 * GIMMICK_BOX_OCTANT_ANGLE);
    }
    if (angle > (f32)(7.0 * GIMMICK_BOX_HALF_OCTANT_ANGLE)) {
        return (f32)(4.0 * GIMMICK_BOX_OCTANT_ANGLE);
    }
    if (angle > (f32)(5.0 * GIMMICK_BOX_HALF_OCTANT_ANGLE)) {
        return GIMMICK_BOX_BACK_DIAGONAL_ANGLE;
    }
    if (angle > (f32)(3.0 * GIMMICK_BOX_HALF_OCTANT_ANGLE)) {
        return (f32)(2.0 * GIMMICK_BOX_OCTANT_ANGLE);
    }
    return (f32)GIMMICK_BOX_OCTANT_ANGLE;
}
