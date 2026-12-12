#include <fightFloor.h>
#include <fightSeq.h>
#include <fightTarget.h>
#include <app/tikei/tikeiBios.h>
#include <fightTrainerAi.h>
#include <fightTrainerDB.h>
#include <hsdRandom.h>
#include <relglobal.h>
#include <fightTrainerStatus.h>
#include <pokemonDB.h>
#include <waza.h>

static const u16 FULL_HP_DIVISOR = 1;
static const u16 HALF_HP_DIVISOR = 2;
static const u16 THIRD_HP_DIVISOR = 3;
static const u16 QUARTER_HP_DIVISOR = 4;
static const f32 HALF_HP_RATIO = 1.0f / HALF_HP_DIVISOR;
static const f32 QUARTER_HP_RATIO = 1.0f / QUARTER_HP_DIVISOR;

static const u8 FIGHT_ABICNT_EVASION_LIMIT = 5;
static const u8 FIGHT_ABICNT_NEUTRAL = 6;
static const u8 FIGHT_ABICNT_MIN = 0;
static const u8 FIGHT_ABICNT_RAISED = FIGHT_ABICNT_NEUTRAL + 1;
static const u8 FIGHT_ABICNT_MODERATE_RISE_MIN = FIGHT_ABICNT_NEUTRAL + 2;
static const u8 FIGHT_ABICNT_LARGE_RISE_MIN = FIGHT_ABICNT_NEUTRAL + 4;
static const u8 FIGHT_ABICNT_MODERATE_DROP_MAX = FIGHT_ABICNT_NEUTRAL - 2;
static const u8 FIGHT_ABICNT_LARGE_DROP_MAX = FIGHT_ABICNT_NEUTRAL - 4;

static const u16 DOUBLE_BATTLE_SIDE_SIZE = 2;
static const u16 FIGHTOUT_TURN_COUNT_EXPIRED = 0;
static const u8 SWITCH_UNAVAILABLE_NO_RESERVE = 1;
static const bool CHECK_WEATHER_SUPPRESSION = true;
static const bool IGNORE_WEATHER_SUPPRESSION = false;

static const s16 SPIKES_ONE_LAYER = 1;
static const s16 SPIKES_TWO_LAYERS = 2;
static const s16 SPIKES_THREE_LAYERS = 3;

enum FightAiSleepForecast {
    FIGHT_AI_NOT_ASLEEP = -1,
    FIGHT_AI_STAYS_ASLEEP,
    FIGHT_AI_WAKES_UP
};

typedef bool (*FightAiStatPredicate)(FIGHT_TRAINER *trainer, FightOutPokemon *pokemon);

s32 _fightTrainerAiWazaValueSubNouryokuKyouka(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender, s32 value, u8 abiCnt,
    u16 statLowId, u16 allyFollowMeId, u16 statHighId, u16 stageId,
    FightAiStatPredicate predicate);
bool _fightTrainerAiWazaValueIsAllyHaveWazaDataId(FIGHT_TRAINER *trainer,
    FightOutPokemon *pokemon, u16 wazaDataId);
u8 _fightTrainerAiWazaValueAbiCntCheck(FIGHT_TRAINER *trainer, FightOutPokemon *pokemon, u8 abiCntMin, u8 abiCntMax);
u8 _fightTrainerAiWazaValueKuroikiriSubAbiCntCheck(FIGHT_TRAINER *trainer, FightOutPokemon **pokemonAry, u16 pokemonNum, u8 abiCntMin, u8 abiCntMax);
s8 _fightTrainerAiWazaValueIsFightOutPokemonNeoki(FIGHT_TRAINER *trainer, FightOutPokemon *pokemon);

s32 fightTrainerAiWazaValueMeromero(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_ATTRACT, defender) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_ATTRACT_ALLY_ATTRACT);
    }
    return value;
}

s32 fightTrainerAiWazaValueDarkPanic(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightTrainerAiGetFightOutPokemonAbiCntAvd(trainer, defender) <= FIGHT_ABICNT_EVASION_LIMIT) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_SHADOW_PANIC_AVOID_DOWN);
    }
    return value;
}

s32 fightTrainerAiWazaValueDarkMist(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FightOutPokemon *allies[8];
    u16 wazaDataIdAry[8];
    u16 allyCount;
    u16 wazaCount;
    u16 i;
    u16 j;
    u8 wazaAvgValue;
    u8 foundWeakWaza;

    value = 0;
    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    wazaAvgValue = fightTrainerAiDB_GetWazaAvgValue(fightTrainer_GetFightTrainerDataId(trainer));
    foundWeakWaza = 0;
    for (i = 0; i < allyCount; i++) {
        wazaCount = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, allies[i], wazaDataIdAry, 0, 1);
        if (wazaCount != 0) {
            for (j = 0; j < wazaCount; j++) {
                if (wazaDB_GetAvg(wazaDataIdAry[j]) < wazaAvgValue) {
                    foundWeakWaza = 1;
                    break;
                }
            }
        }
    }
    if (foundWeakWaza) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_SHADOW_MIST_WEAK_ALLY_MOVE);
    }
    if (fightTrainerAiGetFightOutPokemonAbiCntAvd(trainer, defender) <= FIGHT_ABICNT_EVASION_LIMIT) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SHADOW_MIST_AVOID_DOWN);
    }
    return value;
}

s32 fightTrainerAiWazaValueDarkHalf(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *allies[8];
    FightOutPokemon *enemies[8];
    u16 allyCount;
    u16 enemyCount;
    u16 allyHpTotal;
    u16 enemyHpTotal;
    u16 maxHp;
    u16 nowHp;
    u8 i;
    s32 value;

    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    enemyHpTotal = 0;
    for (i = 0; i < enemyCount; i++) {
        maxHp = fightOutPokemonMaxHpWaruValue(enemies[i], FULL_HP_DIVISOR);
        nowHp = fightOutPokemonNowHpWaruValue(enemies[i], HALF_HP_DIVISOR);
        enemyHpTotal += maxHp * nowHp / FIGHT_AI_RATE_PERCENT;
    }
    allyHpTotal = 0;
    for (i = 0; i < allyCount; i++) {
        maxHp = fightOutPokemonMaxHpWaruValue(allies[i], FULL_HP_DIVISOR);
        nowHp = fightOutPokemonNowHpWaruValue(allies[i], HALF_HP_DIVISOR);
        allyHpTotal += maxHp * nowHp / FIGHT_AI_RATE_PERCENT;
    }
    value = fightTrainerAiAddValue(0, (enemyHpTotal / allyHpTotal - 1)
        * fightTrainerGetStatus(0, AI_ADDSUB_SHADOW_HALF_HP_RATIO,
            FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SHADOW_HALF_BASE);
    if (fightTrainerAiGetFightOutPokemonAbiCntAvd(trainer, defender) <= FIGHT_ABICNT_EVASION_LIMIT) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SHADOW_HALF_AVOID_DOWN);
    }
    return value;
}

s32 fightTrainerAiWazaValueDarkEnd(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    u16 maxHp;
    s32 nowHp;
    s32 value;
    u16 damageToDefender;
    u16 attackerHp;

    maxHp = fightOutPokemonMaxHpWaruValue(defender, FULL_HP_DIVISOR);
    damageToDefender = maxHp
        * fightTrainerAiWazaDoWazaDamageFunc(trainer, attacker, wazaDataId, defender, 1) / FIGHT_AI_RATE_PERCENT;
    maxHp = fightOutPokemonMaxHpWaruValue(attacker, FULL_HP_DIVISOR);
    nowHp = fightOutPokemonNowHpWaruValue(attacker, HALF_HP_DIVISOR);
    attackerHp = maxHp * nowHp / FIGHT_AI_RATE_PERCENT;
    value = fightTrainerAiAddValue(0,
        (damageToDefender / attackerHp - 1)
        * fightTrainerGetStatus(0, AI_ADDSUB_SHADOW_END_HP_RATIO,
            FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    if (fightTrainerAiGetFightOutPokemonAbiCntAvd(trainer, defender) <= FIGHT_ABICNT_EVASION_LIMIT) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SHADOW_END_AVOID_DOWN);
    }
    return value;
}

s32 fightTrainerAiWazaValueDarkRemove(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FIGHT_SIDE *side;

    value = 0;
    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    if (fightSideIsJoutaiDataId(side, JOUTAI_LIGHT_SCREEN) == 1
        || fightSideIsJoutaiDataId(side, JOUTAI_REFLECT) == 1
        || fightSideIsJoutaiDataId(side, JOUTAI_SAFEGUARD) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_SHED_SCREEN_UP);
    }
    return value;
}

s32 fightTrainerAiWazaValueDarkHold(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *enemies[8];
    s32 value = 0;
    u8 irekae;
    u8 i;
    u16 enemyCount;

    irekae = fightTrainerAiCheckFightFloorCheckFightActionFightOutPokemonIrekaeSelect(
        trainer, 0, defender, 0);
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_POISON) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SHADOW_HOLD_POISON);
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_BAD_POISON) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SHADOW_HOLD_BAD_POISON);
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_BURN) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SHADOW_HOLD_BURN);
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_PARALYSIS) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SHADOW_HOLD_PARALYSIS);
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_CONFUSION) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SHADOW_HOLD_CONFUSION);
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_INFATUATION) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SHADOW_HOLD_INFATUATION);
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_CURSE) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SHADOW_HOLD_CURSE);
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_PERISH_SONG) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SHADOW_HOLD_PERISH_SONG);
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_LEECH_SEED) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SHADOW_HOLD_LEECH_SEED);
        }
    }
    if (fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, 1) == FIGHT_WEATHER_SHADOW_SKY) {
        for (i = 0; i < enemyCount; i++) {
            if (!pokemonIsDarkPokemon(fightOutPokemonGetPokemonPtr(enemies[i]))) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
                    AI_ADDSUB_SHADOW_HOLD_NON_DARK_ENEMY);
            }
        }
    }
    if (irekae) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_SHADOW_HOLD_SWITCH_ELIGIBLE);
    }
    return value;
}

s32 fightTrainerAiWazaValueDarkWeather(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightPokemon *party[FIGHT_AI_FIGHT_POKEMON_MAX];
    s32 value;
    u8 tenkou;
    u16 count;
    u16 i;

    value = 0;
    tenkou = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, 0);
    count = fightFloorGetFightTrainerFightPokemonPtrAry(0, trainer, party,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    if (tenkou != FIGHT_WEATHER_SHADOW_SKY) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_DARK_WEATHER_NOT_ACTIVE);
    }
    for (i = 0; i < count; i++) {
        if (pokemonIsDarkPokemon(fightPokemonGetPokemonPtr(party[i])) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
                AI_ADDSUB_DARK_WEATHER_DARK_ALLY);
            break;
        }
    }
    for (i = 0; i < count; i++) {
        if (fightTrainerAiGetFightPokemonPokemonDataId(trainer, party[i]) == POKEMON_DATA_ID_CASTFORM) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
                AI_ADDSUB_DARK_WEATHER_CASTFORM);
            break;
        }
    }
    if (tenkou == FIGHT_WEATHER_SHADOW_SKY) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_DARK_WEATHER_ALREADY_ACTIVE);
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_DARK_SKY, 0) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_DARK_WEATHER_ALLY_DARK_SKY);
    }
    return value;
}

s32 fightTrainerAiWazaValueHuuin(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *enemies[8];
    s32 value;
    u16 enemyCount;
    s32 i;

    value = 0;
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    if (fightOutPokemon_GetFightoutTurnCount(attacker) != 0) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_IMPRISON_SELF_ACTED);
    }
    for (i = 0; i < enemyCount; i++) {
        if (fightOutPokemon_GetFightoutTurnCount(enemies[i]) != 0) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
                AI_ADDSUB_IMPRISON_ENEMY_ACTED);
        }
        break;
    }
    return value;
}

s32 fightTrainerAiWazaValueMahi(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u8 i;

    value = 0;
    for (i = 0; i < 18; i++) {
        if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
                FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, joutaiIzyouWazaTbl[i], defender) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
                AI_ADDSUB_ALLY_STATUS_MOVE_PLANNED);
            break;
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueKonran(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u8 i;

    value = 0;
    for (i = 0; i < 5; i++) {
        if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
                FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, konranWazaTbl[i], defender) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
                AI_ADDSUB_ALLY_STATUS_MOVE_PLANNED);
            break;
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueYumekui(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    u16 maxHp;
    s32 damage;
    s32 hpRate;
    s32 value;

    fightTrainerAiGetFightOutPokemonNowHp(trainer, attacker);
    maxHp = fightTrainerAiGetFightOutPokemonMaxHp(trainer, attacker);
    damage = fightTrainerAiWazaDoWazaDamageFunc(trainer, attacker, wazaDataId, defender, 1);
    hpRate = damage / 2 * FIGHT_AI_RATE_PERCENT / maxHp;
    if (hpRate > FIGHT_AI_RATE_PERCENT) {
        hpRate = FIGHT_AI_RATE_PERCENT;
    }
    value = fightTrainerAiAddValue(0,
        hpRate / fightTrainerGetStatus(0, AI_ADDSUB_DREAM_EATER_HP_DIVISOR,
                                       FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_DREAM_EATER_ALLY_HELPING_HAND);
    }
    return value;
}

s32 fightTrainerAiWazaValueKawarawari(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FIGHT_SIDE *side;

    value = 0;
    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    if (fightSideIsJoutaiDataId(side, JOUTAI_LIGHT_SCREEN) == 1
        || fightSideIsJoutaiDataId(side, JOUTAI_REFLECT) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_BRICK_BREAK_SCREEN_UP);
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_BRICK_BREAK_ALLY_HELPING_HAND);
    }
    return value;
}

s32 fightTrainerAiWazaValueTeiryouDameeji(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightTrainerAiGetFightOutPokemonPokemonDataId(trainer, defender) == POKEMON_DATA_ID_SHUCKLE) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_FIXED_DAMAGE_SHUCKLE);
    }
    return value;
}

s32 fightTrainerAiWazaValueHikarinokabe(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 speAtk;
    u16 phyAtk;
    u16 lastUseWazaDataId;

    value = 0;
    speAtk = fightTrainerAiGetFightOutPokemonSpeAtk(trainer, defender);
    phyAtk = fightTrainerAiGetFightOutPokemonPhyAtk(trainer, defender);
    lastUseWazaDataId = fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, defender);
    if (fightTrainerAiWazaDoWazaHitFunc(trainer, attacker, wazaDataId, defender) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_LIGHT_SCREEN_HIT);
    }
    if (phyAtk < speAtk) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_LIGHT_SCREEN_SPECIAL_TARGET);
    }
    if (lastUseWazaDataId == WAZA_DATA_ID_BRICK_BREAK) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_LIGHT_SCREEN_TARGET_BRICK_BREAK);
    }
    return value;
}

s32 fightTrainerAiWazaValueRihurekutaa(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 speAtk;
    u16 phyAtk;
    u16 lastUseWazaDataId;

    value = 0;
    speAtk = fightTrainerAiGetFightOutPokemonSpeAtk(trainer, defender);
    phyAtk = fightTrainerAiGetFightOutPokemonPhyAtk(trainer, defender);
    lastUseWazaDataId = fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, defender);
    if (fightTrainerAiWazaDoWazaHitFunc(trainer, attacker, wazaDataId, defender) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_REFLECT_HIT);
    }
    if (phyAtk > speAtk) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_REFLECT_PHYSICAL_TARGET);
    }
    if (lastUseWazaDataId == WAZA_DATA_ID_BRICK_BREAK) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_REFLECT_TARGET_BRICK_BREAK);
    }
    return value;
}

s32 fightTrainerAiWazaValueOnibi(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *enemies[8];
    s32 value = 0;
    u16 speAtk;
    u16 phyAtk;
    u16 lastUseWazaDataId;
    u16 enemyCount;
    u16 j;
    u16 i;
    u16 species;

    speAtk = fightTrainerAiGetFightOutPokemonSpeAtk(trainer, defender);
    phyAtk = fightTrainerAiGetFightOutPokemonPhyAtk(trainer, defender);
    lastUseWazaDataId = fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, defender);
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    for (i = 0; i < enemyCount; i++) {
        species = fightTrainerAiGetFightOutPokemonPokemonDataId(trainer, enemies[i]);
        if (species == POKEMON_DATA_ID_WOBBUFFET
            || species == POKEMON_DATA_ID_WYNAUT
            || species == POKEMON_DATA_ID_SHEDINJA
            || species == POKEMON_DATA_ID_SHUCKLE) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
                AI_ADDSUB_BURN_STALL_TARGET);
            break;
        }
    }
    if (phyAtk > speAtk) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_BURN_PHYSICAL_TARGET);
    }
    if (lastUseWazaDataId == WAZA_DATA_ID_REFRESH) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_BURN_TARGET_REFRESH);
    }
    for (j = 0; j < 18; j++) {
        if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
                FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, joutaiIzyouWazaTbl[j], defender) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
                AI_ADDSUB_BURN_ALLY_STATUS_MOVE);
            break;
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueDoku(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *enemies[8];
    s32 value = 0;
    u16 lastUseWazaDataId;
    u16 enemyCount;
    u16 j;
    u16 i;
    u16 species;

    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    lastUseWazaDataId = fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, defender);
    for (i = 0; i < enemyCount; i++) {
        species = fightTrainerAiGetFightOutPokemonPokemonDataId(trainer, enemies[i]);
        if (species == POKEMON_DATA_ID_WOBBUFFET
            || species == POKEMON_DATA_ID_WYNAUT
            || species == POKEMON_DATA_ID_SHEDINJA
            || species == POKEMON_DATA_ID_SHUCKLE) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
                AI_ADDSUB_POISON_STALL_TARGET);
            break;
        }
    }
    if (lastUseWazaDataId == WAZA_DATA_ID_REFRESH) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_POISON_TARGET_REFRESH);
    }
    for (j = 0; j < 18; j++) {
        if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
                FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, joutaiIzyouWazaTbl[j], defender) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
                AI_ADDSUB_ALLY_STATUS_MOVE_PLANNED);
            break;
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueBatontatti(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightTrainerAiIsFightOutPokemonAllAbiCntTakai(trainer, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_BATON_PASS_ALL_STATS_HIGH);
    }
    return value;
}

