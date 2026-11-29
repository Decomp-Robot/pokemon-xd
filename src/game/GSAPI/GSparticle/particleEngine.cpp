#include <particleEngine.h>

#include <dolphin/gx/GXEnum.h>
#include <string.h>

peMemoryStats g_particle_debug_stats;
GSvec g_CameraPosition;
GSvec g_CameraLookDir;
GSvec g_CameraUpDir;
GSvec g_CameraSideDir;
GSgfxVF g_vertex_format;
GSgfxVF g_ext_vertex_format;

_peBank *g_particleBanks;
_GScamera *g_Camera;
GSmtx *g_CameraMatrix;
GSgfxLayer *g_current_layer;
GSgfxLayerPass g_render_pass;

static bool sParticleRenderStateDirty;

void particleEngineSetupTexture(u8 slot, GStexture *texture, u32 wrapS, u32 wrapT,
                                u32 minFilter, u32 magFilter)
{
    GStextureSetWrap(texture, wrapS, wrapT);
    GStextureSetFilter(texture, minFilter, magFilter, GS_TEXTURE_MIP_FILTER_NONE);
    g_current_layer->texSelect(slot, texture);
}

void particleEngineSetDefaultRenderState(u8 restore)
{
    g_current_layer->pixelMode(true, true, false);
    g_current_layer->zCompare(true, GSGFX_Z_COMPARE_LESS);
    g_current_layer->alphaCompare(false, GSGFX_A_COMPARE_ALWAYS, 0, GSGFX_ALPHA_AND,
                                  GSGFX_A_COMPARE_ALWAYS, 0);
    g_current_layer->destinationAlpha(false, 255);
    g_current_layer->dither(true);
    g_current_layer->cullMode(GSGFX_CULL_BACK);
    g_current_layer->clipMode(GSGFX_CLIP_ENABLED);
    g_current_layer->coplanar(false);
    particleEngineSetupTevStages(restore, false, false);
    sParticleRenderStateDirty = false;
}

void particleEngineSetupBlendMode(ParticleEngineBlendMode mode)
{
    switch (mode) {
    case PE_BLEND_MODE_SUBTRACT:
        g_current_layer->blendMode(GSGFX_BLEND_SUBTRACT, GSGFX_BLEND_SRC_ALPHA, GSGFX_BLEND_ONE,
                                   GSGFX_LOGIC_NOOP, true);
        break;
    case PE_BLEND_MODE_ALPHA_INVERSE:
        g_current_layer->blendMode(GSGFX_BLEND_BLEND, GSGFX_BLEND_SRC_ALPHA, GSGFX_BLEND_INV_SRC_ALPHA,
                                   GSGFX_LOGIC_NOOP, true);
        break;
    case PE_BLEND_MODE_OPAQUE:
        g_current_layer->blendMode(GSGFX_BLEND_BLEND, GSGFX_BLEND_ONE, GSGFX_BLEND_ZERO,
                                   GSGFX_LOGIC_NOOP, true);
        break;
    case PE_BLEND_MODE_LOGIC_INVAND:
        g_current_layer->blendMode(GSGFX_BLEND_LOGIC, GSGFX_BLEND_ONE, GSGFX_BLEND_ONE,
                                   GSGFX_LOGIC_INVAND, true);
        break;
    case PE_BLEND_MODE_LOGIC_OR:
        g_current_layer->blendMode(GSGFX_BLEND_LOGIC, GSGFX_BLEND_ONE, GSGFX_BLEND_ONE,
                                   GSGFX_LOGIC_OR, true);
        break;
    case PE_BLEND_MODE_LOGIC_AND:
        g_current_layer->blendMode(GSGFX_BLEND_LOGIC, GSGFX_BLEND_ONE, GSGFX_BLEND_ONE,
                                   GSGFX_LOGIC_AND, true);
        break;
    case PE_BLEND_MODE_LOGIC_XOR:
        g_current_layer->blendMode(GSGFX_BLEND_LOGIC, GSGFX_BLEND_ONE, GSGFX_BLEND_ONE,
                                   GSGFX_LOGIC_XOR, true);
        break;
    case PE_BLEND_MODE_ALPHA:
    default:
        g_current_layer->blendMode(GSGFX_BLEND_BLEND, GSGFX_BLEND_SRC_ALPHA, GSGFX_BLEND_ONE,
                                   GSGFX_LOGIC_NOOP, true);
        break;
    }
}

