#include <types.h>
#include <dolphin/pad.h>
#include <math.h>
#include <string.h>

#include <GSAPI/GSvec/GSvec.h>
#include <GScolsys2.h>
#include <GSflag.h>
#include <GSgfxVideo.h>
#include <GSlight.h>
#include <GSlog.h>
#include <GSmodel.h>
#include <GSpart.h>
#include <GSres.h>
#include <GSsndPlayback.h>
#include <GSthread.h>
#include <GSvec.h>
#include <cursorBios.h>
#include <darkPokemon.h>
#include <exribbon.h>
#include <fade.h>
#include <fight.h>
#include <fightEncount.h>
#include <fightEncountBios.h>
#include <fightFloor.h>
#include <flagIds.h>
#include <floor.h>
#include <app/floor/floorScript.h>
#include <floorBgmMask.h>
#include <floorEvent.h>
#include <floorManager.h>
#include <glow.h>
#include <hero.h>
#include <heroBios.h>
#include <heroItem.h>
#include <heroMove.h>
#include <heroPokemonGet.h>
#include <hsdRandom.h>
#include <libc/qsort.h>
#include <light.h>
#include <memo.h>
#include <menu.h>
#include <menuIds.h>
#include <menuPocket2.h>
#include <messageIds.h>
#include <pcbox.h>
#include <people.h>
#include <peopleTalk.h>
#include <pokemonBios.h>
#include <pokemonDB.h>
#include <pokecolo.h>
#include <roomData.h>
#include <savedata.h>
#include <script.h>
#include <sound.h>
#include <waza.h>
#include <winMsg.h>
#include <GSmsg.h>
#include <Pokemon.h>
#include <PokemonData.h>
#include <PokemonStatus.h>
#include <GSinput.h>
#include <app/floor/floorCharacterBios.h>
#include <etctools.h>
#include <GSlensFlare.h>

#define ABS(x) ((x) > 0 ? (x) : -(x))

const int SCRIPT_PARTY_SIZE = 6;
const int SCRIPT_STICK_DEADZONE = 2;
static const f32 MILLISECONDS_PER_SECOND = 1000.0f;
static const f32 CENTISECONDS_PER_SECOND = 100.0f;
static const f32 ELEVATOR_MOTION_RATE = 0.5f;
static const f32 ELEVATOR_EXIT_DISTANCE = 25.0f;
static const f32 ELEVATOR_EXIT_SETTLE_TIME = 0.5f;
static const f32 ELEVATOR_RIDER_OFFSET = 5.0f;
static const f32 ELEVATOR_FOLLOWER_START_DELAY = 0.2f;
static const f32 FOLLOWER_MOVE_TIMEOUT = 3.0f;

enum ScriptButtonMask {
    SCRIPT_BUTTON_MASK = PAD_TRIGGER_Z | PAD_TRIGGER_R | PAD_TRIGGER_L |
                         PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y | PAD_BUTTON_MENU,
    SCRIPT_DPAD_MASK = PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_DOWN | PAD_BUTTON_UP
};


int _vHizukiWalkPosCount;

glowEffect* m_glow;

extern "C" {

s32 scriptSoundOpenPlayME(u32 sndID, u32 time, u8 volume)
{
    u32 bgmID;
    s32 envID;
    u32 savedVolume;
    s32 result;
    FloorBgmMask* bgmMask;

    bgmMask = floorSound_getBgmMaskObj();
    f32 waitTime = time / MILLISECONDS_PER_SECOND;
    bgmID = soundGetBGMID();
    envID = soundGetEnvID();
    savedVolume = soundGetVolume(envID);

    GSflagSet(GSFLAG_MUSIC_EFFECT_PLAYING, 1);
    if (bgmMask != 0) {
        bgmMask->startMECallback();
    }
    if (bgmID != SND_ID_NONE) {
        GSsndPause(bgmID, time, 0);
        soundSetVolumeID(envID, time, 0);
        scriptWaitTime(waitTime);
    }
    result = soundPlayME(sndID, time, volume);
    if (sndID != SND_ID_NONE) {
        GSsndContinue(bgmID, time, 0);
        soundSetVolumeID(envID, time, savedVolume);
        scriptWaitTime(waitTime);
    }
    if (bgmMask != 0) {
        bgmMask->endMECallback();
    }
    GSflagSet(GSFLAG_MUSIC_EFFECT_PLAYING, 0);
    return result;
}

bool pcBoxAllSearchPokemon(int pokemonDataID)
{
    signed char box;
    signed char slot;

    for (box = 0; box < PCBOX::PokemonBoxCount; box++) {
        for (slot = 0; slot < PCBOX::PokemonPerBox; slot++) {
            if (pokemonBiosGetPokemonDataId(PCBOX::getPointer()->getPokemon(box, slot)) == pokemonDataID) {
                return true;
            }
        }
    }
    return false;
}

void scriptSetLensFlare(u32 resourceID, bool visible, float x, float y, float z)
{
    if (resourceID != 0) {
        u32 lensFlare = (u32)GSresGetResource(floorGetCurrentGroupID(), resourceID);
        if (lensFlare != 0) {
            GSvec sunPosition;

            GSlensFlareSetVisible(lensFlare, 0);
            sunPosition.x = x;
            sunPosition.y = y;
            sunPosition.z = z;
            GSlensFlareSetSunPosition(lensFlare, &sunPosition);
            GSlensFlareSetVisible(lensFlare, visible);
        }
    }
}

void scriptGlowEnd(void)
{
    if (m_glow != 0) {
        delete m_glow;
        m_glow = 0;
    }
}

void scriptGlowStart(float intensity, u8 blurRadius, u8 alphaBlend, u8 useAlphaPass, u8 useOffset, u8 blurSteps)
{
    if (m_glow == 0) {
        m_glow = new glowEffect();
    }
    m_glow->mIntensity = intensity;
    m_glow->mBlurRadius = blurRadius;
    m_glow->mAlphaBlend = alphaBlend;
    m_glow->mUseAlphaPass = useAlphaPass;
    if (useOffset != 0) {
        m_glow->mRenderMode = glowEffect::GLOW_RENDER_OFFSET;
    } else {
        m_glow->mRenderMode = glowEffect::GLOW_RENDER_SCALE;
    }
    m_glow->mBlurSteps = blurSteps;
    m_glow->Start();
}

int scriptPokemonTeachWazaIndex(int wazaID)
{
    switch (wazaID) {
    case WAZA_DATA_ID_BODY_SLAM:
        return POKEMON_DATA_TEACH_WAZA_BODY_SLAM;
    case WAZA_DATA_ID_DOUBLE_EDGE:
        return POKEMON_DATA_TEACH_WAZA_DOUBLE_EDGE;
    case WAZA_DATA_ID_SEISMIC_TOSS:
        return POKEMON_DATA_TEACH_WAZA_SEISMIC_TOSS;
    case WAZA_DATA_ID_MIMIC:
        return POKEMON_DATA_TEACH_WAZA_MIMIC;
    case WAZA_DATA_ID_DREAM_EATER:
        return POKEMON_DATA_TEACH_WAZA_DREAM_EATER;
    case WAZA_DATA_ID_THUNDER_WAVE:
        return POKEMON_DATA_TEACH_WAZA_THUNDER_WAVE;
    case WAZA_DATA_ID_SUBSTITUTE:
        return POKEMON_DATA_TEACH_WAZA_SUBSTITUTE;
    case WAZA_DATA_ID_ICY_WIND:
        return POKEMON_DATA_TEACH_WAZA_ICY_WIND;
    case WAZA_DATA_ID_SWAGGER:
        return POKEMON_DATA_TEACH_WAZA_SWAGGER;
    case WAZA_DATA_ID_SKY_ATTACK:
        return POKEMON_DATA_TEACH_WAZA_SKY_ATTACK;
    case WAZA_DATA_ID_SELF_DESTRUCT:
        return POKEMON_DATA_TEACH_WAZA_SELF_DESTRUCT;
    case WAZA_DATA_ID_NIGHTMARE:
        return POKEMON_DATA_TEACH_WAZA_NIGHTMARE;
    }
    return POKEMON_DATA_TEACH_WAZA_INVALID;
}

int scriptPokemonRememberWaza(Pokemon* pokemon, int wazaID)
{
    int result = 0;
    int slot;

    for (slot = 0; slot < POKEMON_WAZA_COUNT; slot++) {
        if (pokemonBiosGetPokemonWazaDataId(pokemon, slot) == wazaID) {
            result = 1;
        }
    }
    return result;
}

int scriptSetEndedMotion(unsigned long group, unsigned long id, long motion, u8 loop)
{
    tagPeopleWork* people = peopleGet(group, id);
    _GSmodel* model;

    if (people == 0) {
        return 0;
    }
    model = peopleBiosGetModelPtr(people);
    if (model == 0) {
        return 0;
    }
    people->setAnimType(GS_MODEL_ANIM_ONCE);
    while (true) {
        if (GSmodelHasAnimationEnded(model)) {
            break;
        }
        GSthreadSwitch();
    }
    people->state.motion = motion;
    people->state.blendFactorStep = 0.0f;
    people->setAnimIndex(motion);
    people->setAnimFrame(0.0f);
    const f32 restartRate = 0.5f;
    people->setAnimRate(restartRate, true);
    GSmodelSetTexAnimIndex(model, motion);
    GSmodelSetTexAnimFrame(model, 0.0f);
    GSmodelSetTexAnimRate(model, restartRate * peopleViewerGetPlaySpeedRate(people));
    if (loop != 0) {
        people->setAnimType(GS_MODEL_ANIM_LOOP);
    } else {
        people->setAnimType(GS_MODEL_ANIM_ONCE);
    }
    people->state.flags |= PEOPLE_FLAG_ANIM_RESTART;
    return 1;
}

}

