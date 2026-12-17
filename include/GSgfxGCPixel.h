#ifndef GS_GFX_GC_PIXEL_H
#define GS_GFX_GC_PIXEL_H

#include <GSgfxCore.h>

struct GSgfxGCGlobalRegState {
    u8 halfAspectRatio;
    u8 fieldMode;
    u8 pixelFormat;
    u8 depthFormat;
    u8 yuvComponent;
};

extern "C" GSgfxGCGlobalRegState _gcGlobalRegState;

extern "C" inline void GSgfx_GCWritePixelFmt(GXPixelFmt format, GXZFmt16 depthFormat)
{
    enum GSgfxPEPixelFormat {
        GSGFX_PE_RGB8_Z24,
        GSGFX_PE_RGBA6_Z24,
        GSGFX_PE_RGB565_Z16,
        GSGFX_PE_Z24,
        GSGFX_PE_YUV_COMPONENT,
        GSGFX_PE_YUV420
    };
    enum GSgfxPEYuvComponent {
        GSGFX_PE_YUV_Y,
        GSGFX_PE_YUV_U,
        GSGFX_PE_YUV_V
    };

    const u8 lumaFormat = GSGFX_PE_YUV_COMPONENT;
    const u8 chromaUFormat = GSGFX_PE_YUV_COMPONENT;
    const u8 chromaVFormat = GSGFX_PE_YUV_COMPONENT;
    const u8 yuv420Component = GSGFX_PE_YUV_V;
    static u8 pfmap[] = {
        GSGFX_PE_RGB8_Z24, GSGFX_PE_RGBA6_Z24, GSGFX_PE_RGB565_Z16, GSGFX_PE_Z24,
        lumaFormat, chromaUFormat, chromaVFormat, GSGFX_PE_YUV420
    };
    static u8 yuvmap[] = {GSGFX_PE_YUV_Y, GSGFX_PE_YUV_U, GSGFX_PE_YUV_V, yuv420Component};

    _gcGlobalRegState.depthFormat = depthFormat;
    _gcGlobalRegState.pixelFormat = pfmap[format];
    if (format < GX_PF_Y8) {
        _gcGlobalRegState.yuvComponent = GSGFX_PE_YUV_Y;
    } else {
        _gcGlobalRegState.yuvComponent = yuvmap[format - GX_PF_Y8];
    }
    gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_DEST_ALPHA | GSGFX_BP_DIRTY_PE_CONTROL;
}

#endif
