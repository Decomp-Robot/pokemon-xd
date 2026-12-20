#include <people.h>

#include <GSAPI/GSvec/GSvec.h>
#include <GScolsys2.h>
#include <GSlight.h>
#include <GSmodel.h>
#include <GSres.h>
#include <GSpart.h>
#include <GSscript.h>
#include <GSsndPlayback.h>
#include <GSvec.h>
#include <dbgMenu.h>
#include <floor.h>
#include <floorManager.h>
#include <gimmickBox.h>
#include <hero.h>
#include <heroMove.h>
#include <hsdRandom.h>
#include <peopleInfoBios.h>
#include <peoplePartAnimation.h>
#include <peopleSave.h>
#include <peopleTalk.h>
#include <peopleWalkList.h>
#include <roomData.h>
#include <scriptModel.h>
#include <sound.h>
#include <time.h>

#include <app/floor/floorCharacterBios.h>
#include <app/floor/floorDataBios.h>
#include <app/floor/floorModule.h>
#include <math.h>

bool _peopleIsMoving(tagPeopleWork* people);
u8 _peopleBlockMoveScript(tagPeopleWork* people);
void _peopleUpdateNeck(tagPeopleWork* people, float distance);
void _peopleCloseSub(tagPeopleWork* people, bool fade, bool remove);
void _peopleExecAnimEndCallBack(tagPeopleWork* people);
void _peopleMoveRotate(tagPeopleWork* people);
void _peopleMoveTypeLinear(tagPeopleWork* people);
void _peopleMoveTypeList(tagPeopleWork* people, bool loop);
void _peopleMoveTypeRandomWalk(tagPeopleWork* people);
void _peopleMoveTypeRandomRot(tagPeopleWork* people);
void _peopleUpdateShadows(tagPeopleWork* people);
void _peoplePostUpdateShadows(void);
float adjustPIPI(float angle);
float _peopleGetDiffAngleFix(float a, float b);
float _getLastFrameSec(void);
u32 _getLastFrameTime(void);
extern "C" void _peopleDoNeckUpdate(tagPeopleWork* people);
float _peopleGetNeckRotationCB(GSpart* part, GSpartMixType type, void* userdata, GSvec* rotation);
bool _peopleSideStepCheck(void);
void _peopleMarkAnimEndCallback(_GSmodel* model, _GSmodelAnimCBData* data);

static const u32 PEOPLE_MARK_MODEL_RESOURCE = 247137280;
static const u32 PEOPLE_NECK_MIX_ADD_ALL =
    GS_MODEL_PART_MIX_ADD | (GS_MODEL_PART_MIX_ADD << 8) | (GS_MODEL_PART_MIX_ADD << 16);
static const s32 PEOPLE_VIEWER_THREAD_PRIORITY = 64;
static const u32 PEOPLE_VIEWER_THREAD_DEFAULT_STACK = 0;
static const s32 PEOPLE_VIEWER_THREAD_TERMINATE_ON_EXIT = 1;
static const f32 PEOPLE_SPECIAL_IDLE_MIN_SEC = 8.0f;
static const f32 PEOPLE_SPECIAL_IDLE_RANGE_SEC = 4.0f;
static const f32 PEOPLE_NECK_UPDATE_DISTANCE = 75.0f;
static const f32 PEOPLE_REFERENCE_FRAME_RATE = 30.0f;
static const s32 PEOPLE_FALL_SOUND_FADE_TIME = 0;
static const f32 PEOPLE_NEAR_ZERO_EPSILON = 0.00001f;
static const f32 PEOPLE_RUN_SPEED_THRESHOLD = 1.5f;
static const u32 PEOPLE_SPEED_PRESET_WALK = 1;

#define PEOPLE_IS_NEAR_ZERO(value) \
    ((value) < PEOPLE_NEAR_ZERO_EPSILON && (value) > -PEOPLE_NEAR_ZERO_EPSILON)

struct PeopleMarkContext {
    unsigned long group;
    unsigned long id;
};

static u8 s_markAttachFlag;
u32 m_change_people_objID;
u8 _updateAnimationFlag;
float m_hero_idling_time;
float m_hero_next_special_idling_time;
s32 m_before_special_effect;
u8 _peopleBlockFlag;
u32 _hModulePeople;
tagPeopleWork* g_pHero;
tagPeopleWork* g_pMana;
GSlight* shadowLight[2];
float _moveAlongAngleDist;
u8 _moveAlongAngleDistInit;
float _blendAnimationDist;
u8 _blendAnimationDistInit;
float _moveTypeListDist;
u8 _moveTypeListDistInit;
static PeopleMarkContext s_markContext;
static u8 s_heroPosLatch;
static s8 s_heroPosLatchInit;

float END_NEED_DISTANCE = 1.0f;
bool _viewerPeopleEnabled = true;
bool _peopleOnFloor = true;

