#include <GSAPI/GSfsys/fsys.h>
#include <GSmemman.h>
#include <GSAPI/GSgapp/GSgapp.h>
#include <GSdvd.h>
#include <GSfsys.h>
#include <GSmovie.h>
#include <GSres.h>
#include <GSsnd.h>
#include <GSthread.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#define FSYS_QUEUE_ROOT_MIDDLE 1
#define FSYS_QUEUE_ROOT_MAX 3

typedef enum FsysQueueOperation {
    FSYS_QUEUE_READ = FSYS_FILE_TYPE_NORMAL,
    FSYS_QUEUE_PREREAD = FSYS_FILE_TYPE_PREREAD,
    FSYS_QUEUE_SEEK = FSYS_FILE_TYPE_SEEK,
    FSYS_QUEUE_STREAM = FSYS_FILE_TYPE_STREAM,
    FSYS_QUEUE_CANCEL,
    FSYS_QUEUE_OPERATION_MAX
} FsysQueueOperation;

typedef enum FsysWaitPolicy {
    FSYS_WAIT_REQUIRE_WORK,
    FSYS_WAIT_ACCEPT_IDLE
} FsysWaitPolicy;

#define FSYS_WORK_MAX 4
#define FSYS_BGWORK_MAX 16
#define FSYS_QUEMANAGE_MAX 24

/*! LZSS packing of the compressed resources. */
#define FSYS_LZ_WINDOW_SIZE 4096
#define FSYS_LZ_MATCH_LENGTH_MASK 0xF
#define FSYS_LZ_MATCH_OFFSET_HIGH_MASK 0xF0
#define FSYS_LZ_MATCH_OFFSET_SHIFT 4
#define FSYS_LZ_MATCH_LAST_INDEX_BASE 2
#define FSYS_LZ_MATCH_MAX_INDEX (FSYS_LZ_MATCH_LENGTH_MASK + FSYS_LZ_MATCH_LAST_INDEX_BASE)
#define FSYS_LZ_WINDOW_START (FSYS_LZ_WINDOW_SIZE - FSYS_LZ_MATCH_MAX_INDEX - 1)

/*! A request filed with the queue engine. */
typedef struct FsysQueManage FsysQueManage;
struct FsysQueManage {
    FsysQueManage* prev;
    FsysQueManage* next;
    FsysQueueOperation operation;
    u32 groupID;
    u32 resourceID;
    GSfsysReadCallback callback;
    void* context;
    long argument;
    u8 keepCache;
    u8 started;
};


extern FsysQueManage* _fsysQueManageRoot[FSYS_QUEUE_ROOT_MAX];
FsysDiscHeader headerTop;
u32 _fsysWorkMax;
u32 _fsysWorkIndex;
u32 _fsysBGWorkMax;
u32 _fsysBGWorkIndex;
u32 _fsysQueManageMax;
FsysDiscHeader* _headerTop;
s32 _fsysDaemonBackgroundHDL;
s32 _fsysDaemonForegroundHDL;
FsysQueManage* _fsysQueManageExec;
FsysQueManage* _fsysQueManage;
FsysTag* _fsysBGWorkRoot;
FsysBGWork* _fsysBGWork;
FsysFile* _fsysWork;
FsysTOC* _fsysTOC;
u8 _fsysInitialized;


FsysQueManage* _fsysGetQueManage(u32 groupID, u32 resourceID);
FsysQueManage* _fsysGetNewQueManage(FsysQueueOperation operation, u32 groupID, u32 resourceID,
                                    u8 keepCache, GSfsysReadCallback callback, void* context,
                                    long argument);
u8 _fsysAddQueManage(FsysQueManage* queue, s32 queueRoot);
void _fsysDelQueManage(FsysQueManage* queue);
u8 _fsysQueExecSub(FsysQueManage* queue);
void _fsysQueExec(void);
u8 _fsysWait(u32 groupID, u8 waitPolicy);
void _fsysFreeStatus(const u32 groupID);
void _fsysBackgroundTaskNormalType(FsysBGWork* task, u8 copy);
void _fsysBackgroundTaskCompressType(FsysBGWork* task);
u8 _fsysBGTaskCancel(FsysBGWork* task);
void _fsysForegroundTask(FsysFile* work);

void GSfsysDaemonBackground(unsigned long appID, unsigned long userData);
void GSfsysDaemonForeground(unsigned long appID, unsigned long userData);
u8 GSfsysInit2(u32 blockPoolSize, u32 cacheHeapSize, u32 cacheCount);
void GSfsysOSUnLink(unsigned long groupID, unsigned long resourceID, u8 flag);
bool _fsysOSUnLink(void* resource, unsigned long groupID, unsigned long resourceID);

unsigned long GSfsysStreamGetCacheSize(void)
{
    return _fsysStreamGetCacheSize();
}

unsigned long GSfsysGetInvalidID(void)
{
    return FSYS_INVALID_ID;
}

void GSfsysStreamSetLoopPoint(unsigned long groupID, unsigned long resourceID,
                              unsigned long loopStart, unsigned long loopEnd)
{
    FsysFile* file;
    FsysResHeader* header;

    if (!_fsysInitialized) {
        return;
    }
    file = _fsysGetWork(groupID, FALSE);
    if (file == NULL) {
        return;
    }
    if (resourceID == FSYS_STREAM_ID) {
        header = _fsysGetResHeader(file, FSYS_STREAM_RES_INDEX);
    } else {
        header = _fsysGetResHeader(file, _fsysID2Index(file, resourceID));
    }
    if (header == NULL) {
        return;
    }
    header->loopStart = loopStart;
    header->loopEnd = loopEnd;
}

void GSfsysStreamSetLoopFlag(unsigned long groupID, unsigned long resourceID, u8 loopFlag)
{
    FsysFile* file;
    FsysResHeader* header;

    if (!_fsysInitialized) {
        return;
    }
    file = _fsysGetWork(groupID, FALSE);
    if (file == NULL) {
        return;
    }
    if (resourceID == FSYS_STREAM_ID) {
        header = _fsysGetResHeader(file, FSYS_STREAM_RES_INDEX);
    } else {
        header = _fsysGetResHeader(file, _fsysID2Index(file, resourceID));
    }
    if (header == NULL) {
        return;
    }
    if (loopFlag == 0) {
        header->status |= FSYS_RES_STATUS_NO_LOOP;
    } else {
        header->status &= ~FSYS_RES_STATUS_NO_LOOP;
    }
}

u8 GSfsysStreamGetData(unsigned long groupID, unsigned long resourceID, void* buffer,
                       unsigned long size, unsigned long offset, GSfsysReadCallback callback,
                       void* context, long argument)
{
    FsysFile* file;

    if (!_fsysInitialized) {
        return 0;
    }
    file = _fsysGetWork(groupID, FALSE);
    if (file == NULL) {
        _fsysMemSet(buffer, 0, size);
        return 0;
    }
    return _fsysStreamGetData(file, resourceID, buffer, size, offset, callback, context,
                              argument);
}

void* GSfsysStreamMoviePreFunc(unsigned long groupID, unsigned long resourceID,
                               unsigned long size)
{
    FsysFile* file;

    if (!_fsysInitialized) {
        return NULL;
    }
    file = _fsysGetWork(groupID, FALSE);
    if (file == NULL) {
        return NULL;
    }
    GSmovieStreamPostFunc(groupID, file->doneArgument);
    return NULL;
}

void* GSfsysStreamMovieHeaderPostFunc(unsigned long groupID, unsigned long resourceID,
                                      unsigned long size)
{
    if (!_fsysInitialized) {
        return NULL;
    }
    return NULL;
}

void* GSfsysStreamMovieHeaderPreFunc(unsigned long groupID, unsigned long resourceID,
                                     unsigned long size)
{
    if (_fsysInitialized == 0) {
        return NULL;
    } else {
        return GSmovieStreamPreFunc(groupID);
    }
}

void* GSfsysStreamPreFunc(unsigned long groupID, unsigned long resourceID,
                          unsigned long size)
{
    FsysFile* file;

    if (!_fsysInitialized) {
        return NULL;
    }
    file = _fsysGetWork(groupID, FALSE);
    if (file == NULL) {
        return NULL;
    }
    GSsndStreamPostFunc(groupID, file->doneArgument);
    return NULL;
}

void* GSfsysStreamHeaderPostFunc(unsigned long groupID, unsigned long resourceID,
                                 unsigned long size)
{
    if (!_fsysInitialized) {
        return NULL;
    }
    return NULL;
}

