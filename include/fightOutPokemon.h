#ifndef FIGHT_OUT_POKEMON_H
#define FIGHT_OUT_POKEMON_H

#include <types.h>
#include <fightAction.h>
#include <fightPokemonRecord.h>
#include <fightWaza.h>
#include <itemFightItem.h>
#include <joutai.h>

// Deployed Pokemon record owned by the battle module.
typedef struct FightOutPokemon FightOutPokemon;
struct NullSequence;

static const unsigned int FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_COUNT = 12;
static const s16 FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_NONE = -1;
static const unsigned int FIGHT_OUT_POKEMON_JOUTAI_COUNT = 52;
static const unsigned int FIGHT_OUT_POKEMON_ZOKUSEI_MAX = 2;
static const s32 FIGHT_OUT_POKEMON_KAIGARA_DAMAGE_INVALID = 65535;

enum FightOutPokemonZokuseiSlot {
    FIGHT_OUT_POKEMON_ZOKUSEI_SLOT_FIRST,
    FIGHT_OUT_POKEMON_ZOKUSEI_SLOT_SECOND
};
static const unsigned int FIGHT_OUT_POKEMON_ENEMY_MAX = 4;
static const s16 FIGHT_OUT_POKEMON_IREKAE_TARGET_NONE = -1;

// An opponent a deployed Pokemon has fought: the opponent itself, the move the
// opponent last used, the hp it entered the fight with and the damage it took.
struct FightOutPokemonEnemy {
    FightOutPokemon *mTargetFightOutPokemon;
    u16 mOumuWazaDataId;
    u16 mInitHp;
    u16 mDamage;
};

struct FightOutPokemon {
#ifdef __cplusplus
    void setComboFuncId(u8 comboFuncId);
    u8 getComboFuncId();
    FightPokemon *getFightPokemonPtr();
#endif
    FightPokemon *mOriginalPokemon;
    FightPokemon *mCurrentPokemon;
    FightPokemon mFightPokemonHensinBuff;
    _JOUTAI mFightoutJoutai[FIGHT_OUT_POKEMON_JOUTAI_COUNT];
    struct FIGHT_WAZA mFightWaza;
    struct FIGHT_WAZA mKeepFightWaza;
    FIGHT_ITEM mFightItem;
    struct NullSequence *mSequence;
    u8 mAbicntPhyAtk;
    u8 mAbicntPhyDef;
    u8 mAbicntSpeAtk;
    u8 mAbicntSpeDef;
    u8 mAbicntNimbleness;
    u8 mAbicntAverage;
    u8 mAbicntAvoid;
    u8 mReservedBeforeHensin;
    u16 mHensinMotoPkxId;
    u16 mReservedAfterHensin;
    u16 mFightoutTurnCount;
    s16 mMeetEnemyFightPokemonEntryId[FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_COUNT];
    FIGHT_ACTION mFightActionBuff;
    u16 mZokuseiDataId[FIGHT_OUT_POKEMON_ZOKUSEI_MAX];
    u16 mTokuseiDataId;
    s32 mWazaMenuCur;
    u8 mComboFuncId;
    u8 mFixAiWaza;
    u8 mFixAiDef;
    u8 mReservedByte;
    u16 mSketchWazaDataId;
    u16 mLastSelectWazaDataId;
    u16 mLastUseWazaDataId;
    u16 mLastReceiveWazaTargetDataId;
    u16 mHitWazaDataId;
    u16 mHitWazaZokuseiDataId;
    s16 mGamanDamageValue;
    u16 mGamanDamageTargetId;
    u16 mOumuWazaDataId;
    u16 mOumuWazaAllyDataId;
    u8 mNamakeFlag;
    u8 mSuccessCnt;
    u16 mUsedItemDataId;
    u16 mStockItemDataId;
    u16 mReservedHalfword;
    s16 mDamageAtkValue;
    u16 mDamageAtkTargetId;
    s16 mDamageSpeValue;
    u16 mDamageSpeTargetId;
    u8 mMahiNoAttackFlag;
    u8 mKonranMyselfAttackFlag;
    u8 mOutWazaKoukanaiFlag;
    u8 mTameWazaFlag;
    u8 mItemNigeruFlag;
    u8 mHuuinNoAttackFlag;
    u8 mMeroMeroNoAttackFlag;
    u8 mKanashibariNoAttackFlag;
    u8 mChouhatsuNoAttackFlag;
    u8 mIchamonNoAttackFlag;
    u8 mHirumuNoAttackFlag;
    u8 mPassPpdecFlag;
    u8 mFightActionFlag;
    u8 mDoClearbodyFlag;
    u8 mReceivesWazaHiraishinFlag;
    u8 mVanishoffFlag;
    u8 mDoIkakuFlag;
    u8 mDoTraceFlag;
    u8 mNoPressureFlag;
    u8 mIrekaetaFlag;
    u8 mItemKoraetaFlag;
    s32 mKaigaraDamageValue;
    s16 mMyselfDamageAtkValue;
    u16 mMyselfDamageAtkTargetId;
    s16 mMyselfDamageSpeValue;
    u16 mMyselfDamageSpeTargetId;
    u8 mKizetuFlag;
    u8 mExpProcessedFlag;
    s16 mIrekaeTargetEntryId;
    struct FightOutPokemonEnemy mEnemyAry[FIGHT_OUT_POKEMON_ENEMY_MAX];
};

