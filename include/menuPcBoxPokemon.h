#ifndef MENU_PC_BOX_POKEMON_H
#define MENU_PC_BOX_POKEMON_H

#include <types.h>

struct tagWINDOW_WORK;
struct tagSPRITE_WORK;

class CMenuGlobalState;

void menuPcBoxPokemon(CMenuGlobalState &state);

extern "C" {
long menuPcBoxMarkingCtrl(tagWINDOW_WORK *window);
s32 menuPcBoxMarkingItemCallback(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
long menuPcBoxPokemonGetCurrentBox();
void menuPcBoxPokemonSetCurrentBox(long box);
}

#endif
