#include <GSgfx.h>
#include <GSgfxC.h>
#include <GSgfxGCWrite.h>
#include <GSgfxGCPixel.h>
#include <GSgfxPerf.h>
#include <GSlog.h>
#include <GSmem.h>
#include <GSmtx.h>
#include <GSprim.h>
#include <GStexture.h>
#include <new.h>
#include <stddef.h>
#include <string.h>
#include <dolphin/mtx.h>
#include <dolphin/gx/GXFifo.h>
#include <dolphin/gx/GXManage.h>
#include <dolphin/os/OSCache.h>
#include <libc/extras.h>
#include <libc/memory.h>

static const int GSGFX_BUILTIN_LAYER_COUNT = GSGFX_LAYER_MENU + 1;
static const int GSGFX_LAYER_ID_CAPACITY = 16;
static const u32 GSGFX_FIFO_ALIGNMENT = 32;
static const u32 GX_FLUSH_PADDING_BYTES = 32;
static const u32 PI_FIFO_WRITE_POINTER_ADDRESS = 0xCC003014;
static const int PI_FIFO_WRAP_SHIFT = 26;
#define PI_FIFO_WRITE_POINTER (*(volatile u32 *)PI_FIFO_WRITE_POINTER_ADDRESS)

static const u32 LAYER_PERF_COLOR_BASE = GSGFX_PERF_RGB(0, 0, 255);
static const u32 LAYER_PERF_COLOR_BACKGROUND_DISTORTION = GSGFX_PERF_RGB(0, 128, 0);
static const u32 LAYER_PERF_COLOR_DEFAULT = GSGFX_PERF_RGB(128, 0, 0);
static const u32 LAYER_PERF_COLOR_MAIN_DISTORTION = GSGFX_PERF_RGB(0, 128, 128);
static const u32 LAYER_PERF_COLOR_SECONDARY = GSGFX_PERF_RGB(128, 0, 128);
static const u32 LAYER_PERF_COLOR_SECONDARY_DISTORTION = GSGFX_PERF_RGB(128, 128, 0);
static const u32 LAYER_PERF_COLOR_FILTER = GSGFX_PERF_RGB(0, 128, 255);
static const u32 LAYER_PERF_COLOR_MENU = GSGFX_PERF_RGB(128, 128, 128);

u32 _layerPerfColor[GSGFX_BUILTIN_LAYER_COUNT] = {
    LAYER_PERF_COLOR_BASE,
    LAYER_PERF_COLOR_BACKGROUND_DISTORTION,
    LAYER_PERF_COLOR_DEFAULT,
    LAYER_PERF_COLOR_MAIN_DISTORTION,
    LAYER_PERF_COLOR_SECONDARY,
    LAYER_PERF_COLOR_SECONDARY_DISTORTION,
    LAYER_PERF_COLOR_FILTER,
    LAYER_PERF_COLOR_MENU,
};

u32 _layerPerfUserColor = GSGFX_PERF_RGB(255, 128, 0);

GSgfxLayer *_layerIDTable[GSGFX_LAYER_ID_CAPACITY];

_gsgfxLayerFifo *gsgfx_layer_activeFifo;
u8 gsgfx_layer_surface_active;
GSgfxLayer *_layerBottom;
static u8 _layerStatsRenderMode;

static inline void updateFifoUsedSize(_gsgfxLayerFifo *fifo)
{
    u32 used;
    if (fifo->renderStart == 0) {
        used = 0;
    } else {
        u32 wrPtr = (u32)fifo->fifo.wrPtr;
        if (wrPtr >= (u32)fifo->renderStart) {
            used = wrPtr - (u32)fifo->renderStart;
            used += fifo->wrapCount * fifo->bufferSize;
        } else {
            used = (u32)fifo->mFifoBuffer + fifo->bufferSize - (u32)fifo->renderStart;
            used += wrPtr - (u32)fifo->mFifoBuffer;
            if (fifo->wrapCount == 0) {
                GSlogWrite("fifo wrap check flag failure!\n");
                GSlogWrite("ptr  =%08X, size =%08X\n", (u32)fifo->mFifoBuffer, fifo->bufferSize);
                GSlogWrite("start=%08X, write=%08X\n", (u32)fifo->renderStart, wrPtr);
                GSlogWrite("reg  =%08X\n", PI_FIFO_WRITE_POINTER);
                fifo->wrapCount++;
            }
            used += (fifo->wrapCount - 1) * fifo->bufferSize;
        }
    }
    fifo->frameBytes = used;
    if (fifo->frameBytes > fifo->peakBytes) {
        fifo->peakBytes = fifo->frameBytes;
    }
    if (fifo->frameBytes >= fifo->bufferSize) {
        fifo->overflowFlag = 1;
    }
}

static inline u32 getFifoBytesInUse(GSgfx_GCFifoObj *fifo)
{
    u32 wrPtr = (u32)fifo->wrPtr;
    u32 rdPtr = (u32)fifo->rdPtr;
    if (wrPtr >= rdPtr) {
        return wrPtr - rdPtr;
    }
    u32 used = (u32)fifo->top - rdPtr;
    used += wrPtr - (u32)fifo->base;
    return used;
}

static inline bool fifoNeedsDrain(GSgfx_GCFifoObj *fifo)
{
    if (fifo->blockComplete == 1) {
        return false;
    }
    return getFifoBytesInUse(fifo) >= fifo->hiWatermark;
}

static inline void waitForFifoDrain(GSgfx_GCFifoObj *fifo)
{
    GSgfxRenderWaitData data;
    GSgfxRenderWaitInit(&data);
    while (fifoNeedsDrain(fifo) == true) {
        GSgfxRenderWaitTick(&data);
    }
    GSgfxRenderWaitExit(&data);
}

static inline u32 saveCPUFifoAndClearWrap(GXFifoObj *gxFifo)
{
    GXSaveCPUFifo(gxFifo);
    volatile u32 reg = PI_FIFO_WRITE_POINTER;
    u32 wrapped = (reg >> PI_FIFO_WRAP_SHIFT) & 1;
    if (wrapped == 1) {
        GXSetCPUFifo((GXFifoObj *)GSgfxGPUGetImmediateFifo());
        GXSetCPUFifo(gxFifo);
    }
    return wrapped;
}

static inline void flushFifo(_gsgfxLayerFifo *fifo)
{
    GXFifoObj *gxFifo = (GXFifoObj *)&fifo->fifo;
    u32 wrapped = saveCPUFifoAndClearWrap(gxFifo);
    if (wrapped == 1) {
        fifo->wrapCount++;
    }
    updateFifoUsedSize(fifo);
    GXResetWriteGatherPipe();
    waitForFifoDrain(&fifo->fifo);
}

static inline void flushActiveFifoForPass(void)
{
    if (gsgfx_gpu_mode != GSGFX_GPU_MODE_IMMEDIATE && gsgfx_layer_activeFifo != 0) {
        flushFifo(gsgfx_layer_activeFifo);
    }
}

static inline void markFifoPass(_gsgfxLayerFifo *fifo)
{
    if (fifo->mFifoBuffer != 0) {
        u32 wrapped;
        GXFifoObj *cpuFifo = GXGetCPUFifo();
        GSgfx_GCFifoObj *gxFifo = &fifo->fifo;
        if ((GXFifoObj *)gxFifo == cpuFifo) {
            GXSaveCPUFifo((GXFifoObj *)gxFifo);
            volatile u32 reg = PI_FIFO_WRITE_POINTER;
            wrapped = (reg >> PI_FIFO_WRAP_SHIFT) & 1;
            if (wrapped == 1) {
                GXSetCPUFifo((GXFifoObj *)GSgfxGPUGetImmediateFifo());
                GXSetCPUFifo((GXFifoObj *)gxFifo);
            }
            if (wrapped == 1) {
                fifo->wrapCount++;
            }
            {
                u32 used;
                if (fifo->renderStart == 0) {
                    used = 0;
                } else {
                    u32 wrPtr = (u32)fifo->fifo.wrPtr;
                    if (wrPtr >= (u32)fifo->renderStart) {
                        used = wrPtr - (u32)fifo->renderStart;
                        used += fifo->wrapCount * fifo->bufferSize;
                    } else {
                        used = (u32)fifo->mFifoBuffer + fifo->bufferSize - (u32)fifo->renderStart;
                        used += wrPtr - (u32)fifo->mFifoBuffer;
                        if (fifo->wrapCount == 0) {
                            GSlogWrite("fifo wrap check flag failure!\n");
                            GSlogWrite("ptr  =%08X, size =%08X\n", (u32)fifo->mFifoBuffer,
                                       fifo->bufferSize);
                            GSlogWrite("start=%08X, write=%08X\n", (u32)fifo->renderStart, wrPtr);
                            GSlogWrite("reg  =%08X\n", PI_FIFO_WRITE_POINTER);
                            fifo->wrapCount++;
                        }
                        used += (fifo->wrapCount - 1) * fifo->bufferSize;
                    }
                }
                fifo->frameBytes = used;
                if (fifo->frameBytes > fifo->peakBytes) {
                    fifo->peakBytes = fifo->frameBytes;
                }
                if (fifo->frameBytes >= fifo->bufferSize) {
                    fifo->overflowFlag = 1;
                }
            }
            GXResetWriteGatherPipe();
            waitForFifoDrain(gxFifo);
        }
        fifo->renderStart = fifo->fifo.wrPtr;
    }
}

