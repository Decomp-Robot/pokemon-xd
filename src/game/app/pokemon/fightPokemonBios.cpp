#include <fightPokemonBios.h>
#include <types.h>
#include <waza.h>

extern "C" {

/*
 * A deployed Pokemon remembers the moves used by Mirror Move and Sketch, the
 * damage accumulated while Bide charges and the moves from its latest fights.
 * A missing record has no remembered move; its type reads as Mystery and the
 * other values read as zero.
 */

void fightOutPokemonBiosCopy(FightOutPokemon *dst, const FightOutPokemon *src) {
    if (dst == 0) {
        return;
    }
    if (src == 0) {
        return;
    }
    *dst = *src;
}

void fightOutPokemonBiosSetOumuWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mOumuWazaDataId = wazaDataId;
}

void fightOutPokemonBiosSetGamanDamageTargetId(FightOutPokemon *pokemon, u16 targetDataId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mGamanDamageTargetId = targetDataId;
}

void fightOutPokemonBiosSetGamanDamageValue(FightOutPokemon *pokemon, s16 damage) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mGamanDamageValue = damage;
}

void fightOutPokemonBiosSetHitWazaZokuseiDataId(FightOutPokemon *pokemon, u16 zokuseiDataId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mHitWazaZokuseiDataId = zokuseiDataId;
}

void fightOutPokemonBiosSetHitWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mHitWazaDataId = wazaDataId;
}

void fightOutPokemonBiosSetLastReceiveWazaTargetDataId(FightOutPokemon *pokemon,
                                                      u16 targetDataId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mLastReceiveWazaTargetDataId = targetDataId;
}

void fightOutPokemonBiosSetLastUseWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mLastUseWazaDataId = wazaDataId;
}

void fightOutPokemonBiosSetLastSelectWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mLastSelectWazaDataId = wazaDataId;
}

void fightOutPokemonBiosSetSketchWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mSketchWazaDataId = wazaDataId;
}

// The move state kept across turns lives with the deployed record; absent means none.
FIGHT_WAZA *fightOutPokemonBiosGetKeepFightWazaPtr(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return &pokemon->mKeepFightWaza;
}

u16 fightOutPokemonBiosGetOumuWazaDataId(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return WAZA_DATA_ID_NONE;
    }
    return pokemon->mOumuWazaDataId;
}

u16 fightOutPokemonBiosGetGamanDamageTargetId(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mGamanDamageTargetId;
}

s16 fightOutPokemonBiosGetGamanDamageValue(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mGamanDamageValue;
}

u16 fightOutPokemonBiosGetHitWazaZokuseiDataId(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return ZOKUSEI_DATA_ID_MYSTERY;
    }
    return pokemon->mHitWazaZokuseiDataId;
}

u16 fightOutPokemonBiosGetHitWazaDataId(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return WAZA_DATA_ID_NONE;
    }
    return pokemon->mHitWazaDataId;
}

u16 fightOutPokemonBiosGetLastReceiveWazaTargetDataId(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mLastReceiveWazaTargetDataId;
}

u16 fightOutPokemonBiosGetLastUseWazaDataId(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return WAZA_DATA_ID_NONE;
    }
    return pokemon->mLastUseWazaDataId;
}

u16 fightOutPokemonBiosGetLastSelectWazaDataId(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return WAZA_DATA_ID_NONE;
    }
    return pokemon->mLastSelectWazaDataId;
}

u16 fightOutPokemonBiosGetSketchWazaDataId(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return WAZA_DATA_ID_NONE;
    }
    return pokemon->mSketchWazaDataId;
}

/*
 * A deployed Pokemon keeps the opponents it has fought in the enemy records of
 * its own record: for each fight the record holds the opponent, the move the
 * opponent answered with, the hp the opponent entered the fight with and the
 * damage it has taken since. A record that is not there answers zero, so a
 * caller can address a slot before a fight has filled it.
 */

void fightOutPokemonEnemyBiosSetDamage(FightOutPokemonEnemy *enemy, u16 damage) {
    if (enemy == 0) {
        return;
    }
    enemy->mDamage = damage;
}

void fightOutPokemonEnemyBiosSetInitHp(FightOutPokemonEnemy *enemy, u16 initHp) {
    if (enemy == 0) {
        return;
    }
    enemy->mInitHp = initHp;
}

void fightOutPokemonEnemyBiosSetOumuWazaDataId(FightOutPokemonEnemy *enemy, u16 wazaDataId) {
    if (enemy == 0) {
        return;
    }
    enemy->mOumuWazaDataId = wazaDataId;
}

