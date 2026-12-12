#include <types.h>
#include <Pokemon.h>
#include <GSflag.h>
#include <GSmsg.h>
#include <fightTrainerAiCombo.h>
#include <pokemonBios.h>
#include <pokemonDB.h>
#include <waza.h>
#include <zokusei.h>

static const u16 POKEMON_FRIEND_LEVEL_MAX = 255;
static const u8 POKEMON_PP_UP_COUNT_MAX = 3;
static const u8 POKEMON_PP_UP_BASE_PP_CUTOFF = 4;
static const u8 POKEMON_LEVEL_MAX = 100;

extern "C" {

void fightOutPokemon_SetFixAiDef(FightOutPokemon *pokemon, u8 fixAiDef)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mFixAiDef = fixAiDef;
}

void fightOutPokemon_SetFixAiWaza(FightOutPokemon *pokemon, u8 fixAiWaza)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mFixAiWaza = fixAiWaza;
}

void fightOutPokemon_SetComboFuncId(FightOutPokemon *pokemon, u8 comboFuncId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mComboFuncId = comboFuncId;
}

void fightOutPokemon_SetOumuWazaAllyDataId(FightOutPokemon *pokemon, u16 wazaDataId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mOumuWazaAllyDataId = wazaDataId;
}

void fightOutPokemon_SetIrekaeTargetEntryId(FightOutPokemon *pokemon, s16 entryId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mIrekaeTargetEntryId = entryId;
}

void fightOutPokemon_SetExpProcessedFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mExpProcessedFlag = flag;
}

void fightOutPokemon_SetKizetuFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mKizetuFlag = flag;
}

void fightOutPokemon_SetMyselfDamageSpeTargetId(FightOutPokemon *pokemon, u16 targetId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mMyselfDamageSpeTargetId = targetId;
}

void fightOutPokemon_SetMyselfDamageSpeValue(FightOutPokemon *pokemon, s16 damage)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mMyselfDamageSpeValue = damage;
}

void fightOutPokemon_SetMyselfDamageAtkTargetId(FightOutPokemon *pokemon, u16 targetId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mMyselfDamageAtkTargetId = targetId;
}

void fightOutPokemon_SetMyselfDamageAtkValue(FightOutPokemon *pokemon, s16 damage)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mMyselfDamageAtkValue = damage;
}

void fightOutPokemon_SetKaigaraDamageValue(FightOutPokemon *pokemon, s32 damage)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mKaigaraDamageValue = damage;
}

void fightOutPokemon_SetItemKoraetaFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mItemKoraetaFlag = flag;
}

void fightOutPokemon_SetIrekaetaFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mIrekaetaFlag = flag;
}

void fightOutPokemon_SetNoPressureFlag(FightOutPokemon *pokemon, u32 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mNoPressureFlag = flag;
}

void fightOutPokemon_SetDoTraceFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mDoTraceFlag = flag;
}

void fightOutPokemon_SetDoIkakuFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mDoIkakuFlag = flag;
}

void fightOutPokemon_SetVanishoffFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mVanishoffFlag = flag;
}

void fightOutPokemon_SetReceivesWazaHiraishinFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mReceivesWazaHiraishinFlag = flag;
}

void fightOutPokemon_SetDoClearbodyFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mDoClearbodyFlag = flag;
}

void fightOutPokemon_SetFightActionFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mFightActionFlag = flag;
}

void fightOutPokemon_SetPassPpdecFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mPassPpdecFlag = flag;
}

void fightOutPokemon_SetHirumuNoAttackFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mHirumuNoAttackFlag = flag;
}

void fightOutPokemon_SetIchamonNoAttackFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mIchamonNoAttackFlag = flag;
}

void fightOutPokemon_SetChouhatsuNoAttackFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mChouhatsuNoAttackFlag = flag;
}

void fightOutPokemon_SetKanashibariNoAttackFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mKanashibariNoAttackFlag = flag;
}

void fightOutPokemon_SetMeroMeroNoAttackFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mMeroMeroNoAttackFlag = flag;
}

void fightOutPokemon_SetHuuinNoAttackFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mHuuinNoAttackFlag = flag;
}

void fightOutPokemon_SetItemNigeruFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mItemNigeruFlag = flag;
}

void fightOutPokemon_SetTameWazaFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mTameWazaFlag = flag;
}

void fightOutPokemon_SetOutWazaKoukanaiFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mOutWazaKoukanaiFlag = flag;
}

void fightOutPokemon_SetKonranMyselfAttackFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mKonranMyselfAttackFlag = flag;
}

void fightOutPokemon_SetMahiNoAttackFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mMahiNoAttackFlag = flag;
}

void fightOutPokemon_SetDamageSpeTargetId(FightOutPokemon *pokemon, u16 targetId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mDamageSpeTargetId = targetId;
}

void fightOutPokemon_SetDamageSpeValue(FightOutPokemon *pokemon, s16 damage)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mDamageSpeValue = damage;
}

void fightOutPokemon_SetDamageAtkTargetId(FightOutPokemon *pokemon, u16 targetId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mDamageAtkTargetId = targetId;
}

void fightOutPokemon_SetDamageAtkValue(FightOutPokemon *pokemon, s16 damage)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mDamageAtkValue = damage;
}

void fightOutPokemon_SetTokuseiDataId(FightOutPokemon *pokemon, u16 tokuseiDataId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mTokuseiDataId = tokuseiDataId;
}

void fightOutPokemon_SetZokuseiDataId(FightOutPokemon *pokemon, u8 index, u16 typeId)
{
    if (pokemon == 0) {
        return;
    }
    if (index >= FIGHT_OUT_POKEMON_ZOKUSEI_MAX) {
        return;
    }
    pokemon->mZokuseiDataId[index] = typeId;
}

void fightOutPokemon_SetMeetEnemyFightPokemonEntryId(FightOutPokemon *pokemon, u8 index,
                                                     s16 entryId)
{
    if (pokemon == 0) {
        return;
    }
    if (index >= FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_COUNT) {
        return;
    }
    pokemon->mMeetEnemyFightPokemonEntryId[index] = entryId;
}

void fightOutPokemon_SetSuccessCnt(FightOutPokemon *pokemon, u8 count)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mSuccessCnt = count;
}

void fightOutPokemon_SetStockItemDataId(FightOutPokemon *pokemon, u16 itemDataId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mStockItemDataId = itemDataId;
}

void fightOutPokemon_SetUsedItemDataId(FightOutPokemon *pokemon, u16 itemDataId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mUsedItemDataId = itemDataId;
}

void fightOutPokemon_SetNamakeFlag(FightOutPokemon *pokemon, u32 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mNamakeFlag = flag;
}

