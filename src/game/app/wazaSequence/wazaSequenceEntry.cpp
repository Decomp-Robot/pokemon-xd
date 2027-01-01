#include <types.h>
#include <GSvec.h>
#include <wazaSequence.h>
#include <app/wazaSequence/wazaSequenceEntry.h>
#include <app/wazaSequence/wazaSequenceSys.h>
#include <app/wazaSequence/effectRecords.h>
#include <GSsnd.h>
#include <GSthread.h>
#include <GSmodel.h>
#include <GSparticle.h>
#include <GSlensFlare.h>
#include <GSpart.h>
#include <GSbound.h>
#include <GSres.h>
#include <GSlog.h>
#include <GSgfxCore.h>
#include <HSDArchive.h>
#include <battleGrid.h>
#include <app/camera/camera.h>
#include <app/floor/floorLoad.h>
#include <sound.h>
#include <app/wazaSequence/boneFill.h>
#include <app/effects/filter.h>
#include <app/effects/envMap.h>
#include <app/effects/blur.h>
#include <app/wazaSequence/billboard.h>
#include <leaffx.h>
#include <dolphin/os.h>
#include <dolphin/os/OSFastCast.h>

GSthread *gSoundThread;

static const u32 CAMERA_ENTRY_SKIP_RECORD_SIZE = 8;
static const s32 CAMERA_SHAKE_PART_INDEX = 1;
static const f32 CAMERA_SHAKE_POSITION_SCALE = 2.5f;
static const f32 MODEL_ENTRY_ANIMATION_RATE = 0.5f;
static const s32 MODEL_ENTRY_NO_ANIMATION = -1;
static const f32 FRAME_TIME_EPSILON = 0.00001f;
static const int OPAQUE_ALPHA = 255;




struct SoundEntryRecord {
    s32 soundID;
    s32 reserved;
    s32 soundFlags;
    f32 maxDistance;
    s32 minVolume;
};

struct LensFlareEntryRecord {
    s32 dataSize;
    s32 reserved0;
    s32 size;
    f32 duration;
    s32 reserved1;
};

struct ParticleEntryRecord {
    s32 generatorIndex;
    s32 particleFlags;
    s32 dataSize;
    _GSparticleBank *bank;
    s32 reserved;
};

struct ModelEntryRecord {
    s32 animationID;
    GSmodelAnimType animationMode;
    s32 textureID;
    GSmodelAnimType textureMode;
    s32 attachStage;
    s32 stageAttachPartIndex;
    s32 jointMask;
    s32 archiveSize;
    HSD_Archive *archive;
    s32 reserved;
};

struct CameraEntryRecord {
    CameraEntry::Mode mode;
    union {
        f32 duration;
        s32 shakeType;
        s32 skipCount;
    };
    u32 reserved;
};

struct EffectEntryRecord {
    EffectKind kind;
    f32 duration;
    s32 reserved;
};

struct EventEntryRecord {
    EventEntry::EventType eventType;
    s32 reserved;
};

template <class Entry>
static inline GSpart *GetSequenceAttachPart(Entry *entry)
{
    if (entry->flags & SEQUENCE_ENTRY_FLAG_LINK_TRANSFORM) {
        if (entry->linkedEntryID != 0 && entry->linkedEntryID != SEQUENCE_ENTRY_LINK_NONE) {
            SequenceEntry *linkedEntry = entry->sequence->GetEntryFromID(entry->linkedEntryID);
            if (linkedEntry->type == SEQUENCE_ENTRY_DATA_TYPE_MODEL) {
                _GSmodel *entryModel = ((ModelEntry *)linkedEntry)->model;
                if (linkedEntry->startTime > entry->startTime) {
                    return NULL;
                } else if (entryModel != NULL) {
                    return GSmodelGetPart(entryModel, entry->linkedJoint);
                }
            }
        }
    } else {
        ModelSequence *stage = entry->sequence->stage->isModel == MODEL_SEQUENCE_TAG ? (ModelSequence *)entry->sequence->stage : NULL;
        if (stage != NULL) {
            return stage->GetPart((enumNullJointName)entry->stageJoint);
        }
    }
    return NULL;
}



static inline void FindSequenceAttachPart(SequenceEntry *entry, GSpart *&part)
{
    if (entry->flags & SEQUENCE_ENTRY_FLAG_LINK_TRANSFORM) {
        if (entry->linkedEntryID != 0 && entry->linkedEntryID != SEQUENCE_ENTRY_LINK_NONE) {
            SequenceEntry *linkedEntry = entry->sequence->GetEntryFromID(entry->linkedEntryID);
            if (linkedEntry->type == SEQUENCE_ENTRY_DATA_TYPE_MODEL) {
                _GSmodel *model = ((ModelEntry *)linkedEntry)->model;
                if (linkedEntry->startTime > entry->startTime) {
                    part = NULL;
                    return;
                }
                if (model != NULL) {
                    part = GSmodelGetPart(model, entry->linkedJoint);
                    return;
                }
            }
        }
    } else {
        NullSequence *stage = entry->sequence->stage;
        ModelSequence *modelStage = stage->isModel == MODEL_SEQUENCE_TAG ? (ModelSequence *)stage : NULL;
        if (modelStage != NULL) {
            part = modelStage->GetPart((enumNullJointName)entry->stageJoint);
            return;
        }
    }
    part = NULL;
}

static inline void ReverseColorBytes(GXColor &color)
{
    color.r ^= color.a;
    color.a ^= color.r;
    color.r ^= color.a;
    color.g ^= color.b;
    color.b ^= color.g;
    color.g ^= color.b;
}

static inline void SetEntryRenderLayer(ModelEntry *entry)
{
    GSgfxLayerID layers[] = { GSGFX_LAYER_SECONDARY };
    GSmodelSetRenderLayer(entry->model, 1, layers);
}


void _wazaCameraInitShake(WazaSequence *sequence, int shake)
{
    if (sequence == NULL || sequence->cameraID != 0) {
        gCameraShakeModel = NULL;
        return;
    }

    GSvec position;
    GSvec rotation;
    position.x = 0.0f;
    position.y = 0.0f;
    position.z = 0.0f;
    cameraSetOffsetPosition(&position);
    cameraSetOffsetRotation(&position);

    if ((shake & (CAMERA_SHAKE_AXIS_X | CAMERA_SHAKE_POWER_LOW)) ==
            (CAMERA_SHAKE_AXIS_X | CAMERA_SHAKE_POWER_LOW)) {
        gCameraShakeModel = gCameraShakeModels[CAMERA_SHAKE_MODEL_X_LOW];
    } else if ((shake & (CAMERA_SHAKE_AXIS_X | CAMERA_SHAKE_POWER_MEDIUM)) ==
                   (CAMERA_SHAKE_AXIS_X | CAMERA_SHAKE_POWER_MEDIUM)) {
        gCameraShakeModel = gCameraShakeModels[CAMERA_SHAKE_MODEL_X_MEDIUM];
    } else if ((shake & (CAMERA_SHAKE_AXIS_X | CAMERA_SHAKE_POWER_HIGH)) ==
                   (CAMERA_SHAKE_AXIS_X | CAMERA_SHAKE_POWER_HIGH)) {
        gCameraShakeModel = gCameraShakeModels[CAMERA_SHAKE_MODEL_X_HIGH];
    } else if ((shake & (CAMERA_SHAKE_AXIS_Y | CAMERA_SHAKE_POWER_LOW)) ==
                   (CAMERA_SHAKE_AXIS_Y | CAMERA_SHAKE_POWER_LOW)) {
        gCameraShakeModel = gCameraShakeModels[CAMERA_SHAKE_MODEL_Y_LOW];
    } else if ((shake & (CAMERA_SHAKE_AXIS_Y | CAMERA_SHAKE_POWER_MEDIUM)) ==
                   (CAMERA_SHAKE_AXIS_Y | CAMERA_SHAKE_POWER_MEDIUM)) {
        gCameraShakeModel = gCameraShakeModels[CAMERA_SHAKE_MODEL_Y_MEDIUM];
    } else if ((shake & (CAMERA_SHAKE_AXIS_Y | CAMERA_SHAKE_POWER_HIGH)) ==
                   (CAMERA_SHAKE_AXIS_Y | CAMERA_SHAKE_POWER_HIGH)) {
        gCameraShakeModel = gCameraShakeModels[CAMERA_SHAKE_MODEL_Y_HIGH];
    } else if ((shake & (CAMERA_SHAKE_AXIS_Z | CAMERA_SHAKE_POWER_LOW)) ==
                   (CAMERA_SHAKE_AXIS_Z | CAMERA_SHAKE_POWER_LOW)) {
        gCameraShakeModel = gCameraShakeModels[CAMERA_SHAKE_MODEL_Z_LOW];
    } else if ((shake & (CAMERA_SHAKE_AXIS_Z | CAMERA_SHAKE_POWER_MEDIUM)) ==
                   (CAMERA_SHAKE_AXIS_Z | CAMERA_SHAKE_POWER_MEDIUM)) {
        gCameraShakeModel = gCameraShakeModels[CAMERA_SHAKE_MODEL_Z_MEDIUM];
    } else if ((shake & (CAMERA_SHAKE_AXIS_Z | CAMERA_SHAKE_POWER_HIGH)) ==
                   (CAMERA_SHAKE_AXIS_Z | CAMERA_SHAKE_POWER_HIGH)) {
        gCameraShakeModel = gCameraShakeModels[CAMERA_SHAKE_MODEL_Z_HIGH];
    } else {
        gCameraShakeModel = NULL;
    }

    if (gCameraShakeModel == NULL) {
        return;
    }

    GSmodelSetAnimIndex(gCameraShakeModel, 0);
    GSmodelSetAnimType(gCameraShakeModel, GS_MODEL_ANIM_ONCE);
    GSmodelSetAnimRate(gCameraShakeModel, 0.5f);
    GSmodelSetAnimFrame(gCameraShakeModel, 0.0f);
    GSmodelStartAnimation(gCameraShakeModel);

    GSpart *part = GSmodelGetPart(gCameraShakeModel, CAMERA_SHAKE_PART_INDEX);
    if (part == NULL) {
        return;
    }

    GSpartGetTransform(part, &position, &rotation, NULL);
    PSVECScale((Vec *)&position, (Vec *)&position, CAMERA_SHAKE_POSITION_SCALE);
    cameraSetOffsetPosition(&position);
    cameraSetOffsetRotation(&rotation);
    GSpartFree(part);
}

