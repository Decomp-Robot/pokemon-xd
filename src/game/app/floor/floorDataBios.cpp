#include <app/floor/floorDataBios.h>
#include <floorBios.h>
#include <fight.h>
#include <floorManager.h>
#include <pokecolo.h>
#include <relglobal.h>

static const u32 TREASURE_ID_PREFIX = 0x7fff0000;

u32 floorTresureGetResID(u16 tableIndex) {
    u32 id = 0;
    RoomData *floor = floorDataBiosGetCurrentPtr();
    FloorTreasure *treasure = floor_tresure_list;

    for (u32 index = 0; index < tableIndex; index++) {
        if (treasure->floorID == floor->floorID) {
            id++;
        }
        treasure++;
    }
    return TREASURE_ID_PREFIX | id;
}

u32 floorDataBiosModelIDGetFogState(u32 modelID) {
    RoomData *floor = floorDataBiosGetCurrentPtr();
    FloorMapResourceTable *resourceTable;
    FloorMapResourceData *resources;
    u32 index;

    if (modelID == 0) {
        return 1;
    }
    if (floor == 0) {
        return 1;
    }
    resourceTable = floor->resourceTable;
    if (resourceTable == 0) {
        return 1;
    }
    resources = resourceTable->resources;
    for (index = 0; index < 3; index++) {
        if (resources->modelID[index] == modelID) {
            return 0;
        }
    }
    return 1;
}

u32 floorDataBiosGetSecondaryRenderNum(RoomData *floor) {
    FloorMapResourceTable *resourceTable;
    FloorMapResourceData *resources;
    u32 count = 0;
    u32 index;

    if (floor == 0) {
        return 0;
    }
    resourceTable = floor->resourceTable;
    if (resourceTable == 0) {
        return 0;
    }
    resources = resourceTable->resources;
    if (resources == 0) {
        return 0;
    }
    for (index = 0; index < 3; index++) {
        if (resources->secondaryRenderID[index] != 0) {
            count++;
        }
    }
    return count;
}

u32 floorDataBiosGetSecondaryRenderID(RoomData *floor, u32 index) {
    FloorMapResourceTable *resourceTable;
    FloorMapResourceData *resources;

    if (floor == 0) {
        return 0;
    }
    resourceTable = floor->resourceTable;
    if (resourceTable == 0) {
        return 0;
    }
    if (index >= 3) {
        return 0;
    }
    resources = resourceTable->resources;
    if (resources == 0) {
        return 0;
    }
    return resources->secondaryRenderID[index];
}

u32 floorDataBiosGetShadowReciveNum(RoomData *floor) {
    FloorMapResourceTable *resourceTable;
    FloorMapResourceData *resources;
    u32 count = 0;
    u32 index;

    if (floor == 0) {
        return 0;
    }
    resourceTable = floor->resourceTable;
    if (resourceTable == 0) {
        return 0;
    }
    resources = resourceTable->resources;
    if (resources == 0) {
        return 0;
    }
    for (index = 0; index < 8; index++) {
        if (resources->shadowReciveID[index] != 0) {
            count++;
        }
    }
    return count;
}

u32 floorDataBiosGetShadowReciveID(RoomData *floor, u32 index) {
    FloorMapResourceTable *resourceTable;
    FloorMapResourceData *resources;

    if (floor == 0) {
        return 0;
    }
    resourceTable = floor->resourceTable;
    if (resourceTable == 0) {
        return 0;
    }
    if (index >= 8) {
        return 0;
    }
    resources = resourceTable->resources;
    if (resources == 0) {
        return 0;
    }
    return resources->shadowReciveID[index];
}

u32 floorDataBiosGetShadowLightID(RoomData *floor) {
    FloorMapResourceTable *resourceTable;
    FloorMapResourceData *resources;

    if (floor == 0) {
        return 0;
    }
    resourceTable = floor->resourceTable;
    if (resourceTable == 0) {
        return 0;
    }
    resources = resourceTable->resources;
    if (resources == 0) {
        return 0;
    }
    return resources->shadowLightID;
}

u32 floorDataBiosGetLensFlareResID(RoomData *floor) {
    FloorMapResourceTable *resourceTable;
    FloorMapResourceData *resources;

    if (floor == 0) {
        return 0;
    }
    resourceTable = floor->resourceTable;
    if (resourceTable == 0) {
        return 0;
    }
    resources = resourceTable->resources;
    if (resources == 0) {
        return 0;
    }
    return 0;
}

u32 floorDataBiosGetSunResID(RoomData *floor) {
    FloorMapResourceTable *resourceTable;
    FloorMapResourceData *resources;

    if (floor == 0) {
        return 0;
    }
    resourceTable = floor->resourceTable;
    if (resourceTable == 0) {
        return 0;
    }
    resources = resourceTable->resources;
    if (resources == 0) {
        return 0;
    }
    return resources->sunResID;
}

void floorDataBiosSetMapResID(RoomData *floor, u32 resID) {
    if (floor == 0) {
        return;
    }
    floor->mapResID = resID;
}

struct FloorFieldCameraList *floorDataBiosGetFieldCameraListPtr(RoomData *floor) {
    if (floor == 0) {
        return 0;
    }
    struct FloorFieldCameraList **cameraList = floor->fieldCameraList;
    if (cameraList == 0) {
        return 0;
    }
    return *cameraList;
}

