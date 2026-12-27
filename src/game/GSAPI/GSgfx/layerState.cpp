#include <GSgfx.h>
#include <GSgfxGCWrite.h>
#include <GSgfxVideo.h>
#include <GStexture.h>
#include <dolphin/base/PPCArch.h>
#include <dolphin/gx/GXBump.h>
#include <dolphin/gx/GXFifo.h>
#include <dolphin/gx/GXManage.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXTexture.h>
#include <dolphin/gx/GXCommandList.h>
#include <dolphin/gx/GXTransform.h>
#include <dolphin/gx/GXVert.h>
#include <dolphin/gd/GDLight.h>
#include <dolphin/gd/GDTransform.h>
#include <dolphin/mtx.h>
#include <dolphin/os/OSCache.h>
#include <dolphin/os/OSFastCast.h>
#include <string.h>

extern "C" {
u8 *_layerStateLastHWState;
u32 _foo;
}

static const int GSGFX_RASTER_ORIGIN = 342;

static const int GSGFX_TEV_BIAS_COMPARE = GX_MAX_TEVBIAS;

static inline GScolor DefaultUntexturedColor()
{
    const GScolor color = {(128U << 24) | (128U << 16) | (128U << 8) | 128U};
    return color;
}

static inline u32 colorWord(const GXColor &color) { return *reinterpret_cast<const u32 *>(&color); }

static inline void WriteXFHeader(u16 countMinusOne, u16 reg)
{
    GXWGFifo.u8 = GX_LOAD_XF_REG;
    GXWGFifo.u16 = countMinusOne;
    GXWGFifo.u16 = reg;
}

static inline void WriteXFColor(u16 reg, const GXColor &color)
{
    WriteXFHeader(0, reg);
    GXWGFifo.u32 = (u32(color.r) << 24) | (u32(color.g) << 16) | (u32(color.b) << 8) | color.a;
}

static inline void GSgfx_GCWriteTevIndirect(GXTevStageID stage, u8 ind, u8 fmt, u8 bias, u8 matrix, u8 s, u8 t, GXBool addPrev, GXBool utcLod, u16 alpha)
{
    gsgfxState->gx.bpTevIndirect[stage].indStage = ind;
    gsgfxState->gx.bpTevIndirect[stage].format = fmt;
    gsgfxState->gx.bpTevIndirect[stage].bias = bias;
    gsgfxState->gx.bpTevIndirect[stage].alpha = alpha;
    gsgfxState->gx.bpTevIndirect[stage].matrix = matrix;
    gsgfxState->gx.bpTevIndirect[stage].wrapS = s;
    gsgfxState->gx.bpTevIndirect[stage].wrapT = t;
    gsgfxState->gx.bpTevIndirect[stage].utcLod = utcLod;
    gsgfxState->gx.bpTevIndirect[stage].addPrev = addPrev;
    gsgfxState->gx.tevIndirectDirty |= 1UL << stage;
    gsgfxState->gx.tevIndirectMode[stage] = GSGFX_TEV_MODE_INDIRECT;
}

namespace {

union RenderBPCommand {
    u32 word;
    struct { u32 address : 8, data : 24; } fields;
};

enum GSgfxBPRegister {
    GSGFX_BP_INDIRECT_MASK = 15,
    GSGFX_BP_TEXTURE_PRELOAD_MODE = 99,
    GSGFX_BP_TEXTURE_INVALIDATE = 102
};

enum GSgfxTextureInvalidateBank {
    GSGFX_TEXTURE_INVALIDATE_BANK0 = 0x1000,
    GSGFX_TEXTURE_INVALIDATE_BANK1 = 0x1100
};

static inline void LoadFixedMatrices(GSgfxLayer *layer)
{
    GSgfxMatrixStackEntry *entry = layer->mMatrixStack->mCurrentEntry;
    GSgfxPassState &pass = layer->mPassState[layer->mCurrentPass];
    if ((entry->mFlags & GS_MATRIX_INVERSE_TRANSPOSE_DIRTY) || entry != pass.mLoadedMatrix) {
        GXLoadPosMtxImm(entry->mMatrix.m, GX_PNMTX9);
        GSgfxMatrixStack *stack = layer->mMatrixStack;
        entry = stack->mCurrentEntry;
        if (entry->mFlags & GS_MATRIX_INVERSE_TRANSPOSE_DIRTY) {
            PSMTXInvXpose(entry->mMatrix.sdk(), entry->mInverseTranspose.sdk());
            stack->mCurrentEntry->mFlags &= ~GS_MATRIX_INVERSE_TRANSPOSE_DIRTY;
        }
        GXLoadNrmMtxImm(stack->mCurrentEntry->mInverseTranspose.sdk(), GX_PNMTX9);
        pass.mLoadedMatrix = layer->mMatrixStack->mCurrentEntry;
    }
    if (!pass.mFixedMatrixIndexSet) {
        gsgfxState->gx.cpMatrixIndexA.positionNormal = GX_PNMTX9;
        gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_MATRIX_INDEX_A;
        pass.mFixedMatrixIndexSet = 1;
    }
}

static inline void LoadPassLights(GSgfxLayer *layer)
{
    GSgfxRenderState &state = layer->mRenderState;
    GSgfxPassState &pass = layer->mPassState[layer->mCurrentPass];
    if ((pass.mFlags & GS_GFX_DIRTY_CHANNELS) && (pass.mLightFlags & GSGFX_LIGHT_STATE_LIGHTS)) {
        const u8 count = state.mLightCount;
        for (u8 i = 0; i < count; ++i)
            state.mLights[i]->Load(i);
        pass.mLightFlags &= ~GSGFX_LIGHT_STATE_LIGHTS;
    }
}

static inline void LoadPassTextures(GSgfxLayer *layer)
{
    GSgfxPassState &pass = layer->mPassState[layer->mCurrentPass];
    if (pass.mTextureState && layer->mRenderState.mTexGenCount) {
        GStexture *tex;
        for (int i = 0; i < GX_MAX_TEXMAP; ++i) {
            if (pass.mTextureState & (1U << i)) {
                tex = pass.mTextures[i];
                if (tex->mXsize == 0 || tex->mYsize == 0)
                    ++_foo;
                if (tex->mTlut != 0) {
                    GXInitTexObjTlut(&tex->mTexObj, i);
                    GSgfx_GCWriteLoadTlut(&tex->mTlutObj, i);
                }
                GSgfx_GCWriteLoadTexObj(&tex->mTexObj, GXTexMapID(i));
                tex->mStateDirty = 0;
            }
        }
        pass.mTextureState = 0;
    }
}

} // namespace

static inline void UploadFogColor(GScolor color)
{
    if (reinterpret_cast<const u32 &>(gsgfxState->gx.fogColor) != color.rgba || gsgfxState->gx.fogColorDirty == 1) {
        GScolor fog = color;
        gsgfxState->gx.bpFogColor.red = fog.channels.r;
        gsgfxState->gx.bpFogColor.green = fog.channels.g;
        gsgfxState->gx.bpFogColor.blue = fog.channels.b;
        gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_FOG_COLOR;
        *(u32 *)&gsgfxState->gx.fogColor = fog.rgba;
        gsgfxState->gx.fogColorDirty = 0;
    }
}

static const u32 TevSignedColorMask = (1U << 11) - 1;

static inline void UploadRegColor(const GSgfxTunitColor *regColor, GXTevRegID reg)
{
    const u32 regMask = 1U << reg;
    if (regColor->signedFormat == 0) {
        GScolor color = regColor->value.color;
        gsgfxState->gx.bpRegColorRA[reg].low = color.channels.r;
        gsgfxState->gx.bpRegColorRA[reg].high = color.channels.a;
        gsgfxState->gx.bpRegColorBG[reg].low = color.channels.b;
        gsgfxState->gx.bpRegColorBG[reg].high = color.channels.g;
        gsgfxState->gx.regColorDirty |= regMask;
    } else {
        GXColorS10 signedColor = regColor->value.signedColor;
        gsgfxState->gx.bpRegColorRA[reg].low = signedColor.r;
        gsgfxState->gx.bpRegColorRA[reg].high = signedColor.a & TevSignedColorMask;
        gsgfxState->gx.bpRegColorBG[reg].low = signedColor.b & TevSignedColorMask;
        gsgfxState->gx.bpRegColorBG[reg].high = signedColor.g & TevSignedColorMask;
        gsgfxState->gx.regColorDirty |= regMask;
    }
}

static inline void UploadZMode(GSgfxRenderState *renderState, GXCompare depthCompareFunction, u8 depthCompareEnabled)
{
    u8 depthUpdateEnabled = renderState->mDepthUpdateEnabled;

    if (gsgfxState->gx.depthCompareEnabled != depthCompareEnabled ||
        gsgfxState->gx.depthCompareFunction != depthCompareFunction ||
        gsgfxState->gx.depthUpdateEnabled != depthUpdateEnabled) {
        gsgfxState->gx.bpZMode.compareEnable = depthCompareEnabled;
        gsgfxState->gx.bpZMode.compareFunc = depthCompareFunction;
        gsgfxState->gx.bpZMode.updateEnable = depthUpdateEnabled;
        gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_Z_MODE;
        gsgfxState->gx.depthCompareEnabled = depthCompareEnabled;
        gsgfxState->gx.depthCompareFunction = depthCompareFunction;
        gsgfxState->gx.depthUpdateEnabled = depthUpdateEnabled;
    }
}

