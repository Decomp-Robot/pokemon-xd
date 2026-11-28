#include <fightFloor.h>
#include <fightPokemon.h>
#include <fightSeq.h>
#include <fightTrainerAi.h>
#include <fightTrainerDB.h>
#include <hsdRandom.h>
#include <PokemonData.h>
#include <pokemonDB.h>
#include <waza.h>
#include <zokusei.h>

u16 _fightTrainerAiGetFightPokemonTokuseiDataId(FIGHT_TRAINER *trainer, FightPokemon *pokemon);

u8 fightTrainerAiIsFightPokemonNokoriHpHikui(FIGHT_TRAINER *trainer, FightPokemon *pokemon)
{
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));
    u16 nowHp = fightTrainerAiGetFightPokemonNowHp(trainer, pokemon);
    u16 maxHp = fightTrainerAiGetFightPokemonMaxHp(trainer, pokemon);
    u8 value = fightTrainerAiDB_GetNokoriHpValue(aiDataId);
    s32 percent = nowHp * FIGHT_AI_RATE_PERCENT / maxHp;

    if (percent <= value) {
        return 1;
    }
    return 0;
}

u16 fightTrainerAiGetFightPokemonMaxHp(FIGHT_TRAINER *trainer, FightPokemon *pokemon)
{
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    return pokemon_GetMaxHp(fightPokemonGetPokemonPtr(pokemon));
}

u16 fightTrainerAiGetFightPokemonNowHp(FIGHT_TRAINER *trainer, FightPokemon *pokemon)
{
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    return pokemon_GetHp(fightPokemonGetPokemonPtr(pokemon));
}

u8 fightTrainerAiGetFightPokemonLevel(FIGHT_TRAINER *trainer, FightPokemon *pokemon)
{
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    return figthPokemonGetLevel(pokemon);
}

u16 fightTrainerAiGetFightPokemonPokemonDataId(FIGHT_TRAINER *trainer, FightPokemon *pokemon)
{
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    return figthPokemonGetPokemonDataId(pokemon);
}

s32 fightTrainerAiGetFightPokemonZokuseiAisyouValue(FIGHT_TRAINER *trainer, FightPokemon *pokemon, u8 mode)
{
    u8 i;
    s32 aisyouValue;
    u16 lastZokuseiDataId;

    lastZokuseiDataId = ZOKUSEI_DATA_ID_MYSTERY;
    aisyouValue = 0;
    for (i = 0; i < POKEMON_DATA_TYPE_COUNT; i++) {
        u16 zokuseiDataId = fightTrainerAiGetFightPokemonZokuseiDataId(trainer, pokemon, i);

        if (zokuseiDataId == ZOKUSEI_DATA_ID_MYSTERY) {
            continue;
        }
        if (lastZokuseiDataId == zokuseiDataId) {
            break;
        }
        lastZokuseiDataId = zokuseiDataId;
        aisyouValue += zokuseiGetAisyouValue(zokuseiDataId, ZOKUSEI_AISYOU_DIRECTION_DEFENDER, mode);
    }
    return aisyouValue;
}

u16 fightTrainerAiGetFightPokemonZokuseiDataIdWazaJoutaiDataId(FIGHT_TRAINER *trainer, FightPokemon *pokemon, u16 zokuseiDataId, s16 iryoku)
{
    u16 zokuseiDataIdAry[POKEMON_DATA_TYPE_COUNT];
    u16 joutaiDataId;
    u16 count;

    if (zokuseiDataId == ZOKUSEI_DATA_ID_MYSTERY) {
        return JOUTAI_MOVE_RESULT_NORMAL;
    }
    if (fightTrainerAiIsFightPokemonTokuseiDataId(trainer, pokemon, TOKUSEI_DATA_ID_LEVITATE) == 1
        && zokuseiDataId == ZOKUSEI_DATA_ID_GROUND) {
        return JOUTAI_MOVE_RESULT_NO_EFFECT;
    }
    count = fightTrainerAiGetFightPokemonZokuseiDataIdAry(trainer, pokemon, zokuseiDataIdAry);
    if (count == 0) {
        return JOUTAI_MOVE_RESULT_NORMAL;
    }
    joutaiDataId = zokuseiGetWazaJoutaiAsDefenseZokuseiAry(zokuseiDataId, zokuseiDataIdAry, count);
    if (fightTrainerAiIsFightPokemonTokuseiDataId(trainer, pokemon, TOKUSEI_DATA_ID_WONDER_GUARD) == 1
        && joutaiDataId != JOUTAI_MOVE_RESULT_SUPER_EFFECTIVE && iryoku > 0) {
        return JOUTAI_MOVE_RESULT_NO_EFFECT;
    }
    return joutaiDataId;
}

