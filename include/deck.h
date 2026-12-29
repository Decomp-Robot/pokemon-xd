#ifndef DECK_H
#define DECK_H

#include <types.h>
#include <darkPokemon.h>
#include <messageIds.h>

#ifdef __cplusplus
#include <Pokemon.h>

extern "C" {
void deckInit(void);
#endif

/* File-system archive groups the fight resources are read from. */
enum DeckResourceGroup {
    DECK_RESOURCE_GROUP = 2114,  /* the deck archive group */
    COMMON_RESOURCE_GROUP = 10   /* the common archive group */
};

/* Deck archive files use FSYS data type 26. Each resource word packs the
 * archive file ID and that data type. */
enum DeckResourceDataType {
    DECK_RESOURCE_DATA_TYPE = 26
};

enum DeckResourcePacking {
    DECK_RESOURCE_FILE_ID_SHIFT = 16,
    DECK_RESOURCE_DATA_TYPE_SHIFT = 9
};

#define DECK_RESOURCE_ID(fileId) \
    (((fileId) << DECK_RESOURCE_FILE_ID_SHIFT) | \
     (DECK_RESOURCE_DATA_TYPE << DECK_RESOURCE_DATA_TYPE_SHIFT))

enum DeckResourceId {
    DECK_RESOURCE_BINGO = DECK_RESOURCE_ID(6219),
    DECK_RESOURCE_COLOSSEUM = DECK_RESOURCE_ID(6220),
    DECK_RESOURCE_DARK_POKEMON = DECK_RESOURCE_ID(6221),
    DECK_RESOURCE_HUNDRED = DECK_RESOURCE_ID(6222),
    DECK_RESOURCE_IMASUGU = DECK_RESOURCE_ID(6223),
    DECK_RESOURCE_STORY = DECK_RESOURCE_ID(6224),
    DECK_RESOURCE_VIRTUAL = DECK_RESOURCE_ID(6225),
    DECK_RESOURCE_SAMPLE = DECK_RESOURCE_ID(6495),
    DECK_RESOURCE_BINGO_EU = DECK_RESOURCE_ID(8786),
    DECK_RESOURCE_COLOSSEUM_EU = DECK_RESOURCE_ID(8787),
    DECK_RESOURCE_DARK_POKEMON_EU = DECK_RESOURCE_ID(8788),
    DECK_RESOURCE_HUNDRED_EU = DECK_RESOURCE_ID(8789),
    DECK_RESOURCE_IMASUGU_EU = DECK_RESOURCE_ID(8790),
    DECK_RESOURCE_STORY_EU = DECK_RESOURCE_ID(8791),
    DECK_RESOURCE_VIRTUAL_EU = DECK_RESOURCE_ID(8792),
    DECK_RESOURCE_SAMPLE_EU = DECK_RESOURCE_ID(8793)
};

#undef DECK_RESOURCE_ID

enum DeckColosseumTrainerId {
    DECK_COLOSSEUM_TRAINER_ID_NONE,
    DECK_COLOSSEUM_TRAINER_ID_MIROR_B_PYRITE_1,
    DECK_COLOSSEUM_TRAINER_ID_MIROR_B_PYRITE_2,
    DECK_COLOSSEUM_TRAINER_ID_MIROR_B_PYRITE_3,
    DECK_COLOSSEUM_TRAINER_ID_MIROR_B_PYRITE_4,
    DECK_COLOSSEUM_TRAINER_ID_MIROR_B_REALGAM_1,
    DECK_COLOSSEUM_TRAINER_ID_MIROR_B_REALGAM_2,
    DECK_COLOSSEUM_TRAINER_ID_MIROR_B_REALGAM_3,
    DECK_COLOSSEUM_TRAINER_ID_MIROR_B_REALGAM_4,
    DECK_COLOSSEUM_TRAINER_ID_RESILA,
    DECK_COLOSSEUM_TRAINER_ID_MONAR,
    DECK_COLOSSEUM_TRAINER_ID_RAFERT,
    DECK_COLOSSEUM_TRAINER_ID_JUPEX,
    DECK_COLOSSEUM_TRAINER_ID_HAXER,
    DECK_COLOSSEUM_TRAINER_ID_MESTIL,
    DECK_COLOSSEUM_TRAINER_ID_NOVIL,
    DECK_COLOSSEUM_TRAINER_ID_ORILL,
    DECK_COLOSSEUM_TRAINER_ID_NOSTAL,
    DECK_COLOSSEUM_TRAINER_ID_OSTIX,
    DECK_COLOSSEUM_TRAINER_ID_TARBIL,
    DECK_COLOSSEUM_TRAINER_ID_TEBU,
    DECK_COLOSSEUM_TRAINER_ID_SELLIS,
    DECK_COLOSSEUM_TRAINER_ID_MIFIS,
    DECK_COLOSSEUM_TRAINER_ID_TIRUK,
    DECK_COLOSSEUM_TRAINER_ID_FOSS,
    DECK_COLOSSEUM_TRAINER_ID_AFTIN,
    DECK_COLOSSEUM_TRAINER_ID_FEPER,
    DECK_COLOSSEUM_TRAINER_ID_HALSION,
    DECK_COLOSSEUM_TRAINER_ID_MALEX,
    DECK_COLOSSEUM_TRAINER_ID_RELZA,
    DECK_COLOSSEUM_TRAINER_ID_HEBSON,
    DECK_COLOSSEUM_TRAINER_ID_TOKO,
    DECK_COLOSSEUM_TRAINER_ID_ARULE,
    DECK_COLOSSEUM_TRAINER_ID_AGOLL,
    DECK_COLOSSEUM_TRAINER_ID_AXON,
    DECK_COLOSSEUM_TRAINER_ID_POLOT,
    DECK_COLOSSEUM_TRAINER_ID_BESTOL,
    DECK_COLOSSEUM_TRAINER_ID_PILIOT,
    DECK_COLOSSEUM_TRAINER_ID_NISTIL,
    DECK_COLOSSEUM_TRAINER_ID_HILEON,
    DECK_COLOSSEUM_TRAINER_ID_CARBEN,
    DECK_COLOSSEUM_TRAINER_ID_GREEL,
    DECK_COLOSSEUM_TRAINER_ID_HERLAM,
    DECK_COLOSSEUM_TRAINER_ID_LESTOR,
    DECK_COLOSSEUM_TRAINER_ID_LOVRINA,
    DECK_COLOSSEUM_TRAINER_ID_LOBEL,
    DECK_COLOSSEUM_TRAINER_ID_MAKEL,
    DECK_COLOSSEUM_TRAINER_ID_LIMAR,
    DECK_COLOSSEUM_TRAINER_ID_SNATTLE,
    DECK_COLOSSEUM_TRAINER_ID_NAVU,
    DECK_COLOSSEUM_TRAINER_ID_PIXEN,
    DECK_COLOSSEUM_TRAINER_ID_DAKS,
    DECK_COLOSSEUM_TRAINER_ID_GORIGAN,
    DECK_COLOSSEUM_TRAINER_ID_REKIX,
    DECK_COLOSSEUM_TRAINER_ID_DARGS,
    DECK_COLOSSEUM_TRAINER_ID_NAONO,
    DECK_COLOSSEUM_TRAINER_ID_CHOBIN,
    DECK_COLOSSEUM_TRAINER_ID_BIDEN,
    DECK_COLOSSEUM_TRAINER_ID_JEDO,
    DECK_COLOSSEUM_TRAINER_ID_WAKIN,
    DECK_COLOSSEUM_TRAINER_ID_GONZAP,
    DECK_COLOSSEUM_TRAINER_ID_JEBOL,
    DECK_COLOSSEUM_TRAINER_ID_LOAR,
    DECK_COLOSSEUM_TRAINER_ID_FELPS,
    DECK_COLOSSEUM_TRAINER_ID_ARDOS,
    DECK_COLOSSEUM_TRAINER_ID_LEST,
    DECK_COLOSSEUM_TRAINER_ID_EBSON,
    DECK_COLOSSEUM_TRAINER_ID_KLEPT,
    DECK_COLOSSEUM_TRAINER_ID_ELDES
};

u32 deckGetTrainerCount(void);
u32 getDeckResourceID(u32 deckId);
char *getDeckMsgID(u16 encounterId, u8 trainerSlot);
void deckInitDarkPokemon(DarkPokemon *pokemon);

extern u32 deck_group_data_number;
extern enum MessageId deck_group_data[];

#ifdef __cplusplus
}