static inline void clearPassRedirect(_gsgfxLayerFifo *fifo)
{
    GSgfxLayer *targetLayer;
    if (fifo->redirectLayerID == GSGFX_LAYER_INVALID) {
        targetLayer = 0;
    } else if (fifo->redirectLayerID < GSGFX_LAYER_ID_CAPACITY) {
        targetLayer = _layerIDTable[fifo->redirectLayerID];
    }
    _gsgfxLayerFifo *targetFifo = &targetLayer->mDrawPasses[fifo->redirectPass];
    _gsgfxLayerFifo **head;
    if (fifo->redirectOffset == GS_LAYER_INSERT_BEFORE) {
        head = &targetFifo->fifoBefore;
    } else {
        head = &targetFifo->fifoAfter;
    }
    fifo->redirectEnabled = 0;
    fifo->redirectLayerID = GSGFX_LAYER_INVALID;
    fifo->redirectPass = GSGFX_LAYER_PASS_NONE;
    fifo->redirectOffset = GS_LAYER_INSERT_NONE;
    *head = 0;
}

static inline GSgfxLayer *findLayerByName(const char *name)
{
    GSgfxLayer *layer;
    for (layer = _layerBottom; layer != 0; layer = layer->mNext) {
        char nameCopy[32];
        u8 len = (u8)strlen(layer->mName);
        if (len + 1 <= (int)sizeof(nameCopy)) {
            memcpy(nameCopy, layer->mName, (u8)strlen(layer->mName) + 1);
        } else {
            memcpy(nameCopy, layer->mName, sizeof(nameCopy) - 1);
            nameCopy[sizeof(nameCopy) - 1] = 0;
        }
        if (stricmp(nameCopy, name) == 0) {
            return layer;
        }
    }
    return 0;
}

struct LayerRedirectEntry {
    char symbol;
    GSgfxLayer *targetLayer;
    GSgfxLayerPass pass;
    GSgfxLayerOffset offset;
};

static inline GSgfxLayer *getNextLayer(GSgfxLayer *layer)
{
    return layer->mNext;
}

static inline void getPassVisibility(GSgfxLayer *layer, bool *pass0Visible, bool *pass1Visible)
{
    if (pass0Visible != 0) {
        *pass0Visible = (layer->mRenderFlags & GSGFX_RENDER_FLAG_PASS0_VISIBLE) != 0;
    }
    if (pass1Visible != 0) {
        *pass1Visible = (layer->mRenderFlags & GSGFX_RENDER_FLAG_PASS1_VISIBLE) != 0;
    }
}

static inline u8 getClearFlag(u32 renderFlags, u32 mask, bool *wantClearFlag)
{
    return ((renderFlags & mask) != 0) || *wantClearFlag;
}

static inline void getClearFlags(GSgfxLayer *layer, bool *wantClearColor, bool *wantClearAlpha,
                                 bool *wantClearDepth, bool *clearColor, bool *clearAlpha,
                                 bool *clearDepth)
{
    u32 renderFlags;
    bool alpha;
    bool color;
    bool depth;
    GSgfxLayer *next = layer->mNext;
    if (next == 0) {
        color = false;
        alpha = false;
        depth = false;
    } else {
        if (wantClearColor != 0) {
            *wantClearColor = (next->mRenderFlags & GSGFX_RENDER_FLAG_WANT_CLEAR_COLOR) != 0;
        }
        if (wantClearAlpha != 0) {
            *wantClearAlpha = (next->mRenderFlags & GSGFX_RENDER_FLAG_WANT_CLEAR_ALPHA) != 0;
        }
        if (wantClearDepth != 0) {
            *wantClearDepth = (next->mRenderFlags & GSGFX_RENDER_FLAG_WANT_CLEAR_DEPTH) != 0;
        }
        renderFlags = layer->mRenderFlags;
        color = getClearFlag(renderFlags, GSGFX_RENDER_FLAG_CLEAR_COLOR, wantClearColor) != 0;
        alpha = getClearFlag(renderFlags, GSGFX_RENDER_FLAG_CLEAR_ALPHA, wantClearAlpha) != 0;
        depth = getClearFlag(renderFlags, GSGFX_RENDER_FLAG_CLEAR_DEPTH, wantClearDepth) != 0;
    }
    if (clearColor != 0) {
        *clearColor = color;
    }
    if (clearAlpha != 0) {
        *clearAlpha = alpha;
    }
    if (clearDepth != 0) {
        *clearDepth = depth;
    }
}

static inline void getFifoPassStats(GSgfxLayer *layer, u32 *prevFrameBytes0, u32 *prevFrameBytes1,
                                    u32 *peakBytes0, u32 *peakBytes1, u32 *bufferSize0,
                                    u32 *bufferSize1)
{
    if (prevFrameBytes0 != 0) {
        if (layer->mDrawPasses[GSGFX_LAYER_PASS_OPAQUE].mFifoBuffer != 0) {
            *prevFrameBytes0 = layer->mDrawPasses[GSGFX_LAYER_PASS_OPAQUE].prevFrameBytes;
        } else {
            *prevFrameBytes0 = 0;
        }
    }
    if (prevFrameBytes1 != 0) {
        if (layer->mDrawPasses[GSGFX_LAYER_PASS_XLU].mFifoBuffer != 0) {
            *prevFrameBytes1 = layer->mDrawPasses[GSGFX_LAYER_PASS_XLU].prevFrameBytes;
        } else {
            *prevFrameBytes1 = 0;
        }
    }
    if (peakBytes0 != 0) {
        if (layer->mDrawPasses[GSGFX_LAYER_PASS_OPAQUE].mFifoBuffer != 0) {
            *peakBytes0 = layer->mDrawPasses[GSGFX_LAYER_PASS_OPAQUE].peakBytes;
        } else {
            *peakBytes0 = 0;
        }
    }
    if (peakBytes1 != 0) {
        if (layer->mDrawPasses[GSGFX_LAYER_PASS_XLU].mFifoBuffer != 0) {
            *peakBytes1 = layer->mDrawPasses[GSGFX_LAYER_PASS_XLU].peakBytes;
        } else {
            *peakBytes1 = 0;
        }
    }
    if (bufferSize0 != 0) {
        *bufferSize0 = layer->mDrawPasses[GSGFX_LAYER_PASS_OPAQUE].bufferSize;
    }
    if (bufferSize1 != 0) {
        *bufferSize1 = layer->mDrawPasses[GSGFX_LAYER_PASS_XLU].bufferSize;
    }
}

static inline bool getPassRedirect(GSgfxLayer *layer, GSgfxLayerPass pass,
                                   GSgfxLayer **targetLayerOut, GSgfxLayerPass *targetPass,
                                   GSgfxLayerOffset *targetOffset)
{
    _gsgfxLayerFifo *fifo = &layer->mDrawPasses[pass];
    if (fifo->mFifoBuffer == 0) {
        return false;
    }
    if (fifo->redirectEnabled == 0) {
        return false;
    }
    if (targetLayerOut != 0) {
        GSgfxLayer *targetLayer;
        if (fifo->redirectLayerID == GSGFX_LAYER_INVALID) {
            targetLayer = 0;
        } else if (fifo->redirectLayerID < GSGFX_LAYER_ID_CAPACITY) {
            targetLayer = _layerIDTable[fifo->redirectLayerID];
        }
        *targetLayerOut = targetLayer;
    }
    if (targetPass != 0) {
        *targetPass = fifo->redirectPass;
    }
    if (targetOffset != 0) {
        *targetOffset = fifo->redirectOffset;
    }
    return true;
}

