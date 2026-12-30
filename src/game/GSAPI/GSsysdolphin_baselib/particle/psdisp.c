#include <GSAPI/GSsysdolphin_baselib/particle/particle.h>
#include <GSAPI/GSsysdolphin_baselib/particle/psappsrt.h>
#include <dolphin/gx.h>
#include <hsd/assert.h>
#include <hsd/cobj.h>
#include <hsd/fog.h>
#include <hsd/lobj.h>
#include <hsd/mtx.h>
#include <hsd/state.h>
#include <hsd/tobj.h>
#include <libc/float.h>

#include <hsd/util.h>
#include <libc/memory.h>
#include <math.h>


void _psDispParticlesSub(u32 group, enum GSParticleDispMode mode, _psGenerator *generator, _GScamera *camera);
void psDispSubAPPSRTPoint(_psParticle *particle);
_psParticle *psDispSubPointTrail(_psParticle *particle);
void psDispSubAppSRT(_psParticle *particle, _psForm *form);
void psDispSub(_psParticle *particle, _psForm *form);
void psDispSubMakePolygon(_psParticle *p, u8 *formCursor,
                          f32 x, f32 y, f32 z, f32 vx, f32 vy, f32 vz,
                          f32 rightX, f32 rightY, f32 rightZ,
                          f32 downX, f32 downY, f32 downZ);

Mtx vmtx;
Mtx rvmtx;
f32 prj[GX_PROJECTION_SZ];
Mtx pvmtx;
Mtx rvmtxRot;

s32 prevPointSize;
s32 prevLineWidth;
f32 rx0;
f32 rx1;
f32 ry0;
f32 ry1;
f32 rz0;
f32 rz1;
s32 prevBlendMode;
s32 prevChanCtrl;
GXColor prevChanMat;
GXColor prevChanAmb;
GXColor prevColorPrim;
GXColor prevColorEnv;
GXColor prevColorMat;
GXPosNrmMtx currentMtx;
HSD_Fog *particleFog;

typedef enum PSProjectionIndex {
    PS_PROJECTION_TYPE,
    PS_PROJECTION_X_SCALE,
    PS_PROJECTION_X_OFFSET,
    PS_PROJECTION_Y_SCALE,
    PS_PROJECTION_Y_OFFSET,
    PS_PROJECTION_Z_SCALE,
    PS_PROJECTION_Z_OFFSET
} PSProjectionIndex;

typedef enum PSBillboardCorner {
    PS_BILLBOARD_BOTTOM_LEFT,
    PS_BILLBOARD_TOP_LEFT,
    PS_BILLBOARD_TOP_RIGHT,
    PS_BILLBOARD_BOTTOM_RIGHT,
    PS_BILLBOARD_CORNER_COUNT
} PSBillboardCorner;

u8 billboard_tex0_u8[][2] = {
    /* no flip */
    { 0, 1 }, /* PS_BILLBOARD_BOTTOM_LEFT */
    { 0, 0 }, /* PS_BILLBOARD_TOP_LEFT */
    { 1, 0 }, /* PS_BILLBOARD_TOP_RIGHT */
    { 1, 1 }, /* PS_BILLBOARD_BOTTOM_RIGHT */
    /* flip U */
    { 1, 1 }, /* PS_BILLBOARD_BOTTOM_LEFT */
    { 1, 0 }, /* PS_BILLBOARD_TOP_LEFT */
    { 0, 0 }, /* PS_BILLBOARD_TOP_RIGHT */
    { 0, 1 }, /* PS_BILLBOARD_BOTTOM_RIGHT */
    /* flip V */
    { 0, 0 }, /* PS_BILLBOARD_BOTTOM_LEFT */
    { 0, 1 }, /* PS_BILLBOARD_TOP_LEFT */
    { 1, 1 }, /* PS_BILLBOARD_TOP_RIGHT */
    { 1, 0 }, /* PS_BILLBOARD_BOTTOM_RIGHT */
    /* flip U and V */
    { 1, 0 }, /* PS_BILLBOARD_BOTTOM_LEFT */
    { 1, 1 }, /* PS_BILLBOARD_TOP_LEFT */
    { 0, 1 }, /* PS_BILLBOARD_TOP_RIGHT */
    { 0, 0 }, /* PS_BILLBOARD_BOTTOM_RIGHT */
};

u8 psDispFrameCounter = 123;

#define PS_C4_PALETTE_ENTRIES 16
#define PS_C8_PALETTE_ENTRIES 256
#define PS_ALPHA_COMPARE_MASK 7
#define PS_ALPHA_OP_MASK 3
#define PS_MAX_POINT_SIZE 255
#define PS_POINT_SIZE_SCALE 6
#define PS_POS_FRAC_BITS 6
#define PS_POS_GQR 6
typedef enum PSBillboardTexIndex {
    PS_BILLBOARD_TAIL_TEX_INDEX,
    PS_BILLBOARD_POINT_TEX_INDEX
} PSBillboardTexIndex;
#define PS_INVALID_RENDER_CACHE (-1)
#define PS_INVALIDATE_ALL_HSD_STATE_CACHES (~0U)

#define PS_BILLBOARD_UV_MASK (PS_FLAG_FORM_FLIP_U | PS_FLAG_FORM_FLIP_V)
#define PS_BILLBOARD_FLIP_SHIFT 18
#define PS_COLOR_FRAC_BITS 16
#define PS_COLOR_CHANNEL_BITS 8
#define PS_RGBA4_CHANNEL_BITS 4
#define PS_RGBA4_NIBBLE_MASK ((1 << PS_RGBA4_CHANNEL_BITS) - 1)
#define PS_RGBA4_HIGH_NIBBLE_MASK (PS_RGBA4_NIBBLE_MASK << PS_RGBA4_CHANNEL_BITS)
#define PS_RGBA4_LOW_NIBBLE_MASK PS_RGBA4_NIBBLE_MASK

static inline void psSetCurrentMatrix(GXPosNrmMtx matrix)
{
    if (currentMtx != matrix) {
        currentMtx = matrix;
        GXSetCurrentMtx(matrix);
    }
}

static inline s16 psQuantizePosition(register f32 value)
{
    s32 quantized;
    register s16 result;
    register s32 *address = &quantized;
    asm {
        psq_st value, 0(address), 1, PS_POS_GQR
        lha result, 0(address)
    }
    return result;
}

#define PS_POLYGON_POSITION(x, y, z) \
    GXPosition3s16(psQuantizePosition(x), psQuantizePosition(y), psQuantizePosition(z))

static inline void psBillboardUV(_psParticle *p, PSBillboardCorner corner)
{
    if (p->flags & PS_FLAG_TEV_TEXTURE) {
        GXTexCoord1x8(((p->flags & PS_BILLBOARD_UV_MASK) >> PS_BILLBOARD_FLIP_SHIFT) *
                      PS_BILLBOARD_CORNER_COUNT + corner);
    }
}

#define psInterpolateColor(target, color, fraction) \
    ((((target) << PS_COLOR_FRAC_BITS) + (fraction) * ((color) - (target))) >> PS_COLOR_FRAC_BITS)

static const f64 PS_BILLBOARD_ROTATION_EPSILON = 0.01;

#define billboardDot(row, x, y, z) \
    ((row)[0] * (x) + (row)[1] * (y) + (row)[2] * (z))

#define billboardProject(row, x, y, z) (billboardDot(row, x, y, z) + (row)[3])

static inline f32 billboardMotionAngle(const _psParticle *particle, f32 dx, f32 dy)
{
    f32 angle;
    if (fabsf(dy) < FLT_MIN) {
        if (dx >= 0.0f)
            angle = M_PI / 2.0f;
        else
            angle = -M_PI / 2.0f;
    } else {
        angle = atan2(dx, dy);
    }
    if (particle->flags & PS_FLAG_ALIGN_VELOCITY)
        angle += particle->mRotation;
    return angle;
}

static inline void scaleBillboard(const _psGenerator *generator, Vec *right, Vec *down)
{
    if (generator != NULL && (generator->mOptionFlags & PS_OPTION_PARTICLE_TEX_SCALING)) {
        right->x *= generator->mScale.x;
        down->x *= generator->mScale.x;
        right->y *= generator->mScale.y;
        down->y *= generator->mScale.y;
        right->z *= generator->mScale.z;
        down->z *= generator->mScale.z;
    }
}

static inline void psSubmitPolygonPosition(const f32 x, const f32 y, const f32 z)
{
    PS_POLYGON_POSITION(x, y, z);
}

static inline u16 psPackRGBA4444(const GXColor *color, s32 alpha)
{
    return ((color->r & PS_RGBA4_HIGH_NIBBLE_MASK) << (2 * PS_RGBA4_CHANNEL_BITS)) |
           ((color->g & PS_RGBA4_HIGH_NIBBLE_MASK) << PS_RGBA4_CHANNEL_BITS) |
           (color->b & PS_RGBA4_HIGH_NIBBLE_MASK) |
           ((alpha >> PS_RGBA4_CHANNEL_BITS) & PS_RGBA4_LOW_NIBBLE_MASK);
}

static inline f32 psSinF(f32 angle)
{
    return sin(angle);
}

