#include <app/floor/floorModule.h>
#include <app/floor/floorScript.h>
#include <floor.h>
#include <GSscript.h>
#include <GSmem.h>

struct FloorPushModuleHeader {
    unsigned long uid;
    unsigned long size;
};

const unsigned long FLOOR_PUSH_MAGIC = 'FLOR';

void FloorModuleList::dumpModule()
{
}

void FloorModuleList::waitFloorScript(FloorState state)
{
    while (!executeIsDone(state)) {
        GSthreadSwitch();
    }
}

bool FloorModuleList::executeIsDone(FloorState state)
{
    FloorModuleEntry* entry;

    for (entry = mHead; entry; entry = entry->getNext()) {
        if (!entry->isBlock() && entry->isScriptRunning(state)) {
            return false;
        }
    }
    return true;
}

void FloorModuleList::executeAll(unsigned int floorID, FloorState state, FloorModuleType type,
    FloorEnterMode enterMode, unsigned long groupID)
{
    FloorModuleEntry* entry;
    FloorModuleEntry* prevEntry;
    FloorModuleEntry* nextEntry;

    if (state == FloorStatePost || state == FloorStateFree) {
        for (entry = getFMEEnd(); entry; ) {
            prevEntry = entry->getPrev();
            if ((entry->getGroupID() == groupID || !entry->isBlock()) &&
                (type == FLOOR_MODULE_TYPE_ALL || entry->getType() == type)) {
                entry->exec(state, floorID, enterMode);
            }
            if (entry->getPrev()) {
                entry = entry->getPrev();
            } else {
                entry = prevEntry;
            }
        }
    } else {
        for (entry = mHead; entry; ) {
            nextEntry = entry->getNext();
            if ((entry->getGroupID() == groupID || !entry->isBlock()) &&
                (type == FLOOR_MODULE_TYPE_ALL || entry->getType() == type)) {
                entry->exec(state, floorID, enterMode);
            }
            if (entry->getNext()) {
                entry = entry->getNext();
            } else {
                entry = nextEntry;
            }
        }
    }
}

void FloorModuleList::restorePopState(void* state, FloorStateMode mode, bool freeState)
{
    FloorModuleInterface* interface;
    unsigned char* cursor;
    unsigned char* buffer;
    unsigned long* header = (unsigned long*)state;
    FloorModuleEntry* entry;
    unsigned char* end;
    unsigned long uid;
    unsigned long size;
    unsigned long* words;

    if (!header) {
        return;
    }
    dumpModule();
    buffer = (unsigned char*)header;
    words = header;
    unsigned long magic = *words++;
    unsigned long total = *words++;
    cursor = (unsigned char*)words;
    end = buffer + total;
    if (magic != FLOOR_PUSH_MAGIC) {
        return;
    }

    while (cursor < end) {
        words = (unsigned long*)cursor;
        uid = *words++;
        size = *words++;
        cursor = (unsigned char*)words;
        for (entry = mHead; entry; entry = entry->getNext()) {
            interface = entry->getModuleInterface();
            if (!interface || !interface->getStateSize) {
                continue;
            }
            if (interface->getUID() == uid) {
                interface->restoreStateData(mode, cursor, size - sizeof(FloorPushModuleHeader));
                cursor += size - sizeof(FloorPushModuleHeader);
                break;
            }
        }
    }
    if (freeState) {
        GSmemFree(buffer);
    }
}

