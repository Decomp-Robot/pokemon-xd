#include <battleGrid.h>
#include <fight.h>
#include <fightGSfloor.h>
#include <fightFloor.h>
#include <fightOutPokemon.h>
#include <fightSeq.h>
#include <fightTrainer.h>
#include <fightTrainerStatus.h>
#include <GSmodel.h>
#include <Pokemon.h>
#include <sequence.h>
#include <string.h>
#include <wazaSequence.h>

enum { FIGHT_GSEVENT_DATA_ID = 64 };

struct FightGSFloorTrainerRecord {
    FIGHT_TRAINER *mTrainer;
    u16 mDataId;
    u8 mFlags;
    bool mFlipped;
    ModelSequence **mSlot;
    GSmodelState mState;
};

struct FightGSFloorPokemonRecord {
    FightOutPokemon *mPokemon;
    u16 mDataId;
    u8 mFlags;
    bool mRare;
    bool mFlipped;
    u8 pad[3];
    u32 mRnd;
    ModelSequence **mSlot;
    GSmodelState mState;
};

struct FightGSFloorHeader {
    u16 mTrainerNum;
    u16 mPokemonNum;
    u16 mHasEvent;
    u8 pad[2];
};

struct FightGSFloorPass {
    bool mSnapshot;
    bool mFree;
    u16 mCount;
    battleGrid *mGrid;
    u8 *mRecord;
};

u8 _fightGSfloorTrainerEvt(void *unused, u16 index, void *argument);
u8 _fightGSfloorPokemonCB(void *pokemon, u16 index, void *argument);
u8 _fightGSfloorTrainerCB(void *trainer, u16 index, void *argument);
ModelSequence **_fightGSfloorFindBGSeqPtr(battleGrid *grid, u32 sequence, bool trainerOnly);

void fightGSfloorFree(void)
{
    FightGSFloorPass pass;

    memset(&pass, 0, sizeof(pass));
    pass.mFree = true;

    fightFloorLoopValidFightTrainer(0, _fightGSfloorTrainerCB, &pass, 0);
    if (fightFloorIsNowEncountSnatchOnly(0) == 1) {
        _fightGSfloorTrainerEvt(0, 0, &pass);
    }
    fightFloorLoopValidFightOutPokemon(0, _fightGSfloorPokemonCB, &pass, 0);

    battleGridReset();
    fightMainAllCamera(1, 0);
}

unsigned long fightGSfloorGetPushDataSize(void)
{
    FightGSFloorPass pass;
    u16 trainerNum;
    u16 pokemonNum;

    pass.mSnapshot = false;
    pass.mFree = false;
    pass.mCount = 0;
    pass.mRecord = 0;

    fightFloorLoopValidFightTrainer(0, _fightGSfloorTrainerCB, &pass, 0);
    trainerNum = pass.mCount;
    pass.mCount = 0;
    fightFloorLoopValidFightOutPokemon(0, _fightGSfloorPokemonCB, &pass, 0);
    pokemonNum = pass.mCount;

    if (fightFloorIsNowEncountSnatchOnly(0) == 1) {
        trainerNum++;
    }

    return sizeof(FightGSFloorHeader) + sizeof(battleGrid)
        + trainerNum * sizeof(FightGSFloorTrainerRecord)
        + pokemonNum * sizeof(FightGSFloorPokemonRecord);
}

void fightGSfloorPushData(void *data, unsigned long size)
{
    u16 trainerNum;
    u16 pokemonNum;
    FightGSFloorHeader *header = (FightGSFloorHeader *)data;
    battleGrid *grid = (battleGrid *)(header + 1);
    FightGSFloorPass pass;

    memcpy(grid, battleGridGetPtr(), sizeof(battleGrid));

    pass.mSnapshot = true;
    pass.mFree = false;
    pass.mCount = 0;
    pass.mGrid = grid;
    pass.mRecord = (u8 *)grid + sizeof(battleGrid);

    fightFloorLoopValidFightTrainer(0, _fightGSfloorTrainerCB, &pass, 0);
    trainerNum = pass.mCount;

    if (fightFloorIsNowEncountSnatchOnly(0) == 1) {
        _fightGSfloorTrainerEvt(0, 0, &pass);
    }

    pass.mCount = 0;
    fightFloorLoopValidFightOutPokemon(0, _fightGSfloorPokemonCB, &pass, 0);
    pokemonNum = pass.mCount;

    memset(header, 0, sizeof(FightGSFloorHeader));
    header->mTrainerNum = trainerNum;
    header->mPokemonNum = pokemonNum;
    if (fightFloorIsNowEncountSnatchOnly(0) == 1) {
        header->mHasEvent = 1;
    }
}

