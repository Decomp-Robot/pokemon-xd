#ifndef GS_PARTICLE_PARTICLE_H
#define GS_PARTICLE_PARTICLE_H

#include <types.h>
#include <GSvec.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/mtx.h>

#define PS_PI 3.14159265358979323846

typedef struct GSvec GSvec;

#ifdef __cplusplus
#include <GSgfx.h>
#include <GScamera.h>
#endif
struct GSgfxProjectionState;
struct _GScamera;
typedef struct _GScamera _GScamera;
struct _HSD_CObj;
typedef struct _HSD_CObj _HSD_CObj;
struct _HSD_JObj;
typedef struct _HSD_JObj _HSD_JObj;

static const int PS_NUM_BANK = 64;
static const int PS_NUM_LINK = 16;
static const int PS_NUM_PARTICLE_LINK = 8;
static const int PS_NUM_POINT_JOBJ = 8;
static const int PS_ALPHA_COMPARE_SHIFT = 3;
static const int PS_ALPHA_OP_SHIFT = 6;
static const u8 PS_PALETTE_AUTO = 255;
static const u8 PS_COLOR_MAX = 255;
static const int PS_COLOR_DELTA_SCALE = 2;

enum psParticleFlags {
    PS_FLAG_GRAVITY = 0x00000001U,
    PS_FLAG_VELOCITY_MULTIPLIER = 0x00000002U,
    PS_FLAG_TORNADO_MOTION = 0x00000004U,
    PS_FLAG_Z_WRITE = 0x00000008U,
    PS_FLAG_SHARED_PALETTE = 0x00000010U,
    PS_FLAG_TEX_MIRROR_S = 0x00000020U,
    PS_FLAG_TEX_MIRROR_T = 0x00000040U,
    PS_FLAG_TEV_TEXTURE_BLEND = 0x00000080U,
    PS_FLAG_TEX_NEAREST = 0x00000200U,
    PS_FLAG_TEV_TEXTURE = 0x00000400U,
    PS_FLAG_PAUSED = 0x00000800U,
    PS_FLAG_POINT_JOBJ = 0x00008000U,
    PS_FLAG_FORM_FLIP_U = 0x00040000U,
    PS_FLAG_FORM_FLIP_V = 0x00080000U,
    PS_FLAG_TEV_RASTER_COLOR = 0x00100000U,
    PS_FLAG_ALIGN_VELOCITY = 0x00200000U,
    PS_FLAG_FOG = 0x01000000U,
    PS_FLAG_NO_Z_TEST = 0x10000000U,
    PS_FLAG_HIDDEN = 0x20000000U,
    PS_FLAG_DRAW_POINT = 0x40000000U,
    PS_FLAG_TEV_C2 = 0x80000000U
};

static const int PS_Z_WRITE_SHIFT = 3;
static const u32 PS_POINT_JOBJ_INDEX_MASK = 0x00007000U;
static const int PS_POINT_JOBJ_INDEX_SHIFT = 12;
static const u32 PS_SORT_ORDER_MASK = 0x0E000000U;
static const int PS_SORT_ORDER_SHIFT = 25;
static const int PS_SORT_ORDER_COUNT = 8;
static const int PS_GENERATOR_LIST_GROUP_SHIFT = 16;
static const int PS_INTERP_FRAC_BITS = 16;

enum psBlendMode {
    PS_BLEND_ALPHA,
    PS_BLEND_ADD,
    PS_BLEND_SUBTRACT,
    PS_BLEND_MULTIPLY
};

static const u32 PS_BLEND_MODE_MASK = 0x3;
static const int PS_BLEND_MODE_SHIFT = 22;

struct _psAppSRT;

typedef struct _psIntensityAlpha {
    u8 intensity;
    u8 alpha;
} _psIntensityAlpha;