s32 fightTrainerAiWazaValueHaradaiko(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = _fightTrainerAiWazaValueSubNouryokuKyouka(trainer, attacker, wazaDataId, defender,
        0, 0, AI_ADDSUB_BELLY_DRUM_STAT_ATTACK_LOW, AI_ADDSUB_BELLY_DRUM_ALLY_FOLLOW_ME,
        AI_ADDSUB_BELLY_DRUM_STAT_ATTACK_HIGH, AI_ADDSUB_NONE, fightTrainerAiIsFightOutPokemonPhyAtkCntTakai);
    if (fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, 0.5f, FIGHT_AI_HP_COMPARISON_AT_MOST) == true) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_BELLY_DRUM_LOW_HP);
    }
    return value;
}

s32 fightTrainerAiWazaValueMarukunaru(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    u16 wazaDataIdAry[8];
    u16 wazaCount;
    u16 i;
    s32 value;

    wazaCount = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, attacker, wazaDataIdAry, 0, 1);
    value = _fightTrainerAiWazaValueSubNouryokuKyouka(trainer, attacker, wazaDataId, defender,
        0, fightTrainerAiGetFightOutPokemonAbiCntPhyDef(trainer, attacker),
        AI_ADDSUB_DEFENSE_CURL_STAT_DEFENSE_LOW, AI_ADDSUB_NONE,
        AI_ADDSUB_DEFENSE_CURL_STAT_DEFENSE_HIGH, AI_ADDSUB_DEFENSE_CURL_STAGE, fightTrainerAiIsFightOutPokemonPhyDefCntTakai);
    for (i = 0; i < wazaCount; i++) {
        if (wazaDataIdAry[i] == WAZA_DATA_ID_ROLLOUT
            || wazaDataIdAry[i] == WAZA_DATA_ID_ICE_BALL) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
                AI_ADDSUB_DEFENSE_CURL_ROLLOUT_SYNERGY);
            break;
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueMeisou(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = _fightTrainerAiWazaValueSubNouryokuKyouka(trainer, attacker, wazaDataId, defender,
        0, fightTrainerAiGetFightOutPokemonAbiCntSpeDef(trainer, attacker),
        AI_ADDSUB_CALM_MIND_STAT_LOW, AI_ADDSUB_CALM_MIND_ALLY_FOLLOW_ME,
        AI_ADDSUB_CALM_MIND_STAT_HIGH, AI_ADDSUB_CALM_MIND_STAGE, fightTrainerAiIsFightOutPokemonSpeAtkCntTakai);
    return _fightTrainerAiWazaValueSubNouryokuKyouka(trainer, attacker, wazaDataId, defender,
        value, fightTrainerAiGetFightOutPokemonAbiCntSpeDef(trainer, attacker),
        AI_ADDSUB_CALM_MIND_STAT_LOW, AI_ADDSUB_NONE, AI_ADDSUB_CALM_MIND_STAT_HIGH, AI_ADDSUB_NONE,
        fightTrainerAiIsFightOutPokemonSpeDefCntTakai);
}

s32 fightTrainerAiWazaValueRyuunomai(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = _fightTrainerAiWazaValueSubNouryokuKyouka(trainer, attacker, wazaDataId, defender,
        0, fightTrainerAiGetFightOutPokemonAbiCntSubayasa(trainer, attacker),
        AI_ADDSUB_DRAGON_DANCE_STAT_LOW, AI_ADDSUB_DRAGON_DANCE_ALLY_FOLLOW_ME,
        AI_ADDSUB_DRAGON_DANCE_STAT_HIGH, AI_ADDSUB_DRAGON_DANCE_STAGE, fightTrainerAiIsFightOutPokemonPhyAtkCntTakai);
    return _fightTrainerAiWazaValueSubNouryokuKyouka(trainer, attacker, wazaDataId, defender,
        value, fightTrainerAiGetFightOutPokemonAbiCntSubayasa(trainer, attacker),
        AI_ADDSUB_DRAGON_DANCE_STAT_LOW, AI_ADDSUB_NONE, AI_ADDSUB_DRAGON_DANCE_STAT_HIGH, AI_ADDSUB_NONE,
        fightTrainerAiIsFightOutPokemonNimblenessCntTakai);
}

s32 fightTrainerAiWazaValueBirudoAppu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = _fightTrainerAiWazaValueSubNouryokuKyouka(trainer, attacker, wazaDataId, defender,
        0, fightTrainerAiGetFightOutPokemonAbiCntPhyAtk(trainer, attacker),
        AI_ADDSUB_BULK_UP_STAT_LOW, AI_ADDSUB_BULK_UP_ALLY_FOLLOW_ME,
        AI_ADDSUB_BULK_UP_STAT_HIGH, AI_ADDSUB_BULK_UP_STAGE, fightTrainerAiIsFightOutPokemonPhyAtkCntTakai);
    return _fightTrainerAiWazaValueSubNouryokuKyouka(trainer, attacker, wazaDataId, defender,
        value, fightTrainerAiGetFightOutPokemonAbiCntPhyAtk(trainer, attacker),
        AI_ADDSUB_BULK_UP_STAT_LOW, AI_ADDSUB_NONE, AI_ADDSUB_BULK_UP_STAT_HIGH, AI_ADDSUB_NONE,
        fightTrainerAiIsFightOutPokemonPhyDefCntTakai);
}

s32 fightTrainerAiWazaValueKosumopawaa(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = _fightTrainerAiWazaValueSubNouryokuKyouka(trainer, attacker, wazaDataId, defender,
        0, fightTrainerAiGetFightOutPokemonAbiCntSpeDef(trainer, attacker),
        AI_ADDSUB_COSMIC_POWER_STAT_LOW, AI_ADDSUB_COSMIC_POWER_ALLY_FOLLOW_ME,
        AI_ADDSUB_COSMIC_POWER_STAT_HIGH, AI_ADDSUB_COSMIC_POWER_STAGE, fightTrainerAiIsFightOutPokemonPhyDefCntTakai);
    return _fightTrainerAiWazaValueSubNouryokuKyouka(trainer, attacker, wazaDataId, defender,
        value, fightTrainerAiGetFightOutPokemonAbiCntSpeDef(trainer, attacker),
        AI_ADDSUB_COSMIC_POWER_STAT_LOW, AI_ADDSUB_NONE, AI_ADDSUB_COSMIC_POWER_STAT_HIGH, AI_ADDSUB_NONE,
        fightTrainerAiIsFightOutPokemonSpeDefCntTakai);
}

s32 fightTrainerAiWazaValueKaihirituAppu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaValueSubNouryokuKyouka(trainer, attacker, wazaDataId, defender,
        0, fightTrainerAiGetFightOutPokemonAbiCntAvd(trainer, attacker),
        AI_ADDSUB_EVASION_UP_STAT_EVASION_LOW, AI_ADDSUB_EVASION_UP_ALLY_FOLLOW_ME,
        AI_ADDSUB_EVASION_UP_STAT_EVASION_HIGH, AI_ADDSUB_EVASION_UP_STAGE,
        fightTrainerAiIsFightOutPokemonAvoidCntTakai);
}

s32 fightTrainerAiWazaValueDowasure(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaValueSubNouryokuKyouka(trainer, attacker, wazaDataId, defender,
        0, fightTrainerAiGetFightOutPokemonAbiCntSpeDef(trainer, attacker),
        AI_ADDSUB_SP_DEF_UP_STAT_SP_DEF_LOW, AI_ADDSUB_SP_DEF_UP_ALLY_FOLLOW_ME,
        AI_ADDSUB_SP_DEF_UP_STAT_SP_DEF_HIGH, AI_ADDSUB_SP_DEF_UP_STAGE, fightTrainerAiIsFightOutPokemonSpeDefCntTakai);
}

s32 fightTrainerAiWazaValueTokukouAppu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaValueSubNouryokuKyouka(trainer, attacker, wazaDataId, defender,
        0, fightTrainerAiGetFightOutPokemonAbiCntSpeAtk(trainer, attacker),
        AI_ADDSUB_SP_ATK_UP_STAT_SP_ATK_LOW, AI_ADDSUB_SP_ATK_UP_ALLY_FOLLOW_ME,
        AI_ADDSUB_SP_ATK_UP_STAT_SP_ATK_HIGH, AI_ADDSUB_SP_ATK_UP_STAGE, fightTrainerAiIsFightOutPokemonSpeAtkCntTakai);
}

s32 fightTrainerAiWazaValueKousokuidou(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaValueSubNouryokuKyouka(trainer, attacker, wazaDataId, defender,
        0, fightTrainerAiGetFightOutPokemonAbiCntSubayasa(trainer, attacker),
        AI_ADDSUB_SPEED_UP_STAT_SPEED_LOW, AI_ADDSUB_SPEED_UP_ALLY_FOLLOW_ME,
        AI_ADDSUB_SPEED_UP_STAT_SPEED_HIGH, AI_ADDSUB_SPEED_UP_STAGE, fightTrainerAiIsFightOutPokemonNimblenessCntTakai);
}

s32 fightTrainerAiWazaValueBougyoAppu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaValueSubNouryokuKyouka(trainer, attacker, wazaDataId, defender,
        0, fightTrainerAiGetFightOutPokemonAbiCntPhyDef(trainer, attacker),
        AI_ADDSUB_DEFENSE_UP_STAT_DEFENSE_LOW, AI_ADDSUB_DEFENSE_UP_ALLY_FOLLOW_ME,
        AI_ADDSUB_DEFENSE_UP_STAT_DEFENSE_HIGH, AI_ADDSUB_DEFENSE_UP_STAGE, fightTrainerAiIsFightOutPokemonPhyDefCntTakai);
}

s32 fightTrainerAiWazaValueKougekiAppu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    return _fightTrainerAiWazaValueSubNouryokuKyouka(trainer, attacker, wazaDataId, defender,
        0, fightTrainerAiGetFightOutPokemonAbiCntPhyAtk(trainer, attacker),
        AI_ADDSUB_ATTACK_UP_STAT_ATTACK_LOW, AI_ADDSUB_ATTACK_UP_ALLY_FOLLOW_ME,
        AI_ADDSUB_ATTACK_UP_STAT_ATTACK_HIGH, AI_ADDSUB_ATTACK_UP_STAGE, fightTrainerAiIsFightOutPokemonPhyAtkCntTakai);
}

s32 _fightTrainerAiWazaValueSubNouryokuKyouka(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender, s32 value, u8 abiCnt,
    u16 statLowId, u16 allyFollowMeId, u16 statHighId, u16 stageId,
    FightAiStatPredicate predicate)
{
    s32 stageBonus;

    if (statLowId != AI_ADDSUB_NONE && !predicate(trainer, attacker)) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, statLowId);
    }
    if (allyFollowMeId != AI_ADDSUB_NONE
        && _fightTrainerAiWazaValueIsAllyHaveWazaDataId(trainer, attacker, WAZA_DATA_ID_FOLLOW_ME) == true) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, allyFollowMeId);
    }
    if (statHighId != AI_ADDSUB_NONE && predicate(trainer, attacker) == true) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, statHighId);
    }
    if (stageId != AI_ADDSUB_NONE) {
        stageBonus = abiCnt - FIGHT_ABICNT_NEUTRAL;
        if (stageBonus < 0) {
            stageBonus = 0;
        }
        value = fightTrainerAiAddValue(value,
            stageBonus * fightTrainerAiValueAddsubDB_GetValue(stageId));
    }
    return value;
}

bool _fightTrainerAiWazaValueIsAllyHaveWazaDataId(FIGHT_TRAINER *trainer,
    FightOutPokemon *pokemon, u16 wazaDataId)
{
    FightOutPokemon *allies[8];
    u16 wazaDataIdAry[8];
    u16 allyCount;
    u16 i;
    u16 wazaCount;
    u16 j;

    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    for (i = 0; i < allyCount; i++) {
        if (pokemon == allies[i]) {
            continue;
        }
        wazaCount = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, allies[i],
            wazaDataIdAry, 0, 1);
        if (wazaCount != 0) {
            for (j = 0; j < wazaCount; j++) {
                if (wazaDataIdAry[j] == wazaDataId) {
                    return true;
                }
            }
        }
    }
    return false;
}

s32 fightTrainerAiWazaValuetorikku(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 soubiDataId;

    value = 0;
    soubiDataId = fightTrainerAiGetFightOutPokemonSoubiItemSoubiDataId(trainer, attacker);
    if (soubiDataId == ITEM_SOUBI_DATA_CHOICE_BAND || soubiDataId == ITEM_SOUBI_DATA_NIMBLENESS_HALF) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_TORIKKU_1);
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_STICKY_HOLD) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TORIKKU_2);
    }
    return value;
}

s32 fightTrainerAiWazaValueSukirusuwappu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, attacker, TOKUSEI_DATA_ID_TRUANT) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, attacker, TOKUSEI_DATA_ID_COLOR_CHANGE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_SUKIRUSUWAPPU_1);
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_TRUANT) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_COLOR_CHANGE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SUKIRUSUWAPPU_2);
    }
    return value;
}

s32 fightTrainerAiWazaValueMamoru(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FightOutPokemon *allies[FIGHT_OUT_POKEMON_COUNT];
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    u16 allyCount;
    u16 wazaCount;
    u16 lastUseWazaDataId;
    u16 i;
    u16 j;
    u8 allyJisin;
    u8 allyJibaku;
    u8 plannedJisin;
    u8 plannedJibaku;
    FightTrainerAiWazaValueFunc wazaValueFunc;

    value = 0;
    allyJisin = 0;
    allyJibaku = 0;
    plannedJisin = 0;
    plannedJibaku = 0;
    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    lastUseWazaDataId = fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, attacker);
    fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, defender);
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        wazaCount = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, allies[i],
            wazaDataIdAry, 0, FIGHT_AI_WAZA_CHECK_USABILITY);
        if (wazaCount != 0) {
            for (j = 0; j < wazaCount; j++) {
                wazaValueFunc = wazaDB_GetFightTrainerAiWazaValueFuncPtr(wazaDataIdAry[j]);
                if (wazaValueFunc == 0) {
                    wazaValueFunc = fightTrainerAiWazaValueNull;
                }
                if (wazaValueFunc == fightTrainerAiWazaValueJisin) {
                    allyJisin = 1;
                }
                if (wazaValueFunc == fightTrainerAiWazaValueJibaku) {
                    allyJibaku = 1;
                }
            }
        }
    }
    for (j = 0; j < *waza_data_number; j++) {
        wazaValueFunc = wazaDB_GetFightTrainerAiWazaValueFuncPtr(j);
        if (wazaValueFunc == 0) {
            wazaValueFunc = fightTrainerAiWazaValueNull;
        }
        if (wazaValueFunc == fightTrainerAiWazaValueJisin
            || wazaValueFunc == fightTrainerAiWazaValueJibaku) {
            if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
                    FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, j, 0) == 1) {
                if (wazaValueFunc == fightTrainerAiWazaValueJisin) {
                    plannedJisin = 1;
                }
                if (wazaValueFunc == fightTrainerAiWazaValueJibaku) {
                    plannedJibaku = 1;
                }
            }
        }
    }
    if (allyJisin == 1 || allyJibaku == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_MAMORU_1);
    }
    if (plannedJisin == 1 || plannedJibaku == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_MAMORU_2);
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, attacker, TOKUSEI_DATA_ID_SPEED_BOOST) == 1
        && fightTrainerAiIsWazaTypeId(trainer, lastUseWazaDataId, WAZA_TYPE_ID_KYOUKA) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_MAMORU_3);
    }
    if (lastUseWazaDataId == WAZA_DATA_ID_PROTECT || lastUseWazaDataId == WAZA_DATA_ID_DETECT) {
        if (fightOutPokemon_GetSuccessCnt(attacker) != 0) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_MAMORU_4);
        }
    }
    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, attacker, ZOKUSEI_DATA_ID_GHOST) == 1) {
        if (allyJibaku == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_MAMORU_5);
        }
        if (plannedJibaku == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_MAMORU_6);
        }
    }
    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, attacker, ZOKUSEI_DATA_ID_FLYING) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, attacker, TOKUSEI_DATA_ID_LEVITATE) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, attacker, TOKUSEI_DATA_ID_WONDER_GUARD) == 1) {
        if (allyJisin == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_MAMORU_7);
        }
        if (plannedJisin == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_MAMORU_8);
        }
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        const u16 allyMoveCount = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, allies[i],
            wazaDataIdAry, 0, FIGHT_AI_WAZA_CHECK_USABILITY);
        if (allyMoveCount == 0) {
            continue;
        }

        u16 moveIndex;
        for (moveIndex = 0; moveIndex < allyMoveCount; moveIndex++) {
            if (wazaDataIdAry[moveIndex] != WAZA_DATA_ID_FOLLOW_ME) {
                continue;
            }
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_MAMORU_ALLY_CAN_FOLLOW_ME);
            break;
        }
        const bool foundFollowMe = moveIndex < allyMoveCount;
        if (foundFollowMe) {
            break;
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueTakuwaeru(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    const s16 STOCKPILE_ONCE = 1;
    const s16 STOCKPILE_TWICE = 2;
    s32 value;
    s16 count;

    value = 0;
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_STOCKPILE) == 1) {
        count = fightOutPokemonGetCountAsJoutaiDataId(attacker, JOUTAI_STOCKPILE);
    } else {
        count = 0;
    }
    if (count == 0) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_TAKUWAERU_1);
    } else if (count == STOCKPILE_ONCE) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_TAKUWAERU_2);
    } else if (count == STOCKPILE_TWICE) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_TAKUWAERU_3);
    }
    return value;
}

s32 fightTrainerAiWazaValueJyuuden(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    s32 value;
    u16 wazaCount;
    u16 i;

    value = 0;
    wazaCount = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, attacker,
        wazaDataIdAry, 0, FIGHT_AI_WAZA_CHECK_USABILITY);
    for (i = 0; i < wazaCount; i++) {
        if (wazaDataIdAry[i] == WAZA_DATA_ID_CHARGE) {
            continue;
        }
        if (fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataIdAry[i], attacker) == ZOKUSEI_DATA_ID_ELECTRIC) {
            value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_JYUUDEN_1);
            break;
        }
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_CHARGE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JYUUDEN_2);
    }
    return value;
}