enum HizukiAvoidDirection {
    HIZUKI_AVOID_POS_X,
    HIZUKI_AVOID_POS_X_POS_Z,
    HIZUKI_AVOID_POS_Z,
    HIZUKI_AVOID_NEG_X_POS_Z,
    HIZUKI_AVOID_NEG_X,
    HIZUKI_AVOID_NEG_X_NEG_Z,
    HIZUKI_AVOID_NEG_Z,
    HIZUKI_AVOID_POS_X_NEG_Z,
    HIZUKI_AVOID_DIRECTION_COUNT,
    HIZUKI_AVOID_INVALID_DIRECTION = -1
};

static const int HIZUKI_AVOID_DIAGONAL_BIT = 1 << 0;
static const f32 HIZUKI_AVOID_SAMPLE_RADIUS = 8.0f;
static const f32 HIZUKI_AVOID_ACTOR_CLEARANCE = 4.0f;
static const f32 HIZUKI_AVOID_MAP_CLEARANCE = 4.0f;
static const f32 PEOPLE_INSIDE_SUBDIVIDE_DISTANCE = 20.0f;

struct PeopleRangeInfo_t {
    HizukiAvoidDirection direction;
    int hit;
    GSvec pos;
    float distance;
};

u8 _peopleMoveCheckTime(unsigned long group, unsigned long id, float time);
int _fnDistanceSortFunc(const void* first, const void* second);
u8 _checkCrossPeople(GSvec* planeStart, GSvec* planeEnd, GSvec* moveStart, GSvec* moveEnd);
int _searchPeopleColiInfo(GSvec* centre, float radius, PeopleRangeInfo_t* info, int count, GSvec* targetPos);

long scriptHizukiAway(unsigned long group, unsigned long id)
{
    Hero* hero;
    PeopleRangeInfo_t info[HIZUKI_AVOID_DIRECTION_COUNT];
    GSvec neckPos;
    GSvec followerPos;
    GSvec heroPos;
    GSvec targetPos;
    tagPeopleWork* work;
    u32 heroGroup;
    u32 heroId;
    u32 followerGroup;
    u32 followerId;
    tagPeopleInfoBios* peopleInfo;
    u8 timedOut;
    HizukiAvoidDirection escapeDirection;
    int i;
    int j;
    PeopleRangeInfo_t* escapeInfo;

    followerPos.x = 0.0f;
    followerPos.y = 0.0f;
    followerPos.z = 0.0f;
    hero = Hero::getHeroPtr();

    if (heroMoveGetResID(&followerGroup, &followerId, hero->getFollowerID()) == 0) {
        return 0;
    }
    peopleGetPos(followerGroup, followerId, &followerPos);

    if (heroMoveGetResID(&heroGroup, &heroId, HERO_MOVE_HERO) == 0) {
        return 0;
    }
    peopleGetPos(heroGroup, heroId, &heroPos);

    work = peopleGet(group, id);
    if (work == 0) {
        return 0;
    }
    peopleGetPos(group, id, &targetPos);

    peopleInfo = peopleInfoBiosGetPtr(work->state.infoId);
    if (peopleInfo == 0) {
        return 0;
    }
    float colRadius = peopleInfoBiosGetColBallSize(peopleInfo);
    colRadius += 1.0f;
    colRadius = 1.0f + colRadius;
    if (scriptPeopleInsideCheck(&heroPos, &targetPos, colRadius, &followerPos) == 0) {
        return 0;
    }

    _searchPeopleColiInfo(&heroPos, HIZUKI_AVOID_SAMPLE_RADIUS, info, HIZUKI_AVOID_DIRECTION_COUNT, &followerPos);
    qsort(info, HIZUKI_AVOID_DIRECTION_COUNT, sizeof(PeopleRangeInfo_t), _fnDistanceSortFunc);

    for (i = 0; i < HIZUKI_AVOID_DIRECTION_COUNT; i++) {
        if (info[i].hit == 1) {
            continue;
        }
        if (scriptPeopleInsideCheck(&heroPos, &targetPos, HIZUKI_AVOID_ACTOR_CLEARANCE, &info[i].pos) != 0) {
            continue;
        }
        if (scriptPeopleInsideCheck(&followerPos, &info[i].pos, HIZUKI_AVOID_ACTOR_CLEARANCE, &heroPos) != 0) {
            continue;
        }
        if (_checkCrossPeople(&heroPos, &targetPos, &followerPos, &info[i].pos) != 0) {
            continue;
        }

        peopleInitEvent(followerGroup, followerId);
        peopleWalkTo(followerGroup, followerId, true, &info[i].pos);
        timedOut = _peopleMoveCheckTime(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), FOLLOWER_MOVE_TIMEOUT);

        if (timedOut == 0 && (info[i].direction & HIZUKI_AVOID_DIAGONAL_BIT) != 0) {
            escapeDirection = HIZUKI_AVOID_INVALID_DIRECTION;
            if (info[i].direction == HIZUKI_AVOID_NEG_X_POS_Z || info[i].direction == HIZUKI_AVOID_NEG_X_NEG_Z) {
                escapeDirection = HIZUKI_AVOID_NEG_X;
            }
            if (info[i].direction == HIZUKI_AVOID_POS_X_POS_Z || info[i].direction == HIZUKI_AVOID_POS_X_NEG_Z) {
                escapeDirection = HIZUKI_AVOID_POS_X;
            }
            escapeInfo = info;
            for (j = 0; j < HIZUKI_AVOID_DIRECTION_COUNT; j++, escapeInfo++) {
                if (escapeInfo->direction == escapeDirection) {
                    break;
                }
            }
            if (escapeInfo->hit == 0 &&
                scriptPeopleInsideCheck(&heroPos, &targetPos, HIZUKI_AVOID_ACTOR_CLEARANCE, &escapeInfo->pos) == 0) {
                peopleWalkTo(followerGroup, followerId, true, &escapeInfo->pos);
                timedOut = _peopleMoveCheckTime(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), FOLLOWER_MOVE_TIMEOUT);
            }
        }

        if (timedOut == 0) {
            peopleGetNeckPos(followerGroup, followerId, &neckPos);
            peopleRotateToXYZ(followerGroup, followerId, neckPos.x, neckPos.y, neckPos.z, 1.0f);
            _peopleMoveCheckTime(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), FOLLOWER_MOVE_TIMEOUT);
        }

        peopleTermEvent(followerGroup, followerId);
        return 0;
    }

    _searchPeopleColiInfo(&followerPos, HIZUKI_AVOID_SAMPLE_RADIUS, info, HIZUKI_AVOID_DIRECTION_COUNT, &followerPos);
    qsort(info, HIZUKI_AVOID_DIRECTION_COUNT, sizeof(PeopleRangeInfo_t), _fnDistanceSortFunc);

    for (i = 0; i < HIZUKI_AVOID_DIRECTION_COUNT; i++) {
        if (info[i].hit == 1) {
            continue;
        }
        if (scriptPeopleInsideCheck(&followerPos, &info[i].pos, HIZUKI_AVOID_ACTOR_CLEARANCE, &heroPos) != 0) {
            continue;
        }
        if (_checkCrossPeople(&heroPos, &targetPos, &followerPos, &info[i].pos) != 0) {
            continue;
        }
        if (scriptPeopleInsideCheck(&heroPos, &targetPos, HIZUKI_AVOID_ACTOR_CLEARANCE, &info[i].pos) != 0) {
            continue;
        }

        peopleInitEvent(followerGroup, followerId);
        peopleWalkTo(followerGroup, followerId, true, &info[i].pos);

        if (_peopleMoveCheckTime(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), FOLLOWER_MOVE_TIMEOUT) == 0) {
            peopleGetNeckPos(followerGroup, followerId, &neckPos);
            peopleRotateToXYZ(followerGroup, followerId, neckPos.x, neckPos.y, neckPos.z, 1.0f);
            _peopleMoveCheckTime(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), FOLLOWER_MOVE_TIMEOUT);
        }

        peopleTermEvent(followerGroup, followerId);
        return 0;
    }

    return 0;
}

