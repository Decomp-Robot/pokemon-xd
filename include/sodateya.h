#ifndef SODATEYA_H
#define SODATEYA_H
#include <Pokemon.h>
typedef struct SodateyaSave {
    u8 occupied;
    u8 savedLevel;
    u16 stepCount;
    u32 savedDp;
    Pokemon pokemon;
} SodateyaSave;
#ifdef __cplusplus
extern "C" {
#endif
void sodateyaInit(SodateyaSave *save);
void sodateyaHeroCallBackInit(void);
int sodateyaGetPokemonLevelUpValue(void);
int sodateyaGetPokemonDPValue(void);
void sodateyaRaise(int);
void sodateyaReclaim(int);
int sodateyaCalcPrice(int);
int sodateyaeChekcRais(void);
Pokemon* sodateyaGetPokemonPtr(SodateyaSave *save);
#ifdef __cplusplus
}
#endif
#endif
