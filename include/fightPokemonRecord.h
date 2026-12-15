#ifndef FIGHT_POKEMON_RECORD_H
#define FIGHT_POKEMON_RECORD_H

#include <Pokemon.h>
#include <joutai.h>
#include <string.h>

typedef struct FightPokemon FightPokemon;

static const s16 FIGHT_POKEMON_ENTRY_NONE = -1;
static const int FIGHT_POKEMON_AI_DAMAGE_MAX = 64;

enum FightPokemonAiDamageTarget {
    FIGHT_POKEMON_AI_DAMAGE_TARGET_FIRST,
    FIGHT_POKEMON_AI_DAMAGE_TARGET_SECOND,
    FIGHT_POKEMON_AI_DAMAGE_TARGET_COUNT
};

#define FIGHT_POKEMON_JOUTAI_SLOT_COUNT 1

struct FightPokemonBattleData {
    _JOUTAI mFightJoutai[FIGHT_POKEMON_JOUTAI_SLOT_COUNT];
    s16 mEntryId;
    u8 mCatchEntryFlag;
    u8 mLevelUpFlag;
    u8 mDarkOutFlag;
    u8 mHokakuFlag;
    u16 mReservedHalfword;
    u8 mReservedBytes[32];
    s32 mAiDamage[FIGHT_POKEMON_AI_DAMAGE_MAX][FIGHT_POKEMON_AI_DAMAGE_TARGET_COUNT];
};

struct FightPokemon {
#ifdef __cplusplus
    Pokemon *getPokemonBuffPtr();
    FightPokemon &operator=(const FightPokemon &other) {
        mMotoPokemon = other.mMotoPokemon;
        memcpy(&mPokemonBuff, &other.mPokemonBuff, sizeof(mPokemonBuff));
        mBattleData = other.mBattleData;
        return *this;
    }
#endif
    Pokemon *mMotoPokemon;
    Pokemon mPokemonBuff;
    struct FightPokemonBattleData mBattleData;
};

#endif