void* GSfsysStreamHeaderPreFunc(unsigned long groupID, unsigned long resourceID,
                                unsigned long size)
{
    if (_fsysInitialized == 0) {
        return NULL;
    } else {
        return GSsndStreamPreFunc(groupID);
    }
}

u8 GSfsysInit(u32 maxDvdFiles, u32 blockPoolSize, u32 cacheHeapSize, u32 cacheCount)
{
    u8 result;

    GSdvdInit(maxDvdFiles);
    result = GSfsysInit2(0, 0, 0);
    if (result) {
        return (u8)result;
    }
    return (u8)result;
}

long GSfsysGetDriveStatus(void)
{
    if (_fsysInitialized == 0) {
        return -1;
    } else {
        return GSdvdGetDriveStatus();
    }
}

void GSfsysFreeCache(unsigned long groupID)
{
    if (!_fsysInitialized) {
        return;
    }
    while (_fsysMemFreeCacheGroup((u32)groupID)) {
    }
}

void GSfsysFree(unsigned long groupID)
{
    FsysFile* file;
    FsysHeader* header;
    s32 index;
    BOOL interrupts;

    if (!_fsysInitialized) {
        return;
    }
    interrupts = OSDisableInterrupts();
    _fsysFreeStatus(groupID);
    file = _fsysGetWork(groupID, FALSE);
    if (file != NULL) {
        header = _fsysGetHeader(file);
        if (header != NULL) {
            for (index = 0; index < header->resCount; index++) {
                FsysResHeader* resHeader = _fsysGetResHeader(file, index);
                if (resHeader != NULL) {
                    resHeader->status &= ~FSYS_RES_STATUS_EXPANDED;
                }
            }
        }
    }
    OSRestoreInterrupts(interrupts);
}

void* GSfsysOSLinkPreFunc(unsigned long groupID, unsigned long resourceID,
                          unsigned long size)
{
    void* buffer;

    buffer = GSresAllocResourceAlign(size, ALIGNMENT, groupID, resourceID, _fsysOSUnLink);
    if (buffer == NULL) {
        return NULL;
    }
    return buffer;
}

void* GSfsysOSLinkPostFunc(unsigned long groupID, unsigned long resourceID,
                           unsigned long size)
{
    OSModuleHeader* module;

    module = GSresGetResource(groupID, resourceID);
    if (module == NULL) {
        return NULL;
    }
    if (module->info.version < OS_MODULE_VERSION) {
        return NULL;
    }
    OSLinkFixed(&module->info,
                (void*)((((u32)module + ALIGNMENT - 1) + module->fixSize * sizeof(OSModuleHeader)) &
                        ~(ALIGNMENT - 1)));
    if (module->prolog != 0) {
        ((void (*)(void))module->prolog)();
    }
    return module;
}

bool _fsysOSUnLink(void* resource, unsigned long groupID, unsigned long resourceID)
{
    if (!_fsysInitialized) {
        return 0;
    }
    GSfsysOSUnLink(groupID, resourceID, 0);
    return 1;
}

void GSfsysOSUnLink(unsigned long groupID, unsigned long resourceID, u8 flag)
{
    OSModuleHeader* module;

    if (!_fsysInitialized) {
        return;
    }
    module = GSresGetResource(groupID, resourceID);
    if (module == NULL) {
        return;
    }
    if (module->epilog != 0) {
        ((void (*)(void))module->epilog)();
    }
    OSUnlink(&module->info);
}

u8 GSfsysReadIDEXWait(unsigned long groupID, unsigned long resourceID,
                      GSfsysReadCallback callback, void* context, long argument)
{
    if (!_fsysInitialized) {
        return 0;
    }
    while (1) {
        if (GSfsysReadIDEX(groupID, resourceID, callback, context, argument) == 1) {
            break;
        }
        GSthreadSwitch();
    }
    return _fsysWait(groupID, FSYS_WAIT_REQUIRE_WORK);
}

u8 GSfsysReadIDWait(unsigned long groupID, unsigned long resourceID)
{
    if (!_fsysInitialized) {
        return 0;
    }
    while (1) {
        if (GSfsysReadID(groupID, resourceID) == 1) {
            break;
        }
        GSthreadSwitch();
    }
    return _fsysWait(groupID, FSYS_WAIT_REQUIRE_WORK);
}

u8 _fsysPreReadExec(u32 groupID, u8 keepCache, GSfsysReadCallback callback,
                    void* context, long argument, s32 queueRoot);
u8 _fsysRequest(FsysQueueOperation operation, u32 groupID, u32 resourceID, u8 keepCache,
                GSfsysReadCallback callback, void* context, long argument, s32 queueRoot);
/*! Hand a queue entry to the file system. */
u8 _fsysExec(const u32 groupID, u32 resourceID, FsysFileMode fileMode, u8 keepCache,
             GSfsysReadCallback callback, void* context, long argument);
/*! File every read of a group as a stream. */
u8 _fsysReadStreamingExec(u32 groupID, u32 resourceID, long argument);

/*! Read one resource of a group, handing the callback, context and argument of the
 *  caller to the file system so it can run them when the read completes. */
u8 GSfsysReadIDEX(unsigned long groupID, unsigned long resourceID,
                  GSfsysReadCallback callback, void* context, long argument)
{
    return _fsysRequest(FSYS_QUEUE_READ, groupID, resourceID, FALSE, callback, context,
                        argument, FSYS_QUEUE_ROOT_MIDDLE);
}

/*! Read one resource of a group without a completion callback. */
u8 GSfsysReadID(unsigned long groupID, unsigned long resourceID)
{
    return _fsysRequest(FSYS_QUEUE_READ, groupID, resourceID, FALSE, NULL, NULL, 0,
                        FSYS_QUEUE_ROOT_MIDDLE);
}

/*! Cancel the work a group has in flight and wait for the cancel to land. */
u8 GSfsysCancelWait(unsigned long groupID)
{
    if (GSfsysCancel(groupID) == 0) {
        return 0;
    }
    return _fsysWait(groupID, FSYS_WAIT_REQUIRE_WORK);
}

/*! Ask the file system to drop the work it has in flight for a group. */
u8 GSfsysCancel(unsigned long groupID)
{
    FsysFile* work;

    if (!_fsysInitialized) {
        return 0;
    }
    if (GSfsysGetStatus(groupID) <= GSFSYS_STATUS_DONE) {
        return 0;
    }
    work = _fsysGetWork(groupID, TRUE);
    if (work == NULL) {
        return 0;
    }
    work->cancelRequest = TRUE;
    return 1;
}

/*! Pre-read a group and wait for the pre-read to run. */
u8 GSfsysPreReadWait(unsigned long groupID)
{
    if (!_fsysInitialized) {
        return 0;
    }
    while (1) {
        if (GSfsysPreRead(groupID) == 1) {
            break;
        }
        GSthreadSwitch();
    }
    return _fsysWait(groupID, FSYS_WAIT_REQUIRE_WORK);
}

/*! Pre-read a group, keeping the cache the read fills. */
u8 GSfsysPreReadKeepCache(unsigned long groupID)
{
    return _fsysPreReadExec(groupID, TRUE, NULL, NULL, 0,
                            FSYS_QUEUE_ROOT_MIDDLE);
}

/*! Pre-read a group. */
u8 GSfsysPreRead(unsigned long groupID)
{
    return _fsysPreReadExec(groupID, FALSE, NULL, NULL, 0, FSYS_QUEUE_ROOT_MIDDLE);
}

/*! File the pre-read of a whole group with the queue engine. */
u8 _fsysPreReadExec(u32 groupID, u8 keepCache, GSfsysReadCallback callback,
                    void* context, long argument, s32 queueRoot)
{
    return _fsysRequest(FSYS_QUEUE_PREREAD, groupID, FSYS_INVALID_ID, keepCache,
                        callback, context, argument, queueRoot);
}

/*! Read the resources of a group and wait for the reads to run. */
u8 GSfsysReadWait(unsigned long groupID)
{
    FsysFile* work;

    if (!_fsysInitialized) {
        return 0;
    }
    work = _fsysGetWork(groupID, TRUE);
    if (work != NULL && work->fileMode == FSYS_FILE_TYPE_PREREAD) {
        GSfsysCancelWait(groupID);
    }
    while (1) {
        if (GSfsysRead(groupID) == 1) {
            break;
        }
        GSthreadSwitch();
    }
    return _fsysWait(groupID, FSYS_WAIT_REQUIRE_WORK);
}

/*! Wait until the reads queued on a group are done. */
u8 GSfsysWait(unsigned long groupID)
{
    return _fsysWait(groupID, FSYS_WAIT_ACCEPT_IDLE);
}

