#ifndef GS_GFX_CORE_H
#define GS_GFX_CORE_H

#include <GSmathTypes.h>
#include <types.h>
#include <GSgfxC.h>
#include <libc/memory.h>
#include <GSvec.h>
#include <GStexture.h>
#include <GSgfxVideo.h>
#include <dolphin/gx/GXStruct.h>

enum GSgfxGPUMode {
    GSGFX_GPU_MODE_NONE = 0,
    GSGFX_GPU_MODE_IMMEDIATE = 1,
    GSGFX_GPU_MODE_BUFFERED = 2
};

enum GSgfxTevMode {
    GSGFX_TEV_MODE_DIRECT = 1,
    GSGFX_TEV_MODE_INDIRECT
};

struct GSgfx_GCFifoObj {
    u8 *base;
    u8 *top;
    u32 size;
    u32 hiWatermark;
    u32 loWatermark;
    void *rdPtr;
    void *wrPtr;
    s32 count;
    u8 bind_cpu;
    u8 bind_gp;
    u8 pad0[42];
    u32 blockComplete;
    u8 pad1[48];
};

class GSgfxLayer;
struct GSgfxLight;
struct GSgfxRenderFifoEntry {
    GSgfx_GCFifoObj *fifo;
    void *start;
    void *end;
    u32 color;
    void (*completionCallback)(void *);
    void *callbackArgument;
};

enum GSgfxRenderPhase {
    GSGFX_RENDER_PHASE_BLOCKS = 0,
    GSGFX_RENDER_PHASE_XFB_COPY = 1
};

enum GSgfxBPDirtyFlag {
    GSGFX_BP_DIRTY_Z_MODE = 0x2,
    GSGFX_BP_DIRTY_BLEND = 0x4,
    GSGFX_BP_DIRTY_DEST_ALPHA = 0x8,
    GSGFX_BP_DIRTY_PE_CONTROL = 0x10,
    GSGFX_BP_DIRTY_MATRIX_INDEX_A = 0x40,
    GSGFX_BP_DIRTY_ALPHA_COMPARE = 0x100,
    GSGFX_BP_DIRTY_IND_ORDER = 0x2000,
    GSGFX_BP_DIRTY_SCISSOR = 0x4000,
    GSGFX_BP_DIRTY_FOG_COEFFICIENTS = 0x8000,
    GSGFX_BP_DIRTY_FOG_CONTROL = 0x10000,
    GSGFX_BP_DIRTY_FOG_COLOR = 0x20000,
    GSGFX_BP_DIRTY_FOG_RANGE = 0x40000,
    GSGFX_BP_DIRTY_FOG_COEFFS = 0x80000,
    GSGFX_BP_DIRTY_INDIRECT_MASK = 0x800,
    GSGFX_BP_DIRTY_LINE_POINT_SIZE = 0x400,
    GSGFX_BP_DIRTY_GEN_MODE = 0x1,
    GSGFX_BP_DIRTY_CHANNEL_COUNT = 0x1000000,
    GSGFX_BP_DIRTY_TEXGEN_COUNT = 0x2000000,
    GSGFX_BP_DIRTY_CLIP_MODE = 0x4000000
};

struct BPBlend { u32 : 19, logic : 1, subtract : 1, src : 3, dst : 3, alphaUpdate : 1, colorUpdate : 1, dither : 1, logicEnable : 1, blendEnable : 1; };
struct BPScissor { u32 : 8, x : 12, y : 12; };
struct BPTevOrder { u32 : 10, oddColor : 3, oddEnable : 1, oddCoord : 3, oddMap : 3, : 2, evenColor : 3, evenEnable : 1, evenCoord : 3, evenMap : 3; };
struct BPIndOrder { u32 : 8, coord3 : 3, map3 : 3, coord2 : 3, map2 : 3, coord1 : 3, map1 : 3, coord0 : 3, map0 : 3; };
struct BPIndScale { u32 : 16, oddT : 4, oddS : 4, evenT : 4, evenS : 4; };
struct BPAlphaCompare { u32 : 8, op : 2, comp1 : 3, comp0 : 3, ref1 : 8, ref0 : 8; };
struct BPKSel { u32 : 8, alphaOdd : 5, colorOdd : 5, alphaEven : 5, colorEven : 5, swap1 : 2, swap0 : 2; };
struct BPTevColorEnv { u32 : 8, dest : 2, scale : 2, clamp : 1, op : 1, bias : 2, a : 4, b : 4, c : 4, d : 4; };
struct BPTevAlphaEnv { u32 : 8, dest : 2, scale : 2, clamp : 1, op : 1, bias : 2, a : 3, b : 3, c : 3, d : 3, textureSwap : 2, rasterSwap : 2; };
struct BPKColorPair { u32 : 9, high : 11, : 1, low : 11; };
struct BPFogRange { u32 : 21, enable : 1, center : 10; };
struct BPFogRangePair { u32 : 8, odd : 12, even : 12; };
struct BPTevIndirect { u32 : 11, addPrev : 1, utcLod : 1, wrapT : 3, wrapS : 3, matrix : 4, alpha : 2, bias : 3, format : 2, indStage : 2; };
struct BPGenMode { u32 : 12, coplanar : 1, indStageCount : 3, cull : 2, tevStageCount : 4, : 4, channelCount : 2, texGenCount : 4; };
struct BPZMode { u32 : 27, updateEnable : 1, compareFunc : 3, compareEnable : 1; };
struct BPDestinationAlpha { u32 : 23, enable : 1, alpha : 8; };
struct BPPEControl { u32 : 25, zCompBeforeTexture : 1, : 6; };
struct BPCoordScale { u32 : 12, pointOffset : 1, lineOffset : 1, : 18; };
struct BPLinePointSize { u32 : 10, pointOffset : 3, lineOffset : 3, pointSize : 8, lineWidth : 8; };
struct GSgfxCPMatrixIndexA {
    u32 : 2, tex3 : 6, tex2 : 6, tex1 : 6, tex0 : 6, positionNormal : 6;
};

struct TevColorInputs { GXTevColorArg a, b, c, d; };
struct TevAlphaInputs { GXTevAlphaArg a, b, c, d; };
struct ColorShadow { u8 invalid; GXColor color; };
struct ChanCtrlShadow { GXBool enable; GXColorSrc amb, mat; s32 lights; GXDiffuseFn diffuse; GXAttnFn atten; };
struct TevSwapShadow { GXTevColorChan r, g, b, a; };
struct TevOrderShadow { GXTexCoordID coord; GXTexMapID map; GXChannelID color; };
struct IndScaleShadow { GXIndTexScale s, t; };
struct TevOpShadow { GXTevOp op; GXTevBias bias; GXTevScale scale; GXBool clamp; GXTevRegID dest; };

struct GSgfxFogRegisters {
    struct {
        u32 id : 8;
        u32 unused : 4;
        u32 coefficient : 20;
    } a;
    struct {
        u32 id : 8;
        u32 mantissa : 24;
    } b;
    struct {
        u32 id : 8;
        u32 shift : 24;
    } bShift;
    struct {
        u32 id : 8;
        u32 function : 3;
        u32 projection : 1;
        u32 coefficient : 20;
    } c;
};

enum GSgfxCullType { GSGFX_CULL_NONE, GSGFX_CULL_FRONT, GSGFX_CULL_BACK, GSGFX_CULL_ALL };
enum GSgfxClipMode { GSGFX_CLIP_ENABLED, GSGFX_CLIP_DISABLED };
struct GSgfxTexCoordOffsets { u8 lineOffset, pointOffset; };
struct TexGenShadow { GXTexGenType function; GXTexGenSrc source; u32 matrix; bool normalize; u32 postMatrix; };
struct SwapModeShadow { GXTevSwapSel raster, texture; };
struct BPFogColor { u8 address, red, green, blue; };

struct GSgfxGXState {
    u32 bpDirty, tevOrderDirty, indScaleDirty, texCoordDirty;
    u8 reserved0[8];
    u32 kselDirty, tevColorDirty, tevAlphaDirty;
    u32 regColorDirty;
    u32 kColorDirty, tevIndirectDirty;
    BPGenMode bpGenMode;
    BPZMode bpZMode;
    BPBlend bpBlend;
    BPDestinationAlpha bpDestinationAlpha;
    BPPEControl bpPEControl;
    u8 reserved2[8];
    BPScissor bpScissorTL, bpScissorBR;
    u32 clipMode;
    BPTevOrder bpTevOrder[8];
    BPIndOrder bpIndOrder;
    BPIndScale bpIndScale[2];
    u8 reserved4[296];
    BPCoordScale bpTexCoordScaleS[8], bpTexCoordScaleT[8];
    BPLinePointSize bpLinePointSize;
    GSgfxCPMatrixIndexA cpMatrixIndexA;
    u32 cpMatrixIndexB;
    BPAlphaCompare bpAlphaCompare;
    u8 reserved5[8];
    BPKSel bpKSel[8];
    BPTevColorEnv bpTevColor[16];
    BPTevAlphaEnv bpTevAlpha[16];
    BPKColorPair bpRegColorRA[GX_MAX_TEVREG], bpRegColorBG[GX_MAX_TEVREG];
    BPKColorPair bpKColorRA[GX_MAX_KCOLOR], bpKColorBG[GX_MAX_KCOLOR];
    GSgfxFogRegisters fogRegisters;
    BPFogColor bpFogColor;
    BPFogRange bpFogRange;
    BPFogRangePair bpFogCoeffs[5];
    BPTevIndirect bpTevIndirect[16];
    u8 reserved8[8];
    TexGenShadow texGen[8];
    u8 texGenCount;
    u8 reservedTexGenCount[3];
    u8 lineWidth;
    GXTexOffset lineWidthTexOffset;
    u8 pointSize;
    GXTexOffset pointSizeTexOffset;
    GSgfxTexCoordOffsets texCoordOffsets[8];
    GXProjectionType projectionType;
    f32 projection[6];
    u8 coplanarEnabled;
    GSgfxCullType cullMode;
    GSgfxClipMode clipModeShadow;
    struct { u16 left, top, width, height; s32 offsetX, offsetY; } scissor;
    u8 chanCount;
    ChanCtrlShadow chanCtrl[4];
    ColorShadow ambColor[2], matColor[2];
    TevOrderShadow tevOrder[16];
    u8 tevStageCount;
    u8 indStageCount;
    TevColorInputs tevColorIn[16];
    TevAlphaInputs tevAlphaIn[16];
    TevOpShadow tevColorOp[16], tevAlphaOp[16];
    ColorShadow kColor[4];
    s32 kColorSel[16], kAlphaSel[16];
    SwapModeShadow swapMode[16];
    TevSwapShadow tevSwap[4];
    u8 tevIndirectMode[16];
    struct { GXTexCoordID coord; GXTexMapID map; } indOrder[4];
    IndScaleShadow indScale[4];
    struct { GXBlendMode mode; GXBlendFactor src, dst; GXLogicOp logic; } blend;
    u8 colorUpdateEnabled;
    u8 alphaUpdateEnabled;
    struct { GXCompare c0; GXAlphaOp op; GXCompare c1; u8 r0, r1; } alphaCompare;
    u8 reserved14[12];
    u8 depthCompareEnabled;
    GXCompare depthCompareFunction;
    u8 depthUpdateEnabled;
    u8 reservedDepthUpdate[3];
    u8 zCompareBeforeTexture;
    u8 ditherEnabled;
    u8 destinationAlphaEnabled;
    u8 destinationAlpha;
    GXFogType fogType;
    f32 fogStartZ;
    f32 fogEndZ;
    f32 fogNearZ;
    f32 fogFarZ;
    u8 fogColorDirty;
    GXColor fogColor;
    GXBool fogRangeEnable;
    u16 fogRangeCenter;
    GXFogAdjTable fogRangeTable;
    u8 reserved15[28];
};