void particleEngineSetupTevStages(u8 forceUpdate, bool extended, bool modulate)
{
    static u8 sTevExtended = 0;
    static u8 sTevModulate = 0;

    if (!forceUpdate && sTevExtended == extended && sTevModulate == modulate)
        return;

    sTevExtended = extended;
    sTevModulate = modulate;

    g_current_layer->tgenCount(1);
    g_current_layer->tgenFunc(0, GS_GFX_TGEN_MTX2X4, GS_GFX_TGEN_SRC_TEX0, NULL, false, NULL);
    g_current_layer->indTexCount(0);
    GSgfxLayer *layer = g_current_layer;
    layer->mTevIndirectOps[0].mKind = GSGFX_INDIRECT_DIRECT;
    layer->mPassState[0].mIndirectOperationFlags |= 1;
    layer->mPassState[0].mFlags |= GSGFX_PASS_FLAG_TUNIT;
    layer->mPassState[1].mIndirectOperationFlags |= 1;
    layer->mPassState[1].mFlags |= GSGFX_PASS_FLAG_TUNIT;
    g_current_layer->channelCount(1);
    g_current_layer->cunitChannelGen(0, GSGFX_CUNIT_COLOR_AND_ALPHA, GSGFX_CUNIT_VERTEX_COLOR,
                           GSGFX_CUNIT_VERTEX_COLOR, 0, NULL, GSGFX_LIGHT_DIFFUSE,
                           GSGFX_DIFFUSE_NONE);
    if (modulate) {
        g_current_layer->tunitCount(3);

        g_current_layer->tunitSwapMode(0, GX_TEV_SWAP0, GX_TEV_SWAP0);
        g_current_layer->tunitMapping(0, 0, 0, 0);
        g_current_layer->tunitColorOp(0, GSGFX_TUNIT_OP_ADD, GSGFX_TUNIT_BIAS_ZERO, GSGFX_TUNIT_SCALE_ONE,
                            false, GSGFX_TUNIT_REG0);
        g_current_layer->tunitAlphaOp(0, GSGFX_TUNIT_OP_ADD, GSGFX_TUNIT_BIAS_ZERO, GSGFX_TUNIT_SCALE_ONE,
                            false, GSGFX_TUNIT_REG0);
        g_current_layer->tunitColorArg(0, GSGFX_TUNIT_C_ZERO, GSGFX_TUNIT_C_RASC, GSGFX_TUNIT_C_TEXC,
                             GSGFX_TUNIT_C_ZERO);
        g_current_layer->tunitAlphaArg(0, GSGFX_TUNIT_A_ZERO, GSGFX_TUNIT_A_RASA, GSGFX_TUNIT_A_TEXA,
                             GSGFX_TUNIT_A_ZERO);

        g_current_layer->tunitSwapMode(1, GX_TEV_SWAP0, GX_TEV_SWAP0);
        g_current_layer->tunitMapping(1, 0, 1, 0);
        g_current_layer->tunitColorOp(1, GSGFX_TUNIT_OP_ADD, GSGFX_TUNIT_BIAS_ZERO, GSGFX_TUNIT_SCALE_ONE,
                            false, GSGFX_TUNIT_REG1);
        g_current_layer->tunitAlphaOp(1, GSGFX_TUNIT_OP_ADD, GSGFX_TUNIT_BIAS_ZERO, GSGFX_TUNIT_SCALE_ONE,
                            false, GSGFX_TUNIT_REG1);
        g_current_layer->tunitColorArg(1, GSGFX_TUNIT_C_ZERO, GSGFX_TUNIT_C_RASC, GSGFX_TUNIT_C_TEXC,
                             GSGFX_TUNIT_C_ZERO);
        g_current_layer->tunitAlphaArg(1, GSGFX_TUNIT_A_ZERO, GSGFX_TUNIT_A_RASA, GSGFX_TUNIT_A_TEXA,
                             GSGFX_TUNIT_A_ZERO);

        g_current_layer->tunitSwapMode(2, GX_TEV_SWAP0, GX_TEV_SWAP0);
        g_current_layer->tunitMapping(2, GSGFX_TUNIT_NO_TEXTURE, GSGFX_TUNIT_NO_TEXTURE, GSGFX_TUNIT_NO_TEXTURE);
        g_current_layer->tunitColorOp(2, GSGFX_TUNIT_OP_ADD, GSGFX_TUNIT_BIAS_ZERO, GSGFX_TUNIT_SCALE_ONE,
                            true, GSGFX_TUNIT_REG_PREV);
        g_current_layer->tunitAlphaOp(2, GSGFX_TUNIT_OP_ADD, GSGFX_TUNIT_BIAS_ZERO, GSGFX_TUNIT_SCALE_ONE,
                            true, GSGFX_TUNIT_REG_PREV);
        g_current_layer->tunitKColorSel(2, GSGFX_KCOLOR_K0);
        g_current_layer->tunitKAlphaSel(2, GSGFX_KALPHA_K0);
        g_current_layer->tunitColorArg(2, GSGFX_TUNIT_C_C0, GSGFX_TUNIT_C_C1,
                             GSGFX_TUNIT_C_KONST, GSGFX_TUNIT_C_ZERO);
        g_current_layer->tunitAlphaArg(2, GSGFX_TUNIT_A_A0, GSGFX_TUNIT_A_A1, GSGFX_TUNIT_A_KONST,
                             GSGFX_TUNIT_A_ZERO);

        if (extended) {
            g_current_layer->tunitKColorSel(0, GSGFX_KCOLOR_K1);
            g_current_layer->tunitColorArg(0, GSGFX_TUNIT_C_KONST, GSGFX_TUNIT_C_RASC,
                                 GSGFX_TUNIT_C_TEXC, GSGFX_TUNIT_C_ZERO);
            g_current_layer->tunitKColorSel(1, GSGFX_KCOLOR_K1);
            g_current_layer->tunitColorArg(1, GSGFX_TUNIT_C_KONST, GSGFX_TUNIT_C_RASC,
                                 GSGFX_TUNIT_C_TEXC, GSGFX_TUNIT_C_ZERO);
        }
    } else if (extended) {
        g_current_layer->channelCount(2);
        g_current_layer->cunitChannelGen(1, GSGFX_CUNIT_COLOR_AND_ALPHA, GSGFX_CUNIT_VERTEX_COLOR,
                               GSGFX_CUNIT_VERTEX_COLOR, 0, NULL, GSGFX_LIGHT_DIFFUSE,
                               GSGFX_DIFFUSE_NONE);
        g_current_layer->tunitCount(2);
        g_current_layer->tunitAlphaArg(0, GSGFX_TUNIT_A_ZERO, GSGFX_TUNIT_A_ZERO,
                             GSGFX_TUNIT_A_ZERO, GSGFX_TUNIT_A_ZERO);

        g_current_layer->tunitSwapMode(0, GX_TEV_SWAP0, GX_TEV_SWAP0);
        g_current_layer->tunitMapping(0, 0, 0, 0);
        g_current_layer->tunitColorOp(0, GSGFX_TUNIT_OP_ADD, GSGFX_TUNIT_BIAS_ZERO, GSGFX_TUNIT_SCALE_ONE,
                            false, GSGFX_TUNIT_REG0);
        g_current_layer->tunitAlphaOp(0, GSGFX_TUNIT_OP_ADD, GSGFX_TUNIT_BIAS_ZERO, GSGFX_TUNIT_SCALE_ONE,
                            false, GSGFX_TUNIT_REG0);
        g_current_layer->tunitColorArg(0, GSGFX_TUNIT_C_ZERO, GSGFX_TUNIT_C_RASC, GSGFX_TUNIT_C_TEXC,
                             GSGFX_TUNIT_C_ZERO);
        g_current_layer->tunitAlphaArg(0, GSGFX_TUNIT_A_ZERO, GSGFX_TUNIT_A_RASA, GSGFX_TUNIT_A_TEXA,
                             GSGFX_TUNIT_A_ZERO);

        g_current_layer->tunitSwapMode(1, GX_TEV_SWAP0, GX_TEV_SWAP0);
        g_current_layer->tunitMapping(1, 0, 0, 1);
        g_current_layer->tunitColorOp(1, GSGFX_TUNIT_OP_ADD, GSGFX_TUNIT_BIAS_ZERO, GSGFX_TUNIT_SCALE_ONE,
                            true, GSGFX_TUNIT_REG_PREV);
        g_current_layer->tunitAlphaOp(1, GSGFX_TUNIT_OP_ADD, GSGFX_TUNIT_BIAS_ZERO, GSGFX_TUNIT_SCALE_ONE,
                            true, GSGFX_TUNIT_REG_PREV);
        g_current_layer->tunitColorArg(1, GSGFX_TUNIT_C_RASC, GSGFX_TUNIT_C_ZERO, GSGFX_TUNIT_C_TEXC,
                             GSGFX_TUNIT_C_C0);
        g_current_layer->tunitAlphaArg(1, GSGFX_TUNIT_A_ZERO, GSGFX_TUNIT_A_RASA, GSGFX_TUNIT_A_TEXA,
                             GSGFX_TUNIT_A_ZERO);
    } else {
        g_current_layer->tunitCount(1);
        g_current_layer->tunitSwapMode(0, GX_TEV_SWAP0, GX_TEV_SWAP0);
        g_current_layer->tunitMapping(0, 0, 0, 0);
        g_current_layer->tunitColorOp(0, GSGFX_TUNIT_OP_ADD, GSGFX_TUNIT_BIAS_ZERO, GSGFX_TUNIT_SCALE_ONE,
                            true, GSGFX_TUNIT_REG_PREV);
        g_current_layer->tunitAlphaOp(0, GSGFX_TUNIT_OP_ADD, GSGFX_TUNIT_BIAS_ZERO, GSGFX_TUNIT_SCALE_ONE,
                            true, GSGFX_TUNIT_REG_PREV);
        g_current_layer->tunitColorArg(0, GSGFX_TUNIT_C_ZERO, GSGFX_TUNIT_C_RASC, GSGFX_TUNIT_C_TEXC,
                             GSGFX_TUNIT_C_ZERO);
        g_current_layer->tunitAlphaArg(0, GSGFX_TUNIT_A_ZERO, GSGFX_TUNIT_A_RASA, GSGFX_TUNIT_A_TEXA,
                             GSGFX_TUNIT_A_ZERO);
    }
}

