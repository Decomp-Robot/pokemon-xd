#ifndef FSYS_H
#define FSYS_H

#include <dolphin/ar.h>
#include <dolphin/os.h>
#include <GSAPI/GSfsys/GSfsys.h>
#include <GSdvd.h>

#define FSYS_PATH_MAX 128

/*
 * fsys.h
 *
 * The streaming half of the GS file system: the pool of ARAM staging blocks,
 * the per-file cache descriptors and the ARQ transfers that move data between
 * main memory and ARAM.
 */

/*! One ARAM staging block.  A file owns a doubly linked list of them, the
 *  owner holding the head. */
typedef struct FsysBlock FsysBlock;
typedef struct FsysFile FsysFile;
typedef struct FsysResHeader FsysResHeader;
typedef struct FsysCacheManage FsysCacheManage;
typedef struct FsysArq FsysArq;
typedef struct FsysHeader FsysHeader;
typedef struct FsysGroup FsysGroup;
typedef struct FsysTOC FsysTOC;
typedef struct FsysDiscHeader FsysDiscHeader;
typedef struct FsysBGWork FsysBGWork;
typedef struct FsysTag FsysTag;

/*! Link and slot prefix shared by every record on the module's intrusive
 *  lists.  The flags after the allocation byte are read by the record type. */
struct FsysTag {
    FsysTag* prev;
    FsysTag* next;
    u8 allocated;
    union {
        struct {
            u8 inUse;
            u8 lockFlag;
            u8 pad;
        } cache;
        struct {
            u8 finished;
            u8 compressed;
            u8 started;
        } background;
        u8 pad[3];
    } extra;
};

struct FsysBlock {
    FsysBlock* prev;
    FsysBlock* next;
    void* data;
    u32 offset;
};

struct FsysFile;
struct FsysResHeader;

/*! Runs when one of the transfers of the module completes, with the ARQ
 *  request that finished. */
typedef void (*FsysArqCallback)(ARQRequest* request);

/*! Runs when a read completes, with the mode of the file that was read and
 *  the context and argument the caller handed to the read. */
typedef GSfsysReadCallback FsysStreamCallback;

/*! Cache descriptor of one file. */
struct FsysCacheManage {
    FsysTag tag;
    u32 aramAddress;
    u32 size;
    u32 priority;
    u32 creationID;
    u32 groupId;    /* group the cache belongs to */
    u32 cacheIndex; /* resource of that group the cache holds */
};

/*! One in-flight ARQ transfer. */
struct FsysArq {
    FsysTag tag;
    ARQRequest request;
    FsysArqCallback callback;
    FsysFile* file;
    FsysResHeader* header;
    FsysStreamCallback userCallback;
    void* context; /* handed back to userCallback when the read completes */
    long argument;
    void* buffer;
    u32 length;
};

/*! How the file is read.  Streaming files go through the ARAM cache with
 *  high ARQ priority and own their caches at teardown; other files may still
 *  read through cached data.  A pre-read fills the cache ahead of use and
 *  releases it unless the caller asks to keep it. */
typedef enum FsysFileMode {
    FSYS_FILE_TYPE_NORMAL = 1,
    FSYS_FILE_TYPE_PREREAD,
    FSYS_FILE_TYPE_SEEK,
    FSYS_FILE_TYPE_STREAM
} FsysFileMode;

/*! Task states of an open file. */
typedef enum FsysFileTask {
    FSYS_TASK_NONE,
    FSYS_TASK_READY_WAIT,
    FSYS_TASK_READY,
    FSYS_TASK_HEADERSIZE_READ,
    FSYS_TASK_HEADERSIZE_READ_WAIT,
    FSYS_TASK_START,
    FSYS_TASK_READ,
    FSYS_TASK_PREREAD,
    FSYS_TASK_SEEK,
    FSYS_TASK_STREAMING,
    FSYS_TASK_READ_COMPLETE,
    FSYS_TASK_COMPLETE,
    FSYS_TASK_COMPLETE_WAIT,
    FSYS_TASK_ERROR = -1000,
    FSYS_TASK_ERROR_WAIT,
    FSYS_TASK_ERROR_FILEOPEN,
    FSYS_TASK_ERROR_FILECLOSE,
    FSYS_TASK_ERROR_READ,
    FSYS_TASK_ERROR_PREREAD,
    FSYS_TASK_ERROR_SEEK,
    FSYS_TASK_NO_REQUEST = 0xFFFF
} FsysFileTask;

