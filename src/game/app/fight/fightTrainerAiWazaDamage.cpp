#include <fightFloor.h>
#include <fightSeq.h>
#include <fightTarget.h>
#include <fightTrainerAi.h>
#include <fightWaza.h>
#include <pokemonDB.h>
#include <waza.h>
#include <app/tikei/tikeiBios.h>

s32 _fightTrainerAiWazaDamageNormal(FIGHT_TRAINER *trainer, u16 wazaDataId,
                                    FightOutPokemon *attacker,
                                    FightOutPokemon *defender);

void _fightTrainerAiWazaDamage203SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightOutPokemon *defender);
void _fightTrainerAiWazaDamage196SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightOutPokemon *defender);
void _fightTrainerAiWazaDamage190SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightOutPokemon *defender);
void _fightTrainerAiWazaDamage135SubPre(FIGHT_TRAINER *, u16, FightOutPokemon *attacker, FightOutPokemon *);
void _fightTrainerAiWazaDamage126SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightOutPokemon *defender);
void _fightTrainerAiWazaDamage123SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightOutPokemon *defender);
void _fightTrainerAiWazaDamage122SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightOutPokemon *defender);
void _fightTrainerAiWazaDamage121SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightOutPokemon *defender);
void _fightTrainerAiWazaDamage117SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightOutPokemon *defender);
void _fightTrainerAiWazaDamage099SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightOutPokemon *defender);