void fightOutPokemon_SetOumuWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mOumuWazaDataId = wazaDataId;
}

void fightOutPokemon_SetGamanDamageTargetId(FightOutPokemon *pokemon, u16 targetId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mGamanDamageTargetId = targetId;
}

void fightOutPokemon_SetGamanDamageValue(FightOutPokemon *pokemon, s16 damage)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mGamanDamageValue = damage;
}

void fightOutPokemon_SetHitWazaZokuseiDataId(FightOutPokemon *pokemon, u16 typeId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mHitWazaZokuseiDataId = typeId;
}

void fightOutPokemon_SetHitWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mHitWazaDataId = wazaDataId;
}

void fightOutPokemon_SetLastReceiveWazaTargetDataId(FightOutPokemon *pokemon, u16 targetDataId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mLastReceiveWazaTargetDataId = targetDataId;
}

void fightOutPokemon_SetLastUseWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mLastUseWazaDataId = wazaDataId;
}

void fightOutPokemon_SetLastSelectWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mLastSelectWazaDataId = wazaDataId;
}

void fightOutPokemon_SetSketchWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mSketchWazaDataId = wazaDataId;
}

void fightOutPokemon_SetSequencePtr(FightOutPokemon *pokemon, struct NullSequence *sequence)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mSequence = sequence;
}

void fightOutPokemon_SetFightoutTurnCount(FightOutPokemon *pokemon, u16 count)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mFightoutTurnCount = count;
}

void fightOutPokemon_SetAbicntAverage(FightOutPokemon *pokemon, u8 average)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mAbicntAverage = average;
}

void fightOutPokemon_SetWazaHitDamage(FightOutPokemon *pokemon, s32 hitDamage)
{
    FIGHT_WAZA *waza;

    if (pokemon == 0) {
        return;
    }
    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    fightWaza_SetHitDamage(waza, hitDamage);
}

void fightOutPokemon_SetWazaTargetId(FightOutPokemon *pokemon, u16 targetId)
{
    FIGHT_WAZA *waza;

    if (pokemon == 0) {
        return;
    }
    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    fightWaza_SetTargetDataId(waza, targetId);
}

void fightOutPokemon_SetWazaIryoku(FightOutPokemon *pokemon, u16 iryoku)
{
    FIGHT_WAZA *waza;

    if (pokemon == 0) {
        return;
    }
    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    fightWaza_SetIryoku(waza, iryoku);
}

void fightOutPokemon_SetWazaDamage(FightOutPokemon *pokemon, s32 damage)
{
    FIGHT_WAZA *waza;

    if (pokemon == 0) {
        return;
    }
    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    fightWaza_SetDamage(waza, damage);
}

void fightOutPokemon_SetWazaInitJoutaiDataId(FightOutPokemon *pokemon, u16 joutaiDataId)
{
    FIGHT_WAZA *waza;

    if (pokemon == 0) {
        return;
    }
    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    if (joutaiDataId != 0) {
        if (fightWazaIsJoutaiDataId(waza, joutaiDataId) == 1) {
            fightWazaInitJoutaiDataId(waza, joutaiDataId);
        }
    } else {
        fightWazaInitJoutai(waza);
    }
}

void fightOutPokemon_SetWazaJoutaiDataId(FightOutPokemon *pokemon, u16 joutaiDataId)
{
    FIGHT_WAZA *waza;

    if (pokemon == 0) {
        return;
    }
    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    if (fightWazaCheckWriteJoutaiDataId(waza, joutaiDataId) == JOUTAI_WRITE_ACCEPT) {
        fightWazaWriteJoutaiDataId(waza, joutaiDataId, 0);
    }
}

void fightOutPokemon_SetWazaCritical(FightOutPokemon *pokemon, u32 critical)
{
    FIGHT_WAZA *waza;

    if (pokemon == 0) {
        return;
    }
    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    fightWaza_SetCritical(waza, critical);
}

void fightOutPokemon_SetWazaDamageValue(FightOutPokemon *pokemon, u8 damageValue)
{
    FIGHT_WAZA *waza;

    if (pokemon == 0) {
        return;
    }
    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    fightWaza_SetDamageValue(waza, damageValue);
}

void fightOutPokemon_SetMotoWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId)
{
    FIGHT_WAZA *waza;

    if (pokemon == 0) {
        return;
    }
    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    fightWaza_SetMotoWazaDataId(waza, wazaDataId);
}

void fightOutPokemon_SetUseWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId)
{
    FIGHT_WAZA *waza;

    if (pokemon == 0) {
        return;
    }
    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    fightWaza_SetUseWazaDataId(waza, wazaDataId);
}

void fightOutPokemon_SetFightPokemonPtr(FightOutPokemon *pokemon, FightPokemon *fightPokemon)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mCurrentPokemon = fightPokemon;
}

void fightOutPokemon_SetMotoFightPokemonPtr(FightOutPokemon *pokemon, FightPokemon *fightPokemon)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mOriginalPokemon = fightPokemon;
}

void fightPokemon_SetAiDamage(FightPokemon *pokemon, u16 index, u16 target, s32 damage)
{
    if (pokemon == 0) {
        return;
    }
    if (index >= FIGHT_POKEMON_AI_DAMAGE_MAX) {
        return;
    }
    pokemon->mBattleData.mAiDamage[index][target] = damage;
}

void fightPokemon_SetHokakuFlag(FightPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mBattleData.mHokakuFlag = flag;
}

void fightPokemon_SetDarkOutFlag(FightPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mBattleData.mDarkOutFlag = flag;
}

void fightPokemon_SetLevelUpFlag(FightPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mBattleData.mLevelUpFlag = flag;
}

void fightPokemon_SetCatchEntryFlag(FightPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mBattleData.mCatchEntryFlag = flag;
}

void fightPokemon_SetEntryId(FightPokemon *pokemon, s16 entryId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mBattleData.mEntryId = entryId;
}

void fightPokemon_SetMotoPokemonPtr(FightPokemon *pokemon, Pokemon *original)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mMotoPokemon = original;
}

void pokemon_SetComboPartnerAll(Pokemon *pokemon, u8 value)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mComboPartnerAll = value;
}

void pokemon_SetPoolFriend(Pokemon *pokemon, u16 level)
{
    if (pokemon == 0) {
        return;
    }
    if (level > POKEMON_FRIEND_LEVEL_MAX) {
        level = POKEMON_FRIEND_LEVEL_MAX;
    }
    pokemon->setPoolFriendLevel(level);
}

void pokemon_SetPoolExp(Pokemon *pokemon, u32 exp)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->setPoolExp(exp);
}