void fightGSfloorPopData(void *data, unsigned long size)
{
    FightGSFloorHeader *header = (FightGSFloorHeader *)data;
    u16 trainerNum = header->mTrainerNum;
    u16 pokemonNum = header->mPokemonNum;
    u16 hasEvent = header->mHasEvent;
    battleGrid *grid = (battleGrid *)(header + 1);
    u8 *record = (u8 *)grid + sizeof(battleGrid);
    FightGSFloorPokemonRecord *prec;
    _GSmodel *model;
    ModelSequence *sequence;

    GSvec transform;

    while (trainerNum--) {
        FightGSFloorTrainerRecord *entry = (FightGSFloorTrainerRecord *)record;

        sequence = Sequence_LoadTrainer(entry->mDataId);
        entry->mTrainer->mSequence = sequence;
        *entry->mSlot = sequence;
        model = Sequence_GetGSmodel((u32)sequence);
        GSmodelPopState(model, &entry->mState);
        GSmodelGetPosition(model, &transform);
        Sequence_SetPosition(sequence, &transform);
        GSmodelGetRotation(model, &transform);
        Sequence_SetRotation(sequence, &transform);
        GSmodelGetScale(model, &transform);
        Sequence_SetScale(sequence, &transform);
        Sequence_SetFlipped(sequence, entry->mFlipped);
        Sequence_SetFlags(sequence, entry->mFlags);
        Sequence_SetVisibility(sequence, GSmodelGetVisibility(model));
        record += sizeof(FightGSFloorTrainerRecord);
    }

    if (hasEvent) {
        FightGSFloorTrainerRecord *entry = (FightGSFloorTrainerRecord *)record;

        sequence = Sequence_LoadTrainer(FIGHT_GSEVENT_DATA_ID);
        fightEvtSetSequence(sequence);
        model = Sequence_GetGSmodel((u32)sequence);
        GSmodelPopState(model, &entry->mState);
        GSmodelGetPosition(model, &transform);
        Sequence_SetPosition(sequence, &transform);
        GSmodelGetRotation(model, &transform);
        Sequence_SetRotation(sequence, &transform);
        GSmodelGetScale(model, &transform);
        Sequence_SetScale(sequence, &transform);
        Sequence_SetFlipped(sequence, entry->mFlipped);
        Sequence_SetFlags(sequence, entry->mFlags);
        Sequence_SetVisibility(sequence, GSmodelGetVisibility(model));
        record += sizeof(FightGSFloorTrainerRecord);
    }

    prec = (FightGSFloorPokemonRecord *)record;
    while (pokemonNum--) {
        sequence = Sequence_LoadPokemon(prec->mDataId, prec->mRnd, prec->mRare);
        prec->mPokemon->mSequence = sequence;
        *prec->mSlot = sequence;
        model = Sequence_GetGSmodel((u32)sequence);
        GSmodelPopState(model, &prec->mState);
        GSmodelGetPosition(model, &transform);
        Sequence_SetPosition(sequence, &transform);
        GSmodelGetRotation(model, &transform);
        Sequence_SetRotation(sequence, &transform);
        GSmodelGetScale(model, &transform);
        Sequence_SetScale(sequence, &transform);
        Sequence_SetFlipped(sequence, prec->mFlipped);
        Sequence_SetFlags(sequence, prec->mFlags);
        Sequence_SetVisibility(sequence, GSmodelGetVisibility(model));
        prec++;
    }

    memcpy(battleGridGetPtr(), grid, sizeof(battleGrid));
    fightMainAllCamera(1, 0);
    fightFloorSetShadow();
}