struct GSgfxState {
    GSgfxGXState gx;
    GSgfxLayer *activeLayer;
    void *pendingXFB;
    GSgfxRenderPhase renderPhase;
    volatile GSgfxRenderFifoEntry *renderFifoCursor;
    GSgfx_GCFifoObj *blockFifo;
    GSgfx_GCFifoObj *blockGpuFifo;
    void *blockStart;
    void *blockEnd;
    u8 blockComplete;
    u8 blockActive;
};
extern GSgfxState *gsgfxState;
extern GSgfxGPUMode gsgfx_gpu_mode;
extern "C" u8 *_layerStateLastHWState;

struct _GScamera;
typedef struct _GScamera GScamera;

struct GSgfxVFArray {
    u16 flags;
    u8 stride;
    GXAttr attr;
    void *base;
    u32 size;
};

enum GSgfxVFFlag {
    GSGFX_VF_FLAG_FMT_DIRTY = 0x2,
    GSGFX_VF_FLAG_DESC_DIRTY = 0x4,
    GSGFX_VF_FLAG_INVALIDATE_VC = 0x8
};

static const int GSGFX_VF_ARRAY_FLAG_FLUSH = 1;

struct GSgfxVF {
    u16 flags;
    u8 colorCount;
    u8 textureCount;
    GXVtxFmt fmtIndex;
    GXVtxAttrFmtList fmt[GX_VA_MAX_ATTR + 1];
    GXVtxDescList desc[GX_VA_MAX_ATTR + 1];
    GSgfxVFArray array[GX_VA_MAX_ATTR + 1];
};

struct GSgfxLight;

// Selector for the matrices returned by GSgfxMatrixGetPtr. The first two come
// from the active layer; the camera matrices come from the active camera.
enum GSgfxMatrixSelector {
    GSGFX_MATRIX_CURRENT = 0,
    GSGFX_MATRIX_CURRENT_INVERSE_TRANSPOSE = 1,
    GSGFX_MATRIX_VIEW = 2,
    GSGFX_MATRIX_VIEW_INVERSE = 3,
    GSGFX_MATRIX_PROJECTION = 4
};

enum GSgfxMatrixFlags { GS_MATRIX_INVERSE_TRANSPOSE_DIRTY = 1 };

struct GSgfxMatrixStackEntry {
    u32 mFlags;
    GSmtx mMatrix;
    GSmtx mInverseTranspose;
};
class GSgfxMatrixStack {
public:
    GSgfxMatrixStack(u32 capacity);
    ~GSgfxMatrixStack();
    void push(GSmtx *mtx);
    void pushMult(GSmtx *mtx);
    void pop(void);
    GSmtx *top(void);
    GSmtx *currentMatrix() { return &mCurrentEntry->mMatrix; }
    void identity()
    {
        memcpy(&mCurrentEntry->mMatrix, mtxIdent, 0x30);
        mCurrentEntry->mFlags |= GS_MATRIX_INVERSE_TRANSPOSE_DIRTY;
    }
    void mult(GSmtx *matrix)
    {
        PSMTXConcat((const f32 (*)[4])&mCurrentEntry->mMatrix,
                    (const f32 (*)[4])matrix,
                    (f32 (*)[4])&mCurrentEntry->mMatrix);
        mCurrentEntry->mFlags |= GS_MATRIX_INVERSE_TRANSPOSE_DIRTY;
    }
    GSgfxMatrixStackEntry *mEntries;
    GSgfxMatrixStackEntry *mCurrentEntry;
    GSgfxMatrixStackEntry *mLastEntry;
};


union GScolor {
    u32 rgba;
    GXColor channels;
};
enum GSgfxTunitKReg { GSGFX_KREG0, GSGFX_KREG1, GSGFX_KREG2, GSGFX_KREG3 };
enum GSgfxCunitAlpha { GSGFX_CUNIT_COLOR, GSGFX_CUNIT_ALPHA, GSGFX_CUNIT_COLOR_AND_ALPHA = 2 };
enum GSgfxCunitSrc { GSGFX_CUNIT_REGISTER, GSGFX_CUNIT_VERTEX_COLOR = 1 };
enum GSgfxLightType { GSGFX_LIGHT_SPECULAR, GSGFX_LIGHT_SPOT, GSGFX_LIGHT_DIFFUSE };
enum GSgfxDiffuseFunc { GSGFX_DIFFUSE_NONE, GSGFX_DIFFUSE_SIGN, GSGFX_DIFFUSE_CLAMP };
enum GSgfxTunitCArg {
    GSGFX_TUNIT_C_PREV,
    GSGFX_TUNIT_C_APREV,
    GSGFX_TUNIT_C_C0,
    GSGFX_TUNIT_C_A0,
    GSGFX_TUNIT_C_C1,
    GSGFX_TUNIT_C_A1,
    GSGFX_TUNIT_C_C2,
    GSGFX_TUNIT_C_A2,
    GSGFX_TUNIT_C_TEXC,
    GSGFX_TUNIT_C_TEXA,
    GSGFX_TUNIT_C_RASC,
    GSGFX_TUNIT_C_RASA,
    GSGFX_TUNIT_C_ONE,
    GSGFX_TUNIT_C_HALF,
    GSGFX_TUNIT_C_KONST,
    GSGFX_TUNIT_C_ZERO
};
enum GSgfxTunitAArg {
    GSGFX_TUNIT_A_PREV,
    GSGFX_TUNIT_A_A0,
    GSGFX_TUNIT_A_A1,
    GSGFX_TUNIT_A_A2,
    GSGFX_TUNIT_A_TEXA,
    GSGFX_TUNIT_A_RASA,
    GSGFX_TUNIT_A_KONST,
    GSGFX_TUNIT_A_ZERO
};
enum GSgfxKColorSelection { GSGFX_KCOLOR_K0 = 12, GSGFX_KCOLOR_K1 = 13, GSGFX_KCOLOR_K2 = 14, GSGFX_KCOLOR_K3 = 15 };
enum GSgfxKAlphaSelection { GSGFX_KALPHA_K0 = 28, GSGFX_KALPHA_K1 = 29, GSGFX_KALPHA_K2 = 30, GSGFX_KALPHA_K3 = 31 };
enum GSgfxTunitChannel { GSGFX_TUNIT_CHANNEL_COLOR0A, GSGFX_TUNIT_CHANNEL_COLOR1A };
struct GSgfxTunitColor {
    u32 signedFormat;
    union { GScolor color; GXColorS10 signedColor; } value;
};
struct GSgfxTunitSwapMode { GXTevSwapSel raster, texture; };
struct GSgfxTunitSwapTable { GXTevColorChan red, green, blue, alpha; };
struct GSgfxTunitOrder {
    GXTexCoordID texCoord;
    GXTexMapID texMap;
    GXChannelID channel;
};
struct GSgfxTunitColorInputs { GSgfxTunitCArg a, b, c, d; };
struct GSgfxTunitAlphaInputs { GSgfxTunitAArg a, b, c, d; };

static const int GSGFX_TEV_CHANNEL_MIN = -1024;
static const int GSGFX_TEV_CHANNEL_MAX = 1023;

enum GSgfxZCmpFunc { GSGFX_Z_COMPARE_LESS = 1, GSGFX_Z_COMPARE_ALWAYS = 7, GSGFX_Z_COMPARE_LEQUAL = 3, GS_GFX_Z_COMPARE_LEQUAL = 3 };
enum GSgfxACmpFunc { GSGFX_A_COMPARE_NEVER = 0, GSGFX_A_COMPARE_GREATER = 4, GSGFX_A_COMPARE_ALWAYS = 7, GS_GFX_A_COMPARE_ALWAYS = 7 };
enum GSgfxAlphaOp { GSGFX_ALPHA_AND = 0, GSGFX_ALPHA_OR = 1, GS_GFX_ALPHA_AND = 0 };
enum GSgfxTunitOp { GSGFX_TUNIT_OP_ADD = 0, GSGFX_TUNIT_OP_SUBTRACT = 1 };
enum GSgfxTunitBias { GSGFX_TUNIT_BIAS_ZERO = 0 };
enum GSgfxTunitScale {
    GSGFX_TUNIT_SCALE_ONE = 0,
    GSGFX_TUNIT_SCALE_TWO = 1,
    GSGFX_TUNIT_SCALE_FOUR = 2,
    GSGFX_TUNIT_SCALE_DIVIDE_2 = 3
};
enum GSgfxTunitReg { GSGFX_TUNIT_REG_PREV, GSGFX_TUNIT_REG0, GSGFX_TUNIT_REG1, GSGFX_TUNIT_REG2 };

struct GSgfxTunitOpState {
    GSgfxTunitOp operation;
    GSgfxTunitBias bias;
    GSgfxTunitScale scale;
    u8 clamp;
    u8 reserved[3];
    GSgfxTunitReg output;
};


// Layer selected for a primitive submission.
#include <GSgfxTypes.h>

// Primitive operation emitted by a surface.
enum GSgfxPrimType {
    GSGFX_QUADS = 0x80,
    GSGFX_PRIM_TRIANGLES = 0x90,
    GS_GFX_PRIM_TRIANGLE_STRIP = 0x98,
    GSGFX_PRIM_TRIANGLE_FAN = 0xA0,
    GSGFX_PRIM_LINES = 0xA8,
    GSGFX_PRIM_LINE_STRIP = 0xB0,
    GSGFX_PRIM_POINTS = 0xB8
};
enum GSgfxLogicOp {
    GSGFX_LOGIC_CLEAR,
    GSGFX_LOGIC_AND,
    GSGFX_LOGIC_REVAND,
    GSGFX_LOGIC_COPY,
    GSGFX_LOGIC_INVAND,
    GSGFX_LOGIC_NOOP,
    GSGFX_LOGIC_XOR,
    GSGFX_LOGIC_OR,
    GSGFX_LOGIC_NOR,
    GSGFX_LOGIC_EQUIV,
    GSGFX_LOGIC_INV,
    GSGFX_LOGIC_REVOR,
    GSGFX_LOGIC_INVCOPY,
    GSGFX_LOGIC_INVOR,
    GSGFX_LOGIC_NAND,
    GSGFX_LOGIC_SET
};
enum GSgfxBlendType { GSGFX_BLEND_NONE, GSGFX_BLEND_BLEND, GSGFX_BLEND_LOGIC, GSGFX_BLEND_SUBTRACT , GS_GFX_BLEND_NONE = 0, GS_GFX_BLEND_ALPHA = 1 };
enum GSgfxBlendFactor { GSGFX_BLEND_ZERO, GSGFX_BLEND_ONE, GSGFX_BLEND_SRC_COLOR, GSGFX_BLEND_INV_SRC_COLOR, GSGFX_BLEND_SRC_ALPHA, GSGFX_BLEND_INV_SRC_ALPHA, GSGFX_BLEND_DST_ALPHA, GSGFX_BLEND_INV_DST_ALPHA , GS_GFX_FACTOR_ZERO = 0, GS_GFX_FACTOR_ONE = 1 };
enum GSgfxLayerPass {
    GSGFX_LAYER_PASS_OPAQUE = 0,
    GSGFX_LAYER_PASS_XLU,
    GSGFX_LAYER_PASS_NONE,
    GS_GFX_PASS_OPAQUE = GSGFX_LAYER_PASS_OPAQUE,
    GS_GFX_PASS_TRANSLUCENT = GSGFX_LAYER_PASS_XLU,
};