static inline f32 psCosF(f32 angle)
{
    return cos(angle);
}

static inline void psTornadoTrailPosition(_psParticle *particle, f32 *x, f32 *y, f32 *z)
{
    const _psGenerator *gen = particle->mGenerator;
    f32 cosY, cosX, sinY, sinX;
    f32 radialY, radialX, spread, radius, phase, height;

    if (gen == NULL) {
        *x = particle->mPosition.x;
        *y = particle->mPosition.y;
        *z = particle->mPosition.z;
        return;
    }

    sinX = psSinF(particle->mGravity);
    sinY = psSinF(particle->mVelocityMultiplier);
    cosX = psCosF(particle->mGravity);
    cosY = psCosF(particle->mVelocityMultiplier);
    height = particle->mVelocity.z - gen->mEmission.axialSpeed;
    phase = particle->mVelocity.x - gen->mGravity;
    radius = gen->mEmissionRadius;

    if (radius < 0.0f) {
        radius = -radius;
    }
    spread = gen->mSpread;
    if (spread < 0.0f) {
        spread = -spread;
    }
    radius += height * (f32)tan(spread);
    radius *= particle->mVelocity.y;
    radialX = radius * (f32)cos(phase);
    radialY = radius * (f32)sin(phase);
    *x = gen->mPosition.x + (radialX * cosY + height * sinY);
    *y = gen->mPosition.y + (-radialX * sinX * sinY + radialY * cosX + height * sinX * cosY);
    *z = gen->mPosition.z + (-radialX * cosX * sinY - radialY * sinX + height * cosX * cosY);
}

static inline void psPolygonTransformedTailPosition(_psParticle *particle, f32 *x, f32 *y, f32 *z)
{
    Mtx matrix;
    Vec tail;
    f32 localX, localY, localZ;

    psTornadoTrailPosition(particle, &localX, &localY, &localZ);
    HSD_MtxSRT(matrix, &particle->appSRT->scale, &particle->appSRT->rotation,
               &particle->appSRT->translation, NULL);
    tail.x = localX;
    tail.y = localY;
    tail.z = localZ;
    PSMTXMultVec(matrix, &tail, &tail);
    *x = tail.x;
    *y = tail.y;
    *z = tail.z;
}

static inline void transformAppSRTPosition(_psParticle *particle,
                                           Mtx localMatrix, Vec *position)
{
    if (particle->appSRT->cameraRelative) {
        PSMTXMultVec(localMatrix, position, position);
        PSMTXMultVec(rvmtxRot, position, position);
        position->x += particle->appSRT->translation.x;
        position->y += particle->appSRT->translation.y;
        position->z += particle->appSRT->translation.z;
    } else {
        PSMTXMultVec(particle->appSRT->matrix, position, position);
    }
}

static inline void getTrailColor(const _psParticle *p, GXColor *color)
{
    switch (p->flags & (PS_FLAG_TEV_C2 | PS_FLAG_TEV_TEXTURE_BLEND)) {
    case 0:
    case PS_FLAG_TEV_C2:
        if (p->mColorDuration != 0) {
            s32 fraction = (p->mColorFrames << PS_COLOR_FRAC_BITS) / p->mColorDuration;
            color->r = psInterpolateColor(p->mTargetColor.r, p->mColor.r, fraction);
            color->g = psInterpolateColor(p->mTargetColor.g, p->mColor.g, fraction);
            color->b = psInterpolateColor(p->mTargetColor.b, p->mColor.b, fraction);
            color->a = psInterpolateColor(p->mTargetColor.a, p->mColor.a, fraction);
        } else {
            *color = p->mColor;
        }
        break;
    case PS_FLAG_TEV_TEXTURE_BLEND:
    case PS_FLAG_TEV_C2 | PS_FLAG_TEV_TEXTURE_BLEND:
        color->r = color->g = color->b = color->a = PS_COLOR_MAX;
        break;
    }
}

static inline void beginPointTrail(const _psParticle *p)
{
    if (p->flags & PS_FLAG_TEV_TEXTURE) {
        GXClearVtxDesc();
        GXInvalidateVtxCache();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
        GXBegin(GX_LINES, GX_VTXFMT2, 2);
    } else {
        GXClearVtxDesc();
        GXInvalidateVtxCache();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXBegin(GX_LINES, GX_VTXFMT3, 2);
    }
}

static inline void beginPoint(const _psParticle *p)
{
    if (p->flags & PS_FLAG_TEV_TEXTURE) {
        GXClearVtxDesc();
        GXInvalidateVtxCache();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
        GXBegin(GX_POINTS, GX_VTXFMT0, 1);
    } else {
        GXClearVtxDesc();
        GXInvalidateVtxCache();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXBegin(GX_POINTS, GX_VTXFMT1, 1);
    }
}

static inline u8 getPointWidth(f32 size)
{
    return size > (f64)PS_MAX_POINT_SIZE / PS_POINT_SIZE_SCALE ?
                PS_MAX_POINT_SIZE : PS_POINT_SIZE_SCALE * size;
}


void psDispBeginFrame(void)
{
    u8 frame = 1;

    if (psDispFrameCounter < 255) {
        frame = psDispFrameCounter + 1;
    }
    psDispFrameCounter = frame;
}

s32 psDispHasRenderData(u32 group)
{
    _psParticle *zHead;
    _psParticle *xluHead;
    int linkNo;

    for (linkNo = 0; linkNo < PS_NUM_LINK; linkNo++) {
        if (group & (1 << linkNo)) {
            particleSort(linkNo, &zHead, &xluHead);
            if (zHead != NULL || xluHead != NULL) {
                return 1;
            }
        }
    }
    return 0;
}

void setupChanReg(_psParticle *particle)
{
    GXColor mat;
    GXColor amb;

    if ((particle->flags & PS_FLAG_TEV_C2) == 0) {
        return;
    }

    if (particle->mChannelBlendDuration != 0) {
        amb.r = amb.g = amb.b = psInterpolateColor(particle->mTargetChannelBlend.intensity,
                                                   particle->mChannelBlend.intensity,
                                                   (particle->mChannelBlendFrames << PS_COLOR_FRAC_BITS) / particle->mChannelBlendDuration);
        amb.a = psInterpolateColor(particle->mTargetChannelBlend.alpha,
                                   particle->mChannelBlend.alpha,
                                   (particle->mChannelBlendFrames << PS_COLOR_FRAC_BITS) / particle->mChannelBlendDuration);
    } else {
        amb.r = amb.g = amb.b = particle->mChannelBlend.intensity;
        amb.a = particle->mChannelBlend.alpha;
    }

    if ((particle->flags & PS_FLAG_TEV_TEXTURE_BLEND) != 0) {
        mat.r = mat.g = mat.b = PS_COLOR_MAX;
    } else {
        if (particle->mColorDuration != 0) {
            mat.r = psInterpolateColor(particle->mTargetColor.r, particle->mColor.r, (particle->mColorFrames << PS_COLOR_FRAC_BITS) / particle->mColorDuration);
            mat.g = psInterpolateColor(particle->mTargetColor.g, particle->mColor.g, (particle->mColorFrames << PS_COLOR_FRAC_BITS) / particle->mColorDuration);
            mat.b = psInterpolateColor(particle->mTargetColor.b, particle->mColor.b, (particle->mColorFrames << PS_COLOR_FRAC_BITS) / particle->mColorDuration);
            mat.a = psInterpolateColor(particle->mTargetColor.a, particle->mColor.a, (particle->mColorFrames << PS_COLOR_FRAC_BITS) / particle->mColorDuration);
        } else {
            mat = particle->mColor;
        }
        amb.r = (amb.r * mat.r) >> PS_COLOR_CHANNEL_BITS;
        amb.g = (amb.g * mat.g) >> PS_COLOR_CHANNEL_BITS;
        amb.b = (amb.b * mat.b) >> PS_COLOR_CHANNEL_BITS;
    }

    if (mat.r != prevChanMat.r || mat.g != prevChanMat.g || mat.b != prevChanMat.b) {
        prevChanMat = mat;
        GXSetChanMatColor(GX_COLOR0, mat);
    }

    {
        _HSD_LObj *light = HSD_LObjGetActiveByID(GX_MAX_LIGHT);

        if (light != NULL) {
            HSD_MulColor(&amb, &light->color, &amb);
        } else {
            amb.r = amb.g = amb.b = 0;
        }
    }

    if (amb.r != prevChanAmb.r || amb.g != prevChanAmb.g || amb.b != prevChanAmb.b) {
        prevChanAmb = amb;
        GXSetChanAmbColor(GX_COLOR0, amb);
    }
}

