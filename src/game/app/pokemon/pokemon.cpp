#include <libc/memory.h>
#include <types.h>
#include <Pokemon.h>
#include <pokemonBios.h>
#include <pokemonDB.h>
#include <itemDataBios.h>
#include <GSsndPlayback.h>
#include <waza.h>
#include <zokusei.h>
#include <GSmsg.h>
#include <fightSeq.h>
#include <menuFace.h>
#include <menuSub.h>
#include <menuPokemon.h>
#include <menuWazaStatus.h>

extern "C" {

u16 fightOutPokemon_GetKanseiSndId(FightOutPokemon *pokemon)
{
    return pokemonDB_GetShout(figthOutPokemonGetPokemonDataId(pokemon));
}

int pokemonGetWazaCount(Pokemon *pokemon)
{
    int slot;
    int count;

    count = 0;
    if (!pokemonCheckValid(pokemon)) {
        return 0;
    }
    for (slot = 0; slot < POKEMON_WAZA_COUNT; slot++) {
        if (pokemonWazaCheckValid(pokemon, slot)) {
            count++;
        }
    }

    return count;
}

void pokemonWazaForget(Pokemon *pokemon, int slot)
{
    u16 moveSlot;

    pokemonWazaInit(pokemon, slot);
    for (moveSlot = slot; moveSlot < POKEMON_WAZA_COUNT - 1; moveSlot++) {
        if (!pokemonWazaCheckValid(pokemon, moveSlot + 1)) {
            break;
        }
        pokemonWazaCopy(pokemon, moveSlot, moveSlot + 1);
    }
    pokemonWazaInit(pokemon, moveSlot);
}

void pokemonWazaCopy(Pokemon *pokemon, u16 destination, u16 source)
{
    PokemonWaza *destinationWaza;
    PokemonWaza *sourceWaza;

    if (pokemon == 0) {
        return;
    }
    destinationWaza = pokemonBiosGetPokemonWazaPtr(pokemon, destination, 0);
    sourceWaza = pokemonBiosGetPokemonWazaPtr(pokemon, source, 0);
    pokemonWazaBiosCopy(destinationWaza, sourceWaza);
}


void pokemonPlayVoice(Pokemon *pokemon)
{
    if (pokemon != 0) {
        PokemonData *data = pokemonDataBiosGetPtr(pokemonBiosGetPokemonDataId(pokemon));
        if (data != 0) {
            GSsndPlay((u16)pokemonDataBiosGetVoice(data), 0, 0);
        }
    }
}

u8 pokemonGetDarkPokemonCallKakuritu(Pokemon *pokemon)
{
    return 100;
}

u8 pokemonGetDarkPokemonHyperJoutaiKakuritu(Pokemon *pokemon)
{
    const int reversePatternColumns = 5;
    u8 probability[POKEMON_DARK_LEVEL_FOURTH + 1][reversePatternColumns] = {
        // Dark level            Reverse pattern
        //                        0   1   2   3   4+
        /* Closed */           {  0,  0,  0,  0,  0 },
        /* First */            { 10, 10, 10,  5,  2 },
        /* Second */           { 20, 15, 15, 10,  5 },
        /* Third */            { 35, 25, 20, 15, 10 },
        /* Fourth or later */  { 50, 40, 30, 20, 15 }
    };
    u8 level;
    u8 reversePattern;
    reversePattern = darkPokemonGetDarkPokemon(pokemon_GetDarkpokemonDataId(pokemon))->getReversPattern();
    level = pokemonGetDarkPokemonLevel(pokemon);

    if (pokemon == 0) {
        return 0;
    }
    if (!pokemonIsDarkPokemon(pokemon)) {
        return 0;
    }
    if (level > POKEMON_DARK_LEVEL_FOURTH) {
        level = POKEMON_DARK_LEVEL_FOURTH;
    }
    if (reversePattern > reversePatternColumns - 1) {
        reversePattern = reversePatternColumns - 1;
    }
    if (level <= POKEMON_DARK_LEVEL_FOURTH && reversePattern < reversePatternColumns) {
        return probability[level][reversePattern];
    }
    return 0;
}

u8 pokemonGetDarkPokemonLevel(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return POKEMON_DARK_LEVEL_NONE;
    }
    if (pokemonIsDarkPokemon(pokemon) == 1) {
        u16 initialDp = pokemon_GetInitDp(pokemon);
        if (initialDp == 0) {
            initialDp = 1;
        }
        f32 dp = pokemonGetDp(pokemon);
        f32 percent;
        if (dp < 0.0f) {
            percent = 0.0f;
        } else {
            percent = 100.0f * dp / initialDp;
        }
        if (percent >= 99.9f) {
            return POKEMON_DARK_LEVEL_CLOSED;
        }
        if (percent >= 80.0f) {
            return POKEMON_DARK_LEVEL_FIRST;
        }
        if (percent >= 60.0f) {
            return POKEMON_DARK_LEVEL_SECOND;
        }
        if (percent >= 40.0f) {
            return POKEMON_DARK_LEVEL_THIRD;
        }
        if (percent >= 20.0f) {
            return POKEMON_DARK_LEVEL_FOURTH;
        }
        if (percent > 0.0f) {
            return POKEMON_DARK_LEVEL_FIFTH;
        }
        if (percent == 0.0f) {
            return POKEMON_DARK_LEVEL_OPEN;
        }
        return POKEMON_DARK_LEVEL_NONE;
    }
    return POKEMON_DARK_LEVEL_NONE;
}