u16 fightTrainerAiGetFightPokemonZokuseiDataIdAry(FIGHT_TRAINER *trainer, FightPokemon *pokemon, u16 *zokuseiDataIdAry)
{
    u16 count = 0;
    u8 i;

    for (i = 0; i < POKEMON_DATA_TYPE_COUNT; i++) {
        u16 zokuseiDataId = fightTrainerAiGetFightPokemonZokuseiDataId(trainer, pokemon, i);
        if (zokuseiDataId != ZOKUSEI_DATA_ID_MYSTERY) {
            zokuseiDataIdAry[count++] = zokuseiDataId;
        }
    }
    return count;
}

u8 fightTrainerAiIsFightPokemonZokuseiDataId(FIGHT_TRAINER *trainer, FightPokemon *pokemon, u16 zokuseiDataId)
{
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    if (fightTrainerAiGetFightPokemonZokuseiDataId(trainer, pokemon, 0) == zokuseiDataId
        || fightTrainerAiGetFightPokemonZokuseiDataId(trainer, pokemon, 1) == zokuseiDataId) {
        return 1;
    }
    return 0;
}

u8 fightTrainerAiIsFightPokemonTokuseiDataId(FIGHT_TRAINER *trainer, FightPokemon *pokemon, u16 tokuseiDataId)
{
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    if (tokuseiDataId == TOKUSEI_DATA_ID_NONE) {
        return 0;
    }
    return _fightTrainerAiGetFightPokemonTokuseiDataId(trainer, pokemon) == tokuseiDataId;
}

u16 _fightTrainerAiGetFightPokemonTokuseiDataId(FIGHT_TRAINER *trainer, FightPokemon *pokemon)
{
    u16 fightType = fightFloor_GetFightType(0);
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));
    Pokemon *pokemonPtr = fightPokemonGetPokemonPtr(pokemon);
    s16 entryId = fightPokemon_GetEntryId(pokemon);

    if (fightTrainerAiDB_GetTokuseiCheckFlag(aiDataId) == true) {
        FIGHT_TRAINER *owner = fightFloorGetFightPokemonPtrToFightTrainerPtr(0, pokemon);
        if (owner != trainer) {
            return fightTrainer_GetEnemyStoreTokuseiData(trainer, entryId);
        }
        return pokemonGetTokuseiDataId(pokemonPtr);
    }
    return TOKUSEI_DATA_ID_NONE;
}

u16 fightTrainerAiGetFightPokemonZokuseiDataId(FIGHT_TRAINER *trainer, FightPokemon *pokemon, u8 index)
{
    u16 fightType = fightFloor_GetFightType(0);
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));
    u16 pokemonDataId = pokemon_GetPokemonDataId(fightPokemonGetPokemonPtr(pokemon));
    u16 zokuseiDataId;

    if (fightTrainerAiDB_GetZokuseiCheckFlag(aiDataId) == true) {
        if (fightTrainerIsAllyFightTargetPtr(trainer, pokemon, fightType) == 0) {
            zokuseiDataId = pokemonDB_GetZokuseiDataId(pokemonDataId, index);
        } else {
            zokuseiDataId = pokemonDB_GetZokuseiDataId(pokemonDataId, index);
        }
        return zokuseiDataId;
    }
    return ZOKUSEI_DATA_ID_MYSTERY;
}

u8 fightTrainerAiIsFightPokemonNokoriWazaPpHikui(FIGHT_TRAINER *trainer, FightPokemon *pokemon, u8 wazaIndex)
{
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));
    u8 nowPp = fightTrainerAiGetFightPokemonWazaNowPp(trainer, pokemon, wazaIndex);
    u8 maxPp = fightTrainerAiGetFightPokemonWazaMaxPp(trainer, pokemon, wazaIndex);
    u8 value = fightTrainerAiDB_GetWazaNokoriPpValue(aiDataId);
    s32 percent = nowPp * FIGHT_AI_RATE_PERCENT / maxPp;

    if (percent <= value) {
        return 1;
    }
    return 0;
}

u8 fightTrainerAiGetFightPokemonWazaMaxPp(FIGHT_TRAINER *trainer, FightPokemon *pokemon, u8 wazaIndex)
{
    u16 fightType = fightFloor_GetFightType(0);
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));
    Pokemon *pokemonPtr = fightPokemonGetPokemonPtr(pokemon);

    return pokemonWazaGetMaxPP(fightPokemonGetPokemonPtr(pokemon), wazaIndex);
}

