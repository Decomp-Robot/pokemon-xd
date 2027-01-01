#ifndef WAZA_SEQUENCE_ENTRY_H
#define WAZA_SEQUENCE_ENTRY_H

#include <types.h>
#include <GScamera.h>
#include <GSattach.h>
#include <app/wazaSequence/nullJointName.h>
#include <GSmodel.h>
#include <GSsnd.h>
#include <GSeffect.h>
#include <wazaSequence.h>

struct _GSparticleGen;

enum enumSequenceEntryDataType {
    SEQUENCE_ENTRY_DATA_TYPE_MAIN,
    SEQUENCE_ENTRY_DATA_TYPE_CAMERA,
    SEQUENCE_ENTRY_DATA_TYPE_MODEL,
    SEQUENCE_ENTRY_DATA_TYPE_PARTICLE,
    SEQUENCE_ENTRY_DATA_TYPE_EFFECT,
    SEQUENCE_ENTRY_DATA_TYPE_SOUND,
    SEQUENCE_ENTRY_DATA_TYPE_EVENT,
    SEQUENCE_ENTRY_DATA_TYPE_LENS_FLARE
};

struct WazaSequenceEntryRecord {
    s32 id;
    enumSequenceEntryDataType type;
    enumNullJointName stageJoint;
    GSattachMode stageJointType;
    s32 linkedEntryID;
    s32 startFrameIndex;
    s32 linkedFrameIndex;
    s32 frameIndex;
    f32 times[16];
    s32 flags;
    s32 linkedJoint;
    s32 reserved;
    s32 refEntryID;
};

enum SequenceEntryState {
    SEQUENCE_ENTRY_STATE_START_REJECTED = -1,
    SEQUENCE_ENTRY_STATE_WAITING,
    SEQUENCE_ENTRY_STATE_PLAYING,
    SEQUENCE_ENTRY_STATE_STOPPED,
    SEQUENCE_ENTRY_STATE_FINISHED
};

enum SequenceEntryFlags {
    SEQUENCE_ENTRY_FLAG_LINK_TRANSFORM = 1,
    SEQUENCE_ENTRY_FLAG_DETACH_AFTER_UPDATE = 2,
    SEQUENCE_ENTRY_FLAG_LOCAL = 4,
    SEQUENCE_ENTRY_FLAG_NORMALISED_SCALE = 8,
    SEQUENCE_ENTRY_FLAG_KEEP_SCALE_Y = 16,
    SEQUENCE_ENTRY_FLAG_UNIT_SCALE = 32
};

enum SequenceEntryLinkID {
    SEQUENCE_ENTRY_LINK_NONE = 255
};

enum SoundEntryFlags {
    SOUND_ENTRY_FLAG_MUSIC_EFFECT = 0x1,
    SOUND_ENTRY_FLAG_EMITTER = 0x2,
    SOUND_ENTRY_FLAG_COMPRESSION_MASK = 0xC,
    SOUND_ENTRY_FLAG_COMPRESSION_NEGATIVE = 0x4,
    SOUND_ENTRY_FLAG_COMPRESSION_NONE = 0x8,
    SOUND_ENTRY_FLAG_COMPRESSION_POSITIVE = 0xC
};

enum ParticleEntryFlags {
    PARTICLE_ENTRY_FLAG_BANK_GENERATOR = 1,
    PARTICLE_ENTRY_FLAG_LINK_CHILDREN = 2,
    PARTICLE_ENTRY_FLAG_OFFSET_ROTATION_IN_LOCAL = 4,
    PARTICLE_ENTRY_FLAG_VELOCITY_ROTATION_IN_LOCAL = 8,
    PARTICLE_ENTRY_FLAG_OFFSET_ROTATION_MODE = 16,
    PARTICLE_ENTRY_FLAG_ENABLE_ANGLE_RADIUS_SCALE = 32,
    PARTICLE_ENTRY_FLAG_UNK_64 = 64,
    PARTICLE_ENTRY_FLAG_PARTICLE_TEXTURE_SCALING = 128,
    PARTICLE_ENTRY_FLAG_TORNADO_SCALING = 256,
    PARTICLE_ENTRY_FLAG_ANGLE_RADIUS_SCALE = 512,
    PARTICLE_ENTRY_FLAG_TORNADO_SCALING_MODE = 1024,
    PARTICLE_ENTRY_FLAG_NODE_SCALING = 2048,
    PARTICLE_ENTRY_FLAG_RANDOM_VELOCITY_SCALING = 4096
};

