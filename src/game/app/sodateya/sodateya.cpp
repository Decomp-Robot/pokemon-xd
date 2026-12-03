#include <string.h>
#include <sodateya.h>
#include <savedata.h>
#include <pokemonBios.h>
#include <Pokemon.h>
#include <hero.h>
#include <darkPokemon.h>
#include <fightSeq.h>
#include <heroMove.h>
#include <GSflag.h>
#include <flagIds.h>
#include <GSthread.h>
#include <menuScript.h>

static const int SODATEYA_DP_UNIT = 100;
static const int SODATEYA_PRICE_UNIT = 100;
static const int SODATEYA_BASE_FEE = 100;
static const int SODATEYA_NO_SAVED_LEVEL = 255;

struct SodateyaSave {
    u8 occupied;
    u8 savedLevel;
    u16 stepCount;
    u32 savedDp;
    Pokemon pokemon;
};

inline SodateyaSave *sodateyaGetSavePtr(SodateyaSave *save)
{
    if (save == 0) {
        save = (SodateyaSave *)savedataGetStatus(0, SAVEDATA_BLOCK_SODATEYA);
    }
    return save;
}

inline u32 sodateyaGetSavedDp(void)
{
    SodateyaSave *save = sodateyaGetSavePtr(0);

    return save->occupied ? save->savedDp : (u32)-1;
}

inline Pokemon *sodateyaGetSavedPokemon(void)
{
    return &sodateyaGetSavePtr(0)->pokemon;
}

inline int sodateyaGetDpGain(void)
{
    sodateyaGetSavePtr(0);
    int savedDp = sodateyaGetSavedDp();
    int currentDp = pokemonBiosGetDp(sodateyaGetSavedPokemon());

    return (savedDp - currentDp) / SODATEYA_DP_UNIT;
}

inline int sodateyaGetSavedLevel(void)
{
    SodateyaSave *save = sodateyaGetSavePtr(0);

    return save->occupied ? save->savedLevel : SODATEYA_NO_SAVED_LEVEL;
}

int sodateyaeChekcRais(void)
{
    SodateyaSave *save = sodateyaGetSavePtr(0);

    if (save == 0) {
        return -1;
    }
    switch (save->occupied) {
    case 1:
        return 1;
    case 0:
        return 0;
    }
    return -1;
}

int sodateyaCalcPrice(int price)
{
    int fee;

    if (sodateyaGetSavedDp() != 0) {
        int dpGain = sodateyaGetDpGain();

        fee = dpGain ? dpGain * SODATEYA_PRICE_UNIT + SODATEYA_BASE_FEE : 0;
    } else {
        fee = 0;
    }
    return price * SODATEYA_PRICE_UNIT + SODATEYA_BASE_FEE + fee;
}

void sodateyaReclaim(int index)
{
    Pokemon *deposited;
    SodateyaSave *save;
    Pokemon *pokemon;

    pokemon = heroBiosGetPokemonPtr((Hero *)savedataGetStatus(0, SAVE_DATA_HERO), (u16)index);
    save = (SodateyaSave *)savedataGetStatus(0, SAVEDATA_BLOCK_SODATEYA);

    if (pokemon != 0) {
        deposited = &sodateyaGetSavePtr(save)->pokemon;
        if (deposited != 0) {
            memcpy(pokemon, deposited, sizeof(Pokemon));
            if (pokemonBiosGetDarkFlag(deposited)) {
                pokemonBiosGetDp(deposited);
            }
            DarkPokemon *dark = pokemon->getDarkPokemon();
            if (dark != 0) {
                dark->setPlace(DARK_POKEMON_WHERE_PARTY, 0);
            }
            if (save == 0) {
                save = (SodateyaSave *)savedataGetStatus(0, SAVEDATA_BLOCK_SODATEYA);
            }
            if (save != 0) {
                save->occupied = 0;
            }
            pokemonInit(deposited);
        }
    }
    pokemonAllKaihuku(pokemon);
}

