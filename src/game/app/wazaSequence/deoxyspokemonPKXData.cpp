#include <app/wazaSequence/pkxData.h>
#include <fsysGroupIds.h>
#include <fsysResourceIds.h>

GSresID deoxys_pokemon_pkx_data[] = {
    { FSYS_GROUP_ID_PKX_DEOXYS, FSYS_RESOURCE_ID_PKX_DEOXYS }, /* Normal */
    { FSYS_GROUP_ID_PKX_DEOXYS_ATK, FSYS_RESOURCE_ID_PKX_DEOXYS_ATK }, /* Attack */
    { FSYS_GROUP_ID_PKX_DEOXYS_DEF, FSYS_RESOURCE_ID_PKX_DEOXYS_DEF }, /* Defense */
    { FSYS_GROUP_ID_PKX_DEOXYS_SP, FSYS_RESOURCE_ID_PKX_DEOXYS_SP }, /* Speed */
};

u32 deoxys_pokemon_pkx_data_number = sizeof(deoxys_pokemon_pkx_data) / sizeof(deoxys_pokemon_pkx_data[0]);
