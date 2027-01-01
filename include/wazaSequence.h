#ifndef WAZASEQUENCE_H
#define WAZASEQUENCE_H

#include <types.h>
#include <sequence.h>
#include <NullSequence.h>
#include <ModelSequence.h>
#include <app/wazaSequence/wazaWZXData.h>

class SequenceEntry;

static const u32 WAZA_SEQUENCE_RESOURCE_GROUP_EFFECT = 20000;
static const u32 WAZA_SEQUENCE_CAMERA_PART_CENTER = 16;

enum WazaImpactPoint {
    WAZA_IMPACT_POINT_BASE,
    WAZA_IMPACT_POINT_SECOND,
    WAZA_IMPACT_POINT_PENULTIMATE,
    WAZA_IMPACT_POINT_LAST,
    WAZA_IMPACT_POINT_STOPPED
};

enum WazaSequenceFlags {
    WAZA_SEQUENCE_FLAG_CHANGE_RENDER_LAYER = 0x00000002,
    WAZA_SEQUENCE_FLAG_ZERO_OFFSET = 0x00000004,
    WAZA_SEQUENCE_FLAG_MIRROR = 0x00000080,
    WAZA_SEQUENCE_FLAG_WIDE_FRAME = 0x00000200,
    WAZA_SEQUENCE_FLAG_CLOSE_FRAME = 0x00000400,
    WAZA_SEQUENCE_FLAG_MEDIUM_FRAME = 0x00000800,
    WAZA_SEQUENCE_FLAG_WIDE_FRAME_ALT = 0x00001000,
    WAZA_SEQUENCE_FLAG_IGNORE_STAGE_VISIBILITY = 0x00002000,
    WAZA_SEQUENCE_FLAG_CENTER_BOUNDS = 0x00004000,
    WAZA_SEQUENCE_FLAG_KEEP_PARTICLE_FAMILY = 0x00008000,
    WAZA_SEQUENCE_FLAG_OVERVIEW = 0x00200000,
    WAZA_SEQUENCE_FLAG_TARGET_HEIGHT = 0x00400000,
    WAZA_SEQUENCE_FLAG_NORMALISED_SCALE = 0x00800000,
    WAZA_SEQUENCE_FLAG_FORCE_SCALE_Y = 0x01000000,
    WAZA_SEQUENCE_FLAG_STAGE_MODEL_SCALE = 0x10000000,
    WAZA_SEQUENCE_FLAG_FLIP_ROTATION = 0x02000000,
    WAZA_SEQUENCE_FLAG_HIDE_OTHER_MODELS = 0x04000000,
    WAZA_SEQUENCE_FLAG_LINK_PARTICLE_BANK = 0x08000000,
    WAZA_SEQUENCE_FLAG_UNIT_SCALE = 0x20000000,
    WAZA_SEQUENCE_FLAG_SKIP_TARGET_OFFSET = 0x40000000,
    WAZA_SEQUENCE_FLAG_DESTROY_PARTICLES = 0x80000000
};

/*
 * A waza sequence plays back the move sequence that was loaded for it on the
 * stage of a Pokemon. The move data of the sequence is read into the resource
 * named by its resource id and handed back to the systems that own its parts
 * through Unload once that resource is released; the camera the sequence is
 * rendered with is a resource of its own.
 */
class WazaSequence {
public:
    WazaSequence(NullSequence *stage, u16 sequence, u8 category, u8 variation);
    ~WazaSequence();

    SequenceEntry *GetEntryFromID(u8 id);
    bool IsImpactPoint(u8 impactPoint);
    bool Update(f32 delta);
    void ApplyStop();
    void Start(bool startCamera);
    void SetRenderCamera(_GScamera *camera);
    bool LoadData(u8 *data);

    static int GetNumVariations(u16 sequence, u16 category);

    static bool Load(u8 *data, u32 group, u32 res);
    static void Unload(u8 *data);