void GSgfxLayerRenderStats(GSgfxLayer *layer)
{
    LayerRedirectEntry redirects[] = {
        { '#', 0, GSGFX_LAYER_PASS_NONE, GS_LAYER_INSERT_NONE },
        { '$', 0, GSGFX_LAYER_PASS_NONE, GS_LAYER_INSERT_NONE },
        { '=', 0, GSGFX_LAYER_PASS_NONE, GS_LAYER_INSERT_NONE },
        { '+', 0, GSGFX_LAYER_PASS_NONE, GS_LAYER_INSERT_NONE },
    };
    const f32 bytesPerKiB = 1024.0f;
    const int nameDisplayLimit = 18;
    const f32 projectionDepthLimit = 30000.0f;
    const f32 rowHeight = 12.0f;

    GSgfxColAu8 bkgnd = { 32, 32, 32, 192 };
    u32 prevFrameBytes0;
    u32 prevFrameBytes1;
    u32 peakBytes0;
    u32 peakBytes1;
    u32 bufferSize0;
    u32 bufferSize1;
    GSgfxColAu8 dim = { 96, 96, 96, 255 };
    GSgfxColAu8 gray = { 160, 160, 160, 255 };
    GSgfxColAu8 white = { 255, 255, 255, 255 };
    GSgfxColAu8 yellow = { 255, 255, 0, 255 };
    GSgfxColAu8 red = { 224, 64, 64, 255 };
    char nameCopy[32];
    GSgfxLayer *target;

    if (_layerStatsRenderMode == 0) {
        return;
    }

    Mtx44 ortho;
    int layerCount;
    int redirectCount = 0;
    f32 y;

    GSprimSetRenderLayer(layer);
    GSprimSetQuadVertexOrder(GS_PRIM_VERTEX_ORDER_TRIANGLE_STRIP);
    GSprimSetLineWidth(1.0f);
    GSprimSetTextSize(10.0f, 10.0f);
    GSprimSetTextWidth(1.0f);
    layer->blendMode(GSGFX_BLEND_BLEND, GSGFX_BLEND_SRC_ALPHA, GSGFX_BLEND_INV_SRC_ALPHA, false);
    GSmtx44Ortho(ortho, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, -projectionDepthLimit);
    layer->orthographicProjection(ortho);
    layer->mMatrixStack->identity();
    layer->projectionDepthRange(0.0f, projectionDepthLimit);
    layer->pixelMode(true, false, false);
    layer->zCompare(false, GSGFX_Z_COMPARE_LEQUAL);
    layer->alphaCompare(false, GSGFX_A_COMPARE_ALWAYS, 0, GSGFX_ALPHA_AND, GSGFX_A_COMPARE_ALWAYS, 0);
    layer->cullMode(GSGFX_CULL_NONE);
    layer->clipMode(GSGFX_CLIP_DISABLED);

    layerCount = 0;
    for (GSgfxLayer *cur = _layerBottom; cur != 0; cur = cur->mNext) {
        layerCount++;
    }

    GSprimDraw2DQuadWH(bkgnd, 10.0f, 22.0f, 620.0f, rowHeight * layerCount + 28.0f);
    GSprimSetTextColor(white);
    GSprimSetTextSize(10.0f, 10.0f);
    GSprimWriteStr(25.0f, 29.0f, "#");
    GSprimWriteStr(50.0f, 29.0f, "ID");
    GSprimWriteStr(85.0f, 29.0f, "Name");
    GSprimWriteStr(245.0f, 29.0f, "TCAZ");
    GSprimWriteStr(295.0f, 29.0f, "Opaque");
    GSprimWriteStr(470.0f, 29.0f, "Xluc");
    GSprimDraw2DHLine(yellow, 20.0f, 620.0f, 42.0f);

    GSgfxLayer *next;
    int index = 0;
    GSgfxLayer *cur = _layerBottom;
    for (; cur != 0; cur = next) {
        next = getNextLayer(cur);
        int layerID = cur->mLayerID;
        char tcaz[5];
        y = rowHeight * index + 47.0f;
        GSgfxColAu8 color = GSgfxPerfColorToGSgfxCol(
            layerID < GSGFX_BUILTIN_LAYER_COUNT ? _layerPerfColor[layerID] : _layerPerfUserColor);
        GSprimDraw2DQuadWH(color, 20.0f, y - 1.0f, 50.0f, rowHeight);

        GSprimSetTextColor(white);
        GSprimWriteStr(25.0f, y, "%d", index);
        GSprimWriteStr(55.0f, y, "%d", layerID);

        bool pass0Visible;
        bool pass1Visible;
        getPassVisibility(cur, &pass0Visible, &pass1Visible);
        if ((cur->mRenderFlags & GSGFX_RENDER_FLAG_VISIBLE) != GSGFX_RENDER_FLAG_VISIBLE) {
            GSprimSetTextColor(dim);
            pass0Visible = false;
            pass1Visible = false;
        }

        GSprimSetTextSize(8.5f, 10.0f);
        u8 len = (u8)strlen(cur->mName);
        if (len + 1 <= nameDisplayLimit + 1) {
            memcpy(nameCopy, cur->mName, (u8)strlen(cur->mName) + 1);
        } else {
            memcpy(nameCopy, cur->mName, nameDisplayLimit);
            nameCopy[nameDisplayLimit] = 0;
        }
        GSprimWriteStr(85.0f, y, "%s", nameCopy);
        GSprimSetTextSize(10.0f, 10.0f);

        bool clearColor;
        bool clearAlpha;
        bool clearDepth;
        bool wantClearDepth;
        bool wantClearAlpha;
        bool wantClearColor;
        GStexture *copy =
            (cur->mRenderFlags & GSGFX_RENDER_FLAG_TEXTURE_COPY) ? cur->mTextureCopy : 0;
        tcaz[0] = copy != 0 ? 'O' : 'X';
        getClearFlags(cur, &wantClearColor, &wantClearAlpha, &wantClearDepth, &clearColor,
                      &clearAlpha, &clearDepth);
        if (clearColor == 1) {
            tcaz[1] = 'O';
        } else {
            tcaz[1] = 'X';
        }
        if (clearAlpha == 1) {
            tcaz[2] = 'O';
        } else {
            tcaz[2] = 'X';
        }
        if (clearDepth == 1) {
            tcaz[3] = 'O';
        } else {
            tcaz[3] = 'X';
        }
        if (next != 0) {
            if ((next->mRenderFlags & GSGFX_RENDER_FLAG_VISIBLE) == GSGFX_RENDER_FLAG_VISIBLE) {
                switch (next->mLayerType) {
                case GS_GFX_LAYER_DISTORTION:
                    tcaz[1] = '+';
                    tcaz[2] = '+';
                case GS_GFX_LAYER_FRAMEBUFFER_COPY:
                    tcaz[0] = '+';
                    break;
                default:
                    break;
                }
            }
        }
        tcaz[4] = 0;
        GSprimWriteStr(245.0f, y, tcaz);

        getFifoPassStats(cur, &prevFrameBytes0, &prevFrameBytes1, &peakBytes0, &peakBytes1,
                         &bufferSize0, &bufferSize1);

        f32 x = 295.0f;
        if (getPassRedirect(cur, GSGFX_LAYER_PASS_OPAQUE, &redirects[redirectCount].targetLayer,
                            &redirects[redirectCount].pass, &redirects[redirectCount].offset) == 1) {
            GSprimSetTextColor(red);
            GSprimWriteChar(x, y, redirects[redirectCount].symbol);
            x += 11.0f;
            redirectCount++;
        }
        GSprimSetTextColor(white);
        if (bufferSize0 != 0) {
            if (!pass0Visible) {
                GSprimSetTextColor(dim);
            } else if (prevFrameBytes0 == 0) {
                GSprimSetTextColor(gray);
            }
            if (prevFrameBytes0 != 0) {
                GSprimWriteStr(x, y, "%.1f/%dK (%dK)", prevFrameBytes0 / bytesPerKiB,
                               (u32)(bufferSize0 / bytesPerKiB),
                               (u32)(peakBytes0 / bytesPerKiB + 0.5f));
            } else {
                GSprimWriteStr(x, y, "---/%dK (%dK)", (u32)(bufferSize0 / bytesPerKiB),
                               (u32)(peakBytes0 / bytesPerKiB + 0.5f));
            }
        }

        x = 470.0f;
        if (getPassRedirect(cur, GSGFX_LAYER_PASS_XLU, &redirects[redirectCount].targetLayer,
                            &redirects[redirectCount].pass, &redirects[redirectCount].offset) == 1) {
            GSprimSetTextColor(red);
            GSprimWriteChar(x, y, redirects[redirectCount].symbol);
            x += 11.0f;
            redirectCount++;
        }
        GSprimSetTextColor(white);
        if (bufferSize1 != 0) {
            if (!pass1Visible) {
                GSprimSetTextColor(dim);
            } else if (prevFrameBytes1 == 0) {
                GSprimSetTextColor(gray);
            }
            if (prevFrameBytes1 != 0) {
                GSprimWriteStr(x, y, "%.1f/%dK (%dK)", prevFrameBytes1 / bytesPerKiB,
                               (u32)(bufferSize1 / bytesPerKiB),
                               (u32)(peakBytes1 / bytesPerKiB + 0.5f));
            } else {
                GSprimWriteStr(x, y, "---/%dK (%dK)", (u32)(bufferSize1 / bytesPerKiB),
                               (u32)(peakBytes1 / bytesPerKiB + 0.5f));
            }
        }
        index++;
    }

    if (redirectCount > 0) {
        GSprimDraw2DQuadWH(bkgnd, 10.0f, rowHeight * index + 50.0f, 620.0f,
                           rowHeight * redirectCount + 4.0f);
        y += 18.0f;
        LayerRedirectEntry *entry = redirects;
        for (int i = 0; i < redirectCount; entry++, i++) {
            GSprimSetTextColor(red);
            GSprimWriteChar(40.0f, y, entry->symbol);
            GSprimSetTextColor(white);
            target = entry->targetLayer;
            u8 len = (u8)strlen(target->mName);
            if (len + 1 <= nameDisplayLimit + 1) {
                memcpy(nameCopy, target->mName, (u8)strlen(target->mName) + 1);
            } else {
                memcpy(nameCopy, target->mName, nameDisplayLimit);
                nameCopy[nameDisplayLimit] = 0;
            }
            GSprimWriteStr(60.0f, y, "redirected %s: %s %s pass",
                           entry->offset == GS_LAYER_INSERT_BEFORE ? "before" : "after",
                           nameCopy,
                           entry->pass == GSGFX_LAYER_PASS_OPAQUE ? "opaque" : "xluc");
            y += rowHeight;
        }
    }
}