void particleEngineRender(GSgfxLayer *layer)
{
    _peBank *bank = g_particleBanks;

    if (!bank)
        return;

    g_current_layer = layer;
    g_Camera = NULL;
    g_render_pass = layer->mCurrentPass;
    particleEngineSetDefaultRenderState(true);

    while (bank) {
        peBankRender(bank);
        bank = bank->mNext;
    }

    if (g_Camera && g_Camera != GScameraGetActiveCamera())
        GScameraLoadActiveCameraMatrix(layer->mLayerID);
}

bool particleEnginePrepareRender(_GScamera *camera)
{
    if (!GScameraIsValid(camera)) {
        camera = GScameraGetActiveCamera();
        if (!camera) {
            g_CameraMatrix = NULL;
            return false;
        }
    }
    if (g_Camera == camera)
        return true;

    g_Camera = camera;
    g_CameraMatrix = (GSmtx *)GScameraGetMatrixPtr(camera);
    if (g_current_layer) {
        GScameraLoadCameraMatrix(camera, g_current_layer->mLayerID);
    } else {
        GScameraLoadCameraMatrix(camera, (GSgfxLayerID)-1);
    }
    return true;
}

void particleEnginePostUpdate(void)
{
    _peBank *bank;
    bank = g_particleBanks;
    while (bank) {
        if (bank) bank->mRenderedLayers = 0;
        bank = bank->mNext;
    }
    g_Camera = NULL;
}

