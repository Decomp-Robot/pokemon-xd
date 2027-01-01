#include <types.h>
#include <new.h>
#include <HSDArchive.h>
#include <camera.h>
#include <battleGrid.h>
#include <GSgfxCore.h>
#include <GSres.h>
#include <GSparticle.h>
#include <app/floor/floorLoad.h>
#include <dolphin/os.h>
#include <dolphin/os/OSFastCast.h>
#include <limits.h>
#include <wazaSequence.h>
#include <wazaSequenceCamera.h>
#include <genericWzxIds.h>
#include <wazaWzxIds.h>
#include <app/wazaSequence/wazaSequenceEntry.h>
#include <app/wazaSequence/wazaSequenceSys.h>

/*
 * Reading and releasing the move data of a sequence. The data of a move is the
 * header of the sequence followed by the block that describes how the entries
 * of the sequence are laid out, the archive the models, cameras and particles
 * of the entries were packed in and the blocks of the entries themselves.
 * Every block of the file is read with the 32 byte alignment the archive
 * reader hands the data out with, so the cursor the callbacks walk is advanced
 * by the size of a block, aligned, and then by the archive it carries.
 */

// Block that follows the header of a move resource and describes the sequence
// the resource holds.
struct WazaSequenceData {
    u16 distortionScale;
    u16 motionType;
    u32 entryCount;
    u32 flags;
    u32 cameraPartIndex;
    s32 version;
    s32 archiveSize;
    u32 reserved;
    HSD_Archive *archive;
};

enum WazaSequenceLoadResult {
    WAZA_LOAD_OK,
    WAZA_LOAD_NO_RESOURCE,
    WAZA_LOAD_INVALID_DATA
};

#define WAZA_DATA_LAST_LEGACY_FLAGS_VERSION 3
#define WAZA_DATA_DISTORTION_SCALE_VERSION 6
#define WAZA_DATA_LAST_LEGACY_PLAYBACK_VERSION 5
#define WAZA_DATA_LATER_PLAYBACK_FLAGS (0x001F0000 | WAZA_SEQUENCE_FLAG_KEEP_PARTICLE_FAMILY)

static const f32 START_TIME_TOLERANCE = 1.0e-5f;
static const f32 BASE_DISTORTION_STRENGTH = 0.5f;

f32 distmtx[2][3] = { { 0.0f } };

static inline void SetPlaybackLayer(_GSmodel *model, bool playing)
{
    if (playing) {
        GSgfxLayerID layers[] = { GSGFX_LAYER_SECONDARY };
        GSmodelSetRenderLayer(model, 1, layers);
    } else {
        GSgfxLayerID layers[] = { GSGFX_LAYER_DEFAULT };
        GSmodelSetRenderLayer(model, 1, layers);
    }
}

static inline ModelSequence *GetModelSequence(NullSequence *stage)
{
    return stage->isModel == MODEL_SEQUENCE_TAG ? (ModelSequence *)stage : NULL;
}

static inline _GSmodel *GetModel(ModelSequence *model)
{
    return model->model;
}

static inline void UpdateDistortionLayer(GSgfxLayer &layer)
{
    if (layer.mLayerType == GS_GFX_LAYER_DISTORTION) {
        layer.SetDistortionParams(distmtx, 0);
    }
}

static inline void SetDistortionStrength(f32 amount)
{
    distmtx[0][1] = distmtx[1][1] = amount;
}

static inline void RestoreStoppedStage(const WazaSequence &sequence)
{
    if (g_LastStartedWaza == &sequence) {
        g_LastStartedWaza = NULL;
    }

    ModelSequence *model = GetModelSequence(sequence.stage);
    if (model != NULL) {
        _GSmodel *gsModel = GetModel(model);
        if (sequence.flags & WAZA_SEQUENCE_FLAG_LINK_PARTICLE_BANK) {
            GSmodelLinkToGSparticleBank(gsModel, model->particleBank);
        }
        if (!model->useExtendedWazaCameraShots) {
            model->DoDefaultAnimation(GS_MODEL_ANIM_LOOP, false);
        }
        if ((sequence.flags & WAZA_SEQUENCE_FLAG_CHANGE_RENDER_LAYER) && wazaLayerChangeEnabled) {
            SetPlaybackLayer(gsModel, false);
        }
    }
}