u8 GSgfxLayerGetStatsRenderMode(void)
{
    return _layerStatsRenderMode;
}

void GSgfxLayerSetStatsRenderMode(u8 mode)
{
    _layerStatsRenderMode = mode;
}

void GSgfxLayerInvalidateAll(void)
{
    GSgfxLayer *layer;
    for (layer = _layerBottom; layer != 0; layer = layer->mNext) {
        layer->InvalidateState();
    }
}

void GSgfxLayerPrepareNextFrame(void)
{
    if (_layerBottom != 0) {
        for (GSgfxLayer *layer = _layerBottom; layer != 0; layer = layer->mNext) {
            layer->PrepareNextFrame();
        }
    }
}

void GSgfxLayerBuildRenderList(void)
{
    if (_layerBottom == 0) {
        return;
    }
    if (gsgfx_gpu_mode != GSGFX_GPU_MODE_IMMEDIATE && gsgfx_layer_activeFifo != 0) {
        _gsgfxLayerFifo *fifo = gsgfx_layer_activeFifo;
        GSgfx_GCFifoObj *gxFifo = &fifo->fifo;
        u32 wrapped;
        GXSaveCPUFifo((GXFifoObj *)gxFifo);
        volatile u32 reg = PI_FIFO_WRITE_POINTER;
        wrapped = (reg >> PI_FIFO_WRAP_SHIFT) & 1;
        if (wrapped == 1) {
            GXSetCPUFifo((GXFifoObj *)GSgfxGPUGetImmediateFifo());
            GXSetCPUFifo((GXFifoObj *)gxFifo);
        }
        if (wrapped == 1) {
            fifo->wrapCount++;
        }
        u32 used;
        if (fifo->renderStart == 0) {
            used = 0;
        } else {
            void *wrPtr = fifo->fifo.wrPtr;
            if ((u32)wrPtr >= (u32)fifo->renderStart) {
                used = (u32)wrPtr - (u32)fifo->renderStart;
                used += fifo->wrapCount * fifo->bufferSize;
            } else {
                used = (u32)fifo->mFifoBuffer + fifo->bufferSize - (u32)fifo->renderStart;
                used += (u32)wrPtr - (u32)fifo->mFifoBuffer;
                if (fifo->wrapCount == 0) {
                    GSlogWrite("fifo wrap check flag failure!\n");
                    GSlogWrite("ptr  =%08X, size =%08X\n", (u32)fifo->mFifoBuffer, fifo->bufferSize);
                    GSlogWrite("start=%08X, write=%08X\n", (u32)fifo->renderStart, (u32)wrPtr);
                    GSlogWrite("reg  =%08X\n", PI_FIFO_WRITE_POINTER);
                    fifo->wrapCount++;
                }
                used += (fifo->wrapCount - 1) * fifo->bufferSize;
            }
        }
        fifo->frameBytes = used;
        if (fifo->frameBytes > fifo->peakBytes) {
            fifo->peakBytes = fifo->frameBytes;
        }
        if (fifo->frameBytes >= fifo->bufferSize) {
            fifo->overflowFlag = 1;
        }
        GXResetWriteGatherPipe();
        waitForFifoDrain(&fifo->fifo);
    }
    for (GSgfxLayer *layer = _layerBottom; layer != 0; layer = layer->mNext) {
        layer->BuildRenderList();
    }
}

GSgfxLayer *GSgfxLayerPrerender(void)
{
    GSgfxLayer *layer;
    GSgfxLayer *lastLayer;
    GSgfxRenderModuleDoRenderFast();
    for (layer = _layerBottom; layer != 0; layer = layer->mNext) {
        if (layer->mVisibleHolds != 0) {
            layer->mRenderFlags |= GSGFX_RENDER_FLAG_VISIBLE;
        } else {
            layer->mRenderFlags &= ~GSGFX_RENDER_FLAG_VISIBLE;
        }
    }
    for (layer = _layerBottom; layer != 0; layer = layer->mNext) {
        layer->Prerender();
        lastLayer = layer;
    }
    return lastLayer;
}

void GSgfxLayer::PrepareNextFrame(void)
{
    s32 i;
    MarkAndInvalidate();
    switch (mLayerType) {
    case GS_GFX_LAYER_NORMAL:
        break;
    case GS_GFX_LAYER_DISTORTION:
        PrepareDistortion();
        break;
    case GS_GFX_LAYER_FRAMEBUFFER_COPY:
        PrepareFBCopy();
        break;
    default:
        break;
    }
    const s32 segmentCount = sizeof(mFifoSegments) / sizeof(mFifoSegments[0]);
    for (i = 0; i < segmentCount; i++) {
        mFifoSegments[i].callback = 0;
    }
}

void GSgfxLayer::BuildRenderList(void)
{
    BuildRenderListPass(GSGFX_LAYER_PASS_OPAQUE);
    BuildRenderListPass(GSGFX_LAYER_PASS_XLU);
}

void GSgfxLayer::BuildRenderListPass(GSgfxLayerPass pass)
{
    _gsgfxLayerFifo *fifo = &mDrawPasses[pass];
    if (fifo->fifoBefore != 0) {
        SendFifoToRenderer(fifo->fifoBefore);
    }
    if (mDrawPasses[pass].mFifoBuffer != 0) {
        if (fifo->redirectEnabled == 0) {
            SendFifoToRenderer(fifo);
        }
    }
    if (fifo->fifoAfter != 0) {
        SendFifoToRenderer(fifo->fifoAfter);
    }
}

