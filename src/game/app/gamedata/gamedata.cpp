#include <gamedata.h>
#include <savedata.h>

u16 gamedataBiosGetFlag(GamedataSave *save, u16 field, u16 index)
{
    if (field == 0 || field >= GAMEDATASAVE_FIELD_LIMIT) {
        return 0;
    }
    if (save == NULL) {
        void *savedata = savedataGetStatus(NULL, SAVE_DATA_IMAGE);
        if (savedata == NULL) {
            return 0;
        }
        save = (GamedataSave *)savedataGetStatus(savedata, SAVE_DATA_GAME);
        if (save == NULL) {
            return 0;
        }
    }
    GamedataPlayData *playdata = gamedatasaveBiosGetplaydata(save);
    if (playdata == NULL) {
        return 0;
    }
    switch (field) {
    case GAMEDATASAVE_FIELD_ZUKAN_FLAG:
        return gamedataBiosGetZukanFlag(playdata, index);
    default:
        return 0;
    }
}

static inline void writeAttestStatus(GamedataSave *gamedata, u16 field, u32 status)
{
    GamedataAttest *attest = gamedataBiosGetGamedataAtttestPtr(gamedata);
    if (attest == NULL) {
        return;
    }
    switch (field) {
    case GAMEDATA_STATUS_ATTEST:
        gamedataBiosSetGamedataAtttestPtr(gamedata, (GamedataAttest *)status);
        break;
    case GAMEDATA_STATUS_ORIGIN:
        gamedataAttestBiosSetVerId(attest, status);
        break;
    case GAMEDATA_STATUS_GENERATION:
        gamedataAttestBiosSetGenId(attest, status);
        break;
    case GAMEDATA_STATUS_REGION:
        gamedataAttestBiosSetAreaId(attest, status);
        break;
    case GAMEDATA_STATUS_LANGUAGE:
        gamedataAttestBiosSetLangareaId(attest, status);
        break;
    }
}

static inline void setAttestId(GamedataAttest *record, GAMEDATA_STATUS_FIELD field, u8 id)
{
    GamedataSave *gamedata = (GamedataSave *)record;
    if (gamedata == NULL) {
        void *savedata = savedataGetStatus(NULL, SAVE_DATA_IMAGE);
        if (savedata == NULL) {
            return;
        }
        gamedata = (GamedataSave *)savedataGetStatus(savedata, SAVE_DATA_GAME);
        if (gamedata == NULL) {
            return;
        }
    }
    writeAttestStatus(gamedata, field, id);
}

static inline u8 getAttestId(GamedataAttest *attest, GAMEDATA_STATUS_FIELD field)
{
    switch (field) {
    case GAMEDATA_STATUS_ORIGIN:
        return gamedataAttestBiosGetVerId(attest);
    case GAMEDATA_STATUS_GENERATION:
        return gamedataAttestBiosGetGenId(attest);
    case GAMEDATA_STATUS_REGION:
        return gamedataAttestBiosGetAreaId(attest);
    case GAMEDATA_STATUS_LANGUAGE:
        return gamedataAttestBiosGetLangareaId(attest);
    default:
        return 0;
    }
}

static inline void *readAttestStatus(GamedataSave *const requestedSave, GAMEDATA_STATUS_FIELD field)
{
    GamedataSave *save = requestedSave;
    if (save == NULL) {
        void *savedata = savedataGetStatus(NULL, SAVE_DATA_IMAGE);
        if (savedata == NULL) {
            return NULL;
        }
        save = (GamedataSave *)savedataGetStatus(savedata, SAVE_DATA_GAME);
        if (save == NULL) {
            return NULL;
        }
    }
    GamedataAttest *attest = gamedataBiosGetGamedataAtttestPtr(save);
    if (attest == NULL) {
        return NULL;
    }
    if (field == GAMEDATA_STATUS_ATTEST) {
        return attest;
    }
    return (void *)getAttestId(attest, field);
}

static inline GamedataAttest *findSaveAttest(GamedataSave *save)
{
    return (GamedataAttest *)readAttestStatus(save, GAMEDATA_STATUS_ATTEST);
}

static inline s32 readAttestId(GamedataAttest *record, GAMEDATA_STATUS_FIELD field)
{
    return (s32)readAttestStatus((GamedataSave *)record, field);
}

