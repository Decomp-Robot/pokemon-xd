#ifndef HERO_POKEMON_GET_H
#define HERO_POKEMON_GET_H

#include <types.h>

class Hero;

enum PokemonCatchFloorId {
    CATCH_FLOOR_GIFT = 255,
    CATCH_FLOOR_FIELD = 601
};

extern "C" {
s16 heroPokemonGetBlacky(Hero* hero, u16 catchFloorID);
s16 heroPokemonGetEifie(Hero* hero, u16 catchFloorID);
s16 heroPokemonGetPrasle(Hero* hero, u16 catchFloorID);
s16 heroPokemonGetHouou(Hero* hero, u16 catchFloorID);
s16 heroPokemonGetPikachu(Hero* hero, u16 catchFloorID);
s16 heroPokemonGetCelebi(Hero* hero, u16 catchFloorID);
}

#endif
