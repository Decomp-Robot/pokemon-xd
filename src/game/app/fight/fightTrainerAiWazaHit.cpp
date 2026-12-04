#include <types.h>
#include <fightFloor.h>
#include <fightSeq.h>
#include <fightSide.h>
#include <fightTarget.h>
#include <fightTrainerAi.h>
#include <hero.h>
#include <itemData.h>
#include <joutai.h>
#include <fightPokemon.h>
#include <pokemonDB.h>
#include <app/tikei/tikeiBios.h>
#include <waza.h>

enum AiHitCheckMode {
    AI_HIT_CHECK_NORMAL = 0,
    AI_HIT_CHECK_MODE_LOCK_ON = 65535,
    AI_HIT_CHECK_MODE_SKIP_LOCK_ON = 65534
};

enum AiHitResult {
    AI_HIT_RESULT_GUARANTEED = -1,
    AI_HIT_RESULT_NO_HIT = 0,
    AI_HIT_RESULT_CAN_HIT = 1
};

static const u16 AI_ASSIST_WAZA_CAPACITY = HERO_PARTY_POKEMON_COUNT * POKEMON_WAZA_COUNT;

extern "C" {
u8 fightTrainerAiWazaHit000(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender);
u8 fightTrainerAiWazaHit002(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender);
u8 fightTrainerAiWazaHit004(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender);
u8 fightTrainerAiWazaHit029(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender);
u8 fightTrainerAiWazaHit039(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender);
u8 fightTrainerAiWazaHit111(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender);
u8 fightTrainerAiWazaHit121(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender);
u8 fightTrainerAiWazaHit146(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender);
u8 _fightTrainerAiWazaHitAbicnt(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, FightOutPokemon *defender, u16 wazaDataId, u8 paraId, u8 actType, u16 flags);
u8 _fightTrainerAiWazaHitJisin(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender);
u8 _fightTrainerAiWazaHitWeatherKaifuku(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender);
u8 _fightTrainerAiWazaHitCheckTokusei(FIGHT_TRAINER *trainer, FightOutPokemon *defender, u16 joutaiDataId);
AiHitResult _fightTrainerAiWazaHitCheck(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender, u32 checkMode);

u8 fightTrainerAiWazaHit217(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit216(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    FIGHT_SIDE *side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    if (!fightSideIsJoutaiDataId(side, JOUTAI_REFLECT)
        && !fightSideIsJoutaiDataId(side, JOUTAI_LIGHT_SCREEN)
        && !fightSideIsJoutaiDataId(side, JOUTAI_SAFEGUARD)) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit215(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, 1) == FIGHT_WEATHER_SHADOW_SKY) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit214(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId,
                                        FIGHT_STAT_ACTION_LOWER_ONE, FIGHT_STAT_EVASION, FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT);
}

u8 fightTrainerAiWazaHit213(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u8 typeId = tikeiDataBiosGetZokuseiDataId(fightFloor_GetTikeiDataId(0));
    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, attacker, typeId) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit212(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u8 attackStage = fightTrainerAiGetFightOutPokemonAbiCntPhyAtk(trainer, attacker);
    u8 speedStage = fightTrainerAiGetFightOutPokemonAbiCntSubayasa(trainer, attacker);
    if (attackStage >= FIGHT_STAT_STAGE_LIMIT && speedStage >= FIGHT_STAT_STAGE_LIMIT) {
        return 0;
    }
    if (!fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
                                 FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_ATTACK, FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER)
        && !fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
                                    FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_SPEED, FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER)) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit211(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u8 specialAttackStage = fightTrainerAiGetFightOutPokemonAbiCntSpeAtk(trainer, attacker);
    u8 specialDefenseStage = fightTrainerAiGetFightOutPokemonAbiCntSpeDef(trainer, attacker);
    if (specialAttackStage >= FIGHT_STAT_STAGE_LIMIT && specialDefenseStage >= FIGHT_STAT_STAGE_LIMIT) {
        return 0;
    }
    if (!fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
                                 FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_SPECIAL_ATTACK, FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER)
        && !fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
                                    FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_SPECIAL_DEFENSE, FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER)) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit210(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_WATER_SPORT) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit209(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit002(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit208(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u8 attackStage = fightTrainerAiGetFightOutPokemonAbiCntPhyAtk(trainer, attacker);
    u8 defenseStage = fightTrainerAiGetFightOutPokemonAbiCntPhyDef(trainer, attacker);
    if (attackStage >= FIGHT_STAT_STAGE_LIMIT && defenseStage >= FIGHT_STAT_STAGE_LIMIT) {
        return 0;
    }
    if (!fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
                                 FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_ATTACK, FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER)
        && !fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
                                    FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_DEFENSE, FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER)) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit207(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit206(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u8 defenseStage = fightTrainerAiGetFightOutPokemonAbiCntPhyDef(trainer, attacker);
    u8 specialDefenseStage = fightTrainerAiGetFightOutPokemonAbiCntSpeDef(trainer, attacker);
    if (defenseStage >= FIGHT_STAT_STAGE_LIMIT && specialDefenseStage >= FIGHT_STAT_STAGE_LIMIT) {
        return 0;
    }
    if (!fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
                                 FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_DEFENSE, FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER)
        && !fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
                                    FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_SPECIAL_DEFENSE, FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER)) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit205(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u8 attackStage = fightTrainerAiGetFightOutPokemonAbiCntPhyAtk(trainer, defender);
    u8 defenseStage = fightTrainerAiGetFightOutPokemonAbiCntPhyDef(trainer, defender);
    if (attackStage == 0 && defenseStage == 0) {
        return 0;
    }
    if (!fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
                                 FIGHT_STAT_ACTION_LOWER_ONE, FIGHT_STAT_ATTACK, FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT)
        && !fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
                                    FIGHT_STAT_ACTION_LOWER_ONE, FIGHT_STAT_DEFENSE, FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT)) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit204(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit203(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit;
    u16 typeId;
    u8 weather = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, 1);
    if (weather == FIGHT_WEATHER_RAIN) {
        typeId = ZOKUSEI_DATA_ID_WATER;
    } else if (weather == FIGHT_WEATHER_SANDSTORM) {
        typeId = ZOKUSEI_DATA_ID_ROCK;
    } else if (weather == FIGHT_WEATHER_SUNLIGHT) {
        typeId = ZOKUSEI_DATA_ID_FIRE;
    } else if (weather == FIGHT_WEATHER_HAIL) {
        typeId = ZOKUSEI_DATA_ID_ICE;
    } else {
        typeId = ZOKUSEI_DATA_ID_NORMAL;
    }

    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(trainer, defender, typeId,
            fightTrainerAiGetWazaIryoku(trainer, wazaDataId)) == JOUTAI_MOVE_RESULT_NO_EFFECT) {
        hit = AI_HIT_RESULT_NO_HIT;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit202(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit201(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_MUD_SPORT) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit200(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit004(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit199(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    FIGHT_SIDE *side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    AiHitResult hit;
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_OWN_TEMPO) == 1) {
        return 0;
    }
    if (_fightTrainerAiWazaHitCheckTokusei(trainer, defender, JOUTAI_CONFUSION) == 0) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CONFUSION) == 1) {
        return 0;
    }
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightSideIsJoutaiDataId(side, JOUTAI_SAFEGUARD) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit198(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit197(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit196(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit195(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return 1;
}

u8 fightTrainerAiWazaHit194(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_GRUDGE) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit193(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u8 result;
    if (fightTrainerAiIsFightOutPokemonJoutaiKaragenki(trainer, attacker) == 1) {
        result = 1;
    } else {
        return 0;
    }
    return result;
}

u8 fightTrainerAiWazaHit192(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u16 attackerWazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    FightOutPokemon *enemyPokemonPtrAry[FIGHT_OUT_POKEMON_COUNT];
    fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, attacker, attackerWazaDataIdAry, NULL,
        FIGHT_AI_WAZA_SKIP_USABILITY_CHECK);
    fightFloorGetFightTrainerFightOutPokemonPtrAry(NULL, trainer, enemyPokemonPtrAry,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_IMPRISON) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit191(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit;
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_MODE_LOCK_ON);
    if (fightSeqRegulationCheck(wazaDataId, attacker, defender) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, attacker, TOKUSEI_DATA_ID_WONDER_GUARD) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WONDER_GUARD) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit190(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit189(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u16 attackerHp;
    AiHitResult hit;
    u16 typeId = fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataId, attacker);
    attackerHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, attacker);
    if (fightTrainerAiGetFightOutPokemonNowHp(trainer, defender) <= attackerHp) {
        return 0;
    }
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(trainer, defender, typeId,
            fightTrainerAiGetWazaIryoku(trainer, wazaDataId)) == JOUTAI_MOVE_RESULT_NO_EFFECT) {
        hit = AI_HIT_RESULT_NO_HIT;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit188(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit187(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit;
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_VITAL_SPIRIT) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_INSOMNIA) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    if (fightSideIsJoutaiDataId((FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender), JOUTAI_SAFEGUARD) == 1) {
        return 0;
    }
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightTrainerAiCheckSawagu(trainer, defender) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_DROWSY) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender) == 0) {
        return 0;
    }
    if (fightSeqRegulationOverTwoCheck(JOUTAI_SLEEP, defender) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit186(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit185(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit184(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiGetFightOutPokemonUsedItemDataId(trainer, attacker) == ITEM_NONE) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit183(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return 1;
}

u8 fightTrainerAiWazaHit182(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit181(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_INGRAIN) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit180(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u16 wazaDataIdAry[AI_ASSIST_WAZA_CAPACITY];
    return fightSeqGetTemotiPokemonNekonoteWazaDataAry(trainer, wazaDataIdAry, AI_ASSIST_WAZA_CAPACITY, attacker) > 0;
}

u8 fightTrainerAiWazaHit179(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_WISH) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit178(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_MODE_LOCK_ON);
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WONDER_GUARD) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit177(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u16 attackerItem = fightTrainerAiGetFightOutPokemonSoubiItemDataId(trainer, attacker);
    u16 defenderItem = fightTrainerAiGetFightOutPokemonSoubiItemDataId(trainer, defender);
    if (fightSeqIsDoItemGetWaza(attacker) == 0) {
        return 0;
    }
    if ((attackerItem == ITEM_NONE && defenderItem == ITEM_NONE)
        || attackerItem == ITEM_ENIGMA_BERRY
        || defenderItem == ITEM_ENIGMA_BERRY
        || (attackerItem != ITEM_NONE && itemDataCheckValid(attackerItem) == 0)
        || (defenderItem != ITEM_NONE && itemDataCheckValid(defenderItem) == 0)) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_STICKY_HOLD) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit176(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *partner = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(
        FIGHT_TARGET_ID_OTHER_POKEMON_ON_SIDE, attacker);
    if (partner == NULL) {
        return 0;
    }
    if (fightFloor_GetFightSideFightOutPokemonSideMax(0) < 2
        || fightOutPokemonCheckFightOut(partner) != 1
        || fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_HELPING_HAND) != 0
        || fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, partner, JOUTAI_HELPING_HAND) != 0) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit175(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_TYOUHATU) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit174(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return 1;
}

u8 fightTrainerAiWazaHit173(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u16 terrainWazaDataId = tikeiDataBiosGetWazaId(fightFloor_GetTikeiDataId(0));
    if (wazaDB_GetSeqId(terrainWazaDataId) != wazaDB_GetSeqId(wazaDataId)) {
        return fightTrainerAiWazaDoWazaHitFunc(trainer, attacker, terrainWazaDataId, defender);
    }
    return 1;
}

u8 fightTrainerAiWazaHit172(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return 1;
}

u8 fightTrainerAiWazaHit171(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit170(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit169(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit168(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u8 attackStage = fightTrainerAiGetFightOutPokemonAbiCntPhyAtk(trainer, defender);
    u8 specialAttackStage = fightTrainerAiGetFightOutPokemonAbiCntSpeAtk(trainer, defender);
    if (fightTrainerAiCheckGuard(trainer, defender, wazaDataId) == 1) {
        return 0;
    }
    if (attackStage == 0 && specialAttackStage == 0) {
        return 0;
    }
    if (!fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
                                   FIGHT_STAT_ACTION_LOWER_TWO, FIGHT_STAT_ATTACK,
                                   FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT)
        && !fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
                                      FIGHT_STAT_ACTION_LOWER_TWO, FIGHT_STAT_SPECIAL_ATTACK,
                                      FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT)) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit167(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    FIGHT_SIDE *side;
    AiHitResult hit;
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BURN) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, defender, ZOKUSEI_DATA_ID_FIRE) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WATER_VEIL) == 1) {
        return 0;
    }
    if (_fightTrainerAiWazaHitCheckTokusei(trainer, defender, JOUTAI_BURN) == 0) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender) == 0) {
        return 0;
    }
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    if (fightSideIsJoutaiDataId(side, JOUTAI_SAFEGUARD) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit166(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    FIGHT_SIDE *side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    u8 speedStage = fightTrainerAiGetFightOutPokemonAbiCntSubayasa(trainer, defender);
    AiHitResult hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CONFUSION) == 1) {
        if (speedStage >= FIGHT_STAT_STAGE_LIMIT
            && !fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
                                          FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_SPECIAL_ATTACK,
                                          FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT)) {
            return 0;
        }
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_OWN_TEMPO) == 1) {
        return 0;
    }
    if (_fightTrainerAiWazaHitCheckTokusei(trainer, defender, JOUTAI_CONFUSION) == 0) {
        return 0;
    }
    if (fightSideIsJoutaiDataId(side, JOUTAI_SAFEGUARD) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit165(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_TORMENT) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit164(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, 1) == FIGHT_WEATHER_HAIL) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit162(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_STOCKPILE) == 0) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, 1.0f, FIGHT_AI_HP_COMPARISON_EQUAL) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit161(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit;
    u16 typeId = fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataId, attacker);
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_STOCKPILE) == 0) {
        hit = AI_HIT_RESULT_NO_HIT;
    }
    if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(trainer, defender, typeId,
            fightTrainerAiGetWazaIryoku(trainer, wazaDataId)) == JOUTAI_MOVE_RESULT_NO_EFFECT) {
        hit = AI_HIT_RESULT_NO_HIT;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit160(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    s16 stockpileCount;
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_STOCKPILE) == 0) {
        stockpileCount = 0;
    } else {
        stockpileCount = fightOutPokemonGetCountAsJoutaiDataId(attacker, JOUTAI_STOCKPILE);
    }
    if (stockpileCount >= joutaiDataBiosGetMaxCount(JOUTAI_STOCKPILE)) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit159(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit158(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightOutPokemon_GetFightoutTurnCount(attacker) == 0) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, defender, ZOKUSEI_DATA_ID_GHOST) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit157(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, 1.0f, FIGHT_AI_HP_COMPARISON_EQUAL) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit156(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
            FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_DEFENSE,
            FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER) == 0) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit155(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit154(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit153(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return 0;
}

u8 fightTrainerAiWazaHit152(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit151(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit039(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit150(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit146(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit149(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit148(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_FUTURE_SIGHT) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit147(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitJisin(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit146(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit145(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit039(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit144(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit143(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return 1;
}

u8 fightTrainerAiWazaHit142(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiGetFightOutPokemonAbiCntPhyAtk(trainer, attacker) >= FIGHT_STAT_STAGE_LIMIT
        || fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, 0.5f, FIGHT_AI_HP_COMPARISON_AT_MOST) != 0) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit140(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit139(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit138(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit137(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, 1) == FIGHT_WEATHER_SUNLIGHT) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit136(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, 1) == FIGHT_WEATHER_RAIN) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit135(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u16 power;
    u16 typeId;
    AiHitResult hit;

    pokemonGetMezamerupower(fightOutPokemonGetPokemonPtr(attacker), &power, &typeId);
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(trainer, defender, typeId, power)
        == JOUTAI_MOVE_RESULT_NO_EFFECT) {
        hit = AI_HIT_RESULT_NO_HIT;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit134(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitWeatherKaifuku(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit133(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitWeatherKaifuku(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit132(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitWeatherKaifuku(trainer, attacker, wazaDataId, defender);
}

u8 _fightTrainerAiWazaHitWeatherKaifuku(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, 1.0f, FIGHT_AI_HP_COMPARISON_EQUAL) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit130(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit129(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit128(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u16 typeId = fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataId, attacker);
    if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(
            trainer, defender, typeId, fightTrainerAiGetWazaIryoku(trainer, wazaDataId))
        == JOUTAI_MOVE_RESULT_NO_EFFECT) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit127(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u16 partyIndex = 0;
    if (fightTrainerSearchIrekaeFightPokemon(trainer, &partyIndex) == (FightPokemon *)NULL) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit126(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitJisin(trainer, attacker, wazaDataId, defender);
}

u8 _fightTrainerAiWazaHitJisin(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit125(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit124(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    FIGHT_SIDE *side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, attacker);
    if (fightSideCheckWriteJoutaiDataId(side, JOUTAI_SAFEGUARD) != JOUTAI_WRITE_ACCEPT) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit123(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit121(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit122(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit121(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit120(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u8 attackerSex = fightOutPokemonGetSex(attacker);
    u8 defenderSex = fightOutPokemonGetSex(defender);
    AiHitResult hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);

    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_OBLIVIOUS) == 1) {
        hit = AI_HIT_RESULT_NO_HIT;
    }
    if (_fightTrainerAiWazaHitCheckTokusei(trainer, defender, JOUTAI_INFATUATION) == 0) {
        return 0;
    }
    if (attackerSex == defenderSex
        || fightTrainerAiIsFightOutPokemonJoutaiKie(trainer, defender) == 1
        || fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_INFATUATION) == 1
        || attackerSex == POKEMON_SEX_NONE
        || defenderSex == POKEMON_SEX_NONE) {
        hit = AI_HIT_RESULT_NO_HIT;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit119(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit118(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    FIGHT_SIDE *side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    u8 attackStage = fightTrainerAiGetFightOutPokemonAbiCntPhyAtk(trainer, defender);
    AiHitResult hit;

    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CONFUSION) == 1) {
        if (attackStage >= FIGHT_STAT_STAGE_LIMIT
            && !fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
                                          FIGHT_STAT_ACTION_RAISE_TWO, FIGHT_STAT_ATTACK,
                                          FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT)) {
            return 0;
        }
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_OWN_TEMPO) == 1) {
        return 0;
    }
    if (_fightTrainerAiWazaHitCheckTokusei(trainer, defender, JOUTAI_CONFUSION) == 0) {
        return 0;
    }
    if (fightSideIsJoutaiDataId(side, JOUTAI_SAFEGUARD) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit117(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit116(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit111(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit115(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiGetFightFloorNowTenkouDataId(trainer, NULL, true) == FIGHT_WEATHER_SANDSTORM) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit114(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightSeqRegulationCheck(wazaDataId, attacker, defender) == 1) {
        return 0;
    }
    if (fightTrainerAiCheckHorobinouta(trainer) == 0) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit113(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit112(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    FIGHT_SIDE *side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OPPOSING_SIDE, attacker);
    s16 spikesCount = 0;

    if (fightSideIsJoutaiDataId(side, JOUTAI_SPIKES) == 1) {
        spikesCount = fightSideGetCountAsJoutaiDataId(side, JOUTAI_SPIKES);
    }
    if (spikesCount >= joutaiDataBiosGetMaxCount(JOUTAI_SPIKES)) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit111(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return 1;
}

u8 fightTrainerAiWazaHit109(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u8 attackStage = fightTrainerAiGetFightOutPokemonAbiCntPhyAtk(trainer, defender);
    u8 defenseStage = fightTrainerAiGetFightOutPokemonAbiCntPhyDef(trainer, defender);
    u8 speedStage = fightTrainerAiGetFightOutPokemonAbiCntSubayasa(trainer, defender);

    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, attacker, ZOKUSEI_DATA_ID_GHOST) == 1) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
            return 0;
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CURSE) == 1
            || fightTrainerAiIsFightOutPokemonJoutaiKie(trainer, defender) == 1) {
            return 0;
        }
    } else if (speedStage == 0 && attackStage >= FIGHT_STAT_STAGE_LIMIT && defenseStage >= FIGHT_STAT_STAGE_LIMIT) {
        return 0;
    } else if (!(fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
            FIGHT_STAT_ACTION_LOWER_ONE, FIGHT_STAT_SPEED,
            FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER)
        || fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
            FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_ATTACK,
            FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER)
        || fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId,
            FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_DEFENSE,
            FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER))) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit108(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId,
                                        FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_EVASION,
                                        FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER);
}

u8 fightTrainerAiWazaHit107(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_AKUMU) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SLEEP) == 0) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit106(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender,
                                                 AI_HIT_CHECK_MODE_SKIP_LOCK_ON);

    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_TRAPPING) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit105(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit104(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit103(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit102(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    FightPokemon *pokemonArray[FIGHT_AI_FIGHT_POKEMON_MAX];
    u16 pokemonNum = fightFloorGetFightTrainerFightPokemonPtrAry(NULL, trainer, pokemonArray,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    u16 i;
    bool hasStatusTarget = false;

    for (i = 0; i < pokemonNum; i++) {
        if (pokemonArray[i] == NULL) {
            continue;
        }
        if (wazaDataId == WAZA_DATA_ID_HEAL_BELL
            && fightTrainerAiIsFightPokemonTokuseiDataId(trainer, pokemonArray[i], TOKUSEI_DATA_ID_SOUNDPROOF) == 1) {
            continue;
        }
        if (fightTrainerAiIsFightPokemonJoutaiNormal(trainer, pokemonArray[i]) == 0) {
            hasStatusTarget = true;
            break;
        }
    }
    if (!hasStatusTarget) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit101(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit100(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_MODE_LOCK_ON);
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    s16 wazaBanmeAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    u16 lastWazaDataId;
    u16 wazaNum;
    u8 pp;
    s16 wazaIndex;
    u8 i;

    wazaNum = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, defender, wazaDataIdAry, wazaBanmeAry,
        FIGHT_AI_WAZA_SKIP_USABILITY_CHECK);
    lastWazaDataId = fightTrainerAiGetFightOutPokemonLastSelectWazaDataId(trainer, defender);
    if (lastWazaDataId == WAZA_DATA_ID_NONE
        || lastWazaDataId == WAZA_DATA_ID_SHADOW_SPECIAL
        || lastWazaDataId == WAZA_DATA_ID_INVALID
        || fightTrainerAiIsFightOutPokemonJoutaiKie(trainer, defender) == 1) {
        return 0;
    }
    pp = 0;
    for (i = 0; i < wazaNum; i++) {
        wazaIndex = wazaBanmeAry[i];
        if (wazaIndex < 0) continue;
        if (lastWazaDataId == wazaDataIdAry[i]) {
            pp = fightTrainerAiGetFightOutPokemonWazaNowPp(trainer, defender, wazaIndex);
            break;
        }
    }
    if (pp == 0) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit099(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit098(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightSeqRegulationCheck(wazaDataId, attacker, defender) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit097(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    u16 wazaNum = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, attacker, wazaDataIdAry, NULL,
        FIGHT_AI_WAZA_CHECK_USABILITY);
    u16 i;

    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_SLEEP) == 0) {
        return 0;
    }
    for (i = 0; i < wazaNum; i++) {
        u16 waza = wazaDataIdAry[i];
        if (waza == WAZA_DATA_ID_SHADOW_SPECIAL
            || waza == WAZA_DATA_ID_NORMAL_END
            || fightSeqRendouWazaCheck(waza) != 0
            || waza == WAZA_DATA_ID_FOCUS_PUNCH
            || waza == WAZA_DATA_ID_UPROAR) {
            continue;
        }
        if (fightSeqTameWazaCheck(waza) == 0) {
            break;
        }
    }
    if (i >= wazaNum) return 0;
    return 1;
}

u8 fightTrainerAiWazaHit095(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    u16 wazaNum = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, attacker, wazaDataIdAry, NULL,
        FIGHT_AI_WAZA_SKIP_USABILITY_CHECK);
    u16 sketchWazaDataId = fightTrainerAiGetFightOutPokemonSketchWazaDataId(trainer, defender);
    u16 i;

    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_HENSHIN) == 1
        || fightSeqIsSketchNgWazaDataId(sketchWazaDataId) == 1) {
        return 0;
    }
    for (i = 0; i < wazaNum; i++) {
        if (sketchWazaDataId == wazaDataIdAry[i]) {
            return 0;
        }
    }
    return 1;
}

u8 fightTrainerAiWazaHit094(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_MODE_LOCK_ON);

    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit093(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return 1;
}

u8 fightTrainerAiWazaHit092(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit;
    u16 typeId = fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataId, attacker);

    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_SLEEP) == 0) {
        return 0;
    }
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(trainer, defender, typeId,
            fightTrainerAiGetWazaIryoku(trainer, wazaDataId)) == JOUTAI_MOVE_RESULT_NO_EFFECT) {
        hit = AI_HIT_RESULT_NO_HIT;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit091(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_MODE_LOCK_ON);

    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit090(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    s16 wazaBanmeAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    u16 lastWazaDataId;
    u16 wazaNum;
    AiHitResult hit;
    u8 pp;
    s16 wazaIndex;
    u16 i;

    wazaNum = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, defender, wazaDataIdAry, wazaBanmeAry,
        FIGHT_AI_WAZA_SKIP_USABILITY_CHECK);
    lastWazaDataId = fightTrainerAiGetFightOutPokemonLastSelectWazaDataId(trainer, defender);
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightSeqIsEncoreNgWazaDataId(lastWazaDataId) == 1) {
        return 0;
    }
    pp = 0;
    for (i = 0; i < wazaNum; i++) {
        wazaIndex = wazaBanmeAry[i];
        if (wazaIndex < 0) continue;
        if (lastWazaDataId == wazaDataIdAry[i]) {
            pp = fightTrainerAiGetFightOutPokemonWazaNowPp(trainer, defender, wazaIndex);
            break;
        }
    }
    if (pp == 0) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_ENCORE) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit089(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit088(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit087(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit086(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    s16 wazaBanmeAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    u16 lastWazaDataId;
    u16 wazaNum;
    AiHitResult hit;
    u8 pp;
    s16 wazaIndex;
    u16 i;

    wazaNum = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, defender, wazaDataIdAry, wazaBanmeAry,
        FIGHT_AI_WAZA_SKIP_USABILITY_CHECK);
    lastWazaDataId = fightTrainerAiGetFightOutPokemonLastSelectWazaDataId(trainer, defender);
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    pp = 0;
    for (i = 0; i < wazaNum; i++) {
        wazaIndex = wazaBanmeAry[i];
        if (wazaIndex < 0) continue;
        if (lastWazaDataId == wazaDataIdAry[i]) {
            pp = fightTrainerAiGetFightOutPokemonWazaNowPp(trainer, defender, wazaIndex);
            break;
        }
    }
    if (pp == 0) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_DISABLE) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit085(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return 1;
}

u8 fightTrainerAiWazaHit084(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);

    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_LEECH_SEED) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, defender, ZOKUSEI_DATA_ID_GRASS) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit083(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return 1;
}

u8 fightTrainerAiWazaHit082(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    u16 wazaNum = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, attacker, wazaDataIdAry, NULL,
        FIGHT_AI_WAZA_SKIP_USABILITY_CHECK);
    u16 lastWazaDataId = fightTrainerAiGetFightOutPokemonLastSelectWazaDataId(trainer, defender);
    AiHitResult hit;
    u16 i;

    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_MODE_LOCK_ON);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_HENSHIN) == 1
        || fightSeqMonomaneNGCheck(lastWazaDataId) != 0
        || lastWazaDataId == WAZA_DATA_ID_NONE
        || lastWazaDataId == WAZA_DATA_ID_INVALID
        || lastWazaDataId == WAZA_DATA_ID_SHADOW_SPECIAL
        || lastWazaDataId == WAZA_DATA_ID_NORMAL_END) {
        return 0;
    }
    for (i = 0; i < wazaNum; i++) {
        if (lastWazaDataId == wazaDataIdAry[i]) {
            return 0;
        }
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit081(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit080(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit079(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, 0.25f, FIGHT_AI_HP_COMPARISON_AT_MOST) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit078(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit077(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit029(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit076(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit075(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit039(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit073(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit072(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit071(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit070(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit069(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit068(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit067(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    FIGHT_SIDE *side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    u16 typeId = fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataId, attacker);
    AiHitResult hit;

    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_LIMBER) == 1) {
        return 0;
    }
    if (_fightTrainerAiWazaHitCheckTokusei(trainer, defender, JOUTAI_PARALYSIS) == 0) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(trainer, defender, typeId,
            fightTrainerAiGetWazaIryoku(trainer, wazaDataId)) == JOUTAI_MOVE_RESULT_NO_EFFECT) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_PARALYSIS) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender) == 0) {
        return 0;
    }
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightSideIsJoutaiDataId(side, JOUTAI_SAFEGUARD) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit066(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit;

    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_IMMUNITY) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_POISON) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BAD_POISON) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, defender, ZOKUSEI_DATA_ID_POISON) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, defender, ZOKUSEI_DATA_ID_STEEL) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender) == 0) {
        return 0;
    }
    if (_fightTrainerAiWazaHitCheckTokusei(trainer, defender, JOUTAI_BAD_POISON) == 0) {
        return 0;
    }
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightSideIsJoutaiDataId((FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender), JOUTAI_SAFEGUARD) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit065(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    FIGHT_SIDE *side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, attacker);
    if (fightSideCheckWriteJoutaiDataId(side, JOUTAI_REFLECT) != JOUTAI_WRITE_ACCEPT) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit062(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId,
                                        FIGHT_STAT_ACTION_LOWER_TWO, FIGHT_STAT_SPECIAL_DEFENSE,
                                        FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT);
}

u8 fightTrainerAiWazaHit060(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId,
                                        FIGHT_STAT_ACTION_LOWER_TWO, FIGHT_STAT_SPEED,
                                        FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT);
}

u8 fightTrainerAiWazaHit059(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId,
                                        FIGHT_STAT_ACTION_LOWER_TWO, FIGHT_STAT_DEFENSE,
                                        FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT);
}

u8 fightTrainerAiWazaHit058(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId,
                                        FIGHT_STAT_ACTION_LOWER_TWO, FIGHT_STAT_ATTACK,
                                        FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT);
}

u8 fightTrainerAiWazaHit057(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_HENSHIN) == 1
        || fightTrainerAiIsFightOutPokemonJoutaiKie(trainer, defender) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit054(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId,
                                        FIGHT_STAT_ACTION_RAISE_TWO, FIGHT_STAT_SPECIAL_DEFENSE,
                                        FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER);
}

u8 fightTrainerAiWazaHit053(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId,
                                        FIGHT_STAT_ACTION_RAISE_TWO, FIGHT_STAT_SPECIAL_ATTACK,
                                        FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER);
}

u8 fightTrainerAiWazaHit052(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId,
                                        FIGHT_STAT_ACTION_RAISE_TWO, FIGHT_STAT_SPEED,
                                        FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER);
}

u8 fightTrainerAiWazaHit051(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId,
                                        FIGHT_STAT_ACTION_RAISE_TWO, FIGHT_STAT_DEFENSE,
                                        FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER);
}

u8 fightTrainerAiWazaHit050(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId,
                                        FIGHT_STAT_ACTION_RAISE_TWO, FIGHT_STAT_ATTACK,
                                        FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER);
}

u8 fightTrainerAiWazaHit049(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    FIGHT_SIDE *side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    AiHitResult hit;

    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_OWN_TEMPO) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CONFUSION) == 1) {
        return 0;
    }
    if (_fightTrainerAiWazaHitCheckTokusei(trainer, defender, JOUTAI_CONFUSION) == 0) {
        return 0;
    }
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightSideIsJoutaiDataId(side, JOUTAI_SAFEGUARD) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit048(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit047(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_FOCUS_ENERGY) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit046(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    FIGHT_SIDE *side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, attacker);
    if (fightSideCheckWriteJoutaiDataId(side, JOUTAI_MIST) != JOUTAI_WRITE_ACCEPT) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit045(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit044(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit029(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit043(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit042(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit041(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit040(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit039(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit038(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u8 attackerLevel = fightTrainerAiGetFightOutPokemonLevel(trainer, attacker);
    u8 defenderLevel = fightTrainerAiGetFightOutPokemonLevel(trainer, defender);
    AiHitResult hit;
    u16 zokuseiDataId = fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataId, attacker);

    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_MODE_LOCK_ON);

    if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(trainer, defender, zokuseiDataId, fightTrainerAiGetWazaIryoku(trainer, wazaDataId)) == JOUTAI_MOVE_RESULT_NO_EFFECT) {
        hit = AI_HIT_RESULT_NO_HIT;
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_STURDY) == 1) {
        hit = AI_HIT_RESULT_NO_HIT;
    }
    if (attackerLevel < defenderLevel) {
        hit = AI_HIT_RESULT_NO_HIT;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit037(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_SLEEP) == 1) {
        return 0;
    }
    if (fightTrainerAiCheckSawagu(trainer, attacker) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, 1.0f, FIGHT_AI_HP_COMPARISON_EQUAL) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit036(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit035(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    FIGHT_SIDE *side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, attacker);
    if (fightSideCheckWriteJoutaiDataId(side, JOUTAI_LIGHT_SCREEN) != JOUTAI_WRITE_ACCEPT) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit034(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit033(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_IMMUNITY) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_POISON) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BAD_POISON) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender) == 0) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, defender, ZOKUSEI_DATA_ID_POISON) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, defender, ZOKUSEI_DATA_ID_STEEL) == 1) {
        return 0;
    }
    if (_fightTrainerAiWazaHitCheckTokusei(trainer, defender, JOUTAI_BAD_POISON) == 0) {
        return 0;
    }

    AiHitResult hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    FIGHT_SIDE *side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    if (fightSideIsJoutaiDataId(side, JOUTAI_SAFEGUARD) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit032(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, 1.0f, FIGHT_AI_HP_COMPARISON_EQUAL) == 1) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit031(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit030(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiCheckTextureZokusei(trainer, attacker) == 0) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit029(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit028(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    FightPokemon *irekaePokemonAry[HERO_PARTY_POKEMON_COUNT];
    FIGHT_TRAINER *defenderTrainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, defender);

    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SUCTION_CUPS) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_INGRAIN) == 1) {
        return 0;
    }

    AiHitResult hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightTrainerGetIrekaeFightPokemonAry(defenderTrainer, irekaePokemonAry) == 0) {
        hit = AI_HIT_RESULT_NO_HIT;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit027(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit026(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit039(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit025(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return 1;
}

u8 fightTrainerAiWazaHit024(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId, FIGHT_STAT_ACTION_LOWER_ONE, FIGHT_STAT_EVASION, FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT);
}

u8 fightTrainerAiWazaHit023(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId, FIGHT_STAT_ACTION_LOWER_ONE, FIGHT_STAT_ACCURACY, FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT);
}

u8 fightTrainerAiWazaHit020(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId, FIGHT_STAT_ACTION_LOWER_ONE, FIGHT_STAT_SPEED, FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT);
}

u8 fightTrainerAiWazaHit019(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId, FIGHT_STAT_ACTION_LOWER_ONE, FIGHT_STAT_DEFENSE, FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT);
}

u8 fightTrainerAiWazaHit018(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId,
                                        FIGHT_STAT_ACTION_LOWER_ONE, FIGHT_STAT_ATTACK,
                                        FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT);
}

u8 fightTrainerAiWazaHit017(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit016(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId,
                                        FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_EVASION,
                                        FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER);
}

u8 fightTrainerAiWazaHit013(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId,
                                        FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_SPECIAL_ATTACK,
                                        FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER);
}