#ifdef __cplusplus
extern "C" {
#endif

u8 fightOutPokemon_GetKonranMyselfAttackFlag(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetDamageSpeTargetId(FightOutPokemon *pokemon);
s16 fightOutPokemon_GetDamageSpeValue(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetDamageAtkTargetId(FightOutPokemon *pokemon);
s16 fightOutPokemon_GetDamageAtkValue(FightOutPokemon *pokemon);
s32 *fightOutPokemon_GetWazaMenuCurPtr(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetTokuseiDataId(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetZokuseiDataId(FightOutPokemon *pokemon, u8 index);
FIGHT_ACTION *fightOutPokemon_GetFightActionBuffPtr(FightOutPokemon *pokemon);
s16 fightOutPokemon_GetMeetEnemyFightPokemonEntryId(FightOutPokemon *pokemon, u8 index);
u8 fightOutPokemon_GetSuccessCnt(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetStockItemDataId(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetUsedItemDataId(FightOutPokemon *pokemon);
u8 fightOutPokemon_GetNamakeFlag(FightOutPokemon *pokemon);
FIGHT_WAZA *fightOutPokemon_GetKeepFightWazaPtr(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetOumuWazaDataId(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetGamanDamageTargetId(FightOutPokemon *pokemon);
s16 fightOutPokemon_GetGamanDamageValue(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetHitWazaZokuseiDataId(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetHitWazaDataId(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetLastReceiveWazaTargetDataId(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetLastUseWazaDataId(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetLastSelectWazaDataId(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetSketchWazaDataId(FightOutPokemon *pokemon);
struct NullSequence *fightOutPokemon_GetSequencePtr(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetFightoutTurnCount(FightOutPokemon *pokemon);
u8 fightOutPokemon_GetAbicntAvoid(FightOutPokemon *pokemon);
u8 fightOutPokemon_GetAbicntAverage(FightOutPokemon *pokemon);
u8 fightOutPokemon_GetAbicntNimbleness(FightOutPokemon *pokemon);
u32 fightOutPokemon_GetKanseiSndId(FightOutPokemon *pokemon);
u8 fightOutPokemon_GetAbicntSpeDef(FightOutPokemon *pokemon);
u8 fightOutPokemon_GetAbicntSpeAtk(FightOutPokemon *pokemon);
u8 fightOutPokemon_GetAbicntPhyDef(FightOutPokemon *pokemon);
u8 fightOutPokemon_GetAbicntPhyAtk(FightOutPokemon *pokemon);
FIGHT_ITEM *fightOutPokemon_GetFightItemPtr(FightOutPokemon *pokemon);
s32 fightOutPokemon_GetHitDamage(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetTargetId(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetIryoku(FightOutPokemon *pokemon);
s32 fightOutPokemon_GetDamage(FightOutPokemon *pokemon);
u8 fightOutPokemon_GetIsHit(FightOutPokemon *pokemon);
u8 fightOutPokemon_GetJoutaiDataId(FightOutPokemon *pokemon, u16 joutaiDataId);
u8 fightOutPokemon_GetCritical(FightOutPokemon *pokemon);
u8 fightOutPokemon_GetDamageValue(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetMotoWazaDataId(FightOutPokemon *pokemon);
u16 fightOutPokemon_GetUseWazaDataId(FightOutPokemon *pokemon);
FIGHT_WAZA *fightOutPokemon_GetFightWazaPtr(FightOutPokemon *pokemon);
_JOUTAI *fightOutPokemon_GetFightoutJoutaiPtr(FightOutPokemon *pokemon, u16 index);
FightPokemon *fightOutPokemon_GetFightPokemonHensinBuffPtr(FightOutPokemon *pokemon);
FightPokemon *fightOutPokemon_GetFightPokemonPtr(FightOutPokemon *pokemon);
FightPokemon *fightOutPokemon_GetMotoFightPokemonPtr(FightOutPokemon *pokemon);

#ifdef __cplusplus
}
#endif

#endif
