#ifndef GSSHAPE_INTERNAL_H
#define GSSHAPE_INTERNAL_H

#include <GSgfx.h>
#include <GSmathTypes.h>
#include <GSmtx.h>
#include <GSshape.h>
#include <GStexture.h>

struct tagGScol4ub {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
};

enum GsShapePlayMode {
    GS_SHAPE_PLAY_ONCE,
    GS_SHAPE_PLAY_LOOP,
    GS_SHAPE_PLAY_CLAMP,
};

enum GsShapeBillboardMode {
    GS_SHAPE_BILLBOARD_NONE,
    GS_SHAPE_BILLBOARD_SCREEN_ALIGNED,
    GS_SHAPE_BILLBOARD_Y_AXIS,
    GS_SHAPE_BILLBOARD_CAMERA_FACING,
};

enum GsShapeLightMode {
    GS_SHAPE_LIGHT_NONE,
    GS_SHAPE_LIGHT_PLANAR,
};

enum GsShapeVertexColorMode {
    GS_SHAPE_VERTEX_COLOR_ALPHA_ONLY,
    GS_SHAPE_VERTEX_COLOR_ANIMATED,
};

enum GsShapeAlphaSource {
    GS_SHAPE_ALPHA_UNIFORM,
    GS_SHAPE_ALPHA_PER_VERTEX,
};

static const u8 GS_SHAPE_STATE_REFRACTION = 8;

struct tagGsFilePrimShapeData {
    u32 mFlags;
    u32 mFrameCount;
    u32 mFrameRate;
    u16 mKeyCount;
    u32 mKeyOffset;
    u8 mPlayMode;
};

struct tagGsFilePrimTexture;

struct tagGsFilePrimObjectEntry {
    u32 mFlags;
    u8 mVisible;
    u8 mColorChannel;
    u8 mAlphaChannel;
    u8 mMaterialMode;
    u8 mStateMode;
    u8 mLightMode;
    u16 mPolygonCount;
    u16 mSubPolygonCount;
    u16 mVertexCount;
    GSvec *mPositions;
    tagGScol4ub *mColors;
    GSvec2 *mTexCoords;
    GSvec *mNormals;
    u32 mVertexFlags;
    u16 mMaterialCount;
    u16 mTextureCount;
    tagGsFilePrimTexture *mTextures[4];
    u16 mDeformType;
    u16 mDeformFlags;
    f32 mDeformAngleX;
    f32 mDeformAngleY;
    u8 mReserved0[41];
    u8 mAnimateShape;
    u8 mRotateAxis2;
    u8 mRotateAxis1;
    GSvec mTranslation;
    u8 mReserved1[24];
    GSvec mRotation2Axis;
    GSvec mRotation1Axis;
    f32 mRotation2Angle;
    f32 mRotation1Angle;
    u8 mReserved2[20];
    f32 mDeformLength;
    u8 mSpiralCurveMode;
    u8 mBillboardMode;
    u8 mCylinderExShadeMode;
    u8 mSphereStartAtPole;
};

struct GsShapeTexture {
    tagGsFilePrimTexture *mData;
    GStexture *mTexture;
};

enum GsKeyTransform {
    GS_KEY_SCALE,
    GS_KEY_OFFSET,
    GS_KEY_PIVOT,
    GS_KEY_ROTATION,
    GS_KEY_TRANSFORM_MAX
};

enum GsKeyAnimType {
    GS_KEY_ANIM_TRANSLATE,
    GS_KEY_ANIM_ROTATE_X,
    GS_KEY_ANIM_ROTATE_Y,
    GS_KEY_ANIM_ROTATE_Z,
    GS_KEY_ANIM_SCALE
};

enum GsGradationMode {
    GS_GRADATION_A,
    GS_GRADATION_B
};