void pokemon_SetDarkpokemonDataId(Pokemon *pokemon, u16 dataId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mDarkPokemonDataId = dataId;
}

void pokemon_SetFightTrainerPokemonDataId(Pokemon *pokemon, u16 dataId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mFightTrainerPokemonDataId = dataId;
}

void pokemon_SetAmari(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetAmari(pokemon, value);
}

void pokemon_SetPara1Amari(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetPara1Amari(pokemon, value);
}

void pokemon_SetMailId(Pokemon *pokemon, u8 value)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mMailId = value;
}

void pokemon_SetPcboxMark(Pokemon *pokemon, u8 value)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mPcBoxMark = value;
}

void pokemon_SetFlagAmari(Pokemon *pokemon, u8 value)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mFlagAmari = value;
}

void pokemon_SetFuseiFlag(Pokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mFuseiFlag = flag;
}

void pokemon_SetTokuseiFlag(Pokemon *pokemon, u8 flag)
{
    PokemonData *data;

    if (pokemon == 0) {
        return;
    }
    data = pokemonDataBiosGetPtr(pokemonBiosGetPokemonDataId(pokemon));
    if (pokemonDataBiosGetTokuseiDataId(data, POKEMON_DATA_ABILITY_SECOND) == 0) {
        flag = 0;
    }
    pokemon->mTokuseiFlag = flag;
}

void pokemon_SetTamagoFlag(Pokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mTamagoFlag = flag;
}

void pokemon_SetPokerus(Pokemon *pokemon, u8 value)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mPokerus = value;
}

// Contest medal setters. The medals of a Pokemon are the second record of its
// expand status, one byte per contest category; a null Pokemon or a status the
// accessor cannot resolve leaves the call without effect.

void pokemon_SetStrongMedal(Pokemon *pokemon, u8 value)
{
    PokemonExpandStatus *status;

    if (pokemon == 0) {
        return;
    }
    status = pokemonBiosGetExpandStatusPtr(pokemon, 1);
    if (status == 0) {
        return;
    }
    status->strong = value;
}

void pokemon_SetCleverMedal(Pokemon *pokemon, u8 value)
{
    PokemonExpandStatus *status;

    if (pokemon == 0) {
        return;
    }
    status = pokemonBiosGetExpandStatusPtr(pokemon, 1);
    if (status == 0) {
        return;
    }
    status->clever = value;
}

void pokemon_SetCuteMedal(Pokemon *pokemon, u8 value)
{
    PokemonExpandStatus *status;

    if (pokemon == 0) {
        return;
    }
    status = pokemonBiosGetExpandStatusPtr(pokemon, 1);
    if (status == 0) {
        return;
    }
    status->cute = value;
}

void pokemon_SetBeautifulMedal(Pokemon *pokemon, u8 value)
{
    PokemonExpandStatus *status;

    if (pokemon == 0) {
        return;
    }
    status = pokemonBiosGetExpandStatusPtr(pokemon, 1);
    if (status == 0) {
        return;
    }
    status->beautiful = value;
}

void pokemon_SetStyleMedal(Pokemon *pokemon, u8 value)
{
    PokemonExpandStatus *status;

    if (pokemon == 0) {
        return;
    }
    status = pokemonBiosGetExpandStatusPtr(pokemon, 1);
    if (status == 0) {
        return;
    }
    status->style = value;
}

// Contest ribbon setters. Each one writes a single field of the ribbon word of
// the Pokemon and leaves the remaining ribbons alone; a null Pokemon or a
// ribbon word the accessor cannot resolve leaves the call without effect.

void pokemon_SetAmariRibbon(Pokemon *pokemon, u8 value)
{
    PokemonRibbon *ribbon;

    if (pokemon == 0) {
        return;
    }
    ribbon = pokemonBiosGetRibbonPtr(pokemon);
    if (ribbon == 0) {
        return;
    }
    ribbon->amari = value;
}

void pokemon_SetWorldRibbon(Pokemon *pokemon, bool flag)
{
    PokemonRibbon *ribbon;

    if (pokemon == 0) {
        return;
    }
    ribbon = pokemonBiosGetRibbonPtr(pokemon);
    if (ribbon == 0) {
        return;
    }
    ribbon->world = flag;
}

void pokemon_SetEarthRibbon(Pokemon *pokemon, bool flag)
{
    PokemonRibbon *ribbon;

    if (pokemon == 0) {
        return;
    }
    ribbon = pokemonBiosGetRibbonPtr(pokemon);
    if (ribbon == 0) {
        return;
    }
    ribbon->earth = flag;
}

void pokemon_SetNationalRibbon(Pokemon *pokemon, bool flag)
{
    PokemonRibbon *ribbon;

    if (pokemon == 0) {
        return;
    }
    ribbon = pokemonBiosGetRibbonPtr(pokemon);
    if (ribbon == 0) {
        return;
    }
    ribbon->national = flag;
}

void pokemon_SetCountryRibbon(Pokemon *pokemon, bool flag)
{
    PokemonRibbon *ribbon;

    if (pokemon == 0) {
        return;
    }
    ribbon = pokemonBiosGetRibbonPtr(pokemon);
    if (ribbon == 0) {
        return;
    }
    ribbon->country = flag;
}

void pokemon_SetSkyRibbon(Pokemon *pokemon, bool flag)
{
    PokemonRibbon *ribbon;

    if (pokemon == 0) {
        return;
    }
    ribbon = pokemonBiosGetRibbonPtr(pokemon);
    if (ribbon == 0) {
        return;
    }
    ribbon->sky = flag;
}

void pokemon_SetLandRibbon(Pokemon *pokemon, bool flag)
{
    PokemonRibbon *ribbon;

    if (pokemon == 0) {
        return;
    }
    ribbon = pokemonBiosGetRibbonPtr(pokemon);
    if (ribbon == 0) {
        return;
    }
    ribbon->land = flag;
}

void pokemon_SetMarineRibbon(Pokemon *pokemon, bool flag)
{
    PokemonRibbon *ribbon;

    if (pokemon == 0) {
        return;
    }
    ribbon = pokemonBiosGetRibbonPtr(pokemon);
    if (ribbon == 0) {
        return;
    }
    ribbon->marine = flag;
}

void pokemon_SetGanbaRibbon(Pokemon *pokemon, bool flag)
{
    PokemonRibbon *ribbon;

    if (pokemon == 0) {
        return;
    }
    ribbon = pokemonBiosGetRibbonPtr(pokemon);
    if (ribbon == 0) {
        return;
    }
    ribbon->ganba = flag;
}