void setupTevReg(_psParticle *particle)
{
    GXColor colorPrim;
    GXColor colorEnv;
    GXColor colorMat;

    if (particle->mColorDuration != 0) {
        colorPrim.r = psInterpolateColor(particle->mTargetColor.r, particle->mColor.r, (particle->mColorFrames << PS_COLOR_FRAC_BITS) / particle->mColorDuration);
        colorPrim.g = psInterpolateColor(particle->mTargetColor.g, particle->mColor.g, (particle->mColorFrames << PS_COLOR_FRAC_BITS) / particle->mColorDuration);
        colorPrim.b = psInterpolateColor(particle->mTargetColor.b, particle->mColor.b, (particle->mColorFrames << PS_COLOR_FRAC_BITS) / particle->mColorDuration);
        colorPrim.a = psInterpolateColor(particle->mTargetColor.a, particle->mColor.a, (particle->mColorFrames << PS_COLOR_FRAC_BITS) / particle->mColorDuration);
    } else {
        colorPrim = particle->mColor;
    }

    if (particle->mEnvColorDuration != 0) {
        colorEnv.r = psInterpolateColor(particle->mTargetEnvColor.r, particle->mEnvColor.r, (particle->mEnvColorFrames << PS_COLOR_FRAC_BITS) / particle->mEnvColorDuration);
        colorEnv.g = psInterpolateColor(particle->mTargetEnvColor.g, particle->mEnvColor.g, (particle->mEnvColorFrames << PS_COLOR_FRAC_BITS) / particle->mEnvColorDuration);
        colorEnv.b = psInterpolateColor(particle->mTargetEnvColor.b, particle->mEnvColor.b, (particle->mEnvColorFrames << PS_COLOR_FRAC_BITS) / particle->mEnvColorDuration);
        colorEnv.a = psInterpolateColor(particle->mTargetEnvColor.a, particle->mEnvColor.a, (particle->mEnvColorFrames << PS_COLOR_FRAC_BITS) / particle->mEnvColorDuration);
    } else {
        colorEnv = particle->mEnvColor;
    }

    if ((particle->flags & PS_FLAG_TEV_TEXTURE_BLEND) != 0 ||
        ((particle->flags & PS_FLAG_TEV_C2) == 0 && (particle->flags & PS_FLAG_TEV_RASTER_COLOR) == 0)) {
        if (prevColorPrim.r != colorPrim.r || prevColorPrim.g != colorPrim.g ||
            prevColorPrim.b != colorPrim.b || prevColorPrim.a != colorPrim.a) {
            prevColorPrim = colorPrim;
            GXSetTevColor(GX_TEVREG0, colorPrim);
        }

        if ((particle->flags & PS_FLAG_TEV_TEXTURE_BLEND) != 0) {
            if (prevColorEnv.r != colorEnv.r || prevColorEnv.g != colorEnv.g ||
                prevColorEnv.b != colorEnv.b || prevColorEnv.a != colorEnv.a) {
                prevColorEnv = colorEnv;
                GXSetTevColor(GX_TEVREG1, colorEnv);
            }
        } else {
            if (prevColorEnv.r != 0 || prevColorEnv.g != 0 || prevColorEnv.b != 0 || prevColorEnv.a != 0) {
                prevColorEnv.r = prevColorEnv.g = prevColorEnv.b = prevColorEnv.a = 0;
                GXSetTevColor(GX_TEVREG1, prevColorEnv);
            }
        }
    }

    if ((particle->flags & PS_FLAG_TEV_C2) == 0) {
        return;
    }

    if (particle->mTevBlendDuration != 0) {
        colorMat.r = colorMat.g = colorMat.b = psInterpolateColor(particle->mTargetTevBlend.intensity,
                                                                  particle->mTevBlend.intensity,
                                                                  (particle->mTevBlendFrames << PS_COLOR_FRAC_BITS) / particle->mTevBlendDuration);
        colorMat.a = psInterpolateColor(particle->mTargetTevBlend.alpha,
                                        particle->mTevBlend.alpha,
                                        (particle->mTevBlendFrames << PS_COLOR_FRAC_BITS) / particle->mTevBlendDuration);
    } else {
        colorMat.r = colorMat.g = colorMat.b = particle->mTevBlend.intensity;
        colorMat.a = particle->mTevBlend.alpha;
    }
    if ((particle->flags & PS_FLAG_TEV_TEXTURE_BLEND) != 0) {
        if (prevColorMat.r != colorMat.r || prevColorMat.g != colorMat.g ||
            prevColorMat.b != colorMat.b || prevColorMat.a != colorMat.a) {
            prevColorMat = colorMat;
            GXSetTevColor(GX_TEVREG2, colorMat);
        }
    } else {
        colorMat.a = (colorMat.a * colorPrim.a) >> PS_COLOR_CHANNEL_BITS;
        if (prevColorMat.r != colorMat.r || prevColorMat.g != colorMat.g ||
            prevColorMat.b != colorMat.b || prevColorMat.a != colorMat.a) {
            prevColorMat = colorMat;
            GXSetTevColor(GX_TEVREG2, colorMat);
        }
    }
}

void psDispSubAPPSRTPoint(_psParticle *p)
{
    Mtx local;
    Vec point;
    f32 previousX, previousY, previousZ;
    f32 x, y, z;
    f32 vx, vy, vz;
    u8 width;

    psSetCurrentMatrix(GX_PNMTX0);

    if (p->appSRT->cacheToken != psDispFrameCounter) {
        if (p->appSRT->matrixMode != PS_APP_SRT_MATRIX_FIXED) {
            HSD_MtxSRT(p->appSRT->matrix, &p->appSRT->scale, &p->appSRT->rotation,
                       &p->appSRT->translation, NULL);
        }
        if (p->appSRT->matrixMode == PS_APP_SRT_MATRIX_ONCE) {
            p->appSRT->matrixMode = PS_APP_SRT_MATRIX_FIXED;
        }
    }
    p->appSRT->cacheToken = psDispFrameCounter;

    PSMTXCopy(p->appSRT->matrix, local);
    local[0][3] -= p->appSRT->translation.x;
    local[1][3] -= p->appSRT->translation.y;
    local[2][3] -= p->appSRT->translation.z;

    point.x = p->mVelocity.x;
    point.y = p->mVelocity.y;
    point.z = p->mVelocity.z;
    PSMTXMultVec(local, &point, &point);
    if (p->appSRT->cameraRelative) {
        PSMTXMultVec(rvmtxRot, &point, &point);
    }
    vx = point.x;
    vy = point.y;
    vz = point.z;

    point.x = p->mPosition.x;
    point.y = p->mPosition.y;
    point.z = p->mPosition.z;
    transformAppSRTPosition(p, local, &point);
    x = point.x;
    y = point.y;
    z = point.z;

    if (p->flags & PS_FLAG_TORNADO_MOTION) {
        Mtx srt;
        Vec previous;

        psTornadoTrailPosition(p, &previousX, &previousY, &previousZ);
        HSD_MtxSRT(srt, &p->appSRT->scale, &p->appSRT->rotation, &p->appSRT->translation, NULL);
        previous.x = previousX;
        previous.y = previousY;
        previous.z = previousZ;
        PSMTXMultVec(srt, &previous, &previous);
        previousX = previous.x;
        previousY = previous.y;
        previousZ = previous.z;
    } else {
        previousX = x - vx;
        previousY = y - vy;
        previousZ = z - vz;
    }

    width = getPointWidth(p->mSize);
    if (p->flags & PS_FLAG_TEV_RASTER_COLOR) {
        GXColor color;
        if (prevLineWidth != (s32)width) {
            prevLineWidth = width;
            GXSetLineWidth(width, GX_TO_ONE);
        }
        getTrailColor(p, &color);
        beginPointTrail(p);
        PS_POLYGON_POSITION(previousX, previousY, previousZ);
        GXColor1u16(psPackRGBA4444(&color, color.a * p->mAlphaScale));
        if (p->flags & PS_FLAG_TEV_TEXTURE) {
            GXTexCoord1x8(PS_BILLBOARD_TAIL_TEX_INDEX);
        }
        PS_POLYGON_POSITION(x, y, z);
        GXColor1u16(psPackRGBA4444(&color, color.a));
        if (p->flags & PS_FLAG_TEV_TEXTURE) {
            GXTexCoord1x8(PS_BILLBOARD_POINT_TEX_INDEX);
        }
    } else {
        if (prevPointSize != (s32)width) {
            prevPointSize = width;
            GXSetPointSize(width, GX_TO_ONE);
        }
        beginPoint(p);
        PS_POLYGON_POSITION(x, y, z);
        if (p->flags & PS_FLAG_TEV_TEXTURE) {
            GXTexCoord1x8(PS_BILLBOARD_POINT_TEX_INDEX);
        }
    }
}

_psParticle *psDispSubPointTrail(_psParticle *p)
{
    f32 previousX, previousY, previousZ;
    u8 width;
    GXColor color;

    psSetCurrentMatrix(GX_PNMTX0);

    width = getPointWidth(p->mSize);
    if (prevLineWidth != (s32)width) {
        prevLineWidth = width;
        GXSetLineWidth(width, GX_TO_ONE);
    }

    if (p->flags & PS_FLAG_TORNADO_MOTION) {
        psTornadoTrailPosition(p, &previousX, &previousY, &previousZ);
    } else {
        previousX = p->mPosition.x - p->mVelocity.x;
        previousY = p->mPosition.y - p->mVelocity.y;
        previousZ = p->mPosition.z - p->mVelocity.z;
    }

    getTrailColor(p, &color);
    beginPointTrail(p);

    PS_POLYGON_POSITION(previousX, previousY, previousZ);
    GXColor1u16(psPackRGBA4444(&color, color.a * p->mAlphaScale));
    if (p->flags & PS_FLAG_TEV_TEXTURE) {
        GXTexCoord1x8(PS_BILLBOARD_TAIL_TEX_INDEX);
    }
    PS_POLYGON_POSITION(p->mPosition.x, p->mPosition.y, p->mPosition.z);
    GXColor1u16(psPackRGBA4444(&color, color.a));
    if (p->flags & PS_FLAG_TEV_TEXTURE) {
        GXTexCoord1x8(PS_BILLBOARD_POINT_TEX_INDEX);
    }
    return p;
}