void fightOutPokemonEnemyBiosSetTargetFightOutPokemonPtr(FightOutPokemonEnemy *enemy,
                                                        FightOutPokemon *target) {
    if (enemy == 0) {
        return;
    }
    enemy->mTargetFightOutPokemon = target;
}

u16 fightOutPokemonEnemyBiosGetDamage(FightOutPokemonEnemy *enemy) {
    if (enemy == 0) {
        return 0;
    }
    return enemy->mDamage;
}

u16 fightOutPokemonEnemyBiosGetInitHp(FightOutPokemonEnemy *enemy) {
    if (enemy == 0) {
        return 0;
    }
    return enemy->mInitHp;
}

u16 fightOutPokemonEnemyBiosGetOumuWazaDataId(FightOutPokemonEnemy *enemy) {
    if (enemy == 0) {
        return 0;
    }
    return enemy->mOumuWazaDataId;
}

FightOutPokemon *fightOutPokemonEnemyBiosGetTargetFightOutPokemonPtr(FightOutPokemonEnemy *enemy) {
    if (enemy == 0) {
        return 0;
    }
    return enemy->mTargetFightOutPokemon;
}

// Where the record of one of the four fights of the Pokemon is kept: a slot no
// fight has taken yet is reported as missing.
FightOutPokemonEnemy *fightOutPokemonBiosGetFightOutPokemonEnemyPtr(FightOutPokemon *pokemon,
                                                                   u16 index) {
    if (pokemon == 0) {
        return 0;
    }
    if (index >= 4) {
        return 0;
    }
    return &pokemon->mEnemyAry[index];
}


void fightOutPokemonBiosSetIrekaeTargetEntryId(FightOutPokemon *pokemon, s16 entryId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mIrekaeTargetEntryId = entryId;
}

s16 fightOutPokemonBiosGetIrekaeTargetEntryId(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return FIGHT_OUT_POKEMON_IREKAE_TARGET_NONE;
    }
    return pokemon->mIrekaeTargetEntryId;
}

void fightOutPokemonBiosSetKizetuFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mKizetuFlag = flag;
}

u8 fightOutPokemonBiosGetKizetuFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mKizetuFlag;
}

void fightOutPokemonBiosSetMyselfDamageSpeTargetId(FightOutPokemon *pokemon, u16 targetDataId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mMyselfDamageSpeTargetId = targetDataId;
}

void fightOutPokemonBiosSetMyselfDamageSpeValue(FightOutPokemon *pokemon, s16 damage) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mMyselfDamageSpeValue = damage;
}

void fightOutPokemonBiosSetMyselfDamageAtkTargetId(FightOutPokemon *pokemon, u16 targetDataId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mMyselfDamageAtkTargetId = targetDataId;
}

void fightOutPokemonBiosSetMyselfDamageAtkValue(FightOutPokemon *pokemon, s16 damage) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mMyselfDamageAtkValue = damage;
}

void fightOutPokemonBiosSetKaigaraDamageValue(FightOutPokemon *pokemon, s32 damage) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mKaigaraDamageValue = damage;
}

void fightOutPokemonBiosSetItemKoraetaFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mItemKoraetaFlag = flag;
}

void fightOutPokemonBiosSetIrekaetaFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mIrekaetaFlag = flag;
}

void fightOutPokemonBiosSetNoPressureFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mNoPressureFlag = flag;
}

void fightOutPokemonBiosSetDoTraceFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mDoTraceFlag = flag;
}

void fightOutPokemonBiosSetDoIkakuFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mDoIkakuFlag = flag;
}

void fightOutPokemonBiosSetVanishoffFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mVanishoffFlag = flag;
}

void fightOutPokemonBiosSetReceivesWazaHiraishinFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mReceivesWazaHiraishinFlag = flag;
}

void fightOutPokemonBiosSetDoClearbodyFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mDoClearbodyFlag = flag;
}

void fightOutPokemonBiosSetFightActionFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mFightActionFlag = flag;
}

void fightOutPokemonBiosSetPassPpdecFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mPassPpdecFlag = flag;
}

void fightOutPokemonBiosSetHirumuNoAttackFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mHirumuNoAttackFlag = flag;
}

void fightOutPokemonBiosSetIchamonNoAttackFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mIchamonNoAttackFlag = flag;
}

void fightOutPokemonBiosSetChouhatsuNoAttackFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mChouhatsuNoAttackFlag = flag;
}

void fightOutPokemonBiosSetKanashibariNoAttackFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mKanashibariNoAttackFlag = flag;
}