u8 _fightGSfloorTrainerEvt(void *unused, u16 index, void *argument)
{
    FightGSFloorPass *pass = (FightGSFloorPass *)argument;
    ModelSequence *sequence = fightEvtGetSequence();

    if (sequence == 0) {
        return 1;
    }

    if (pass->mSnapshot) {
        FightGSFloorTrainerRecord *record = (FightGSFloorTrainerRecord *)pass->mRecord;

        record->mTrainer = 0;
        record->mDataId = FIGHT_GSEVENT_DATA_ID;
        record->mFlags = Sequence_GetFlags(sequence);
        record->mFlipped = Sequence_IsFlipped(sequence);
        record->mSlot = &sequence;
        GSmodelPushState(Sequence_GetGSmodel((u32)sequence), &record->mState);
        pass->mRecord += sizeof(FightGSFloorTrainerRecord);
    }

    if (pass->mFree) {
        Sequence_Free(sequence);
    }

    pass->mCount++;
    return 1;
}

u8 _fightGSfloorPokemonCB(void *pokemon, u16 index, void *argument)
{
    FightGSFloorPass *pass = (FightGSFloorPass *)argument;
    FightGSFloorPokemonRecord *record;
    ModelSequence *sequence =
        (ModelSequence *)pokemonGetStatus(pokemon, 0, POKEMON_QUERY_FIGHT_SEQUENCE, 0);
    u16 dataId;

    if (sequence == 0) {
        return 1;
    }

    dataId = Sequence_GetID(sequence);
    if (dataId == 0) {
        return 1;
    }

    if (pass->mSnapshot) {
        record = (FightGSFloorPokemonRecord *)pass->mRecord;
        record->mPokemon = (FightOutPokemon *)pokemon;
        record->mDataId = dataId;
        record->mFlags = Sequence_GetFlags(sequence);
        record->mFlipped = Sequence_IsFlipped(sequence);
        record->mRare = Sequence_IsRare(sequence);
        record->mRnd = Sequence_GetPokemonRndVal(sequence);
        record->mSlot = _fightGSfloorFindBGSeqPtr(pass->mGrid, (u32)sequence, false);
        GSmodelPushState(Sequence_GetGSmodel((u32)sequence), &record->mState);
        pass->mRecord += sizeof(FightGSFloorPokemonRecord);
    }

    if (pass->mFree) {
        Sequence_Free(sequence);
    }

    pass->mCount++;
    return 1;
}

u8 _fightGSfloorTrainerCB(void *trainer, u16 index, void *argument)
{
    FightGSFloorPass *pass = (FightGSFloorPass *)argument;
    FightGSFloorTrainerRecord *record;
    ModelSequence *sequence = (ModelSequence *)fightTrainerGetStatus(
        (FIGHT_TRAINER *)trainer, 0, FIGHT_TRAINER_QUERY_SEQUENCE, 0);
    u16 dataId;

    if (sequence == 0) {
        return 1;
    }

    dataId = Sequence_GetID(sequence);
    if (dataId == 0) {
        return 1;
    }

    if (pass->mSnapshot) {
        record = (FightGSFloorTrainerRecord *)pass->mRecord;
        record->mTrainer = (FIGHT_TRAINER *)trainer;
        record->mDataId = dataId;
        record->mFlags = Sequence_GetFlags(sequence);
        record->mFlipped = Sequence_IsFlipped(sequence);
        record->mSlot = _fightGSfloorFindBGSeqPtr(pass->mGrid, (u32)sequence, true);
        GSmodelPushState(Sequence_GetGSmodel((u32)sequence), &record->mState);
        pass->mRecord += sizeof(FightGSFloorTrainerRecord);
    }

    if (pass->mFree) {
        Sequence_Free(sequence);
    }

    pass->mCount++;
    return 1;
}

ModelSequence **_fightGSfloorFindBGSeqPtr(battleGrid *grid, u32 sequence, bool trainerOnly)
{
    battleGridPosition *position;
    s32 i;
    s32 j;

    if (sequence == 0) {
        return 0;
    }

    for (i = 0; i < 4; i++) {
        position = &grid->position[i];

        if (trainerOnly == 1) {
            if ((u32)position->trainerSequence == sequence) {
                return &position->trainerSequence;
            }
        } else {
            for (j = 0; j < 2; j++) {
                if ((u32)position->pokemonSequence[j] == sequence) {
                    return &position->pokemonSequence[j];
                }
            }
        }
    }

    return 0;
}