void pokemonAddDpFormPokemonDpFilterId(Pokemon *pokemon, u16 itemID, u16 filterID)
{
    PokemonSeikakuData *nature;
    PokemonSeikakuRateData *rate;
    s8 rateID = 0;
    if (pokemonIsDarkPokemon(pokemon)) {
        nature = pokemonSeikakuDataBiosGetPtr(pokemon_GetSeikaku(pokemon));
        if (nature != 0) {
            f32 change = pokemonDpFilterDataBiosGetValue(pokemonDpFilterDataBiosGetPtr(filterID));
            if (filterID == POKEMON_DP_FILTER_NADENADE) {
                ItemData *item = itemDataBiosGetPtr(itemID);
                if (item == 0) {
                    return;
                }
                if (itemDataBiosGetKind(item) != ITEM_KIND_COLOGNE) {
                    return;
                }
                change *= itemDataBiosGetBuff(item);
            }
            if (filterID == POKEMON_DP_FILTER_OPEN) {
                change = -1.0f * pokemonGetDp(pokemon);
            }
            if (filterID == POKEMON_DP_FILTER_FIGHTOUT) {
                rateID = pokemonSeikakuDataBiosGetReliveFightout(nature);
            } else if (filterID == POKEMON_DP_FILTER_WALK) {
                rateID = pokemonSeikakuDataBiosGetReliveWalk(nature);
            } else if (filterID == POKEMON_DP_FILTER_SODATEYA) {
                rateID = pokemonSeikakuDataBiosGetReliveSodateya(nature);
            } else if (filterID == POKEMON_DP_FILTER_NADENADE) {
                rateID = pokemonSeikakuDataBiosGetReliveNadenade(nature);
            } else if (filterID == POKEMON_DP_FILTER_CALL) {
                change = -3.0f;
                rateID = pokemonSeikakuDataBiosGetReliveCall(nature);
            }
            if (rateID != 0) {
                rate = pokemonSeikakuRateDataBiosGetPtr(rateID);
                if (rate != 0) {
                    u8 numerator = pokemonSeikakuRateDataBiosGetKake(rate);
                    u8 denominator = pokemonSeikakuRateDataBiosGetWaru(rate);
                    if (denominator == 0) {
                        return;
                    }
                    change *= numerator;
                    change /= denominator;
                } else {
                    return;
                }
            }
            change *= 100.0f;
            pokemonAddDp(pokemon, change);
        }
    }
}

void pokemonAddDp(Pokemon *pokemon, f32 change)
{
    if (pokemon != 0) {
        f32 dp = pokemonGetDp(pokemon);
        dp += change;
        if (dp < 0.0f) {
            dp = 0.0f;
        }
        pokemonSetDp(pokemon, dp);
    }
}

void pokemonSetDp(Pokemon *pokemon, f32 dp)
{
    if (pokemon != 0) {
        pokemonBiosSetDp(pokemon, (int)dp);
    }
}

f32 pokemonGetDp(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0.0f;
    }
    return pokemonBiosGetDp(pokemon);
}

bool pokemonIsDarkPokemon(Pokemon *pokemon)
{
    return pokemon_GetDarkFlag(pokemon);
}