SequenceEntry::SequenceEntry(enumSequenceEntryDataType entryType, WazaSequence *sequence, u8 **data)
{
    type = entryType;
    this->sequence = sequence;

    WazaSequenceEntryRecord *record = (WazaSequenceEntryRecord *)*data;

    refEntryID = record->refEntryID;
    id = record->id;
    if (record->linkedEntryID >= 0) {
        linkedEntryID = record->linkedEntryID;
    } else {
        linkedEntryID = SEQUENCE_ENTRY_LINK_NONE;
    }
    if (record->startFrameIndex >= 0) {
        startFrameIndex = record->startFrameIndex;
    } else {
        startFrameIndex = 0;
    }
    if (record->linkedFrameIndex >= 0) {
        linkedFrameIndex = record->linkedFrameIndex;
    } else {
        linkedFrameIndex = 0;
    }
    frameIndex = record->frameIndex;
    flags = record->flags;
    linkedJoint = record->linkedJoint;
    stageJoint = record->stageJoint;
    stageJointType = record->stageJointType;
    frameTimes = record->times;
    next = NULL;
    prev = NULL;
    time = 0.0f;
    startTime = 0.0f;
    state = SEQUENCE_ENTRY_STATE_WAITING;

    *data += sizeof(WazaSequenceEntryRecord);
}

SequenceEntry::~SequenceEntry()
{
    if (next != NULL) {
        delete next;
    }
}

void SequenceEntry::Link()
{
    SequenceEntry *entry = sequence->entries;
    SequenceEntry *cursor = entry;

    SequenceEntry *linkedEntry;
    if (linkedEntryID != 0 && (linkedEntry = sequence->GetEntryFromID(linkedEntryID)) != NULL) {
        startTime = linkedEntry->startTime;
        startTime += linkedEntry->frameTimes[linkedFrameIndex];
    } else {
        ModelSequence *modelStage = sequence->stage->isModel == MODEL_SEQUENCE_TAG ? (ModelSequence *)sequence->stage : NULL;
        if (modelStage != NULL) {
            TemplateExpFileHeader *motionTemplate = &modelStage->templates[sequence->motionType];
            startTime = motionTemplate->times[linkedFrameIndex];
        } else {
            u8 frame = linkedFrameIndex;
            OSu8tof32(&frame, &startTime);
        }
    }

    startTime -= frameTimes[startFrameIndex];
    time = startTime;

    if (entry != NULL) {
        if (entry->startTime > startTime ||
            (type == SEQUENCE_ENTRY_DATA_TYPE_EVENT && entry->startTime == startTime)) {
            next = entry;
            prev = NULL;
            entry->prev = this;
            sequence->entries = this;
        } else {
            while (cursor->next != NULL) {
                if (cursor->next->startTime > startTime) {
                    break;
                }
                if (type == SEQUENCE_ENTRY_DATA_TYPE_EVENT && cursor->startTime == startTime) {
                    break;
                }
                cursor = cursor->next;
            }

            next = cursor->next;
            if (next != NULL) {
                next->prev = this;
            }
            cursor->next = this;
            prev = cursor;
        }
    } else {
        sequence->entries = this;
        next = NULL;
        prev = NULL;
    }
}

MainSequenceEntry::MainSequenceEntry(WazaSequence *sequence, u8 **data)
    : SequenceEntry(SEQUENCE_ENTRY_DATA_TYPE_MAIN, sequence, data)
{
}

MainSequenceEntry::~MainSequenceEntry()
{
}

bool CameraEntry::Load(u8 **data)
{
    *data += sizeof(WazaSequenceEntryRecord);

    CameraEntryRecord *record = (CameraEntryRecord *)*data;
    *data += sizeof(CameraEntryRecord);

    switch (record->mode) {
    case CAMERA_ENTRY_MODE_TIMED:
    case CAMERA_ENTRY_MODE_SHAKE:
    case CAMERA_ENTRY_MODE_HELD:
        break;
    case CAMERA_ENTRY_MODE_SKIP:
        *data += record->skipCount * CAMERA_ENTRY_SKIP_RECORD_SIZE;
        break;
    default:
        break;
    }
    return true;
}

void CameraEntry::Unload(u8 **data)
{
    *data += sizeof(WazaSequenceEntryRecord);

    CameraEntryRecord *record = (CameraEntryRecord *)*data;
    *data += sizeof(CameraEntryRecord);

    switch (record->mode) {
    case CAMERA_ENTRY_MODE_TIMED:
    case CAMERA_ENTRY_MODE_SHAKE:
    case CAMERA_ENTRY_MODE_HELD:
        break;
    case CAMERA_ENTRY_MODE_SKIP:
        *data += record->skipCount * CAMERA_ENTRY_SKIP_RECORD_SIZE;
        break;
    default:
        break;
    }
}

CameraEntry::CameraEntry(WazaSequence *sequence, u8 **data)
    : SequenceEntry(SEQUENCE_ENTRY_DATA_TYPE_CAMERA, sequence, data)
{
    CameraEntryRecord *record = (CameraEntryRecord *)*data;
    *data += sizeof(CameraEntryRecord);

    mode = record->mode;
    switch (mode) {
    case CAMERA_ENTRY_MODE_TIMED:
        param.duration = record->duration;
        break;
    case CAMERA_ENTRY_MODE_SHAKE:
        param.shakeType = record->shakeType;
        break;
    case CAMERA_ENTRY_MODE_HELD:
        param.duration = record->duration;
        break;
    case CAMERA_ENTRY_MODE_SKIP:
        *data += record->skipCount * CAMERA_ENTRY_SKIP_RECORD_SIZE;
        mode = CAMERA_ENTRY_MODE_TIMED;
        param.duration = 0.0f;
        break;
    default:
        break;
    }
}

CameraEntry::~CameraEntry()
{
}

bool ModelEntry::Load(u8 **data)
{
    wazaSequenceSysGetResID();

    *data += sizeof(WazaSequenceEntryRecord);

    ModelEntryRecord *record = (ModelEntryRecord *)*data;
    *data += sizeof(ModelEntryRecord);
    *data = (u8 *)OSRoundUp32B(*data);

    record->archive = NULL;
    if (record->archiveSize != 0) {
        HSD_Archive *archive = new HSD_Archive;
        if (archive != NULL) {
            record->archive = archive;
            HSD_ArchiveParse(archive, *data, record->archiveSize);
        }
        *data += OSRoundUp32B(record->archiveSize);
    }
    return true;
}

void ModelEntry::Unload(u8 **data)
{
    *data += sizeof(WazaSequenceEntryRecord);

    ModelEntryRecord *record = (ModelEntryRecord *)*data;
    *data += sizeof(ModelEntryRecord);
    *data = (u8 *)OSRoundUp32B(*data);

    if (record->archive != NULL) {
        delete record->archive;
        record->archive = NULL;
    }
    if (record->archiveSize != 0) {
        *data += OSRoundUp32B(record->archiveSize);
    }
}

ModelEntry::ModelEntry(WazaSequence *sequence, u8 **data)
    : SequenceEntry(SEQUENCE_ENTRY_DATA_TYPE_MODEL, sequence, data)
{
    ModelEntryRecord *record = (ModelEntryRecord *)*data;
    u32 resID = wazaSequenceSysGetResID();

    *data += sizeof(ModelEntryRecord);
    *data = (u8 *)OSRoundUp32B(*data);

    resourceID = 0;
    model = NULL;

    if (record->archive != NULL) {
        loadModel(record->archive, WAZA_SEQUENCE_RESOURCE_GROUP_EFFECT, 0, resID);
        GSresIsUniqueID(WAZA_SEQUENCE_RESOURCE_GROUP_EFFECT, resID, 0);
        if ((model = (_GSmodel *)GSresGetResource(WAZA_SEQUENCE_RESOURCE_GROUP_EFFECT, resID)) != NULL) {
            resourceID = resID;
        }
    }

    if (record->archiveSize != 0) {
        *data += OSRoundUp32B(record->archiveSize);
    }

    animationID = record->animationID;
    switch (record->animationMode) {
    case GS_MODEL_ANIM_ONCE:
        animationMode = GS_MODEL_ANIM_ONCE;
        break;
    case GS_MODEL_ANIM_LOOP:
        animationMode = GS_MODEL_ANIM_LOOP;
        break;
    default:
        break;
    }

    textureID = record->textureID;
    switch (record->textureMode) {
    case GS_MODEL_ANIM_ONCE:
        textureMode = GS_MODEL_ANIM_ONCE;
        break;
    case GS_MODEL_ANIM_LOOP:
        textureMode = GS_MODEL_ANIM_LOOP;
        break;
    default:
        break;
    }

    attachStage = record->attachStage != 0;
    stageAttachPartIndex = record->stageAttachPartIndex;
    jointMask = record->jointMask;

    if (frameTimes[frameIndex - 1] < FRAME_TIME_EPSILON) {
        f32 frameCount = 0.0f;
        f32 blendFrameCount = 0.0f;
        if (model != NULL) {
            GSmodelGetFrameCount(model, &frameCount, &blendFrameCount);
        }
        s32 frames = (s32)(frameCount >= blendFrameCount ? frameCount : blendFrameCount);
        f32 seconds = frames / (f32)GSgfxVideoGetVsyncRate();
        frameTimes[frameIndex - 1] = seconds;
    }
}

