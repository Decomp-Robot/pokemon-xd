#ifndef SAVEDATA_H
#define SAVEDATA_H

#include <types.h>

/* Sections selected from a trainer save block. */
enum TrainerDataSection {
    TRAINER_DATA_SAVE_BLOCK = 0,
    TRAINER_DATA_GAME_DATA = 1,
    TRAINER_DATA_HERO = 2,
    TRAINER_DATA_FIGHT_RULES = 14
};

// Regions of the current save image used by menus.
enum SaveDataRegion {
    SAVE_DATA_IMAGE,
    SAVE_DATA_GAME,
    SAVE_DATA_HERO,
    SAVE_DATA_PCBOX,
    SAVE_DATA_FLAG_LEVEL_0,
    SAVE_DATA_FLAG_LEVEL_1,
    SAVE_DATA_FLAG_LEVEL_2,
    SAVE_DATA_FLAG_LEVEL_0_WORD_COUNT,
    SAVE_DATA_FLAG_LEVEL_1_WORD_COUNT,
    SAVE_DATA_FLAG_LEVEL_2_WORD_COUNT,
    SAVE_DATA_MAIL,
    SAVE_DATA_SODATEYA,
    SAVE_DATA_MEMO,
    SAVE_DATA_UNK13,
    SAVE_DATA_FIGHT_RULE,
    SAVE_DATA_DARK_POKEMON,
    SAVE_DATA_EXRIBBON,
    SAVE_DATA_YOBI_1,
    SAVE_DATA_YOBI_2,
    SAVE_DATA_YOBI_3,
    SAVE_DATA_YOBI_4,
    SAVE_DATA_RELIVE_HALL,
    SAVE_DATA_ANYWAY,
    SAVE_DATA_FLAG_SAVEDATA,
    SAVE_DATA_DISK_SELL_OUT,
    SAVE_DATA_DISK_SELL_OUT_WORD_COUNT,
    SAVE_DATA_ANYWAY_BYTE_COUNT,
    SAVE_DATA_BINGO,
    SAVE_DATA_BINGO_WORD_COUNT,
    SAVE_DATA_REGION_COUNT
};

#define SAVE_DATA_FLAG_LEVEL_0_WORDS 8
#define SAVE_DATA_FLAG_LEVEL_1_WORDS 32
#define SAVE_DATA_FLAG_LEVEL_2_WORDS 384
#define SAVE_DATA_DISK_SELL_OUT_FIELD_WORDS 2
#define SAVE_DATA_BINGO_WORDS 2
#define SAVE_DATA_ANYWAY_SIZE 51200

#define SAVE_DATA_IMAGE_SIZE 163792
#define SAVE_DATA_BUFFER_SIZE (SAVE_DATA_IMAGE_SIZE + 2048)

typedef struct AnywaySaveHeader {
    char signature[4];
    u32 size;
    u32 scriptStateSize;
    u32 moduleStateSize;
    u32 reservedWord;
    u32 maxSize;
    u16 maxSizeFloorID;
    u8 reserved[6];
} AnywaySaveHeader;

#ifdef __cplusplus
extern "C" {
#endif
// Save image the game is currently using.
extern u8 *now_savedata_ptr;
extern u8 pokecolo_savedata[SAVE_DATA_BUFFER_SIZE];
void *savedataBiosGetNowSavedataPtr(void);
void *savedataBiosGetGamedataPtr(void *save);
void *savedataBiosGetHeroPtr(void *save);
void *savedataBiosGetPcboxPtr(void *save);
void *savedataBiosGetFlagLevel0Ptr(void *save);
void *savedataBiosGetFlagLevel1Ptr(void *save);
void *savedataBiosGetFlagLevel2Ptr(void *save);
void *savedataBiosGetMailboxPtr(void *save);
void *savedataBiosGetSodateyaPtr(void *save);
void *savedataBiosGetMemoDataPtr(void *save);
void *savedataBiosGetToolPtr(void *save);
void *savedataBiosGetDarkpokemonPtr(void *save);
void *savedataBiosGetExRibbonPtr(void *save);
void *savedataBiosGetFlagSavedataPtr(void *save);
void *savedataBiosGetYobi1Ptr(void *save);
void *savedataBiosGetYobi2Ptr(void *save);
void *savedataBiosGetYobi3Ptr(void *save);
void *savedataBiosGetYobi4Ptr(void *save);
void *savedataBiosGetRelivePtr(void *save);
void *savedataBiosGetAnywaySavePtr(void *save);
// A null image selects the live save data.
void *savedataGetStatus(void *saveData, u16 region);
// Marks the battle disk at index as sold out, so it cannot be sold again.
void savedataSetBattleDiskSellOut(u32 index);
// Whether the battle disk at index was already sold out.
u32 savedataGetBattleDiskSellOut(u32 index);
// Clears the live save image and initializes the selected save records.
void savedataInit(void *saveData);
// Builds a new save image from the current game data.
void savedataCreate(void *saveData, u16 *name);
#ifdef __cplusplus
}
#endif

#endif