void sodateyaRaise(int index)
{
    u8 level;
    int count;
    SodateyaSave *save;
    Pokemon *pokemon;
    Hero *hero;
    u8 raised;

    hero = (Hero *)savedataGetStatus(0, SAVE_DATA_HERO);
    pokemon = heroBiosGetPokemonPtr(hero, (u16)index);
    count = heroGetPokeomCount(hero);
    save = (SodateyaSave *)savedataGetStatus(0, SAVEDATA_BLOCK_SODATEYA);

    if (pokemon == 0) {
        raised = 0;
    } else {
        SodateyaSave *status;

        level = pokemonBiosGetLevel(pokemon);
        status = sodateyaGetSavePtr(save);
        if (status != 0) {
            status->savedLevel = level;
        }
        Pokemon *deposited = &sodateyaGetSavePtr(save)->pokemon;
        if (deposited == 0) {
            raised = 0;
        } else {
            if (pokemonIsJoutaiDataId(pokemon, JOUTAI_DARK_HYPER_MODE)) {
                pokemonInitJoutaiDataId(pokemon, JOUTAI_DARK_HYPER_MODE);
            }
            memcpy(deposited, pokemon, sizeof(Pokemon));
            if (pokemonBiosGetDarkFlag(pokemon)) {
                save->savedDp = pokemonBiosGetDp(pokemon);
            } else {
                save->savedDp = 0;
            }
            DarkPokemon *dark = pokemon->getDarkPokemon();
            if (dark != 0) {
                dark->setPlace(DARK_POKEMON_WHERE_SODATEYA, 0);
            }
            if (save == 0) {
                save = (SodateyaSave *)savedataGetStatus(0, SAVEDATA_BLOCK_SODATEYA);
            }
            if (save != 0) {
                save->occupied = 1;
            }
            pokemonInit(pokemon);
            raised = 1;
        }
    }

    if (raised) {
        if (index < HERO_PARTY_POKEMON_COUNT) {
            int i;
            Pokemon *prev;

            for (i = index; i < count - 1; i++) {
                prev = heroBiosGetPokemonPtr(hero, (u16)i);
                pokemon = heroBiosGetPokemonPtr(hero, (u16)(i + 1));
                if (!pokemonCheckValid(pokemon)) {
                    break;
                }
                memcpy(prev, pokemon, sizeof(Pokemon));
            }
            pokemonInit(pokemon);
        }
    }
}

int sodateyaGetPokemonDPValue(void)
{
    return sodateyaGetDpGain();
}

int sodateyaGetPokemonLevelUpValue(void)
{
    int savedLevel = sodateyaGetSavedLevel();
    u8 level = pokemonBiosGetLevel(sodateyaGetSavedPokemon());

    return level - (u8)savedLevel;
}

static long _sodateyaHandle;
static void _sodateyaCallBackFunc(long context, FootStepCounter counter, long steps);

static const int SODATEYA_DP_STEPS = 256;
static const int SODATEYA_STEP_FLAG_TARGET = 10000;
static const int SODATEYA_STEP_FLAG_MAX = 65535;
static const int SODATEYA_MAX_LEVEL = 100;

inline void sodateyaSetStepCount(SodateyaSave *save, u16 steps)
{
    save = sodateyaGetSavePtr(save);
    if (save != 0) {
        save->stepCount = steps;
    }
}

Pokemon *sodateyaGetPokemonPtr(int saveAddress)
{
    return &sodateyaGetSavePtr((SodateyaSave *)saveAddress)->pokemon;
}

void sodateyaInit(SodateyaSave *save)
{
    save = sodateyaGetSavePtr(save);
    if (save != 0) {
        sodateyaSetStepCount(save, 0);
        save->savedLevel = 0;
        save->occupied = 0;
    }
}

void sodateyaHeroCallBackInit(void)
{
    _sodateyaHandle = heroMoveAddStepCallback(_sodateyaCallBackFunc, 0);
}

inline u16 sodateyaGetWalkingDarkId(Pokemon *pokemon, FootStepCounter counter)
{
    u16 darkID = pokemonBiosGetDarkpokemonDataId(pokemon);
    if (darkID != 0) {
        if (counter == FOOT_STEP_COUNTER_BATTLE) {
            if (darkPokemonBiosGetReliveFlag(darkID) || darkID == DARK_POKEMON_ID_LUGIA) {
                return 0;
            }
            if (pokemonGetDp(pokemon) == 0.0f) {
                return darkID;
            }
            return 0;
        } else {
            if (darkPokemonBiosGetReliveFlag(darkID) || pokemonBiosGetHp(pokemon) == 0 ||
                darkID == DARK_POKEMON_ID_LUGIA) {
                return 0;
            }
        }
    }
    return darkID;
}