u8 fightTrainerAiGetFightPokemonWazaNowPp(FIGHT_TRAINER *trainer, FightPokemon *pokemon, u8 wazaIndex)
{
    u16 fightType = fightFloor_GetFightType(0);
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));
    Pokemon *pokemonPtr = fightPokemonGetPokemonPtr(pokemon);

    return pokemon_GetPokemonWazaPp(fightPokemonGetPokemonPtr(pokemon), wazaIndex);
}

u16 fightTrainerAiGetFightPokemonWazaDataId(FIGHT_TRAINER *trainer, FightPokemon *pokemon, u8 wazaIndex)
{
    u16 fightType = fightFloor_GetFightType(0);
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));
    Pokemon *pokemonPtr = fightPokemonGetPokemonPtr(pokemon);

    return pokemon_GetPokemonWazaDataId(fightPokemonGetPokemonPtr(pokemon), wazaIndex);
}

u16 fightTrainerAiGetFightPokemonSoubiItemSoubiDataId(FIGHT_TRAINER *trainer, FightPokemon *pokemon)
{
    u16 fightType = fightFloor_GetFightType(0);
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    return fightPokemonGetSoubiItemSoubiDataId(pokemon);
}

u16 fightTrainerAiGetFightPokemonSoubiItemDataId(FIGHT_TRAINER *trainer, FightPokemon *pokemon)
{
    u16 fightType = fightFloor_GetFightType(0);
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    return fightPokemonGetSoubiItemDataId(pokemon);
}

u16 fightTrainerAiGetFightPokemonFriend(FIGHT_TRAINER *trainer, FightPokemon *pokemon)
{
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    return pokemon_GetFriend(fightPokemonGetPokemonPtr(pokemon));
}

AI_ALLWAZA_VALID_WORK ai_allwaza_valid_work;

u8 fightTrainerAiGetWazaRiskFlag(FIGHT_TRAINER *trainer, u16 wazaDataId)
{
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    if (fightTrainerAiDB_GetWazaRiskFlag(aiDataId) == 1) {
        return wazaDB_GetRiskFlag(wazaDataId);
    }
    return 0;
}

u8 fightTrainerAiGetWazaPp(FIGHT_TRAINER *trainer, u16 wazaDataId)
{
    fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    return wazaDB_GetPp(wazaDataId);
}

u8 fightTrainerAiGetWazaRangeId(FIGHT_TRAINER *trainer, u16 wazaDataId)
{
    fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    return wazaDB_GetRangeId(wazaDataId);
}

bool fightTrainerAiIsWazaAvgTakai(FIGHT_TRAINER *trainer, u16 wazaDataId)
{
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));
    u8 wazaAvg;
    u8 avgValue;

    wazaAvg = fightTrainerAiGetWazaAvg(trainer, wazaDataId);
    avgValue = fightTrainerAiDB_GetWazaAvgValue(aiDataId);
    if (wazaAvg >= avgValue) {
        return true;
    }
    return false;
}

u8 fightTrainerAiGetWazaAvg(FIGHT_TRAINER *trainer, u16 wazaDataId)
{
    fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    if (fightSeqIsTenkouHit(wazaDataId) == 1) {
        return 100;
    }
    if (fightSeqIsAllwaysHit(wazaDataId) == 1) {
        return 100;
    }
    return wazaDB_GetAvg(wazaDataId);
}

u8 fightTrainerAiIsWazaTypeId(FIGHT_TRAINER *trainer, u16 wazaDataId, u8 typeId)
{
    fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    return wazaIsWazaTypeId(wazaDataId, typeId);
}

u8 fightTrainerAiGetWazaTypeId(FIGHT_TRAINER *trainer, u16 wazaDataId, u8 index)
{
    fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    return wazaDB_GetTypeId(wazaDataId, index);
}

s16 fightTrainerAiGetWazaIryoku(FIGHT_TRAINER *trainer, u16 wazaDataId)
{
    fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    return wazaDB_GetIryoku(wazaDataId);
}

u8 fightTrainerAiGetWazaAddKoukaAvg(FIGHT_TRAINER *trainer, u16 wazaDataId)
{
    fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));

    return wazaDB_GetAddFightKoukaAvg(wazaDataId);
}