void psDispSubAppSRT(_psParticle *particle, _psForm *form)
{
    Vec defaultScale = {1.0f, 1.0f, 1.0f};
    Vec defaultTranslation = {0.0f, 0.0f, 0.0f};
    Quaternion defaultRotation = {0.0f, 0.0f, 0.0f, 0.0f};
    Mtx localMatrix;
    Vec point;
    Vec right, down;
    f32 x, y, z;
    f32 vx, vy, vz;
    f32 angle;
    f32 screenDX, screenDY;
    _psGenerator *generator;

    if (particle->appSRT->cacheToken != psDispFrameCounter) {
        if (particle->appSRT->matrixMode != PS_APP_SRT_MATRIX_FIXED) {
            _psAppSRT *srt = particle->appSRT;
            HSD_MtxSRT(srt->matrix, &srt->scale, &srt->rotation, &srt->translation, NULL);
        }
        if (particle->appSRT->matrixMode == PS_APP_SRT_MATRIX_ONCE)
            particle->appSRT->matrixMode = PS_APP_SRT_MATRIX_FIXED;
    }
    particle->appSRT->cacheToken = psDispFrameCounter;
    PSMTXCopy(particle->appSRT->matrix, localMatrix);
    localMatrix[0][3] -= particle->appSRT->translation.x;
    localMatrix[1][3] -= particle->appSRT->translation.y;
    localMatrix[2][3] -= particle->appSRT->translation.z;

    point.x = particle->mVelocity.x;
    point.y = particle->mVelocity.y;
    point.z = particle->mVelocity.z;
    PSMTXMultVec(localMatrix, &point, &point);
    if (particle->appSRT->cameraRelative && !(particle->flags & PS_FLAG_TORNADO_MOTION))
        PSMTXMultVec(rvmtxRot, &point, &point);
    vx = point.x;
    vy = point.y;
    vz = point.z;

    point.x = particle->mPosition.x;
    point.y = particle->mPosition.y;
    point.z = particle->mPosition.z;
    transformAppSRTPosition(particle, localMatrix, &point);
    x = point.x;
    y = point.y;
    z = point.z;

    if (form != NULL) {
        Mtx basis;
        PSMTXScale(basis, particle->appSRT->scale.x, particle->appSRT->scale.y, 1.0f);
        PSMTXConcat(rvmtx, basis, basis);
        right.x = basis[0][0] * particle->mSize;
        down.x = -basis[0][1] * particle->mSize;
        right.y = basis[1][0] * particle->mSize;
        down.y = -basis[1][1] * particle->mSize;
        right.z = basis[2][0] * particle->mSize;
        down.z = -basis[2][1] * particle->mSize;
    } else {
        Vec corner, opposite;
        corner.x = particle->appSRT->scale.x + vmtx[0][3];
        corner.y = particle->appSRT->scale.y + vmtx[1][3];
        corner.z = vmtx[2][3];
        opposite.x = particle->appSRT->scale.x + vmtx[0][3];
        opposite.y = -particle->appSRT->scale.y + vmtx[1][3];
        opposite.z = vmtx[2][3];
        PSMTXMultVec(rvmtx, &corner, &corner);
        right.x = corner.x * particle->mSize;
        right.y = corner.y * particle->mSize;
        right.z = corner.z * particle->mSize;
        PSMTXMultVec(rvmtx, &opposite, &opposite);
        down.x = opposite.x * particle->mSize;
        down.y = opposite.y * particle->mSize;
        down.z = opposite.z * particle->mSize;
    }
    generator = particle->mGenerator;
    scaleBillboard(generator, &right, &down);

    if ((particle->flags & PS_FLAG_TEV_RASTER_COLOR) ||
        (particle->flags & PS_FLAG_ALIGN_VELOCITY)) {
        if (GX_PERSPECTIVE == prj[PS_PROJECTION_TYPE]) {
            f32 prevX, prevY, prevZ;
            f32 depth;
            f32 previousScale, currentScale;
            if (particle->flags & PS_FLAG_TORNADO_MOTION) {
                psTornadoTrailPosition(particle, &prevX, &prevY, &prevZ);
                point.x = prevX;
                point.y = prevY;
                point.z = prevZ;
                transformAppSRTPosition(particle, localMatrix, &point);
                prevX = point.x;
                prevY = point.y;
                prevZ = point.z;
            } else {
                prevX = x - vx;
                prevY = y - vy;
                prevZ = z - vz;
            }
            depth = vmtx[2][3] + billboardDot(vmtx[2], x, y, z);
            if (depth == 0.0f)
                goto useParticleRotation;
            currentScale = -1.0f / depth;
            depth = vmtx[2][3] + billboardDot(vmtx[2], prevX, prevY, prevZ);
            if (depth == 0.0f)
                goto useParticleRotation;
            previousScale = -1.0f / depth;
            screenDX = currentScale * billboardProject(pvmtx[0], x, y, z) -
                       previousScale * billboardProject(pvmtx[0], prevX, prevY, prevZ);
            screenDY = currentScale * billboardProject(pvmtx[1], x, y, z) -
                       previousScale * billboardProject(pvmtx[1], prevX, prevY, prevZ);
        } else if (particle->flags & PS_FLAG_TORNADO_MOTION) {
            f32 dx, dy, dz;
            f32 previousX, previousY, previousZ;
            psTornadoTrailPosition(particle, &previousX, &previousY, &previousZ);
            point.x = previousX;
            point.y = previousY;
            point.z = previousZ;
            transformAppSRTPosition(particle, localMatrix, &point);
            dx = x - point.x;
            dy = y - point.y;
            dz = z - point.z;
            screenDX = billboardDot(pvmtx[0], dx, dy, dz);
            screenDY = billboardDot(pvmtx[1], dx, dy, dz);
        } else {
            screenDX = billboardDot(pvmtx[0], vx, vy, vz);
            screenDY = billboardDot(pvmtx[1], vx, vy, vz);
        }
        angle = billboardMotionAngle(particle, screenDX, screenDY);
    } else {
    useParticleRotation:
        angle = particle->mRotation;
    }

    if (fabs(angle) > PS_BILLBOARD_ROTATION_EPSILON) {
        Vec axis;
        Mtx rotation;
        f32 rightX, rightY, rightZ;
        f32 downX, downY, downZ;

        axis.x = right.y * down.z - right.z * down.y;
        axis.y = right.z * down.x - right.x * down.z;
        axis.z = right.x * down.y - right.y * down.x;
        rightX = right.x;
        rightY = right.y;
        rightZ = right.z;
        downX = down.x;
        downY = down.y;
        downZ = down.z;
        PSMTXRotAxisRad(rotation, &axis, angle);

        right.x = billboardDot(rotation[0], rightX, rightY, rightZ);
        right.y = billboardDot(rotation[1], rightX, rightY, rightZ);
        right.z = billboardDot(rotation[2], rightX, rightY, rightZ);
        down.x = billboardDot(rotation[0], downX, downY, downZ);
        down.y = billboardDot(rotation[1], downX, downY, downZ);
        down.z = billboardDot(rotation[2], downX, downY, downZ);
    }
    psDispSubMakePolygon(particle, (u8 *)form, x, y, z, vx, vy, vz,
                         right.x, right.y, right.z, down.x, down.y, down.z);
}

