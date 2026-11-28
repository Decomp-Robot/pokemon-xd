#ifndef FIGHT_OUT_POKEMON_H
#define FIGHT_OUT_POKEMON_H

#include <types.h>
#include <fightWaza.h>
#include <itemFightItem.h>

// Deployed Pokemon record owned by the battle module.
typedef struct FightPokemon FightPokemon;
typedef struct FightOutPokemon FightOutPokemon;
struct NullSequence;

static const unsigned int FIGHT_OUT_POKEMON_MEET_ENEMY_MAX = 12;
static const unsigned int FIGHT_OUT_POKEMON_ZOKUSEI_MAX = 2;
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
    FightPokemon *getFightPokemonPtr();
#endif
    FightPokemon *mOriginalPokemon;
    FightPokemon *mCurrentPokemon;
    u8 _008[0x640];
    struct FIGHT_WAZA mFightWaza;
    struct FIGHT_WAZA mKeepFightWaza;
    FIGHT_ITEM mFightItem;
    struct NullSequence *mSequence;
    u8 _7B0[5];
    u8 mAbicntAverage;
    u8 _7B6[6];
    u16 mFightoutTurnCount;
    u16 mMeetEnemyFightPokemonEntryId[FIGHT_OUT_POKEMON_MEET_ENEMY_MAX];
    u8 _7D6[0x32];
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

#endif