u8 scriptPeopleInsideCheck(GSvec* segmentStart, GSvec* segmentEnd, float radius, GSvec* testPos)
{
    GSvec pos = *testPos;
    GSvec middle;

    if (PSVECDistance(segmentStart, segmentEnd) < PEOPLE_INSIDE_SUBDIVIDE_DISTANCE) {
        return peopleInsideCheck(segmentStart, segmentEnd, &pos, radius);
    }

    PSVECAdd(segmentStart, segmentEnd, &middle);
    PSVECScale(&middle, &middle, 0.5f);

    if (peopleInsideCheck(segmentStart, &middle, &pos, radius) != 0) {
        return 1;
    }
    return peopleInsideCheck(&middle, segmentEnd, &pos, radius);
}

int _fnDistanceSortFunc(const void* first, const void* second)
{
    const PeopleRangeInfo_t* firstInfo = (const PeopleRangeInfo_t*)first;
    const PeopleRangeInfo_t* secondInfo = (const PeopleRangeInfo_t*)second;

    if (firstInfo->distance == secondInfo->distance) {
        return 0;
    }
    if (firstInfo->distance > secondInfo->distance) {
        return 1;
    }
    return -1;
}

u8 _checkCrossPeople(GSvec* planeStart, GSvec* planeEnd, GSvec* moveStart, GSvec* moveEnd)
{
    GSvec pos[3];
    GSvec direction[2];
    GSvec intersection;
    GSvec cross;
    float t;

    pos[0] = *planeStart;
    pos[1] = *planeEnd;
    pos[2] = *planeEnd;

    pos[2].y = 1.0f;

    PSVECSubtract(&pos[0], &pos[1], &direction[0]);
    PSVECNormalize(&direction[0], &direction[0]);
    PSVECSubtract(&pos[0], &pos[2], &direction[1]);
    PSVECNormalize(&direction[1], &direction[1]);
    PSVECCrossProduct(&direction[0], &direction[1], &cross);

    if (GScolsys2UtilGetCpPlaneLine(&intersection, &t, &cross, &pos[0], moveStart, moveEnd) == 0) {
        return 0;
    }
    if (t < 0.0f || t > 1.0f) {
        return 0;
    }
    return 1;
}

int _searchPeopleColiInfo(GSvec* centre, float radius, PeopleRangeInfo_t* info, int count, GSvec* targetPos)
{
    int i;
    int mask = 0;
    GSvec offset;

    for (i = 0; i < count; i++, info++) {
        float angle = i * ((2.0f * M_PI) / count);

        info->direction = (HizukiAvoidDirection)i;
        offset.x = radius * (float)cos(angle);
        offset.y = 0.0f;
        offset.z = radius * (float)sin(angle);
        PSVECAdd(&offset, centre, &info->pos);

        if ((u8)GScolsys2HitCollision(centre, &info->pos, HIZUKI_AVOID_MAP_CLEARANCE, 0) != 0) {
            info->hit = 1;
            mask |= 1 << i;
        } else {
            info->hit = 0;
        }

        info->distance = PSVECDistance(&info->pos, targetPos);
    }

    return mask;
}

void _scriptEventSetMotion(_GSmodel* model, short motion, float frame);
void _scriptEventWaitMotion(_GSmodel* model);

Vec _vHizukiWalkkPos[3];

void scriptOpenItemMenu(void)
{
    s32 cursor = menuGetCursorFromItemID(MENU_ID_POCKET_SELECT_ITEM, POCKET_KEY_ITEMS_ACTIVE_TAB);
    CURSOR pos;

    if (cursor < 0)
        cursor = 0;
    pos.x = 0;
    pos.y = (s8)cursor;
    cursorBiosSetPos(POCKET_CURSOR_TAB, pos);
    menuFieldMain(FIELD_MENU_MODE_DIRECT_ITEM);
}

