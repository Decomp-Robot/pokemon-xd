#ifndef GS_GFX_GC_WRITE_H
#define GS_GFX_GC_WRITE_H

#include <GSgfxCore.h>

extern "C" inline void GSgfx_GCWriteCullMode(GSgfxCullType mode)
{
    const u8 cullNone = GX_CULL_NONE;
    const u8 cullFront = GX_CULL_BACK;
    const u8 cullBack = GX_CULL_FRONT;
    const u8 cullAll = GX_CULL_ALL;
    static u8 cm2hw[] = {cullNone, cullFront, cullBack, cullAll};

    gsgfxState->gx.bpGenMode.cull = cm2hw[mode];
    gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_GEN_MODE;
    gsgfxState->gx.cullMode = mode;
}

extern "C" inline void GSgfx_GCWriteTevOrder(GXTevStageID stage, GXTexCoordID coord, GXTexMapID map, GXChannelID color)
{
    const int GSGFX_TEV_CHANNEL_INDEX_MASK = 0xF;

    enum GSgfxRasterChannel {
        GSGFX_TEV_ORDER_RAS_COLOR0A0,
        GSGFX_TEV_ORDER_RAS_COLOR1A1,
        GSGFX_TEV_ORDER_RAS_ALPHA_BUMP = 5,
        GSGFX_TEV_ORDER_RAS_ALPHA_BUMPN,
        GSGFX_TEV_ORDER_RAS_ZERO
    };

    const u8 color0 = GSGFX_TEV_ORDER_RAS_COLOR0A0;
    const u8 color1 = GSGFX_TEV_ORDER_RAS_COLOR1A1;
    const u8 alpha0 = GSGFX_TEV_ORDER_RAS_COLOR0A0;
    const u8 alpha1 = GSGFX_TEV_ORDER_RAS_COLOR1A1;
    const u8 color0a0 = GSGFX_TEV_ORDER_RAS_COLOR0A0;
    const u8 color1a1 = GSGFX_TEV_ORDER_RAS_COLOR1A1;
    const u8 colorZero = GSGFX_TEV_ORDER_RAS_ZERO;
    const u8 alphaBump = GSGFX_TEV_ORDER_RAS_ALPHA_BUMP;
    const u8 alphaBumpN = GSGFX_TEV_ORDER_RAS_ALPHA_BUMPN;
    const u8 reserved = GSGFX_TEV_ORDER_RAS_COLOR0A0;
    const u8 colorNull = GSGFX_TEV_ORDER_RAS_ZERO;
    static u8 c2r[GSGFX_TEV_CHANNEL_INDEX_MASK + 1] = {
        color0, color1, alpha0, alpha1, color0a0, color1a1, colorZero, alphaBump, alphaBumpN,
        reserved, reserved, reserved, reserved, reserved, reserved, colorNull
    };

    const int pair = stage >> 1;
    if (stage & 1) {
        gsgfxState->gx.bpTevOrder[pair].oddMap = map & ~GX_TEX_DISABLE;
        gsgfxState->gx.bpTevOrder[pair].oddCoord = coord;
        gsgfxState->gx.bpTevOrder[pair].oddEnable = map != GX_TEXMAP_NULL && !(map & GX_TEX_DISABLE);
        gsgfxState->gx.bpTevOrder[pair].oddColor = c2r[color & GSGFX_TEV_CHANNEL_INDEX_MASK];
    } else {
        gsgfxState->gx.bpTevOrder[pair].evenMap = map & ~GX_TEX_DISABLE;
        gsgfxState->gx.bpTevOrder[pair].evenCoord = coord;
        gsgfxState->gx.bpTevOrder[pair].evenEnable = map != GX_TEXMAP_NULL && !(map & GX_TEX_DISABLE);
        gsgfxState->gx.bpTevOrder[pair].evenColor = c2r[color & GSGFX_TEV_CHANNEL_INDEX_MASK];
    }
    gsgfxState->gx.tevOrderDirty |= 1UL << pair;
    if (coord != GX_TEXCOORD_NULL)
        gsgfxState->gx.texCoordDirty |= 1UL << coord;
}

#endif