void _peopleClearTargetIfFollower(unsigned long group, unsigned long id)
{
    if (group != PEOPLE_GROUP_GLOBAL) {
        return;
    }
    if (id != HERO_RESOURCE_MANA && id != HERO_RESOURCE_GIRL && id != HERO_RESOURCE_KLEIN) {
        return;
    }

    tagPeopleWork* people = peopleGet(group, id);
    if (!people) {
        return;
    }

    people->state.targetPos.x = peopleBiosGetPosPtr(people)->x;
    people->state.targetPos.y = peopleBiosGetPosPtr(people)->y;
    people->state.targetPos.z = peopleBiosGetPosPtr(people)->z;
    people->state.moveType = PEOPLE_MOVE_NONE;
}

static inline void peopleSetSecondaryRenderLayer(_GSmodel* model)
{
    GSgfxLayerID layers[1] = { GSGFX_LAYER_SECONDARY };
    GSmodelSetRenderLayer(model, 1, layers);
}

static inline const Vec* asSDKVector(const GSvec* vector)
{
    return (const Vec*)vector;
}

float _distanceXZ(GSvec* a, GSvec* b)
{
    GSvec vecA = *a;
    GSvec vecB = *b;
    vecA.y = 0.0f;
    vecB.y = 0.0f;
    return PSVECDistance(asSDKVector(&vecA), asSDKVector(&vecB));
}

void _registerNeck(tagPeopleWork* people)
{
    if (people->state.infoId == 0) {
        return;
    }
    PeopleInfo* info = peopleInfoBiosGetPtr(people->state.infoId);
    if (!info) {
        return;
    }
    s8 neckIndex = peopleInfoBiosGetNeckIndex(info);
    if (neckIndex < 0) {
        return;
    }
    if (people->state.neckRegistered != 0) {
        return;
    }

    GSpart* part = GSmodelGetPart(people->model, neckIndex);
    if (!part) {
        return;
    }
    GSpartRegisterAnimMix(part, GS_MODEL_PART_MIX_ROTATION, PEOPLE_NECK_MIX_ADD_ALL, _peopleGetNeckRotationCB, people);
    GSpartFree(part);
    people->state.neckRegistered = 1;
}

float _peopleGetNeckRotationCB(GSpart*, GSpartMixType, void* userdata, GSvec* rotation)
{
    tagPeopleWork* people = (tagPeopleWork*)userdata;
    if (_peopleIsMoving(people) && !people->state.rotating) {
        _peopleDoNeckUpdate(people);
    }

    GSvec* neckRotation = &people->state.neckRotation;
    rotation->x = neckRotation->x;
    rotation->y = neckRotation->y;
    rotation->z = neckRotation->z;
    return 1.0f;
}

bool _getNeck(tagPeopleWork* people, PeopleNeckInfo* neckInfo)
{
    if (!neckInfo) {
        return false;
    }

    peopleBiosGetRot(people, &neckInfo->rotation);

    PeopleInfo* info = peopleInfoBiosGetPtr(people->state.infoId);
    if (!info) {
        return false;
    }

    neckInfo->neckIndex = peopleInfoBiosGetNeckIndex(info);
    if (neckInfo->neckIndex < 0) {
        return false;
    }

    neckInfo->neckLeftLimit = peopleInfoBiosGetNeckLeftLimit(info);
    neckInfo->neckRightLimit = peopleInfoBiosGetNeckRightLimit(info);
    neckInfo->neckUpLimit = peopleInfoBiosGetNeckUpLimit(info);
    neckInfo->neckDownLimit = peopleInfoBiosGetNeckDownLimit(info);

    GSpart* part = GSmodelGetPart(people->model, neckInfo->neckIndex);
    if (!part) {
        return false;
    }

    GSpartGetTransform(part, &neckInfo->position, NULL, NULL);
    GSpartFree(part);
    return true;
}

