#ifndef FLOOR_MANAGER_H
#define FLOOR_MANAGER_H
#include <types.h>

struct FloorModuleInterface;

enum FloorId {
    FLOOR_ID_DARK_POKEMON_CAPTURE = 181,
    FLOOR_ID_MOVIE_TEST = 406,
    FLOOR_ID_BINGO = 904,
    FLOOR_ID_PC_BOX = 913,
    FLOOR_ID_POKEMON_TRADE = 916,
    FLOOR_ID_VS_LOBBY = 917,
    FLOOR_ID_RELIVE_HALL = 931,
    FLOOR_ID_SHOP = 932,
    FLOOR_ID_HOLOGRAM = 934,
    FLOOR_ID_RELIVE_HALL_TUTORIAL = 935
};

typedef enum FloorState {
    FloorStateUnused,
    FloorStateCreate,
    FloorStatePre,
    FloorStatePreWait,
    FloorStateNormal,
    FloorStateNormalWait,
    FloorStatePost,
    FloorStatePostWait,
    FloorStateFree
} FloorState;

#ifdef __cplusplus
extern "C" {
#endif
u32 floorGetCurrent(void);
u32 floorGetCurrentFloorGroupID(void);
u8 floorIsFloorPushed(void);
u8 floorIsPop(void);
void GSfloorSetData(struct GSfloor_dd_ *floor, u32 count);
u32 GSfloorGetCurrent(void);
u32 GSfloorGetCurrentFloorGroupID(void);
u8 GSfloorIsPop(void);
u8 GSfloorIsFloorPushed(void);
u8 GSfloorIsPush(void);
s32 floorIsCurentScriptMode(void);
u8 floorIsPush(void);
void floorUnmappingScript(void *data);
void floorMappingScript(void *data);
void floorMappingCommonScript(void);
FloorState floorGetFloorState(void);
u32 floorGetNextChangeID(void);
void GSfloorInit(u32 stackCount, u32 moduleSlots, u32 extraModuleSlots, u32 additionalModuleSlots);
void GSfloorPush(u32 floorID);
void GSfloorChange(u32 floorID);
void GSfloorPop(void);
void GSfloorOpen(u32 floorID);
void GSfloorStart(void);
void floorChange(u32 floorID);
void floorPop(void);
void floorPush(u32 floorID);
void floorOpen(u32 floorID);
#ifdef __cplusplus
bool floorCheckAnywaySaveData(void);
void floorMemoryCardSaveCallback(void);
bool floorMakeSaveData(u8** data, u32* size);
#endif
u32 floorRegisterScriptModule(u8 priority, u32 groupID,
    u32 preID, u32 updateID, u32 postID);
u32 floorRegisterModule(u8 priority, u32 groupID, struct FloorModuleInterface* interface);
void floorFreeResource(u32 groupID, u32 resourceID);
void floorAddResource(u32 groupID, u32 resourceID);
void floorWaitForChange(void);
void floorUnblockModule(u32 moduleHandle);
void floorBlockModule(u32 moduleHandle);
void floorMainThreadEntry(void);
#ifdef __cplusplus
}
#endif
#endif