s32 fightTrainerAiWazaValueNemuriKoudou(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_SLEEP) == 1) {
        if (_fightTrainerAiWazaValueIsFightOutPokemonNeoki(trainer, attacker) == FIGHT_AI_STAYS_ASLEEP) {
            value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_NEMURI_KOUDOU_1);
        }
        if (_fightTrainerAiWazaValueIsFightOutPokemonNeoki(trainer, attacker) == FIGHT_AI_WAKES_UP) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NEMURI_KOUDOU_2);
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueMigawari(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    static const f32 MIGAWARI_HP_THRESHOLD = 0.8f;
    static const u16 FLAIL_HP_THRESHOLD_PERCENT = 20;

    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    u16 maxHp;
    u16 nowHp;
    u16 quarterMaxHp;
    u16 soubiDataId;
    u16 wazaCount;
    s32 value;
    u8 k;
    u8 j;
    u8 i;

    value = 0;
    maxHp = fightOutPokemonMaxHpWaruValue(attacker, FULL_HP_DIVISOR);
    nowHp = fightOutPokemonNowHpWaruValue(attacker, FULL_HP_DIVISOR);
    quarterMaxHp = fightOutPokemonMaxHpWaruValue(attacker, QUARTER_HP_DIVISOR);
    soubiDataId = fightTrainerAiGetFightOutPokemonSoubiItemSoubiDataId(trainer, attacker);
    wazaCount = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, attacker,
        wazaDataIdAry, 0, FIGHT_AI_WAZA_CHECK_USABILITY);
    if (fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, MIGAWARI_HP_THRESHOLD, FIGHT_AI_HP_COMPARISON_AT_LEAST) == true) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_MIGAWARI_HIGH_HP);
    }
    for (i = 0; i < PINCH_POWER_TOKUSEI_COUNT; i++) {
        if (fightAi_GetTokuseiHaveFlag(trainer, attacker, pinchPowerTokuseiDataIdTbl[i])
            == FIGHT_AI_TOKUSEI_POSSIBLE) {
            if (nowHp - quarterMaxHp <= fightOutPokemonMaxHpWaruValue(attacker, THIRD_HP_DIVISOR)) {
                if (nowHp - quarterMaxHp > 0) {
                    value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_MIGAWARI_POST_COST_PINCH_ABILITY);
                }
            }
            break;
        }
    }
    if (nowHp - quarterMaxHp <= maxHp * FLAIL_HP_THRESHOLD_PERCENT / FIGHT_AI_RATE_PERCENT) {
        if (nowHp - quarterMaxHp > 0) {
            for (j = 0; j < wazaCount; j++) {
                if (wazaDataIdAry[j] == WAZA_DATA_ID_FLAIL || wazaDataIdAry[j] == WAZA_DATA_ID_REVERSAL) {
                    value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_MIGAWARI_POST_COST_FLAIL_OR_REVERSAL);
                }
            }
        }
    }
    if (nowHp - quarterMaxHp <= fightOutPokemonMaxHpWaruValue(attacker, QUARTER_HP_DIVISOR)) {
        if (nowHp - quarterMaxHp > 0) {
            for (k = 0; k < PINCH_BERRY_SOUBI_COUNT; k++) {
                if (pinchBerrySoubiDataIdTbl[k] == soubiDataId) {
                    value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_MIGAWARI_POST_COST_PINCH_BERRY);
                    break;
                }
            }
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueSawagu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *allies[FIGHT_OUT_POKEMON_COUNT];
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    u16 allyCount;
    u16 i;
    s32 value;

    value = 0;
    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        if (_fightTrainerAiWazaValueIsFightOutPokemonNeoki(trainer, allies[i]) == FIGHT_AI_STAYS_ASLEEP) {
            value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_SAWAGU_1);
            break;
        }
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        const u16 wazaCount = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, allies[i],
            wazaDataIdAry, 0, FIGHT_AI_WAZA_CHECK_USABILITY);
        if (wazaCount == 0) {
            continue;
        }

        u16 moveIndex;
        for (moveIndex = 0; moveIndex < wazaCount; moveIndex++) {
            if (wazaDataIdAry[moveIndex] != WAZA_DATA_ID_REST) {
                continue;
            }
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SAWAGU_ALLY_CAN_REST);
            break;
        }
        const bool foundRest = moveIndex < wazaCount;
        if (foundRest) {
            break;
        }
    }
    if (_fightTrainerAiWazaValueIsFightOutPokemonNeoki(trainer, defender) == FIGHT_AI_STAYS_ASLEEP) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SAWAGU_3);
    }
    return value;
}

s32 fightTrainerAiWazaValueOomugaesi(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    u16 oumuWazaDataId;

    oumuWazaDataId = fightTrainerAiCheckOumu(trainer, attacker);
    if (oumuWazaDataId != wazaDataId && oumuWazaDataId != WAZA_DATA_ID_NONE) {
        return fightTrainerAiWazaDoWazaValueFunc(trainer, attacker, oumuWazaDataId, defender);
    }
    return 0;
}

s32 fightTrainerAiWazaValueRandamuSentaku(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 randomMax;

    randomMax = fightTrainerGetStatus(0, AI_ADDSUB_RANDOM_SELECT_MOOD, FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0);
    return fightTrainerAiAddValue(0, (u16)HSD_Rand() % (randomMax + 1));
}

s32 fightTrainerAiWazaValueHurahuradansu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *allies[FIGHT_OUT_POKEMON_COUNT];
    u16 allyCount;
    u16 soubiDataId;
    u16 i;
    s32 value;

    value = 0;
    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    if (fightFloor_GetFightTypeFightoutPokemonNum(0) >= DOUBLE_BATTLE_SIDE_SIZE) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_HURAHURADANSU_1);
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        soubiDataId = fightTrainerAiGetFightOutPokemonSoubiItemSoubiDataId(trainer, allies[i]);
        if (soubiDataId == ITEM_SOUBI_DATA_CONFUSION || soubiDataId == ITEM_SOUBI_DATA_ALL_STATUS) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HURAHURADANSU_2);
            break;
        }
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, allies[i], TOKUSEI_DATA_ID_OWN_TEMPO) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HURAHURADANSU_3);
            break;
        }
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HURAHURADANSU_4);
        break;
    }
    return value;
}

s32 fightTrainerAiWazaValueMakibisi(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FIGHT_SIDE *side;
    s16 count;

    value = 0;
    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    if (fightSideIsJoutaiDataId(side, JOUTAI_SPIKES) == 1) {
        count = fightSideGetCountAsJoutaiDataId(side, JOUTAI_SPIKES);
    } else {
        count = 0;
    }
    if (count == 0) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_MAKIBISI_1);
    } else if (count == SPIKES_ONE_LAYER) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_MAKIBISI_2);
    } else if (count == SPIKES_TWO_LAYERS) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_MAKIBISI_3);
    }
    return value;
}

s32 fightTrainerAiWazaValueRisaikuru(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightTrainerAiGetFightOutPokemonUsedItemDataId(trainer, attacker) != ITEM_NONE) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_RISAIKURU);
    }
    return value;
}

s32 fightTrainerAiWazaValueSiroikiri(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 lastUseWazaDataId;
    FightTrainerAiWazaValueFunc wazaValueFunc;

    value = 0;
    lastUseWazaDataId = fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, defender);
    if (lastUseWazaDataId != WAZA_DATA_ID_NONE
        && lastUseWazaDataId != WAZA_DATA_ID_INVALID
        && lastUseWazaDataId != WAZA_DATA_ID_SHADOW_SPECIAL
        && lastUseWazaDataId != WAZA_DATA_ID_NORMAL_END) {
        wazaValueFunc = wazaDB_GetFightTrainerAiWazaValueFuncPtr(lastUseWazaDataId);
        if (wazaValueFunc == 0) {
            wazaValueFunc = fightTrainerAiWazaValueNull;
        }
        if (wazaValueFunc == fightTrainerAiWazaValueSubayasaDaun
            || wazaValueFunc == fightTrainerAiWazaValueKougekiDaun
            || wazaValueFunc == fightTrainerAiWazaValueBougyoDaun
            || wazaValueFunc == fightTrainerAiWazaValueTokubouDaun
            || wazaValueFunc == fightTrainerAiWazaValueMeityuuDaun
            || wazaValueFunc == fightTrainerAiWazaValueKaihiDaun
            || wazaValueFunc == fightTrainerAiWazaValueKusuguruDaun) {
            value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_SIROIKIRI);
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueJikoanji(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (_fightTrainerAiWazaValueAbiCntCheck(trainer, defender,
        FIGHT_ABICNT_MODERATE_RISE_MIN, FIGHT_ABICNT_LARGE_RISE_MIN - 1) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_JIKOANJI_1);
    }
    if (_fightTrainerAiWazaValueAbiCntCheck(trainer, defender,
        FIGHT_ABICNT_LARGE_RISE_MIN, FIGHT_STAT_STAGE_LIMIT) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JIKOANJI_2);
    }
    if (_fightTrainerAiWazaValueAbiCntCheck(trainer, defender, FIGHT_ABICNT_LARGE_DROP_MAX + 1, FIGHT_ABICNT_MODERATE_DROP_MAX) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JIKOANJI_3);
    }
    if (_fightTrainerAiWazaValueAbiCntCheck(trainer, defender, FIGHT_ABICNT_MIN, FIGHT_ABICNT_LARGE_DROP_MAX) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JIKOANJI_4);
    }
    return value;
}

s32 fightTrainerAiWazaValueKuroikiri(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *allies[FIGHT_OUT_POKEMON_COUNT];
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    s32 value;
    u16 allyCount;
    u16 enemyCount;

    value = 0;
    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    if (_fightTrainerAiWazaValueKuroikiriSubAbiCntCheck(trainer, enemies, enemyCount,
        FIGHT_ABICNT_MODERATE_RISE_MIN, FIGHT_ABICNT_LARGE_RISE_MIN - 1) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_KUROIKIRI_1);
    }
    if (_fightTrainerAiWazaValueKuroikiriSubAbiCntCheck(trainer, allies, allyCount, FIGHT_ABICNT_LARGE_DROP_MAX + 1, FIGHT_ABICNT_MODERATE_DROP_MAX) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KUROIKIRI_2);
    }
    if (_fightTrainerAiWazaValueKuroikiriSubAbiCntCheck(trainer, enemies, enemyCount,
        FIGHT_ABICNT_LARGE_RISE_MIN, FIGHT_STAT_STAGE_LIMIT) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KUROIKIRI_3);
    }
    if (_fightTrainerAiWazaValueKuroikiriSubAbiCntCheck(trainer, allies, allyCount,
        FIGHT_ABICNT_MIN, FIGHT_ABICNT_LARGE_DROP_MAX) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KUROIKIRI_4);
    }
    if (_fightTrainerAiWazaValueKuroikiriSubAbiCntCheck(trainer, allies, allyCount,
        FIGHT_ABICNT_MODERATE_RISE_MIN, FIGHT_ABICNT_LARGE_RISE_MIN - 1) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KUROIKIRI_5);
    }
    if (_fightTrainerAiWazaValueKuroikiriSubAbiCntCheck(trainer, enemies, enemyCount, FIGHT_ABICNT_LARGE_DROP_MAX + 1, FIGHT_ABICNT_MODERATE_DROP_MAX) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KUROIKIRI_6);
    }
    if (_fightTrainerAiWazaValueKuroikiriSubAbiCntCheck(trainer, allies, allyCount,
        FIGHT_ABICNT_LARGE_RISE_MIN, FIGHT_STAT_STAGE_LIMIT) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KUROIKIRI_7);
    }
    if (_fightTrainerAiWazaValueKuroikiriSubAbiCntCheck(trainer, enemies, enemyCount,
        FIGHT_ABICNT_MIN, FIGHT_ABICNT_LARGE_DROP_MAX) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KUROIKIRI_8);
    }
    return value;
}

u8 _fightTrainerAiWazaValueKuroikiriSubAbiCntCheck(FIGHT_TRAINER *trainer,
    FightOutPokemon **pokemonAry, u16 pokemonNum, u8 abiCntMin, u8 abiCntMax)
{
    u16 i;

    for (i = 0; i < pokemonNum; i++) {
        if (_fightTrainerAiWazaValueAbiCntCheck(trainer, pokemonAry[i], abiCntMin, abiCntMax) == 1) {
            return 1;
        }
    }
    return 0;
}

s32 fightTrainerAiWazaValueTedasuke(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *allies[FIGHT_OUT_POKEMON_COUNT];
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    s32 value;
    bool allValidActionsDamaging;
    u16 allyCount;
    u16 allyIndex;
    u16 moveListAllyIndex;
    u16 checkWazaDataId;
    u16 j;
    u16 wazaCount;

    value = 0;
    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    u8 anyQueuedDamagingMove = 0;
    for (checkWazaDataId = 0; checkWazaDataId < *waza_data_number; checkWazaDataId++) {
        if (checkWazaDataId != WAZA_DATA_ID_NONE && checkWazaDataId != WAZA_DATA_ID_SHADOW_SPECIAL
            && checkWazaDataId != WAZA_DATA_ID_NORMAL_END
            && fightTrainerAiIsWazaTypeId(trainer, checkWazaDataId, WAZA_TYPE_ID_IRYOKU)
            && fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
                FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, checkWazaDataId, 0) == 1) {
            anyQueuedDamagingMove = 1;
        }
    }
    if (anyQueuedDamagingMove == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_TEDASUKE_1);
    }
    for (moveListAllyIndex = 0; moveListAllyIndex < allyCount; moveListAllyIndex++) {
        if (attacker == allies[moveListAllyIndex]) {
            continue;
        }
        wazaCount = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, allies[moveListAllyIndex],
            wazaDataIdAry, 0, FIGHT_AI_WAZA_CHECK_USABILITY);
        if (wazaCount != 0) {
            for (j = 0; j < wazaCount; j++) {
                if (fightTrainerAiIsWazaTypeId(trainer, wazaDataIdAry[j], WAZA_TYPE_ID_IRYOKU)) {
                    value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TEDASUKE_2);
                    break;
                }
            }
        }
    }
    allValidActionsDamaging = true;
    for (allyIndex = 0; allyIndex < allyCount; allyIndex++) {
        if (attacker == allies[allyIndex]) {
            continue;
        }
        FIGHT_ACTION *action = fightOutPokemon_GetFightActionBuffPtr(allies[allyIndex]);
        if (action != 0 && fightActionCheckValid(action)) {
            if (fightActionGetKindDataId(action) != FIGHT_ACTION_KIND_FIGHT_OUT_POKEMON_WAZA) {
                allValidActionsDamaging = false;
                break;
            }
            u16 useWazaDataId = fightOutPokemonGetUseWazaDataId(allies[allyIndex]);
            if (fightTrainerAiIsWazaTypeId(trainer, useWazaDataId,
                    WAZA_TYPE_ID_IRYOKU) == 0) {
                allValidActionsDamaging = false;
                break;
            }
        }
    }
    if (!allValidActionsDamaging) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TEDASUKE_3);
    }
    for (allyIndex = 0; allyIndex < allyCount; allyIndex++) {
        if (attacker == allies[allyIndex]) {
            continue;
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, allies[allyIndex], JOUTAI_TIMED_NO_ACTION) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TEDASUKE_4);
            break;
        }
    }
    for (allyIndex = 0; allyIndex < allyCount; allyIndex++) {
        if (attacker == allies[allyIndex]) {
            continue;
        }
        if (fightOutPokemon_GetNamakeFlag(allies[allyIndex])) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TEDASUKE_5);
            break;
        }
    }
    for (allyIndex = 0; allyIndex < allyCount; allyIndex++) {
        if (attacker == allies[allyIndex]) {
            continue;
        }
        if (_fightTrainerAiWazaValueIsFightOutPokemonNeoki(trainer, allies[allyIndex]) == FIGHT_AI_STAYS_ASLEEP) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TEDASUKE_6);
            break;
        }
    }
    return value;
}

s8 _fightTrainerAiWazaValueIsFightOutPokemonNeoki(FIGHT_TRAINER *trainer, FightOutPokemon *pokemon)
{
    const s8 NORMAL_SLEEP_TURN_INCREMENT = 1;
    const s8 EARLY_BIRD_SLEEP_TURN_INCREMENT = 2;
    s8 nowKaisuu;
    s8 sleepTurnIncrement;

    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_SLEEP) == 0) {
        return FIGHT_AI_NOT_ASLEEP;
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, pokemon, TOKUSEI_DATA_ID_EARLY_BIRD) == 1) {
        sleepTurnIncrement = EARLY_BIRD_SLEEP_TURN_INCREMENT;
    } else {
        sleepTurnIncrement = NORMAL_SLEEP_TURN_INCREMENT;
    }
    nowKaisuu = fightOutPokemonGetNowKaisuuJoutaiDataId(pokemon, JOUTAI_SLEEP);
    nowKaisuu += sleepTurnIncrement;
    if (nowKaisuu >= fightOutPokemonGetKaisuuJoutaiDataId(pokemon, JOUTAI_SLEEP)) {
        return FIGHT_AI_WAKES_UP;
    }
    return FIGHT_AI_STAYS_ASLEEP;
}

s32 fightTrainerAiWazaValueKyouseikoutai(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FIGHT_SIDE *side;
    s16 spikesCount;
    s32 value;

    value = 0;
    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    if (fightSideIsJoutaiDataId(side, JOUTAI_SPIKES) == 1) {
        spikesCount = fightSideGetCountAsJoutaiDataId(side, JOUTAI_SPIKES);
    } else {
        spikesCount = 0;
    }
    if (_fightTrainerAiWazaValueAbiCntCheck(trainer, defender,
        FIGHT_ABICNT_MODERATE_RISE_MIN, FIGHT_STAT_STAGE_LIMIT) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_KYOUSEIKOUTAI_1);
    }
    if (spikesCount == SPIKES_ONE_LAYER) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KYOUSEIKOUTAI_2);
    } else if (spikesCount == SPIKES_TWO_LAYERS) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KYOUSEIKOUTAI_3);
    } else if (spikesCount == SPIKES_THREE_LAYERS) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KYOUSEIKOUTAI_4);
    }
    return value;
}