extern "C" s32 floorEventCtrlElevatorFollower(u32 floor, u32 index, u16 mode, u32 direction)
{
    f32 frame = 0.0f;
    s16 anim = -1;
    u8 followerTimedOut = 0;
    Hero* hero = Hero::getHeroPtr();
    FloorDoorEntry* elevator;
    _GSmodel* model;
    u32 mapGroup;
    GSvec pos;
    GSvec heroPos;
    GSvec followerPos;

    if (index >= *floor_door_list_number)
        return -1;
    elevator = &floor_door_list[index];
    if (elevator->modelResourceID == 0)
        return -1;
    model = floorGetResource(floor, elevator->modelResourceID);
    if (model == NULL)
        return -1;
    GSmodelUseRootJointAnimation(model, 1);
    mapGroup = mapGetGroupID(floorDataBiosGetPtr(floor));

    if (direction >= ELEVATOR_DIRECTION_POSITIVE_Z && direction <= ELEVATOR_DIRECTION_NEGATIVE_X) {
        peopleAttach(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, mapGroup, elevator->modelResourceID, elevator->modelPart);
        peopleAttach(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), mapGroup, elevator->modelResourceID, elevator->modelPart);
        switch (direction) {
        case ELEVATOR_DIRECTION_POSITIVE_Z:
            peopleSetPosXYZ(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 0.0f, 0.0f, ELEVATOR_RIDER_OFFSET);
            peopleSetPosXYZ(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 0.0f, 0.0f, -ELEVATOR_RIDER_OFFSET);
            break;
        case ELEVATOR_DIRECTION_NEGATIVE_Z:
            peopleSetPosXYZ(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 0.0f, 0.0f, -ELEVATOR_RIDER_OFFSET);
            peopleSetPosXYZ(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 0.0f, 0.0f, ELEVATOR_RIDER_OFFSET);
            break;
        case ELEVATOR_DIRECTION_POSITIVE_X:
            peopleSetPosXYZ(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, ELEVATOR_RIDER_OFFSET, 0.0f, 0.0f);
            peopleSetPosXYZ(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), -ELEVATOR_RIDER_OFFSET, 0.0f, 0.0f);
            break;
        case ELEVATOR_DIRECTION_NEGATIVE_X:
            peopleSetPosXYZ(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, -ELEVATOR_RIDER_OFFSET, 0.0f, 0.0f);
            peopleSetPosXYZ(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), ELEVATOR_RIDER_OFFSET, 0.0f, 0.0f);
            break;
        }
        peopleRemoveNeckTarget(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 1.0f);
        _scriptEventSetMotion(model, mode, 0.0f);
        return 0;
    }

    switch (mode) {
    case ELEVATOR_MODE_BOARD:
    case ELEVATOR_MODE_DISEMBARK:
    case ELEVATOR_MODE_BOARD_WITH_SOUND:
    case ELEVATOR_MODE_DISEMBARK_WITH_SOUND: {
        GSpart* part;
        _scriptEventSetMotion(model, elevator->openMotion, frame);
        if (mode & ELEVATOR_MODE_SOUND)
            GSsndPlayNow(SOUND_SE_ELEVATOR_DOOR);
        _scriptEventWaitMotion(model);
        part = GSmodelGetPart(model, elevator->modelPart);
        GSpartGetTransform(part, &pos, 0, 0);
        GSpartFree(part);
        if (mode & ELEVATOR_MODE_BOARD) {
            peopleRemoveNeckTarget(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 1.0f);
            peopleSetSpeedRate(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 2.0f);
            peopleSetSpeedRate(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 2.0f);
            pos.z -= ELEVATOR_RIDER_OFFSET;
            peopleWalkTo(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 1, &pos);
            followerPos.x = pos.x;
            followerPos.y = pos.y;
            followerPos.z = pos.z + 2.0f * ELEVATOR_RIDER_OFFSET;
            scriptWaitTime(ELEVATOR_FOLLOWER_START_DELAY);
            if (_vHizukiWalkPosCount != 0) {
                for (int i = 0; i < _vHizukiWalkPosCount; ++i) {
                    peopleWalkTo(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 1, (GSvec *)&_vHizukiWalkkPos[i]);
                    followerTimedOut = _peopleMoveCheckTime(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), FOLLOWER_MOVE_TIMEOUT);
                    if (followerTimedOut != 0)
                        break;
                }
            }
            if (followerTimedOut == 0)
                peopleWalkTo(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 1, &followerPos);
            peopleMoveCheck(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 1);
            if (followerTimedOut == 0)
                followerTimedOut = _peopleMoveCheckTime(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), FOLLOWER_MOVE_TIMEOUT);
            peopleRotateToAngle(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 0.0f, 2.0f);
            if (followerTimedOut == 0)
                peopleRotateToAngle(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 0.0f, 2.0f);
        } else {
            peopleDetach(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 0);
            peopleDetach(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 0);
            peopleSetNeckTargetHero(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID());
            part = GSmodelGetPart(model, elevator->modelPart);
            GSpartGetTransform(part, &pos, 0, 0);
            GSpartFree(part);
            heroPos.x = pos.x;
            heroPos.y = pos.y;
            heroPos.z = pos.z + ELEVATOR_RIDER_OFFSET;
            peopleSetPos(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, &heroPos);
            followerPos.x = pos.x;
            followerPos.y = pos.y;
            followerPos.z = pos.z - ELEVATOR_RIDER_OFFSET;
            peopleSetPos(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), &followerPos);
            heroPos.z += ELEVATOR_EXIT_DISTANCE;
            followerPos.z += ELEVATOR_EXIT_DISTANCE;
            peopleSetSpeedRate(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 2.0f);
            peopleSetSpeedRate(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 2.0f);
            peopleSetFlagOff(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, PEOPLE_FLAG_DISABLE_SHADOW);
            peopleSetFlagOff(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), PEOPLE_FLAG_DISABLE_SHADOW);
            peopleWalkTo(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 1, &heroPos);
            scriptWaitTime(ELEVATOR_FOLLOWER_START_DELAY);
            peopleWalkTo(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 1, &followerPos);
            scriptWaitTime(ELEVATOR_EXIT_SETTLE_TIME);
        }
        _scriptEventSetMotion(model, elevator->closeMotion, frame);
        if (mode & ELEVATOR_MODE_SOUND)
            GSsndPlayNow(SOUND_SE_ELEVATOR_DOOR);
        _scriptEventWaitMotion(model);
        peopleMoveCheck(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 1);
        peopleMoveCheck(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 1);
        peopleSetSpeedRate(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 1.0f);
        peopleSetSpeedRate(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 1.0f);
        break;
    }
    case ELEVATOR_MODE_STOP:
        _scriptEventWaitMotion(model);
        if (mode & ELEVATOR_MODE_SOUND) {
            GSsndStopNow(SOUND_SE_ELEVATOR_MOVE);
            GSsndPlayNow(SOUND_SE_ELEVATOR_STOP);
        }
        break;
    case ELEVATOR_MODE_GET_DURATION:
        break;
    default:
        if (mode & ELEVATOR_MODE_ENTER)
            anim = elevator->enterMotion;
        else if (mode & ELEVATOR_MODE_EXIT)
            anim = elevator->exitMotion;
        if (anim < 0)
            return -1;
        if (!GSmodelCanAnimate(model))
            return -1;
        peopleSetFlagOn(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, PEOPLE_FLAG_DISABLE_SHADOW);
        peopleSetFlagOn(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), PEOPLE_FLAG_DISABLE_SHADOW);
        if (mode & ELEVATOR_MODE_ATTACH) {
            peopleAttach(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, mapGroup, elevator->modelResourceID, elevator->modelPart);
            peopleAttach(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), mapGroup, elevator->modelResourceID, elevator->modelPart);
            if (direction != 0) {
                peopleSetPosXYZ(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 0.0f, 0.0f, ELEVATOR_RIDER_OFFSET);
                peopleSetRotXYZ(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 0.0f, 0.0f, 0.0f);
                peopleSetPosXYZ(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 0.0f, 0.0f, -ELEVATOR_RIDER_OFFSET);
                peopleSetRotXYZ(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 0.0f, 0.0f, 0.0f);
            } else {
                peopleSetPosXYZ(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 0.0f, 0.0f, -ELEVATOR_RIDER_OFFSET);
                peopleSetRotXYZ(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 0.0f, 0.0f, 0.0f);
                peopleSetPosXYZ(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 0.0f, 0.0f, ELEVATOR_RIDER_OFFSET);
                peopleSetRotXYZ(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 0.0f, 0.0f, 0.0f);
            }
            peopleRemoveNeckTarget(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), 1.0f);
        }
        if (mode & ELEVATOR_MODE_FINAL_FRAME) {
            GSmodelSetAnimIndex(model, anim);
            GSmodelGetFrameCount(model, &frame, 0);
            frame -= 1.0f;
        }
        _scriptEventSetMotion(model, anim, frame);
        if (mode & ELEVATOR_MODE_WAIT) {
            floorEventCtrlElevatorHero(floor, index, ELEVATOR_MODE_STOP, direction);
            peopleSetFlagOff(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, PEOPLE_FLAG_DISABLE_SHADOW);
            peopleSetFlagOff(PEOPLE_GROUP_GLOBAL, hero->getFollowerResID(), PEOPLE_FLAG_DISABLE_SHADOW);
        } else if (mode & ELEVATOR_MODE_SOUND) {
            GSsndPlayNow(SOUND_SE_ELEVATOR_MOVE);
        }
        break;
    }

    GSmodelGetFrameCount(model, &frame, 0);
    return CENTISECONDS_PER_SECOND *
           (((1.0f / ELEVATOR_MOTION_RATE) * frame) / GSgfxVideoGetVsyncRate());
}