void gamedatasaveSetStatus(void *save, u16 field, unsigned long value)
{
    if (field == 0 || field >= GAMEDATASAVE_FIELD_LIMIT) {
        return;
    }
    if (save == NULL) {
        void *savedata = savedataGetStatus(NULL, SAVE_DATA_IMAGE);
        if (savedata == NULL) {
            return;
        }
        save = (GamedataSave *)savedataGetStatus(savedata, SAVE_DATA_GAME);
        if (save == NULL) {
            return;
        }
    }
    GamedataSaveMetadata *metadata = gamedatasaveBiosGetPtr((GamedataSave *)save);
    if (metadata == NULL) {
        return;
    }
    switch (field) {
    case GAMEDATASAVE_FIELD_METADATA:
        gamedatasaveBiosSetPtr((GamedataSave *)save, (GamedataSaveMetadata *)value);
        break;
    case GAMEDATASAVE_FIELD_SAVE_RANDOM:
        gamedatasaveBiosSetSavernd(metadata, value);
        break;
    case GAMEDATASAVE_FIELD_SAVE_COUNT:
        gamedatasaveBiosSetSavecount(metadata, value);
        break;
    case GAMEDATASAVE_FIELD_WORLD_MAP_FLOOR:
        gamedatasaveBiosSetFloorid(metadata, value);
        break;
    case GAMEDATASAVE_FIELD_PLAYTIME:
        gamedatasaveBiosSetPlaytime(metadata, (f32)(s32)value);
        break;
    case GAMEDATASAVE_FIELD_PREVIOUS_FLOOR:
        gamedatasaveBiosSetPrevfloorid(metadata, value);
        break;
    case GAMEDATASAVE_FIELD_FLOOR_POSITION:
        gamedatasaveBiosSetFloorposindex(metadata, (u8)value);
        break;
    case GAMEDATASAVE_FIELD_OPTION_NO_VIBRATION:
        gamedatasaveBiosSetOptionNoVibration(metadata, (u8)value);
        break;
    case GAMEDATASAVE_FIELD_OPTION_AUDIO_BYTE:
        gamedatasaveBiosSetOptionAudioByte(metadata, (u8)value);
        break;
    case GAMEDATASAVE_FIELD_OPTION_AUDIO_WORD:
        gamedatasaveBiosSetOptionAudio(metadata, value);
        break;
    case GAMEDATASAVE_FIELD_SYSTEM_CHECKSUM:
        gamedatasaveBiosSetSysHeadChecksum(metadata, value);
        break;
    case GAMEDATASAVE_FIELD_PAR_CHECKSUM:
        gamedatasaveBiosSetParChecksum(metadata, (u8)value);
        break;
    }
}

unsigned long gamedatasaveGetStatus(void *save, u16 field)
{
    void *savedata = NULL;

    if (field == 0 || field >= GAMEDATASAVE_FIELD_LIMIT) {
        return 0;
    }
    if (save == NULL) {
        savedata = savedataGetStatus(NULL, SAVE_DATA_IMAGE);
        if (savedata == NULL) {
            return 0;
        }
        save = (GamedataSave *)savedataGetStatus(savedata, SAVE_DATA_GAME);
        if (save == NULL) {
            return 0;
        }
    }
    GamedataSaveMetadata *metadata = gamedatasaveBiosGetPtr((GamedataSave *)save);
    if (metadata == NULL) {
        return 0;
    }
    switch (field) {
    case GAMEDATASAVE_FIELD_METADATA:
        return (unsigned long)savedata;
    case GAMEDATASAVE_FIELD_SAVE_RANDOM:
        return gamedatasaveBiosGetSavernd(metadata);
    case GAMEDATASAVE_FIELD_SAVE_COUNT:
        return gamedatasaveBiosGetSavecount(metadata);
    case GAMEDATASAVE_FIELD_WORLD_MAP_FLOOR:
        return gamedatasaveBiosGetFloorid(metadata);
    case GAMEDATASAVE_FIELD_PLAYTIME:
        return (s32)gamedatasaveBiosGetPlaytime(metadata);
    case GAMEDATASAVE_FIELD_PREVIOUS_FLOOR:
        return gamedatasaveBiosGetPrevfloorid(metadata);
    case GAMEDATASAVE_FIELD_FLOOR_POSITION:
        return gamedatasaveBiosGetFloorposindex(metadata);
    case GAMEDATASAVE_FIELD_OPTION_NO_VIBRATION:
        return gamedatasaveBiosGetOptionNoVibration(metadata);
    case GAMEDATASAVE_FIELD_OPTION_AUDIO_BYTE:
        return gamedatasaveBiosGetOptionAudio(metadata);
    case GAMEDATASAVE_FIELD_OPTION_AUDIO_WORD:
        return gamedatasaveBiosGetOptionAudioWord(metadata);
    case GAMEDATASAVE_FIELD_SYSTEM_CHECKSUM:
        return gamedatasaveBiosGetSysHeadChecksum(metadata);
    case GAMEDATASAVE_FIELD_PAR_CHECKSUM:
        return gamedatasaveBiosGetParChecksum(metadata);
    default:
        return 0;
    }
}

void gamedataCreate(GamedataSave *gamedata, u8 versionId, u8 generationId, u8 areaId, u8 langareaId)
{
    if (gamedata != NULL) {
        gamedataInit(gamedata);
        GamedataAttest *attest = findSaveAttest(gamedata);
        if (attest != NULL) {
            gamedataAttestCreate(attest, versionId, generationId, areaId, langareaId);
        }
    }
}