s32 fightTrainerAiWazaValueYokodori(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    s32 value;
    u16 species;
    u16 i;
    u16 enemyCount;
    u16 defenderLastUseWazaDataId;
    u16 attackerLastSelectWazaDataId;
    u16 attackerLastUseWazaDataId;

    value = 0;
    attackerLastUseWazaDataId = fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, attacker);
    attackerLastSelectWazaDataId = fightTrainerAiGetFightOutPokemonLastSelectWazaDataId(trainer, attacker);
    defenderLastUseWazaDataId = fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, defender);
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    if (defenderLastUseWazaDataId != WAZA_DATA_ID_NONE && defenderLastUseWazaDataId != WAZA_DATA_ID_INVALID
        && defenderLastUseWazaDataId != WAZA_DATA_ID_SHADOW_SPECIAL
        && defenderLastUseWazaDataId != WAZA_DATA_ID_NORMAL_END
        && fightTrainerAiIsWazaTypeId(trainer, defenderLastUseWazaDataId, WAZA_TYPE_ID_KYOUKA) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_YOKODORI_1);
    }
    for (i = 0; i < enemyCount; i++) {
        species = fightTrainerAiGetFightOutPokemonPokemonDataId(trainer, enemies[i]);
        if (species == POKEMON_DATA_ID_NINJASK
            || species == POKEMON_DATA_ID_SCIZOR
            || species == POKEMON_DATA_ID_GOREBYSS) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_YOKODORI_2);
            break;
        }
    }
    if (attackerLastUseWazaDataId == WAZA_DATA_ID_SNATCH
        || attackerLastSelectWazaDataId == WAZA_DATA_ID_SNATCH) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_YOKODORI_3);
    }
    return value;
}

s32 fightTrainerAiWazaValueKonoyubitomare(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *allies[FIGHT_OUT_POKEMON_COUNT];
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    u16 zokuseiDataIdAry[FIGHT_OUT_POKEMON_ZOKUSEI_MAX];
    s32 value;
    u16 allyCount;
    u16 enemyCount;
    u8 allyWeakToEnemyType;
    u16 i;
    u16 j;
    u16 k;
    u16 zokuseiCount;
    u16 species;

    value = 0;
    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    allyWeakToEnemyType = 0;
    for (i = 0; i < enemyCount; i++) {
        zokuseiCount = fightTrainerAiGetFightOutPokemonZokuseiDataIdAry(trainer, enemies[i], zokuseiDataIdAry);
        for (j = 0; j < zokuseiCount; j++) {
            for (k = 0; k < allyCount; k++) {
                if (attacker == allies[k]) {
                    continue;
                }
                if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(trainer, allies[k],
                        zokuseiDataIdAry[j], fightTrainerAiGetWazaIryoku(trainer, wazaDataId))
                    == JOUTAI_MOVE_SUPER_EFFECTIVE) {
                    allyWeakToEnemyType = 1;
                }
            }
        }
    }
    if (allyWeakToEnemyType == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_KONOYUBITOMARE_1);
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        if (fightTrainerAiGetFightOutPokemonKeyPlayerFlag(trainer, allies[i]) == FIGHT_AI_KEY_PLAYER_ACE) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KONOYUBITOMARE_2);
            break;
        }
    }
    for (i = 0; i < enemyCount; i++) {
        species = fightTrainerAiGetFightOutPokemonPokemonDataId(trainer, enemies[i]);
        if (species == POKEMON_DATA_ID_NINJASK
            || species == POKEMON_DATA_ID_SCIZOR
            || species == POKEMON_DATA_ID_GOREBYSS) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KONOYUBITOMARE_3);
            break;
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueKoukanKinsi(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u8 tenkou;

    value = 0;
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOUKAN_KINSI_TARGET_POISON);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BAD_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOUKAN_KINSI_TARGET_BAD_POISON);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BURN) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOUKAN_KINSI_TARGET_BURN);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_PARALYSIS) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOUKAN_KINSI_TARGET_PARALYSIS);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CONFUSION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOUKAN_KINSI_TARGET_CONFUSION);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_INFATUATION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOUKAN_KINSI_TARGET_INFATUATION);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CURSE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOUKAN_KINSI_TARGET_CURSE);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_PERISH_SONG) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOUKAN_KINSI_TARGET_PERISH_SONG);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_LEECH_SEED) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOUKAN_KINSI_TARGET_LEECH_SEED);
    }
    tenkou = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, CHECK_WEATHER_SUPPRESSION);
    if (tenkou == FIGHT_WEATHER_SHADOW_SKY
        && !pokemonIsDarkPokemon(fightOutPokemonGetPokemonPtr(defender))) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOUKAN_KINSI_10);
    }
    return value;
}

s32 fightTrainerAiWazaValueKanasibari(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 lastUseWazaDataId;

    value = 0;
    lastUseWazaDataId = fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, defender);
    if (fightTrainerAiCmpFightOutPokemonSubayasa(trainer, attacker, defender) > 0) {
        if (lastUseWazaDataId != WAZA_DATA_ID_NONE && lastUseWazaDataId != WAZA_DATA_ID_INVALID
            && lastUseWazaDataId != WAZA_DATA_ID_SHADOW_SPECIAL
            && lastUseWazaDataId != WAZA_DATA_ID_NORMAL_END) {
            if (fightTrainerAiIsWazaTypeId(trainer, lastUseWazaDataId, WAZA_TYPE_ID_IRYOKU) == 1) {
                value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_KANASIBARI);
            }
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueMitizure(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    static const f32 CRITICAL_HP_RATIO = 0.1f;
    static const f32 LOW_HP_RATIO = 0.3f;

    s32 value;

    value = 0;
    if (fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, CRITICAL_HP_RATIO, FIGHT_AI_HP_COMPARISON_AT_MOST) == true) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_MITIZURE_3);
    } else if (fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, LOW_HP_RATIO, FIGHT_AI_HP_COMPARISON_AT_MOST) == true) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_MITIZURE_2);
    } else if (fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, HALF_HP_RATIO, FIGHT_AI_HP_COMPARISON_AT_MOST) == true) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_MITIZURE_1);
    }
    return value;
}

s32 fightTrainerAiWazaValueUrami(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    static const u8 LOW_PP = 5;
    static const u8 MEDIUM_PP = 10;

    s32 value;
    u16 lastUseWazaDataId;
    u8 pp;

    value = 0;
    lastUseWazaDataId = fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, defender);
    if (lastUseWazaDataId != WAZA_DATA_ID_NONE && lastUseWazaDataId != WAZA_DATA_ID_INVALID
        && lastUseWazaDataId != WAZA_DATA_ID_SHADOW_SPECIAL
        && lastUseWazaDataId != WAZA_DATA_ID_NORMAL_END) {
        if (fightTrainerAiCmpFightOutPokemonSubayasa(trainer, attacker, defender) > 0) {
            pp = fightTrainerAiGetWazaPp(trainer, lastUseWazaDataId);
            if (pp <= LOW_PP) {
                value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_URAMI_1);
            } else if (pp <= MEDIUM_PP) {
                value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_URAMI_2);
            }
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueOdareru(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value = 0;
    u16 speAtk;
    u16 phyAtk;
    u16 phyDef;
    u8 i;

    speAtk = fightTrainerAiGetFightOutPokemonSpeAtk(trainer, defender);
    phyAtk = fightTrainerAiGetFightOutPokemonPhyAtk(trainer, defender);
    phyDef = fightTrainerAiGetFightOutPokemonPhyDef(trainer, defender);
    if (phyAtk > speAtk) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_ODARERU_1);
    }
    if (phyAtk > phyDef) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ODARERU_2);
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_OWN_TEMPO) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ODARERU_3);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CONFUSION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ODARERU_4);
    }
    for (i = 0; i < KONRAN_WAZA_COUNT; i++) {
        if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
                FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, konranWazaTbl[i], defender) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ODARERU_5);
            break;
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueIbaru(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value = 0;
    u16 speAtk;
    u16 phyAtk;
    u16 phyDef;
    u8 i;

    speAtk = fightTrainerAiGetFightOutPokemonSpeAtk(trainer, defender);
    phyAtk = fightTrainerAiGetFightOutPokemonPhyAtk(trainer, defender);
    phyDef = fightTrainerAiGetFightOutPokemonPhyDef(trainer, defender);
    if (speAtk > phyAtk) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_IBARU_1);
    }
    if (phyAtk > phyDef) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_IBARU_2);
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_OWN_TEMPO) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_IBARU_3);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CONFUSION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_IBARU_4);
    }
    for (i = 0; i < KONRAN_WAZA_COUNT; i++) {
        if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
                FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, konranWazaTbl[i], defender) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_IBARU_5);
            break;
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueAnkooru(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 lastSelectWazaDataId;

    value = 0;
    lastSelectWazaDataId = fightTrainerAiGetFightOutPokemonLastSelectWazaDataId(trainer, defender);
    if (fightTrainerAiCmpFightOutPokemonSubayasa(trainer, attacker, defender) > 0) {
        if (lastSelectWazaDataId != WAZA_DATA_ID_NONE && lastSelectWazaDataId != WAZA_DATA_ID_INVALID
            && lastSelectWazaDataId != WAZA_DATA_ID_SHADOW_SPECIAL
            && lastSelectWazaDataId != WAZA_DATA_ID_NORMAL_END) {
            if (fightTrainerAiIsWazaTypeId(trainer, lastSelectWazaDataId, WAZA_TYPE_ID_IRYOKU) == 0) {
                value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_ANKOORU);
            }
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueIkarinomaeba(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightTrainerAiIsFightOutPokemonNokoriHp(trainer, defender, HALF_HP_RATIO, FIGHT_AI_HP_COMPARISON_AT_LEAST) == true) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_IKARINOMAEBA);
    }
    return value;
}

s32 fightTrainerAiWazaValueKusuguruDaun(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 phyAtk;
    u16 speAtk;
    u16 phyDef;
    u16 speDef;

    value = 0;
    phyAtk = fightTrainerAiGetFightOutPokemonPhyAtk(trainer, defender);
    speAtk = fightTrainerAiGetFightOutPokemonSpeAtk(trainer, defender);
    phyDef = fightTrainerAiGetFightOutPokemonPhyDef(trainer, defender);
    speDef = fightTrainerAiGetFightOutPokemonSpeDef(trainer, defender);
    if (phyAtk > speAtk) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_KUSUGURU_DAUN_1);
    }
    if (phyDef > speDef) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KUSUGURU_DAUN_2);
    }
    if (fightTrainerAiGetFightOutPokemonAbiCntPhyAtk(trainer, defender) <= FIGHT_ABICNT_MODERATE_DROP_MAX
        && fightTrainerAiGetFightOutPokemonAbiCntPhyDef(trainer, defender) <= FIGHT_ABICNT_MODERATE_DROP_MAX) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KUSUGURU_DAUN_3);
    }
    return value;
}

s32 fightTrainerAiWazaValueKaihiDaun(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FightOutPokemon *allies[FIGHT_OUT_POKEMON_COUNT];
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    u16 allyCount;
    u16 wazaCount;
    u16 i;
    u16 j;
    u8 lowAccuracyThreshold;
    u8 hasLowAccuracyMove;

    value = 0;
    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    lowAccuracyThreshold = fightTrainerAiDB_GetWazaAvgValue(fightTrainer_GetFightTrainerDataId(trainer));
    if (fightTrainerAiGetFightOutPokemonAbiCntAvd(trainer, defender) >= FIGHT_ABICNT_RAISED) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_KAIHI_DAUN_2);
    }
    if (fightTrainerAiGetFightOutPokemonAbiCntAvd(trainer, defender) <= FIGHT_ABICNT_EVASION_LIMIT) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KAIHI_DAUN_3);
    }
    hasLowAccuracyMove = 0;
    for (i = 0; i < allyCount; i++) {
        wazaCount = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, allies[i],
            wazaDataIdAry, 0, FIGHT_AI_WAZA_CHECK_USABILITY);
        if (wazaCount != 0) {
            for (j = 0; j < wazaCount; j++) {
                if (wazaDB_GetAvg(wazaDataIdAry[j]) < lowAccuracyThreshold) {
                    hasLowAccuracyMove = 1;
                    break;
                }
            }
        }
    }
    if (hasLowAccuracyMove) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KAIHI_DAUN_1);
    }
    return value;
}

s32 fightTrainerAiWazaValueMeityuuDaun(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightTrainerAiGetFightOutPokemonAbiCntAvg(trainer, defender) <= FIGHT_ABICNT_MODERATE_DROP_MAX) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_MEITYUU_DAUN);
    }
    return value;
}

s32 fightTrainerAiWazaValueTokubouDaun(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 phyDef;
    u16 speDef;

    value = 0;
    phyDef = fightTrainerAiGetFightOutPokemonPhyDef(trainer, defender);
    speDef = fightTrainerAiGetFightOutPokemonSpeDef(trainer, defender);
    if (phyDef < speDef) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_TOKUBOU_DAUN_1);
    }
    if (fightTrainerAiGetFightOutPokemonAbiCntSpeDef(trainer, defender) <= FIGHT_ABICNT_MODERATE_DROP_MAX) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOKUBOU_DAUN_2);
    }
    return value;
}

s32 fightTrainerAiWazaValueBougyoDaun(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    u16 enemyCount;
    u16 lastEnemyPhysicalDefense;
    u16 lastEnemySpecialDefense;
    u8 i;
    u8 count;

    value = 0;
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    count = 0;
    for (i = 0; i < enemyCount; i++) {
        lastEnemyPhysicalDefense = fightTrainerAiGetFightOutPokemonPhyDef(trainer, enemies[i]);
        lastEnemySpecialDefense = fightTrainerAiGetFightOutPokemonSpeDef(trainer, enemies[i]);
        if (lastEnemyPhysicalDefense > lastEnemySpecialDefense) {
            count++;
        }
    }
    if (lastEnemyPhysicalDefense > lastEnemySpecialDefense) {
        value = fightTrainerAiAddValue(0, count
            * fightTrainerGetStatus(0, AI_ADDSUB_BOUGYO_DAUN_PHY_DEF_ABOVE_SPE_DEF,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    count = 0;
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiGetFightOutPokemonAbiCntPhyDef(trainer, enemies[i]) <= FIGHT_ABICNT_MODERATE_DROP_MAX) {
            count++;
        }
    }
    value = fightTrainerAiAddValue(value, count
        * fightTrainerGetStatus(0, AI_ADDSUB_BOUGYO_DAUN_LOW_PHY_DEF_STAGE,
            FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    return value;
}

s32 fightTrainerAiWazaValueKougekiDaun(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 phyAtk;
    u16 speAtk;

    value = 0;
    phyAtk = fightTrainerAiGetFightOutPokemonPhyAtk(trainer, defender);
    speAtk = fightTrainerAiGetFightOutPokemonSpeAtk(trainer, defender);
    if (phyAtk > speAtk) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_KOUGEKI_DAUN_1);
    }
    if (fightTrainerAiGetFightOutPokemonAbiCntPhyAtk(trainer, defender) <= FIGHT_ABICNT_MODERATE_DROP_MAX) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOUGEKI_DAUN_2);
    }
    return value;
}

s32 fightTrainerAiWazaValueSubayasaDaun(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    u8 isFasterThanAlly;
    s32 value;
    FightOutPokemon *allies[FIGHT_OUT_POKEMON_COUNT];
    u16 allyCount;
    u16 i;

    isFasterThanAlly = 0;
    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    for (i = 0; i < allyCount; i++) {
        if (fightTrainerAiCmpFightOutPokemonSubayasa(trainer, defender, allies[i]) > 0) {
            isFasterThanAlly = 1;
            break;
        }
    }
    if (isFasterThanAlly == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_SUBAYASA_DAUN_1);
    } else {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_SUBAYASA_DAUN_2);
    }
    return value;
}

s32 fightTrainerAiWazaValueGamusyara(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 attackerHp;
    u16 defenderHp;

    attackerHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, attacker);
    defenderHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, defender);
    value = defenderHp / attackerHp;
    value *= fightTrainerGetStatus(0, AI_ADDSUB_GAMUSYARA_HP_RATIO_WEIGHT,
        FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0);
    return fightTrainerAiAddValue(0, value);
}

s32 fightTrainerAiWazaValueItamiwake(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    s32 attackerHpPercentage;
    s32 defenderHpPercentage;

    value = 0;
    attackerHpPercentage = fightTrainerAiGetFightOutPokemonNowHpPercentage(trainer, attacker);
    defenderHpPercentage = fightTrainerAiGetFightOutPokemonNowHpPercentage(trainer, defender);
    if (attackerHpPercentage * THIRD_HP_DIVISOR <= defenderHpPercentage) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_ITAMIWAKE_2);
    } else if (attackerHpPercentage * HALF_HP_DIVISOR <= defenderHpPercentage) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_ITAMIWAKE_1);
    } else if (attackerHpPercentage >= defenderHpPercentage * THIRD_HP_DIVISOR) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_ITAMIWAKE_4);
    } else if (attackerHpPercentage >= defenderHpPercentage * HALF_HP_DIVISOR) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_ITAMIWAKE_3);
    }
    return value;
}

s32 fightTrainerAiWazaValueAkumu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_AKUMU) == 0) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_AKUMU_1);
    }
    return value;
}

s32 fightTrainerAiWazaValueRokkuon(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 fightType;
    u16 relativeTargetId;

    value = 0;
    fightType = fightFloor_GetFightType(0);
    relativeTargetId = fightTargetGetTragetPtrToRelativeHostSideFightTargetId(attacker, fightType);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_LOCK_ON) == 0) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_ROKKUON_1);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_LOCK_ON) == 1) {
        if (relativeTargetId == fightOutPokemonGetUserFightTargetIdJoutaiDataId(defender, JOUTAI_LOCK_ON)) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ROKKUON_2);
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueNoroi(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u8 isGhost;

    value = 0;
    isGhost = fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, attacker, ZOKUSEI_DATA_ID_GHOST);
    if (isGhost == 1
        && fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, HALF_HP_RATIO, FIGHT_AI_HP_COMPARISON_AT_LEAST) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_NOROI_1);
    } else if (isGhost == 1
        && fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, QUARTER_HP_RATIO, FIGHT_AI_HP_COMPARISON_AT_MOST) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_NOROI_2);
    }
    if (isGhost == 0
        && fightTrainerAiIsFightOutPokemonAllAbiCntTakai(trainer, attacker) == 0) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NOROI_3);
    }
    if (isGhost == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NOROI_4);
    }
    if (isGhost == 0
        && fightTrainerAiIsFightOutPokemonAllAbiCntTakai(trainer, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NOROI_5);
    }
    return value;
}

s32 fightTrainerAiWazaValueToriaezutukae(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_TORIAEZUTUKAE);
}