static inline void StopPlaybackForRelease(WazaSequence *sequence, f32 strength)
{
    sequence->stopRequested = 0;
    if (sequence->playing) {
        RestoreStoppedStage(*sequence);

        for (SequenceEntry *entry = sequence->entries; entry != NULL; entry = entry->next) {
            entry->Stop(true);
        }

        if (strength) {
            SetDistortionStrength(strength);
        } else {
            SetDistortionStrength(BASE_DISTORTION_STRENGTH);
        }
        for (GSgfxLayer *layer = GSgfxLayerGetLayerList(); layer != NULL; layer = layer->mNext) {
            UpdateDistortionLayer(*layer);
        }
        sequence->playing = 0;
        sequence->suppressPlaybackContinuation = 0;
    }
}

static inline void ReleaseWaza(WazaSequence *sequence)
{
    if (sequence->playing) {
        StopPlaybackForRelease(sequence, 0.0f);
    }
    if (sequence->entries != NULL) {
        delete sequence->entries;
    }
    if (sequence->cameraID != 0) {
        GSresFreeResource(WAZA_SEQUENCE_RESOURCE_GROUP_EFFECT, sequence->cameraID);
    }
    wazaSequenceSysFreeWazaResource(sequence);
    if (sequence->stage != NULL) {
        sequence->stage->Remove(sequence);
    }
}

static inline void DeleteWaza(WazaSequence *sequence)
{
    if (sequence != NULL) {
        ReleaseWaza(sequence);
        ::operator delete(sequence);
    }
}

static inline WazaSequence *CreateWazaSequence(NullSequence *stage, u16 wzxDataId, u8 category, u8 variation)
{
    WazaSequence *waza = new WazaSequence(stage, wzxDataId, category, variation);
    if (waza == NULL) {
        return NULL;
    }
    if (waza->state != WAZA_LOAD_OK) {
        DeleteWaza(waza);
        return NULL;
    }
    return waza;
}

bool WazaSequence_IsActive(WazaSequence *sequence)
{
    if (sequence == NULL) {
        return false;
    }
    if (!wazaSequenceSysIsValidWaza(sequence)) {
        return false;
    }
    return sequence->playing && !sequence->stopRequested;
}

WazaSequence *Sequence_LoadWaza(NullSequence *stage, u16 wzxDataId, u8 category, u8 variation)
{
    return CreateWazaSequence(stage, wzxDataId, category, variation);
}

void WazaSequence_Free(WazaSequence *sequence)
{
    if (sequence != NULL && wazaSequenceSysIsValidWaza(sequence)) {
        DeleteWaza(sequence);
    }
}

void WazaSequence_Stop(WazaSequence *sequence)
{
    if (sequence != NULL && wazaSequenceSysIsValidWaza(sequence)) {
        sequence->stopRequested = 1;
    }
}

void WazaSequence_Start(WazaSequence *handle, bool startCamera)
{
    if (WazaSequence *const sequence = handle) {
        if (wazaSequenceSysIsValidWaza(sequence)) {
            sequence->Start(startCamera);
        }
    }
}