extern "C" s32 floorEventCtrlElevatorHero(u32 floor, u32 index, u16 mode, u32 direction)
{
    GSpart* part;
    f32 frame = 0.0f;
    FloorDoorEntry* elevator;
    _GSmodel* model;
    s16 anim = -1;
    u32 mapGroup;
    GSvec pos;

    Hero::getHeroPtr();

    if (index >= *floor_door_list_number)
        return -1;
    elevator = &floor_door_list[index];
    if (elevator->modelResourceID == 0)
        return -1;
    model = floorGetResource(floor, elevator->modelResourceID);
    if (model == NULL)
        return -1;
    GSmodelUseRootJointAnimation(model, 1);
    mapGroup = mapGetGroupID(floorDataBiosGetPtr(floor));

    if (direction >= ELEVATOR_DIRECTION_POSITIVE_Z && direction <= ELEVATOR_DIRECTION_NEGATIVE_X) {
        peopleAttach(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, mapGroup, elevator->modelResourceID, elevator->modelPart);
        peopleSetPosXYZ(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 0.0f, 0.0f, 0.0f);
        _scriptEventSetMotion(model, mode, 0.0f);
        return 0;
    }

    switch (mode) {
    case ELEVATOR_MODE_BOARD:
    case ELEVATOR_MODE_DISEMBARK:
    case ELEVATOR_MODE_BOARD_WITH_SOUND:
    case ELEVATOR_MODE_DISEMBARK_WITH_SOUND: {
        _scriptEventSetMotion(model, elevator->openMotion, frame);
        if (mode & ELEVATOR_MODE_SOUND)
            GSsndPlayNow(SOUND_SE_ELEVATOR_DOOR);
        _scriptEventWaitMotion(model);
        part = GSmodelGetPart(model, elevator->modelPart);
        GSpartGetTransform(part, &pos, 0, 0);
        GSpartFree(part);
        if (mode & ELEVATOR_MODE_BOARD) {
            peopleSetSpeedRate(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 2.0f);
            peopleWalkTo(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 1, &pos);
            peopleMoveCheck(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 1);
            peopleRotateToAngle(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 0.0f, 2.0f);
        } else {
            GSvec heroPos;
            peopleDetach(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 0);
            part = GSmodelGetPart(model, elevator->modelPart);
            GSpartGetTransform(part, &pos, 0, 0);
            GSpartFree(part);
            heroPos = pos;
            peopleSetPos(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, &heroPos);
            peopleSetSpeedRate(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 2.0f);
            heroPos.z += ELEVATOR_EXIT_DISTANCE;
            peopleWalkTo(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 1, &heroPos);
            scriptWaitTime(ELEVATOR_EXIT_SETTLE_TIME);
        }
        _scriptEventSetMotion(model, elevator->closeMotion, frame);
        if (mode & ELEVATOR_MODE_SOUND)
            GSsndPlayNow(SOUND_SE_ELEVATOR_DOOR);
        _scriptEventWaitMotion(model);
        peopleMoveCheck(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 1);
        peopleSetSpeedRate(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 1.0f);
        break;
    }
    case ELEVATOR_MODE_STOP:
        _scriptEventWaitMotion(model);
        if (mode & ELEVATOR_MODE_SOUND) {
            GSsndStopNow(SOUND_SE_ELEVATOR_MOVE);
            GSsndPlayNow(SOUND_SE_ELEVATOR_STOP);
        }
        break;
    case ELEVATOR_MODE_GET_DURATION:
        break;
    default:
        if (mode & ELEVATOR_MODE_ENTER)
            anim = elevator->enterMotion;
        else if (mode & ELEVATOR_MODE_EXIT)
            anim = elevator->exitMotion;
        if (anim < 0)
            return -1;
        if (!GSmodelCanAnimate(model))
            return -1;
        if (mode & ELEVATOR_MODE_ATTACH) {
            peopleAttach(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, mapGroup, elevator->modelResourceID, elevator->modelPart);
            if (direction != 0) {
                peopleSetPosXYZ(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 0.0f, 0.0f, 0.0f);
                peopleSetRotXYZ(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 0.0f, 0.0f, 0.0f);
            } else {
                peopleSetPosXYZ(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 0.0f, 0.0f, 0.0f);
                peopleSetRotXYZ(PEOPLE_GROUP_GLOBAL, HERO_RESOURCE_HERO, 0.0f, 0.0f, 0.0f);
            }
        }
        if (mode & ELEVATOR_MODE_FINAL_FRAME) {
            GSmodelSetAnimIndex(model, anim);
            GSmodelGetFrameCount(model, &frame, 0);
            frame -= 1.0f;
        }
        _scriptEventSetMotion(model, anim, frame);
        if (mode & ELEVATOR_MODE_WAIT) {
            floorEventCtrlElevatorHero(floor, index, ELEVATOR_MODE_STOP, direction);
        } else if (mode & ELEVATOR_MODE_SOUND) {
            GSsndPlayNow(SOUND_SE_ELEVATOR_MOVE);
        }
        break;
    }

    GSmodelGetFrameCount(model, &frame, 0);
    return CENTISECONDS_PER_SECOND *
           (((1.0f / ELEVATOR_MOTION_RATE) * frame) / GSgfxVideoGetVsyncRate());
}

u8 _peopleMoveCheckTime(unsigned long group, unsigned long id, float time)
{
    while (time > 0.0f) {
        if (!peopleMoveCheck(group, id, 0)) return 0;
        GSthreadSwitch();
        time -= GSgfxVideoGetLastRenderTime() / GSgfxVideoGetVsyncRate();
    }
    return 1;
}

void _scriptEventWaitMotion(_GSmodel *model)
{
    if (model == NULL) return;
    while (!GSmodelHasAnimationEnded(model)) {
        GSthreadSwitch();
    }
}

void _scriptEventSetMotion(_GSmodel *model, short motion, float frame)
{
    if (model == NULL) return;
    if (motion < 0) return;
    GSmodelSetAnimIndex(model, motion);
    GSmodelSetAnimFrame(model, frame);
    GSmodelSetAnimRate(model, ELEVATOR_MOTION_RATE);
    GSmodelSetAnimType(model, GS_MODEL_ANIM_ONCE);
    GSmodelStartAnimation(model);
}

extern "C" s32 scriptHeroCtrlElevator(u32 floor, u32 index, u16 mode, u32 direction)
{
    Hero *hero = Hero::getHeroPtr();
    if (direction >= ELEVATOR_DIRECTION_POSITIVE_Z && direction <= ELEVATOR_DIRECTION_NEGATIVE_X) {
        return floorEventCtrlElevatorHero(floor, index, mode, direction);
    }
    if (hero->getFollowerID() == HERO_FOLLOWER_NONE) {
        return floorEventCtrlElevatorHero(floor, index, mode, direction);
    }
    return floorEventCtrlElevatorFollower(floor, index, mode, direction);
}

extern "C" u8 scriptCheckHizukiFollow(void)
{
    Hero *hero = Hero::getHeroPtr();
    u32 group;
    u32 id;
    u8 result = heroMoveGetResID(&group, &id, hero->getFollowerID());
    if (result != 0) {
        result = heroMoveChkHinderClear(hero->getFollowerID());
    }
    return result;
}

extern "C" int scriptLighgtWaitMotion(unsigned long lightID, int wait)
{
    GSlight *light = (GSlight *)GSresGetResourceAllGroup(lightID);
    if (light == NULL) {
        GSlogWrite("ライト[%d]の取得にしっぱい\n", (int)lightID);
        return 0;
    }
    while (true) {
        if (GSlightHasAnimationEnded(light)) {
            return 0;
        }
        if (wait == 0) {
            break;
        }
        GSthreadSwitch();
    }
    return 0;
}

extern "C" void scriptLightStopMotion(unsigned long lightID)
{
    GSlight *light = (GSlight *)GSresGetResourceAllGroup(lightID);
    if (light == NULL) {
        GSlogWrite("ライト[%d]の取得にしっぱい\n", (int)lightID);
    } else {
        GSlightStopAnimation(light);
    }
}

extern "C" void scriptLightSetMotion(unsigned long lightID, int motion, int frame, int loop)
{
    GSlight *light = (GSlight *)GSresGetResourceAllGroup(lightID);
    if (light == NULL) {
        GSlogWrite("ライト[%d]の取得にしっぱい\n", (int)lightID);
        return;
    }
    GSlightSetAnimIndex(light, motion);
    GSlightSetAnimRate(light, 0.5f);
    GSlightSetAnimFrame(light, frame);
    if (loop != 0) {
        GSlightSetAnimType(light, GSLIGHT_ANIM_LOOP);
    } else {
        GSlightSetAnimType(light, GSLIGHT_ANIM_ONCE);
    }
    GSlightStartAnimation(light);
}

extern "C" void scriptLightSetDisp(unsigned long lightID, int display)
{
    GSlight *light = (GSlight *)GSresGetResourceAllGroup(lightID);
    if (light == NULL) {
        GSlogWrite("ライト[%d]の取得にしっぱい\n", (int)lightID);
    } else {
        GSlightSetActive(light, display != 0);
    }
}

extern "C" s32 scriptSetMemoFlag(void)
{
    return memoDataSetMemoFlag(0);
}

extern "C" u8 scriptPartyChange(u8 join)
{
    Hero::getHeroPtr();
    if (join != 0) {
        heroSetStatus(0, HERO_STATUS_HIZUKI_FLAG, 1);
        return heroMoveJoinMember(HERO_MOVE_COMPANION_1);
    } else {
        heroSetStatus(0, HERO_STATUS_HIZUKI_FLAG, 0);
        return heroMoveDismissMember(HERO_MOVE_COMPANION_1);
    }
}