enum ModelEntryJointFlags {
    MODEL_ENTRY_JOINT_RENDER_LAYER = 1,
    MODEL_ENTRY_JOINT_FINISH_ON_ANIMATION_END = 2,
    MODEL_ENTRY_JOINT_60FPS_ANIMATION = 4,
    MODEL_ENTRY_JOINT_KEEP_OFFSET_NULL = 8,
    MODEL_ENTRY_JOINT_BOUND_ALIGN = 16,
    MODEL_ENTRY_JOINT_SHADOW = 32
};

enum CameraShakeAxis {
    CAMERA_SHAKE_AXIS_X = 1,
    CAMERA_SHAKE_AXIS_Y = 2,
    CAMERA_SHAKE_AXIS_Z = 4
};

enum CameraShakePower {
    CAMERA_SHAKE_POWER_LOW = 8,
    CAMERA_SHAKE_POWER_MEDIUM = 16,
    CAMERA_SHAKE_POWER_HIGH = 32
};

class SequenceEntry {
public:
    SequenceEntry(enumSequenceEntryDataType type, WazaSequence *sequence, u8 **data);
    virtual ~SequenceEntry();

    void Link();

    virtual u8 Start();
    virtual bool Update(f32 delta);
    virtual void End();
    virtual void Stop(bool force);
    virtual void SetRenderCamera(_GScamera *camera);

    u8 id;
    u8 linkedEntryID;
    u8 startFrameIndex;
    u8 linkedFrameIndex;
    u8 frameIndex;
    u8 refEntryID;
    u16 flags;
    enumSequenceEntryDataType type;
    u8 stageJoint;
    u8 stageJointType;
    s16 linkedJoint;
    f32 *frameTimes;
    SequenceEntryState state;
    f32 startTime;
    f32 time;
    SequenceEntry *next;
    SequenceEntry *prev;
    WazaSequence *sequence;
};

class MainSequenceEntry : public SequenceEntry {
public:
    MainSequenceEntry(WazaSequence *sequence, u8 **data);
    virtual ~MainSequenceEntry();
};

class CameraEntry : public SequenceEntry {
public:
    CameraEntry(WazaSequence *sequence, u8 **data);
    virtual ~CameraEntry();

    virtual u8 Start();
    virtual bool Update(f32 delta);
    virtual void Stop(bool force);

    static void Unload(u8 **data);
    static bool Load(u8 **data);

    enum Mode {
        CAMERA_ENTRY_MODE_TIMED,
        CAMERA_ENTRY_MODE_SHAKE,
        CAMERA_ENTRY_MODE_HELD,
        CAMERA_ENTRY_MODE_SKIP
    };
    Mode mode;
    union {
        f32 duration;
        s32 shakeType;
    } param;
};

class ModelEntry : public SequenceEntry {
public:
    ModelEntry(WazaSequence *sequence, u8 **data);
    virtual ~ModelEntry();

    virtual u8 Start();
    virtual bool Update(f32 delta);
    virtual void Stop(bool force);
    virtual void SetRenderCamera(_GScamera *camera);

    static void Unload(u8 **data);
    static bool Load(u8 **data);

    u32 resourceID;
    GSmodelAnimType animationMode;
    s32 animationID;
    GSmodelAnimType textureMode;
    s32 textureID;
    s32 stageAttachPartIndex;
    u16 jointMask;
    u8 attachStage;
    u8 attached;
    _GSmodel *model;
};