enum GSgfxLayerOffset { GS_LAYER_INSERT_NONE = 0, GS_LAYER_INSERT_BEFORE = 1, GS_LAYER_INSERT_AFTER = 2,
                        GS_LAYER_INSERT_FIRST = 3, GS_LAYER_INSERT_LAST = 4 };
struct _gsgfxLayerFifo {
    void *mFifoBuffer;
    u32 bufferSize;
    GSgfx_GCFifoObj fifo;
    void *renderStart;
    void *renderEnd;
    u32 perfColor;
    u8 redirectEnabled;
    GSgfxLayerID redirectLayerID;
    GSgfxLayerPass redirectPass;
    GSgfxLayerOffset redirectOffset;
    _gsgfxLayerFifo *fifoBefore;
    _gsgfxLayerFifo *fifoAfter;
    u16 wrapCount;
    u16 overflowFlag;
    u32 prevFrameBytes;
    u32 frameBytes;
    u32 peakBytes;
};
typedef _gsgfxLayerFifo GSgfxDrawPass;
extern _gsgfxLayerFifo *gsgfx_layer_activeFifo;
extern u8 gsgfx_layer_surface_active;

enum { GSGFX_FIFO_LOAD_XF = 0x10, GSGFX_XF_CLIP_DISABLE = 0x1005 };

const u32 GSGFX_FIFO_ADDRESS = 0xCC008000;

// Render mode selected by the GS graphics layer.
enum GSgfxRenderMode { GSGFX_RENDER_MODE_NORMAL = 0, GSGFX_RENDER_MODE_BLUE_CHANNEL = 1 };

enum GSgfxRenderFlag {
    GSGFX_RENDER_FLAG_VISIBLE = 0x1,
    GSGFX_RENDER_FLAG_PASS0_VISIBLE = 0x2,
    GSGFX_RENDER_FLAG_PASS1_VISIBLE = 0x4,
    GSGFX_RENDER_FLAG_CLEAR_COLOR = 0x8,
    GSGFX_RENDER_FLAG_CLEAR_ALPHA = 0x10,
    GSGFX_RENDER_FLAG_CLEAR_DEPTH = 0x20,
    GSGFX_RENDER_FLAG_WANT_CLEAR_COLOR = 0x40,
    GSGFX_RENDER_FLAG_WANT_CLEAR_ALPHA = 0x80,
    GSGFX_RENDER_FLAG_WANT_CLEAR_DEPTH = 0x100,
    GSGFX_RENDER_FLAG_TEXTURE_COPY = 0x200,
    GSGFX_RENDER_FLAG_INVALIDATE_VERTEX_CACHE = 0x08000000,
    GSGFX_RENDER_FLAG_INVALIDATE_TEXTURE_CACHE = 0x10000000,
    GSGFX_RENDER_FLAG_REFRESH_PE_CONTROL = 0x20000000,
    GSGFX_RENDER_FLAG_SYNC_TEXTURE_MODE = 0x40000000,
    GSGFX_RENDER_FLAG_INVALIDATE_STATE = 0x80000000,
};

enum GSgfxLightStateFlag { GSGFX_LIGHT_STATE_CHANNEL_COUNT = 1, GSGFX_LIGHT_STATE_POSITION = 2, GSGFX_LIGHT_STATE_DIRECTION = 4, GSGFX_LIGHT_STATE_LIGHTS = 16 };
enum GSgfxLightDirtyFlag {
    GSGFX_LIGHT_DIRTY_COLOR = 0x01,
    GSGFX_LIGHT_DIRTY_POSITION = 0x02,
    GSGFX_LIGHT_DIRTY_DIRECTION = 0x04,
    GSGFX_LIGHT_DIRTY_ATTENUATION = 0x08,
    GSGFX_LIGHT_DIRTY_SPOT = 0x10,
    GSGFX_LIGHT_DIRTY_HALF_ANGLE = 0x20,
    GSGFX_LIGHT_DIRTY_SHININESS = 0x40
};
enum GSgfxTunitCountFlag { GSGFX_TUNIT_COUNT_DIRTY = 1 };

struct GSgfxPassState {
    u32 mFlags;
    u32 mGeometryFlags;
    u32 mTexGenFlags;
    u32 mTexCoordOffsetFlags;
    u32 mRasterFlags;
    u32 mLightFlags;
    u32 mChannelFlags;
    u32 mAmbientFlags;
    u32 mMaterialFlags;
    u32 mTunitCountFlags;
    u32 mTunitOrderFlags;
    u32 mColorInputFlags;
    u32 mAlphaInputFlags;
    u32 mColorOpFlags;
    u32 mAlphaOpFlags;
    u32 mRegColorFlags;
    u32 mIndirectOperationFlags;
    u32 mIndirectStageFlags;
    u32 mIndirectOrderFlags;
    u32 mIndirectScaleFlags;
    u32 mKColorFlags;
    u32 mKColorSelFlags;
    u32 mKAlphaSelFlags;
    u32 mSwapModeFlags;
    u32 mSwapTableFlags;
    u32 mGpuFlags;
    GSgfxVF *mLoadedVtxFmt[GX_MAX_VTXFMT];
    GSgfxVF *mLoadedVtxDesc;
    GSgfxMatrixStackEntry *mLoadedMatrix;
    u8 mFixedMatrixIndexSet;
    u32 mTextureState;   // 0x94: bits of the texture slots the pass loaded.
    GStexture *mTextures[8]; // 0x98: textures cached by this render pass.

};

enum GSgfxDLFlags {
    GS_DISPLAY_LIST_ALLOCATED = 1,
    GS_DISPLAY_LIST_DIRTY = 2,
    GS_DISPLAY_LIST_SINGLE_SURFACE = 4,
};

enum { GS_DISPLAY_LIST_HEADER_BYTES = 3 };
struct GSgfxDL {
    u16 mFlags;
    u16 mVertexStride;
    char *mData;
    u32 mSize;
    GSgfxVF *mVertexFormat;

    char *VertexData(u16 vertex) {
        if (mFlags & GS_DISPLAY_LIST_ALLOCATED)
            return mData + vertex * mVertexStride + GS_DISPLAY_LIST_HEADER_BYTES;
        return 0;
    }
    u16 VertexStride() {
        if (mFlags & GS_DISPLAY_LIST_ALLOCATED)
            return mVertexStride;
        return 0;
    }
    GSgfxVF *VertexFormat() {
        if (mFlags & GS_DISPLAY_LIST_ALLOCATED)
            return mVertexFormat;
        return 0;
    }
    void Invalidate() { mFlags |= GS_DISPLAY_LIST_DIRTY; }
};

enum GSgfxProjectionType { GS_PROJECTION_PERSPECTIVE = 0, GS_PROJECTION_ORTHOGRAPHIC = 1 };

struct GSgfxProjectionState {
    GSgfxProjectionType mType;
    f32 mParameters[6];
    u16 mScissorLeft;
    u16 mScissorTop;
    u16 mScissorWidth;
    u16 mScissorHeight;
    f32 mViewportLeft;
    f32 mViewportTop;
    f32 mViewportCentreX;
    f32 mViewportCentreY;
};
enum GSgfxGeometryFlag { GSGFX_GEOMETRY_TEXGEN_COUNT = 1, GSGFX_GEOMETRY_LINE_WIDTH = 0x4, GSGFX_GEOMETRY_POINT_SIZE = 0x8, GSGFX_GEOMETRY_PROJECTION = 0x20 };


enum GSgfxTgenFunc {
    GS_GFX_TGEN_MTX3X4 = 0,
    GS_GFX_TGEN_MTX2X4,
    GS_GFX_TGEN_BUMP0,
    GS_GFX_TGEN_BUMP1,
    GS_GFX_TGEN_BUMP2,
    GS_GFX_TGEN_BUMP3,
    GS_GFX_TGEN_BUMP4,
    GS_GFX_TGEN_BUMP5,
    GS_GFX_TGEN_BUMP6,
    GS_GFX_TGEN_BUMP7
};

enum GSgfxTgenSrc {
    GS_GFX_TGEN_SRC_POSITION = 0,
    GS_GFX_TGEN_SRC_TEX0 = 4,
    GS_GFX_TGEN_SRC_TEX1,
    GS_GFX_TGEN_SRC_TEX2,
    GS_GFX_TGEN_SRC_TEX3,
    GS_GFX_TGEN_SRC_TEX4,
    GS_GFX_TGEN_SRC_TEX5,
    GS_GFX_TGEN_SRC_TEX6,
    GS_GFX_TGEN_SRC_TEX7
};

enum GSgfxTunitFunc {
    GS_GFX_TUNIT_MODULATE = 0,
    GS_GFX_TUNIT_DECAL = 1,
    GS_GFX_TUNIT_BLEND = 2,
    GS_GFX_TUNIT_TEXTURE_REPLACE = 3,
    GS_GFX_TUNIT_COLOR_REPLACE = 4,
    GS_GFX_TUNIT_TEXTURE_ADD = 5,
    GS_GFX_TUNIT_COLOR_ADD = 6,
    GS_GFX_TUNIT_MODULATE_ADD = 7
};

struct GSgfxTexGenState {
    GSgfxTgenFunc mFunction;
    GSgfxTgenSrc mSource;
    u32 mMatrix;
    bool mNormalize;
    u32 mPostMatrix;
    GSgfxLight *mLight;
};

struct GSgfxChannelState {
    u8 mLightingEnabled;
    GSgfxCunitSrc mAmbientSource;
    GSgfxCunitSrc mMaterialSource;
    u32 mLightMask;
    GSgfxDiffuseFunc mDiffuseFunction;
    GSgfxLightType mLightType;
    GSgfxLight *mLights[8];
};

enum GSgfxIndTexMtxID { GS_GFX_IND_MTX0 = 1 };

enum GSgfxIndOperationKind {
    GSGFX_INDIRECT_DIRECT,
    GSGFX_INDIRECT_INDIRECT,
    GSGFX_INDIRECT_WARP,
    GSGFX_INDIRECT_TILE,
    GSGFX_INDIRECT_BUMP_ST,
    GSGFX_INDIRECT_BUMP_XYZ,
    GSGFX_INDIRECT_REPEAT
};

struct GSgfxIndOperation {
    GSgfxIndOperationKind mKind;
    union {
        struct {
            u8 stage;
            GXIndTexFormat format;
            GXIndTexBiasSel bias;
            GXIndTexMtxID matrix;
            GXIndTexWrap wrapS, wrapT;
            GXIndTexAlphaSel alpha;
            u8 addPrevious, useOriginalLOD;
        } indirect;
        struct {
            u8 stage;
            u8 signedOffset, replaceMode;
            GXIndTexMtxID matrix;
        } warp;
        struct {
            u8 stage;
            u16 sizeS, sizeT, spacingS, spacingT;
            GXIndTexFormat format;
            GXIndTexMtxID matrix;
            GXIndTexBiasSel bias;
            GXIndTexAlphaSel alpha;
        } tile;
        struct {
            u8 stage;
            GXIndTexMtxID matrix;
        } bump;
    } args;
};

enum GSgfxFogType {
    GSGFX_FOG_NONE = GX_FOG_NONE,
    GSGFX_FOG_LINEAR = GX_FOG_PERSP_LIN,
    GSGFX_FOG_EXP = GX_FOG_PERSP_EXP,
    GSGFX_FOG_EXP2 = GX_FOG_PERSP_EXP2,
    GSGFX_FOG_REVEXP = GX_FOG_PERSP_REVEXP,
    GSGFX_FOG_REVEXP2 = GX_FOG_PERSP_REVEXP2
};

