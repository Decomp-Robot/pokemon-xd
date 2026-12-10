#include <types.h>
#include <fightFloor.h>
#include <fightPokemon.h>
#include <fightSeq.h>
#include <fightTarget.h>
#include <fightTrainerAi.h>
#include <fightWaza.h>
#include <pokemonDB.h>
#include <waza.h>
#include <app/tikei/tikeiBios.h>

s32 _fightTrainerAiWazaDamageFightPokemonNormal(FIGHT_TRAINER *trainer, u16 wazaDataId,
                                                FightOutPokemon *attacker, FightPokemon *defender);

void _fightTrainerAiWazaDamageFightPokemon203SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightPokemon *defender);
void _fightTrainerAiWazaDamageFightPokemon196SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightPokemon *defender);
void _fightTrainerAiWazaDamageFightPokemon190SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightPokemon *defender);
void _fightTrainerAiWazaDamageFightPokemon135SubPre(FIGHT_TRAINER *, u16, FightOutPokemon *attacker, FightPokemon *);
void _fightTrainerAiWazaDamageFightPokemon126SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightPokemon *defender);
void _fightTrainerAiWazaDamageFightPokemon123SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightPokemon *defender);
void _fightTrainerAiWazaDamageFightPokemon122SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightPokemon *defender);
void _fightTrainerAiWazaDamageFightPokemon121SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightPokemon *defender);
void _fightTrainerAiWazaDamageFightPokemon117SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightPokemon *defender);
void _fightTrainerAiWazaDamageFightPokemon099SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightPokemon *defender);
void _fightTrainerAiWazaDamageFightPokemon104SubPre1(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightPokemon *defender);
void _fightTrainerAiWazaDamageFightPokemon104SubPre2(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightPokemon *defender);
void _fightTrainerAiWazaDamageFightPokemon104SubPre3(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightPokemon *defender);


