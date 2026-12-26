#include <itemBios.h>
#include <app/fight/fightKouka.h>

ItemSoubiData item_soubi_data[ITEM_SOUBI_DATA_STICK - ITEM_SOUBI_DATA_NONE + 1] = {
    {FIGHT_KOUKA_ID_NO_EFFECT},
};

u32 item_soubi_data_number = sizeof(item_soubi_data) / sizeof(item_soubi_data[0]);