/* The group and cache index identify this file's reads in the ARAM cache. */
struct FsysFile {
    u32 groupId;
    u32 cacheIndex; /* index the reads of the file look their cache up with */
    u32 resourceId; /* resource being opened or read */
    GSdvdFile* dvdHandle; /* disc file while the file is open */
    FsysFileMode fileMode; /* FSYS_FILE_TYPE_STREAM streams through the ARAM cache,
                              FSYS_FILE_TYPE_NORMAL takes the plain handling */
    FsysFileTask fileState; /* task state the scheduler runs */
    FsysFileTask pendingState; /* staged state copied into fileState */
    FsysGroup* groupEntry;
    FsysHeader* header; /* resource table */
    u32 selectedIndex; /* table index the current request was filed with */
    u32 expandIndex; /* table index the expander has reached */
    u8 cancelRequest; /* set while the task runs to ask for it to be cancelled */
    u8 keepCache; /* request to retain the cache entry */
    u8 present; /* nonzero once the header callback has run */
    u8 pad2F;
    GSfsysReadCallback doneCallback; /* run before closing a non-stream file, unless suppressed */
    void* doneContext;
    long doneArgument; /* second resource ID for streams; callback argument otherwise */
    u32 cacheUniqueGroupID; /* unique group ID the cache allocator keys the file's cache with */
};

/*! The fixed header of an open file; resource offsets are header-relative.
 *  The header spans 96 bytes in memory. */
struct FsysHeader {
    u32 magic;
    u32 pad04;
    u32 pad08;
    u32 resCount; /* number of resource entries */
    u32 flags;
    u8 pad14[44];
    u32 tableOffset; /* header-relative offset of the u32 offset table */
    u8 pad44[28];
};
#define FSYS_HEADER_KEEP_CACHE 0x40000000

/*! Set in an archive header whose resources may be taken from files under
 *  debug/ on the disc instead of out of the archive. */
#define FSYS_HEADER_DEBUG_OVERRIDE 1

/*! Resource type words an archive header records for a resource and the
 *  selector the type-hook table is looked up with. */
typedef enum FsysDataTypeID {
    FSYS_DATA_TYPE_NORMAL,
    FSYS_DATA_TYPE_MAP,
    FSYS_DATA_TYPE_OBJ,
    FSYS_DATA_TYPE_COL,
    FSYS_DATA_TYPE_BGM,
    FSYS_DATA_TYPE_MSG,
    FSYS_DATA_TYPE_FONT,
    FSYS_DATA_TYPE_SCRIPT,
    FSYS_DATA_TYPE_UNUSED_8,
    FSYS_DATA_TYPE_TEX,
    FSYS_DATA_TYPE_PARTICLE,
    FSYS_DATA_TYPE_UNUSED_11,
    FSYS_DATA_TYPE_CAMERA,
    FSYS_DATA_TYPE_UNUSED_13,
    FSYS_DATA_TYPE_OSLINK,
    FSYS_DATA_TYPE_PKX,
    FSYS_DATA_TYPE_WZX,
    FSYS_DATA_TYPE_GFL,
    FSYS_DATA_TYPE_NOT_LINKED_PARTICLE,
    FSYS_DATA_TYPE_ENCODE_REL,
    FSYS_DATA_TYPE_SOUND_STREAM_HEADER,
    FSYS_DATA_TYPE_SOUND_STREAM,
    FSYS_DATA_TYPE_MOVIE_STREAM_HEADER,
    FSYS_DATA_TYPE_MOVIE_STREAM,
    FSYS_DATA_TYPE_GSW,
    FSYS_DATA_TYPE_ANT,
    FSYS_DATA_TYPE_DECK
} FsysDataTypeID;

typedef enum FsysResTask {
    FSYS_RES_TASK_ERROR_READDATAEXEC = -3,
    FSYS_RES_TASK_ERROR_EXPANDFILE,
    FSYS_RES_TASK_ERROR_STREAMING,
    FSYS_RES_TASK_NONE,
    FSYS_RES_TASK_READY,
    FSYS_RES_TASK_STREAMING_COMPLETE,
    FSYS_RES_TASK_READ_DATA,
    FSYS_RES_TASK_EXPAND_DATA,
    FSYS_RES_TASK_READ_CACHE_GATED,
    FSYS_RES_TASK_NO_REQUEST = 0xFFFF
} FsysResTask;

