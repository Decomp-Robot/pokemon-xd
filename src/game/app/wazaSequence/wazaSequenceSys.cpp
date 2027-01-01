#include <app/wazaSequence/wazaSequenceSys.h>
#include <ModelSequence.h>
#include <app/wazaSequence/partAnimData.h>
#include <NullSequence.h>
#include <sequence.h>
#include <wazaSequence.h>
#include <genericWzxIds.h>
#include <wazaWzxIds.h>
#include <dolphin/os/OSFastCast.h>
#include <GSmodel.h>
#include <GSsnd.h>
#include <GSres.h>
#include <GSparticle.h>
#include <GSAPI/GSfsys/GSfsys.h>
#include <GSlog.h>
#include <GScamera.h>
#include <GSgfxVideo.h>
#include <GSthread.h>
#include <app/floor/floorDataBios.h>
#include <string.h>

// Default scale and placement for stages that are not on the active list.
// Every sequence stage that is in use is linked into g_Sequences. The
// Sequence_ functions below read and place the stage that a battle move uses.
// A null stage leaves the result untouched; a non-null stage outside the list
// reads as a neutral placement, and requests to place it are ignored.

NullSequence *g_Sequences;
// Move that was started most recently, read back by the impact-point check.
WazaSequence *g_LastStartedWaza;

GSmodel *gCameraShakeModels[CAMERA_SHAKE_MODEL_COUNT] = { NULL };
_GSmodel *_modelShadowList[16];
_GSparticleBank *g_IceParticle;
_GSparticleBank *g_SleepParticle;
u32 _resource_id_count;
u32 _modelShadowCount;
GSlight *_modelShadowLight;
GSsndListener *g_SoundListener;
GSmodel *gCameraShakeModel;
bool wazaLayerChangeEnabled;


static inline bool isStageOnList(NullSequence *sequence)
{
    NullSequence *seq = g_Sequences;
    if (sequence == NULL) {
        return false;
    }
    while (seq != NULL) {
        if (seq == sequence) {
            return true;
        }
        seq = seq->next;
    }
    return false;
}

void Sequence_SetCamera(NullSequence *sequence, _GScamera *camera)
{
    if (sequence == NULL) {
        return;
    }
    if (isStageOnList(sequence)) {
        sequence->renderCamera = camera;
    }
}

void Sequence_SetLookTarget(NullSequence *sequence, NullSequence *target)
{
    ModelSequence *model;
    ModelSequence *targetModel;

    if (sequence == NULL) {
        return;
    }
    if (!isStageOnList(sequence)) {
        return;
    }
    model = (sequence->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)sequence : NULL;
    if (model == NULL || model->useExtendedWazaCameraShots) {
        return;
    }
    if (isStageOnList(target) && target != NULL) {
        targetModel = (target->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)target : NULL;
    } else {
        targetModel = NULL;
    }
    if (targetModel != NULL && !targetModel->useExtendedWazaCameraShots) {
        targetModel = NULL;
    }
    if (model->lookTargetEnabled) {
        model->lookTarget = targetModel;
    }
}

void Sequence_GetScale(NullSequence *sequence, GSvec *scale)
{
    if (sequence == NULL) {
        return;
    }
    if (!isStageOnList(sequence)) {
        scale->x = scale->y = scale->z = 1.0f;
    } else {
        sequence->GetScale(scale);
    }
}

void Sequence_GetRotation(NullSequence *sequence, GSvec *rotation)
{
    if (sequence == NULL) {
        return;
    }
    if (!isStageOnList(sequence)) {
        rotation->x = 0.0f;
        rotation->y = 0.0f;
        rotation->z = 0.0f;
    } else {
        sequence->GetRotation(rotation);
    }
}

void Sequence_GetPosition(NullSequence *sequence, GSvec *position)
{
    if (sequence == NULL) {
        return;
    }
    if (!isStageOnList(sequence)) {
        position->x = 0.0f;
        position->y = 0.0f;
        position->z = 0.0f;
    } else {
        sequence->GetPosition(position);
    }
}

void Sequence_SetScale(NullSequence *sequence, GSvec *scale)
{
    if (sequence == NULL) {
        return;
    }
    if (isStageOnList(sequence)) {
        sequence->SetScale(scale);
    }
}

void Sequence_SetRotation(NullSequence *sequence, GSvec *rotation)
{
    if (sequence == NULL) {
        return;
    }
    if (isStageOnList(sequence)) {
        sequence->SetRotation(rotation);
    }
}

void Sequence_SetPosition(NullSequence *sequence, GSvec *position)
{
    if (sequence == NULL) {
        return;
    }
    if (isStageOnList(sequence)) {
        sequence->SetPosition(position);
    }
}