struct GSgfxRenderState {
    u8 mTexGenCount;
    u8 mReserved0[3];
    GSgfxTexGenState mTexGen[8];
    u8 mLineWidth;
    u8 mReserved1[3];
    GXTexOffset mLineWidthTexOffset;
    u8 mPointSize;
    u8 mReserved2[3];
    GXTexOffset mPointSizeTexOffset;
    GSgfxTexCoordOffsets mTexCoordOffsets[8];
    GSgfxProjectionState mProjectionState;
    u8 mCoplanarEnabled;
    u8 mReserved4[3];
    GSgfxCullType mCullMode;
    GSgfxClipMode mClipMode;
    u8 mLightCount;
    u8 mReserved5[3];
    GSgfxLight *mLights[8];
    u8 mCunitCount;
    GSgfxChannelState mChannels[4];
    GScolor mAmbientColor[2];
    GScolor mMaterialColor[2];
    u8 mTunitCount;
    GSgfxTunitOrder mTunitOrder[16];
    GSgfxTunitColorInputs mTunitColorInputs[16];
    GSgfxTunitAlphaInputs mTunitAlphaInputs[16];
    GSgfxTunitOpState mTunitColorOp[16];
    GSgfxTunitOpState mTunitAlphaOp[16];
    GSgfxTunitColor mTunitRegColor[GX_MAX_TEVREG];
    GSgfxIndOperation mTevIndirectOps[4];
    u8 mIndirectStageCount;
    struct { GXTexCoordID coord; GXTexMapID map; } mIndirectOrder[GX_MAX_INDTEXSTAGE];
    struct { GXIndTexScale scaleS, scaleT; } mIndirectCoordScale[GX_MAX_INDTEXSTAGE];
    GScolor mTunitKColor[GX_MAX_KCOLOR];
    GSgfxKColorSelection mTunitKColorSel[16];
    GSgfxKAlphaSelection mTunitKAlphaSel[16];
    GSgfxTunitSwapMode mTunitSwapMode[16];
    GSgfxTunitSwapTable mTunitSwapTable[GX_MAX_TEVSWAP];
    GSgfxBlendType mBlendType;
    GSgfxBlendFactor mBlendSrc, mBlendDst;
    GSgfxLogicOp mBlendLogic;
    u8 mDestinationAlphaEnabled;
    u8 mDestinationAlpha;
    u8 mColorUpdateEnabled;
    u8 mAlphaUpdateEnabled;
    u8 mDepthUpdateEnabled;
    u8 mReservedDepthUpdate[3];
    u8 mDepthCompareEnabled;
    GSgfxZCmpFunc mDepthCompareFunction;
    GSgfxACmpFunc mAlphaCompareFunction0;
    GSgfxAlphaOp mAlphaCompareOperation;
    GSgfxACmpFunc mAlphaCompareFunction1;
    u8 mAlphaCompareReference0;
    u8 mAlphaCompareReference1;
    u8 mDepthCompareBeforeTexture;
    u8 mReservedPixelMode;
    u8 mDitherEnabled;
    GSgfxFogType mFogType;
    f32 mFogStartZ, mFogEndZ;
    f32 mProjectionNear, mProjectionFar;
    GScolor mFogColor;
    GXFogAdjTable mFogRangeTable;
    u16 mFogRangeCenter;
    u8 mFogRangeAdj;
    u8 mFog;
};


enum GSgfxLayerType { GS_GFX_LAYER_NORMAL = 0, GS_GFX_LAYER_DISTORTION = 1, GS_GFX_LAYER_FRAMEBUFFER_COPY = 4 };

struct _GSgfxLayerData {
    GSgfxLayerID id;
    char *name;
    GSgfxLayerType type;
    bool clearColor;
    bool clearAlpha;
    bool clearDepth;
    bool visible;
    unsigned long pass0FifoSize;
    unsigned long pass1FifoSize;
    unsigned long matrixStackCapacity;
};

class GSgfxLayerConfig {
public:
    static void Setup(_GSgfxLayerData *config);
    static void Remove(GSgfxLayerID id);
    static void Move(GSgfxLayerID from, GSgfxLayerID to, GSgfxLayerOffset offset);
    /* Registers a layer and hands back the id it was filed under, which the
     * callers pass straight on to GSgfxLayerFindByID. */
    static GSgfxLayerID Add(char *name, unsigned long pass0FifoSize, unsigned long pass1FifoSize,
                   unsigned long matrixStackCapacity, GSgfxLayerType type, bool clearColor, bool clearAlpha,
                   bool clearDepth, GSgfxLayerID relativeLayerID, GSgfxLayerOffset offset);
};

enum GSgfxDirtyFlag {
    GS_GFX_DIRTY_GEOMETRY = 0x1,
    GS_GFX_DIRTY_RASTER = 0x2,
    GS_GFX_DIRTY_CHANNELS = 0x4,
    GS_GFX_DIRTY_TEV = 0x8,
    GS_GFX_DIRTY_TEV_KONST = 0x10,
    GS_GFX_DIRTY_TEV_SWAP = 0x20,
    GS_GFX_DIRTY_PIXEL = 0x40,
    GS_GFX_DIRTY_INDIRECT = 0x80
};

enum GSgfxPixelDirtyFlag {
    GS_GFX_PIXEL_DIRTY_BLEND = 0x1,
    GS_GFX_PIXEL_DIRTY_DESTINATION_ALPHA = 0x2,
    GS_GFX_PIXEL_DIRTY_WRITE_ENABLES = 0x4,
    GS_GFX_PIXEL_DIRTY_DEPTH_COMPARE = 0x8,
    GS_GFX_PIXEL_DIRTY_ALPHA_COMPARE = 0x10,
    GS_GFX_PIXEL_DIRTY_DITHER = 0x20,
    GS_GFX_PIXEL_DIRTY_FOG = 0x40,
    GS_GFX_PIXEL_DIRTY_FOG_COLOR = 0x80,
    GS_GFX_PIXEL_DIRTY_FOG_RANGE_TABLE = 0x100,
    GS_GFX_PIXEL_DIRTY_FOG_RANGE_UPLOAD = 0x200
};

enum GSgfxRasterDirtyFlag {
    GS_GFX_RASTER_DIRTY_SCISSOR = 0x1,
    GS_GFX_RASTER_DIRTY_CULL = 0x2,
    GS_GFX_RASTER_DIRTY_CLIP = 0x4,
    GS_GFX_RASTER_DIRTY_COPLANAR = 0x8,
    GS_GFX_RASTER_DIRTY_VIEWPORT = 0x10
};

static const unsigned int GS_GFX_INDIRECT_DIRTY_COUNT = 0x1;
static const unsigned int GS_GFX_STAGE_ZERO_MASK = 0x1;
static const unsigned int GS_GFX_TEXCOORD_ZERO_MASK = 0x1;

enum GSgfxTextureMapMask {
    GS_GFX_TEXTURE_MAP_ZERO_MASK = 0x1,
    GS_GFX_TEXTURE_MAP_ONE_MASK = 0x2
};

enum GSgfxTevOrderSource {
    GS_GFX_TEV_ORDER_TEXCOORD,
    GS_GFX_TEV_ORDER_TEXTURE_MAP,
    GS_GFX_TEV_ORDER_COLOR_CHANNEL
};

// How a layer's framebuffer copy is configured (mTextureCopyMode).
enum GSgfxTextureCopyMode {
    GSGFX_TEXTURE_COPY_DISABLED = 0,
    GSGFX_TEXTURE_COPY_NO_CONFIG = 1,
    GSGFX_TEXTURE_COPY_CUSTOM_CONFIG = 2,
};

/* Selects the layer-owned, shared framebuffer copy in SetTextureCopy. */
#define GS_GFX_LAYER_SHARED_TEXTURE_COPY ((GStexture *)0xFEFEFEFE)

// One marked-off stretch of a layer fifo. When the fifo is handed to the
// renderer it is split at each segment end and the callback runs when the
// GPU reaches that point; a zero callback marks the end of the list.
struct GSgfxLayerFifoSegment {
    GSgfxLayerPass pass;
    void *end;
    void (*callback)(void *);
    void *callbackArgument;
};

// Graphics state and draw commands for one layer.
class GSgfxLayer {
public:
    GSgfxLayer(GSgfxLayerID id, char *name, u32 pass0FifoSize, u32 pass1FifoSize,
               u32 matrixStackCapacity, GSgfxLayerType type);
    ~GSgfxLayer();
    void SetupGPUState();
    void SetupRenderState();
    void LoadHWState();
    void renderState_NL_VC_T(u8 textureCount);
    void renderState_NL_NVC_T(u8 textureCount);
    void renderState_NL_NVC_NT();
    void SetPassRedirect(GSgfxLayerPass fromPass, bool enabled, GSgfxLayer *toLayer,
                         GSgfxLayerPass toPass, GSgfxLayerOffset offset);
    void SetClearFlags(bool color, bool alpha, bool depth);
    void SetTextureCopy(GStexture* texture, bool enableCopy, u8* copyConfig);
    void GetFifoSize(u32 *pass0Size, u32 *pass1Size);
    void textureCopy(GSgfxLayerPass pass, GStexture *texture, bool enableCopy,
                     u8 *copyConfig, bool clearColor, bool clearAlpha, bool clearDepth);
    GStexture *GetTextureCopy(void);
    void EffectTextureCopy(GStexture *texture, bool enableCopy, u8 *copyConfig,
                           bool clearColor, bool clearAlpha, bool clearDepth);
    void EffectScreenClear(bool color, bool alpha, bool depth);
    void EffectDistortion();
    void PrepareDistortion();
    void PrepareFBCopy();
    void perspectiveProjection(const f32 matrix[4][4])
    {
        mRenderState.mProjectionState.mType = GS_PROJECTION_PERSPECTIVE;
        mRenderState.mProjectionState.mParameters[0] = matrix[0][0];
        mRenderState.mProjectionState.mParameters[1] = matrix[0][2];
        mRenderState.mProjectionState.mParameters[2] = matrix[1][1];
        mRenderState.mProjectionState.mParameters[3] = matrix[1][2];
        mRenderState.mProjectionState.mParameters[4] = matrix[2][2];
        mRenderState.mProjectionState.mParameters[5] = matrix[2][3];
    }
    void orthographicProjection(const f32 matrix[4][4]) {
        mRenderState.mProjectionState.mType = GS_PROJECTION_ORTHOGRAPHIC;
        mRenderState.mProjectionState.mParameters[0] = matrix[0][0];
        mRenderState.mProjectionState.mParameters[1] = matrix[0][3];
        mRenderState.mProjectionState.mParameters[2] = matrix[1][1];
        mRenderState.mProjectionState.mParameters[3] = matrix[1][3];
        mRenderState.mProjectionState.mParameters[4] = matrix[2][2];
        mRenderState.mProjectionState.mParameters[5] = matrix[2][3];
    }
    void projectionDepthRange(f32 nearDistance, f32 farDistance) {
        mRenderState.mProjectionNear = nearDistance;
        mRenderState.mProjectionFar = farDistance;
        if (mRenderState.mFog != 0) {
            if (mRenderState.mFogRangeAdj != 0) {
                mPassState[0].mGpuFlags |= GS_GFX_PIXEL_DIRTY_FOG_RANGE_TABLE;
                mPassState[1].mGpuFlags |= GS_GFX_PIXEL_DIRTY_FOG_RANGE_TABLE;
            }
            mPassState[0].mGpuFlags |= GS_GFX_PIXEL_DIRTY_FOG;
            mPassState[0].mFlags |= GS_GFX_DIRTY_PIXEL;
            mPassState[1].mGpuFlags |= GS_GFX_PIXEL_DIRTY_FOG;
            mPassState[1].mFlags |= GS_GFX_DIRTY_PIXEL;
        }
        mPassState[0].mGeometryFlags |= GSGFX_GEOMETRY_PROJECTION;
        mPassState[0].mFlags |= GS_GFX_DIRTY_GEOMETRY;
        mPassState[1].mGeometryFlags |= GSGFX_GEOMETRY_PROJECTION;
        mPassState[1].mFlags |= GS_GFX_DIRTY_GEOMETRY;
    }
    void lineWidth(u8 width, GXTexOffset texOffset) {
        mRenderState.mLineWidth = width;
        mRenderState.mLineWidthTexOffset = texOffset;
        mPassState[0].mGeometryFlags |= GSGFX_GEOMETRY_LINE_WIDTH;
        mPassState[0].mFlags |= GS_GFX_DIRTY_GEOMETRY;
        mPassState[1].mGeometryFlags |= GSGFX_GEOMETRY_LINE_WIDTH;
        mPassState[1].mFlags |= GS_GFX_DIRTY_GEOMETRY;
    }