/*! One resource of an open file. */
struct FsysResHeader {
    u32 resourceId;
    u32 dataOffset; /* offset of resource data in the archive */
    u32 dvdLength;
    u32 status;
    u32 pad10;
    u32 dataSize;
    u8* outputAddress;
    u32 entryOffset; /* header-relative offset of the entry */
    u32 dataType;
    u32 pad24;
    u32 blockOffset; /* byte offset the block reader has reached */
    u32 cacheAddress; /* ARAM address key of the cache this resource uses */
    FsysBlock* blockList; /* staging blocks the readers keep */
    FsysBlock* spareBlockList; /* staging blocks queued behind the list above */
    GSdvdFile* dvdHandle;
    FsysResTask taskStatus; /* task the file system is carrying out for the resource */
    FsysResTask requestedTaskStatus;
    u32 readRemain;
    u32 blockByteOffset; /* byte offset advanced by each cache block */
    u32 readBlockFlags;
    u32 loopStart;
    u32 loopEnd;
};

struct FsysGroup {
    u32 groupId;
    union {
        u32 offset; /* relative to the start of the catalog */
        char* text;
    } path;
    u32 headerSize;
    u32 statusFlags;
};

/* The archive prefix used for the header size probe. */
struct FsysDiscHeader {
    u32 magic;
    u32 version;
    u32 groupId;
    u32 resCount;
    u32 flags;
    u32 unknown;
    u32 tableInfoOffset;
    u32 dataOffset;
};

struct FsysTOC {
    u32 magic;
    u32 version;
    u32 groupCount;
    u32 unknown;
    u32 groupTableOffset;
};

typedef enum FsysLzState {
    FSYS_LZ_STATE_FLAGS,
    FSYS_LZ_STATE_FLAG_BYTE,
    FSYS_LZ_STATE_LITERAL,
    FSYS_LZ_STATE_MATCH_LOW,
    FSYS_LZ_STATE_MATCH_HIGH
} FsysLzState;

typedef struct FsysLzHeader {
    char magic[4];
    u32 unpackedSize;
    u32 packedSize;
    u32 packedDataSize; /* filled in after reading the header */
} FsysLzHeader;

/*! An expand task queued for the file system daemons. */
struct FsysBGWork {
    FsysTag tag;
    FsysFile* file;
    FsysResHeader* header;
    FsysLzHeader compressionHeader;
    u8* window; /* LZ77 window of the expander */
    u32 windowMatch; /* window index the current match reads from */
    u32 windowPosition; /* window index the expander writes at */
    u32 windowFlags; /* bits of compressed and plain bytes of the last codes */
    u32 codeCount;
    u32 inputOffset;
    u32 outputOffset;
    FsysLzState state;
};

/* Leave the current function when a required condition is false. */
#define FSYS_RETURN_IF_FALSE(condition) \
    do {                                \
        if (!(condition)) {             \
            return;                     \
        }                               \
    } while (0)
/* Report an invalid file-system state before abandoning the operation. */
#define FSYS_ASSERT(condition)       \
    do {                             \
        if (!(condition)) {          \
            ASSERT(condition);       \
            return;                  \
        }                            \
    } while (0)

/*! Set when data is read out of the cache into main memory. */
#define FSYS_RES_STATUS_CACHED 0x8000000

/*! Resource status: the resource is stored compressed on the disc. */
#define FSYS_RES_STATUS_COMPRESSED 0x80000000

/*! Group status flag: the group request has completed. */
#define FSYS_GROUP_COMPLETE 1

/*! Set in a resource header when the chunk was read to its very end. */
#define FSYS_RES_STATUS_END 0x800000

/*! Set in a resource header once its data is in place; the expand pass takes
 *  it as expanded and stops polling the resource. */
#define FSYS_RES_STATUS_EXPANDED 0x8

/*! Set in a resource header while the data-type hook of the resource has run. */
#define FSYS_RES_STATUS_PREPARED 0x80000

/*! Set in a streaming read once the resource has been recognised as a stream
 *  header; its data is expanded into the streaming cache of the group. */
#define FSYS_RES_STATUS_STREAM_HEADER 0x40000

/*! Set in a resource header while the resource sits in the ARAM cache of its
 *  group. */
#define FSYS_RES_STATUS_IN_CACHE 0x20000