void pokemon_SetBromideRibbon(Pokemon *pokemon, bool flag)
{
    PokemonRibbon *ribbon;

    if (pokemon == 0) {
        return;
    }
    ribbon = pokemonBiosGetRibbonPtr(pokemon);
    if (ribbon == 0) {
        return;
    }
    ribbon->bromide = flag;
}

void pokemon_SetVictoryRibbon(Pokemon *pokemon, bool flag)
{
    PokemonRibbon *ribbon;

    if (pokemon == 0) {
        return;
    }
    ribbon = pokemonBiosGetRibbonPtr(pokemon);
    if (ribbon == 0) {
        return;
    }
    ribbon->victory = flag;
}

void pokemon_SetWinningRibbon(Pokemon *pokemon, bool flag)
{
    PokemonRibbon *ribbon;

    if (pokemon == 0) {
        return;
    }
    ribbon = pokemonBiosGetRibbonPtr(pokemon);
    if (ribbon == 0) {
        return;
    }
    ribbon->winning = flag;
}

void pokemon_SetChampRibbon(Pokemon *pokemon, bool flag)
{
    PokemonRibbon *ribbon;

    if (pokemon == 0) {
        return;
    }
    ribbon = pokemonBiosGetRibbonPtr(pokemon);
    if (ribbon == 0) {
        return;
    }
    ribbon->champ = flag;
}

// Contest condition of a Pokemon. The fur sheen is its own byte of the record;
// the five contest categories are the first record of the expand status, one
// byte per category.

void pokemon_SetFur(Pokemon *pokemon, u8 value)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mFur = value;
}

void pokemon_SetStrong(Pokemon *pokemon, u8 value)
{
    if (pokemon == 0) {
        return;
    }
    PokemonExpandStatus *status = pokemonBiosGetExpandStatusPtr(pokemon, POKEMON_EXPAND_STATUS_CONDITION);
    if (status == 0) {
        return;
    }
    status->strong = value;
}

void pokemon_SetClever(Pokemon *pokemon, u8 value)
{
    if (pokemon == 0) {
        return;
    }
    PokemonExpandStatus *status = pokemonBiosGetExpandStatusPtr(pokemon, POKEMON_EXPAND_STATUS_CONDITION);
    if (status == 0) {
        return;
    }
    status->clever = value;
}

void pokemon_SetCute(Pokemon *pokemon, u8 value)
{
    if (pokemon == 0) {
        return;
    }
    PokemonExpandStatus *status = pokemonBiosGetExpandStatusPtr(pokemon, POKEMON_EXPAND_STATUS_CONDITION);
    if (status == 0) {
        return;
    }
    status->cute = value;
}

void pokemon_SetBeautiful(Pokemon *pokemon, u8 value)
{
    if (pokemon == 0) {
        return;
    }
    PokemonExpandStatus *status = pokemonBiosGetExpandStatusPtr(pokemon, POKEMON_EXPAND_STATUS_CONDITION);
    if (status == 0) {
        return;
    }
    status->beautiful = value;
}

void pokemon_SetStyle(Pokemon *pokemon, u8 value)
{
    if (pokemon == 0) {
        return;
    }
    PokemonExpandStatus *status = pokemonBiosGetExpandStatusPtr(pokemon, POKEMON_EXPAND_STATUS_CONDITION);
    if (status == 0) {
        return;
    }
    status->style = value;
}

// Friendship of a Pokemon, capped at its maximum value.

void pokemon_SetFriend(Pokemon *pokemon, u16 value)
{
    if (pokemon == 0) {
        return;
    }
    if (value > POKEMON_FRIEND_LEVEL_MAX) {
        value = POKEMON_FRIEND_LEVEL_MAX;
    }
    pokemon->mFriendLevel = value;
}

// Individual values, effort values and calculated battle stats of a Pokemon.
// Each setter forwards to the pokemonBios setter of the same stat.

void pokemon_SetNimblenessRnd(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetNimblenessRnd(pokemon, value);
}

void pokemon_SetSpeDefRnd(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetSpeDefRnd(pokemon, value);
}

void pokemon_SetSpeAtkRnd(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetSpeAtkRnd(pokemon, value);
}

void pokemon_SetPhyDefRnd(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetPhyDefRnd(pokemon, value);
}

void pokemon_SetPhyAtkRnd(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetPhyAtkRnd(pokemon, value);
}

void pokemon_SetMaxHpRnd(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetMaxHpRnd(pokemon, value);
}

void pokemon_SetNimblenessEffort(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetNimblenessEffort(pokemon, value);
}

void pokemon_SetSpeDefEffort(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetSpeDefEffort(pokemon, value);
}

void pokemon_SetSpeAtkEffort(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetSpeAtkEffort(pokemon, value);
}

void pokemon_SetPhyDefEffort(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetPhyDefEffort(pokemon, value);
}

void pokemon_SetPhyAtkEffort(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetPhyAtkEffort(pokemon, value);
}

void pokemon_SetMaxHpEffort(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetMaxHpEffort(pokemon, value);
}

void pokemon_SetNimbleness(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetNimbleness(pokemon, value);
}

void pokemon_SetSpeDef(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetSpeDef(pokemon, value);
}

void pokemon_SetSpeAtk(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetSpeAtk(pokemon, value);
}

void pokemon_SetPhyDef(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetPhyDef(pokemon, value);
}

void pokemon_SetPhyAtk(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetPhyAtk(pokemon, value);
}

void pokemon_SetMaxHp(Pokemon *pokemon, u16 value)
{
    pokemonBiosSetMaxHp(pokemon, value);
}

// Current HP of a Pokemon. The stored value may not leave the record above
// the maximum HP the battle stats give it.

void pokemon_SetHp(Pokemon *pokemon, u16 hp)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mHp = hp;
    u16 maxHp = pokemonBiosGetMaxHp(pokemon);
    if (maxHp < pokemon->mHp) {
        pokemon->mHp = maxHp;
    }
}

void pokemon_SetItemDataId(Pokemon *pokemon, u16 itemDataId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mItemDataId = itemDataId;
}

void pokemon_SetPokemonWazaPpCount(Pokemon *pokemon, u16 slot, u8 count)
{
    PokemonWaza *waza;
    WazaData *data;

    if (pokemon == 0) {
        return;
    }
    waza = pokemonBiosGetPokemonWazaPtr(pokemon, slot, false);
    if (waza == 0) {
        return;
    }
    if (count > POKEMON_PP_UP_COUNT_MAX) {
        count = POKEMON_PP_UP_COUNT_MAX;
    }
    if (pokemonWazaCheckValid(pokemon, slot) == 1) {
        data = wazaDataBiosGetPtr(pokemonBiosGetPokemonWazaDataId(pokemon, slot));
        if (wazaDataBiosGetPp(data) <= POKEMON_PP_UP_BASE_PP_CUTOFF) {
            return;
        }
    }
    waza->ppCount = count;
}

