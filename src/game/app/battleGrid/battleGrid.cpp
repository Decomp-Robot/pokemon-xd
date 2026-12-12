#include <battleGrid.h>
#include <GSlog.h>
#include <ModelSequence.h>
#include <sequence.h>
#include <wazaSequence.h>
#include <string.h>
#include <math.h>

extern "C" {
battleGrid gBattleGrid;
bool gSavedVisibilityCodes[BATTLE_GRID_MODELS];
bool gBackupVisibilityCodes[BATTLE_GRID_MODELS];
MODEL_SIZE_CLASS g_max_model_size;
}

static bool savedVisibilityValid;
static bool backupVisibilityValid;

static inline ModelSequence *battleGridGetModel(NullSequence *sequence) {
    NullSequence *const stage = sequence;
    if (stage == NULL) return NULL;
    ModelSequence *model = stage->isModel == MODEL_SEQUENCE_TAG
        ? static_cast<ModelSequence *>(stage)
        : NULL;
    return model;
}

extern "C" battleGrid *battleGridGetPtr(void) { return &gBattleGrid; }

extern "C" u16 battleGridGetNumPokemonsForTrainer(NullSequence *sequence) {
    battleGridPosition *position = gBattleGrid.position;
    ModelSequence *trainer = battleGridGetModel(sequence);
    if (trainer == NULL) return 0;
    for (u16 i = 0; i < BATTLE_GRID_TRAINERS; ++i, ++position)
        if (position->trainerSequence == trainer)
            return position->pokemonNum;
    return 0;
}

extern "C" void battleGridRestoreModelVisibilityFlags(void) {
    battleGridPosition *position = gBattleGrid.position;
    u16 i, j;
    u16 index = 0;
    if (backupVisibilityValid) {
        for (i = 0; i < BATTLE_GRID_TRAINERS; ++i, ++position) {
            if (position->trainerSequence != NULL)
                position->trainerSequence->NullSequence::SetVisibility(gBackupVisibilityCodes[index]);
            ++index;
            for (j = 0; j < BATTLE_GRID_POKEMON_PER_TRAINER; ++j) {
                if (position->pokemonSequence[j] != NULL)
                    position->pokemonSequence[j]->NullSequence::SetVisibility(gBackupVisibilityCodes[index]);
                ++index;
            }
        }
        backupVisibilityValid = false;
        memcpy(gSavedVisibilityCodes, gBackupVisibilityCodes, sizeof(gSavedVisibilityCodes));
    }
}

extern "C" void battleGridBackupModelVisibilityFlags(void) {
    battleGridPosition *position = gBattleGrid.position;
    u16 i, j;
    u16 index = 0;
    memset(gBackupVisibilityCodes, 0, sizeof(gBackupVisibilityCodes));
    for (i = 0; i < BATTLE_GRID_TRAINERS; ++i, ++position) {
        if (position->trainerSequence != NULL)
            gBackupVisibilityCodes[index] = position->trainerSequence->visible;
        ++index;
        for (j = 0; j < BATTLE_GRID_POKEMON_PER_TRAINER; ++j) {
            if (position->pokemonSequence[j] != NULL)
                gBackupVisibilityCodes[index] = position->pokemonSequence[j]->visible;
            ++index;
        }
    }
    backupVisibilityValid = true;
}

static inline void battleGridPrepareVisibilitySave(void) {
    battleGridPosition *position = gBattleGrid.position;
    u16 i, j;
    u16 index = 0;
    if (savedVisibilityValid) {
        for (i = 0; i < BATTLE_GRID_TRAINERS; ++i, ++position) {
            if (position->trainerSequence != NULL)
                position->trainerSequence->NullSequence::SetVisibility(gSavedVisibilityCodes[index]);
            ++index;
            for (j = 0; j < BATTLE_GRID_POKEMON_PER_TRAINER; ++j) {
                if (position->pokemonSequence[j] != NULL)
                    position->pokemonSequence[j]->NullSequence::SetVisibility(gSavedVisibilityCodes[index]);
                ++index;
            }
        }
        savedVisibilityValid = false;
    }
    memset(gSavedVisibilityCodes, 0, sizeof(gSavedVisibilityCodes));
}

