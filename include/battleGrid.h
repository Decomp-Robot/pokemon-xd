#ifndef BATTLEGRID_H
#define BATTLEGRID_H

#include <types.h>

struct ModelSequence;
struct NullSequence;
struct GSvec;

// One position of the battle grid: the sequence that drives the model of the
// trainer standing there and the sequences of the two Pokemon deployed on it.
struct battleGridPosition {
    struct ModelSequence *trainerSequence;      // 0x00
    struct ModelSequence *pokemonSequence[2];   // 0x04, 0x08
    u16 pokemonNum;                            // 0x0C
    u8 _0E[2];                                 // 0x0E
};

// The positions the battle models stand on, followed by the number of trainers
// that were put on the grid.
struct battleGrid {
    struct battleGridPosition position[4];      // 0x00
    u16 trainerNum;                             // 0x40
    u16 pokemonNum;                             // 0x42
};

#ifdef __cplusplus
extern "C" {
#endif

extern struct battleGrid gBattleGrid;
extern s32 g_max_model_size;
extern bool gSavedVisibilityCodes[12];
extern bool gBackupVisibilityCodes[12];

struct battleGrid *battleGridGetPtr(void);
u16 battleGridGetNumPokemonsForTrainer(struct NullSequence *sequence);
void battleGridRestoreModelVisibilityFlags(void);
void battleGridBackupModelVisibilityFlags(void);
void battleGridResetModelVisibilityFlags(void);
void battleGridStoreModelVisibilityFlags(void);
void battleGridHideModelsExcept(struct NullSequence *sequence);
void battleGridReplacePokemon(void *oldSequence, void *newSequence);
void battleGridUpdate(void);
void battleGridReset(void);
f32 battleGridGetUnscaledDistance(bool pokemon);
f32 battleGridGetDistance(bool pokemon);
void battleGridGetNormalisedScale(struct GSvec *scale);

#ifdef __cplusplus
}
#endif

#endif