/*! Wait for the work filed on a group to run. */
u8 _fsysWait(u32 groupID, u8 waitPolicy)
{
    s32 status;

    if (!_fsysInitialized) {
        return 0;
    }
    while (1) {
        status = GSfsysGetStatus(groupID);
        if (status == GSFSYS_STATUS_DONE) {
            return 1;
        }
        if (status == GSFSYS_STATUS_IDLE) {
            if (waitPolicy == FSYS_WAIT_ACCEPT_IDLE) {
                return 1;
            }
        } else if (status <= GSFSYS_STATUS_ERROR) {
            return 0;
        }
        GSthreadSwitch();
    }
}

/*! Stream the resources of a group, handing the argument of the caller to the
 *  callback the streamed reads run. */
u8 GSfsysReadStreamingEX(unsigned long groupID, unsigned long resourceID, long argument)
{
    return _fsysReadStreamingExec(groupID, resourceID, argument);
}

/*! Stream every resource of a group. */
u8 GSfsysReadStreaming(unsigned long groupID)
{
    return _fsysReadStreamingExec(groupID, FSYS_INVALID_ID, 0);
}

/*! Start the streamed read of a group.  A group that already has work in flight
 *  is cancelled and waited out first, so the stream starts from a clean entry. */
u8 _fsysReadStreamingExec(u32 groupID, u32 resourceID, long argument)
{
    if (!_fsysInitialized) {
        return 0;
    }
    if (GSfsysGetStatus(groupID) <= GSFSYS_STATUS_DONE) {
        return _fsysExec(groupID, resourceID, FSYS_FILE_TYPE_STREAM, FALSE, NULL, NULL, argument);
    }
    GSfsysCancelWait(groupID);
    return _fsysExec(groupID, resourceID, FSYS_FILE_TYPE_STREAM, FALSE, NULL, NULL, argument);
}

/*! Read the resources of a group without a completion callback. */
u8 GSfsysRead(unsigned long groupID)
{
    return _fsysRequest(FSYS_QUEUE_READ, groupID, FSYS_INVALID_ID, FALSE, NULL, NULL, 0,
                        FSYS_QUEUE_ROOT_MIDDLE);
}


/*! Report the task state of every open file on the debug log. */
void _fsysPrintWorkStatus(void)
{
    char* modeName[3] = { "READ", "PREREAD", "STREAMING" };
    FsysFile* work;
    FsysResHeader* header;
    char* name;
    u32 i;
    u32 j;

    for (i = 0; i < _fsysWorkMax; i++) {
        work = &_fsysWork[i];
        switch (work->fileState) {
        case FSYS_TASK_HEADERSIZE_READ:
            OSReport("[%d]HEADERSIZE_READ", i);
            break;
        case FSYS_TASK_HEADERSIZE_READ_WAIT:
            OSReport("[%d]HEADERSIZE_READ_WAIT", i);
            break;
        case FSYS_TASK_START:
            OSReport("[%d]START", i);
            break;
        case FSYS_TASK_READ:
        case FSYS_TASK_PREREAD:
        case FSYS_TASK_STREAMING:
            name = modeName[work->fileMode >> 1];
            if (work->header == NULL) {
                OSReport("[%d]%s:---", i, name);
                break;
            }
            for (j = 0; j < work->header->resCount; j++) {
                header = _fsysGetResHeader(work, j);
                switch (header->taskStatus) {
                case FSYS_RES_TASK_ERROR_READDATAEXEC:
                    OSReport("[%d]%s:[%d]ERROR_READDATAEXEC", i, name, j);
                    break;
                case FSYS_RES_TASK_ERROR_EXPANDFILE:
                    OSReport("[%d]%s:[%d]ERROR_EXPANDFILE", i, name, j);
                    break;
                case FSYS_RES_TASK_ERROR_STREAMING:
                    OSReport("[%d]%s:[%d]ERROR_STREAMING", i, name, j);
                    break;
                case FSYS_RES_TASK_STREAMING_COMPLETE:
                    OSReport("[%d]%s:[%d]STREAMING_COMPLETE", i, name, j);
                    break;
                case FSYS_RES_TASK_READY:
                    OSReport("[%d]%s:[%d]READY", i, name, j);
                    break;
                case FSYS_RES_TASK_NONE:
                    OSReport("[%d]%s:[%d]NONE", i, name, j);
                    break;
                default:
                    OSReport("[%d]%s:[%d]default", i, name, j);
                    break;
                }
            }
            break;
        case FSYS_TASK_SEEK:
            OSReport("[%d]SEEK", i);
            break;
        case FSYS_TASK_READ_COMPLETE:
            OSReport("[%d]READ_COMPLETE", i);
            break;
        case FSYS_TASK_ERROR:
            OSReport("[%d]ERROR", i);
            break;
        case FSYS_TASK_ERROR_READ:
            OSReport("[%d]ERROR_READ", i);
            break;
        case FSYS_TASK_ERROR_PREREAD:
            OSReport("[%d]ERROR_PREREAD", i);
            break;
        case FSYS_TASK_ERROR_SEEK:
            OSReport("[%d]ERROR_SEEK", i);
            break;
        case FSYS_TASK_ERROR_FILEOPEN:
            OSReport("[%d]ERROR_FILEOPEN", i);
            break;
        case FSYS_TASK_ERROR_FILECLOSE:
            OSReport("[%d]ERROR_FILECLOSE", i);
            break;
        case FSYS_TASK_COMPLETE:
            OSReport("[%d]COMPLETE", i);
            break;
        case FSYS_TASK_ERROR_WAIT:
            OSReport("[%d]ERROR_WAIT", i);
            break;
        case FSYS_TASK_COMPLETE_WAIT:
            OSReport("[%d]COMPLETE_WAIT", i);
            break;
        case FSYS_TASK_READY:
            OSReport("[%d]READY", i);
            break;
        case FSYS_TASK_READY_WAIT:
            OSReport("[%d]READY_WAIT", i);
            break;
        case FSYS_TASK_NONE:
            OSReport("[%d]NONE", i);
            break;
        default:
            OSReport("[%d]default", i);
            break;
        }
    }
}

/*! File a request with the queue engine.  A pre-read or a seek replaces the
 *  request of the same group that has not been started yet. */
u8 _fsysRequest(FsysQueueOperation operation, u32 groupID, u32 resourceID, u8 keepCache,
                GSfsysReadCallback callback, void* context, long argument, s32 queueRoot)
{
    FsysQueManage* queue;

    if (!_fsysInitialized) {
        return 0;
    }
    if (operation < 0 || queueRoot >= FSYS_QUEUE_OPERATION_MAX) {
        return 0;
    }
    if (queueRoot < 0 || queueRoot >= FSYS_QUEUE_ROOT_MAX) {
        return 0;
    }
    queue = _fsysGetQueManage(groupID, resourceID);
    if (queue != NULL && !queue->started &&
        (operation == FSYS_QUEUE_PREREAD || operation == FSYS_QUEUE_SEEK)) {
        _fsysDelQueManage(queue);
    }
    queue = _fsysGetNewQueManage(operation, groupID, resourceID, keepCache, callback, context,
                                 argument);
    if (queue == NULL) {
        return 0;
    }
    if (_fsysAddQueManage(queue, queueRoot) == 1) {
        _fsysQueExec();
    }
    return 1;
}

/*! Run the queued requests: finish the one in flight, then start the queued
 *  ones root by root until one of them has to wait. */
void _fsysQueExec(void)
{
    FsysQueManage* queue;
    FsysQueManage* next;
    s32 i;

    if (_fsysQueManageExec != NULL) {
        if (!_fsysQueExecSub(_fsysQueManageExec)) {
            return;
        }
        _fsysQueManageExec = NULL;
    }
    for (i = 0; i < FSYS_QUEUE_ROOT_MAX; i++) {
        for (queue = _fsysQueManageRoot[i]; queue != NULL; queue = next) {
            next = queue->next;
            if (!_fsysQueExecSub(queue)) {
                _fsysQueManageExec = queue;
                return;
            }
        }
    }
}

/*! Start a queued request, or check on one already started.  Returns 1 once
 *  the request is done with and has left the queue. */
