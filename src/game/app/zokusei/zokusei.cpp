#include <fightSeq.h>
#include <fightTrainerAi.h>
#include <PokemonData.h>
#include <relglobal.h>
#include <zokusei.h>

u16 zokuseiGetWazaJoutai(u16 zokuseiDataId, u16 defenseZokuseiDataId)
{
    return zokuseiBiosGetWazaJoutai(zokuseiDataId, defenseZokuseiDataId);
}

static inline u16 zokuseiGetWazaJoutaiAry(u16 zokuseiDataId, u16 *defenseZokuseiAry, u16 count)
{
    u16 i;
    u16 superCount = 0;
    u16 notVeryCount = 0;

    for (i = 0; i < count; i++) {
        u16 defenseZokuseiDataId = defenseZokuseiAry[i];
        u16 joutai;

        if (defenseZokuseiDataId == ZOKUSEI_DATA_ID_MYSTERY) continue;
        joutai = zokuseiGetWazaJoutai(zokuseiDataId, defenseZokuseiAry[i]);
        if (joutai == JOUTAI_MOVE_RESULT_NO_EFFECT) return JOUTAI_MOVE_RESULT_NO_EFFECT;
        if (joutai == JOUTAI_MOVE_RESULT_SUPER_EFFECTIVE) {
            superCount++;
        } else if (joutai == JOUTAI_MOVE_RESULT_NOT_VERY_EFFECTIVE) {
            notVeryCount++;
        }
    }

    if (superCount == 0 && notVeryCount == 0) return JOUTAI_MOVE_RESULT_NORMAL;
    if (superCount == notVeryCount) return JOUTAI_MOVE_RESULT_NORMAL;
    if (superCount > notVeryCount) return JOUTAI_MOVE_RESULT_SUPER_EFFECTIVE;
    return JOUTAI_MOVE_RESULT_NOT_VERY_EFFECTIVE;
}

u16 zokuseiGetWazaJoutai_PokemonId(u16 zokuseiDataId, u16 pokemonId)
{
    u16 defenseZokuseiAry[POKEMON_DATA_TYPE_COUNT];
    u16 count;
    u8 i;

    if (pokemonId > *pokemon_data_number) return 0;
    count = 0;
    for (i = 0; i < POKEMON_DATA_TYPE_COUNT; i++) {
        u16 defenseZokuseiDataId = pokemonDB_GetZokuseiDataId(pokemonId, i);

        if (defenseZokuseiDataId == ZOKUSEI_DATA_ID_MYSTERY) continue;
        defenseZokuseiAry[count] = defenseZokuseiDataId;
        count++;
    }

    return zokuseiGetWazaJoutaiAry(zokuseiDataId, defenseZokuseiAry, count);
}

u16 zokuseiGetWazaJoutaiAsDefenseZokuseiAry(u16 zokuseiDataId, u16 *defenseZokuseiAry, u16 count)
{
    u16 i;
    u16 defenseZokuseiDataId;
    u16 biosJoutai;
    u16 joutai;
    u16 superCount = 0;
    u16 notVeryCount = 0;

    for (i = 0; i < count; i++) {
        defenseZokuseiDataId = defenseZokuseiAry[i];
        if (defenseZokuseiDataId == ZOKUSEI_DATA_ID_MYSTERY) continue;
        biosJoutai = zokuseiBiosGetWazaJoutai(zokuseiDataId, defenseZokuseiAry[i]);
        joutai = biosJoutai;
        if (joutai == JOUTAI_MOVE_RESULT_NO_EFFECT) return JOUTAI_MOVE_RESULT_NO_EFFECT;
        if (joutai == JOUTAI_MOVE_RESULT_SUPER_EFFECTIVE) {
            superCount++;
        } else if (joutai == JOUTAI_MOVE_RESULT_NOT_VERY_EFFECTIVE) {
            notVeryCount++;
        }
    }

    if (superCount == 0 && notVeryCount == 0) return JOUTAI_MOVE_RESULT_NORMAL;
    if (superCount == notVeryCount) return JOUTAI_MOVE_RESULT_NORMAL;
    if (superCount > notVeryCount) return JOUTAI_MOVE_RESULT_SUPER_EFFECTIVE;
    return JOUTAI_MOVE_RESULT_NOT_VERY_EFFECTIVE;
}

s32 zokuseiGetAisyouValue(u16 zokuseiDataId, u8 direction, u8 mode)
{
    s32 value = 0;
    u16 i;

    for (i = 0; i < *zokusei_data_number; i++) {
        u16 joutai;

        if (i == ZOKUSEI_DATA_ID_MYSTERY) continue;
        if (direction == ZOKUSEI_AISYOU_DIRECTION_ATTACKER) {
            joutai = zokuseiGetWazaJoutai(zokuseiDataId, i);
            if (joutai == JOUTAI_MOVE_RESULT_NO_EFFECT) {
                if (mode != FIGHT_AI_ZOKUSEI_AISYOU_MODE_RESISTANCE) value -= 10;
            } else if (joutai == JOUTAI_MOVE_RESULT_NOT_VERY_EFFECTIVE) {
                if (mode != FIGHT_AI_ZOKUSEI_AISYOU_MODE_RESISTANCE) value -= 10;
            } else if (joutai == JOUTAI_MOVE_RESULT_SUPER_EFFECTIVE) {
                if (mode != FIGHT_AI_ZOKUSEI_AISYOU_MODE_WEAKNESS) value += 10;
            }
        } else {
            joutai = zokuseiGetWazaJoutai(i, zokuseiDataId);
            if (joutai == JOUTAI_MOVE_RESULT_NO_EFFECT) {
                if (mode != FIGHT_AI_ZOKUSEI_AISYOU_MODE_WEAKNESS) value += 10;
            } else if (joutai == JOUTAI_MOVE_RESULT_NOT_VERY_EFFECTIVE) {
                if (mode != FIGHT_AI_ZOKUSEI_AISYOU_MODE_WEAKNESS) value += 10;
            } else if (joutai == JOUTAI_MOVE_RESULT_SUPER_EFFECTIVE) {
                if (mode != FIGHT_AI_ZOKUSEI_AISYOU_MODE_RESISTANCE) value -= 10;
            }
        }
    }
    return value;
}

u16 zokuseiGetPokemonSpriteID(POKEMON_DATA_dd_ *data, u16 index)
{
    if (index >= POKEMON_DATA_TYPE_COUNT) return 0;
    return zokuseiBiosGetSpriteID((u8)pokemonDataBiosGetZokuseiDataId(data, index));
}