void* FloorModuleList::makePushState(FloorStateMode mode)
{
    FloorModuleInterface* interface;
    unsigned long alignedSize;
    unsigned char* cursor;
    unsigned char* data;
    unsigned long total;
    void* state;
    FloorModuleEntry* entry;
    unsigned long stateSize;
    unsigned char* buffer;
    unsigned long* words;
    FloorPushModuleHeader* moduleHeader;

    dumpModule();
    total = 0;
    for (entry = mHead; entry; entry = entry->getNext()) {
        interface = entry->getModuleInterface();
        if (!interface || !interface->getStateSize) continue;
        stateSize = interface->getStateSize(mode);
        if (!stateSize) continue;
        alignedSize = (stateSize + 3) & ~3;
        total += alignedSize + sizeof(FloorPushModuleHeader);
    }

    buffer = (unsigned char*)GSmemAlloc(total + sizeof(FloorPushModuleHeader));
    state = buffer;
    if (!buffer) return 0;
    mPushStateSize = total + sizeof(FloorPushModuleHeader);
    words = (unsigned long*)buffer;
    *words++ = FLOOR_PUSH_MAGIC;
    *words++ = total + sizeof(FloorPushModuleHeader);
    cursor = (unsigned char*)words;

    for (entry = mHead; entry; entry = entry->getNext()) {
        interface = entry->getModuleInterface();
        if (!interface || !interface->getStateSize) continue;
        stateSize = interface->getStateSize(mode);
        if (!stateSize) {
            if (mode == FLOOR_STATE_MODE_SAVE) {
                interface->makeStateData(mode, 0, 0);
            }
            continue;
        }
        alignedSize = (stateSize + 3) & ~3;
        if (!interface->getUID) return 0;

        moduleHeader = (FloorPushModuleHeader*)cursor;
        moduleHeader->uid = interface->getUID();
        moduleHeader->size = alignedSize + sizeof(FloorPushModuleHeader);
        data = (unsigned char*)(moduleHeader + 1);
        interface->makeStateData(mode, data, alignedSize);
        cursor = data + alignedSize;
    }
    return state;
}

void FloorModuleList::killModuleGroup(unsigned long groupID)
{
    FloorModuleEntry* entry;

    for (entry = mHead; entry; entry = entry->getNext()) {
        if (entry->getGroupID() == groupID) {
            killModule(entry->getHandle());
        }
    }
    floorGetCommonScript()->deleteThreadGroup(groupID);
    floorGetCurentScript()->deleteThreadGroup(groupID);
}

void FloorModuleList::unblockModuleGroup(unsigned long groupID)
{
    FloorModuleEntry* entry;

    for (entry = mHead; entry; entry = entry->getNext()) {
        if (entry->getGroupID() == groupID) {
            unblockModule(entry->getHandle());
        }
    }
    floorGetCommonScript()->unblockThreadGroup(groupID);
    floorGetCurentScript()->unblockThreadGroup(groupID);
}

void FloorModuleList::blockModuleGroup(unsigned long groupID)
{
    FloorModuleEntry* entry;

    for (entry = mHead; entry; entry = entry->getNext()) {
        if (entry->getGroupID() == groupID) {
            blockModule(entry->getHandle());
        }
    }
    floorGetCommonScript()->blockThreadGroup(groupID);
    floorGetCurentScript()->blockThreadGroup(groupID);
}

void FloorModuleList::unregisterModuleGroup(unsigned long groupID)
{
    FloorModuleEntry* entry;

    for (entry = mEntries; entry != mEntries + mEntryCount; entry++) {
        if (entry->getGroupID() == groupID) {
            unregisterModule(entry->getHandle());
        }
    }
}

void FloorModuleList::killModule(unsigned long moduleHandle)
{
    FloorModuleEntry* entry = findHandle(moduleHandle);

    if (entry) {
        entry->kill();
    }
}

void FloorModuleList::unblockModule(unsigned long moduleHandle)
{
    FloorModuleEntry* entry = findHandle(moduleHandle);

    if (entry) {
        entry->unblock();
    }
}

void FloorModuleList::blockModule(unsigned long moduleHandle)
{
    FloorModuleEntry* entry = findHandle(moduleHandle);

    if (entry) {
        entry->block();
    }
}

void FloorModuleList::unregisterModule(unsigned long moduleHandle)
{
    FloorModuleEntry* entry = findHandle(moduleHandle);

    if (entry) {
        entry->terminate();
        removeFuncFromList(entry);
        entry->init();
    }
}

unsigned long FloorModuleList::registerScriptModule(unsigned char priority, unsigned long groupID,
    unsigned long preID, unsigned long updateID, unsigned long postID)
{
    FloorModuleEntry* entry = findFree();

    if (!entry) {
        return 0;
    }
    entry->init();
    entry->setScriptModule(priority, groupID, preID, updateID, postID);
    insertFuncIntoList(entry);
    entry->setHandle(getNewHandle());
    return entry->getHandle();
}

unsigned long FloorModuleList::registerModule(unsigned char priority, unsigned long groupID, FloorModuleInterface* interface)
{
    FloorModuleEntry* entry;

    if (!interface) {
        return 0;
    }
    entry = findFree();
    if (!entry) {
        return 0;
    }
    entry->init();
    entry->setModule(priority, groupID, interface);
    insertFuncIntoList(entry);
    entry->setHandle(getNewHandle());
    return entry->getHandle();
}
void FloorModuleList::removeFuncFromList(FloorModuleEntry* entry)
{
    if (entry->getPrev()) {
        FloorModuleEntry* prevEntry = entry->getPrev();
        prevEntry->setNext(entry->getNext());
    }
    if (entry->getNext()) {
        FloorModuleEntry* nextEntry = entry->getNext();
        nextEntry->setPrev(entry->getPrev());
    }
    if (mHead == entry) {
        mHead = entry->getNext();
    }
    entry->setPrev(0);
    entry->setNext(0);
}

void FloorModuleList::insertFuncIntoList(FloorModuleEntry* entry)
{
    FloorModuleEntry* current;

    if (!mHead) {
        mHead = entry;
        return;
    }
    current = mHead;
    while (current->getNext()) {
        if (current->getPriority() >= entry->getPriority()) {
            break;
        }
        current = current->getNext();
    }
    if (!current->getNext() && current->getPriority() < entry->getPriority()) {
        entry->setPrev(current);
        entry->setNext(0);
        current->setNext(entry);
        return;
    }
    if (current->getPrev()) {
        current->getPrev()->setNext(entry);
    }
    entry->setPrev(current->getPrev());
    entry->setNext(current);
    current->setPrev(entry);
    if (mHead == current) {
        mHead = entry;
    }
}

FloorModuleEntry* FloorModuleList::findHandle(unsigned long moduleHandle)
{
    FloorModuleEntry* entry;

    for (entry = mEntries; entry != mEntries + mEntryCount; entry++) {
        if (!entry->isEmpty() && entry->getHandle() == moduleHandle) {
            return entry;
        }
    }
    return 0;
}

FloorModuleEntry* FloorModuleList::findFree()
{
    FloorModuleEntry* entry;

    if (!mEntries) {
        return 0;
    }
    for (entry = mEntries; entry != mEntries + mEntryCount; entry++) {
        if (entry->isEmpty()) {
            return entry;
        }
    }
    return 0;
}

FloorModuleEntry* FloorModuleList::getFMEEnd()
{
    FloorModuleEntry* entry;
    FloorModuleEntry* endEntry;

    endEntry = 0;
    for (entry = mHead; entry; entry = entry->getNext()) {
        endEntry = entry;
    }
    return endEntry;
}

FloorModuleList::~FloorModuleList()
{
    delete[] mEntries;
}

FloorModuleList::FloorModuleList(unsigned long entryCount)
{
    mEntryCount = entryCount;
    mHead = 0;
    mEntries = new FloorModuleEntry[entryCount];
    if (!mEntries) {
        return;
    }
    mNextHandle = 1;
}

bool FloorModuleEntry::isScriptRunning(FloorState state)
{
    switch (mModuleType) {
    case FLOOR_MODULE_TYPE_TPC:
        return mScriptModule.isRunning(state);
    case FLOOR_MODULE_TYPE_SINGLE_TPC:
        if (state == mScriptState) {
            return mScriptNode.isRunning();
        }
        return false;
    default:
        return false;
    }
}

void FloorModuleEntry::exec(FloorState state, unsigned int floorID, FloorEnterMode enterMode)
{
    GSfloor_dd_* floor;
    unsigned long groupID;

    floor = floorDataBiosGetPtr(floorID);
    if (!floor) {
        return;
    }
    groupID = mapGetGroupID(floor);
    switch (mModuleType) {
    case FLOOR_MODULE_TYPE_FUNC:
        if (FloorModuleInterface_exec(&mInterface, state, floorID, enterMode, !mUpdateThreadDispatched)) {
            mUpdateThreadDispatched = 1;
        }
        break;
    case FLOOR_MODULE_TYPE_TPC:
        mScriptModule.exec(state, mPriority, groupID, enterMode);
        break;
    case FLOOR_MODULE_TYPE_SINGLE_TPC:
        if (state == mScriptState) {
            mScriptNode.exec(mPriority, groupID, enterMode);
        }
        break;
    default:
        break;
    }
}

void FloorModuleEntry::terminate()
{
    switch (mModuleType) {
    case FLOOR_MODULE_TYPE_TPC:
        mScriptModule.terminate();
        break;
    case FLOOR_MODULE_TYPE_SINGLE_TPC:
        mScriptNode.terminate();
        break;
    default:
        break;
    }
}

void FloorModuleEntry::kill()
{
    if (isTpcScript()) {
        mScriptModule.kill();
    }
}

void FloorModuleEntry::unblock()
{
    mBlocked = 0;
    switch (mModuleType) {
    case FLOOR_MODULE_TYPE_TPC:
        mScriptModule.unblock();
        break;
    case FLOOR_MODULE_TYPE_SINGLE_TPC:
        mScriptNode.unblock();
        break;
    default:
        break;
    }
}

void FloorModuleEntry::block()
{
    mBlocked = 1;
    switch (mModuleType) {
    case FLOOR_MODULE_TYPE_TPC:
        mScriptModule.block();
        break;
    case FLOOR_MODULE_TYPE_SINGLE_TPC:
        mScriptNode.block();
        break;
    default:
        break;
    }
}

void FloorModuleEntry::setScriptModule(unsigned char priority, unsigned long groupID,
    unsigned long preID, unsigned long updateID, unsigned long postID)
{
    init();
    mModuleType = FLOOR_MODULE_TYPE_TPC;
    mGroupID = groupID;
    mPriority = priority;
    mScriptModule.setIDs(preID, updateID, postID);
}

void FloorModuleEntry::setModule(unsigned char priority, unsigned long groupID, FloorModuleInterface* interface)
{
    init();
    mModuleType = FLOOR_MODULE_TYPE_FUNC;
    mGroupID = groupID;
    mPriority = priority;
    mInterface = *interface;
}

void FloorModuleEntry::init()
{
    mPrev = 0;
    mNext = 0;
    mBlocked = 0;
    mUpdateThreadDispatched = 0;
    mHandle = 0;
    mGroupID = 0;
    mPriority = 0;
}

FloorModuleEntry::FloorModuleEntry()
{
    init();
}

bool FloorScriptModule::isRunning(FloorState state)
{
    ScriptTpcNode* node;

    node = stateToNode(state);
    if (node) {
        return node->isRunning();
    }
    return false;
}

void FloorScriptModule::kill()
{
    mPreNode.terminate();
    mNormalNode.terminate();
    mPostNode.terminate();
}

void FloorScriptModule::terminate()
{
    mPreNode.terminate();
    mNormalNode.terminate();
    mPostNode.terminate();
}

void FloorScriptModule::unblock()
{
    mPreNode.unblock();
    mNormalNode.unblock();
    mPostNode.unblock();
}

void FloorScriptModule::block()
{
    mPreNode.block();
    mNormalNode.block();
    mPostNode.block();
}

void FloorScriptModule::exec(FloorState state, unsigned char priority, unsigned long groupID, FloorEnterMode enterMode)
{
    ScriptTpcNode* node;

    node = stateToNode(state);
    if (node) {
        node->exec(priority, groupID, enterMode);
    }
}

ScriptTpcNode* FloorScriptModule::stateToNode(FloorState state)
{
    switch (state) {
    case FloorStatePre:
        return &mPreNode;
    case FloorStateNormal:
        return &mNormalNode;
    case FloorStatePost:
        return &mPostNode;
    default:
        return 0;
    }
}

bool ScriptTpcNode::isRunning()
{
    if (!getScript()->isRunningThread(mThreadHandle)) {
        mThreadHandle = 0;
        return false;
    }
    return true;
}

void ScriptTpcNode::exec(unsigned char priority, unsigned long groupID, FloorEnterMode enterMode)
{
    const int ParameterCount = 4;
    GSscript::tigaVariant parameters[ParameterCount];

    parameters[0].setInteger(enterMode);
    parameters[1].setInteger(0);
    parameters[2].setInteger(0);
    parameters[3].setInteger(0);
    mThreadHandle = getScript()->runParams(mScriptID, parameters, ParameterCount, true);
}

void ScriptTpcNode::terminate()
{
    getScript()->deleteThread(mThreadHandle);
}

void ScriptTpcNode::unblock()
{
    getScript()->unblockThread(mThreadHandle);
}

void ScriptTpcNode::block()
{
    getScript()->blockThread(mThreadHandle);
}

GSscript::Tiga* ScriptTpcNode::getScript()
{
    if ((mScriptID & ScriptGroupMask) == (CommonScriptGroupID << ScriptGroupShift)) {
        return floorGetCommonScript();
    }
    return floorGetCurentScript();
}

void ScriptTpcNode::setID(unsigned long scriptID)
{
    mScriptID = scriptID;
    mThreadHandle = 0;
}