void fightOutPokemonBiosSetMeroMeroNoAttackFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mMeroMeroNoAttackFlag = flag;
}

void fightOutPokemonBiosSetHuuinNoAttackFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mHuuinNoAttackFlag = flag;
}

void fightOutPokemonBiosSetItemNigeruFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mItemNigeruFlag = flag;
}

void fightOutPokemonBiosSetTameWazaFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mTameWazaFlag = flag;
}

void fightOutPokemonBiosSetOutWazaKoukanaiFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mOutWazaKoukanaiFlag = flag;
}

void fightOutPokemonBiosSetKonranMyselfAttackFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mKonranMyselfAttackFlag = flag;
}

void fightOutPokemonBiosSetMahiNoAttackFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mMahiNoAttackFlag = flag;
}

u16 fightOutPokemonBiosGetMyselfDamageSpeTargetId(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mMyselfDamageSpeTargetId;
}

s16 fightOutPokemonBiosGetMyselfDamageSpeValue(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mMyselfDamageSpeValue;
}

u16 fightOutPokemonBiosGetMyselfDamageAtkTargetId(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mMyselfDamageAtkTargetId;
}

s16 fightOutPokemonBiosGetMyselfDamageAtkValue(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mMyselfDamageAtkValue;
}

s32 fightOutPokemonBiosGetKaigaraDamageValue(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mKaigaraDamageValue;
}

u8 fightOutPokemonBiosGetItemKoraetaFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mItemKoraetaFlag;
}

u8 fightOutPokemonBiosGetIrekaetaFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mIrekaetaFlag;
}

u8 fightOutPokemonBiosGetNoPressureFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mNoPressureFlag;
}

u8 fightOutPokemonBiosGetDoTraceFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mDoTraceFlag;
}

u8 fightOutPokemonBiosGetDoIkakuFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mDoIkakuFlag;
}

u8 fightOutPokemonBiosGetVanishoffFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mVanishoffFlag;
}

u8 fightOutPokemonBiosGetReceivesWazaHiraishinFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mReceivesWazaHiraishinFlag;
}

u8 fightOutPokemonBiosGetDoClearbodyFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mDoClearbodyFlag;
}

u8 fightOutPokemonBiosGetFightActionFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mFightActionFlag;
}

u8 fightOutPokemonBiosGetPassPpdecFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mPassPpdecFlag;
}

u8 fightOutPokemonBiosGetHirumuNoAttackFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mHirumuNoAttackFlag;
}

u8 fightOutPokemonBiosGetIchamonNoAttackFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mIchamonNoAttackFlag;
}

u8 fightOutPokemonBiosGetChouhatsuNoAttackFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mChouhatsuNoAttackFlag;
}

u8 fightOutPokemonBiosGetKanashibariNoAttackFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mKanashibariNoAttackFlag;
}

u8 fightOutPokemonBiosGetMeroMeroNoAttackFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mMeroMeroNoAttackFlag;
}

u8 fightOutPokemonBiosGetHuuinNoAttackFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mHuuinNoAttackFlag;
}

u8 fightOutPokemonBiosGetItemNigeruFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mItemNigeruFlag;
}

u8 fightOutPokemonBiosGetTameWazaFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mTameWazaFlag;
}

u8 fightOutPokemonBiosGetOutWazaKoukanaiFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mOutWazaKoukanaiFlag;
}

u8 fightOutPokemonBiosGetKonranMyselfAttackFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mKonranMyselfAttackFlag;
}

u8 fightOutPokemonBiosGetMahiNoAttackFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mMahiNoAttackFlag;
}

s32 *fightOutPokemonBiosGetWazaMenuCurPtr(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return &pokemon->mWazaMenuCur;
}

void fightOutPokemonBiosSetTokuseiDataId(FightOutPokemon *pokemon, u16 tokuseiDataId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mTokuseiDataId = tokuseiDataId;
}

u16 fightOutPokemonBiosGetTokuseiDataId(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mTokuseiDataId;
}

void fightOutPokemonBiosSetZokuseiDataId(FightOutPokemon *pokemon, u8 index, u16 zokuseiDataId) {
    if (pokemon == 0) {
        return;
    }
    if (index >= FIGHT_OUT_POKEMON_ZOKUSEI_MAX) {
        return;
    }
    pokemon->mZokuseiDataId[index] = zokuseiDataId;
}

u16 fightOutPokemonBiosGetZokuseiDataId(FightOutPokemon *pokemon, u8 index) {
    if (pokemon == 0) {
        return 0;
    }
    if (index >= FIGHT_OUT_POKEMON_ZOKUSEI_MAX) {
        return 0;
    }
    return pokemon->mZokuseiDataId[index];
}

