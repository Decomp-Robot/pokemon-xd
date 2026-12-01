#include <fight.h>
#include <fightEncountBios.h>
#include <fightKindDataBios.h>
#include <app/fight/fightKind.h>

extern "C" FIGHT_KIND *fight_kind_data;

u8 fightKind_CheckFightKind(u8 kind) {
    FightEncountRecord *encount = fightEncountDataBiosGetPtr(fightGetFightEncountDataId());

    return (u8)fightEncountDataBiosGetFightKind(encount) == kind;
}

u8 fightKindDataBiosGetRegulationFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mRegulationFlag != 0;
}

u32 fightKindDataBiosGetName(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mName;
}

u8 fightKindDataBiosGetHostEnemyMsgFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mHostEnemyMsgFlag != 0;
}

u8 fightKindDataBiosGetPokemonStatusMenuSubbarFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mPokemonStatusMenuSubbarFlag != 0;
}

u8 fightKindDataBiosGetDarkpokemonHypermodeFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mDarkpokemonHypermodeFlag != 0;
}

u8 fightKindDataBiosGetMonohiroiFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mMonohiroiFlag != 0;
}

u8 fightKindDataBiosGetDorobouFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mDorobouFlag != 0;
}

u8 fightKindDataBiosGetBossFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mBossFlag != 0;
}

u8 fightKindDataBiosGetKeikentihueruFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mKeikentihueruFlag != 0;
}

u8 fightKindDataBiosGetDoItemSoubiTokukoutokubouupFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mDoItemSoubiTokukoutokubouupFlag != 0;
}

u8 fightKindDataBiosGetDoHizukiMiyaburiFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mDoHizukiMiyaburiFlag != 0;
}

u8 fightKindDataBiosGetDoHizukiAiFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mDoHizukiAiFlag != 0;
}

u8 fightKindDataBiosGetDoCriticalAttackFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mDoCriticalAttackFlag != 0;
}

u8 fightKindDataBiosGetGetInfectPokerusFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mGetInfectPokerusFlag != 0;
}

u8 fightKindDataBiosGetGetFriendFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mGetFriendFlag != 0;
}

u8 fightKindDataBiosGetGetNekoniKobanFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mGetNekoniKobanFlag != 0;
}

u8 fightKindDataBiosGetGetOkaneFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mGetOkaneFlag != 0;
}

u8 fightKindDataBiosGetOkanePoolFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mOkanePoolFlag != 0;
}

u8 fightKindDataBiosGetGetExpFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mGetExpFlag != 0;
}

u8 fightKindDataBiosGetDrawFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mDrawFlag != 0;
}

u8 fightKindDataBiosGetNigeruFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mNigeruFlag != 0;
}

u8 fightKindDataBiosGetCallFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mCallFlag != 0;
}

u8 fightKindDataBiosGetUseItemFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mUseItemFlag != 0;
}

u8 fightKindDataBiosGetDoZukanTukamaetaFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mDoZukanTukamaetaFlag != 0;
}

u8 fightKindDataBiosGetDoZukanMitaFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mDoZukanMitaFlag != 0;
}

u8 fightKindDataBiosGetDoBadgeCheckFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mDoBadgeCheckFlag != 0;
}

FIGHT_KIND *fightKindDataBiosGetPtr(u16 kindId) {
    if (kindId > *fight_kind_data_number) {
        return 0;
    }
    return &fight_kind_data[kindId];
}

u8 fightKindDataBiosGetBackSaveDataFlag(FIGHT_KIND *fightKindData) {
    if (fightKindData == 0) {
        return 0;
    }
    return fightKindData->mBackSaveDataFlag != 0;
}
