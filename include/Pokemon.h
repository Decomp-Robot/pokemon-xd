#ifndef POKEMON_H
#define POKEMON_H

#include <types.h>
#include <string.h>
#include <gamedata.h>
#include <darkPokemon.h>
#include <pokemonNature.h>

enum PokemonExpandStatusIndex {
    POKEMON_EXPAND_STATUS_CONDITION = 0,
    POKEMON_EXPAND_STATUS_MEDAL = 1,
    POKEMON_EXPAND_STATUS_COUNT = 2
};

// Contest record of a Pokemon's expand status: the five contest categories in
// the order the status field ids select them. A Pokemon holds two of these
// records, one with the contest values themselves and one with the medals it
// won in each category.
typedef struct PokemonExpandStatus {
    u8 style; // 0x0
    u8 beautiful; // 0x1
    u8 cute; // 0x2
    u8 clever; // 0x3
    u8 strong; // 0x4
} PokemonExpandStatus;

// Pokemon -- party/battle pokemon record.
typedef struct Pokemon Pokemon;
typedef struct POKEMON_DATA_dd_ PokemonData;

typedef struct PokemonRibbon {
    u8 champ : 1;
    u8 winning : 1;
    u8 victory : 1;
    u8 bromide : 1;
    u8 ganba : 1;
    u8 marine : 1;
    u8 land : 1;
    u8 sky : 1;
    u8 country : 1;
    u8 national : 1;
    u8 earth : 1;
    u8 world : 1;
    u32 amari : 8;
} PokemonRibbon;

// Move record of a Pokemon. The move data ID names the move in the slot, the
// PP is what the slot has left and the PP count is the number of PP ups the
// move holds. A Pokemon carries four of these records.
typedef struct PokemonWaza {
    u16 dataId; // 0x0
    u8 pp; // 0x2
    u8 ppCount; // 0x3
} PokemonWaza;

typedef struct PokemonStatusRnd {
    u8 mMaxHp;
    u8 mPhyAtk;
    u8 mPhyDef;
    u8 mSpeAtk;
    u8 mSpeDef;
    u8 mNimbleness;

#ifdef __cplusplus
    void setNimbleness(u8 value);
    u8 getNimbleness() const;
    void setSpeDef(u8 value);
    u8 getSpeDef() const;
    void setSpeAtk(u8 value);
    u8 getSpeAtk() const;
    void setPhyDef(u8 value);
    u8 getPhyDef() const;
    void setPhyAtk(u8 value);
    u8 getPhyAtk() const;
    void setMaxHp(u8 value);
    u8 getMaxHp() const;
#endif
} PokemonStatusRnd;

enum PokemonLimit {
    POKEMON_LEVEL_LIMIT = 100,
    POKEMON_FRIEND_LIMIT = 255,
    POKEMON_EFFORT_LIMIT = 100,
    POKEMON_TOTAL_EFFORT_LIMIT = 510,
    POKEMON_WAZA_COUNT = 4,
    POKEMON_PP_UP_LIMIT = 3
};

static const s8 POKEMON_WAZA_SLOT_NONE = -1;

#define POKEMON_NAME_CAPACITY 11

