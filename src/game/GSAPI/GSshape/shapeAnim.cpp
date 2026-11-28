#include <types.h>
#include <GSvec.h>
#include <GSmathTypes.h>
#include <GSmtx.h>
#include <GSshapeInternal.h>
#include <dolphin/mtx.h>
#include <math.h>
#include <string.h>

enum GsCurveComponent {
    GS_CURVE_TIME,
    GS_CURVE_VALUE,
    GS_CURVE_CONTROL1_TIME,
    GS_CURVE_CONTROL1_VALUE,
    GS_CURVE_CONTROL2_TIME,
    GS_CURVE_CONTROL2_VALUE,
    GS_CURVE_COMPONENT_COUNT
};

static const f32 kColorChannelMax = 255.0f;

static inline f32 curveValue(const f32* curve, u8 type, f32 time) {
    s32 count = (type - 1) / 3 + 1;
    s32 i;
    for (i = 0; i < count; i++) {
        if (time < curve[GS_CURVE_COMPONENT_COUNT * i + GS_CURVE_TIME]) break;
    }
    if (i == 0) return curve[GS_CURVE_VALUE];
    if (i == count) return curve[GS_CURVE_COMPONENT_COUNT * (count - 1) + GS_CURVE_VALUE];
    f32 t2, u, u2, t;
    t = (time - curve[GS_CURVE_COMPONENT_COUNT * (i - 1) + GS_CURVE_TIME]) /
        (curve[GS_CURVE_COMPONENT_COUNT * i + GS_CURVE_TIME] -
         curve[GS_CURVE_COMPONENT_COUNT * (i - 1) + GS_CURVE_TIME]);
    u = 1.0f - t;
    t2 = t * t;
    u2 = u * u;
    f32 a0 = curve[GS_CURVE_COMPONENT_COUNT * (i - 1) + GS_CURVE_VALUE];
    f32 a1 = curve[GS_CURVE_COMPONENT_COUNT * (i - 1) + GS_CURVE_CONTROL1_VALUE];
    f32 a2 = curve[GS_CURVE_COMPONENT_COUNT * (i - 1) + GS_CURVE_CONTROL2_VALUE];
    f32 a3 = curve[GS_CURVE_COMPONENT_COUNT * (i - 1) + GS_CURVE_COMPONENT_COUNT + GS_CURVE_VALUE];
    return a0 * (u2 * u) + a1 * (3.0f * t * u2) + a2 * (3.0f * t2 * u) + a3 * (t2 * t);
}

inline void GsKeyObject::GetKeyVector(GSvec* out, GsKeyTransform kind,
                                      const tagGsFilePrimKeyFrame* cur,
                                      const tagGsFilePrimKeyFrame* next, f32 time,
                                      f32 invTime) const {
    for (s32 i = 0; i < 3; i++) {
        if (cur->mTransformCurveType[kind][i] != 0) {
            ((f32*)out)[i] = mFilePrim->mTransformWeight[kind] *
                curveValue(cur->mTransformCurve[kind][i], cur->mTransformCurveType[kind][i], time);
        } else {
            ((f32*)out)[i] = invTime * ((const f32*)&cur->mTransform[kind])[i] +
                time * ((const f32*)&next->mTransform[kind])[i];
        }
    }
}