void GSgfxLayer::SendFifoToRenderer(_gsgfxLayerFifo *fifo)
{
    if (fifo->mFifoBuffer != 0) {
        GXFifoObj *cpuFifo = GXGetCPUFifo();
        GSgfx_GCFifoObj *gxFifo = &fifo->fifo;
        if ((GXFifoObj *)gxFifo == cpuFifo) {
            flushFifo(fifo);
        }
        fifo->renderEnd = fifo->fifo.wrPtr;
    }
    u32 diff = (u32)fifo->renderEnd - (u32)fifo->renderStart;
    bool empty;
    if (diff == 0) {
        empty = true;
    } else if (diff != GX_FLUSH_PADDING_BYTES) {
        empty = false;
    } else {
        u32 *words = (u32 *)fifo->renderStart;
        u32 combined = 0;
        const int paddingWordCount = GX_FLUSH_PADDING_BYTES / sizeof(*words);
        for (int i = 0; i != paddingWordCount; i++) {
            combined |= words[i];
        }
        empty = combined == 0;
    }
    if (empty == 1) {
        GSgfxGPUSetFifoWritePtr(&fifo->fifo, fifo->renderStart);
        fifo->renderEnd = fifo->renderStart;
        fifo->wrapCount = 0;
        fifo->overflowFlag = 0;
    }
    {
        u32 used;
        if (fifo->renderStart == 0) {
            used = 0;
        } else {
            u32 wrPtr = (u32)fifo->fifo.wrPtr;
            if (wrPtr >= (u32)fifo->renderStart) {
                used = wrPtr - (u32)fifo->renderStart;
                used += fifo->wrapCount * fifo->bufferSize;
            } else {
                used = (u32)fifo->mFifoBuffer + fifo->bufferSize - (u32)fifo->renderStart;
                used += wrPtr - (u32)fifo->mFifoBuffer;
                if (fifo->wrapCount == 0) {
                    GSlogWrite("fifo wrap check flag failure!\n");
                    GSlogWrite("ptr  =%08X, size =%08X\n", (u32)fifo->mFifoBuffer,
                               fifo->bufferSize);
                    GSlogWrite("start=%08X, write=%08X\n", (u32)fifo->renderStart, wrPtr);
                    GSlogWrite("reg  =%08X\n", PI_FIFO_WRITE_POINTER);
                    fifo->wrapCount++;
                }
                used += (fifo->wrapCount - 1) * fifo->bufferSize;
            }
        }
        fifo->frameBytes = used;
        if (fifo->frameBytes > fifo->peakBytes) {
            fifo->peakBytes = fifo->frameBytes;
        }
        if (fifo->frameBytes >= fifo->bufferSize) {
            fifo->overflowFlag = 1;
        }
    }
    if (fifo->overflowFlag == 1) {
        GSlogWrite("fifo overflow in [%s]: %s pass", mName,
                   mCurrentPass == GSGFX_LAYER_PASS_OPAQUE ? "opaque" : "xluc");
        return;
    }
    void *start = fifo->renderStart;
    const s32 segmentCount = sizeof(mFifoSegments) / sizeof(mFifoSegments[0]);
    for (s32 i = 0; i < segmentCount; i++) {
        if (mFifoSegments[i].callback == 0) {
            break;
        }
        if (&mDrawPasses[mFifoSegments[i].pass] == fifo) {
            GSgfxRenderAddToFifoList(&fifo->fifo, start, mFifoSegments[i].end,
                                     fifo->perfColor, mFifoSegments[i].callback,
                                     mFifoSegments[i].callbackArgument);
            start = mFifoSegments[i].end;
        }
    }
    GSgfxRenderAddToFifoList(&fifo->fifo, start, fifo->renderEnd, fifo->perfColor, 0, 0);
}

void GSgfxLayer::Prerender(void)
{
    bool clearColor;
    bool clearAlpha;
    bool clearDepth;
    bool wantClearDepth;
    bool wantClearAlpha;
    bool wantClearColor;
    PrerenderPass(GSGFX_LAYER_PASS_OPAQUE);
    PrerenderPass(GSGFX_LAYER_PASS_XLU);
    getClearFlags(this, &wantClearColor, &wantClearAlpha, &wantClearDepth, &clearColor,
                  &clearAlpha, &clearDepth);
    if (mDrawPasses[GSGFX_LAYER_PASS_XLU].mFifoBuffer != 0) {
        SetRenderPass(GSGFX_LAYER_PASS_XLU);
    } else {
        SetRenderPass(GSGFX_LAYER_PASS_OPAQUE);
    }
    if ((mRenderFlags & GSGFX_RENDER_FLAG_VISIBLE) != 0) {
        switch (mLayerType) {
        case GS_GFX_LAYER_NORMAL:
            break;
        case GS_GFX_LAYER_DISTORTION:
            EffectDistortion();
            break;
        case GS_GFX_LAYER_FRAMEBUFFER_COPY:
            break;
        default:
            break;
        }
    }
    if ((mRenderFlags & GSGFX_RENDER_FLAG_TEXTURE_COPY) != 0) {
        switch (mTextureCopyMode) {
        case GSGFX_TEXTURE_COPY_DISABLED:
            EffectTextureCopy(mTextureCopy, false, 0, clearColor, clearAlpha, clearDepth);
            break;
        case GSGFX_TEXTURE_COPY_NO_CONFIG:
            EffectTextureCopy(mTextureCopy, true, 0, clearColor, clearAlpha, clearDepth);
            break;
        case GSGFX_TEXTURE_COPY_CUSTOM_CONFIG:
            EffectTextureCopy(mTextureCopy, true, mTextureCopyConfig, clearColor, clearAlpha,
                              clearDepth);
            break;
        default:
            break;
        }
    } else {
        EffectScreenClear(clearColor, clearAlpha, clearDepth);
    }
}

void GSgfxLayer::PrerenderPass(GSgfxLayerPass pass)
{
    u32 mask;
    if (mDrawPasses[pass].mFifoBuffer == 0) {
        return;
    }
    if (pass == GSGFX_LAYER_PASS_OPAQUE) {
        mask = GSGFX_RENDER_FLAG_VISIBLE | GSGFX_RENDER_FLAG_PASS0_VISIBLE;
    } else {
        mask = GSGFX_RENDER_FLAG_PASS1_VISIBLE | GSGFX_RENDER_FLAG_VISIBLE;
    }
    if ((mRenderFlags & mask) == mask) {
        SetRenderPass(pass);
        if (gsgfx_gpu_mode == GSGFX_GPU_MODE_BUFFERED) {
            if (gsgfx_layer_activeFifo != mDrawPass) {
                flushActiveFifoForPass();
                GXSetCPUFifo((GXFifoObj *)&mDrawPass->fifo);
                gsgfx_layer_activeFifo = mDrawPass;
                gsgfxState->activeLayer = this;
            }
        }
        GSgfxRenderModuleDoRender(this, pass);
        return;
    }
    _gsgfxLayerFifo *passFifo = &mDrawPasses[pass];
    if (passFifo == gsgfx_layer_activeFifo) {
        flushFifo(gsgfx_layer_activeFifo);
    }
    GSgfxGPUSetFifoWritePtr(&passFifo->fifo, mDrawPasses[pass].renderStart);
    mDrawPasses[pass].renderEnd = mDrawPasses[pass].renderStart;
    mDrawPasses[pass].wrapCount = 0;
    mDrawPasses[pass].overflowFlag = 0;
    InvalidateState();
}

void GSgfxLayer::SetPassRedirect(GSgfxLayerPass from, bool enabled, GSgfxLayer *toLayer,
                                 GSgfxLayerPass toPass, GSgfxLayerOffset offset)
{
    if (enabled == true) {
        _gsgfxLayerFifo *fifo = &mDrawPasses[from];
        _gsgfxLayerFifo *toFifo = &toLayer->mDrawPasses[toPass];
        _gsgfxLayerFifo **head;
        if (offset == GS_LAYER_INSERT_BEFORE) {
            head = &toFifo->fifoBefore;
        } else {
            head = &toFifo->fifoAfter;
        }
        fifo->redirectEnabled = 1;
        fifo->redirectLayerID = toLayer->mLayerID;
        fifo->redirectPass = toPass;
        fifo->redirectOffset = offset;
        *head = fifo;
    } else {
        if (mDrawPasses[from].mFifoBuffer == 0) {
            return;
        }
        _gsgfxLayerFifo *fifo = &mDrawPasses[from];
        if (fifo->redirectEnabled == 0) {
            return;
        }
        clearPassRedirect(fifo);
    }
}