typedef struct _psParticle _psParticle;
struct _psParticle {
    _psParticle *next;
    u32 flags;
    u8 mBank;
    u8 mTexGroup;
    u8 mTextureIndex;
    u8 mPaletteIndex;
    u16 mSizeFrames;
    u16 mColorDuration;
    u16 mEnvColorDuration;
    GXColor mColor;
    GXColor mEnvColor;
    u16 mCommandDelay;
    u8 mLoopCount;
    u8 linkNo;
    u16 familyID;
    const u8 *mCommandStream;
    u16 mCommandOffset;
    u16 mReturnOffset;
    u16 mLoopOffset;
    u16 mNumFrames;
    GSvec mVelocity;
    f32 mGravity;
    f32 mVelocityMultiplier;
    GSvec mPosition;
    f32 mSize;
    f32 mRotation;
    u16 mAlphaDuration;
    u8 mAlphaCompare;
    u8 mAlphaRef0;
    u8 mAlphaRef1;
    u8 mPointIndexBase;
    u16 mTevBlendDuration;
    u16 mChannelBlendDuration;
    u16 mRotationFrames;
    f32 mTargetSize;
    f32 mRotationTargetOrVelocity;
    f32 mAngularAccel;
    u16 mColorFrames;
    u16 mEnvColorFrames;
    GXColor mTargetColor;
    GXColor mTargetEnvColor;
    u16 mTevBlendFrames;
    u16 mChannelBlendFrames;
    u16 mAlphaFrames;
    u8 mTargetAlphaRef[2];
    _psIntensityAlpha mTevBlend;
    _psIntensityAlpha mChannelBlend;
    _psIntensityAlpha mTargetTevBlend;
    _psIntensityAlpha mTargetChannelBlend;
    f32 mAlphaScale;
    struct _psGenerator *mGenerator;
    struct _psAppSRT *appSRT;
};

enum psEmissionShape {
    PS_EMIT_RADIAL,
    PS_EMIT_LINE,
    PS_EMIT_TORNADO,
    PS_EMIT_DISK_RADIAL_SPEED,
    PS_EMIT_DISK,
    PS_EMIT_BOX,
    PS_EMIT_CONE,
    PS_EMIT_CYLINDER,
    PS_EMIT_SPHERE
};

typedef struct _psCommandList {
    u16 mType;
    u16 mTexGroup;
    u16 mRemainFrames;
    u16 mParticleLife;
    u32 mFlags;
    f32 mGravity;
    f32 mVelocityMultiplier;
    Vec mVelocity;
    f32 radius;
    f32 mSpread;
    f32 mRate;
    f32 mSize;
    union {
        struct {
            f32 azimuthStart;
            f32 azimuthEnd;
            f32 height;
        } radial;
        Vec line;
        Vec boxDimensions;
        struct {
            f32 polarRange;
            f32 secondaryParameter;
        } sphere;
    } mEmission;
    u8 commands[1];
} _psCommandList;

static const u16 PS_TEX_SHARED_PALETTE = 0x0001;

enum psDataBankVersion {
    PS_BANK_WHOLE = 0,
    PS_BANK_RANGE_64 = 64,
    PS_BANK_RANGE_65,
    PS_BANK_RANGE_66,
    PS_BANK_RANGE_67
};

typedef struct _psTexGroup {
    u32 mNumImages;
    u32 mTexFormat;
    GXTlutFmt mTlutFormat;
    u32 mWidth;
    u32 mHeight;
    u16 mNumPalettes;
    u16 mFlags;
    void *mEntries[1];
} _psTexGroup;

typedef struct _psFormPrimitive {
    u8 primitive;
    u8 numVertices;
    u8 unused[2];
} _psFormPrimitive;

typedef struct _psFormUV {
    f32 u;
    f32 v;
} _psFormUV;

typedef struct _psForm {
    u32 numPrimitives;
} _psForm;

typedef struct _psFormGroup {
    u32 mNumEntries;
    _psForm *mEntries[1];
} _psFormGroup;

typedef struct _psParticleData {
    u32 mNumTexGroups;
    _psTexGroup *mTexGroups[1];
} _psParticleData;

typedef struct _psFormData {
    u32 mNumFormGroups;
    _psFormGroup *mFormGroups[1];
} _psFormData;

typedef struct _psDataBank {
    u16 mVersion;
    union {
        struct {
            s32 count;
            _psCommandList *lists[1];
        } whole;
        struct {
            s32 firstList;
            s32 count;
            _psCommandList *lists[1];
        } range;
    } commands;
} _psDataBank;

typedef union _psEmission {
    struct {
        f32 azimuthStart;
        f32 azimuthEnd;
        f32 height;
    } radial;
    Vec line;
    f32 axialSpeed;
    struct {
        Vec dimensions;
        f32 basis[3][3];
    } box;
    struct {
        f32 radialVelocity;
        f32 velocityElevation;
        f32 polarRange;
        f32 velocityAzimuth;
        f32 secondaryParameter;
    } sphere;
} _psEmission;