bool WazaSequence::LoadData(u8 *data)
{
    MainSequenceEntry mainEntry(this, &data);
    if (stage == NULL) {
        return false;
    }

    WazaSequenceData *header = (WazaSequenceData *)data;
    data += sizeof(*header);
    lastEntry = header->entryCount - 1;
    motionType = header->motionType;
    if (header->version >= WAZA_DATA_DISTORTION_SCALE_VERSION) {
        u16 scale = header->distortionScale;
        f32 value;
        OSu16tof32(&scale, &value);
        distortionScale = value / USHRT_MAX;
    } else {
        distortionScale = 1.0f;
    }

    ModelSequence *model = GetModelSequence(stage);
    if (model != NULL) {
        switch (motionType) {
        case MODEL_MOTION_UNK11:
            if (model->maxMotionType < motionType) {
                motionType = MODEL_MOTION_DEFAULT;
            }
            break;
        case MODEL_MOTION_UNK12:
        case MODEL_MOTION_UNK13:
        case MODEL_MOTION_UNK14:
        case MODEL_MOTION_UNK15:
            if (model->maxMotionType < motionType) {
                motionType = MODEL_MOTION_UNK1;
            }
            break;
        }
    }

    flags = header->flags;
    cameraPartIndex = header->cameraPartIndex;
    data = (u8 *)OSRoundUp32B(data);
    if (header->version <= WAZA_DATA_LAST_LEGACY_FLAGS_VERSION) {
        flags |= WAZA_CAMERA_ALLOW_HOLD | WAZA_CAMERA_ALLOW_DOLLY |
                 WAZA_CAMERA_ALLOW_SWEEP | WAZA_CAMERA_ALLOW_ORBIT;
    }
    if (header->version <= WAZA_DATA_LAST_LEGACY_PLAYBACK_VERSION) {
        flags &= ~WAZA_DATA_LATER_PLAYBACK_FLAGS;
    }

    if (header->archive != NULL) {
        u32 resource = wazaSequenceSysGetResID();
        loadCamera(header->archive, WAZA_SEQUENCE_RESOURCE_GROUP_EFFECT, resource);
        GSresIsUniqueID(WAZA_SEQUENCE_RESOURCE_GROUP_EFFECT, resource, false);
        if (GSresGetResource(WAZA_SEQUENCE_RESOURCE_GROUP_EFFECT, resource) != NULL) {
            cameraID = resource;
        }
        data += OSRoundUp32B(header->archiveSize);
    } else {
        cameraID = 0;
    }

    if (lastEntry != 0) {
        for (u16 i = 0; i < lastEntry; i++) {
            SequenceEntry *entry;
            switch (((WazaSequenceEntryRecord *)data)->type) {
            case SEQUENCE_ENTRY_DATA_TYPE_CAMERA:
                entry = new CameraEntry(this, &data);
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_MODEL:
                entry = new ModelEntry(this, &data);
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_PARTICLE:
                entry = new ParticleEntry(this, &data);
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_EFFECT:
                entry = new EffectEntry(this, &data);
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_SOUND:
                entry = new SoundEntry(this, &data);
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_EVENT:
                entry = new EventEntry(this, &data);
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_LENS_FLARE:
                entry = new LensFlareEntry(this, &data);
                break;
            default:
                return false;
            }
            entry->Link();
        }

        SequenceEntry *entry = entries;
        startTime = 0.0f;
        for (; entry != NULL; entry = entry->next) {
            if (entry->startTime < startTime) {
                startTime = entry->startTime;
            }
        }
        if (startTime < 0.0f) {
            startTime = -startTime;
            for (SequenceEntry *entry = entries; entry != NULL; entry = entry->next) {
                entry->startTime += startTime;
                entry->time += startTime;
            }
        }
    }
    return true;
}

static inline f32 GetImpactTime(WazaSequence *waza, u8 impactPoint)
{
    NullSequence *stage = waza->stage;
    if (stage->isModel == MODEL_SEQUENCE_TAG) {
        return wazaSequenceSysGetWazaTime((ModelSequence *)stage, waza, impactPoint);
    }
    return wazaSequenceSysNullGetWazaTime(waza, impactPoint);
}

bool WazaSequence::IsImpactPoint(u8 impactPoint)
{
    if (impactPoint == WAZA_IMPACT_POINT_STOPPED) {
        return !playing;
    }
    f32 impactTime = GetImpactTime(this, impactPoint);
    return time >= impactTime;
}

SequenceEntry *WazaSequence::GetEntryFromID(u8 id)
{
    SequenceEntry *entry;

    for (entry = entries; entry != NULL; entry = entry->next) {
        if (entry->id == id) {
            return entry;
        }
    }
    return entry;
}

