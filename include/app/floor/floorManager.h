#ifndef INCLUDE_APP_FLOOR_FLOORMANAGER_H
#define INCLUDE_APP_FLOOR_FLOORMANAGER_H

#include <floorManager.h>
#include <AppScript.h>
#include <app/floor/floorStack.h>

class FloorModuleList;
struct AnywaySaveHeader;

enum floorTask {
    FLOOR_TASK_IDLE,
    FLOOR_TASK_LOAD,
    FLOOR_TASK_UPDATE,
    FLOOR_TASK_UNLOAD,
    FLOOR_TASK_PUSH_PREPARE,
    FLOOR_TASK_POP_PREPARE,
    FLOOR_TASK_FADE_OUT
};
struct StateDataPtr {
    AnywaySaveHeader* header;
    u8* scriptState;
    u8* moduleState;
};

class FloorManager {
public:
    FloorManager();
    u32 registerScriptModule(u8 priority, u32 groupID,
        u32 preID, u32 updateID, u32 postID);
    u32 registerModule(u8 priority, u32 groupID, FloorModuleInterface* interface);
    bool makeSaveData(u8** data, u32* size);
    void freeResource(u32 groupID, u32 resourceID);
    void addResource(u32 groupID, u32 resourceID);
    void waitForChange();
    void unblockModule(u32 moduleHandle);
    void blockModule(u32 moduleHandle);
    FloorState getFloorState();
    floorTask getTaskMode() const;
    AnywaySaveHeader* getStateData(StateDataPtr* data);
    GSscript::Tiga* getCurrentScript();
    GSscript::Tiga* getCommonScript();
    void mappingCommonScript(char* script);
    void unmappingScript(char* data);
    void mappingScript(char* script);
    int getCurrentScriptMode();
    u8 isFloorPushed();
    u8 isPop();
    u8 isPush();
    u32 getCurrentFloorGroupID();
    unsigned int getNextFloorID();
    unsigned int getCurrentFloorID();
    void change(unsigned int floorID);
    void popAndChange(unsigned int floorID);
    void pop();
    void push(unsigned int floorID);
    void open(unsigned int floorID);
    void scriptUpdate();
    void mainThread();
    void init(u32 stackCount, u32 moduleCount);

    FloorModuleList* moduleList;
    FloorStackList* stackList;
    floorTask taskMode;
    u8 reserved0[16];
    AppScript commonScript;
    u32 anywaySaveMaxSize;
    u16 anywaySaveMaxFloorID;
    u8 reserved2[6];
};

extern FloorManager* _floorManager;

#endif