u8 fightTrainerAiWazaHit011(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId,
                                        FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_DEFENSE,
                                        FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER);
}

u8 fightTrainerAiWazaHit010(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaHitAbicnt(trainer, attacker, defender, wazaDataId,
                                        FIGHT_STAT_ACTION_RAISE_ONE, FIGHT_STAT_ATTACK,
                                        FIGHT_TRAINER_AI_CHG_KIND_PRIMARY_EFFECT | FIGHT_TRAINER_AI_CHG_ON_ATTACKER);
}

u8 _fightTrainerAiWazaHitAbicnt(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, FightOutPokemon *defender,
                                u16 wazaDataId, u8 paraId, u8 actType, u16 flags)
{
    AiHitResult hit;
    s8 para = fightSeqCondChgActParaIdToValue(paraId);

    if (para < 0) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
            return 0;
        }
        hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    }
    if (!fightTrainerAiCheckAbiCnt(trainer, attacker, defender, wazaDataId, paraId, actType, flags)) {
        return 0;
    }
    if (fightSeqCondChgActParaIdToValue(paraId) < 0) {
        if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_CLEAR_BODY) == 1) {
            return 0;
        }
        if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WHITE_SMOKE) == 1) {
            return 0;
        }
        if (hit == AI_HIT_RESULT_NO_HIT) {
            return 0;
        } else if (hit == AI_HIT_RESULT_GUARANTEED) {
            return 1;
        }
    }
    return 1;
}

