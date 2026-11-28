#include <types.h>
#include <app/camera/camera.h>
#include <camera.h>
#include <battleGrid.h>

#include <app/camera/CameraType.h>
#include <app/camera/CameraWork.h>
#include <dolphin/os/OSFastCast.h>
#include <fightFloor.h>
#include <fightPokemon.h>
#include <GSAPI/GSvec/GSvec.h>
#include <GSgfxVideo.h>
#include <GSmath.h>
#include <GSpart.h>
#include <GSres.h>
#include <GSvec.h>
#include <floorBios.h>
#include <hsdRandom.h>
#include <math.h>
#include <ModelSequence.h>
#include <NullSequence.h>
#include <wazaSequence.h>
#include <wazaSequenceCamera.h>

WazaSequence* gActiveWazaSequenceCamera;

u8 gBattleCameraSimpleMode;

u8 gBattleCameraState;

u8 gBattleCameraEnabled;

f32 gLoopCameraWaitTime = 3.0f;

s32 gLastSelectedIndex = -1;

void _battleCameraStartRandom(ModelSequence *model);
void _battleCameraUpdateWaza(void);

extern "C" void battleCameraDisable(void)
{
    gBattleCameraEnabled = 0;
}

extern "C" u8 battleCameraIsSimple(void)
{
    return gBattleCameraSimpleMode;
}

extern "C" void battleCameraDoFull(void)
{
    gBattleCameraSimpleMode = 0;
}

extern "C" void battleCameraDoSimple(void)
{
    gBattleCameraSimpleMode = 1;
}

enum BattleCameraState {
    BATTLE_CAMERA_STATE_IDLE,
    BATTLE_CAMERA_STATE_MOVING,
    BATTLE_CAMERA_STATE_WAZA,
    BATTLE_CAMERA_STATE_RESTART
};

enum BattleCameraShot {
    BATTLE_CAMERA_SHOT_FRONT_SWEEP,
    BATTLE_CAMERA_SHOT_RIGHT_SWEEP,
    BATTLE_CAMERA_SHOT_LEFT_SWEEP,
    BATTLE_CAMERA_SHOT_TRAINER_DIAGONAL,
    BATTLE_CAMERA_SHOT_FOE_DIAGONAL,
    BATTLE_CAMERA_SHOT_SIDE_CLOSE,
    BATTLE_CAMERA_SHOT_SIDE_PASS,
    BATTLE_CAMERA_SHOT_FRONT_PASS,
    BATTLE_CAMERA_SHOT_HIGH_PASS,
    BATTLE_CAMERA_SHOT_LOW_PASS,
    BATTLE_CAMERA_SHOT_WAZA_APPROACH,
    BATTLE_CAMERA_SHOT_WAZA_ORBIT,
    BATTLE_CAMERA_SHOT_NONE
};

enum BattleCameraFovShot {
    BATTLE_CAMERA_FOV_HOLD,
    BATTLE_CAMERA_FOV_ZOOM_IN,
    BATTLE_CAMERA_FOV_ZOOM_OUT
};

static const int BATTLE_CAMERA_SHOT_COUNT_STANDARD = 10;
static const int BATTLE_CAMERA_SHOT_COUNT_EXTENDED = 12;
static const int BATTLE_CAMERA_FOV_COUNT = 3;

extern "C" void battleCameraInit(RoomData *floor)
{
    gBattleCameraState = BATTLE_CAMERA_STATE_IDLE;
    gActiveWazaSequenceCamera = NULL;
    gLastSelectedIndex = -1;
    gLoopCameraWaitTime = 3.0f;
    gBattleCameraSimpleMode = 0;
    gBattleCameraEnabled = floor != NULL &&
                           floorDataBiosGetFloorKind(floor) == FLOOR_KIND_FIGHT;
}

static inline void battleCameraFinishShot(void)
{
    battleGridResetModelVisibilityFlags();
    cameraMoveStop();
    cameraSetOffsetPosition(&zeroVector);
    cameraSetOffsetRotation(&zeroVector);
    cameraSetOffsetScale(&unitScaleVector);
    cameraSetMirrorFlag(0);
    switch (gBattleCameraState) {
    case BATTLE_CAMERA_STATE_WAZA:
        if (wazaSequenceSysIsValidWaza(gActiveWazaSequenceCamera) &&
            gActiveWazaSequenceCamera->cameraID != 0)
            cameraStopAnime();
        gActiveWazaSequenceCamera = NULL;
        gBattleCameraState = BATTLE_CAMERA_STATE_IDLE;
        break;
    case BATTLE_CAMERA_STATE_MOVING:
        gBattleCameraState = BATTLE_CAMERA_STATE_RESTART;
        break;
    case BATTLE_CAMERA_STATE_RESTART:
        gBattleCameraState = BATTLE_CAMERA_STATE_IDLE;
        break;
    }
}