ModelEntry::~ModelEntry()
{
    if (resourceID != 0) {
        GSresFreeResource(WAZA_SEQUENCE_RESOURCE_GROUP_EFFECT, resourceID);
    }
}

bool ParticleEntry::Load(u8 **data)
{
    WazaSequenceEntryRecord *commonRecord = (WazaSequenceEntryRecord *)*data;
    *data += sizeof(WazaSequenceEntryRecord);

    ParticleEntryRecord *record = (ParticleEntryRecord *)*data;
    *data += sizeof(ParticleEntryRecord);
    *data = (u8 *)OSRoundUp32B(*data);

    record->bank = NULL;
    if (commonRecord->refEntryID == 0) {
        record->bank = GSparticleLoad(*data);
    }
    *data += OSRoundUp32B(record->dataSize);
    return true;
}

void ParticleEntry::Unload(u8 **data)
{
    *data += sizeof(WazaSequenceEntryRecord);

    ParticleEntryRecord *record = (ParticleEntryRecord *)*data;
    *data += sizeof(ParticleEntryRecord);
    *data = (u8 *)OSRoundUp32B(*data);

    if (record->bank != NULL) {
        GSparticleFree(record->bank);
        record->bank = NULL;
    }
    *data += OSRoundUp32B(record->dataSize);
}

ParticleEntry::ParticleEntry(WazaSequence *sequence, u8 **data)
    : SequenceEntry(SEQUENCE_ENTRY_DATA_TYPE_PARTICLE, sequence, data)
{
    generator = NULL;

    ParticleEntryRecord *record = (ParticleEntryRecord *)*data;
    *data += sizeof(ParticleEntryRecord);
    *data = (u8 *)OSRoundUp32B(*data);
    *data += OSRoundUp32B(record->dataSize);

    if (refEntryID != 0) {
        ParticleEntry *refEntry = (ParticleEntry *)this->sequence->GetEntryFromID(refEntryID);
        if (refEntry != NULL) {
            bank = refEntry->bank;
        } else {
            static const char message[] = "particle waza entry not found";
            GSlogWrite(message);
            bank = NULL;
        }
    } else {
        bank = record->bank;
    }

    generatorIndex = record->generatorIndex;
    particleFlags = record->particleFlags;
    generator = NULL;
}

ParticleEntry::~ParticleEntry()
{
    if (refEntryID == 0 && bank != NULL) {
        GSparticleDestroyAllGenerators(bank, true);
    }
    generator = NULL;
    bank = NULL;
}

bool LensFlareEntry::Load(u8 **data)
{
    *data += sizeof(WazaSequenceEntryRecord);

    LensFlareEntryRecord *record = (LensFlareEntryRecord *)*data;
    *data += sizeof(LensFlareEntryRecord);
    *data = (u8 *)OSRoundUp32B(*data);
    *data += OSRoundUp32B(record->dataSize);
    return true;
}

void LensFlareEntry::Unload(u8 **data)
{
    *data += sizeof(WazaSequenceEntryRecord);

    LensFlareEntryRecord *record = (LensFlareEntryRecord *)*data;
    *data += sizeof(LensFlareEntryRecord);
    *data = (u8 *)OSRoundUp32B(*data);
    *data += OSRoundUp32B(record->dataSize);
}

LensFlareEntry::LensFlareEntry(WazaSequence *sequence, u8 **data)
    : SequenceEntry(SEQUENCE_ENTRY_DATA_TYPE_LENS_FLARE, sequence, data)
{
    handle = 0;

    LensFlareEntryRecord *record = (LensFlareEntryRecord *)*data;
    duration = record->duration;
    size = record->size;
    *data += sizeof(LensFlareEntryRecord);
    *data = (u8 *)OSRoundUp32B(*data);
    handle = GSlensFlareLoad(*data);
    *data += OSRoundUp32B(record->dataSize);
    GSlensFlareSetVisible(handle, false);
}

LensFlareEntry::~LensFlareEntry()
{
    GSlensFlareSetVisible(handle, false);
    GSlensFlareFree(handle);
}

bool EffectEntry::Load(u8 **data)
{
    WazaSequenceEntryRecord *commonRecord = (WazaSequenceEntryRecord *)*data;
    *data += sizeof(WazaSequenceEntryRecord);

    EffectEntryRecord *record = (EffectEntryRecord *)*data;
    *data += sizeof(EffectEntryRecord);

    switch (record->kind) {
    case EFFECT_KIND_FILTER: {
        FilterEffectRecord *effectRecord = (FilterEffectRecord *)*data;
        s32 count = effectRecord->recordCount;
        *data += sizeof(FilterEffectRecord);
        EffectTimeRecord *key = (EffectTimeRecord *)*data;
        for (s32 i = 0; i < count; i++, key++) {
            ReverseColorBytes(key->fromColor);
            ReverseColorBytes(key->toColor);
        }
        *data += effectRecord->recordCount * sizeof(EffectTimeRecord);
        break;
    }
    case EFFECT_KIND_LEAF: {
        LeafEffectParameters *effectRecord = (LeafEffectParameters *)*data;
        *data += sizeof(LeafEffectParameters);
        *data = (u8 *)OSRoundUp32B(*data);
        effectRecord->modelArchive = NULL;
        if (effectRecord->modelSize != 0) {
            HSD_Archive *archive = new HSD_Archive;
            if (archive != NULL) {
                effectRecord->modelArchive = archive;
                HSD_ArchiveParse(archive, *data, effectRecord->modelSize);
            }
            *data += OSRoundUp32B(effectRecord->modelSize);
        }
        break;
    }
    case EFFECT_KIND_ENV_MAP: {
        EnvMapEffectRecord *effectRecord = (EnvMapEffectRecord *)*data;
        *data += sizeof(EnvMapEffectRecord);
        *data += effectRecord->recordCount * sizeof(EffectTimeRecord);
        break;
    }
    case EFFECT_KIND_BLUR: {
        BlurEffectRecord *effectRecord = (BlurEffectRecord *)*data;
        *data += sizeof(BlurEffectRecord);
        *data += effectRecord->recordCount * sizeof(EffectTimeRecord);
        break;
    }
    case EFFECT_KIND_BONE_FILL: {
        BoneFillEffectRecord *effectRecord = (BoneFillEffectRecord *)*data;
        *data += sizeof(BoneFillEffectRecord);
        *data = (u8 *)OSRoundUp32B(*data);
        effectRecord->bank = NULL;
        if (commonRecord->refEntryID == 0) {
            effectRecord->bank = GSparticleLoad(*data);
        }
        *data += OSRoundUp32B(effectRecord->dataSize);
        break;
    }
    case EFFECT_KIND_BILLBOARD: {
        BillboardEffectParameters *effectRecord = (BillboardEffectParameters *)*data;
        *data += sizeof(BillboardEffectParameters);
        *data = (u8 *)OSRoundUp32B(*data);
        effectRecord->modelArchive = NULL;
        if (effectRecord->archiveSize != 0) {
            HSD_Archive *archive = new HSD_Archive;
            if (archive != NULL) {
                effectRecord->modelArchive = archive;
                HSD_ArchiveParse(archive, *data, effectRecord->archiveSize);
            }
            *data += OSRoundUp32B(effectRecord->archiveSize);
        }
        effectRecord->bank = NULL;
        if (effectRecord->bankSize != 0) {
            effectRecord->bank = GSparticleLoad(*data);
            *data += OSRoundUp32B(effectRecord->bankSize);
        }
        break;
    }
    default:
        return false;
    }
    return true;
}