s32 fightTrainerAiWazaValueKoraeru(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FightOutPokemon *allies[FIGHT_OUT_POKEMON_COUNT];
    u16 zokuseiDataIdAry[FIGHT_OUT_POKEMON_ZOKUSEI_MAX];
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    FightTrainerAiWazaValueFunc wazaValueFunc;
    u8 hasJoutai;
    u8 foundSuperEffective;
    u16 wazaId;
    u16 i;
    u16 attackerItemSoubiDataId;
    u16 attackerLastUseWazaDataId;
    u16 zokuseiCount;
    u16 allyCount;
    u8 tenkou;

    value = 0;
    tenkou = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, CHECK_WEATHER_SUPPRESSION);
    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    zokuseiCount = fightTrainerAiGetFightOutPokemonZokuseiDataIdAry(trainer, defender, zokuseiDataIdAry);
    attackerLastUseWazaDataId = fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, attacker);
    attackerItemSoubiDataId = fightTrainerAiGetFightOutPokemonSoubiItemSoubiDataId(trainer, attacker);
    foundSuperEffective = 0;
    for (i = 0; i < zokuseiCount; i++) {
        if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(trainer, attacker,
                zokuseiDataIdAry[i], fightTrainerAiGetWazaIryoku(trainer, wazaDataId))
            == JOUTAI_MOVE_SUPER_EFFECTIVE) {
            foundSuperEffective = 1;
            break;
        }
    }
    if (foundSuperEffective == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_KORAERU_1);
    }
    if (fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, HALF_HP_RATIO,
            FIGHT_AI_HP_COMPARISON_AT_MOST) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KORAERU_2);
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        const u16 wazaCount = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, allies[i],
            wazaDataIdAry, 0, FIGHT_AI_WAZA_CHECK_USABILITY);
        if (wazaCount == 0) {
            continue;
        }

        u16 moveIndex;
        for (moveIndex = 0; moveIndex < wazaCount; moveIndex++) {
            wazaValueFunc = wazaDB_GetFightTrainerAiWazaValueFuncPtr(wazaDataIdAry[moveIndex]);
            if (wazaValueFunc == NULL) {
                wazaValueFunc = fightTrainerAiWazaValueNull;
            }
            if (wazaValueFunc != fightTrainerAiWazaValueJisin
                && wazaValueFunc != fightTrainerAiWazaValueJibaku) {
                continue;
            }
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
                AI_ADDSUB_KORAERU_ALLY_HAS_JISIN_OR_JIBAKU_MOVE);
            break;
        }
        const bool foundMoveThatHitsAllies = moveIndex < wazaCount;
        if (foundMoveThatHitsAllies) {
            break;
        }
    }
    for (wazaId = 0; wazaId < *waza_data_number; wazaId++) {
        wazaValueFunc = wazaDB_GetFightTrainerAiWazaValueFuncPtr(wazaId);
        if (wazaValueFunc == NULL) {
            wazaValueFunc = fightTrainerAiWazaValueNull;
        }
        if (wazaValueFunc == fightTrainerAiWazaValueJisin
            || wazaValueFunc == fightTrainerAiWazaValueJibaku) {
            if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
                    FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, wazaId, 0) == 1) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KORAERU_4);
                break;
            }
        }
    }
    hasJoutai = 0;
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_BURN) == 1) {
        hasJoutai = 1;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_POISON) == 1) {
        hasJoutai = 1;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_BAD_POISON) == 1) {
        hasJoutai = 1;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_PARALYSIS) == 1) {
        hasJoutai = 1;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_CURSE) == 1) {
        hasJoutai = 1;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_LEECH_SEED) == 1) {
        hasJoutai = 1;
    }
    if (hasJoutai == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KORAERU_5);
    }
    if (attackerLastUseWazaDataId == WAZA_DATA_ID_ENDURE
        && fightOutPokemon_GetSuccessCnt(attacker) != 0) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KORAERU_6);
    }
    if (attackerItemSoubiDataId != ITEM_SOUBI_DATA_SPEED
        && attackerItemSoubiDataId != ITEM_SOUBI_DATA_ATTACK) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KORAERU_7);
    }
    static const u16 ENDURE_MIN_SURVIVING_HP = 1;
    if (fightTrainerAiGetFightOutPokemonNowHp(trainer, attacker) == ENDURE_MIN_SURVIVING_HP) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KORAERU_8);
    }
    if (tenkou == FIGHT_WEATHER_HAIL || tenkou == FIGHT_WEATHER_SANDSTORM) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KORAERU_9);
    }
    return value;
}

s32 fightTrainerAiWazaValueMiyaburu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, defender, ZOKUSEI_DATA_ID_GHOST) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_MIYABURU_1);
    }
    if (fightTrainerAiGetFightOutPokemonAbiCntAvd(trainer, defender) >= FIGHT_ABICNT_MODERATE_RISE_MIN) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_MIYABURU_2);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_FORESIGHT) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_MIYABURU_3);
    }
    return value;
}

s32 fightTrainerAiWazaValueMajikkukooto(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightOutPokemon_GetFightoutTurnCount(attacker) != FIGHTOUT_TURN_COUNT_EXPIRED) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_MAJIKKUKOOTO);
    }
    return value;
}

s32 fightTrainerAiWazaValueMiraakooto(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    u16 enemyCount;
    u16 phyAtk;
    u16 speAtk;
    u16 defenderLastUseWazaDataId;
    u16 i;

    value = 0;
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    defenderLastUseWazaDataId = fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, defender);
    for (i = 0; i < enemyCount; i++) {
        phyAtk = fightTrainerAiGetFightOutPokemonPhyAtk(trainer, enemies[i]);
        speAtk = fightTrainerAiGetFightOutPokemonSpeAtk(trainer, enemies[i]);
        if (phyAtk < speAtk) {
            value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_MIRAAKOOTO_1);
            break;
        }
    }
    if (defenderLastUseWazaDataId != WAZA_DATA_ID_NONE
        && defenderLastUseWazaDataId != WAZA_DATA_ID_INVALID
        && defenderLastUseWazaDataId != WAZA_DATA_ID_SHADOW_SPECIAL
        && defenderLastUseWazaDataId != WAZA_DATA_ID_NORMAL_END
        && zokuseiBiosGetWazaKind(fightTrainerAiGetWazaZokuseiDataId(trainer,
            defenderLastUseWazaDataId, defender)) == ZOKUSEI_WAZA_KIND_SPECIAL) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_MIRAAKOOTO_2);
    }
    return value;
}

s32 fightTrainerAiWazaValueKauntaa(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    u16 enemyCount;
    u16 phyAtk;
    u16 speAtk;
    u16 defenderLastUseWazaDataId;
    u16 i;

    value = 0;
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    defenderLastUseWazaDataId = fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, defender);
    for (i = 0; i < enemyCount; i++) {
        phyAtk = fightTrainerAiGetFightOutPokemonPhyAtk(trainer, enemies[i]);
        speAtk = fightTrainerAiGetFightOutPokemonSpeAtk(trainer, enemies[i]);
        if (phyAtk > speAtk) {
            value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_KAUNTAA_1);
            break;
        }
    }
    if (defenderLastUseWazaDataId != WAZA_DATA_ID_NONE
        && defenderLastUseWazaDataId != WAZA_DATA_ID_INVALID
        && defenderLastUseWazaDataId != WAZA_DATA_ID_SHADOW_SPECIAL
        && defenderLastUseWazaDataId != WAZA_DATA_ID_NORMAL_END
        && zokuseiBiosGetWazaKind(fightTrainerAiGetWazaZokuseiDataId(trainer,
            defenderLastUseWazaDataId, defender)) == ZOKUSEI_WAZA_KIND_PHYSICAL) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KAUNTAA_2);
    }
    return value;
}

s32 fightTrainerAiWazaValueAroma(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FightPokemon *party[FIGHT_AI_FIGHT_POKEMON_MAX];
    u16 count;
    u16 i;

    value = 0;
    count = fightFloorGetFightTrainerFightPokemonPtrAry(0, trainer, party,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    for (i = 0; i < count; i++) {
        if (fightTrainerAiIsFightPokemonJoutaiNormal(trainer, party[i]) == 0) {
            value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_AROMA);
            break;
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueRihuressyu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, attacker) == 0) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_RIHURESSYU);
    }
    return value;
}

s32 fightTrainerAiWazaValueSunaarasi(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightPokemon *party[FIGHT_AI_FIGHT_POKEMON_MAX];
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    s32 value;
    u8 tenkou;
    u16 count;
    u16 enemyCount;
    u16 i;

    value = 0;
    tenkou = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, IGNORE_WEATHER_SUPPRESSION);
    count = fightFloorGetFightTrainerFightPokemonPtrAry(0, trainer, party,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    if (tenkou != FIGHT_WEATHER_SANDSTORM) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SUNAARASI_1);
    }
    for (i = 0; i < count; i++) {
        if (fightTrainerAiIsFightPokemonZokuseiDataId(trainer, party[i], ZOKUSEI_DATA_ID_ROCK) == 1
            || fightTrainerAiIsFightPokemonZokuseiDataId(trainer, party[i], ZOKUSEI_DATA_ID_GROUND) == 1
            || fightTrainerAiIsFightPokemonZokuseiDataId(trainer, party[i], ZOKUSEI_DATA_ID_STEEL) == 1
            || fightTrainerAiIsFightPokemonTokuseiDataId(trainer, party[i], TOKUSEI_DATA_ID_SAND_VEIL) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SUNAARASI_2);
            break;
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiGetFightOutPokemonPokemonDataId(trainer, enemies[i]) == POKEMON_DATA_ID_SHEDINJA) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SUNAARASI_3);
            break;
        }
    }
    for (i = 0; i < count; i++) {
        if (fightTrainerAiGetFightPokemonPokemonDataId(trainer, party[i]) == POKEMON_DATA_ID_CASTFORM) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SUNAARASI_4);
            break;
        }
    }
    if (tenkou == FIGHT_WEATHER_SANDSTORM) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SUNAARASI_5);
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_SUNNY_DAY, 0) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SUNAARASI_6);
    }
    return value;
}

s32 fightTrainerAiWazaValueArare(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightPokemon *party[FIGHT_AI_FIGHT_POKEMON_MAX];
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    s32 value;
    u8 tenkou;
    u16 count;
    u16 enemyCount;
    u16 i;

    value = 0;
    tenkou = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, IGNORE_WEATHER_SUPPRESSION);
    count = fightFloorGetFightTrainerFightPokemonPtrAry(0, trainer, party,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    if (tenkou != FIGHT_WEATHER_HAIL) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ARARE_1);
    }
    for (i = 0; i < count; i++) {
        if (fightTrainerAiIsFightPokemonZokuseiDataId(trainer, party[i], ZOKUSEI_DATA_ID_ICE) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ARARE_2);
            break;
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiGetFightOutPokemonPokemonDataId(trainer, enemies[i]) == POKEMON_DATA_ID_SHEDINJA) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ARARE_3);
            break;
        }
    }
    for (i = 0; i < count; i++) {
        if (fightTrainerAiGetFightPokemonPokemonDataId(trainer, party[i]) == POKEMON_DATA_ID_CASTFORM) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ARARE_4);
            break;
        }
    }
    if (tenkou == FIGHT_WEATHER_HAIL) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ARARE_5);
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_SUNNY_DAY, 0) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ARARE_6);
    }
    return value;
}

s32 fightTrainerAiWazaValueNihonbare(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightPokemon *party[FIGHT_AI_FIGHT_POKEMON_MAX];
    s32 value;
    u8 tenkou;
    u16 count;
    u16 i;

    value = 0;
    tenkou = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, IGNORE_WEATHER_SUPPRESSION);
    count = fightFloorGetFightTrainerFightPokemonPtrAry(0, trainer, party,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    if (tenkou != FIGHT_WEATHER_SUNLIGHT) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NIHONBARE_1);
    }
    for (i = 0; i < count; i++) {
        if (fightTrainerAiIsFightPokemonZokuseiDataId(trainer, party[i], ZOKUSEI_DATA_ID_FIRE) == 1
            || fightTrainerAiIsFightPokemonZokuseiDataId(trainer, party[i], ZOKUSEI_DATA_ID_GRASS) == 1
            || fightTrainerAiIsFightPokemonTokuseiDataId(trainer, party[i], TOKUSEI_DATA_ID_CHLOROPHYLL) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NIHONBARE_2);
            break;
        }
    }
    for (i = 0; i < count; i++) {
        if (fightTrainerAiGetFightPokemonPokemonDataId(trainer, party[i]) == POKEMON_DATA_ID_CASTFORM) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NIHONBARE_3);
            break;
        }
    }
    if (tenkou == FIGHT_WEATHER_SUNLIGHT) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NIHONBARE_4);
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_SUNNY_DAY, 0) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ALLY_STATUS_MOVE_PLANNED);
    }
    return value;
}

s32 fightTrainerAiWazaValueAmagoi(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightPokemon *party[FIGHT_AI_FIGHT_POKEMON_MAX];
    s32 value;
    u8 tenkou;
    u16 count;
    u16 i;

    value = 0;
    tenkou = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, IGNORE_WEATHER_SUPPRESSION);
    count = fightFloorGetFightTrainerFightPokemonPtrAry(0, trainer, party,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    if (tenkou != FIGHT_WEATHER_RAIN) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_AMAGOI_1);
    }
    for (i = 0; i < count; i++) {
        if (fightTrainerAiIsFightPokemonZokuseiDataId(trainer, party[i], ZOKUSEI_DATA_ID_WATER) == 1
            || fightTrainerAiIsFightPokemonTokuseiDataId(trainer, party[i], TOKUSEI_DATA_ID_SWIFT_SWIM) == 1
            || fightTrainerAiIsFightPokemonTokuseiDataId(trainer, party[i], TOKUSEI_DATA_ID_RAIN_DISH) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_AMAGOI_2);
            break;
        }
    }
    for (i = 0; i < count; i++) {
        if (fightTrainerAiGetFightPokemonPokemonDataId(trainer, party[i]) == POKEMON_DATA_ID_CASTFORM) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_AMAGOI_3);
            break;
        }
    }
    if (tenkou == FIGHT_WEATHER_RAIN) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_AMAGOI_4);
    }
    return value;
}

s32 fightTrainerAiWazaValueNemurare(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightPokemon *party[FIGHT_AI_FIGHT_POKEMON_MAX];
    s32 value;
    u16 count;
    u16 j;
    u16 i;

    value = 0;
    count = fightFloorGetFightTrainerFightPokemonPtrAry(0, trainer, party,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    if (fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NEMURARE_1);
    }
    for (i = 0; i < count; i++) {
        if (fightOutPokemon_GetMotoFightPokemonPtr(defender) != party[i]
            && fightTrainerAiIsFightPokemonJoutaiDataId(trainer, party[i], JOUTAI_SLEEP) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NEMURARE_2);
            break;
        }
    }
    for (j = 0; j < JOUTAI_IZYOU_WAZA_COUNT; j++) {
        if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
                FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, joutaiIzyouWazaTbl[j], defender) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NEMURARE_3);
            break;
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueNemuru(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    static const f32 REST_HP_THRESHOLD = 0.55f;

    s32 value;
    u16 soubiDataId;

    value = 0;
    soubiDataId = fightTrainerAiGetFightOutPokemonSoubiItemSoubiDataId(trainer, attacker);
    if (soubiDataId == ITEM_SOUBI_DATA_SLEEP || soubiDataId == ITEM_SOUBI_DATA_ALL_STATUS) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NEMURU_1);
    }
    if (fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, REST_HP_THRESHOLD, FIGHT_AI_HP_COMPARISON_AT_MOST) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NEMURU_2);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, attacker) == 0) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NEMURU_3);
    }
    value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NEMURU_4);
    return value;
}

s32 fightTrainerAiWazaValueKaihuku2(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, HALF_HP_RATIO, FIGHT_AI_HP_COMPARISON_AT_MOST) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KAIHUKU_2);
    }
    return value;
}

s32 fightTrainerAiWazaValueKaihuku1(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u8 tenkou;

    value = 0;
    tenkou = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, CHECK_WEATHER_SUPPRESSION);
    if (tenkou == FIGHT_WEATHER_SUNLIGHT) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KAIHUKU_1_1);
    }
    if (fightTrainerAiIsFightOutPokemonNokoriHp(trainer, attacker, HALF_HP_RATIO, FIGHT_AI_HP_COMPARISON_AT_MOST) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KAIHUKU_1_2);
    }
    if (tenkou == FIGHT_WEATHER_RAIN
        || tenkou == FIGHT_WEATHER_HAIL
        || tenkou == FIGHT_WEATHER_SANDSTORM) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KAIHUKU_1_3);
    }
    return value;
}

s32 fightTrainerAiWazaValueKituke(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_PARALYSIS) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KITUKE_1);
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KITUKE_2);
    }
    return value;
}

s32 fightTrainerAiWazaValueOiuti(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value = 0;
    u8 switchResult;
    u16 replacementIndex;
    FIGHT_TRAINER *defenderTrainer;

    switchResult = fightTrainerAiCheckFightFloorCheckFightActionFightOutPokemonIrekaeSelect(trainer, 0, defender, 0);
    defenderTrainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, defender);
    replacementIndex = 0;
    if (fightTrainerSearchIrekaeFightPokemon(defenderTrainer, &replacementIndex) == 0) {
        switchResult = SWITCH_UNAVAILABLE_NO_RESERVE;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_OIUTI_1);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BAD_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_OIUTI_2);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BURN) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_OIUTI_3);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_LEECH_SEED) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_OIUTI_4);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CONFUSION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_OIUTI_5);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_INFATUATION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_OIUTI_6);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CURSE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_OIUTI_7);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_PERISH_SONG) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_OIUTI_8);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_DROWSY) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_OIUTI_9);
    }
    if (switchResult != FIGHT_FLOOR_SWITCH_ALLOWED) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_OIUTI_10);
    }
    return value;
}

s32 fightTrainerAiWazaValueUezaabooru(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u8 tenkou;

    value = 0;
    tenkou = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, CHECK_WEATHER_SUPPRESSION);
    if (tenkou == FIGHT_WEATHER_SUNLIGHT || tenkou == FIGHT_WEATHER_RAIN) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_UEZAABOORU_1);
    }
    if (tenkou == FIGHT_WEATHER_HAIL) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_UEZAABOORU_2);
    }
    if (tenkou == FIGHT_WEATHER_SANDSTORM) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_UEZAABOORU_3);
    }
    if (tenkou == FIGHT_WEATHER_SHADOW_SKY) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_UEZAABOORU_4);
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_UEZAABOORU_5);
    }
    return value;
}