u8 _fsysQueExecSub(FsysQueManage* queue)
{
    if (!queue->started) {
        queue->started = TRUE;
        switch (queue->operation) {
        case FSYS_QUEUE_CANCEL:
            GSfsysCancel(queue->groupID);
            return 0;
        default:
            _fsysDelQueManage(queue);
            return 1;
        case FSYS_QUEUE_READ:
        case FSYS_QUEUE_PREREAD:
        case FSYS_QUEUE_SEEK:
        case FSYS_QUEUE_STREAM:
            _fsysExec(queue->groupID, queue->resourceID, queue->operation,
                      queue->keepCache, queue->callback, queue->context, queue->argument);
            return 0;
        }
    }
    if (GSfsysGetStatus(queue->groupID) <= GSFSYS_STATUS_DONE) {
        _fsysDelQueManage(queue);
        return 1;
    }
    return 0;
}

/*! Take a request off its queue and free its entry. */
void _fsysDelQueManage(FsysQueManage* queue)
{
    s32 i;

    if (queue->prev != NULL) {
        queue->prev->next = queue->next;
    }
    if (queue->next != NULL) {
        queue->next->prev = queue->prev;
    }
    for (i = 0; i < FSYS_QUEUE_ROOT_MAX; i++) {
        if (queue == _fsysQueManageRoot[i]) {
            _fsysQueManageRoot[i] = queue->next;
            break;
        }
    }
    queue->groupID = 0;
}

/*! Put a request at the end of a queue.  Returns 1 when the queue was empty. */
u8 _fsysAddQueManage(FsysQueManage* queue, s32 queueRoot)
{
    FsysQueManage* last;
    u8 wasEmpty;

    if (_fsysQueManageRoot[queueRoot] == NULL) {
        _fsysQueManageRoot[queueRoot] = queue;
        wasEmpty = 1;
    } else {
        for (last = _fsysQueManageRoot[queueRoot]; last->next != NULL; last = last->next) {
        }
        last->next = queue;
        wasEmpty = 0;
        queue->prev = last;
    }
    return wasEmpty;
}

/*! Queued request of a group. */
FsysQueManage* _fsysGetQueManage(u32 groupID, u32 resourceID)
{
    FsysQueManage* queue;
    s32 i;

    for (i = 0; i < FSYS_QUEUE_ROOT_MAX; i++) {
        for (queue = _fsysQueManageRoot[i]; queue != NULL; queue = queue->next) {
            if (queue->groupID == groupID) {
                if (resourceID != FSYS_INVALID_ID && queue->resourceID == resourceID) {
                    return queue;
                }
                return queue;
            }
        }
    }
    return NULL;
}

/*! Fill a free queue entry with a request. */
FsysQueManage* _fsysGetNewQueManage(FsysQueueOperation operation, u32 groupID, u32 resourceID,
                                    u8 keepCache, GSfsysReadCallback callback, void* context,
                                    long argument)
{
    FsysQueManage* queue = NULL;
    u32 i;

    for (i = 0; i < _fsysQueManageMax; i++) {
        if (_fsysQueManage[i].groupID == 0) {
            queue = &_fsysQueManage[i];
            queue->prev = NULL;
            queue->next = NULL;
            queue->operation = operation;
            queue->groupID = groupID;
            queue->resourceID = resourceID;
            queue->callback = callback;
            queue->context = context;
            queue->argument = argument;
            queue->keepCache = keepCache;
            queue->started = FALSE;
            break;
        }
    }
    return queue;
}

/*! Hand a request to the file system: set up the work entry of the group and
 *  open its file. */
u8 _fsysExec(const u32 groupID, u32 resourceID, FsysFileMode fileMode, u8 keepCache,
             GSfsysReadCallback callback, void* context, long argument)
{
    FsysFile* work;
    BOOL enabled = OSDisableInterrupts();

    _fsysFreeStatus(groupID);
    work = _fsysGetWork(groupID, FALSE);
    if (work == NULL) {
        work = _fsysGetNewWork();
        if (work == NULL) {
            OSRestoreInterrupts(enabled);
            FSYS_ASSERT(work != NULL);
            return 0;
        }
        work->header = NULL;
        work->cacheUniqueGroupID = _fsysIncCacheUniqueGroupID();
    }
    work->groupId = groupID;
    work->resourceId = resourceID;
    work->dvdHandle = NULL;
    work->fileMode = fileMode;
    work->fileState = FSYS_TASK_READY;
    work->pendingState = FSYS_TASK_NO_REQUEST;
    work->selectedIndex = 0;
    work->expandIndex = 0;
    work->cancelRequest = FALSE;
    work->keepCache = keepCache;
    work->doneCallback = callback;
    work->doneContext = context;
    work->doneArgument = argument;
    work->groupEntry = _fsysGetGROUP(groupID);
    _fsysOpenFile(work);
    OSRestoreInterrupts(enabled);
    return 1;
}

/*! Forget the result of the last work of a group. */
void _fsysFreeStatus(const u32 groupID)
{
    FsysFile* work;

    _fsysOffTOCFlag(groupID, FSYS_GROUP_COMPLETE);
    work = _fsysGetWork(groupID, FALSE);
    if (work != NULL) {
        work->fileState = FSYS_TASK_READY_WAIT;
    }
}

/*! Where the work filed on a group stands. */
long GSfsysGetStatus(const unsigned long groupID)
{
    FsysGroup* group;
    FsysFile* work;

    if (!_fsysInitialized) {
        return GSFSYS_STATUS_ERROR;
    }
    group = _fsysGetGROUP(groupID);
    if (group == NULL) {
        return GSFSYS_STATUS_IDLE;
    }
    if (group->statusFlags & FSYS_GROUP_COMPLETE) {
        return GSFSYS_STATUS_DONE;
    }
    work = _fsysGetWork(groupID, FALSE);
    if (work == NULL) {
        return GSFSYS_STATUS_IDLE;
    }
    switch (work->fileState) {
    case FSYS_TASK_COMPLETE_WAIT:
        return GSFSYS_STATUS_DONE;
    case FSYS_TASK_READY_WAIT:
        return GSFSYS_STATUS_IDLE;
    case FSYS_TASK_ERROR_WAIT:
        return GSFSYS_STATUS_ERROR;
    default:
        return GSFSYS_STATUS_BUSY;
    }
}

/*! Bring the file system up: the block pool, the ARAM cache, the work tables,
 *  the catalog and the two daemons that run the work. */
u8 GSfsysInit2(u32 blockPoolSize, u32 cacheHeapSize, u32 cacheCount)
{
    u32 i;

    if (_fsysInitialized == 1) {
        return 0;
    }
    _fsysQueManageRoot[0] = NULL;
    _fsysWorkIndex = 0;
    _fsysBGWorkIndex = 0;
    _fsysQueManageRoot[1] = NULL;
    _fsysQueManageRoot[2] = NULL;
    _fsysQueManageExec = NULL;
    if (!_fsysInitBlock(blockPoolSize)) {
        return 0;
    }
    if (!_fsysInitCache(cacheHeapSize, cacheCount)) {
        return 0;
    }
    _fsysWorkMax = FSYS_WORK_MAX;
    _fsysBGWorkMax = FSYS_BGWORK_MAX;
    _fsysQueManageMax = FSYS_QUEMANAGE_MAX;
    _fsysWork = _fsysDoMalloc(FSYS_WORK_MAX * sizeof(FsysFile));
    if (_fsysWork == NULL) {
        return 0;
    }
    _fsysBGWork = _fsysDoMalloc(_fsysBGWorkMax * sizeof(FsysBGWork));
    if (_fsysBGWork == NULL) {
        return 0;
    }
    _fsysQueManage = _fsysDoMalloc(_fsysQueManageMax * sizeof(FsysQueManage));
    if (_fsysQueManage == NULL) {
        return 0;
    }
    for (i = 0; i < _fsysWorkMax; i++) {
        _fsysWork[i].fileState = FSYS_TASK_NONE;
        _fsysWork[i].pendingState = FSYS_TASK_NO_REQUEST;
        _fsysWork[i].header = NULL;
        _fsysWork[i].present = 0;
    }
    for (i = 0; i < _fsysBGWorkMax; i++) {
        _fsysBGWork[i].tag.allocated = 0;
    }
    for (i = 0; i < _fsysQueManageMax; i++) {
        _fsysQueManage[i].groupID = 0;
    }
    if (!_fsysInitTOC()) {
        return 0;
    }
    _fsysDaemonForegroundHDL = GSgappCreate(1, 20, 0, GSfsysDaemonForeground);
    GSgappSetName(_fsysDaemonForegroundHDL, "GSfsysDaemonForeground");
    _fsysDaemonBackgroundHDL = GSgappCreate(1, 19, 0, GSfsysDaemonBackground);
    GSgappSetName(_fsysDaemonBackgroundHDL, "GSfsysDaemonBackground");
    _fsysInitialized = 1;
    return 1;
}

/*! Background daemon: give each expander task its destination, then move the
 *  data of the resource into it, expanding it when it is compressed. */
