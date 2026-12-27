#ifndef INCLUDE_APP_FLOOR_FLOORMODULE_H
#define INCLUDE_APP_FLOOR_FLOORMODULE_H

#include <GSAPI/GSthread/GSthread.h>
#include <floorManager.h>

enum FloorStateMode {
    FLOOR_STATE_MODE_NONE = 0,
    FLOOR_STATE_MODE_FIELD = 1,
    FLOOR_STATE_MODE_FIGHT = 2,
    FLOOR_STATE_MODE_SAVE = 3
};
enum FloorModuleType {
    FLOOR_MODULE_TYPE_FUNC = 0,
    FLOOR_MODULE_TYPE_GSVM,
    FLOOR_MODULE_TYPE_TPC,
    FLOOR_MODULE_TYPE_SINGLE_GSVM,
    FLOOR_MODULE_TYPE_SINGLE_TPC,
    FLOOR_MODULE_TYPE_ALL = 255
};
enum FloorEnterMode {
    FLOOR_ENTER_NORMAL = 0,
    FLOOR_ENTER_PUSH = 1,
    FLOOR_ENTER_POP = 2,
    FLOOR_ENTER_CHANGE = 3
};
namespace GSscript {
class Tiga;
}

struct FloorModuleInterface {
    void (*create)(unsigned int, FloorEnterMode);
    void (*initialize)(unsigned int, FloorEnterMode);
    void (*update)(unsigned int, FloorEnterMode);
    GSthreadEntry updateThread;
    void (*finalize)(unsigned int, FloorEnterMode);
    void (*free)(unsigned int, FloorEnterMode);
    const char* (*getModuleName)();
    void (*makeStateData)(FloorStateMode, void*, unsigned long);
    void (*restoreStateData)(FloorStateMode, void*, unsigned long);
    unsigned long (*getStateSize)(FloorStateMode);
    unsigned long (*getUID)();
};

class ScriptTpcNode {
public:
    unsigned long mScriptID;
    long mThreadHandle;

    void setID(unsigned long scriptID);
    GSscript::Tiga* getScript();
    bool isRunning();
    void exec(unsigned char priority, unsigned long groupID, FloorEnterMode enterMode);
    void terminate();
    void unblock();
    void block();
};

class FloorScriptModule {
public:
    ScriptTpcNode mPreNode;
    ScriptTpcNode mNormalNode;
    ScriptTpcNode mPostNode;

    void setIDs(unsigned long preID, unsigned long normalID, unsigned long postID);
    ScriptTpcNode* stateToNode(FloorState state);
    bool isRunning(FloorState state);
    void exec(FloorState state, unsigned char priority, unsigned long groupID, FloorEnterMode enterMode);
    void kill();
    void terminate();
    void unblock();
    void block();
};

class FloorModuleEntry {
public:
    FloorModuleEntry* mPrev;
    FloorModuleEntry* mNext;
    unsigned long mHandle;
    FloorState mScriptState;
    FloorModuleType mModuleType;
    unsigned long mGroupID;
    unsigned char mPriority;
    unsigned char mBlocked;
    unsigned char mUpdateThreadDispatched;
    unsigned char mReserved;
    union {
        FloorModuleInterface mInterface;
        FloorScriptModule mScriptModule;
        ScriptTpcNode mScriptNode;
    };

    FloorModuleEntry();
    FloorModuleEntry* getNext() const;
    FloorModuleEntry* getPrev() const;
    FloorModuleInterface* getModuleInterface();
    FloorModuleType getType() const;
    unsigned long getGroupID() const;
    unsigned long getHandle() const;
    unsigned char getPriority() const;
    unsigned char isBlock() const;
    bool isEmpty() const;
    bool isTpcScript() const;
    bool isScriptRunning(FloorState state);
    void setHandle(unsigned long handle);
    void setPrev(FloorModuleEntry* prev);
    void setNext(FloorModuleEntry* next);
    void init();
    void exec(FloorState state, unsigned int floorID, FloorEnterMode enterMode);
    void kill();
    void unblock();
    void block();
    void terminate();
    void setScriptModule(unsigned char priority, unsigned long groupID,
        unsigned long preID, unsigned long updateID, unsigned long postID);
    void setModule(unsigned char priority, unsigned long groupID, FloorModuleInterface* interface);
};

void _dispModuleName(FloorModuleInterface* interface, const char* name);
const char* _floorStateToStr(FloorState state);

extern "C" {
bool FloorModuleInterface_exec(FloorModuleInterface* interface, FloorState state,
    unsigned int floorID, FloorEnterMode enterMode, bool createThread);
void FloorModuleInterface_clear(FloorModuleInterface* interface);
}

class FloorModuleList {
public:
    FloorModuleList(unsigned long entryCount);
    void dumpModule();
    void waitFloorScript(FloorState state);
    bool executeIsDone(FloorState state);
    void executeAll(unsigned int floorID, FloorState state, FloorModuleType type,
        FloorEnterMode enterMode, unsigned long groupID);
    void restorePopState(void* state, FloorStateMode mode, bool freeState);
    void* makePushState(FloorStateMode mode);
    unsigned long getPushStateSize() const;
    void killModuleGroup(unsigned long groupID);
    void unblockModuleGroup(unsigned long groupID);
    void blockModuleGroup(unsigned long groupID);
    void unregisterModuleGroup(unsigned long groupID);
    void killModule(unsigned long moduleHandle);
    void unblockModule(unsigned long moduleHandle);
    void blockModule(unsigned long moduleHandle);
    void unregisterModule(unsigned long moduleHandle);
    unsigned long registerScriptModule(unsigned char priority, unsigned long groupID,
        unsigned long preID, unsigned long updateID, unsigned long postID);
    unsigned long registerModule(unsigned char priority, unsigned long groupID, FloorModuleInterface* interface);

private:
    FloorModuleEntry* mEntries;
    unsigned long mEntryCount;
    unsigned long mNextHandle;
    FloorModuleEntry* mHead;
    unsigned long mPushStateSize;

    FloorModuleEntry* findHandle(unsigned long moduleHandle);
    FloorModuleEntry* findFree();
    FloorModuleEntry* getFMEEnd();
    void insertFuncIntoList(FloorModuleEntry* entry);
    void removeFuncFromList(FloorModuleEntry* entry);
    unsigned long getNewHandle();

public:
    virtual ~FloorModuleList();
};

#endif