u32 Sequence_GetPokemonRndVal(NullSequence *sequence)
{
    ModelSequence *model;

    if (sequence == NULL) {
        return 0;
    }
    if (!isStageOnList(sequence)) {
        return 0;
    }
    model = (sequence->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)sequence : NULL;
    if (model == NULL) {
        return 0;
    }
    return model->randomSeed;
}

bool Sequence_IsFlipped(NullSequence *sequence)
{
    ModelSequence *model;

    if (sequence == NULL) {
        return false;
    }
    if (!isStageOnList(sequence)) {
        return false;
    }
    model = (sequence->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)sequence : NULL;
    if (model == NULL) {
        return false;
    }
    return model->flipWazaCameraYaw;
}

void Sequence_SetFlipped(NullSequence *sequence, bool flipped)
{
    ModelSequence *model;

    if (sequence == NULL) {
        return;
    }
    if (!isStageOnList(sequence)) {
        return;
    }
    model = (sequence->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)sequence : NULL;
    if (model == NULL) {
        return;
    }
    model->flipWazaCameraYaw = flipped;
}

bool Sequence_IsRare(NullSequence *sequence)
{
    ModelSequence *model;

    if (sequence == NULL) {
        return false;
    }
    if (!isStageOnList(sequence)) {
        return false;
    }
    model = (sequence->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)sequence : NULL;
    if (model == NULL) {
        return false;
    }
    return model->shiny;
}

u8 Sequence_GetFlags(NullSequence *sequence)
{
    ModelSequence *model;

    if (sequence == NULL) {
        return 0;
    }
    if (!isStageOnList(sequence)) {
        return 0;
    }
    model = (sequence->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)sequence : NULL;
    if (model == NULL) {
        return 0;
    }
    return model->wazaCameraFlags;
}

u16 Sequence_GetID(NullSequence *sequence)
{
    if (sequence == NULL) {
        return 0;
    }
    if (!isStageOnList(sequence)) {
        return 0;
    }
    return sequence->modelID;
}

_GSmodel *Sequence_GetGSmodel(NullSequence *sequence)
{
    ModelSequence *model;

    if (sequence == NULL) {
        return NULL;
    }
    if (!isStageOnList(sequence)) {
        return NULL;
    }
    model = (sequence->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)sequence : NULL;
    if (model == NULL) {
        return NULL;
    }
    return model->model;
}

enum MODEL_SIZE_CLASS Sequence_GetModelSize(NullSequence *sequence)
{
    ModelSequence *model;

    if (sequence == NULL) {
        return MODEL_SIZE_CLASS_MEDIUM;
    }
    if (!isStageOnList(sequence)) {
        return MODEL_SIZE_CLASS_MEDIUM;
    }
    model = (sequence->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)sequence : NULL;
    if (model == NULL) {
        return MODEL_SIZE_CLASS_MEDIUM;
    }
    return (enum MODEL_SIZE_CLASS)model->modelSize;
}

void Sequence_SetDownFlag(NullSequence *sequence, bool downFlag)
{
    ModelSequence *model;

    if (sequence == NULL) {
        return;
    }
    if (!isStageOnList(sequence)) {
        return;
    }
    model = (sequence->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)sequence : NULL;
    if (model == NULL) {
        return;
    }
    model->wazaCameraFlags &= ~MODEL_WAZA_CAMERA_UP;
    if (downFlag) {
        model->wazaCameraFlags |= MODEL_WAZA_CAMERA_DOWN;
    } else {
        model->wazaCameraFlags &= MODEL_WAZA_CAMERA_DOWN;
    }
}

WazaSequence *Sequence_GetWaza(NullSequence *stage, u16 sequence, u16 category)
{
    if (stage == NULL) {
        return NULL;
    }
    if (!isStageOnList(stage)) {
        return NULL;
    }
    return stage->GetWaza(sequence, category);
}

void Sequence_FreeAllWaza(NullSequence *sequence)
{
    if (sequence == NULL) {
        return;
    }
    if (!isStageOnList(sequence)) {
        return;
    }
    sequence->FreeAllWaza();
}

void Sequence_Free(NullSequence *sequence)
{
    if (sequence == NULL) {
        return;
    }
    if (!isStageOnList(sequence)) {
        return;
    }
    delete sequence;
}

void Sequence_DoAnimation(NullSequence *sequence, int animation)
{
    ModelSequence *model;

    if (sequence == NULL) {
        return;
    }
    if (!isStageOnList(sequence)) {
        return;
    }
    model = (sequence->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)sequence : NULL;
    if (model == NULL) {
        return;
    }
    model->DoModelAnimation(animation);
}

void Sequence_Talk(NullSequence *sequence)
{
    ModelSequence *model;

    if (sequence == NULL) {
        return;
    }
    if (!isStageOnList(sequence)) {
        return;
    }
    model = (sequence->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)sequence : NULL;
    if (model == NULL) {
        return;
    }
    model->Talk();
}