s32 fightTrainerAiWazaDamageFightPokemon217(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon216(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon215(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon214(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon213(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon212(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon211(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon210(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon209(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon002(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon208(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon207(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon206(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon205(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon204(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon203(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    u8 tenkouDataId = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, true);
    s32 damage = fightSeqGetWazaDamageHikaePokemon(trainer, wazaDataId, attacker, defender, false,
                                             _fightTrainerAiWazaDamageFightPokemon203SubPre, NULL);
    if (tenkouDataId != FIGHT_WEATHER_NONE) {
        damage *= 2;
    }
    return damage;
}

void _fightTrainerAiWazaDamageFightPokemon203SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightPokemon *defender) {
    u8 tenkouDataId = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, true);
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr(attacker);
    u16 zokuseiDataId;
    if (tenkouDataId == FIGHT_WEATHER_RAIN) {
        zokuseiDataId = ZOKUSEI_DATA_ID_WATER;
    } else if (tenkouDataId == FIGHT_WEATHER_SANDSTORM) {
        zokuseiDataId = ZOKUSEI_DATA_ID_ROCK;
    } else if (tenkouDataId == FIGHT_WEATHER_SUNLIGHT) {
        zokuseiDataId = ZOKUSEI_DATA_ID_FIRE;
    } else if (tenkouDataId == FIGHT_WEATHER_HAIL) {
        zokuseiDataId = ZOKUSEI_DATA_ID_ICE;
    } else {
        zokuseiDataId = ZOKUSEI_DATA_ID_NORMAL;
    }
    fightWaza_SetZokusei(waza, zokuseiDataId);
}

s32 fightTrainerAiWazaDamageFightPokemon202(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon201(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon200(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon004(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon199(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon198(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon197(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon196(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightSeqGetWazaDamageHikaePokemon(trainer, wazaDataId, attacker, defender, false,
                                       _fightTrainerAiWazaDamageFightPokemon196SubPre, NULL);
}

void _fightTrainerAiWazaDamageFightPokemon196SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightPokemon *defender) {
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr(attacker);
    u16 pokemonDataId = fightTrainerAiGetFightOutPokemonPokemonDataId(trainer, attacker);
    u16 iryoku = fightSeqGetKetaguriIryoku(pokemonDB_GetWeight(pokemonDataId));
    fightWaza_SetIryoku(waza, iryoku);
}

s32 fightTrainerAiWazaDamageFightPokemon195(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon194(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon193(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon192(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon191(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon190(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightSeqGetWazaDamageHikaePokemon(trainer, wazaDataId, attacker, defender, false,
                                       _fightTrainerAiWazaDamageFightPokemon190SubPre, NULL);
}

void _fightTrainerAiWazaDamageFightPokemon190SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightPokemon *defender) {
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr(attacker);
    u16 nowHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, attacker);
    u16 maxHp = fightTrainerAiGetFightOutPokemonMaxHp(trainer, attacker);
    u16 iryoku = fightWaza_GetIryoku(waza);
    iryoku = iryoku * nowHp / maxHp;
    if (iryoku == 0) {
        iryoku = 1;
    }
    fightWaza_SetIryoku(waza, iryoku);
}

s32 fightTrainerAiWazaDamageFightPokemon189(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    s32 attackerHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, attacker);
    s32 defenderHp = pokemon_GetHp(fightPokemon_GetPokemonBuffPtr(defender));
    return attackerHp >= defenderHp ? 0 : defenderHp - attackerHp;
}

s32 fightTrainerAiWazaDamageFightPokemon188(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon187(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon186(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon185(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon184(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon183(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon182(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon181(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon180(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon179(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon178(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon177(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon176(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon175(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon174(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon173(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    u32 wazaSeqId;
    u16 tikeiWazaDataId = tikeiDataBiosGetWazaId(fightFloor_GetTikeiDataId(0));
    wazaSeqId = wazaDB_GetSeqId(wazaDataId);
    u32 tikeiWazaSeqId = wazaDB_GetSeqId(tikeiWazaDataId);
    if (tikeiWazaSeqId != wazaSeqId) {
        return fightTrainerAiWazaDoWazaDamageFightPokemonFunc(trainer, attacker, tikeiWazaDataId, defender, 1);
    }
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon172(FIGHT_TRAINER *, FightOutPokemon *, u16, FightPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon171(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon170(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon169(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    s32 damage = _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
    if (fightTrainerAiIsFightOutPokemonJoutaiKaragenki(trainer, attacker) == 1) {
        damage *= 2;
    }
    return damage;
}

s32 fightTrainerAiWazaDamageFightPokemon168(FIGHT_TRAINER *, FightOutPokemon *, u16, FightPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon167(FIGHT_TRAINER *, FightOutPokemon *, u16, FightPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon166(FIGHT_TRAINER *, FightOutPokemon *, u16, FightPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon165(FIGHT_TRAINER *, FightOutPokemon *, u16, FightPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon164(FIGHT_TRAINER *, FightOutPokemon *, u16, FightPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon162(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16, FightPokemon *) {
    s16 stockpileCount = 1;
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_STOCKPILE) == 1) {
        stockpileCount = fightOutPokemonGetCountAsJoutaiDataId(attacker, JOUTAI_STOCKPILE);
    }
    s16 remainingCount = joutaiDataBiosGetMaxCount(JOUTAI_STOCKPILE) - stockpileCount;
    if (remainingCount < 0) {
        remainingCount = 0;
    }
    remainingCount = 1 << remainingCount;
    return -(fightTrainerAiGetFightOutPokemonMaxHp(trainer, attacker) / remainingCount);
}

s32 fightTrainerAiWazaDamageFightPokemon161(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    s16 stockpileCount = 1;
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_STOCKPILE) == 1) {
        stockpileCount = fightOutPokemonGetCountAsJoutaiDataId(attacker, JOUTAI_STOCKPILE);
    }
    s32 damage = _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
    return stockpileCount * damage;
}

s32 fightTrainerAiWazaDamageFightPokemon160(FIGHT_TRAINER *, FightOutPokemon *, u16, FightPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon159(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon158(FIGHT_TRAINER *, FightOutPokemon *, u16, FightPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon157(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16, FightPokemon *) {
    s32 damage = fightTrainerAiGetFightOutPokemonMaxHp(trainer, attacker) / 2;
    return -damage;
}

s32 fightTrainerAiWazaDamageFightPokemon156(FIGHT_TRAINER *, FightOutPokemon *, u16, FightPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon155(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon154(FIGHT_TRAINER *trainer, FightOutPokemon *,
                                u16 wazaDataId, FightPokemon *defender) {
    FightPokemon *pokemonArray[FIGHT_AI_FIGHT_POKEMON_MAX];
    s32 totalDamage = 0;
    u16 pokemonCount = fightFloorGetFightTrainerFightPokemonPtrAry(NULL, trainer, pokemonArray,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    for (u16 i = 0; i < pokemonCount; i++) {
        u16 attackerDataId = fightTrainerAiGetFightPokemonPokemonDataId(trainer, pokemonArray[i]);
        u8 attackerLevel = fightTrainerAiGetFightPokemonLevel(trainer, pokemonArray[i]);
        u16 defenderDataId = fightTrainerAiGetFightPokemonPokemonDataId(trainer, defender);
        u8 defenderLevel = fightTrainerAiGetFightPokemonLevel(trainer, defender);
        totalDamage += fightSeqGetHukuroDatakiDamage(wazaDataId, attackerDataId, attackerLevel,
                                                     defenderDataId, defenderLevel);
    }
    return totalDamage;
}

s32 fightTrainerAiWazaDamageFightPokemon153(FIGHT_TRAINER *, FightOutPokemon *, u16, FightPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon152(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon151(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon039(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon150(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon149(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon148(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    s32 damage;
    u16 iryoku = fightTrainerAiGetWazaIryoku(trainer, wazaDataId);
    u16 zokuseiDataId = fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataId, attacker);
    FIGHT_SIDE *defenderSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    damage = fightSeqWazaDamageCalcHikaePokemon(attacker, defender, defenderSide, wazaDataId, iryoku, zokuseiDataId);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_HELPING_HAND) == 1) {
        damage = damage * 15 / 10;
    }
    return damage;
}

s32 fightTrainerAiWazaDamageFightPokemon147(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon146(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon145(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon039(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon144(FIGHT_TRAINER *, FightOutPokemon *, u16, FightPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon143(FIGHT_TRAINER *, FightOutPokemon *, u16, FightPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon142(FIGHT_TRAINER *, FightOutPokemon *, u16, FightPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon140(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon139(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon138(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon137(FIGHT_TRAINER *, FightOutPokemon *, u16, FightPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon136(FIGHT_TRAINER *, FightOutPokemon *, u16, FightPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon135(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightSeqGetWazaDamageHikaePokemon(trainer, wazaDataId, attacker, defender, false,
                                       _fightTrainerAiWazaDamageFightPokemon135SubPre, NULL);
}

void _fightTrainerAiWazaDamageFightPokemon135SubPre(FIGHT_TRAINER *, u16, FightOutPokemon *attacker,
                                         FightPokemon *) {
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr(attacker);
    Pokemon *pokemon = fightOutPokemonGetPokemonPtr(attacker);
    u16 iryoku;
    u16 zokusei;
    pokemonGetMezamerupower(pokemon, &iryoku, &zokusei);
    fightWaza_SetIryoku(waza, iryoku);
    fightWaza_SetZokusei(waza, zokusei);
}

s32 fightTrainerAiWazaDamageFightPokemon134(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon132(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon133(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon132(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon132(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    s32 damage;
    u8 tenkouDataId = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, NULL, 1);

    if (tenkouDataId == FIGHT_WEATHER_NONE) {
        damage = fightTrainerAiGetFightOutPokemonMaxHp(trainer, attacker) / 2;
    } else if (tenkouDataId == FIGHT_WEATHER_SUNLIGHT) {
        damage = fightTrainerAiGetFightOutPokemonMaxHp(trainer, attacker) * 20 / 30;
    } else {
        damage = fightTrainerAiGetFightOutPokemonMaxHp(trainer, attacker) / 4;
    }
    return -damage;
}

s32 fightTrainerAiWazaDamageFightPokemon130(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return 20;
}

s32 fightTrainerAiWazaDamageFightPokemon129(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon128(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    s32 damage = _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
    damage *= 2;
    return damage;
}

s32 fightTrainerAiWazaDamageFightPokemon127(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon126(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightSeqGetWazaDamageHikaePokemon(trainer, wazaDataId, attacker, defender, false,
                                       _fightTrainerAiWazaDamageFightPokemon126SubPre, NULL);
}

void _fightTrainerAiWazaDamageFightPokemon126SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                        FightPokemon *defender) {
    fightWaza_SetIryoku(fightOutPokemon_GetFightWazaPtr(attacker), 70);
}

s32 fightTrainerAiWazaDamageFightPokemon125(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon124(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon123(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightSeqGetWazaDamageHikaePokemon(trainer, wazaDataId, attacker, defender, false,
                                       _fightTrainerAiWazaDamageFightPokemon123SubPre, NULL);
}

void _fightTrainerAiWazaDamageFightPokemon123SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                        FightPokemon *defender) {
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr(attacker);
    u16 iryoku = fightWaza_GetIryoku(waza);

    iryoku = fightSeqGetYatuatariIryoku(fightTrainerAiGetFightOutPokemonFriend(trainer, attacker));
    fightWaza_SetIryoku(waza, iryoku);
}

s32 fightTrainerAiWazaDamageFightPokemon122(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightSeqGetWazaDamageHikaePokemon(trainer, wazaDataId, attacker, defender, false,
                                       _fightTrainerAiWazaDamageFightPokemon122SubPre, NULL);
}

void _fightTrainerAiWazaDamageFightPokemon122SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                        FightPokemon *defender) {
    fightWaza_SetIryoku(fightOutPokemon_GetFightWazaPtr(attacker), 40);
}

s32 fightTrainerAiWazaDamageFightPokemon121(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightSeqGetWazaDamageHikaePokemon(trainer, wazaDataId, attacker, defender, false,
                                       _fightTrainerAiWazaDamageFightPokemon121SubPre, NULL);
}

void _fightTrainerAiWazaDamageFightPokemon121SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                        FightPokemon *defender) {
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr(attacker);
    u16 iryoku = fightWaza_GetIryoku(waza);

    iryoku = fightSeqGetOngaesiIryoku(fightTrainerAiGetFightOutPokemonFriend(trainer, attacker));
    fightWaza_SetIryoku(waza, iryoku);
}

s32 fightTrainerAiWazaDamageFightPokemon120(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon119(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon118(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon117(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightSeqGetWazaDamageHikaePokemon(trainer, wazaDataId, attacker, defender, false,
                                       _fightTrainerAiWazaDamageFightPokemon117SubPre, NULL);
}

void _fightTrainerAiWazaDamageFightPokemon117SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                        FightPokemon *defender) {
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr(attacker);
    u16 iryoku = fightWaza_GetIryoku(waza);

    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_DEFENSE_CURL) == 1) {
        iryoku *= 2;
    }
    fightWaza_SetIryoku(waza, iryoku);
}

s32 fightTrainerAiWazaDamageFightPokemon116(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon115(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon114(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon113(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon112(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon111(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon109(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon108(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon107(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon106(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon105(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon104(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightPokemon *defender) {
    s32 damage = fightSeqGetWazaDamageHikaePokemon(trainer, wazaDataId, attacker, defender, false,
                                             _fightTrainerAiWazaDamageFightPokemon104SubPre1, NULL);

    damage += fightSeqGetWazaDamageHikaePokemon(trainer, wazaDataId, attacker, defender, false,
                                          _fightTrainerAiWazaDamageFightPokemon104SubPre2, NULL);
    damage += fightSeqGetWazaDamageHikaePokemon(trainer, wazaDataId, attacker, defender, false,
                                          _fightTrainerAiWazaDamageFightPokemon104SubPre3, NULL);
    return damage;
}

void _fightTrainerAiWazaDamageFightPokemon104SubPre3(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                         FightPokemon *defender) {
    fightWaza_SetIryoku(fightOutPokemon_GetFightWazaPtr(attacker), 30);
}

void _fightTrainerAiWazaDamageFightPokemon104SubPre2(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                         FightPokemon *defender) {
    fightWaza_SetIryoku(fightOutPokemon_GetFightWazaPtr(attacker), 20);
}

void _fightTrainerAiWazaDamageFightPokemon104SubPre1(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                         FightPokemon *defender) {
    fightWaza_SetIryoku(fightOutPokemon_GetFightWazaPtr(attacker), 10);
}

s32 fightTrainerAiWazaDamageFightPokemon103(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon102(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon101(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    u16 defenderHp = pokemon_GetHp(fightPokemon_GetPokemonBuffPtr(defender));
    s32 damage = _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
    if (defenderHp <= damage) {
        damage = defenderHp - 1;
    }
    return damage;
}

s32 fightTrainerAiWazaDamageFightPokemon100(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 5;
}

s32 fightTrainerAiWazaDamageFightPokemon099(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightSeqGetWazaDamageHikaePokemon(trainer, wazaDataId, attacker, defender, false, _fightTrainerAiWazaDamageFightPokemon099SubPre, NULL);
}

void _fightTrainerAiWazaDamageFightPokemon099SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightPokemon *defender) {
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr(attacker);
    u16 nowHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, attacker);
    u16 maxHp = fightTrainerAiGetFightOutPokemonMaxHp(trainer, attacker);
    u8 iryoku = fightSeqGetJitabataIryoku(nowHp, maxHp);
    fightWaza_SetIryoku(waza, iryoku);
}

s32 fightTrainerAiWazaDamageFightPokemon098(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return pokemon_GetHp(fightPokemon_GetPokemonBuffPtr(defender));
}

s32 fightTrainerAiWazaDamageFightPokemon097(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon095(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon094(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon093(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon092(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon091(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    s32 attackerHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, attacker);
    s32 defenderHp = pokemon_GetHp(fightPokemon_GetPokemonBuffPtr(defender));
    return defenderHp - (attackerHp + defenderHp) / 2;
}

s32 fightTrainerAiWazaDamageFightPokemon090(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon089(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon088(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiGetFightOutPokemonLevel(trainer, attacker);
}

s32 fightTrainerAiWazaDamageFightPokemon087(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiGetFightOutPokemonLevel(trainer, attacker);
}

s32 fightTrainerAiWazaDamageFightPokemon086(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon085(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon084(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon083(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon082(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon081(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon080(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon079(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon078(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon077(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    s32 damage = _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
    damage *= 2;
    return damage;
}

s32 fightTrainerAiWazaDamageFightPokemon076(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon075(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon039(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon073(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon072(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon071(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon070(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon069(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon068(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon067(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon066(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon065(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon062(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon060(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon059(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon058(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon057(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon054(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon053(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon052(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon051(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon050(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon049(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon048(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon047(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon046(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon045(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon044(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    s32 damage = _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
    damage *= 2;
    return damage;
}

s32 fightTrainerAiWazaDamageFightPokemon043(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon042(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon041(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 40;
}

s32 fightTrainerAiWazaDamageFightPokemon040(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon039(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon038(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return pokemon_GetHp(fightPokemon_GetPokemonBuffPtr(defender));
}

s32 fightTrainerAiWazaDamageFightPokemon037(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return -fightTrainerAiGetFightOutPokemonMaxHp(trainer, attacker);
}

s32 fightTrainerAiWazaDamageFightPokemon036(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon035(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon034(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon033(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon032(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    s32 damage = fightTrainerAiGetFightOutPokemonMaxHp(trainer, attacker) / 2;
    return -damage;
}

s32 fightTrainerAiWazaDamageFightPokemon031(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon030(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon029(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    s32 damage = _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
    damage *= 3;
    return damage;
}

s32 fightTrainerAiWazaDamageFightPokemon028(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon027(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon026(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon025(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon024(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon023(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon020(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon019(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon018(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon017(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon016(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon013(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon011(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon010(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon009(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender) {
    return 0;
}

extern "C" {

s32 fightTrainerAiWazaDamageFightPokemon008(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender)
{
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon007(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender)
{
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon006(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender)
{
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon005(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender)
{
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon004(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender)
{
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon003(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender)
{
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon002(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender)
{
    return fightTrainerAiWazaDamageFightPokemon000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamageFightPokemon001(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender)
{
    return 0;
}

s32 fightTrainerAiWazaDamageFightPokemon000(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender)
{
    return _fightTrainerAiWazaDamageFightPokemonNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamageFightPokemonNull(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightPokemon *defender)
{
    return 0;
}

}

s32 _fightTrainerAiWazaDamageFightPokemonNormal(FIGHT_TRAINER *trainer, u16 wazaDataId,
                                                FightOutPokemon *attacker, FightPokemon *defender)
{
    const u8 criticalFlag = false;
    return fightSeqGetWazaDamageHikaePokemon(trainer, wazaDataId, attacker, defender, criticalFlag, NULL, NULL);
}