extern "C" int controlTV(int)
{
    const u8 tvTalkSound = 5;

    heroMoveInitEvent();
    controlTVScreen();
    scriptWaitTime(3.0f);
    winMsgOpenFieldWithSE(MSG_BLANK, true, false, tvTalkSound);
    winMsgCloseField(true);
    heroMoveTermEvent();
    return 1;
}

extern "C" int controlTVScreen(void)
{
    floorSetOffscreenIndex(OFFSCREEN_INDEX_NONE);
    floorOffscreenPlayWait();
    return 1;
}

extern "C" int scriptGetRandom(int limit)
{
    unsigned long low = HSD_Rand();
    unsigned long high = HSD_Rand() << HSD_RAND_RESULT_BITS;
    return (high | low) % limit;
}

extern "C" void scriptWaitTime(float time)
{
    float elapsed = 0.0f;
    while (elapsed < time) {
        GSthreadSwitch();
        elapsed += GSgfxVideoGetLastRenderTime() / GSgfxVideoGetVsyncRate();
    }
}

static int _scriptEventColID = -1;

struct PartySnapshotFlag {
    s32 pidFlag;
    s32 speciesFlag;
};

extern "C" {

int scriptEncount(u16 encountId, bool fadeIn, int suppressReturnFadeIn)
{
    u16 result;
    bool wipedOut = false;
    FightEncountRecord *encountData;

    GSflagOff(GSFLAG_SKIP_BATTLE_RETURN_FADE_IN);
    encountData = fightEncountDataBiosGetPtr(encountId);
    if (GSflagGet(GSFLAG_NON_STORY_MODE) != 0) {
        GSflagOff(GSFLAG_SKIP_BATTLE_RETURN_FADE_IN);
        if (GSflagGet(GSFLAG_NON_STORY_MODE) != 0) {
            floorExecSoundScript();
        } else {
            scriptBattleMountainEnd(0);
            floorSetFadeScript(0, COMMON_SCRIPT_FADE_IN);
        }
    } else {
        if (fadeIn || suppressReturnFadeIn != 0) {
            GSflagOn(GSFLAG_SKIP_BATTLE_RETURN_FADE_IN);
        }
        result = fightEncount(encountId);
        if (fightEncountDataBiosGetZenmetuFlag(encountData) &&
            !fightFloorIsGcHeroWin(0, fightGetFightResultId())) {
            GSthreadSwitch();
            GSthreadSwitch();
            GSthreadSwitch();
            wipedOut = true;
        }
        if (suppressReturnFadeIn == 0 && !wipedOut && fadeIn) {
            fadeSet(FADE_IN_BLACK, 0.5f);
        }
    }
    GSflagOff(GSFLAG_SKIP_BATTLE_RETURN_FADE_IN);
    return result;
}

int scriptAddPoint(int add)
{
    scriptGetPoint();
    if (add >= 0) {
        heroAddPokecoupon(0, add);
    } else {
        heroDecPokecoupon(0, -add);
    }
    return scriptGetPoint();
}

void scriptSetPoint(int point)
{
    heroSetStatus(0, HERO_STATUS_POKECOUPON, point);
}

int scriptGetPoint(void)
{
    return heroGetStatus(0, HERO_STATUS_POKECOUPON, 0);
}

int scriptAddPremium(int add)
{
    u32 premium = GSflagGet(GSFLAG_PREMIUM_POINTS);
    premium += add;
    GSflagSet(GSFLAG_PREMIUM_POINTS, premium);
    return premium;
}

void scriptSetPremium(int premium)
{
    GSflagSet(GSFLAG_PREMIUM_POINTS, premium);
}

int scriptGetPremium(void)
{
    return GSflagGet(GSFLAG_PREMIUM_POINTS);
}

int scriptAddPokedoru(int add)
{
    if (add >= 0) {
        heroAddPokedoru(0, add);
    } else {
        heroDecPokedoru(0, -add);
    }
    return scriptGetPokedoru();
}

int scriptGetPokedoru(void)
{
    return heroGetStatus(0, HERO_STATUS_POKEDORU, 0);
}

void scriptSetEventCol(u8 enable)
{
    scriptSetCol(scriptGetEventColID(), enable);
}

int scriptGetEventColID(void)
{
    return _scriptEventColID;
}

int scriptSetEventColID(int colID)
{
    int oldID;

    oldID = _scriptEventColID;
    _scriptEventColID = colID;
    return oldID;
}

void scriptSetCol(int colID, u8 enable)
{
    if (colID >= 0) {
        GScolsys2SetObjEnable(colID, enable);
    }
}

int scriptHaveItem(int itemId)
{
    return heroItemCheckHaveItemDataId(0, itemId);
}

int scriptAddItem(int itemId, int count)
{
    int result;

    if (count > 0) {
        result = heroItemAddItemDataId(0, itemId, count, ITEM_POSITION_BY_ID);
    } else if (count < 0) {
        count = -count;
        result = heroItemDecItemDataId(0, itemId, count, ITEM_POSITION_BY_ID);
    }
    return result;
}

int scriptGetItem(int itemId, int count)
{
    return floorEventGetTresure(TREASURE_KIND_ITEM_VARIANT, itemId, count);
}

u8 scriptCheckTemochiPokemon(Hero *hero)
{
    PartySnapshotFlag snapshotFlags[HERO_PARTY_POKEMON_COUNT];
    u8 matchedPartyPokemon[HERO_PARTY_POKEMON_COUNT];
    int i;
    int j;

    snapshotFlags[0].pidFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_1_PID;
    snapshotFlags[1].pidFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_2_PID;
    snapshotFlags[2].pidFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_3_PID;
    snapshotFlags[3].pidFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_4_PID;
    snapshotFlags[4].pidFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_5_PID;
    snapshotFlags[5].pidFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_6_PID;
    snapshotFlags[0].speciesFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_1_SPECIES;
    snapshotFlags[1].speciesFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_2_SPECIES;
    snapshotFlags[2].speciesFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_3_SPECIES;
    snapshotFlags[3].speciesFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_4_SPECIES;
    snapshotFlags[4].speciesFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_5_SPECIES;
    snapshotFlags[5].speciesFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_6_SPECIES;
    for (i = 0; i < HERO_PARTY_POKEMON_COUNT; i++) {
        matchedPartyPokemon[i] = 0;
    }
    for (i = 0; i < HERO_PARTY_POKEMON_COUNT; i++) {
        if (GSflagGet(snapshotFlags[i].speciesFlag) == 0) {
            continue;
        }
        for (j = 0; j < HERO_PARTY_POKEMON_COUNT; j++) {
            Pokemon *pokemon;

            if (matchedPartyPokemon[j] != 0) {
                continue;
            }
            pokemon = (Pokemon *)heroGetStatus(hero, HERO_STATUS_POKEMON, j);
            if (pokemon == 0) {
                continue;
            }
            if (!pokemonCheckValid(pokemon)) {
                continue;
            }
            pokemonGetStatus(pokemon, 0, POKEMON_STATUS_FIELD_SPECIES, 0);
            u32 partyPokemonId = pokemonGetStatus(pokemon, 0, POKEMON_STATUS_FIELD_PID, 0);
            if (partyPokemonId == GSflagGet(snapshotFlags[i].pidFlag)) {
                break;
            }
        }
        if (j >= HERO_PARTY_POKEMON_COUNT) {
            return 1;
        }
        matchedPartyPokemon[j] = 1;
    }
    for (i = 0; i < HERO_PARTY_POKEMON_COUNT; i++) {
        Pokemon *pokemon;

        if (matchedPartyPokemon[i] != 0) {
            continue;
        }
        pokemon = (Pokemon *)heroGetStatus(hero, HERO_STATUS_POKEMON, i);
        if (pokemon == 0) {
            continue;
        }
        if (!pokemonCheckValid(pokemon)) {
            continue;
        }
        return 1;
    }
    return 0;
}

void scriptStoreTemochiPokemon(Hero *hero)
{
    PartySnapshotFlag snapshotFlags[HERO_PARTY_POKEMON_COUNT];
    int i;

    snapshotFlags[0].pidFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_1_PID;
    snapshotFlags[1].pidFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_2_PID;
    snapshotFlags[2].pidFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_3_PID;
    snapshotFlags[3].pidFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_4_PID;
    snapshotFlags[4].pidFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_5_PID;
    snapshotFlags[5].pidFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_6_PID;
    snapshotFlags[0].speciesFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_1_SPECIES;
    snapshotFlags[1].speciesFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_2_SPECIES;
    snapshotFlags[2].speciesFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_3_SPECIES;
    snapshotFlags[3].speciesFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_4_SPECIES;
    snapshotFlags[4].speciesFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_5_SPECIES;
    snapshotFlags[5].speciesFlag = GSFLAG_PARTY_SNAPSHOT_SLOT_6_SPECIES;

    for (i = 0; i < HERO_PARTY_POKEMON_COUNT; i++) {
        Pokemon *pokemon = (Pokemon *)heroGetStatus(hero, HERO_STATUS_POKEMON, i);

        if (pokemon == 0) {
            continue;
        }
        if (!pokemonCheckValid(pokemon)) {
            continue;
        }
        u16 species = pokemonGetStatus(pokemon, 0, POKEMON_STATUS_FIELD_SPECIES, 0);
        u32 pid = pokemonGetStatus(pokemon, 0, POKEMON_STATUS_FIELD_PID, 0);

        GSflagSet(snapshotFlags[i].speciesFlag, species);
        GSflagSet(snapshotFlags[i].pidFlag, pid);
    }
}

s32 scriptGetEarthRibbon(void)
{
    Hero *hero;
    Pokemon *pokemon;
    u16 i;
    u16 earthRibbonCount = 0;

    hero = (Hero *)savedataGetStatus(0, SAVE_DATA_HERO);
    for (i = 0; i < HERO_PARTY_POKEMON_COUNT; i++) {
        pokemon = heroBiosGetPokemonPtr(hero, i);

        if (pokemonCheckValid(pokemon)) {
            exribbonSetEarthRibbon(pokemon);
            earthRibbonCount++;
        }
    }
    return earthRibbonCount;
}

enum ScriptGiftPokemon {
    GIFT_POKEMON_JOLTEON = 1,
    GIFT_POKEMON_VAPOREON,
    GIFT_POKEMON_PRASLE,
    GIFT_POKEMON_HOUOU,
    GIFT_POKEMON_PIKACHU,
    GIFT_POKEMON_CELEBI,
    GIFT_POKEMON_TOGEPI,
    GIFT_POKEMON_ELEKID,
    GIFT_POKEMON_MEDITITE,
    GIFT_POKEMON_SHUCKLE,
    GIFT_POKEMON_LARVITAR,
    GIFT_POKEMON_CHIKORITA,
    GIFT_POKEMON_CYNDAQUIL,
    GIFT_POKEMON_TOTODILE,
};

s16 scriptCatchPokemon(u8 giftKind)
{
    static u16 rnd_status_id[] = {
        POKEMON_STATUS_FIELD_HP_IV,
        POKEMON_STATUS_FIELD_ATTACK_IV,
        POKEMON_STATUS_FIELD_DEFENSE_IV,
        POKEMON_STATUS_FIELD_SP_ATTACK_IV,
        POKEMON_STATUS_FIELD_SP_DEFENSE_IV,
        POKEMON_STATUS_FIELD_SPEED_IV
    };
    const u32 TRAINER_ID_UPPER_MASK = 0xFFFF0000;
    const u32 TRAINER_ID_DISPLAY_MASK = 0xFFFF;
    const s16 noGiftSpecies = -2;
    Hero *hero = (Hero *)savedataGetStatus(0, SAVE_DATA_HERO);
    u16 zaprongName[30];
    HeroPokemonGetParam param;
    PokemonGrowData *growData;
    s16 receivedPokemonIndex;

    switch (giftKind) {
    case GIFT_POKEMON_JOLTEON:
        return heroPokemonGetBlacky(hero, CATCH_FLOOR_FIELD);
    case GIFT_POKEMON_VAPOREON:
        return heroPokemonGetEifie(hero, CATCH_FLOOR_FIELD);
    case GIFT_POKEMON_PRASLE:
        return heroPokemonGetPrasle(hero, CATCH_FLOOR_FIELD);
    case GIFT_POKEMON_HOUOU:
        return heroPokemonGetHouou(hero, CATCH_FLOOR_GIFT);
    case GIFT_POKEMON_PIKACHU:
        return heroPokemonGetPikachu(hero, CATCH_FLOOR_GIFT);
    case GIFT_POKEMON_CELEBI:
        return heroPokemonGetCelebi(hero, CATCH_FLOOR_GIFT);
    }

    memset(&param, 0, sizeof(param));
    param.species = POKEMON_DATA_ID_NONE;
    param.shadowRecordId = DARK_POKEMON_ID_NONE;
    param.level = 5;
    param.friendLevel = 70;
    param.waza[0] = WAZA_DATA_ID_POUND;
    param.sexDataId = heroBiosGetSexDataId(hero);
    param.trainerId = heroBiosGetRnd(hero);
    param.catchTrainerName = heroBiosGetNamePtr(hero);
    param.catchFloorId = floorGetCurrent();
    param.exp = 0;

    switch (giftKind) {
    case GIFT_POKEMON_TOGEPI:
        param.species = POKEMON_DATA_ID_TOGEPI;
        param.shadowRecordId = DARK_POKEMON_ID_TOGEPI;
        param.level = 25;
        param.friendLevel = 0;
        param.waza[0] = WAZA_DATA_ID_FOLLOW_ME;
        param.waza[1] = WAZA_DATA_ID_TRI_ATTACK;
        param.waza[2] = WAZA_DATA_ID_ANCIENT_POWER;
        param.waza[3] = WAZA_DATA_ID_HELPING_HAND;
        break;
    case GIFT_POKEMON_ELEKID:
        param.species = POKEMON_DATA_ID_ELEKID;
        param.level = 20;
        param.sexDataId = 0;
        param.trainerId = POKEMON_ORIGINAL_TRAINER_ID_DANNY;
        param.catchTrainerName = GSmsgGetStringPtr(MSG_NPC_NAME_DANNY);
        param.waza[0] = WAZA_DATA_ID_ICE_PUNCH;
        param.waza[1] = WAZA_DATA_ID_FIRE_PUNCH;
        param.waza[2] = WAZA_DATA_ID_THUNDER_PUNCH;
        param.waza[3] = WAZA_DATA_ID_CROSS_CHOP;
        switch (pokecoloGetLanguage()) {
        case POKECOLO_LANGUAGE_ENGLISH:
            GScharMakeFromSJIS(zaprongName, "ZAPRONG");
            break;
        case POKECOLO_LANGUAGE_GERMAN:
            GScharMakeFromSJIS(zaprongName, "ZAPRONG");
            break;
        case POKECOLO_LANGUAGE_FRENCH:
            GScharMakeFromSJIS(zaprongName, "ZAPRONG");
            break;
        case POKECOLO_LANGUAGE_ITALIAN:
            GScharMakeFromSJIS(zaprongName, "ZAPRONG");
            break;
        case POKECOLO_LANGUAGE_SPANISH:
            GScharMakeFromSJIS(zaprongName, "ZAPRONG");
            break;
        default:
            GScharMakeFromSJIS(zaprongName, "ZAPRONG");
            break;
        }
        param.nickname = zaprongName;
        break;
    case GIFT_POKEMON_MEDITITE:
        param.species = POKEMON_DATA_ID_MEDITITE;
        param.level = 20;
        param.sexDataId = 0;
        param.trainerId = POKEMON_ORIGINAL_TRAINER_ID_GINZARU;
        param.catchTrainerName = GSmsgGetStringPtr(MSG_NPC_NAME_GINZARU);
        param.waza[0] = WAZA_DATA_ID_DYNAMIC_PUNCH;
        param.waza[1] = WAZA_DATA_ID_CONFUSION;
        param.waza[2] = WAZA_DATA_ID_SHADOW_BALL;
        param.waza[3] = WAZA_DATA_ID_DETECT;
        break;
    case GIFT_POKEMON_SHUCKLE:
        param.species = POKEMON_DATA_ID_SHUCKLE;
        param.level = 20;
        param.sexDataId = 0;
        param.trainerId = POKEMON_ORIGINAL_TRAINER_ID_GINZARU;
        param.catchTrainerName = GSmsgGetStringPtr(MSG_NPC_NAME_GINZARU);
        param.waza[0] = WAZA_DATA_ID_TOXIC;
        param.waza[1] = WAZA_DATA_ID_SUBSTITUTE;
        param.waza[2] = WAZA_DATA_ID_SLUDGE_BOMB;
        param.waza[3] = WAZA_DATA_ID_ENCORE;
        break;
    case GIFT_POKEMON_LARVITAR:
        param.species = POKEMON_DATA_ID_LARVITAR;
        param.level = 20;
        param.sexDataId = 0;
        param.trainerId = POKEMON_ORIGINAL_TRAINER_ID_GINZARU;
        param.catchTrainerName = GSmsgGetStringPtr(MSG_NPC_NAME_GINZARU);
        param.waza[0] = WAZA_DATA_ID_SANDSTORM;
        param.waza[1] = WAZA_DATA_ID_DRAGON_DANCE;
        param.waza[2] = WAZA_DATA_ID_BITE;
        param.waza[3] = WAZA_DATA_ID_OUTRAGE;
        break;
    case GIFT_POKEMON_CHIKORITA:
        param.species = POKEMON_DATA_ID_CHIKORITA;
        param.waza[0] = WAZA_DATA_ID_ANCIENT_POWER;
        param.waza[1] = WAZA_DATA_ID_TACKLE;
        param.waza[2] = WAZA_DATA_ID_GROWL;
        param.waza[3] = WAZA_DATA_ID_FRENZY_PLANT;
        break;
    case GIFT_POKEMON_CYNDAQUIL:
        param.species = POKEMON_DATA_ID_CYNDAQUIL;
        param.waza[0] = WAZA_DATA_ID_REVERSAL;
        param.waza[1] = WAZA_DATA_ID_TACKLE;
        param.waza[2] = WAZA_DATA_ID_LEER;
        param.waza[3] = WAZA_DATA_ID_BLAST_BURN;
        break;
    case GIFT_POKEMON_TOTODILE:
        param.species = POKEMON_DATA_ID_TOTODILE;
        param.waza[0] = WAZA_DATA_ID_CRUNCH;
        param.waza[1] = WAZA_DATA_ID_SCRATCH;
        param.waza[2] = WAZA_DATA_ID_LEER;
        param.waza[3] = WAZA_DATA_ID_HYDRO_CANNON;
        break;
    default:
        break;
    }

    growData = pokemonGrowDataBiosGetPtr(pokemonDB_GetGrowDataId(param.species));
    if (growData == 0) {
        return 0;
    }
    param.exp = pokemonGrowDataBiosGetExp(growData, param.level);
    if (param.species != POKEMON_DATA_ID_NONE) {
        param.trainerId = (hero->getHeroRnd() & TRAINER_ID_UPPER_MASK)
                        | (param.trainerId & TRAINER_ID_DISPLAY_MASK);
        receivedPokemonIndex = hero->pokemonGet(&param, true);
        if (param.shadowRecordId != DARK_POKEMON_ID_NONE) {
            bool isHatena;
            Pokemon *pokemon = hero->getPokemon(receivedPokemonIndex, isHatena);
            DarkPokemon *darkPokemon = pokemon->getDarkPokemon();

            if (darkPokemon != 0) {
                u8 snatchIndex;
                int i;

                darkPokemon->setCatchBallID(POKEMON_CATCH_BALL_POKE_BALL);
                darkPokemon->setCatchFloorId(param.catchFloorId);
                darkPokemon->setUpdate(true);
                snatchIndex = hero->getMeetDarkPokemonCount();
                hero->setMeetDarkPokemonCount(snatchIndex + 1);
                darkPokemon->setSnatchIndex(snatchIndex);
                darkPokemon->setRnd(pokemon->getRnd());
                for (i = 0; i < (int)(sizeof(rnd_status_id) / sizeof(rnd_status_id[0])); i++) {
                    darkPokemonBiosSetStatusRnd(param.shadowRecordId, (u8)i,
                                                 (s8)pokemonGetStatus(pokemon, 0, rnd_status_id[i], 0));
                }
            }
        }
        return receivedPokemonIndex;
    }
    return noGiftSpecies;
}

void scriptPlayPokemonNakigoe(u16 species)
{
    etctoolSetPokemonNakigoe(species);
}

u16 *scriptGetPokemonNickName(int slot)
{
    if (slot >= SCRIPT_PARTY_SIZE) {
        return 0;
    }
    Hero *hero = (Hero *)savedataGetStatus(0, SAVE_DATA_HERO);
    Pokemon *pokemon = heroBiosGetPokemonPtr(hero, slot);
    if (pokemon == 0) {
        return 0;
    }
    return (u16 *)pokemonGetStatus(pokemon, 0, POKEMON_STATUS_NICKNAME, 0);
}

int scriptGetDarkPointZeroPokemonNum(void)
{
    Hero *hero;
    Pokemon *pokemon;
    u16 slot;
    u16 count;

    count = 0;
    hero = (Hero *)savedataGetStatus(0, SAVE_DATA_HERO);
    for (slot = 0; slot < SCRIPT_PARTY_SIZE; slot++) {
        pokemon = heroBiosGetPokemonPtr(hero, slot);
        if (pokemonCheckValid(pokemon) && pokemonBiosGetDarkFlag(pokemon) &&
            pokemonGetDp(pokemon) == 0.0f) {
            count++;
        }
    }
    return count;
}

u16 scriptGetDarkPokemonNum(void)
{
    Hero *hero;
    Pokemon *pokemon;
    u16 slot;
    u32 count;

    count = 0;
    hero = (Hero *)savedataGetStatus(0, SAVE_DATA_HERO);
    for (slot = 0; slot < SCRIPT_PARTY_SIZE; slot++) {
        pokemon = heroBiosGetPokemonPtr(hero, slot);
        if (pokemonCheckValid(pokemon) && pokemonBiosGetDarkFlag(pokemon)) {
            count++;
        }
    }
    return count;
}

u16 scriptGetPokemonNum(void)
{
    Hero *hero;
    u16 slot;
    u16 count = 0;
    hero = (Hero *)savedataGetStatus(0, SAVE_DATA_HERO);
    for (slot = 0; slot < SCRIPT_PARTY_SIZE; slot++) {
        if (pokemonCheckValid(heroBiosGetPokemonPtr(hero, slot))) {
            count++;
        }
    }
    return (u16)count;
}

int scriptFloorCharSetPos(unsigned long index, float x, float y, float z)
{
    GSvec pos;
    pos.x = x;
    pos.y = y;
    pos.z = z;
    floorCharacterBiosSetPos(floorCharacterBiosGetCurrentPtr(index), &pos);
    return 1;
}

int scriptFloorCharSetDisp(unsigned long index, unsigned long visible)
{
    floorCharacterBiosSetVisibility(floorCharacterBiosGetCurrentPtr(index), (bool)visible);
    return 1;
}

int scriptIsTrigerPush(void)
{
    int result = 0;
    if (GSinputButtonsPressed(GS_INPUT_PORT_1) & SCRIPT_BUTTON_MASK) {
        result = 1;
    }
    return result;
}

int scriptIsButtonPush(void)
{
    int result = scriptIsMoveButtonPush();
    if (GSinputButtonsPressed(GS_INPUT_PORT_1) & SCRIPT_BUTTON_MASK) {
        result = 1;
    }
    return result;
}

int scriptIsMoveButtonPush(void)
{
    int result = 0;
    if (GSinputButtonsPressed(GS_INPUT_PORT_1) & SCRIPT_DPAD_MASK) {
        result = 1;
    }
    if (ABS(GSinputGetLeftStickXData(GS_INPUT_PORT_1, 0)) > SCRIPT_STICK_DEADZONE) {
        result = 1;
    }
    if (ABS(GSinputGetLeftStickYData(GS_INPUT_PORT_1, 0)) > SCRIPT_STICK_DEADZONE) {
        result = 1;
    }
    return result;
}
}