struct FightPokemon;
struct NullSequence;
struct Pokemon {
    u16 mPokemonDataId; // 0x00: species data ID.
    u16 mItemDataId; // 0x02: held item data ID.
    u16 mHp; // 0x04: current HP.
    u16 mFriendLevel; // 0x06: friendship.
    u16 mCatchFloorId; // 0x08: floor where the Pokemon was caught.
    u16 mAmari;
    u16 mPara1Amari;
    u8 mCatchLevel; // 0x0E: level when caught.
    u8 mCatchBallId; // 0x0F: ball used to catch it.
    u8 mCatchTrainerSex; // 0x10: sex of the catching trainer.
    u8 mLevel; // 0x11: current level.
    u8 mFur; // 0x12: fur sheen.
    u8 mPokerus; // 0x13: Pokerus infection.
    u8 mPcBoxMark; // 0x14
    u8 mMailId; // 0x15: mail held by the Pokemon.
    u8 mCondition; // 0x16
    u8 mConditionCount; // 0x17
    u8 mConditionTurn; // 0x18
    u8 mConditionTurnNow; // 0x19
    u8 mFlagAmari; // 0x1A: spare flag byte.
    u8 _1B[2];
    u8 mTamagoFlag : 1;
    u8 mTokuseiFlag : 1;
    u8 mFuseiFlag : 1;
    u8 : 5;
    u8 _1E[2];
    u32 mExp; // 0x20: total experience.
    u32 mCatchTrainerRnd; // 0x24: catch trainer random identity value.
    u32 mPersonality; // 0x28: personality value.
    u32 mConditionAmari; // 0x2C: spare status-condition bits kept for GBA link conversion.
    u32 mEventGetFlag; // 0x30: event acquisition flag.
    GamedataAttest mAttest; // 0x34: origin/version attestation.
    u16 mTrainerName[POKEMON_NAME_CAPACITY];
    u16 mNickname[POKEMON_NAME_CAPACITY];
    u16 mOriginalNickname[POKEMON_NAME_CAPACITY];
    u8 _7A[2];
    PokemonRibbon mRibbonData;
    PokemonWaza mWaza[POKEMON_WAZA_COUNT];
    u16 mHpStat; // 0x90
    u16 mAttackStat; // 0x92
    u16 mDefenseStat; // 0x94
    u16 mSpecialAttackStat; // 0x96
    u16 mSpecialDefenseStat; // 0x98
    u16 mSpeedStat; // 0x9A
    u16 mHpEffort; // 0x9C
    u16 mAttackEffort; // 0x9E
    u16 mDefenseEffort; // 0xA0
    u16 mSpecialAttackEffort; // 0xA2
    u16 mSpecialDefenseEffort; // 0xA4
    u16 mSpeedEffort; // 0xA6
    PokemonStatusRnd mStatusRnd;
    PokemonExpandStatus mExpandStatus[POKEMON_EXPAND_STATUS_COUNT]; // 0xAE: contest values and medals.
    u16 mFightTrainerPokemonDataId; // 0xB8: trainer Pokemon record ID.
    u16 mDarkPokemonDataId; // 0xBA
    u8 mComboPartnerAll; // 0xBC
    u8 _BD[7];

#ifdef __cplusplus
    Pokemon &operator=(const Pokemon &other)
    {
        memcpy(this, &other, sizeof(Pokemon));
        return *this;
    }
    void setReversMode(bool enabled);
    bool isReversMode() const;
    bool isHatena() const;
    bool isFuseiFlag() const;
    GamedataAttest *getAttest();
    void setConditionTurnNow(u8 value);
    u8 getConditionTurnNow() const;
    void setConditionTurn(u8 value);
    u8 getConditionTurn() const;
    void setConditionCount(u8 value);
    u8 getConditionCount() const;
    void setCondition(u8 value);
    u8 getCondition() const;
    void setPara1Amari(u16 value);
    void setAmari(u16 value);
    void setPcboxMark(u8 value);
    void setFriendLevel(u16 level);
    void setNimblenessRnd(u16 value);
    void setSpeDefRnd(u16 value);
    void setSpeAtkRnd(u16 value);
    void setPhyDefRnd(u16 value);
    void setPhyAtkRnd(u16 value);
    void setMaxHpRnd(u16 value);
    void setExp(u32 exp);
    void setMaxHpEffort(u16 value);
    void setPhyAtkEffort(u16 value);
    void setPhyDefEffort(u16 value);
    void setSpeAtkEffort(u16 value);
    void setSpeDefEffort(u16 value);
    void setNimblenessEffort(u16 value);
    void setMaxHp(u16 value);
    void setPhyAtk(u16 value);
    void setPhyDef(u16 value);
    void setSpeAtk(u16 value);
    void setSpeDef(u16 value);
    void setNimbleness(u16 value);
    void setHp(u16 hp);
    void setItemDataId(u16 id);
    void setNicknameOrgPtr(u16 *name);
    void setNicknamePtr(u16 *name);
    void setCatchTrainerNamePtr(u16 *name);
    void setCatchFloorId(u16 catchFloorId);
    void setCatchLevel(u8 catchLevel);
    void setCatchBallId(u8 catchBallId);
    void setCatchTrainerSex(u8 sex);
    void setRnd(unsigned long rnd);
    void clear();
    bool checkValid() const;
    void setPoolFriendLevel(u16 level);
    void setPoolExp(unsigned long exp);
    void setDarkPoint(float point);
    void setDarkPointDirect(long point);
    u16 getPoolFriendLevel() const;
    unsigned long getPoolExp() const;
    float getDarkPoint() const;
    long getDarkPointDirect() const;
    u16 getDarkpokemonDataID() const;
    u8 getSex() const;
    u8 isTokuseiFlag() const;
    static bool isRareParam(unsigned long trainerRnd, unsigned long pokemonRnd);
    u16 getPokemonDataId() const;
    u16 getHp() const;
    u8 getLevel() const;
    u16* getNicknamePtr();
    const DarkPokemon* getDarkPokemon() const;
    DarkPokemon* getDarkPokemon();
    PokemonData* getPokemonDataPtr() const;
    u16 getItemDataId() const;
    u16 getFriendLevel() const;
    u8 getPcboxMark() const;
    u16 getNimblenessRnd() const;
    u16 getSpeDefRnd() const;
    u16 getSpeAtkRnd() const;
    u16 getPhyDefRnd() const;
    u16 getPhyAtkRnd() const;
    u16 getMaxHpRnd() const;
    u16 getNimblenessEffort() const;
    u16 getSpeDefEffort() const;
    u16 getSpeAtkEffort() const;
    u16 getPhyDefEffort() const;
    u16 getPhyAtkEffort() const;
    u16 getMaxHpEffort() const;
    u16 getNimbleness() const;
    u16 getSpeDef() const;
    u16 getSpeAtk() const;
    u16 getPhyDef() const;
    u16 getPhyAtk() const;
    u16 getMaxHp() const;
    bool isLegend() const;
    bool isRare() const;
    u8 getSeikaku() const;
    void initCondition();
    void copyCondition(const Pokemon *other);
    PokemonWaza *getPokemonWaza(u16 index);
    bool isDarkPokemon() const;
    unsigned long getRnd() const;
    unsigned long getCatchTrainerRnd() const;
    void setCatchTrainerRnd(unsigned long rnd);
    u16 getPara1Amari() const;
    u16 getAmari() const;
    PokemonRibbon* getRibbon();
#endif
};