    f32 time;                 // playback position within the sequence.
    f32 startTime;            // position the timing of the sequence is measured from.
    u32 flags;                // playback and render flags read from the move data.
    u16 sequence;             // index of the sequence on the move.
    u8 category;              // category the sequence was loaded for.
    u8 state;                 // zero while the sequence is usable, set on failure.
    u16 resourceGroupID;
    u8 lastEntry;             // index of the last entry found in the move data.
    u8 motionType;            // motion type the timing tables are selected by.
    u8 playing;               // set while the sequence is playing back.
    u8 suppressPlaybackContinuation;
    u8 cameraPartIndex;
    u8 stopRequested;         // set when the sequence has been asked to stop.
    f32 distortionScale;      // normalised distortion strength read from the move data.
    u32 cameraID;             // id of the camera resource the sequence is rendered
                              // with, in the camera resource group.
    SequenceEntry *entries;   // entries the sequence is made of.
    NullSequence *stage;      // stage the sequence plays back on.
    WazaSequence *next;       // next sequence of the stage.
    WazaSequence *prev;       // previous sequence of the stage.
};

u16 wazaSequenceSysGetResourceID(ModelSequence *sequence, u16 wzxId, u16 category, u8 variation);

struct WazaResourceData {
    u32 groupID;
    u32 resourceID;
};
extern struct WazaResourceData waza_resource_data[];

extern "C" {
ModelSequence *Sequence_LoadPokemon(u16 pkxDataId, u32 rnd, bool shiny);
ModelSequence *Sequence_LoadTrainer(u16 trainerDataId);
u16 Sequence_GetID(NullSequence *sequence);
u8 Sequence_GetFlags(NullSequence *sequence);
void Sequence_SetFlags(NullSequence *sequence, u8 flags);
bool Sequence_IsFlipped(NullSequence *sequence);
void Sequence_SetFlipped(NullSequence *sequence, bool flipped);
bool Sequence_IsRare(NullSequence *sequence);
u32 Sequence_GetPokemonRndVal(NullSequence *sequence);
WazaSequence *Sequence_GetWaza(NullSequence *stage, u16 sequence, u16 category);
WazaSequence *Sequence_LoadWaza(NullSequence *model, u16 sequence, u8 category, u8 variation);
NullSequence *Sequence_CreateNull(void);
void Sequence_SetDownFlag(NullSequence *sequence, bool downFlag);
void Sequence_FreeAllWaza(NullSequence *sequence);
void Sequence_Talk(NullSequence *sequence);
void Sequence_CopyState(NullSequence *destination, NullSequence *source);
void Sequence_SetDefaultFlags(NullSequence *sequence);
void Sequence_ResetStatus(NullSequence *sequence, u8 status);
void Sequence_GetPosition(NullSequence *sequence, GSvec *position);
void Sequence_GetRotation(NullSequence *sequence, GSvec *rotation);
void Sequence_GetScale(NullSequence *sequence, GSvec *scale);
void Sequence_SetPosition(NullSequence *sequence, GSvec *position);
void Sequence_SetRotation(NullSequence *sequence, GSvec *rotation);
void Sequence_SetScale(NullSequence *sequence, GSvec *scale);
bool wazaSequenceSysIsValidSequence(NullSequence *sequence);
bool wazaSequenceSysIsValidWaza(WazaSequence *sequence);
void wazaSequenceSysSetVisibilityAll(bool visible);
u16 wazaSequenceSysGetActiveWazaNum(void);
bool wazaSequenceSysLastWazaIsImpactPoint(u8 impactPoint);
void wazaSequenceSysFreeAllWazaExcept(NullSequence *stage, WazaSequence *keep);
void WazaSequence_Start(WazaSequence *sequence, bool startCamera);
bool WazaSequence_IsActive(WazaSequence *sequence);
void WazaSequence_Stop(WazaSequence *sequence);
void WazaSequence_Free(WazaSequence *sequence);
}

#endif