    void pointSize(u8 size, GXTexOffset texOffset) {
        mRenderState.mPointSize = size;
        mRenderState.mPointSizeTexOffset = texOffset;
        mPassState[0].mGeometryFlags |= GSGFX_GEOMETRY_POINT_SIZE;
        mPassState[0].mFlags |= GS_GFX_DIRTY_GEOMETRY;
        mPassState[1].mGeometryFlags |= GSGFX_GEOMETRY_POINT_SIZE;
        mPassState[1].mFlags |= GS_GFX_DIRTY_GEOMETRY;
    }

    void texCoordGeneratorCount(u8 count) {
        mRenderState.mTexGenCount = count;
        mPassState[0].mGeometryFlags |= GSGFX_GEOMETRY_TEXGEN_COUNT;
        mPassState[0].mFlags |= GS_GFX_DIRTY_GEOMETRY;
        mPassState[1].mGeometryFlags |= GSGFX_GEOMETRY_TEXGEN_COUNT;
        mPassState[1].mFlags |= GS_GFX_DIRTY_GEOMETRY;
    }
    void FlushState();
    void endSurface();
    void beginSurface(u16 count);
    void beginSurface(GSgfxPrimType type, GSgfxVF *format, u16 count) {
        mPrimitiveType = type;
        setRenderStateAndSelect(format);
        beginSurface(count);
    }
    inline void SetRenderPass(GSgfxLayerPass pass);

    inline void blendMode(GSgfxBlendType type, GSgfxBlendFactor src, GSgfxBlendFactor dst, bool selectPass);
    inline void blendMode(GSgfxBlendType type, GSgfxBlendFactor src, GSgfxBlendFactor dst,
                          GSgfxLogicOp logic, bool selectPass);

    void tunitSwapMode(u8 stage, GXTevSwapSel raster, GXTevSwapSel texture) {
        mRenderState.mTunitSwapMode[stage].raster = raster;
        mRenderState.mTunitSwapMode[stage].texture = texture;
        mPassState[0].mSwapModeFlags |= 1 << stage;
        mPassState[0].mFlags |= GS_GFX_DIRTY_TEV_SWAP;
        mPassState[1].mSwapModeFlags |= 1 << stage;
        mPassState[1].mFlags |= GS_GFX_DIRTY_TEV_SWAP;
    }
    void tunitSwapTable(u8 table, GXTevColorChan red, GXTevColorChan green,
                        GXTevColorChan blue, GXTevColorChan alpha) {
        mRenderState.mTunitSwapTable[table].red = red;
        mRenderState.mTunitSwapTable[table].green = green;
        mRenderState.mTunitSwapTable[table].blue = blue;
        mRenderState.mTunitSwapTable[table].alpha = alpha;
        mPassState[0].mSwapTableFlags |= 1 << table;
        mPassState[0].mFlags |= GS_GFX_DIRTY_TEV_SWAP;
        mPassState[1].mSwapTableFlags |= 1 << table;
        mPassState[1].mFlags |= GS_GFX_DIRTY_TEV_SWAP;
    }
    void tunitRegColor(GSgfxTunitReg reg, GXColorS10 color) {
        mRenderState.mTunitRegColor[reg].signedFormat = 1;
#define CLAMP_TEV_COLOR(c) \
    (((c) > GSGFX_TEV_CHANNEL_MIN ? (c) : GSGFX_TEV_CHANNEL_MIN) < GSGFX_TEV_CHANNEL_MAX \
        ? ((c) > GSGFX_TEV_CHANNEL_MIN ? (c) : GSGFX_TEV_CHANNEL_MIN) : GSGFX_TEV_CHANNEL_MAX)
        mRenderState.mTunitRegColor[reg].value.signedColor.r = CLAMP_TEV_COLOR(color.r);
        mRenderState.mTunitRegColor[reg].value.signedColor.g = CLAMP_TEV_COLOR(color.g);
        mRenderState.mTunitRegColor[reg].value.signedColor.b = CLAMP_TEV_COLOR(color.b);
        mRenderState.mTunitRegColor[reg].value.signedColor.a = CLAMP_TEV_COLOR(color.a);
#undef CLAMP_TEV_COLOR
        mPassState[0].mRegColorFlags |= 1 << reg;
        mPassState[0].mFlags |= GS_GFX_DIRTY_TEV;
        mPassState[1].mRegColorFlags |= 1 << reg;
        mPassState[1].mFlags |= GS_GFX_DIRTY_TEV;
    }
    void scissor() {
        mRenderState.mProjectionState.mScissorLeft = 0;
        mRenderState.mProjectionState.mScissorTop = 0;
        GSgfxVideoGetEFBSize(&mRenderState.mProjectionState.mScissorWidth, &mRenderState.mProjectionState.mScissorHeight);
        mPassState[0].mRasterFlags |= GS_GFX_RASTER_DIRTY_SCISSOR;
        mPassState[0].mFlags |= GS_GFX_DIRTY_RASTER;
        mPassState[1].mRasterFlags |= GS_GFX_RASTER_DIRTY_SCISSOR;
        mPassState[1].mFlags |= GS_GFX_DIRTY_RASTER;
    }

    void tunitKRegSel(u8 stage, GSgfxTunitKReg reg);
    void cunitChannelGen(u8 channel, GSgfxCunitAlpha alpha,
                         GSgfxCunitSrc ambient, GSgfxCunitSrc material,
                         unsigned long lightCount, GSgfxLight **lights,
                         GSgfxLightType type, GSgfxDiffuseFunc diffuse);
    void drawCube();
    void drawCylinder(u8 slices);
    void drawDodecaedron();
    void drawIcosahedron();
    void drawOctahedron();
    void drawSphere(u8 slices);
    void drawSphere(u8 stacks, u8 slices);
    void drawTorus(f32 radius, u8 stacks, u8 slices);
    inline void cullMode(GSgfxCullType mode);

    void cunitCount(u8 count) {
        mRenderState.mCunitCount = count;
        mPassState[0].mLightFlags |= GSGFX_LIGHT_STATE_CHANNEL_COUNT;
        mPassState[0].mFlags |= GS_GFX_DIRTY_CHANNELS;
        mPassState[1].mLightFlags |= GSGFX_LIGHT_STATE_CHANNEL_COUNT;
        mPassState[1].mFlags |= GS_GFX_DIRTY_CHANNELS;
    }
    void tunitCount(u8 count) {
        mRenderState.mTunitCount = count;
        mPassState[0].mTunitCountFlags |= GSGFX_TUNIT_COUNT_DIRTY;
        mPassState[0].mFlags |= GS_GFX_DIRTY_TEV;
        mPassState[1].mTunitCountFlags |= GSGFX_TUNIT_COUNT_DIRTY;
        mPassState[1].mFlags |= GS_GFX_DIRTY_TEV;
    }
    void tunitMapping(u8 stage, u8 coord, u8 map, u8 channel) {
        mRenderState.mTunitOrder[stage].texCoord = (GXTexCoordID)coord;
        mRenderState.mTunitOrder[stage].texMap = (GXTexMapID)map;
        if (channel != GX_COLOR_NULL)
            mRenderState.mTunitOrder[stage].channel = (GXChannelID)(GX_COLOR0A0 + channel);
        else
            mRenderState.mTunitOrder[stage].channel = GX_COLOR_NULL;
        mPassState[0].mTunitOrderFlags |= 1 << stage;
        mPassState[0].mFlags |= GS_GFX_DIRTY_TEV;
        mPassState[1].mTunitOrderFlags |= 1 << stage;
        mPassState[1].mFlags |= GS_GFX_DIRTY_TEV;
    }
    void tunitColorArg(u8 stage, GSgfxTunitCArg a, GSgfxTunitCArg b, GSgfxTunitCArg c, GSgfxTunitCArg d) {
        mRenderState.mTunitColorInputs[stage].a = a;
        mRenderState.mTunitColorInputs[stage].b = b;
        mRenderState.mTunitColorInputs[stage].c = c;
        mRenderState.mTunitColorInputs[stage].d = d;
        mPassState[0].mColorInputFlags |= 1 << stage;
        mPassState[0].mFlags |= GS_GFX_DIRTY_TEV;
        mPassState[1].mColorInputFlags |= 1 << stage;
        mPassState[1].mFlags |= GS_GFX_DIRTY_TEV;
    }
    void tunitAlphaArg(u8 stage, GSgfxTunitAArg a, GSgfxTunitAArg b, GSgfxTunitAArg c, GSgfxTunitAArg d) {
        mRenderState.mTunitAlphaInputs[stage].a = a;
        mRenderState.mTunitAlphaInputs[stage].b = b;
        mRenderState.mTunitAlphaInputs[stage].c = c;
        mRenderState.mTunitAlphaInputs[stage].d = d;
        mPassState[0].mAlphaInputFlags |= 1 << stage;
        mPassState[0].mFlags |= GS_GFX_DIRTY_TEV;
        mPassState[1].mAlphaInputFlags |= 1 << stage;
        mPassState[1].mFlags |= GS_GFX_DIRTY_TEV;
    }
    void tunitColorOp(u8 stage, GSgfxTunitOp operation, GSgfxTunitBias bias, GSgfxTunitScale scale, bool clamp, GSgfxTunitReg output) {
        mRenderState.mTunitColorOp[stage].operation = operation;
        mRenderState.mTunitColorOp[stage].bias = bias;
        mRenderState.mTunitColorOp[stage].scale = scale;
        mRenderState.mTunitColorOp[stage].clamp = clamp;
        mRenderState.mTunitColorOp[stage].output = output;
        mPassState[0].mColorOpFlags |= 1 << stage;
        mPassState[0].mFlags |= GS_GFX_DIRTY_TEV;
        mPassState[1].mColorOpFlags |= 1 << stage;
        mPassState[1].mFlags |= GS_GFX_DIRTY_TEV;
    }
    void tunitAlphaOp(u8 stage, GSgfxTunitOp operation, GSgfxTunitBias bias, GSgfxTunitScale scale, bool clamp, GSgfxTunitReg output) {
        mRenderState.mTunitAlphaOp[stage].operation = operation;
        mRenderState.mTunitAlphaOp[stage].bias = bias;
        mRenderState.mTunitAlphaOp[stage].scale = scale;
        mRenderState.mTunitAlphaOp[stage].clamp = clamp;
        mRenderState.mTunitAlphaOp[stage].output = output;
        mPassState[0].mAlphaOpFlags |= 1 << stage;
        mPassState[0].mFlags |= GS_GFX_DIRTY_TEV;
        mPassState[1].mAlphaOpFlags |= 1 << stage;
        mPassState[1].mFlags |= GS_GFX_DIRTY_TEV;
    }
    void tunitKColorSel(u8 stage, GSgfxKColorSelection select) {
        mRenderState.mTunitKColorSel[stage] = select;
        mPassState[0].mKColorSelFlags |= 1 << stage;
        mPassState[0].mFlags |= GS_GFX_DIRTY_TEV_KONST;
        mPassState[1].mKColorSelFlags |= 1 << stage;
        mPassState[1].mFlags |= GS_GFX_DIRTY_TEV_KONST;
    }
    void tunitKAlphaSel(u8 stage, GSgfxKAlphaSelection select) {
        mRenderState.mTunitKAlphaSel[stage] = select;
        mPassState[0].mKAlphaSelFlags |= 1 << stage;
        mPassState[0].mFlags |= GS_GFX_DIRTY_TEV_KONST;
        mPassState[1].mKAlphaSelFlags |= 1 << stage;
        mPassState[1].mFlags |= GS_GFX_DIRTY_TEV_KONST;
    }
    void tunitKColor(u8 reg, GScolor color) {
        mRenderState.mTunitKColor[reg].rgba = color.rgba;
        mPassState[0].mKColorFlags |= 1 << reg;
        mPassState[0].mFlags |= GS_GFX_DIRTY_TEV_KONST;
        mPassState[1].mKColorFlags |= 1 << reg;
        mPassState[1].mFlags |= GS_GFX_DIRTY_TEV_KONST;
    }
    void cunitColor(u8 channel, GScolor ambient, GScolor material) {
        mRenderState.mAmbientColor[channel].rgba = ambient.rgba;
        mRenderState.mMaterialColor[channel].rgba = material.rgba;
        mPassState[0].mAmbientFlags |= 1 << channel;
        mPassState[0].mMaterialFlags |= 1 << channel;
        mPassState[0].mFlags |= GS_GFX_DIRTY_CHANNELS;
        mPassState[1].mAmbientFlags |= 1 << channel;
        mPassState[1].mMaterialFlags |= 1 << channel;
        mPassState[1].mFlags |= GS_GFX_DIRTY_CHANNELS;
    }
    void cunitLights(u8 count, GSgfxLight **lights) {
        mRenderState.mLightCount = count;
        for (u8 i = 0; i < 8; ++i) {
            if (i < count) mRenderState.mLights[i] = lights[i];
            else mRenderState.mLights[i] = 0;
        }
        mPassState[0].mLightFlags |= GSGFX_LIGHT_STATE_LIGHTS;
        mPassState[0].mFlags |= GS_GFX_DIRTY_CHANNELS;
        mPassState[1].mLightFlags |= GSGFX_LIGHT_STATE_LIGHTS;
        mPassState[1].mFlags |= GS_GFX_DIRTY_CHANNELS;
    }

