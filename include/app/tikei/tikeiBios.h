#ifndef APP_TIKEI_TIKEIBIOS_H
#define APP_TIKEI_TIKEIBIOS_H

#include <types.h>

struct TikeiData {
    u8 zokuseiDataId;
    u16 fightKoukaId;
    u16 wazaId;
    u8 reserved[6];
};

enum TikeiDataId {
    TIKEI_DATA_ID_GRASS,
    TIKEI_DATA_ID_LONG_GRASS,
    TIKEI_DATA_ID_GROUND,
    TIKEI_DATA_ID_UNDERWATER,
    TIKEI_DATA_ID_WATER,
    TIKEI_DATA_ID_POND,
    TIKEI_DATA_ID_MOUNTAIN,
    TIKEI_DATA_ID_CAVE,
    TIKEI_DATA_ID_BUILDING
};

extern "C" {
extern TikeiData tikei_data[];
extern u32 tikei_data_number;

u16 tikeiDataBiosGetWazaId(u16 tikeiId);
u8 tikeiDataBiosGetZokuseiDataId(u16 tikeiId);
u16 tikeiDataBiosGetFightKoukaId(u16 tikeiId);
}

#endif