void EffectEntry::Unload(u8 **data)
{
    *data += sizeof(WazaSequenceEntryRecord);

    EffectEntryRecord *record = (EffectEntryRecord *)*data;
    *data += sizeof(EffectEntryRecord);

    switch (record->kind) {
    case EFFECT_KIND_FILTER: {
        FilterEffectRecord *effectRecord = (FilterEffectRecord *)*data;
        *data += sizeof(FilterEffectRecord);
        *data += effectRecord->recordCount * sizeof(EffectTimeRecord);
        break;
    }
    case EFFECT_KIND_LEAF: {
        LeafEffectParameters *effectRecord = (LeafEffectParameters *)*data;
        *data += sizeof(LeafEffectParameters);
        *data = (u8 *)OSRoundUp32B(*data);
        if (effectRecord->modelArchive != NULL) {
            delete effectRecord->modelArchive;
            effectRecord->modelArchive = NULL;
        }
        *data += OSRoundUp32B(effectRecord->modelSize);
        break;
    }
    case EFFECT_KIND_ENV_MAP: {
        EnvMapEffectRecord *effectRecord = (EnvMapEffectRecord *)*data;
        *data += sizeof(EnvMapEffectRecord);
        *data += effectRecord->recordCount * sizeof(EffectTimeRecord);
        break;
    }
    case EFFECT_KIND_BLUR: {
        BlurEffectRecord *effectRecord = (BlurEffectRecord *)*data;
        *data += sizeof(BlurEffectRecord);
        *data += effectRecord->recordCount * sizeof(EffectTimeRecord);
        break;
    }
    case EFFECT_KIND_BONE_FILL: {
        BoneFillEffectRecord *effectRecord = (BoneFillEffectRecord *)*data;
        *data += sizeof(BoneFillEffectRecord);
        *data = (u8 *)OSRoundUp32B(*data);
        if (effectRecord->bank != NULL) {
            GSparticleFree(effectRecord->bank);
            effectRecord->bank = NULL;
        }
        *data += OSRoundUp32B(effectRecord->dataSize);
        break;
    }
    case EFFECT_KIND_BILLBOARD: {
        BillboardEffectParameters *effectRecord = (BillboardEffectParameters *)*data;
        *data += sizeof(BillboardEffectParameters);
        *data = (u8 *)OSRoundUp32B(*data);
        if (effectRecord->modelArchive != NULL) {
            delete effectRecord->modelArchive;
            effectRecord->modelArchive = NULL;
        }
        *data += OSRoundUp32B(effectRecord->archiveSize);
        if (effectRecord->bank != NULL) {
            GSparticleFree(effectRecord->bank);
            effectRecord->bank = NULL;
        }
        *data += OSRoundUp32B(effectRecord->bankSize);
        break;
    }
    default:
        break;
    }
}

EffectEntry::EffectEntry(WazaSequence *sequence, u8 **data)
    : SequenceEntry(SEQUENCE_ENTRY_DATA_TYPE_EFFECT, sequence, data)
{
    effect = NULL;
    timeTable = NULL;
    duration = 0.0f;
    recordCount = 0;
    recordIndex = 0;
    hasTimeTable = 0;

    EffectEntryRecord *record = (EffectEntryRecord *)*data;
    kind = record->kind;
    duration = record->duration;
    *data += sizeof(EffectEntryRecord);

    switch (record->kind) {
    case EFFECT_KIND_FILTER:
        filterEffectLoad(data);
        break;
    case EFFECT_KIND_ENV_MAP:
        envMapEffectLoad(data);
        break;
    case EFFECT_KIND_BLUR:
        blurEffectLoad(data);
        break;
    case EFFECT_KIND_LEAF:
        effect = new leafEffect(data, record->duration);
        checkDuration = 1;
        finishImmediately = 0;
        break;
    case EFFECT_KIND_BILLBOARD:
        effect = new billboardEffect(data);
        checkDuration = 0;
        finishImmediately = 0;
        break;
    case EFFECT_KIND_BONE_FILL:
        boneFillEffectLoad(data);
        checkDuration = 0;
        finishImmediately = 0;
        break;
    default:
        break;
    }

    if (frameTimes[frameIndex - 1] < FRAME_TIME_EPSILON) {
        frameTimes[frameIndex - 1] = record->duration;
    }
}

EffectEntry::~EffectEntry()
{
    if (effect != NULL) {
        delete effect;
    }
}

bool EventEntry::Load(u8 **data)
{
    *data += sizeof(WazaSequenceEntryRecord);
    *data += sizeof(EventEntryRecord);
    return true;
}

void EventEntry::Unload(u8 **data)
{
    *data += sizeof(WazaSequenceEntryRecord);
    *data += sizeof(EventEntryRecord);
}

EventEntry::EventEntry(WazaSequence *sequence, u8 **data)
    : SequenceEntry(SEQUENCE_ENTRY_DATA_TYPE_EVENT, sequence, data)
{
    eventType = ((EventEntryRecord *)*data)->eventType;
    *data += sizeof(EventEntryRecord);
}

EventEntry::~EventEntry()
{
}

bool SoundEntry::Load(u8 **data)
{
    *data += sizeof(WazaSequenceEntryRecord);
    *data += sizeof(SoundEntryRecord);
    return true;
}

void SoundEntry::Unload(u8 **data)
{
    *data += sizeof(WazaSequenceEntryRecord);
    *data += sizeof(SoundEntryRecord);
}

SoundEntry::SoundEntry(WazaSequence *sequence, u8 **data)
    : SequenceEntry(SEQUENCE_ENTRY_DATA_TYPE_SOUND, sequence, data)
{
    SoundEntryRecord *record = (SoundEntryRecord *)*data;
    emitter = NULL;
    soundFlags = record->soundFlags;
    minVolume = record->minVolume;
    maxDistance = record->maxDistance;
    soundID = record->soundID;
    *data += sizeof(SoundEntryRecord);
}

SoundEntry::~SoundEntry()
{
}

void SequenceEntry::SetRenderCamera(_GScamera *camera)
{
}

u8 SequenceEntry::Start()
{
    state = SEQUENCE_ENTRY_STATE_PLAYING;
    time = startTime;
    return 1;
}

bool SequenceEntry::Update(f32 delta)
{
    time += delta;
    return true;
}

void SequenceEntry::End()
{
}

void SequenceEntry::Stop(bool force)
{
    if (state == SEQUENCE_ENTRY_STATE_STOPPED) {
        return;
    }
    if (!force && state != SEQUENCE_ENTRY_STATE_PLAYING) {
        return;
    }
    state = SEQUENCE_ENTRY_STATE_STOPPED;
}

u8 CameraEntry::Start()
{
    switch (mode) {
    case CAMERA_ENTRY_MODE_SHAKE:
        _wazaCameraInitShake(sequence, param.shakeType);
        break;
    case CAMERA_ENTRY_MODE_TIMED:
    case CAMERA_ENTRY_MODE_HELD:
    case CAMERA_ENTRY_MODE_SKIP:
        break;
    default:
        return 0;
    }
    state = SEQUENCE_ENTRY_STATE_PLAYING;
    time = startTime;
    return 1;
}

bool CameraEntry::Update(f32 delta)
{
    time += delta;

    switch (mode) {
    case CAMERA_ENTRY_MODE_TIMED:
        if (time - startTime >= param.duration) {
            sequence->suppressPlaybackContinuation = 1;
            return false;
        }
        break;
    case CAMERA_ENTRY_MODE_SHAKE: {
        if (gCameraShakeModel == NULL) {
            return false;
        }
        if (!GSmodelIsAnimating(gCameraShakeModel) || GSmodelHasAnimationEnded(gCameraShakeModel)) {
            return false;
        }
        GSpart *part = GSmodelGetPart(gCameraShakeModel, CAMERA_SHAKE_PART_INDEX);
        if (part == NULL) {
            return false;
        }
        GSvec rotation;
        GSvec position;
        GSpartGetTransform(part, &position, &rotation, NULL);
        PSVECScale((Vec *)&position, (Vec *)&position, CAMERA_SHAKE_POSITION_SCALE);
        cameraSetOffsetPosition(&position);
        cameraSetOffsetRotation(&rotation);
        GSpartFree(part);
        return true;
    }
    case CAMERA_ENTRY_MODE_HELD:
    case CAMERA_ENTRY_MODE_SKIP:
    default:
        break;
    }
    return true;
}

void CameraEntry::Stop(bool force)
{
    if (state == SEQUENCE_ENTRY_STATE_STOPPED) {
        return;
    }
    if (!force && state != SEQUENCE_ENTRY_STATE_PLAYING) {
        return;
    }
    state = SEQUENCE_ENTRY_STATE_STOPPED;

    switch (mode) {
    case CAMERA_ENTRY_MODE_SHAKE: {
        GSvec zeroOffset;
        zeroOffset.x = 0.0f;
        zeroOffset.y = 0.0f;
        zeroOffset.z = 0.0f;
        cameraSetOffsetPosition(&zeroOffset);
        cameraSetOffsetRotation(&zeroOffset);
        if (gCameraShakeModel != NULL) {
            GSmodelStopAnimation(gCameraShakeModel);
            gCameraShakeModel = NULL;
        }
        break;
    }
    case CAMERA_ENTRY_MODE_TIMED:
    case CAMERA_ENTRY_MODE_HELD:
    case CAMERA_ENTRY_MODE_SKIP:
    default:
        break;
    }
}

void ModelEntry::SetRenderCamera(_GScamera *camera)
{
    if (model != NULL) {
        GSmodelSetRenderCamera(model, camera);
    }
}