static inline void UploadTexCoordOffsets(u32 coord, u8 lineOffset, u8 pointOffset)
{
    if (gsgfxState->gx.texCoordOffsets[coord].lineOffset != lineOffset ||
        gsgfxState->gx.texCoordOffsets[coord].pointOffset != pointOffset) {
        gsgfxState->gx.bpTexCoordScaleS[coord].lineOffset = lineOffset;
        gsgfxState->gx.bpTexCoordScaleS[coord].pointOffset = pointOffset;
        gsgfxState->gx.texCoordDirty |= 1UL << coord;
        gsgfxState->gx.texCoordOffsets[coord].lineOffset = lineOffset;
        gsgfxState->gx.texCoordOffsets[coord].pointOffset = pointOffset;
    }
}

static inline s32 GetTunitKColorSel(const GSgfxRenderState* state, int stage)
{
    return state->mTunitKColorSel[stage];
}

static inline bool IsCachedKColorSel(const GSgfxGXState& gx, u32 stage, s32 select)
{
    return gx.kColorSel[stage] == select;
}

static inline void SetCachedKColorSel(GSgfxGXState& gx, u32 stage, s32 select)
{
    gx.kColorSel[stage] = select;
}

static inline bool IsCachedKAlphaSel(const GSgfxGXState& gx, u32 stage, s32 select)
{
    return gx.kAlphaSel[stage] == select;
}

static inline void SetCachedKAlphaSel(GSgfxGXState& gx, u32 stage, s32 select)
{
    gx.kAlphaSel[stage] = select;
}

static inline void UploadSwapMode(GXTevStageID stage, GXTevSwapSel raster, GXTevSwapSel texture)
{
    if (gsgfxState->gx.swapMode[stage].raster != raster || gsgfxState->gx.swapMode[stage].texture != texture) {
        gsgfxState->gx.bpTevAlpha[stage].rasterSwap = raster;
        gsgfxState->gx.bpTevAlpha[stage].textureSwap = texture;
        gsgfxState->gx.tevAlphaDirty |= 1UL << stage;
        gsgfxState->gx.swapMode[stage].raster = raster;
        gsgfxState->gx.swapMode[stage].texture = texture;
    }
}

void GSgfxLayer::FlushState()
{
    SetupFifo();
    SetupRenderState();
    GSgfxLayerUpdateActiveFifoStats();
}

void GSgfxLayer::InvalidateState()
{
    if (GSgfxRenderModuleIsRendering() == true)
        GXFlush();

    memset(&mPassState[GSGFX_LAYER_PASS_OPAQUE], 0, sizeof(GSgfxPassState));
    memset(&mPassState[GSGFX_LAYER_PASS_XLU], 0, sizeof(GSgfxPassState));
    mRenderFlags |= GSGFX_RENDER_FLAG_INVALIDATE_STATE;
}

void GSgfxLayer::setRenderStateAndSelect(GSgfxVF *format)
{
    setRenderState(format);
    mVertexFormat = format;
}

void GSgfxLayer::setRenderState(GSgfxVF *format)
{
    u8 colorCount = GSgfxVFGetColorCount(format);
    u8 textureCount = GSgfxVFGetTextureCount(format);
    bool lighting = false;

    if (GSgfxVFHasElement(format, GX_VA_NRM) || GSgfxVFHasElement(format, GX_VA_NBT))
        lighting = true;

    if (colorCount == 0)
        setRenderState(false, textureCount, lighting);
    else
        setRenderState(true, textureCount, lighting);
}

void GSgfxLayer::setRenderState(bool vertexColor, u8 textureCount, bool lighting)
{
    if (lighting)
        return;

    if (!vertexColor) {
        if (textureCount == 0)
            renderState_NL_NVC_NT();
        else
            renderState_NL_NVC_T(textureCount);
    } else if (textureCount == 0) {
        cunitCount(1);
        tgenCount(0);
        tunitCount(1);
        indTexCount(0);
        cunitChannelGen(GX_COLOR0, GSGFX_CUNIT_COLOR_AND_ALPHA, GSGFX_CUNIT_REGISTER,
                        GSGFX_CUNIT_VERTEX_COLOR, 0, NULL, GSGFX_LIGHT_DIFFUSE, GSGFX_DIFFUSE_NONE);
        tunitMapping(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GSGFX_TUNIT_CHANNEL_COLOR0A);
        tunitFunc(GX_TEVSTAGE0, GS_GFX_TUNIT_COLOR_REPLACE);
        tunitSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
    } else {
        renderState_NL_VC_T(textureCount);
    }
}

void GSgfxLayer::ResetVertexFormat(GSgfxVF *format)
{
    const unsigned int passCount = sizeof(mPassState) / sizeof(mPassState[0]);
    GSgfxPassState *pass = mPassState;

    if (format == mVertexFormat)
        mVertexFormat = NULL;

    for (unsigned int passIndex = 0; passIndex < passCount; ++passIndex, ++pass) {
        if (pass->mLoadedVtxDesc == format)
            pass->mLoadedVtxDesc = NULL;

        for (int slot = 0; slot < GX_MAX_VTXFMT; ++slot) {
            if (pass->mLoadedVtxFmt[slot] == format)
                pass->mLoadedVtxFmt[slot] = NULL;
        }
    }
}