FIGHT_ACTION *fightOutPokemonBiosGetFightActionBuffPtr(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return &pokemon->mFightActionBuff;
}

void fightOutPokemonBiosSetMeetEnemyFightPokemonEntryId(FightOutPokemon *pokemon, u8 index,
                                                        s16 entryId) {
    if (pokemon == 0) {
        return;
    }
    if (index >= FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_COUNT) {
        return;
    }
    pokemon->mMeetEnemyFightPokemonEntryId[index] = entryId;
}

s16 fightOutPokemonBiosGetMeetEnemyFightPokemonEntryId(FightOutPokemon *pokemon, u8 index) {
    if (pokemon == 0) {
        return FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_NONE;
    }
    if (index >= FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_COUNT) {
        return FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_NONE;
    }
    return pokemon->mMeetEnemyFightPokemonEntryId[index];
}

void fightOutPokemonBiosSetDamageSpeTargetId(FightOutPokemon *pokemon, u16 targetDataId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mDamageSpeTargetId = targetDataId;
}

void fightOutPokemonBiosSetDamageSpeValue(FightOutPokemon *pokemon, s16 damage) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mDamageSpeValue = damage;
}

void fightOutPokemonBiosSetDamageAtkTargetId(FightOutPokemon *pokemon, u16 targetDataId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mDamageAtkTargetId = targetDataId;
}

void fightOutPokemonBiosSetDamageAtkValue(FightOutPokemon *pokemon, s16 damage) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mDamageAtkValue = damage;
}

void fightOutPokemonBiosSetSuccessCnt(FightOutPokemon *pokemon, u8 cnt) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mSuccessCnt = cnt;
}

void fightOutPokemonBiosSetStockItemDataId(FightOutPokemon *pokemon, u16 itemDataId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mStockItemDataId = itemDataId;
}

void fightOutPokemonBiosSetUsedItemDataId(FightOutPokemon *pokemon, u16 itemDataId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mUsedItemDataId = itemDataId;
}

void fightOutPokemonBiosSetNamakeFlag(FightOutPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mNamakeFlag = flag;
}

u16 fightOutPokemonBiosGetDamageSpeTargetId(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mDamageSpeTargetId;
}

s16 fightOutPokemonBiosGetDamageSpeValue(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mDamageSpeValue;
}

u16 fightOutPokemonBiosGetDamageAtkTargetId(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mDamageAtkTargetId;
}

s16 fightOutPokemonBiosGetDamageAtkValue(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mDamageAtkValue;
}

u8 fightOutPokemonBiosGetSuccessCnt(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mSuccessCnt;
}

u16 fightOutPokemonBiosGetStockItemDataId(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mStockItemDataId;
}

u16 fightOutPokemonBiosGetUsedItemDataId(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mUsedItemDataId;
}

u8 fightOutPokemonBiosGetNamakeFlag(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mNamakeFlag;
}

void fightOutPokemonBiosSetSequencePtr(FightOutPokemon *pokemon, struct NullSequence *sequence) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mSequence = sequence;
}

struct NullSequence *fightOutPokemonBiosGetSequencePtr(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mSequence;
}

void fightOutPokemonBiosSetFightoutTurnCount(FightOutPokemon *pokemon, u16 turnCount) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mFightoutTurnCount = turnCount;
}

void fightOutPokemonBiosSetHensinMotoPkxId(FightOutPokemon *pokemon, u16 pkxId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mHensinMotoPkxId = pkxId;
}

void fightOutPokemonBiosSetAbicntAvoid(FightOutPokemon *pokemon, u8 abicnt) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mAbicntAvoid = abicnt;
}

void fightOutPokemonBiosSetAbicntAverage(FightOutPokemon *pokemon, u8 abicnt) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mAbicntAverage = abicnt;
}

void fightOutPokemonBiosSetAbicntNimbleness(FightOutPokemon *pokemon, u8 abicnt) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mAbicntNimbleness = abicnt;
}

void fightOutPokemonBiosSetAbicntSpeDef(FightOutPokemon *pokemon, u8 abicnt) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mAbicntSpeDef = abicnt;
}

void fightOutPokemonBiosSetAbicntSpeAtk(FightOutPokemon *pokemon, u8 abicnt) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mAbicntSpeAtk = abicnt;
}

void fightOutPokemonBiosSetAbicntPhyDef(FightOutPokemon *pokemon, u8 abicnt) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mAbicntPhyDef = abicnt;
}