bool WazaSequence::Update(f32 delta)
{
    SequenceEntry *entry = entries;
    int waitingCount = 0;
    int activeCount = 0;

    time += delta;
    if (GetImpactTime(this, WAZA_IMPACT_POINT_LAST) > time) {
        activeCount++;
    }

    ModelSequence *model = GetModelSequence(stage);
    if (model != NULL) {
        if ((model->wazaCameraFlags & MODEL_WAZA_CAMERA_UP) != MODEL_WAZA_CAMERA_UP &&
            (model->wazaCameraFlags & MODEL_WAZA_CAMERA_DOWN) == MODEL_WAZA_CAMERA_DOWN) {
            f32 penultimateTime = GetImpactTime(this, WAZA_IMPACT_POINT_PENULTIMATE);
            if (penultimateTime < time) {
                return false;
            }
        }
        if (model->motionType != MODEL_MOTION_DEFAULT &&
            (model->wazaCameraFlags & MODEL_WAZA_CAMERA_MOTION_INACTIVE) != MODEL_WAZA_CAMERA_MOTION_INACTIVE) {
            activeCount++;
        }
    }

    for (; entry != NULL; entry = entry->next) {
        switch (entry->state) {
        case SEQUENCE_ENTRY_STATE_WAITING:
            if (entry->startTime <= START_TIME_TOLERANCE + time) {
                if (entry->Start()) {
                    activeCount++;
                } else {
                    entry->state = SEQUENCE_ENTRY_STATE_START_REJECTED;
                }
            } else {
                entry->time = entry->startTime;
                waitingCount++;
            }
            break;
        case SEQUENCE_ENTRY_STATE_PLAYING:
            if (!entry->Update(delta)) {
                entry->Stop(false);
            } else {
                activeCount++;
            }
            break;
        case SEQUENCE_ENTRY_STATE_STOPPED:
            break;
        case SEQUENCE_ENTRY_STATE_FINISHED:
            if (!entry->Update(delta)) {
                entry->Stop(false);
            }
            break;
        }
    }

    if (activeCount + waitingCount == 0) {
        return false;
    }
    return suppressPlaybackContinuation == 0;
}

void WazaSequence::ApplyStop()
{
    stopRequested = 0;
    if (playing) {
        RestoreStoppedStage(*this);

        for (SequenceEntry *entry = entries; entry != NULL; entry = entry->next) {
            entry->Stop(true);
        }

        SetDistortionStrength(BASE_DISTORTION_STRENGTH);
        for (GSgfxLayer *layer = GSgfxLayerGetLayerList(); layer != NULL; layer = layer->mNext) {
            UpdateDistortionLayer(*layer);
        }
        playing = 0;
        suppressPlaybackContinuation = 0;
    }
}

void WazaSequence::Start(bool startCamera)
{
    if (playing) {
        StopPlaybackForRelease(this, BASE_DISTORTION_STRENGTH);
    }
    wazaSequenceSysApplyStop();

    SequenceEntry *entry = entries;
    ModelSequence *model = GetModelSequence(stage);
    if (model != NULL) {
        _GSmodel *gsModel = GetModel(model);
        model->LinkWithWazaSequence(this);
        if (model->useExtendedWazaCameraShots && category == WAZA_SEQUENCE_CATEGORY_DEFENSE) {
            wazaSequenceSysResetAnimationExcept(model);
        }
        if (flags & WAZA_SEQUENCE_FLAG_DESTROY_PARTICLES) {
            model->DestroyParticles(!(flags & WAZA_SEQUENCE_FLAG_KEEP_PARTICLE_FAMILY), false);
        }
        if (flags & WAZA_SEQUENCE_FLAG_LINK_PARTICLE_BANK) {
            GSmodelLinkToGSparticleBank(gsModel, NULL);
        }
        model->ModelMotionStart();
        if ((flags & WAZA_SEQUENCE_FLAG_CHANGE_RENDER_LAYER) && wazaLayerChangeEnabled) {
            SetPlaybackLayer(gsModel, true);
        }
        if (startCamera) {
            battleCameraStartWaza(this);
        }
        if (flags & WAZA_SEQUENCE_FLAG_HIDE_OTHER_MODELS) {
            battleGridHideModelsExcept(model);
        }
    }

    playing = 1;
    for (; entry != NULL; entry = entry->next) {
        entry->state = SEQUENCE_ENTRY_STATE_WAITING;
    }

    SetDistortionStrength(BASE_DISTORTION_STRENGTH * distortionScale);
    for (GSgfxLayer *layer = GSgfxLayerGetLayerList(); layer != NULL; layer = layer->mNext) {
        UpdateDistortionLayer(*layer);
    }

    time = 0.0f;
    suppressPlaybackContinuation = 0;
    g_LastStartedWaza = Update(0.0f) ? this : NULL;
}