void GSgfxLayer::SetupGPUState(void)
{
    GSgfxRenderState *renderState;
    GSgfxPassState *pass = &mPassState[mCurrentPass];
    int i;

    if (pass->mFlags == 0)
        return;

    renderState = &mRenderState;
    if (pass->mFlags & GS_GFX_DIRTY_GEOMETRY) {
        if (pass->mGeometryFlags & GSGFX_GEOMETRY_TEXGEN_COUNT) {
            u8 texGenCount = renderState->mTexGenCount;
            if (gsgfxState->gx.texGenCount != texGenCount) {
                gsgfxState->gx.bpGenMode.texGenCount = texGenCount;
                gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_TEXGEN_COUNT | GSGFX_BP_DIRTY_GEN_MODE;
                gsgfxState->gx.texGenCount = texGenCount;
            }
        }

        if (pass->mTexGenFlags != 0) {
            for (int j = 0; j < renderState->mTexGenCount; ++j) {
                if (pass->mTexGenFlags & (1 << j)) {
                    GSgfxTexGenState *gen = &renderState->mTexGen[j];
                    if (gen->mLight != 0)
                        gen->mFunction =
                            (GSgfxTgenFunc)(gen->mLight->mSlot + GS_GFX_TGEN_BUMP0);
                    u32 postMatrix = gen->mPostMatrix;
                    bool normalize = gen->mNormalize;
                    u32 matrix = gen->mMatrix;
                    GXTexGenSrc source = (GXTexGenSrc)gen->mSource;
                    GXTexGenType function = (GXTexGenType)gen->mFunction;

                    const u32 coord = j;
                    if (gsgfxState->gx.texGen[coord].function != function ||
                        gsgfxState->gx.texGen[coord].source != source ||
                        gsgfxState->gx.texGen[coord].matrix != matrix ||
                        gsgfxState->gx.texGen[coord].normalize != normalize ||
                        gsgfxState->gx.texGen[coord].postMatrix != postMatrix) {
                        GSgfx_GCWriteTexCoordGen((GXTexCoordID)j, function, source, matrix, normalize, postMatrix);
                    }
                }
            }
            pass->mTexGenFlags = 0;
        }

        if (pass->mGeometryFlags & GSGFX_GEOMETRY_LINE_WIDTH) {
            u8 lineWidth = renderState->mLineWidth;
            GXTexOffset lineOffset = renderState->mLineWidthTexOffset;
            if (gsgfxState->gx.lineWidth != lineWidth || gsgfxState->gx.lineWidthTexOffset != lineOffset) {
                gsgfxState->gx.bpLinePointSize.lineWidth = lineWidth;
                gsgfxState->gx.bpLinePointSize.lineOffset = lineOffset;
                gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_LINE_POINT_SIZE;
                gsgfxState->gx.lineWidth = lineWidth;
                gsgfxState->gx.lineWidthTexOffset = lineOffset;
            }
        }

        if (pass->mGeometryFlags & GSGFX_GEOMETRY_POINT_SIZE) {
            u8 pointSize = renderState->mPointSize;
            GXTexOffset pointOffset = renderState->mPointSizeTexOffset;
            if (gsgfxState->gx.pointSize != pointSize || gsgfxState->gx.pointSizeTexOffset != pointOffset) {
                gsgfxState->gx.bpLinePointSize.pointSize = pointSize;
                gsgfxState->gx.bpLinePointSize.pointOffset = pointOffset;
                gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_LINE_POINT_SIZE;
                gsgfxState->gx.pointSize = pointSize;
                gsgfxState->gx.pointSizeTexOffset = pointOffset;
            }
        }

        if (pass->mTexCoordOffsetFlags != 0) {
            for (int i = 0; i < renderState->mTexGenCount; ++i) {
                if (pass->mTexCoordOffsetFlags & (1 << i)) {
                    UploadTexCoordOffsets(i, renderState->mTexCoordOffsets[i].lineOffset,
                                          renderState->mTexCoordOffsets[i].pointOffset);
                }
            }
            pass->mTexCoordOffsetFlags = 0;
        }

        if (pass->mGeometryFlags & GSGFX_GEOMETRY_PROJECTION) {
            GSgfx_GCSetProjection((GXProjectionType)renderState->mProjectionState.mType,
                                  renderState->mProjectionState.mParameters);
        }
        pass->mGeometryFlags = 0;
    }

    if (pass->mFlags & GS_GFX_DIRTY_RASTER) {
        if (pass->mRasterFlags & GS_GFX_RASTER_DIRTY_COPLANAR) {
            u8 coplanarEnabled = renderState->mCoplanarEnabled;
            if (gsgfxState->gx.coplanarEnabled != coplanarEnabled) {
                gsgfxState->gx.bpGenMode.coplanar = coplanarEnabled;
                gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_GEN_MODE;
                gsgfxState->gx.coplanarEnabled = coplanarEnabled;
            }
        }

        if (pass->mRasterFlags & GS_GFX_RASTER_DIRTY_CULL) {
            if (gsgfxState->gx.cullMode != renderState->mCullMode)
                GSgfx_GCWriteCullMode(renderState->mCullMode);
        }

        if (pass->mRasterFlags & GS_GFX_RASTER_DIRTY_CLIP) {
            GSgfxClipMode clipMode = renderState->mClipMode;
            if (gsgfxState->gx.clipModeShadow != clipMode) {
                gsgfxState->gx.clipMode = clipMode;
                gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_CLIP_MODE;
                gsgfxState->gx.clipModeShadow = clipMode;
            }
        }

        if (pass->mRasterFlags & GS_GFX_RASTER_DIRTY_SCISSOR) {
            GSgfx_GCSetScissor(renderState->mProjectionState.mScissorLeft,
                               renderState->mProjectionState.mScissorTop,
                               renderState->mProjectionState.mScissorWidth,
                               renderState->mProjectionState.mScissorHeight, 0, 0);
        }

        if (pass->mRasterFlags & GS_GFX_RASTER_DIRTY_VIEWPORT) {
            GSgfxVideoSetViewport(renderState->mProjectionState.mViewportLeft,
                                  renderState->mProjectionState.mViewportTop,
                                  renderState->mProjectionState.mViewportCentreX,
                                  renderState->mProjectionState.mViewportCentreY, false);
        }
        pass->mRasterFlags = 0;
    }

    if (pass->mFlags & GS_GFX_DIRTY_CHANNELS) {
        if (pass->mLightFlags & GSGFX_LIGHT_STATE_CHANNEL_COUNT) {
            u8 chanCount = renderState->mCunitCount;
            if (gsgfxState->gx.chanCount != chanCount) {
                gsgfxState->gx.bpGenMode.channelCount = chanCount;
                gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_CHANNEL_COUNT | GSGFX_BP_DIRTY_GEN_MODE;
                gsgfxState->gx.chanCount = chanCount;
            }
        }

        if (pass->mChannelFlags != 0) {
            const int channelCount = sizeof(renderState->mChannels) / sizeof(renderState->mChannels[0]);
            for (i = 0; i < channelCount; ++i) {
                if (pass->mChannelFlags & (1 << i)) {
                    GSgfxChannelState *channel = &renderState->mChannels[i];
                    if (channel->mLightingEnabled != 0) {
                        u8 j;
                        GSgfxLight **lights;
                        u32 lightMask;
                        GSgfxLightType lightType = channel->mLightType;
                        lights = channel->mLights;
                        lightMask = 0;
                        while (*lights != 0) {
                            GSgfxLight *light = *lights;
                            for (j = 0; j < sizeof(channel->mLights) / sizeof(channel->mLights[0]); ++j) {
                                if (lightType == light->mType ||
                                    (lightType == GSGFX_LIGHT_DIFFUSE && light->mType == GSGFX_LIGHT_SPOT))
                                    lightMask |= GX_LIGHT0 << light->mSlot;
                            }
                            ++lights;
                        }
                        channel->mLightMask = lightMask;
                    } else {
                        channel->mLightMask = 0;
                    }
                    GSgfx_GCSetChanCtrl((GXChannelID)i, channel->mLightingEnabled,
                                        (GXColorSrc)channel->mAmbientSource,
                                        (GXColorSrc)channel->mMaterialSource,
                                        channel->mLightMask,
                                        (GXDiffuseFn)channel->mDiffuseFunction,
                                        (GXAttnFn)channel->mLightType);
                }
            }
            pass->mChannelFlags = 0;
        }

        if (pass->mAmbientFlags != 0) {
            for (i = 0; i < renderState->mCunitCount; ++i) {
                if (pass->mAmbientFlags & (1 << i)) {
                    GSgfx_GCSetAmbColor((GXChannelID)(i + GX_COLOR0A0), renderState->mAmbientColor[i].channels);
                }
            }
            pass->mAmbientFlags = 0;
        }

        if (pass->mMaterialFlags != 0) {
            for (i = 0; i < renderState->mCunitCount; ++i) {
                if (pass->mMaterialFlags & (1 << i)) {
                    GSgfx_GCSetMatColor((GXChannelID)(i + GX_COLOR0A0), renderState->mMaterialColor[i].channels);
                }
            }
            pass->mMaterialFlags = 0;
        }
        pass->mLightFlags = 0;
    }

    if (pass->mFlags & GS_GFX_DIRTY_TEV) {
        if (pass->mTunitCountFlags & GSGFX_TUNIT_COUNT_DIRTY) {
            if (gsgfxState->gx.tevStageCount != renderState->mTunitCount) {
                u8 tevStageCount = renderState->mTunitCount;
                gsgfxState->gx.bpGenMode.tevStageCount = tevStageCount - 1;
                gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_GEN_MODE;
                gsgfxState->gx.tevStageCount = tevStageCount;
            }
        }

        if (pass->mTunitOrderFlags != 0) {
            for (i = 0; i < renderState->mTunitCount; ++i) {
                if (pass->mTunitOrderFlags & (1 << i)) {
                    GSgfx_GCSetTevOrder((GXTevStageID)i, renderState->mTunitOrder[i].texCoord,
                                        renderState->mTunitOrder[i].texMap, renderState->mTunitOrder[i].channel);
                }
            }
            pass->mTunitOrderFlags = 0;
        }

        if (pass->mColorInputFlags != 0) {
            for (i = 0; i < renderState->mTunitCount; ++i) {
                if (pass->mColorInputFlags & (1 << i)) {
                    GSgfx_GCSetTevColorIn((GXTevStageID)i, (GXTevColorArg)renderState->mTunitColorInputs[i].a,
                                          (GXTevColorArg)renderState->mTunitColorInputs[i].b, (GXTevColorArg)renderState->mTunitColorInputs[i].c,
                                          (GXTevColorArg)renderState->mTunitColorInputs[i].d);
                }
            }
            pass->mColorInputFlags = 0;
        }

        if (pass->mAlphaInputFlags != 0) {
            for (i = 0; i < renderState->mTunitCount; ++i) {
                if (pass->mAlphaInputFlags & (1 << i)) {
                    GSgfx_GCSetTevAlphaIn((GXTevStageID)i, (GXTevAlphaArg)renderState->mTunitAlphaInputs[i].a,
                                          (GXTevAlphaArg)renderState->mTunitAlphaInputs[i].b, (GXTevAlphaArg)renderState->mTunitAlphaInputs[i].c,
                                          (GXTevAlphaArg)renderState->mTunitAlphaInputs[i].d);
                }
            }
            pass->mAlphaInputFlags = 0;
        }

        if (pass->mColorOpFlags != 0) {
            for (i = 0; i < renderState->mTunitCount; ++i) {
                if (pass->mColorOpFlags & (1 << i)) {
                    GSgfx_GCSetTevColorOp((GXTevStageID)i, (GXTevOp)renderState->mTunitColorOp[i].operation,
                                          (GXTevBias)renderState->mTunitColorOp[i].bias, (GXTevScale)renderState->mTunitColorOp[i].scale,
                                          renderState->mTunitColorOp[i].clamp, (GXTevRegID)renderState->mTunitColorOp[i].output);
                }
            }
            pass->mColorOpFlags = 0;
        }

        if (pass->mAlphaOpFlags != 0) {
            for (i = 0; i < renderState->mTunitCount; ++i) {
                if (pass->mAlphaOpFlags & (1 << i)) {
                    GSgfx_GCSetTevAlphaOp((GXTevStageID)i, (GXTevOp)renderState->mTunitAlphaOp[i].operation,
                                          (GXTevBias)renderState->mTunitAlphaOp[i].bias, (GXTevScale)renderState->mTunitAlphaOp[i].scale,
                                          renderState->mTunitAlphaOp[i].clamp, (GXTevRegID)renderState->mTunitAlphaOp[i].output);
                }
            }
            pass->mAlphaOpFlags = 0;
        }

        if (pass->mRegColorFlags != 0) {
            for (int i = 0; i < GX_MAX_TEVREG; ++i) {
                if (pass->mRegColorFlags & (1 << i)) {
                    const GSgfxTunitColor *regColor = &renderState->mTunitRegColor[i];
                    UploadRegColor(regColor, (GXTevRegID)i);
                }
            }
            pass->mRegColorFlags = 0;
        }

        if (pass->mIndirectOperationFlags != 0) {
            const int operationCount = sizeof(renderState->mTevIndirectOps) / sizeof(renderState->mTevIndirectOps[0]);
            for (i = 0; i < operationCount; ++i) {
                if (pass->mIndirectOperationFlags & (1 << i)) {
                    GSgfxIndOperation *operation = &renderState->mTevIndirectOps[i];
                    switch (operation->mKind) {
                    case GSGFX_INDIRECT_DIRECT:
                        GSgfx_GCSetTevDirect((GXTevStageID)i);
                        break;
                    case GSGFX_INDIRECT_INDIRECT:
                        GSgfx_GCSetTevIndirect((GXTevStageID)i, (GXIndTexStageID)operation->args.indirect.stage,
                                               operation->args.indirect.format, operation->args.indirect.bias,
                                               operation->args.indirect.matrix, operation->args.indirect.wrapS,
                                               operation->args.indirect.wrapT, (GXBool)operation->args.indirect.addPrevious,
                                               operation->args.indirect.useOriginalLOD, operation->args.indirect.alpha);
                        break;
                    case GSGFX_INDIRECT_WARP:
                        GSgfx_GCSetTevIndWarp((GXTevStageID)i, operation->args.warp.stage,
                                              (GXBool)operation->args.warp.signedOffset,
                                              (GXBool)operation->args.warp.replaceMode, operation->args.warp.matrix);
                        break;
                    case GSGFX_INDIRECT_TILE:
                        GSgfx_GCWriteTevIndTile((GXTevStageID)i, (GXIndTexStageID)operation->args.tile.stage,
                                                operation->args.tile.sizeS, operation->args.tile.sizeT,
                                                operation->args.tile.spacingS, operation->args.tile.spacingT,
                                                operation->args.tile.format, operation->args.tile.matrix,
                                                operation->args.tile.bias, operation->args.tile.alpha);
                        break;
                    case GSGFX_INDIRECT_BUMP_ST:
                        GSgfx_GCWriteTevIndBumpST((GXTevStageID)i, (GXIndTexStageID)operation->args.bump.stage,
                                                  operation->args.bump.matrix);
                        break;
                    case GSGFX_INDIRECT_BUMP_XYZ:
                        GSgfx_GCSetTevIndBumpXYZ((GXTevStageID)i, (GXIndTexStageID)operation->args.bump.stage,
                                                 operation->args.bump.matrix);
                        break;
                    case GSGFX_INDIRECT_REPEAT:
                        GSgfx_GCSetTevIndRepeat((GXTevStageID)i);
                        break;
                    }
                }
            }
            pass->mIndirectOperationFlags = 0;
        }
        pass->mTunitCountFlags = 0;
    }

    if (pass->mFlags & GS_GFX_DIRTY_INDIRECT) {
        if (pass->mIndirectStageFlags & GS_GFX_INDIRECT_DIRTY_COUNT) {
            u8 indStageCount = renderState->mIndirectStageCount;
            if (gsgfxState->gx.indStageCount != indStageCount) {
                gsgfxState->gx.bpGenMode.indStageCount = indStageCount;
                gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_GEN_MODE;
                gsgfxState->gx.indStageCount = indStageCount;
            }
        }

        if (pass->mIndirectOrderFlags != 0) {
            for (i = 0; i < GX_MAX_INDTEXSTAGE; ++i) {
                if (pass->mIndirectOrderFlags & (1 << i)) {
                    GSgfx_GCSetIndTexOrder((GXIndTexStageID)i, renderState->mIndirectOrder[i].coord,
                                           renderState->mIndirectOrder[i].map);
                }
            }
            pass->mIndirectOrderFlags = 0;
        }

        if (pass->mIndirectScaleFlags != 0) {
            for (i = 0; i < GX_MAX_INDTEXSTAGE; ++i) {
                if (pass->mIndirectScaleFlags & (1 << i)) {
                    GSgfx_GCSetIndTexCoordScale((GXIndTexStageID)i, renderState->mIndirectCoordScale[i].scaleS,
                                                renderState->mIndirectCoordScale[i].scaleT);
                }
            }
            pass->mIndirectScaleFlags = 0;
        }
        pass->mIndirectStageFlags = 0;
    }

    if (pass->mFlags & GS_GFX_DIRTY_TEV_KONST) {
        if (pass->mKColorFlags != 0) {
            for (i = 0; i < GX_MAX_KCOLOR; ++i) {
                if (pass->mKColorFlags & (1 << i)) {
                    GSgfx_GCSetTevKColor((GXTevKColorID)i, renderState->mTunitKColor[i].channels);
                }
            }
            pass->mKColorFlags = 0;
        }

        if (pass->mKColorSelFlags != 0) {
            for (int i = 0; i < renderState->mTunitCount; ++i) {
                if (pass->mKColorSelFlags & (1 << i)) {
                    s32 kColorSel = GetTunitKColorSel(renderState, i);
                    if (IsCachedKColorSel(gsgfxState->gx, i, kColorSel))
                        continue;
                    int pair = i >> 1;
                    if ((i & 1) != 0)
                        gsgfxState->gx.bpKSel[pair].colorOdd = kColorSel;
                    else
                        gsgfxState->gx.bpKSel[pair].colorEven = kColorSel;
                    gsgfxState->gx.kselDirty |= 1 << pair;
                    SetCachedKColorSel(gsgfxState->gx, i, kColorSel);
                }
            }
            pass->mKColorSelFlags = 0;
        }

        if (pass->mKAlphaSelFlags != 0) {
            for (int i = 0; i < renderState->mTunitCount; ++i) {
                if (pass->mKAlphaSelFlags & (1 << i)) {
                    s32 kAlphaSel = renderState->mTunitKAlphaSel[i];
                    if (IsCachedKAlphaSel(gsgfxState->gx, i, kAlphaSel))
                        continue;
                    int pair = i >> 1;
                    if ((i & 1) != 0)
                        gsgfxState->gx.bpKSel[pair].alphaOdd = kAlphaSel;
                    else
                        gsgfxState->gx.bpKSel[pair].alphaEven = kAlphaSel;
                    gsgfxState->gx.kselDirty |= 1 << pair;
                    SetCachedKAlphaSel(gsgfxState->gx, i, kAlphaSel);
                }
            }
            pass->mKAlphaSelFlags = 0;
        }
    }

    if (pass->mFlags & GS_GFX_DIRTY_TEV_SWAP) {
        if (pass->mSwapModeFlags != 0) {
            for (int i = 0; i < renderState->mTunitCount; ++i) {
                if (pass->mSwapModeFlags & (1 << i)) {
                    UploadSwapMode((GXTevStageID)i, renderState->mTunitSwapMode[i].raster,
                                   renderState->mTunitSwapMode[i].texture);
                }
            }
            pass->mSwapModeFlags = 0;
        }

        if (pass->mSwapTableFlags != 0) {
            for (i = 0; i < GX_MAX_TEVSWAP; ++i) {
                if (pass->mSwapTableFlags & (1 << i)) {
                    GSgfx_GCSetTevSwapModeTable((GXTevSwapSel)i, renderState->mTunitSwapTable[i].red,
                                                renderState->mTunitSwapTable[i].green,
                                                renderState->mTunitSwapTable[i].blue,
                                                renderState->mTunitSwapTable[i].alpha);
                }
            }
            pass->mSwapTableFlags = 0;
        }
    }

    if (pass->mFlags & GS_GFX_DIRTY_PIXEL) {
        bool depthCompareEnabled = renderState->mDepthCompareEnabled;
        GXCompare depthCompareFunction = (GXCompare)renderState->mDepthCompareFunction;

        if (renderState->mDepthUpdateEnabled == 1 && !depthCompareEnabled) {
            depthCompareEnabled = true;
            depthCompareFunction = GX_ALWAYS;
        }

        if (pass->mGpuFlags & GS_GFX_PIXEL_DIRTY_BLEND) {
            GSgfx_GCSetBlendMode((GXBlendMode)renderState->mBlendType, (GXBlendFactor)renderState->mBlendSrc, (GXBlendFactor)renderState->mBlendDst,
                                 (GXLogicOp)renderState->mBlendLogic);
        }

        if (pass->mGpuFlags & GS_GFX_PIXEL_DIRTY_DESTINATION_ALPHA) {
            u8 destinationAlphaEnabled = renderState->mDestinationAlphaEnabled;
            u8 destinationAlpha = renderState->mDestinationAlpha;

            if (gsgfxState->gx.destinationAlphaEnabled != destinationAlphaEnabled ||
                gsgfxState->gx.destinationAlpha != destinationAlpha) {
                gsgfxState->gx.bpDestinationAlpha.enable = destinationAlphaEnabled;
                gsgfxState->gx.bpDestinationAlpha.alpha = destinationAlpha;
                gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_DEST_ALPHA;
                gsgfxState->gx.destinationAlphaEnabled = destinationAlphaEnabled;
                gsgfxState->gx.destinationAlpha = destinationAlpha;
            }
        }

        if (pass->mGpuFlags & GS_GFX_PIXEL_DIRTY_WRITE_ENABLES) {
            u8 colorUpdateEnabled = renderState->mColorUpdateEnabled;

            if (gsgfxState->gx.colorUpdateEnabled != colorUpdateEnabled) {
                gsgfxState->gx.bpBlend.colorUpdate = colorUpdateEnabled;
                gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_BLEND;
                gsgfxState->gx.colorUpdateEnabled = colorUpdateEnabled;
            }

            u8 alphaUpdateEnabled = renderState->mAlphaUpdateEnabled;

            if (gsgfxState->gx.alphaUpdateEnabled != alphaUpdateEnabled) {
                gsgfxState->gx.bpBlend.alphaUpdate = alphaUpdateEnabled;
                gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_BLEND;
                gsgfxState->gx.alphaUpdateEnabled = alphaUpdateEnabled;
            }

            UploadZMode(renderState, depthCompareFunction, depthCompareEnabled);
        }

        if (pass->mGpuFlags & GS_GFX_PIXEL_DIRTY_DEPTH_COMPARE) {
            UploadZMode(renderState, depthCompareFunction, depthCompareEnabled);
        }

        if (pass->mGpuFlags & GS_GFX_PIXEL_DIRTY_ALPHA_COMPARE) {
            GSgfx_GCSetAlphaCompare((GXCompare)renderState->mAlphaCompareFunction0, renderState->mAlphaCompareReference0,
                                    (GXAlphaOp)renderState->mAlphaCompareOperation, (GXCompare)renderState->mAlphaCompareFunction1,
                                    renderState->mAlphaCompareReference1);
            u8 zCompareBeforeTexture = renderState->mDepthCompareBeforeTexture;

            if (gsgfxState->gx.zCompareBeforeTexture != zCompareBeforeTexture) {
                gsgfxState->gx.bpPEControl.zCompBeforeTexture = zCompareBeforeTexture;
                gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_PE_CONTROL;
                gsgfxState->gx.zCompareBeforeTexture = zCompareBeforeTexture;
            }
        }

        if (pass->mGpuFlags & GS_GFX_PIXEL_DIRTY_DITHER) {
            u8 ditherEnabled = renderState->mDitherEnabled;
            if (gsgfxState->gx.ditherEnabled != ditherEnabled) {
                gsgfxState->gx.bpBlend.dither = ditherEnabled;
                gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_BLEND;
                gsgfxState->gx.ditherEnabled = ditherEnabled;
            }
        }

        if (pass->mGpuFlags & GS_GFX_PIXEL_DIRTY_FOG) {
            GXFogType fogType;
            if (renderState->mFog == 1) {
                fogType = (GXFogType)renderState->mFogType;
                if (fogType == GX_FOG_NONE)
                    renderState->mFog = 0;
            } else {
                fogType = GX_FOG_NONE;
            }
            f32 fogFarZ = renderState->mProjectionFar;
            f32 fogNearZ = renderState->mProjectionNear;
            f32 fogEndZ = renderState->mFogEndZ;
            f32 fogStartZ = renderState->mFogStartZ;
            if (gsgfxState->gx.fogType != fogType || gsgfxState->gx.fogStartZ != fogStartZ ||
                gsgfxState->gx.fogEndZ != fogEndZ || gsgfxState->gx.fogNearZ != fogNearZ ||
                gsgfxState->gx.fogFarZ != fogFarZ) {
                GSgfx_GCWriteFog(fogType, fogStartZ, fogEndZ, fogNearZ, fogFarZ);
            }
            if (fogType != GX_FOG_NONE) {
                UploadFogColor(renderState->mFogColor);
            }
        } else if (pass->mGpuFlags & GS_GFX_PIXEL_DIRTY_FOG_COLOR) {
            UploadFogColor(renderState->mFogColor);
        }

        if (pass->mGpuFlags & GS_GFX_PIXEL_DIRTY_FOG_RANGE_TABLE) {
            Mtx44 matrix = {};
            f32 *viewport = GSgfxVideoGetViewport();

            if (renderState->mProjectionState.mType == GS_PROJECTION_PERSPECTIVE) {
                matrix[0][0] = renderState->mProjectionState.mParameters[0];
                matrix[0][2] = renderState->mProjectionState.mParameters[1];
                matrix[0][3] = 0.0f;
                matrix[1][1] = renderState->mProjectionState.mParameters[2];
                matrix[1][2] = renderState->mProjectionState.mParameters[3];
                matrix[1][3] = 0.0f;
                matrix[2][2] = renderState->mProjectionState.mParameters[4];
                matrix[2][3] = renderState->mProjectionState.mParameters[5];
                matrix[3][2] = -1.0f;
                matrix[3][3] = 0.0f;
            } else {
                matrix[0][0] = renderState->mProjectionState.mParameters[0];
                matrix[0][2] = 0.0f;
                matrix[0][3] = renderState->mProjectionState.mParameters[1];
                matrix[1][1] = renderState->mProjectionState.mParameters[2];
                matrix[1][2] = 0.0f;
                matrix[1][3] = renderState->mProjectionState.mParameters[3];
                matrix[2][2] = renderState->mProjectionState.mParameters[4];
                matrix[2][3] = renderState->mProjectionState.mParameters[5];
                matrix[3][2] = -1.0f;
                matrix[3][3] = 0.0f;
            }

            u16 width;
            OSf32tou16(&viewport[GSGFX_VIEWPORT_WIDTH_INDEX], &width);
            GXInitFogAdjTable(&renderState->mFogRangeTable, width, matrix);
        }

        if (pass->mGpuFlags & GS_GFX_PIXEL_DIRTY_FOG_RANGE_UPLOAD) {
            GSgfx_GCSetFogRangeAdj(renderState->mFogRangeAdj, renderState->mFogRangeCenter, &renderState->mFogRangeTable);
        }
        pass->mGpuFlags = 0;
    }

    pass->mFlags = 0;
}