extern "C" void battleCameraUpdate(void)
{
    switch (gBattleCameraState) {
    case BATTLE_CAMERA_STATE_WAZA:
        _battleCameraUpdateWaza();
        break;
    case BATTLE_CAMERA_STATE_MOVING:
        if (cameraMoveEndCheckSpecial(0))
            break;
        battleCameraFinishShot();
        break;
    case BATTLE_CAMERA_STATE_RESTART:
        battleCameraStartRandom(gBattleCameraSimpleMode);
        break;
    }
}

extern "C" void battleCameraStop(void)
{
    battleCameraFinishShot();
}

extern "C" void battleCameraStartRandom(s32 simpleMode)
{
    s32 numPokemons = gBattleGrid.pokemonNum;
    s32 i, j;
    s32 selectedIndex;
    s32 modelIndex;

    if (!gBattleCameraEnabled)
        return;
    if (gBattleCameraState == BATTLE_CAMERA_STATE_MOVING)
        return;
    if (numPokemons == 0) {
        _battleCameraStartRandom(NULL);
        return;
    }
    if (numPokemons == 1) {
        selectedIndex = 0;
    } else {
        selectedIndex = (u16)HSD_Rand() % numPokemons;
        while (selectedIndex == gLastSelectedIndex)
            selectedIndex = (u16)HSD_Rand() % numPokemons;
    }
    gLastSelectedIndex = selectedIndex;
    modelIndex = 0;
    battleGridPosition *position = gBattleGrid.position;
    for (i = 0; i < 4; i++, position++) {
        if (position->trainerSequence != NULL) {
            for (j = 0; j < 2; j++) {
                if (position->pokemonSequence[j] != NULL) {
                    if (modelIndex == gLastSelectedIndex) {
                        _battleCameraStartRandom(position->pokemonSequence[j]);
                        gLoopCameraWaitTime = 3.0f;
                        return;
                    }
                    modelIndex++;
                }
            }
        }
    }
}
void _battleCameraStartRandom(ModelSequence *model)
{
    static u8 old_pos_pattern[2] = {BATTLE_CAMERA_SHOT_NONE, BATTLE_CAMERA_SHOT_NONE};
    u8 nonTrainerActive;
    u8 pattern;
    bool shotUnavailable;
    bool hasTrainer;
    int flags;
    hasTrainer = (u8)fightFloor_GetTrainer(0) != 0;
    nonTrainerActive = fightPokemonGetNonTrainerPokemonIsActiveFlag();
    flags = 0;

    if (!gBattleCameraEnabled)
        return;

    if (!wazaSequenceSysIsValidSequence(model) || !model->visible)
        model = NULL;
    battleGridResetModelVisibilityFlags();
    cameraMoveStop();
    cameraSetOffsetPosition(&zeroVector);
    cameraSetOffsetRotation(&zeroVector);
    cameraSetOffsetScale(&unitScaleVector);
    cameraSetMirrorFlag(0);

    switch (gBattleCameraState) {
    case BATTLE_CAMERA_STATE_WAZA:
        if (wazaSequenceSysIsValidWaza(gActiveWazaSequenceCamera) &&
            gActiveWazaSequenceCamera->cameraID != 0)
            cameraStopAnime();
        gActiveWazaSequenceCamera = NULL;
    case BATTLE_CAMERA_STATE_IDLE:
    case BATTLE_CAMERA_STATE_MOVING:
    case BATTLE_CAMERA_STATE_RESTART:
    default:
        break;
    }
    gBattleCameraState = BATTLE_CAMERA_STATE_MOVING;

    shotUnavailable = true;
    while (shotUnavailable) {
        int patternCount = (model == NULL || !model->useExtendedWazaCameraShots)
                               ? BATTLE_CAMERA_SHOT_COUNT_STANDARD
                               : BATTLE_CAMERA_SHOT_COUNT_EXTENDED;
        pattern = (u16)HSD_Rand() % patternCount;
        if (pattern != old_pos_pattern[0] && pattern != old_pos_pattern[1])
            shotUnavailable = false;
        if (!hasTrainer && pattern == BATTLE_CAMERA_SHOT_TRAINER_DIAGONAL)
            shotUnavailable = true;
    }
    old_pos_pattern[1] = old_pos_pattern[0];
    old_pos_pattern[0] = pattern;

    if (model && !model->useExtendedWazaCameraShots) {
        switch (battleGridGetNumPokemonsForTrainer(model)) {
        case 1:
            flags = WAZA_CAMERA_YAW_SIDE_FULL;
            break;
        case 2:
            flags = WAZA_CAMERA_YAW_FRONT;
            break;
        }
    }

    wazaSequenceCameraParams params;
    if (model)
        _wazaSequenceCameraCalculateParams(model, flags, &params);

    GSvec cameraPosition, startPosition, endPosition, target;
    f32 scale, distance, otherDistance, startDistance, yaw, endDistance, height, rotationY, random;
    f32 range, minStartFov, maxStartFov, minEndFov, maxEndFov, startFov, endFov;

    switch (pattern) {
    case BATTLE_CAMERA_SHOT_FRONT_SWEEP:
        target.set(0.0f, 0.0f, 0.0f);
        startPosition.set(-20.0f, 27.5f, 110.0f);
        endPosition.set(20.0f, 27.5f, 110.0f);
        scale = battleGridGetUnscaledDistance(1);
        scale = battleGridGetDistance(1) / scale;
        PSVECScale(&startPosition, &startPosition, scale);
        PSVECScale(&endPosition, &endPosition, scale);
        if (HSD_Randf() < 0.5f) {
            cameraSetType(CAMERA_FIXED_LOOK_AT);
            cameraSetPosition(&startPosition);
            cameraMovePosition(CAMERA_FIXED_LOOK_AT, &endPosition, 4.0f);
            cameraSetFov(60.0f);
            cameraSetTargetPos(&target);
            cameraSetTargetOfs(&zeroVector);
            return;
        } else {
            cameraSetType(CAMERA_FIXED_LOOK_AT);
            cameraSetPosition(&endPosition);
            cameraMovePosition(CAMERA_FIXED_LOOK_AT, &startPosition, 4.0f);
            cameraSetFov(60.0f);
            cameraSetTargetPos(&target);
            cameraSetTargetOfs(&zeroVector);
            return;
        }
    case BATTLE_CAMERA_SHOT_RIGHT_SWEEP:
        target.set(0.0f, 0.0f, 0.0f);
        startPosition.set(110.0f, 27.5f, 0.0f);
        endPosition.set(110.0f, 27.5f, 20.0f);
        scale = battleGridGetUnscaledDistance(1);
        scale = battleGridGetDistance(1) / scale;
        PSVECScale(&startPosition, &startPosition, scale);
        PSVECScale(&endPosition, &endPosition, scale);
        if (HSD_Randf() < 0.5f) {
            cameraSetType(CAMERA_FIXED_LOOK_AT);
            cameraSetPosition(&startPosition);
            cameraMovePosition(CAMERA_FIXED_LOOK_AT, &endPosition, 2.5f);
            cameraSetFov(60.0f);
            cameraSetTargetPos(&target);
            cameraSetTargetOfs(&zeroVector);
            return;
        } else {
            cameraSetType(CAMERA_FIXED_LOOK_AT);
            cameraSetPosition(&endPosition);
            cameraMovePosition(CAMERA_FIXED_LOOK_AT, &startPosition, 2.5f);
            cameraSetFov(60.0f);
            cameraSetTargetPos(&target);
            cameraSetTargetOfs(&zeroVector);
            return;
        }
    case BATTLE_CAMERA_SHOT_LEFT_SWEEP:
        target.set(0.0f, 0.0f, 0.0f);
        startPosition.set(-110.0f, 27.5f, 20.0f);
        endPosition.set(-110.0f, 27.5f, 0.0f);
        scale = battleGridGetUnscaledDistance(1);
        scale = battleGridGetDistance(1) / scale;
        PSVECScale(&startPosition, &startPosition, scale);
        PSVECScale(&endPosition, &endPosition, scale);
        if (HSD_Randf() < 0.5f) {
            cameraSetType(CAMERA_FIXED_LOOK_AT);
            cameraSetPosition(&startPosition);
            cameraMovePosition(CAMERA_FIXED_LOOK_AT, &endPosition, 2.5f);
            cameraSetFov(60.0f);
            cameraSetTargetPos(&target);
            cameraSetTargetOfs(&zeroVector);
            return;
        } else {
            cameraSetType(CAMERA_FIXED_LOOK_AT);
            cameraSetPosition(&endPosition);
            cameraMovePosition(CAMERA_FIXED_LOOK_AT, &startPosition, 2.5f);
            cameraSetFov(60.0f);
            cameraSetTargetPos(&target);
            cameraSetTargetOfs(&zeroVector);
            return;
        }
    case BATTLE_CAMERA_SHOT_TRAINER_DIAGONAL:
        target.set(0.0f, 0.0f, 0.0f);
        startPosition.set(-65.0f, 27.5f, 100.0f);
        endPosition.set(-100.0f, 27.5f, 65.0f);
        scale = battleGridGetUnscaledDistance(1);
        scale = battleGridGetDistance(1) / scale;
        PSVECScale(&startPosition, &startPosition, scale);
        PSVECScale(&endPosition, &endPosition, scale);
        if (HSD_Randf() < 0.5f) {
            cameraSetType(CAMERA_FIXED_LOOK_AT);
            cameraSetPosition(&startPosition);
            cameraMovePosition(CAMERA_FIXED_LOOK_AT, &endPosition, 4.0f);
            cameraSetFov(60.0f);
            cameraSetTargetPos(&target);
            cameraSetTargetOfs(&zeroVector);
            return;
        } else {
            cameraSetType(CAMERA_FIXED_LOOK_AT);
            cameraSetPosition(&endPosition);
            cameraMovePosition(CAMERA_FIXED_LOOK_AT, &startPosition, 4.0f);
            cameraSetFov(60.0f);
            cameraSetTargetPos(&target);
            cameraSetTargetOfs(&zeroVector);
            return;
        }
    case BATTLE_CAMERA_SHOT_FOE_DIAGONAL:
        target.set(0.0f, 0.0f, 0.0f);
        startPosition.set(100.0f, 27.5f, 65.0f);
        endPosition.set(65.0f, 27.5f, 100.0f);
        scale = battleGridGetUnscaledDistance(1);
        scale = battleGridGetDistance(1) / scale;
        PSVECScale(&startPosition, &startPosition, scale);
        PSVECScale(&endPosition, &endPosition, scale);
        if (HSD_Randf() < 0.5f) {
            cameraSetType(CAMERA_FIXED_LOOK_AT);
            cameraSetPosition(&startPosition);
            cameraMovePosition(CAMERA_FIXED_LOOK_AT, &endPosition, 4.0f);
            cameraSetFov(60.0f);
            cameraSetTargetPos(&target);
            cameraSetTargetOfs(&zeroVector);
            return;
        } else {
            cameraSetType(CAMERA_FIXED_LOOK_AT);
            cameraSetPosition(&endPosition);
            cameraMovePosition(CAMERA_FIXED_LOOK_AT, &startPosition, 4.0f);
            cameraSetFov(60.0f);
            cameraSetTargetPos(&target);
            cameraSetTargetOfs(&zeroVector);
            return;
        }
    case BATTLE_CAMERA_SHOT_SIDE_CLOSE:
        if ((hasTrainer || nonTrainerActive) && HSD_Randf() < 0.5f)
            scale = -1.0f;
        else
            scale = 1.0f;
        distance = battleGridGetDistance(1);
        target.set(-distance * scale, 5.0f, 0.0f);
        startPosition.set(distance * scale, 5.0f, distance);
        endPosition.set(0.2f * distance * scale, 5.0f, distance);
        random = HSD_Randf();
        cameraSetType(CAMERA_FIXED_LOOK_AT);
        cameraSetPosition(&startPosition);
        cameraMovePosition(CAMERA_FIXED_LOOK_AT, &endPosition, 3.0f + random);
        cameraSetFov(40.0f);
        cameraSetTargetPos(&target);
        cameraSetTargetOfs(&zeroVector);
        return;
    case BATTLE_CAMERA_SHOT_SIDE_PASS:
        scale = HSD_Randf() < 0.5f ? -1.0f : 1.0f;
        distance = battleGridGetDistance(1);
        otherDistance = battleGridGetDistance(0);
        target.set(-otherDistance * scale, 0.0f, 0.0f);
        startPosition.set(scale * (distance + otherDistance), 5.0f, 0.7f * distance);
        endPosition.set(scale * (distance + otherDistance), 5.0f, 0.7f * -distance);
        random = HSD_Randf();
        cameraSetType(CAMERA_FIXED_LOOK_AT);
        cameraSetPosition(&startPosition);
        cameraMovePosition(CAMERA_FIXED_LOOK_AT, &endPosition, 3.0f + random);
        cameraSetFov(30.0f);
        cameraSetTargetPos(&target);
        cameraSetTargetOfs(&zeroVector);
        return;
    case BATTLE_CAMERA_SHOT_FRONT_PASS:
        if ((hasTrainer || nonTrainerActive) && HSD_Randf() < 0.5f)
            scale = -1.0f;
        else
            scale = 1.0f;
        distance = battleGridGetDistance(1);
        otherDistance = battleGridGetDistance(0);
        target.set(-otherDistance * scale, 5.0f, 0.0f);
        startPosition.set(0.0f, 5.0f, 0.7f * distance);
        endPosition.set(0.0f, 5.0f, 0.7f * -distance);
        random = HSD_Randf();
        cameraSetType(CAMERA_FIXED_LOOK_AT);
        cameraSetPosition(&startPosition);
        cameraMovePosition(CAMERA_FIXED_LOOK_AT, &endPosition, 3.0f + random);
        cameraSetFov(60.0f);
        cameraSetTargetPos(&target);
        cameraSetTargetOfs(&zeroVector);
        return;
    case BATTLE_CAMERA_SHOT_HIGH_PASS: {
        f32 nearY = 2.0f * HSD_Randf() + 5.0f;
        f32 farY = 2.0f * HSD_Randf() + 5.0f;
        f32 chance = HSD_Randf();
        if (chance < 0.5f)
            nearY *= -1.0f;
        else
            farY *= -1.0f;
        scale = HSD_Randf() < 0.5f ? -1.0f : 1.0f;
        distance = battleGridGetDistance(1);
        otherDistance = battleGridGetDistance(0);
        target.set(-distance * scale, 0.0f, 0.0f);
        startPosition.set(scale * (distance + otherDistance), 5.0f, nearY);
        endPosition.set(scale * (distance + otherDistance), 20.0f, farY);
        random = HSD_Randf();
        cameraSetType(CAMERA_FIXED_LOOK_AT);
        cameraSetPosition(&startPosition);
        cameraMovePosition(CAMERA_FIXED_LOOK_AT, &endPosition, 3.0f + random);
        cameraSetFov(20.0f);
        cameraSetTargetPos(&target);
        cameraSetTargetOfs(&zeroVector);
        return;
    }
    case BATTLE_CAMERA_SHOT_LOW_PASS:
        scale = HSD_Randf() < 0.5f ? -1.0f : 1.0f;
        distance = battleGridGetDistance(1);
        otherDistance = battleGridGetDistance(0);
        target.set(-otherDistance * scale, 5.0f, 0.0f);
        startPosition.set(scale * (distance + otherDistance), 2.0f, 0.25f * distance);
        endPosition.set(scale * (distance + otherDistance), 2.0f, 0.25f * -distance);
        random = HSD_Randf();
        cameraSetType(CAMERA_FIXED_LOOK_AT);
        cameraSetPosition(&startPosition);
        cameraMovePosition(CAMERA_FIXED_LOOK_AT, &endPosition, 3.0f + random);
        cameraSetFov(15.0f);
        cameraSetTargetPos(&target);
        cameraSetTargetOfs(&zeroVector);
        return;
    case BATTLE_CAMERA_SHOT_WAZA_APPROACH: {
        random = HSD_Randf();
        {
            f32 span = params.maxDistance - params.minDistance;
            startDistance = params.minDistance + span * random;
        }
        random = HSD_Randf();
        {
            f32 span = params.maxDistance - params.minDistance;
            endDistance = params.minDistance + span * random;
        }
        if (startDistance < endDistance) {
            f32 swapDistance = endDistance;
            endDistance = startDistance;
            startDistance = swapDistance;
        }
        random = HSD_Randf();
        {
            f32 span = params.maxHeight - params.minHeight;
            height = params.minHeight + span * random;
        }
        if (model->flipWazaCameraYaw) {
            random = HSD_Randf();
            {
                f32 span = params.maxYawOffset - params.minYawOffset;
                yaw = rotationY = (params.yaw - params.minYawOffset) - span * random;
            }
        } else {
            random = HSD_Randf();
            {
                f32 span = params.maxYawOffset - params.minYawOffset;
                yaw = rotationY = (params.yaw + params.minYawOffset) + span * random;
            }
        }
        break;
    }
    case BATTLE_CAMERA_SHOT_WAZA_ORBIT:
        random = HSD_Randf();
        {
            f32 span = params.maxDistance - params.minDistance;
            startDistance = endDistance = params.minDistance + span * random;
        }
        random = HSD_Randf();
        {
            f32 span = params.maxHeight - params.minHeight;
            height = params.minHeight + span * random;
        }
        if (model->flipWazaCameraYaw) {
            random = HSD_Randf();
            {
                f32 span = params.maxYawOffset - params.minYawOffset;
                yaw = (params.yaw - params.minYawOffset) - span * random;
            }
            random = HSD_Randf();
            {
                f32 span = params.maxYawOffset - params.minYawOffset;
                rotationY = (params.yaw - params.minYawOffset) - span * random;
            }
        } else {
            random = HSD_Randf();
            {
                f32 span = params.maxYawOffset - params.minYawOffset;
                yaw = (params.yaw + params.minYawOffset) + span * random;
            }
            random = HSD_Randf();
            {
                f32 span = params.maxYawOffset - params.minYawOffset;
                rotationY = (params.yaw + params.minYawOffset) + span * random;
            }
        }
        break;
    default:
        random = HSD_Randf();
        {
            f32 span = params.maxDistance - params.minDistance;
            startDistance = endDistance = params.minDistance + span * random;
        }
        random = HSD_Randf();
        {
            f32 span = params.maxHeight - params.minHeight;
            height = params.minHeight + span * random;
        }
        if (model->flipWazaCameraYaw) {
            random = HSD_Randf();
            {
                f32 span = params.maxYawOffset - params.minYawOffset;
                yaw = rotationY = (params.yaw - params.minYawOffset) - span * random;
            }
        } else {
            random = HSD_Randf();
            {
                f32 span = params.maxYawOffset - params.minYawOffset;
                yaw = rotationY = (params.yaw + params.minYawOffset) + span * random;
            }
        }
        break;
    }

    range = sqrtf(startDistance * startDistance + height * height);
    _wazaSequenceCameraGetFOVRange(&params, &minStartFov, &maxStartFov, range);
    range = sqrtf(endDistance * endDistance + height * height);
    _wazaSequenceCameraGetFOVRange(&params, &minEndFov, &maxEndFov, range);

    u8 fovPattern = (u16)HSD_Rand() % BATTLE_CAMERA_FOV_COUNT;
    switch (fovPattern) {
    case BATTLE_CAMERA_FOV_ZOOM_IN:
        random = HSD_Randf();
        {
            f32 span = maxStartFov - minStartFov;
            startFov = minStartFov + span * random;
        }
        random = HSD_Randf();
        {
            f32 span = maxEndFov - minEndFov;
            endFov = minEndFov + span * random;
        }
        if (startFov < endFov) {
            f32 savedFov = endFov;
            endFov = startFov;
            startFov = savedFov;
        }
        break;
    case BATTLE_CAMERA_FOV_ZOOM_OUT:
        random = HSD_Randf();
        {
            f32 span = maxStartFov - minStartFov;
            startFov = minStartFov + span * random;
        }
        random = HSD_Randf();
        {
            f32 span = maxEndFov - minEndFov;
            endFov = minEndFov + span * random;
        }
        if (startFov > endFov) {
            f32 savedFov = endFov;
            endFov = startFov;
            startFov = savedFov;
        }
        break;
    case BATTLE_CAMERA_FOV_HOLD:
    default:
        random = HSD_Randf();
        {
            f32 span = maxStartFov - minStartFov;
            startFov = endFov = minStartFov + span * random;
        }
        break;
    }

    f32 duration = 3.0f + HSD_Randf();
    cameraMoveStop();
    cameraSetType(CAMERA_OFFSET);
    cameraLockYTarget(1);
    GSmodel *modelData = model->model;
    u32 resourceId = model->resourceId;
    s32 part = modelData ? GSmodelCenterNull(modelData) : 0;
    cameraSetTargetExt(WAZA_SEQUENCE_RESOURCE_GROUP_EFFECT, resourceId, part);
    cameraRefreshTargetPos();
    cameraSetTargetExt(CAMERA_DEFAULT_GROUP, CAMERA_DEFAULT_GROUP, CAMERA_NO_PART);
    cameraSetDistance(startDistance);
    cameraSetHeight(height);
    cameraSetRotY(yaw);
    cameraSetFov(startFov);
    cameraUpdate();

    cameraGetPosition(&cameraPosition);
    cameraGetTargetPos(&target);
    PSVECSubtract(&cameraPosition, &target, &cameraPosition);
    cameraPosition.y = 0.0f;
    PSVECScale(&cameraPosition, &cameraPosition, endDistance / startDistance);
    cameraPosition.y = height;
    PSVECAdd(&cameraPosition, &target, &cameraPosition);
    cameraMovePosition(CAMERA_OFFSET, &cameraPosition, duration);
    cameraMoveRotationXYZ(CAMERA_OFFSET, 0.0f, rotationY, 0.0f, duration);
    cameraMoveFov(CAMERA_OFFSET, endFov, duration);
    cameraMovePositionAcc(duration * (0.25f / GSgfxVideoGetVsyncRate()));
    cameraMoveRotationAcc(duration * (0.25f / GSgfxVideoGetVsyncRate()));
    cameraMoveFovAcc(duration * (0.25f / GSgfxVideoGetVsyncRate()));
}