u8 ModelEntry::Start()
{
    if (model == NULL) {
        return 0;
    }

    GSattachMode attachMode;
    WazaSequence *waza = sequence;
    u32 wazaFlags = waza->flags;
    NullSequence *stage = waza->stage;
    _GSmodel *stageModel;

    if (!(wazaFlags & WAZA_SEQUENCE_FLAG_IGNORE_STAGE_VISIBILITY) && !stage->visible) {
        state = SEQUENCE_ENTRY_STATE_STOPPED;
        time = startTime;
        return 1;
    }

    switch (stageJointType) {
    case GS_ATTACH_POSITION:
        attachMode = GS_ATTACH_POSITION;
        break;
    case GS_ATTACH_ROTATION:
        attachMode = GS_ATTACH_ROTATION;
        break;
    case GS_ATTACH_SCALE:
        attachMode = GS_ATTACH_SCALE;
        break;
    case GS_ATTACH_POSITION_ROTATION:
        attachMode = GS_ATTACH_POSITION_ROTATION;
        break;
    case GS_ATTACH_ROTATION_SCALE:
        attachMode = GS_ATTACH_ROTATION_SCALE;
        break;
    case GS_ATTACH_POSITION_SCALE:
        attachMode = GS_ATTACH_POSITION_SCALE;
        break;
    case GS_ATTACH_TRANSFORM:
        attachMode = GS_ATTACH_TRANSFORM;
        break;
    default:
        attachMode = GS_ATTACH_NONE;
        break;
    }

    ModelSequence *modelStage;
    if (stage->isModel == MODEL_SEQUENCE_TAG) {
        modelStage = (ModelSequence *)stage;
    } else {
        modelStage = NULL;
    }
    GSvec scale;
    GSvec rotation;
    GSvec position;

    if (modelStage != NULL) {
        stage->GetPosition(&position);
        stage->GetRotation(&rotation);

        if ((flags & SEQUENCE_ENTRY_FLAG_LINK_TRANSFORM) && linkedEntryID != 0 &&
            linkedEntryID != SEQUENCE_ENTRY_LINK_NONE) {
            SequenceEntry *entry = sequence->GetEntryFromID(linkedEntryID);
            if (entry->startTime <= startTime && entry->type == SEQUENCE_ENTRY_DATA_TYPE_MODEL) {
                _GSmodel *entryModel = ((ModelEntry *)entry)->model;
                if (entryModel != NULL) {
                    GSmodelForceAnimTransformUpdate(entryModel);
                    GSmodelGetPosition(entryModel, &position);
                    GSmodelGetRotation(entryModel, &rotation);
                }
            }
        }
        f32 modelScale = modelStage->GetModelScale(!(wazaFlags & WAZA_SEQUENCE_FLAG_STAGE_MODEL_SCALE));
        scale.x = modelScale;
        scale.y = modelScale;
        scale.z = modelScale;
    } else {
        stage->GetPosition(&position);
        stage->GetRotation(&rotation);
        stage->GetScale(&scale);
    }

    if (flags & SEQUENCE_ENTRY_FLAG_UNIT_SCALE) {
        scale.z = 1.0f;
        scale.y = 1.0f;
        scale.x = 1.0f;
    }

    attached = 0;

    if (flags & SEQUENCE_ENTRY_FLAG_LOCAL) {
        if (flags & SEQUENCE_ENTRY_FLAG_NORMALISED_SCALE) {
            battleGridGetNormalisedScale(&scale);
            if (flags & SEQUENCE_ENTRY_FLAG_KEEP_SCALE_Y) {
                scale.y = 1.0f;
            }
            GSmodelSetScale(model, &scale);
        }
    } else {
        stageModel = modelStage != NULL ? modelStage->model : NULL;

        if (attachMode != GS_ATTACH_NONE) {
            if (attachStage) {
                GSpart *stageAttachPart = GSmodelGetPart(model, stageAttachPartIndex);
                GSmodelSetPosition(model, &position);
                GSmodelSetRotation(model, &rotation);
                if (attachMode != GS_ATTACH_TRANSFORM && attachMode != GS_ATTACH_SCALE &&
                    attachMode != GS_ATTACH_ROTATION_SCALE && attachMode != GS_ATTACH_POSITION_SCALE) {
                    GSmodelSetScale(model, &scale);
                }

                if (stageModel != NULL && !modelStage->partAttached && stageAttachPart != NULL) {
                    if (jointMask & MODEL_ENTRY_JOINT_BOUND_ALIGN) {
                        GSbound *bound = GSmodelGetBound(stageModel);
                        GSvec offset;
                        GSboundGetWorldPosition(bound, &offset);
                        GSmodelSetPosition(model, &offset);
                        GSboundGetLocalPosition(bound, &offset);
                        offset.x = -offset.x;
                        offset.y = -offset.y;
                        offset.z = -offset.z;
                        GSmodelAddNull(stageModel, &offset, NULL, NULL);
                    }
                    GSmodelAttachToGSpart(stageModel, stageAttachPart, attachMode, 0, 1);
                    attached = 1;
                    modelStage->partAttached = true;
                    GSpartFree(stageAttachPart);

                    switch (attachMode) {
                    case GS_ATTACH_POSITION:
                    case GS_ATTACH_POSITION_SCALE:
                        GSmodelSetRotation(stageModel, &rotation);
                        break;
                    case GS_ATTACH_ROTATION:
                    case GS_ATTACH_ROTATION_SCALE:
                        GSmodelSetPosition(stageModel, &position);
                        break;
                    case GS_ATTACH_SCALE:
                        GSmodelSetRotation(stageModel, &rotation);
                        GSmodelSetPosition(stageModel, &position);
                        break;
                    case GS_ATTACH_NONE:
                        GSmodelSetRotation(stageModel, &rotation);
                        GSmodelSetPosition(stageModel, &position);
                        break;
                    case GS_ATTACH_POSITION_ROTATION:
                    case GS_ATTACH_TRANSFORM:
                        break;
                    }
                }
            } else {
                GSpart *selPart = GetSequenceAttachPart(this);
                if (selPart != NULL) {
                    GSmodelAttachToGSpart(model, selPart, attachMode, (flags & SEQUENCE_ENTRY_FLAG_DETACH_AFTER_UPDATE) != 0, 1);
                    attached = 1;

                    switch (attachMode) {
                    case GS_ATTACH_POSITION_ROTATION:
                        GSmodelSetScale(model, &scale);
                        break;
                    case GS_ATTACH_POSITION:
                        GSmodelSetScale(model, &scale);
                        GSmodelSetRotation(model, &rotation);
                        break;
                    case GS_ATTACH_ROTATION_SCALE:
                        GSmodelSetPosition(model, &position);
                        break;
                    case GS_ATTACH_ROTATION:
                        GSmodelSetScale(model, &scale);
                        GSmodelSetPosition(model, &position);
                        break;
                    case GS_ATTACH_POSITION_SCALE:
                        GSmodelSetRotation(model, &rotation);
                        break;
                    case GS_ATTACH_SCALE:
                        GSmodelSetPosition(model, &position);
                        GSmodelSetRotation(model, &rotation);
                        break;
                    case GS_ATTACH_NONE:
                    case GS_ATTACH_TRANSFORM:
                        break;
                    }
                    GSpartFree(selPart);
                }
            }
        }
    }

    GSmodelSetVisibility(model, true);
    GSmodelSetBoundCheck(model, false);
    if (jointMask & MODEL_ENTRY_JOINT_RENDER_LAYER) {
        SetEntryRenderLayer(this);
    }
    if (jointMask & MODEL_ENTRY_JOINT_60FPS_ANIMATION) {
        GSmodelSet60fpsAnimFlag(model, 1);
    }
    if (animationID >= 0) {
        if (GSmodelCanAnimate(model)) {
            GSmodelSetAnimIndex(model, animationID);
            GSmodelSetAnimType(model, animationMode);
            GSmodelSetAnimRate(model, MODEL_ENTRY_ANIMATION_RATE);
            GSmodelSetAnimFrame(model, 0.0f);
            GSmodelStartAnimation(model);
        } else {
            animationID = MODEL_ENTRY_NO_ANIMATION;
        }
    }
    if (animationID != textureID && 0 <= textureID) {
        if (GSmodelCanTexAnimate(model)) {
            GSmodelSetTexAnimIndex(model, textureID);
            GSmodelSetTexAnimType(model, textureMode);
            GSmodelSetTexAnimRate(model, MODEL_ENTRY_ANIMATION_RATE);
            GSmodelSetTexAnimFrame(model, 0.0f);
            GSmodelStartTexAnimation(model);
        } else {
            textureID = MODEL_ENTRY_NO_ANIMATION;
        }
    }
    if (jointMask & MODEL_ENTRY_JOINT_SHADOW) {
        if (wazaSequenceSysGetModelShadowLight() != NULL && wazaSequenceSysGetModelShadowCount() != 0) {
            GSmodelSetShadowFlags(model, GS_MODEL_SHADOW_ENABLED);
            GSmodelSetShadowLight(model, wazaSequenceSysGetModelShadowLight());
            GSmodelSetShadowSurface(model, wazaSequenceSysGetModelShadowCount(), wazaSequenceSysGetModelShadowList());
        }
    }

    state = SEQUENCE_ENTRY_STATE_PLAYING;
    time = startTime;
    return 1;
}