void pokemon_SetPokemonWazaPp(Pokemon *pokemon, u16 slot, u8 pp)
{
    PokemonWaza *waza;
    u8 maxPp;

    if (pokemon == 0) {
        return;
    }
    waza = pokemonBiosGetPokemonWazaPtr(pokemon, slot, false);
    if (waza == 0) {
        return;
    }
    maxPp = pokemonWazaGetMaxPP(pokemon, slot);
    if (maxPp < pp) {
        pp = maxPp;
    }
    waza->pp = pp;
}

void pokemon_SetPokemonWazaDataId(Pokemon *pokemon, u16 slot, u16 dataId)
{
    PokemonWaza *waza;

    if (pokemon == 0) {
        return;
    }
    waza = pokemonBiosGetPokemonWazaPtr(pokemon, slot, false);
    if (waza == 0) {
        return;
    }
    waza->dataId = dataId;
}

void pokemon_SetConditionAmari(Pokemon *pokemon, u32 value)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mConditionAmari = value;
}

void pokemon_SetLevel(Pokemon *pokemon, u8 level)
{
    if (pokemon == 0) {
        return;
    }
    if (level > POKEMON_LEVEL_MAX) {
        return;
    }
    pokemon->mLevel = level;
}

void pokemon_SetExp(Pokemon *pokemon, u32 exp)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mExp = exp;
}

void pokemon_SetNicknamePtr(Pokemon *pokemon, const u16 *name)
{
    if (pokemon == 0 || name == 0) {
        return;
    }
    GScharLenCpy(pokemon->mNickname, name,
                 sizeof(pokemon->mNickname) / sizeof(pokemon->mNickname[0]));
    pokemonBiosSetNicknameOrgPtr(pokemon, name);
}

void pokemon_SetCatchTrainerNamePtr(Pokemon *pokemon, const u16 *name)
{
    if (pokemon == 0 || name == 0) {
        return;
    }
    GScharLenCpy(pokemon->mTrainerName, name,
                 sizeof(pokemon->mTrainerName) / sizeof(pokemon->mTrainerName[0]));
}

void pokemon_SetCatchTrainerRnd(Pokemon *pokemon, u32 rnd)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mCatchTrainerRnd = rnd;
}

void pokemon_SetCatchTrainerSex(Pokemon *pokemon, u8 sex)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mCatchTrainerSex = sex;
}

void pokemon_SetCatchBallId(Pokemon *pokemon, u8 ballId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mCatchBallId = ballId;
}

void pokemon_SetCatchLevel(Pokemon *pokemon, u8 level)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mCatchLevel = level;
}

void pokemon_SetCatchFloorId(Pokemon *pokemon, u16 floorId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mCatchFloorId = floorId;
}

void pokemon_SetRnd(Pokemon *pokemon, u32 rnd)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mPersonality = rnd;
}

void pokemon_SetPokemonDataId(Pokemon *pokemon, u16 dataId)
{
    if (pokemon == 0) {
        return;
    }
    pokemon->mPokemonDataId = dataId;
}

void pokemonDB_SetTukamaetaFlag(u16 species, u32 value)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return;
    }
    GSflagSet(data->mTukamaetaFlagId, value);
}

void pokemonDB_SetMitaFlag(u16 species, u32 value)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return;
    }
    GSflagSet(data->mMitaFlagId, value);
}

u8 fightOutPokemon_GetFixAiDef(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mFixAiDef;
}

u8 fightOutPokemon_GetFixAiWaza(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mFixAiWaza;
}

u8 fightOutPokemon_GetComboFuncId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mComboFuncId;
}

u16 fightOutPokemon_GetOumuWazaAllyDataId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mOumuWazaAllyDataId;
}

FightOutPokemonEnemy *fightOutPokemon_GetFightOutPokemonEnemyPtr(FightOutPokemon *pokemon, u16 index)
{
    if (pokemon == 0) {
        return 0;
    }
    if (index >= FIGHT_OUT_POKEMON_ENEMY_MAX) {
        return 0;
    }
    return &pokemon->mEnemyAry[index];
}

s16 fightOutPokemon_GetIrekaeTargetEntryId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return FIGHT_OUT_POKEMON_IREKAE_TARGET_NONE;
    }
    return pokemon->mIrekaeTargetEntryId;
}

u8 fightOutPokemon_GetExpProcessedFlag(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mExpProcessedFlag;
}

u8 fightOutPokemon_GetKizetuFlag(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mKizetuFlag;
}

s16 fightOutPokemon_GetMyselfDamageSpeValue(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mMyselfDamageSpeValue;
}

s16 fightOutPokemon_GetMyselfDamageAtkValue(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mMyselfDamageAtkValue;
}

s32 fightOutPokemon_GetKaigaraDamageValue(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mKaigaraDamageValue;
}

u8 fightOutPokemon_GetItemKoraetaFlag(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mItemKoraetaFlag;
}

u8 fightOutPokemon_GetIrekaetaFlag(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mIrekaetaFlag;
}

u8 fightOutPokemon_GetNoPressureFlag(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mNoPressureFlag;
}

u8 fightOutPokemon_GetDoTraceFlag(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mDoTraceFlag;
}

u8 fightOutPokemon_GetDoIkakuFlag(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mDoIkakuFlag;
}

u8 fightOutPokemon_GetVanishoffFlag(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mVanishoffFlag;
}

u8 fightOutPokemon_GetReceivesWazaHiraishinFlag(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mReceivesWazaHiraishinFlag;
}

u8 fightOutPokemon_GetDoClearbodyFlag(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mDoClearbodyFlag;
}

u8 fightOutPokemon_GetFightActionFlag(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mFightActionFlag;
}

u8 fightOutPokemon_GetPassPpdecFlag(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mPassPpdecFlag;
}

u8 fightOutPokemon_GetTameWazaFlag(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mTameWazaFlag;
}

u8 fightOutPokemon_GetKonranMyselfAttackFlag(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mKonranMyselfAttackFlag;
}

u16 fightOutPokemon_GetDamageSpeTargetId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mDamageSpeTargetId;
}

s16 fightOutPokemon_GetDamageSpeValue(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mDamageSpeValue;
}

u16 fightOutPokemon_GetDamageAtkTargetId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mDamageAtkTargetId;
}

s16 fightOutPokemon_GetDamageAtkValue(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mDamageAtkValue;
}