s32 fightTrainerAiWazaDamage217(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage216(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage215(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage214(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage213(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage212(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage211(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage210(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage209(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage002(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage208(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage207(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage206(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage205(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage204(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage203(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    u8 tenkouDataId = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, true);
    s32 damage = fightSeqGetNromalWazaDamage(trainer, wazaDataId, attacker, defender, false, false,
                                             _fightTrainerAiWazaDamage203SubPre, NULL);
    if (tenkouDataId != FIGHT_WEATHER_NONE) {
        damage *= 2;
    }
    return damage;
}

void _fightTrainerAiWazaDamage203SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightOutPokemon *defender) {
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

s32 fightTrainerAiWazaDamage202(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage201(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage200(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage004(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage199(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage198(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage197(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage196(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightSeqGetNromalWazaDamage(trainer, wazaDataId, attacker, defender, false, false,
                                       _fightTrainerAiWazaDamage196SubPre, NULL);
}

void _fightTrainerAiWazaDamage196SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightOutPokemon *defender) {
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr(attacker);
    u16 pokemonDataId = fightTrainerAiGetFightOutPokemonPokemonDataId(trainer, attacker);
    u16 iryoku = fightSeqGetKetaguriIryoku(pokemonDB_GetWeight(pokemonDataId));
    fightWaza_SetIryoku(waza, iryoku);
}

s32 fightTrainerAiWazaDamage195(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage194(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage193(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage192(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage191(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage190(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightSeqGetNromalWazaDamage(trainer, wazaDataId, attacker, defender, false, false,
                                       _fightTrainerAiWazaDamage190SubPre, NULL);
}

void _fightTrainerAiWazaDamage190SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightOutPokemon *defender) {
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

s32 fightTrainerAiWazaDamage189(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    s32 attackerHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, attacker);
    s32 defenderHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, defender);
    return attackerHp >= defenderHp ? 0 : defenderHp - attackerHp;
}

s32 fightTrainerAiWazaDamage188(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage187(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage186(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamage185(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamage184(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage183(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage182(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage181(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage180(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage179(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage178(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage177(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage176(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage175(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage174(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage173(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    u32 wazaSeqId;
    u16 tikeiWazaDataId = tikeiDataBiosGetWazaId(fightFloor_GetTikeiDataId(0));
    wazaSeqId = wazaDB_GetSeqId(wazaDataId);
    u32 tikeiWazaSeqId = wazaDB_GetSeqId(tikeiWazaDataId);
    if (tikeiWazaSeqId != wazaSeqId) {
        return fightTrainerAiWazaDoWazaDamageFunc(trainer, attacker, tikeiWazaDataId, defender, 1);
    }
    return 0;
}

s32 fightTrainerAiWazaDamage172(FIGHT_TRAINER *, FightOutPokemon *, u16, FightOutPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamage171(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    s32 damage = _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_PARALYSIS) == 1) {
        damage *= 2;
    }
    return damage;
}

s32 fightTrainerAiWazaDamage170(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage169(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    s32 damage = _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
    if (fightTrainerAiIsFightOutPokemonJoutaiKaragenki(trainer, attacker) == 1) {
        damage *= 2;
    }
    return damage;
}

s32 fightTrainerAiWazaDamage168(FIGHT_TRAINER *, FightOutPokemon *, u16, FightOutPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamage167(FIGHT_TRAINER *, FightOutPokemon *, u16, FightOutPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamage166(FIGHT_TRAINER *, FightOutPokemon *, u16, FightOutPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamage165(FIGHT_TRAINER *, FightOutPokemon *, u16, FightOutPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamage164(FIGHT_TRAINER *, FightOutPokemon *, u16, FightOutPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamage162(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16, FightOutPokemon *) {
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

s32 fightTrainerAiWazaDamage161(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    s16 stockpileCount = 1;
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_STOCKPILE) == 1) {
        stockpileCount = fightOutPokemonGetCountAsJoutaiDataId(attacker, JOUTAI_STOCKPILE);
    }
    s32 damage = _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
    return stockpileCount * damage;
}

s32 fightTrainerAiWazaDamage160(FIGHT_TRAINER *, FightOutPokemon *, u16, FightOutPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamage159(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamage158(FIGHT_TRAINER *, FightOutPokemon *, u16, FightOutPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamage157(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16, FightOutPokemon *) {
    s32 damage = fightTrainerAiGetFightOutPokemonMaxHp(trainer, attacker) / 2;
    return -damage;
}

s32 fightTrainerAiWazaDamage156(FIGHT_TRAINER *, FightOutPokemon *, u16, FightOutPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamage155(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
}


s32 fightTrainerAiWazaDamage154(FIGHT_TRAINER *trainer, FightOutPokemon *,
                                u16 wazaDataId, FightOutPokemon *defender) {
    FightPokemon *pokemonArray[FIGHT_AI_FIGHT_POKEMON_MAX];
    s32 totalDamage = 0;
    u16 pokemonCount = fightFloorGetFightTrainerFightPokemonPtrAry(NULL, trainer, pokemonArray,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    for (u16 i = 0; i < pokemonCount; i++) {
        u16 attackerDataId = fightTrainerAiGetFightPokemonPokemonDataId(trainer, pokemonArray[i]);
        u8 attackerLevel = fightTrainerAiGetFightPokemonLevel(trainer, pokemonArray[i]);
        u16 defenderDataId = fightTrainerAiGetFightOutPokemonPokemonDataId(trainer, defender);
        u8 defenderLevel = fightTrainerAiGetFightOutPokemonLevel(trainer, defender);
        totalDamage += fightSeqGetHukuroDatakiDamage(wazaDataId, attackerDataId, attackerLevel,
                                                     defenderDataId, defenderLevel);
    }
    return totalDamage;
}

s32 fightTrainerAiWazaDamage153(FIGHT_TRAINER *, FightOutPokemon *, u16, FightOutPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamage152(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage151(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage039(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage150(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    s32 damage = _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_MINIMIZE) == 1) {
        damage *= 2;
    }
    return damage;
}

s32 fightTrainerAiWazaDamage149(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    s32 damage = _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_FLYING) == 1) {
        damage *= 2;
    }
    return damage;
}

s32 fightTrainerAiWazaDamage148(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    s32 damage;
    u16 iryoku = fightTrainerAiGetWazaIryoku(trainer, wazaDataId);
    u16 zokuseiDataId = fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataId, attacker);
    FIGHT_SIDE *defenderSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    damage = fightSeqWazaDamageCalc(attacker, defender, defenderSide, wazaDataId, iryoku, zokuseiDataId);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_HELPING_HAND) == 1) {
        damage = damage * 15 / 10;
    }
    return damage;
}

s32 fightTrainerAiWazaDamage147(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    s32 damage = _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_DIGGING) == 1) {
        damage *= 2;
    }
    return damage;
}

s32 fightTrainerAiWazaDamage146(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    s32 damage = _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_FLYING) == 1) {
        damage *= 2;
    }
    return damage;
}

s32 fightTrainerAiWazaDamage145(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage039(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage144(FIGHT_TRAINER *, FightOutPokemon *, u16, FightOutPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamage143(FIGHT_TRAINER *, FightOutPokemon *, u16, FightOutPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamage142(FIGHT_TRAINER *, FightOutPokemon *, u16, FightOutPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamage140(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage139(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage138(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage137(FIGHT_TRAINER *, FightOutPokemon *, u16, FightOutPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamage136(FIGHT_TRAINER *, FightOutPokemon *, u16, FightOutPokemon *) {
    return 0;
}

s32 fightTrainerAiWazaDamage135(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightSeqGetNromalWazaDamage(trainer, wazaDataId, attacker, defender, false, false,
                                       _fightTrainerAiWazaDamage135SubPre, NULL);
}

void _fightTrainerAiWazaDamage135SubPre(FIGHT_TRAINER *, u16, FightOutPokemon *attacker,
                                         FightOutPokemon *) {
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr(attacker);
    Pokemon *pokemon = fightOutPokemonGetPokemonPtr(attacker);
    u16 iryoku;
    u16 zokusei;
    pokemonGetMezamerupower(pokemon, &iryoku, &zokusei);
    fightWaza_SetIryoku(waza, iryoku);
    fightWaza_SetZokusei(waza, zokusei);
}
void _fightTrainerAiWazaDamage104SubPre1(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                         FightOutPokemon *defender);
void _fightTrainerAiWazaDamage104SubPre2(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                         FightOutPokemon *defender);
void _fightTrainerAiWazaDamage104SubPre3(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                         FightOutPokemon *defender);

s32 fightTrainerAiWazaDamage134(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage132(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage133(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage132(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage132(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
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

s32 fightTrainerAiWazaDamage130(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return 20;
}

s32 fightTrainerAiWazaDamage129(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage128(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamage127(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage126(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightSeqGetNromalWazaDamage(trainer, wazaDataId, attacker, defender, false, false,
                                       _fightTrainerAiWazaDamage126SubPre, NULL);
}

void _fightTrainerAiWazaDamage126SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                        FightOutPokemon *defender) {
    fightWaza_SetIryoku(fightOutPokemon_GetFightWazaPtr(attacker), 70);
}

s32 fightTrainerAiWazaDamage125(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage124(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage123(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightSeqGetNromalWazaDamage(trainer, wazaDataId, attacker, defender, false, false,
                                       _fightTrainerAiWazaDamage123SubPre, NULL);
}

void _fightTrainerAiWazaDamage123SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                        FightOutPokemon *defender) {
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr(attacker);
    u16 iryoku = fightWaza_GetIryoku(waza);

    iryoku = fightSeqGetYatuatariIryoku(fightTrainerAiGetFightOutPokemonFriend(trainer, attacker));
    fightWaza_SetIryoku(waza, iryoku);
}

s32 fightTrainerAiWazaDamage122(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightSeqGetNromalWazaDamage(trainer, wazaDataId, attacker, defender, false, false,
                                       _fightTrainerAiWazaDamage122SubPre, NULL);
}

void _fightTrainerAiWazaDamage122SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                        FightOutPokemon *defender) {
    fightWaza_SetIryoku(fightOutPokemon_GetFightWazaPtr(attacker), 40);
}

s32 fightTrainerAiWazaDamage121(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightSeqGetNromalWazaDamage(trainer, wazaDataId, attacker, defender, false, false,
                                       _fightTrainerAiWazaDamage121SubPre, NULL);
}

void _fightTrainerAiWazaDamage121SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                        FightOutPokemon *defender) {
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr(attacker);
    u16 iryoku = fightWaza_GetIryoku(waza);

    iryoku = fightSeqGetOngaesiIryoku(fightTrainerAiGetFightOutPokemonFriend(trainer, attacker));
    fightWaza_SetIryoku(waza, iryoku);
}

s32 fightTrainerAiWazaDamage120(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage119(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamage118(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage117(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightSeqGetNromalWazaDamage(trainer, wazaDataId, attacker, defender, false, false,
                                       _fightTrainerAiWazaDamage117SubPre, NULL);
}

void _fightTrainerAiWazaDamage117SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                        FightOutPokemon *defender) {
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr(attacker);
    u16 iryoku = fightWaza_GetIryoku(waza);

    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, attacker, JOUTAI_DEFENSE_CURL) == 1) {
        iryoku *= 2;
    }
    fightWaza_SetIryoku(waza, iryoku);
}

s32 fightTrainerAiWazaDamage116(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage115(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage114(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage113(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage112(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage111(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage109(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage108(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage107(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage106(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage105(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage104(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                u16 wazaDataId, FightOutPokemon *defender) {
    s32 damage = fightSeqGetNromalWazaDamage(trainer, wazaDataId, attacker, defender, false, false,
                                             _fightTrainerAiWazaDamage104SubPre1, NULL);

    damage += fightSeqGetNromalWazaDamage(trainer, wazaDataId, attacker, defender, false, false,
                                          _fightTrainerAiWazaDamage104SubPre2, NULL);
    damage += fightSeqGetNromalWazaDamage(trainer, wazaDataId, attacker, defender, false, false,
                                          _fightTrainerAiWazaDamage104SubPre3, NULL);
    return damage;
}

void _fightTrainerAiWazaDamage104SubPre3(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                         FightOutPokemon *defender) {
    fightWaza_SetIryoku(fightOutPokemon_GetFightWazaPtr(attacker), 30);
}

void _fightTrainerAiWazaDamage104SubPre2(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                         FightOutPokemon *defender) {
    fightWaza_SetIryoku(fightOutPokemon_GetFightWazaPtr(attacker), 20);
}

void _fightTrainerAiWazaDamage104SubPre1(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                         FightOutPokemon *defender) {
    fightWaza_SetIryoku(fightOutPokemon_GetFightWazaPtr(attacker), 10);
}
s32 fightTrainerAiWazaDamage103(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage102(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage101(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    u16 defenderHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, defender);
    s32 damage = _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
    if (defenderHp <= damage) {
        damage = defenderHp - 1;
    }
    return damage;
}

s32 fightTrainerAiWazaDamage100(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 5;
}

s32 fightTrainerAiWazaDamage099(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightSeqGetNromalWazaDamage(trainer, wazaDataId, attacker, defender, false, false, _fightTrainerAiWazaDamage099SubPre, NULL);
}


void _fightTrainerAiWazaDamage099SubPre(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker, FightOutPokemon *defender) {
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr(attacker);
    u16 nowHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, attacker);
    u16 maxHp = fightTrainerAiGetFightOutPokemonMaxHp(trainer, attacker);
    u8 iryoku = fightSeqGetJitabataIryoku(nowHp, maxHp);
    fightWaza_SetIryoku(waza, iryoku);
}

s32 fightTrainerAiWazaDamage098(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiGetFightOutPokemonNowHp(trainer, defender);
}

s32 fightTrainerAiWazaDamage097(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage095(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage094(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage093(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage092(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamage091(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    s32 attackerHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, attacker);
    s32 defenderHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, defender);
    return defenderHp - (attackerHp + defenderHp) / 2;
}

s32 fightTrainerAiWazaDamage090(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage089(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage088(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiGetFightOutPokemonLevel(trainer, attacker);
}

s32 fightTrainerAiWazaDamage087(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiGetFightOutPokemonLevel(trainer, attacker);
}

s32 fightTrainerAiWazaDamage086(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage085(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage084(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage083(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage082(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage081(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage080(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage079(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage078(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage077(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    s32 damage = _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
    damage *= 2;
    return damage;
}

s32 fightTrainerAiWazaDamage076(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage075(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage039(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage073(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage072(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage071(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage070(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage069(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage068(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage067(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage066(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage065(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage062(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage060(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage059(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage058(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage057(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage054(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage053(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage052(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage051(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage050(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage049(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage048(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage047(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage046(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage045(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage044(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    s32 damage = _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
    damage *= 2;
    return damage;
}

s32 fightTrainerAiWazaDamage043(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage042(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    s32 damage = _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_DIVING) == 1
        && wazaDataId == WAZA_DATA_ID_WHIRLPOOL) {
        damage *= 2;
    }
    return damage;
}

s32 fightTrainerAiWazaDamage041(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 40;
}

s32 fightTrainerAiWazaDamage040(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamage039(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamage038(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiGetFightOutPokemonNowHp(trainer, defender);
}

s32 fightTrainerAiWazaDamage037(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return -fightTrainerAiGetFightOutPokemonMaxHp(trainer, attacker);
}

s32 fightTrainerAiWazaDamage036(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage035(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage034(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage033(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage032(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    s32 damage = fightTrainerAiGetFightOutPokemonMaxHp(trainer, attacker) / 2;
    return -damage;
}

s32 fightTrainerAiWazaDamage031(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage030(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage029(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    s32 damage = _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
    damage *= 3;
    return damage;
}

s32 fightTrainerAiWazaDamage028(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage027(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamage026(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage025(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage024(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage023(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage020(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage019(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage018(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage017(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage016(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage013(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage011(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage010(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage009(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage008(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamage007(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamage006(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage005(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage004(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage003(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
}

s32 fightTrainerAiWazaDamage002(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return fightTrainerAiWazaDamage000(trainer, attacker, wazaDataId, defender);
}

s32 fightTrainerAiWazaDamage001(FIGHT_TRAINER *trainer, FightOutPokemon *attacker, u16 wazaDataId, FightOutPokemon *defender) {
    return 0;
}

s32 fightTrainerAiWazaDamage000(FIGHT_TRAINER *trainer, FightOutPokemon *attacker,
                                            u16 wazaDataId, FightOutPokemon *defender) {
    s32 damage = _fightTrainerAiWazaDamageNormal(trainer, wazaDataId, attacker, defender);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, defender, JOUTAI_DIVING) == 1
        && wazaDataId == WAZA_DATA_ID_SURF) {
        damage *= 2;
    }
    return damage;
}

s32 fightTrainerAiWazaDamageNull(FIGHT_TRAINER *, FightOutPokemon *, u16, FightOutPokemon *) {
    return 0;
}

s32 _fightTrainerAiWazaDamageNormal(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attacker,
                                    FightOutPokemon *defender) {
    return fightSeqGetNromalWazaDamage(trainer, wazaDataId, attacker, defender, false, false, NULL, NULL);
}