void Sequence_CopyState(NullSequence *destination, NullSequence *source)
{
    ModelSequence *model;
    ModelSequence *sourceModel;

    if (destination == NULL) {
        return;
    }
    if (!isStageOnList(destination)) {
        return;
    }
    model = (destination->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)destination : NULL;
    if (model == NULL) {
        return;
    }
    if (!isStageOnList(source)) {
        sourceModel = NULL;
    } else {
        sourceModel = (source->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)source : NULL;
    }
    model->CopyState(sourceModel);
}

void Sequence_SetFlags(NullSequence *sequence, u8 flags)
{
    ModelSequence *model;

    if (sequence == NULL) {
        return;
    }
    if (!isStageOnList(sequence)) {
        return;
    }
    model = (sequence->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)sequence : NULL;
    if (model == NULL) {
        return;
    }
    model->SetFlags(flags);
}

void Sequence_SetDefaultFlags(NullSequence *sequence)
{
    ModelSequence *model;

    if (sequence == NULL) {
        return;
    }
    if (!isStageOnList(sequence)) {
        return;
    }
    model = (sequence->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)sequence : NULL;
    if (model == NULL) {
        return;
    }
    model->SetDefaultFlags();
}

void Sequence_ResetStatus(NullSequence *sequence, u8 status)
{
    ModelSequence *model;

    if (sequence == NULL) {
        return;
    }
    if (!isStageOnList(sequence)) {
        return;
    }
    model = (sequence->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)sequence : NULL;
    if (model == NULL) {
        return;
    }
    model->ResetStatus(status);
}

void Sequence_SetStatus(NullSequence *sequence, u8 status)
{
    ModelSequence *model;

    if (sequence == NULL) {
        return;
    }
    if (!isStageOnList(sequence)) {
        return;
    }
    model = (sequence->isModel == MODEL_SEQUENCE_TAG) ? (ModelSequence *)sequence : NULL;
    if (model == NULL) {
        return;
    }
    model->SetStatus(status);
}

void Sequence_SetVisibility(NullSequence *sequence, bool visible)
{
    if (sequence == NULL) {
        return;
    }
    if (!isStageOnList(sequence)) {
        return;
    }
    sequence->SetVisibility(visible);
}

ModelSequence *Sequence_LoadPokemon(u16 pkxDataId, u32 rnd, bool shiny)
{
    return New_ModelSequence(pkxDataId, rnd, shiny);
}

ModelSequence *Sequence_LoadTrainer(u16 trainerDataId)
{
    return New_ModelSequence(trainerDataId);
}

NullSequence *Sequence_CreateNull(void)
{
    return New_NullSequence();
}

// Resource group the camera-shake models are read into and released from.
#define CAMERA_SHAKE_RESOURCE_GROUP 1588

// Resource group holding the ice and sleep status particles.
#define STATUS_PARTICLE_RESOURCE_GROUP 1783

void _wazaSequenceSysCameraShakeInit(void);

extern "C" u32 wazaSequenceSysGetWazaGroupID(u16 wzxId, u16 category)
{
    u16 resourceIndex = wazaSequenceSysGetResourceID(NULL, wzxId, category, WAZA_SEQUENCE_VARIATION_DEFAULT);
    return resourceIndex != WAZA_RESOURCE_INDEX_NONE ? waza_resource_data[resourceIndex].groupID : 0;
}