/* Stat categories addressed in mStatusDetermVal, in table order. */
enum DeckStatusDetermIndex {
    DECK_STATUS_DETERM_PHY_ATK = 0,
    DECK_STATUS_DETERM_PHY_DEF = 1,
    DECK_STATUS_DETERM_SPE_ATK = 2,
    DECK_STATUS_DETERM_SPE_DEF = 3,
    DECK_STATUS_DETERM_NIMBLENESS = 4,
    DECK_STATUS_DETERM_AVOID = 6
};

/* One entry of the status determination table: the upper and lower bounds of
 * a single category share one byte, the maximum in the high nibble and the
 * minimum in the low nibble. */
struct DeckStatusDetermVal {
    u8 mMax : 4;
    u8 mMin : 4;
};

enum FIGHT_AI_FIX_ACT_ID {
    FIGHT_AI_FIX_ACT_ID_NONE,
    FIGHT_AI_FIX_ACT_ID_CHASE_FIRST,
    FIGHT_AI_FIX_ACT_ID_FREE_LEAD,
    FIGHT_AI_FIX_ACT_ID_SWEEP_FIRST,
    FIGHT_AI_FIX_ACT_ID_LEAD_THEN_FIRST,
    FIGHT_AI_FIX_ACT_ID_FIRST_LOOP,
    FIGHT_AI_FIX_ACT_ID_FIRST_THEN_FREE,
    FIGHT_AI_FIX_ACT_ID_FREE_LOOP,
    FIGHT_AI_FIX_ACT_ID_FREE_TRIPLE,
    FIGHT_AI_FIX_ACT_ID_FREE_LOOP_2,
    FIGHT_AI_FIX_ACT_ID_FREE_PAIR,
    FIGHT_AI_FIX_ACT_ID_FREE_TRIPLE_LOOP,
    FIGHT_AI_FIX_ACT_ID_MIXED_KEEP,
    FIGHT_AI_FIX_ACT_ID_SLOT1_STALL,
    FIGHT_AI_FIX_ACT_ID_FREE_TRIPLE_LOOP_2,
    FIGHT_AI_FIX_ACT_ID_OORE,
    FIGHT_AI_FIX_ACT_ID_SECOND_THEN_FIRST,
    FIGHT_AI_FIX_ACT_ID_COUNT
};