s32 fightTrainerAiWazaValueSizennotikara(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    u16 tikeiWazaDataId = tikeiDataBiosGetWazaId(fightFloor_GetTikeiDataId(0));

    if (tikeiWazaDataId != wazaDataId) {
        return fightTrainerAiWazaDoWazaValueFunc(trainer, attacker, tikeiWazaDataId, defender);
    }
    return 0;
}

s32 fightTrainerAiWazaValueHimitunotikara(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u8 fightKoukaId;

    value = 0;
    fightKoukaId = tikeiDataBiosGetFightKoukaId(fightFloor_GetTikeiDataId(0));
    switch (fightKoukaId) {
    case WAZA_FIGHT_EFFECT_POISON:
        value = fightTrainerAiWazaValueTuikaDoku(trainer, attacker, wazaDataId, defender);
        break;
    case WAZA_FIGHT_EFFECT_SLEEP:
        value = fightTrainerAiWazaValueTuikaNemuri(trainer, attacker, wazaDataId, defender);
        break;
    case WAZA_FIGHT_EFFECT_ACCURACY_DOWN:
        value = fightTrainerAiWazaValueTuikouMeityuuDaun(trainer, attacker, wazaDataId, defender);
        break;
    case WAZA_FIGHT_EFFECT_DEFENSE_DOWN:
        value = fightTrainerAiWazaValueTuikouBougyoDaun(trainer, attacker, wazaDataId, defender);
        break;
    case WAZA_FIGHT_EFFECT_ATTACK_DOWN:
        value = fightTrainerAiWazaValueOororabiimu(trainer, attacker, wazaDataId, defender);
        break;
    case WAZA_FIGHT_EFFECT_SPEED_DOWN:
        value = fightTrainerAiWazaValueTuikouSubayasaDaun(trainer, attacker, wazaDataId, defender);
        break;
    case WAZA_FIGHT_EFFECT_CONFUSION:
        value = fightTrainerAiWazaValueTuikouKonran(trainer, attacker, wazaDataId, defender);
        break;
    case WAZA_FIGHT_EFFECT_FLINCH:
        value = fightTrainerAiWazaValueTuikaHirumi(trainer, attacker, wazaDataId, defender);
        break;
    case WAZA_FIGHT_EFFECT_PARALYSIS:
        value = fightTrainerAiWazaValueTuikaMahi(trainer, attacker, wazaDataId, defender);
        break;
    default:
        break;
    }
    return value;
}

s32 fightTrainerAiWazaValueItigekihissatu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_WAZA_VALUE_ITIGEKIHISSATU);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ITIGEKIHISSATU);
    }
    return value;
}

s32 fightTrainerAiWazaValueZennouryokuappu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_WAZA_VALUE_ZENNOURYOKUAPPU);
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ZENNOURYOKUAPPU);
    }
    return value;
}

s32 fightTrainerAiWazaValueTuikaKougekiAppu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    s32 wazaAddKoukaAvg;

    value = 0;
    wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
    value = fightTrainerAiAddValue(value,
        wazaAddKoukaAvg
            / fightTrainerGetStatus(0, AI_ADDSUB_WAZA_VALUE_TUIKA_KOUGEKI_APPU,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_KOUGEKI_APPU);
    }
    if (fightTrainerAiGetFightOutPokemonAbiCntPhyAtk(trainer, attacker) >= FIGHT_STAT_STAGE_LIMIT) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value,
            wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_TUIKA_KOUGEKI_APPU_1,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    return value;
}

s32 fightTrainerAiWazaValueHaganenotubasa(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_WAZA_VALUE_HAGANENOTUBASA);
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HAGANENOTUBASA_1);
    }
    if (fightTrainerAiGetFightOutPokemonAbiCntPhyDef(trainer, attacker) >= FIGHT_STAT_STAGE_LIMIT) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HAGANENOTUBASA_2);
    }
    return value;
}

s32 fightTrainerAiWazaValueSaikobuusuto(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 soubiItemSoubiDataId;
    u8 abiCnt;

    value = 0;
    soubiItemSoubiDataId = fightTrainerAiGetFightOutPokemonSoubiItemSoubiDataId(trainer, attacker);
    if (soubiItemSoubiDataId == ITEM_SOUBI_DATA_WHITE_HERB) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_SAIKOBUUSUTO_1);
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SAIKOBUUSUTO_2);
    }
    value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SAIKOBUUSUTO_4);
    abiCnt = fightTrainerAiGetFightOutPokemonAbiCntSpeAtk(trainer, attacker);
    if (abiCnt < FIGHT_ABICNT_NEUTRAL) {
        value = fightTrainerAiAddValue(value, (FIGHT_ABICNT_NEUTRAL - abiCnt)
            * fightTrainerGetStatus(0, AI_ADDSUB_SAIKOBUUSUTO_5,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (soubiItemSoubiDataId == ITEM_SOUBI_DATA_WHITE_HERB) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SAIKOBUUSUTO_3);
    }
    return value;
}

s32 fightTrainerAiWazaValueBakadikara(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 soubiItemSoubiDataId;
    u8 abiCnt;

    value = 0;
    soubiItemSoubiDataId = fightTrainerAiGetFightOutPokemonSoubiItemSoubiDataId(trainer, attacker);
    if (soubiItemSoubiDataId == ITEM_SOUBI_DATA_WHITE_HERB) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_BAKADIKARA_1);
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_BAKADIKARA_2);
    }
    value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_BAKADIKARA_4);
    abiCnt = fightTrainerAiGetFightOutPokemonAbiCntPhyAtk(trainer, attacker);
    if (abiCnt < FIGHT_ABICNT_NEUTRAL) {
        value = fightTrainerAiAddValue(value, (FIGHT_ABICNT_NEUTRAL - abiCnt)
            * fightTrainerGetStatus(0, AI_ADDSUB_BAKADIKARA_5,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (soubiItemSoubiDataId == ITEM_SOUBI_DATA_WHITE_HERB) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_BAKADIKARA_3);
    }
    return value;
}

s32 fightTrainerAiWazaValueOobaahiito(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u8 abiCnt;

    value = 0;
    if (fightTrainerAiGetFightOutPokemonSoubiItemSoubiDataId(trainer, attacker) == ITEM_SOUBI_DATA_WHITE_HERB) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_OOBAAHIITO_1);
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_OOBAAHIITO_2);
    }
    abiCnt = fightTrainerAiGetFightOutPokemonAbiCntSpeAtk(trainer, attacker);
    if (abiCnt < FIGHT_ABICNT_NEUTRAL) {
        value = fightTrainerAiAddValue(value, (abiCnt + FIGHT_ABICNT_NEUTRAL)
            * fightTrainerGetStatus(0, AI_ADDSUB_OOBAAHIITO_3,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_FREEZE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_OOBAAHIITO_4);
    }
    return value;
}

s32 fightTrainerAiWazaValueHatakiotosu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (!fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_HYPER_MODE)
        && fightTrainerAiGetFightOutPokemonSoubiItemDataId(trainer, defender) != ITEM_NONE) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_HATAKIOTOSU_1);
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_STICKY_HOLD) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HATAKIOTOSU_2);
    }
    return value;
}

s32 fightTrainerAiWazaValueDouguUbau(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 attackerItem;
    bool canStealItem;
    u16 defenderItem;

    value = 0;
    attackerItem = fightTrainerAiGetFightOutPokemonSoubiItemDataId(trainer, attacker);
    defenderItem = fightTrainerAiGetFightOutPokemonSoubiItemDataId(trainer, defender);
    canStealItem = true;
    if (fightSeqIsDoItemGetWaza(attacker) == 0) {
        canStealItem = false;
    }
    if (attackerItem != ITEM_NONE || defenderItem == ITEM_ENIGMA_BERRY || defenderItem == ITEM_NONE
        || !itemDataCheckValid(defenderItem)) {
        canStealItem = false;
    }
    if (canStealItem == true) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_DOUGU_UBAU_1);
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_STICKY_HOLD) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_DOUGU_UBAU_2);
    }
    return value;
}

s32 fightTrainerAiWazaValueSooraabiimu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u8 tenkou;

    value = 0;
    tenkou = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, CHECK_WEATHER_SUPPRESSION);
    if (tenkou == FIGHT_WEATHER_SUNLIGHT) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_SOORAABIIMU_1);
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SOORAABIIMU_2);
    }
    if (tenkou == FIGHT_WEATHER_RAIN || tenkou == FIGHT_WEATHER_HAIL || tenkou == FIGHT_WEATHER_SANDSTORM) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SOORAABIIMU_3);
    }
    if (tenkou == FIGHT_WEATHER_NONE) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SOORAABIIMU_4);
    }
    return value;
}

s32 fightTrainerAiWazaValueToraiatakku(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_WAZA_VALUE_TORAIATAKKU);
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TORAIATAKKU_1);
    }
    if (!fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender)
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TORAIATAKKU_2);
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_LIMBER) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WATER_VEIL) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_MAGMA_ARMOR) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TORAIATAKKU_3);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TORAIATAKKU_4);
    }
    return value;
}

s32 fightTrainerAiWazaValueDokudokunokiba(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_WAZA_VALUE_DOKUDOKUNOKIBA);
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_DOKUDOKUNOKIBA_1);
    }
    if (!fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender)
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_IMMUNITY) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1
        || fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, defender, ZOKUSEI_DATA_ID_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_DOKUDOKUNOKIBA_2);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_DOKUDOKUNOKIBA_3);
    }
    return value;
}

s32 fightTrainerAiWazaValuePoizunteeru(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FIGHT_SIDE *side;
    u8 abiCnt;

    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_POIZUNTEERU_1);
    abiCnt = fightTrainerAiGetFightOutPokemonAbiCntPhyDef(trainer, defender);
    if (abiCnt > FIGHT_ABICNT_NEUTRAL) {
        value = fightTrainerAiAddValue(value, (abiCnt - FIGHT_ABICNT_NEUTRAL)
            * fightTrainerGetStatus(0, AI_ADDSUB_POIZUNTEERU_2,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_POIZUNTEERU_3);
    }
    if (!fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender)
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_IMMUNITY) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1
        || fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, defender, ZOKUSEI_DATA_ID_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_POIZUNTEERU_5);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_POIZUNTEERU_6);
    }
    if (fightSideIsJoutaiDataId(side, JOUTAI_REFLECT) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_POIZUNTEERU_4);
    }
    return value;
}

s32 fightTrainerAiWazaValueTuikaDoku(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    s32 wazaAddKoukaAvg;

    value = 0;
    wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
    value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
        / fightTrainerGetStatus(0, AI_ADDSUB_WAZA_VALUE_TUIKA_DOKU,
            FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_DOKU_1);
    }
    if (!fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender)
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_IMMUNITY) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1
        || fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, defender, ZOKUSEI_DATA_ID_POISON) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
            / fightTrainerGetStatus(0, AI_ADDSUB_TUIKA_DOKU_2,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
            / fightTrainerGetStatus(0, AI_ADDSUB_TUIKA_DOKU_3,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_DOKU_3);
    }
    return value;
}

s32 fightTrainerAiWazaValueHandou(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_HANDOU_1);
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, attacker, TOKUSEI_DATA_ID_TRUANT) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HANDOU_2);
    }
    value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HANDOU_3);
    return value;
}

s32 fightTrainerAiWazaValueTuikaNemuri(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightPokemon *party[FIGHT_AI_FIGHT_POKEMON_MAX];
    s32 value;
    s32 wazaAddKoukaAvg;
    u16 count;
    u16 i;

    count = fightFloorGetFightTrainerFightPokemonPtrAry(0, trainer, party,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    value = 0;
    wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
    value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
        / fightTrainerGetStatus(0, AI_ADDSUB_WAZA_VALUE_TUIKA_NEMURI,
            FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    for (i = 0; i < count; i++) {
        if (fightOutPokemon_GetMotoFightPokemonPtr(defender) == party[i]) {
            continue;
        }
        if (fightTrainerAiIsFightPokemonJoutaiDataId(trainer, party[i], JOUTAI_SLEEP) == 1) {
            wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
            value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_TUIKA_NEMURI_1,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
            break;
        }
    }
    if (!fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender)
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_INSOMNIA) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
            / fightTrainerGetStatus(0, AI_ADDSUB_TUIKA_NEMURI_2,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    return value;
}

s32 fightTrainerAiWazaValueBakuretuPanti(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 fightType;
    u16 targetId;

    value = 0;
    fightType = fightFloor_GetFightType(0);
    targetId = fightTargetGetTragetPtrToRelativeHostSideFightTargetId(attacker, fightType);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_LOCK_ON) == 1
        && fightOutPokemonGetUserFightTargetIdJoutaiDataId(defender, JOUTAI_LOCK_ON) == targetId) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_BAKURETU_PANTI_1);
    }
    value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_BAKURETU_PANTI_2);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CONFUSION) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_OWN_TEMPO) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_BAKURETU_PANTI_4);
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_BAKURETU_PANTI_3);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_BAKURETU_PANTI_5);
    }
    return value;
}

s32 fightTrainerAiWazaValueDenjihou(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *allies[FIGHT_OUT_POKEMON_COUNT];
    s32 value;
    u16 fightType;
    u16 targetId;

    fightType = fightFloor_GetFightType(0);
    targetId = fightTargetGetTragetPtrToRelativeHostSideFightTargetId(attacker, fightType);
    fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_DENJIHOU_1);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_LOCK_ON) == 1
        && fightOutPokemonGetUserFightTargetIdJoutaiDataId(defender, JOUTAI_LOCK_ON) == targetId) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_DENJIHOU_2);
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_DENJIHOU_3);
    }
    if (!fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender)
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_LIMBER) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_DENJIHOU_4);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_DENJIHOU_5);
    }
    return value;
}

s32 fightTrainerAiWazaValueTuikaMahi(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    s32 wazaAddKoukaAvg;

    value = 0;
    wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
    value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
        / fightTrainerGetStatus(0, AI_ADDSUB_WAZA_VALUE_TUIKA_MAHI,
            FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_MAHI_1);
    }
    if (!fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender)
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_LIMBER) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
            / fightTrainerGetStatus(0, AI_ADDSUB_TUIKA_MAHI_2,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
            / fightTrainerGetStatus(0, AI_ADDSUB_TUIKA_MAHI_3,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_MAHI_3);
    }
    return value;
}

s32 fightTrainerAiWazaValueTuikaKoori(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    FightPokemon *party[FIGHT_AI_FIGHT_POKEMON_MAX];
    s32 value;
    s32 wazaAddKoukaAvg;
    u16 enemyCount;
    u16 partyCount;
    u16 i;
    u8 count;

    value = 0;
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    partyCount = fightFloorGetFightTrainerFightPokemonPtrAry(0, trainer, party,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    count = 0;
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, enemies[i]) == 1) {
            count++;
        }
    }
    value = fightTrainerAiAddValue(0, count
        * fightTrainerGetStatus(0, AI_ADDSUB_WAZA_VALUE_TUIKA_KOORI,
            FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_KOORI_1);
    }
    for (i = 0; i < partyCount; i++) {
        if (fightOutPokemon_GetMotoFightPokemonPtr(defender) == party[i]) {
            continue;
        }
        if (fightTrainerAiIsFightPokemonJoutaiDataId(trainer, party[i], JOUTAI_FREEZE) == 1) {
            wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
            value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_TUIKA_KOORI_2,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
            break;
        }
    }
    if (!fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender)
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_MAGMA_ARMOR) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
            / fightTrainerGetStatus(0, AI_ADDSUB_TUIKA_KOORI_3,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    count = 0;
    for (i = 0; i < enemyCount; i++) {
        if (!fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender)
            || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_MAGMA_ARMOR) == 1
            || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1
            || fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, defender, ZOKUSEI_DATA_ID_ICE) == 1) {
            count++;
        }
    }
    value = fightTrainerAiAddValue(value, count
        * fightTrainerGetStatus(0, AI_ADDSUB_TUIKA_KOORI_3,
            FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_SUBSTITUTE) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_KOORI_4);
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueBureizukikku(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FIGHT_SIDE *side;
    u8 abiCnt;

    value = 0;
    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    abiCnt = fightTrainerAiGetFightOutPokemonAbiCntSpeDef(trainer, defender);
    if (abiCnt > FIGHT_ABICNT_NEUTRAL) {
        value = fightTrainerAiAddValue(value, (abiCnt - FIGHT_ABICNT_NEUTRAL)
            * fightTrainerGetStatus(0, AI_ADDSUB_BUREIZUKIKKU_1,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_BUREIZUKIKKU_2);
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_BUREIZUKIKKU_3);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_FREEZE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_BUREIZUKIKKU_5);
    }
    if (!fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender)
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WATER_VEIL) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1
        || fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, defender, ZOKUSEI_DATA_ID_FIRE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_BUREIZUKIKKU_6);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_BUREIZUKIKKU_7);
    }
    if (fightSideIsJoutaiDataId(side, JOUTAI_LIGHT_SCREEN) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_BUREIZUKIKKU_4);
    }
    return value;
}

s32 fightTrainerAiWazaValueJikokaitou(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    s32 wazaAddKoukaAvg;

    value = 0;
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_FREEZE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_JIKOKAITOU_1);
    }
    wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
    value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
        / fightTrainerGetStatus(0, AI_ADDSUB_JIKOKAITOU_2,
            FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JIKOKAITOU_3);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_FREEZE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JIKOKAITOU_4);
    }
    if (!fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender)
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WATER_VEIL) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1
        || fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, defender, ZOKUSEI_DATA_ID_FIRE) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
            / fightTrainerGetStatus(0, AI_ADDSUB_JIKOKAITOU_5,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
            / fightTrainerGetStatus(0, AI_ADDSUB_JIKOKAITOU_6,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JIKOKAITOU_6);
    }
    return value;
}

