#include <types.h>
#include <fightFloor.h>
#include <fightSeq.h>
#include <fightTrainer.h>
#include <fightTrainerAi.h>
#include <fightTrainerDB.h>
#include <fightPokemon.h>
#include <joutaiData.h>
#include <pokemonDB.h>
#include <waza.h>

FightOutPokemon *fightTrainerAiWazaSelectDefensePokemon(FightOutPokemon *attacker, u16 wazaDataId, u16 fightType)
{
    return NULL;
}

s32 fightTrainerAiWazaDoWazaDamageFightPokemonFunc(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId,
                                                   FightPokemon *defender, u8 useMoveRange)
{
    FightOutPokemon *pokemonArray[FIGHT_OUT_POKEMON_COUNT];
    FightTrainerAiWazaDamageFightPokemonFunc damageFunc;
    u16 count;
    u16 i;
    s32 damage;
    u8 rangeId;

    if (fightTrainerAiDB_GetWazaDamageFlag(
            fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer))) == 1) {
        damageFunc = wazaDB_GetFightTrainerAiWazaDamageFightPokemonFuncPtr(wazaDataId);
        if (damageFunc == NULL) {
            damageFunc = fightTrainerAiWazaDamageFightPokemonNull;
        }
    } else {
        return 0;
    }
    count = fightFloorGetFightTrainerFightOutPokemonPtrAry(NULL, trainer, pokemonArray,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    rangeId = wazaDB_GetRangeId(wazaDataId);
    damage = 0;
    if (useMoveRange == FIGHT_AI_DAMAGE_TARGET_MOVE_RANGE) {
        switch (rangeId) {
        case WAZA_RANGE_SELECT_TARGET:
        case WAZA_RANGE_RANDOM_OPPONENT:
            damage = damageFunc(trainer, attacker, wazaDataId, defender);
            break;
        case WAZA_RANGE_UNK_2:
        case WAZA_RANGE_OTHER_POKEMON_ON_SIDE:
        case WAZA_RANGE_ALL_OTHER_POKEMON:
            for (i = 0; i < count; i++) {
                damage += damageFunc(trainer, attacker, wazaDataId, defender);
            }
            break;
        case WAZA_RANGE_SPECIAL:
        case WAZA_RANGE_SELF:
        case WAZA_RANGE_OPPOSING_SIDE:
            damage = damageFunc(trainer, attacker, wazaDataId, defender);
            break;
        }
    } else {
        damage = damageFunc(trainer, attacker, wazaDataId, defender);
    }
    return damage;
}

s32 fightTrainerAiWazaDoWazaDamageFunc(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId,
                                       FightOutPokemon *defender, u8 useMoveRange)
{
    FightOutPokemon *pokemonArray[FIGHT_OUT_POKEMON_COUNT];
    FightTrainerAiWazaDamageFunc damageFunc;
    u16 count;
    u16 i;
    s32 damage;
    u8 rangeId;

    if (fightTrainerAiDB_GetWazaDamageFlag(
            fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer))) == 1) {
        damageFunc = wazaDB_GetFightTrainerAiWazaDamageFuncPtr(wazaDataId);
        if (damageFunc == NULL) {
            damageFunc = fightTrainerAiWazaDamageNull;
        }
    } else {
        return 0;
    }
    count = fightFloorGetFightTrainerFightOutPokemonPtrAry(NULL, trainer, pokemonArray,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    rangeId = wazaDB_GetRangeId(wazaDataId);
    damage = 0;
    if (useMoveRange == FIGHT_AI_DAMAGE_TARGET_MOVE_RANGE) {
        switch (rangeId) {
        case WAZA_RANGE_SELECT_TARGET:
        case WAZA_RANGE_RANDOM_OPPONENT:
            damage = damageFunc(trainer, attacker, wazaDataId, defender);
            break;
        case WAZA_RANGE_UNK_2:
        case WAZA_RANGE_OTHER_POKEMON_ON_SIDE:
        case WAZA_RANGE_ALL_OTHER_POKEMON:
            for (i = 0; i < count; i++) {
                damage += damageFunc(trainer, attacker, wazaDataId, defender);
            }
            break;
        case WAZA_RANGE_SPECIAL:
        case WAZA_RANGE_SELF:
        case WAZA_RANGE_OPPOSING_SIDE:
            damage = damageFunc(trainer, attacker, wazaDataId, defender);
            break;
        }
    } else {
        damage = damageFunc(trainer, attacker, wazaDataId, defender);
    }
    return damage;
}