extern "C" void GSgfx_GCSetFogRangeAdj(GXBool enable, u16 center, GXFogAdjTable* table)
{
    u8 changed;
    if (gsgfxState->gx.fogRangeEnable != enable || gsgfxState->gx.fogRangeCenter != center) {
        changed = true;
    } else {
        const u32* old = reinterpret_cast<const u32*>(&gsgfxState->gx.fogRangeTable);
        const u32* next = reinterpret_cast<const u32*>(table);
        changed = false;
        for (int i = 0; i < 5; ++i) {
            if (old[i] != next[i]) {
                changed = true;
                break;
            }
        }
    }
    if (changed != 1)
        return;
    gsgfxState->gx.bpFogRange.enable = enable;
    gsgfxState->gx.bpFogRange.center = center + GSGFX_RASTER_ORIGIN;
    gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_FOG_RANGE;
    gsgfxState->gx.fogRangeEnable = enable;
    gsgfxState->gx.fogRangeCenter = center;
    if (enable == GX_TRUE) {
        gsgfxState->gx.bpFogCoeffs[0].even = table->r[0];
        gsgfxState->gx.bpFogCoeffs[0].odd = table->r[1];
        gsgfxState->gx.bpFogCoeffs[1].even = table->r[2];
        gsgfxState->gx.bpFogCoeffs[1].odd = table->r[3];
        gsgfxState->gx.bpFogCoeffs[2].even = table->r[4];
        gsgfxState->gx.bpFogCoeffs[2].odd = table->r[5];
        gsgfxState->gx.bpFogCoeffs[3].even = table->r[6];
        gsgfxState->gx.bpFogCoeffs[3].odd = table->r[7];
        gsgfxState->gx.bpFogCoeffs[4].even = table->r[8];
        gsgfxState->gx.bpFogCoeffs[4].odd = table->r[9];
        gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_FOG_COEFFS;
        u32* dst = reinterpret_cast<u32*>(&gsgfxState->gx.fogRangeTable);
        const u32* src = reinterpret_cast<const u32*>(table);
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        dst[3] = src[3];
        dst[4] = src[4];
    }
}