void particleEngineUpdate(f32 delta)
{
    _peBank *bank;
    g_Camera = NULL;
    bank = g_particleBanks;
    while (bank) {
        peBankUpdate(bank, delta);
        bank = bank->mNext;
    }
}

static inline GSmtx transposeMatrix(const GSmtx *mtx)
{
    GSmtx result;
    PSMTXTranspose(mtx->sdk(), result.sdk());
    return result;
}

bool particleEnginePrepareUpdate(_GScamera *camera)
{
    if (!GScameraIsValid(camera)) {
        camera = GScameraGetActiveCamera();
        if (!camera) {
            g_CameraMatrix = NULL;
            return false;
        }
    }
    if (g_Camera == camera)
        return true;

    g_Camera = camera;
    g_CameraMatrix = (GSmtx *)GScameraGetMatrixPtr(camera);
    GScameraLoadCameraMatrix(camera, (GSgfxLayerID)-1);
    GSgfxProjectSetupCameraParameters(camera);
    GScameraGetPosition(camera, &g_CameraPosition);

    GSmtx axes;
    GSmtx transposed = transposeMatrix(g_CameraMatrix);
    PSMTXCopy(transposed.sdk(), axes.sdk());

    f32 (*m)[4] = axes.sdk();
    f32 s1 = m[1][0];
    f32 s2 = m[2][0];
    f32 u1 = m[1][1];
    f32 u2 = m[2][1];
    g_CameraSideDir.set(m[0][0], s1, s2);
    g_CameraUpDir.set(m[0][1], u1, u2);
    PSVECNormalize(&g_CameraUpDir, &g_CameraUpDir);
    PSVECNormalize(&g_CameraSideDir, &g_CameraSideDir);
    g_CameraSideDir.x = -g_CameraSideDir.x;
    g_CameraSideDir.y = -g_CameraSideDir.y;
    g_CameraSideDir.z = -g_CameraSideDir.z;
    g_CameraLookDir = GSvecCross(g_CameraSideDir, g_CameraUpDir);
    return true;
}

