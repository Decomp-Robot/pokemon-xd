#include <app/wazaSequence/pkxData.h>
#include <fsysGroupIds.h>
#include <fsysResourceIds.h>

GSresID rare_deoxys_pokemon_pkx_data[] = {
    { FSYS_GROUP_ID_PKX_RARE_DEOXYS, FSYS_RESOURCE_ID_PKX_RARE_DEOXYS }, /* Normal */
    { FSYS_GROUP_ID_PKX_DEOXYS_ATK_C, FSYS_RESOURCE_ID_PKX_DEOXYS_ATK_C }, /* Attack */
    { FSYS_GROUP_ID_PKX_DEOXYS_DEF_C, FSYS_RESOURCE_ID_PKX_DEOXYS_DEF_C }, /* Defense */
    { FSYS_GROUP_ID_PKX_DEOXYS_SP_C, FSYS_RESOURCE_ID_PKX_DEOXYS_SP_C }, /* Speed */
};

u32 rare_deoxys_pokemon_pkx_data_number = sizeof(rare_deoxys_pokemon_pkx_data) / sizeof(rare_deoxys_pokemon_pkx_data[0]);