int GsKeyObject::GetShapeMatrix(GSmtx* mtx, GSmtx* work,
                                const tagGsFilePrimObjectEntry* entry, u8 animCount,
                                const u8* animTypes, const tagGsFilePrimKeyFrame* cur,
                                const tagGsFilePrimKeyFrame* next, f32 time) const {
    GSvec axis1;
    GSvec axis2;
    GSvec scale;
    GSvec offset;
    GSvec pivot;
    GSvec angles;
    GSmtx mtxX;
    GSmtx mtxY;
    GSmtx mtxZ;
    GSmtx mtx1;
    GSmtx mtx2;
    f32 rx;
    f32 sy;
    f32 sz;
    f32 ox;
    f32 oy;
    f32 oz;
    f32 px;
    f32 py;
    f32 pz;
    f32 ry;
    f32 rz;
    f32 nx;
    f32 ny;
    f32 nz;
    f32 rxRad;
    f32 ryRad;
    f32 rzRad;
    f32 sx;
    f32 invTime = 1.0f - time;

    GetKeyVector(&scale, GS_KEY_SCALE, cur, next, time, invTime);
    sx = scale.x;
    sy = scale.y;
    sz = scale.z;
    GetKeyVector(&offset, GS_KEY_OFFSET, cur, next, time, invTime);
    ox = offset.x;
    oy = offset.y;
    oz = offset.z;
    GetKeyVector(&pivot, GS_KEY_PIVOT, cur, next, time, invTime);
    px = pivot.x;
    py = pivot.y;
    pz = pivot.z;
    GetKeyVector(&angles, GS_KEY_ROTATION, cur, next, time, invTime);
    rx = angles.x;
    ry = angles.y;
    rz = angles.z;
    nx = -px;
    ny = -py;
    nz = -pz;
    u8 scalePending = 1;

    memcpy(work, mtxIdent, sizeof(GSmtx));
    rxRad = MTXDegToRad(rx);
    ryRad = MTXDegToRad(ry);
    rzRad = MTXDegToRad(rz);
    for (s32 i = 0; i < animCount; i++) {
        switch (animTypes[i]) {
        case GS_KEY_ANIM_SCALE:
            if (i != 0 && ((f32)fabs(sx - 1.0f) > 1e-5f ||
                           (f32)fabs(sy - 1.0f) > 1e-5f ||
                           (f32)fabs(sz - 1.0f) > 1e-5f)) {
                PSMTXTransApply(work->sdk(), work->sdk(), nx, ny, nz);
                PSMTXScaleApply(work->sdk(), work->sdk(), sx, sy, sz);
                PSMTXTransApply(work->sdk(), work->sdk(), px, py, pz);
                scalePending = 0;
            }
            break;
        case GS_KEY_ANIM_TRANSLATE:
            PSMTXTransApply(work->sdk(), work->sdk(), ox, oy, oz);
            break;
        case GS_KEY_ANIM_ROTATE_X:
            if ((f32)fabs(rx) > 1e-5f) {
                PSMTXTransApply(work->sdk(), work->sdk(), nx, ny, nz);
                PSMTXRotRad(mtxX.sdk(), 'X', rxRad);
                PSMTXConcat(mtxX.sdk(), work->sdk(), work->sdk());
                PSMTXTransApply(work->sdk(), work->sdk(), px, py, pz);
            }
            break;
        case GS_KEY_ANIM_ROTATE_Y:
            if ((f32)fabs(ry) > 1e-5f) {
                PSMTXTransApply(work->sdk(), work->sdk(), nx, ny, nz);
                PSMTXRotRad(mtxY.sdk(), 'Y', ryRad);
                PSMTXConcat(mtxY.sdk(), work->sdk(), work->sdk());
                PSMTXTransApply(work->sdk(), work->sdk(), px, py, pz);
            }
            break;
        case GS_KEY_ANIM_ROTATE_Z:
            if ((f32)fabs(rz) > 1e-5f) {
                PSMTXTransApply(work->sdk(), work->sdk(), nx, ny, nz);
                PSMTXRotRad(mtxZ.sdk(), 'Z', rzRad);
                PSMTXConcat(mtxZ.sdk(), work->sdk(), work->sdk());
                PSMTXTransApply(work->sdk(), work->sdk(), px, py, pz);
            }
            break;
        }
    }
    if (scalePending == 1) {
        PSMTXScale(mtx->sdk(), sx, sz, sy);
    } else {
        memcpy(mtx, mtxIdent, sizeof(GSmtx));
    }
    if (entry->mAnimateShape != 0) {
        if (entry->mRotateAxis1 != 0) {
            axis1 = entry->mRotation1Axis;
            PSMTXRotAxisRad(mtx1.sdk(), (const Vec*)&axis1, entry->mRotation1Angle);
            PSMTXConcat(mtx1.sdk(), mtx->sdk(), mtx->sdk());
        }
        if (entry->mRotateAxis2 != 0) {
            axis2 = entry->mRotation2Axis;
            PSMTXRotAxisRad(mtx2.sdk(), (const Vec*)&axis2, entry->mRotation2Angle);
            PSMTXConcat(mtx2.sdk(), mtx->sdk(), mtx->sdk());
        }
        PSMTXTransApply(mtx->sdk(), mtx->sdk(), entry->mTranslation.x,
                        entry->mTranslation.y, entry->mTranslation.z);
    }
    return 1;
}