void psDispSubMakePolygon(_psParticle *p, u8 *formCursor,
                          f32 x, f32 y, f32 z, f32 vx, f32 vy, f32 vz,
                          f32 rightX, f32 rightY, f32 rightZ, f32 downX, f32 downY, f32 downZ)
{
    psSetCurrentMatrix(GX_PNMTX0);

    if (p->flags & PS_FLAG_TEV_RASTER_COLOR) {
        f32 tailX, tailY, tailZ;
        GXColor color;

        if (p->flags & PS_FLAG_TORNADO_MOTION) {
            if (p->appSRT != NULL) {
                psPolygonTransformedTailPosition(p, &tailX, &tailY, &tailZ);
            } else {
                psTornadoTrailPosition(p, &tailX, &tailY, &tailZ);
            }
        } else {
            tailX = x - vx;
            tailY = y - vy;
            tailZ = z - vz;
        }

        switch (p->flags & (PS_FLAG_TEV_C2 | PS_FLAG_TEV_TEXTURE_BLEND)) {
        case 0:
        case PS_FLAG_TEV_C2:
            if (p->mColorDuration != 0) {
                s32 fraction = (p->mColorFrames << PS_COLOR_FRAC_BITS) / p->mColorDuration;
                s32 targetB = p->mTargetColor.b;
                s32 currentB = p->mColor.b;
                s32 targetA = p->mTargetColor.a;
                s32 currentA = p->mColor.a;
                color.r = psInterpolateColor(p->mTargetColor.r, p->mColor.r, fraction);
                color.g = psInterpolateColor(p->mTargetColor.g, p->mColor.g, fraction);
                color.b = psInterpolateColor(targetB, currentB, fraction);
                color.a = psInterpolateColor(targetA, currentA, fraction);
            } else {
                color = p->mColor;
            }
            break;
        case PS_FLAG_TEV_TEXTURE_BLEND:
        case PS_FLAG_TEV_C2 | PS_FLAG_TEV_TEXTURE_BLEND:
            color.r = color.g = color.b = color.a = PS_COLOR_MAX;
            break;
        }

        if (formCursor == NULL) {
            if (p->flags & PS_FLAG_TEV_TEXTURE) {
                GXClearVtxDesc();
                GXInvalidateVtxCache();
                GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
                GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
                GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
                GXBegin(GX_QUADS, GX_VTXFMT2, PS_BILLBOARD_CORNER_COUNT);
            } else {
                GXClearVtxDesc();
                GXInvalidateVtxCache();
                GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
                GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
                GXBegin(GX_QUADS, GX_VTXFMT3, PS_BILLBOARD_CORNER_COUNT);
            }

            psSubmitPolygonPosition(tailX - rightX, tailY - rightY, tailZ - rightZ);
            GXColor1u16(psPackRGBA4444(&color, color.a * p->mAlphaScale));
            psBillboardUV(p, PS_BILLBOARD_BOTTOM_LEFT);
            psSubmitPolygonPosition(x - downX, y - downY, z - downZ);
            GXColor1u16(psPackRGBA4444(&color, color.a));
            psBillboardUV(p, PS_BILLBOARD_TOP_LEFT);
            psSubmitPolygonPosition(x + rightX, y + rightY, z + rightZ);
            GXColor1u16(psPackRGBA4444(&color, color.a));
            psBillboardUV(p, PS_BILLBOARD_TOP_RIGHT);
            psSubmitPolygonPosition(tailX + downX, tailY + downY, tailZ + downZ);
            GXColor1u16(psPackRGBA4444(&color, color.a * p->mAlphaScale));
            psBillboardUV(p, PS_BILLBOARD_BOTTOM_RIGHT);
        } else {
            f32 fade = PS_COLOR_MAX * (1.0f - p->mAlphaScale);
            f32 basisLength = sqrtf(downX * downX + downY * downY + downZ * downZ);
            f32 dy, dx, dz;
            f32 lengthScale;
            const _psForm *form;
            u32 remaining;

            if (fabsf(basisLength) < FLT_MIN) {
                return;
            }
            dx = x - tailX;
            dy = y - tailY;
            dz = z - tailZ;
            dx *= dx;
            dy *= dy;
            dz *= dz;
            lengthScale = sqrtf(dx + dy + dz) / basisLength;
            if (lengthScale < 1.0f) {
                lengthScale = 1.0f;
            }
            downX *= lengthScale;
            downY *= lengthScale;
            downZ *= lengthScale;

            form = (const _psForm *)formCursor;
            remaining = form->numPrimitives;
            formCursor += sizeof(*form);
            for (; remaining != 0; --remaining) {
                const _psFormPrimitive *primitive = (const _psFormPrimitive *)formCursor;
                GXPrimitive kind = primitive->primitive;
                int vertices = primitive->numVertices;
                int i;

                formCursor += sizeof(*primitive);

                if (p->flags & PS_FLAG_TEV_TEXTURE) {
                    GXClearVtxDesc();
                    GXInvalidateVtxCache();
                    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
                    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
                    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
                    GXBegin(kind, GX_VTXFMT5, vertices);
                } else {
                    GXClearVtxDesc();
                    GXInvalidateVtxCache();
                    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
                    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
                    GXBegin(kind, GX_VTXFMT3, vertices);
                }

                for (i = 0; i < vertices; ++i) {
                    const _psFormUV *uv = (const _psFormUV *)formCursor;
                    f32 u = uv->u;
                    f32 v;
                    f32 du = 2.0f * (u - 0.5f);
                    f32 dv;
                    s32 alpha;
                    if (p->flags & PS_FLAG_FORM_FLIP_U) {
                        u = 1.0f - u;
                    }
                    v = uv->v;
                    formCursor += sizeof(*uv);
                    alpha = PS_COLOR_MAX - v * fade;
                    if (alpha < 0) {
                        alpha = 0;
                    }
                    if (alpha > PS_COLOR_MAX) {
                        alpha = PS_COLOR_MAX;
                    }
                    dv = 2.0f * (v - 0.5f);
                    if (p->flags & PS_FLAG_FORM_FLIP_V) {
                        v = 1.0f - v;
                    }
                    psSubmitPolygonPosition((x + rightX * du) + downX * dv,
                                      (y + rightY * du) + downY * dv,
                                      (z + rightZ * du) + downZ * dv);
                    GXColor1u16(psPackRGBA4444(&color, alpha));
                    if (p->flags & PS_FLAG_TEV_TEXTURE) {
                        GXTexCoord2f32(u, v);
                    }
                }
            }
        }
    } else if (formCursor == NULL) {
        if (p->flags & PS_FLAG_TEV_TEXTURE) {
            GXClearVtxDesc();
            GXInvalidateVtxCache();
            GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
            GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
            GXBegin(GX_QUADS, GX_VTXFMT0, PS_BILLBOARD_CORNER_COUNT);
        } else {
            GXClearVtxDesc();
            GXInvalidateVtxCache();
            GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
            GXBegin(GX_QUADS, GX_VTXFMT1, PS_BILLBOARD_CORNER_COUNT);
        }

        psSubmitPolygonPosition(x - rightX, y - rightY, z - rightZ);
        psBillboardUV(p, PS_BILLBOARD_BOTTOM_LEFT);
        psSubmitPolygonPosition(x - downX, y - downY, z - downZ);
        psBillboardUV(p, PS_BILLBOARD_TOP_LEFT);
        psSubmitPolygonPosition(x + rightX, y + rightY, z + rightZ);
        psBillboardUV(p, PS_BILLBOARD_TOP_RIGHT);
        psSubmitPolygonPosition(x + downX, y + downY, z + downZ);
        psBillboardUV(p, PS_BILLBOARD_BOTTOM_RIGHT);
    } else {
        u32 remaining;
        GXPrimitive kind;
        int vertices;
        const _psForm *form;

        form = (const _psForm *)formCursor;
        remaining = form->numPrimitives;
        formCursor += sizeof(*form);
        for (; remaining != 0; --remaining) {
            const _psFormPrimitive *primitive = (const _psFormPrimitive *)formCursor;
            int i;

            kind = primitive->primitive;
            vertices = primitive->numVertices;

            formCursor += sizeof(*primitive);

            if (p->flags & PS_FLAG_TEV_TEXTURE) {
                GXClearVtxDesc();
                GXInvalidateVtxCache();
                GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
                GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
                GXBegin(kind, GX_VTXFMT4, vertices);
            } else {
                GXClearVtxDesc();
                GXInvalidateVtxCache();
                GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
                GXBegin(kind, GX_VTXFMT1, vertices);
            }

            for (i = 0; i < vertices; ++i) {
                const _psFormUV *uv = (const _psFormUV *)formCursor;
                f32 u = uv->u;
                f32 v;
                f32 du = 2.0f * (u - 0.5f);
                f32 dv;
                if (p->flags & PS_FLAG_FORM_FLIP_U) {
                    u = 1.0f - u;
                }
                v = uv->v;
                formCursor += sizeof(*uv);
                dv = 2.0f * (v - 0.5f);
                if (p->flags & PS_FLAG_FORM_FLIP_V) {
                    v = 1.0f - v;
                }
                psSubmitPolygonPosition((x + rightX * du) + downX * dv,
                                  (y + rightY * du) + downY * dv,
                                  (z + rightZ * du) + downZ * dv);
                if (p->flags & PS_FLAG_TEV_TEXTURE) {
                    GXTexCoord2f32(u, v);
                }
            }
        }
    }
}