bool _peopleSideStepCheck(void)
{
    if (g_pHero == NULL || g_pMana == NULL) {
        return false;
    }
    if (!g_pMana->active || !g_pMana->state.visible) {
        return false;
    }
    if (g_pHero->state.moveSpeed < (g_pHero->state.walkSpeed + g_pHero->state.runSpeed) * 0.5f) {
        return false;
    }
    if (heroGetFollower() == 0) {
        return false;
    }

    GSvec heroPos;
    GSvec heroRot;
    GSvec followerPos;
    GSvec followerRot;
    peopleBiosGetPos(g_pHero, &heroPos);
    peopleBiosGetPos(g_pMana, &followerPos);
    peopleBiosGetRot(g_pHero, &heroRot);
    peopleBiosGetRot(g_pMana, &followerRot);

    f32 heroYaw;
    f32 radiusSum;
    f32 stepLimit;
    f32 yawToFollower;
    f32 step;
    f32 heroRadius = GScolsys2HumanGetHumanRadius(g_pHero->state.collisionIndex);
    f32 followerRadius = GScolsys2HumanGetHumanRadius(g_pMana->state.collisionIndex);

    if (g_pMana->state.sidestepState == PEOPLE_SIDESTEP_POSITION_SET) {
        f32 dist = PSVECDistance(asSDKVector(&heroPos), asSDKVector(&followerPos));
        f32 sum = heroRadius + followerRadius;
        if (dist >= sum + 5.0f || dist <= sum + 0.1f) {
            g_pMana->state.sidestepState = PEOPLE_SIDESTEP_NONE;
        }
    }
    if (g_pMana->state.sidestepState != PEOPLE_SIDESTEP_NONE &&
        g_pMana->state.sidestepState != PEOPLE_SIDESTEP_UNK3 &&
        g_pMana->state.sidestepState != PEOPLE_SIDESTEP_UNK5) {
        return false;
    }

    if (heroPos.x == g_pHero->state.previousPosition.x &&
        heroPos.y == g_pHero->state.previousPosition.y &&
        heroPos.z == g_pHero->state.previousPosition.z) {
        return false;
    }

    GSvec candidate;
    GSvec collisionOut;
    GSvec scaled;
    GSvec newPos;
    bool found = false;
    GSvec heroDelta;
    PSVECSubtract(&heroPos, &g_pHero->state.previousPosition, &heroDelta);
    f32 heroDeltaX = heroDelta.x;
    f32 heroDeltaZ = heroDelta.z;
    GSvec vecToFollower;
    PSVECSubtract(&followerPos, &heroPos, &vecToFollower);
    f32 vecToFollowerX = vecToFollower.x;
    f32 vecToFollowerZ = vecToFollower.z;
    heroYaw = (f32)atan2(heroDeltaX, heroDeltaZ);
    yawToFollower = (f32)atan2(vecToFollowerX, vecToFollowerZ);
    radiusSum = heroRadius + followerRadius;
    stepLimit = 2.0f * radiusSum;

    f32 distance;
    for (step = 0.0f; step <= stepLimit; step += 1.0f) {
        candidate = heroPos;
        candidate.x = heroPos.x + step * (f32)sin(heroYaw);
        candidate.z = heroPos.z + step * (f32)cos(heroYaw);
        candidate.y = GScolsys2HumanGetWalkHeight(&candidate);
        distance = PSVECDistance(asSDKVector(&candidate), asSDKVector(&followerPos));
        if (distance <= radiusSum) {
            if (step <= 3.0f) {
                return false;
            }
            found = true;
            break;
        }
    }
    if (found) {
        f32 sideYaw;
        if (_peopleGetDiffAngleFix(heroYaw, yawToFollower) < 0.0f) {
            g_pMana->state.sidestepState = PEOPLE_SIDESTEP_LEFT;
            sideYaw = heroYaw + M_PI / 2.0f;
        } else {
            g_pMana->state.sidestepState = PEOPLE_SIDESTEP_RIGHT;
            sideYaw = heroYaw - M_PI / 2.0f;
        }

        bool sidestepOk = true;
        g_pMana->state.sidestepReferencePosition = followerPos;
        sideYaw = adjustPIPI(sideYaw);
        for (step = 0.0f; step <= 8.0f; step += 1.0f) {
            followerPos.x = g_pMana->state.sidestepReferencePosition.x + step * (f32)sin(sideYaw);
            followerPos.z = g_pMana->state.sidestepReferencePosition.z + step * (f32)cos(sideYaw);
            followerPos.y = GScolsys2HumanGetWalkHeight(&followerPos);
            u8 hit = GScolsys2HitNpcCollision(&g_pMana->state.sidestepReferencePosition, &followerPos,
                                              followerRadius, NULL);
            if (hit) {
                sidestepOk = false;
            }
            if (GScolsys2HumanCollision(g_pMana->state.collisionIndex,
                                        &g_pMana->state.sidestepReferencePosition, &followerPos,
                                        &collisionOut) == GSCOLSYS2_COLLISION) {
                sidestepOk = false;
            }
        }

        if (!sidestepOk) {
            g_pMana->state.sidestepState = PEOPLE_SIDESTEP_NONE;
            distance = PSVECDistance(asSDKVector(&heroPos), asSDKVector(&followerPos));
            if (!PEOPLE_IS_NEAR_ZERO(distance) && distance <= radiusSum) {
                scaled = followerPos - heroPos;
                PSVECNormalize(&scaled, &scaled);
                PSVECScale(&scaled, &scaled, distance);
                newPos = heroPos + scaled;
                peopleBiosSetPos(g_pMana, &newPos);
            }
            return false;
        }

        g_pMana->state.targetPos = followerPos;
        peopleSetFlagOn(g_pMana->state.group, g_pMana->state.id, PEOPLE_FLAG_MOVING);
        g_pMana->state.rotateToAngleActive = false;
        g_pMana->state.moveType = PEOPLE_MOVE_LINEAR;
        g_pMana->state.yaw = sideYaw;
        followerRot.y = adjustPIPI(M_PI + heroYaw);
        peopleBiosSetRot(g_pMana, &followerRot);
        _peopleMoveTypeLinear(g_pMana);
        return true;
    }
    return false;
}