// Friendship changes selected by the event that caused them.
enum POKEMON_FRIEND_FILTER_ID {
    POKEMON_FRIEND_FILTER_LEVEL_UP,
    POKEMON_FRIEND_FILTER_UNK1,
    POKEMON_FRIEND_FILTER_UNK2,
    POKEMON_FRIEND_FILTER_ENTER_FIGHT, // the pokemon joined the player's side of the fight.
    POKEMON_FRIEND_FILTER_LEARN_MOVE,
    POKEMON_FRIEND_FILTER_WALK,
    POKEMON_FRIEND_FILTER_FAINT_IN_FIGHT,
    POKEMON_FRIEND_FILTER_FAINT_FROM_POISON,
    POKEMON_FRIEND_FILTER_FAINT_LEVEL_GAP // An opposing Pokemon is at least 30 levels higher.
};

// Species the game singles out wherever it inspects a pokemon record.
enum POKEMON_SPECIES_ID {
    POKEMON_SPECIES_PARASECT = 47,
    POKEMON_SPECIES_RAPIDASH = 78,
    POKEMON_SPECIES_ELECTRODE = 101,
    POKEMON_SPECIES_GYARADOS = 130,
    POKEMON_SPECIES_EEVEE = 133,
    POKEMON_SPECIES_VAPOREON = 134,
    POKEMON_SPECIES_JOLTEON = 135,
    POKEMON_SPECIES_FLAREON = 136,
    POKEMON_SPECIES_ARTICUNO = 144,
    POKEMON_SPECIES_MEWTWO = 150,
    POKEMON_SPECIES_MEW = 151,
    POKEMON_SPECIES_PICHU = 172,
    POKEMON_SPECIES_TOGEPI = 175,
    POKEMON_SPECIES_ESPEON = 196,
    POKEMON_SPECIES_UMBREON = 197,
    POKEMON_SPECIES_ANNON = 201,
    POKEMON_SPECIES_STEELIX = 208,
    POKEMON_SPECIES_RAIKOU = 243,
    POKEMON_SPECIES_RUGIA = 249,
    POKEMON_SPECIES_HOUOU = 250,
    POKEMON_SPECIES_SHEDINJA = 303,
    POKEMON_SPECIES_SPHEAL = 341,
    POKEMON_SPECIES_PLUSLE = 353,
    POKEMON_SPECIES_MINUN = 354,
    POKEMON_SPECIES_KIRLIA = 393,
    POKEMON_SPECIES_DEOXYS = 410,
    POKEMON_SPECIES_USOHACHI = 413,
    POKEMON_SPECIES_GONBE = 414
};

// Balls the caught-ball field of a record can hold.
enum POKEMON_CATCH_BALL {
    POKEMON_CATCH_BALL_NONE = 0, // no ball recorded.
    POKEMON_CATCH_BALL_POKE_BALL = 4,
    POKEMON_CATCH_BALL_MAX = 12
};

