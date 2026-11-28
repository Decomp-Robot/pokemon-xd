#include <savedataBios.h>
#include <savedata.h>

static inline u8 *getSaveDataBlock(void *save, SaveDataBlockOffset offset)
{
    if (save == NULL) {
        return NULL;
    }
    return (u8 *)save + offset;
}

void *savedataBiosGetAnywaySavePtr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_ANYWAY_OFFSET);
}

void *savedataBiosGetRelivePtr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_RELIVE_HALL_OFFSET);
}

void *savedataBiosGetYobi4Ptr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_YOBI4_OFFSET);
}

void *savedataBiosGetYobi3Ptr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_YOBI3_OFFSET);
}

void *savedataBiosGetYobi2Ptr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_YOBI2_OFFSET);
}

void *savedataBiosGetYobi1Ptr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_YOBI1_OFFSET);
}

void *savedataBiosGetFlagSavedataPtr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_FLAG_LEVEL_0_OFFSET);
}

void *savedataBiosGetExRibbonPtr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_EXRIBBON_OFFSET);
}

void *savedataBiosGetDarkpokemonPtr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_DARK_POKEMON_OFFSET);
}

void *savedataBiosGetToolPtr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_TOOL_OFFSET);
}

void *savedataBiosGetMemoDataPtr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_MEMO_OFFSET);
}

void *savedataBiosGetSodateyaPtr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_SODATEYA_OFFSET);
}

void *savedataBiosGetMailboxPtr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_MAILBOX_OFFSET);
}

void *savedataBiosGetFlagLevel2Ptr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_FLAG_LEVEL_2_OFFSET);
}

void *savedataBiosGetFlagLevel1Ptr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_FLAG_LEVEL_1_OFFSET);
}

void *savedataBiosGetFlagLevel0Ptr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_FLAG_LEVEL_0_OFFSET);
}

void *savedataBiosGetPcboxPtr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_PCBOX_OFFSET);
}

void *savedataBiosGetHeroPtr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_HERO_OFFSET);
}

void *savedataBiosGetGamedataPtr(void *save)
{
    return getSaveDataBlock(save, SAVE_DATA_GAMEDATA_OFFSET);
}

void savedataBiosSetNowSavedataPtr(void *save)
{
    if (save != NULL) {
        now_savedata_ptr = (u8 *)save;
    }
}

void *savedataBiosGetNowSavedataPtr(void)
{
    return now_savedata_ptr;
}

void *savedataBiosGetSavedataBufferPtr(void)
{
    return pokecolo_savedata;
}
