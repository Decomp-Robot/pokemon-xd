#ifndef MODEL_SEQUENCE_H
#define MODEL_SEQUENCE_H

#include <NullSequence.h>
#include <GSmodel.h>
#include <app/wazaSequence/nullJointName.h>

struct GSpart;

enum TemplateExpFlags {
    TEMPLATE_EXP_LOCK_TARGET_HEIGHT = 0x10,
    TEMPLATE_EXP_CAMERA_PART_OVERRIDE = 0x20
};

enum ModelWazaCameraFlag {
    MODEL_WAZA_CAMERA_ROOT_OFFSET_Y = 0x01,
    MODEL_WAZA_CAMERA_MOTION_INACTIVE = 0x04,
    MODEL_WAZA_CAMERA_UP = 0x08,
    MODEL_WAZA_CAMERA_DOWN = 0x10
};

enum ModelMotionType {
    MODEL_MOTION_DEFAULT,
    MODEL_MOTION_UNK1,
    MODEL_MOTION_UNK2,
    MODEL_MOTION_UNK3,
    MODEL_MOTION_TRAINER_DAMAGE_REACTION,
    MODEL_MOTION_UNK5,
    MODEL_MOTION_UNK6,
    MODEL_MOTION_UNK7,
    MODEL_MOTION_DEFENSE_FIRST,
    MODEL_MOTION_DEFENSE_SECOND,
    MODEL_MOTION_DOWN,
    MODEL_MOTION_UNK11,
    MODEL_MOTION_UNK12,
    MODEL_MOTION_UNK13,
    MODEL_MOTION_UNK14,
    MODEL_MOTION_UNK15,
    MODEL_MOTION_ALTERNATE_IDLE
};

struct TemplateExpFileHeader {
    s32 phaseCount;
    u8 _04[4];
    u32 flags;
    f32 times[16];
    u32 cameraParts[33];
};

/*
 * Pokemon stage of the waza sequence display (wazaSequence.a modelSequence.o):
 * the model of a species that plays back the sequences loaded onto it, which is
 * what the relive ceremony and the evolution demo show the moves of a Pokemon
 * on. The model is built for the species of the Pokemon, and the random number
 * and the shiny flag of the Pokemon record it was built from are what the model
 * is drawn with.
 */
class ModelSequence : public NullSequence {
public:
    ModelSequence(u16 species);
    ModelSequence(u16 species, u32 rnd, bool shiny);
    virtual ~ModelSequence();

    virtual void Update(f32 delta);
    virtual void GetPosition(GSvec *position);
    virtual void GetRotation(GSvec *rotation);
    virtual void GetScale(GSvec *scale);
    virtual void SetPosition(GSvec *position);
    virtual void SetRotation(GSvec *rotation);
    virtual void SetScale(GSvec *scale);
    virtual void SetVisibility(bool visible);

    void DoModelAnimation(int animation);
    void DoDefaultAnimation(GSmodelAnimType animationType, bool resetStatus);
    void DestroyParticles(bool killFamily, bool resetAnimation);
    void LinkWithWazaSequence(WazaSequence *waza);
    void ModelMotionStart();
    void Talk();
    void CopyState(ModelSequence *other);
    void SetFlags(u8 flags);
    void SetDefaultFlags();
    void ResetStatus(u8 status);
    void SetStatus(u8 status);

    f32 GetModelScale(bool useRootScale) const;
    GSpart *GetPart(enumNullJointName joint);
    void Sleep();
    void WakeUp();
    void Fly(bool useVelocity);
    void Land();
    void Freeze();
    void UnFreeze();
    void ResetPosition();
    void ResetRotation();
    void ResetScale();

    // Hand the data of the model the sequence was read from back to the systems
    // that own its parts once the resource it was read into is released.
    static bool Load(u8 *data, u32 group, u32 res);
    static void Unload(u8 *data);

    u32 resourceId;             // 0x3C: loaded model resource ID.
    u32 randomSeed;             // 0x40: seed supplied when creating the Pokemon model.
    u16 resourceKey;            // 0x44: selected model resource key.
    u8 _46[10];
    s8 modelSize;
    u8 maxMotionType;
    u8 motionType;
    u8 _53;
    u8 wazaCameraFlags;
    bool flipWazaCameraYaw;
    u8 useExtendedWazaCameraShots;
    bool shiny;                 // 0x57: shiny state supplied when creating the model.
    bool partAttached;
    u8 _59[5];
    bool colorSwapEnabled;      // 0x5E: enable model color swapping.
    bool modulationEnabled;     // 0x5F: enable model modulation.
    bool colorStateApplied;     // 0x60: model color settings are applied.
    bool lookTargetEnabled;
    u8 _62[22];
    ModelSequence *lookTarget;
    ModelSequence *lookWatcher;
    u8 opaqueFields[20];
    _GSmodel *model;            // 0x94: engine model used for transforms.
    _GSparticleBank *particleBank;
    TemplateExpFileHeader *templates;
    u8 _A0[28];
};

ModelSequence *New_ModelSequence(u16 pkxDataId, u32 rnd, bool shiny);
ModelSequence *New_ModelSequence(u16 trainerDataId);

extern "C" bool ModelSequence_Load(u8 *data, u32 group, u32 res);

#endif