void psDispSub(_psParticle *particle, _psForm *form)
{
    Vec defaultScale = {1.0f, 1.0f, 1.0f};
    Vec defaultTranslation = {0.0f, 0.0f, 0.0f};
    Quaternion defaultRotation = {0.0f, 0.0f, 0.0f, 0.0f};
    f32 x = particle->mPosition.x;
    f32 y = particle->mPosition.y;
    f32 z = particle->mPosition.z;
    Vec right, down;
    f32 angle;
    _psGenerator *generator;

    if (form != NULL) {
        right.x = rvmtx[0][0] * particle->mSize;
        down.x = -rvmtx[0][1] * particle->mSize;
        right.y = rvmtx[1][0] * particle->mSize;
        down.y = -rvmtx[1][1] * particle->mSize;
        right.z = rvmtx[2][0] * particle->mSize;
        down.z = -rvmtx[2][1] * particle->mSize;
    } else {
        right.x = rx0 * particle->mSize;
        down.x = rx1 * particle->mSize;
        right.y = ry0 * particle->mSize;
        down.y = ry1 * particle->mSize;
        right.z = rz0 * particle->mSize;
        down.z = rz1 * particle->mSize;
    }
    generator = particle->mGenerator;
    scaleBillboard(generator, &right, &down);

    if ((particle->flags & PS_FLAG_TEV_RASTER_COLOR) ||
        (particle->flags & PS_FLAG_ALIGN_VELOCITY)) {
        f32 screenDX, screenDY;

        if (GX_PERSPECTIVE == prj[PS_PROJECTION_TYPE]) {
            f32 prevX, prevY, prevZ;
            f32 prevDepth, prevInvW;
            f32 depth, invW;

            if (particle->flags & PS_FLAG_TORNADO_MOTION) {
                if (generator == NULL) {
                    prevX = particle->mPosition.x;
                    prevY = particle->mPosition.y;
                    prevZ = particle->mPosition.z;
                } else {
                    f32 sinX, sinY, cosX, cosY;
                    f32 height, phase, radius, spread;
                    f32 radialX, radialY, negativeRadialX;

                    sinX = sin(particle->mGravity);
                    sinY = sin(particle->mVelocityMultiplier);
                    cosX = cos(particle->mGravity);
                    cosY = cos(particle->mVelocityMultiplier);
                    height = particle->mVelocity.z - generator->mEmission.axialSpeed;
                    phase = particle->mVelocity.x - generator->mGravity;
                    radius = generator->mEmissionRadius;

                    if (radius < 0.0f) {
                        radius = -radius;
                    }
                    spread = generator->mSpread;
                    if (spread < 0.0f) {
                        spread = -spread;
                    }
                    radius += height * (f32)tan(spread);
                    radius *= particle->mVelocity.y;
                    radialX = radius * (f32)cos(phase);
                    radialY = radius * (f32)sin(phase);
                    negativeRadialX = -radialX;
                    prevX = generator->mPosition.x + (radialX * cosY + height * sinY);
                    prevY = generator->mPosition.y +
                                (cosY * (height * sinX) + (sinY * (negativeRadialX * sinX) + radialY * cosX));
                    prevZ = generator->mPosition.z +
                                (cosY * (height * cosX) + (sinY * (negativeRadialX * cosX) - radialY * sinX));
                }
            } else {
                prevX = particle->mPosition.x - particle->mVelocity.x;
                prevY = particle->mPosition.y - particle->mVelocity.y;
                prevZ = particle->mPosition.z - particle->mVelocity.z;
            }
            depth = vmtx[2][3] + billboardDot(vmtx[2], particle->mPosition.x,
                                             particle->mPosition.y, particle->mPosition.z);
            if (depth == 0.0f)
                goto useParticleRotation;
            invW = -1.0f / depth;

            prevDepth = vmtx[2][3] + billboardDot(vmtx[2], prevX, prevY, prevZ);
            if (prevDepth == 0.0f)
                goto useParticleRotation;
            prevInvW = -1.0f / prevDepth;

            screenDX = invW * billboardProject(pvmtx[0], particle->mPosition.x,
                                               particle->mPosition.y, particle->mPosition.z) -
                       prevInvW * billboardProject(pvmtx[0], prevX, prevY, prevZ);
            screenDY = invW * billboardProject(pvmtx[1], particle->mPosition.x,
                                               particle->mPosition.y, particle->mPosition.z) -
                       prevInvW * billboardProject(pvmtx[1], prevX, prevY, prevZ);
        } else if (particle->flags & PS_FLAG_TORNADO_MOTION) {
            f32 previousX, previousY, previousZ;
            f32 dx, dy, dz;
            if (generator == NULL) {
                previousX = particle->mPosition.x;
                previousY = particle->mPosition.y;
                previousZ = particle->mPosition.z;
            } else {
                f32 height, phase, radius;
                f32 sinX, sinY, cosX, cosY;
                f32 spread, radialX, radialY, negativeRadialX;

                sinX = sin(particle->mGravity);
                sinY = sin(particle->mVelocityMultiplier);
                cosX = cos(particle->mGravity);
                cosY = cos(particle->mVelocityMultiplier);
                height = particle->mVelocity.z - generator->mEmission.axialSpeed;
                phase = particle->mVelocity.x - generator->mGravity;
                radius = generator->mEmissionRadius;

                if (radius < 0.0f) {
                    radius = -radius;
                }
                spread = generator->mSpread;
                if (spread < 0.0f) {
                    spread = -spread;
                }
                radius += height * (f32)tan(spread);
                radius *= particle->mVelocity.y;
                radialX = radius * (f32)cos(phase);
                radialY = radius * (f32)sin(phase);
                negativeRadialX = -radialX;
                previousX = generator->mPosition.x + (radialX * cosY + height * sinY);
                previousY = generator->mPosition.y + (cosY * (height * sinX) + (sinY * (negativeRadialX * sinX) + radialY * cosX));
                previousZ = generator->mPosition.z + (cosY * (height * cosX) + (sinY * (negativeRadialX * cosX) - radialY * sinX));
            }
            dx = particle->mPosition.x - previousX;
            dy = particle->mPosition.y - previousY;
            dz = particle->mPosition.z - previousZ;
            screenDX = billboardDot(pvmtx[0], dx, dy, dz);
            screenDY = billboardDot(pvmtx[1], dx, dy, dz);
        } else {
            screenDX = billboardDot(pvmtx[0], particle->mVelocity.x,
                                    particle->mVelocity.y, particle->mVelocity.z);
            screenDY = billboardDot(pvmtx[1], particle->mVelocity.x,
                                    particle->mVelocity.y, particle->mVelocity.z);
        }
        if (fabsf(screenDY) < FLT_MIN) {
            if (screenDX >= 0.0f)
                angle = M_PI / 2.0f;
            else
                angle = -M_PI / 2.0f;
        } else {
            f32 motionAngle = atan2(screenDX, screenDY);
            angle = motionAngle;
        }
        if (particle->flags & PS_FLAG_ALIGN_VELOCITY)
            angle += particle->mRotation;
    } else {
    useParticleRotation:
        angle = particle->mRotation;
    }

    if (fabs(angle) > PS_BILLBOARD_ROTATION_EPSILON) {
        Vec axis;
        Mtx rotation;
        f32 rightX, rightY, rightZ;
        f32 downX, downY, downZ;

        axis.x = right.y * down.z - right.z * down.y;
        axis.y = right.z * down.x - right.x * down.z;
        axis.z = right.x * down.y - right.y * down.x;
        rightX = right.x;
        rightY = right.y;
        rightZ = right.z;
        downX = down.x;
        downY = down.y;
        downZ = down.z;
        PSMTXRotAxisRad(rotation, &axis, angle);

        right.x = billboardDot(rotation[0], rightX, rightY, rightZ);
        right.y = billboardDot(rotation[1], rightX, rightY, rightZ);
        right.z = billboardDot(rotation[2], rightX, rightY, rightZ);
        down.x = billboardDot(rotation[0], downX, downY, downZ);
        down.y = billboardDot(rotation[1], downX, downY, downZ);
        down.z = billboardDot(rotation[2], downX, downY, downZ);
    }
    psDispSubMakePolygon(particle, (u8 *)form, x, y, z, particle->mVelocity.x,
                         particle->mVelocity.y, particle->mVelocity.z,
                         right.x, right.y, right.z, down.x, down.y, down.z);
}