u8 fightTrainerAiWazaHit009(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    if (fightTrainerAiCheckOumu(trainer, attacker) == 0) {
        return 0;
    }
    return 1;
}

u8 fightTrainerAiWazaHit008(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    u16 typeId = fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataId, attacker);
    AiHitResult hit;

    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    if (!fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SLEEP)) {
        return 0;
    }
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(
            trainer, defender, typeId, fightTrainerAiGetWazaIryoku(trainer, wazaDataId)) == JOUTAI_MOVE_RESULT_NO_EFFECT) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit007(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    FightPokemon *pokemonAry[FIGHT_AI_FIGHT_POKEMON_MAX];
    u16 typeId = fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataId, attacker);
    u16 pokemonCount = fightFloorGetFightTrainerFightPokemonPtrAry(NULL, trainer, pokemonAry,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    AiHitResult hit;

    if (fightSeqRegulationZenmetuCheck(wazaDataId) == 1 && pokemonCount <= 1) {
        return 0;
    }
    if (fightTrainerAiCheckSimerike(trainer) == 1) {
        return 0;
    }
    if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(
            trainer, defender, typeId, fightTrainerAiGetWazaIryoku(trainer, wazaDataId)) == JOUTAI_MOVE_RESULT_NO_EFFECT) {
        return 0;
    }
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit006(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit005(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit004(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit003(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit002(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiWazaHit000(trainer, attacker, wazaDataId, defender);
}

u8 fightTrainerAiWazaHit001(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit;
    FIGHT_SIDE *side;

    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        return 0;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SLEEP) == 1) {
        return 0;
    }
    if (fightTrainerAiCheckSawagu(trainer, defender) == 1) {
        return 0;
    }
    if (!fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender)) {
        return 0;
    }
    if (_fightTrainerAiWazaHitCheckTokusei(trainer, defender, JOUTAI_SLEEP) == 0) {
        return 0;
    }
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);
    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    if (fightSideIsJoutaiDataId(side, JOUTAI_SAFEGUARD) == 1) {
        return 0;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHit000(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    AiHitResult hit;
    u16 typeId;

    typeId = fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataId, attacker);
    hit = _fightTrainerAiWazaHitCheck(trainer, attacker, wazaDataId, defender, AI_HIT_CHECK_NORMAL);

    if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(
            trainer, defender, typeId, fightTrainerAiGetWazaIryoku(trainer, wazaDataId)) == JOUTAI_MOVE_RESULT_NO_EFFECT) {
        hit = AI_HIT_RESULT_NO_HIT;
    }
    if (hit == AI_HIT_RESULT_NO_HIT) {
        return 0;
    } else if (hit == AI_HIT_RESULT_GUARANTEED) {
        return 1;
    }
    return 1;
}

