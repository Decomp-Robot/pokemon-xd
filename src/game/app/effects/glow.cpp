#include <app/effects/glow.h>
#include <dolphin/os/OSFastCast.h>
#include <GSgfx.h>
#include <GSmtx.h>
#include <GStexture.h>

static inline f32 Unsigned8ToFloat(u8 value) { f32 result; OSu8tof32(&value, &result); return result; }

GSgfxLayerID glowEffect::texture_layer_id = GSGFX_LAYER_INVALID;
u16 glowEffect::token;
u8 glowEffect::refCount;

glowEffect::~glowEffect()
{
    Stop();
    if (refCount != 0) {
        refCount--;
        if (refCount == 0) {
            GSgfxLayer* layer = GSgfxLayerFindByID(texture_layer_id);
            if (token != 0) {
                GSgfxTokenWaitForClear(token);
                token = 0;
            }
            if (layer != NULL) {
                layer->SetTextureCopy(NULL, false, NULL);
            }
            GSgfxLayerConfig::Remove(texture_layer_id);
            texture_layer_id = GSGFX_LAYER_INVALID;
        }
    }
}

void glowEffect::_render(GSgfxLayer* layer, GSgfxLayerPass pass)
{
    if (texture_layer_id == GSGFX_LAYER_INVALID) return;
    if (layer->mLayerID != GSGFX_LAYER_FILTER) return;
    if (pass != GSGFX_LAYER_PASS_XLU) return;

    GSgfxLayer* textureLayer = GSgfxLayerFindByID(texture_layer_id);
    if (textureLayer == NULL) return;
    GStexture* texture = textureLayer->GetTextureCopy();
    if (texture == NULL) return;

    f32 mtx[4][4];
    GSmtx44Ortho(mtx, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, -30000.0f);

    layer->orthographicProjection(mtx);
    layer->mMatrixStack->identity();
    layer->projectionDepthRange(0.0f, 30000.0f);
    layer->blendMode(GSGFX_BLEND_BLEND, GSGFX_BLEND_SRC_ALPHA,
                     mAlphaBlend ? GSGFX_BLEND_INV_SRC_ALPHA : GSGFX_BLEND_ONE, true);
    layer->pixelMode(true, true, false);
    layer->alphaCompare(false, GSGFX_A_COMPARE_ALWAYS, 0, GSGFX_ALPHA_AND, GSGFX_A_COMPARE_ALWAYS, 0);
    layer->zCompare(false, GSGFX_Z_COMPARE_LEQUAL);
    layer->cullMode(GSGFX_CULL_BACK);
    layer->texSelect(0, texture);
    layer->mPrimitiveType = GSGFX_QUADS;

    switch (mRenderMode) {
    case GLOW_RENDER_SCALE:
        _renderScale(layer);
        break;
    case GLOW_RENDER_OFFSET:
    default:
        _renderOffset(layer);
        break;
    }

    token = layer->tokenMark();
}