// Fields read out of a pokemon with pokemonGetStatus.
enum POKEMON_STATUS_FIELD {
    POKEMON_STATUS_FIELD_SPECIES = 110, // species of the pokemon.
    POKEMON_STATUS_FIELD_PID = 111, // personality value used to fit the pokemon's data.
    POKEMON_STATUS_FIELD_ATTEST = 112, // attest record; gamedataGetStatus(record, 2) selects the origin text.
    POKEMON_STATUS_FIELD_MET_PLACE = 113, // place the pokemon was caught in.
    POKEMON_STATUS_FIELD_MET_LEVEL = 114, // level the pokemon was caught at.
    POKEMON_STATUS_FIELD_CAUGHT_BALL = 115, // ball the pokemon was caught in.
    POKEMON_STATUS_FIELD_TRAINER_ID = 117, // id of the trainer that met the pokemon.
    POKEMON_STATUS_FIELD_TRAINER_NAME = 118, // name of that trainer.
    POKEMON_STATUS_FIELD_NICKNAME = 119, // name the pokemon is given.
    POKEMON_STATUS_FIELD_EXP = 121, // total experience of the pokemon.
    POKEMON_STATUS_FIELD_LEVEL = 122, // level the pokemon is on.
    POKEMON_STATUS_FIELD_WAZA_ID = 127, // waza id of the given waza slot.
    POKEMON_STATUS_FIELD_WAZA_PP = 128, // current PP of the given waza slot.
    POKEMON_STATUS_FIELD_WAZA_PP_COUNT = 129, // PP-ups spent on the given waza slot, 0 to 3.
    POKEMON_STATUS_FIELD_HELD_ITEM = 130,
    POKEMON_STATUS_FIELD_HP = 131, // current HP.
    POKEMON_STATUS_FIELD_HP_MAX = 135, // maximum HP.
    POKEMON_STATUS_FIELD_ATTACK = 136, // battle stats shown on the summary page.
    POKEMON_STATUS_FIELD_DEFENSE = 137, // physical defense.
    POKEMON_STATUS_FIELD_SP_ATTACK = 138, // special attack.
    POKEMON_STATUS_FIELD_SP_DEFENSE = 139, // special defense.
    POKEMON_STATUS_FIELD_SPEED = 140, // nimbleness/speed.
    POKEMON_STATUS_FIELD_HP_EFFORT = 141, // effort values the pokemon earned for its stats.
    POKEMON_STATUS_FIELD_ATTACK_EFFORT = 142,
    POKEMON_STATUS_FIELD_DEFENSE_EFFORT = 143,
    POKEMON_STATUS_FIELD_SP_ATTACK_EFFORT = 144,
    POKEMON_STATUS_FIELD_SP_DEFENSE_EFFORT = 145,
    POKEMON_STATUS_FIELD_SPEED_EFFORT = 146,
    POKEMON_STATUS_FIELD_HP_IV = 147, // individual values the debug editor may set directly.
    POKEMON_STATUS_FIELD_ATTACK_IV = 148,
    POKEMON_STATUS_FIELD_DEFENSE_IV = 149,
    POKEMON_STATUS_FIELD_SP_ATTACK_IV = 150,
    POKEMON_STATUS_FIELD_SP_DEFENSE_IV = 151,
    POKEMON_STATUS_FIELD_SPEED_IV = 152,
    POKEMON_STATUS_FIELD_FRIEND_LEVEL = 153, // friendship level of the pokemon.
    POKEMON_STATUS_FIELD_CHAMP_RIBBON = 163,
    POKEMON_STATUS_FIELD_WINNING_RIBBON = 164,
    POKEMON_STATUS_FIELD_VICTORY_RIBBON = 165,
    POKEMON_STATUS_FIELD_BROMIDE_RIBBON = 166,
    POKEMON_STATUS_FIELD_GANBA_RIBBON = 167,
    POKEMON_STATUS_FIELD_MARINE_RIBBON = 168,
    POKEMON_STATUS_FIELD_LAND_RIBBON = 169,
    POKEMON_STATUS_FIELD_SKY_RIBBON = 170,
    POKEMON_STATUS_FIELD_COUNTRY_RIBBON = 171,
    POKEMON_STATUS_FIELD_NATIONAL_RIBBON = 172,
    POKEMON_STATUS_FIELD_EARTH_RIBBON = 173,
    POKEMON_STATUS_FIELD_WORLD_RIBBON = 174,
    POKEMON_STATUS_FIELD_AMARI_RIBBON = 175,
    POKEMON_STATUS_FIELD_STYLE_MEDAL = 176,
    POKEMON_STATUS_FIELD_BEAUTIFUL_MEDAL = 177,
    POKEMON_STATUS_FIELD_CUTE_MEDAL = 178,
    POKEMON_STATUS_FIELD_CLEVER_MEDAL = 179,
    POKEMON_STATUS_FIELD_STRONG_MEDAL = 180,
    POKEMON_STATUS_FIELD_POKERUS = 181, // pokerus of the pokemon.
    POKEMON_STATUS_FIELD_TAMAGO_FLAG = 182, // egg flag of the pokemon.
    POKEMON_STATUS_FIELD_ABILITY_SLOT = 183, // which of the species abilities the pokemon uses.
    POKEMON_STATUS_FIELD_SEX = 186, // sex of the pokemon.
    POKEMON_STATUS_FIELD_MARKINGS = 187, // markings the pokemon wears.
    POKEMON_STATUS_FIELD_MAIL_ID = 188,
    POKEMON_STATUS_FIELD_AMARI = 190,
    POKEMON_STATUS_FIELD_NATURE = 191, // nature index, into the nature table.
    POKEMON_STATUS_FIELD_SHINY = 193,
    POKEMON_STATUS_FIELD_WAZA_SEALED = 194, // non-zero while the waza pages stay closed.
    POKEMON_STATUS_FIELD_DARK_ID = 195, // dark pokemon record of the pokemon, zero while it is not dark.
    POKEMON_STATUS_FIELD_DARK_POINTS = 197,
    POKEMON_STATUS_FIELD_POOL_EXP = 198, // experience pooled for the pokemon while it is dark.
    POKEMON_STATUS_FIELD_POOL_FRIEND = 199, // friendship pooled for the pokemon while it is dark.
    POKEMON_STATUS_FIELD_REVERSE_MODE = 200,
    POKEMON_STATUS_FIELD_FIGHT_TRAINER_INDEX = 201, // fight trainer slot that owns the pokemon.
    POKEMON_STATUS_FIELD_FIGHT_JOUTAI = 205, // status-effect record of the party pokemon.
    POKEMON_STATUS_FIELD_LEVEL_UP_FLAG = 208, // fight record: set once the pokemon has gained a level.
    POKEMON_STATUS_FIELD_DARK_OUT_FLAG = 209,
    POKEMON_STATUS_FIELD_FIGHT_HOKAKU_FLAG = 210, // fight record: set once the pokemon has been captured.
    POKEMON_STATUS_FIELD_FIGHTOUT_JOUTAI = 216, // status-effect record of the fight-out pokemon.
    POKEMON_STATUS_FIELD_IS_HIT = 224, // result of the current Pokemon's move hit check.
    POKEMON_STATUS_FIELD_ATTACK_STAGE = 230,
    POKEMON_STATUS_FIELD_DEFENSE_STAGE = 231,
    POKEMON_STATUS_FIELD_SP_ATTACK_STAGE = 232,
    POKEMON_STATUS_FIELD_SP_DEFENSE_STAGE = 233,
    POKEMON_STATUS_FIELD_SPEED_STAGE = 234,
    POKEMON_STATUS_FIELD_ACCURACY_STAGE = 235,
    POKEMON_STATUS_FIELD_EVASION_STAGE = 236,
    POKEMON_STATUS_FIELD_WAZA_CURSOR = 257, // Returns a pointer to the saved move cursor.
    POKEMON_STATUS_FIELD_DAMAGE_ATK_VALUE = 258,
    POKEMON_STATUS_FIELD_DAMAGE_ATK_TARGET_ID = 259,
    POKEMON_STATUS_FIELD_DAMAGE_SPE_VALUE = 260,
    POKEMON_STATUS_FIELD_DAMAGE_SPE_TARGET_ID = 261,
    POKEMON_STATUS_FIELD_MAHI_NO_ATTACK_FLAG = 262,
    POKEMON_STATUS_FIELD_KONRAN_MYSELF_ATTACK_FLAG = 263,
    POKEMON_STATUS_FIELD_OUT_WAZA_KOUKANAI_FLAG = 264,
    POKEMON_STATUS_FIELD_TAME_WAZA_FLAG = 265,
    POKEMON_STATUS_FIELD_ITEM_NIGERU_FLAG = 266,
    POKEMON_STATUS_FIELD_HUUN_NO_ATTACK_FLAG = 267,
    POKEMON_STATUS_FIELD_MERO_MERO_NO_ATTACK_FLAG = 268,
    POKEMON_STATUS_FIELD_KANASHIBARI_NO_ATTACK_FLAG = 269,
    POKEMON_STATUS_FIELD_CHOUHATSU_NO_ATTACK_FLAG = 270,
    POKEMON_STATUS_FIELD_ICHAMON_NO_ATTACK_FLAG = 271,
    POKEMON_STATUS_FIELD_HIRUMU_NO_ATTACK_FLAG = 272,
};