void peopleSpeakStop(u32 group, u32 id)
{
    peoplePartAnimationSpeakStop(peopleGet(group, id));
}

void peopleSpeakStart(u32 group, u32 id)
{
    peoplePartAnimationSpeakStart(peopleGet(group, id));
}

void peopleBlinkStop(u32 group, u32 id)
{
    peoplePartAnimationBlinkStop(peopleGet(group, id));
}

void peopleBlinkStart(u32 group, u32 id)
{
    peoplePartAnimationBlinkStart(peopleGet(group, id));
}

void peopleBlinkOnce(u32 group, u32 id)
{
    peoplePartAnimationBlinkOnce(peopleGet(group, id));
}

tagPeopleWork* peopleGet(unsigned long group, unsigned long id)
{
    return peopleBiosGetPeopleWork(group, id);
}

void _peopleLoadThread(void)
{
    Hero* hero = Hero::getHeroPtr();
    u32 groupID = hero->getFollowerGrpID();
    s32 resID = hero->getFollowerResID();
    if (peopleGet(groupID, resID) == 0) {
        return;
    }

    switch (resID) {
    case HERO_RESOURCE_MANA:
        heroMoveDismissMember(HERO_MOVE_COMPANION_2);
        heroMoveDismissMember(HERO_MOVE_COMPANION_3);
        heroMoveJoinMember(HERO_MOVE_COMPANION_1);
        break;
    case HERO_RESOURCE_GIRL:
        heroMoveDismissMember(HERO_MOVE_COMPANION_1);
        heroMoveDismissMember(HERO_MOVE_COMPANION_3);
        heroMoveJoinMember(HERO_MOVE_COMPANION_2);
        break;
    case HERO_RESOURCE_KLEIN:
        heroMoveDismissMember(HERO_MOVE_COMPANION_1);
        heroMoveDismissMember(HERO_MOVE_COMPANION_2);
        heroMoveJoinMember(HERO_MOVE_COMPANION_3);
        break;
    default:
        break;
    }
    peopleReadObject(groupID, resID, m_change_people_objID);
}

void _peopleEnterFloor(unsigned int groupID, FloorEnterMode mode)
{
    if (floorDataBiosGetFloorKind(floorDataBiosGetCurrentPtr()) == FLOOR_KIND_FIGHT) {
        return;
    }
    if (mode != FLOOR_ENTER_NORMAL && mode != FLOOR_ENTER_PUSH && mode != FLOOR_ENTER_CHANGE) {
        return;
    }

    _peopleOnFloor = true;
    peopleTalkEnterFloor();
    if (groupID == PEOPLE_GROUP_VIEWER) {
        floorCreateThread(PEOPLE_VIEWER_THREAD_PRIORITY, PEOPLE_VIEWER_THREAD_DEFAULT_STACK,
                          PEOPLE_VIEWER_THREAD_TERMINATE_ON_EXIT, peopleViewerThread);
    }

    for (s32 i = 0; i < peopleBiosGetMaxNum(); ++i) {
        tagPeopleWork* people = peopleBiosGetWorkPtr(i);
        if (people != 0) {
            people->state.unknown12C = 0.0f;
        }
    }

    peopleViewerSetPlaySpeedRate(1.0f);
    _viewerPeopleEnabled = true;
    gimmickBoxFloorInit();

    switch ((u16)HSD_Rand() % 3) {
    case 0:
        m_before_special_effect = PEOPLE_ANIM_UNK19;
        break;
    case 1:
        m_before_special_effect = PEOPLE_ANIM_UNK20;
        break;
    default:
        m_before_special_effect = PEOPLE_ANIM_UNK21;
        break;
    }
    m_hero_idling_time = 0.0f;
    m_hero_next_special_idling_time = PEOPLE_SPECIAL_IDLE_MIN_SEC + PEOPLE_SPECIAL_IDLE_RANGE_SEC * HSD_Randf();
    peopleSetMotion(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, PEOPLE_ANIM_WAIT, 0, true);
}

float peopleGetSpeed(u32 group, u32 id)
{
    tagPeopleWork* people = peopleGet(group, id);
    GSvec currentPos;
    peopleBiosGetPos(people, &currentPos);
    float distance = PSVECDistance(asSDKVector(&currentPos), asSDKVector(&people->state.speedMeasurePos));
    people->state.speedMeasurePos = currentPos;
    return distance;
}

u32 peopleRunOrNot(u32 group, u32 id)
{
    tagPeopleWork* people = peopleGet(group, id);
    GSvec currentPos;
    peopleBiosGetPos(people, &currentPos);
    float distance = PSVECDistance(asSDKVector(&currentPos), asSDKVector(&people->state.speedMeasurePos));
    people->state.speedMeasurePos = currentPos;
    u32 run = distance > people->state.walkSpeed;
    return run;
}

extern "C" void _peopleDoNeckUpdate(tagPeopleWork* people)
{
    _peopleUpdateNeck(people, PEOPLE_NECK_UPDATE_DISTANCE);
}