u8 fightTrainerAiWazaDoWazaHitFunc(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId,
                                   FightOutPokemon *defender)
{
    FightOutPokemon *pokemonArray[FIGHT_OUT_POKEMON_COUNT];
    FightTrainerAiWazaHitFunc hitFunc;
    u16 count;
    u16 i;
    u8 rangeId;
    u8 hitResult;

    if (fightTrainerAiDB_GetWazaHitFlag(fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer)))
        == 1) {
        hitFunc = wazaDB_GetFightTrainerAiWazaHitFuncPtr(wazaDataId);
        if (hitFunc == NULL) {
            hitFunc = fightTrainerAiWazaHitNull;
        }
    } else {
        return 1;
    }
    count = fightFloorGetFightTrainerFightOutPokemonPtrAry(NULL, trainer, pokemonArray,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    rangeId = wazaDB_GetRangeId(wazaDataId);
    hitResult = 0;
    switch (rangeId) {
    case WAZA_RANGE_SELECT_TARGET:
    case WAZA_RANGE_RANDOM_OPPONENT:
        if (_fightTrainerAiWazaDoWazaHitFuncPre(trainer, attacker, wazaDataId, defender) == 0) {
            hitResult = 0;
        } else {
            hitResult = hitFunc(trainer, attacker, wazaDataId, defender);
        }
        break;
    case WAZA_RANGE_UNK_2:
    case WAZA_RANGE_OTHER_POKEMON_ON_SIDE:
    case WAZA_RANGE_ALL_OTHER_POKEMON:
        for (i = 0; i < count; i++) {
            if (_fightTrainerAiWazaDoWazaHitFuncPre(trainer, attacker, wazaDataId, defender) == 0) {
                hitResult = 0;
            } else {
                hitResult = hitFunc(trainer, attacker, wazaDataId, pokemonArray[i]);
            }
            if (hitResult == 1) {
                return hitResult;
            }
        }
        break;
    case WAZA_RANGE_SPECIAL:
    case WAZA_RANGE_SELF:
    case WAZA_RANGE_OPPOSING_SIDE:
        if (_fightTrainerAiWazaDoWazaHitFuncPre(trainer, attacker, wazaDataId, defender) == 0) {
            hitResult = 0;
        } else {
            hitResult = hitFunc(trainer, attacker, wazaDataId, defender);
        }
        break;
    }
    return hitResult;
}

u8 _fightTrainerAiWazaDoWazaHitFuncPre(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId,
                                       FightOutPokemon *defender)
{
    s16 iryoku = fightTrainerAiGetWazaIryoku(trainer, wazaDataId);
    u16 zokuseiDataId = fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataId, attacker);
    u8 rangeId = fightTrainerAiGetWazaRangeId(trainer, wazaDataId);
    u8 canHit = 1;

    if (!fightOutPokemonCheckFightOut(defender)) {
        return 0;
    }
    if (wazaDataId != WAZA_DATA_ID_NONE && wazaDataId != WAZA_DATA_ID_SHADOW_SPECIAL &&
        rangeId != WAZA_RANGE_OPPOSING_SIDE && rangeId != WAZA_RANGE_SELF) {
        if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_VOLT_ABSORB) == 1 &&
            zokuseiDataId == ZOKUSEI_DATA_ID_ELECTRIC && iryoku != 0) {
            canHit = 0;
        }
        if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WATER_ABSORB) == 1 &&
            zokuseiDataId == ZOKUSEI_DATA_ID_WATER && iryoku != 0) {
            canHit = 0;
        }
        if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_FLASH_FIRE) == 1 &&
            zokuseiDataId == ZOKUSEI_DATA_ID_FIRE &&
            !fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_FREEZE)) {
            canHit = 0;
        }
        if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SOUNDPROOF) == 1 &&
            wazaDB_GetBouon(wazaDataId) == 1) {
            canHit = 0;
        }
    }
    return canHit;
}

s32 fightTrainerAiWazaDoWazaValueFunc(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId,
                                      FightOutPokemon *defender)
{
    FightTrainerAiWazaValueFunc valueFunc;

    if (fightTrainerAiDB_GetWazaInitValueFlag(fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer)))
        == 1) {
        valueFunc = wazaDB_GetFightTrainerAiWazaValueFuncPtr(wazaDataId);
        if (valueFunc == NULL) {
            valueFunc = fightTrainerAiWazaValueNull;
        }
    } else {
        return 0;
    }
    return valueFunc(trainer, attacker, wazaDataId, defender);
}