// Fields read out of the species table with pokemonGetStatus(NULL, speciesId, field, index).
enum POKEMON_BIOS_FIELD {
    POKEMON_BIOS_FIELD_DEFAULT_NAME = 1, // default name of the species.
    POKEMON_BIOS_FIELD_HAS_ABILITY2 = 23, // non-zero when the species has a second ability.
    POKEMON_BIOS_FIELD_FACE_ID = 91 // index 0: normal face; index 1: shiny face.
};

// Marking bits of Pokemon field POKEMON_STATUS_FIELD_MARKINGS (0xBB). Slot N
// is visible when its bit is set; the bit drives the slot sprite of the same slot.
enum POKEMON_MARKING {
    POKEMON_MARKING_SLOT0 = 8, // marking slot 0.
    POKEMON_MARKING_SLOT1 = 4, // marking slot 1.
    POKEMON_MARKING_SLOT2 = 2, // marking slot 2.
    POKEMON_MARKING_SLOT3 = 1, // marking slot 3.
};

// Pokerus active-infection mask of Pokemon field POKEMON_STATUS_FIELD_POKERUS (0xB5).
// A non-zero low nibble draws the infected icon; a zero nibble with a non-zero
// byte draws the cured icon.
enum POKEMON_POKERUS {
    POKEMON_POKERUS_ACTIVE_MASK = 0xF, // active pokerus infection in the low nibble.
};