void WazaSequence::SetRenderCamera(_GScamera *camera)
{
    SequenceEntry *entry;

    for (entry = entries; entry != NULL; entry = entry->next) {
        bool active = entry->state == SEQUENCE_ENTRY_STATE_PLAYING || entry->state == SEQUENCE_ENTRY_STATE_FINISHED;
        if (active) {
            entry->SetRenderCamera(camera);
        }
    }
}

int WazaSequence::GetNumVariations(u16 wzxDataId, u16 category)
{
    int count = 0;

    if (category == WAZA_SEQUENCE_CATEGORY_NONE) {
        return 0;
    }
    if (category == WAZA_SEQUENCE_CATEGORY_GENERIC) {
        if (wzxDataId == GENERIC_WZX_ID_NONE || wzxDataId >= waza_generic_wzx_data_number) {
            return 0;
        }
        if (waza_generic_wzx_data[wzxDataId] != WAZA_RESOURCE_INDEX_NONE) {
            count = 1;
        }
    } else {
        u16 column = category - WAZA_SEQUENCE_CATEGORY_ATTACK;
        WazaExtWzxData *entry = waza_ext_wzx_data;

        if (wzxDataId == WAZA_WZX_ID_NONE || wzxDataId >= waza_wzx_data_number) {
            return 0;
        }
        if (waza_wzx_data[wzxDataId][column] != WAZA_RESOURCE_INDEX_NONE) {
            count = 1;
        }
        for (u32 i = 0; i < waza_ext_wzx_data_number; i++, entry++) {
            if (entry->wazaWzxId == wzxDataId && entry->resourceIndices[column] != WAZA_RESOURCE_INDEX_NONE) {
                count++;
            }
        }
    }
    return count;
}

WazaSequence::~WazaSequence()
{
    ReleaseWaza(this);
}

WazaSequence::WazaSequence(NullSequence *stage, u16 wzxDataId, u8 category, u8 variation)
{
    time = 0.0f;
    startTime = 0.0f;
    flags = 0;
    sequence = WAZA_WZX_ID_NONE;
    this->category = WAZA_SEQUENCE_CATEGORY_NONE;
    state = WAZA_LOAD_OK;
    resourceGroupID = 0;
    lastEntry = 0;
    motionType = MODEL_MOTION_DEFAULT;
    playing = 0;
    suppressPlaybackContinuation = 0;
    cameraPartIndex = 0;
    stopRequested = 0;
    cameraID = 0;
    entries = NULL;
    this->stage = NULL;
    next = NULL;
    prev = NULL;

    if (stage == NULL) {
        state = WAZA_LOAD_NO_RESOURCE;
        return;
    }
    if (category == WAZA_SEQUENCE_CATEGORY_NONE) {
        state = WAZA_LOAD_NO_RESOURCE;
        return;
    }

    ModelSequence *model = GetModelSequence(stage);
    u16 resourceIndex = wazaSequenceSysGetResourceID(model, wzxDataId, category, variation);
    if (resourceIndex == WAZA_RESOURCE_INDEX_NONE) {
        state = WAZA_LOAD_NO_RESOURCE;
        return;
    }

    u32 group = waza_resource_data[resourceIndex].groupID;
    u32 resource = waza_resource_data[resourceIndex].resourceID;
    if (group == 0 || resource == 0) {
        state = WAZA_LOAD_NO_RESOURCE;
        return;
    }

    u8 *data = (u8 *)wazaSequenceSysLoadResource(group, resource);
    resourceGroupID = group;
    if (data == NULL) {
        state = WAZA_LOAD_NO_RESOURCE;
        return;
    }

    sequence = wzxDataId;
    this->category = category;
    stage->Add(this);
    if (!LoadData(data)) {
        state = WAZA_LOAD_INVALID_DATA;
    }
}