static const u8 TRAINER_ITEM_SLOT_COUNT = 4;

/*
 * A trainer's authored battle-deck record: the party slots, AI selector,
 * combo settings and presentation data used when that trainer appears.
 */
class DeckTrainer {
public:
    static DeckTrainer *getDeckTrainerObj(u32 index);
    u8 getComboActive(u8 index) const;
    u16 getComboID(u8 index) const;
    u16 getFixedActionID() const;
    void setAIID(u16 id);
    u16 getAIID() const;
    void setPokemonDataID(u8 index, u16 id);
    u16 getDarkPokemonDataID(u8 index) const;
    u16 getPokemonDataID(u8 index) const;
    void setTrainerMsg(u8 index, u16 id);
    u16 getTrainerMsg(u8 index) const;
    void setIntroWZX(u16 id);
    u16 getIntroWZX() const;
    void setTrainerPKX(u16 id);
    u16 getTrainerPKX() const;
    void setTrainerItem(u8 index, u16 id);
    u16 getTrainerItem(u8 index) const;
    void setTrainerName(u16 id);
    u16 getTrainerName() const;
    void setTrainerKind(u8 kind);
    u8 getTrainerKind() const;

    u16 getIDNameOffset() const
    {
        if (this == NULL) return 0;
        return mIDNameOffset;
    }

private:
    bool isDarkPokemon(u8 index) const
    {
        if (this == NULL) return false;
        if (index >= 6) return false;
        return (mDarkPokemonSlotMask & (1 << index)) != 0;
    }

    u16 mIDNameOffset;
    u8 mUnknown[2];
    u8 mDarkPokemonSlotMask;
    u8 mTrainerKind;
    u16 mTrainerName;
    u16 mTrainerItem[TRAINER_ITEM_SLOT_COUNT];
    u16 mTrainerPKX;
    u16 mIntroWZX;
    u16 mTrainerMsg[4];
    u16 mPokemonDataID[6];
    u16 mAIID;
    u16 mFixedActionID;
    u16 mComboID[4];
    u8 mComboActive[4];
};

/*
 * Deck trainer AI parameters: the per-trainer rates, thresholds and decision
 * flags the deck AI reads. The accessors work on the record in place and
 * accept a null record.
 */
class DeckTrainerAI {
public:
    static DeckTrainerAI *getDeckTrainerAIObj(u32 index);

    void setTotalCorrection(u8 correction);
    u8 getTotalCorrection() const;

    void setWazaKindParam(u8 index, u8 param);
    u8 getWazaKindParam(u8 index) const;
    void setWazaKindID(u8 index, u16 id);
    u16 getWazaKindID(u8 index) const;

