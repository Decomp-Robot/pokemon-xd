#ifndef APP_RECOVERY_EVENT_H
#define APP_RECOVERY_EVENT_H

#include <hero.h>

#define RECOVERY_FINISH_MOTION HERO_PARTY_POKEMON_COUNT
#define RECOVERY_MOTION_COUNT (RECOVERY_FINISH_MOTION + 1)

void _recoveryEventSetSE(unsigned long soundID);

#ifdef __cplusplus
extern "C" {
#endif
void recoveryEventPC(unsigned long personGroup, unsigned long personID,
                     unsigned long machineID, long* ballParts, long* motions);
void recoveryEventCommon(long steps);
#ifdef __cplusplus
}
#endif

#endif
