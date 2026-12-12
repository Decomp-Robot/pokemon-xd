#ifndef BATTLEGRID_H
#define BATTLEGRID_H

#include <bool.h>
#include <types.h>
#include <sequence.h>

struct ModelSequence;
struct NullSequence;
struct GSvec;

#define BATTLE_GRID_TRAINERS (4)
#define BATTLE_GRID_POKEMON_PER_TRAINER (2)
#define BATTLE_GRID_POKEMON (BATTLE_GRID_TRAINERS * BATTLE_GRID_POKEMON_PER_TRAINER)
#define BATTLE_GRID_MODELS (BATTLE_GRID_TRAINERS + BATTLE_GRID_POKEMON)

struct battleGridPosition {
    struct ModelSequence *trainerSequence;
    struct ModelSequence *pokemonSequence[BATTLE_GRID_POKEMON_PER_TRAINER];
    u16 pokemonNum;
    bool flipped;
    s8 rowOffset;
};

struct battleGrid {
    struct battleGridPosition position[BATTLE_GRID_TRAINERS];
    u16 trainerNum;
    u16 pokemonNum;
};

#ifdef __cplusplus
extern "C" {
#endif

extern struct battleGrid gBattleGrid;
extern enum MODEL_SIZE_CLASS g_max_model_size;
extern bool gSavedVisibilityCodes[BATTLE_GRID_MODELS];
extern bool gBackupVisibilityCodes[BATTLE_GRID_MODELS];

struct battleGrid *battleGridGetPtr(void);
u16 battleGridGetNumPokemonsForTrainer(struct NullSequence *sequence);
void battleGridRestoreModelVisibilityFlags(void);
void battleGridBackupModelVisibilityFlags(void);
void battleGridResetModelVisibilityFlags(void);
void battleGridStoreModelVisibilityFlags(void);
void battleGridHideModelsExcept(struct NullSequence *sequence);
void battleGridRemovePokemon(struct NullSequence *sequence);
void battleGridReplacePokemon(struct NullSequence *oldSequence, struct NullSequence *newSequence);
void battleGridAddPokemon(struct NullSequence *trainerSequence, struct NullSequence *pokemonSequence);
void battleGridAddTrainer(struct NullSequence *sequence, bool flipped, s8 rowOffset);
void battleGridUpdate(void);
void battleGridReset(void);
f32 battleGridGetUnscaledDistance(bool pokemon);
f32 battleGridGetDistance(bool pokemon);
void battleGridGetNormalisedScale(struct GSvec *scale);

#ifdef __cplusplus
}
#endif

#endif
