#include <app/wazaSequence/effectRecords.h>
#include <app/wazaSequence/wazaSequenceEntry.h>
#include <app/wazaSequence/boneFill.h>
#include <app/effects/blur.h>
#include <app/effects/envMap.h>
#include <app/effects/filter.h>
#include <dolphin/os.h>

namespace {

const s32 FILTER_FLAG_OVERRIDE_PE = 1;

}

void EffectEntry::boneFillEffectLoad(u8** stream)
{
    BoneFillEffectRecord* parameters = (BoneFillEffectRecord*)*stream;
    _GSparticleBank* particleBank = 0;

    *stream += sizeof(BoneFillEffectRecord);
    *stream = (u8*)OSRoundUp32B(*stream);
    *stream += OSRoundUp32B(parameters->dataSize);

    if (refEntryID != 0) {
        EffectEntry* linkedEntry = (EffectEntry*)sequence->GetEntryFromID(refEntryID);
        if (linkedEntry->effect != NULL) {
            particleBank = ((boneFillEffect*)linkedEntry->effect)->mParticleBank;
        }
    } else {
        particleBank = parameters->bank;
    }

    effect = new boneFillEffect(particleBank, parameters->startJoint, parameters->endJoint,
                                parameters->baseLength);
}

void EffectEntry::blurEffectLoad(u8** stream)
{
    BlurEffectRecord* parameters = (BlurEffectRecord*)*stream;

    *stream += sizeof(BlurEffectRecord);
    hasTimeTable = true;
    timeTable = (EffectTimeRecord *)*stream;
    recordCount = parameters->recordCount;
    recordTime = 0.0f;
    recordIndex = 0;
    *stream += recordCount * sizeof(EffectTimeRecord);

    effect = new blurEffect(parameters->framebuffer != 0);
}

void EffectEntry::envMapEffectLoad(u8** stream)
{
    EnvMapEffectRecord* parameters = (EnvMapEffectRecord*)*stream;

    *stream += sizeof(EnvMapEffectRecord);
    hasTimeTable = true;
    timeTable = (EffectTimeRecord *)*stream;
    recordCount = parameters->recordCount;
    recordTime = 0.0f;
    recordIndex = 0;
    *stream += recordCount * sizeof(EffectTimeRecord);

    effect = new envMapEffect(parameters->mode, parameters->type);
}

void EffectEntry::filterEffectLoad(u8** stream)
{
    bool overridePE = false;
    bool floorFilter = false;
    FilterEffectRecord* parameters = (FilterEffectRecord*)*stream;

    *stream += sizeof(FilterEffectRecord);
    hasTimeTable = true;
    timeTable = (EffectTimeRecord *)*stream;
    recordCount = parameters->recordCount;
    recordTime = 0.0f;
    recordIndex = 0;
    *stream += recordCount * sizeof(EffectTimeRecord);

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