/*! Set in a resource header once the cache address of the resource is
 *  settled. */
#define FSYS_RES_STATUS_CACHE_ADDRESS 0x10000

/*! Set in a resource header when the resource does not loop.  Stream reads
 *  that reach the loop end with this bit set stop instead of wrapping. */
#define FSYS_RES_STATUS_NO_LOOP 0x800

/*! ARAM the file system keeps for itself. */
#define FSYS_CACHE_RESERVE 0xA00000

/* ARAM range the cache heap spans: start and end passed to the external heap
 * creator, leaving a heap of FSYS_CACHE_RESERVE bytes. */
#define FSYS_ARAM_HEAP_START 0x600000
#define FSYS_ARAM_HEAP_END 0x1000000

/*! Entries of the registration table the cache heap is created with. */
#define FSYS_HEAP_TABLE_ENTRIES 0x200

/*! Transfers the file system can have in flight at once. */
#define FSYS_MAX_ARQ 8

/*! Cache descriptors a file system gets when it asks for none. */
#define FSYS_DEFAULT_CACHE_COUNT 0x200

/*! Staging memory the block pool takes when its caller asks for none. */
#define FSYS_DEFAULT_BLOCK_POOL_SIZE 0x80000

/*! The invalid resource id, the one GSfsysGetInvalidID() hands back: filing a
 *  read with it makes the queue engine read every resource of the group. */
#define FSYS_INVALID_ID 0xFFFF

/*! Id that stands for the streaming descriptor of a file.  It is not listed in
 *  the resource table, so the reads that use it take the descriptor from the
 *  fixed index below instead of looking the id up. */
#define FSYS_STREAM_ID 0

/*! Index the streaming descriptor of a file sits at. */
#define FSYS_STREAM_RES_INDEX 1

/*! ARQ chunks a plain stream read wants in ARAM. */
#define FSYS_STREAM_NORMAL_CHUNKS 4

/*! ARQ chunks a streamed file wants in ARAM. */
#define FSYS_STREAM_CACHE_CHUNKS 8

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Module state.  The fsys module keeps its state in one .sbss block that the
 * units below read and write through these externs.
 */

extern u8* _fsysBlock;             /* base of the staging memory */
extern FsysBlock* _fsysBlockManage;       /* the staging block descriptors */
extern u32 _fsysBlockIndex;             /* round-robin cursor over them */
extern u32 _fsysBlockSize;              /* number of staging blocks */
extern u32 _fsysBlockBufferSize;           /* staging memory the pool asked for */
extern u32 _fsysBlockByteSize;            /* bytes per block (the ARQ chunk size) */

extern FsysCacheManage* _fsysCACHEManage; /* the cache descriptor array */
extern FsysTag* _fsysCACHEManageRoot;  /* head of the live cache descriptors */
extern FsysArq* _fsysARQTrans;           /* the transfer array */
extern FsysTag* _fsysARQTransRoot;            /* head of the live transfers */
extern u32 _fsysAmemTopAddr;           /* start of the ARAM range the cache heap spans */
extern s32 _fsysAmemHeap;               /* index of the heap the caches are allocated from */
extern u32 _fsysARQTransIndex;               /* round-robin cursor over the transfers */
extern u32 _fsysARQTransSize;                /* number of transfers */
extern u32 _fsysCACHEFreeBytes;      /* bytes handed out of the cache heap */
extern u32 _fsysCACHEuniqueID;       /* unique id stamped on new caches */
extern u32 _fsysCACHEuniqueGroupID;      /* next cache unique group ID */
extern u32 _fsysCACHEManageIndex;             /* round-robin cursor over the caches */
extern u32 _fsysCACHEManageSize;              /* number of cache descriptors */
extern u32 _fsysCACHESize;           /* size of the cache heap */

extern u8 _fsysAmemCell[0x2800]; /* ARAM cell table the external cache heap
    is created with: FSYS_HEAP_TABLE_ENTRIES GSmemCell entries */

extern FsysTOC* _fsysTOC; /* the loaded gsfsys.toc catalog image */
extern FsysDiscHeader* _headerTop; /* disc header the pending header-size read is staged into */

/* fsysStream */
u32 _fsysStreamGetReadBlockFlag(u32 offset);
u8 _fsysStreamGetData(FsysFile* file, u32 id, void* buffer, u32 size, u32 offset,
                       FsysStreamCallback userCallback, void* context, long argument);