    void tgenCount(u8 count) {
        mRenderState.mTexGenCount = count;
        mPassState[0].mGeometryFlags |= GSGFX_GEOMETRY_TEXGEN_COUNT;
        mPassState[0].mFlags |= GS_GFX_DIRTY_GEOMETRY;
        mPassState[1].mGeometryFlags |= GSGFX_GEOMETRY_TEXGEN_COUNT;
        mPassState[1].mFlags |= GS_GFX_DIRTY_GEOMETRY;
    }
    void channelCount(u8 count) {
        mRenderState.mCunitCount = count;
        mPassState[0].mLightFlags |= GSGFX_LIGHT_STATE_CHANNEL_COUNT;
        mPassState[0].mFlags |= GS_GFX_DIRTY_CHANNELS;
        mPassState[1].mLightFlags |= GSGFX_LIGHT_STATE_CHANNEL_COUNT;
        mPassState[1].mFlags |= GS_GFX_DIRTY_CHANNELS;
    }
    void indTexCount(u8 count) {
        mRenderState.mIndirectStageCount = count;
        mPassState[0].mIndirectStageFlags |= GS_GFX_INDIRECT_DIRTY_COUNT;
        mPassState[0].mFlags |= GS_GFX_DIRTY_INDIRECT;
        mPassState[1].mIndirectStageFlags |= GS_GFX_INDIRECT_DIRTY_COUNT;
        mPassState[1].mFlags |= GS_GFX_DIRTY_INDIRECT;
    }
    void destinationAlpha(bool on, u8 alpha) {
        mRenderState.mDestinationAlphaEnabled = on;
        mRenderState.mDestinationAlpha = alpha;
        mPassState[0].mGpuFlags |= GS_GFX_PIXEL_DIRTY_DESTINATION_ALPHA;
        mPassState[0].mFlags |= GS_GFX_DIRTY_PIXEL;
        mPassState[1].mGpuFlags |= GS_GFX_PIXEL_DIRTY_DESTINATION_ALPHA;
        mPassState[1].mFlags |= GS_GFX_DIRTY_PIXEL;
    }
    void dither(bool on) {
        mRenderState.mDitherEnabled = on;
        mPassState[0].mGpuFlags |= GS_GFX_PIXEL_DIRTY_DITHER;
        mPassState[0].mFlags |= GS_GFX_DIRTY_PIXEL;
        mPassState[1].mGpuFlags |= GS_GFX_PIXEL_DIRTY_DITHER;
        mPassState[1].mFlags |= GS_GFX_DIRTY_PIXEL;
    }
    void clipMode(GSgfxClipMode mode) {
        mRenderState.mClipMode = mode;
        mPassState[0].mRasterFlags |= GS_GFX_RASTER_DIRTY_CLIP;
        mPassState[0].mFlags |= GS_GFX_DIRTY_RASTER;
        mPassState[1].mRasterFlags |= GS_GFX_RASTER_DIRTY_CLIP;
        mPassState[1].mFlags |= GS_GFX_DIRTY_RASTER;
    }
    void coplanar(bool on) {
        mRenderState.mCoplanarEnabled = on;
        mPassState[0].mRasterFlags |= GS_GFX_RASTER_DIRTY_COPLANAR;
        mPassState[0].mFlags |= GS_GFX_DIRTY_RASTER;
        mPassState[1].mRasterFlags |= GS_GFX_RASTER_DIRTY_COPLANAR;
        mPassState[1].mFlags |= GS_GFX_DIRTY_RASTER;
    }
    inline void pixelMode(bool colorUpdate, bool alphaUpdate, bool depthUpdate);

    inline void zCompare(bool enable, GSgfxZCmpFunc function);

    inline void alphaCompare(bool enable, GSgfxACmpFunc compare0, u8 reference0,
                             GSgfxAlphaOp operation, GSgfxACmpFunc compare1, u8 reference1);

    void fog(bool on) {
        mRenderState.mFog = on;
        mPassState[0].mGpuFlags |= GS_GFX_PIXEL_DIRTY_FOG;
        mPassState[1].mGpuFlags |= GS_GFX_PIXEL_DIRTY_FOG;
        if (on) {
            mPassState[0].mGpuFlags |= GS_GFX_PIXEL_DIRTY_FOG_RANGE_UPLOAD;
            mPassState[1].mGpuFlags |= GS_GFX_PIXEL_DIRTY_FOG_RANGE_UPLOAD;
            if (mRenderState.mFogRangeAdj) {
                mPassState[0].mGpuFlags |= GS_GFX_PIXEL_DIRTY_FOG_RANGE_TABLE;
                mPassState[1].mGpuFlags |= GS_GFX_PIXEL_DIRTY_FOG_RANGE_TABLE;
            }
        }
        mPassState[0].mFlags |= GS_GFX_DIRTY_PIXEL;
        mPassState[1].mFlags |= GS_GFX_DIRTY_PIXEL;
    }
    void texSelect(u8 textureMap, GStexture *texture) {
        if (mPassState[0].mTextures[textureMap] != texture ||
            mPassState[1].mTextures[textureMap] != texture || texture->mStateDirty != 0) {
            mPassState[0].mTextures[textureMap] = texture;
            mPassState[0].mTextureState |= 1 << textureMap;
            mPassState[1].mTextures[textureMap] = texture;
            mPassState[1].mTextureState |= 1 << textureMap;
        }
    }
    void InvalidateState();
    void SetupFifo();
    void PrepareNextFrame();
    void BuildRenderList();
    void BuildRenderListPass(GSgfxLayerPass pass);
    void SendFifoToRenderer(_gsgfxLayerFifo *fifo);
    void Prerender();
    void PrerenderPass(GSgfxLayerPass pass);
    void MarkAndInvalidate();
    void CreateFifo(GSgfxLayerPass pass, u32 size);
    static GStexture *GetFBTexture(void);
    u16 tokenMark();
    void SetDistortionParams(f32 (*matrix)[3], signed char scaleExponent);
    void setRenderState(GSgfxVF *vf);
    void setRenderState(bool vertexColor, u8 textureCount, bool lighting);
    void setRenderStateAndSelect(GSgfxVF *vf);
    void ResetVertexFormat(GSgfxVF *vf);
    void primitiveType(GSgfxPrimType type);
    void vertex3f(f32 x, f32 y, f32 z);
    void color4u8(u8 red, u8 green, u8 blue, u8 alpha);
    void dlDraw(GSgfxDL *displayList);
    bool IsLayerVisible(void);
    void SetLayerVisibility(bool on);
    static GSgfxLayer *GetLayerList(void);
    void SetLayerType(GSgfxLayerType type);
    void SetWantClearFlags(bool color, bool alpha, bool depth);
    void SetPriority(GSgfxLayerOffset offset, GSgfxLayer *relative);
    void SetPassVisibility(bool pass0, bool pass1);
    void tunitFunc(u8 stage, GSgfxTunitFunc func);
    void tgenFunc(u8 texGen, GSgfxTgenFunc func, GSgfxTgenSrc src, GSmtx *textureMatrix,
                  bool normalize, GSmtx *postMatrix);
    void tunitIndTexMtx(GSgfxIndTexMtxID id, f32 (*matrix)[3], signed char scaleExponent);
    void indTexOrder(u8 stage, u8 coord, u8 map) {
        mRenderState.mIndirectOrder[stage].coord = (GXTexCoordID)coord;
        mRenderState.mIndirectOrder[stage].map = (GXTexMapID)map;
        mPassState[0].mIndirectOrderFlags |= 1 << stage;
        mPassState[0].mFlags |= GS_GFX_DIRTY_INDIRECT;
        mPassState[1].mIndirectOrderFlags |= 1 << stage;
        mPassState[1].mFlags |= GS_GFX_DIRTY_INDIRECT;
    }
    void indTexCoordScale(u8 stage, u16 scaleS, u16 scaleT) {
        mRenderState.mIndirectCoordScale[stage].scaleS = (GXIndTexScale)scaleS;
        mRenderState.mIndirectCoordScale[stage].scaleT = (GXIndTexScale)scaleT;
        mPassState[0].mIndirectScaleFlags |= 1 << stage;
        mPassState[0].mFlags |= GS_GFX_DIRTY_INDIRECT;
        mPassState[1].mIndirectScaleFlags |= 1 << stage;
        mPassState[1].mFlags |= GS_GFX_DIRTY_INDIRECT;
    }
    void dlDrawExt(u8 *dl, u32 size);

/* Layer registry entry and cached render state. */
    GSgfxLayer *mNext;
    u32 mRenderFlags;
    char mName[32];
    GSgfxLayerID mLayerID;
    GSgfxLayerType mLayerType;
    u8 mSavedHWState[3136];
    GSgfxRenderState mRenderState;
    GSgfxPassState mPassState[2];
    GSgfxDrawPass mDrawPasses[2]; // 0x1818
    GSgfxDrawPass *mDrawPass; // 0x1990
    GSgfxLayerPass mCurrentPass; // 0x1994
    GSgfxPrimType mPrimitiveType; // 0x1998: primitive op the surface emits.
    GSgfxVF *mVertexFormat; // 0x199C
    GSgfxMatrixStack *mMatrixStack; // 0x19A0
    GStexture *mTextureCopy; // texture used for the layer's framebuffer copy.
    GSgfxTextureCopyMode mTextureCopyMode;
    u8 mTextureCopyConfig[7]; // caller-supplied copy configuration.
    u8 mVisibleHolds; // 0x19B3: holders that keep the layer on screen.
    GScolor mSavedClearColor; // 0x19B4
    s8 mDistortionScale;