/*
 * Releases the move data a sequence was loaded from: the archive the entries
 * were parsed into is released first, then every entry walks its own block and
 * releases the resources it holds. The header of the resource is read through
 * a temporary sequence entry, which advances the cursor past the sequence block.
 */
void WazaSequence::Unload(u8 *data)
{
    MainSequenceEntry entry(NULL, &data);
    WazaSequenceData *sequence = (WazaSequenceData *)data;
    data = (u8 *)(sequence + 1);
    u16 count = sequence->entryCount - 1;
    data = (u8 *)OSRoundUp32B(data);

    if (sequence->archive) {
        delete sequence->archive;
        sequence->archive = NULL;
    }
    if (sequence->archiveSize) {
        data += OSRoundUp32B(sequence->archiveSize);
    }

    if (count != 0) {
        for (u16 i = 0; i < count; i++) {
            switch (((WazaSequenceEntryRecord *)data)->type) {
            case SEQUENCE_ENTRY_DATA_TYPE_CAMERA:
                CameraEntry::Unload(&data);
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_MODEL:
                ModelEntry::Unload(&data);
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_PARTICLE:
                ParticleEntry::Unload(&data);
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_EFFECT:
                EffectEntry::Unload(&data);
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_SOUND:
                SoundEntry::Unload(&data);
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_EVENT:
                EventEntry::Unload(&data);
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_LENS_FLARE:
                LensFlareEntry::Unload(&data);
                break;
            }
        }
    }
}

/*
 * Reads the move data of a sequence: the archive the entries are packed in is
 * parsed first, then every entry walks its own block and loads the resources
 * it plays back. The resource identity the sequence system hands out is taken
 * first, so the entries that load their resources are registered behind it.
 * The sequence reports whether all of its entries could be loaded. The data of
 * the resource is left as it is when an entry fails; the caller releases it
 * through Unload.
 */
bool WazaSequence::Load(u8 *data, u32, u32)
{
    MainSequenceEntry entry(NULL, &data);
    wazaSequenceSysGetResID();
    WazaSequenceData *sequence = (WazaSequenceData *)data;
    data = (u8 *)(sequence + 1);
    u16 count = sequence->entryCount - 1;
    data = (u8 *)OSRoundUp32B(data);

    sequence->archive = NULL;
    if (sequence->archiveSize) {
        HSD_Archive *archive = new HSD_Archive;
        if (archive) {
            sequence->archive = archive;
            HSD_ArchiveParse(archive, data, sequence->archiveSize);
        }
        data += OSRoundUp32B(sequence->archiveSize);
    }

    if (count != 0) {
        for (u16 i = 0; i < count; i++) {
            switch (((WazaSequenceEntryRecord *)data)->type) {
            case SEQUENCE_ENTRY_DATA_TYPE_CAMERA:
                if (!CameraEntry::Load(&data)) {
                    return false;
                }
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_MODEL:
                if (!ModelEntry::Load(&data)) {
                    return false;
                }
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_PARTICLE:
                if (!ParticleEntry::Load(&data)) {
                    return false;
                }
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_EFFECT:
                if (!EffectEntry::Load(&data)) {
                    return false;
                }
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_SOUND:
                if (!SoundEntry::Load(&data)) {
                    return false;
                }
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_EVENT:
                if (!EventEntry::Load(&data)) {
                    return false;
                }
                break;
            case SEQUENCE_ENTRY_DATA_TYPE_LENS_FLARE:
                if (!LensFlareEntry::Load(&data)) {
                    return false;
                }
                break;
            default:
                return false;
            }
        }
    }
    return true;
}