int GsKeyObject::GetGradationParameter(u8* gradationSelectOut, tagGScol4ub* colors,
                                       const tagGsFilePrimKeyFrame* cur,
                                       const tagGsFilePrimKeyFrame* next, f32 time) const {
    __memcpy(gradationSelectOut, &cur->mGradationSelect, sizeof(cur->mGradationSelect));
    const tagGScol4ub* curGradation;
    const tagGScol4ub* nextGradation;
    u32 colorCount;
    if (cur->mGradationSelect == GS_GRADATION_A) {
        curGradation = cur->mGradationA;
        nextGradation = next->mGradationA;
        colorCount = cur->mGradationCountA;
    } else {
        curGradation = cur->mGradationB;
        nextGradation = next->mGradationB;
        colorCount = cur->mGradationCountB;
    }
    f32 invTime = 1.0f - time;
    for (u32 i = 0; i < colorCount; i++) {
        colors[i].r = (u8)(invTime * (f32)curGradation[i].r + time * (f32)nextGradation[i].r);
        colors[i].g = (u8)(invTime * (f32)curGradation[i].g + time * (f32)nextGradation[i].g);
        colors[i].b = (u8)(invTime * (f32)curGradation[i].b + time * (f32)nextGradation[i].b);
        colors[i].a = (u8)(invTime * (f32)curGradation[i].a + time * (f32)nextGradation[i].a);
    }
    return 1;
}

int GsKeyObject::GetTwistParameter(f32* out, const tagGsFilePrimKeyFrame* cur,
                                   const tagGsFilePrimKeyFrame* next, f32 time) const {
    const f32* values[2];
    values[0] = cur->mTwist;
    values[1] = next->mTwist;
    for (u32 i = 0, count = cur->mTwistCount; i < count; i++) {
        out[i] = (1.0f - time) * values[0][i] + time * values[1][i];
    }
    return 1;
}

int GsKeyObject::GetDeformParameterV(f32* out, const tagGsFilePrimKeyFrame* cur,
                                     const tagGsFilePrimKeyFrame* next, f32 time) const {
    const f32* values[2];
    values[0] = cur->mDeformV;
    values[1] = next->mDeformV;
    for (u32 i = 0, count = cur->mDeformVCount; i < count; i++) {
        out[i] = (1.0f - time) * values[0][i] + time * values[1][i];
    }
    return 1;
}

int GsKeyObject::GetDeformParameterU(f32* out, const tagGsFilePrimKeyFrame* cur,
                                     const tagGsFilePrimKeyFrame* next, f32 time) const {
    const f32* values[2];
    values[0] = cur->mDeformU;
    values[1] = next->mDeformU;
    for (u32 i = 0, count = cur->mDeformUCount; i < count; i++) {
        out[i] = (1.0f - time) * values[0][i] + time * values[1][i];
    }
    return 1;
}

int GsKeyObject::GetLinearParameterV(f32* out, const tagGsFilePrimKeyFrame* cur) {
    u32 i;
    u32 count = cur->mDeformVCount;
    f32 last = (f32)(count - 1);
    for (i = 0; i < count; i++) {
        out[i] = (f32)i / last;
    }
    return 1;
}

int GsKeyObject::GetLinearParameterU(f32* out, const tagGsFilePrimKeyFrame* cur) {
    u32 i;
    u32 count = cur->mDeformUCount;
    f32 last = (f32)(count - 1);
    for (i = 0; i < count; i++) {
        out[i] = (f32)i / last;
    }
    return 1;
}