u16 wazaSequenceSysGetResourceID(ModelSequence *sequence, u16 wzxId, u16 category, u8 variation)
{
    u16 start;
    u16 index;
    PokemonWazaWzxData *entry;

    if (category == WAZA_SEQUENCE_CATEGORY_NONE || category > WAZA_SEQUENCE_CATEGORY_GENERIC) {
        return WAZA_RESOURCE_INDEX_NONE;
    }

    if (sequence != NULL && sequence->useExtendedWazaCameraShots != 0) {
        int pkxDataId = sequence->modelID;
        u16 end;
        if (variation != WAZA_SEQUENCE_VARIATION_DEFAULT &&
            variation < WazaSequence::GetNumVariations(wzxId, category)) {
            switch (category) {
            case WAZA_SEQUENCE_CATEGORY_ATTACK:
                start = POKEMON_WAZA_WZX_EXT_ATTACK_BEGIN;
                end = POKEMON_WAZA_WZX_EXT_ATTACK_END;
                break;
            case WAZA_SEQUENCE_CATEGORY_DEFENSE:
                start = POKEMON_WAZA_WZX_EXT_DEFENSE_BEGIN;
                end = POKEMON_WAZA_WZX_EXT_DEFENSE_END;
                break;
            case WAZA_SEQUENCE_CATEGORY_SPECIAL:
                start = POKEMON_WAZA_WZX_EXT_SPECIAL_BEGIN;
                end = POKEMON_WAZA_WZX_EXT_SPECIAL_END;
                break;
            case WAZA_SEQUENCE_CATEGORY_GENERIC:
                start = POKEMON_WAZA_WZX_GENERIC_BEGIN;
                end = POKEMON_WAZA_WZX_GENERIC_END;
                variation = WAZA_SEQUENCE_VARIATION_DEFAULT;
                break;
            }
        } else {
            switch (category) {
            case WAZA_SEQUENCE_CATEGORY_ATTACK:
                start = POKEMON_WAZA_WZX_ATTACK_BEGIN;
                end = POKEMON_WAZA_WZX_ATTACK_END;
                break;
            case WAZA_SEQUENCE_CATEGORY_DEFENSE:
                start = POKEMON_WAZA_WZX_DEFENSE_BEGIN;
                end = POKEMON_WAZA_WZX_DEFENSE_END;
                break;
            case WAZA_SEQUENCE_CATEGORY_SPECIAL:
                start = POKEMON_WAZA_WZX_SPECIAL_BEGIN;
                end = POKEMON_WAZA_WZX_SPECIAL_END;
                break;
            case WAZA_SEQUENCE_CATEGORY_GENERIC:
                start = POKEMON_WAZA_WZX_GENERIC_BEGIN;
                end = POKEMON_WAZA_WZX_GENERIC_END;
                break;
            }
        }

        index = start;
        entry = &pokemon_waza_wzx_data[start];
        for (; index < end; index++, entry++) {
            if (entry->pkxDataId == pkxDataId && entry->wazaWzxId == wzxId &&
                entry->variation == variation) {
                return entry->resourceIndex;
            }
        }
    }

    if (category == WAZA_SEQUENCE_CATEGORY_GENERIC) {
        if (wzxId == GENERIC_WZX_ID_NONE || wzxId >= waza_generic_wzx_data_number) {
            return WAZA_RESOURCE_INDEX_NONE;
        }
        return waza_generic_wzx_data[wzxId];
    }

    u16 categoryIndex = category - WAZA_SEQUENCE_CATEGORY_ATTACK;
    if (wzxId == WAZA_WZX_ID_NONE || wzxId >= waza_wzx_data_number) {
        return WAZA_RESOURCE_INDEX_NONE;
    }

    u16 resourceIndex = waza_wzx_data[wzxId][categoryIndex];
    if (variation != WAZA_SEQUENCE_VARIATION_DEFAULT) {
        u16 index = 0;
        WazaExtWzxData *entry = &waza_ext_wzx_data[0];
        for (; index < waza_ext_wzx_data_number; index++, entry++) {
            if (entry->wazaWzxId == wzxId && entry->variation == variation) {
                u16 specificIndex = entry->resourceIndices[categoryIndex];
                if (specificIndex != WAZA_RESOURCE_INDEX_NONE) {
                    return specificIndex;
                }
                return resourceIndex;
            }
        }
    }
    return resourceIndex;
}

static inline f32 Unsigned16ToFloat(u16 value)
{
    f32 result;
    OSu16tof32(&value, &result);
    return result;
}

static inline GSmodel *_wazaSequenceSysLoadModel(void *resource)
{
    GSmodel *loadedModel;
    if (resource == NULL) {
        loadedModel = NULL;
    } else {
        loadedModel = GSmodelLoad((_HSD_SceneModelSet *)resource, NULL);
        if (loadedModel == NULL) {
            GSlogWrite("%s: couldn't load model", __FUNCTION__);
        } else {
            GSmodelSetVisibility(loadedModel, true);
            if (GSmodelCanAnimate(loadedModel) != 0) {
                GSmodelSetAnimIndex(loadedModel, 0);
                GSmodelSetAnimRate(loadedModel, 0.5f);
                GSmodelStartAnimation(loadedModel);
            }
            if (GSmodelCanTexAnimate(loadedModel) != 0) {
                GSmodelSetTexAnimIndex(loadedModel, 0);
                GSmodelSetTexAnimRate(loadedModel, 0.5f);
                GSmodelStartTexAnimation(loadedModel);
            }
        }
    }
    return loadedModel;
}