u16 fightTrainerAiGetWazaZokuseiDataId(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker)
{
    u16 aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));
    u8 weather = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, 1);
    u16 typeId;

    if (fightTrainerAiDB_GetZokuseiCheckFlag(aiDataId) == 1) {
        if (wazaDataId == WAZA_DATA_ID_STRUGGLE || wazaCheckDarkWaza(wazaDataId) == 1
            || wazaDataId == WAZA_DATA_ID_FUTURE_SIGHT || wazaDataId == WAZA_DATA_ID_DOOM_DESIRE) {
            return ZOKUSEI_DATA_ID_MYSTERY;
        }
        if (wazaDataId == WAZA_DATA_ID_HIDDEN_POWER) {
            pokemonGetMezamerupower(fightOutPokemonGetPokemonPtr(attacker), 0, &typeId);
            return typeId;
        }
        if (wazaDataId == WAZA_DATA_ID_WEATHER_BALL) {
            if (weather == FIGHT_WEATHER_RAIN) {
                typeId = ZOKUSEI_DATA_ID_WATER;
            } else if (weather == FIGHT_WEATHER_SANDSTORM) {
                typeId = ZOKUSEI_DATA_ID_ROCK;
            } else if (weather == FIGHT_WEATHER_SUNLIGHT) {
                typeId = ZOKUSEI_DATA_ID_FIRE;
            } else if (weather == FIGHT_WEATHER_HAIL) {
                typeId = ZOKUSEI_DATA_ID_ICE;
            } else if (weather == FIGHT_WEATHER_SHADOW_SKY) {
                typeId = ZOKUSEI_DATA_ID_NORMAL;
            } else {
                typeId = ZOKUSEI_DATA_ID_NORMAL;
            }
            return typeId;
        }
        return wazaDB_GetZokuseiDataId(wazaDataId);
    }
    return ZOKUSEI_DATA_ID_MYSTERY;
}

s32 fightTrainerAiGetValueAryMaxBanme(s32 *valueAry, u16 count, u8 rndSelectFlag)
{
    s32 banmeAry[FIGHT_AI_MAX_CANDIDATES];
    u16 i;
    u16 j;
    u16 banmeCount = 0;
    u16 banme;
    s32 maxValue = FIGHT_AI_VALUE_MIN;

    for (i = 0; i < FIGHT_AI_MAX_CANDIDATES; i++) {
        banmeAry[i] = -1;
    }
    for (j = 0; j < count; j++) {
        if (maxValue < valueAry[j]) {
            maxValue = valueAry[j];
        }
    }
    for (j = 0; j < count; j++) {
        if (maxValue <= valueAry[j]) {
            banmeAry[banmeCount++] = j;
        }
        if (banmeCount >= FIGHT_AI_MAX_CANDIDATES) {
            break;
        }
    }
    if (banmeCount == 0) {
        return -1;
    }
    if (banmeCount == 1) {
        banme = 0;
    } else if (rndSelectFlag == 1) {
        banme = (u16)HSD_Rand() % banmeCount;
    } else {
        banme = 0;
    }
    return banmeAry[banme];
}

s32 fightTrainerAiReviseValueByAddsubDataId(s32 value, u8 rate, FIGHT_TRAINER *trainer, u16 addsubDataId)
{
    return fightTrainerAiReviseValue(value, rate, fightTrainerAiValueAddsubDB_GetValue(addsubDataId));
}

s32 fightTrainerAiAddValueByAddsubDataId(s32 value, FIGHT_TRAINER *trainer, u16 addsubDataId)
{
    return fightTrainerAiAddValue(value, fightTrainerAiValueAddsubDB_GetValue(addsubDataId));
}

s32 fightTrainerAiReviseValue(s32 value, u8 rate, s32 addValue)
{
    s16 reviseValue;

    reviseValue = rate * FIGHT_AI_RATE_PERCENT / FIGHT_AI_RATE_PERCENT;
    reviseValue = (reviseValue - FIGHT_AI_RATE_NEUTRAL) * addValue / FIGHT_AI_RATE_NEUTRAL;
    return fightTrainerAiAddValue(value, reviseValue);
}

s32 fightTrainerAiAddValue(s32 value, s32 addValue)
{
    if (addValue > 0) {
        if (value + addValue > FIGHT_AI_VALUE_MAX) {
            return FIGHT_AI_VALUE_MAX;
        }
        value += addValue;
    } else if (addValue < 0) {
        if (value + addValue < FIGHT_AI_VALUE_MIN) {
            return FIGHT_AI_VALUE_MIN;
        }
        value += addValue;
    }
    return value;
}