u8 peopleWalkPauseTalkMode(u32 group, u32 id, u8 talkMode)
{
    tagPeopleWork* people = peopleGet(group, id);
    if (people == NULL) {
        return 0;
    }
    if (talkMode) {
        people->state.savedMoveType = people->state.moveType;
        switch (people->state.moveType) {
        case PEOPLE_MOVE_RANDOM_WALK:
        case PEOPLE_MOVE_RANDOM_ROT:
            people->state.moveType = PEOPLE_MOVE_NONE;
            break;
        }
    } else {
        switch (people->state.savedMoveType) {
        case PEOPLE_MOVE_RANDOM_WALK:
        case PEOPLE_MOVE_RANDOM_ROT:
            people->state.moveType = people->state.savedMoveType;
            people->state.moveState = 0;
            people->state.randomWaitTimer = 1.0f;
            break;
        }
    }
    return 1;
}

long peopleWalkPause(u32 group, u32 id, u8 pause)
{
    tagPeopleWork* people = peopleGet(group, id);
    if (people == NULL) {
        return 0;
    }
    if (people->state.moveType == PEOPLE_MOVE_NONE) {
        return 1;
    }
    if (pause != 0) {
        if (people->state.rotating == 0) {
            people->state.rotating = 1;
            peopleSetMotionType(people, PEOPLE_MOTION_WAIT);
        }
        return 1;
    }
    if (people->state.rotating != 0) {
        people->state.rotating = 0;
    }
    return 0;
}

void peopleUpdateShadow(void)
{
    tagPeopleWork* people;
    for (s32 i = peopleBiosGetMaxNum(); i-- > 0;) {
        people = peopleBiosGetWorkPtr(i);
        if (!people->active || people->model == NULL || !people->state.visible) {
            continue;
        }
        if (peopleBiosCheckFlag(people, PEOPLE_FLAG_DISABLE_SHADOW)) {
            GSmodelClearShadowFlags(people->model, 1);
        } else {
            GSmodelSetShadowFlags(people->model, 1);
        }
        _peopleUpdateShadows(people);
    }
    _peoplePostUpdateShadows();
}

void peopleDaemon(unsigned long, unsigned long)
{
    f32 speedTime = PEOPLE_REFERENCE_FRAME_RATE * (f32)timeGetLastFrameTime() / (f32)GSgfxVideoGetVsyncRate();

    if (dbgMenuIsOpen() != 0 || _getLastFrameTime() == 0 || _getLastFrameSec() == 0.0f) {
        return;
    }
    if (floorGetFloorState() != FloorStateNormal && floorGetFloorState() != FloorStateNormalWait) {
        return;
    }

    heroMoveMoveParty();
    peopleTalkMessageDaemon();
    _peopleSideStepCheck();

    for (s32 i = peopleBiosGetMaxNum(); i-- > 0;) {
        (void)peopleBiosGetWorkPtr(i);
    }

    for (s32 i = peopleBiosGetMaxNum(); i-- > 0;) {
        tagPeopleWork* people = peopleBiosGetWorkPtr(i);
        if (!people->active || people->model == NULL) {
            continue;
        }
        if (peopleBiosCheckFlag(people, PEOPLE_FLAG_CLOSE)) {
            _peopleCloseSub(people, true, false);
            continue;
        }

        s32 animIndex;
        s32 blendIndex;
        GSmodelGetAnimIndex(people->model, (u32*)&animIndex, (u32*)&blendIndex);
        people->unknown17E[0] = 0;
        if (GSmodelHasAnimationEnded(people->model)) {
            _peopleExecAnimEndCallBack(people);
        }
        peoplePartAnimationBlink(people);
        people->state.moveSpeed = people->state.selectedMoveSpeed;
        people->moveSpeed = 0.0f;

        if (_peopleIsMoving(people) && people->state.rotating == 0) {
            switch (people->state.moveType) {
            case PEOPLE_MOVE_LINEAR:
                _peopleMoveTypeLinear(people);
                break;
            case PEOPLE_MOVE_WALK_LIST:
                _peopleMoveTypeList(people, false);
                break;
            case PEOPLE_MOVE_WALK_LIST_LOOP:
                _peopleMoveTypeList(people, true);
                break;
            case PEOPLE_MOVE_RANDOM_WALK:
                _peopleMoveTypeRandomWalk(people);
                break;
            case PEOPLE_MOVE_RANDOM_ROT:
                _peopleMoveTypeRandomRot(people);
                break;
            }
        }

        if (speedTime == 0.0f ||
            PEOPLE_IS_NEAR_ZERO(_distanceXZ(peopleBiosGetPosPtr(people), peopleBiosGetPrevPosPtr(people)))) {
            people->state.moveSpeed = 0.0f;
        } else {
            people->state.moveSpeed =
                PSVECDistance(asSDKVector(peopleBiosGetPosPtr(people)),
                              asSDKVector(peopleBiosGetPrevPosPtr(people))) / speedTime;
        }

        peopleViewerDisplayDaemonInfo(people);
        _peopleMoveRotate(people);
        peopleUpdateAnimation(people, true);
        gimmickBoxPushBox(people);

        GSvec* pos = peopleBiosGetPosPtr(people);
        GSvec* prevPos = peopleBiosGetPrevPosPtr(people);
        prevPos->x = pos->x;
        prevPos->y = pos->y;
        prevPos->z = pos->z;
        people->state.animEnded = 0;

        s32 animIndex2;
        s32 blendIndex2;
        GSmodelGetAnimIndex(people->model, (u32*)&animIndex2, (u32*)&blendIndex2);
        if (!people->state.animBlendEnabled && blendIndex2 != GS_MODEL_NO_BLEND_INDEX) {
            people->setAnimIndex(blendIndex2);
        }
        if (animIndex != animIndex2 || blendIndex != blendIndex2 || (people->state.flags & PEOPLE_FLAG_ANIM_RESTART) != 0) {
            people->state.flags &= ~PEOPLE_FLAG_ANIM_RESTART;
            GSmodelStartAnimation(people->model);
        }
    }

    if (s_heroPosLatchInit == 0) {
        s_heroPosLatch = 1;
        s_heroPosLatchInit = 1;
    }
    if (s_heroPosLatch != 0) {
        peopleViewerSetHeroPos(0);
    }
    peopleUpdateShadow();
}

