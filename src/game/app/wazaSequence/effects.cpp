#include <app/wazaSequence/wazaSequenceEntry.h>
#include <app/wazaSequence/boneFill.h>
#include <app/effects/blur.h>
#include <app/effects/envMap.h>
#include <app/effects/filter.h>
#include <dolphin/os.h>

namespace {

struct BoneFillEffectParameters {
    enumNullJointName startJoint;
    enumNullJointName endJoint;
    f32 baseLength;
    u32 archiveSize;
    _GSparticleBank* particleBank;
    u32 reserved;
};

struct BlurEffectParameters {
    u32 recordCount;
    u32 reserved;
    u32 framebuffer;
};

struct EnvMapEffectParameters {
    s32 mode;
    s32 type;
    u32 recordCount;
    u32 reserved;
};

const s32 FILTER_FLAG_OVERRIDE_PE = 1;

struct FilterEffectParameters {
    FilterMode mode;
    u32 recordCount;
    u32 reserved;
    s32 flags;
};

}

void EffectEntry::boneFillEffectLoad(u8** stream)
{
    BoneFillEffectParameters* parameters = (BoneFillEffectParameters*)*stream;
    _GSparticleBank* particleBank = 0;

    *stream += sizeof(BoneFillEffectParameters);
    *stream = (u8*)OSRoundUp32B(*stream);
    *stream += OSRoundUp32B(parameters->archiveSize);

    if (refEntryID != 0) {
        EffectEntry* linkedEntry = (EffectEntry*)sequence->GetEntryFromID(refEntryID);
        if (linkedEntry->effect != NULL) {
            particleBank = ((boneFillEffect*)linkedEntry->effect)->mParticleBank;
        }
    } else {
        particleBank = parameters->particleBank;
    }

    effect = new boneFillEffect(particleBank, parameters->startJoint, parameters->endJoint,
                                parameters->baseLength);
}

void EffectEntry::blurEffectLoad(u8** stream)
{
    BlurEffectParameters* parameters = (BlurEffectParameters*)*stream;

    *stream += sizeof(BlurEffectParameters);
    hasTimeTable = true;
    timeTable = *stream;
    recordCount = parameters->recordCount;
    recordTime = 0.0f;
    recordIndex = 0;
    *stream += recordCount * TIME_TABLE_RECORD_SIZE;

    effect = new blurEffect(parameters->framebuffer != 0);
}

void EffectEntry::envMapEffectLoad(u8** stream)
{
    EnvMapEffectParameters* parameters = (EnvMapEffectParameters*)*stream;

    *stream += sizeof(EnvMapEffectParameters);
    hasTimeTable = true;
    timeTable = *stream;
    recordCount = parameters->recordCount;
    recordTime = 0.0f;
    recordIndex = 0;
    *stream += recordCount * TIME_TABLE_RECORD_SIZE;

    effect = new envMapEffect(parameters->mode, parameters->type);
}

void EffectEntry::filterEffectLoad(u8** stream)
{
    bool overridePE = false;
    bool floorFilter = false;
    FilterEffectParameters* parameters = (FilterEffectParameters*)*stream;

    *stream += sizeof(FilterEffectParameters);
    hasTimeTable = true;
    timeTable = *stream;
    recordCount = parameters->recordCount;
    recordTime = 0.0f;
    recordIndex = 0;
    *stream += recordCount * TIME_TABLE_RECORD_SIZE;

    switch (parameters->mode) {
    case FILTER_MODE_SCREEN_FILTER:
        effect = new filterEffect;
        break;

    case FILTER_MODE_FLOOR_FILTER:
        floorFilter = true;
    case FILTER_MODE_MODEL_FILTER:
        if ((parameters->flags & FILTER_FLAG_OVERRIDE_PE) == FILTER_FLAG_OVERRIDE_PE) {
            overridePE = true;
        }
        effect = new filterEffect(floorFilter, overridePE);
        break;
    }
}