enum { POKEMON_STATUS_CONDITION = 124, POKEMON_STATUS_HP = 131 };

#ifdef __cplusplus
extern "C" {
#endif
u16 pokemon_GetHp(Pokemon *pokemon);
u16 pokemon_GetMaxHp(Pokemon *pokemon);
u16 pokemon_GetFriend(Pokemon *pokemon);
u8 pokemon_GetLevel(Pokemon *pokemon);
u32 pokemon_GetExp(Pokemon *pokemon);
u16 pokemon_GetItemDataId(Pokemon *pokemon);
u16 pokemon_GetNimbleness(Pokemon *pokemon);
u8 pokemon_GetHinsi(Pokemon *pokemon);
s32 pokemonGetNowHpPercentage(Pokemon *pokemon);
u16 pokemonGetNowHpWaruValue(Pokemon *pokemon, u16 divisor, u16 wazaDataId);
u16 pokemonGetMaxHpWaruValue(Pokemon *pokemon, u16 divisor);
u8 pokemonIsNokoriHpFollowing(Pokemon *pokemon, u16 divisor);
void pokemon_SetHp(Pokemon *pokemon, u16 hp);
void pokemonInitJoutai(Pokemon *pokemon);
u32 pokemonGetJoutaiMsgId(Pokemon *pokemon);
void pokemonInitJoutaiDataId(Pokemon *pokemon, u16 joutaiID);

/* pokemonGetStatus query IDs. POKEMON_STATUS_SPECIES reads the record's
   species halfword (zero for an empty slot); POKEMON_STATUS_MOVE reads the
   move ID of the slot the fourth argument selects. */
enum PokemonStatusQuery {
    POKEMON_QUERY_PKX_DATA_ID = 102,
    POKEMON_STATUS_SPECIES = 110,
    POKEMON_STATUS_MOVE = 127,
    POKEMON_QUERY_LEVEL = 122,
    POKEMON_QUERY_SPECIES = 110,
    /* type data ID of the type slot the fourth argument selects; the second
       argument names the species when no record is given. */
    POKEMON_QUERY_SPECIES_TYPE = 22,
    POKEMON_QUERY_MOVE_PP = 128,
    POKEMON_QUERY_ATTACK = 136,
    POKEMON_QUERY_DEFENSE = 137,
    POKEMON_QUERY_SPECIAL_ATTACK = 138,
    POKEMON_QUERY_SPECIAL_DEFENSE = 139,
    POKEMON_QUERY_SPEED = 140,
    POKEMON_QUERY_IS_FAINTED = 123,
    POKEMON_QUERY_MOVE_ID = 127,
    POKEMON_QUERY_PARTY_RECORD = 204,
    POKEMON_QUERY_FIGHT_SEQUENCE = 238
};

enum PokemonSex {
    POKEMON_SEX_MALE = 0,
    POKEMON_SEX_FEMALE = 1,
    POKEMON_SEX_NONE = 2,
};

enum PokemonAilment {
    POKEMON_CONDITION_NONE = 0,
    POKEMON_CONDITION_POISON = 3,
    POKEMON_CONDITION_BAD_POISON = 4,
    POKEMON_CONDITION_PARALYSIS = 5,
    POKEMON_CONDITION_BURN = 6,
    POKEMON_CONDITION_FREEZE = 7,
    POKEMON_CONDITION_SLEEP = 8,
};

#ifdef __cplusplus
bool pokemonCheckValid(Pokemon *pokemon);
bool pokemonDataCheckValid(Pokemon *pokemon, u16 species);
bool pokemonCheckSetMonohiroi(Pokemon *pokemon);
#else
u8 pokemonCheckValid(Pokemon *pokemon);
u8 pokemonDataCheckValid(Pokemon *pokemon, u16 species);
u8 pokemonCheckSetMonohiroi(Pokemon *pokemon);
#endif
u8 pokemonCheckFightOut(Pokemon *pokemon);
void pokemonGetMezamerupower(Pokemon *pokemon, u16 *iryoku, u16 *zokusei);
u16 pokemonGetTokuseiDataId(Pokemon *pokemon);
// Selects which of the species' two abilities the pokemon uses.
void pokemonSetTokuseiFlag(Pokemon *pokemon, s32 abilitySlot);
u16 pokemon_GetPokemonDataId(Pokemon *pokemon);
u16 battlePokemonStatusGetCurrentHp(Pokemon *pokemon);
// The field ID may select party data or deployed fight-record data.
s32 pokemonGetStatus(void *record, u16 speciesId, u16 field, u16 elementIndex);
void pokemonSetStatus(void *record, u16 speciesId, u16 fieldID, u16 index, unsigned long value);
void pokemonSetOnZukanFlag(Pokemon *pokemon, u8 flag);
void pokemonSetOnDarkPokemonFlag(Pokemon *pokemon, u8 snagged);
void pokemon_SetCatchTrainerRnd(Pokemon *pokemon, u32 rnd);
void pokemon_SetRnd(Pokemon *pokemon, u32 rnd);
bool pokemonIsDarkPokemon(Pokemon *pokemon);
u8 pokemonIsJoutaiNormal(Pokemon *pokemon);
u8 pokemonIsJoutaiKaragenki(Pokemon *pokemon);
u16 pokemonGetJoutaiMenuSpriteId(Pokemon *pokemon);
u16 pokemonGetJoutaiDataId(Pokemon *pokemon);
f32 pokemonGetDp(Pokemon *pokemon);
u8 pokemonIsJoutaiDataId(Pokemon *pokemon, u16 joutaiID);
s16 pokemonGetCountAsJoutaiDataId(Pokemon *pokemon, u16 joutaiID);
s8 pokemonGetNowKaisuuJoutaiDataId(Pokemon *pokemon, u16 joutaiID);
s8 pokemonGetKaisuuJoutaiDataId(Pokemon *pokemon, u16 joutaiID);
void pokemonSetCountAsJoutaiDataId(Pokemon *pokemon, u16 joutaiID, s16 count);
void pokemonSetNowKaisuuJoutaiDataId(Pokemon *pokemon, u16 joutaiID, s8 nowKaisuu);
void pokemonSetKaisuuJoutaiDataId(Pokemon *pokemon, u16 joutaiID, s8 kaisuu);
void pokemonCopyJoutaiDataId(Pokemon *destination, Pokemon *source, u16 dataId);
void pokemonWriteJoutaiDataId(Pokemon *pokemon, u16 joutaiID, u16 targetID);
void pokemonInitJoutaiDataId(Pokemon *pokemon, u16 joutaiID);
// Whether the status may be written; a JoutaiWriteResult value.
u8 pokemonCheckWriteJoutaiDataId(Pokemon *pokemon, u16 joutaiID);
void pokemonAddDpFormPokemonDpFilterId(Pokemon *pokemon, u16 itemID, u16 filterID);
void pokemonWazaCreate(Pokemon *pokemon, u16 slot, u16 wazaID);
// Empties the move slot and resets its PP.
void pokemonWazaInit(Pokemon *pokemon, u16 slot);
s8 pokemonSearchWazaDataId(Pokemon *pokemon, u16 wazaID);
void pokemonReplace(Pokemon *dst, Pokemon *src);
u8 pokemonIsShadowPokemon(Pokemon *pokemon);
// Species and held item of a party Pokemon record.
u16 pokemonBiosGetPokemonDataId(Pokemon *pokemon);
u16 pokemonBiosGetItemDataId(Pokemon *pokemon);
u16 pokemonGetSoubiItemDataId(Pokemon *pokemon);
// Held item's equipment effect id.
u16 pokemonGetSoubiItemSoubiDataId(Pokemon *pokemon);
u16 pokemonGetSoubiItemBuff(Pokemon *pokemon);
void pokemonGetFriendFormPokemonFriendFilterId(Pokemon *pokemon, u16 heldEffectID, u32 filterID);
void pokemonGetEffortFromPokemon(Pokemon *pokemon, u16 heldEffectID, u8 pokerus, u16 speciesID);
// Removes and returns the held item when apply is zero; otherwise equips itemID.
u16 pokemonDoItemSoubi(Pokemon *pokemon, u16 itemID, u8 apply);

void pokemonAllKaihuku(Pokemon *pokemon);
void pokemonResetBasisStatus(Pokemon *pokemon);
// Stores the total experience, then recomputes the basis status for the level it gives.
void pokemonGrowBasisStatus(Pokemon *pokemon, u32 exp);
void pokemonSetCatchStatus(Pokemon *pokemon, u32 catchFloorId, u8 catchLevel, u16 catchBallId,
                          u8 sexDataId, u32 trainerId, const u16 *name);
void pokemonBiosCopy(Pokemon *pokemon, const Pokemon *src);
void pokemonInitAry(Pokemon* pokemon, u16 count);
void pokemonInit(Pokemon *pokemon);
void pokemonCreate(Pokemon *pokemon, u16 species, int level, void *attest);
void pokemonSetDarkPokemonStatus(Pokemon *pokemon, u16 shadowID);
// Turns the pokemon back into a plain pokemon, dropping its dark record.
void pokemonInitDarkPokemon(Pokemon *pokemon);
u16 pokemonBiosGetInitDp(Pokemon *pokemon);
void pokemonSetDp(Pokemon *pokemon, f32 dp);
// Level of a Pokemon record.
u8 pokemonBiosGetLevel(Pokemon *pokemon);
// Next move learned at this level; advances the learnset index.
u16 pokemonGetOboeWazaDataId(Pokemon *pokemon, u8 level, u8 *outIndex);
enum PokemonWazaLearnResult {
    POKEMON_WAZA_LEARN_NO_MORE_MOVES = -3,
    POKEMON_WAZA_LEARN_SKIPPED,
    POKEMON_WAZA_LEARN_NO_FREE_SLOT
};

u8 pokemonGetOboeWazaDataBanme(Pokemon *pokemon, u8 level);
s8 pokemonOboeWaza(Pokemon *pokemon, u8 level, u8 replace, u8 *index);
// Gender and nickname of a Pokemon. Nicknames are UTF-16 strings of at most
// ten characters; the name entry mode, the message layer and the link
// exchange each copy them into their own name buffers.
u8 pokemonGetSex(Pokemon *pokemon);
s8 pokemonGetTasteLike(Pokemon *pokemon, u16 taste);
u8 pokemonIsHpMantan(Pokemon *pokemon);
u8 pokemonGetDeoxysSel(u8 controllerId);
u8 pokemonGetFightPokemonDeoxysSel(struct FightPokemon *pokemon);
u8 pokemonGetAnnonKatati(u32 rnd);
u16 *pokemon_GetNickname(Pokemon *pokemon);

u8 pokemon_GetSeikaku(Pokemon *pokemon);
// Total experience the pokemon needs to reach its current level.
s32 pokemonGetNowLevelToExp(Pokemon *pokemon);
s32 pokemonAdjustValueBySeikaku(u8 nature, s32 fieldID, s32 value);
// Rarity constraint for a generated personality; retries are bounded.
enum POKEMON_RARE_FIT {
    POKEMON_RARE_FIT_ANY = -1,      // any rarity the roll produces.
    POKEMON_RARE_FIT_ORDINARY = 0,  // reject the rare (shiny) personalities.
    POKEMON_RARE_FIT_RARE = 1       // require a rare personality.
};

#define POKEMON_SEX_FIT_ANY (-1)
#define POKEMON_NATURE_FIT_ANY (-1)

u32 pokemonCreateRnd(void);
u32 pokemonCreateRndFit(Pokemon *pokemon, s8 sex, s8 nature, s8 rare, u32 trainerRnd);
struct NullSequence *pokemonCreateSequence(struct FightPokemon *pokemon);
void pokemonSetSequenceStatus(Pokemon *pokemon, void *sequence);

u8 pokemonWazaCheckValid(Pokemon *pokemon, u16 slot);

u8 pokemonWazaGetMaxPP(Pokemon *pokemon, u16 slot);

u8 pokemonWazaGetZokusei(Pokemon *pokemon, u16 slot);

void pokemonWazaReplace(Pokemon *pokemon, s32 prev, s32 slot);

s32 pokemonGetLevelToExp(Pokemon *pokemon, u8 level);

enum PokemonDarkLevel {
    POKEMON_DARK_LEVEL_CLOSED = 0,
    POKEMON_DARK_LEVEL_FIRST = 1,
    POKEMON_DARK_LEVEL_SECOND = 2,
    POKEMON_DARK_LEVEL_THIRD = 3,
    POKEMON_DARK_LEVEL_FOURTH = 4,
    POKEMON_DARK_LEVEL_FIFTH = 5,
    POKEMON_DARK_LEVEL_OPEN = 6,
    POKEMON_DARK_LEVEL_NONE = 7
};
enum PokemonDpFilter {
    POKEMON_DP_FILTER_FIGHTOUT = 0,
    POKEMON_DP_FILTER_WALK = 1,
    POKEMON_DP_FILTER_CALL = 2,
    POKEMON_DP_FILTER_SODATEYA = 3,
    POKEMON_DP_FILTER_NADENADE = 4,
    POKEMON_DP_FILTER_OPEN = 5
};
u8 pokemonGetDarkPokemonHyperJoutaiKakuritu(Pokemon *pokemon);
void pokemonAddDp(Pokemon *pokemon, f32 change);
u8 pokemonGetDarkPokemonLevel(Pokemon *pokemon);

bool pokemonCheckRareRnd(u32 trainerRnd, u32 pokemonRnd);
u8 pokemonCheckRare2(Pokemon *pokemon);

void pokemonPlayVoice(Pokemon *pokemon);
void pokemonWazaForget(Pokemon *pokemon, int slot);
int pokemonGetWazaCount(Pokemon *pokemon);
s8 pokemonSetWazaStatus(Pokemon *pokemon, u16 wazaID, u8 replace);
void pokemonWazaCopy(Pokemon *pokemon, u16 destination, u16 source);
u16 *pokemon_GetName(Pokemon *pokemon);
u8 pokemonGetDarkPokemonCallKakuritu(Pokemon *pokemon);

#ifdef __cplusplus
}
#endif

#endif