extern "C" void battleGridResetModelVisibilityFlags(void) {
    battleGridPosition *position = gBattleGrid.position;
    u16 i, j;
    u16 index = 0;
    if (savedVisibilityValid) {
        for (i = 0; i < BATTLE_GRID_TRAINERS; ++i, ++position) {
            if (position->trainerSequence != NULL)
                position->trainerSequence->NullSequence::SetVisibility(gSavedVisibilityCodes[index]);
            ++index;
            for (j = 0; j < BATTLE_GRID_POKEMON_PER_TRAINER; ++j) {
                if (position->pokemonSequence[j] != NULL)
                    position->pokemonSequence[j]->NullSequence::SetVisibility(gSavedVisibilityCodes[index]);
                ++index;
            }
        }
        savedVisibilityValid = false;
    }
}

extern "C" void battleGridStoreModelVisibilityFlags(void) {
    battleGridPosition *position = gBattleGrid.position;
    u16 i, j;
    u16 index = 0;
    memset(gSavedVisibilityCodes, 0, sizeof(gSavedVisibilityCodes));
    for (i = 0; i < BATTLE_GRID_TRAINERS; ++i, ++position) {
        if (position->trainerSequence != NULL)
            gSavedVisibilityCodes[index] = position->trainerSequence->visible;
        ++index;
        for (j = 0; j < BATTLE_GRID_POKEMON_PER_TRAINER; ++j) {
            if (position->pokemonSequence[j] != NULL)
                gSavedVisibilityCodes[index] = position->pokemonSequence[j]->visible;
            ++index;
        }
    }
    savedVisibilityValid = true;
}

extern "C" void battleGridHideModelsExcept(NullSequence *sequence) {
    battleGridPosition *position = gBattleGrid.position;
    u16 i, j;
    u16 index = 0;
    ModelSequence *keep = battleGridGetModel(sequence);
    battleGridPrepareVisibilitySave();
    for (i = 0; i < BATTLE_GRID_TRAINERS; ++i, ++position) {
        if (position->trainerSequence != NULL) {
            gSavedVisibilityCodes[index] = position->trainerSequence->visible;
            if (position->trainerSequence != keep) position->trainerSequence->SetVisibility(false);
        }
        ++index;
        for (j = 0; j < BATTLE_GRID_POKEMON_PER_TRAINER; ++j) {
            if (position->pokemonSequence[j] != NULL) {
                gSavedVisibilityCodes[index] = position->pokemonSequence[j]->visible;
                if (position->pokemonSequence[j] != keep) position->pokemonSequence[j]->SetVisibility(false);
            }
            ++index;
        }
    }
    savedVisibilityValid = true;
}

extern "C" void battleGridReset(void) {
    memset(&gBattleGrid, 0, sizeof(gBattleGrid));
    g_max_model_size = MODEL_SIZE_CLASS_MEDIUM;
    savedVisibilityValid = false;
}

static const f32 trainerDistance = 65.0f;
static const f32 pokemonDistance = 40.0f;
static const f32 rowSpacing = 30.0f;
static const f32 singlePokemonTrainerZOffset = 12.5f;
static const f32 normalDistance = 38.0f;

static inline void battleGridSetLookWatcher(ModelSequence *sequence, ModelSequence *watcher) {
    if (sequence->lookWatcher != NULL)
        sequence->lookWatcher->lookTarget = NULL;
    sequence->lookWatcher = sequence->useExtendedWazaCameraShots ? watcher : NULL;
}

static inline void battleGridPlaceModel(ModelSequence *model, GSvec *position, GSvec *rotation, bool flipWazaCameraYaw) {
    if (model == NULL) return;
    model->SetPosition(position);
    model->SetRotation(rotation);
    model->flipWazaCameraYaw = flipWazaCameraYaw;
}

static inline f32 battleGridGetModelSizeScale(void) {
    const f32 smallModelScale = 0.875f;
    const f32 largeModelScale = 1.4f;
    const f32 largerModelScale = 1.8f;
    const f32 largestModelScale = 2.4f;

    switch (g_max_model_size) {
    case MODEL_SIZE_CLASS_SMALLEST:
    case MODEL_SIZE_CLASS_SMALL: return smallModelScale;
    case MODEL_SIZE_CLASS_LARGE: return largeModelScale;
    case MODEL_SIZE_CLASS_LARGER: return largerModelScale;
    case MODEL_SIZE_CLASS_LARGEST: return largestModelScale;
    default: return 1.0f;
    }
}