f32 wazaSequenceSysNullGetWazaTime(WazaSequence *waza, u8 type)
{
    u16 phaseCount;
    switch (waza->motionType) {
    case MODEL_MOTION_UNK1:
    case MODEL_MOTION_UNK2:
    case MODEL_MOTION_UNK3:
    case MODEL_MOTION_TRAINER_DAMAGE_REACTION:
    case MODEL_MOTION_UNK5:
    case MODEL_MOTION_UNK6:
    case MODEL_MOTION_UNK7:
    case MODEL_MOTION_UNK12:
    case MODEL_MOTION_UNK13:
    case MODEL_MOTION_UNK14:
    case MODEL_MOTION_UNK15:
        phaseCount = 4;
        break;
    case MODEL_MOTION_DEFENSE_FIRST:
    case MODEL_MOTION_DOWN:
        phaseCount = 3;
        break;
    case MODEL_MOTION_DEFENSE_SECOND:
        phaseCount = 5;
        break;
    case MODEL_MOTION_DEFAULT:
    case MODEL_MOTION_UNK11:
    case MODEL_MOTION_ALTERNATE_IDLE:
    default:
        phaseCount = 2;
        break;
    }

    f32 startTime = waza->startTime;
    if (type == -1) {
        return 0.0f;
    }
    if (type == 0) {
        return startTime;
    }
    if (type == 3 || type == 4) {
        return startTime + Unsigned16ToFloat(phaseCount - 1);
    }
    if (type == 1) {
        return 1.0f + startTime;
    }
    if (type == 2) {
        if (phaseCount > 2) {
            return startTime + Unsigned16ToFloat(phaseCount - 2);
        }
        return startTime + Unsigned16ToFloat(phaseCount - 1);
    }
    return 0.0f;
}

f32 wazaSequenceSysGetWazaTime(ModelSequence *sequence, WazaSequence *waza, u8 type)
{
    TemplateExpFileHeader *header = &sequence->templates[waza->motionType];
    f32 startTime = waza->startTime;

    if (type == -1) {
        return 0.0f;
    }
    if (type == 0) {
        return startTime;
    }
    if (type == 3 || type == 4) {
        return startTime + header->times[header->phaseCount - 1];
    }
    if (type == 1) {
        return startTime + header->times[1];
    }
    if (type == 2) {
        if (header->phaseCount > 2) {
            return startTime + header->times[header->phaseCount - 2];
        }
        return startTime + header->times[header->phaseCount - 1];
    }
    return 0.0f;
}

void wazaSequenceSysPartAnimationStart(GSmodel *model, PartAnimData *data)
{
    switch (data->kind) {
    case PART_ANIM_KIND_MODEL_TEXTURE:
        GSmodelLinkTexAnimToAnim(model, 0);
        GSmodelSetTexAnimIndex(model, data->animIndex);
        GSmodelSetTexAnimRate(model, 0.5f);
        GSmodelSetTexAnimType(model, GS_MODEL_ANIM_ONCE);
        GSmodelSetTexAnimFrame(model, 0.0f);
        GSmodelStartTexAnimation(model);
        break;
    case PART_ANIM_KIND_PART_TARGETS: {
        u8 i;
        u8 count = data->count;
        u8 *partIndices = data->partIndices;
        u8 *textureIndices = data->textureIndices;
        for (i = 0; i < count; i++, partIndices++, textureIndices++) {
            u8 partIndex = *partIndices;
            if (partIndex == 0xFF) {
                continue;
            }
            u8 textureIndex = *textureIndices;
            if (textureIndex == 0xFF) {
                GSmodelSetPartAnimIndex(model, partIndex, data->animIndex, 0, 0.0f);
            } else {
                GSmodelSetPartTexAnimIndex(model, partIndex, textureIndex, data->animIndex, 0, 0.0f);
            }
        }
        break;
    }
    }
}

_GSparticleBank *wazaSequenceSysGetSleepParticle(void)
{
    return g_SleepParticle;
}

_GSparticleBank *wazaSequenceSysGetIceParticle(void)
{
    return g_IceParticle;
}

