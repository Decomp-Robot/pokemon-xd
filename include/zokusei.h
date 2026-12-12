#ifndef ZOKUSEI_H
#define ZOKUSEI_H

#include <types.h>

struct POKEMON_DATA_dd_;

typedef enum ZokuseiDataId {
    ZOKUSEI_DATA_ID_NORMAL,
    ZOKUSEI_DATA_ID_FIGHTING,
    ZOKUSEI_DATA_ID_FLYING,
    ZOKUSEI_DATA_ID_POISON,
    ZOKUSEI_DATA_ID_GROUND,
    ZOKUSEI_DATA_ID_ROCK,
    ZOKUSEI_DATA_ID_BUG,
    ZOKUSEI_DATA_ID_GHOST,
    ZOKUSEI_DATA_ID_STEEL,
    ZOKUSEI_DATA_ID_MYSTERY,
    ZOKUSEI_DATA_ID_FIRE,
    ZOKUSEI_DATA_ID_WATER,
    ZOKUSEI_DATA_ID_GRASS,
    ZOKUSEI_DATA_ID_ELECTRIC,
    ZOKUSEI_DATA_ID_PSYCHIC,
    ZOKUSEI_DATA_ID_ICE,
    ZOKUSEI_DATA_ID_DRAGON,
    ZOKUSEI_DATA_ID_DARK,
    ZOKUSEI_DATA_ID_COUNT
} ZokuseiDataId;

enum ZokuseiAisyouDirection {
    ZOKUSEI_AISYOU_DIRECTION_DEFENDER,
    ZOKUSEI_AISYOU_DIRECTION_ATTACKER
};

enum ZokuseiWazaKind {
    ZOKUSEI_WAZA_KIND_NONE,
    ZOKUSEI_WAZA_KIND_PHYSICAL,
    ZOKUSEI_WAZA_KIND_SPECIAL
};

typedef struct ZokuseiData {
    u8 wazaKind;
    u16 spriteID;
    u16 smallSpriteID;
    u32 nameMessageId;
    u16 joutai[ZOKUSEI_DATA_ID_COUNT];
} ZokuseiData;

#ifdef __cplusplus
extern "C" {
#endif
u16 zokuseiGetPokemonSpriteID(struct POKEMON_DATA_dd_ *data, u16 index);
u8 zokuseiBiosGetWazaKind(u16 zokuseiDataId);
u16 zokuseiBiosGetWazaJoutai(u32 zokuseiDataId, u32 defenseZokuseiDataId);
u16 zokuseiGetWazaJoutai_PokemonId(u16 zokusei, u16 pokemonID);
s32 zokuseiGetAisyouValue(u16 zokuseiDataId, u8 direction, u8 mode);
u16 zokuseiGetWazaJoutaiAsDefenseZokuseiAry(u16 zokusei, u16 *defense, u16 count);
u16 zokuseiGetWazaJoutai(u16 zokuseiDataId, u16 defenseZokuseiDataId);
u16 zokuseiBiosGetSpriteID(u16 zokuseiDataId);
u16 zokuseiBiosGetSmallSpriteID(u16 zokuseiDataId);
u32 zokuseiBiosGetName(u16 zokuseiDataId);
extern u32 *zokusei_data_number;
extern ZokuseiData *zokusei_data;
#ifdef __cplusplus
}
#endif

#endif