static inline void battleGridFindMaxModelSize(void) {
    MODEL_SIZE_CLASS modelSize;
    u16 i, j;
    battleGridPosition *position = gBattleGrid.position;
    ModelSequence **pokemon;
    g_max_model_size = MODEL_SIZE_CLASS_SMALLEST;
    bool foundPokemon = false;
    for (i = 0; i < BATTLE_GRID_TRAINERS; ++i, ++position) {
        if (position->trainerSequence != NULL) {
            pokemon = position->pokemonSequence;
            for (j = 0; j < BATTLE_GRID_POKEMON_PER_TRAINER; ++j, ++pokemon) {
                if (*pokemon != NULL) {
                    modelSize = static_cast<MODEL_SIZE_CLASS>((*pokemon)->modelSize);
                    foundPokemon = true;
                    if (modelSize > g_max_model_size) g_max_model_size = modelSize;
                }
            }
        }
    }
    if (!foundPokemon) g_max_model_size = MODEL_SIZE_CLASS_MEDIUM;
}

extern "C" void battleGridUpdate(void) {
    u16 i;
    battleGridPosition *position = gBattleGrid.position;
    u16 trainerNum = gBattleGrid.trainerNum;
    wazaSequenceSysGetActiveWazaNum();
    if (trainerNum == 0) return;
    battleGridFindMaxModelSize();

    f32 scale = battleGridGetModelSizeScale();
    GSvec pokemonPosition;
    GSvec rotation;
    GSvec trainerPosition(0.0f, 0.0f, 0.0f);
    pokemonPosition.set(0.0f, 0.0f, 0.0f);
    rotation.set(0.0f, 0.0f, 0.0f);
    f32 flippedTrainerPositionX = trainerDistance * -scale;
    f32 flippedPokemonPositionX = pokemonDistance * -scale;
    f32 trainerPositionX = trainerDistance * scale;
    f32 pokemonPositionX = pokemonDistance * scale;
    f32 zPositionStep = -rowSpacing * scale;
    f32 scaledSinglePokemonTrainerZOffset = -singlePokemonTrainerZOffset * scale;
    f32 pairPokemonZPositionStep = rowSpacing * scale;

    for (i = 0; i < BATTLE_GRID_TRAINERS; ++i, ++position) {
        if (position->trainerSequence == NULL) continue;
        battleGridSetLookWatcher(position->trainerSequence, NULL);
        if (position->flipped) {
            trainerPosition.x = flippedTrainerPositionX;
            pokemonPosition.x = flippedPokemonPositionX;
            rotation.y = M_PI / 2.0f;
        } else {
            trainerPosition.x = trainerPositionX;
            pokemonPosition.x = pokemonPositionX;
            rotation.y = -M_PI / 2.0f;
        }
        trainerPosition.z = zPositionStep * position->rowOffset;
        pokemonPosition.z = trainerPosition.z;
        switch (position->pokemonNum) {
        case 1:
            trainerPosition.z += scaledSinglePokemonTrainerZOffset;
            if (position->pokemonSequence[0] != NULL) {
                battleGridSetLookWatcher(position->pokemonSequence[0], position->trainerSequence);
                battleGridPlaceModel(position->pokemonSequence[0], &pokemonPosition, &rotation, position->flipped);
            } else {
                battleGridSetLookWatcher(position->pokemonSequence[1], position->trainerSequence);
                battleGridPlaceModel(position->pokemonSequence[1], &pokemonPosition, &rotation, position->flipped);
            }
            break;
        case 2: {
            GSvec pairPosition(pokemonPosition);
            battleGridSetLookWatcher(position->pokemonSequence[0], position->trainerSequence);
            battleGridSetLookWatcher(position->pokemonSequence[1], position->trainerSequence);
            if (position->flipped) {
                pairPosition.z = pokemonPosition.z - pairPokemonZPositionStep;
                battleGridPlaceModel(position->pokemonSequence[0], &pairPosition, &rotation, position->flipped);
                pairPosition.z = pokemonPosition.z + pairPokemonZPositionStep;
                battleGridPlaceModel(position->pokemonSequence[1], &pairPosition, &rotation, position->flipped);
            } else {
                pairPosition.z = pokemonPosition.z - pairPokemonZPositionStep;
                battleGridPlaceModel(position->pokemonSequence[1], &pairPosition, &rotation, position->flipped);
                pairPosition.z = pokemonPosition.z + pairPokemonZPositionStep;
                battleGridPlaceModel(position->pokemonSequence[0], &pairPosition, &rotation, position->flipped);
            }
            break;
        }
        case 0:
        default:
            break;
        }
        battleGridPlaceModel(position->trainerSequence, &trainerPosition, &rotation, position->flipped);
        position->trainerSequence->NullSequence::SetVisibility(true);
    }
}

extern "C" f32 battleGridGetUnscaledDistance(bool pokemon) {
    if (pokemon) return pokemonDistance;
    return trainerDistance;
}