extern "C" {

void GSgfx_GCSetAlphaCompare(GXCompare c0, u8 r0, GXAlphaOp op, GXCompare c1, u8 r1)
{
    if (gsgfxState->gx.alphaCompare.c0 == c0 && gsgfxState->gx.alphaCompare.r0 == r0 &&
        gsgfxState->gx.alphaCompare.op == op && gsgfxState->gx.alphaCompare.c1 == c1 &&
        gsgfxState->gx.alphaCompare.r1 == r1)
        return;
    gsgfxState->gx.bpAlphaCompare.ref0 = r0;
    gsgfxState->gx.bpAlphaCompare.ref1 = r1;
    gsgfxState->gx.bpAlphaCompare.comp0 = c0;
    gsgfxState->gx.bpAlphaCompare.comp1 = c1;
    gsgfxState->gx.bpAlphaCompare.op = op;
    gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_ALPHA_COMPARE;
    gsgfxState->gx.alphaCompare.c0 = c0;
    gsgfxState->gx.alphaCompare.r0 = r0;
    gsgfxState->gx.alphaCompare.op = op;
    gsgfxState->gx.alphaCompare.c1 = c1;
    gsgfxState->gx.alphaCompare.r1 = r1;
}

void GSgfx_GCSetBlendMode(GXBlendMode mode, GXBlendFactor src, GXBlendFactor dst, GXLogicOp logic)
{
    if (gsgfxState->gx.blend.mode == mode && gsgfxState->gx.blend.src == src &&
        gsgfxState->gx.blend.dst == dst && gsgfxState->gx.blend.logic == logic)
        return;
    gsgfxState->gx.bpBlend.blendEnable = mode == GX_BM_BLEND || mode == GX_BM_SUBTRACT;
    gsgfxState->gx.bpBlend.logicEnable = mode == GX_BM_LOGIC;
    gsgfxState->gx.bpBlend.src = src;
    gsgfxState->gx.bpBlend.dst = dst;
    gsgfxState->gx.bpBlend.subtract = mode == GX_BM_SUBTRACT;
    gsgfxState->gx.bpBlend.logic = logic;
    gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_BLEND;
    gsgfxState->gx.blend.mode = mode;
    gsgfxState->gx.blend.src = src;
    gsgfxState->gx.blend.dst = dst;
    gsgfxState->gx.blend.logic = logic;
}

void GSgfx_GCSetTevSwapModeTable(GXTevSwapSel table, GXTevColorChan r, GXTevColorChan g,
                                GXTevColorChan b, GXTevColorChan a)
{
    const TevSwapShadow* swaps = gsgfxState->gx.tevSwap;
    const TevSwapShadow& current = swaps[int(table)];
    if (current.r == r && current.g == g && current.b == b && current.a == a)
        return;
    const int rg = int(table) * 2;
    const int ba = (table << 1) + 1;
    gsgfxState->gx.bpKSel[rg].swap0 = r;
    gsgfxState->gx.bpKSel[rg].swap1 = g;
    gsgfxState->gx.bpKSel[table * 2 + 1].swap0 = b;
    gsgfxState->gx.bpKSel[table * 2 + 1].swap1 = a;
    gsgfxState->gx.kselDirty |= 1UL << rg;
    gsgfxState->gx.kselDirty |= 1UL << ba;
    gsgfxState->gx.tevSwap[table].r = r;
    gsgfxState->gx.tevSwap[table].g = g;
    gsgfxState->gx.tevSwap[table].b = b;
    gsgfxState->gx.tevSwap[table].a = a;
}

void GSgfx_GCSetTevKColor(GXTevKColorID id, GXColor color)
{
    const ColorShadow* shadow = &gsgfxState->gx.kColor[int(id)];
    if (colorWord(shadow->color) == colorWord(color) && gsgfxState->gx.kColor[id].invalid != 1)
        return;

    const GXColor components = color;
    gsgfxState->gx.bpKColorRA[id].low = components.r;
    gsgfxState->gx.bpKColorRA[id].high = components.a;
    gsgfxState->gx.bpKColorBG[id].low = components.b;
    gsgfxState->gx.bpKColorBG[id].high = components.g;
    gsgfxState->gx.kColorDirty |= 1UL << id;
    __memcpy(&gsgfxState->gx.kColor[id].color, &components, sizeof(components));
    gsgfxState->gx.kColor[id].invalid = 0;
}

void GSgfx_GCSetIndTexCoordScale(GXIndTexStageID stage, GXIndTexScale s, GXIndTexScale t)
{
    const IndScaleShadow* scales = gsgfxState->gx.indScale;
    const IndScaleShadow& current = scales[int(stage)];
    if (current.s == s && current.t == t)
        return;
    const int pair = int(stage) >> 1;
    if (stage & 1) {
        gsgfxState->gx.bpIndScale[int(stage) >> 1].oddS = s;
        gsgfxState->gx.bpIndScale[int(stage) >> 1].oddT = t;
    } else {
        gsgfxState->gx.bpIndScale[int(stage) >> 1].evenS = s;
        gsgfxState->gx.bpIndScale[int(stage) >> 1].oddT = t;
    }
    gsgfxState->gx.indScaleDirty |= 1UL << pair;
    gsgfxState->gx.indScale[stage].s = s;
    gsgfxState->gx.indScale[stage].t = t;
}

void GSgfx_GCSetIndTexOrder(GXIndTexStageID stage, GXTexCoordID coord, GXTexMapID map)
{
    if (gsgfxState->gx.indOrder[int(stage)].coord == coord && gsgfxState->gx.indOrder[int(stage)].map == map)
        return;
    switch (stage) {
    case GX_INDTEXSTAGE0: gsgfxState->gx.bpIndOrder.map0 = map; gsgfxState->gx.bpIndOrder.coord0 = coord; break;
    case GX_INDTEXSTAGE1: gsgfxState->gx.bpIndOrder.map1 = map; gsgfxState->gx.bpIndOrder.coord1 = coord; break;
    case GX_INDTEXSTAGE2: gsgfxState->gx.bpIndOrder.map2 = map; gsgfxState->gx.bpIndOrder.coord2 = coord; break;
    case GX_INDTEXSTAGE3: gsgfxState->gx.bpIndOrder.map3 = map; gsgfxState->gx.bpIndOrder.coord3 = coord; break;
    }
    gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_IND_ORDER;
    gsgfxState->gx.texCoordDirty |= 1UL << coord;
    gsgfxState->gx.indOrder[stage].coord = coord;
    gsgfxState->gx.indOrder[stage].map = map;
}

void GSgfx_GCSetTevIndRepeat(GXTevStageID stage)
{
    GSgfx_GCWriteTevIndirect(stage, 0, GX_ITF_8, GX_ITB_NONE, GX_ITM_OFF,
                             GX_ITW_0, GX_ITW_0, GX_TRUE, GX_FALSE, GX_ITBA_OFF);
}

void GSgfx_GCSetTevIndBumpXYZ(GXTevStageID stage, GXIndTexStageID ind, GXIndTexMtxID matrix)
{
    gsgfxState->gx.bpTevIndirect[stage].indStage = ind;
    gsgfxState->gx.bpTevIndirect[stage].format = GX_ITF_8;
    gsgfxState->gx.bpTevIndirect[stage].bias = GX_ITB_STU;
    gsgfxState->gx.bpTevIndirect[stage].alpha = GX_ITBA_OFF;
    gsgfxState->gx.bpTevIndirect[stage].matrix = matrix;
    gsgfxState->gx.bpTevIndirect[stage].wrapS = GX_ITW_OFF;
    gsgfxState->gx.bpTevIndirect[stage].wrapT = GX_ITW_OFF;
    gsgfxState->gx.bpTevIndirect[stage].utcLod = GX_FALSE;
    gsgfxState->gx.bpTevIndirect[stage].addPrev = GX_FALSE;
    gsgfxState->gx.tevIndirectDirty |= 1UL << stage;
    gsgfxState->gx.tevIndirectMode[stage] = GSGFX_TEV_MODE_INDIRECT;
}

void GSgfx_GCSetTevIndWarp(GXTevStageID stage, u8 ind, GXBool signedOffset,
                           GXBool replaceMode, GXIndTexMtxID matrix)
{
    const GXIndTexWrap wrap = replaceMode ? GX_ITW_0 : GX_ITW_OFF;
    const u8 indStage = ind;
    gsgfxState->gx.bpTevIndirect[stage].indStage = indStage;
    gsgfxState->gx.bpTevIndirect[stage].format = GX_ITF_8;
    const GXIndTexBiasSel bias = signedOffset ? GX_ITB_STU : GX_ITB_NONE;
    gsgfxState->gx.bpTevIndirect[stage].bias = bias;
    gsgfxState->gx.bpTevIndirect[stage].alpha = GX_ITBA_OFF;
    gsgfxState->gx.bpTevIndirect[stage].matrix = matrix;
    gsgfxState->gx.bpTevIndirect[stage].wrapS = wrap;
    gsgfxState->gx.bpTevIndirect[stage].wrapT = wrap;
    gsgfxState->gx.bpTevIndirect[stage].utcLod = GX_FALSE;
    gsgfxState->gx.bpTevIndirect[stage].addPrev = GX_FALSE;
    gsgfxState->gx.tevIndirectDirty |= 1UL << stage;
    gsgfxState->gx.tevIndirectMode[stage] = GSGFX_TEV_MODE_INDIRECT;
}

void GSgfx_GCSetTevIndirect(GXTevStageID stage, GXIndTexStageID ind, GXIndTexFormat fmt, GXIndTexBiasSel bias,
                            GXIndTexMtxID matrix, GXIndTexWrap s, GXIndTexWrap t,
                            GXBool addPrev, GXBool utcLod, GXIndTexAlphaSel alpha)
{
    gsgfxState->gx.bpTevIndirect[stage].indStage = ind;
    gsgfxState->gx.bpTevIndirect[stage].format = fmt;
    gsgfxState->gx.bpTevIndirect[stage].bias = bias;
    gsgfxState->gx.bpTevIndirect[stage].alpha = alpha;
    gsgfxState->gx.bpTevIndirect[stage].matrix = matrix;
    gsgfxState->gx.bpTevIndirect[stage].wrapS = s;
    gsgfxState->gx.bpTevIndirect[stage].wrapT = t;
    gsgfxState->gx.bpTevIndirect[stage].utcLod = utcLod;
    gsgfxState->gx.bpTevIndirect[stage].addPrev = addPrev;
    gsgfxState->gx.tevIndirectDirty |= 1UL << stage;
    gsgfxState->gx.tevIndirectMode[stage] = GSGFX_TEV_MODE_INDIRECT;
}

void GSgfx_GCSetTevDirect(GXTevStageID stage)
{
    if (gsgfxState->gx.tevIndirectMode[stage] == GSGFX_TEV_MODE_DIRECT)
        return;
    GSgfx_GCWriteTevIndirect(stage, 0, GX_ITF_8, GX_ITB_NONE, GX_ITM_OFF,
                             GX_ITW_OFF, GX_ITW_OFF, GX_FALSE, GX_FALSE, GX_ITBA_OFF);
    gsgfxState->gx.tevIndirectMode[stage] = GSGFX_TEV_MODE_DIRECT;
}

void GSgfx_GCSetTevAlphaOp(GXTevStageID stage, GXTevOp op, GXTevBias bias,
                           GXTevScale scale, GXBool clamp, GXTevRegID dest)
{
    const TevOpShadow* alphaOps = gsgfxState->gx.tevAlphaOp;
    const TevOpShadow& current = alphaOps[int(stage)];
    if (current.op == op && current.bias == bias &&
        current.scale == scale && current.clamp == clamp && current.dest == dest)
        return;
    if (op <= GX_TEV_SUB) {
        gsgfxState->gx.bpTevAlpha[stage].bias = bias;
        gsgfxState->gx.bpTevAlpha[stage].op = op;
        gsgfxState->gx.bpTevAlpha[stage].clamp = clamp;
        gsgfxState->gx.bpTevAlpha[stage].scale = scale;
        gsgfxState->gx.bpTevAlpha[stage].dest = dest;
    } else {
        gsgfxState->gx.bpTevAlpha[stage].bias = GSGFX_TEV_BIAS_COMPARE;
        gsgfxState->gx.bpTevAlpha[stage].op = op;
        gsgfxState->gx.bpTevAlpha[stage].clamp = clamp;
        gsgfxState->gx.bpTevAlpha[stage].scale = u32(op) >> 1;
        gsgfxState->gx.bpTevAlpha[stage].dest = dest;
    }
    gsgfxState->gx.tevAlphaDirty |= 1UL << stage;
    gsgfxState->gx.tevAlphaOp[stage].op = op;
    gsgfxState->gx.tevAlphaOp[stage].bias = bias;
    gsgfxState->gx.tevAlphaOp[stage].scale = scale;
    gsgfxState->gx.tevAlphaOp[stage].clamp = clamp;
    gsgfxState->gx.tevAlphaOp[stage].dest = dest;
}

void GSgfx_GCSetTevColorOp(GXTevStageID stage, GXTevOp op, GXTevBias bias,
                           GXTevScale scale, GXBool clamp, GXTevRegID dest)
{
    const TevOpShadow* colorOps = gsgfxState->gx.tevColorOp;
    const TevOpShadow& current = colorOps[int(stage)];
    if (current.op == op && current.bias == bias &&
        current.scale == scale && current.clamp == clamp && current.dest == dest)
        return;
    if (op <= GX_TEV_SUB) {
        gsgfxState->gx.bpTevColor[stage].bias = bias;
        gsgfxState->gx.bpTevColor[stage].op = op;
        gsgfxState->gx.bpTevColor[stage].clamp = clamp;
        gsgfxState->gx.bpTevColor[stage].scale = scale;
        gsgfxState->gx.bpTevColor[stage].dest = dest;
    } else {
        gsgfxState->gx.bpTevColor[stage].bias = GSGFX_TEV_BIAS_COMPARE;
        gsgfxState->gx.bpTevColor[stage].op = op;
        gsgfxState->gx.bpTevColor[stage].clamp = clamp;
        gsgfxState->gx.bpTevColor[stage].scale = u32(op) >> 1;
        gsgfxState->gx.bpTevColor[stage].dest = dest;
    }
    gsgfxState->gx.tevColorDirty |= 1UL << stage;
    gsgfxState->gx.tevColorOp[stage].op = op;
    gsgfxState->gx.tevColorOp[stage].bias = bias;
    gsgfxState->gx.tevColorOp[stage].scale = scale;
    gsgfxState->gx.tevColorOp[stage].clamp = clamp;
    gsgfxState->gx.tevColorOp[stage].dest = dest;
}

void GSgfx_GCSetTevAlphaIn(GXTevStageID stage, GXTevAlphaArg a, GXTevAlphaArg b,
                           GXTevAlphaArg c, GXTevAlphaArg d)
{
    const TevAlphaInputs* alphaInputs = gsgfxState->gx.tevAlphaIn;
    const TevAlphaInputs& current = alphaInputs[int(stage)];
    if (current.a == a && current.b == b && current.c == c && current.d == d)
        return;
    gsgfxState->gx.bpTevAlpha[stage].a = a;
    gsgfxState->gx.bpTevAlpha[stage].b = b;
    gsgfxState->gx.bpTevAlpha[stage].c = c;
    gsgfxState->gx.bpTevAlpha[stage].d = d;
    gsgfxState->gx.tevAlphaDirty |= 1UL << stage;
    gsgfxState->gx.tevAlphaIn[stage].a = a;
    gsgfxState->gx.tevAlphaIn[stage].b = b;
    gsgfxState->gx.tevAlphaIn[stage].c = c;
    gsgfxState->gx.tevAlphaIn[stage].d = d;
}

void GSgfx_GCSetTevColorIn(GXTevStageID stage, GXTevColorArg a, GXTevColorArg b,
                           GXTevColorArg c, GXTevColorArg d)
{
    const TevColorInputs* colorInputs = gsgfxState->gx.tevColorIn;
    const TevColorInputs& current = colorInputs[int(stage)];
    if (current.a == a && current.b == b && current.c == c && current.d == d)
        return;
    gsgfxState->gx.bpTevColor[stage].a = a;
    gsgfxState->gx.bpTevColor[stage].b = b;
    gsgfxState->gx.bpTevColor[stage].c = c;
    gsgfxState->gx.bpTevColor[stage].d = d;
    gsgfxState->gx.tevColorDirty |= 1UL << stage;
    gsgfxState->gx.tevColorIn[stage].a = a;
    gsgfxState->gx.tevColorIn[stage].b = b;
    gsgfxState->gx.tevColorIn[stage].c = c;
    gsgfxState->gx.tevColorIn[stage].d = d;
}

void GSgfx_GCSetTevOrder(GXTevStageID stage, GXTexCoordID coord, GXTexMapID map, GXChannelID color)
{
    const TevOrderShadow* orders = gsgfxState->gx.tevOrder;
    const TevOrderShadow& current = orders[int(stage)];
    if (current.coord == coord && current.map == map && current.color == color)
        return;
    GSgfx_GCWriteTevOrder(stage, coord, map, color);
    gsgfxState->gx.tevOrder[stage].coord = coord;
    gsgfxState->gx.tevOrder[stage].map = map;
    gsgfxState->gx.tevOrder[stage].color = color;
}

void GSgfx_GCSetMatColor(GXChannelID chan, GXColor color)
{
    const int i = chan - GX_COLOR0A0;
    GSgfxState* state = gsgfxState;
    if (colorWord(state->gx.matColor[i].color) == colorWord(color) && state->gx.matColor[i].invalid != 1)
        return;
    const GXColor components = color;
    const u16 reg = XF_REG_MATERIAL0_ID + (chan & 1);
    WriteXFColor(reg, components);
    __memcpy(&state->gx.matColor[i].color, &components, sizeof(components));
    gsgfxState->gx.matColor[i].invalid = 0;
}

void GSgfx_GCSetAmbColor(GXChannelID chan, GXColor color)
{
    const int i = chan - GX_COLOR0A0;
    GSgfxState* state = gsgfxState;
    if (colorWord(state->gx.ambColor[i].color) == colorWord(color) && state->gx.ambColor[i].invalid != 1)
        return;
    const GXColor components = color;
    const u16 reg = XF_REG_AMBIENT0_ID + (chan & 1);
    WriteXFColor(reg, components);
    __memcpy(&state->gx.ambColor[i].color, &components, sizeof(components));
    gsgfxState->gx.ambColor[i].invalid = 0;
}

void GSgfx_GCSetChanCtrl(GXChannelID chan, GXBool enable, GXColorSrc amb, GXColorSrc mat,
                         s32 lights, GXDiffuseFn diffuse, GXAttnFn atten)
{
    if (gsgfxState->gx.chanCtrl[chan].enable == enable && gsgfxState->gx.chanCtrl[chan].amb == amb &&
        gsgfxState->gx.chanCtrl[chan].mat == mat && gsgfxState->gx.chanCtrl[chan].lights == lights &&
        gsgfxState->gx.chanCtrl[chan].diffuse == diffuse && gsgfxState->gx.chanCtrl[chan].atten == atten)
        return;

    const GXDiffuseFn xfDiffuse = atten == GX_AF_SPEC ? GX_DF_NONE : diffuse;
    WriteXFHeader(0, XF_REG_COLOR0CNTRL_ID + (chan & 3));
    GXWGFifo.u32 = u32(mat) | (u32(enable) << 1) | ((lights & 0x0F) << 2) |
                   (u32(amb) << 6) | (u32(xfDiffuse) * 128) | (u32(atten != GX_AF_NONE) << 9) |
                   (u32(atten != GX_AF_SPEC) << 10) | ((lights & 0xF0) << 7);

    const int channelIndex = chan;
    gsgfxState->gx.chanCtrl[channelIndex].enable = enable;
    gsgfxState->gx.chanCtrl[channelIndex].amb = amb;
    gsgfxState->gx.chanCtrl[channelIndex].mat = mat;
    gsgfxState->gx.chanCtrl[channelIndex].lights = lights;
    gsgfxState->gx.chanCtrl[channelIndex].diffuse = diffuse;
    gsgfxState->gx.chanCtrl[channelIndex].atten = atten;
}

void GSgfx_GCSetScissor(u16 left, u16 top, u16 width, u16 height, s32 offsetX, s32 offsetY)
{
    if (gsgfxState->gx.scissor.left == left && gsgfxState->gx.scissor.top == top &&
        gsgfxState->gx.scissor.width == width && gsgfxState->gx.scissor.height == height &&
        gsgfxState->gx.scissor.offsetX == offsetX && gsgfxState->gx.scissor.offsetY == offsetY)
        return;
    gsgfxState->gx.bpScissorTL.x = left + offsetX + GSGFX_RASTER_ORIGIN;
    gsgfxState->gx.bpScissorTL.y = top + offsetY + GSGFX_RASTER_ORIGIN;
    gsgfxState->gx.bpScissorBR.x = gsgfxState->gx.bpScissorTL.x + width - 1;
    gsgfxState->gx.bpScissorBR.y = gsgfxState->gx.bpScissorTL.y + height - 1;
    gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_SCISSOR;
    gsgfxState->gx.scissor.left = left;
    gsgfxState->gx.scissor.top = top;
    gsgfxState->gx.scissor.width = width;
    gsgfxState->gx.scissor.height = height;
    gsgfxState->gx.scissor.offsetX = offsetX;
    gsgfxState->gx.scissor.offsetY = offsetY;
}

void GSgfx_GCSetProjection(GXProjectionType type, f32* p)
{
    const u32* oldWords = reinterpret_cast<const u32*>(gsgfxState->gx.projection);
    const u32* newWords = reinterpret_cast<const u32*>(p);
    u8 changed;
    if (gsgfxState->gx.projectionType != type)
        changed = 1;
    else {
        changed = 0;
        for (int i = 0; i < 6; i++, oldWords++, newWords++)
            if (*oldWords != *newWords) {
                changed = 1;
                break;
            }
    }
    if (changed != 1)
        return;
    WriteXFHeader(6, XF_REG_PROJECTIONA_ID);
    GXWGFifo.f32 = p[0];
    GXWGFifo.f32 = p[1];
    GXWGFifo.f32 = p[2];
    GXWGFifo.f32 = p[3];
    GXWGFifo.f32 = p[4];
    GXWGFifo.f32 = p[5];
    GXWGFifo.u32 = type;
    gsgfxState->gx.projectionType = type;
    u32* dst = reinterpret_cast<u32*>(gsgfxState->gx.projection);
    const u32* src = reinterpret_cast<const u32*>(p);
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
    dst[4] = src[4];
    dst[5] = src[5];
}

} // extern "C"