void _fsysStreamGetDataCallback(ARQRequest* request);
void _fsysStreamFreeCacheAll(FsysFile* file);
u32 _fsysStreamGetMinimumCacheSize(void);
u32 _fsysStreamGetNormalCacheSize(void);
u32 _fsysStreamGetCacheSize(void);

/* fsysBlock */
void _fsysMoveBlock(FsysBlock** from, FsysBlock** to);
void _fsysAddBlock(FsysBlock** list, FsysBlock* block);
void _fsysFreeBlockAll(FsysBlock** list);
u8 _fsysFreeBlock(FsysBlock** list, u8 freeHead);
FsysBlock* _fsysAllocBlock(void);
u8 _fsysInitBlock(u32 size);

/* fsysCache */
void _fsysWriteCache(FsysFile* file, FsysResHeader* header, void* buffer, u32 offset, u32 size,
                     u32 offsetAdjust, FsysArqCallback callback);
u8 _fsysReadCacheEX(FsysFile* file, FsysResHeader* header, void* buffer, u32 size, u32 offset,
                    FsysArqCallback callback, FsysStreamCallback userCallback, void* context, long argument);
u8 _fsysReadCache(FsysFile* file, FsysResHeader* header, void* buffer, u32 size, u32 offset,
                  FsysArqCallback callback);
u8 _fsysReadCacheExec(FsysFile* file, FsysResHeader* header, void* buffer, u32 size, u32 offset,
                      FsysArqCallback callback, FsysStreamCallback userCallback, void* context, long argument);
void _fsysARQCallbackWrite(ARQRequest* request);
void _fsysARQCallbackRead(ARQRequest* request);
u8 _fsysCheckCache(u32 groupId, u32 cacheIndex);
u32 _fsysIncCacheUniqueGroupID(void);
u8 _fsysInitCache(u32 heapSize, u32 cacheCount);
u32 _fsysGetFreeCacheHeapSize(void);
void _fsysFreeCacheFromHeap(void* block, u32 bytes);
void* _fsysAllocCacheFromHeap(u32 size);
u8 _fsysInitCacheHeap(u32 size);
void _fsysSetLockCacheFlagGroup(u32 groupId, u8 lockFlag);
void _fsysSetLockCacheFlag(u32 groupId, u32 cacheIndex, u8 lockFlag);
FsysCacheManage* _fsysGetFreshCacheManage(u32 groupId, u8 preferTail);
FsysCacheManage* _fsysGetCacheManageGroup(u32 groupID);
FsysCacheManage* _fsysGetCacheManageAddr(u32 cacheAddress);
FsysCacheManage* _fsysGetNewCacheManage(u32 groupID, u32 cacheIndex, u8 inUse,
                                       u8 lockFlag, u32 priority);
void _fsysAddCacheManage(FsysCacheManage* cache);
void _fsysDelCacheManage(FsysCacheManage* cache);
void _fsysHeaderSizeReadDvdCallback(s32 result, GSdvdFile* file);
void _fsysOffTOCFlag(u32 groupID, u32 flags);
void _fsysOnTOCFlag(u32 groupID, u32 flags);
u8 _fsysCheckExpandCompleteAll(FsysFile* file);
u8 _fsysCheckExpandComplete(FsysFile* file, u32 index);
u8 _fsysInitTOC(void);

/* Resource data-type hooks used by the TOC table and filesystem task engine. */
typedef void* (*FsysDataTypeFunc)(unsigned long groupID, unsigned long resourceID,
                                  unsigned long size);
typedef struct FsysDataType {
    u32 priority;
    u32 typeID;
    FsysDataTypeFunc preFunc;
    FsysDataTypeFunc postFunc;
} FsysDataType;

void* floorReadNormalPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadMapPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadMapPostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadObjPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadObjPostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadColPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadColPostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadBGMPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadBGMPostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadMsgPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadMsgPostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadFontPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadFontPostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadScriptPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadScriptPostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadTexPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadTexPostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadParticlePreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadParticlePostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadCameraPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadCameraPostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadPKXPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadPKXPostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadWZXPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadWZXPostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadGFLPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadGFLPostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadNotLinkedParticlePreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadNotLinkedParticlePostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadEncodeRelPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadEncodeRelPostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadGSWPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadGSWPostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadAntPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadAntPostFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadDeckPreFunc(u32 groupID, u32 resourceID, u32 size);
void* floorReadDeckPostFunc(u32 groupID, u32 resourceID, u32 size);
void* GSfsysOSLinkPreFunc(unsigned long groupID, unsigned long resourceID,
                          unsigned long size);
