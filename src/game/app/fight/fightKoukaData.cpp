#include "app/fight/fightKoukaBios.h"

#include "app/fight/fightJoukenBios.h"
#include "app/fight/fightKouka.h"
#include "app/kouka/koukaBios.h"
#include <fightSeq.h>

FightKoukaData fight_kouka_data[] = {
    // FIGHT_KOUKA_ID_NO_EFFECT
    { FIGHT_JOUKEN_ID_NO_EFFECT, FIGHT_TARGET_ID_NONE, KOUKA_DATA_ID_NONE },
    // FIGHT_KOUKA_ID_INITIAL_WEATHER
    { FIGHT_JOUKEN_ID_CAN_SET_CLEAR_WEATHER, FIGHT_TARGET_ID_FLOOR, KOUKA_DATA_ID_WEATHER_CLEAR }
};

unsigned int fight_kouka_data_number = sizeof(fight_kouka_data) / sizeof(fight_kouka_data[0]);
