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
        mBlendType = GSGFX_BLEND_NONE;
        mBlendSrc = GSGFX_BLEND_ONE;
        mBlendDst = GSGFX_BLEND_ONE;
        mBlendLogic = GSGFX_LOGIC_NOOP;
    } else {
        if (selectPass == true) {
            SetRenderPass(GSGFX_LAYER_PASS_XLU);
        }
        mBlendType = type;
        mBlendSrc = src;
        mBlendDst = dst;
        mBlendLogic = GSGFX_LOGIC_NOOP;
    }
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mGpuFlags |= GSGFX_GPU_BLEND;
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mFlags |= GSGFX_PASS_FLAG_GPU_STATE;
    mPassState[GSGFX_LAYER_PASS_XLU].mGpuFlags |= GSGFX_GPU_BLEND;
    mPassState[GSGFX_LAYER_PASS_XLU].mFlags |= GSGFX_PASS_FLAG_GPU_STATE;
}

inline void GSgfxLayer::blendMode(GSgfxBlendType type, GSgfxBlendFactor src,
                                  GSgfxBlendFactor dst, GSgfxLogicOp logic, bool selectPass)
{
    if (type == GSGFX_BLEND_NONE) {
        if (selectPass == true) {
            SetRenderPass(GSGFX_LAYER_PASS_OPAQUE);
        }
        mBlendType = GSGFX_BLEND_NONE;
        mBlendSrc = GSGFX_BLEND_ONE;
        mBlendDst = GSGFX_BLEND_ONE;
        mBlendLogic = logic;
    } else {
        if (selectPass == true) {
            SetRenderPass(GSGFX_LAYER_PASS_XLU);
        }
        mBlendType = type;
        mBlendSrc = src;
        mBlendDst = dst;
        mBlendLogic = logic;
    }
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mGpuFlags |= GSGFX_GPU_BLEND;
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mFlags |= GSGFX_PASS_FLAG_GPU_STATE;
    mPassState[GSGFX_LAYER_PASS_XLU].mGpuFlags |= GSGFX_GPU_BLEND;
    mPassState[GSGFX_LAYER_PASS_XLU].mFlags |= GSGFX_PASS_FLAG_GPU_STATE;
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
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mGroupBFlags |= GS_GFX_RASTER_DIRTY_CULL;
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mFlags |= GSGFX_PASS_FLAG_GROUP_B;
    mPassState[GSGFX_LAYER_PASS_XLU].mGroupBFlags |= GS_GFX_RASTER_DIRTY_CULL;
    mPassState[GSGFX_LAYER_PASS_XLU].mFlags |= GSGFX_PASS_FLAG_GROUP_B;
}

inline void GSgfxLayer::alphaCompare(bool enable, GSgfxACmpFunc compare0, u8 reference0,
                                     GSgfxAlphaOp operation, GSgfxACmpFunc compare1, u8 reference1)
{
    if (enable == true) {
        mAlphaCompareFunction0 = compare0;
        mAlphaCompareReference0 = reference0;
        mAlphaCompareOperation = operation;
        mAlphaCompareFunction1 = compare1;
        mAlphaCompareReference1 = reference1;
        mDepthCompareBeforeTexture = false;
    } else {
        mAlphaCompareFunction0 = GSGFX_A_COMPARE_ALWAYS;
        mAlphaCompareReference0 = 0;
        mAlphaCompareOperation = GSGFX_ALPHA_AND;
        mAlphaCompareFunction1 = GSGFX_A_COMPARE_ALWAYS;
        mAlphaCompareReference1 = 0;
        mDepthCompareBeforeTexture = true;
    }
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mGpuFlags |= GSGFX_GPU_ALPHA_COMPARE;
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mFlags |= GSGFX_PASS_FLAG_GPU_STATE;
    mPassState[GSGFX_LAYER_PASS_XLU].mGpuFlags |= GSGFX_GPU_ALPHA_COMPARE;
    mPassState[GSGFX_LAYER_PASS_XLU].mFlags |= GSGFX_PASS_FLAG_GPU_STATE;
}

inline void GSgfxLayer::zCompare(bool enable, GSgfxZCmpFunc function)
{
    if (enable == true) {
        mDepthCompareEnabled = true;
    } else {
        mDepthCompareEnabled = false;
    }
    mDepthCompareFunction = function;
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mGpuFlags |= GSGFX_GPU_Z_COMPARE;
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mFlags |= GSGFX_PASS_FLAG_GPU_STATE;
    mPassState[GSGFX_LAYER_PASS_XLU].mGpuFlags |= GSGFX_GPU_Z_COMPARE;
    mPassState[GSGFX_LAYER_PASS_XLU].mFlags |= GSGFX_PASS_FLAG_GPU_STATE;
}

inline void GSgfxLayer::pixelMode(bool colorUpdate, bool alphaUpdate, bool depthUpdate)
{
    if (colorUpdate == true) {
        mColorUpdateEnabled = true;
    } else {
        mColorUpdateEnabled = false;
    }
    if (alphaUpdate == true) {
        mAlphaUpdateEnabled = true;
    } else {
        mAlphaUpdateEnabled = false;
    }
    if (depthUpdate == true) {
        mDepthUpdateEnabled = true;
    } else {
        mDepthUpdateEnabled = false;
    }
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mGpuFlags |= GSGFX_GPU_PIXEL_MODE;
    mPassState[GSGFX_LAYER_PASS_OPAQUE].mFlags |= GSGFX_PASS_FLAG_GPU_STATE;
    mPassState[GSGFX_LAYER_PASS_XLU].mGpuFlags |= GSGFX_GPU_PIXEL_MODE;
    mPassState[GSGFX_LAYER_PASS_XLU].mFlags |= GSGFX_PASS_FLAG_GPU_STATE;
}

#endif