void _peopleMarkAnimEndCallback(_GSmodel* model, _GSmodelAnimCBData* data)
{
    PeopleMarkContext* context = (PeopleMarkContext*)data->mUserContext;
    GSmodelSetVisibility(model, false);
    peopleSetFlagOn(context->group, context->id, PEOPLE_FLAG_CLOSE);
}

void peopleDispMark(u32 group, u32 id, u32)
{
    u32 floorGroup;
    unsigned long resID;
    s8 neckIndex;
    neckIndex = 0;
    floorGroup = floorGetCurrentGroupID();
    resID = scriptModelOpen(PEOPLE_MARK_MODEL_RESOURCE);

    tagPeopleWork* people = peopleGet(group, id);
    if (people != NULL) {
        PeopleInfo* info = peopleInfoBiosGetPtr(people->state.infoId);
        if (info != NULL) {
            neckIndex = peopleInfoBiosGetNeckIndex(info);
        }
    }

    s_markAttachFlag = 1;
    if (neckIndex >= 0) {
        peopleAttach(floorGroup, resID, group, id, neckIndex);
    } else {
        peopleAttach(floorGroup, resID, group, id, 0);
    }
    s_markAttachFlag = 0;

    tagPeopleWork* markPeople = peopleGet(floorGroup, resID);
    if (markPeople != NULL) {
        peopleBiosSetFlagOn(markPeople, PEOPLE_FLAG_DISABLE_SHADOW);
    }

    _GSmodel* resource = (_GSmodel*)GSresGetResource(floorGroup, resID);
    if (resource != NULL) {
        peopleSetSecondaryRenderLayer(resource);
        GSmodelClearShadowFlags(resource, 1);
    }

    s_markContext.group = floorGroup;
    s_markContext.id = resID;
    GSmodelSetAnimEndedCallback(resource, _peopleMarkAnimEndCallback, &s_markContext);
    scriptModelSetMotion(resID, 0, 0, 0);
    GSsndPlayNow(SOUND_SE_PEOPLE_MARK);
}

void peopleFallAppear(u32 group, u32 id, float height)
{
    s32 frame = 0;
    tagPeopleWork* people = peopleGet(group, id);
    if (people == NULL) {
        return;
    }

    GSvec pos;
    peopleGetPos(group, id, &pos);
    pos.y = height;
    peopleSetDisp(group, id, true);
    soundOpenPlay(SOUND_SE_PEOPLE_FALL_START, PEOPLE_FALL_SOUND_FADE_TIME, GSSND_MAX_VOLUME);
    peopleSetMotionType(people, PEOPLE_MOTION_FALL);

    while (true) {
        frame++;
        pos.y -= (f32)frame * (0.4f * (f32)frame) / 2.0f -
                 (f32)(frame - 1) * (0.4f * (f32)(frame - 1)) / 2.0f;
        peopleSetPos(group, id, &pos);
        if (pos.y <= 0.0f) {
            pos.y = 0.0f;
            peopleSetPos(group, id, &pos);
            break;
        }
        GSthreadSwitch();
    }

    soundOpenPlay(SOUND_SE_PEOPLE_FALL_LAND, PEOPLE_FALL_SOUND_FADE_TIME, GSSND_MAX_VOLUME);
    peopleSetMotionType(people, PEOPLE_MOTION_LAND);
    peopleWaitSyncMotion(group, id, true);
    peopleSetMotionType(people, PEOPLE_MOTION_WAIT);
}

void peopleTermEvent(u32 group, u32 id)
{
    _peopleClearTargetIfFollower(group, id);
    peopleSetFlagOn(group, id, PEOPLE_FLAG_HIT_COLLISION);
    peopleSetFlagOn(group, id, PEOPLE_FLAG_HUMAN_COLLISION);
    peopleSetFlagOff(group, id, PEOPLE_FLAG_DISABLE_MOTION_RESET);
}