void GSfsysDaemonBackground(unsigned long appID, unsigned long userData)
{
    FsysBGWork* task;
    FsysDataType* dataType;
    void* output;

    for (task = (FsysBGWork*)_fsysBGWorkRoot; task != NULL; task = (FsysBGWork*)task->tag.next) {
        if (!task->tag.extra.background.started) {
            task->tag.extra.background.started = TRUE;
            dataType = _fsysGetDataType(task->header->dataType);
            if (dataType->preFunc != NULL) {
                output = dataType->preFunc(task->file->groupId, task->header->resourceId,
                                           task->header->dvdLength);
            } else {
                output = _fsysGetResource((task->header->dvdLength + 31) & ~31,
                                          task->file->groupId, task->header->resourceId);
            }
            task->header->outputAddress = output;
        }
        if (task->header->outputAddress == NULL) {
            _fsysBackgroundTaskNormalType(task, 0);
        } else if (task->tag.extra.background.compressed == TRUE) {
            _fsysBackgroundTaskCompressType(task);
        } else {
            _fsysBackgroundTaskNormalType(task, 1);
        }
    }
}

/*! Move the plain data of a resource out of its staging blocks; without a
 *  destination the blocks are only drained. */
void _fsysBackgroundTaskNormalType(FsysBGWork* task, u8 copy)
{
    FsysBlock* block;
    void* output;
    u32 length;

    if (task->tag.extra.background.finished == TRUE) {
        return;
    }
    do {
        if (_fsysBGTaskCancel(task) == 1) {
            return;
        }
        block = task->header->spareBlockList;
        if (block == NULL) {
            return;
        }
        if (copy == 1) {
            output = task->header->outputAddress + task->inputOffset;
            length = _fsysGetTransLength(task->header->dataSize, task->inputOffset);
            memcpy(output, block->data, length);
        }
        _fsysFreeBlock(&task->header->spareBlockList, 1);
        task->inputOffset += _fsysBlockByteSize;
    } while (task->inputOffset < task->header->dataSize);
    DCFlushRange(task->header->outputAddress, task->header->dataSize);
    task->tag.extra.background.finished = TRUE;
}

/*! Expand the LZSS data of a resource out of its staging blocks.  The
 *  expander stops at the end of each block and picks up where it left off
 *  when the next block arrives. */
void _fsysBackgroundTaskCompressType(FsysBGWork* task)
{
    FsysBlock* block;
    u32 match;
    u32 position;
    const u32 flagSentinel = 1 << CHAR_BIT;
    const u32 flagReloadMask = UCHAR_MAX << CHAR_BIT;
    u32 flags;
    u32 codeCount;
    u32 inputOffset;
    u32 outputOffset;
    u8* dest;
    u8* window;
    u32 packedSize;
    u32 blockSize;
    FsysLzState state;
    u32 c;
    s32 lastMatchIndex;
    u32 blockOffset;
    s32 j;
    u8* data;

    if (task->tag.extra.background.finished == TRUE) {
        return;
    }
    if (_fsysBGTaskCancel(task) == 1) {
        return;
    }
    block = task->header->spareBlockList;
    if (block == NULL) {
        return;
    }
    if (task->window == NULL) {
        task->window = _fsysAlloc(FSYS_LZ_WINDOW_SIZE + FSYS_LZ_MATCH_MAX_INDEX);
        if (task->window == NULL) {
            return;
        }
        memset(task->window, 0, FSYS_LZ_WINDOW_START);
        memcpy(&task->compressionHeader, block->data, sizeof(task->compressionHeader));
        task->windowPosition = FSYS_LZ_WINDOW_START;
        task->windowFlags = 0;
        task->compressionHeader.packedDataSize =
            task->compressionHeader.packedSize - sizeof(task->compressionHeader);
        task->state = FSYS_LZ_STATE_FLAGS;
        blockOffset = sizeof(task->compressionHeader);
    } else {
        blockOffset = 0;
    }
    codeCount = task->codeCount;
    flags = task->windowFlags;
    position = task->windowPosition;
    match = task->windowMatch;
    inputOffset = task->inputOffset;
    outputOffset = task->outputOffset;
    dest = task->header->outputAddress;
    packedSize = task->compressionHeader.packedDataSize;
    blockSize = _fsysBlockByteSize;
    window = task->window;
    state = task->state;

    while (1) {
        data = block->data;
        switch (state) {
        default:
        case FSYS_LZ_STATE_FLAGS:
            while (1) {
                flags >>= 1;
                if (!(flags & flagSentinel)) {
        case FSYS_LZ_STATE_FLAG_BYTE:
                    inputOffset++;
                    c = data[blockOffset++];
                    if (inputOffset > packedSize) {
                        break;
                    }
                    if (blockOffset > blockSize) {
                        state = FSYS_LZ_STATE_FLAG_BYTE;
                        inputOffset--;
                        break;
                    }
                    flags = c | flagReloadMask;
                }
                if (flags & 1) {
        case FSYS_LZ_STATE_LITERAL:
                    inputOffset++;
                    c = data[blockOffset++];
                    if (inputOffset > packedSize) {
                        break;
                    }
                    if (blockOffset > blockSize) {
                        state = FSYS_LZ_STATE_LITERAL;
                        inputOffset--;
                        break;
                    }
                    dest[outputOffset++] = c;
                    window[position++] = c;
                    position &= FSYS_LZ_WINDOW_SIZE - 1;
                } else {
        case FSYS_LZ_STATE_MATCH_LOW:
                    inputOffset++;
                    match = data[blockOffset++];
                    if (inputOffset > packedSize) {
                        break;
                    }
                    if (blockOffset > blockSize) {
                        state = FSYS_LZ_STATE_MATCH_LOW;
                        inputOffset--;
                        break;
                    }
        case FSYS_LZ_STATE_MATCH_HIGH:
                    inputOffset++;
                    c = data[blockOffset++];
                    if (inputOffset > packedSize) {
                        break;
                    }
                    if (blockOffset > blockSize) {
                        state = FSYS_LZ_STATE_MATCH_HIGH;
                        inputOffset--;
                        break;
                    }
                    match |= (c & FSYS_LZ_MATCH_OFFSET_HIGH_MASK) << FSYS_LZ_MATCH_OFFSET_SHIFT;
                    lastMatchIndex = (c & FSYS_LZ_MATCH_LENGTH_MASK) + FSYS_LZ_MATCH_LAST_INDEX_BASE;
                    for (j = 0; j <= lastMatchIndex; j++) {
                        c = window[(match + j) & (FSYS_LZ_WINDOW_SIZE - 1)];
                        dest[outputOffset++] = c;
                        window[position++] = c;
                        position &= FSYS_LZ_WINDOW_SIZE - 1;
                    }
                }
                codeCount++;
            }
        }
        _fsysFreeBlock(&task->header->spareBlockList, 1);
        if (inputOffset > packedSize) {
            DCFlushRange(task->header->outputAddress, task->compressionHeader.unpackedSize);
            task->tag.extra.background.finished = TRUE;
            return;
        }
        if (_fsysBGTaskCancel(task) == 1) {
            return;
        }
        block = task->header->spareBlockList;
        if (block == NULL) {
            break;
        }
        blockOffset = 0;
    }
    task->codeCount = codeCount;
    task->windowFlags = flags;
    task->windowMatch = match;
    task->windowPosition = position;
    task->inputOffset = inputOffset;
    task->outputOffset = outputOffset;
    task->state = state;
}

/*! Fill a buffer and flush it out to memory. */
void _fsysMemSet(void* buffer, int value, u32 size)
{
    if (buffer != NULL) {
        memset(buffer, value, size);
        DCFlushRange(buffer, size);
    }
}

/*! Drop the staging blocks of a task whose file was cancelled.  Returns 1 when
 *  the task was cancelled. */
u8 _fsysBGTaskCancel(FsysBGWork* task)
{
    if (task->file->cancelRequest == TRUE) {
        _fsysFreeBlockAll(&task->header->blockList);
        _fsysFreeBlockAll(&task->header->spareBlockList);
        task->tag.extra.background.finished = TRUE;
        return 1;
    }
    return 0;
}

/*! Foreground daemon: hand the expanded resources to their data types in
 *  table order, then run the task of every open file and the request queue. */