tagGScol4ub GsKeyObject::GetTextureColorLow(const tagGsFilePrimKeyFrame* cur,
                                            const tagGsFilePrimKeyFrame* next, f32 time,
                                            u32 texNo) const {
    tagGScol4ub result;
    if (mFilePrim->mTexColorAnim[texNo] == 0) {
        result.r = mKeyFrames[0]->mTexColorLow[texNo][0];
        result.g = mKeyFrames[0]->mTexColorLow[texNo][1];
        result.b = mKeyFrames[0]->mTexColorLow[texNo][2];
        result.a = mKeyFrames[0]->mTexColorLow[texNo][3];
        return result;
    }
    f32 invTime = 1.0f - time;
    const u8* curVal = cur->mTexColorLow[texNo];
    const u8* nextVal = next->mTexColorLow[texNo];
    f32 color[4];
    for (s32 i = 0; i < 4; i++) {
        if (cur->mTexColorLowCurveType[texNo][i] != 0) {
            color[i] = kColorChannelMax * curveValue(cur->mTexColorLowCurve[texNo][i],
                                           cur->mTexColorLowCurveType[texNo][i], time);
            if (color[i] < 0.0f) {
                color[i] = 0.0f;
            } else if (color[i] > kColorChannelMax) {
                color[i] = kColorChannelMax;
            }
        } else {
            color[i] = invTime * (f32)curVal[i] + time * (f32)nextVal[i];
        }
    }
    result.r = (u8)color[0];
    result.g = (u8)color[1];
    result.b = (u8)color[2];
    result.a = (u8)color[3];
    return result;
}

tagGScol4ub GsKeyObject::GetTextureColor(const tagGsFilePrimKeyFrame* cur,
                                        const tagGsFilePrimKeyFrame* next, f32 time,
                                        u32 texNo) const {
    tagGScol4ub result;
    if (mFilePrim->mTexColorAnim[texNo] == 0) {
        result.r = mKeyFrames[0]->mTexColor[texNo][0];
        result.g = mKeyFrames[0]->mTexColor[texNo][1];
        result.b = mKeyFrames[0]->mTexColor[texNo][2];
        result.a = mKeyFrames[0]->mTexColor[texNo][3];
        return result;
    }
    f32 invTime = 1.0f - time;
    const u8* curVal = cur->mTexColor[texNo];
    const u8* nextVal = next->mTexColor[texNo];
    f32 color[4];
    for (s32 i = 0; i < 4; i++) {
        if (cur->mTexColorCurveType[texNo][i] != 0) {
            color[i] = kColorChannelMax * curveValue(cur->mTexColorCurve[texNo][i],
                                           cur->mTexColorCurveType[texNo][i], time);
            if (color[i] < 0.0f) {
                color[i] = 0.0f;
            } else if (color[i] > kColorChannelMax) {
                color[i] = kColorChannelMax;
            }
        } else {
            color[i] = invTime * (f32)curVal[i] + time * (f32)nextVal[i];
        }
    }
    result.r = (u8)color[0];
    result.g = (u8)color[1];
    result.b = (u8)color[2];
    result.a = (u8)color[3];
    return result;
}

GSvec2 GsKeyObject::GetTextureOffset(const tagGsFilePrimKeyFrame* cur,
                                    const tagGsFilePrimKeyFrame* next, f32 time,
                                    u32 texNo) const {
    GSvec2 result;
    f32 invTime = 1.0f - time;
    const f32* curVal = cur->mTexOffset[texNo];
    const f32* nextVal = next->mTexOffset[texNo];
    for (s32 i = 0; i < 2; i++) {
        if (cur->mTexOffsetCurveType[texNo][i] != 0) {
            ((f32*)&result)[i] = mFilePrim->mTexOffsetWeight *
                curveValue(cur->mTexOffsetCurve[texNo][i],
                           cur->mTexOffsetCurveType[texNo][i], time);
        } else {
            ((f32*)&result)[i] = curVal[i] * invTime + nextVal[i] * time;
        }
    }
    return result;
}

GSvec2 GsKeyObject::GetTextureScale(const tagGsFilePrimKeyFrame* cur,
                                   const tagGsFilePrimKeyFrame* next, f32 time,
                                   u32 texNo) const {
    GSvec2 result;
    f32 invTime = 1.0f - time;
    const f32* curVal = cur->mTexScale[texNo];
    const f32* nextVal = next->mTexScale[texNo];
    for (s32 i = 0; i < 2; i++) {
        if (cur->mTexScaleCurveType[texNo][i] != 0) {
            ((f32*)&result)[i] = mFilePrim->mTexScaleWeight *
                curveValue(cur->mTexScaleCurve[texNo][i],
                           cur->mTexScaleCurveType[texNo][i], time);
        } else {
            ((f32*)&result)[i] = curVal[i] * invTime + nextVal[i] * time;
        }
    }
    return result;
}

