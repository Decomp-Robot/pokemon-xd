#include <app/floor/floorManager.h>
#include <app/floor/floorModule.h>
#include <app/tableRes/tableResBios.h>
#include <floor.h>
#include <GSmem.h>
#include <savedata.h>
#include <GSthread.h>
#include <GSlog.h>
#include <string.h>

#define TIGA_SCRIPT_SIGNATURE "TCOD"

FloorManager* _floorManager;

void GSfloorSetData(struct GSfloor_dd_ *floor, u32 count)
{
}

u32 GSfloorGetCurrent(void)
{
    return floorGetCurrent();
}

u32 GSfloorGetCurrentFloorGroupID(void)
{
    return floorGetCurrentFloorGroupID();
}

u8 GSfloorIsFloorPushed(void)
{
    return floorIsFloorPushed();
}

u8 GSfloorIsPop(void)
{
    return floorIsPop();
}

u8 GSfloorIsPush(void)
{
    return floorIsPush();
}

void GSfloorChange(u32 floorID)
{
    floorChange(floorID);
}

void GSfloorPop(void)
{
    floorPop();
}

void GSfloorPush(u32 floorID)
{
    floorPush(floorID);
}

void GSfloorOpen(u32 floorID)
{
    floorOpen(floorID);
}

void GSfloorStart(void)
{
}

bool floorCheckAnywaySaveData(void)
{
    AnywaySaveHeader* save = (AnywaySaveHeader*)savedataGetStatus(0, SAVE_DATA_ANYWAY);
    return save->size != 0;
}

void floorMemoryCardSaveCallback(void)
{
    floorExecScriptIntegerByName("anywaysave_callback", GSfloorGetCurrentFloorGroupID(), 0, 0, 0);
}

bool floorMakeSaveData(u8** data, u32* size)
{
    _floorManager->makeSaveData(data, size);
    return true;
}

void floorFreeResource(u32 groupID, u32 resourceID)
{
    _floorManager->freeResource(groupID, resourceID);
}

void FloorManager::freeResource(u32 groupID, u32 resourceID)
{
    stackList->freeResource(groupID, resourceID);
}

void floorAddResource(u32 groupID, u32 resourceID)
{
    _floorManager->addResource(groupID, resourceID);
}

void FloorManager::addResource(u32 groupID, u32 resourceID)
{
    stackList->addResource(groupID, resourceID);
}

void floorWaitForChange(void)
{
    _floorManager->waitForChange();
}

GSthread* floorCreateThreadLocal(s32 priority, u32 stackSize, s32 terminateOnExit, GSthreadEntry entry)
{
    s32 previousHeap = GSmemSetCurrentHeap(floorGetLocalHeapHandle());
    GSthread* thread = floorCreateThread(priority, stackSize, terminateOnExit, entry);
    GSmemSetCurrentHeap(previousHeap);
    return thread;
}

GSthread* floorCreateThread(s32 priority, u32 stackSize, s32 terminateOnExit, GSthreadEntry entry)
{
    if (!entry) {
        return 0;
    }
    if (!stackSize) {
        stackSize = FLOOR_DEFAULT_THREAD_STACK_SIZE;
    }
    return GSthreadCreate(priority, floorGetCurrentFloorGroupID(), stackSize, 1, terminateOnExit, entry);
}

void floorUnblockModule(u32 moduleHandle)
{
    if (_floorManager) {
        _floorManager->unblockModule(moduleHandle);
    }
}

void FloorManager::unblockModule(u32 moduleHandle)
{
    if (moduleList) {
        moduleList->unblockModule(moduleHandle);
    }
}

void floorBlockModule(u32 moduleHandle)
{
    if (_floorManager) {
        _floorManager->blockModule(moduleHandle);
    }
}

void FloorManager::blockModule(u32 moduleHandle)
{
    if (moduleList) {
        moduleList->blockModule(moduleHandle);
    }
}