    void setAttrTypeParam(u8 index, u8 param);
    u8 getAttrTypeParam(u8 index) const;
    void setAttrTypeID(u8 index, u8 id);
    u8 getAttrTypeID(u8 index) const;

    void setLastPPDetermRate(u8 rate);
    u8 getLastPPDetermRate() const;
    void setLowHPDetermRate(u8 rate);
    u8 getLowHPDetermRate() const;
    u8 getAnnihilateDetermRate() const;
    void setHitRate(u8 rate);
    u8 getHitRate() const;
    void setItemUseRate(u8 rate);
    u8 getItemUseRate() const;
    void setPokeChgRate(u8 rate);
    u8 getPokeChgRate() const;

    void setStatusDetermValTotalMin(u8 value);
    u8 getStatusDetermValTotalMin() const;
    void setStatusDetermValTotalMax(u8 value);
    u8 getStatusDetermValTotalMax() const;
    u8 getStatusDetermValMin(u8 index) const;
    u8 getStatusDetermValMax(u8 index) const;

    void setRespectPokemonCondJuge(bool value);
    bool getRespectPokemonCondJuge() const;
    void setRespectWazaRiskJudge(bool value);
    bool getRespectWazaRiskJudge() const;
    void setRespectWazaHit(bool value);
    bool getRespectWazaHit() const;
    void setRespectRole(bool value);
    bool getRespectRole() const;
    void setRespectWazaAssmntVal(bool value);
    bool getRespectWazaAssmntVal() const;
    void setSelectRandomWaza(bool value);
    bool getSelectRandomWaza() const;
    void setSelectRandomDefence(bool value);
    bool getSelectRandomDefence() const;
    void setCalcWazaDamage(bool value);
    bool getCalcWazaDamage() const;
    void setAbilityDetermination(bool value);
    bool getAbilityDetermination() const;
    void setAttrDetermination(bool value);
    bool getAttrDetermination() const;
    void setRespectKeyPlayer(bool value);
    bool getRespectKeyPlayer() const;
    void setSelectAceBoss(bool value);
    bool getSelectAceBoss() const;
    void setOrder(bool value);
    bool getOrder() const;
    void setNotSameWeekPoint(bool value);
    bool getNotSameWeekPoint() const;
    void setSelectRandomPokemon(bool value);
    bool getSelectRandomPokemon() const;

private:
    // 0x00: AI decision flags.
    u8 mSelectRandomPokemon : 1;
    u8 mNotSameWeekPoint : 1;
    u8 mOrder : 1;
    u8 mSelectAceBoss : 1;
    u8 mRespectKeyPlayer : 1;
    u8 mAttrDetermination : 1;
    u8 mAbilityDetermination : 1;
    u8 mCalcWazaDamage : 1;
    // 0x01: AI decision flags.
    u8 mSelectRandomDefence : 1;
    u8 mSelectRandomWaza : 1;
    u8 mRespectWazaAssmntVal : 1;
    u8 mRespectRole : 1;
    u8 mRespectWazaHit : 1;
    u8 mRespectWazaRiskJudge : 1;
    u8 mRespectPokemonCondJuge : 1;
    u8 mUnusedFlag : 1; // 0x01 bit 0: unused.
    u8 mUnused[2]; // 0x02
    DeckStatusDetermVal mStatusDetermVal[8]; // 0x04: determination range of each stat the AI judges.
    u8 mStatusDetermValTotalMax; // 0x0C
    u8 mStatusDetermValTotalMin; // 0x0D
    u8 mPokeChgRate; // 0x0E
    u8 mItemUseRate; // 0x0F
    u8 mHitRate; // 0x10
    u8 mAnnihilateDetermRate; // 0x11
    u8 mLowHPDetermRate; // 0x12
    u8 mLastPPDetermRate; // 0x13
    u8 mAttrTypeID[2]; // 0x14
    u8 mAttrTypeParam[2]; // 0x16
    u16 mWazaKindID[2]; // 0x18
    u8 mWazaKindParam[2]; // 0x1C
    u8 mTotalCorrection; // 0x1E
};

/* Shadow Pokemon parameters stored in the Dark Pokemon deck. */
class DeckDarkPokemon {
public:
    static DeckDarkPokemon *getDeckDarkPokemonObj(u32 darkID);
    u8 getUnderTakerFlag() const;
    u8 getRevers() const;
    bool isScenarioPokemon() const;
    u16 getDarkWaza(s8 index) const;
    u16 getBonusExp() const;
    u16 getInitDarkPoint() const;
    u16 getDeckPokemonID() const;
    u8 getPlayerLevel() const;
    u8 getSnatchRatio() const;
    u8 getWorth() const;

private:
    friend void deckInitDarkPokemon(DarkPokemon *pokemon);