inline void GsKeyObject::InterpolateRadius(f32* radius, f32* radiusRate,
                                           const tagGsFilePrimKeyFrame* cur,
                                           const tagGsFilePrimKeyFrame* next, f32 time, f32 invTime) const {
    f32* out[2] = { radius, radiusRate };
    for (s32 i = 0; i < 2; i++) {
        if (cur->mRadiusCurveType[i] != 0) {
            *out[i] = mFilePrim->mRadiusWeight *
                curveValue(cur->mRadiusCurve[i], cur->mRadiusCurveType[i], time);
            if (*out[i] < 0.0f) {
                *out[i] = 0.0f;
            }
        } else {
            *out[i] = cur->mRadius[i] * invTime + next->mRadius[i] * time;
        }
    }
}

int GsKeyObject::GetShapeShowAngle(f32* angle, f32* angleRate,
                                   const tagGsFilePrimKeyFrame* cur,
                                   const tagGsFilePrimKeyFrame* next, f32 time) const {
    f32 invTime = 1.0f - time;
    f32* out[2] = { angle, angleRate };
    for (s32 i = 0; i < 2; i++) {
        if (cur->mAngleCurveType[i] != 0) {
            *out[i] = mFilePrim->mAngleWeight *
                curveValue(cur->mAngleCurve[i], cur->mAngleCurveType[i], time);
        } else {
            *out[i] = cur->mAngle[i] * invTime + next->mAngle[i] * time;
        }
    }
    return 1;
}

int GsKeyObject::GetShapeRadius(f32* radius, f32* radiusRate,
                                const tagGsFilePrimKeyFrame* cur,
                                const tagGsFilePrimKeyFrame* next, f32 time) const {
    InterpolateRadius(radius, radiusRate, cur, next, time, 1.0f - time);
    return 1;
}

f32 GsKeyObject::GetShapeColorAlpha(const tagGsFilePrimKeyFrame* cur,
                                    const tagGsFilePrimKeyFrame* next, f32 time) const {
    f32 invTime = 1.0f - time;
    f32 value;
    if (cur->mColorCurveType[3] != 0) {
        value = kColorChannelMax * curveValue(cur->mColorCurve[3], cur->mColorCurveType[3], time);
        if (value < 0.0f) {
            value = 0.0f;
        } else if (value > kColorChannelMax) {
            value = kColorChannelMax;
        }
    } else {
        value = invTime * (f32)cur->mColor[3] + time * (f32)next->mColor[3];
    }
    return value / kColorChannelMax;
}

tagGScol4ub GsKeyObject::GetShapeColor(const tagGsFilePrimKeyFrame* cur,
                                       const tagGsFilePrimKeyFrame* next, f32 time) const {
    f32 invTime = 1.0f - time;
    const u8* curColor = cur->mColor;
    const u8* nextColor = next->mColor;
    f32 color[4];
    for (s32 i = 0; i < 4; i++) {
        if (cur->mColorCurveType[i] != 0) {
            color[i] = kColorChannelMax * curveValue(cur->mColorCurve[i], cur->mColorCurveType[i], time);
            if (color[i] < 0.0f) {
                color[i] = 0.0f;
            } else if (color[i] > kColorChannelMax) {
                color[i] = kColorChannelMax;
            }
        } else {
            color[i] = invTime * (f32)curColor[i] + time * (f32)nextColor[i];
        }
    }
    tagGScol4ub result;
    result.r = (u8)color[0];
    result.g = (u8)color[1];
    result.b = (u8)color[2];
    result.a = (u8)color[3];
    return result;
}

int GsKeyObject::GetFrameInterval(u32 frame, tagGsFilePrimKeyFrame*& cur,
                                  tagGsFilePrimKeyFrame*& next, f32& fraction) {
    for (u32 i = 0; i < mFilePrim->mKeyFrameCount; i++) {
        if (frame > mKeyFrames[i]->mTime) {
            continue;
        }
        u32 prev = i;
        if (i != 0) {
            prev = i - 1;
        }
        cur = mKeyFrames[prev];
        next = mKeyFrames[i];
        if (i != prev) {
            fraction = (f32)(frame - cur->mTime) / (f32)(next->mTime - cur->mTime);
        } else {
            fraction = 0.0f;
        }
        return 1;
    }
    return 0;
}