void GSgfxLayer::SetupFifo(void)
{
    if (gsgfx_gpu_mode != GSGFX_GPU_MODE_BUFFERED) {
        return;
    }
    if (gsgfx_layer_activeFifo == mDrawPass) {
        return;
    }
    if (gsgfx_gpu_mode != GSGFX_GPU_MODE_IMMEDIATE && gsgfx_layer_activeFifo != 0) {
        _gsgfxLayerFifo *fifo = gsgfx_layer_activeFifo;
        GSgfx_GCFifoObj *gxFifo = &fifo->fifo;
        u32 wrapped;
        GXSaveCPUFifo((GXFifoObj *)gxFifo);
        volatile u32 reg = PI_FIFO_WRITE_POINTER;
        wrapped = (reg >> PI_FIFO_WRAP_SHIFT) & 1;
        if (wrapped == 1) {
            GXSetCPUFifo((GXFifoObj *)GSgfxGPUGetImmediateFifo());
            GXSetCPUFifo((GXFifoObj *)gxFifo);
        }
        if (wrapped == 1) {
            fifo->wrapCount++;
        }
        u32 used;
        if (fifo->renderStart == 0) {
            used = 0;
        } else {
            void *wrPtr = fifo->fifo.wrPtr;
            if ((u32)wrPtr >= (u32)fifo->renderStart) {
                used = (u32)wrPtr - (u32)fifo->renderStart;
                used += fifo->wrapCount * fifo->bufferSize;
            } else {
                used = (u32)fifo->mFifoBuffer + fifo->bufferSize - (u32)fifo->renderStart;
                used += (u32)wrPtr - (u32)fifo->mFifoBuffer;
                if (fifo->wrapCount == 0) {
                    GSlogWrite("fifo wrap check flag failure!\n");
                    GSlogWrite("ptr  =%08X, size =%08X\n", (u32)fifo->mFifoBuffer, fifo->bufferSize);
                    GSlogWrite("start=%08X, write=%08X\n", (u32)fifo->renderStart, (u32)wrPtr);
                    GSlogWrite("reg  =%08X\n", PI_FIFO_WRITE_POINTER);
                    fifo->wrapCount++;
                }
                used += (fifo->wrapCount - 1) * fifo->bufferSize;
            }
        }
        fifo->frameBytes = used;
        if (fifo->frameBytes > fifo->peakBytes) {
            fifo->peakBytes = fifo->frameBytes;
        }
        if (fifo->frameBytes >= fifo->bufferSize) {
            fifo->overflowFlag = 1;
        }
        GXResetWriteGatherPipe();
        waitForFifoDrain(&fifo->fifo);
    }
    GXSetCPUFifo((GXFifoObj *)&mDrawPass->fifo);
    gsgfx_layer_activeFifo = mDrawPass;
    gsgfxState->activeLayer = this;
}

void GSgfxLayer::MarkAndInvalidate(void)
{
    markFifoPass(&mDrawPasses[GSGFX_LAYER_PASS_OPAQUE]);
    markFifoPass(&mDrawPasses[GSGFX_LAYER_PASS_XLU]);
    mDrawPasses[GSGFX_LAYER_PASS_OPAQUE].prevFrameBytes =
        mDrawPasses[GSGFX_LAYER_PASS_OPAQUE].frameBytes;
    mDrawPasses[GSGFX_LAYER_PASS_XLU].prevFrameBytes = mDrawPasses[GSGFX_LAYER_PASS_XLU].frameBytes;
    mDrawPasses[GSGFX_LAYER_PASS_OPAQUE].wrapCount = 0;
    mDrawPasses[GSGFX_LAYER_PASS_OPAQUE].overflowFlag = 0;
    mDrawPasses[GSGFX_LAYER_PASS_XLU].wrapCount = 0;
    mDrawPasses[GSGFX_LAYER_PASS_XLU].overflowFlag = 0;
    InvalidateState();
    u8 fog = (mLayerType != GS_GFX_LAYER_DISTORTION) ? (mRenderState.mFog != 0) : 0;
    mRenderState.mFog = fog;
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mGpuFlags |= GS_GFX_PIXEL_DIRTY_FOG;
    mPassState[GSGFX_LAYER_PASS_XLU].mGpuFlags |= GS_GFX_PIXEL_DIRTY_FOG;
    if (fog != 0) {
        mPassState[GSGFX_LAYER_PASS_OPAQUE].mGpuFlags |= GS_GFX_PIXEL_DIRTY_FOG_RANGE_UPLOAD;
        mPassState[GSGFX_LAYER_PASS_XLU].mGpuFlags |= GS_GFX_PIXEL_DIRTY_FOG_RANGE_UPLOAD;
        if (mRenderState.mFogRangeAdj != 0) {
            mPassState[GSGFX_LAYER_PASS_OPAQUE].mGpuFlags |= GS_GFX_PIXEL_DIRTY_FOG_RANGE_TABLE;
            mPassState[GSGFX_LAYER_PASS_XLU].mGpuFlags |= GS_GFX_PIXEL_DIRTY_FOG_RANGE_TABLE;
        }
    }
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mFlags |= GS_GFX_DIRTY_PIXEL;
    mPassState[GSGFX_LAYER_PASS_XLU].mFlags |= GS_GFX_DIRTY_PIXEL;
}

extern "C" GSgfxLayerID GSgfxLayerGetActive(void)
{
    s32 i;
    for (i = 0; i < GSGFX_LAYER_ID_CAPACITY; i++) {
        if (_layerIDTable[i] == gsgfxState->activeLayer) {
            return (GSgfxLayerID)i;
        }
    }
    return GSGFX_LAYER_INVALID;
}

extern "C" void GSgfxLayerSetActive(GSgfxLayerID id)
{
    if (id >= GSGFX_LAYER_ID_CAPACITY) {
        return;
    }
    gsgfxState->activeLayer = _layerIDTable[id];
}

extern "C" GSgfxLayer *GSgfxLayerFindByID(GSgfxLayerID id)
{
    if (id == GSGFX_LAYER_INVALID) {
        return 0;
    }
    if (id >= GSGFX_LAYER_ID_CAPACITY) {
        return (GSgfxLayer *)id;
    }
    return _layerIDTable[id];
}

extern "C" GSgfxLayerID GSgfxLayerFindByName_C(const char *name)
{
    GSgfxLayer *layer = findLayerByName(name);
    if (layer == 0) {
        return GSGFX_LAYER_INVALID;
    }
    return layer->mLayerID;
}

GSgfxLayer *GSgfxLayerFindByName(const char *name)
{
    for (GSgfxLayer *layer = _layerBottom; layer != 0; layer = layer->mNext) {
        char nameCopy[32];
        u8 len = (u8)strlen(layer->mName);
        if (len + 1 <= (int)sizeof(nameCopy)) {
            memcpy(nameCopy, layer->mName, (u8)strlen(layer->mName) + 1);
        } else {
            memcpy(nameCopy, layer->mName, sizeof(nameCopy) - 1);
            nameCopy[sizeof(nameCopy) - 1] = 0;
        }
        if (stricmp(nameCopy, name) == 0) {
            return layer;
        }
    }
    return 0;
}

void GSgfxLayerInit(void)
{
    u32 i;
    for (i = 0; i < GSGFX_LAYER_ID_CAPACITY; i++) {
        _layerIDTable[i] = 0;
    }
    _layerBottom = 0;
    gsgfx_layer_surface_active = 0;
}

void GSgfxLayer::GetFifoSize(u32 *pass0Size, u32 *pass1Size)
{
    if (pass0Size != 0) {
        *pass0Size = mDrawPasses[GSGFX_LAYER_PASS_OPAQUE].bufferSize;
    }
    if (pass1Size != 0) {
        *pass1Size = mDrawPasses[GSGFX_LAYER_PASS_XLU].bufferSize;
    }
}

GStexture *GSgfxLayer::GetTextureCopy(void)
{

    if (!(mRenderFlags & GSGFX_RENDER_FLAG_TEXTURE_COPY)) {
        return 0;
    }
    return mTextureCopy;
}

void GSgfxLayer::SetTextureCopy(GStexture *texture, bool enableCopy, u8 *copyConfig)
{

    if (texture == 0) {
        mRenderFlags &= ~GSGFX_RENDER_FLAG_TEXTURE_COPY;
        if (GSgfxLayer::fbTexPtr != 0 && mTextureCopy == GSgfxLayer::fbTexPtr) {
            if (--GSgfxLayer::fbTexRefCount == 0) {
                GStextureFree(GSgfxLayer::fbTexPtr);
                GSgfxLayer::fbTexPtr = 0;
            }
        }
        mTextureCopy = 0;
    } else {

        if (texture == GS_GFX_LAYER_SHARED_TEXTURE_COPY) {
            if (++GSgfxLayer::fbTexRefCount == 1) {
                GSgfxLayer::fbTexPtr =
                    GStextureCreate(0, 0, GS_TEXTURE_FORMAT_32BIT, GS_TEXTURE_TLUT_FORMAT_NONE, 0);
                if (GSgfxLayer::fbTexPtr == 0) {
                    GSgfxLayer::fbTexRefCount = 0;
                    return;
                }
            }
            texture = GSgfxLayer::fbTexPtr;
        }
        mRenderFlags |= GSGFX_RENDER_FLAG_TEXTURE_COPY;
        mTextureCopy = texture;
    }

    if (!enableCopy) {
        mTextureCopyMode = GSGFX_TEXTURE_COPY_DISABLED;
        return;
    }
    if (copyConfig == 0) {
        mTextureCopyMode = GSGFX_TEXTURE_COPY_NO_CONFIG;
        return;
    }
    mTextureCopyMode = GSGFX_TEXTURE_COPY_CUSTOM_CONFIG;
    memcpy(mTextureCopyConfig, copyConfig, sizeof(mTextureCopyConfig));
}