void glowEffect::_renderOffset(GSgfxLayer* layer)
{
    const f32 gaussianAtOneStep = 0.24197073f;
    const f32 gaussianAtTwoSteps = 0.053990967f;
    f32 gaussianWeights[2];
    gaussianWeights[0] = gaussianAtOneStep;
    gaussianWeights[1] = gaussianAtTwoSteps;
    f32 offset = 0.25f * Unsigned8ToFloat(mBlurRadius);

    layer->mVertexFormat = GSgfxVFBuildTemp(GX_POS_XY, GX_U16, 0, 0, 1, GX_RGBA8, 4, GX_TEX_ST, GX_F32);
    layer->channelCount(1);
    layer->cunitChannelGen(0, GSGFX_CUNIT_ALPHA, GSGFX_CUNIT_VERTEX_COLOR, GSGFX_CUNIT_VERTEX_COLOR, 0, NULL,
                           GSGFX_LIGHT_DIFFUSE, GSGFX_DIFFUSE_NONE);
    layer->tgenCount(4);
    layer->tunitCount(4);

    for (u8 stage = 0; stage < 4; stage++) {
        layer->tgenFunc(stage, GS_GFX_TGEN_MTX2X4, (GSgfxTgenSrc)(GS_GFX_TGEN_SRC_TEX0 + stage), NULL, false, NULL);
        layer->tunitColorOp(stage, GSGFX_TUNIT_OP_ADD, GSGFX_TUNIT_BIAS_ZERO,
                            (mUseAlphaPass && stage == 3) ? GSGFX_TUNIT_SCALE_DIVIDE_2 : GSGFX_TUNIT_SCALE_ONE,
                            stage == 3, GSGFX_TUNIT_REG_PREV);
        layer->tunitAlphaOp(stage, GSGFX_TUNIT_OP_ADD, GSGFX_TUNIT_BIAS_ZERO,
                            (mUseAlphaPass && stage == 3) ? GSGFX_TUNIT_SCALE_DIVIDE_2 : GSGFX_TUNIT_SCALE_ONE,
                            stage == 3, GSGFX_TUNIT_REG_PREV);
        layer->tunitColorArg(stage, GSGFX_TUNIT_C_TEXC, GSGFX_TUNIT_C_ZERO, GSGFX_TUNIT_C_ZERO,
                             stage != 0 ? GSGFX_TUNIT_C_PREV : GSGFX_TUNIT_C_ZERO);
        layer->tunitAlphaArg(stage, GSGFX_TUNIT_A_ZERO, GSGFX_TUNIT_A_RASA, GSGFX_TUNIT_A_TEXA,
                             stage != 0 ? GSGFX_TUNIT_A_PREV : GSGFX_TUNIT_A_ZERO);
        layer->tunitMapping(stage, GX_TEXCOORD0 + stage, GX_TEXMAP0, GSGFX_TUNIT_CHANNEL_COLOR0A);
    }

    layer->beginSurface((mBlurSteps << 2) * (mBlurSteps + 1));

    for (u8 i = 0; i < mBlurSteps; i++) {
        f32 dx = offset * Unsigned8ToFloat(i + 1) * (1.0f / 640.0f);
        f32 dy = offset * Unsigned8ToFloat(i + 1) * (1.0f / 480.0f);
        u8 alpha = __OSf32tou8(0.25f * (mIntensity * gaussianWeights[i] * 255.0f) + 0.5f);

        GXPosition2u16(0, 0);
        GXColor4u8(255, 255, 255, alpha);
        GSgfxFifo.f32 = -dx;
        GSgfxFifo.f32 = 0.0f;
        GSgfxFifo.f32 = 0.0f;
        GSgfxFifo.f32 = -dy;
        GSgfxFifo.f32 = dx;
        GSgfxFifo.f32 = 0.0f;
        GSgfxFifo.f32 = 0.0f;
        GSgfxFifo.f32 = dy;

        GXPosition2u16(640, 0);
        GXColor4u8(255, 255, 255, alpha);
        GSgfxFifo.f32 = 1.0f - dx;
        GSgfxFifo.f32 = 0.0f;
        GSgfxFifo.f32 = 1.0f;
        GSgfxFifo.f32 = -dy;
        GSgfxFifo.f32 = 1.0f + dx;
        GSgfxFifo.f32 = 0.0f;
        GSgfxFifo.f32 = 1.0f;
        GSgfxFifo.f32 = dy;

        GXPosition2u16(640, 480);
        GXColor4u8(255, 255, 255, alpha);
        GSgfxFifo.f32 = 1.0f - dx;
        GSgfxFifo.f32 = 1.0f;
        GSgfxFifo.f32 = 1.0f;
        GSgfxFifo.f32 = 1.0f - dy;
        GSgfxFifo.f32 = 1.0f + dx;
        GSgfxFifo.f32 = 1.0f;
        GSgfxFifo.f32 = 1.0f;
        GSgfxFifo.f32 = 1.0f + dy;

        GXPosition2u16(0, 480);
        GXColor4u8(255, 255, 255, alpha);
        GSgfxFifo.f32 = -dx;
        GSgfxFifo.f32 = 1.0f;
        GSgfxFifo.f32 = 0.0f;
        GSgfxFifo.f32 = 1.0f - dy;
        GSgfxFifo.f32 = dx;
        GSgfxFifo.f32 = 1.0f;
        GSgfxFifo.f32 = 0.0f;
        GSgfxFifo.f32 = 1.0f + dy;

        for (u8 j = 0; j < mBlurSteps; j++) {
            alpha = __OSf32tou8(0.25f * (mIntensity * gaussianWeights[i] * gaussianWeights[j] * 255.0f) + 0.5f);
            f32 dy2 = offset * Unsigned8ToFloat(j + 1) * (1.0f / 480.0f);

            GXPosition2u16(0, 0);
            GXColor4u8(255, 255, 255, alpha);
            GSgfxFifo.f32 = -dx;
            GSgfxFifo.f32 = -dy2;
            GSgfxFifo.f32 = -dx;
            GSgfxFifo.f32 = dy2;
            GSgfxFifo.f32 = dx;
            GSgfxFifo.f32 = -dy2;
            GSgfxFifo.f32 = dx;
            GSgfxFifo.f32 = dy2;

            GXPosition2u16(640, 0);
            GXColor4u8(255, 255, 255, alpha);
            GSgfxFifo.f32 = 1.0f - dx;
            GSgfxFifo.f32 = -dy2;
            GSgfxFifo.f32 = 1.0f - dx;
            GSgfxFifo.f32 = dy2;
            GSgfxFifo.f32 = 1.0f + dx;
            GSgfxFifo.f32 = -dy2;
            GSgfxFifo.f32 = 1.0f + dx;
            GSgfxFifo.f32 = dy2;

            GXPosition2u16(640, 480);
            GXColor4u8(255, 255, 255, alpha);
            GSgfxFifo.f32 = 1.0f - dx;
            GSgfxFifo.f32 = 1.0f - dy2;
            GSgfxFifo.f32 = 1.0f - dx;
            GSgfxFifo.f32 = 1.0f + dy2;
            GSgfxFifo.f32 = 1.0f + dx;
            GSgfxFifo.f32 = 1.0f - dy2;
            GSgfxFifo.f32 = 1.0f + dx;
            GSgfxFifo.f32 = 1.0f + dy2;

            GXPosition2u16(0, 480);
            GXColor4u8(255, 255, 255, alpha);
            GSgfxFifo.f32 = -dx;
            GSgfxFifo.f32 = 1.0f - dy2;
            GSgfxFifo.f32 = -dx;
            GSgfxFifo.f32 = 1.0f + dy2;
            GSgfxFifo.f32 = dx;
            GSgfxFifo.f32 = 1.0f - dy2;
            GSgfxFifo.f32 = dx;
            GSgfxFifo.f32 = 1.0f + dy2;
        }
    }

    layer->endSurface();
}

