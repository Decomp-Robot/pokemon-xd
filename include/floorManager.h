#ifndef FLOOR_MANAGER_H
#define FLOOR_MANAGER_H
#include <types.h>

struct FloorModuleInterface;

enum FloorId {
    FLOOR_ID_DARK_POKEMON_CAPTURE = 181,
    FLOOR_ID_VS_LOBBY = 917
};

#ifdef __cplusplus
extern "C" {
#endif
u32 floorGetCurrent(void);
u32 floorGetCurrentFloorGroupID(void);
u8 floorIsFloorPushed(void);
u8 floorIsPop(void);
void GSfloorSetData(void);
u32 GSfloorGetCurrent(void);
u32 GSfloorGetCurrentFloorGroupID(void);
u8 GSfloorIsPop(void);
u8 GSfloorIsFloorPushed(void);
u8 GSfloorIsPush(void);
u8 floorIsPush(void);
void floorUnmappingScript(void *data);
void floorMappingScript(char *data);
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
bool floorMakeSaveData(unsigned char** data, unsigned long* size);
#endif
unsigned long floorRegisterScriptModule(unsigned char priority, unsigned long groupID,
    unsigned long preID, unsigned long updateID, unsigned long postID);
unsigned long floorRegisterModule(unsigned char priority, unsigned long groupID, struct FloorModuleInterface* interface);
void floorFreeResource(unsigned long groupID, unsigned long resourceID);
void floorAddResource(unsigned long groupID, unsigned long resourceID);
void floorWaitForChange(void);
void floorUnblockModule(unsigned long moduleHandle);
void floorBlockModule(unsigned long moduleHandle);
#ifdef __cplusplus
}
#endif
#endif