void gamedataInit(GamedataSave *gamedata)
{
    GamedataAttest *attest = findSaveAttest(gamedata);
    if (attest != NULL) {
        gamedataAttestInit(attest);
        gamedatasaveInit(gamedata);
        for (u16 index = 0; index < GAMEDATA_ZUKAN_FLAG_BITS; index++) {
            GamedataSave *save = gamedata;
            if (save == NULL) {
                void *savedata = savedataGetStatus(NULL, SAVE_DATA_IMAGE);
                if (savedata == NULL) {
                    continue;
                }
                save = (GamedataSave *)savedataGetStatus(savedata, SAVE_DATA_GAME);
                if (save == NULL) {
                    continue;
                }
            }
            GamedataPlayData *playdata = gamedatasaveBiosGetplaydata(save);
            if (playdata == NULL) {
                continue;
            }
            gamedataBiosSetZukanFLag(playdata, index, false);
        }
    }
}

void gamedataAttestCreate(GamedataAttest *attest, u8 versionId, u8 generationId, u8 areaId, u8 langareaId)
{
    if (attest == NULL) {
        return;
    }
    if (versionId == 0) {
        return;
    }
    if (generationId == 0) {
        return;
    }
    if (areaId == 0) {
        return;
    }
    if (langareaId == 0) {
        return;
    }
    gamedataAttestInit(attest);
    setAttestId(attest, GAMEDATA_STATUS_ORIGIN, versionId);
    setAttestId(attest, GAMEDATA_STATUS_GENERATION, generationId);
    setAttestId(attest, GAMEDATA_STATUS_REGION, areaId);
    setAttestId(attest, GAMEDATA_STATUS_LANGUAGE, langareaId);
}

u8 gamedataAttestCheckValid(GamedataAttest *attest)
{
    if (attest == NULL) {
        return 0;
    }
    if (readAttestId(attest, GAMEDATA_STATUS_ORIGIN) == 0) {
        return 0;
    }
    if (readAttestId(attest, GAMEDATA_STATUS_GENERATION) == 0) {
        return 0;
    }
    if (readAttestId(attest, GAMEDATA_STATUS_REGION) == 0) {
        return 0;
    }
    return readAttestId(attest, GAMEDATA_STATUS_LANGUAGE) != 0;
}

void gamedataAttestInit(GamedataAttest *attest)
{
    if (attest != NULL) {
        setAttestId(attest, GAMEDATA_STATUS_ORIGIN, 0);
        setAttestId(attest, GAMEDATA_STATUS_GENERATION, 0);
        setAttestId(attest, GAMEDATA_STATUS_REGION, 0);
        setAttestId(attest, GAMEDATA_STATUS_LANGUAGE, 0);
    }
}

void gamedataSetStatus(void *gamedata, u16 field, u32 status)
{
    if (field == 0 || field >= GAMEDATA_STATUS_LIMIT) {
        return;
    }
    if (gamedata == NULL) {
        void *savedata = savedataGetStatus(NULL, SAVE_DATA_IMAGE);
        if (savedata == NULL) {
            return;
        }
        gamedata = savedataGetStatus(savedata, SAVE_DATA_GAME);
        if (gamedata == NULL) {
            return;
        }
    }
    writeAttestStatus((GamedataSave *)gamedata, field, status);
}

void *gamedataGetStatus(void *gamedata, u16 field)
{
    if (field == 0 || field >= GAMEDATA_STATUS_LIMIT) {
        return NULL;
    }
    GamedataSave *save = (GamedataSave *)gamedata;
    if (save == NULL) {
        void *savedata = savedataGetStatus(NULL, SAVE_DATA_IMAGE);
        if (savedata == NULL) {
            return NULL;
        }
        save = (GamedataSave *)savedataGetStatus(savedata, SAVE_DATA_GAME);
        if (save == NULL) {
            return NULL;
        }
    }
    GamedataAttest *attest = gamedataBiosGetGamedataAtttestPtr(save);
    if (attest == NULL) {
        return NULL;
    }
    switch (field) {
    case GAMEDATA_STATUS_ATTEST:
        return attest;
    case GAMEDATA_STATUS_ORIGIN:
        return (void *)getAttestId(attest, GAMEDATA_STATUS_ORIGIN);
    case GAMEDATA_STATUS_GENERATION:
        return (void *)getAttestId(attest, GAMEDATA_STATUS_GENERATION);
    case GAMEDATA_STATUS_REGION:
        return (void *)getAttestId(attest, GAMEDATA_STATUS_REGION);
    case GAMEDATA_STATUS_LANGUAGE:
        return (void *)getAttestId(attest, GAMEDATA_STATUS_LANGUAGE);
    default:
        return NULL;
    }
}
