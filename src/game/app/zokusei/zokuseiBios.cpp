#include <zokusei.h>

u16 zokuseiBiosGetWazaJoutai(u32 zokuseiDataId, u32 defenseZokuseiDataId)
{
    if (zokuseiDataId >= *zokusei_data_number) return 0;
    if (defenseZokuseiDataId >= ZOKUSEI_DATA_ID_COUNT) return 0;
    return zokusei_data[zokuseiDataId].joutai[defenseZokuseiDataId];
}

u32 zokuseiBiosGetName(u16 zokuseiDataId)
{
    if (zokuseiDataId >= *zokusei_data_number) return 0;
    return zokusei_data[zokuseiDataId].nameMessageId;
}

u8 zokuseiBiosGetWazaKind(u16 zokuseiDataId)
{
    if (zokuseiDataId >= *zokusei_data_number) return 0;
    return zokusei_data[zokuseiDataId].wazaKind;
}

u16 zokuseiBiosGetSpriteID(u16 zokuseiDataId)
{
    if (zokuseiDataId >= *zokusei_data_number) return 0;
    return zokusei_data[zokuseiDataId].spriteID;
}

u16 zokuseiBiosGetSmallSpriteID(u16 zokuseiDataId)
{
    if (zokuseiDataId >= *zokusei_data_number) return 0;
    return zokusei_data[zokuseiDataId].smallSpriteID;
}