u32 floorRegisterScriptModule(u8 priority, u32 groupID,
    u32 preID, u32 updateID, u32 postID)
{
    if (_floorManager == 0) {
        return 0;
    }
    return _floorManager->registerScriptModule(priority, groupID, preID, updateID, postID);
}

u32 FloorManager::registerScriptModule(u8 priority, u32 groupID,
    u32 preID, u32 updateID, u32 postID)
{
    if (moduleList == 0) {
        return 0;
    }
    return moduleList->registerScriptModule(priority, groupID, preID, updateID, postID);
}

u32 floorRegisterModule(u8 priority, u32 groupID, FloorModuleInterface* interface)
{
    if (_floorManager == 0) {
        return 0;
    }
    return _floorManager->registerModule(priority, groupID, interface);
}

u32 FloorManager::registerModule(u8 priority, u32 groupID, FloorModuleInterface* interface)
{
    if (moduleList == 0) {
        return 0;
    }
    return moduleList->registerModule(priority, groupID, interface);
}

FloorState floorGetFloorState(void)
{
    return _floorManager->getFloorState();
}

void floorMappingCommonScript(void)
{
    char* common = (char*)tableResBiosGetResPtr(tableResBiosGetCommonScriptIndex());
    if (!common) {
        return;
    }
    if (!_floorManager) {
        return;
    }
    if (memcmp(common, TIGA_SCRIPT_SIGNATURE, sizeof(TIGA_SCRIPT_SIGNATURE) - 1) == 0) {
        _floorManager->mappingCommonScript(common);
    } else {
        _floorManager->mappingCommonScript(0);
    }
}

void floorUnmappingScript(void* data)
{
    if (!_floorManager) {
        return;
    }
    if (memcmp(data, TIGA_SCRIPT_SIGNATURE, sizeof(TIGA_SCRIPT_SIGNATURE) - 1) != 0) {
        return;
    }
    _floorManager->unmappingScript(0);
}

void floorMappingScript(void* data)
{
    if (!_floorManager) {
        return;
    }
    if (memcmp(data, TIGA_SCRIPT_SIGNATURE, sizeof(TIGA_SCRIPT_SIGNATURE) - 1) == 0) {
        _floorManager->mappingScript((char*)data);
    } else {
        _floorManager->mappingScript(0);
    }
}

s32 floorIsCurentScriptMode(void)
{
    GSscript::Tiga* script = _floorManager->getCurrentScript();
    if (script != 0) {
        if (script->isMapping() != 0) {
            return true;
        }
    }
    return false;
}

int floorGetCurentScriptMode(void)
{
    return _floorManager->getCurrentScriptMode();
}

GSscript::Tiga* floorGetCommonScript(void)
{
    return _floorManager->getCommonScript();
}

GSscript::Tiga* FloorManager::getCommonScript()
{
    return &commonScript;
}

GSscript::Tiga* floorGetCurentScript(void)
{
    return _floorManager->getCurrentScript();
}

u8 floorIsFloorPushed(void)
{
    return _floorManager->isFloorPushed();
}

u8 floorIsPop(void)
{
    return _floorManager->isPop();
}

u8 floorIsPush(void)
{
    return _floorManager->isPush();
}

u32 floorGetCurrentFloorGroupID(void)
{
    return _floorManager->getCurrentFloorGroupID();
}

u32 floorGetNextChangeID(void)
{
    return _floorManager->getNextFloorID();
}

u32 floorGetCurrent(void)
{
    return _floorManager->getCurrentFloorID();
}

void floorChange(u32 floorID)
{
    _floorManager->change(floorID);
}

void floorPopAndChange(u32 floorID)
{
    _floorManager->popAndChange(floorID);
}

void floorPop(void)
{
    _floorManager->pop();
}

void floorPush(u32 floorID)
{
    _floorManager->push(floorID);
}

void floorOpen(u32 floorID)
{
    _floorManager->open(floorID);
}