class ParticleEntry : public SequenceEntry {
public:
    ParticleEntry(WazaSequence *sequence, u8 **data);
    virtual ~ParticleEntry();

    virtual u8 Start();
    virtual bool Update(f32 delta);
    virtual void End();
    virtual void Stop(bool force);
    virtual void SetRenderCamera(_GScamera *camera);

    static void Unload(u8 **data);
    static bool Load(u8 **data);

    u32 generatorIndex;
    u32 particleFlags;
    _GSparticleBank *bank;
    _GSparticleGen *generator;
    s32 attached;
};

enum EffectKind {
    EFFECT_KIND_NONE = -1,
    EFFECT_KIND_FILTER,
    EFFECT_KIND_BONE_FILL,
    EFFECT_KIND_LEAF = 5,
    EFFECT_KIND_ENV_MAP,
    EFFECT_KIND_BLUR,
    EFFECT_KIND_BILLBOARD = 9,
};

struct EffectTimeRecord {
    union {
        f32 from;
        GXColor fromColor;
    };
    union {
        f32 to;
        GXColor toColor;
    };
    f32 duration;
    u8 reserved[4];
};

class EffectEntry : public SequenceEntry {
public:
    EffectEntry(WazaSequence *sequence, u8 **data);
    virtual ~EffectEntry();

    virtual u8 Start();
    virtual bool Update(f32 delta);
    virtual void End();
    virtual void Stop(bool force);

    static void Unload(u8 **data);
    static bool Load(u8 **data);

    GSeffect *effect;
    union {
        EffectTimeRecord *timeTable;
        f32 playTime;
    };
    union {
        f32 recordTime;
        f32 duration;
    };
    union {
        u8 recordCount;
        u8 finishImmediately;
    };
    union {
        u8 recordIndex;
        u8 checkDuration;
    };
    u16 reserved;
    u8 hasTimeTable;
    u8 kind;

private:
    void boneFillEffectLoad(u8 **stream);
    void blurEffectLoad(u8 **stream);
    void envMapEffectLoad(u8 **stream);
    void filterEffectLoad(u8 **stream);
};

class SoundEntry : public SequenceEntry {
public:
    SoundEntry(WazaSequence *sequence, u8 **data);
    virtual ~SoundEntry();

    virtual u8 Start();
    virtual bool Update(f32 delta);
    virtual void Stop(bool force);

    static void Unload(u8 **data);
    static bool Load(u8 **data);

    long soundID;
    u16 soundFlags;
    u8 minVolume;
    f32 maxDistance;
    GSsndEmitter *emitter;
};

class EventEntry : public SequenceEntry {
public:
    EventEntry(WazaSequence *sequence, u8 **data);
    virtual ~EventEntry();

    virtual u8 Start();
    virtual bool Update(f32 delta);

    static void Unload(u8 **data);
    static bool Load(u8 **data);

    enum EventType {
        EVENT_ENTRY_SLEEP,
        EVENT_ENTRY_WAKE_UP,
        EVENT_ENTRY_HIDE,
        EVENT_ENTRY_SHOW,
        EVENT_ENTRY_REMOVE_NULL,
        EVENT_ENTRY_FLY,
        EVENT_ENTRY_LAND,
        EVENT_ENTRY_FREEZE,
        EVENT_ENTRY_UNK8,
        EVENT_ENTRY_UNFREEZE
    };
    EventType eventType;
};

class LensFlareEntry : public SequenceEntry {
public:
    LensFlareEntry(WazaSequence *sequence, u8 **data);
    virtual ~LensFlareEntry();

    virtual u8 Start();
    virtual bool Update(f32 delta);
    virtual void Stop(bool force);

    static void Unload(u8 **data);
    static bool Load(u8 **data);

    u32 handle;
    f32 duration;
    u32 size;
};

#endif