void GSgfxLayer::SetWantClearFlags(bool color, bool alpha, bool depth)
{
    mRenderFlags &= ~(GSGFX_RENDER_FLAG_WANT_CLEAR_COLOR | GSGFX_RENDER_FLAG_WANT_CLEAR_ALPHA |
                      GSGFX_RENDER_FLAG_WANT_CLEAR_DEPTH);
    if (color) {
        mRenderFlags |= GSGFX_RENDER_FLAG_WANT_CLEAR_COLOR;
    }
    if (alpha) {
        mRenderFlags |= GSGFX_RENDER_FLAG_WANT_CLEAR_ALPHA;
    }
    if (depth) {
        mRenderFlags |= GSGFX_RENDER_FLAG_WANT_CLEAR_DEPTH;
    }
}

void GSgfxLayer::SetClearFlags(bool color, bool alpha, bool depth)
{
    mRenderFlags &= ~(GSGFX_RENDER_FLAG_CLEAR_COLOR | GSGFX_RENDER_FLAG_CLEAR_ALPHA |
                      GSGFX_RENDER_FLAG_CLEAR_DEPTH);
    if (color) {
        mRenderFlags |= GSGFX_RENDER_FLAG_CLEAR_COLOR;
    }
    if (alpha) {
        mRenderFlags |= GSGFX_RENDER_FLAG_CLEAR_ALPHA;
    }
    if (depth) {
        mRenderFlags |= GSGFX_RENDER_FLAG_CLEAR_DEPTH;
    }
}

void GSgfxLayer::SetPassVisibility(bool pass0, bool pass1)
{
    if (pass0 == true) {
        mRenderFlags |= GSGFX_RENDER_FLAG_PASS0_VISIBLE;
    } else {
        mRenderFlags &= ~GSGFX_RENDER_FLAG_PASS0_VISIBLE;
    }
    if (pass1 == true) {
        mRenderFlags |= GSGFX_RENDER_FLAG_PASS1_VISIBLE;
    } else {
        mRenderFlags &= ~GSGFX_RENDER_FLAG_PASS1_VISIBLE;
    }
}

bool GSgfxLayer::IsLayerVisible(void)
{
    return (mRenderFlags & GSGFX_RENDER_FLAG_VISIBLE) != 0;
}

void GSgfxLayer::SetLayerVisibility(bool on)
{
    if (on == true) {
        mVisibleHolds++;
    } else if (mVisibleHolds != 0) {
        mVisibleHolds--;
    }
}

void GSgfxLayer::SetPriority(GSgfxLayerOffset offset, GSgfxLayer *relative)
{
    if (_layerBottom == this) {
        _layerBottom = mNext;
    } else {
        GSgfxLayer *prev = _layerBottom;
        while (prev != 0) {
            if (prev->mNext == this) {
                prev->mNext = mNext;
                break;
            }
            prev = prev->mNext;
        }
    }
    switch (offset) {
    case GS_LAYER_INSERT_NONE:
        break;
    case GS_LAYER_INSERT_BEFORE: {
        GSgfxLayer *cur;
        if ((cur = _layerBottom) == 0 || cur == relative) {
            _layerBottom = this;
            mNext = cur;
        } else {
            while (cur->mNext != 0) {
                if (cur->mNext == relative) {
                    break;
                }
                cur = cur->mNext;
            }
            mNext = cur->mNext;
            cur->mNext = this;
        }
        break;
    }
    case GS_LAYER_INSERT_AFTER: {
        GSgfxLayer *cur = _layerBottom;
        while (cur != 0) {
            if (cur == relative) {
                mNext = cur->mNext;
                cur->mNext = this;
                return;
            }
            cur = cur->mNext;
        }
        break;
    }
    case GS_LAYER_INSERT_FIRST:
        mNext = _layerBottom;
        _layerBottom = this;
        break;
    case GS_LAYER_INSERT_LAST: {
        GSgfxLayer *cur = _layerBottom;
        mNext = 0;
        if (cur == 0) {
            _layerBottom = this;
        } else {
            while (cur->mNext != 0) {
                cur = cur->mNext;
            }
            cur->mNext = this;
        }
        break;
    }
    }
}

GStexture *GSgfxLayer::GetFBTexture(void)
{
    return fbTexPtr;
}

void GSgfxLayer::SetLayerType(GSgfxLayerType type)
{
    bool oldUsesDist = false;
    bool oldUsesFB = false;
    bool newUsesDist = false;
    bool newUsesFB = false;
    if (type == mLayerType) {
        return;
    }
    switch (mLayerType) {
    case GS_GFX_LAYER_DISTORTION:
        oldUsesDist = true;
        oldUsesFB = true;
        break;
    case GS_GFX_LAYER_FRAMEBUFFER_COPY:
        oldUsesFB = true;
        break;
    default:
        break;
    }
    switch (type) {
    case GS_GFX_LAYER_DISTORTION:
        newUsesDist = true;
        newUsesFB = true;
        mDistortionMatrix[0][0] = 0.0f;
        mDistortionMatrix[0][1] = 0.5f;
        mDistortionMatrix[0][2] = 0.0f;
        mDistortionMatrix[1][0] = 0.0f;
        mDistortionMatrix[1][1] = 0.5f;
        mDistortionMatrix[1][2] = 0.0f;
        mDistortionScale = 0;
        break;
    case GS_GFX_LAYER_FRAMEBUFFER_COPY:
        newUsesFB = true;
        break;
    default:
        break;
    }
    if (oldUsesFB && !newUsesFB) {
        if (--fbTexRefCount == 0) {
            GStextureFree(fbTexPtr);
            fbTexPtr = 0;
        }
    } else if (!oldUsesFB && newUsesFB) {
        if (++fbTexRefCount == 1) {
            fbTexPtr = GStextureCreate(0, 0, GS_TEXTURE_FORMAT_32BIT,
                                       GS_TEXTURE_TLUT_FORMAT_NONE, 0);
            if (fbTexPtr == 0) {
                mLayerType = GS_GFX_LAYER_NORMAL;
                fbTexRefCount = 0;
                return;
            }
        }
    }
    if (oldUsesDist && !newUsesDist) {
        if (--distTexRefCount == 0) {
            GStextureFree(distTexPtr);
            distTexPtr = 0;
        }
    } else if (!oldUsesDist && newUsesDist) {
        if (++distTexRefCount == 1) {
            distTexPtr = GStextureCreate(0, 0, GS_TEXTURE_FORMAT_B8,
                                         GS_TEXTURE_TLUT_FORMAT_NONE, 0);
            if (distTexPtr == 0) {
                mLayerType = GS_GFX_LAYER_NORMAL;
                distTexRefCount = 0;
                if (--fbTexRefCount == 0) {
                    GStextureFree(fbTexPtr);
                    fbTexPtr = 0;
                }
                return;
            }
        }
    }
    mLayerType = type;
}

void GSgfxLayer::CreateFifo(GSgfxLayerPass pass, u32 size)
{
    _gsgfxLayerFifo *fifo = &mDrawPasses[pass];
    fifo->mFifoBuffer = 0;
    fifo->bufferSize = 0;
    memset(&fifo->fifo, 0, sizeof(fifo->fifo));
    if (mLayerID < GSGFX_BUILTIN_LAYER_COUNT) {
        fifo->perfColor = _layerPerfColor[mLayerID];
    } else {
        fifo->perfColor = _layerPerfUserColor;
    }
    fifo->wrapCount = 0;
    fifo->overflowFlag = 0;
    fifo->prevFrameBytes = 0;
    fifo->frameBytes = 0;
    fifo->peakBytes = 0;
    fifo->renderStart = 0;
    fifo->renderEnd = 0;
    fifo->redirectEnabled = 0;
    fifo->redirectLayerID = GSGFX_LAYER_INVALID;
    fifo->redirectPass = GSGFX_LAYER_PASS_NONE;
    fifo->redirectOffset = GS_LAYER_INSERT_NONE;
    fifo->fifoBefore = 0;
    fifo->fifoAfter = 0;
    if (size != 0) {
        fifo->bufferSize = (size + GSGFX_FIFO_ALIGNMENT - 1) & ~(GSGFX_FIFO_ALIGNMENT - 1);
        fifo->mFifoBuffer = GSmemAlloc(fifo->bufferSize);
        DCFlushRange(fifo->mFifoBuffer, fifo->bufferSize);
        GSgfxGPUInitFifoBase(&fifo->fifo, fifo->mFifoBuffer, fifo->bufferSize);
        GXInitFifoPtrs((GXFifoObj *)&fifo->fifo, fifo->mFifoBuffer, fifo->mFifoBuffer);
        if (gsgfx_gpu_mode == GSGFX_GPU_MODE_NONE) {
            gsgfx_layer_activeFifo = fifo;
            GSgfxGPUEnterBufferedMode(&fifo->fifo);
        }
    }
}

