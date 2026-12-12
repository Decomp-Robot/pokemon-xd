#include <ModelSequence.h>
#include <NullSequence.h>
#include <sequence.h>
#include <wazaSequence.h>

// Default scale and placement for stages that are not on the active list.
// Every sequence stage that is in use is linked into g_Sequences. The
// Sequence_ functions below read and place the stage that a battle move uses.
// A null stage leaves the result untouched; a non-null stage outside the list
// reads as a neutral placement, and requests to place it are ignored.

NullSequence *g_Sequences;
// Move that was started most recently, read back by the impact-point check.
WazaSequence *g_LastStartedWaza;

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
    model = (sequence->isModel == 1) ? (ModelSequence *)sequence : NULL;
    if (model == NULL || model->useExtendedWazaCameraShots) {
        return;
    }
    if (isStageOnList(target) && target != NULL) {
        targetModel = (target->isModel == 1) ? (ModelSequence *)target : NULL;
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
        scale->x = scale->y = scale->z = wazaSequenceUnitScale;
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
        rotation->x = wazaSequenceZeroTransform;
        rotation->y = wazaSequenceZeroTransform;
        rotation->z = wazaSequenceZeroTransform;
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
        position->x = wazaSequenceZeroTransform;
        position->y = wazaSequenceZeroTransform;
        position->z = wazaSequenceZeroTransform;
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
    model = (sequence->isModel == 1) ? (ModelSequence *)sequence : NULL;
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
    model = (sequence->isModel == 1) ? (ModelSequence *)sequence : NULL;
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
    model = (sequence->isModel == 1) ? (ModelSequence *)sequence : NULL;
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
    model = (sequence->isModel == 1) ? (ModelSequence *)sequence : NULL;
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
    model = (sequence->isModel == 1) ? (ModelSequence *)sequence : NULL;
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
    model = (sequence->isModel == 1) ? (ModelSequence *)sequence : NULL;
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
    model = (sequence->isModel == 1) ? (ModelSequence *)sequence : NULL;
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
    model = (sequence->isModel == 1) ? (ModelSequence *)sequence : NULL;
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
    model = (sequence->isModel == 1) ? (ModelSequence *)sequence : NULL;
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
    model = (sequence->isModel == 1) ? (ModelSequence *)sequence : NULL;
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
    model = (destination->isModel == 1) ? (ModelSequence *)destination : NULL;
    if (model == NULL) {
        return;
    }
    if (!isStageOnList(source)) {
        sourceModel = NULL;
    } else {
        sourceModel = (source->isModel == 1) ? (ModelSequence *)source : NULL;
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
    model = (sequence->isModel == 1) ? (ModelSequence *)sequence : NULL;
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
    model = (sequence->isModel == 1) ? (ModelSequence *)sequence : NULL;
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
    model = (sequence->isModel == 1) ? (ModelSequence *)sequence : NULL;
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
    model = (sequence->isModel == 1) ? (ModelSequence *)sequence : NULL;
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

extern "C" {
const f32 wazaSequenceUnitScale = 1.0f;
const f32 wazaSequenceZeroTransform = 0.0f;
}