s32 fightTrainerAiWazaValueHonoonouzu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u8 switchResult;
    u16 index;
    FIGHT_TRAINER *defenderTrainer;

    value = 0;
    switchResult = fightTrainerAiCheckFightFloorCheckFightActionFightOutPokemonIrekaeSelect(
        trainer, 0, defender, 0);
    defenderTrainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, defender);
    index = 0;
    if (fightTrainerSearchIrekaeFightPokemon(defenderTrainer, &index) == 0) {
        switchResult = SWITCH_UNAVAILABLE_NO_RESERVE;
    }
    if (switchResult == FIGHT_FLOOR_SWITCH_ALLOWED) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_HONOONOUZU_1);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HONOONOUZU_TARGET_POISON);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BAD_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HONOONOUZU_TARGET_BAD_POISON);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BURN) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HONOONOUZU_TARGET_BURN);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_LEECH_SEED) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HONOONOUZU_TARGET_LEECH_SEED);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CONFUSION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HONOONOUZU_TARGET_CONFUSION);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_INFATUATION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HONOONOUZU_TARGET_INFATUATION);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CURSE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HONOONOUZU_TARGET_CURSE);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_PERISH_SONG) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HONOONOUZU_TARGET_PERISH_SONG);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_FREEZE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HONOONOUZU_TARGET_FREEZE);
    }
    if (switchResult != FIGHT_FLOOR_SWITCH_ALLOWED) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HONOONOUZU_11);
    }
    return value;
}

s32 fightTrainerAiWazaValueIryokuHonoo(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    s32 value;
    u16 enemyCount;
    u8 i;
    u8 count;

    value = 0;
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    count = 0;
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, enemies[i]) == 1) {
            count++;
        }
    }
    value = fightTrainerAiAddValue(value, count
        * fightTrainerGetStatus(0, AI_ADDSUB_WAZA_VALUE_IRYOKU_HONOO,
            FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_IRYOKU_HONOO_1);
    }
    count = 0;
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_FREEZE) == 1) {
            count++;
        }
    }
    value = fightTrainerAiAddValue(value, count
        * fightTrainerGetStatus(0, AI_ADDSUB_IRYOKU_HONOO_2,
            FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    count = 0;
    for (i = 0; i < enemyCount; i++) {
        if (!fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, defender)
            || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WATER_VEIL) == 1
            || fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, defender, ZOKUSEI_DATA_ID_FIRE) == 1) {
            count++;
        }
    }
    value = fightTrainerAiAddValue(value, count
        * fightTrainerGetStatus(0, AI_ADDSUB_IRYOKU_HONOO_3,
            FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_SUBSTITUTE) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_IRYOKU_HONOO_4);
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueTuikouKonran(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    s32 wazaAddKoukaAvg;

    value = 0;
    wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
    value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
        / fightTrainerGetStatus(0, AI_ADDSUB_WAZA_VALUE_TUIKOU_KONRAN,
            FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKOU_KONRAN_1);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CONFUSION) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
            / fightTrainerGetStatus(0, AI_ADDSUB_TUIKOU_KONRAN_2,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_OWN_TEMPO) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
            / fightTrainerGetStatus(0, AI_ADDSUB_TUIKOU_KONRAN_3,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value, wazaAddKoukaAvg
            / fightTrainerGetStatus(0, AI_ADDSUB_TUIKOU_KONRAN_4,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKOU_KONRAN_4);
    }
    return value;
}

s32 fightTrainerAiWazaValueDorokake(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_WAZA_VALUE_DOROKAKE);
    if (fightTrainerAiGetFightOutPokemonAbiCntAvg(trainer, defender) == FIGHT_ABICNT_MIN) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_DOROKAKE_1);
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_CLEAR_BODY) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WHITE_SMOKE) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_KEEN_EYE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_DOROKAKE_2);
    }
    if (fightTrainerAiGetFightOutPokemonAbiCntAvg(trainer, defender) <= FIGHT_ABICNT_MODERATE_DROP_MAX) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_DOROKAKE_3);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_DOROKAKE_4);
    }
    return value;
}

s32 fightTrainerAiWazaValueTuikouMeityuuDaun(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    s32 wazaAddKoukaAvg;

    value = 0;
    wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
    value = fightTrainerAiAddValue(value,
        wazaAddKoukaAvg
            / fightTrainerGetStatus(0, AI_ADDSUB_WAZA_VALUE_TUIKOU_MEITYUU_DAUN,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_TUIKOU_MEITYUU_DAUN_1);
    }
    if (fightTrainerAiGetFightOutPokemonAbiCntAvg(trainer, defender) == FIGHT_ABICNT_MIN) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value,
            wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_TUIKOU_MEITYUU_DAUN_2,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_CLEAR_BODY) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WHITE_SMOKE) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_KEEN_EYE) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value,
            wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_TUIKOU_MEITYUU_DAUN_3,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value,
            wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_TUIKOU_MEITYUU_DAUN_4,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_TUIKOU_MEITYUU_DAUN_4);
    }
    return value;
}

s32 fightTrainerAiWazaValueTuikouTokubouDaun(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    s32 wazaAddKoukaAvg;

    value = 0;
    wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
    value = fightTrainerAiAddValue(value,
        wazaAddKoukaAvg
            / fightTrainerGetStatus(0, AI_ADDSUB_WAZA_VALUE_TUIKOU_TOKUBOU_DAUN,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_TUIKOU_TOKUBOU_DAUN_1);
    }
    if (fightTrainerAiGetFightOutPokemonAbiCntSpeDef(trainer, defender) == FIGHT_ABICNT_MIN) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value,
            wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_TUIKOU_TOKUBOU_DAUN_2,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_CLEAR_BODY) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WHITE_SMOKE) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value,
            wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_TUIKOU_TOKUBOU_DAUN_3,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value,
            wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_TUIKOU_TOKUBOU_DAUN_4,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_TUIKOU_TOKUBOU_DAUN_4);
    }
    return value;
}

s32 fightTrainerAiWazaValueTuikouTokukouDaun(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_WAZA_VALUE_TUIKOU_TOKUKOU_DAUN);
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_TUIKOU_TOKUKOU_DAUN_1);
    }
    if (fightTrainerAiGetFightOutPokemonAbiCntSpeAtk(trainer, defender) == FIGHT_ABICNT_MIN) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_TUIKOU_TOKUKOU_DAUN_2);
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_CLEAR_BODY) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WHITE_SMOKE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_TUIKOU_TOKUKOU_DAUN_3);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_TUIKOU_TOKUKOU_DAUN_4);
    }
    return value;
}

s32 fightTrainerAiWazaValueKogoerukaze(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *allies[FIGHT_OUT_POKEMON_COUNT];
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    s32 value;
    u16 allyCount;
    u16 enemyCount;
    u16 i;
    u16 j;
    FightOutPokemon *enemy;

    value = 0;
    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    for (i = 0; i < enemyCount; i++) {
        enemy = enemies[i];
        if (enemy == 0) {
            continue;
        }
        for (j = 0; j < allyCount; j++) {
            if (allies[j] == 0) {
                continue;
            }
            if (fightTrainerAiCmpFightOutPokemonSubayasa(trainer, enemy, allies[j]) > 0) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOGOERUKAZE_1);
            }
        }
    }
    if (enemyCount >= DOUBLE_BATTLE_SIDE_SIZE) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOGOERUKAZE_2);
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOGOERUKAZE_3);
    }
    for (i = 0; i < allyCount; i++) {
        FightOutPokemon *ally = allies[i];
        if (ally != 0 && fightTrainerAiCmpFightOutPokemonSubayasa(trainer, defender, ally) < 0) {
            break;
        }
    }
    const bool hasFasterAlly = i < allyCount;
    if (hasFasterAlly) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOGOERUKAZE_4);
    }
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, enemies[i], TOKUSEI_DATA_ID_CLEAR_BODY) == 1
            || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, enemies[i], TOKUSEI_DATA_ID_SHIELD_DUST) == 1
            || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, enemies[i], TOKUSEI_DATA_ID_WHITE_SMOKE) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOGOERUKAZE_5);
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_SUBSTITUTE) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOGOERUKAZE_6);
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueKanarazuSubayasaDaun(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *allies[FIGHT_OUT_POKEMON_COUNT];
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    s32 value;
    u16 allyCount;
    u16 i;

    value = 0;
    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    for (i = 0; i < allyCount; i++) {
        if (allies[i] == 0) {
            continue;
        }
        if (fightTrainerAiCmpFightOutPokemonSubayasa(trainer, defender, allies[i]) > 0) {
            value = fightTrainerAiAddValueByAddsubDataId(0, trainer,
                AI_ADDSUB_KANARAZU_SUBAYASA_DAUN_1);
            break;
        }
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_KANARAZU_SUBAYASA_DAUN_2);
    }
    if (fightTrainerAiGetFightOutPokemonAbiCntSubayasa(trainer, defender) == FIGHT_ABICNT_MIN) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_KANARAZU_SUBAYASA_DAUN_3);
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_CLEAR_BODY) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WHITE_SMOKE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_KANARAZU_SUBAYASA_DAUN_4);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_KANARAZU_SUBAYASA_DAUN_5);
    }
    return value;
}

s32 fightTrainerAiWazaValueTuikouSubayasaDaun(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *allies[FIGHT_OUT_POKEMON_COUNT];
    s32 value;
    s32 wazaAddKoukaAvg;
    u16 allyCount;
    u16 i;

    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    value = 0;
    wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
    value = fightTrainerAiAddValue(value,
        wazaAddKoukaAvg
            / fightTrainerGetStatus(0, AI_ADDSUB_WAZA_VALUE_TUIKOU_SUBAYASA_DAUN,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_TUIKOU_SUBAYASA_DAUN_1);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_PARALYSIS) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_TUIKOU_SUBAYASA_DAUN_2);
    }
    if (fightTrainerAiGetFightOutPokemonAbiCntSubayasa(trainer, defender) == FIGHT_ABICNT_MIN) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value,
            wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_TUIKOU_SUBAYASA_DAUN_3,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_CLEAR_BODY) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WHITE_SMOKE) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value,
            wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_TUIKOU_SUBAYASA_DAUN_4,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value,
            wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_TUIKA_SUBAYASA_DAUN,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_TUIKA_SUBAYASA_DAUN);
    }
    for (i = 0; i < allyCount; i++) {
        FightOutPokemon *ally = allies[i];
        if (ally != 0 && fightTrainerAiCmpFightOutPokemonSubayasa(trainer, defender, ally) > 0) {
            break;
        }
    }
    const bool hasSlowerAlly = i < allyCount;
    if (hasSlowerAlly) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value,
            wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_TUIKOU_SUBAYASA_DAUN_5,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_TUIKOU_SUBAYASA_DAUN_5);
    }
    return value;
}

s32 fightTrainerAiWazaValueTuikouBougyoDaun(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    s32 wazaAddKoukaAvg;

    value = 0;
    wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
    value = fightTrainerAiAddValue(value,
        wazaAddKoukaAvg
            / fightTrainerGetStatus(0, AI_ADDSUB_WAZA_VALUE_TUIKOU_BOUGYO_DAUN,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_TUIKOU_BOUGYO_DAUN_1);
    }
    if (fightTrainerAiGetFightOutPokemonAbiCntPhyDef(trainer, defender) == FIGHT_ABICNT_MIN) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value,
            wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_TUIKOU_BOUGYO_DAUN_2,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_CLEAR_BODY) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WHITE_SMOKE) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value,
            wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_TUIKOU_BOUGYO_DAUN_3,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value,
            wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_TUIKA_BOUGYO_DAUN,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
            AI_ADDSUB_TUIKA_BOUGYO_DAUN);
    }
    return value;
}

s32 fightTrainerAiWazaValueOororabiimu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    s32 wazaAddKoukaAvg;

    value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_OORORABIIMU_1);
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_OORORABIIMU_2);
    }
    if (fightTrainerAiGetFightOutPokemonAbiCntPhyAtk(trainer, defender) == FIGHT_ABICNT_MIN) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_OORORABIIMU_3);
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_CLEAR_BODY) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_WHITE_SMOKE) == 1
        || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_HYPER_CUTTER) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_OORORABIIMU_4);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(value,
            wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_OORORABIIMU_5,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_OORORABIIMU_5);
    }
    return value;
}

s32 fightTrainerAiWazaValueNekodamasi(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightOutPokemon_GetFightoutTurnCount(attacker) != FIGHTOUT_TURN_COUNT_EXPIRED) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_NEKODAMASI_1);
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_INNER_FOCUS) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NEKODAMASI_2);
    } else if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender, TOKUSEI_DATA_ID_SHIELD_DUST) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NEKODAMASI_2);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NEKODAMASI_3);
    }
    return value;
}

s32 fightTrainerAiWazaValueGoddobaado(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightTrainerAiCmpFightOutPokemonSubayasa(trainer, attacker, defender) > 0) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_GODDOBAADO_1);
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_GODDOBAADO_3);
        }
    }
    return fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_GODDOBAADO_2);
}

s32 fightTrainerAiWazaValueTuikaHirumi(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    s32 wazaAddKoukaAvg;

    value = 0;
    if (fightTrainerAiCmpFightOutPokemonSubayasa(trainer, attacker, defender) > 0) {
        wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
        value = fightTrainerAiAddValue(0,
            wazaAddKoukaAvg
                / fightTrainerGetStatus(0, AI_ADDSUB_WAZA_VALUE_TUIKA_HIRUMI,
                    FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_POISON) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_HIRUMI_1);
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BAD_POISON) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_HIRUMI_2);
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BURN) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_HIRUMI_3);
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_LEECH_SEED) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_HIRUMI_4);
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CURSE) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_HIRUMI_5);
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_PARALYSIS) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_HIRUMI_6);
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CONFUSION) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_HIRUMI_7);
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_INFATUATION) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_HIRUMI_8);
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_PERISH_SONG) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_HIRUMI_9);
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
            wazaAddKoukaAvg = fightTrainerAiGetWazaAddKoukaAvg(trainer, wazaDataId);
            value = fightTrainerAiAddValue(value,
                wazaAddKoukaAvg
                    / fightTrainerGetStatus(0, AI_ADDSUB_GODDOBAADO_3,
                        FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_HIRUMI_11);
        }
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TUIKA_HIRUMI_10);
    }
    return value;
}

s32 fightTrainerAiWazaValueJisin(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightPokemon *party[FIGHT_AI_FIGHT_POKEMON_MAX];
    FightOutPokemon *allies[FIGHT_OUT_POKEMON_COUNT];
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    s32 value;
    u16 allyCount;
    u16 zokuseiDataId;
    u16 lastUseWazaDataId;
    u16 nowHp;
    s32 damage;
    u16 i;

    value = 0;
    zokuseiDataId = fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataId, attacker);
    fightFloorGetFightTrainerFightPokemonPtrAry(0, trainer, party,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(trainer, allies[i], zokuseiDataId,
                fightTrainerAiGetWazaIryoku(trainer, wazaDataId)) == JOUTAI_MOVE_NO_EFFECT) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JISIN_1);
        }
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(trainer, allies[i], zokuseiDataId,
                fightTrainerAiGetWazaIryoku(trainer, wazaDataId)) == JOUTAI_MOVE_NOT_VERY_EFFECTIVE) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JISIN_2);
        }
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        const u16 wazaCount = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, allies[i],
            wazaDataIdAry, 0, FIGHT_AI_WAZA_CHECK_USABILITY);
        if (wazaCount != 0) {
            u16 moveIndex;

            for (moveIndex = 0; moveIndex < wazaCount; moveIndex++) {
                if (wazaDataIdAry[moveIndex] == WAZA_DATA_ID_PROTECT
                    || wazaDataIdAry[moveIndex] == WAZA_DATA_ID_DETECT
                    || wazaDataIdAry[moveIndex] == WAZA_DATA_ID_ENDURE) {
                    value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
                        AI_ADDSUB_JISIN_ALLY_CAN_PROTECT_DETECT_OR_ENDURE);
                    break;
                }
            }

            const bool foundProtectionMove = moveIndex < wazaCount;
            if (foundProtectionMove) {
                break;
            }
        }
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_PROTECT, 0) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JISIN_PROTECT_DETECT_OR_ENDURE_QUEUED);
    } else if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_DETECT, 0) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JISIN_PROTECT_DETECT_OR_ENDURE_QUEUED);
    } else if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_ENDURE, 0) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JISIN_PROTECT_DETECT_OR_ENDURE_QUEUED);
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JISIN_5);
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        lastUseWazaDataId = fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, allies[i]);
        if (lastUseWazaDataId == WAZA_DATA_ID_PROTECT
            || lastUseWazaDataId == WAZA_DATA_ID_DETECT
            || lastUseWazaDataId == WAZA_DATA_ID_ENDURE) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JISIN_7);
        }
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        nowHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, allies[i]);
        damage = fightTrainerAiWazaDoWazaDamageFunc(trainer, attacker, wazaDataId, allies[i], FIGHT_AI_DAMAGE_TARGET_SPECIFIED);
        if (nowHp <= damage) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JISIN_8);
        }
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, allies[i], JOUTAI_SUBSTITUTE) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JISIN_6);
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueSokubaku(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u8 switchResult;
    u16 index;
    FIGHT_TRAINER *defenderTrainer;

    value = 0;
    switchResult = fightTrainerAiCheckFightFloorCheckFightActionFightOutPokemonIrekaeSelect(
        trainer, 0, defender, 0);
    defenderTrainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, defender);
    index = 0;
    if (fightTrainerSearchIrekaeFightPokemon(defenderTrainer, &index) == 0) {
        switchResult = SWITCH_UNAVAILABLE_NO_RESERVE;
    }
    if (switchResult == FIGHT_FLOOR_SWITCH_ALLOWED) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_SOKUBAKU_1);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SOKUBAKU_2);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BAD_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SOKUBAKU_3);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BURN) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SOKUBAKU_4);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CONFUSION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SOKUBAKU_6);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_INFATUATION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SOKUBAKU_7);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CURSE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SOKUBAKU_8);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_PERISH_SONG) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SOKUBAKU_9);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_LEECH_SEED) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SOKUBAKU_5);
    }
    if (switchResult != FIGHT_FLOOR_SWITCH_ALLOWED) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SOKUBAKU_10);
    }
    return value;
}

s32 fightTrainerAiWazaValueKorogaru(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    s32 nowHpPercentage;

    value = 0;
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_DEFENSE_CURL) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_KOROGARU_1);
    }
    nowHpPercentage = fightTrainerAiGetFightOutPokemonNowHpPercentage(trainer, attacker);
    value = fightTrainerAiAddValue(value, nowHpPercentage
        / fightTrainerGetStatus(0, AI_ADDSUB_KOROGARU_2,
            FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    return fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOROGARU_3);
}