void GSgfxLayer::SetupRenderState()
{
    if (_layerStateLastHWState != mSavedHWState) {
        if (_layerStateLastHWState != 0)
            memcpy(_layerStateLastHWState, gsgfxState, sizeof(mSavedHWState));
        memcpy(gsgfxState, mSavedHWState, sizeof(mSavedHWState));
        _layerStateLastHWState = mSavedHWState;
    }

    if (mRenderFlags & GSGFX_RENDER_FLAG_INVALIDATE_STATE) {
        GSgfx_GCInvalidateState();
        mRenderFlags &= ~GSGFX_RENDER_FLAG_INVALIDATE_STATE;
    }
    if (mRenderFlags & GSGFX_RENDER_FLAG_REFRESH_PE_CONTROL) {
        gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_PE_CONTROL;
        mRenderFlags &= ~GSGFX_RENDER_FLAG_REFRESH_PE_CONTROL;
    }
    if (mRenderFlags & GSGFX_RENDER_FLAG_INVALIDATE_VERTEX_CACHE) {
        GXWGFifo.u8 = GX_CMD_INVAL_VTX;
        mRenderFlags &= ~GSGFX_RENDER_FLAG_INVALIDATE_VERTEX_CACHE;
    }
    if (mRenderFlags & GSGFX_RENDER_FLAG_INVALIDATE_TEXTURE_CACHE) {
        RenderBPCommand invalidate, indirectMask;
        indirectMask.word = 0;
        indirectMask.fields.address = GSGFX_BP_INDIRECT_MASK;
        invalidate.word = 0;
        GXWGFifo.u8 = GX_LOAD_BP_REG;
        GXWGFifo.u32 = indirectMask.word;
        invalidate.fields.address = GSGFX_BP_TEXTURE_INVALIDATE;
        invalidate.fields.data = GSGFX_TEXTURE_INVALIDATE_BANK0;
        GXWGFifo.u8 = GX_LOAD_BP_REG;
        GXWGFifo.u32 = invalidate.word;
        invalidate.fields.data = GSGFX_TEXTURE_INVALIDATE_BANK1;
        GXWGFifo.u8 = GX_LOAD_BP_REG;
        GXWGFifo.u32 = invalidate.word;
        gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_INDIRECT_MASK;
        mRenderFlags &= ~GSGFX_RENDER_FLAG_INVALIDATE_TEXTURE_CACHE;
    }
    if (mRenderFlags & GSGFX_RENDER_FLAG_SYNC_TEXTURE_MODE) {
        RenderBPCommand command;
        command.fields.address = GSGFX_BP_TEXTURE_PRELOAD_MODE;
        command.fields.data = 0;
        GXWGFifo.u8 = GX_LOAD_BP_REG;
        GXWGFifo.u32 = command.word;
        mRenderFlags &= ~GSGFX_RENDER_FLAG_SYNC_TEXTURE_MODE;
    }

    LoadPassLights(this);
    SetupGPUState();
    LoadPassTextures(this);

    GSgfxVF *vf = mVertexFormat;
    if (vf != 0) {
        GSgfxPassState &pass = mPassState[mCurrentPass];
        if (pass.mLoadedVtxDesc != vf || (vf->flags & GSGFX_VF_FLAG_DESC_DIRTY)) {
            GSgfx_GCWriteVtxDesc(vf->desc);
            for (GSgfxVFArray *array = vf->array; array->attr != GX_VA_NULL; ++array)
                GSgfx_GCWriteArray(array->attr, array->base, array->stride);
            pass.mLoadedVtxDesc = vf;
        }
        if (pass.mLoadedVtxFmt[vf->fmtIndex] != vf || (vf->flags & GSGFX_VF_FLAG_FMT_DIRTY)) {
            GSgfx_GCWriteVtxAttrFmt(vf->fmtIndex, vf->fmt);
            pass.mLoadedVtxFmt[vf->fmtIndex] = vf;
        }

        u8 stored = 0;
        for (GSgfxVFArray *array = vf->array; array->attr != GX_VA_NULL; ++array) {
            if (array->flags & GSGFX_VF_ARRAY_FLAG_FLUSH) {
                DCStoreRangeNoSync(array->base, array->size);
                stored = 1;
                array->flags &= ~GSGFX_VF_ARRAY_FLAG_FLUSH;
            }
        }
        if (stored == 1)
            PPCSync();
        if (vf->flags & GSGFX_VF_FLAG_INVALIDATE_VC)
            GXWGFifo.u8 = GX_CMD_INVAL_VTX;
        vf->flags &= ~(GSGFX_VF_FLAG_DESC_DIRTY | GSGFX_VF_FLAG_FMT_DIRTY);

        if (!GSgfxVFHasElement(mVertexFormat, GX_VA_PNMTXIDX))
            LoadFixedMatrices(this);
    } else {
        LoadFixedMatrices(this);
    }
    GSgfx_GCFlushState();
}