inline void sodateyaInfoRelive(Pokemon *pokemon, FootStepCounter counter)
{
    u16 darkID = sodateyaGetWalkingDarkId(pokemon, counter);
    if (darkID != 0 && !darkPokemonBiosGetInformationFlag(darkID)) {
        heroMoveInitEvent();
        heroMoveSetColision(1);
        GSthreadSwitch();
        menuScriptInfoRelive(pokemon, 1);
        heroMoveTermEvent();
    }
}

inline u16 sodateyaGetUnpurifiedDarkId(Pokemon *pokemon, FootStepCounter counter)
{
    u16 darkID = 0;
    if (pokemon != 0) {
        darkID = sodateyaGetWalkingDarkId(pokemon, counter);
        if (darkID != 0 && darkPokemonBiosGetReliveFlag(darkID)) {
            darkID = 0;
        }
    }
    return darkID;
}

inline u16 sodateyaGetNewDarkSteps(u16 darkID, long steps)
{
    u16 darkSteps = darkPokemonBiosGetSteps(darkID);
    darkSteps += steps;
    return darkSteps;
}

inline void sodateyaUpdatePartyDp(FootStepCounter counter, long steps)
{
    Pokemon *pokemon;
    Hero *hero = (Hero *)savedataGetStatus(0, SAVE_DATA_HERO);
    if (hero != 0) {
        for (u16 slot = 0; slot < HERO_PARTY_POKEMON_COUNT; slot++) {
            pokemon = heroBiosGetPokemonPtr(hero, slot);
            if (pokemonCheckValid(pokemon) && pokemon != 0) {
                u16 darkID = sodateyaGetWalkingDarkId(pokemon, counter);
                if (darkID != 0) {
                    u32 darkPoints = pokemonBiosGetDp(pokemon);
                    if (darkPoints != 0) {
                        u16 darkSteps = sodateyaGetNewDarkSteps(darkID, steps);
                        if (darkSteps >= SODATEYA_DP_STEPS) {
                            pokemonAddDpFormPokemonDpFilterId(pokemon, 0, POKEMON_DP_FILTER_WALK);
                            if (pokemonGetDp(pokemon) == 0.0f) {
                                sodateyaInfoRelive(pokemon, counter);
                                darkPokemonBiosSetSteps(darkID, 0);
                            } else {
                                darkPokemonBiosSetSteps(darkID, darkSteps - SODATEYA_DP_STEPS);
                            }
                        } else {
                            darkPokemonBiosSetSteps(darkID, darkSteps);
                        }
                    } else {
                        sodateyaInfoRelive(pokemon, counter);
                    }
                }
            }
        }
    }
}

static void _sodateyaCallBackFunc(long, FootStepCounter counter, long steps)
{
    u16 stepCount;
    sodateyaUpdatePartyDp(counter, steps);
    if (GSflagGet(GSFLAG_TAILLOW_BERRY_GIFT_STARTED)) {
        stepCount = GSflagGet(GSFLAG_TAILLOW_BERRY_GIFT_STEP_COUNTER);
        if (stepCount < SODATEYA_STEP_FLAG_TARGET) {
            stepCount = stepCount + steps < SODATEYA_STEP_FLAG_MAX ? stepCount + steps : SODATEYA_STEP_FLAG_MAX;
        }
        GSflagSet(GSFLAG_TAILLOW_BERRY_GIFT_STEP_COUNTER, stepCount);
    }
    if (sodateyaGetSavePtr(0)->occupied) {
        if (steps > 0) {
            Pokemon *pokemon = sodateyaGetSavedPokemon();
            if (sodateyaGetUnpurifiedDarkId(pokemon, counter) == 0 && pokemonBiosGetLevel(pokemon) < SODATEYA_MAX_LEVEL) {
                u32 exp = pokemonBiosGetExp(pokemon);
                u32 newExp = exp + steps;
                pokemonGrowBasisStatus(pokemon, exp > newExp ? (u32)-1 : newExp);
                u8 index = 0;
                pokemonOboeWaza(pokemon, pokemonBiosGetLevel(pokemon), 1, &index);
            }
        }
        sodateyaSetStepCount(0, stepCount);
    }
}