    static GStexture *fbTexPtr;
    static GStexture *distTexPtr;
    static u16 fbTexRefCount;
    static u16 distTexRefCount;
    f32 mDistortionMatrix[2][3];
    GSgfxLayerFifoSegment mFifoSegments[4];
};

struct GSgfxLight {
    GSgfxLight();
    u32 Load(u8 index);
    void MakeDiff(GSgfxColAu8 *color, GSvec *position, bool directional);
    void MakeSpec(GSgfxColAu8 *color, GSvec *direction, f32 shininess, GSvec *halfAngle);
    u16 mFlags;
    u8 _02[2];
    GSgfxLightType mType;
    GSgfxColAu8 mColor;
    GSvec mPosition;
    GSvec mDirection;
    union {
        struct {
            f32 halfAngleX, halfAngleY, halfAngleZ;
            f32 shininess;
        } specular;
        struct {
            f32 cutoff;
            GXSpotFn function;
            f32 referenceDistance;
            f32 referenceBrightness;
            GXDistAttnFn distanceFunction;
        } spot;
        struct {
            f32 a0, a1, a2;
            f32 k0, k1, k2;
        } attenuation;
    } mParameters;
    GXLightObj mLightObj;
    u8 mSlot;
    u8 _7D[3];

    void position(GSvec *pos) {
        switch (mType) {
        case GSGFX_LIGHT_DIFFUSE: mPosition = *pos; break;
        case GSGFX_LIGHT_SPOT: mPosition = *pos; break;
        case GSGFX_LIGHT_SPECULAR: return;
        }
        mFlags |= GSGFX_LIGHT_DIRTY_POSITION;
    }
    void direction(GSvec *dir) {
        switch (mType) {
        case GSGFX_LIGHT_SPECULAR:
        case GSGFX_LIGHT_SPOT:
            mDirection = *dir;
            mFlags |= GSGFX_LIGHT_DIRTY_DIRECTION;
            break;
        }
    }
};
extern "C" GSgfxLayer *GSgfxLayerGetLayerList(void);

// Indices into the graphics library's table of predefined vertex formats.
enum GSgfxVFPredef {
    GSGFX_VF_PREDEFINED_POSITION_COLOR = 0,
    GSGFX_VF_PREDEFINED_POSITION_S16_COLOR = 1,
    GSGFX_VF_PREDEFINED_XY_F32_COLOR = 2,
    GSGFX_VF_PREDEFINED_XY_S16_COLOR = 3,
    GSGFX_VF_PREDEFINED_POSITION_TEXCOORD = 4,
    GSGFX_VF_PREDEFINED_POSITION_COLOR_TEXCOORD = 5,
    GSGFX_VF_PREDEFINED_XY_F32_COLOR_TEXCOORD = 6,
    GSGFX_VF_PREDEFINED_XY_S16_COLOR_TEXCOORD = 7,
    GSGFX_VF_PREDEFINED_XY_S16_TEXCOORD_U8 = 8
};

extern "C" GSgfxVF *GSgfxVFGetPredef(GSgfxVFPredef format);
void GSprimSetup2DRender(GSgfxLayer *layer);
extern "C" GSgfxLayer *GSgfxLayerFindByID(GSgfxLayerID id);

// Which of the layer's two passes a render module is drawing for. The layer
// builds and prerenders pass 0 before pass 1 and keeps a display list and a
// render state per pass; blendMode() switches the current pass to 0 for an
// unblended surface and to 1 for a blended one. The particles belong to the
// second pass.


// One entry of the render module list GSgfxRenderModuleRegister builds. The
// engine calls the hooks once per frame; fastRender is used on the frames the
// engine skips the normal render path.
struct GSgfxRenderModule {
    void (*init)(void *param);                            // 0x00
    void (*preUpdate)(f32 delta);                         // 0x04
    void (*render)(GSgfxLayer *layer, GSgfxLayerPass pass); // 0x08
    void (*fastRender)(void);                             // 0x0C
    void (*postUpdate)(f32 delta);                        // 0x10
    void (*postFrame)(void);                              // 0x14
    u32 signature;                                        // 0x18
};

#define GSGFX_RENDER_MODULE_SIGNATURE 0xB29A48E1
void GSgfxRenderModuleRegister(u8 priority, GSgfxRenderModule *module, void *argument);
extern "C" {
void GSgfxRender(void);
void GSgfxDLPrimitiveType(u32 primitive);
GSgfxVF* GSgfxVFBuildTemp(s32 positionComponents, s32 positionType,
                         u8 hasNormal, s32 normalComponents,
                         u8 colorCount, s32 colorFormat,
                         u8 textureCount, s32 textureComponents,
                         s32 textureFormat);
}


extern "C" {
u8 GSgfxVideoGetVsyncRate(void);
void GSgfxVideoSetLockFrameRate(long frameRateLock);
}


extern "C" {
void GSgfxLayerSetActive(GSgfxLayerID layer);

}


extern "C" {
// Copy the back framebuffer into texture and call callback with the frame count
// and param until it returns zero.
s32 GSgfxBeginBackFBCapture(GStexture *texture, u8 (*callback)(GStexture *, u32, void *),
                            void *param);
s32 GSgfxEndBackFBCapture(GStexture *texture);

}


extern "C" f32 GSgfxVideoGetLastRenderTime(void);

// Result codes returned by the projection helpers below.
enum GSgfxProjectResult {
    GSGFX_PROJECT_RESULT_UNAVAILABLE = 0,
    GSGFX_PROJECT_RESULT_REJECTED = 1,
    GSGFX_PROJECT_RESULT_SUCCESS = 2,
    GSGFX_PROJECT_RESULT_MIXED = 3
};

extern "C" GSgfxProjectResult GSgfxProjectFastList(GSvec *src, GSvec *dst, u32 count);
extern "C" GSgfxProjectResult GSgfxProjectFast(GSvec *src, GSvec *dst);
extern "C" void GSgfxProjectSetupCameraParameters(GScamera *camera);
extern "C" void GSgfxProjectSetupParameters(void);
extern "C" f32 (*GSgfxMatrixGetPtr(GSgfxMatrixSelector matrix))[4];
extern u16 _tokenCurrent;
extern u16 _tokenFrameStart;
extern u16 _tokenFrameEnd;
extern u16 _tokenLastGPU;
extern u16 _tokenMaximum;

u16 GSgfxTokenMark_Sub(void);
extern "C" void GSgfx_GCReset(void);
extern "C" void GSgfx_GCFirstInit(void);
extern "C" void GSgfx_GCInitState(void);
extern "C" void GSgfxRelocToScratch(void);
extern "C" void GSgfx_GCWriteIndTexMtx(GXIndTexMtxID id, f32 (*matrix)[3], signed char scaleExponent);
extern "C" void GSgfx_GCInvalidateState(void);
extern "C" void GSgfx_GCFlushState(void);
extern "C" void GSgfx_GCWriteLoadTexObj(GXTexObj *texObj, GXTexMapID map);
extern "C" void GSgfx_GCWriteLoadTlut(GXTlutObj *tlutObj, u32 name);
extern "C" void GSgfx_GCWriteVtxDesc(const GXVtxDescList *list);
extern "C" void GSgfx_GCWriteVtxAttrFmt(GXVtxFmt format, const GXVtxAttrFmtList *list);
extern "C" void GSgfx_GCWriteArray(GXAttr attr, void *base, u8 stride);
extern "C" void GSgfx_GCWriteFog(GXFogType type, f32 start, f32 end, f32 near, f32 far);
extern "C" void GSgfx_GCWriteTexCoordGen(GXTexCoordID, GXTexGenType, GXTexGenSrc, u32, GXBool, u32);
extern "C" void GSgfx_GCWriteTevIndTile(GXTevStageID, GXIndTexStageID, u16, u16, u16, u16, GXIndTexFormat, GXIndTexMtxID, GXIndTexBiasSel, GXIndTexAlphaSel);
extern "C" void GSgfx_GCWriteTevIndBumpST(GXTevStageID, GXIndTexStageID, GXIndTexMtxID);

extern "C" void GSgfx_GCSetFogRangeAdj(GXBool enable, u16 center, GXFogAdjTable *table);
extern "C" void GSgfx_GCSetAlphaCompare(GXCompare c0, u8 r0, GXAlphaOp op, GXCompare c1, u8 r1);
extern "C" void GSgfx_GCSetBlendMode(GXBlendMode mode, GXBlendFactor src, GXBlendFactor dst, GXLogicOp logic);
extern "C" void GSgfx_GCSetTevSwapModeTable(GXTevSwapSel table, GXTevColorChan r, GXTevColorChan g, GXTevColorChan b, GXTevColorChan a);
extern "C" void GSgfx_GCSetTevKColor(GXTevKColorID id, GXColor color);
extern "C" void GSgfx_GCSetIndTexCoordScale(GXIndTexStageID stage, GXIndTexScale s, GXIndTexScale t);
extern "C" void GSgfx_GCSetIndTexOrder(GXIndTexStageID stage, GXTexCoordID coord, GXTexMapID map);
extern "C" void GSgfx_GCSetTevIndRepeat(GXTevStageID stage);
extern "C" void GSgfx_GCSetTevIndBumpXYZ(GXTevStageID stage, GXIndTexStageID ind, GXIndTexMtxID matrix);
extern "C" void GSgfx_GCSetTevIndWarp(GXTevStageID stage, u8 ind, GXBool signedOffset, GXBool replaceMode, GXIndTexMtxID matrix);
extern "C" void GSgfx_GCSetTevIndirect(GXTevStageID stage, GXIndTexStageID ind, GXIndTexFormat fmt, GXIndTexBiasSel bias, GXIndTexMtxID matrix, GXIndTexWrap s, GXIndTexWrap t, GXBool addPrev, GXBool utcLod, GXIndTexAlphaSel alpha);
extern "C" void GSgfx_GCSetTevDirect(GXTevStageID stage);
extern "C" void GSgfx_GCSetTevAlphaOp(GXTevStageID stage, GXTevOp op, GXTevBias bias, GXTevScale scale, GXBool clamp, GXTevRegID dest);
extern "C" void GSgfx_GCSetTevColorOp(GXTevStageID stage, GXTevOp op, GXTevBias bias, GXTevScale scale, GXBool clamp, GXTevRegID dest);
extern "C" void GSgfx_GCSetTevAlphaIn(GXTevStageID stage, GXTevAlphaArg a, GXTevAlphaArg b, GXTevAlphaArg c, GXTevAlphaArg d);
extern "C" void GSgfx_GCSetTevColorIn(GXTevStageID stage, GXTevColorArg a, GXTevColorArg b, GXTevColorArg c, GXTevColorArg d);
extern "C" void GSgfx_GCSetTevOrder(GXTevStageID stage, GXTexCoordID coord, GXTexMapID map, GXChannelID color);
extern "C" void GSgfx_GCSetMatColor(GXChannelID chan, GXColor color);
extern "C" void GSgfx_GCSetAmbColor(GXChannelID chan, GXColor color);
extern "C" void GSgfx_GCSetChanCtrl(GXChannelID chan, GXBool enable, GXColorSrc amb, GXColorSrc mat, s32 lights, GXDiffuseFn diffuse, GXAttnFn atten);
extern "C" void GSgfx_GCSetScissor(u16 left, u16 top, u16 width, u16 height, s32 offsetX, s32 offsetY);
extern "C" void GSgfx_GCSetProjection(GXProjectionType type, f32 *p);

