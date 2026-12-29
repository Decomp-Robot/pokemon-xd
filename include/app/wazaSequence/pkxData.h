#ifndef APP_WAZASEQUENCE_PKXDATA_H
#define APP_WAZASEQUENCE_PKXDATA_H

#include <GSres.h>

struct RarePokemonPkxData {
    u16 pkxDataId;
    GSresID resource;
};

extern GSresID trainer_pkx_data[];
extern u32 trainer_pkx_data_number;
extern GSresID pokemon_pkx_data[];
extern u32 pokemon_pkx_data_number;
extern GSresID unknown_pokemon_pkx_data[];
extern u32 unknown_pokemon_pkx_data_number;
extern RarePokemonPkxData rare_pokemon_pkx_data[];
extern u32 rare_pokemon_pkx_data_number;
extern GSresID deoxys_pokemon_pkx_data[];
extern u32 deoxys_pokemon_pkx_data_number;
extern GSresID rare_deoxys_pokemon_pkx_data[];
extern u32 rare_deoxys_pokemon_pkx_data_number;

#endif
