#ifndef MENU_RELIVE_METER_H
#define MENU_RELIVE_METER_H

#include <GSgfxTypes.h>

class DarkPokemon;

extern "C" void menuDrawReliveMeterByDarkPokemon(DarkPokemon *pokemon, long x, long y,
                                                long width, long height, u8 alpha, GSgfxLayerID layerID);

#endif