extern "C" {

void wazaSequenceSysSetVisibilityAll(bool visible)
{
    NullSequence *stage = g_Sequences;
    while (stage != NULL) {
        stage->SetVisibility(visible);
        stage = stage->next;
    }
}

u16 wazaSequenceSysGetActiveWazaNum(void)
{
    u16 count = 0;
    NullSequence *stage = g_Sequences;
    while (stage != NULL) {
        WazaSequence *waza = stage->waza;
        while (waza != NULL) {
            bool active = waza->playing && !waza->stopRequested;
            if (active) {
                count++;
            }
            waza = waza->next;
        }
        stage = stage->next;
    }
    return count;
}

bool wazaSequenceSysLastWazaIsImpactPoint(u8 impactPoint)
{
    return g_LastStartedWaza != NULL ? g_LastStartedWaza->IsImpactPoint(impactPoint) : true;
}

void wazaSequenceSysFreeAllWazaExcept(NullSequence *stage, WazaSequence *keep)
{
    if (isStageOnList(stage)) {
        WazaSequence *waza = stage->waza;
        while (waza != NULL) {
            WazaSequence *next = waza->next;
            if (waza != keep) {
                delete waza;
            }
            waza = next;
        }
    }
}

void wazaSequenceSysFreeAllWaza(void)
{
    NullSequence *stage = g_Sequences;
    while (stage != NULL) {
        stage->FreeAllWaza();
        stage = stage->next;
    }
}

static inline void _wazaSequenceSysCameraShakeRelease(void)
{
    for (int i = 0; i < CAMERA_SHAKE_MODEL_COUNT; i++) {
        if (gCameraShakeModels[i] != NULL) {
            GSmodelFree(gCameraShakeModels[i]);
            gCameraShakeModels[i] = NULL;
        }
    }

    gCameraShakeModel = NULL;
    GSresFreeGroup(CAMERA_SHAKE_RESOURCE_GROUP);
    GSfsysFree(CAMERA_SHAKE_RESOURCE_GROUP);
}

void wazaSequenceSysRelease(void)
{
    NullSequence *stage = g_Sequences;
    while (stage != NULL) {
        NullSequence *next = stage->next;
        delete stage;
        stage = next;
    }
    g_Sequences = NULL;

    if (g_IceParticle != NULL || g_SleepParticle != NULL) {
        GSresFreeGroup(STATUS_PARTICLE_RESOURCE_GROUP);
        GSfsysFree(STATUS_PARTICLE_RESOURCE_GROUP);
        g_IceParticle = NULL;
        g_SleepParticle = NULL;
    }

    _wazaSequenceSysCameraShakeRelease();

    _modelShadowCount = 0;
    _modelShadowLight = NULL;
    memset(_modelShadowList, 0, _modelShadowCount * sizeof(*_modelShadowList));

    if (g_SoundListener != NULL) {
        GSsndFreeListener(g_SoundListener);
        g_SoundListener = NULL;
    }
}

bool wazaSequenceSysIsValidSequence(NullSequence *sequence)
{
    return isStageOnList(sequence);
}

bool wazaSequenceSysIsValidWaza(WazaSequence *sequence)
{
    NullSequence *stage = g_Sequences;
    if (sequence == NULL) {
        return false;
    }
    while (stage != NULL) {
        WazaSequence *waza = stage->waza;
        while (waza != NULL) {
            if (waza == sequence) {
                return true;
            }
            waza = waza->next;
        }
        stage = stage->next;
    }
    return false;
}

void wazaSequenceSysEnableLayerChange(void)
{
    wazaLayerChangeEnabled = true;
}

} // extern "C"

extern "C" void wazaSequenceSysInit(void)
{
    NullSequence *stage;
    void *resource;
    u32 group;
    RoomData *floor;
    u32 j;
    u32 lightID;
    _GScamera *camera = GScameraGetActiveCamera();
    stage = g_Sequences;
    while (stage != NULL) {
        NullSequence *next = stage->next;
        delete stage;
        stage = next;
    }
    g_Sequences = NULL;

    if (g_IceParticle != NULL || g_SleepParticle != NULL) {
        GSresFreeGroup(STATUS_PARTICLE_RESOURCE_GROUP);
        GSfsysFree(STATUS_PARTICLE_RESOURCE_GROUP);
        g_IceParticle = NULL;
        g_SleepParticle = NULL;
    }

    _wazaSequenceSysCameraShakeRelease();

    _modelShadowCount = 0;
    _modelShadowLight = NULL;
    memset(_modelShadowList, 0, _modelShadowCount * sizeof(*_modelShadowList));

    if (g_SoundListener != NULL) {
        GSsndFreeListener(g_SoundListener);
        g_SoundListener = NULL;
    }

    if (camera != NULL) {
        GSvec position;
        GSvec interest;
        GSvec up;
        GScameraGetPosition(camera, &position);
        GScameraGetLookAt(camera, &up, &interest);
        PSVECSubtract(&interest, &position, &interest);
        PSVECNormalize(&interest, &interest);
        g_SoundListener = GSsndCreateListenerParam((GSsndVec3 *)&position, (GSsndVec3 *)&zeroVector, (GSsndVec3 *)&interest, (GSsndVec3 *)&up, 250.0f, 250.0f, 360.0f, 0x7F);
    }

    floor = floorDataBiosGetCurrentPtr();
    group = mapGetGroupID(floor);
    switch (floorDataBiosGetFloorKind(floor)) {
    case FLOOR_KIND_FIGHT:
    case FLOOR_KIND_FIGHT_ALT:
        wazaLayerChangeEnabled = true;
        break;
    default:
        wazaLayerChangeEnabled = false;
        break;
    }

    u32 shadowCount = floorDataBiosGetShadowReciveNum(floor);
    if (shadowCount > 16) {
        shadowCount = 16;
    }
    _modelShadowCount = 0;
    for (j = 0; j < shadowCount; j++) {
        resource = GSresGetResource(group, floorDataBiosGetShadowReciveID(floor, j));
        if (resource != NULL) {
            _modelShadowList[_modelShadowCount++] = (_GSmodel *)resource;
        }
    }

    lightID = floorDataBiosGetShadowLightID(floor);
    if (lightID != 0) {
        _modelShadowLight = (GSlight *)GSresGetResource(group, lightID);
    }
}

