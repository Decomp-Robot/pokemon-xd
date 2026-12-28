#ifndef ESABA_H
#define ESABA_H
#include <types.h>

// Pokemon that can appear at a Poke Spot.
typedef struct EsabaPokemonData {
    u8 minLevel;
    u8 maxLevel;
    u16 species;
    u32 rate;        // appearance chance, in percent
    u32 digestSteps; // steps the pokemon needs to eat one snack
} EsabaPokemonData;

typedef struct EsabaPokemonTable {
    u32 *number; // entry count
    EsabaPokemonData *data;
} EsabaPokemonTable;

// One Poke Spot; every field but the table is a GS flag ID.
typedef struct EsabaData {
    s32 esaFlag;     // snacks left in the spot
    s32 appearFlag;  // steps walked toward the next arrival
    s32 stepFlag;    // steps toward the next retry / snack eaten
    s32 pokemonFlag; // species at the spot, 0 when empty
    s32 rndFlag;     // personality value of that pokemon
    s32 stopFlag;    // set while the spot is suspended
    EsabaPokemonTable **pokemonTable;
} EsabaData;

#ifdef __cplusplus
extern "C" {
#endif

/* Slots of the esaba table the Poke Spots take. */
enum EsabaSpotIndex {
    ESABA_FIRST_SPOT_INDEX = 0,
    ESABA_SECOND_SPOT_INDEX = 1,
    ESABA_THIRD_SPOT_INDEX = 2
};

/* Floors the three Poke Spots stand on. */
enum EsabaSpotArea {
    ESABA_FIRST_SPOT_AREA = 90,
    ESABA_SECOND_SPOT_AREA = 91,
    ESABA_THIRD_SPOT_AREA = 92
};

#define ESABA_PROGRESS_FLAG 964 /* story progress GS flag */
extern u32 *esabadata_number;
extern EsabaData *esabadata;
void esabaSetPokemon(u16 place, u16 species);
u16 esabaGetPokemonMax(u16 place);
int esabaGetDigestRate(u16 place);
long esabaGet(int place);
long esabaPut(int place);
void esabaHeroCallBackInit(void);
u32 esabaGetPokemonRnd(int place);
int esabaSet(int place);
void esabaSetPokemonRnd(int place, u32 random);

u16 esabaGetPokemonID(int place);
void esabaSetEsaNum(int place, int number);
int esabaGetEsaNum(int place);
int esabaGetEsaItemNum(void);
bool esabaGetPokemonIsRare(int place);
#ifdef __cplusplus
}
#endif

static inline EsabaPokemonTable *_esabaGetPokemonTable(u32 place)
{
    if (place >= *esabadata_number) {
        return 0;
    }
    return *esabadata[place].pokemonTable;
}

static inline u16 _esabaGetPokemonSpecies(u32 place, int index)
{
    EsabaPokemonTable *table = _esabaGetPokemonTable(place);
    if (table) {
        return table->data[index].species;
    }
    return 0;
}

static inline u8 _esabaGetSpotMaxLevel(u32 place, int index)
{
    EsabaPokemonTable *table = _esabaGetPokemonTable(place);
    if (table) {
        return table->data[index].maxLevel;
    }
    return 0;
}

static inline u8 _esabaGetSpotMinLevel(u32 place, int index)
{
    EsabaPokemonTable *table = _esabaGetPokemonTable(place);
    if (table) {
        return table->data[index].minLevel;
    }
    return 0;
}

#endif