u8 floorDataBiosGetPosListData(u32 index, GSvec *position, f32 *angle) {
    FloorPosList *posList = floorDataBiosGetPosListPtr(floorDataBiosGetCurrentPtr());

    if (posList == 0) {
        return 0;
    }
    if (index < *posList->count) {
        FloorPosData *data = &posList->data[index];
        if (position != 0) {
            position->set(data->x, data->y, data->z);
        }
        if (angle != 0) {
            /* The stored heading is in degrees; callers work in radians. */
            *angle = data->angle * (3.1415927f / 180.0f);
        }
        return 1;
    }
    return 0;
}

FloorPosList *floorDataBiosGetPosListPtr(RoomData *floor) {
    if (floor == 0) {
        return 0;
    }
    FloorPosList **posList = floor->posList;
    if (posList == 0) {
        return 0;
    }
    return *posList;
}

FloorCharacter *floorDataBiosGetCharInfo(RoomData *floor, u32 index) {
    if (floor == 0) {
        return 0;
    }
    FloorCharacterList **characterList = floor->characterList;
    if (characterList == 0) {
        return 0;
    }
    FloorCharacterList *list = *characterList;
    if (index >= *list->count) {
        return 0;
    }
    return &list->characters[index];
}

u32 floorDataBiosGetCharNum(RoomData *floor) {
    if (floor == 0) {
        return 0;
    }
    if (floor->characterList == 0) {
        return 0;
    }
    FloorCharacterList *list = *floor->characterList;
    if (list == 0) {
        return 0;
    }
    return *list->count;
}

FloorRoomCallback floorDataBiosGetPostFunc(RoomData *floor) {
    if (floor == 0) {
        return 0;
    }
    return floor->postFunc;
}

FloorUpdateCallback floorDataBiosGetMainFunc(RoomData *floor) {
    if (floor == 0) {
        return 0;
    }
    return floor->mainFunc;
}

FloorRoomCallback floorDataBiosGetPreFunc(RoomData *floor) {
    if (floor == 0) {
        return 0;
    }
    return floor->preFunc;
}

u32 floorDataBiosGetPlaceName(RoomData *floor) {
    if (floor == 0) {
        return 0;
    }
    return floor->placeName;
}

u16 floorDataBiosGetFloorID(RoomData *floor) {
    if (floor == 0) {
        return 0;
    }
    return floor->floorID;
}

u32 roomDataGetFsysGidForLanguage(GSfloor_dd_ *floor) {
    RoomResourceLanguageIndex languageIndex = roomDataGetLanguageIndex();

    if (floor == 0) {
        return 0;
    }
    return floor->fsysGid[languageIndex];
}

u32 mapGetGroupID(GSfloor_dd_ *floor) {
    RoomResourceLanguageIndex languageIndex = roomDataGetLanguageIndex();

    if (floor == 0) {
        return 0;
    }
    return floor->fsysGid[languageIndex];
}

u8 floorDataBiosGetFloorKind(GSfloor_dd_ *floor) {
    if (floor == 0) {
        return 0;
    }
    if (floor->kind == FLOOR_KIND_FIGHT) {
        if (fightGetFightEncountDataId() == 0) {
            if (pokecoloGetRomVersion() == POKECOLO_ROM_VERSION_ENCOUNTERLESS_FIGHT) {
                return FLOOR_KIND_FIGHT_ALT;
            }
            return FLOOR_KIND_FIELD;
        }
    }
    return floor->kind;
}

u32 floorDataBiosGetMapResID(RoomData *floor) {
    if (floor == 0) {
        return 0;
    }
    return floor->mapResID;
}

u8 floorDataBiosGetArea(RoomData *floor) {
    if (floor == 0) {
        return 0;
    }
    return floor->area;
}

RoomData *floorDataBiosGetCurrentPtr(void) {
    return floorDataBiosGetPtr(GSfloorGetCurrent());
}

RoomData *floorDataBiosGetPtr(u32 floorID) {
    GSfloor_dd_ *floor = floordata;
    u32 count = floordata_number->floorCount;

    while (count != 0) {
        if (floor->floorID == floorID) {
            return floor;
        }
        floor++;
        count--;
    }
    return 0;
}

RoomResourceLanguageIndex roomDataGetLanguageIndex(void) {
    switch (pokecoloGetLanguage()) {
    case POKECOLO_LANGUAGE_ENGLISH: return ROOM_RESOURCE_LANGUAGE_ENGLISH;
    case POKECOLO_LANGUAGE_GERMAN: return ROOM_RESOURCE_LANGUAGE_GERMAN;
    case POKECOLO_LANGUAGE_FRENCH: return ROOM_RESOURCE_LANGUAGE_FRENCH;
    case POKECOLO_LANGUAGE_ITALIAN: return ROOM_RESOURCE_LANGUAGE_ITALIAN;
    case POKECOLO_LANGUAGE_SPANISH: return ROOM_RESOURCE_LANGUAGE_SPANISH;
    default: return ROOM_RESOURCE_LANGUAGE_ENGLISH;
    }
}