struct tagGsFilePrimKeyFrame {
    u8 mReserved0[4];
    u32 mTime;
    u8 mReserved1[8];
    GSvec mTransform[GS_KEY_TRANSFORM_MAX];
    u8 mColor[4];
    f32 mRadius[2];
    u8 mReservedAngle[8];
    f32 mAngle[2];
    f32 mTexScale[4][2];
    f32 mTexOffset[4][2];
    u8 mTexColor[4][4];
    u8 mTexColorLow[4][4];
    u8 mTransformCurveType[GS_KEY_TRANSFORM_MAX][3];
    u8 mColorCurveType[4];
    u8 mRadiusCurveType[2];
    u8 mReserved2[2];
    u8 mAngleCurveType[2];
    u8 mTexScaleCurveType[4][2];
    u8 mTexOffsetCurveType[4][2];
    u8 mTexColorCurveType[4][4];
    u8 mTexColorLowCurveType[4][4];
    u8 mReserved3[2];
    const f32* mTransformCurve[GS_KEY_TRANSFORM_MAX][3];
    const f32* mColorCurve[4];
    const f32* mRadiusCurve[2];
    u8 mReserved4[8];
    const f32* mAngleCurve[2];
    const f32* mTexScaleCurve[4][2];
    const f32* mTexOffsetCurve[4][2];
    const f32* mTexColorCurve[4][4];
    const f32* mTexColorLowCurve[4][4];
    u16 mDeformUCount;
    u16 mDeformVCount;
    const f32* mDeformU;
    const f32* mDeformV;
    u16 mTwistCount;
    const f32* mTwist;
    u8 mReserved5[12];
    u8 mGradationSelect;
    u8 mReserved6[3];
    u16 mGradationCountA;
    u16 mGradationCountB;
    const tagGScol4ub* mGradationA;
    const tagGScol4ub* mGradationB;
};

struct tagGsFilePrim {
    u8 mReserved0[4];
    u16 mObjectIndex;
    u16 mKeyFrameCount;
    u8 mReserved1[6];
    u8 mEnableRadius;
    u8 mReserved2;
    u8 mEnableShowAngle;
    u8 mEnableTwist;
    u8 mTwistTarget;
    u8 mVertexColorMode;
    u8 mAlphaSource;
    u8 mEnableDeformAnim;
    u8 mDeformTarget;
    u8 mReserved3;
    u8 mTexTransformAnim[4];
    u8 mTexColorAnim[4];
    u8 mReserved4[24];
    f32 mTransformWeight[GS_KEY_TRANSFORM_MAX];
    f32 mRadiusWeight;
    f32 mAngleWeight;
    f32 mTexOffsetWeight;
    f32 mTexScaleWeight;
};

