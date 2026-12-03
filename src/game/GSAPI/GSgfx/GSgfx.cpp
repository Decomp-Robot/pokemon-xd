#include <GSgfx.h>
#include <GSgfxInit.h>
#include <GSgfxVideo.h>
#include <GSlog.h>
#include <GSmathInit.h>
#include <GSscratch.h>
#include <hsd/initialize.h>
#include <string.h>

void _gfxScratchNotify(GSscratchNotify notify, void* ptr, u8);

static const u8 GSGFX_SCRATCH_BLOCK_COUNT = 12;
static const u8 GSGFX_PERFBAR_FRAME_COUNT = 4;

GSgfxState _gfxMemoryState;
GSgfxState *gsgfxState;

void GSgfxRelocToScratch(void)
{
    GSgfxState* scratch =
        static_cast<GSgfxState*>(GSscratchAlloc(GSGFX_SCRATCH_BLOCK_COUNT, _gfxScratchNotify));
    memcpy(scratch, gsgfxState, sizeof(GSgfxState));
    gsgfxState = scratch;
}

void GSgfxShutdown(void)
{
    GSgfxVideoShutdown();
    GSgfxGPUShutdown();
}

void GSgfxInit(_GSgfxInitParms* parms)
{
    gsgfxState = &_gfxMemoryState;
    memset(&_gfxMemoryState, 0, sizeof(GSgfxState));

    GSgfx_GCFirstInit();
    GSgfx_GCInitState();
    GSgfxVideoInit(parms->video.xfbCount, parms->video.efbHeight, parms->video.mode);
    GSgfxGPUInit();
    GSgfxVideoSecondInit();

    if (parms->enableErrorTrap == 1) {
        GSgfxHaltInit();
    }

    GSmathInit();
    GSgfxRenderInit();
    GSgfxVFInit();
    GSgfxLayerInit();
    GSgfxTokenInit();
    GSgfxPerfbarInit(GSGFX_PERFBAR_FRAME_COUNT);
    GSgfxBackFBInit();
    GSgfxResetInit();
    HSD_Init();

    new GSgfxLayer(GSGFX_LAYER_DEFAULT, "main", parms->pass0FifoSize, parms->pass1FifoSize,
                   parms->matrixStackCapacity, GS_GFX_LAYER_NORMAL);

    GSgfxRenderSetupFirstFrame();
    GSlogWrite("GSgfx: Init OK, state located at %08Xh (size=%d)\n",
               (u32)gsgfxState, sizeof(GSgfxState));
}

void _gfxScratchNotify(GSscratchNotify notify, void* ptr, u8)
{
    switch (notify) {
    case GS_SCRATCH_INVALID:
        memcpy(&_gfxMemoryState, ptr, sizeof(GSgfxState));
        gsgfxState = &_gfxMemoryState;
        break;
    case GS_SCRATCH_VALID:
        memcpy(ptr, &_gfxMemoryState, sizeof(GSgfxState));
        gsgfxState = static_cast<GSgfxState*>(ptr);
        break;
    default:
        break;
    }
}
