#include "app/fight/fightTrainerEnemy.h"

#include <pokemonDB.h>
#include <waza.h>

static const s16 FIGHT_TRAINER_ENEMY_ENTRY_NONE = -1;

bool fightTrainerEnemyPokemonEraseAry(FightTrainerEnemyPokemon *ary, u16 num, s16 fightEntryeId)
{
    FightTrainerEnemyPokemon *pokemon;

    if (ary == 0) {
        return 0;
    }
    if (fightEntryeId < 0) {
        return 0;
    }
    pokemon = fightTrainerEnemyPokemonSearchAry(ary, num, fightEntryeId);
    if (pokemon == 0) {
        return 0;
    }
    fightTrainerEnemyPokemonInit(pokemon);
    return 1;
}

bool fightTrainerEnemyPokemonRegistAry(FightTrainerEnemyPokemon *ary, u16 num, s16 fightEntryeId)
{
    FightTrainerEnemyPokemon *pokemon;

    if (ary == 0) {
        return 0;
    }
    if (fightEntryeId < 0) {
        return 0;
    }
    if (fightTrainerEnemyPokemonSearchAry(ary, num, fightEntryeId) != 0) {
        return 0;
    }
    pokemon = fightTrainerEnemyPokemonSearchAry(ary, num, FIGHT_TRAINER_ENEMY_ENTRY_NONE);
    if (pokemon == 0) {
        return 0;
    }
    fightTrainerEnemyPokemonCreate(pokemon, fightEntryeId);
    return 1;
}

FightTrainerEnemyPokemon *fightTrainerEnemyPokemonSearchAry(FightTrainerEnemyPokemon *ary, u16 num,
                                                           s16 fightEntryeId)
{
    FightTrainerEnemyPokemon *pokemon;
    u16 i;

    if (ary == 0) {
        return 0;
    }
    for (i = 0; i < num; i++) {
        pokemon = &ary[i];
        if (fightEntryeId < 0) {
            if (!fightTrainerEnemyPokemonCheckValid(pokemon)) {
                return pokemon;
            }
        } else {
            if (fightTrainerEnemyPokemonCheckValid(pokemon) &&
                fightTrainerEnemyPokemonBiosGetFightEntryeId(pokemon) == fightEntryeId) {
                return pokemon;
            }
        }
    }
    return 0;
}

bool fightTrainerEnemyPokemonCheckValid(FightTrainerEnemyPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return fightTrainerEnemyPokemonBiosGetFightEntryeId(pokemon) >= 0;
}

void fightTrainerEnemyPokemonCreate(FightTrainerEnemyPokemon *pokemon, s16 fightEntryeId)
{
    if (pokemon == 0) {
        return;
    }
    if (fightEntryeId < 0) {
        return;
    }
    fightTrainerEnemyPokemonInit(pokemon);
    fightTrainerEnemyPokemonBiosSetFightEntryeId(pokemon, fightEntryeId);
}

void fightTrainerEnemyPokemonInitAry(FightTrainerEnemyPokemon *ary, u16 num)
{
    u16 i;

    if (ary == 0) {
        return;
    }
    for (i = 0; i < num; i++) {
        fightTrainerEnemyPokemonInit(&ary[i]);
    }
}

void fightTrainerEnemyPokemonInit(FightTrainerEnemyPokemon *pokemon)
{
    u8 i;

    fightTrainerEnemyPokemonBiosSetFightEntryeId(pokemon, FIGHT_TRAINER_ENEMY_ENTRY_NONE);
    fightTrainerEnemyPokemonInitFightStatus(pokemon);
    fightTrainerEnemyPokemonInitFightOutStatus(pokemon);
    fightTrainerEnemyPokemonBiosSetStoreWazaNum(pokemon, 0);
    fightTrainerEnemyPokemonBiosSetExpectWazaNum(pokemon, 0);
    for (i = 0; i < 4; i++) {
        fightTrainerEnemyPokemonBiosSetStoreWazaDataId(pokemon, i, WAZA_DATA_ID_NONE);
    }
    for (i = 0; i < 8; i++) {
        fightTrainerEnemyPokemonBiosSetExpectWazaDataId(pokemon, i, WAZA_DATA_ID_NONE);
    }
    fightTrainerEnemyPokemonBiosSetTokuseiFlag(pokemon, 0);
    fightTrainerEnemyPokemonBiosSetStoreTokuseiData(pokemon, TOKUSEI_DATA_ID_NONE);
}

void fightTrainerEnemyPokemonInitFightOutStatus(FightTrainerEnemyPokemon *pokemon)
{
    fightTrainerEnemyPokemonBiosSetNowhp1banhikuiFlag(pokemon, 0);
    fightTrainerEnemyPokemonBiosSetLv1banhikuiFlag(pokemon, 0);
    fightTrainerEnemyPokemonBiosSetDefense1banhikuiFlag(pokemon, 0);
    fightTrainerEnemyPokemonBiosSetBadwazaHaveFlag(pokemon, 0);
    fightTrainerEnemyPokemonBiosSetParam1bantakaiFlag(pokemon, 0);
}

void fightTrainerEnemyPokemonInitFightStatus(FightTrainerEnemyPokemon *pokemon)
{
    u8 i;

    for (i = 0; i < 4; i++) {
        pokemon->storeWazaDataId[i] = WAZA_DATA_ID_NONE;
    }
    for (i = 0; i < 8; i++) {
        pokemon->expectWazaDataId[i] = WAZA_DATA_ID_NONE;
    }
    pokemon->storeWazaNum = 0;
    pokemon->expectWazaNum = 0;
    pokemon->tokuseiFlag = 0;
    pokemon->storeTokuseiData = TOKUSEI_DATA_ID_NONE;
}
