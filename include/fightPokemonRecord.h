#ifndef FIGHT_POKEMON_RECORD_H
#define FIGHT_POKEMON_RECORD_H

#include <Pokemon.h>
#include <joutai.h>

typedef struct FightPokemon FightPokemon;

static const s16 FIGHT_POKEMON_ENTRY_NONE = -1;
static const int FIGHT_POKEMON_AI_DAMAGE_MAX = 64;

#define FIGHT_POKEMON_JOUTAI_SLOT_COUNT 1

struct FightPokemon {
#ifdef __cplusplus
    Pokemon *getPokemonBuffPtr();
#endif
    Pokemon *mMotoPokemon;
    Pokemon mPokemonBuff;
    _JOUTAI mFightJoutai[FIGHT_POKEMON_JOUTAI_SLOT_COUNT];
    s16 mEntryId;
    u8 mCatchEntryFlag;
    u8 mLevelUpFlag;
    u8 mDarkOutFlag;
    u8 mHokakuFlag;
    u16 mReservedHalfword;
    u8 mReservedBytes[32];
    s32 mAiDamage[FIGHT_POKEMON_AI_DAMAGE_MAX][2];
};

#endif
