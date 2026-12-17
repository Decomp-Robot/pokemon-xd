#ifndef GS_GFX_LAYER_INL
#define GS_GFX_LAYER_INL

#include <GSgfxCore.h>

inline void GSgfxLayer::blendMode(GSgfxBlendType type, GSgfxBlendFactor src,
                                  GSgfxBlendFactor dst, bool selectPass)
{
    if (type == GSGFX_BLEND_NONE) {
        if (selectPass == true) {
            SetRenderPass(GSGFX_LAYER_PASS_OPAQUE);
        }
        mRenderState.mBlendType = GSGFX_BLEND_NONE;
        mRenderState.mBlendSrc = GSGFX_BLEND_ONE;
        mRenderState.mBlendDst = GSGFX_BLEND_ONE;
        mRenderState.mBlendLogic = GSGFX_LOGIC_NOOP;
    } else {
        if (selectPass == true) {
            SetRenderPass(GSGFX_LAYER_PASS_XLU);
        }
        mRenderState.mBlendType = type;
        mRenderState.mBlendSrc = src;
        mRenderState.mBlendDst = dst;
        mRenderState.mBlendLogic = GSGFX_LOGIC_NOOP;
    }
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mGpuFlags |= GS_GFX_PIXEL_DIRTY_BLEND;
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mFlags |= GS_GFX_DIRTY_PIXEL;
    mPassState[GSGFX_LAYER_PASS_XLU].mGpuFlags |= GS_GFX_PIXEL_DIRTY_BLEND;
    mPassState[GSGFX_LAYER_PASS_XLU].mFlags |= GS_GFX_DIRTY_PIXEL;
}

inline void GSgfxLayer::blendMode(GSgfxBlendType type, GSgfxBlendFactor src,
                                  GSgfxBlendFactor dst, GSgfxLogicOp logic, bool selectPass)
{
    if (type == GSGFX_BLEND_NONE) {
        if (selectPass == true) {
            SetRenderPass(GSGFX_LAYER_PASS_OPAQUE);
        }
        mRenderState.mBlendType = GSGFX_BLEND_NONE;
        mRenderState.mBlendSrc = GSGFX_BLEND_ONE;
        mRenderState.mBlendDst = GSGFX_BLEND_ONE;
        mRenderState.mBlendLogic = logic;
    } else {
        if (selectPass == true) {
            SetRenderPass(GSGFX_LAYER_PASS_XLU);
        }
        mRenderState.mBlendType = type;
        mRenderState.mBlendSrc = src;
        mRenderState.mBlendDst = dst;
        mRenderState.mBlendLogic = logic;
    }
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mGpuFlags |= GS_GFX_PIXEL_DIRTY_BLEND;
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mFlags |= GS_GFX_DIRTY_PIXEL;
    mPassState[GSGFX_LAYER_PASS_XLU].mGpuFlags |= GS_GFX_PIXEL_DIRTY_BLEND;
    mPassState[GSGFX_LAYER_PASS_XLU].mFlags |= GS_GFX_DIRTY_PIXEL;
}

inline void GSgfxLayer::SetRenderPass(GSgfxLayerPass pass)
{
    if (mCurrentPass != pass) {
        mCurrentPass = pass;
        mDrawPass = &mDrawPasses[mCurrentPass];
    }
}

inline void GSgfxLayer::cullMode(GSgfxCullType mode)
{
    mRenderState.mCullMode = mode;
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mRasterFlags |= GS_GFX_RASTER_DIRTY_CULL;
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mFlags |= GS_GFX_DIRTY_RASTER;
    mPassState[GSGFX_LAYER_PASS_XLU].mRasterFlags |= GS_GFX_RASTER_DIRTY_CULL;
    mPassState[GSGFX_LAYER_PASS_XLU].mFlags |= GS_GFX_DIRTY_RASTER;
}

inline void GSgfxLayer::alphaCompare(bool enable, GSgfxACmpFunc compare0, u8 reference0,
                                     GSgfxAlphaOp operation, GSgfxACmpFunc compare1, u8 reference1)
{
    if (enable == true) {
        mRenderState.mAlphaCompareFunction0 = compare0;
        mRenderState.mAlphaCompareReference0 = reference0;
        mRenderState.mAlphaCompareOperation = operation;
        mRenderState.mAlphaCompareFunction1 = compare1;
        mRenderState.mAlphaCompareReference1 = reference1;
        mRenderState.mDepthCompareBeforeTexture = false;
    } else {
        mRenderState.mAlphaCompareFunction0 = GSGFX_A_COMPARE_ALWAYS;
        mRenderState.mAlphaCompareReference0 = 0;
        mRenderState.mAlphaCompareOperation = GSGFX_ALPHA_AND;
        mRenderState.mAlphaCompareFunction1 = GSGFX_A_COMPARE_ALWAYS;
        mRenderState.mAlphaCompareReference1 = 0;
        mRenderState.mDepthCompareBeforeTexture = true;
    }
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mGpuFlags |= GS_GFX_PIXEL_DIRTY_ALPHA_COMPARE;
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mFlags |= GS_GFX_DIRTY_PIXEL;
    mPassState[GSGFX_LAYER_PASS_XLU].mGpuFlags |= GS_GFX_PIXEL_DIRTY_ALPHA_COMPARE;
    mPassState[GSGFX_LAYER_PASS_XLU].mFlags |= GS_GFX_DIRTY_PIXEL;
}

inline void GSgfxLayer::zCompare(bool enable, GSgfxZCmpFunc function)
{
    if (enable == true) {
        mRenderState.mDepthCompareEnabled = true;
    } else {
        mRenderState.mDepthCompareEnabled = false;
    }
    mRenderState.mDepthCompareFunction = function;
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mGpuFlags |= GS_GFX_PIXEL_DIRTY_DEPTH_COMPARE;
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mFlags |= GS_GFX_DIRTY_PIXEL;
    mPassState[GSGFX_LAYER_PASS_XLU].mGpuFlags |= GS_GFX_PIXEL_DIRTY_DEPTH_COMPARE;
    mPassState[GSGFX_LAYER_PASS_XLU].mFlags |= GS_GFX_DIRTY_PIXEL;
}

inline void GSgfxLayer::pixelMode(bool colorUpdate, bool alphaUpdate, bool depthUpdate)
{
    if (colorUpdate == true) {
        mRenderState.mColorUpdateEnabled = true;
    } else {
        mRenderState.mColorUpdateEnabled = false;
    }
    if (alphaUpdate == true) {
        mRenderState.mAlphaUpdateEnabled = true;
    } else {
        mRenderState.mAlphaUpdateEnabled = false;
    }
    if (depthUpdate == true) {
        mRenderState.mDepthUpdateEnabled = true;
    } else {
        mRenderState.mDepthUpdateEnabled = false;
    }
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mGpuFlags |= GS_GFX_PIXEL_DIRTY_WRITE_ENABLES;
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mFlags |= GS_GFX_DIRTY_PIXEL;
    mPassState[GSGFX_LAYER_PASS_XLU].mGpuFlags |= GS_GFX_PIXEL_DIRTY_WRITE_ENABLES;
    mPassState[GSGFX_LAYER_PASS_XLU].mFlags |= GS_GFX_DIRTY_PIXEL;
}

#endif
