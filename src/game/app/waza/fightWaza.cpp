#include <types.h>
#include <fightWaza.h>
#include <fightSeq.h>
#include <waza.h>
#include <GSthread.h>
#include <wazaSequence.h>
#include <NullSequence.h>

extern "C" {

void fightWazaDoEffect(NullSequence *stage, u16 move, u16 category, bool wait)
{
    WazaSequence *sequence;
    u32 sequenceId;

    sequenceId = wazaDB_GetWazawzxdataId(move);
    sequence = Sequence_GetWaza(stage, sequenceId, category);
    if (sequence == 0) {
        return;
    }
    WazaSequence_Start(sequence, true);
    if (wait == 1) {
        while (WazaSequence_IsActive(sequence)) {
            GSthreadSwitch();
        }
        WazaSequence_Free(sequence);
    }
}

void fightWazaDoEffectFunc(u16 move, FightOutPokemon *attackPokemon, FightOutPokemon *defensePokemon,
    u16 invocation)
{
    FightWazaWzxTypeFunc typeFunc;
    FightWazaWzxVariationFunc variationFunc;
    u8 variation;

    typeFunc = wazaDB_GetFightWazaWzxTypeFuncPtr(move);
    if (typeFunc == 0) {
        typeFunc = fightWazaWzxTypeFuncNull;
    }
    variationFunc = wazaDB_GetFightWazaWzxVariationFuncPtr(move);
    if (variationFunc == 0) {
        variationFunc = fightWazaWzxVariationFuncNull;
    }
    variation = variationFunc(move, attackPokemon, defensePokemon, invocation);
    typeFunc(move, attackPokemon, defensePokemon, invocation, variation);
}

u8 fightWazaIsMix(FIGHT_WAZA *waza)
{
    u16 mixJoutaiDataId[7] = { JOUTAI_MOVE_RESULT_SUPER_EFFECTIVE, JOUTAI_MOVE_RESULT_NOT_VERY_EFFECTIVE,
        JOUTAI_MOVE_RESULT_NO_EFFECT, JOUTAI_MOVE_RESULT_ONE_HIT_KO, JOUTAI_MOVE_RESULT_FAILED,
        JOUTAI_MOVE_RESULT_ENDURED, JOUTAI_MOVE_RESULT_ENDURED_BY_ITEM };
    u16 i;
    u16 count;

    count = 0;
    for (i = 0; i < 7; i++) {
        if (fightWazaIsJoutaiDataId(waza, mixJoutaiDataId[i]) == 1) {
            count++;
        }
    }
    if (count >= 2) {
        return 1;
    }
    return 0;
}

u8 fightWazaIsHit(FIGHT_WAZA *waza)
{
    if (fightWazaIsJoutaiDataId(waza, JOUTAI_MOVE_RESULT_MISSED) == 1) {
        return 0;
    }
    if (fightWazaIsJoutaiDataId(waza, JOUTAI_MOVE_RESULT_NO_EFFECT) == 1) {
        return 0;
    }
    if (fightWazaIsJoutaiDataId(waza, JOUTAI_MOVE_RESULT_FAILED) == 1) {
        return 0;
    }
    return 1;
}

void fightWazaWriteJoutaiDataId(FIGHT_WAZA *waza, u16 joutaiDataId, u16 targetId)
{
    if (joutaiDataBiosGetStatus(joutaiDataId) == WAZA_FIELD_JOUTAI) {
        joutaiWriteJoutaiDataId(waza, joutaiDataId, targetId);
    }
}

u8 fightWazaCheckWriteJoutaiDataId(FIGHT_WAZA *waza, u16 joutaiDataId)
{
    if (joutaiDataBiosGetStatus(joutaiDataId) != WAZA_FIELD_JOUTAI) {
        return 0;
    }
    return joutaiCheckWriteJoutaiDataId(waza, joutaiDataId);
}

u8 fightWazaIsJoutaiSousai(FIGHT_WAZA *waza)
{
    if (fightWazaIsJoutaiDataId(waza, JOUTAI_MOVE_RESULT_SUPER_EFFECTIVE) == 1) {
        if (fightWazaIsJoutaiDataId(waza, JOUTAI_MOVE_RESULT_NOT_VERY_EFFECTIVE) == 1) {
            return 1;
        }
    }
    return 0;
}

u8 fightWazaIsJoutaiDataId(FIGHT_WAZA *waza, u16 joutaiDataId)
{
    if (joutaiDataBiosGetStatus(joutaiDataId) != WAZA_FIELD_JOUTAI) {
        return 0;
    }
    return joutaiIsJoutaiDataId(waza, joutaiDataId);
}

void fightWazaInitJoutaiDataId(FIGHT_WAZA *waza, u16 joutaiDataId)
{
    if (joutaiDataBiosGetStatus(joutaiDataId) == WAZA_FIELD_JOUTAI) {
        joutaiInitJoutaiDataId(waza, joutaiDataId);
    }
}

void fightWazaCreate(FIGHT_WAZA *waza, s8 stockWaza, u16 wazaDataId, u16 targetDataId, u8 autoMakeFlag)
{
    if (waza == 0) {
        return;
    }
    fightWazaInit(waza);
    fightWaza_SetWazaBanme(waza, stockWaza);
    fightWaza_SetTargetDataId(waza, targetDataId);
    fightWaza_SetMotoWazaDataId(waza, wazaDataId);
    fightWazaSetUseWazaStatus(waza, wazaDataId);
    fightWaza_SetAutoMakeFlag(waza, autoMakeFlag);
}

void fightWazaSetUseWazaStatus(FIGHT_WAZA *waza, u16 move)
{
    fightWaza_SetUseWazaDataId(waza, move);
    fightWaza_SetIryoku(waza, wazaDB_GetIryoku(move));
    fightWaza_SetZokusei(waza, wazaDB_GetZokuseiDataId(move));
}

bool fightWazaCheckValid(FIGHT_WAZA *waza)
{
    if (waza == 0) {
        return 0;
    }
    if (fightWaza_GetMotoWazaDataId(waza) == 0) {
        return 0;
    }
    if (fightWaza_GetMotoWazaDataId(waza) == WAZA_DATA_ID_NORMAL_END) {
        return 0;
    }
    if (fightWaza_GetUseWazaDataId(waza) == 0) {
        return 0;
    }
    if (fightWaza_GetUseWazaDataId(waza) == WAZA_DATA_ID_NORMAL_END) {
        return 0;
    }
    return fightWaza_GetTargetDataId(waza) != 0;
}

void fightWazaInit(FIGHT_WAZA *waza)
{
    if (waza == 0) {
        return;
    }
    fightWaza_SetWazaBanme(waza, -1);
    fightWaza_SetMotoWazaDataId(waza, 0);
    fightWaza_SetUseWazaDataId(waza, 0);
    fightWaza_SetTargetDataId(waza, 0);
    fightWazaInitLoop(waza);
    fightWaza_SetDamage(waza, 0);
    fightWaza_SetHitDamage(waza, 0);
    fightWaza_SetIryoku(waza, 0);
    fightWaza_SetZokusei(waza, ZOKUSEI_DATA_ID_MYSTERY);
    fightWaza_SetKaisuu(waza, 0);
    fightWaza_SetAutoMakeFlag(waza, 0);
}

void fightWazaInitLoop(FIGHT_WAZA *waza)
{
    fightWazaInitJoutai(waza);
    fightWaza_SetCritical(waza, 1);
    fightWaza_SetDamageValue(waza, 1);
}

void fightWazaInitJoutai(FIGHT_WAZA *waza)
{
    joutaiInitAry(fightWaza_GetJoutaiPtr(waza, 0), FIGHT_WAZA_JOUTAI_COUNT);
    fightWazaWriteJoutaiDataId(waza, JOUTAI_MOVE_RESULT_NORMAL, 0);
}

}
