#ifndef DBGMENUPOKEMON_H
#define DBGMENUPOKEMON_H

#include <Pokemon.h>
#include <types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Amount one input step adds to the value of the selected entry. The limit
   step pushes the value onto one of its bounds instead. */
enum {
    POKEMON_EDIT_STEP = 1,
    POKEMON_EDIT_STEP_FAST = 10,
    POKEMON_EDIT_STEP_FASTER = 100,
    POKEMON_EDIT_STEP_LIMIT = 65535
};

/* Species the editor creates a record as when it is opened on a pokemon that
   does not check out, so that there is something to edit. */
enum {
    POKEMON_EDIT_DEFAULT_SPECIES = 277
};

/* Results the editor window hands back to the menu that opened it. */
enum {
    POKEMON_EDIT_RESULT_CANCEL = -1, // the edited record is dropped.
    POKEMON_EDIT_RESULT_CONFIRM = -2 // the edited record is kept.
};

s32 dbgMenuPokemonEditSub(Pokemon *pokemon, u8 inFight, u8 *appearanceChanged,
    u8 *statusChanged, u8 *abilityChanged, u8 *itemChanged);

/* Ribbon page the pokemon editor is showing. */
extern s32 gRibbonNum;

/* Amount the last input added to the value being edited. */
extern s32 pokemon_edit_value;

/* Effort values the pokemon has already earned, over all six stats. */
u32 dbgMenuPokemonEditSubGetTotalEffort(Pokemon *pokemon);

#ifdef __cplusplus
}
#endif

#endif