void battleCameraStartWaza(WazaSequence *waza)
{
    ModelSequence *model;
    _GSmodel *modelData = NULL;
    GSvec rootPosition;
    GSvec position;
    GSvec rotation;
    GSvec scale;
    GSvec centerOffset;
    GSvec minimum;
    GSvec maximum;
    GSvec extendedShotPosition;
    GSvec defaultShotPosition;
    GSvec center;
    bool reverse = false;
    u32 shotFlags = 0;
    f32 durationScale = 1.0f;

    battleGridResetModelVisibilityFlags();
    cameraMoveStop();
    cameraSetOffsetPosition(&zeroVector);
    cameraSetOffsetRotation(&zeroVector);
    cameraSetOffsetScale(&unitScaleVector);
    cameraSetMirrorFlag(0);

    switch (gBattleCameraState) {
    case BATTLE_CAMERA_STATE_WAZA:
        if (wazaSequenceSysIsValidWaza(gActiveWazaSequenceCamera) &&
            gActiveWazaSequenceCamera->cameraID != 0)
            cameraStopAnime();
        gActiveWazaSequenceCamera = NULL;
        gBattleCameraState = BATTLE_CAMERA_STATE_IDLE;
        break;
    case BATTLE_CAMERA_STATE_MOVING:
        gBattleCameraState = BATTLE_CAMERA_STATE_RESTART;
        break;
    case BATTLE_CAMERA_STATE_RESTART:
        gBattleCameraState = BATTLE_CAMERA_STATE_IDLE;
        break;
    }

    if (wazaSequenceSysIsValidWaza(waza)) {
        model = ((ModelSequence *)waza->stage)->isModel == 1
                    ? (ModelSequence *)waza->stage
                    : NULL;

        if (model != NULL && model->model != NULL) {
            modelData = model->model;
            if (GSmodelIsRootNullAdded(modelData))
                GSmodelGetRootPosition(modelData, &rootPosition);
            else
                rootPosition.set(0.0f, 0.0f, 0.0f);

            gActiveWazaSequenceCamera = waza;
            gBattleCameraState = BATTLE_CAMERA_STATE_WAZA;

            if (model->flipWazaCameraYaw && !(waza->flags & WAZA_SEQUENCE_FLAG_MIRROR))
                reverse = true;

            if (waza->cameraID != 0 && GSresGetResource(WAZA_SEQUENCE_RESOURCE_GROUP_EFFECT, waza->cameraID) != NULL) {
                u32 mirrorFlag = 0;
                if (reverse)
                    mirrorFlag = CAMERA_MIRROR_Z;
                cameraPlayOffsetAnime(WAZA_SEQUENCE_RESOURCE_GROUP_EFFECT, waza->cameraID, 0, 0);
                if (waza->flags & WAZA_SEQUENCE_FLAG_ZERO_OFFSET) {
                    position.set(0.0f, 0.0f, 0.0f);
                    rotation.set(0.0f, 0.0f, 0.0f);
                    if (model->flipWazaCameraYaw && (waza->flags & WAZA_SEQUENCE_FLAG_FLIP_ROTATION))
                        rotation.y = M_PI;
                    if (waza->flags & WAZA_SEQUENCE_FLAG_NORMALISED_SCALE) {
                        battleGridGetNormalisedScale(&scale);
                        if (waza->flags & WAZA_SEQUENCE_FLAG_FORCE_SCALE_Y)
                            scale.y = 1.0f;
                    } else {
                        scale.set(1.0f, 1.0f, 1.0f);
                    }
                } else {
                    model->GetPosition(&position);
                    model->GetRotation(&rotation);
                    if (waza->flags & WAZA_SEQUENCE_FLAG_UNIT_SCALE) {
                        scale.x = scale.y = scale.z = 1.0f;
                    } else {
                        f32 modelScale = model->GetModelScale(true);
                        scale.x = scale.y = scale.z = modelScale;
                    }

                    if (waza->flags & WAZA_SEQUENCE_FLAG_CENTER_BOUNDS) {
                        GSbound *bound = GSmodelGetBound(modelData);
                        GSboundGetMinMax(bound, &minimum, &maximum, true, true, false, false);
                        PSVECAdd(&minimum, &maximum, &center);
                        centerOffset = center;
                        PSVECScale(&centerOffset, &centerOffset, 0.5f);
                        PSVECAdd(&position, &centerOffset, &position);
                    }

                    if (waza->category == WAZA_SEQUENCE_CATEGORY_DEFENSE && (model->wazaCameraFlags & MODEL_WAZA_CAMERA_ROOT_OFFSET_Y) == MODEL_WAZA_CAMERA_ROOT_OFFSET_Y)
                        position.y += rootPosition.y;
                }

                cameraSetMirrorFlag(mirrorFlag);
                cameraMoveStop();
                cameraSetOffsetPosition(&position);
                cameraSetOffsetRotation(&rotation);
                cameraSetOffsetScale(&scale);
                cameraUpdate();
                return;
            }

            if (model->useExtendedWazaCameraShots) {
                if (waza->flags & WAZA_SEQUENCE_FLAG_OVERVIEW) {
                    shotFlags = WAZA_CAMERA_YAW_FRONT_ANGLED;
                } else if (waza->flags & WAZA_SEQUENCE_FLAG_WIDE_FRAME) {
                    shotFlags = WAZA_CAMERA_YAW_THREE_QUARTER;
                } else if (waza->flags & WAZA_SEQUENCE_FLAG_TARGET_HEIGHT) {
                    model->GetPosition(&extendedShotPosition);
                    shotFlags = extendedShotPosition.z < 0.0f ? WAZA_CAMERA_YAW_THREE_QUARTER : WAZA_CAMERA_YAW_SIDE_APPROACH;
                }
            } else {
                switch (battleGridGetNumPokemonsForTrainer(model)) {
                case 1:
                    if (waza->flags & WAZA_SEQUENCE_FLAG_TARGET_HEIGHT)
                        shotFlags = WAZA_CAMERA_YAW_SIDE_FULL;
                    else
                        shotFlags = WAZA_CAMERA_YAW_SIDE;
                    break;
                case 2:
                    if (waza->flags & WAZA_SEQUENCE_FLAG_OVERVIEW)
                        shotFlags = WAZA_CAMERA_YAW_FRONT;
                    else
                        shotFlags = WAZA_CAMERA_YAW_FRONT_OFFSET;
                    /* fall through */
                default:
                    if (waza->flags & WAZA_SEQUENCE_FLAG_OVERVIEW) {
                        shotFlags = WAZA_CAMERA_YAW_FRONT_ANGLED;
                    } else if (waza->flags & WAZA_SEQUENCE_FLAG_WIDE_FRAME) {
                        shotFlags = WAZA_CAMERA_YAW_THREE_QUARTER;
                    } else if (waza->flags & WAZA_SEQUENCE_FLAG_TARGET_HEIGHT) {
                        model->GetPosition(&defaultShotPosition);
                        shotFlags = defaultShotPosition.z < 0.0f ? WAZA_CAMERA_YAW_THREE_QUARTER : WAZA_CAMERA_YAW_SIDE_APPROACH;
                    }
                    break;
                }
                durationScale = 2.0f;
            }

            if (waza->flags & WAZA_SEQUENCE_FLAG_CLOSE_FRAME)
                shotFlags |= WAZA_CAMERA_CLOSE;
            else if (waza->flags & WAZA_SEQUENCE_FLAG_MEDIUM_FRAME)
                shotFlags |= WAZA_CAMERA_MEDIUM;
            else if (waza->flags & WAZA_SEQUENCE_FLAG_WIDE_FRAME_ALT)
                shotFlags |= WAZA_CAMERA_WIDE;

            cameraMoveStop();
            cameraSetType(CAMERA_OFFSET);

            s32 part;
            u32 resourceId = model->resourceId;
            WazaSequence *activeWaza = gActiveWazaSequenceCamera;
            if (model->model == NULL) {
                part = 0;
            } else if (activeWaza != NULL) {
                TemplateExpFileHeader *tmpl = model->templates + model->motionType;
                if ((tmpl->flags & TEMPLATE_EXP_CAMERA_PART_OVERRIDE) ||
                    activeWaza->cameraPartIndex == WAZA_SEQUENCE_CAMERA_PART_CENTER)
                    part = GSmodelCenterNull(model->model);
                else
                    part = tmpl->cameraParts[activeWaza->cameraPartIndex];
            } else {
                part = GSmodelCenterNull(model->model);
            }

            cameraSetTargetExt(WAZA_SEQUENCE_RESOURCE_GROUP_EFFECT, resourceId, part);
            cameraRefreshTargetPos();
            cameraSetTargetExt(CAMERA_DEFAULT_GROUP, CAMERA_DEFAULT_GROUP, CAMERA_NO_PART);

            wazaSequenceCameraParams params;
            _wazaSequenceCameraCalculateParams(model, shotFlags, &params);
            _wazaSequenceCameraSelectMotion(model, waza, &params);
            _wazaSequenceCameraDoPosition(model, &params, durationScale, reverse);
            _wazaSequenceCameraDoFOV(model, &params, shotFlags, durationScale);
            cameraUpdate();
        }
    }
}

