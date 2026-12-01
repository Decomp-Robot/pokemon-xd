#include <app/fight/fightType.h>
#include <relglobal.h>

u16 fightTypeGetFightSideFightOutPokemonMax(u16 fightType) {
    u8 trainerNum = fightTypeDataBiosGetTrainerNum(fightTypeDataBiosGetPtr(fightType));
    u8 fightoutPokemonNum = fightTypeDataBiosGetFightoutPokemonNum(fightTypeDataBiosGetPtr(fightType));
    return trainerNum * fightoutPokemonNum;
}

u8 fightTypeDataBiosGetFightoutPokemonNum(FIGHT_TYPE_DATA *fightTypeData) {
    if (fightTypeData == 0) {
        return 0;
    }
    return fightTypeData->mFightoutPokemonNum;
}

u8 fightTypeDataBiosGetEntryPokemonNum(FIGHT_TYPE_DATA *fightTypeData) {
    if (fightTypeData == 0) {
        return 0;
    }
    return fightTypeData->mEntryPokemonNum;
}

u8 fightTypeDataBiosGetTrainerNum(FIGHT_TYPE_DATA *fightTypeData) {
    if (fightTypeData == 0) {
        return 0;
    }
    switch (fightTypeData->mTrainerNum) {
    case 0:
        return 1;
    case 1:
        return 1;
    case 2:
        return 2;
    }
    return 0;
}

u32 fightTypeDataBiosGetName(FIGHT_TYPE_DATA *fightTypeData) {
    if (fightTypeData == 0) {
        return 0;
    }
    return fightTypeData->mName;
}

FIGHT_TYPE_DATA *fightTypeDataBiosGetPtr(u16 type) {
    if (type > *fight_type_data_number) {
        return 0;
    }
    return &fight_type_data[type];
}