void GSgfxLayer::LoadHWState()
{
    if (_layerStateLastHWState != mSavedHWState) {
        if (_layerStateLastHWState != 0)
            memcpy(_layerStateLastHWState, gsgfxState, sizeof(mSavedHWState));
        memcpy(gsgfxState, mSavedHWState, sizeof(mSavedHWState));
        _layerStateLastHWState = mSavedHWState;
    }
}

void GSgfxLayer::renderState_NL_VC_T(u8 textureCount)
{
    cunitCount(1);
    tgenCount(textureCount);
    tunitCount(textureCount);
    indTexCount(0);
    cunitChannelGen(0, GSGFX_CUNIT_COLOR_AND_ALPHA, GSGFX_CUNIT_REGISTER,
                    GSGFX_CUNIT_VERTEX_COLOR, 0, 0, GSGFX_LIGHT_DIFFUSE, GSGFX_DIFFUSE_NONE);

    for (u8 i = 0; i < textureCount; ++i)
        tgenFunc(i, GS_GFX_TGEN_MTX2X4, GSgfxTgenSrc(GS_GFX_TGEN_SRC_TEX0 + i), 0, false, 0);

    for (u8 i = 0; i < textureCount; ++i) {
        mRenderState.mTevIndirectOps[i].mKind = GSGFX_INDIRECT_DIRECT;
        mPassState[0].mIndirectOperationFlags |= 1U << i;
        mPassState[0].mFlags |= GS_GFX_DIRTY_TEV;
        mPassState[1].mIndirectOperationFlags |= 1U << i;
        mPassState[1].mFlags |= GS_GFX_DIRTY_TEV;
        tunitMapping(i, i, i, 0);
        if (i == 0)
            tunitFunc(i, GS_GFX_TUNIT_MODULATE);
        else
            tunitFunc(i, GS_GFX_TUNIT_MODULATE_ADD);
        tunitSwapMode(i, GX_TEV_SWAP0, GX_TEV_SWAP0);
    }
}