typedef struct _psGenerator _psGenerator;
struct _psGenerator {
    _psGenerator *next;
    u32 flags;
    f32 mRate;
    f32 mCredit;
    u16 mRemainFrames;
    u16 mType;
    u8 mBankID;
    u8 mListGroup;
    u8 mTexGroup;
    u8 mKeepOnExpire;
    u16 mFamilyID;
    u16 mParticleLife;
    const u8 *mCommands;
    GSvec mPosition;
    GSvec mVelocity;
    f32 mGravity;
    f32 mVelocityMultiplier;
    f32 mSize;
    f32 mEmissionRadius;
    f32 mSpread;
    u32 mNumChildParticles;
    struct _psAppSRT *mAppSRT;
    _psEmission mEmission;
    u16 mBoxFaceAxes;
    _GScamera *mCamera;
    u16 mOptionFlags;
    u16 mIndex;
    GSvec mRotation;
    GSvec mScale;
    _HSD_JObj *mJObj;
    GSvec mEmissionScale;
};

enum psGeneratorOption {
    PS_OPTION_CHILD_GENS_ATTACHED = 0x0001,
    PS_OPTION_JOINT_SYNC_DISABLED = 0x0002,
    PS_OPTION_VELOCITY_ROTATION_IN_LOCAL = 0x0004,
    PS_OPTION_OFFSET_ROTATION_IN_LOCAL = 0x0008,
    PS_OPTION_OFFSET_ROTATION_IN_LOCAL_MODE = 0x0010,
    PS_OPTION_PARTICLE_TEX_SCALING = 0x0020,
    PS_OPTION_TORNADO_SCALING = 0x0040,
    PS_OPTION_TORNADO_VELOCITY_SCALING = 0x0080,
    PS_OPTION_NODE_SCALING = 0x0100,
    PS_OPTION_RANDOM_VELOCITY_SCALING = 0x0200,
    PS_OPTION_DYNAMICS_SCALING = 0x1000
};

enum psGeneratorTypeFlags {
    PS_EMISSION_SHAPE_MASK = 0xF,
    PS_TYPE_KILL_CHILDREN = 0x0080,
    PS_TYPE_CREATE_APPSRT = 0x0800,
    PS_TYPE_GEN_POS_UPDATE_LATCHED = 0x1000,
    PS_TYPE_APPSRT_CAMERA_RELATIVE_DISABLED = 0x2000,
    PS_TYPE_APPSRT_MASK = PS_TYPE_CREATE_APPSRT | PS_TYPE_GEN_POS_UPDATE_LATCHED |
                          PS_TYPE_APPSRT_CAMERA_RELATIVE_DISABLED
};

