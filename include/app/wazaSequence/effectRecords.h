#ifndef WAZA_SEQUENCE_EFFECT_RECORDS_H
#define WAZA_SEQUENCE_EFFECT_RECORDS_H

#include <app/wazaSequence/wazaSequenceEntry.h>
#include <app/effects/filter.h>
#include <GSmaterial.h>

struct HSD_Archive;
struct _GSparticleBank;

struct FilterEffectRecord {
    FilterMode mode;
    u32 recordCount;
    u32 reserved;
    s32 flags;
};

struct BoneFillEffectRecord {
    enumNullJointName startJoint;
    enumNullJointName endJoint;
    f32 baseLength;
    u32 dataSize;
    _GSparticleBank *bank;
    s32 reserved;
};

struct EnvMapEffectRecord {
    GSmaterialEnvMapMode mode;
    GSmaterialEnvMapType type;
    u32 recordCount;
    u32 reserved;
};

struct BlurEffectRecord {
    u32 recordCount;
    u32 reserved;
    u32 framebuffer;
};

struct LeafEffectParameters {
    f32 scale;
    f32 scaleRandom;
    f32 distance;
    f32 distanceRandom;
    f32 controlDistance;
    f32 controlDistanceRandom;
    f32 fall;
    f32 speed;
    f32 initialDistance;
    f32 initialDistanceRandom;
    u32 leafCount;
    f32 fadeTime;
    u32 reserved;
    s32 modelSize;
    HSD_Archive* modelArchive;
    u32 reservedTail;
};

struct BillboardEffectParameters {
    s32 archiveSize;
    HSD_Archive* modelArchive;
    s32 bankSize;
    _GSparticleBank* bank;
    u32 animationIndex;
    u32 generatorIndex;
    GSmodelAnimType animationMode;
    u8 unusedTail[4];
};

#endif