void* GSfsysStreamHeaderPreFunc(unsigned long groupID, unsigned long resourceID,
                                unsigned long size);
void* GSfsysStreamHeaderPostFunc(unsigned long groupID, unsigned long resourceID,
                                 unsigned long size);
void* GSfsysStreamMovieHeaderPreFunc(unsigned long groupID, unsigned long resourceID,
                                     unsigned long size);
void* GSfsysStreamMovieHeaderPostFunc(unsigned long groupID, unsigned long resourceID,
                                      unsigned long size);
void* GSfsysStreamPreFunc(unsigned long groupID, unsigned long resourceID,
                          unsigned long size);
void* GSfsysStreamMoviePreFunc(unsigned long groupID, unsigned long resourceID,
                               unsigned long size);

extern FsysDataType fsys_datatype[];
extern u32 fsys_datatype_number;

/* Cross-module request/read helpers. */
void _fsysSeekRequest(FsysFile* work);
void _fsysReadRequest(FsysFile* work);
u32 _fsysGetTransLength(u32 total, u32 offset);
FsysDataType* _fsysGetDataType(u32 type);
void* _fsysGetResource(u32 size, u32 groupID, u32 resourceID);
u8 _fsysFree(void* memory);
void* _fsysAlloc(u32 size);

/* File work and archive lookup. */
FsysGroup* _fsysGetGROUP(u32 groupID);
FsysFile* _fsysInfo2Work(GSdvdFile* file);
void _fsysWorkSetTaskStatus(FsysFile* work, FsysFileTask status);
void _fsysResHeaderSetTaskStatus(FsysResHeader* header, FsysResTask status);
s32 _fsysGetActiveTask(FsysFileMode fileMode);
FsysFile* _fsysGetNewWork(void);
FsysFile* _fsysGetNewWork_Sub(BOOL skipCompleted);
FsysFile* _fsysGetWork(u32 groupID, u8 skipFinished);
u8 _fsysOpenFile(FsysFile* work);
u8 _fsysCloseFile(FsysFile* work, u8 suppressCallback);
u8 _fsysGetFilename(FsysFile* work, char* filename);
void _fsysMemFreeHeader(FsysFile* file);
FsysBGWork* _fsysGetNewBGWork(void);
void _fsysAddBGWork(FsysBGWork* work);
void _fsysDelBGWork(FsysBGWork* work);
void _fsysAddTAG(FsysTag* tag, FsysTag** head);
void _fsysDelTAG(FsysTag* tag, FsysTag** head);

u8 _fsysReadDataExec(FsysFile* file, FsysResHeader* header);
u8 _fsysExpandFileExec(FsysFile* file, FsysResHeader* header);

/* fsysAlloc */
u8 _fsysMemFreeCacheGroup(u32 groupID);
void* _fsysMemAllocCache(FsysFile* file, u32 cacheIndex, u32 size, u32 priority);
u8 _fsysFreeFreshCacheGroup(u32 groupID);
u8 _fsysFreeFreshCache(u32 groupID, u32 size);
u8 _fsysFreeCacheAddr(u32 cacheAddress);
u8 _fsysFreeCache(FsysCacheManage* cache);
void* _fsysAllocCache(FsysFile* file, u32 cacheIndex, u32 size, u32 priority);
u8 _fsysMemAllocHeader(FsysFile* file);
u8 GSfsysCreateLocalHeap(void);
/* Remaining file-system routines, including additional fsysCache functions. */
FsysResHeader* _fsysGetResHeader(FsysFile* file, u32 index);
FsysHeader* _fsysGetHeader(FsysFile* file);
u32 _fsysID2Index(FsysFile* file, u32 id);
void _fsysMemSet(void* buffer, int value, u32 size);
FsysCacheManage* _fsysGetCacheManage(u32 groupId, u32 cacheIndex);
FsysArq* _fsysGetNewArq(void);
void _fsysAddArq(FsysArq* arq);
FsysArq* _fsysArq2ArqTrans(ARQRequest* request);
void* _fsysDoMalloc(u32 size);
void _fsysMemFreeCache(u32 cacheAddress);
void _fsysDelARQTrans(FsysArq* trans);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif
