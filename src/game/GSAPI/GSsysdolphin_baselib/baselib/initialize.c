#include <stdarg.h>
#include <dolphin/os.h>
#include <hsd/aobj.h>
#include <hsd/assert.h>
#include <hsd/displayfunc.h>
#include <hsd/fobj.h>
#include <hsd/id.h>
#include <hsd/initialize.h>
#include <hsd/list.h>
#include <hsd/memory.h>
#include <hsd/mtx.h>
#include <hsd/objalloc.h>
#include <hsd/robj.h>
#include <hsd/shadow.h>
#include <hsd/state.h>
#include <hsd/tev.h>
#include <hsdRandom.h>

typedef struct {
    HSD_ObjAllocData *(*get_alloc_data)(void);
    const char *name;
} HSD_ObjAllocName;

static void ForgetMemory(void)
{
    void (*const funcs[])(void) = {
        _HSD_AObjForgetMemory,
        _HSD_DispForgetMemory,
        _HSD_IDForgetMemory,
        _HSD_ObjAllocForgetMemory,
        _HSD_RandForgetMemory,
        _HSD_RObjForgetMemory,
        NULL,
    };
    s32 i;

    for (i = 0; funcs[i] != NULL; i++) {
        funcs[i]();
    }
}

static HSD_ObjAllocData *GetObjAllocData(s32 index, const char **name)
{
    const HSD_ObjAllocName names[] = {
        { HSD_AObjGetAllocData, "aobj" },
        { HSD_FObjGetAllocData, "fobj" },
        { HSD_IDGetAllocData, "id" },
        { HSD_SListGetAllocData, "slist" },
        { HSD_DListGetAllocData, "dlist" },
        { HSD_VecGetAllocData, "vec" },
        { HSD_MtxGetAllocData, "mtx" },
        { HSD_RObjGetAllocData, "robj" },
        { HSD_RvalueObjGetAllocData, "rval" },
        { HSD_ShadowGetAllocData, "shadow" },
        { HSD_RenderGetAllocData, "render" },
        { HSD_ChanGetAllocData, "chan" },
        { HSD_TevRegGetAllocData, "tevreg" },
        { NULL, NULL },
    };

    if (names[index].get_alloc_data == NULL) {
        *name = NULL;
        return NULL;
    }
    *name = names[index].name;
    return names[index].get_alloc_data();
}

static OSHeapHandle hsd_heap = -1;

static void *hsd_heap_arena_lo = NULL;
static void *hsd_heap_arena_hi = NULL;
static void *hsd_heap_next_arena_lo = NULL;
static void *hsd_heap_next_arena_hi = NULL;
static s32 init_done = FALSE;
static s32 iparam_heap_size = 0;
static s32 iparam_memory_callbacks = FALSE;

static struct {
    u32 total;
    u32 system;
    u32 xfb;
    u32 gxfifo;
    u32 heap;
} memReport;

s32 HSD_SetInitParameter(HSD_InitParameter type, ...)
{
    va_list marker;
    s32 result = FALSE;

    if (init_done) {
        static s32 shown;

        if (!shown) {
            OSReport("init parameter should be set before invoking HSD_Init().\n");
            shown = TRUE;
        }
        return FALSE;
    }
    va_start(marker, type);
    switch (type) {
    case HSD_INIT_HEAP_SIZE:
        {
            u32 size;

            size = va_arg(marker, u32);

            if (size < OSGetPhysicalMemSize()) {
                iparam_heap_size = size;
                result = TRUE;
            }
        }
        break;
    case HSD_INIT_HEAP_ARENA:
        {
            void *lo;
            void *hi;

            lo = va_arg(marker, void *);
            hi = va_arg(marker, void *);
            hsd_heap_next_arena_lo = lo;
            hsd_heap_next_arena_hi = hi;
            result = TRUE;
        }
        break;
    case HSD_INIT_MEMORY_CALLBACKS:
        {
            HSD_MemCallbacks callbacks;

            callbacks.alloc = va_arg(marker, HSD_MemAllocFunc);
            callbacks.free = va_arg(marker, HSD_MemFreeFunc);
            callbacks.clear = va_arg(marker, HSD_MemClearFunc);
            callbacks.get_remain = va_arg(marker, HSD_MemGetRemainFunc);
            callbacks.check_own = va_arg(marker, HSD_MemCheckOwnFunc);
            if (va_arg(marker, u32) != 0) {
                OSReport("ERROR in HSD_SetInitParameter():\n");
                OSReport("  HSD_INIT_MEMORY_CALLBACKS was given invalid arguments.\n");
            } else {
                _HSD_MemSetCallbacks(&callbacks, sizeof(callbacks));
                iparam_memory_callbacks = TRUE;
                result = TRUE;
            }
        }
        break;
    }
    va_end(marker);
    return result;
}

static inline OSHeapHandle GetDefaultHeap(void)
{
    HSD_ASSERTLINE(255, !iparam_memory_callbacks);
    return hsd_heap;
}

static void HSD_ObjDumpStat(void)
{
    const char *section_name = "objalloc.h";
    const char *alloc_name;
    HSD_ObjAllocData *data;
    u32 allocated = 0;
    u32 freed = 0;
    u32 peak = 0;
    u32 remain;
    s32 i;

    for (i = 0; (data = GetObjAllocData(i, &alloc_name)) != NULL; i++) {
        OSReport("objalloc: %s\tusing %d\tfreed %d\tpeak %d\n", alloc_name,
                 data->allocated_count, data->freed_count, data->peak_count);
        allocated += data->allocated_count;
        freed += data->freed_count;
        peak += data->peak_count;
    }
    OSReport("objalloc: %s\tusing %d\tfreed %d\tpeak %d\n", section_name,
             allocated, freed, peak);

    remain = OSCheckHeap(hsd_heap);
    OSReport("objalloc: %s\tusing %d\tfreed %d\tpeak %d\n",
             "sysdolphin_base_library", memReport.heap - remain, remain,
             memReport.heap);
}

s32 _HSD_MemCheckOwnDefaultCB(void *ptr)
{
    return hsd_heap_arena_lo <= ptr && ptr < hsd_heap_arena_hi;
}

void _HSD_MemClearDefaultCB(void)
{
    OSDestroyHeap(hsd_heap);
    if (hsd_heap_next_arena_lo != NULL && hsd_heap_next_arena_hi != NULL) {
        hsd_heap_arena_lo = hsd_heap_next_arena_lo;
        hsd_heap_arena_hi = hsd_heap_next_arena_hi;
        hsd_heap_next_arena_lo = NULL;
        hsd_heap_next_arena_hi = NULL;
    }
    hsd_heap = OSCreateHeap(hsd_heap_arena_lo, hsd_heap_arena_hi);
    OSSetCurrentHeap(hsd_heap);
}

s32 _HSD_MemGetRemainDefaultCB(void)
{
    return OSCheckHeap(GetDefaultHeap());
}

void _HSD_MemFreeDefaultCB(void *ptr)
{
    OSFreeToHeap(GetDefaultHeap(), ptr);
}

void *_HSD_MemAllocDefaultCB(u32 size, s32 alignment, s32 type)
{
    void *addr;

    if (size == 0) {
        return NULL;
    }
    addr = OSAllocFromHeap(GetDefaultHeap(), size);
    HSD_ASSERTLINE(206, addr);
    return addr;
}

static void HSD_InitReportMissingArgument(void)
{
    OSReport("missing argument.\n");
}

static inline void InitHeap(void)
{
    hsd_heap = OSCreateHeap(hsd_heap_arena_lo, hsd_heap_arena_hi);
    OSSetCurrentHeap(hsd_heap);
    memReport.heap = (u32) hsd_heap_arena_hi - (u32) hsd_heap_arena_lo;
    HSD_ObjSetHeap(memReport.heap, 0);
}

void HSD_OSInit(void)
{
    void *arena_lo;
    void *arena_hi;
    u32 size;
    HSD_MemCallbacks callbacks;

    arena_lo = OSGetArenaLo();
    arena_hi = OSGetArenaHi();
    memReport.total = OSGetPhysicalMemSize();
    arena_lo = OSGetArenaLo();
    arena_hi = OSGetArenaHi();
    size = memReport.total - (u32) arena_hi;
    size += (u32) arena_lo;
    size -= memReport.xfb;
    memReport.system = size - memReport.gxfifo;
    if (iparam_memory_callbacks) {
        return;
    }

    callbacks.alloc = _HSD_MemAllocDefaultCB;
    callbacks.free = _HSD_MemFreeDefaultCB;
    callbacks.get_remain = _HSD_MemGetRemainDefaultCB;
    callbacks.clear = _HSD_MemClearDefaultCB;
    callbacks.check_own = _HSD_MemCheckOwnDefaultCB;
    _HSD_MemSetCallbacks(&callbacks, sizeof(callbacks));

    if (hsd_heap_next_arena_lo != NULL && hsd_heap_next_arena_hi != NULL) {
        hsd_heap_arena_lo = hsd_heap_next_arena_lo;
        hsd_heap_arena_hi = hsd_heap_next_arena_hi;
        hsd_heap_next_arena_lo = NULL;
        hsd_heap_next_arena_hi = NULL;
        InitHeap();
    } else {
        u8 *lo;
        u8 *hi;

        lo = (u8 *) OSRoundUp32B(OSGetArenaLo());
        hi = OSGetArenaHi();

        hsd_heap_arena_lo = lo;
        if (iparam_heap_size > 0) {
            hsd_heap_arena_hi = lo + iparam_heap_size;
            if (hsd_heap_arena_hi > hi) {
                hsd_heap_arena_hi = hi;
            }
            hsd_heap_arena_hi = (u8 *) OSRoundDown32B(hsd_heap_arena_hi);
        } else {
            hsd_heap_arena_hi = (u8 *) OSRoundDown32B(hi);
        }
        InitHeap();
        OSSetArenaLo(hsd_heap_arena_hi);
    }
}

void HSD_Init(void)
{
    const u32 all_states = 0xFFFFFFFF;

    HSD_OSInit();
    HSD_StateInvalidate(all_states);
    HSD_IDSetup();
    HSD_ListInitAllocData();
    HSD_AObjInitAllocData();
    HSD_FObjInitAllocData();
    HSD_IDInitAllocData();
    HSD_VecInitAllocData();
    HSD_MtxInitAllocData();
    HSD_RObjInitAllocData();
    HSD_RenderInitAllocData();
    HSD_ShadowInitAllocData();
    init_done = TRUE;
}