void GSfsysDaemonForeground(unsigned long appID, unsigned long userData)
{
    FsysBGWork* task;
    FsysBGWork* next;
    FsysResHeader* header;
    FsysResHeader* prevHeader;
    FsysFile* file;
    FsysDataType* dataType;
    u32 index;
    u32 i;

    for (task = (FsysBGWork*)_fsysBGWorkRoot; task != NULL; task = next) {
        next = (FsysBGWork*)task->tag.next;
        if (task->tag.extra.background.finished == TRUE) {
            header = task->header;
            file = task->file;
            index = _fsysID2Index(file, header->resourceId);
            if (index != 0) {
                prevHeader = _fsysGetResHeader(file, index - 1);
            } else {
                prevHeader = NULL;
            }
            if (_fsysID2Index(file, file->resourceId) != FSYS_INVALID_ID || prevHeader == NULL ||
                (prevHeader->status & FSYS_RES_STATUS_EXPANDED)) {
                dataType = _fsysGetDataType(header->dataType);
                if (!file->cancelRequest && dataType->postFunc != NULL) {
                    if (header->status & FSYS_RES_STATUS_COMPRESSED) {
                        dataType->postFunc(file->groupId, header->resourceId, header->dvdLength);
                    } else {
                        dataType->postFunc(file->groupId, header->resourceId, header->dataSize);
                    }
                }
                if (task->window != NULL) {
                    _fsysFree(task->window);
                    task->window = NULL;
                }
                _fsysDelBGWork(task);
                header->status |= FSYS_RES_STATUS_EXPANDED;
                _fsysSetLockCacheFlag(file->groupId, _fsysID2Index(file, header->resourceId), 0);
            } else if (prevHeader != NULL && !(prevHeader->status & FSYS_RES_STATUS_EXPANDED)) {
                OSReport("<1>-----fsysBGwork:Wait Prev ResFinish Index=%d:%d\n", file->groupId,
                         _fsysID2Index(file, header->resourceId));
            } else {
                OSReport("<2>-----fsysBGwork:Wait Prev ResFinish Index=%d:%d\n", file->groupId,
                         _fsysID2Index(file, header->resourceId));
            }
        }
    }
    for (i = 0; i < _fsysWorkMax; i++) {
        _fsysForegroundTask(&_fsysWork[i]);
    }
    _fsysQueExec();
}

/*! Run one step of the task of an open file. */
void _fsysForegroundTask(FsysFile* work)
{
    BOOL enabled;

    enabled = OSDisableInterrupts();
    if (work->pendingState != FSYS_TASK_NO_REQUEST) {
        work->fileState = work->pendingState;
        work->pendingState = FSYS_TASK_NO_REQUEST;
    }
    OSRestoreInterrupts(enabled);

    switch (work->fileState) {
    case FSYS_TASK_HEADERSIZE_READ:
        if (_headerTop == NULL) {
            _headerTop = &headerTop;
            _fsysWorkSetTaskStatus(work, FSYS_TASK_HEADERSIZE_READ_WAIT);
            if (!GSdvdReadAsync(work->dvdHandle, _headerTop, sizeof(FsysDiscHeader), 0,
                                _fsysHeaderSizeReadDvdCallback)) {
                _headerTop = NULL;
                _fsysWorkSetTaskStatus(work, FSYS_TASK_HEADERSIZE_READ);
            }
        }
        break;
    case FSYS_TASK_START:
        switch (work->fileMode) {
        case FSYS_FILE_TYPE_NORMAL:
            _fsysWorkSetTaskStatus(work, FSYS_TASK_READ);
            _fsysReadRequest(work);
            break;
        case FSYS_FILE_TYPE_STREAM:
            _fsysWorkSetTaskStatus(work, FSYS_TASK_STREAMING);
            _fsysReadRequest(work);
            break;
        case FSYS_FILE_TYPE_PREREAD:
            _fsysWorkSetTaskStatus(work, FSYS_TASK_PREREAD);
            _fsysReadRequest(work);
            break;
        case FSYS_FILE_TYPE_SEEK:
            _fsysWorkSetTaskStatus(work, FSYS_TASK_SEEK);
            _fsysSeekRequest(work);
            break;
        default:
            _fsysWorkSetTaskStatus(work, FSYS_TASK_ERROR);
            break;
        }
        break;
    case FSYS_TASK_READ:
    case FSYS_TASK_PREREAD:
    case FSYS_TASK_STREAMING:
        _fsysCheckExpandCompleteAll(work);
        break;
    case FSYS_TASK_READ_COMPLETE:
        switch (work->fileMode) {
        case FSYS_FILE_TYPE_NORMAL:
            if (!_fsysCheckExpandCompleteAll(work)) {
                break;
            }
        case FSYS_FILE_TYPE_PREREAD:
        case FSYS_FILE_TYPE_STREAM:
            _fsysWorkSetTaskStatus(work, FSYS_TASK_COMPLETE);
            break;
        default:
            _fsysWorkSetTaskStatus(work, FSYS_TASK_ERROR);
            break;
        }
        break;
    case FSYS_TASK_ERROR:
    case FSYS_TASK_ERROR_READ:
    case FSYS_TASK_ERROR_PREREAD:
    case FSYS_TASK_ERROR_SEEK:
        OSReport("_fsysForegroundTask:ERROR...:%d\n", work->groupId);
        if (!_fsysCloseFile(work, TRUE)) {
            _fsysWorkSetTaskStatus(work, FSYS_TASK_ERROR_FILECLOSE);
            break;
        }
    case FSYS_TASK_ERROR_FILEOPEN:
        OSReport("_fsysForegroundTask:ERROR_FILEOPEN:%d\n", work->groupId);
        _fsysOpenFile(work);
        break;
    case FSYS_TASK_ERROR_FILECLOSE:
        OSReport("_fsysForegroundTask:ERROR_FILECLOSE:%d\n", work->groupId);
        _fsysWorkSetTaskStatus(work, FSYS_TASK_ERROR_WAIT);
        break;
    case FSYS_TASK_COMPLETE:
        if (!_fsysCloseFile(work, FALSE)) {
            _fsysWorkSetTaskStatus(work, FSYS_TASK_ERROR_FILECLOSE);
            break;
        }
        switch (work->fileMode) {
        case FSYS_FILE_TYPE_SEEK:
        case FSYS_FILE_TYPE_STREAM:
            break;
        default:
            _fsysOnTOCFlag(work->groupId, FSYS_GROUP_COMPLETE);
            break;
        }
        _fsysWorkSetTaskStatus(work, FSYS_TASK_COMPLETE_WAIT);
        break;
    case FSYS_TASK_NONE:
    case FSYS_TASK_READY_WAIT:
    case FSYS_TASK_COMPLETE_WAIT:
    case FSYS_TASK_ERROR_WAIT:
        break;
    }

    enabled = OSDisableInterrupts();
    if (work->pendingState != FSYS_TASK_NO_REQUEST) {
        work->fileState = work->pendingState;
        work->pendingState = FSYS_TASK_NO_REQUEST;
    }
    OSRestoreInterrupts(enabled);
}

/*! The three queue roots, highest priority first. */
FsysQueManage* _fsysQueManageRoot[FSYS_QUEUE_ROOT_MAX];

u32 fsys_datatype_number = 27;

FsysDataType fsys_datatype[] = {
    {800, FSYS_DATA_TYPE_NORMAL, floorReadNormalPreFunc, NULL},
    {600, FSYS_DATA_TYPE_MAP, floorReadMapPreFunc, floorReadMapPostFunc},
    {700, FSYS_DATA_TYPE_OBJ, floorReadObjPreFunc, floorReadObjPostFunc},
    {800, FSYS_DATA_TYPE_COL, floorReadColPreFunc, floorReadColPostFunc},
    {300, FSYS_DATA_TYPE_BGM, floorReadBGMPreFunc, floorReadBGMPostFunc},
    {400, FSYS_DATA_TYPE_MSG, floorReadMsgPreFunc, floorReadMsgPostFunc},
    {500, FSYS_DATA_TYPE_FONT, floorReadFontPreFunc, floorReadFontPostFunc},
    {200, FSYS_DATA_TYPE_SCRIPT, floorReadScriptPreFunc, floorReadScriptPostFunc},
    {800, FSYS_DATA_TYPE_UNUSED_8, NULL, NULL},
    {900, FSYS_DATA_TYPE_TEX, floorReadTexPreFunc, floorReadTexPostFunc},
    {800, FSYS_DATA_TYPE_PARTICLE, floorReadParticlePreFunc, floorReadParticlePostFunc},
    {800, FSYS_DATA_TYPE_UNUSED_11, NULL, NULL},
    {800, FSYS_DATA_TYPE_CAMERA, floorReadCameraPreFunc, floorReadCameraPostFunc},
    {800, FSYS_DATA_TYPE_UNUSED_13, NULL, NULL},
    {100, FSYS_DATA_TYPE_OSLINK, GSfsysOSLinkPreFunc, GSfsysOSLinkPostFunc},
    {700, FSYS_DATA_TYPE_PKX, floorReadPKXPreFunc, floorReadPKXPostFunc},
    {800, FSYS_DATA_TYPE_WZX, floorReadWZXPreFunc, floorReadWZXPostFunc},
    {950, FSYS_DATA_TYPE_GFL, floorReadGFLPreFunc, floorReadGFLPostFunc},
    {800, FSYS_DATA_TYPE_NOT_LINKED_PARTICLE, floorReadNotLinkedParticlePreFunc, floorReadNotLinkedParticlePostFunc},
    {100, FSYS_DATA_TYPE_ENCODE_REL, floorReadEncodeRelPreFunc, floorReadEncodeRelPostFunc},
    {100, FSYS_DATA_TYPE_SOUND_STREAM_HEADER, GSfsysStreamHeaderPreFunc, GSfsysStreamHeaderPostFunc},
    {200, FSYS_DATA_TYPE_SOUND_STREAM, GSfsysStreamPreFunc, NULL},
    {100, FSYS_DATA_TYPE_MOVIE_STREAM_HEADER, GSfsysStreamMovieHeaderPreFunc, GSfsysStreamMovieHeaderPostFunc},
    {200, FSYS_DATA_TYPE_MOVIE_STREAM, GSfsysStreamMoviePreFunc, NULL},
    {900, FSYS_DATA_TYPE_GSW, floorReadGSWPreFunc, floorReadGSWPostFunc},
    {700, FSYS_DATA_TYPE_ANT, floorReadAntPreFunc, floorReadAntPostFunc},
    {800, FSYS_DATA_TYPE_DECK, floorReadDeckPreFunc, floorReadDeckPostFunc},
};

void _fsysHeaderSizeReadDvdCallback(s32 result, GSdvdFile* file)
{
    FsysFile* work = _fsysInfo2Work(file);

    if (work == NULL) {
        _headerTop = NULL;
        _fsysWorkSetTaskStatus(work, FSYS_TASK_HEADERSIZE_READ);
        FSYS_ASSERT(work != NULL);
        return;
    }
    if (result < 0) {
        _headerTop = NULL;
        _fsysWorkSetTaskStatus(work, FSYS_TASK_HEADERSIZE_READ);
        FSYS_ASSERT(work != NULL);
        return;
    }
    work->groupEntry->headerSize = _headerTop->dataOffset;
    _headerTop = NULL;
    _fsysWorkSetTaskStatus(work, FSYS_TASK_START);
}

void _fsysOffTOCFlag(u32 groupID, u32 flags)
{
    FsysGroup* group = _fsysGetGROUP(groupID);

    if (group != NULL) {
        group->statusFlags &= ~flags;
    }
}

void _fsysOnTOCFlag(u32 groupID, u32 flags)
{
    FsysGroup* group = _fsysGetGROUP(groupID);

    if (group != NULL) {
        group->statusFlags |= flags;
    }
}

u8 _fsysCheckExpandCompleteAll(FsysFile* file)
{
    FsysHeader* header = _fsysGetHeader(file);
    u8 complete;
    s32 index;

    if (header == NULL) {
        return 0;
    }
    complete = 1;
    if (_fsysID2Index(file, file->resourceId) != FSYS_INVALID_ID) {
        if (file->fileMode == FSYS_FILE_TYPE_STREAM) {
            if (!_fsysCheckExpandComplete(file, _fsysID2Index(file, file->resourceId))) {
                complete = 0;
            }
            if (!_fsysCheckExpandComplete(file, _fsysID2Index(file, file->doneArgument))) {
                complete = 0;
            }
        } else {
            return _fsysCheckExpandComplete(file, _fsysID2Index(file, file->resourceId));
        }
    } else {
        for (index = 0; index < header->resCount; index++) {
            if (!_fsysCheckExpandComplete(file, index)) {
                complete = 0;
            }
        }
    }
    return complete;
}

u32 _fsysID2Index(FsysFile* file, u32 id)
{
    FsysHeader* header;
    FsysResHeader* res;
    u32 index;

    if (id == FSYS_INVALID_ID) {
        return FSYS_INVALID_ID;
    }
    header = _fsysGetHeader(file);
    if (header != NULL) {
        for (index = 0; index < header->resCount; index++) {
            res = _fsysGetResHeader(file, index);
            if (res != NULL && res->resourceId == id) {
                return index;
            }
        }
    }
    return FSYS_INVALID_ID;
}

u8 _fsysCheckExpandComplete(FsysFile* file, u32 index)
{
    FsysResHeader* header = _fsysGetResHeader(file, index);
    u8 complete;
    BOOL intr;
    s32 activeCount;

    if (header == NULL) {
        return 0;
    }

    intr = OSDisableInterrupts();
    if (header->requestedTaskStatus != FSYS_RES_TASK_NO_REQUEST) {
        header->taskStatus = header->requestedTaskStatus;
        header->requestedTaskStatus = FSYS_RES_TASK_NO_REQUEST;
    }
    OSRestoreInterrupts(intr);

    if (!(header->status & FSYS_RES_STATUS_EXPANDED)) {
        switch (header->taskStatus) {
        default:
        case FSYS_RES_TASK_NONE:
        case FSYS_RES_TASK_READY:
            break;
        case FSYS_RES_TASK_READ_DATA:
            _fsysReadDataExec(file, header);
            break;
        case FSYS_RES_TASK_EXPAND_DATA:
            if (_fsysExpandFileExec(file, header) == 1) {
                _fsysReadDataExec(file, header);
            }
            break;
        case FSYS_RES_TASK_READ_CACHE_GATED:
            if (file->cancelRequest == TRUE) {
                _fsysWorkSetTaskStatus(file, FSYS_TASK_READ_COMPLETE);
                _fsysResHeaderSetTaskStatus(header, FSYS_RES_TASK_READY);
                break;
            }
            activeCount = _fsysGetActiveTask(FSYS_FILE_TYPE_NORMAL) +
                          _fsysGetActiveTask(FSYS_FILE_TYPE_PREREAD);
            if (activeCount == 0) {
                if (header->readRemain <= _fsysStreamGetNormalCacheSize()) {
                    _fsysReadDataExec(file, header);
                }
            } else if (header->readRemain <= _fsysStreamGetMinimumCacheSize()) {
                _fsysReadDataExec(file, header);
            }
            break;
        case FSYS_RES_TASK_STREAMING_COMPLETE:
            if (file->cancelRequest == TRUE) {
                _fsysWorkSetTaskStatus(file, FSYS_TASK_READ_COMPLETE);
                _fsysResHeaderSetTaskStatus(header, FSYS_RES_TASK_READY);
            }
            break;
        }
        complete = 0;
    } else {
        complete = 1;
    }

    intr = OSDisableInterrupts();
    if (header->requestedTaskStatus != FSYS_RES_TASK_NO_REQUEST) {
        header->taskStatus = header->requestedTaskStatus;
        header->requestedTaskStatus = FSYS_RES_TASK_NO_REQUEST;
    }
    OSRestoreInterrupts(intr);
    return complete;
}

s32 _fsysGetActiveTask(FsysFileMode fileMode)
{
    s32 count = 0;
    u32 i;

    for (i = 0; i < _fsysWorkMax; i++) {
        FsysFile* work = &_fsysWork[i];

        switch (work->fileState) {
        case FSYS_TASK_NONE:
        case FSYS_TASK_READY_WAIT:
        case FSYS_TASK_COMPLETE_WAIT:
        case FSYS_TASK_ERROR_WAIT:
            break;
        default:
            if (fileMode == work->fileMode) {
                count++;
            }
            break;
        }
    }
    return count;
}

u8 _fsysCloseFile(FsysFile* work, u8 suppressCallback)
{
    BOOL enabled;
    GSdvdFile* dvdFile;

    if (!suppressCallback && work->doneCallback != NULL &&
        work->fileMode != FSYS_FILE_TYPE_STREAM) {
        work->doneCallback(work->fileMode, work->doneContext, work->doneArgument);
    }

    enabled = OSDisableInterrupts();
    _fsysSetLockCacheFlagGroup(work->groupId, FALSE);
    _fsysStreamFreeCacheAll(work);
    OSRestoreInterrupts(enabled);

    dvdFile = work->dvdHandle;
    work->dvdHandle = NULL;
    return GSdvdClose(dvdFile);
}

u8 _fsysOpenFile(FsysFile* work)
{
    char filename[FSYS_PATH_MAX];

    _fsysGetFilename(work, filename);
    work->dvdHandle = GSdvdOpen(filename);
    if (work->dvdHandle == NULL) {
        _fsysWorkSetTaskStatus(work, FSYS_TASK_ERROR_FILEOPEN);
        return 0;
    }

    if (work->groupEntry->headerSize == 0) {
        _fsysWorkSetTaskStatus(work, FSYS_TASK_HEADERSIZE_READ);
    } else {
        _fsysWorkSetTaskStatus(work, FSYS_TASK_START);
    }
    return 1;
}

u8 _fsysGetFilename(FsysFile* work, char* filename)
{
    FsysGroup* group = _fsysGetGROUP(work->groupId);

    if (group == NULL) {
        return 0;
    }
    sprintf(filename, "%s.fsys", group->path.text);
    return 1;
}

void _fsysResHeaderSetTaskStatus(FsysResHeader* header, FsysResTask status)
{
    BOOL enabled = OSDisableInterrupts();

    header->requestedTaskStatus = status;
    OSRestoreInterrupts(enabled);
}

void _fsysWorkSetTaskStatus(FsysFile* work, FsysFileTask status)
{
    BOOL enabled = OSDisableInterrupts();

    work->pendingState = status;
    OSRestoreInterrupts(enabled);
}

FsysGroup* _fsysGetGROUP(u32 groupID)
{
    FsysGroup* group = (FsysGroup*)((u8*)_fsysTOC + _fsysTOC->groupTableOffset);
    u32 groupCount = _fsysTOC->groupCount;
    u32 i;

    for (i = 0; i < groupCount; i++, group++) {
        if (group->groupId == groupID) {
            return group;
        }
    }
    return NULL;
}

void _fsysDelBGWork(FsysBGWork* work)
{
    _fsysDelTAG(&work->tag, &_fsysBGWorkRoot);
}

void _fsysAddBGWork(FsysBGWork* work)
{
    _fsysAddTAG(&work->tag, &_fsysBGWorkRoot);
}

FsysBGWork* _fsysGetNewBGWork(void)
{
    FsysBGWork* work = NULL;
    FsysBGWork* slot;
    u32 index;
    BOOL enabled;
    u32 magicIndex;

    enabled = OSDisableInterrupts();
    index = _fsysBGWorkIndex;
    while (work == NULL) {
        slot = &_fsysBGWork[index];
        if (!slot->tag.allocated) {
            slot->tag.prev = NULL;
            slot->tag.next = NULL;
            slot->tag.allocated = TRUE;
            slot->tag.extra.background.finished = FALSE;
            slot->tag.extra.background.compressed = FALSE;
            slot->tag.extra.background.started = FALSE;
            slot->file = NULL;
            slot->header = NULL;
            for (magicIndex = 0; magicIndex < sizeof(slot->compressionHeader.magic); magicIndex++) {
                slot->compressionHeader.magic[magicIndex] = 0;
            }
            slot->compressionHeader.unpackedSize = 0;
            slot->compressionHeader.packedSize = 0;
            slot->compressionHeader.packedDataSize = 0;
            slot->window = NULL;
            slot->windowMatch = 0;
            slot->windowPosition = 0;
            slot->windowFlags = 0;
            slot->codeCount = 0;
            slot->inputOffset = 0;
            slot->outputOffset = 0;
            slot->state = FSYS_LZ_STATE_FLAGS;
            work = slot;
        }
        if (++index >= _fsysBGWorkMax) {
            index = 0;
        }
        if (index == _fsysBGWorkIndex) {
            break;
        }
    }
    _fsysBGWorkIndex = index;
    OSRestoreInterrupts(enabled);
    return work;
}

void _fsysDelTAG(FsysTag* tag, FsysTag** head)
{
    BOOL enabled = OSDisableInterrupts();

    if (tag->prev != NULL) {
        tag->prev->next = tag->next;
    }
    if (tag->next != NULL) {
        tag->next->prev = tag->prev;
    }
    if (tag == *head) {
        *head = tag->next;
    }
    tag->allocated = FALSE;
    tag->prev = NULL;
    tag->next = NULL;
    OSRestoreInterrupts(enabled);
}

void _fsysAddTAG(FsysTag* tag, FsysTag** head)
{
    FsysTag* last;
    BOOL enabled = OSDisableInterrupts();

    if (*head == NULL) {
        *head = tag;
    } else {
        last = *head;
        while (last->next != NULL) {
            last = last->next;
        }
        last->next = tag;
        tag->prev = last;
    }
    OSRestoreInterrupts(enabled);
}

FsysFile* _fsysGetNewWork(void)
{
    FsysFile* work;

    /* Leave completed results available if another slot can be reused. */
    work = _fsysGetNewWork_Sub(TRUE);
    if (work != NULL) {
        return work;
    }
    work = _fsysGetNewWork_Sub(FALSE);
    if (work != NULL) {
        return work;
    }
    return NULL;
}

FsysFile* _fsysGetNewWork_Sub(BOOL skipCompleted)
{
    FsysFile* work = NULL;
    FsysFile* slot;
    u32 index = _fsysWorkIndex;

    while (work == NULL) {
        slot = &_fsysWork[index];
        switch (slot->fileState) {
        case FSYS_TASK_COMPLETE_WAIT:
            if (skipCompleted == TRUE) {
                break;
            }
            /* fall through */
        case FSYS_TASK_NONE:
        case FSYS_TASK_READY_WAIT:
        case FSYS_TASK_ERROR_WAIT:
            work = slot;
            if (slot->header != NULL) {
                _fsysMemFreeHeader(slot);
            }
            break;
        }
        if (++index >= _fsysWorkMax) {
            index = 0;
        }
        if (index == _fsysWorkIndex) {
            break;
        }
    }
    _fsysWorkIndex = index;
    return work;
}

FsysFile* _fsysGetWork(u32 groupID, u8 skipFinished)
{
    u32 i;

    for (i = 0; i < _fsysWorkMax; i++) {
        if (skipFinished == TRUE) {
            switch (_fsysWork[i].fileState) {
            case FSYS_TASK_NONE:
            case FSYS_TASK_COMPLETE_WAIT:
            case FSYS_TASK_ERROR_WAIT:
                continue;
            }
        } else if (_fsysWork[i].fileState == FSYS_TASK_NONE) {
            continue;
        }
        if (_fsysWork[i].groupId == groupID) {
            return &_fsysWork[i];
        }
    }
    return NULL;
}

FsysFile* _fsysInfo2Work(GSdvdFile* dvdFile)
{
    FsysFile* work;
    FsysHeader* header;
    FsysResHeader* resource;
    u32 workIndex;
    s32 resourceIndex;

    for (workIndex = 0; workIndex < _fsysWorkMax; workIndex++) {
        work = &_fsysWork[workIndex];
        switch (work->fileState) {
        case FSYS_TASK_NONE:
        case FSYS_TASK_READY_WAIT:
        case FSYS_TASK_COMPLETE_WAIT:
        case FSYS_TASK_ERROR_WAIT:
            continue;
        }
        if (work->dvdHandle == dvdFile) {
            return work;
        }
        header = _fsysGetHeader(work);
        if (header != NULL && (header->flags & FSYS_HEADER_DEBUG_OVERRIDE)) {
            for (resourceIndex = 0; resourceIndex < header->resCount; resourceIndex++) {
                resource = _fsysGetResHeader(work, resourceIndex);
                if (resource != NULL && resource->dvdHandle == dvdFile) {
                    return work;
                }
            }
        }
    }
    return NULL;
}

u8 _fsysInitTOC(void)
{
    u32 length;
    GSdvdFile* file;
    FsysGroup* group;
    u32 index;

    file = GSdvdOpen("gsfsys.toc");
    if (file == NULL) {
        return 0;
    }
    length = OSRoundUp32B(GSdvdGetLength(file));
    _fsysTOC = _fsysDoMalloc(length);
    if (_fsysTOC == NULL) {
        return 0;
    }
    if (GSdvdRead(file, _fsysTOC, length, 0) < 0) {
        GSdvdClose(file);
        return 0;
    }
    GSdvdClose(file);

    group = (FsysGroup*)((u8*)_fsysTOC + _fsysTOC->groupTableOffset);
    for (index = 0; index < _fsysTOC->groupCount; index++) {
        group->path.text = (char*)(group->path.offset + (u32)_fsysTOC);
        group->statusFlags = 0;
        group++;
    }
    return 1;
}

void* _fsysDoMalloc(u32 size)
{
    return GSmemAllocAlign(size, DOLPHIN_ALIGNMENT);
}