void pokemonSetDarkPokemonStatus(Pokemon *pokemon, u16 shadowID)
{
    if (pokemon == 0) {
        return;
    }
    pokemonInitDarkPokemon(pokemon);
    pokemon_SetDarkpokemonDataId(pokemon, shadowID);
    pokemonSetDp(pokemon, darkPokemonBiosGetDarkPoint(shadowID));
    for (u8 slot = 0; slot < 4; slot++) {
        pokemonWazaCreate(pokemon, slot, WAZA_SHADOW_SPECIAL);
        u16 move = darkPokemonBiosGetTemotiDarkWaza(shadowID, slot);
        if (move != 0 && move != WAZA_SHADOW_SPECIAL) {
            pokemonWazaCreate(pokemon, slot, move);
        }
    }
    pokemon->setReversMode(false);
    DarkPokemon *dark = pokemon->getDarkPokemon();
    if (dark != 0) {
        dark->setDarkPokemonID(shadowID);
    }
}

void pokemonToMenuPokemonStatus(Pokemon *pokemon, FightPokemon *fightPokemon,
                                MENU_POKEMON_STATUS *status, s8 rareOverride)
{
    pokemon_GetPokemonDataId(pokemon);
    GScharCpy(status->mName, pokemon_GetName(pokemon));
    status->mLevel = pokemon_GetLevel(pokemon);
    status->mMaxHp = pokemon_GetMaxHp(pokemon);
    status->mHp = pokemon_GetHp(pokemon);
    pokemonToMenuPokemonStatusSubBar(pokemon, status);
    status->mJoutaiId = pokemonGetJoutaiMenuSpriteId(pokemon);
    if (fightPokemon == 0) {
        status->mFaceId = menuFaceGetID(pokemon);
    } else {
        status->mFaceId = menuFaceGetID3(pokemon, pokemonGetFightPokemonDeoxysSel(fightPokemon), rareOverride);
    }
    status->mSex = menuSubGetPokemonSexForFightDisp(pokemon);
    if (!pokemonIsDarkPokemon(pokemon)) {
        status->mBallType = POKEMON_BALL_TYPE_NORMAL;
    } else if (!pokemonIsJoutaiDataId(pokemon, JOUTAI_DARK_HYPER_MODE)) {
        status->mBallType = POKEMON_BALL_TYPE_SHADOW;
    } else {
        status->mBallType = POKEMON_BALL_TYPE_HYPER;
    }
    status->mHeldItem = pokemon_GetItemDataId(pokemon);
}

void pokemonToMenuPokemonStatusSubBar(Pokemon *pokemon, MENU_POKEMON_STATUS *status)
{
    u8 level;
    s32 levelExp;

    level = pokemon_GetLevel(pokemon);
    levelExp = pokemonGetLevelToExp(pokemon, level);
    if (!pokemonIsDarkPokemon(pokemon)) {
        status->mProgressRange.mLevelExpSpan = pokemonGetLevelToExp(pokemon, level + 1) - levelExp;
        status->mProgressValue.mExpIntoLevel = pokemon_GetExp(pokemon) - levelExp;
    } else {
        status->mProgressRange.mShadowGauge = darkPokemonBiosGetDarkPoint(pokemon_GetDarkpokemonDataId(pokemon));
        status->mProgressValue.mPurification = pokemonGetDp(pokemon);
    }
}

void pokemonToMenuWazaStatus(Pokemon *pokemon, MENU_WAZA_STATUS *status)
{
    u16 waza;
    u16 type;
    u8 slot;
    MENU_WAZA_ENTRY *entry;

    memset(status, 0, sizeof(MENU_WAZA_STATUS));
    status->pokemonName = pokemon_GetName(pokemon);
    for (slot = 0; slot < sizeof(status->moves) / sizeof(status->moves[0]); slot++) {
        entry = &status->moves[slot];
        if (!pokemonWazaCheckValid(pokemon, slot)) {
            entry->moveName = 0;
            entry->typeName = 0;
            entry->type = 0;
            entry->maxPP = 0;
            entry->currentPP = 0;
            continue;
        }
        waza = pokemon_GetPokemonWazaDataId(pokemon, slot);
        type = wazaDB_GetZokuseiDataId(waza);
        entry->moveName = GSmsgGetStringPtr(wazaDB_GetName(waza));
        entry->typeName = GSmsgGetStringPtr(zokuseiBiosGetName(type));
        entry->type = pokemonWazaGetZokusei(pokemon, slot);
        entry->maxPP = pokemonWazaGetMaxPP(pokemon, slot);
        entry->currentPP = pokemon_GetPokemonWazaPp(pokemon, slot);
    }
}

}