s32 *fightOutPokemon_GetWazaMenuCurPtr(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return &pokemon->mWazaMenuCur;
}

u16 fightOutPokemon_GetTokuseiDataId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mTokuseiDataId;
}

u16 fightOutPokemon_GetZokuseiDataId(FightOutPokemon *pokemon, u8 index)
{
    if (pokemon == 0) {
        return 0;
    }
    if (index >= FIGHT_OUT_POKEMON_ZOKUSEI_MAX) {
        return 0;
    }
    return pokemon->mZokuseiDataId[index];
}

FIGHT_ACTION *fightOutPokemon_GetFightActionBuffPtr(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return &pokemon->mFightActionBuff;
}

s16 fightOutPokemon_GetMeetEnemyFightPokemonEntryId(FightOutPokemon *pokemon, u8 index)
{
    if (pokemon == 0) {
        return FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_NONE;
    }
    if (index >= FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_COUNT) {
        return FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_NONE;
    }
    return pokemon->mMeetEnemyFightPokemonEntryId[index];
}

u8 fightOutPokemon_GetSuccessCnt(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mSuccessCnt;
}

u16 fightOutPokemon_GetStockItemDataId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mStockItemDataId;
}

u16 fightOutPokemon_GetUsedItemDataId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mUsedItemDataId;
}

u8 fightOutPokemon_GetNamakeFlag(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mNamakeFlag;
}

FIGHT_WAZA *fightOutPokemon_GetKeepFightWazaPtr(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return &pokemon->mKeepFightWaza;
}

u16 fightOutPokemon_GetOumuWazaDataId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mOumuWazaDataId;
}

u16 fightOutPokemon_GetGamanDamageTargetId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mGamanDamageTargetId;
}

s16 fightOutPokemon_GetGamanDamageValue(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mGamanDamageValue;
}

u16 fightOutPokemon_GetHitWazaZokuseiDataId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return ZOKUSEI_DATA_ID_MYSTERY;
    }
    return pokemon->mHitWazaZokuseiDataId;
}

u16 fightOutPokemon_GetHitWazaDataId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mHitWazaDataId;
}

u16 fightOutPokemon_GetLastReceiveWazaTargetDataId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mLastReceiveWazaTargetDataId;
}

u16 fightOutPokemon_GetLastUseWazaDataId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mLastUseWazaDataId;
}

u16 fightOutPokemon_GetLastSelectWazaDataId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mLastSelectWazaDataId;
}

u16 fightOutPokemon_GetSketchWazaDataId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mSketchWazaDataId;
}

struct NullSequence *fightOutPokemon_GetSequencePtr(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mSequence;
}

u16 fightOutPokemon_GetFightoutTurnCount(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mFightoutTurnCount;
}

u8 fightOutPokemon_GetAbicntAvoid(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mAbicntAvoid;
}

u8 fightOutPokemon_GetAbicntAverage(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mAbicntAverage;
}

u8 fightOutPokemon_GetAbicntNimbleness(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mAbicntNimbleness;
}

u8 fightOutPokemon_GetAbicntSpeDef(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mAbicntSpeDef;
}

u8 fightOutPokemon_GetAbicntSpeAtk(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mAbicntSpeAtk;
}

u8 fightOutPokemon_GetAbicntPhyDef(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mAbicntPhyDef;
}

u8 fightOutPokemon_GetAbicntPhyAtk(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mAbicntPhyAtk;
}

FIGHT_ITEM *fightOutPokemon_GetFightItemPtr(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return &pokemon->mFightItem;
}

s32 fightOutPokemon_GetHitDamage(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return fightWaza_GetHitDamage(fightOutPokemon_GetFightWazaPtr(pokemon));
}

u16 fightOutPokemon_GetTargetId(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return fightWaza_GetTargetDataId(fightOutPokemon_GetFightWazaPtr(pokemon));
}

u16 fightOutPokemon_GetIryoku(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return fightWaza_GetIryoku(fightOutPokemon_GetFightWazaPtr(pokemon));
}

s32 fightOutPokemon_GetDamage(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return fightWaza_GetDamage(fightOutPokemon_GetFightWazaPtr(pokemon));
}

u8 fightOutPokemon_GetIsHit(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return fightWazaIsHit(fightOutPokemon_GetFightWazaPtr(pokemon));
}

u8 fightOutPokemon_GetJoutaiDataId(FightOutPokemon *pokemon, u16 joutaiDataId)
{
    if (pokemon == 0) {
        return 0;
    }
    return fightWazaIsJoutaiDataId(fightOutPokemon_GetFightWazaPtr(pokemon), joutaiDataId);
}

u8 fightOutPokemon_GetCritical(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return fightWaza_GetCritical(fightOutPokemon_GetFightWazaPtr(pokemon));
}

u8 fightOutPokemon_GetDamageValue(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return fightWaza_GetDamageValue(fightOutPokemon_GetFightWazaPtr(pokemon));
}

u16 fightOutPokemon_GetMotoWazaDataId(FightOutPokemon *pokemon)
{
    FIGHT_WAZA *waza;

    if (pokemon == 0) {
        return 0;
    }
    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    if (waza == 0) {
        return 0;
    }
    return fightWaza_GetMotoWazaDataId(waza);
}

u16 fightOutPokemon_GetUseWazaDataId(FightOutPokemon *pokemon)
{
    FIGHT_WAZA *waza;

    if (pokemon == 0) {
        return 0;
    }
    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    if (waza == 0) {
        return 0;
    }
    return fightWaza_GetUseWazaDataId(waza);
}

FIGHT_WAZA *fightOutPokemon_GetFightWazaPtr(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return &pokemon->mFightWaza;
}

_JOUTAI *fightOutPokemon_GetFightoutJoutaiPtr(FightOutPokemon *pokemon, u16 index)
{
    if (pokemon == 0) {
        return 0;
    }
    if (index >= FIGHT_OUT_POKEMON_JOUTAI_COUNT) {
        return 0;
    }
    return &pokemon->mFightoutJoutai[index];
}

FightPokemon *fightOutPokemon_GetFightPokemonHensinBuffPtr(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return &pokemon->mFightPokemonHensinBuff;
}

FightPokemon *fightOutPokemon_GetFightPokemonPtr(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mCurrentPokemon;
}

FightPokemon *fightOutPokemon_GetMotoFightPokemonPtr(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mOriginalPokemon;
}

u8 fightPokemon_GetHokakuFlag(FightPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mBattleData.mHokakuFlag;
}

u8 fightPokemon_GetDarkOutFlag(FightPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mBattleData.mDarkOutFlag;
}

u8 fightPokemon_GetLevelUpFlag(FightPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mBattleData.mLevelUpFlag;
}

u8 fightPokemon_GetCatchEntryFlag(FightPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mBattleData.mCatchEntryFlag;
}

s16 fightPokemon_GetEntryId(FightPokemon *pokemon)
{
    if (pokemon == 0) {
        return FIGHT_POKEMON_ENTRY_NONE;
    }
    return pokemon->mBattleData.mEntryId;
}

_JOUTAI *fightPokemon_GetFightJoutaiPtr(FightPokemon *pokemon, u16 index)
{
    if (pokemon == 0) {
        return 0;
    }
    if (index >= FIGHT_POKEMON_JOUTAI_SLOT_COUNT) {
        return 0;
    }
    return &pokemon->mBattleData.mFightJoutai[index];
}

Pokemon *fightPokemon_GetPokemonBuffPtr(FightPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return &pokemon->mPokemonBuff;
}

Pokemon *fightPokemon_GetMotoPokemonPtr(FightPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mMotoPokemon;
}

u8 pokemon_GetComboPartner(Pokemon *pokemon, u8 slot, u8 role)
{
    if (pokemon == 0) {
        return 0;
    }
    switch (role) {
    case FIGHT_AI_COMBO_ROLE_SECOND:
        switch (slot) {
        case 0:
            return (pokemon->mComboPartnerAll >> 6) & 1;
        case 1:
            return (pokemon->mComboPartnerAll >> 4) & 1;
        case 2:
            return (pokemon->mComboPartnerAll >> 2) & 1;
        case 3:
            return pokemon->mComboPartnerAll & 1;
        }
        return 0;
    case FIGHT_AI_COMBO_ROLE_FIRST:
        switch (slot) {
        case 0:
            return (pokemon->mComboPartnerAll >> 7) & 1;
        case 1:
            return (pokemon->mComboPartnerAll >> 5) & 1;
        case 2:
            return (pokemon->mComboPartnerAll >> 3) & 1;
        case 3:
            return (pokemon->mComboPartnerAll >> 1) & 1;
        }
        return 0;
    }
    return 0;
}

bool pokemon_GetDarkFlag(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->isDarkPokemon();
}

u16 pokemon_GetPoolFriend(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->getPoolFriendLevel();
}

u32 pokemon_GetPoolExp(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->getPoolExp();
}

u16 pokemon_GetInitDp(Pokemon *pokemon)
{
    u16 darkPokemonDataId;

    if (pokemon == 0) {
        return 0;
    }
    darkPokemonDataId = pokemonBiosGetDarkpokemonDataId(pokemon);
    if (darkPokemonDataId == 0) {
        return 0;
    }
    return darkPokemonBiosGetDarkPoint(darkPokemonDataId);
}

u16 pokemon_GetDarkpokemonDataId(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mDarkPokemonDataId;
}

u16 pokemon_GetFightTrainerPokemonDataId(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mFightTrainerPokemonDataId;
}

u8 pokemon_GetNowExpToLevel(Pokemon *pokemon)
{
    u8 growDataId;
    u32 exp;

    if (pokemon == 0) {
        return 0;
    }
    growDataId = pokemonDB_GetGrowDataId(pokemon_GetPokemonDataId(pokemon));
    exp = pokemon_GetExp(pokemon);
    return pokemonGetExpToLevel(growDataId, exp);
}

u8 pokemon_GetSeikaku(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemonGetSeikakuAsRnd(pokemon_GetRnd(pokemon));
}

u8 pokemon_GetFuseiFlag(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mFuseiFlag != 0;
}

u8 pokemon_GetTokuseiFlag(Pokemon *pokemon)
{
    PokemonData *data;

    if (pokemon == 0) {
        return 0;
    }
    data = pokemonDataBiosGetPtr(pokemonBiosGetPokemonDataId(pokemon));
    if (pokemonDataBiosGetTokuseiDataId(data, POKEMON_DATA_ABILITY_SECOND) == 0) {
        return 0;
    }
    return pokemon->mTokuseiFlag != 0;
}

u8 pokemon_GetTamagoFlag(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mTamagoFlag != 0;
}

u8 pokemon_GetPokerus(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mPokerus;
}

u16 pokemon_GetFriend(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mFriendLevel;
}

u16 pokemon_GetNimblenessRnd(Pokemon *pokemon)
{
    return pokemonBiosGetNimblenessRnd(pokemon);
}

u16 pokemon_GetSpeDefRnd(Pokemon *pokemon)
{
    return pokemonBiosGetSpeDefRnd(pokemon);
}

u16 pokemon_GetSpeAtkRnd(Pokemon *pokemon)
{
    return pokemonBiosGetSpeAtkRnd(pokemon);
}

u16 pokemon_GetPhyDefRnd(Pokemon *pokemon)
{
    return pokemonBiosGetPhyDefRnd(pokemon);
}

u16 pokemon_GetPhyAtkRnd(Pokemon *pokemon)
{
    return pokemonBiosGetPhyAtkRnd(pokemon);
}

u16 pokemon_GetMaxHpRnd(Pokemon *pokemon)
{
    return pokemonBiosGetMaxHpRnd(pokemon);
}

u16 pokemon_GetNimbleness(Pokemon *pokemon)
{
    return pokemonBiosGetNimbleness(pokemon);
}

u16 pokemon_GetSpeDef(Pokemon *pokemon)
{
    return pokemonBiosGetSpeDef(pokemon);
}

u16 pokemon_GetSpeAtk(Pokemon *pokemon)
{
    return pokemonBiosGetSpeAtk(pokemon);
}

u16 pokemon_GetPhyDef(Pokemon *pokemon)
{
    return pokemonBiosGetPhyDef(pokemon);
}

u16 pokemon_GetPhyAtk(Pokemon *pokemon)
{
    return pokemonBiosGetPhyAtk(pokemon);
}

u16 pokemon_GetMaxHp(Pokemon *pokemon)
{
    return pokemonBiosGetMaxHp(pokemon);
}

u16 pokemon_GetHp(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mHp;
}

u16 pokemon_GetItemDataId(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mItemDataId;
}

u8 pokemon_GetPokemonWazaPpCount(Pokemon *pokemon, u16 slot)
{
    PokemonWaza *waza;

    if (pokemon == 0) {
        return 0;
    }
    waza = pokemonBiosGetPokemonWazaPtr(pokemon, slot, true);
    if (waza == 0) {
        return 0;
    }
    return waza->ppCount;
}

u8 pokemon_GetPokemonWazaPp(Pokemon *pokemon, u16 slot)
{
    PokemonWaza *waza;

    if (pokemon == 0) {
        return 0;
    }
    waza = pokemonBiosGetPokemonWazaPtr(pokemon, slot, true);
    if (waza == 0) {
        return 0;
    }
    return waza->pp;
}

u16 pokemon_GetPokemonWazaDataId(Pokemon *pokemon, u16 slot)
{
    PokemonWaza *waza;

    if (pokemon == 0) {
        return 0;
    }
    waza = pokemonBiosGetPokemonWazaPtr(pokemon, slot, true);
    if (waza == 0) {
        return 0;
    }
    return waza->dataId;
}

u8 pokemon_GetHinsi(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon_GetHp(pokemon) == 0;
}

u8 pokemon_GetLevel(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mLevel;
}

u32 pokemon_GetExp(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mExp;
}

u16 *pokemon_GetName(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mNickname;
}

u32 pokemon_GetCatchTrainerRnd(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mCatchTrainerRnd;
}

u8 pokemon_GetCatchBallId(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mCatchBallId;
}

GamedataAttest *pokemon_GetAttest(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return &pokemon->mAttest;
}

u32 pokemon_GetRnd(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mPersonality;
}

u16 pokemon_GetPokemonDataId(Pokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return pokemon->mPokemonDataId;
}

u32 pokemonDB_GetPkxDataId(u16 species)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return 0;
    }
    return data->mPkxDataId;
}

u32 pokemonDB_GetTukamaetaFlag(u16 species)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return 0;
    }
    return GSflagGet(data->mTukamaetaFlagId);
}

u16 pokemonDB_GetShout(u16 species)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return 0;
    }
    return data->mShout;
}

u32 pokemonDB_GetVoice(u16 species)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return 0;
    }
    return data->mVoice;
}

u16 pokemonDB_GetWeight(u16 species)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return 0;
    }
    return data->mWeight;
}

u32 pokemonDB_GetPokebodyId(u16 species, u16 rare)
{
    PokemonBody *body;

    body = pokemonDataBiosGetCgDataPtr(pokemonDataBiosGetPtr(species), rare);
    if (body == 0) {
        return 0;
    }
    return body->mPokebodyId;
}

u8 pokemonDB_GetTeachWaza(u16 species, u16 index)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return 0;
    }
    if (index >= POKEMON_DATA_TEACH_WAZA_COUNT || index <= -1) {
        return 0;
    }
    return data->mTeachWaza[index] != 0;
}

u16 pokemonDB_GetGetWazaDataId(u16 species, u16 index)
{
    PokemonLevelUpMove *waza;

    waza = pokemonDataBiosGetGetWazaPtr(pokemonDataBiosGetPtr(species), index);
    if (waza == 0) {
        return 0;
    }
    return waza->mWazaDataId;
}

u8 pokemonDB_GetGetWazaLevel(u16 species, u16 index)
{
    PokemonLevelUpMove *waza;

    waza = pokemonDataBiosGetGetWazaPtr(pokemonDataBiosGetPtr(species), index);
    if (waza == 0) {
        return 0;
    }
    return waza->mLevel;
}

u8 pokemonDB_GetTokuseiDataId(u16 species, u16 index)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return 0;
    }
    if (index >= POKEMON_DATA_ABILITY_COUNT) {
        return 0;
    }
    return data->mTokuseiDataId[index];
}

u8 pokemonDB_GetZokuseiDataId(u16 species, u16 index)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return 0;
    }
    if (index >= POKEMON_DATA_TYPE_COUNT) {
        return 0;
    }
    return data->mZokuseiDataId[index];
}

u16 pokemonDB_GetItemDataId(u16 species, u16 index)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return 0;
    }
    if (index >= POKEMON_DATA_ITEM_COUNT) {
        return 0;
    }
    return data->mItemDataId[index];
}

u16 pokemonDB_GetInitFriend(u16 species)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return 0;
    }
    return data->mInitFriend;
}

u8 pokemonDB_GetSexRatio(u16 species)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return 0;
    }
    return data->mSexRatio;
}

u8 pokemonDB_GetGet(u16 species)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return 0;
    }
    return data->mCatchRate;
}

u8 pokemonDB_GetGrowDataId(u16 species)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return 0;
    }
    return data->mGrowDataId;
}

u16 pokemonDB_GetGiveExp(u16 species)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return 0;
    }
    return data->mGiveExp;
}

u16 pokemonDB_GetBasisNimbleness(u16 species)
{
    PokemonBaseStats *stats;

    stats = pokemonDataBiosGetBasisStatusPtr(pokemonDataBiosGetPtr(species), POKEMON_DATA_BASE_STATS);
    if (stats == 0) {
        return 0;
    }
    return stats->mNimbleness;
}

u16 pokemonDB_GetBasisSpeDef(u16 species)
{
    PokemonBaseStats *stats;

    stats = pokemonDataBiosGetBasisStatusPtr(pokemonDataBiosGetPtr(species), POKEMON_DATA_BASE_STATS);
    if (stats == 0) {
        return 0;
    }
    return stats->mSpecialDefense;
}

u16 pokemonDB_GetBasisSpeAtk(u16 species)
{
    PokemonBaseStats *stats;

    stats = pokemonDataBiosGetBasisStatusPtr(pokemonDataBiosGetPtr(species), POKEMON_DATA_BASE_STATS);
    if (stats == 0) {
        return 0;
    }
    return stats->mSpecialAttack;
}

u16 pokemonDB_GetBasisPhyDef(u16 species)
{
    PokemonBaseStats *stats;

    stats = pokemonDataBiosGetBasisStatusPtr(pokemonDataBiosGetPtr(species), POKEMON_DATA_BASE_STATS);
    if (stats == 0) {
        return 0;
    }
    return stats->mPhysicalDefense;
}

u16 pokemonDB_GetBasisPhyAtk(u16 species)
{
    PokemonBaseStats *stats;

    stats = pokemonDataBiosGetBasisStatusPtr(pokemonDataBiosGetPtr(species), POKEMON_DATA_BASE_STATS);
    if (stats == 0) {
        return 0;
    }
    return stats->mPhysicalAttack;
}

u16 pokemonDB_GetBasisMaxHp(u16 species)
{
    PokemonBaseStats *stats;

    stats = pokemonDataBiosGetBasisStatusPtr(pokemonDataBiosGetPtr(species), POKEMON_DATA_BASE_STATS);
    if (stats == 0) {
        return 0;
    }
    return stats->mMaxHp;
}

u32 pokemonDB_GetName(u16 species)
{
    PokemonData *data;

    data = pokemonDataBiosGetPtr(species);
    if (data == 0) {
        return 0;
    }
    return data->mNameMessageId;
}

}