void peopleInitEvent(u32 group, u32 id)
{
    tagPeopleWork* people = peopleGet(group, id);
    if (people != NULL && people->state.sidestepState == PEOPLE_SIDESTEP_NONE) {
        _peopleClearTargetIfFollower(group, id);
    }
    peopleSetFlagOff(group, id, PEOPLE_FLAG_HIT_COLLISION);
    peopleSetFlagOff(group, id, PEOPLE_FLAG_HUMAN_COLLISION);
    peopleSetFlagOn(group, id, PEOPLE_FLAG_DISABLE_MOTION_RESET);
}

u8 peopleUnblockMoveScript(unsigned long humanID)
{
    tagPeopleWork* people = peopleSearchID(humanID);
    if (people == NULL) {
        return 0;
    }
    people->state.moveScriptEnabled = true;
    if (floorIsCurentScriptMode()) {
        floorUnblockScriptThread(people->state.scriptThreadId);
    }
    return 1;
}

u8 peopleBlockMoveScript(unsigned long humanID)
{
    return _peopleBlockMoveScript(peopleSearchID(humanID));
}

u8 peopleExecMoveScript(unsigned long group, unsigned long id, u32 scriptID, u32, u32)
{
    tagPeopleWork* people = peopleGet(group, id);
    if (people == NULL) {
        return 0;
    }
    if (scriptID == 0) {
        return 0;
    }
    people->state.scriptThreadId = floorExecScriptResThread(scriptID, group, id);
    return 1;
}

u32 peopleGetMoveSctID(unsigned long group, unsigned long id)
{
    return floorCharacterBiosGetMoveSctID(floorCharacterBiosFindByResID(group, id));
}

u32 peopleGetTalkSctID(unsigned long group, unsigned long id)
{
    if (id == HERO_RESOURCE_MANA || id == HERO_RESOURCE_GIRL || id == HERO_RESOURCE_KLEIN) {
        return floorGetCurentScript()->getNameToFuncId("talk_follower");
    }

    FloorCharacter* character = floorCharacterBiosFindByResID(group, id);
    if (character != NULL) {
        return floorCharacterBiosGetTalkSctID(character);
    }
    return 0;
}

u8 peopleStartRotRandom(unsigned long group, unsigned long id, float center, float range)
{
    tagPeopleWork* people = peopleGet(group, id);
    if (people == NULL) {
        return 0;
    }
    people->state.moveType = PEOPLE_MOVE_RANDOM_ROT;
    people->state.moveState = PEOPLE_MOVE_STATE_IDLE;
    peopleSetFlagOn(group, id, PEOPLE_FLAG_MOVING);
    peopleBiosGetPos(people, &people->state.walkCenter);
    people->state.randomWaitTimer = people->state.randomWaitRange * (2.0f * HSD_Randf() - 1.0f) +
                                    people->state.randomWaitCenter;
    people->state.randomWaitCenter = center;
    people->state.randomWaitRange = range;
    people->state.moveSpeed = people->state.walkSpeed;
    return 1;
}

u8 peopleStartWalkRandom(unsigned long group, unsigned long id, float radius)
{
    tagPeopleWork* people = peopleGet(group, id);
    if (people == NULL) {
        return 0;
    }
    people->state.moveType = PEOPLE_MOVE_RANDOM_WALK;
    people->state.moveState = PEOPLE_MOVE_STATE_IDLE;
    peopleSetFlagOn(group, id, PEOPLE_FLAG_MOVING);
    peopleBiosGetPos(people, &people->state.walkCenter);
    people->state.walkRadius = radius;
    people->state.randomWaitTimer = 0.0f;
    people->state.randomWaitCenter = 5.0f;
    people->state.randomWaitRange = 3.0f;
    people->state.moveSpeed = people->state.walkSpeed;
    if (people->isAlwayBlendChara()) {
        _GSmodel* model = people->model;
        u32 animIndex;
        u32 blendIndex;
        GSmodelGetAnimIndex(model, &animIndex, &blendIndex);
        float frameCount;
        float blendFrameCount;
        GSmodelGetFrameCount(model, &frameCount, &blendFrameCount);
        float frame = GSmodelGetAnimFrame(model);
        float frameFraction = frameCount > 0.0f ? frame / frameCount : 0.0f;
        float blendFrameFraction = blendFrameCount > 0.0f ? frame / blendFrameCount : 0.0f;
        if (static_cast<s32>(animIndex) != people->waitMotionIndex ||
            static_cast<s32>(blendIndex) != GS_MODEL_NO_BLEND_INDEX) {
            people->setAnimIndex(people->waitMotionIndex);
            float waitFrameCount;
            float waitBlendFrameCount;
            GSmodelGetFrameCount(model, &waitFrameCount, &waitBlendFrameCount);
            people->setAnimFrame(waitFrameCount * (static_cast<s32>(blendIndex) != GS_MODEL_NO_BLEND_INDEX
                                                  ? frameFraction
                                                  : blendFrameFraction));
            people->setAnimType(GS_MODEL_ANIM_LOOP);
            people->setAnimRate(0.5f, true);
            GSmodelStartAnimation(people->model);
        }
    }
    return 1;
}