bool ModelEntry::Update(f32 delta)
{
    bool animationEnded;
    time += delta;
    if (model == NULL) {
        return false;
    }
    if (state == SEQUENCE_ENTRY_STATE_FINISHED) {
        return true;
    }

    NullSequence *stage = sequence->stage;
    if (stage->isModel != MODEL_SEQUENCE_TAG && !(flags & SEQUENCE_ENTRY_FLAG_LOCAL) && !attachStage && !attached) {
        GSvec position;
        GSvec rotation;
        GSvec scale;
        stage->GetPosition(&position);
        stage->GetRotation(&rotation);
        stage->GetScale(&scale);
        GSmodelSetPosition(model, &position);
        GSmodelSetRotation(model, &rotation);
        GSmodelSetScale(model, &scale);
    }

    if (animationID < 0) {
        animationEnded = 1;
    } else {
        switch (animationMode) {
        case GS_MODEL_ANIM_LOOP:
            animationEnded = startTime + frameTimes[frameIndex - 1] >= sequence->time;
            break;
        case GS_MODEL_ANIM_ONCE:
        default:
            animationEnded = GSmodelHasAnimationEnded(model);
            break;
        }
    }

    if (animationID != textureID && 0 <= textureID) {
        bool textureEnded;
        switch (textureMode) {
        case GS_MODEL_ANIM_LOOP:
            textureEnded = startTime + frameTimes[frameIndex - 1] >= sequence->time;
            break;
        case GS_MODEL_ANIM_ONCE:
        default:
            textureEnded = GSmodelHasTexAnimationEnded(model);
            break;
        }
        animationEnded = animationEnded && textureEnded;
    }

    if (animationEnded) {
        if (jointMask & MODEL_ENTRY_JOINT_FINISH_ON_ANIMATION_END) {
            state = SEQUENCE_ENTRY_STATE_FINISHED;
            return true;
        }
        return false;
    }
    return true;
}

void ModelEntry::Stop(bool force)
{
    _GSmodel *stageModel = NULL;
    if (state != SEQUENCE_ENTRY_STATE_PLAYING && (state == SEQUENCE_ENTRY_STATE_STOPPED || !force)) {
        return;
    }
    state = SEQUENCE_ENTRY_STATE_STOPPED;
    if (model == NULL) {
        return;
    }

    ModelSequence *modelStage = sequence->stage->isModel == MODEL_SEQUENCE_TAG ? (ModelSequence *)sequence->stage : NULL;
    if (modelStage != NULL) {
        stageModel = modelStage->model;
    }

    GSmodelStopAnimation(model);
    GSmodelStopTexAnimation(model);
    GSmodelSetVisibility(model, false);

    GSvec position;
    GSvec rotation;
    GSvec offset;
    if (stageModel != NULL && attachStage) {
        GSmodelGetPosition(model, &position);
        GSmodelGetRotation(model, &rotation);
        GSmodelGetPosition(stageModel, &offset);
        PSVECSubtract(&offset, &position, &offset);
        modelStage->partAttached = false;
        if (attached) {
            attached = 0;
            GSmodelDetachFromGSpart(stageModel, 0);
        }
        modelStage->ResetPosition();
        modelStage->ResetRotation();
        modelStage->ResetScale();
        if (jointMask & MODEL_ENTRY_JOINT_BOUND_ALIGN) {
            GSmodelRemoveNull(stageModel);
        }
        if (jointMask & MODEL_ENTRY_JOINT_KEEP_OFFSET_NULL) {
            GSmodelAddNull(stageModel, &offset, NULL, NULL);
        }
    }

    if (attached) {
        GSmodelDetachFromGSpart(model, 0);
    }
    GSmodelSetPosition(model, &zeroVector);
    GSmodelSetRotation(model, &zeroVector);
    GSmodelSetScale(model, &unitScaleVector);
}

void ParticleEntry::SetRenderCamera(_GScamera *camera)
{
    if (bank != NULL) {
        GSparticleBankSetCamera(bank, camera);
    }
}

u8 ParticleEntry::Start()
{
    GSpart *part;

    if (bank == NULL) {
        return 0;
    }

    u32 wazaFlags = sequence->flags;
    NullSequence *stage = sequence->stage;
    if (!(wazaFlags & WAZA_SEQUENCE_FLAG_IGNORE_STAGE_VISIBILITY) && !stage->visible) {
        state = SEQUENCE_ENTRY_STATE_STOPPED;
        time = startTime;
        return 1;
    }

    GSattachMode mode;
    switch (stageJointType) {
    case GS_ATTACH_POSITION:
        mode = GS_ATTACH_POSITION;
        break;
    case GS_ATTACH_ROTATION:
        mode = GS_ATTACH_ROTATION;
        break;
    case GS_ATTACH_SCALE:
        mode = GS_ATTACH_SCALE;
        break;
    case GS_ATTACH_POSITION_ROTATION:
        mode = GS_ATTACH_POSITION_ROTATION;
        break;
    case GS_ATTACH_ROTATION_SCALE:
        mode = GS_ATTACH_ROTATION_SCALE;
        break;
    case GS_ATTACH_POSITION_SCALE:
        mode = GS_ATTACH_POSITION_SCALE;
        break;
    case GS_ATTACH_TRANSFORM:
        mode = GS_ATTACH_TRANSFORM;
        break;
    default:
        mode = GS_ATTACH_NONE;
        break;
    }

    ModelSequence *modelStage = stage->isModel == MODEL_SEQUENCE_TAG ? (ModelSequence *)stage : NULL;
    GSvec position;
    GSvec rotation;
    GSvec scale;

    if (modelStage != NULL) {
        stage->GetPosition(&position);
        stage->GetRotation(&rotation);
        if ((flags & SEQUENCE_ENTRY_FLAG_LINK_TRANSFORM) && linkedEntryID != 0 &&
            linkedEntryID != SEQUENCE_ENTRY_LINK_NONE) {
            SequenceEntry *entry = sequence->GetEntryFromID(linkedEntryID);
            if (entry->startTime <= startTime && entry->type == SEQUENCE_ENTRY_DATA_TYPE_MODEL) {
                _GSmodel *model = ((ModelEntry *)entry)->model;
                if (model != NULL) {
                    GSmodelForceAnimTransformUpdate(model);
                    GSmodelGetPosition(model, &position);
                    GSmodelGetRotation(model, &rotation);
                }
            }
        }
        f32 modelScale = modelStage->GetModelScale(!(wazaFlags & WAZA_SEQUENCE_FLAG_STAGE_MODEL_SCALE));
        scale.x = modelScale;
        scale.y = modelScale;
        scale.z = modelScale;
    } else {
        stage->GetPosition(&position);
        stage->GetRotation(&rotation);
        stage->GetScale(&scale);
    }

    if (flags & SEQUENCE_ENTRY_FLAG_UNIT_SCALE) {
        scale.z = 1.0f;
        scale.y = 1.0f;
        scale.x = 1.0f;
    }

    generator = GSparticleCreateGenerator(bank, generatorIndex, particleFlags & PARTICLE_ENTRY_FLAG_BANK_GENERATOR);
    attached = 0;
    if (generator == NULL) {
        return 0;
    }

    if (particleFlags & PARTICLE_ENTRY_FLAG_OFFSET_ROTATION_IN_LOCAL) {
        GSparticleSetOffsetRotationInLocal(generator, true, (particleFlags & PARTICLE_ENTRY_FLAG_OFFSET_ROTATION_MODE) != 0);
    }
    if (particleFlags & PARTICLE_ENTRY_FLAG_VELOCITY_ROTATION_IN_LOCAL) {
        GSparticleSetVelocityRotationInLocal(generator, true);
    }
    if (particleFlags & PARTICLE_ENTRY_FLAG_PARTICLE_TEXTURE_SCALING) {
        GSparticleSetParticleTextureScaling(generator, true);
    }
    if (particleFlags & PARTICLE_ENTRY_FLAG_NODE_SCALING) {
        GSparticleSetNodeScaling(generator, true);
    }
    if (particleFlags & PARTICLE_ENTRY_FLAG_RANDOM_VELOCITY_SCALING) {
        GSparticleSetRandomVelocityScaling(generator, true);
    }
    bool enableAngleRadiusScale = (particleFlags & PARTICLE_ENTRY_FLAG_ENABLE_ANGLE_RADIUS_SCALE) != 0;
    bool angleRadiusScale = (particleFlags & PARTICLE_ENTRY_FLAG_ANGLE_RADIUS_SCALE) != 0;
    GSparticleSetTornadoScaling(generator, (particleFlags & PARTICLE_ENTRY_FLAG_TORNADO_SCALING) != 0,
                                 (particleFlags & PARTICLE_ENTRY_FLAG_TORNADO_SCALING_MODE) != 0);

    if (flags & SEQUENCE_ENTRY_FLAG_LOCAL) {
        GSparticleSetGeneratorPosition(generator, &zeroVector);
        GSparticleSetGeneratorRotation(generator, &zeroVector);
        if (flags & SEQUENCE_ENTRY_FLAG_NORMALISED_SCALE) {
            battleGridGetNormalisedScale(&scale);
            GSparticleSetGeneratorScale(generator, &scale, enableAngleRadiusScale, angleRadiusScale);
        } else {
            scale.x = 1.0f;
            scale.y = 1.0f;
            scale.z = 1.0f;
            GSparticleSetGeneratorScale(generator, &scale, enableAngleRadiusScale, angleRadiusScale);
        }
        state = SEQUENCE_ENTRY_STATE_PLAYING;
        time = startTime;
        return 1;
    }

    FindSequenceAttachPart(this, part);

    if (part != NULL) {
        if (mode != GS_ATTACH_NONE) {
            GSparticleAttachGeneratorToGSpart(generator, part, mode, (flags & SEQUENCE_ENTRY_FLAG_DETACH_AFTER_UPDATE) != 0,
                                              true, (particleFlags & PARTICLE_ENTRY_FLAG_LINK_CHILDREN) != 0);
            attached = 1;
            switch (mode) {
            case GS_ATTACH_POSITION:
                GSparticleSetGeneratorRotation(generator, &rotation);
            case GS_ATTACH_POSITION_ROTATION:
                GSparticleSetGeneratorScale(generator, &scale, enableAngleRadiusScale, angleRadiusScale);
                break;
            case GS_ATTACH_ROTATION:
                GSparticleSetGeneratorScale(generator, &scale, enableAngleRadiusScale, angleRadiusScale);
            case GS_ATTACH_ROTATION_SCALE:
                GSparticleSetGeneratorPosition(generator, &position);
                break;
            case GS_ATTACH_SCALE:
                GSparticleSetGeneratorPosition(generator, &position);
            case GS_ATTACH_POSITION_SCALE:
                GSparticleSetGeneratorRotation(generator, &rotation);
            case GS_ATTACH_TRANSFORM:
            default:
                break;
            }
        }
        GSpartFree(part);
    } else {
        GSparticleSetGeneratorPosition(generator, &position);
        GSparticleSetGeneratorRotation(generator, &rotation);
        GSparticleSetGeneratorScale(generator, &scale, enableAngleRadiusScale, angleRadiusScale);
    }

    state = SEQUENCE_ENTRY_STATE_PLAYING;
    time = startTime;
    return 1;
}