GSgfxLayer::~GSgfxLayer(void)
{
    GSgfxRenderWaitForDrawComplete();
    if (mDrawPasses[GSGFX_LAYER_PASS_OPAQUE].mFifoBuffer != 0 &&
        mDrawPasses[GSGFX_LAYER_PASS_OPAQUE].redirectEnabled != 0) {
        clearPassRedirect(&mDrawPasses[GSGFX_LAYER_PASS_OPAQUE]);
    }
    if (mDrawPasses[GSGFX_LAYER_PASS_XLU].mFifoBuffer != 0 &&
        mDrawPasses[GSGFX_LAYER_PASS_XLU].redirectEnabled != 0) {
        clearPassRedirect(&mDrawPasses[GSGFX_LAYER_PASS_XLU]);
    }
    SetLayerType(GS_GFX_LAYER_NORMAL);
    mRenderFlags &= ~GSGFX_RENDER_FLAG_TEXTURE_COPY;
    if (fbTexPtr != 0 && mTextureCopy == fbTexPtr) {
        if (--fbTexRefCount == 0) {
            GStextureFree(fbTexPtr);
            fbTexPtr = 0;
        }
    }
    mTextureCopy = 0;
    mTextureCopyMode = GSGFX_TEXTURE_COPY_DISABLED;
    if (_layerBottom == this) {
        _layerBottom = mNext;
    } else {
        GSgfxLayer *prev = _layerBottom;
        while (prev != 0 && prev->mNext != this) {
            prev = prev->mNext;
        }
        prev->mNext = mNext;
    }
    _gsgfxLayerFifo *activeFifo = gsgfx_layer_activeFifo;
    if (activeFifo != 0 &&
        (activeFifo == &mDrawPasses[GSGFX_LAYER_PASS_OPAQUE] ||
         activeFifo == &mDrawPasses[GSGFX_LAYER_PASS_XLU])) {
        flushFifo(activeFifo);
        GXSetCPUFifo((GXFifoObj *)GSgfxGPUGetImmediateFifo());
        gsgfx_layer_activeFifo = 0;
    }
    if (_layerStateLastHWState == mSavedHWState) {
        _layerStateLastHWState = 0;
    }
    delete mMatrixStack;
    _layerIDTable[mLayerID] = 0;
    if (mDrawPasses[GSGFX_LAYER_PASS_OPAQUE].mFifoBuffer != 0) {
        GSmemFree(mDrawPasses[GSGFX_LAYER_PASS_OPAQUE].mFifoBuffer);
        mDrawPasses[GSGFX_LAYER_PASS_OPAQUE].mFifoBuffer = 0;
    }
    if (mDrawPasses[GSGFX_LAYER_PASS_XLU].mFifoBuffer != 0) {
        GSmemFree(mDrawPasses[GSGFX_LAYER_PASS_XLU].mFifoBuffer);
        mDrawPasses[GSGFX_LAYER_PASS_XLU].mFifoBuffer = 0;
    }
}

GSgfxLayer::GSgfxLayer(GSgfxLayerID id, char *name, u32 pass0FifoSize, u32 pass1FifoSize,
                       u32 matrixStackCapacity, GSgfxLayerType type)
{
    u32 nameLen;
    GSgfxLayer *tail;
    if (pass0FifoSize == 0 && pass1FifoSize == 0) {
        return;
    }
    if (name == 0 || findLayerByName(name) != 0) {
        return;
    }
    if (matrixStackCapacity == 0) {
        return;
    }
    mLayerID = id;
    mRenderFlags = GSGFX_RENDER_FLAG_VISIBLE | GSGFX_RENDER_FLAG_PASS0_VISIBLE |
                   GSGFX_RENDER_FLAG_PASS1_VISIBLE;
    mVisibleHolds = 1;
    mLayerType = GS_GFX_LAYER_NORMAL;
    SetLayerType(type);
    mCurrentPass = GSGFX_LAYER_PASS_NONE;
    nameLen = strlen(name) + 1;
    if (nameLen > sizeof(mName)) {
        nameLen = sizeof(mName);
    }
    memcpy(mName, name, nameLen);
    mName[nameLen - 1] = 0;
    CreateFifo(GSGFX_LAYER_PASS_OPAQUE, pass0FifoSize);
    CreateFifo(GSGFX_LAYER_PASS_XLU, pass1FifoSize);
    LoadHWState();
    GSgfx_GCInitState();
    memset(mSavedHWState, 0, offsetof(GSgfxLayer, mPassState) - offsetof(GSgfxLayer, mSavedHWState));
    mMatrixStack = new GSgfxMatrixStack(matrixStackCapacity);
    if (_layerBottom == 0) {
        _layerBottom = this;
        mNext = 0;
    } else {
        tail = _layerBottom;
        while (tail->mNext != 0) {
            tail = tail->mNext;
        }
        mNext = tail->mNext;
        tail->mNext = this;
    }
    mVertexFormat = 0;
    mPrimitiveType = GS_GFX_PRIM_TRIANGLE_STRIP;
    mTextureCopy = 0;
    mTextureCopyMode = GSGFX_TEXTURE_COPY_DISABLED;
    memset(&mSavedClearColor, 0,
           offsetof(GSgfxLayer, mFifoSegments) - offsetof(GSgfxLayer, mSavedClearColor));
    PrepareNextFrame();
    if (mDrawPasses[GSGFX_LAYER_PASS_OPAQUE].mFifoBuffer != 0) {
        SetRenderPass(GSGFX_LAYER_PASS_OPAQUE);
    } else {
        SetRenderPass(GSGFX_LAYER_PASS_XLU);
    }
    _layerIDTable[mLayerID] = this;
}

void GSgfxLayerUpdateActiveFifoStats(void)
{
    if (gsgfx_gpu_mode == GSGFX_GPU_MODE_IMMEDIATE || gsgfx_layer_activeFifo == 0) {
        return;
    }
    _gsgfxLayerFifo *fifo = gsgfx_layer_activeFifo;
    GSgfx_GCFifoObj *gxFifo = &fifo->fifo;
    u32 wrapped;
    GXSaveCPUFifo((GXFifoObj *)gxFifo);
    volatile u32 reg = PI_FIFO_WRITE_POINTER;
    wrapped = (reg >> PI_FIFO_WRAP_SHIFT) & 1;
    if (wrapped == 1) {
        GXSetCPUFifo((GXFifoObj *)GSgfxGPUGetImmediateFifo());
        GXSetCPUFifo((GXFifoObj *)gxFifo);
    }
    if (wrapped == 1) {
        fifo->wrapCount++;
    }
    u32 used;
    if (fifo->renderStart == 0) {
        used = 0;
    } else {
        void *wrPtr = fifo->fifo.wrPtr;
        if ((u32)wrPtr >= (u32)fifo->renderStart) {
            used = (u32)wrPtr - (u32)fifo->renderStart;
            used += fifo->wrapCount * fifo->bufferSize;
        } else {
            used = (u32)fifo->mFifoBuffer + fifo->bufferSize - (u32)fifo->renderStart;
            used += (u32)wrPtr - (u32)fifo->mFifoBuffer;
            if (fifo->wrapCount == 0) {
                GSlogWrite("fifo wrap check flag failure!\n");
                GSlogWrite("ptr  =%08X, size =%08X\n", (u32)fifo->mFifoBuffer, fifo->bufferSize);
                GSlogWrite("start=%08X, write=%08X\n", (u32)fifo->renderStart, (u32)wrPtr);
                GSlogWrite("reg  =%08X\n", PI_FIFO_WRITE_POINTER);
                fifo->wrapCount++;
            }
            used += (fifo->wrapCount - 1) * fifo->bufferSize;
        }
    }
    fifo->frameBytes = used;
    if (fifo->frameBytes > fifo->peakBytes) {
        fifo->peakBytes = fifo->frameBytes;
    }
    if (fifo->frameBytes >= fifo->bufferSize) {
        fifo->overflowFlag = 1;
    }
    GXResetWriteGatherPipe();
    waitForFifoDrain(&fifo->fifo);
}

GSgfxLayer *GSgfxLayer::GetLayerList(void)
{
    return _layerBottom;
}

extern "C" GSgfxLayer *GSgfxLayerGetLayerList(void)
{
    return _layerBottom;
}