void GSfloorInit(u32 stackCount, u32 moduleSlots, u32 extraModuleSlots, u32 additionalModuleSlots)
{
    FloorManager* manager = new FloorManager;
    _floorManager = manager;
    manager->init(stackCount, moduleSlots + extraModuleSlots + additionalModuleSlots);
}

void _floorScriptThread(void)
{
    while (true) {
        if (_floorManager) {
            _floorManager->scriptUpdate();
        }
        floorDelayPostFunc();
        GSthreadSwitch();
    }
}

extern "C" void floorMainThreadEntry(void)
{
    _floorManager->mainThread();
}

FloorState FloorManager::getFloorState()
{
    FloorStack* stack = stackList->getCurrentStack();
    if (stack != 0) {
        if (getTaskMode() == FLOOR_TASK_UPDATE) {
            return stack->getUpdateState();
        }
        return FloorStateUnused;
    }
    return FloorStateUnused;
}

floorTask FloorManager::getTaskMode() const
{
    return taskMode;
}

AnywaySaveHeader* FloorManager::getStateData(StateDataPtr* data)
{
    AnywaySaveHeader* header = (AnywaySaveHeader*)savedataGetStatus(0, SAVE_DATA_ANYWAY);
    if (data != 0) {
        data->header = header;
        if (data->header->size == 0) {
            header = 0;
        } else {
            data->scriptState = (u8*)(data->header + 1);
            data->moduleState = data->scriptState + data->header->scriptStateSize;
            if (anywaySaveMaxSize < data->header->maxSize) {
                anywaySaveMaxSize = data->header->maxSize;
                anywaySaveMaxFloorID = data->header->maxSizeFloorID;
            }
        }
    }
    return header;
}

bool FloorManager::makeSaveData(u8** data, u32* size)
{
    const char loadError[] = "Script load error.";
    if (data == NULL || size == NULL) {
        return false;
    }
    FloorStack* stack;
    u8* ptr;
    AnywaySaveHeader* header;
    GSscript::Tiga* script;
    void* moduleState;
    u32 scriptSize;
    u32 moduleSize;
    stack = stackList->getBottomOfStack();
    script = stack->getScriptModule();
    if (!script) {
        return false;
    }
    scriptSize = script->getStateSize();
    GSBinWriteStream stream(scriptSize);
    script->makeStateData(&stream);
    moduleState = moduleList->makePushState(FLOOR_STATE_MODE_SAVE);
    moduleSize = moduleList->getPushStateSize();
    *size = sizeof(AnywaySaveHeader) + scriptSize + moduleSize;
    *data = (u8*)GSmemAllocClr(*size);
    ptr = *data;
    header = (AnywaySaveHeader*)*data;
    if (anywaySaveMaxSize < *size) {
        anywaySaveMaxSize = *size;
        anywaySaveMaxFloorID = getCurrentFloorID();
    }
    memcpy(header->signature, "ANSW", sizeof(header->signature));
    header->size = *size;
    header->scriptStateSize = scriptSize;
    header->moduleStateSize = moduleSize;
    header->reservedWord = 0;
    header->maxSize = anywaySaveMaxSize;
    header->maxSizeFloorID = anywaySaveMaxFloorID;
    ptr += sizeof(AnywaySaveHeader);
    memcpy(ptr, stream.getTop(), scriptSize);
    ptr += scriptSize;
    memcpy(ptr, moduleState, moduleSize);
    if (moduleState) {
        GSmemFree(moduleState);
    }
    GSlogWrite("------------------------------------\n");
    GSlogWrite("header size       = %dbytes\n", sizeof(AnywaySaveHeader));
    GSlogWrite("script state size = %dbytes\n", scriptSize);
    GSlogWrite("system state size = %dbytes\n", moduleSize);
    GSlogWrite("total             = %dbytes(max %d)\n", *size, anywaySaveMaxSize);
    return true;
}