bool ParticleEntry::Update(f32 delta)
{
    time += delta;
    if (!GSparticleIsGeneratorAlive(generator)) {
        generator = NULL;
        return false;
    }

    NullSequence *stage = sequence->stage;
    if (stage->isModel != MODEL_SEQUENCE_TAG && !(flags & SEQUENCE_ENTRY_FLAG_LOCAL) && attached == 0) {
        GSvec position;
        GSvec rotation;
        GSvec scale;
        stage->GetPosition(&position);
        stage->GetRotation(&rotation);
        stage->GetScale(&scale);
        bool enableAngleRadiusScale = (particleFlags & PARTICLE_ENTRY_FLAG_ENABLE_ANGLE_RADIUS_SCALE) != 0;
        bool angleRadiusScale = (particleFlags & PARTICLE_ENTRY_FLAG_ANGLE_RADIUS_SCALE) != 0;
        GSparticleSetGeneratorPosition(generator, &position);
        GSparticleSetGeneratorRotation(generator, &rotation);
        GSparticleSetGeneratorScale(generator, &scale, enableAngleRadiusScale, angleRadiusScale);
    }
    return true;
}

void ParticleEntry::End()
{
    if (generator != NULL) {
        GSparticleStopGenerator(generator);
    }
}

void ParticleEntry::Stop(bool force)
{
    if (state != SEQUENCE_ENTRY_STATE_STOPPED && (force || state == SEQUENCE_ENTRY_STATE_PLAYING)) {
        state = SEQUENCE_ENTRY_STATE_STOPPED;
        if (generator != NULL) {
            GSparticleDestroyGenerator(generator, true);
        }
        generator = NULL;
    }
}

u8 LensFlareEntry::Start()
{
    GSvec position;
    NullSequence *stage = sequence->stage;

    if (!(sequence->flags & WAZA_SEQUENCE_FLAG_IGNORE_STAGE_VISIBILITY) && !stage->visible) {
        state = SEQUENCE_ENTRY_STATE_STOPPED;
        time = startTime;
        return 1;
    }
    stage->GetPosition(&position);
    GSpart *part;
    part = GetSequenceAttachPart(this);
    if (part != NULL) {
        GSpartGetTransform(part, &position, NULL, NULL);
        GSpartFree(part);
    }
    GSlensFlareSetSunPosition(handle, &position);
    GSlensFlareSetVisible(handle, true);
    state = SEQUENCE_ENTRY_STATE_PLAYING;
    time = startTime;
    return 1;
}

bool LensFlareEntry::Update(f32 delta)
{
    GSvec position;
    GSpart *part;

    time += delta;
    if (time - startTime >= duration) {
        return false;
    }
    sequence->stage->GetPosition(&position);
    part = GetSequenceAttachPart(this);
    if (part != NULL) {
        GSpartGetTransform(part, &position, NULL, NULL);
        GSpartFree(part);
    }
    GSlensFlareSetSunPosition(handle, &position);
    return true;
}

void LensFlareEntry::Stop(bool force)
{
    GSlensFlareSetVisible(handle, false);
}

u8 EffectEntry::Start()
{
    NullSequence *stage = sequence->stage;
    ModelSequence *modelStage;
    if (stage->isModel == MODEL_SEQUENCE_TAG) {
        modelStage = (ModelSequence *)stage;
    } else {
        modelStage = NULL;
    }
    _GSmodel *model = NULL;
    f32 scale = 1.0f;

    if (effect == NULL) {
        return 0;
    }
    if (hasTimeTable) {
        if (timeTable == NULL || recordCount == 0) {
            return 0;
        }
        recordTime = 0.0f;
        recordIndex = 0;
    } else {
        playTime = 0.0f;
    }
    if (!(sequence->flags & WAZA_SEQUENCE_FLAG_IGNORE_STAGE_VISIBILITY) && !stage->visible) {
        state = SEQUENCE_ENTRY_STATE_STOPPED;
        time = startTime;
        return 1;
    }
    if (modelStage != NULL) {
        model = modelStage->model;
        scale = modelStage->GetModelScale(!(sequence->flags & WAZA_SEQUENCE_FLAG_STAGE_MODEL_SCALE));
    }

    switch (kind) {
    case EFFECT_KIND_FILTER: {
        filterEffect *filter = (filterEffect *)effect;
        if (filter->mMode == FILTER_MODE_MODEL_FILTER) {
            filter->mModel = model;
        }
        if (modelStage != NULL) {
            bool colorStateApplied = modelStage->colorStateApplied;
            if (filter->mMode == FILTER_MODE_MODEL_FILTER) {
                filter->mCombineModulation = colorStateApplied;
            }
        }
        const GXColor *color = &timeTable[recordIndex].fromColor;
        filter->mColor.r = color->r;
        filter->mColor.g = color->g;
        filter->mColor.b = color->b;
        filter->mColor.a = (filter->mMode == FILTER_MODE_SCREEN_FILTER || filter->mOverridePE) ? color->a : OPAQUE_ALPHA;
        break;
    }
    case EFFECT_KIND_ENV_MAP: {
        envMapEffect *envMap = (envMapEffect *)effect;
        if (modelStage == NULL) {
            return 0;
        }
        envMap->mModel = model;
        envMap->mBlend = timeTable[recordIndex].from;
        break;
    }
    case EFFECT_KIND_BLUR: {
        blurEffect *blur = (blurEffect *)effect;
        if (!blur->mFramebuffer) {
            if (modelStage == NULL) {
                return 0;
            }
            if (!blur->mFramebuffer) {
                blur->mModel = model;
            }
        }
        blur->mStrength = timeTable[recordIndex].from;
        break;
    }
    case EFFECT_KIND_LEAF: {
        GSpart *part;
        leafEffect *leaf = (leafEffect *)effect;
        GSvec position;
        part = GetSequenceAttachPart(this);
        if (part != NULL) {
            GSpartGetTransform(part, &position, NULL, NULL);
            GSpartFree(part);
        } else {
            stage->GetPosition(&position);
        }
        leaf->mPosition = position;
        leaf->mScale = scale;
        break;
    }
    case EFFECT_KIND_BONE_FILL:
        ((boneFillEffect *)effect)->mModelSequence = modelStage;
        break;
    case EFFECT_KIND_BILLBOARD:
        break;
    case EFFECT_KIND_NONE:
    default:
        return 0;
    }

    if (!effect->Start()) {
        return 0;
    }
    state = SEQUENCE_ENTRY_STATE_PLAYING;
    time = startTime;
    return 1;
}