void _battleCameraUpdateWaza(void)
{
    ModelSequence *model;
    wazaSequenceCameraFov *fov = gFOVlist;
    u16 frame;
    u32 targetPart;

    if (!wazaSequenceSysIsValidWaza(gActiveWazaSequenceCamera))
        return;
    if (gActiveWazaSequenceCamera->cameraID != 0)
        return;

    model = (ModelSequence *)gActiveWazaSequenceCamera->stage;
    if (model->isModel == 1)
        model = (ModelSequence *)gActiveWazaSequenceCamera->stage;
    else
        model = NULL;

    frame = __OSf32tou16(GSgfxVideoGetLastRenderTime() + 0.5f);

    WazaSequence *activeWaza = gActiveWazaSequenceCamera;
    if (model->model == NULL) {
        targetPart = 0;
    } else {
        if (activeWaza != NULL) {
            TemplateExpFileHeader *tmpl = &model->templates[model->motionType];
            if ((tmpl->flags & TEMPLATE_EXP_CAMERA_PART_OVERRIDE) ||
                activeWaza->cameraPartIndex == WAZA_SEQUENCE_CAMERA_PART_CENTER)
                targetPart = GSmodelCenterNull(model->model);
            else
                targetPart = tmpl->cameraParts[activeWaza->cameraPartIndex];
        } else {
            targetPart = GSmodelCenterNull(model->model);
        }
    }

    if (!(gActiveWazaSequenceCamera->flags & WAZA_SEQUENCE_FLAG_SKIP_TARGET_OFFSET)) {
        GSpart *part = GSmodelGetPart(model->model, targetPart);
        if (part != NULL) {
            GSvec partPosition;
            GSvec modelPosition;
            GSpartGetTransform(part, &partPosition, NULL, NULL);
            model->NullSequence::GetPosition(&modelPosition);
            PSVECSubtract(&partPosition, &modelPosition, &partPosition);
            cameraMoveTargetOfs(CAMERA_OFFSET, &partPosition, 0.25f);
            GSpartFree(part);
        }
    }

    gCurrentFOVTime += (f32)frame / GSgfxVideoGetVsyncRate();

    for (int i = 0; i < 2; ++i, ++fov) {
        if (gCurrentFOVTime <= fov->startTime) {
            gCurrentFOV = fov->startFov;
            break;
        }
        if (gCurrentFOVTime <= fov->endTime) {
            f32 blend = (gCurrentFOVTime - fov->startTime) /
                        (fov->endTime - fov->startTime);
            gCurrentFOV = GSlerpGetLinearInterpolationFloat(fov->startFov, fov->endFov, blend);
            break;
        }
        gCurrentFOV = fov->endFov;
    }
    cameraSetFov(gCurrentFOV);
}