static inline void *_wazaSequenceSysGetResourceWithRetry(unsigned long group, unsigned long resourceID)
{
    void *resource = GSresGetResource(group, resourceID);
    if (resource != NULL) {
        return resource;
    }
    GSfsysReadWait(group);
    return GSresGetResource(group, resourceID);
}

extern "C" void wazaSequenceSysInitExtras(void)
{
    g_IceParticle = (_GSparticleBank *)_wazaSequenceSysGetResourceWithRetry(STATUS_PARTICLE_RESOURCE_GROUP, 0x205D2400);
    g_SleepParticle = (_GSparticleBank *)_wazaSequenceSysGetResourceWithRetry(STATUS_PARTICLE_RESOURCE_GROUP, 0x11052400);

    _wazaSequenceSysCameraShakeInit();
}

void _wazaSequenceSysCameraShakeInit(void)
{
    GSmodel **model = gCameraShakeModels;
    GSmodel *loadedModel;
    void *resource;

    resource = _wazaSequenceSysGetResourceWithRetry(CAMERA_SHAKE_RESOURCE_GROUP, 0x102E1000);
    if (resource != NULL) {
        loadedModel = _wazaSequenceSysLoadModel(resource);
        *model = loadedModel;
        if (*model != NULL) {
            GSmodelSetVisibility(*model, false);
        }
        model++;
    }
    resource = _wazaSequenceSysGetResourceWithRetry(CAMERA_SHAKE_RESOURCE_GROUP, 0x102B1000);
    if (resource != NULL) {
        loadedModel = _wazaSequenceSysLoadModel(resource);
        *model = loadedModel;
        if (*model != NULL) {
            GSmodelSetVisibility(*model, false);
        }
        model++;
    }
    resource = _wazaSequenceSysGetResourceWithRetry(CAMERA_SHAKE_RESOURCE_GROUP, 0x10271000);
    if (resource != NULL) {
        loadedModel = _wazaSequenceSysLoadModel(resource);
        *model = loadedModel;
        if (*model != NULL) {
            GSmodelSetVisibility(*model, false);
        }
        model++;
    }
    resource = _wazaSequenceSysGetResourceWithRetry(CAMERA_SHAKE_RESOURCE_GROUP, 0x102C1000);
    if (resource != NULL) {
        loadedModel = _wazaSequenceSysLoadModel(resource);
        *model = loadedModel;
        if (*model != NULL) {
            GSmodelSetVisibility(*model, false);
        }
        model++;
    }
    resource = _wazaSequenceSysGetResourceWithRetry(CAMERA_SHAKE_RESOURCE_GROUP, 0x10281000);
    if (resource != NULL) {
        loadedModel = _wazaSequenceSysLoadModel(resource);
        *model = loadedModel;
        if (*model != NULL) {
            GSmodelSetVisibility(*model, false);
        }
        model++;
    }
    resource = _wazaSequenceSysGetResourceWithRetry(CAMERA_SHAKE_RESOURCE_GROUP, 0x10251000);
    if (resource != NULL) {
        loadedModel = _wazaSequenceSysLoadModel(resource);
        *model = loadedModel;
        if (*model != NULL) {
            GSmodelSetVisibility(*model, false);
        }
        model++;
    }
    resource = _wazaSequenceSysGetResourceWithRetry(CAMERA_SHAKE_RESOURCE_GROUP, 0x102D1000);
    if (resource != NULL) {
        loadedModel = _wazaSequenceSysLoadModel(resource);
        *model = loadedModel;
        if (*model != NULL) {
            GSmodelSetVisibility(*model, false);
        }
        model++;
    }
    resource = _wazaSequenceSysGetResourceWithRetry(CAMERA_SHAKE_RESOURCE_GROUP, 0x10291000);
    if (resource != NULL) {
        loadedModel = _wazaSequenceSysLoadModel(resource);
        *model = loadedModel;
        if (*model != NULL) {
            GSmodelSetVisibility(*model, false);
        }
        model++;
    }
    resource = _wazaSequenceSysGetResourceWithRetry(CAMERA_SHAKE_RESOURCE_GROUP, 0x10261000);
    if (resource != NULL) {
        loadedModel = _wazaSequenceSysLoadModel(resource);
        *model = loadedModel;
        if (*model != NULL) {
            GSmodelSetVisibility(*model, false);
        }
        model++;
    }
}