bool EffectEntry::Update(f32 delta)
{
    f32 ratio;

    time += delta;
    if (effect == NULL) {
        return false;
    }
    if (!effect->mActive) {
        return false;
    }
    if (hasTimeTable) {
        if (timeTable == NULL || recordCount == 0) {
            return false;
        }
        recordTime += delta;
        if (timeTable[recordIndex].duration >= 0.0f) {
            while (recordTime >= timeTable[recordIndex].duration) {
                recordTime -= timeTable[recordIndex].duration;
                recordIndex++;
                if (recordIndex >= recordCount) {
                    effect->Stop();
                    return false;
                }
                if (timeTable[recordIndex].duration < 0.0f) {
                    recordTime = 0.0f;
                    break;
                }
            }
            if (timeTable[recordIndex].duration > 0.0f) {
                ratio = recordTime / timeTable[recordIndex].duration;
            } else {
                ratio = 1.0f;
            }
        } else {
            state = SEQUENCE_ENTRY_STATE_FINISHED;
        }
    } else {
        playTime += delta;
        ratio = 1.0f;
        if (finishImmediately != 0) {
            state = SEQUENCE_ENTRY_STATE_FINISHED;
        } else if (checkDuration != 0) {
            if (playTime >= duration) {
                return false;
            }
            ratio = playTime / duration;
        }
    }

    switch (kind) {
    case EFFECT_KIND_FILTER: {
        f32 t = ratio;
        EffectTimeRecord *record = timeTable + recordIndex;
        filterEffect *filter = (filterEffect *)effect;
        if (t < 0.0f) {
            t = 0.0f;
        }
        if (t > 1.0f) {
            t = 1.0f;
        }
        u8 r, g, b, alpha;
        f32 fromEven, toEven, fromOdd, toOdd;
        fromEven = record->fromColor.r;
        toEven = record->toColor.r;
        r = (u8)(fromEven + t * (toEven - fromEven));
        fromOdd = record->fromColor.g;
        toOdd = record->toColor.g;
        g = (u8)(fromOdd + t * (toOdd - fromOdd));
        fromEven = record->fromColor.b;
        toEven = record->toColor.b;
        b = (u8)(fromEven + t * (toEven - fromEven));
        fromOdd = record->fromColor.a;
        toOdd = record->toColor.a;
        alpha = (u8)(fromOdd + t * (toOdd - fromOdd));
        filter->mColor.r = r;
        filter->mColor.g = g;
        filter->mColor.b = b;
        filter->mColor.a = (filter->mMode == FILTER_MODE_SCREEN_FILTER || filter->mOverridePE) ? alpha : OPAQUE_ALPHA;
        break;
    }
    case EFFECT_KIND_BONE_FILL:
        break;
    case EFFECT_KIND_LEAF:
        break;
    case EFFECT_KIND_ENV_MAP: {
        envMapEffect *envMap = (envMapEffect *)effect;
        f32 from = timeTable[recordIndex].from;
        f32 to = timeTable[recordIndex].to;
        envMap->mBlend = from + ratio * (to - from);
        break;
    }
    case EFFECT_KIND_BLUR: {
        blurEffect *blur = (blurEffect *)effect;
        f32 from = timeTable[recordIndex].from;
        f32 to = timeTable[recordIndex].to;
        blur->mStrength = from + ratio * (to - from);
        break;
    }
    case EFFECT_KIND_BILLBOARD:
        break;
    case EFFECT_KIND_NONE:
    default:
        return false;
    }
    return true;
}

void EffectEntry::End()
{
    if (!hasTimeTable || timeTable == NULL || recordCount == 0) {
        return;
    }
    while (timeTable[recordIndex].duration < 0.0f) {
        recordIndex++;
        if (recordIndex >= recordCount) {
            return;
        }
    }
}

void EffectEntry::Stop(bool force)
{
    if (state != SEQUENCE_ENTRY_STATE_STOPPED && (force || state == SEQUENCE_ENTRY_STATE_PLAYING)) {
        state = SEQUENCE_ENTRY_STATE_STOPPED;
        if (effect != NULL) {
            effect->Stop();
        }
    }
}

u8 SoundEntry::Start()
{
    GSvec position, rotation;
    f32 compression;

    if (soundFlags & SOUND_ENTRY_FLAG_MUSIC_EFFECT) {
        if (gSoundThread != NULL) {
            return 0;
        }
        gSoundThread = GSthreadCreate(SOUND_ME_THREAD_PRIORITY, WAZA_SEQUENCE_RESOURCE_GROUP_EFFECT, SOUND_ME_THREAD_STACK_SIZE, true, true, (GSthreadEntry)soundOpenPlayME);
        if (gSoundThread != NULL) {
            GSthreadSetArgs(gSoundThread, SOUND_ME_THREAD_ARG_COUNT, soundID, 0, SOUND_VOLUME_MAX);
            state = SEQUENCE_ENTRY_STATE_PLAYING;
            time = startTime;
            return 1;
        }
    } else if (soundFlags & SOUND_ENTRY_FLAG_EMITTER) {
        switch (soundFlags & SOUND_ENTRY_FLAG_COMPRESSION_MASK) {
        case SOUND_ENTRY_FLAG_COMPRESSION_NEGATIVE:
            compression = -1.0f;
            break;
        case SOUND_ENTRY_FLAG_COMPRESSION_POSITIVE:
            compression = 1.0f;
            break;
        case SOUND_ENTRY_FLAG_COMPRESSION_NONE:
        default:
            compression = 0.0f;
            break;
        }

        NullSequence *stage = sequence->stage;
        stage->GetPosition(&position);
        stage->GetRotation(&rotation);
        if ((flags & SEQUENCE_ENTRY_FLAG_LINK_TRANSFORM) && linkedEntryID != 0 && linkedEntryID != SEQUENCE_ENTRY_LINK_NONE) {
            SequenceEntry *entry = sequence->GetEntryFromID(linkedEntryID);
            if (entry->startTime <= startTime && entry->type == SEQUENCE_ENTRY_DATA_TYPE_MODEL) {
                _GSmodel *model = ((ModelEntry *)entry)->model;
                if (model != NULL) {
                    GSmodelForceAnimTransformUpdate(model);
                    GSmodelGetPosition(model, &position);
                    GSmodelGetRotation(model, &rotation);
                }
            }
        }
        emitter = GSsndCreateEmitterParam(soundID, (GSsndVec3 *)&position, (GSsndVec3 *)&zeroVector, maxDistance, compression, GSSND_MAX_VOLUME, minVolume);
        if (emitter != NULL) {
            state = SEQUENCE_ENTRY_STATE_PLAYING;
            time = startTime;
            return 1;
        }
    }
    if ((u8)GSsndPlay(soundID, 0, 0)) {
        state = SEQUENCE_ENTRY_STATE_PLAYING;
        time = startTime;
        return 1;
    }
    return 0;
}

bool SoundEntry::Update(f32 delta)
{
    time += delta;
    if (soundFlags & SOUND_ENTRY_FLAG_MUSIC_EFFECT) {
        if (gSoundThread != NULL) {
            return GSthreadIsRunning(gSoundThread);
        }
        return false;
    }
    if (emitter != NULL) {
        GSvec position, rotation;
        NullSequence *stage = sequence->stage;
        stage->GetPosition(&position);
        stage->GetRotation(&rotation);
        if ((flags & SEQUENCE_ENTRY_FLAG_LINK_TRANSFORM) && linkedEntryID != 0 && linkedEntryID != SEQUENCE_ENTRY_LINK_NONE) {
            SequenceEntry *entry = sequence->GetEntryFromID(linkedEntryID);
            if (entry->startTime <= startTime && entry->type == SEQUENCE_ENTRY_DATA_TYPE_MODEL) {
                _GSmodel *model = ((ModelEntry *)entry)->model;
                if (model != NULL) {
                    GSmodelForceAnimTransformUpdate(model);
                    GSmodelGetPosition(model, &position);
                    GSmodelGetRotation(model, &rotation);
                }
            }
        }
        if (GSsndUpdateEmitter(emitter, (GSsndVec3 *)&position)) {
            return GSsndCheckEmitter(emitter);
        }
        return false;
    }
    long status = GSsndGetStatus(soundID);
    return status == GSSND_PLAYING || status == GSSND_PAUSED;
}

void SoundEntry::Stop(bool force)
{
    if (state != SEQUENCE_ENTRY_STATE_STOPPED && (force || state == SEQUENCE_ENTRY_STATE_PLAYING)) {
        state = SEQUENCE_ENTRY_STATE_STOPPED;
        if (soundFlags & SOUND_ENTRY_FLAG_MUSIC_EFFECT) {
            gSoundThread = NULL;
        } else if (emitter != NULL) {
            GSsndFreeEmitter(emitter);
            emitter = NULL;
        }
        GSsndClose(soundID);
    }
}

u8 EventEntry::Start()
{
    NullSequence *stage = sequence->stage;
    ModelSequence *modelStage = stage->isModel == MODEL_SEQUENCE_TAG ? (ModelSequence *)stage : NULL;

    switch (eventType) {
    case EVENT_ENTRY_SLEEP:
        if (modelStage != NULL) {
            modelStage->Sleep();
        }
        break;
    case EVENT_ENTRY_WAKE_UP:
        if (modelStage != NULL) {
            modelStage->WakeUp();
        }
        break;
    case EVENT_ENTRY_HIDE:
        stage->SetVisibility(false);
        break;
    case EVENT_ENTRY_SHOW:
        stage->SetVisibility(true);
        break;
    case EVENT_ENTRY_REMOVE_NULL:
        if (modelStage != NULL) {
            GSmodelRemoveNull(modelStage->model);
        }
        break;
    case EVENT_ENTRY_FLY:
        if (modelStage != NULL) {
            modelStage->Fly(false);
        }
        break;
    case EVENT_ENTRY_LAND:
        if (modelStage != NULL) {
            modelStage->Land();
        }
        break;
    case EVENT_ENTRY_FREEZE:
        if (modelStage != NULL) {
            modelStage->Freeze();
        }
        break;
    case EVENT_ENTRY_UNK8:
        break;
    case EVENT_ENTRY_UNFREEZE:
        if (modelStage != NULL) {
            modelStage->UnFreeze();
        }
        break;
    default:
        return 0;
    }

    state = SEQUENCE_ENTRY_STATE_PLAYING;
    time = startTime;
    return 1;
}

bool EventEntry::Update(f32 delta)
{
    return false;
}