void GSgfxLayer::renderState_NL_NVC_T(u8 textureCount)
{
    cunitCount(0);
    tgenCount(textureCount);
    tunitCount(textureCount);
    indTexCount(0);

    u8 i;
    for (i = 0; i < textureCount; ++i)
        tgenFunc(i, GS_GFX_TGEN_MTX2X4, GSgfxTgenSrc(GS_GFX_TGEN_SRC_TEX0 + i), 0, false, 0);

    for (i = 0; i < textureCount; ++i) {
        mRenderState.mTevIndirectOps[i].mKind = GSGFX_INDIRECT_DIRECT;
        mPassState[0].mIndirectOperationFlags |= 1U << i;
        mPassState[0].mFlags |= GS_GFX_DIRTY_TEV;
        mPassState[1].mIndirectOperationFlags |= 1U << i;
        mPassState[1].mFlags |= GS_GFX_DIRTY_TEV;
        tunitMapping(i, i, i, GX_COLOR_NULL);
        if (i == 0)
            tunitFunc(i, GS_GFX_TUNIT_TEXTURE_REPLACE);
        else
            tunitFunc(i, GS_GFX_TUNIT_TEXTURE_ADD);
        tunitSwapMode(i, GX_TEV_SWAP0, GX_TEV_SWAP0);
    }
}

void GSgfxLayer::renderState_NL_NVC_NT()
{
    GScolor color;
    color = DefaultUntexturedColor();
    cunitCount(1);
    tgenCount(0);
    tunitCount(1);
    indTexCount(0);

    cunitColor(0, color, color);
    cunitChannelGen(0, GSGFX_CUNIT_COLOR_AND_ALPHA, GSGFX_CUNIT_REGISTER,
                    GSGFX_CUNIT_REGISTER, 0, 0, GSGFX_LIGHT_DIFFUSE, GSGFX_DIFFUSE_NONE);
    tunitMapping(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GSGFX_TUNIT_CHANNEL_COLOR0A);
    tunitFunc(0, GS_GFX_TUNIT_COLOR_REPLACE);
    tunitSwapMode(0, GX_TEV_SWAP0, GX_TEV_SWAP0);
}