extern "C" u32 wazaSequenceSysGetResID(void)
{
    if (_resource_id_count == 0xFFFFFFFF) {
        _resource_id_count = 0;
    }
    return ++_resource_id_count;
}

extern "C" void wazaSequenceSysUpdate(void)
{
    f32 delta = GSgfxVideoGetLastRenderTime() / (f32)GSgfxVideoGetVsyncRate();

    WazaSequence *waza;
    NullSequence *stage = g_Sequences;
    while (stage != NULL) {
        waza = stage->waza;
        while (waza != NULL) {
            bool stop = waza->playing && waza->stopRequested;
            if (stop) {
                waza->ApplyStop();
            }
            waza = waza->next;
        }
        stage = stage->next;
    }

    NullSequence *sequence = g_Sequences;
    while (sequence != NULL) {
        sequence->Update(delta);
        sequence = sequence->next;
    }

    _GScamera *camera = GScameraGetActiveCamera();
    if (camera == NULL) {
        return;
    }
    GScameraLoadActiveCameraMatrix(GSGFX_LAYER_INVALID);

    GSvec position;
    GSvec interest;
    GSvec up;
    GScameraGetPosition(camera, &position);
    GScameraGetLookAt(camera, &up, &interest);
    PSVECSubtract(&interest, &position, &interest);
    PSVECNormalize(&interest, &interest);

    if (g_SoundListener != NULL) {
        GSsndUpdateListenerParam(g_SoundListener, (GSsndVec3 *)&position, (GSsndVec3 *)&interest, (GSsndVec3 *)&up);
    } else {
        g_SoundListener = GSsndCreateListenerParam((GSsndVec3 *)&position, (GSsndVec3 *)&zeroVector, (GSsndVec3 *)&interest, (GSsndVec3 *)&up, 250.0f, 250.0f, 360.0f, 0x7F);
    }
}

void wazaSequenceSysApplyStop(void)
{
    NullSequence *stage = g_Sequences;
    while (stage != NULL) {
        WazaSequence *waza = stage->waza;
        while (waza != NULL) {
            bool stop = waza->playing && waza->stopRequested;
            if (stop) {
                waza->ApplyStop();
            }
            waza = waza->next;
        }
        stage = stage->next;
    }
}

void wazaSequenceSysFreeSequenceResource(ModelSequence *sequence)
{
    if (sequence->resourceKey == 0) {
        return;
    }
    u16 group = sequence->resourceKey;

    NullSequence *stage = g_Sequences;
    int count = 0;
    while (stage != NULL) {
        ModelSequence *model = stage->isModel == MODEL_SEQUENCE_TAG ? (ModelSequence *)stage : NULL;
        if (model != NULL && group == model->resourceKey) {
            count++;
        }
        stage = stage->next;
    }

    if (count == 1) {
        while (GSfsysGetStatus(group) == 1) {
            GSthreadSwitch();
        }
        GSresFreeGroup(group);
        GSfsysFree(group);
    }
}

void wazaSequenceSysFreeWazaResource(WazaSequence *waza)
{
    if (waza->resourceGroupID == 0) {
        return;
    }
    u16 group = waza->resourceGroupID;

    NullSequence *stage = g_Sequences;
    WazaSequence *other;
    int count = 0;
    while (stage != NULL) {
        other = stage->waza;
        while (other != NULL) {
            if (group == other->resourceGroupID) {
                count++;
            }
            other = other->next;
        }
        stage = stage->next;
    }

    if (count == 1) {
        while (GSfsysGetStatus(group) == 1) {
            GSthreadSwitch();
        }
        GSresFreeGroup(group);
        GSfsysFree(group);
    }
}

GSlight *wazaSequenceSysGetModelShadowLight(void)
{
    return _modelShadowLight;
}

u32 wazaSequenceSysGetModelShadowCount(void)
{
    return _modelShadowCount;
}

_GSmodel **wazaSequenceSysGetModelShadowList(void)
{
    return &_modelShadowList[0];
}

void wazaSequenceSysResetAnimationExcept(ModelSequence *keep)
{
    NullSequence *stage = g_Sequences;

    if (keep == NULL) {
        return;
    }

    while (stage != NULL) {
        ModelSequence *model = stage->isModel == MODEL_SEQUENCE_TAG ? (ModelSequence *)stage : NULL;
        if (keep != model && model->useExtendedWazaCameraShots != 0) {
            model->DoDefaultAnimation(GS_MODEL_ANIM_LOOP, false);
        }
        stage = stage->next;
    }
}

void *wazaSequenceSysLoadResource(unsigned long group, unsigned long resourceID)
{
    return _wazaSequenceSysGetResourceWithRetry(group, resourceID);
}