class GsKeyObject {
    friend class GsShapeRender;

public:
    int GetShapeMatrix(GSmtx* mtx, GSmtx* work, const tagGsFilePrimObjectEntry* entry,
                       u8 animCount, const u8* animTypes,
                       const tagGsFilePrimKeyFrame* cur, const tagGsFilePrimKeyFrame* next,
                       f32 time) const;
    int GetGradationParameter(u8* gradationSelectOut, tagGScol4ub* colors,
                              const tagGsFilePrimKeyFrame* cur,
                              const tagGsFilePrimKeyFrame* next, f32 time) const;
    int GetTwistParameter(f32* out, const tagGsFilePrimKeyFrame* cur,
                          const tagGsFilePrimKeyFrame* next, f32 time) const;
    int GetDeformParameterV(f32* out, const tagGsFilePrimKeyFrame* cur,
                            const tagGsFilePrimKeyFrame* next, f32 time) const;
    int GetDeformParameterU(f32* out, const tagGsFilePrimKeyFrame* cur,
                            const tagGsFilePrimKeyFrame* next, f32 time) const;
    int GetLinearParameterV(f32* out, const tagGsFilePrimKeyFrame* cur);
    int GetLinearParameterU(f32* out, const tagGsFilePrimKeyFrame* cur);
    tagGScol4ub GetTextureColorLow(const tagGsFilePrimKeyFrame* cur,
                                   const tagGsFilePrimKeyFrame* next, f32 time,
                                   u32 texNo) const;
    tagGScol4ub GetTextureColor(const tagGsFilePrimKeyFrame* cur,
                                const tagGsFilePrimKeyFrame* next, f32 time,
                                u32 texNo) const;
    GSvec2 GetTextureOffset(const tagGsFilePrimKeyFrame* cur,
                            const tagGsFilePrimKeyFrame* next, f32 time, u32 texNo) const;
    GSvec2 GetTextureScale(const tagGsFilePrimKeyFrame* cur,
                           const tagGsFilePrimKeyFrame* next, f32 time, u32 texNo) const;
    int GetShapeShowAngle(f32* angle, f32* angleRate, const tagGsFilePrimKeyFrame* cur,
                          const tagGsFilePrimKeyFrame* next, f32 time) const;
    int GetShapeRadius(f32* radius, f32* radiusRate, const tagGsFilePrimKeyFrame* cur,
                       const tagGsFilePrimKeyFrame* next, f32 time) const;
    f32 GetShapeColorAlpha(const tagGsFilePrimKeyFrame* cur,
                           const tagGsFilePrimKeyFrame* next, f32 time) const;
    tagGScol4ub GetShapeColor(const tagGsFilePrimKeyFrame* cur,
                              const tagGsFilePrimKeyFrame* next, f32 time) const;
    u8 GetFrameInterval(u32 frame, tagGsFilePrimKeyFrame*& cur,
                         tagGsFilePrimKeyFrame*& next, f32& fraction);

private:
    inline void InterpolateRadius(f32* radius, f32* radiusRate,
                                  const tagGsFilePrimKeyFrame* cur,
                                  const tagGsFilePrimKeyFrame* next, f32 time, f32 invTime) const;
    void GetKeyVector(GSvec* out, GsKeyTransform kind, const tagGsFilePrimKeyFrame* cur,
                      const tagGsFilePrimKeyFrame* next, f32 time, f32 invTime) const;

    tagGsFilePrim* mFilePrim;
    tagGsFilePrimKeyFrame** mKeyFrames;
    u8 mVisible;
    u8 mReserved0[3];
    GSmtx mTextureMatrices[4];
    GSmtx mMatrix;
    GSmtx mWorkMatrix;
};

class GsShapeObject {
    friend class GsShapeRender;

public:
    u8 CreateShapeDrawBuffer(s16 index);
    u8 FreeShapeDrawBuffer(s16 index);
    void MakeShapeGfxDL();
    void CallDisplayListShape(GSgfxLayer* layer, s16 instance, u8 currentBuffer);
    void MakeMatrixBillboard(GSmtx* matrix, f32 near);
    void RefractTextureCoord(f32 offsetX, f32 offsetY, GSmtx* work, GSmtx* matrix,
                             GSmtx* shapeMatrix, f32 near);
    void SetStateMode(GSgfxLayer* layer);
    void SetStateTexture(GSgfxLayer* layer, GsShapeTexture* textures,
                         GStexture* blendTexture);
    void SetVertexColorAlpha(int alphaSource, int stateMode, f32 alpha, bool update);
    void SetVertexColorGradation(u8 gradationSelect, const tagGScol4ub* gradation,
                                 int stateMode, f32 alpha, bool update);
    void SetVertexColorSpecify(const tagGScol4ub& color, bool update);
    void ShadeVertexColor(GSmtx* work, GSmtx* matrix, GSmtx* shapeMatrix, f32 near,
                          bool radiusEnable);

private:
    struct GsShapeTextureColor {
        tagGScol4ub mColor;
        tagGScol4ub mLowColor;
    };

    tagGsFilePrimObjectEntry *mEntry;
    GSgfxVF mVertexFormat;
    GSvec *mDrawPositions;
    tagGScol4ub *mDrawColors;
    GSvec2 *mDrawTexCoords[4];
    u8 mLayerCount;
    GsShapeTextureColor mTextureColors[2];
    GSmtx mShapeMatrix;
    GSgfxDL *mDisplayList;
    void *mInstanceBuffer[256];
};

#endif