void _psDispParticlesSub(u32 group, enum GSParticleDispMode mode, _psGenerator *generator, _GScamera *camera)
{
    int linkNo;
    u32 prevZMode;
    s32 prevAlphaCompare = 0;
    u8 prevAlphaRef0 = 0;
    u8 prevAlphaRef1 = PS_COLOR_MAX;
    BOOL needSetup = TRUE;
    _psParticle *zHead;
    _psParticle *xluHead;
    _psParticle *p;
    u32 prevWrap;
    void *prevImage;
    void *noPalette;
    u32 prevFilter = 0;
    u32 prevFlags;
    GXTexObj texObj;

    for (linkNo = 0; linkNo < PS_NUM_LINK; linkNo++) {
        if (!(group & (1U << linkNo))) {
            continue;
        }
        particleSort(linkNo, &zHead, &xluHead);
        switch (mode) {
        case GS_PARTICLE_DISP_MODE_Z:
            p = zHead;
            break;
        case GS_PARTICLE_DISP_MODE_PLAIN:
            p = xluHead;
            break;
        default:
            continue;
        }

        for (; p != NULL; prevFlags = p->flags, p = p->next) {
            u8 ref0, ref1;
            u8 alphaCompare;
            u32 chanCtrl, zMode;
            _psFormGroup **formGroups;
            _psFormGroup *formGroup;
            _psForm *form;

            if ((u32)mode == GS_PARTICLE_DISP_MODE_Z && !(p->flags & PS_FLAG_Z_WRITE)) {
                break;
            }
            if (p->mSize < __float_epsilon[0] ||
                (generator != NULL && p->familyID != generator->mFamilyID) ||
                p->mGenerator->mCamera != camera || (p->flags & PS_FLAG_HIDDEN)) {
                continue;
            }

            if (needSetup) {
                prevPointSize = PS_INVALID_RENDER_CACHE;
                prevLineWidth = PS_INVALID_RENDER_CACHE;
                prevChanCtrl = PS_INVALID_RENDER_CACHE;
                prevImage = NULL;
                noPalette = NULL;
                psSetupTevInvalidState();
                prevZMode = PS_INVALID_RENDER_CACHE;
                prevWrap = PS_INVALID_RENDER_CACHE;
                prevFlags &= ~PS_FLAG_FOG;
                HSD_FogSet(NULL);

                prevChanMat.b = PS_COLOR_MAX;
                prevChanMat.g = PS_COLOR_MAX;
                prevChanMat.r = PS_COLOR_MAX;
                prevChanMat.a = PS_COLOR_MAX;
                prevChanAmb.b = PS_COLOR_MAX;
                prevChanAmb.g = PS_COLOR_MAX;
                prevChanAmb.r = PS_COLOR_MAX;
                prevChanAmb.a = PS_COLOR_MAX;
                GXSetChanMatColor(GX_COLOR0A0, prevChanMat);
                GXSetChanAmbColor(GX_COLOR0A0, prevChanAmb);

                psSetupTevInvalidState();
                psSetupTevCommon();
                prevColorPrim.r = PS_COLOR_MAX;
                prevColorPrim.g = PS_COLOR_MAX;
                prevColorPrim.b = PS_COLOR_MAX;
                prevColorPrim.a = PS_COLOR_MAX;
                prevColorEnv.r = 0;
                prevColorEnv.g = 0;
                prevColorEnv.b = 0;
                prevColorEnv.a = 0;
                prevColorMat.r = PS_COLOR_MAX;
                prevColorMat.g = PS_COLOR_MAX;
                prevColorMat.b = PS_COLOR_MAX;
                prevColorMat.a = PS_COLOR_MAX;
                GXSetTevColor(GX_TEVREG0, prevColorPrim);
                GXSetTevColor(GX_TEVREG1, prevColorEnv);
                GXSetTevColor(GX_TEVREG2, prevColorMat);

                prevBlendMode = PS_INVALID_RENDER_CACHE;
                GXSetZCompLoc(GX_FALSE);
                HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), vmtx);
                PSMTXInverse(vmtx, rvmtx);

                if (prj[PS_PROJECTION_TYPE] == GX_PERSPECTIVE) {
                    pvmtx[0][0] = prj[PS_PROJECTION_X_SCALE] * vmtx[0][0] + prj[PS_PROJECTION_X_OFFSET] * vmtx[2][0];
                    pvmtx[0][1] = prj[PS_PROJECTION_X_SCALE] * vmtx[0][1] + prj[PS_PROJECTION_X_OFFSET] * vmtx[2][1];
                    pvmtx[0][2] = prj[PS_PROJECTION_X_SCALE] * vmtx[0][2] + prj[PS_PROJECTION_X_OFFSET] * vmtx[2][2];
                    pvmtx[0][3] = prj[PS_PROJECTION_X_SCALE] * vmtx[0][3] + prj[PS_PROJECTION_X_OFFSET] * vmtx[2][3];
                    pvmtx[1][0] = prj[PS_PROJECTION_Y_SCALE] * vmtx[1][0] + prj[PS_PROJECTION_Y_OFFSET] * vmtx[2][0];
                    pvmtx[1][1] = prj[PS_PROJECTION_Y_SCALE] * vmtx[1][1] + prj[PS_PROJECTION_Y_OFFSET] * vmtx[2][1];
                    pvmtx[1][2] = prj[PS_PROJECTION_Y_SCALE] * vmtx[1][2] + prj[PS_PROJECTION_Y_OFFSET] * vmtx[2][2];
                    pvmtx[1][3] = prj[PS_PROJECTION_Y_SCALE] * vmtx[1][3] + prj[PS_PROJECTION_Y_OFFSET] * vmtx[2][3];
                } else {
                    pvmtx[0][0] = prj[PS_PROJECTION_X_SCALE] * vmtx[0][0] + prj[PS_PROJECTION_X_OFFSET];
                    pvmtx[0][1] = prj[PS_PROJECTION_X_SCALE] * vmtx[0][1] + prj[PS_PROJECTION_X_OFFSET];
                    pvmtx[0][2] = prj[PS_PROJECTION_X_SCALE] * vmtx[0][2] + prj[PS_PROJECTION_X_OFFSET];
                    pvmtx[0][3] = prj[PS_PROJECTION_X_SCALE] * vmtx[0][3] + prj[PS_PROJECTION_X_OFFSET];
                    pvmtx[1][0] = prj[PS_PROJECTION_Y_SCALE] * vmtx[1][0] + prj[PS_PROJECTION_Y_OFFSET];
                    pvmtx[1][1] = prj[PS_PROJECTION_Y_SCALE] * vmtx[1][1] + prj[PS_PROJECTION_Y_OFFSET];
                    pvmtx[1][2] = prj[PS_PROJECTION_Y_SCALE] * vmtx[1][2] + prj[PS_PROJECTION_Y_OFFSET];
                    pvmtx[1][3] = prj[PS_PROJECTION_Y_SCALE] * vmtx[1][3] + prj[PS_PROJECTION_Y_OFFSET];
                }

                rx0 = rvmtx[0][0] + rvmtx[0][1];
                rx1 = rvmtx[0][0] - rvmtx[0][1];
                ry0 = rvmtx[1][0] + rvmtx[1][1];
                ry1 = rvmtx[1][0] - rvmtx[1][1];
                rz0 = rvmtx[2][0] + rvmtx[2][1];
                rz1 = rvmtx[2][0] - rvmtx[2][1];
                GXLoadPosMtxImm(vmtx, GX_PNMTX0);
                {
                    Mtx identity = {
                        { 1.0f, 0.0f, 0.0f, 0.0f },
                        { 0.0f, 1.0f, 0.0f, 0.0f },
                        { 0.0f, 0.0f, 1.0f, 0.0f }
                    };
                    GXLoadPosMtxImm(identity, GX_PNMTX1);
                }
                currentMtx = GX_PNMTX1;
                psSetCurrentMatrix(GX_PNMTX0);
                GXEnableTexOffsets(GX_TEXCOORD0, GX_TRUE, GX_TRUE);
                HSD_MtxGetRotationMtx(rvmtx, rvmtxRot, 'z', 'x');
                GXSetCullMode(GX_CULL_BACK);
                GXSetArray(GX_VA_TEX0, billboard_tex0_u8, sizeof(billboard_tex0_u8[0]));

                GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, PS_POS_FRAC_BITS);
                GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_U8, 0);
                GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_POS, GX_POS_XYZ, GX_S16, PS_POS_FRAC_BITS);
                GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_POS, GX_POS_XYZ, GX_S16, PS_POS_FRAC_BITS);
                GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA4, 0);
                GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_TEX0, GX_TEX_ST, GX_U8, 0);
                GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_POS, GX_POS_XYZ, GX_S16, PS_POS_FRAC_BITS);
                GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA4, 0);
                GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_POS, GX_POS_XYZ, GX_S16, PS_POS_FRAC_BITS);
                GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
                GXSetVtxAttrFmt(GX_VTXFMT5, GX_VA_POS, GX_POS_XYZ, GX_S16, PS_POS_FRAC_BITS);
                GXSetVtxAttrFmt(GX_VTXFMT5, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA4, 0);
                GXSetVtxAttrFmt(GX_VTXFMT5, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
                needSetup = FALSE;
            }

            {
                enum psBlendMode blend = (p->flags >> PS_BLEND_MODE_SHIFT) & PS_BLEND_MODE_MASK;
                if (prevBlendMode != blend) {
                    prevBlendMode = blend;
                    switch (blend) {
                    case PS_BLEND_ALPHA:
                        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
                        break;
                    case PS_BLEND_ADD:
                        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
                        break;
                    case PS_BLEND_SUBTRACT:
                        GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
                        break;
                    case PS_BLEND_MULTIPLY:
                        GXSetBlendMode(GX_BM_BLEND, GX_BL_DSTCLR, GX_BL_ZERO, GX_LO_CLEAR);
                        break;
                    default:
                        OSReport("Particle:setBlendMode:Unknown mode\n");
                        break;
                    }
                }
            }

            if (p->mAlphaDuration != 0) {
                s32 weight = (p->mAlphaFrames << PS_COLOR_FRAC_BITS) / p->mAlphaDuration;
                ref0 = psInterpolateColor(p->mTargetAlphaRef[0], p->mAlphaRef0, weight);
                ref1 = psInterpolateColor(p->mTargetAlphaRef[1], p->mAlphaRef1, weight);
            } else {
                ref0 = p->mAlphaRef0;
                ref1 = p->mAlphaRef1;
            }
            alphaCompare = p->mAlphaCompare;
            if (prevAlphaCompare != alphaCompare || prevAlphaRef0 != ref0 || prevAlphaRef1 != ref1) {
                prevAlphaCompare = alphaCompare;
                prevAlphaRef0 = ref0;
                prevAlphaRef1 = ref1;
                GXSetAlphaCompare((alphaCompare >> PS_ALPHA_COMPARE_SHIFT) & PS_ALPHA_COMPARE_MASK,
                                  ref0, (alphaCompare >> PS_ALPHA_OP_SHIFT) & PS_ALPHA_OP_MASK,
                                  alphaCompare & PS_ALPHA_COMPARE_MASK, ref1);
            }

            psSetupTev(p);
            chanCtrl = p->flags & (PS_FLAG_TEV_C2 | PS_FLAG_TEV_RASTER_COLOR);
            if (chanCtrl != prevChanCtrl) {
                prevChanCtrl = chanCtrl;
                GXSetNumChans(1);
                switch (prevChanCtrl) {
                case PS_FLAG_TEV_RASTER_COLOR:
                    GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_VTX, GX_SRC_VTX,
                                  GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
                    break;
                case PS_FLAG_TEV_C2: {
                    GXLightID lightMask = HSD_LObjGetLightMaskAttnFunc();
                    GXAttnFn attn = lightMask != GX_LIGHT_NULL ? GX_AF_SPOT : GX_AF_NONE;
                    GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG,
                                  HSD_LObjGetLightMaskDiffuse(), GX_DF_NONE, attn);
                    GXSetChanCtrl(GX_ALPHA0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG,
                                  GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
                    break;
                }
                case PS_FLAG_TEV_C2 | PS_FLAG_TEV_RASTER_COLOR: {
                    GXLightID lightMask = HSD_LObjGetLightMaskAttnFunc();
                    GXAttnFn attn = lightMask != GX_LIGHT_NULL ? GX_AF_SPOT : GX_AF_NONE;
                    GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG,
                                  HSD_LObjGetLightMaskDiffuse(), GX_DF_NONE, attn);
                    GXSetChanCtrl(GX_ALPHA0, GX_DISABLE, GX_SRC_VTX, GX_SRC_VTX,
                                  GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
                    break;
                }
                default:
                    GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG,
                                  GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
                    break;
                }
            }
            setupChanReg(p);
            setupTevReg(p);

            zMode = p->flags & (PS_FLAG_NO_Z_TEST | PS_FLAG_Z_WRITE);
            if (zMode != prevZMode) {
                prevZMode = zMode;
                if (zMode & PS_FLAG_Z_WRITE) {
                    GXSetZMode((p->flags & PS_FLAG_NO_Z_TEST) ? GX_FALSE : GX_TRUE, GX_LEQUAL, GX_TRUE);
                } else {
                    GXSetZMode((p->flags & PS_FLAG_NO_Z_TEST) ? GX_FALSE : GX_TRUE, GX_LEQUAL, GX_FALSE);
                }
            }
            if ((p->flags ^ prevFlags) & PS_FLAG_FOG) {
                if (p->flags & PS_FLAG_FOG) {
                    HSD_FogSet(particleFog);
                } else {
                    HSD_FogSet(NULL);
                }
            }

            formGroups = psFormGroupArray[p->mBank];
            if (formGroups != NULL &&
                (formGroup = formGroups[p->mTexGroup]) != NULL &&
                formGroup->mEntries != NULL) {
                form = formGroup->mEntries[p->mTextureIndex];
            } else {
                form = NULL;
            }

            if (p->flags & PS_FLAG_TEV_TEXTURE) {
                GXTexFmt format;
                u32 width, height;
                void *image;
                GXTexWrapMode wrapS, wrapT;
                f32 scaleS, scaleT;
                u32 wrap;
                _psTexGroup *texGroup;
                void **images;
                GXTexFilter filter;
                GXTlut tlutName = GX_TLUT0;

                if (p->flags & PS_FLAG_TEX_MIRROR_S) {
                    scaleS = 2.0f;
                    wrapS = GX_MIRROR;
                } else {
                    scaleS = 1.0f;
                    wrapS = GX_CLAMP;
                }
                if (p->flags & PS_FLAG_TEX_MIRROR_T) {
                    scaleT = 2.0f;
                    wrapT = GX_MIRROR;
                } else {
                    scaleT = 1.0f;
                    wrapT = GX_CLAMP;
                }
                wrap = p->flags & (PS_FLAG_TEX_MIRROR_S | PS_FLAG_TEX_MIRROR_T);
                if (wrap != prevWrap) {
                    Mtx texMtx;
                    prevWrap = wrap;
                    prevImage = NULL;
                    PSMTXScale(texMtx, scaleS, scaleT, 1.0f);
                    if (p->flags & PS_FLAG_TEX_MIRROR_T) {
                        texMtx[1][3] = 1.0f;
                    }
                    GXLoadTexMtxImm(texMtx, GX_TEXMTX0, GX_MTX2x4);
                    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0,
                                      GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
                }

                texGroup = psTexGroupArray[p->mBank][p->mTexGroup];
                if (texGroup != NULL) {
                    format = texGroup->mTexFormat;
                    width = texGroup->mWidth;
                    height = texGroup->mHeight;
                    images = texGroup->mEntries;
                } else {
                    format = GX_TF_I4;
                    height = 0;
                    width = 0;
                    images = NULL;
                }
                if (images != NULL) {
                    image = images[p->mTextureIndex];
                } else {
                    image = NULL;
                }
                if ((format == GX_TF_C4 || format == GX_TF_C8) && images != NULL) {
                    void **palettes = images + texGroup->mNumImages;
                    if (palettes != NULL) {
                        void *lut;
                        HSD_TlutDesc desc;
                        GXTlutObj tlut;
                        if (p->mPaletteIndex != PS_PALETTE_AUTO) {
                            lut = palettes[p->mPaletteIndex];
                        } else if (!(p->flags & PS_FLAG_SHARED_PALETTE)) {
                            lut = palettes[p->mTextureIndex];
                        } else {
                            lut = palettes[0];
                        }
                        if (lut != noPalette) {
                            desc.lut = lut;
                            desc.fmt = texGroup->mTlutFormat;
                            desc.tlut_name = tlutName;
                            desc.n_entries = format == GX_TF_C4 ? PS_C4_PALETTE_ENTRIES : PS_C8_PALETTE_ENTRIES;
                            GXInitTlutObj(&tlut, desc.lut, desc.fmt, desc.n_entries);
                            GXLoadTlut(&tlut, desc.tlut_name);
                        }
                        prevImage = NULL;
                    }
                }

                if (prevImage != image && image != NULL) {
                    prevImage = image;
                    switch (format) {
                    case GX_TF_C4:
                    case GX_TF_C8:
                        GXInitTexObjCI(&texObj, image, width, height, format, wrapS, wrapT, GX_FALSE, tlutName);
                        break;
                    case GX_TF_I4:
                    case GX_TF_I8:
                    case GX_TF_IA4:
                    case GX_TF_IA8:
                    case GX_TF_RGB565:
                    case GX_TF_RGB5A3:
                    case GX_TF_RGBA8:
                    case GX_TF_CMPR:
                        GXInitTexObj(&texObj, image, width, height, format, wrapS, wrapT, GX_FALSE);
                        break;
                    default:
                        HSD_ASSERTLINE(1965, 0);
                        break;
                    }
                    prevFilter = p->flags & PS_FLAG_TEX_NEAREST;
                    GXInitTexObjLOD(&texObj, prevFilter ? GX_NEAR : GX_LINEAR,
                                   prevFilter ? GX_NEAR : GX_LINEAR,
                                   0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
                    GXLoadTexObj(&texObj, GX_TEXMAP0);
                }
                if (prevFilter != (p->flags & PS_FLAG_TEX_NEAREST)) {
                    prevFilter = p->flags & PS_FLAG_TEX_NEAREST;
                    filter = prevFilter ? GX_NEAR : GX_LINEAR;
                    GXInitTexObjLOD(&texObj, filter, filter, 0.0f, 0.0f, 0.0f,
                                   GX_FALSE, GX_FALSE, GX_ANISO_1);
                    GXLoadTexObj(&texObj, GX_TEXMAP0);
                }
            }

            if (p->flags & PS_FLAG_DRAW_POINT) {
                if (p->appSRT != NULL) {
                    psDispSubAPPSRTPoint(p);
                } else if (p->flags & PS_FLAG_TEV_RASTER_COLOR) {
                    p = psDispSubPointTrail(p);
                } else {
                    u8 width;
                    psSetCurrentMatrix(GX_PNMTX0);
                    width = getPointWidth(p->mSize);
                    if (prevPointSize != (s32)width) {
                        prevPointSize = width;
                        GXSetPointSize(width, GX_TO_ONE);
                    }
                    beginPoint(p);
                    PS_POLYGON_POSITION(p->mPosition.x, p->mPosition.y, p->mPosition.z);
                    if (p->flags & PS_FLAG_TEV_TEXTURE) {
                        GXTexCoord1x8(PS_BILLBOARD_POINT_TEX_INDEX);
                    }
                }
            } else if (p->appSRT != NULL) {
                psDispSubAppSRT(p, form);
            } else {
                psDispSub(p, form);
            }
        }
    }
    if (!needSetup) {
        HSD_StateInvalidate(PS_INVALIDATE_ALL_HSD_STATE_CACHES);
    }
}

void psDispSetProjection(const struct GSgfxProjectionState *projection)
{
    memcpy(prj, projection, sizeof(prj));
}

void psDispParticles(u32 group, enum GSParticleDispMode mode, _GScamera *camera)
{
    _psDispParticlesSub(group, mode, NULL, camera);
}