    u8 mWorth;
    u8 mSnatchRatio;
    u8 mPlayerLevel;
    u8 mScenarioPokemon : 1;
    u8 mReservedFlags : 7;
    u32 mDeckPokemonID;
    u16 mInitDarkPoint;
    u16 mBonusExp;
    u16 mDarkWaza[4];
    u8 mRevers;
    u8 mUnderTakerFlag;
    u8 mReserved[2];
};

enum DeckPokemonStat {
    DECK_POKEMON_STAT_HP,
    DECK_POKEMON_STAT_ATTACK,
    DECK_POKEMON_STAT_DEFENSE,
    DECK_POKEMON_STAT_SP_ATTACK,
    DECK_POKEMON_STAT_SP_DEFENSE,
    DECK_POKEMON_STAT_SPEED,
    DECK_POKEMON_STAT_COUNT
};

/* A Pokemon's battle-deck settings, including its authored stats and moves. */
class DeckPokemon {
public:
    u8 getRandomSetting() const;
    u8 getTokuseiFlag() const;
    u8 getSex() const;
    u8 getSeikakuID() const;
    u8 getComboPartnerAll() const;
    u16 getWazaID(u8 index) const;
    u8 getStatusEffort(u8 index) const;
    u8 getStatusRnd(u8 index) const;
    u8 getKeyPlayer() const;
    u8 getRole() const;
    u16 getHoldItem() const;
    u8 getFriendLevel() const;
    int getLevel() const;
    u16 getPokemonID() const;

    void setPokemonID(u16 id)
    {
        if (this == NULL) return;
        mPokemonID = id;
    }
    void setLevel(u8 level)
    {
        if (this == NULL) return;
        mLevel = level;
    }
    void setFriendLevel(u8 friendLevel)
    {
        if (this == NULL) return;
        mFriendLevel = friendLevel;
    }
    void setSeikakuID(u8 seikakuID)
    {
        if (this == NULL) return;
        mSeikakuID = seikakuID;
    }
    void setTokuseiFlag(u16 tokuseiFlag)
    {
        if (this == NULL) return;
        mTokuseiFlag = tokuseiFlag;
    }
    void setStatusEffort(u8 index, u8 value)
    {
        if (this == NULL) return;
        if (index >= DECK_POKEMON_STAT_COUNT) return;
        mStatusEffort[index] = value;
    }
    void setStatusRnd(u8 index, u8 value)
    {
        if (this == NULL) return;
        if (index >= DECK_POKEMON_STAT_COUNT) return;
        mStatusRnd[index] = value;
    }
    void setWazaID(u8 index, u16 id)
    {
        if (this == NULL) return;
        if (index >= POKEMON_WAZA_COUNT) return;
        mWazaID[index] = id;
    }

    u16 mPokemonID;
    u8 mLevel;
    u8 mFriendLevel;
    u16 mHoldItem;
    u8 mRole;
    u8 mKeyPlayer;
    u8 mStatusRnd[DECK_POKEMON_STAT_COUNT];
    u8 mStatusEffort[DECK_POKEMON_STAT_COUNT];
    u16 mWazaID[POKEMON_WAZA_COUNT];

private:
    u8 mReserved;
    u8 mComboPartnerAll;

public:
    u8 mSeikakuID : 5;
    u8 mSex : 2;
    u8 mTokuseiFlag : 1;

private:
    u8 mRandomSetting : 1;
    u8 mReservedFlags : 7;
};
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Number of Shadow Pokemon entries the deck holds. */
u32 deckGetDarkPokemonSize(void);

/* The deck's Shadow Pokemon entry for a dark pokemon ID, or NULL when the
 * deck has no entry with that ID. */
#ifdef __cplusplus
DeckDarkPokemon *deckGetDeckDarkPokemon(u32 darkID);
#else
struct DeckDarkPokemon;
struct DeckDarkPokemon *deckGetDeckDarkPokemon(u32 darkID);
#endif

#ifdef __cplusplus
DeckPokemon *getDeckPokemonObj(u32 index);
void deckCreate(u16 pokemonDataId, u16 pokemonId, Pokemon *pokemon);
void deckRegister(u32 group, u32 resId);
void deckUnRegister(u32 group, u32 resId);
}
#endif

#endif
