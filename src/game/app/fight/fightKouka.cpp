#include "app/fight/fightKouka.h"

#include "app/fight/fightJouken.h"
#include "app/fight/fightKoukaBios.h"
#include "app/kouka/kouka.h"
#include <fightFloor.h>
#include <fightTarget.h>

u16 fightKoukaDataGetKoukaDataId(u16 fightKoukaId) {
    return fightKoukaDataBiosGetKoukaDataId(fightKoukaDataBiosGetPtr(fightKoukaId));
}

u16 fightKoukaDataGetFightTargetDataId(u16 fightKoukaId) {
    return fightKoukaDataBiosGetFightTargetDataId(fightKoukaDataBiosGetPtr(fightKoukaId));
}

u16 fightKoukaDataGetFightJoukenDataId(u16 fightKoukaId) {
    return fightKoukaDataBiosGetFightJoukenDataId(fightKoukaDataBiosGetPtr(fightKoukaId));
}

void fightKoukaDoFightKoukaJoukenAndKouka(void *target, u16 fightKoukaId) {
    u16 joukenDataId = fightKoukaDataGetFightJoukenDataId(fightKoukaId);
    u16 fightTargetDataId = fightKoukaDataGetFightTargetDataId(fightKoukaId);
    u16 koukaDataId = fightKoukaDataGetKoukaDataId(fightKoukaId);
    fightKoukaDoJoukenAndKouka(target, joukenDataId, fightTargetDataId, koukaDataId);
}

int fightKoukaDoJoukenAndKouka(void *target, u16 joukenDataId,
                              u16 fightTargetDataId, u16 koukaDataId) {
    int result = 0;
    void *koukaTarget = fightTargetGetPtr(fightTargetDataId, target, fightFloor_GetFightType(0));
    if (fightJoukenExec(joukenDataId, target) == 1) {
        koukaExec(koukaDataId, koukaTarget, target, 0);
        result = 1;
    }
    return result;
}