u8 fightTrainerAiWazaHitNull(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender)
{
    return 1;
}

u8 _fightTrainerAiWazaHitCheckTokusei(FIGHT_TRAINER *trainer, FightOutPokemon *defender, u16 joutaiDataId)
{
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_IMMUNITY) == 1) {
        if (joutaiDataId == JOUTAI_POISON || joutaiDataId == JOUTAI_BAD_POISON) {
            return 0;
        }
    } else if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_OWN_TEMPO) == 1) {
        if (joutaiDataId == JOUTAI_CONFUSION) {
            return 0;
        }
    } else if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_LIMBER) == 1) {
        if (joutaiDataId == JOUTAI_PARALYSIS) {
            return 0;
        }
    } else if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_INSOMNIA) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_VITAL_SPIRIT) == 1) {
        if (joutaiDataId == JOUTAI_SLEEP) {
            return 0;
        }
    } else if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WATER_VEIL) == 1) {
        if (joutaiDataId == JOUTAI_BURN) {
            return 0;
        }
    } else if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_MAGMA_ARMOR) == 1) {
        if (joutaiDataId == JOUTAI_FREEZE) {
            return 0;
        }
    } else if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_OBLIVIOUS) == 1) {
        if (joutaiDataId == JOUTAI_INFATUATION) {
            return 0;
        }
    }
    return 1;
}