void particleEngineInit(void)
{
    GSgfxVFInit(&g_ext_vertex_format);
    GSgfxVFCreate(&g_ext_vertex_format);
    GSgfxVFSetElement(&g_ext_vertex_format, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GSgfxVFSetElement(&g_ext_vertex_format, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GSgfxVFSetElement(&g_ext_vertex_format, GX_VA_CLR1, GX_CLR_RGBA, GX_RGBA8, 0);
    GSgfxVFSetElement(&g_ext_vertex_format, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GSgfxVFSetArray(&g_ext_vertex_format, GX_VA_POS, GX_INDEX16, NULL, 0, -1);
    GSgfxVFSetArray(&g_ext_vertex_format, GX_VA_CLR0, GX_INDEX16, NULL, 0, -1);
    GSgfxVFSetArray(&g_ext_vertex_format, GX_VA_CLR1, GX_INDEX16, NULL, 0, -1);
    GSgfxVFSetArray(&g_ext_vertex_format, GX_VA_TEX0, GX_INDEX16, NULL, 0, -1);

    GSgfxVFInit(&g_vertex_format);
    GSgfxVFCreate(&g_vertex_format);
    GSgfxVFSetElement(&g_vertex_format, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GSgfxVFSetElement(&g_vertex_format, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GSgfxVFSetElement(&g_vertex_format, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GSgfxVFSetArray(&g_vertex_format, GX_VA_POS, GX_INDEX16, NULL, 0, -1);
    GSgfxVFSetArray(&g_vertex_format, GX_VA_CLR0, GX_INDEX16, NULL, 0, -1);
    GSgfxVFSetArray(&g_vertex_format, GX_VA_TEX0, GX_INDEX16, NULL, 0, -1);

    memset(&g_particle_debug_stats, 0, sizeof(peMemoryStats));
}
