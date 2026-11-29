#include <GSgfx.h>
#include <dolphin/gx/GXCommandList.h>

static const u32 IndTexMtxFractionBits = 10;
static const f32 IndTexMtxScale = (f32)(1 << IndTexMtxFractionBits);

static inline void setTevIndirect(GXTevStageID tevStage, GXIndTexStageID indStage, GXIndTexFormat format,
                                  GXIndTexBiasSel bias, GXIndTexMtxID matrix, GXIndTexWrap wrapS,
                                  GXIndTexWrap wrapT, GXBool addPrev, GXBool utcLod, GXIndTexAlphaSel alpha)
{
    gsgfxState->gx.bpTevIndirect[tevStage].indStage = indStage;
    gsgfxState->gx.bpTevIndirect[tevStage].format = format;
    gsgfxState->gx.bpTevIndirect[tevStage].bias = bias;
    gsgfxState->gx.bpTevIndirect[tevStage].alpha = alpha;
    gsgfxState->gx.bpTevIndirect[tevStage].matrix = matrix;
    gsgfxState->gx.bpTevIndirect[tevStage].wrapS = wrapS;
    gsgfxState->gx.bpTevIndirect[tevStage].wrapT = wrapT;
    gsgfxState->gx.bpTevIndirect[tevStage].utcLod = utcLod;
    gsgfxState->gx.bpTevIndirect[tevStage].addPrev = addPrev;

    gsgfxState->gx.tevIndirectDirty |= 1u << tevStage;
    gsgfxState->gx.tevIndirectMode[tevStage] = GSGFX_TEV_MODE_INDIRECT;
}

extern "C" void GSgfx_GCWriteFog(GXFogType type, f32 startZ, f32 endZ, f32 nearZ, f32 farZ)
{
    const u32 functionMask = 0x7;
    const u32 projectionShift = 3;
    const u32 coefficientShift = 12;
    const f32 bMantissaScale = 8.388638e6f;
    f32 c;
    f32 a;
    u32 bShift;
    u32 bMantissa;
    u32 function = type & functionMask;
    u32 projection = (type >> projectionShift) & 1;

    if (function != GX_FOG_NONE) {
        if (projection) {
            if (farZ == nearZ || endZ == startZ) {
                a = 0.0f;
                c = 0.0f;
            } else {
                f32 invRange = 1.0f / (endZ - startZ);
                a = invRange * (farZ - nearZ);
                c = invRange * (startZ - nearZ);
            }
            bShift = 0;
            bMantissa = 0;
        } else {
            f32 numerator;
            f32 mantissa;
            if (farZ == nearZ || endZ == startZ) {
                numerator = 0.0f;
                mantissa = 0.5f;
                c = 0.0f;
            } else {
                numerator = farZ * nearZ / ((farZ - nearZ) * (endZ - startZ));
                mantissa = farZ / (farZ - nearZ);
                c = startZ / (endZ - startZ);
            }
            bShift = 1;
            while (mantissa > 1.0f) {
                mantissa *= 0.5f;
                bShift++;
            }
            while (mantissa > 0.0f && mantissa < 0.5f) {
                mantissa *= 2.0f;
                bShift--;
            }
            a = numerator / (f32)(1 << bShift);
            bMantissa = bMantissaScale * mantissa;
        }

        u32 aBits = *(u32 *)&a;
        u32 cBits = *(u32 *)&c;

        gsgfxState->gx.fogRegisters.a.coefficient = aBits >> coefficientShift;
        gsgfxState->gx.fogRegisters.b.mantissa = bMantissa;
        gsgfxState->gx.fogRegisters.bShift.shift = bShift;
        gsgfxState->gx.fogRegisters.c.coefficient = cBits >> coefficientShift;
        gsgfxState->gx.fogRegisters.c.projection = projection;

        gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_FOG_COEFFICIENTS;
    }

    gsgfxState->gx.fogRegisters.c.function = function;
    gsgfxState->gx.bpDirty |= GSGFX_BP_DIRTY_FOG_CONTROL;

    gsgfxState->gx.fogType = type;
    gsgfxState->gx.fogStartZ = startZ;
    gsgfxState->gx.fogEndZ = endZ;
    gsgfxState->gx.fogNearZ = nearZ;
    gsgfxState->gx.fogFarZ = farZ;
}

static inline GXTevStageID offsetTevStage(GXTevStageID stage, int offset)
{
    return static_cast<GXTevStageID>(stage + offset);
}