void fightOutPokemonBiosSetAbicntPhyAtk(FightOutPokemon *pokemon, u8 abicnt) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mAbicntPhyAtk = abicnt;
}

void fightOutPokemonBiosSetFightPokemonPtr(FightOutPokemon *pokemon, FightPokemon *fightPokemon) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mCurrentPokemon = fightPokemon;
}

void fightOutPokemonBiosSetMotoFightPokemonPtr(FightOutPokemon *pokemon,
                                               FightPokemon *fightPokemon) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mOriginalPokemon = fightPokemon;
}

void fightPokemonBiosSetHokakuFlag(FightPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mBattleData.mHokakuFlag = flag;
}

u8 fightPokemonBiosGetHokakuFlag(FightPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mBattleData.mHokakuFlag;
}

void fightPokemonBiosSetDarkOutFlag(FightPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mBattleData.mDarkOutFlag = flag;
}

void fightPokemonBiosSetLevelUpFlag(FightPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mBattleData.mLevelUpFlag = flag;
}

void fightPokemonBiosSetCatchEntryFlag(FightPokemon *pokemon, u8 flag) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mBattleData.mCatchEntryFlag = flag;
}

void fightPokemonBiosSetEntryId(FightPokemon *pokemon, s16 entryId) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mBattleData.mEntryId = entryId;
}

void fightPokemonBiosSetMotoPokemonPtr(FightPokemon *pokemon, Pokemon * pokemonPtr) {
    if (pokemon == 0) {
        return;
    }
    pokemon->mMotoPokemon = pokemonPtr;
}

u16 fightOutPokemonBiosGetFightoutTurnCount(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mFightoutTurnCount;
}

u8 fightOutPokemonBiosGetAbicntAvoid(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mAbicntAvoid;
}

u8 fightOutPokemonBiosGetAbicntAverage(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mAbicntAverage;
}

u8 fightOutPokemonBiosGetAbicntNimbleness(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mAbicntNimbleness;
}

u8 fightOutPokemonBiosGetAbicntSpeDef(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mAbicntSpeDef;
}

u8 fightOutPokemonBiosGetAbicntSpeAtk(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mAbicntSpeAtk;
}

u8 fightOutPokemonBiosGetAbicntPhyDef(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mAbicntPhyDef;
}

u8 fightOutPokemonBiosGetAbicntPhyAtk(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mAbicntPhyAtk;
}

FIGHT_ITEM *fightOutPokemonBiosGetFightItemPtr(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return &pokemon->mFightItem;
}

FIGHT_WAZA *fightOutPokemonBiosGetFightWazaPtr(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return &pokemon->mFightWaza;
}

_JOUTAI *fightOutPokemonBiosGetFightoutJoutaiPtr(FightOutPokemon *pokemon, u16 index) {
    if (pokemon == 0) {
        return 0;
    }
    if (index >= FIGHT_OUT_POKEMON_JOUTAI_COUNT) {
        return 0;
    }
    return &pokemon->mFightoutJoutai[index];
}

FightPokemon *fightOutPokemonBiosGetFightPokemonHensinBuffPtr(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return &pokemon->mFightPokemonHensinBuff;
}

FightPokemon *fightOutPokemonBiosGetFightPokemonPtr(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mCurrentPokemon;
}

FightPokemon *fightOutPokemonBiosGetMotoFightPokemonPtr(FightOutPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mOriginalPokemon;
}

u8 fightPokemonBiosGetDarkOutFlag(FightPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mBattleData.mDarkOutFlag;
}

u8 fightPokemonBiosGetLevelUpFlag(FightPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mBattleData.mLevelUpFlag;
}

u8 fightPokemonBiosGetCatchEntryFlag(FightPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mBattleData.mCatchEntryFlag;
}

s16 fightPokemonBiosGetEntryId(FightPokemon *pokemon) {
    if (pokemon == 0) {
        return FIGHT_POKEMON_ENTRY_NONE;
    }
    return pokemon->mBattleData.mEntryId;
}

_JOUTAI *fightPokemonBiosGetFightJoutaiPtr(FightPokemon *pokemon, u16 index) {
    if (pokemon == 0) {
        return 0;
    }
    if (index >= FIGHT_POKEMON_JOUTAI_SLOT_COUNT) {
        return 0;
    }
    return &pokemon->mBattleData.mFightJoutai[index];
}

Pokemon *fightPokemonBiosGetPokemonBuffPtr(FightPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return &pokemon->mPokemonBuff;
}

Pokemon *fightPokemonBiosGetMotoPokemonPtr(FightPokemon *pokemon) {
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mMotoPokemon;
}
}