AiHitResult _fightTrainerAiWazaHitCheck(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId,
                                        FightOutPokemon *defender, u32 checkMode)
{
    FightOutPokemon *pokemonAry[FIGHT_OUT_POKEMON_COUNT];
    u16 targetId;
    u16 seqId;
    s32 pokemonCount;
    u16 i;
    u16 attackerIndex;
    u16 defenderIndex;
    u8 attackerFirst;

    targetId = fightTargetGetTragetPtrToRelativeHostSideFightTargetId(attacker, fightFloor_GetFightType(NULL));

    fightTrainerAiGetFightFloorNowTenkouDataId(trainer, NULL, true);
    seqId = wazaDB_GetSeqId(wazaDataId);
    if (defender == NULL) {
        return AI_HIT_RESULT_CAN_HIT;
    }
    pokemonCount = fightFloorGetFightOutPokemonPtrAry(NULL, true, FIGHT_FLOOR_SIDE_FILTER_ALL, NULL, pokemonAry);
    fightFloorSortFightOutPokemonPtrArySub(NULL, pokemonAry, FIGHT_OUT_POKEMON_COUNT, false);
    attackerIndex = 0;
    defenderIndex = 0;
    for (i = 0; i < (u16)pokemonCount; i++) {
        if (pokemonAry[i] == NULL) {
            continue;
        }
        if (attacker == pokemonAry[i]) {
            attackerIndex = i;
        }
        if (defender == pokemonAry[i]) {
            defenderIndex = i;
        }
    }
    attackerFirst = attackerIndex < defenderIndex;
    if (checkMode == AI_HIT_CHECK_MODE_LOCK_ON || checkMode == AI_HIT_CHECK_MODE_SKIP_LOCK_ON) {
        if (checkMode == AI_HIT_CHECK_MODE_LOCK_ON) {
            if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_LOCK_ON) == 1
                && fightOutPokemonGetUserFightTargetIdJoutaiDataId(defender, JOUTAI_LOCK_ON) == targetId) {
                return AI_HIT_RESULT_GUARANTEED;
            }
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiKie(trainer, attacker) == 1 && attackerFirst == 1) {
            return AI_HIT_RESULT_NO_HIT;
        }
        if (fightTrainerAiCheckGuard(trainer, defender, wazaDataId) == 1) {
            return AI_HIT_RESULT_NO_HIT;
        }
        return AI_HIT_RESULT_CAN_HIT;
    }
    if (fightSeqRegulationCheck(wazaDataId, attacker, defender) == 1) {
        return AI_HIT_RESULT_NO_HIT;
    }
    if (fightTrainerAiCheckGuard(trainer, defender, wazaDataId) == 1) {
        return AI_HIT_RESULT_NO_HIT;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_LOCK_ON) == 1) {
        u16 lockOnTargetId = fightOutPokemonGetUserFightTargetIdJoutaiDataId(defender, JOUTAI_LOCK_ON);
        if (lockOnTargetId == targetId) {
            return AI_HIT_RESULT_GUARANTEED;
        }
    }
    if (attackerFirst == 1) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_FLYING) == 1
            && seqId != WAZA_SEQUENCE_ID_TWISTER
            && seqId != WAZA_SEQUENCE_ID_GUST
            && seqId != WAZA_SEQUENCE_ID_THUNDER
            && seqId != WAZA_SEQUENCE_ID_SKY_UPPERCUT) {
            return AI_HIT_RESULT_NO_HIT;
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_DIGGING) == 1
            && seqId != WAZA_SEQUENCE_ID_EARTHQUAKE) {
            return AI_HIT_RESULT_NO_HIT;
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_DIVING) == 1
            && wazaDataId != WAZA_DATA_ID_SURF
            && wazaDataId != WAZA_DATA_ID_WHIRLPOOL) {
            return AI_HIT_RESULT_NO_HIT;
        }
    }
    if (fightSeqIsTenkouHit(wazaDataId) == 1) {
        return AI_HIT_RESULT_GUARANTEED;
    }
    if (fightSeqIsAllwaysHit(wazaDataId) == 1) {
        return AI_HIT_RESULT_GUARANTEED;
    }
    return AI_HIT_RESULT_CAN_HIT;
}

}
