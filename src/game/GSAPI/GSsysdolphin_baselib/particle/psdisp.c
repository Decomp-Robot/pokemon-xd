#include <GSAPI/GSsysdolphin_baselib/particle/particle.h>
#include <hsd/lobj.h>
#include <hsd/util.h>
#include <dolphin/gx.h>

GXColor prevChanMat;
GXColor prevChanAmb;
GXColor prevColorPrim;
GXColor prevColorEnv;
GXColor prevColorMat;

u8 psDispFrameCounter = 123;

void setupTevReg(_psParticle *particle)
{
    GXColor colorPrim;
    GXColor colorEnv;
    GXColor colorMat;

    if (particle->mColorDuration != 0) {
        colorPrim.r = ((particle->mTargetColor.r << 16) + ((particle->mColorFrames << 16) / particle->mColorDuration) * (particle->mColor.r - particle->mTargetColor.r)) >> 16;
        colorPrim.g = ((particle->mTargetColor.g << 16) + ((particle->mColorFrames << 16) / particle->mColorDuration) * (particle->mColor.g - particle->mTargetColor.g)) >> 16;
        colorPrim.b = ((particle->mTargetColor.b << 16) + ((particle->mColorFrames << 16) / particle->mColorDuration) * (particle->mColor.b - particle->mTargetColor.b)) >> 16;
        colorPrim.a = ((particle->mTargetColor.a << 16) + ((particle->mColorFrames << 16) / particle->mColorDuration) * (particle->mColor.a - particle->mTargetColor.a)) >> 16;
    } else {
        colorPrim = particle->mColor;
    }

    if (particle->mEnvColorDuration != 0) {
        colorEnv.r = ((particle->mTargetEnvColor.r << 16) + ((particle->mEnvColorFrames << 16) / particle->mEnvColorDuration) * (particle->mEnvColor.r - particle->mTargetEnvColor.r)) >> 16;
        colorEnv.g = ((particle->mTargetEnvColor.g << 16) + ((particle->mEnvColorFrames << 16) / particle->mEnvColorDuration) * (particle->mEnvColor.g - particle->mTargetEnvColor.g)) >> 16;
        colorEnv.b = ((particle->mTargetEnvColor.b << 16) + ((particle->mEnvColorFrames << 16) / particle->mEnvColorDuration) * (particle->mEnvColor.b - particle->mTargetEnvColor.b)) >> 16;
        colorEnv.a = ((particle->mTargetEnvColor.a << 16) + ((particle->mEnvColorFrames << 16) / particle->mEnvColorDuration) * (particle->mEnvColor.a - particle->mTargetEnvColor.a)) >> 16;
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
        colorMat.r = colorMat.g = colorMat.b = (particle->mTargetTevBlend.intensity << 16) +
                              ((particle->mTevBlendFrames << 16) / particle->mTevBlendDuration) *
                              (particle->mTevBlend.intensity -
                               particle->mTargetTevBlend.intensity) >> 16;
        colorMat.a = (particle->mTargetTevBlend.alpha << 16) +
                          ((particle->mTevBlendFrames << 16) / particle->mTevBlendDuration) *
                          (particle->mTevBlend.alpha -
                           particle->mTargetTevBlend.alpha) >> 16;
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
        colorMat.a = (colorMat.a * colorPrim.a) >> 8;
        if (prevColorMat.r != colorMat.r || prevColorMat.g != colorMat.g ||
            prevColorMat.b != colorMat.b || prevColorMat.a != colorMat.a) {
            prevColorMat = colorMat;
            GXSetTevColor(GX_TEVREG2, colorMat);
        }
    }
}

void setupChanReg(_psParticle *particle)
{
    GXColor mat;
    GXColor amb;

    if ((particle->flags & PS_FLAG_TEV_C2) == 0) {
        return;
    }

    if (particle->mChannelBlendDuration != 0) {
        amb.r = amb.g = amb.b = (particle->mTargetChannelBlend.intensity << 16) +
                                      ((particle->mChannelBlendFrames << 16) / particle->mChannelBlendDuration) *
                                      (particle->mChannelBlend.intensity -
                                       particle->mTargetChannelBlend.intensity) >> 16;
        amb.a = (particle->mTargetChannelBlend.alpha << 16) +
                     ((particle->mChannelBlendFrames << 16) / particle->mChannelBlendDuration) *
                     (particle->mChannelBlend.alpha -
                      particle->mTargetChannelBlend.alpha) >> 16;
    } else {
        amb.r = amb.g = amb.b = particle->mChannelBlend.intensity;
        amb.a = particle->mChannelBlend.alpha;
    }

    if ((particle->flags & PS_FLAG_TEV_TEXTURE_BLEND) != 0) {
        mat.r = mat.g = mat.b = 255;
    } else {
        if (particle->mColorDuration != 0) {
            mat.r = ((particle->mTargetColor.r << 16) + ((particle->mColorFrames << 16) / particle->mColorDuration) * (particle->mColor.r - particle->mTargetColor.r)) >> 16;
            mat.g = ((particle->mTargetColor.g << 16) + ((particle->mColorFrames << 16) / particle->mColorDuration) * (particle->mColor.g - particle->mTargetColor.g)) >> 16;
            mat.b = ((particle->mTargetColor.b << 16) + ((particle->mColorFrames << 16) / particle->mColorDuration) * (particle->mColor.b - particle->mTargetColor.b)) >> 16;
            mat.a = ((particle->mTargetColor.a << 16) + ((particle->mColorFrames << 16) / particle->mColorDuration) * (particle->mColor.a - particle->mTargetColor.a)) >> 16;
        } else {
            mat = particle->mColor;
        }
        amb.r = (amb.r * mat.r) >> 8;
        amb.g = (amb.g * mat.g) >> 8;
        amb.b = (amb.b * mat.b) >> 8;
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

void psDispBeginFrame(void)
{
    u8 frame = 1;

    if (psDispFrameCounter < 255) {
        frame = psDispFrameCounter + 1;
    }
    psDispFrameCounter = frame;
}