extern "C" f32 battleGridGetDistance(bool pokemon) {
    f32 scale = battleGridGetModelSizeScale();
    if (pokemon) return pokemonDistance * scale;
    return trainerDistance * scale;
}

extern "C" void battleGridGetNormalisedScale(GSvec *scale) {
    f32 value = battleGridGetModelSizeScale();
    value *= trainerDistance / normalDistance;
    scale->set(value, value, value);
}

extern "C" void battleGridRemovePokemon(NullSequence *sequence) {
    battleGridPosition *position = gBattleGrid.position;
    ModelSequence *pokemon = battleGridGetModel(sequence);
    if (pokemon == NULL) return;
    u16 i, j;
    for (i = 0; i < BATTLE_GRID_TRAINERS; ++i, ++position) {
        for (j = 0; j < BATTLE_GRID_POKEMON_PER_TRAINER; ++j) {
            if (position->pokemonSequence[j] == pokemon) {
                position->pokemonSequence[j] = NULL;
                position->pokemonNum--;
                gBattleGrid.pokemonNum--;
                pokemon->SetVisibility(false);
                pokemon->flipWazaCameraYaw = false;
                battleGridSetLookWatcher(pokemon, NULL);
                return;
            }
        }
    }
}

extern "C" void battleGridReplacePokemon(NullSequence *oldSequence, NullSequence *newSequence) {
    battleGridPosition *position = gBattleGrid.position;
    ModelSequence *oldPokemon = battleGridGetModel(oldSequence);
    ModelSequence *newPokemon = battleGridGetModel(newSequence);
    if (oldPokemon == NULL || newPokemon == NULL) {
        GSlogWrite("battleGridReplacePokemon: NULL argument");
        return;
    }
    for (u16 i = 0; i < BATTLE_GRID_TRAINERS; ++i, ++position) {
        for (u16 j = 0; j < BATTLE_GRID_POKEMON_PER_TRAINER; ++j) {
            if (position->pokemonSequence[j] == oldPokemon) {
                battleGridSetLookWatcher(oldPokemon, NULL);
                position->pokemonSequence[j] = newPokemon;
                battleGridSetLookWatcher(newPokemon, position->trainerSequence);
                oldPokemon->SetVisibility(false);
                newPokemon->flipWazaCameraYaw = oldPokemon->flipWazaCameraYaw;
                oldPokemon->flipWazaCameraYaw = false;
                Sequence_CopyState(newSequence, oldSequence);
                return;
            }
        }
    }
}

extern "C" void battleGridAddPokemon(NullSequence *trainerSequence, NullSequence *pokemonSequence) {
    battleGridPosition *position = gBattleGrid.position;
    ModelSequence *trainer = battleGridGetModel(trainerSequence);
    ModelSequence *pokemon = battleGridGetModel(pokemonSequence);
    if (trainer == NULL || pokemon == NULL) return;
    if (gBattleGrid.pokemonNum >= BATTLE_GRID_POKEMON) return;
    u16 i, j;
    for (i = 0; i < BATTLE_GRID_TRAINERS; ++i, ++position) {
        if (position->trainerSequence == trainer) {
            if (position->pokemonNum >= BATTLE_GRID_POKEMON_PER_TRAINER) return;
            for (j = 0; j < BATTLE_GRID_POKEMON_PER_TRAINER; ++j) {
                if (position->pokemonSequence[j] == NULL) {
                    position->pokemonSequence[j] = pokemon;
                    battleGridSetLookWatcher(pokemon, trainer);
                    position->pokemonNum++;
                    gBattleGrid.pokemonNum++;
                    pokemon->flipWazaCameraYaw = position->flipped;
                    return;
                }
            }
        }
    }
}

extern "C" void battleGridAddTrainer(NullSequence *sequence, bool flipped, s8 rowOffset) {
    ModelSequence *trainer = battleGridGetModel(sequence);
    if (trainer == NULL) return;
    if (gBattleGrid.trainerNum >= BATTLE_GRID_TRAINERS) return;
    battleGridPosition *position = gBattleGrid.position;
    for (int i = 0; i < BATTLE_GRID_TRAINERS; ++i) {
        if (position->trainerSequence == NULL) break;
        ++position;
    }
    memset(position, 0, sizeof(battleGridPosition));
    position->trainerSequence = trainer;
    position->flipped = flipped;
    position->rowOffset = rowOffset;
    trainer->flipWazaCameraYaw = flipped;
    gBattleGrid.trainerNum++;
}

