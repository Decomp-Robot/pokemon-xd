#include "app/fight/fightAbicnt.h"

extern "C" {

int fightAbicntFitMinMax(int abicnt) {
    const int FIGHT_ABICNT_MIN = 0;
    const int FIGHT_ABICNT_MAX = 12;

    if (abicnt < FIGHT_ABICNT_MIN) abicnt = FIGHT_ABICNT_MIN;
    if (abicnt > FIGHT_ABICNT_MAX) abicnt = FIGHT_ABICNT_MAX;
    return abicnt;
}

unsigned int fightAbicntDoKakeWaru(unsigned short abicntId, unsigned int value) {
    unsigned char waru = fightAbicntGetWaru(abicntId);
    unsigned char kake = fightAbicntGetKake(abicntId);
    return value * kake / waru;
}

unsigned int fightAbicntGetWaru(unsigned short abicntId) {
    FightAbicntData* data = fightAbicntDataBiosGetPtr(abicntId);
    if (data == 0) return 1;
    return fightAbicntDataBiosGetWaru(data);
}

unsigned int fightAbicntGetKake(unsigned short abicntId) {
    FightAbicntData* data = fightAbicntDataBiosGetPtr(abicntId);
    if (data == 0) return 0;
    return fightAbicntDataBiosGetKake(data);
}

unsigned int fightAbicntDataBiosGetWaru(const FightAbicntData* data) {
    if (data == 0) return 1;
    return data->waru;
}

unsigned int fightAbicntDataBiosGetKake(const FightAbicntData* data) {
    if (data == 0) return 0;
    return data->kake;
}

FightAbicntData* fightAbicntDataBiosGetPtr(unsigned short abicntId) {
    FightAbicntData* data = fight_abicnt_data + abicntId;
    if (abicntId >= fight_abicnt_data_number) return 0;
    return data;
}
}