void glowEffect::_renderScale(GSgfxLayer* layer)
{
    const f32 gaussianAtHalfStep = 0.35206535f;
    const f32 gaussianAtOneStep = 0.24197073f;
    const f32 gaussianAtOneAndAHalfSteps = 0.1295176f;
    const f32 gaussianAtTwoSteps = 0.053990967f;
    f32 gaussianWeights[4];
    gaussianWeights[0] = gaussianAtHalfStep / 2.0f;
    gaussianWeights[1] = gaussianAtOneStep / 2.0f;
    gaussianWeights[2] = gaussianAtOneAndAHalfSteps / 2.0f;
    gaussianWeights[3] = gaussianAtTwoSteps / 2.0f;
    f32 offset = 0.25f * Unsigned8ToFloat(mBlurRadius);

    layer->mVertexFormat = GSgfxVFBuildTemp(GX_POS_XY, GX_U16, 0, 0, 1, GX_RGBA8, 2, GX_TEX_ST, GX_F32);
    layer->channelCount(1);
    layer->cunitChannelGen(0, GSGFX_CUNIT_ALPHA, GSGFX_CUNIT_VERTEX_COLOR, GSGFX_CUNIT_VERTEX_COLOR, 0, NULL,
                           GSGFX_LIGHT_DIFFUSE, GSGFX_DIFFUSE_NONE);
    layer->tgenCount(2);
    layer->tunitCount(2);

    for (u8 stage = 0; stage < 2; stage++) {
        layer->tgenFunc(stage, GS_GFX_TGEN_MTX2X4, (GSgfxTgenSrc)(GS_GFX_TGEN_SRC_TEX0 + stage), NULL, false, NULL);
        layer->tunitColorOp(stage, GSGFX_TUNIT_OP_ADD, GSGFX_TUNIT_BIAS_ZERO,
                            (mUseAlphaPass && stage == 1) ? GSGFX_TUNIT_SCALE_DIVIDE_2 : GSGFX_TUNIT_SCALE_ONE,
                            stage == 1, GSGFX_TUNIT_REG_PREV);
        layer->tunitAlphaOp(stage, GSGFX_TUNIT_OP_ADD, GSGFX_TUNIT_BIAS_ZERO,
                            (mUseAlphaPass && stage == 1) ? GSGFX_TUNIT_SCALE_DIVIDE_2 : GSGFX_TUNIT_SCALE_ONE,
                            stage == 1, GSGFX_TUNIT_REG_PREV);
        layer->tunitColorArg(stage, GSGFX_TUNIT_C_TEXC, GSGFX_TUNIT_C_ZERO, GSGFX_TUNIT_C_ZERO,
                             stage != 0 ? GSGFX_TUNIT_C_PREV : GSGFX_TUNIT_C_ZERO);
        layer->tunitAlphaArg(stage, GSGFX_TUNIT_A_ZERO, GSGFX_TUNIT_A_RASA, GSGFX_TUNIT_A_TEXA,
                             stage != 0 ? GSGFX_TUNIT_A_PREV : GSGFX_TUNIT_A_ZERO);
        layer->tunitMapping(stage, GX_TEXCOORD0 + stage, GX_TEXMAP0, GSGFX_TUNIT_CHANNEL_COLOR0A);
    }

    layer->beginSurface(mBlurSteps * 8);

    for (u8 i = 0; i < 2 * mBlurSteps; i++) {
        f32 sy;
        f32 sx;
        sx = offset * Unsigned8ToFloat(i + 1) * (1.0f / 640.0f);
        sy = offset * Unsigned8ToFloat(i + 1) * (1.0f / 480.0f);
        u8 alpha = __OSf32tou8(255.0f * (mIntensity * gaussianWeights[i]) + 0.5f);

        GXPosition2u16(0, 0);
        GXColor4u8(255, 255, 255, alpha);
        GSgfxFifo.f32 = -sx;
        GSgfxFifo.f32 = -sy;
        GSgfxFifo.f32 = sx;
        GSgfxFifo.f32 = sy;

        GXPosition2u16(640, 0);
        GXColor4u8(255, 255, 255, alpha);
        f32 s = 1.0f + sx;
        GSgfxFifo.f32 = s;
        GSgfxFifo.f32 = -sy;
        s = 1.0f - sx;
        GSgfxFifo.f32 = s;
        GSgfxFifo.f32 = sy;

        GXPosition2u16(640, 480);
        GXColor4u8(255, 255, 255, alpha);
        GSgfxFifo.f32 = 1.0f + sx;
        GSgfxFifo.f32 = 1.0f + sy;
        GSgfxFifo.f32 = 1.0f - sx;
        GSgfxFifo.f32 = 1.0f - sy;

        GXPosition2u16(0, 480);
        GXColor4u8(255, 255, 255, alpha);
        GSgfxFifo.f32 = -sx;
        GSgfxFifo.f32 = 1.0f + sy;
        GSgfxFifo.f32 = sx;
        GSgfxFifo.f32 = 1.0f - sy;
    }

    layer->endSurface();
}

glowEffect::glowEffect()
{
    mIntensity = 1.0f;
    mBlurRadius = 12;
    mAlphaBlend = 1;
    mUseAlphaPass = 0;
    mRenderMode = GLOW_RENDER_SCALE;
    mBlurSteps = 1;

    if (texture_layer_id == GSGFX_LAYER_INVALID) {
        texture_layer_id = GSgfxLayerConfig::Add("glow effect", 0, 1024, 1, GS_GFX_LAYER_NORMAL, false, false, false,
                                                 GSGFX_LAYER_FILTER, GS_LAYER_INSERT_BEFORE);
        GSgfxLayer* layer = GSgfxLayerFindByID(texture_layer_id);
        if (layer != NULL) {
            layer->SetTextureCopy(GS_GFX_LAYER_SHARED_TEXTURE_COPY, false, NULL);
        }
    }
    refCount++;
}