extern "C" void GSgfx_GCWriteTevIndBumpST(GXTevStageID tevStage, GXIndTexStageID indStage, GXIndTexMtxID matrix)
{
    GXIndTexMtxID sMatrix;
    GXIndTexMtxID tMatrix;

    switch (matrix) {
    case GX_ITM_0:
        sMatrix = GX_ITM_S0;
        tMatrix = GX_ITM_T0;
        break;
    case GX_ITM_1:
        sMatrix = GX_ITM_S1;
        tMatrix = GX_ITM_T1;
        break;
    case GX_ITM_2:
        sMatrix = GX_ITM_S2;
        tMatrix = GX_ITM_T2;
        break;
    default:
        return;
    }

    const int tStageOffset = 1;
    const int combineStageOffset = 2;

    setTevIndirect(tevStage, indStage, GX_ITF_8, GX_ITB_ST, sMatrix,
                   GX_ITW_0, GX_ITW_0, GX_FALSE, GX_FALSE, GX_ITBA_OFF);
    setTevIndirect(offsetTevStage(tevStage, tStageOffset), indStage, GX_ITF_8, GX_ITB_ST, tMatrix,
                   GX_ITW_0, GX_ITW_0, GX_TRUE, GX_FALSE, GX_ITBA_OFF);
    setTevIndirect(offsetTevStage(tevStage, combineStageOffset), indStage, GX_ITF_8, GX_ITB_NONE, GX_ITM_OFF,
                   GX_ITW_OFF, GX_ITW_OFF, GX_TRUE, GX_FALSE, GX_ITBA_OFF);
}

static inline void setIndTexMtx(GXIndTexMtxID id, f32 matrix[2][3], s8 scaleExponent)
{
    const u32 columnCount = 3;
    const u32 firstMatrixRegister = 6;
    const s8 exponentBias = 17;
    const u32 coefficientMask = 0x7FF;
    const u32 coefficientBits = 11;
    const u32 exponentShift = 2 * coefficientBits;
    const u32 exponentBitsPerColumn = 2;
    const u32 exponentMask = 0x3;
    const u32 registerShift = 24;
    u32 base;

    switch (id) {
    case GX_ITM_0: base = 0; break;
    case GX_ITM_1: base = columnCount; break;
    case GX_ITM_2: base = 2 * columnCount; break;
    }

    s8 scale = scaleExponent + exponentBias;

    u32 m00 = (s32)(IndTexMtxScale * matrix[0][0]);
    u32 m10 = (s32)(IndTexMtxScale * matrix[1][0]);
    u32 m01 = (s32)(IndTexMtxScale * matrix[0][1]);
    u32 m11 = (s32)(IndTexMtxScale * matrix[1][1]);
    u32 m02 = (s32)(IndTexMtxScale * matrix[0][2]);
    u32 m12 = (s32)(IndTexMtxScale * matrix[1][2]);

    GSgfxFifo.u8 = GX_LOAD_BP_REG;
    GSgfxFifo.u32 = (m00 & coefficientMask) | ((m10 & coefficientMask) << coefficientBits)
                  | ((scale & exponentMask) << exponentShift) | ((base + firstMatrixRegister) << registerShift);
    GSgfxFifo.u8 = GX_LOAD_BP_REG;
    GSgfxFifo.u32 = (m01 & coefficientMask) | ((m11 & coefficientMask) << coefficientBits)
                  | (((scale >> exponentBitsPerColumn) & exponentMask) << exponentShift)
                  | ((base + firstMatrixRegister + 1) << registerShift);
    GSgfxFifo.u8 = GX_LOAD_BP_REG;
    GSgfxFifo.u32 = (m02 & coefficientMask) | ((m12 & coefficientMask) << coefficientBits)
                  | (((scale >> (2 * exponentBitsPerColumn)) & exponentMask) << exponentShift)
                  | ((base + firstMatrixRegister + 2) << registerShift);
}

extern "C" void GSgfx_GCWriteTevIndTile(GXTevStageID tevStage, GXIndTexStageID indStage,
                                     u16 sizeS, u16 sizeT, u16 spacingS, u16 spacingT,
                                     GXIndTexFormat format, GXIndTexMtxID matrix,
                                     GXIndTexBiasSel bias, GXIndTexAlphaSel alpha)
{
    GXIndTexWrap wrapS;
    GXIndTexWrap wrapT;

    switch (sizeS) {
    case 256: wrapS = GX_ITW_256; break;
    case 128: wrapS = GX_ITW_128; break;
    case 64: wrapS = GX_ITW_64; break;
    case 32: wrapS = GX_ITW_32; break;
    case 16: wrapS = GX_ITW_16; break;
    default: return;
    }

    switch (sizeT) {
    case 256: wrapT = GX_ITW_256; break;
    case 128: wrapT = GX_ITW_128; break;
    case 64: wrapT = GX_ITW_64; break;
    case 32: wrapT = GX_ITW_32; break;
    case 16: wrapT = GX_ITW_16; break;
    default: return;
    }

    f32 scaleS = spacingS / IndTexMtxScale;
    f32 scaleT = spacingT / IndTexMtxScale;
    f32 mtx[2][3];

    mtx[0][0] = scaleS;
    mtx[0][1] = 0.0f;
    mtx[0][2] = 0.0f;
    mtx[1][0] = 0.0f;
    mtx[1][1] = scaleT;
    mtx[1][2] = 0.0f;

    setIndTexMtx(matrix, mtx, IndTexMtxFractionBits);
    setTevIndirect(tevStage, indStage, format, bias, matrix, wrapS, wrapT, GX_FALSE, GX_TRUE, alpha);
}
