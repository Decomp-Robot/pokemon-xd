#ifndef APP_FIGHT_FIGHTKOUKA_H
#define APP_FIGHT_FIGHTKOUKA_H

#include <types.h>

enum FightKoukaId {
    FIGHT_KOUKA_ID_NO_EFFECT,
    FIGHT_KOUKA_ID_INITIAL_WEATHER
};

#ifdef __cplusplus
extern "C" {
#endif

u16 fightKoukaDataGetKoukaDataId(u16 fightKoukaId);
u16 fightKoukaDataGetFightTargetDataId(u16 fightKoukaId);
u16 fightKoukaDataGetFightJoukenDataId(u16 fightKoukaId);
void fightKoukaDoFightKoukaJoukenAndKouka(void *target, u16 fightKoukaId);
int fightKoukaDoJoukenAndKouka(void *target, u16 joukenDataId,
                              u16 fightTargetDataId, u16 koukaDataId);

#ifdef __cplusplus
}
#endif

#endif