void peopleTaskSwich(u32 group, u32 id)
{
    GSthreadSwitch();
}

void peopleDetach(unsigned long group, unsigned long id, u8 keepTransform)
{
    tagPeopleWork* people = peopleGet(group, id);
    if (people == NULL) {
        return;
    }
    _GSmodel* resource = (_GSmodel*)GSresGetResource(group, id);
    if (resource == NULL) {
        return;
    }
    if (people->state.attachPartIndex < 0) {
        return;
    }
    people->state.attachGroup = -1;
    people->state.attachId = -1;
    people->state.attachPartIndex = -1;
    GSmodelDetachFromGSpart(resource, keepTransform);
    _peopleClearTargetIfFollower(group, id);
}

void peopleAttach(unsigned long group, unsigned long id, unsigned long parentGroup, unsigned long parentId,
                  long partIndex)
{
    peopleAttachWithMode(group, id, parentGroup, parentId, partIndex, PEOPLE_ATTACH_TRANSFORM);
}

void peopleAttachWithMode(unsigned long group, unsigned long id, unsigned long parentGroup, unsigned long parentId,
                          long partIndex, u8 mode)
{
    tagPeopleWork* people = peopleGet(group, id);
    if (people == NULL) {
        return;
    }
    _GSmodel* resource = (_GSmodel*)GSresGetResource(group, id);
    if (resource == NULL) {
        return;
    }
    peopleDetach(group, id, 1);
    people->state.attachGroup = parentGroup;
    people->state.attachId = parentId;
    people->state.attachPartIndex = partIndex;
    peopleDoAttach(resource, parentGroup, parentId, partIndex, mode);
    people->state.rotateToAngleActive = false;
    GSvec rotation;
    peopleBiosGetRot(people, &rotation);
    people->state.yaw = rotation.y;
}

void peopleDoAttach(_GSmodel* childModel, unsigned long parentGroup, unsigned long parentId, long partIndex, u8 mode)
{
    _GSmodel* parent = (_GSmodel*)GSresGetResource(parentGroup, parentId);
    if (parent == NULL) {
        return;
    }
    GSattachMode attachMode = mode == PEOPLE_ATTACH_MATRIX ? GS_ATTACH_MATRIX : GS_ATTACH_TRANSFORM;
    GSpart* part = GSmodelGetPart(parent, partIndex);
    if (part == NULL) {
        return;
    }
    GSmodelAttachToGSpart(childModel, part, attachMode, 0, s_markAttachFlag);
    GSpartFree(part);
}

void peopleSetWalkSpeed(u32 group, u32 id, float cycleDistance, u32 gait)
{
    tagPeopleWork* people = peopleGet(group, id);
    if (people == NULL || people->model == NULL) {
        return;
    }
    if (gait == PEOPLE_SPEED_PRESET_WALK) {
        people->state.walkSpeed = cycleDistance / people->state.walkFrameCount;
    } else {
        people->state.runSpeed = cycleDistance / people->state.runFrameCount;
    }
}

void peopleSetSpeedRate(u32 group, u32 id, float rate)
{
    tagPeopleWork* people = peopleGet(group, id);
    if (people == NULL || people->model == NULL) {
        return;
    }
    u32 animIndex;
    u32 blendIndex;
    GSmodelGetAnimIndex(people->model, &animIndex, &blendIndex);

    if (PEOPLE_IS_NEAR_ZERO(rate)) {
        people->state.selectedMoveSpeed = 0.0f;
        if (!people->state.manualAnimation) {
            peopleSetMotion(people->state.group, people->state.id, people->waitMotionIndex, 0, true);
        }
    } else if (rate < PEOPLE_RUN_SPEED_THRESHOLD) {
        people->state.selectedMoveSpeed = people->state.walkSpeed;
        if (people->state.runSelected) {
            people->state.runSelected = false;
            if ((static_cast<s32>(animIndex) == people->walkMotionIndex ||
                 static_cast<s32>(animIndex) == people->runMotionIndex) &&
                !people->isAlwayBlendChara() && !people->state.manualAnimation) {
                peopleSetMotion(people->state.group, people->state.id, people->walkMotionIndex, 0, true);
            }
        }
    } else {
        people->state.selectedMoveSpeed = people->state.runSpeed;
        if (!people->state.runSelected) {
            people->state.runSelected = true;
            if ((static_cast<s32>(animIndex) == people->walkMotionIndex ||
                 static_cast<s32>(animIndex) == people->runMotionIndex) &&
                !people->isAlwayBlendChara() && !people->state.manualAnimation) {
                peopleSetMotion(people->state.group, people->state.id, people->runMotionIndex, 0, true);
            }
        }
    }
}
