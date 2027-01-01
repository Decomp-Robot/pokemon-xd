#include <types.h>
#include <new.h>
#include <dolphin/os.h>
#include <HSDArchive.h>
#include <GSparticle.h>
#include <ModelSequence.h>
#include <app/wazaSequence/partAnimData.h>
#include <fsysGroupIds.h>
#include <fsysResourceIds.h>

static const u16 MODEL_SEQUENCE_DATA_TYPE = 12;
static const u32 MODEL_SEQUENCE_MOTION_RECORD_SIZE = 208;

void _sequenceModelAnimEndedCallback(_GSmodel *model, _GSmodelAnimCBData *data);
void _eyeAnimEnded(_GSmodel *model, _GSmodelAnimCBData *data);
void _mouthAnimEnded(_GSmodel *model, _GSmodelAnimCBData *data);

struct ModelSequenceData {
    s32 archiveSize;
    HSD_Archive *archive;
    s32 particleBankSize;
    _GSparticleBank *particleBank;
    u32 motionCount;
    u32 modelSize;
    u16 modelID;
    u16 dataType;
    PartAnimData partAnimations[4];
    u8 flags;
    u16 distortionPartIndex;
    u8 distortionMaterialIndex;
    u16 headPartIndex;
    s32 colorSwapChannels[4];
    GScolor modulation;
};

void ModelSequence::Unload(u8 *data)
{
    ModelSequenceData *resource = (ModelSequenceData *)data;

    if (resource->archive) {
        delete resource->archive;
        resource->archive = NULL;
    }
    if (resource->particleBank) {
        GSparticleFree(resource->particleBank);
        resource->particleBank = NULL;
    }
}

bool ModelSequence::Load(u8 *data, u32 group, u32 res)
{
    ModelSequenceData *resource = (ModelSequenceData *)data;

    if (resource->dataType == MODEL_SEQUENCE_DATA_TYPE && resource->archiveSize != 0) {
        data += sizeof(ModelSequenceData);
        data += resource->motionCount * MODEL_SEQUENCE_MOTION_RECORD_SIZE;
        data = (u8 *)OSRoundUp32B(data);

        if (resource->particleBankSize != 0) {
            resource->particleBank = NULL;
            data += OSRoundUp32B(resource->particleBankSize);
        } else {
            resource->particleBank = NULL;
        }

        if ((group == FSYS_GROUP_ID_PKX_ARBOK &&
             res == FSYS_RESOURCE_ID_PKX_ARBOK) ||
            (group == FSYS_GROUP_ID_PKX_ISHITSUBUTE &&
             res == FSYS_RESOURCE_ID_PKX_ISHITSUBUTE) ||
            (group == FSYS_GROUP_ID_PKX_PATCHEEL &&
             res == FSYS_RESOURCE_ID_PKX_PATCHEEL)) {
            resource->archive = NULL;
        } else {
            HSD_Archive *archive = new HSD_Archive;
            if (archive) {
                resource->archive = archive;
                HSD_ArchiveParse(archive, data, resource->archiveSize);
            } else {
                resource->archive = NULL;
                return false;
            }
        }
        return true;
    }

    resource->archive = NULL;
    resource->particleBank = NULL;
    return false;
}

bool ModelSequence_Load(u8 *data, u32 group, u32 res)
{
    return ModelSequence::Load(data, group, res);
}

ModelSequence *New_ModelSequence(u16 pkxDataId, u32 rnd, bool shiny)
{
    ModelSequence *sequence = new ModelSequence(pkxDataId, rnd, shiny);
    if (sequence == NULL) {
        return NULL;
    }
    sequence->next = g_Sequences;
    g_Sequences = sequence;
    if (sequence->loadFailed) {
        delete sequence;
        return NULL;
    }
    return sequence;
}

ModelSequence *New_ModelSequence(u16 trainerDataId)
{
    ModelSequence *sequence = new ModelSequence(trainerDataId);
    if (sequence == NULL) {
        return NULL;
    }
    sequence->next = g_Sequences;
    g_Sequences = sequence;
    if (sequence->loadFailed) {
        delete sequence;
        return NULL;
    }
    return sequence;
}

void sequenceAnimEndCallback(_GSmodel *model, _GSmodelAnimCBData *data)
{
    _sequenceModelAnimEndedCallback(model, data);
    _eyeAnimEnded(model, data);
    _mouthAnimEnded(model, data);
}