#ifdef __cplusplus
extern "C" {
#endif

extern _psGenerator *activeGenerator;

extern u16 g_ps_token;
extern u16 numPeakPSAppSRT;
extern u16 numPeakGenerators;
extern u16 numPeakParticles;
extern u16 numActivePSAppSRT;
extern u16 numActiveGenerators;
extern u16 numActiveParticles;

extern _HSD_JObj *psPointJObj[PS_NUM_POINT_JOBJ];
extern s32 psNumCmdList[PS_NUM_BANK];
extern u32 psNumTexGroup[PS_NUM_BANK];
extern _psCommandList **psCmdListArray[PS_NUM_BANK];
extern _psTexGroup **psTexGroupArray[PS_NUM_BANK];
extern _psFormGroup **psFormGroupArray[PS_NUM_BANK];
extern const s32 *ptclref[PS_NUM_BANK];

_psParticle *particleSort(int linkNo, _psParticle **zWriteHead, _psParticle **xluHead);
_psParticle *_psListGetFirst(int linkNo);
void _psListDelete(_psParticle *pp, _psParticle *parent);
_psParticle *_psListNew(_psParticle *parent, int linkNo);
void _psListClear(void);
int _psLinkInit(int count);

void psInitDataBank(int bankID, _psDataBank *dataBank,
                    _psParticleData *particleData, const s32 *commandRemap,
                    _psFormData *formData);
void psInitDataBankLocate(_psDataBank *dataBank,
                          _psParticleData *particleData,
                          _psFormData *formData);
void psRemoveParticle(void);
void psKillAllParticle(void);
void psInitParticle(u32 count);
void psInitGenerator(u32 count);
_psGenerator *psCreateGeneratorID(int listGroup, int bankID, int commandIndex);
void psKillGenerator(_psGenerator *gen);
void psKillGeneratorID(u16 familyID);
void psKillAllGenerator(void);
void psRemoveGenerator(void);
f32 generateParticle(_psGenerator *gen);
u16 psGetNewIDNum(void);
_psParticle *psInterpretParticle0(_psParticle *particle, _psParticle *previous);
void genPosUpdate(_psGenerator *gen);
void psKillGeneratorChild(_psGenerator *gen);
void psKillFamily(u16 familyID, int listGroup);
void psDeletePntJObjwithParticle(_psParticle *particle);
u32 psGetGeneratorChildMaxLife(_psGenerator *gen);
u32 psGetParticleChildCount(_psGenerator *gen);
_GScamera *psGeneratorGetCamera(_psGenerator *generator);
void psGeneratorSetCamera(_psGenerator *gen, _GScamera *camera);
void psSetParticleVisibility(_psGenerator *gen, u8 visible);
void psSetRandomVelocityScaling(_psGenerator *gen, u8 enable);
void psSetNodeScaling(_psGenerator *gen, u8 enable);
void psSetTornadoScaling(_psGenerator *gen, u8 enable, u8 mode);
void psSetParticleTexScaling(_psGenerator *gen, u8 enable);
void psSetOffsetRotationInLocal(_psGenerator *gen, u8 enable, u8 mode);
void psSetVelocityRotationInLocal(_psGenerator *gen, u8 enable);
void psSetGeneratorAngleRadiusScale(_psGenerator *gen, f32 *scale, u8 scaleDynamics);
void psLinkChildGensToJObj(_psGenerator *gen, _HSD_JObj *jobj);
void psUnlinkChildGensFromJObj(_psGenerator *gen);
void psSetBillboardCamera(_HSD_CObj *cobj);
void psInterpretParticles(u32 listGroupMask);
void psExecGenerator(u32 listGroupMask);
void psDispBeginFrame(void);
s32 psDispHasRenderData(u32 group);
void psSetupTev(_psParticle *particle);
void psSetupTevInvalidState(void);
void psSetupTevCommon(void);
void setupTevReg(_psParticle *particle);
void setupChanReg(_psParticle *particle);
extern GXColor prevColorMat;
extern GXColor prevColorEnv;
extern GXColor prevColorPrim;
extern GXColor prevChanAmb;
extern GXColor prevChanMat;
extern u8 psDispFrameCounter;

enum GSParticleDispGroup {
    GS_PARTICLE_DISP_GROUP_0 = 1,
    GS_PARTICLE_DISP_GROUP_1 = 2,
};
enum GSParticleDispMode {
    GS_PARTICLE_DISP_MODE_Z = 1,
    GS_PARTICLE_DISP_MODE_PLAIN = 2,
};
void psDispSetProjection(const struct GSgfxProjectionState *projection);
void psDispParticles(u32 group, enum GSParticleDispMode mode, _GScamera *camera);
void psSetToken(u16 token);
void psSetPointJObjNodup(_HSD_JObj *jobj, int id);
void psSetPointJObj(int id, _HSD_JObj *jobj);

_psParticle *psGenerateParticle(int linkNo, u32 bankID, u32 reserved,
                                u32 flags, u32 texGroupID, const u8 *command,
                                u32 particleLife, BOOL addSharedPaletteFlag,
                                f32 x, f32 y, f32 z, f32 vx, f32 vy, f32 vz,
                                f32 size, f32 gravity,
                                f32 velocityMultiplier,
                                _psGenerator *generator);
_psParticle *psGenerateParticleID0(_psParticle *previous, int linkNo,
                                   int bankID, int index, BOOL interpret);
_psParticle *psGenerateParticle0(_psParticle *previous, int linkNo, u32 bankID,
                                 u32 reservedGroupData, u32 reserved, u32 flags,
                                 u32 texGroupID, const u8 *command,
                                 f32 x, f32 y, f32 z, f32 vx, f32 vy, f32 vz,
                                 f32 size, f32 gravity,
                                 u32 particleLife, f32 velocityMultiplier,
                                 BOOL addSharedPaletteFlag,
                                 _psGenerator *generator, BOOL interpret);

#ifdef __cplusplus
}
#endif

#endif