s32 fightTrainerAiWazaValueJibaku(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightPokemon *party[FIGHT_AI_FIGHT_POKEMON_MAX];
    FightOutPokemon *allies[FIGHT_OUT_POKEMON_COUNT];
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    s32 value;
    u16 typeId;
    u16 allyCount;
    u16 enemyCount;
    u16 i;
    u16 nowHp;
    u16 lastUseWazaDataId;
    s32 damage;
    u16 addsubDataId;

    value = 0;
    typeId = fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataId, attacker);
    fightFloorGetFightTrainerFightPokemonPtrAry(0, trainer, party,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    allyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(trainer, allies[i], typeId,
                fightTrainerAiGetWazaIryoku(trainer, wazaDataId)) == JOUTAI_MOVE_NO_EFFECT) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JIBAKU_1);
        }
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(trainer, allies[i], typeId,
                fightTrainerAiGetWazaIryoku(trainer, wazaDataId)) == JOUTAI_MOVE_NOT_VERY_EFFECTIVE) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JIBAKU_2);
        }
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        const u16 wazaCount = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, allies[i],
            wazaDataIdAry, 0, FIGHT_AI_WAZA_CHECK_USABILITY);
        if (wazaCount == 0) {
            continue;
        }

        u16 moveIndex;
        for (moveIndex = 0; moveIndex < wazaCount; moveIndex++) {
            if (wazaDataIdAry[moveIndex] == WAZA_DATA_ID_PROTECT
                || wazaDataIdAry[moveIndex] == WAZA_DATA_ID_DETECT
                || wazaDataIdAry[moveIndex] == WAZA_DATA_ID_ENDURE) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
                    AI_ADDSUB_JIBAKU_ALLY_CAN_PROTECT_DETECT_OR_ENDURE);
                break;
            }
        }
        const bool foundProtectionMove = moveIndex < wazaCount;
        if (foundProtectionMove) {
            break;
        }
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_PROTECT, 0) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JIBAKU_PROTECT_DETECT_OR_ENDURE_QUEUED);
    } else if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_DETECT, 0) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JIBAKU_PROTECT_DETECT_OR_ENDURE_QUEUED);
    } else if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED, WAZA_DATA_ID_ENDURE, 0) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JIBAKU_PROTECT_DETECT_OR_ENDURE_QUEUED);
    }
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_SUBSTITUTE) == 1) {
            static const u16 FIRST_ENUMERATED_OPPONENT = 0;
            if (i == FIRST_ENUMERATED_OPPONENT) {
                addsubDataId = AI_ADDSUB_JIBAKU_FIRST_OPPONENT_SUBSTITUTE;
            } else {
                addsubDataId = AI_ADDSUB_JIBAKU_LATER_OPPONENT_SUBSTITUTE;
            }
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, addsubDataId);
        }
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        lastUseWazaDataId = fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, allies[i]);
        if (lastUseWazaDataId == WAZA_DATA_ID_PROTECT
            || lastUseWazaDataId == WAZA_DATA_ID_DETECT
            || lastUseWazaDataId == WAZA_DATA_ID_ENDURE) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JIBAKU_8);
        }
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        nowHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, allies[i]);
        damage = fightTrainerAiWazaDoWazaDamageFunc(trainer, attacker, wazaDataId, allies[i], FIGHT_AI_DAMAGE_TARGET_SPECIFIED);
        if (nowHp <= damage) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JIBAKU_9);
        }
    }
    for (i = 0; i < allyCount; i++) {
        if (attacker == allies[i]) {
            continue;
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, allies[i], JOUTAI_SUBSTITUTE) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_JIBAKU_5);
        }
    }
    return value;
}

s32 fightTrainerAiWazaValueTobihaneru(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    u16 enemyCount;

    value = 0;
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_TOBIHANERU_1);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BAD_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_2);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BURN) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_3);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_PARALYSIS) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_4);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CONFUSION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_5);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_INFATUATION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_6);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CURSE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_7);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_PERISH_SONG) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_8);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_LEECH_SEED) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_9);
    }
    if (fightTrainerAiCmpFightOutPokemonSubayasa(trainer, attacker, defender) > 0) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_10);
    }
    value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_11);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_13);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_BAD_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_14);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_BURN) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_15);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_PARALYSIS) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_16);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_CONFUSION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_17);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_INFATUATION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_18);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_CURSE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_19);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_PERISH_SONG) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_20);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_LEECH_SEED) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_21);
    }
    for (u16 enemyIndex = 0; enemyIndex < enemyCount; enemyIndex++) {
        const u16 wazaCount = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer,
            enemies[enemyIndex], wazaDataIdAry, 0, FIGHT_AI_WAZA_SKIP_USABILITY_CHECK);
        if (wazaCount == 0) {
            continue;
        }
        u16 moveIndex;
        u8 foundCounterMove = 0;
        for (moveIndex = 0; moveIndex < wazaCount; moveIndex++) {
            if (fightTrainerAiCheckJoutaiKieWazaHitWazaDataId(trainer, JOUTAI_FLYING,
                    wazaDataIdAry[moveIndex]) != 1) {
                continue;
            }
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
                AI_ADDSUB_TOBIHANERU_ENEMY_HAS_COUNTER_MOVE);
            foundCounterMove = 1;
            break;
        }
        if (foundCounterMove == 1) {
            break;
        }
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_LOCK_ON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_23);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_SUBSTITUTE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TOBIHANERU_12);
    }
    return value;
}

s32 fightTrainerAiWazaValueSorawotobu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    u16 targetJoutaiDataId;
    u16 enemyCount;

    value = 0;
    targetJoutaiDataId = JOUTAI_NONE;
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_SORAWOTOBU_1);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BAD_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_2);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_BURN) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_3);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_PARALYSIS) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_4);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CONFUSION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_5);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_INFATUATION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_6);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_CURSE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_7);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_PERISH_SONG) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_8);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_LEECH_SEED) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_9);
    }
    if (fightTrainerAiCmpFightOutPokemonSubayasa(trainer, attacker, defender) > 0) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_10);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_11);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_BAD_POISON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_12);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_BURN) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_13);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_PARALYSIS) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_14);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_CONFUSION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_15);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_INFATUATION) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_16);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_CURSE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_17);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_PERISH_SONG) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_18);
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_LEECH_SEED) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_19);
    }
    if (wazaDataId == WAZA_DATA_ID_FLY || wazaDataId == WAZA_DATA_ID_BOUNCE) {
        targetJoutaiDataId = JOUTAI_FLYING;
    } else if (wazaDataId == WAZA_DATA_ID_DIG) {
        targetJoutaiDataId = JOUTAI_DIGGING;
    } else if (wazaDataId == WAZA_DATA_ID_DIVE) {
        targetJoutaiDataId = JOUTAI_DIVING;
    }
    for (u16 enemyIndex = 0; enemyIndex < enemyCount; enemyIndex++) {
        const u16 wazaCount = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer,
            enemies[enemyIndex], wazaDataIdAry, 0, FIGHT_AI_WAZA_SKIP_USABILITY_CHECK);
        if (wazaCount == 0) {
            continue;
        }
        u16 moveIndex;
        u8 foundCounterMove = 0;
        for (moveIndex = 0; moveIndex < wazaCount; moveIndex++) {
            if (fightTrainerAiCheckJoutaiKieWazaHitWazaDataId(trainer, targetJoutaiDataId,
                    wazaDataIdAry[moveIndex]) != 1) {
                continue;
            }
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer,
                AI_ADDSUB_SORAWOTOBU_ENEMY_HAS_COUNTER_MOVE);
            foundCounterMove = 1;
            break;
        }
        if (foundCounterMove == 1) {
            break;
        }
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_LOCK_ON) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SORAWOTOBU_21);
    }
    return value;
}

s32 fightTrainerAiWazaValueAbareru(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 soubiItemSoubiDataId;

    value = 0;
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, attacker,
            TOKUSEI_DATA_ID_OWN_TEMPO) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_ABARERU_1);
    }
    soubiItemSoubiDataId = fightTrainerAiGetFightOutPokemonSoubiItemSoubiDataId(trainer, attacker);
    if (soubiItemSoubiDataId == ITEM_SOUBI_DATA_CONFUSION
        || soubiItemSoubiDataId == ITEM_SOUBI_DATA_ALL_STATUS) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ABARERU_2);
    }
    value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ABARERU_4);
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED,
            WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ABARERU_3);
    }
    return value;
}

s32 fightTrainerAiWazaValueKyuusyuu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    static const u16 DRAIN_DAMAGE_DIVISOR = 2;

    u16 nowHp;
    s32 damage;
    s32 hpRate;
    s32 value;

    nowHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, attacker);
    damage = fightTrainerAiWazaDoWazaDamageFunc(trainer, attacker, wazaDataId, defender, FIGHT_AI_DAMAGE_TARGET_MOVE_RANGE);
    hpRate = damage / DRAIN_DAMAGE_DIVISOR * FIGHT_AI_RATE_PERCENT / nowHp;
    value = fightTrainerAiAddValue(0,
        hpRate / fightTrainerGetStatus(0, AI_ADDSUB_WAZA_VALUE_KYUUSYUU,
            FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED,
            WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KYUUSYUU_1);
    }
    if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, defender,
            TOKUSEI_DATA_ID_LIQUID_OOZE) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KYUUSYUU_2);
    }
    return value;
}

s32 fightTrainerAiWazaValueRokettoZutuki(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiAddValueByAddsubDataId(
        fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_WAZA_VALUE_ROKETTO_ZUTUKI),
        trainer, AI_ADDSUB_ROKETTO_ZUTUKI);
}

s32 fightTrainerAiWazaValueKamaitati(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FIGHT_SIDE *side;
    u8 abiCnt;

    value = 0;
    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    abiCnt = fightTrainerAiGetFightOutPokemonAbiCntPhyDef(trainer, defender);
    if (abiCnt > FIGHT_ABICNT_NEUTRAL) {
        value = fightTrainerAiAddValue(0, (abiCnt - FIGHT_ABICNT_NEUTRAL)
            * fightTrainerGetStatus(0, AI_ADDSUB_KAMAITATI_1,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KAMAITATI_3);
    if (fightSideIsJoutaiDataId(side, JOUTAI_REFLECT) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KAMAITATI_2);
    }
    return value;
}

s32 fightTrainerAiWazaValueKiaipanti(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    s32 value;
    u8 switchResult;
    u16 enemyCount;
    u16 i;

    value = 0;
    switchResult = fightTrainerAiCheckFightFloorCheckFightActionFightOutPokemonIrekaeSelect(
        trainer, 0, defender, 0);
    enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    if (fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, attacker)
            == WAZA_DATA_ID_REVENGE) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_KIAIPANTI_1);
    }
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_SLEEP) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KIAIPANTI_2);
            break;
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_FREEZE) == 1) {
            value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KIAIPANTI_3);
            break;
        }
    }
    value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KIAIPANTI_5);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_DROWSY) == 1
        && switchResult != FIGHT_FLOOR_SWITCH_ALLOWED) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KIAIPANTI_4);
    }
    return value;
}

s32 fightTrainerAiWazaValueAteminage(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u8 defenderEvasion;
    u8 attackerAccuracy;

    value = 0;
    defenderEvasion = fightTrainerAiGetFightOutPokemonAbiCntAvd(trainer, defender);
    if (defenderEvasion > FIGHT_ABICNT_NEUTRAL) {
        value = fightTrainerAiAddValue(value, (defenderEvasion - FIGHT_ABICNT_NEUTRAL)
            * fightTrainerGetStatus(0, AI_ADDSUB_ATEMINAGE_TARGET_EVASION_UP_STAGE,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    attackerAccuracy = fightTrainerAiGetFightOutPokemonAbiCntAvg(trainer, attacker);
    if (attackerAccuracy < FIGHT_ABICNT_NEUTRAL) {
        value = fightTrainerAiAddValue(value, (FIGHT_ABICNT_NEUTRAL - attackerAccuracy)
            * fightTrainerGetStatus(0, AI_ADDSUB_ATEMINAGE_OWN_ACCURACY_DOWN_STAGE,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    return fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ATEMINAGE);
}

s32 fightTrainerAiWazaValueRibenji(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u16 lastUseWazaDataId;

    value = 0;
    lastUseWazaDataId = fightTrainerAiGetFightOutPokemonLastUseWazaDataId(trainer, defender);
    if (lastUseWazaDataId != WAZA_DATA_ID_NONE
        && lastUseWazaDataId != WAZA_DATA_ID_INVALID
        && lastUseWazaDataId != WAZA_DATA_ID_SHADOW_SPECIAL
        && lastUseWazaDataId != WAZA_DATA_ID_NORMAL_END
        && fightTrainerAiIsWazaTypeId(trainer, lastUseWazaDataId, WAZA_TYPE_ID_IRYOKU) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_RIBENJI_1);
    }
    return fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_RIBENJI_2);
}

s32 fightTrainerAiWazaValueTokubetuYuusen(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    return fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_TOKUBETU_YUUSEN);
}

s32 fightTrainerAiWazaValueKouPuraioritii(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_WAZA_VALUE_KOU_PURAIORITII);
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED,
            WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KOU_PURAIORITII);
    }
    return value;
}

s32 fightTrainerAiWazaValueSpeKuritikaru(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FIGHT_SIDE *side;
    u8 abiCnt;

    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_SPE_KURITIKARU_1);
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED,
            WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SPE_KURITIKARU_2);
    }
    abiCnt = fightTrainerAiGetFightOutPokemonAbiCntSpeDef(trainer, defender);
    if (abiCnt > FIGHT_ABICNT_NEUTRAL) {
        value = fightTrainerAiAddValue(value, (abiCnt - FIGHT_ABICNT_NEUTRAL)
            * fightTrainerGetStatus(0, AI_ADDSUB_SPE_KURITIKARU_3,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightSideIsJoutaiDataId(side, JOUTAI_LIGHT_SCREEN) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SPE_KURITIKARU_4);
    }
    return value;
}

s32 fightTrainerAiWazaValuePhyKuritikaru(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    FIGHT_SIDE *side;
    u8 abiCnt;

    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_PHY_KURITIKARU_1);
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED,
            WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_PHY_KURITIKARU_2);
    }
    abiCnt = fightTrainerAiGetFightOutPokemonAbiCntPhyDef(trainer, defender);
    if (abiCnt > FIGHT_ABICNT_NEUTRAL) {
        value = fightTrainerAiAddValue(value, (abiCnt - FIGHT_ABICNT_NEUTRAL)
            * fightTrainerGetStatus(0, AI_ADDSUB_PHY_KURITIKARU_3,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightSideIsJoutaiDataId(side, JOUTAI_REFLECT) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_PHY_KURITIKARU_4);
    }
    return value;
}

s32 fightTrainerAiWazaValueHittyuu(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;
    u8 defenderEvasion;
    u8 attackerAccuracy;

    value = 0;
    defenderEvasion = fightTrainerAiGetFightOutPokemonAbiCntAvd(trainer, defender);
    if (defenderEvasion > FIGHT_ABICNT_NEUTRAL) {
        value = fightTrainerAiAddValue(value, (defenderEvasion - FIGHT_ABICNT_NEUTRAL)
            * fightTrainerGetStatus(0, AI_ADDSUB_HITTYUU_TARGET_EVASION_UP_STAGE,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    attackerAccuracy = fightTrainerAiGetFightOutPokemonAbiCntAvg(trainer, attacker);
    if (attackerAccuracy < FIGHT_ABICNT_NEUTRAL) {
        value = fightTrainerAiAddValue(value, (FIGHT_ABICNT_NEUTRAL - attackerAccuracy)
            * fightTrainerGetStatus(0, AI_ADDSUB_HITTYUU_OWN_ACCURACY_DOWN_STAGE,
                FIGHT_TRAINER_QUERY_AI_VALUE_ADDSUB_VALUE, 0));
    }
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED,
            WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HITTYUU);
    }
    return value;
}

s32 fightTrainerAiWazaValueTuujouIryoku(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    s32 value;

    value = 0;
    if (fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(0, trainer,
            FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED,
            WAZA_DATA_ID_HELPING_HAND, attacker) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(0, trainer, AI_ADDSUB_TUUJOU_IRYOKU);
    }
    return value;
}

s32 fightTrainerAiWazaValueNull(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
    u16 wazaDataId, FightOutPokemon *defender)
{
    return 0;
}

u8 _fightTrainerAiWazaValueAbiCntCheck(FIGHT_TRAINER *trainer, FightOutPokemon *pokemon,
    u8 abiCntMin, u8 abiCntMax)
{
    enum StatStageIndex {
        STAT_STAGE_PHYSICAL_ATTACK,
        STAT_STAGE_PHYSICAL_DEFENSE,
        STAT_STAGE_SPECIAL_ATTACK,
        STAT_STAGE_SPECIAL_DEFENSE,
        STAT_STAGE_SPEED,
        STAT_STAGE_ACCURACY,
        STAT_STAGE_EVASION,
        STAT_STAGE_COUNT
    };
    u8 abiCntAry[STAT_STAGE_COUNT];
    u8 i;

    abiCntAry[STAT_STAGE_PHYSICAL_ATTACK] = fightTrainerAiGetFightOutPokemonAbiCntPhyAtk(trainer, pokemon);
    abiCntAry[STAT_STAGE_PHYSICAL_DEFENSE] = fightTrainerAiGetFightOutPokemonAbiCntPhyDef(trainer, pokemon);
    abiCntAry[STAT_STAGE_SPECIAL_ATTACK] = fightTrainerAiGetFightOutPokemonAbiCntSpeAtk(trainer, pokemon);
    abiCntAry[STAT_STAGE_SPECIAL_DEFENSE] = fightTrainerAiGetFightOutPokemonAbiCntSpeDef(trainer, pokemon);
    abiCntAry[STAT_STAGE_SPEED] = fightTrainerAiGetFightOutPokemonAbiCntSubayasa(trainer, pokemon);
    abiCntAry[STAT_STAGE_ACCURACY] = fightTrainerAiGetFightOutPokemonAbiCntAvg(trainer, pokemon);
    abiCntAry[STAT_STAGE_EVASION] = fightTrainerAiGetFightOutPokemonAbiCntAvd(trainer, pokemon);
    for (i = 0; i < STAT_STAGE_COUNT; i++) {
        if (abiCntAry[i] >= abiCntMin && abiCntAry[i] <= abiCntMax) {
            return 1;
        }
    }
    return 0;
}