// EFB-to-texture copy parameters used by the GameCube copy writer.
struct GSgfxCopyTexParams {
    s16 mLeft;
    s16 mTop;
    u16 mWidth;
    u16 mHeight;
    u16 mDestWidth;
    s32 mFormat;
    s32 mMode;
    u8 mMipmap;
    u8 mClear;
};
extern "C" void GSgfx_GCWriteCopyFilter(u8 aa, u8 *samplePattern, bool enable, u8 *vfilter);
extern "C" void GSgfx_GCWriteCopyTex(const GSgfxCopyTexParams *params, void *buffer);

struct GSgfxCopyDispParams {
    s16 mLeft;
    s16 mTop;
    u16 mWidth;
    u16 mHeight;
    u16 mDestWidth;
    u32 mClamp;
    u32 mCopyMode;
    u32 mGamma;
    f32 mYScale;
    u8 mClear;
    GXColor mClearColor;
    u32 mClearZ;
};
extern "C" u8 *GSgfx_GCWriteCopyFilterDirect(u8 *buffer, u8 aa, u8 *samplePattern,
                                             bool enable, u8 *vfilter);
extern "C" u8 *GSgfx_GCWriteCopyDispDirect(u8 *buffer, const GSgfxCopyDispParams *params,
                                           void *xfb, bool colorUpdate, bool alphaUpdate,
                                           bool depthUpdate);

void GSgfxTokenMarkFrame(void);
void GSgfxTokenSetDrawSyncCBFunc(void (*callback)(void (*)(u16)));
void GSgfxTokenAbortFrame(void);
void GSgfxTokenInit(void);
extern "C" void GSgfxTokenIfClearedReset(u16 *token);
extern "C" void GSgfxTokenWaitForClear(u16 token);
extern "C" void GSgfxTokenWaitForClearAndReset(u16 *token);
void GSgfxRenderAbortFrame(void);
void GSgfxRenderWaitForDrawComplete();
struct GSgfxRenderWaitData {
    u32 startVsync;
    u32 savedPerfColor;
};
extern "C" bool GSgfxRenderIsPaused(void);
extern "C" void GSgfxRenderPause(void);
extern "C" void GSgfxRenderUnpause(void);
void GSgfxRenderSetupFirstFrame(void);
void GSgfxRenderAddToFifoList(GSgfx_GCFifoObj *fifo, void *start, void *end,
                            u32 color, void (*callback)(void *), void *argument);
void GSgfxRenderWaitExit(GSgfxRenderWaitData *data);
void GSgfxRenderWaitTick(GSgfxRenderWaitData *data);
void GSgfxRenderWaitInit(GSgfxRenderWaitData *data);
void GSgfxRenderInit(void);
void GSgfxRenderModuleInit(void);
bool GSgfxRenderModuleIsRendering(void);
void GSgfxRenderModuleDoPreUpdate(f32 delta);
void GSgfxRenderModuleDoPostUpdate(f32 delta);
void GSgfxRenderModuleDoRender(GSgfxLayer *layer, GSgfxLayerPass pass);
void GSgfxRenderModuleDoRenderFast(void);
void GSgfxLayerPrepareNextFrame(void);
void GSgfxLayerUpdateActiveFifoStats(void);
GSgfxLayer *GSgfxLayerPrerender(void);
void GSgfxLayerRenderStats(GSgfxLayer *layer);
void GSgfxLayerInvalidateAll(void);
void GSgfxLayerBuildRenderList(void);
void GSgfxBackFBInit(void);
void GSgfxBackFBDoFrame(GSgfxLayer *layer);
void GSgfxResetUpdate(void);
void GSgfxSSUpdate(void);
void GSgfxSSGetViewportOffset(f32 *xOffset, f32 *yOffset);
void GSgfxCaptureRenderFrameNumber(GSgfxLayer *layer);
void GSgfxCaptureUpdate(void *xfb);
extern "C" bool GSgfxTokenCleared(u16 token);

typedef void (*GSgfxParseVertexCB)(unsigned long attributeFlags, void *attributeData, void *userContext);
typedef void (*GSgfxParseSurfaceCB)(GSgfxPrimType type, u16 count, unsigned long attributeMask, void *userContext);
struct GSgfxParseCallbackList {
    GSgfxParseSurfaceCB mBeginSurface;
    void (*mBeginVertex)(void *userContext);
    GSgfxParseVertexCB mVertex;
    void (*mEndVertex)(void *userContext);
    void (*mEndSurface)(void *userContext);
};
struct _HSD_VtxDescList;
enum GSgfxParseFlags {
    GS_GFX_PARSE_ATTRIBUTE_PNMTXIDX = 0x1,
    GS_GFX_PARSE_ATTRIBUTE_POSITION = 0x2,
    GS_GFX_PARSE_ATTRIBUTE_NORMAL = 0x4,
    GS_GFX_PARSE_ATTRIBUTE_NBT = 0x8,
    GS_GFX_PARSE_ATTRIBUTE_COLOR0 = 0x10,
    GS_GFX_PARSE_ATTRIBUTE_COLOR1 = 0x20,
    GS_GFX_PARSE_ATTRIBUTE_TEXMTXIDX = 0x40,
    GS_GFX_PARSE_ATTRIBUTE_TEX0 = 0x80,
    GS_GFX_PARSE_ATTRIBUTE_TEX1 = 0x100,
    GS_GFX_PARSE_ATTRIBUTE_TEX2 = 0x200,
    GS_GFX_PARSE_ATTRIBUTE_TEX3 = 0x400,
    GS_GFX_PARSE_ATTRIBUTE_TEX4 = 0x800,
    GS_GFX_PARSE_ATTRIBUTE_TEX5 = 0x1000,
    GS_GFX_PARSE_ATTRIBUTE_TEX6 = 0x2000,
    GS_GFX_PARSE_ATTRIBUTE_TEX7 = 0x4000,
    GS_GFX_PARSE_FORMAT_U8 = 0x10000,
    GS_GFX_PARSE_FORMAT_S8 = 0x20000,
    GS_GFX_PARSE_FORMAT_U16 = 0x40000,
    GS_GFX_PARSE_FORMAT_S16 = 0x80000,
    GS_GFX_PARSE_FORMAT_F32 = 0x100000,
    GS_GFX_PARSE_FORMAT_RGB565 = 0x200000,
    GS_GFX_PARSE_FORMAT_RGB8 = 0x400000,
    GS_GFX_PARSE_FORMAT_RGBX8 = 0x800000,
    GS_GFX_PARSE_FORMAT_RGBA4 = 0x1000000,
    GS_GFX_PARSE_FORMAT_RGBA6 = 0x2000000,
    GS_GFX_PARSE_FORMAT_RGBA8 = 0x4000000,
    GS_GFX_PARSE_COMPONENTS_1 = 0x10000000,
    GS_GFX_PARSE_COMPONENTS_2 = 0x20000000,
    GS_GFX_PARSE_COMPONENTS_3 = 0x40000000,
    GS_GFX_PARSE_COMPONENTS_4 = 0x80000000,
};

#define GS_GFX_POSITION_MATRIX_ROWS 3

enum GSgfxPerfbarRenderMode {
    GSGFX_PERFBAR_DISABLED,
    GSGFX_PERFBAR_TIMING,
    GSGFX_PERFBAR_SDK_PERF
};

extern "C" {
void GSgfxParseDisplayList(_HSD_VtxDescList *vtxAttr, void *dl, u32 size, GSgfxParseCallbackList *callbacks, void *ctx);
void GSgfxDLFree(GSgfxDL *list);
void GSgfxDLCreate(GSgfxDL *list, GSgfxPrimType primitive, GSgfxVF *vf, u16 vertexCount);
u32 GSgfxPerfbarCPUEntry(u32 id);
GSgfxPerfbarRenderMode GSgfxPerfbarGetRenderMode(void);
void GSgfxPerfbarSetRenderMode(GSgfxPerfbarRenderMode renderMode);
GSgfxLayer *GSgfxLayerFindByName(const char *name);
extern "C" GSgfxLayerID GSgfxLayerFindByName_C(const char *name);
u8 GSgfxVFGetTextureCount(GSgfxVF *vf);
u8 GSgfxVFGetColorCount(GSgfxVF *vf);
void GSgfxVFRemoveElement(GSgfxVF *vf, GXAttr attribute);
bool GSgfxVFHasElement(GSgfxVF *vf, GXAttr attribute);
BOOL GSgfxVFIsUsed(GSgfxVF *vf);
GSgfxVF *GSgfxVFCreate(GSgfxVF *vf);
void GSgfxVFFree(GSgfxVF *vf);
void GSgfxVFInit(GSgfxVF *vf);
void GSgfxVFSetElement(GSgfxVF *vf, s32 attribute, u32 componentCount, u32 componentFormat, u8 fractionalBits);
void GSgfxVFSetArray(GSgfxVF *vf, s32 attribute, u32 inputType, void *arrayBase, u32 byteStride, s32 arrayBytes);
}
void GSgfxShutdown(void);
void GSgfxHaltInit(void);
void GSgfxVFInit(void);
void GSgfxLayerInit(void);
void GSgfxResetInit(void);
void GSgfxGPUProcessBlock(GSgfx_GCFifoObj *fifo, void *start, void *end);
void GSgfxGPUInitFifoBase(GSgfx_GCFifoObj *fifo, void *base, u32 size);
void GSgfxGPUSetBreakpointCallback(void (*callback)(void));
void GSgfxGPUSetDrawDoneCallback(void (*callback)(void));
void GSgfxGPUEnterBufferedMode(GSgfx_GCFifoObj *fifo);
GSgfx_GCFifoObj *GSgfxGPUGetImmediateFifo(void);
void GSgfxGPUShutdown(void);
void GSgfxGPUInit(void);
bool GSgfxGPUIsIdle(void);
void GSgfxGPUSetFifoWritePtr(GSgfx_GCFifoObj *fifo, void *writePtr);

extern "C" s32 GSgfxGPUSetMode(s32 mode);
void GSgfxGPUSetDrawSyncCallback(void (*callback)(u16));
void GSgfxGPUGetBPTick(long *gpTick, long *bpTick);
void GSgfxPerfbarRender(GSgfxLayer *layer);
u32 GSgfxPerfbarGPUEntry(u32 color);
void GSgfxPerfbarGPUEnd(void);
void GSgfxPerfbarGPUStart(void);
void GSgfxPerfbarCPUEnd(void);
void GSgfxPerfbarCPUStart(void);
void GSgfxPerfbarInit(u8 frameCount);
#endif
