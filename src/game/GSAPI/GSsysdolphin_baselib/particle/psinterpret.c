#include <GSAPI/GSsysdolphin_baselib/particle/particle.h>
#include <GSAPI/GSsysdolphin_baselib/particle/psappsrt.h>
#include <hsd/jobj.h>
#include <hsd/assert.h>
#include <hsd/mtx.h>
#include <hsdRandom.h>
#include <limits.h>
#include <math.h>
#include <libc/float.h>

#define PS_MIN_VELOCITY_MAGNITUDE 1e-10f
#define PS_PERCENT_SCALE 100.0f
#define PS_SKIP_CURRENT_PARTICLE_LIST (1U << PS_GENERATOR_LIST_GROUP_SHIFT)
#define PS_FLIP_CLEAR_PROBABILITY 0.5f
#define PS_EXPIRE_AT_LIFETIME_CHECK 1

enum psOpcode {
    PS_CMD_WAIT,
    PS_CMD_WAIT_TEXTURE = 64,
    PS_CMD_SET_POSITION = 128,
    PS_CMD_ADD_POSITION = 136,
    PS_CMD_SET_VELOCITY = 144,
    PS_CMD_ADD_VELOCITY = 152,
    PS_CMD_SET_SIZE = 160,
    PS_CMD_DISABLE_TEXTURE,
    PS_CMD_SET_GRAVITY,
    PS_CMD_SET_VELOCITY_MULTIPLIER,
    PS_CMD_SPAWN_PARTICLE,
    PS_CMD_SPAWN_GENERATOR,
    PS_CMD_RANDOM_LIFETIME,
    PS_CMD_RANDOM_END,
    PS_CMD_RANDOM_OFFSET,
    PS_CMD_RANDOM_DIRECTION,
    PS_CMD_SPAWN_RANDOM_PARTICLE,
    PS_CMD_SCALE_VELOCITY,
    PS_CMD_RANDOM_SIZE,
    PS_CMD_ENABLE_TEXTURE_BLEND,
    PS_CMD_TEXTURE_NORMAL,
    PS_CMD_TEXTURE_MIRROR_S,
    PS_CMD_TEXTURE_MIRROR_T,
    PS_CMD_TEXTURE_MIRROR_ST,
    PS_CMD_DETACH_SRT,
    PS_CMD_ALPHA_COMPARE,
    PS_CMD_TEXTURE_FILTER_NEAREST,
    PS_CMD_TEXTURE_FILTER_LINEAR,
    PS_CMD_ADD_ROTATION,
    PS_CMD_AIM_AT_JOINT,
    PS_CMD_JOINT_FORCE,
    PS_CMD_SPAWN_WITH_VELOCITY,
    PS_CMD_RANDOMIZE_COLOR,
    PS_CMD_RANDOMIZE_ENV_COLOR,
    PS_CMD_RANDOM_TEXTURE,
    PS_CMD_RANDOM_SPEED,
    PS_CMD_SCALE_VELOCITY_AXES,
    PS_CMD_SET_POINT_JOINT,
    PS_CMD_SET_COLOR,
    PS_CMD_SET_ENV_COLOR = 208,
    PS_CMD_RANDOMIZE_COLORS = 224,
    PS_CMD_ENABLE_Z_WRITE = 226,
    PS_CMD_SET_PALETTE,
    PS_CMD_FLIP_S,
    PS_CMD_FLIP_T,
    PS_CMD_ENABLE_VELOCITY_ALIGNMENT,
    PS_CMD_DISABLE_VELOCITY_ALIGNMENT,
    PS_CMD_SET_ALPHA_SCALE,
    PS_CMD_RANDOMIZE_CHANNELS,
    PS_CMD_SET_TEVREG2_INTENSITY_ALPHA,
    PS_CMD_SET_CHANNEL_AMBIENT_INTENSITY_ALPHA,
    PS_CMD_ADD_RANDOM_ROTATION = 237,
    PS_CMD_SPAWN_SORTED_GENERATOR = 239,
    PS_CMD_SPAWN_SORTED_GENERATOR_REF,
    PS_CMD_SPAWN_PARTICLE_REF,
    PS_CMD_SPAWN_WITH_VELOCITY_REF,
    PS_CMD_ANGULAR_ACCEL,
    PS_CMD_RANDOM_DIRECTION_GEN_BASE,
    PS_CMD_DISABLE_APPSRT_CAMERA_RELATIVE,
    PS_CMD_UPDATE_GENERATOR_POSITION_ONCE,
    PS_CMD_DISABLE_Z_TEST,
    PS_CMD_LOOP_BEGIN = 250,
    PS_CMD_LOOP_END,
    PS_CMD_MARK,
    PS_CMD_RETURN,
    PS_CMD_END,
    PS_CMD_END_ALT
};

enum psFlagMode {
    PS_FLAG_CLEAR,
    PS_FLAG_SET,
    PS_FLAG_TOGGLE,
    PS_FLAG_RANDOMIZE
};

#define PS_OPCODE_BIT 0x80
#define PS_WAIT_MASK 0x1F
#define PS_WAIT_EXTENDED 0x20
#define PS_WAIT_CLASS_MASK 0xC0
#define PS_TIME_MASK 0x7F
#define PS_TIME_EXTENDED 0x80
#define PS_VECTOR_CMD_MASK 0xF8
#define PS_COLOR_CMD_MASK 0xF0
#define PS_FLAG_MODE_MASK 0x03

enum psVectorMask {
    PS_AXIS_X = 0x01,
    PS_AXIS_Y = 0x02,
    PS_AXIS_Z = 0x04
};

enum psColorMask {
    PS_RED = 0x01,
    PS_GREEN = 0x02,
    PS_BLUE = 0x04,
    PS_ALPHA = 0x08,
    PS_PRIMARY_COLOR = 0x10,
    PS_ENV_COLOR = 0x20
};

#define PS_BLEND_INTENSITY 0x01
#define PS_BLEND_ALPHA_CHANNEL 0x08

typedef union {
    u8 bytes[sizeof(f32)];
    f32 value;
} ByteToFloat;

static ByteToFloat BYTEF32;

_psParticle *_psListGetNext(_psParticle *particle);
u8 U8ClampAdd(u8 value, f32 delta);
void HSD_MTXSRT(Mtx m, Vec *scale, Vec *rotation, Vec *translation, Vec *parent_scale);
void psCopyGeneratorData(_psGenerator *dst, _psGenerator *src);
void psApplyOffsetLocalRotation(_psParticle *particle, Vec *vec);
void psApplyVelocityLocalRotation(_psParticle *particle);
BOOL applyForceJObj(_psParticle *particle, _HSD_JObj *jobj, f32 force, f32 radius);
void setVelToJObj(_psParticle *particle, _HSD_JObj *jobj);
void modifyDir(_psParticle *particle, f32 angle);
void modifyDirGenBase(_psParticle *particle, f32 angle, f32 offsetX, f32 offsetY, f32 offsetZ);
u8 *getTime(u8 *data, u16 *time);
u8 *getFloat(u8 *data, f32 *out);

static inline f32 psSin(f32 x)
{
    return sin(x);
}

static inline f32 psCos(f32 x)
{
    return cos(x);
}

void psInterpretParticles(u32 listGroupMask)
{
    _psParticle *particle;
    _psParticle *next;
    _psParticle *lastPP;
    _psParticle *result;
    s32 i;

    for (i = 0; i < PS_NUM_LINK; i++, listGroupMask >>= 1) {
        if (!(listGroupMask & PS_SKIP_CURRENT_PARTICLE_LIST)) {
            lastPP = NULL;
            for (particle = _psListGetFirst(i); particle != NULL; particle = next) {
                next = particle->next;
                result = psInterpretParticle0(particle, lastPP);
                if (next != NULL) {
                    if (particle->next == next) {
                        lastPP = particle;
                    } else if (result != next) {
                        lastPP = result;
                        while (lastPP->next != next) {
                            HSD_ASSERTLINE(2094, lastPP);
                            lastPP = lastPP->next;
                        }
                    }
                }
            }
        }
    }
}

_psParticle *psInterpretParticle0(_psParticle *particle, _psParticle *previous)
{
    _psGenerator *generator;
    Vec position;
    Vec positionOffset;
    Vec velocity;
    Vec velocityOffset;
    Vec randomPosition;
    u8 *stream;
    u8 cmd;
    u16 delay;
    s32 ratio;

    if (particle->flags & PS_FLAG_PAUSED) {
        return _psListGetNext(particle);
    }
    if (particle->mSizeFrames != 0) {
        particle->mSize +=
            (particle->mTargetSize - particle->mSize) / particle->mSizeFrames;
        particle->mSizeFrames--;
    }
    if (particle->mColorDuration != 0) {
        particle->mColorFrames--;
        if (particle->mColorFrames == 0) {
            particle->mColorDuration = 0;
            particle->mColor.r = particle->mTargetColor.r;
            particle->mColor.g = particle->mTargetColor.g;
            particle->mColor.b = particle->mTargetColor.b;
            particle->mColor.a = particle->mTargetColor.a;
        }
    }
    if (particle->mEnvColorDuration != 0) {
        particle->mEnvColorFrames--;
        if (particle->mEnvColorFrames == 0) {
            particle->mEnvColorDuration = 0;
            particle->mEnvColor.r = particle->mTargetEnvColor.r;
            particle->mEnvColor.g = particle->mTargetEnvColor.g;
            particle->mEnvColor.b = particle->mTargetEnvColor.b;
            particle->mEnvColor.a = particle->mTargetEnvColor.a;
        }
    }
    if (particle->mTevBlendDuration != 0) {
        particle->mTevBlendFrames--;
        if (particle->mTevBlendFrames == 0) {
            particle->mTevBlendDuration = 0;
            particle->mTevBlend.intensity = particle->mTargetTevBlend.intensity;
            particle->mTevBlend.alpha = particle->mTargetTevBlend.alpha;
        }
    }
    if (particle->mChannelBlendDuration != 0) {
        particle->mChannelBlendFrames--;
        if (particle->mChannelBlendFrames == 0) {
            particle->mChannelBlendDuration = 0;
            particle->mChannelBlend.intensity = particle->mTargetChannelBlend.intensity;
            particle->mChannelBlend.alpha = particle->mTargetChannelBlend.alpha;
        }
    }
    if (particle->mAlphaDuration != 0) {
        particle->mAlphaFrames--;
        if (particle->mAlphaFrames == 0) {
            particle->mAlphaDuration = 0;
            particle->mAlphaRef0 = particle->mTargetAlphaRef[0];
            particle->mAlphaRef1 = particle->mTargetAlphaRef[1];
        }
    }
    if (particle->mRotationFrames != 0) {
        if (particle->mAngularAccel) {
            particle->mRotation += particle->mRotationTargetOrVelocity;
            if (particle->mRotationTargetOrVelocity >= 0.0f) {
                particle->mRotationTargetOrVelocity += particle->mAngularAccel;
            } else {
                particle->mRotationTargetOrVelocity -= particle->mAngularAccel;
            }
            if (--particle->mRotationFrames == 0) {
                particle->mAngularAccel = 0.0f;
                particle->mRotationTargetOrVelocity = 0.0f;
            }
        } else {
            particle->mRotation +=
                (particle->mRotationTargetOrVelocity - particle->mRotation) /
                particle->mRotationFrames;
            particle->mRotationFrames--;
        }
    }
    if (particle->mCommandDelay != 0) {
        if (--particle->mCommandDelay == 0) {
            stream = (u8 *)particle->mCommandStream + particle->mCommandOffset;
            do {
                cmd = *stream++;
                if (cmd < PS_OPCODE_BIT) {
                    delay = cmd & PS_WAIT_MASK;
                    if (cmd & PS_WAIT_EXTENDED) {
                        delay = (delay << CHAR_BIT) + *stream++;
                    }
                    switch ((enum psOpcode)(cmd & PS_WAIT_CLASS_MASK)) {
                    case PS_CMD_WAIT_TEXTURE: {
                        _psTexGroup *texGroup;

                        particle->mTextureIndex = *stream++;
                        texGroup = psTexGroupArray[particle->mBank][particle->mTexGroup];
                        if (texGroup != NULL && texGroup->mEntries != NULL &&
                            texGroup->mEntries[particle->mTextureIndex] != NULL) {
                            particle->flags |= PS_FLAG_TEV_TEXTURE;
                        }
                        break;
                    }
                    case PS_CMD_WAIT:
                    default:
                        break;
                    }
                } else {
                    f32 operand;
                    f32 secondOperand;
                    u8 opcode;
                    u32 sortOrder;

                    opcode = cmd & PS_VECTOR_CMD_MASK;
                    delay = 0;
                    if (opcode > PS_CMD_ADD_VELOCITY) {
                        opcode = cmd & PS_COLOR_CMD_MASK;
                        if (opcode != PS_CMD_SET_COLOR && opcode != PS_CMD_SET_ENV_COLOR) {
                            opcode = cmd;
                        }
                    }
                    switch ((enum psOpcode)opcode) {
                    case PS_CMD_SET_POSITION:
                        if (cmd & PS_AXIS_X) {
                            stream = getFloat(stream, &operand);
                            position.x = operand;
                        } else {
                            position.x = 0.0f;
                        }
                        if (cmd & PS_AXIS_Y) {
                            stream = getFloat(stream, &operand);
                            position.y = operand;
                        } else {
                            position.y = 0.0f;
                        }
                        if (cmd & PS_AXIS_Z) {
                            stream = getFloat(stream, &operand);
                            position.z = operand;
                        } else {
                            position.z = 0.0f;
                        }
                        psApplyOffsetLocalRotation(particle, &position);
                        particle->mPosition.x = position.x;
                        particle->mPosition.y = position.y;
                        particle->mPosition.z = position.z;
                        break;
                    case PS_CMD_ADD_POSITION:
                        if (cmd & PS_AXIS_X) {
                            stream = getFloat(stream, &operand);
                            positionOffset.x = operand;
                        } else {
                            positionOffset.x = 0.0f;
                        }
                        if (cmd & PS_AXIS_Y) {
                            stream = getFloat(stream, &operand);
                            positionOffset.y = operand;
                        } else {
                            positionOffset.y = 0.0f;
                        }
                        if (cmd & PS_AXIS_Z) {
                            stream = getFloat(stream, &operand);
                            positionOffset.z = operand;
                        } else {
                            positionOffset.z = 0.0f;
                        }
                        psApplyOffsetLocalRotation(particle, &positionOffset);
                        particle->mPosition.x += positionOffset.x;
                        particle->mPosition.y += positionOffset.y;
                        particle->mPosition.z += positionOffset.z;
                        break;
                    case PS_CMD_SET_VELOCITY:
                        if (cmd & PS_AXIS_X) {
                            stream = getFloat(stream, &operand);
                            velocity.x = operand;
                        } else {
                            velocity.x = 0.0f;
                        }
                        if (cmd & PS_AXIS_Y) {
                            stream = getFloat(stream, &operand);
                            velocity.y = operand;
                        } else {
                            velocity.y = 0.0f;
                        }
                        if (cmd & PS_AXIS_Z) {
                            stream = getFloat(stream, &operand);
                            velocity.z = operand;
                        } else {
                            velocity.z = 0.0f;
                        }
                        psApplyOffsetLocalRotation(particle, &velocity);
                        particle->mVelocity.x = velocity.x;
                        particle->mVelocity.y = velocity.y;
                        particle->mVelocity.z = velocity.z;
                        break;
                    case PS_CMD_ADD_VELOCITY:
                        if (cmd & PS_AXIS_X) {
                            stream = getFloat(stream, &operand);
                            velocityOffset.x = operand;
                        } else {
                            velocityOffset.x = 0.0f;
                        }
                        if (cmd & PS_AXIS_Y) {
                            stream = getFloat(stream, &operand);
                            velocityOffset.y = operand;
                        } else {
                            velocityOffset.y = 0.0f;
                        }
                        if (cmd & PS_AXIS_Z) {
                            stream = getFloat(stream, &operand);
                            velocityOffset.z = operand;
                        } else {
                            velocityOffset.z = 0.0f;
                        }
                        if (!(particle->flags & PS_FLAG_TORNADO_MOTION)) {
                            psApplyOffsetLocalRotation(particle, &velocityOffset);
                        } else if (particle->mGenerator != NULL &&
                                   (particle->mGenerator->mOptionFlags &
                                    PS_OPTION_TORNADO_SCALING)) {
                            f32 scale = (particle->mGenerator->mScale.x +
                                         particle->mGenerator->mScale.y +
                                         particle->mGenerator->mScale.z) /
                                        3.0f;

                            velocityOffset.x *= scale;
                            velocityOffset.y *= scale;
                            velocityOffset.z *= scale;
                        }
                        particle->mVelocity.x += velocityOffset.x;
                        particle->mVelocity.y += velocityOffset.y;
                        particle->mVelocity.z += velocityOffset.z;
                        break;
                    case PS_CMD_SET_SIZE:
                        stream = getTime(stream, &particle->mSizeFrames);
                        stream = getFloat(stream, &particle->mTargetSize);
                        if (particle->mSizeFrames == 0) {
                            particle->mSize = particle->mTargetSize;
                        }
                        break;
                    case PS_CMD_DISABLE_TEXTURE:
                        particle->flags &= ~PS_FLAG_TEV_TEXTURE;
                        break;
                    case PS_CMD_SET_GRAVITY:
                        stream = getFloat(stream, &particle->mGravity);
                        if (particle->mGravity == 0.0f) {
                            particle->flags &= ~PS_FLAG_GRAVITY;
                        } else {
                            particle->flags |= PS_FLAG_GRAVITY;
                        }
                        if (particle->mGenerator != NULL &&
                            (particle->mGenerator->mOptionFlags &
                             PS_OPTION_DYNAMICS_SCALING)) {
                            particle->mGravity *=
                                (particle->mGenerator->mScale.x +
                                 particle->mGenerator->mScale.y +
                                 particle->mGenerator->mScale.z) /
                                3.0f;
                        }
                        break;
                    case PS_CMD_SET_VELOCITY_MULTIPLIER:
                        stream = getFloat(stream, &particle->mVelocityMultiplier);
                        if (particle->mVelocityMultiplier == 1.0f) {
                            particle->flags &= ~PS_FLAG_VELOCITY_MULTIPLIER;
                        } else {
                            particle->flags |= PS_FLAG_VELOCITY_MULTIPLIER;
                        }
                        if (particle->mGenerator != NULL &&
                            (particle->mGenerator->mOptionFlags &
                             PS_OPTION_DYNAMICS_SCALING)) {
                            particle->mVelocityMultiplier *=
                                (particle->mGenerator->mScale.x +
                                 particle->mGenerator->mScale.y +
                                 particle->mGenerator->mScale.z) /
                                3.0f;
                        }
                        break;
                    case PS_CMD_SPAWN_PARTICLE:
                    {
                        int particleId;
                        _psParticle *child;

                        particleId = *stream++ << CHAR_BIT;
                        particleId += *stream++;
                        child = psGenerateParticleID0(particle, particle->linkNo,
                                                      particle->mBank, particleId, FALSE);
                        if (child == NULL) {
                            break;
                        }
                        child->familyID = particle->familyID;
                        child->mGenerator = particle->mGenerator;
                        if (particle->mGenerator != NULL) {
                            particle->mGenerator->mNumChildParticles++;
                        }
                        if (particle->mGenerator->flags & PS_FLAG_HIDDEN) {
                            child->flags |= PS_FLAG_HIDDEN;
                        }
                        psApplyVelocityLocalRotation(child);
                        if (particle->mGenerator != NULL &&
                            (particle->mGenerator->mType & PS_TYPE_APPSRT_CAMERA_RELATIVE_DISABLED)) {
                            psChangeParticleAppSRT(child, particle->appSRT);
                        } else {
                            psAttachParticleAppSRT(child, particle->appSRT);
                        }
                        child->mPosition.x = particle->mPosition.x;
                        child->mPosition.y = particle->mPosition.y;
                        child->mPosition.z = particle->mPosition.z;
                        psInterpretParticle0(child, particle);
                        break;
                    }
                    case PS_CMD_SPAWN_PARTICLE_REF:
                    {
                        int particleId;
                        _psParticle *child;

                        particleId = *stream++ << CHAR_BIT;
                        particleId += *stream++;
                        if (ptclref[particle->mBank] != NULL) {
                            particleId = ptclref[particle->mBank][particleId];
                        }
                        child = psGenerateParticleID0(particle, particle->linkNo,
                                                      particle->mBank, particleId, FALSE);
                        if (child == NULL) {
                            break;
                        }
                        child->familyID = particle->familyID;
                        child->mGenerator = particle->mGenerator;
                        if (particle->mGenerator != NULL) {
                            particle->mGenerator->mNumChildParticles++;
                        }
                        if (particle->mGenerator->flags & PS_FLAG_HIDDEN) {
                            child->flags |= PS_FLAG_HIDDEN;
                        }
                        psApplyVelocityLocalRotation(child);
                        if (particle->mGenerator != NULL &&
                            (particle->mGenerator->mType & PS_TYPE_APPSRT_CAMERA_RELATIVE_DISABLED)) {
                            psChangeParticleAppSRT(child, particle->appSRT);
                        } else {
                            psAttachParticleAppSRT(child, particle->appSRT);
                        }
                        child->mPosition.x = particle->mPosition.x;
                        child->mPosition.y = particle->mPosition.y;
                        child->mPosition.z = particle->mPosition.z;
                        psInterpretParticle0(child, particle);
                        break;
                    }
                    case PS_CMD_SPAWN_GENERATOR:
                    {
                        int generatorId;
                        _psGenerator *generator;

                        generatorId = *stream++ << CHAR_BIT;
                        generatorId += *stream++;
                        generator = psCreateGeneratorID(particle->linkNo,
                                                        particle->mBank, generatorId);
                        if (generator == NULL) {
                            break;
                        }
                        generator->mFamilyID = particle->familyID;
                        psCopyGeneratorData(generator, particle->mGenerator);
                        if (particle->appSRT != NULL) {
                            if (particle->mGenerator != NULL &&
                                (particle->mGenerator->mType & PS_TYPE_APPSRT_CAMERA_RELATIVE_DISABLED)) {
                                psChangeGeneratorAppSRT(generator,
                                                        particle->appSRT);
                            } else {
                                psAttachGeneratorAppSRT(generator,
                                                        particle->appSRT);
                            }
                        }
                        if (particle->appSRT != NULL) {
                            if (generator->mAppSRT != NULL) {
                                generator->mPosition.x = particle->mPosition.x;
                                generator->mPosition.y = particle->mPosition.y;
                                generator->mPosition.z = particle->mPosition.z;
                                if (generator->mAppSRT != particle->appSRT) {
                                    generator->mAppSRT->translation =
                                        particle->appSRT->translation;
                                }
                            }
                        } else {
                            if (generator->mAppSRT != NULL) {
                                generator->mAppSRT->translation.x =
                                    particle->mPosition.x;
                                generator->mAppSRT->translation.y =
                                    particle->mPosition.y;
                                generator->mAppSRT->translation.z =
                                    particle->mPosition.z;
                                generator->mPosition.x = particle->mPosition.x;
                                generator->mPosition.y = particle->mPosition.y;
                                generator->mPosition.z = particle->mPosition.z;
                            } else {
                                generator->mPosition.x = particle->mPosition.x;
                                generator->mPosition.y = particle->mPosition.y;
                                generator->mPosition.z = particle->mPosition.z;
                            }
                        }
                        if (generator->mAppSRT == particle->appSRT) {
                            break;
                        }
                        if (particle->appSRT == NULL) {
                            if (generator->mAppSRT != NULL) {
                                genPosUpdate(generator);
                                generator->mPosition.x -=
                                    generator->mAppSRT->translation.x;
                                generator->mPosition.y -=
                                    generator->mAppSRT->translation.y;
                                generator->mPosition.z -=
                                    generator->mAppSRT->translation.z;
                            }
                        } else {
                            genPosUpdate(particle->appSRT->generator);
                            if (generator->mAppSRT != NULL) {
                                genPosUpdate(generator);
                                generator->mPosition.x +=
                                    particle->appSRT->translation.x -
                                    generator->mAppSRT->translation.x;
                                generator->mPosition.y +=
                                    particle->appSRT->translation.y -
                                    generator->mAppSRT->translation.y;
                                generator->mPosition.z +=
                                    particle->appSRT->translation.z -
                                    generator->mAppSRT->translation.z;
                            } else {
                                generator->mPosition.x +=
                                    particle->appSRT->translation.x;
                                generator->mPosition.y +=
                                    particle->appSRT->translation.y;
                                generator->mPosition.z +=
                                    particle->appSRT->translation.z;
                            }
                        }
                        break;
                    }
                    case PS_CMD_SPAWN_SORTED_GENERATOR:
                    {
                        int generatorId;
                        _psGenerator *generator;

                        generatorId = *stream++ << CHAR_BIT;
                        generatorId += *stream++;
                        sortOrder = *stream++;
                        generator = psCreateGeneratorID(particle->linkNo,
                                                        particle->mBank, generatorId);
                        if (generator == NULL) {
                            break;
                        }
                        generator->mFamilyID = particle->familyID;
                        psCopyGeneratorData(generator, particle->mGenerator);
                        if (particle->appSRT != NULL) {
                            if (particle->mGenerator != NULL &&
                                (particle->mGenerator->mType & PS_TYPE_APPSRT_CAMERA_RELATIVE_DISABLED)) {
                                psChangeGeneratorAppSRT(generator,
                                                        particle->appSRT);
                            } else {
                                psAttachGeneratorAppSRT(generator,
                                                        particle->appSRT);
                            }
                        }
                        generator->flags &= ~PS_SORT_ORDER_MASK;
                        generator->flags |=
                            (sortOrder & (PS_SORT_ORDER_COUNT - 1)) << PS_SORT_ORDER_SHIFT;
                        if (particle->appSRT != NULL) {
                            if (generator->mAppSRT != NULL) {
                                generator->mPosition.x = particle->mPosition.x;
                                generator->mPosition.y = particle->mPosition.y;
                                generator->mPosition.z = particle->mPosition.z;
                                if (generator->mAppSRT != particle->appSRT) {
                                    generator->mAppSRT->translation =
                                        particle->appSRT->translation;
                                }
                            }
                        } else {
                            if (generator->mAppSRT != NULL) {
                                generator->mAppSRT->translation.x =
                                    particle->mPosition.x;
                                generator->mAppSRT->translation.y =
                                    particle->mPosition.y;
                                generator->mAppSRT->translation.z =
                                    particle->mPosition.z;
                                generator->mPosition.x = particle->mPosition.x;
                                generator->mPosition.y = particle->mPosition.y;
                                generator->mPosition.z = particle->mPosition.z;
                            } else {
                                generator->mPosition.x = particle->mPosition.x;
                                generator->mPosition.y = particle->mPosition.y;
                                generator->mPosition.z = particle->mPosition.z;
                            }
                        }
                        if (generator->mAppSRT == particle->appSRT) {
                            break;
                        }
                        if (particle->appSRT == NULL) {
                            if (generator->mAppSRT != NULL) {
                                genPosUpdate(generator);
                                generator->mPosition.x -=
                                    generator->mAppSRT->translation.x;
                                generator->mPosition.y -=
                                    generator->mAppSRT->translation.y;
                                generator->mPosition.z -=
                                    generator->mAppSRT->translation.z;
                            }
                        } else {
                            genPosUpdate(particle->appSRT->generator);
                            if (generator->mAppSRT != NULL) {
                                genPosUpdate(generator);
                                generator->mPosition.x +=
                                    particle->appSRT->translation.x -
                                    generator->mAppSRT->translation.x;
                                generator->mPosition.y +=
                                    particle->appSRT->translation.y -
                                    generator->mAppSRT->translation.y;
                                generator->mPosition.z +=
                                    particle->appSRT->translation.z -
                                    generator->mAppSRT->translation.z;
                            } else {
                                generator->mPosition.x +=
                                    particle->appSRT->translation.x;
                                generator->mPosition.y +=
                                    particle->appSRT->translation.y;
                                generator->mPosition.z +=
                                    particle->appSRT->translation.z;
                            }
                        }
                        break;
                    }
                    case PS_CMD_SPAWN_SORTED_GENERATOR_REF: {
                        int generatorId;

                        generatorId = *stream++ << CHAR_BIT;
                        generatorId += stream[0];
                        sortOrder = stream[1];
                        stream += 2;
                        if (ptclref[particle->mBank] != NULL) {
                            generatorId = ptclref[particle->mBank][generatorId];
                        }
                        generator = psCreateGeneratorID(particle->linkNo,
                                                        particle->mBank, generatorId);
                        if (generator == NULL) {
                            break;
                        }
                        generator->mFamilyID = particle->familyID;
                        psCopyGeneratorData(generator, particle->mGenerator);
                        if (particle->appSRT != NULL) {
                            if (particle->mGenerator != NULL &&
                                (particle->mGenerator->mType & PS_TYPE_APPSRT_CAMERA_RELATIVE_DISABLED)) {
                                psChangeGeneratorAppSRT(generator,
                                                        particle->appSRT);
                            } else {
                                psAttachGeneratorAppSRT(generator,
                                                        particle->appSRT);
                            }
                        }
                        generator->flags &= ~PS_SORT_ORDER_MASK;
                        generator->flags |=
                            (sortOrder & (PS_SORT_ORDER_COUNT - 1)) << PS_SORT_ORDER_SHIFT;
                        if (particle->appSRT != NULL) {
                            if (generator->mAppSRT != NULL) {
                                generator->mPosition.x = particle->mPosition.x;
                                generator->mPosition.y = particle->mPosition.y;
                                generator->mPosition.z = particle->mPosition.z;
                                if (generator->mAppSRT != particle->appSRT) {
                                    generator->mAppSRT->translation =
                                        particle->appSRT->translation;
                                }
                            }
                        } else {
                            if (generator->mAppSRT != NULL) {
                                generator->mAppSRT->translation.x =
                                    particle->mPosition.x;
                                generator->mAppSRT->translation.y =
                                    particle->mPosition.y;
                                generator->mAppSRT->translation.z =
                                    particle->mPosition.z;
                                generator->mPosition.x = particle->mPosition.x;
                                generator->mPosition.y = particle->mPosition.y;
                                generator->mPosition.z = particle->mPosition.z;
                            } else {
                                generator->mPosition.x = particle->mPosition.x;
                                generator->mPosition.y = particle->mPosition.y;
                                generator->mPosition.z = particle->mPosition.z;
                            }
                        }
                        if (generator->mAppSRT == particle->appSRT) {
                            break;
                        }
                        if (particle->appSRT == NULL) {
                            if (generator->mAppSRT != NULL) {
                                genPosUpdate(generator);
                                generator->mPosition.x -=
                                    generator->mAppSRT->translation.x;
                                generator->mPosition.y -=
                                    generator->mAppSRT->translation.y;
                                generator->mPosition.z -=
                                    generator->mAppSRT->translation.z;
                            }
                        } else {
                            genPosUpdate(particle->appSRT->generator);
                            if (generator->mAppSRT != NULL) {
                                genPosUpdate(generator);
                                generator->mPosition.x +=
                                    particle->appSRT->translation.x -
                                    generator->mAppSRT->translation.x;
                                generator->mPosition.y +=
                                    particle->appSRT->translation.y -
                                    generator->mAppSRT->translation.y;
                                generator->mPosition.z +=
                                    particle->appSRT->translation.z -
                                    generator->mAppSRT->translation.z;
                            } else {
                                generator->mPosition.x +=
                                    particle->appSRT->translation.x;
                                generator->mPosition.y +=
                                    particle->appSRT->translation.y;
                                generator->mPosition.z +=
                                    particle->appSRT->translation.z;
                            }
                        }
                        break;
                    }
                    case PS_CMD_RANDOM_LIFETIME: {
                        u32 baseLifetime;
                        s32 lifetimeRange;

                        baseLifetime = *stream++ << CHAR_BIT;
                        baseLifetime += *stream++;
                        lifetimeRange = *stream++ << CHAR_BIT;
                        lifetimeRange += *stream++;
                        particle->mNumFrames =
                            baseLifetime + (s32)(lifetimeRange * HSD_Randf());
                        break;
                    }
                    case PS_CMD_RANDOM_END: {
                        s32 endChance;

                        endChance = *stream++;
                        if (endChance >= (s32)(PS_PERCENT_SCALE * HSD_Randf())) {
                            particle->mNumFrames = PS_EXPIRE_AT_LIFETIME_CHECK;
                            goto commandDone;
                        }
                        break;
                    }
                    case PS_CMD_RANDOM_OFFSET:
                        stream = getFloat(stream, &operand);
                        randomPosition.x =
                            2.0f * operand * HSD_Randf() - operand;
                        stream = getFloat(stream, &operand);
                        randomPosition.y =
                            2.0f * operand * HSD_Randf() - operand;
                        stream = getFloat(stream, &operand);
                        randomPosition.z =
                            2.0f * operand * HSD_Randf() - operand;
                        psApplyOffsetLocalRotation(particle, &randomPosition);
                        particle->mPosition.x += randomPosition.x;
                        particle->mPosition.y += randomPosition.y;
                        particle->mPosition.z += randomPosition.z;
                        break;
                    case PS_CMD_RANDOM_DIRECTION:
                        stream = getFloat(stream, &operand);
                        modifyDir(particle, operand);
                        break;
                    case PS_CMD_RANDOM_DIRECTION_GEN_BASE: {
                        f32 offsetY;
                        f32 offsetZ;

                        stream = getFloat(stream, &secondOperand);
                        stream = getFloat(stream, &offsetY);
                        stream = getFloat(stream, &offsetZ);
                        stream = getFloat(stream, &operand);
                        if (particle->mGenerator != NULL) {
                            modifyDirGenBase(particle, operand, secondOperand,
                                             offsetY, offsetZ);
                        }
                        break;
                    }
                    case PS_CMD_DISABLE_APPSRT_CAMERA_RELATIVE:
                    {
                        u32 wasCameraRelativeDisabled;
                        if (particle->mGenerator != NULL &&
                            particle->mGenerator->mAppSRT != NULL) {
                            wasCameraRelativeDisabled = particle->mGenerator->mType & PS_TYPE_APPSRT_CAMERA_RELATIVE_DISABLED;
                            particle->mGenerator->mType |= PS_TYPE_APPSRT_CAMERA_RELATIVE_DISABLED;
                            particle->mGenerator->mAppSRT->cameraRelative = 0;
                            if (!wasCameraRelativeDisabled) {
                                genPosUpdate(particle->mGenerator);
                            }
                        }
                    }
                        break;
                    case PS_CMD_UPDATE_GENERATOR_POSITION_ONCE:
                    {
                        u32 wasPositionUpdateLatched;
                        if (particle->mGenerator != NULL &&
                            particle->mGenerator->mAppSRT != NULL) {
                            wasPositionUpdateLatched = particle->mGenerator->mType & PS_TYPE_GEN_POS_UPDATE_LATCHED;
                            particle->mGenerator->mType |= PS_TYPE_GEN_POS_UPDATE_LATCHED;
                            if (!wasPositionUpdateLatched) {
                                genPosUpdate(particle->mGenerator);
                            }
                        }
                    }
                        break;
                    case PS_CMD_DISABLE_Z_TEST:
                        particle->flags |= PS_FLAG_NO_Z_TEST;
                        break;
                    case PS_CMD_SPAWN_RANDOM_PARTICLE:
                    {
                        int particleId;
                        s32 idRange;
                        _psParticle *child;

                        particleId = *stream++ << CHAR_BIT;
                        particleId += *stream++;
                        idRange = *stream++ << CHAR_BIT;
                        idRange += *stream++;
                        particleId += (s32)(idRange * HSD_Randf());
                        if (ptclref[particle->mBank] != NULL) {
                            particleId = ptclref[particle->mBank][particleId];
                        }
                        child = psGenerateParticleID0(particle, particle->linkNo,
                                                      particle->mBank, particleId, FALSE);
                        if (child == NULL) {
                            break;
                        }
                        child->mPosition.x = particle->mPosition.x;
                        child->mPosition.y = particle->mPosition.y;
                        child->mPosition.z = particle->mPosition.z;
                        child->familyID = particle->familyID;
                        child->mGenerator = particle->mGenerator;
                        if (particle->mGenerator != NULL) {
                            particle->mGenerator->mNumChildParticles++;
                        }
                        if (particle->mGenerator->flags & PS_FLAG_HIDDEN) {
                            child->flags |= PS_FLAG_HIDDEN;
                        }
                        psApplyVelocityLocalRotation(child);
                        if (particle->appSRT != NULL) {
                            if (particle->mGenerator != NULL &&
                                (particle->mGenerator->mType & PS_TYPE_APPSRT_CAMERA_RELATIVE_DISABLED)) {
                                psChangeParticleAppSRT(child, particle->appSRT);
                            } else {
                                psAttachParticleAppSRT(child, particle->appSRT);
                            }
                        }
                        psInterpretParticle0(child, particle);
                        break;
                    }
                    case PS_CMD_SCALE_VELOCITY:
                        stream = getFloat(stream, &operand);
                        particle->mVelocity.x *= operand;
                        particle->mVelocity.y *= operand;
                        particle->mVelocity.z *= operand;
                        break;
                    case PS_CMD_RANDOM_SIZE:
                        stream = getTime(stream, &particle->mSizeFrames);
                        stream = getFloat(stream, &particle->mTargetSize);
                        stream = getFloat(stream, &operand);
                        particle->mTargetSize += operand * HSD_Randf();
                        if (particle->mSizeFrames == 0) {
                            particle->mSize = particle->mTargetSize;
                        }
                        break;
                    case PS_CMD_ENABLE_TEXTURE_BLEND:
                        particle->flags |= PS_FLAG_TEV_TEXTURE_BLEND;
                        break;
                    case PS_CMD_TEXTURE_NORMAL:
                        particle->flags &= ~(PS_FLAG_TEX_MIRROR_S | PS_FLAG_TEX_MIRROR_T);
                        break;
                    case PS_CMD_TEXTURE_MIRROR_S:
                        particle->flags &= ~PS_FLAG_TEX_MIRROR_T;
                        particle->flags |= PS_FLAG_TEX_MIRROR_S;
                        break;
                    case PS_CMD_TEXTURE_MIRROR_T:
                        particle->flags &= ~PS_FLAG_TEX_MIRROR_S;
                        particle->flags |= PS_FLAG_TEX_MIRROR_T;
                        break;
                    case PS_CMD_TEXTURE_MIRROR_ST:
                        particle->flags |= (PS_FLAG_TEX_MIRROR_S | PS_FLAG_TEX_MIRROR_T);
                        break;
                    case PS_CMD_DETACH_SRT: {
                        f32 x;
                        f32 y;
                        f32 z;

                        if (particle->appSRT == NULL ||
                            particle->appSRT->cameraRelative != 0) {
                            break;
                        }
                        genPosUpdate(particle->appSRT->generator);
                        HSD_MTXSRT(particle->appSRT->matrix,
                                   &particle->appSRT->scale,
                                   &particle->appSRT->rotation,
                                   &particle->appSRT->translation, NULL);
                        x = particle->appSRT->matrix[0][0] * particle->mPosition.x +
                            particle->appSRT->matrix[0][1] * particle->mPosition.y +
                            particle->appSRT->matrix[0][2] * particle->mPosition.z +
                            particle->appSRT->matrix[0][3];
                        y = particle->appSRT->matrix[1][0] * particle->mPosition.x +
                            particle->appSRT->matrix[1][1] * particle->mPosition.y +
                            particle->appSRT->matrix[1][2] * particle->mPosition.z +
                            particle->appSRT->matrix[1][3];
                        z = particle->appSRT->matrix[2][0] * particle->mPosition.x +
                            particle->appSRT->matrix[2][1] * particle->mPosition.y +
                            particle->appSRT->matrix[2][2] * particle->mPosition.z +
                            particle->appSRT->matrix[2][3];
                        particle->mPosition.x = x;
                        particle->mPosition.y = y;
                        particle->mPosition.z = z;
                        psRemoveParticleAppSRT(particle);
                        break;
                    }
                    case PS_CMD_ALPHA_COMPARE:
                        if (particle->mAlphaDuration != 0) {
                            ratio = (particle->mAlphaFrames << PS_INTERP_FRAC_BITS) /
                                    particle->mAlphaDuration;
                            particle->mAlphaRef0 =
                                ((particle->mTargetAlphaRef[0] << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mAlphaRef0 -
                                          particle->mTargetAlphaRef[0])) >> PS_INTERP_FRAC_BITS;
                            particle->mAlphaRef1 =
                                ((particle->mTargetAlphaRef[1] << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mAlphaRef1 -
                                          particle->mTargetAlphaRef[1])) >> PS_INTERP_FRAC_BITS;
                        }
                        stream = getTime(stream, &particle->mAlphaDuration);
                        particle->mAlphaCompare = *stream++;
                        particle->mTargetAlphaRef[0] = *stream++;
                        particle->mTargetAlphaRef[1] = *stream++;
                        if (particle->mAlphaDuration == 0) {
                            particle->mAlphaRef0 = particle->mTargetAlphaRef[0];
                            particle->mAlphaRef1 = particle->mTargetAlphaRef[1];
                            particle->mAlphaFrames = 0;
                            particle->mAlphaDuration = 0;
                        } else {
                            particle->mAlphaFrames = particle->mAlphaDuration;
                        }
                        break;
                    case PS_CMD_TEXTURE_FILTER_NEAREST:
                        particle->flags |= PS_FLAG_TEX_NEAREST;
                        break;
                    case PS_CMD_TEXTURE_FILTER_LINEAR:
                        particle->flags &= ~PS_FLAG_TEX_NEAREST;
                        break;
                    case PS_CMD_ADD_ROTATION:
                        stream = getTime(stream, &particle->mRotationFrames);
                        stream = getFloat(stream, &operand);
                        particle->mRotationTargetOrVelocity += operand;
                        if (particle->mRotationFrames == 0) {
                            particle->mRotation =
                                particle->mRotationTargetOrVelocity;
                        }
                        break;
                    case PS_CMD_AIM_AT_JOINT:
                        setVelToJObj(particle,
                                     psPointJObj[*stream++ +
                                                 particle->mPointIndexBase]);
                        break;
                    case PS_CMD_JOINT_FORCE: {
                        s32 index = *stream++;

                        index += particle->mPointIndexBase;
                        stream = getFloat(stream, &operand);
                        stream = getFloat(stream, &secondOperand);
                        if (particle->mGenerator != NULL &&
                            (particle->mGenerator->mOptionFlags &
                             PS_OPTION_NODE_SCALING)) {
                            f32 scale =
                                (particle->mGenerator->mScale.x +
                                 particle->mGenerator->mScale.y +
                                 particle->mGenerator->mScale.z) / 3.0f;

                            operand *= scale;
                            secondOperand *= scale;
                        }
                        if (applyForceJObj(particle, psPointJObj[index],
                                           operand, secondOperand)) {
                            particle->mNumFrames = PS_EXPIRE_AT_LIFETIME_CHECK;
                            goto commandDone;
                        }
                        break;
                    }
                    case PS_CMD_SPAWN_WITH_VELOCITY:
                    {
                        int particleId;
                        _psParticle *child;

                        particleId = *stream++ << CHAR_BIT;
                        particleId += *stream++;
                        child = psGenerateParticleID0(particle, particle->linkNo,
                                                      particle->mBank, particleId, FALSE);
                        if (child == NULL) {
                            break;
                        }
                        child->mPosition.x = particle->mPosition.x;
                        child->mPosition.y = particle->mPosition.y;
                        child->mPosition.z = particle->mPosition.z;
                        child->mVelocity.x = particle->mVelocity.x;
                        child->mVelocity.y = particle->mVelocity.y;
                        child->mVelocity.z = particle->mVelocity.z;
                        child->familyID = particle->familyID;
                        child->mGenerator = particle->mGenerator;
                        if (particle->mGenerator != NULL) {
                            particle->mGenerator->mNumChildParticles++;
                        }
                        if (particle->mGenerator->flags & PS_FLAG_HIDDEN) {
                            child->flags |= PS_FLAG_HIDDEN;
                        }
                        psApplyVelocityLocalRotation(child);
                        if (particle->appSRT != NULL) {
                            if (particle->mGenerator != NULL &&
                                (particle->mGenerator->mType & PS_TYPE_APPSRT_CAMERA_RELATIVE_DISABLED)) {
                                psChangeParticleAppSRT(child, particle->appSRT);
                            } else {
                                psAttachParticleAppSRT(child, particle->appSRT);
                            }
                        }
                        psInterpretParticle0(child, particle);
                        break;
                    }
                    case PS_CMD_SPAWN_WITH_VELOCITY_REF:
                    {
                        int particleId;
                        _psParticle *child;

                        particleId = *stream++ << CHAR_BIT;
                        particleId += *stream++;
                        if (ptclref[particle->mBank] != NULL) {
                            particleId = ptclref[particle->mBank][particleId];
                        }
                        child = psGenerateParticleID0(particle, particle->linkNo,
                                                      particle->mBank, particleId, FALSE);
                        if (child == NULL) {
                            break;
                        }
                        child->mPosition.x = particle->mPosition.x;
                        child->mPosition.y = particle->mPosition.y;
                        child->mPosition.z = particle->mPosition.z;
                        child->mVelocity.x = particle->mVelocity.x;
                        child->mVelocity.y = particle->mVelocity.y;
                        child->mVelocity.z = particle->mVelocity.z;
                        child->familyID = particle->familyID;
                        child->mGenerator = particle->mGenerator;
                        if (particle->mGenerator != NULL) {
                            particle->mGenerator->mNumChildParticles++;
                        }
                        if (particle->mGenerator->flags & PS_FLAG_HIDDEN) {
                            child->flags |= PS_FLAG_HIDDEN;
                        }
                        psApplyVelocityLocalRotation(child);
                        if (particle->appSRT != NULL) {
                            if (particle->mGenerator != NULL &&
                                (particle->mGenerator->mType & PS_TYPE_APPSRT_CAMERA_RELATIVE_DISABLED)) {
                                psChangeParticleAppSRT(child, particle->appSRT);
                            } else {
                                psAttachParticleAppSRT(child, particle->appSRT);
                            }
                        }
                        psInterpretParticle0(child, particle);
                        break;
                    }
                    case PS_CMD_RANDOMIZE_COLOR:
                        if (particle->mColorDuration != 0) {
                            ratio = (particle->mColorFrames << PS_INTERP_FRAC_BITS) /
                                    particle->mColorDuration;
                            particle->mColor.r =
                                ((particle->mTargetColor.r << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mColor.r -
                                          particle->mTargetColor.r)) >> PS_INTERP_FRAC_BITS;
                            particle->mColor.g =
                                ((particle->mTargetColor.g << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mColor.g -
                                          particle->mTargetColor.g)) >> PS_INTERP_FRAC_BITS;
                            particle->mColor.b =
                                ((particle->mTargetColor.b << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mColor.b -
                                          particle->mTargetColor.b)) >> PS_INTERP_FRAC_BITS;
                            particle->mColor.a =
                                ((particle->mTargetColor.a << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mColor.a -
                                          particle->mTargetColor.a)) >> PS_INTERP_FRAC_BITS;
                        }
                        operand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) * HSD_Randf();
                        particle->mTargetColor.r =
                            U8ClampAdd(particle->mTargetColor.r, operand);
                        operand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) * HSD_Randf();
                        particle->mTargetColor.g =
                            U8ClampAdd(particle->mTargetColor.g, operand);
                        operand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) * HSD_Randf();
                        particle->mTargetColor.b =
                            U8ClampAdd(particle->mTargetColor.b, operand);
                        operand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) * HSD_Randf();
                        particle->mTargetColor.a =
                            U8ClampAdd(particle->mTargetColor.a, operand);
                        if (particle->mColorDuration == 0) {
                            particle->mColor = particle->mTargetColor;
                        } else {
                            particle->mColorFrames = particle->mColorDuration;
                        }
                        break;
                    case PS_CMD_RANDOMIZE_ENV_COLOR:
                        if (particle->mEnvColorDuration != 0) {
                            ratio = (particle->mEnvColorFrames << PS_INTERP_FRAC_BITS) /
                                    particle->mEnvColorDuration;
                            particle->mEnvColor.r =
                                ((particle->mTargetEnvColor.r << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mEnvColor.r -
                                          particle->mTargetEnvColor.r)) >> PS_INTERP_FRAC_BITS;
                            particle->mEnvColor.g =
                                ((particle->mTargetEnvColor.g << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mEnvColor.g -
                                          particle->mTargetEnvColor.g)) >> PS_INTERP_FRAC_BITS;
                            particle->mEnvColor.b =
                                ((particle->mTargetEnvColor.b << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mEnvColor.b -
                                          particle->mTargetEnvColor.b)) >> PS_INTERP_FRAC_BITS;
                            particle->mEnvColor.a =
                                ((particle->mTargetEnvColor.a << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mEnvColor.a -
                                          particle->mTargetEnvColor.a)) >> PS_INTERP_FRAC_BITS;
                        }
                        operand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) * HSD_Randf();
                        particle->mTargetEnvColor.r =
                            U8ClampAdd(particle->mTargetEnvColor.r, operand);
                        operand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) * HSD_Randf();
                        particle->mTargetEnvColor.g =
                            U8ClampAdd(particle->mTargetEnvColor.g, operand);
                        operand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) * HSD_Randf();
                        particle->mTargetEnvColor.b =
                            U8ClampAdd(particle->mTargetEnvColor.b, operand);
                        operand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) * HSD_Randf();
                        particle->mTargetEnvColor.a =
                            U8ClampAdd(particle->mTargetEnvColor.a, operand);
                        if (particle->mEnvColorDuration == 0) {
                            particle->mEnvColor = particle->mTargetEnvColor;
                        } else {
                            particle->mEnvColorFrames =
                                particle->mEnvColorDuration;
                        }
                        break;
                    case PS_CMD_RANDOM_TEXTURE: {
                        _psTexGroup *texGroup;

                        particle->mTextureIndex = *stream++;
                        operand = *stream++;
                        particle->mTextureIndex =
                            (u8)(particle->mTextureIndex + operand * HSD_Randf());
                        texGroup = psTexGroupArray[particle->mBank]
                                                   [particle->mTexGroup];
                        if (texGroup != NULL && texGroup->mEntries != NULL &&
                            texGroup->mEntries[particle->mTextureIndex] != NULL) {
                            particle->flags |= PS_FLAG_TEV_TEXTURE;
                        }
                        break;
                    }
                    case PS_CMD_RANDOM_SPEED: {
                        stream = getFloat(stream, &operand);
                        stream = getFloat(stream, &secondOperand);
                        if (particle->mGenerator != NULL &&
                            (particle->mGenerator->mOptionFlags &
                             PS_OPTION_RANDOM_VELOCITY_SCALING)) {
                            f32 scale =
                                (particle->mGenerator->mScale.x +
                                 particle->mGenerator->mScale.y +
                                 particle->mGenerator->mScale.z) / 3.0f;

                            operand *= scale;
                            secondOperand *= scale;
                        }
                        operand += secondOperand * HSD_Randf();
                        secondOperand =
                            sqrtf(particle->mVelocity.x * particle->mVelocity.x +
                                  particle->mVelocity.y * particle->mVelocity.y +
                                  particle->mVelocity.z * particle->mVelocity.z);
                        if (secondOperand > PS_MIN_VELOCITY_MAGNITUDE) {
                            operand /= secondOperand;
                            particle->mVelocity.x *= operand;
                            particle->mVelocity.y *= operand;
                            particle->mVelocity.z *= operand;
                        }
                        break;
                    }
                    case PS_CMD_SCALE_VELOCITY_AXES:
                        stream = getFloat(stream, &operand);
                        particle->mVelocity.x *= operand;
                        stream = getFloat(stream, &operand);
                        particle->mVelocity.y *= operand;
                        stream = getFloat(stream, &operand);
                        particle->mVelocity.z *= operand;
                        break;
                    case PS_CMD_SET_POINT_JOINT: {
                        s32 index = *stream++ + particle->mPointIndexBase;
                        particle->flags |=
                            ((index << PS_POINT_JOBJ_INDEX_SHIFT) &
                             PS_POINT_JOBJ_INDEX_MASK) |
                            PS_FLAG_POINT_JOBJ;
                        break;
                    }
                    case PS_CMD_SET_COLOR:
                        if (particle->mColorDuration != 0) {
                            ratio = (particle->mColorFrames << PS_INTERP_FRAC_BITS) /
                                    particle->mColorDuration;
                            particle->mColor.r =
                                ((particle->mTargetColor.r << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mColor.r -
                                          particle->mTargetColor.r)) >> PS_INTERP_FRAC_BITS;
                            particle->mColor.g =
                                ((particle->mTargetColor.g << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mColor.g -
                                          particle->mTargetColor.g)) >> PS_INTERP_FRAC_BITS;
                            particle->mColor.b =
                                ((particle->mTargetColor.b << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mColor.b -
                                          particle->mTargetColor.b)) >> PS_INTERP_FRAC_BITS;
                            particle->mColor.a =
                                ((particle->mTargetColor.a << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mColor.a -
                                          particle->mTargetColor.a)) >> PS_INTERP_FRAC_BITS;
                        }
                        stream = getTime(stream, &particle->mColorDuration);
                        particle->mTargetColor = particle->mColor;
                        if (cmd & PS_RED) {
                            particle->mTargetColor.r = *stream++;
                        }
                        if (cmd & PS_GREEN) {
                            particle->mTargetColor.g = *stream++;
                        }
                        if (cmd & PS_BLUE) {
                            particle->mTargetColor.b = *stream++;
                        }
                        if (cmd & PS_ALPHA) {
                            particle->mTargetColor.a = *stream++;
                        }
                        if (particle->mColorDuration == 0) {
                            particle->mColor = particle->mTargetColor;
                            particle->mColorFrames = 0;
                        } else {
                            particle->mColorFrames = particle->mColorDuration;
                        }
                        break;
                    case PS_CMD_SET_ENV_COLOR:
                        if (particle->mEnvColorDuration != 0) {
                            ratio = (particle->mEnvColorFrames << PS_INTERP_FRAC_BITS) /
                                    particle->mEnvColorDuration;
                            particle->mEnvColor.r =
                                ((particle->mTargetEnvColor.r << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mEnvColor.r -
                                          particle->mTargetEnvColor.r)) >> PS_INTERP_FRAC_BITS;
                            particle->mEnvColor.g =
                                ((particle->mTargetEnvColor.g << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mEnvColor.g -
                                          particle->mTargetEnvColor.g)) >> PS_INTERP_FRAC_BITS;
                            particle->mEnvColor.b =
                                ((particle->mTargetEnvColor.b << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mEnvColor.b -
                                          particle->mTargetEnvColor.b)) >> PS_INTERP_FRAC_BITS;
                            particle->mEnvColor.a =
                                ((particle->mTargetEnvColor.a << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mEnvColor.a -
                                          particle->mTargetEnvColor.a)) >> PS_INTERP_FRAC_BITS;
                        }
                        stream = getTime(stream, &particle->mEnvColorDuration);
                        particle->mTargetEnvColor = particle->mEnvColor;
                        if (cmd & PS_RED) {
                            particle->mTargetEnvColor.r = *stream++;
                        }
                        if (cmd & PS_GREEN) {
                            particle->mTargetEnvColor.g = *stream++;
                        }
                        if (cmd & PS_BLUE) {
                            particle->mTargetEnvColor.b = *stream++;
                        }
                        if (cmd & PS_ALPHA) {
                            particle->mTargetEnvColor.a = *stream++;
                        }
                        if (particle->mEnvColorDuration == 0) {
                            particle->mEnvColor = particle->mTargetEnvColor;
                            particle->mEnvColorFrames = 0;
                        } else {
                            particle->mEnvColorFrames =
                                particle->mEnvColorDuration;
                        }
                        break;
                    case PS_CMD_RANDOMIZE_COLORS:
                        if (particle->mColorDuration != 0) {
                            ratio = (particle->mColorFrames << PS_INTERP_FRAC_BITS) /
                                    particle->mColorDuration;
                            particle->mColor.r =
                                ((particle->mTargetColor.r << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mColor.r -
                                          particle->mTargetColor.r)) >> PS_INTERP_FRAC_BITS;
                            particle->mColor.g =
                                ((particle->mTargetColor.g << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mColor.g -
                                          particle->mTargetColor.g)) >> PS_INTERP_FRAC_BITS;
                            particle->mColor.b =
                                ((particle->mTargetColor.b << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mColor.b -
                                          particle->mTargetColor.b)) >> PS_INTERP_FRAC_BITS;
                            particle->mColor.a =
                                ((particle->mTargetColor.a << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mColor.a -
                                          particle->mTargetColor.a)) >> PS_INTERP_FRAC_BITS;
                        }
                        if (particle->mEnvColorDuration != 0) {
                            ratio = (particle->mEnvColorFrames << PS_INTERP_FRAC_BITS) /
                                    particle->mEnvColorDuration;
                            particle->mEnvColor.r =
                                ((particle->mTargetEnvColor.r << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mEnvColor.r -
                                          particle->mTargetEnvColor.r)) >> PS_INTERP_FRAC_BITS;
                            particle->mEnvColor.g =
                                ((particle->mTargetEnvColor.g << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mEnvColor.g -
                                          particle->mTargetEnvColor.g)) >> PS_INTERP_FRAC_BITS;
                            particle->mEnvColor.b =
                                ((particle->mTargetEnvColor.b << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mEnvColor.b -
                                          particle->mTargetEnvColor.b)) >> PS_INTERP_FRAC_BITS;
                            particle->mEnvColor.a =
                                ((particle->mTargetEnvColor.a << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mEnvColor.a -
                                          particle->mTargetEnvColor.a)) >> PS_INTERP_FRAC_BITS;
                        }
                        operand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) * HSD_Randf();
                        particle->mTargetColor.r =
                            U8ClampAdd(particle->mTargetColor.r, operand);
                        particle->mTargetEnvColor.r =
                            U8ClampAdd(particle->mTargetEnvColor.r, operand);
                        operand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) * HSD_Randf();
                        particle->mTargetColor.g =
                            U8ClampAdd(particle->mTargetColor.g, operand);
                        particle->mTargetEnvColor.g =
                            U8ClampAdd(particle->mTargetEnvColor.g, operand);
                        operand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) * HSD_Randf();
                        particle->mTargetColor.b =
                            U8ClampAdd(particle->mTargetColor.b, operand);
                        particle->mTargetEnvColor.b =
                            U8ClampAdd(particle->mTargetEnvColor.b, operand);
                        operand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) * HSD_Randf();
                        particle->mTargetColor.a =
                            U8ClampAdd(particle->mTargetColor.a, operand);
                        particle->mTargetEnvColor.a =
                            U8ClampAdd(particle->mTargetEnvColor.a, operand);
                        if (particle->mColorDuration == 0) {
                            particle->mColor = particle->mTargetColor;
                        }
                        particle->mColorFrames = particle->mColorDuration;
                        if (particle->mEnvColorDuration == 0) {
                            particle->mEnvColor = particle->mTargetEnvColor;
                        }
                        particle->mEnvColorFrames =
                            particle->mEnvColorDuration;
                        break;
                    case PS_CMD_RANDOMIZE_CHANNELS: {
                        u8 mask;
                        s32 intervals;

                        if (particle->mColorDuration != 0) {
                            ratio = (particle->mColorFrames << PS_INTERP_FRAC_BITS) /
                                    particle->mColorDuration;
                            particle->mColor.r =
                                ((particle->mTargetColor.r << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mColor.r -
                                          particle->mTargetColor.r)) >> PS_INTERP_FRAC_BITS;
                            particle->mColor.g =
                                ((particle->mTargetColor.g << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mColor.g -
                                          particle->mTargetColor.g)) >> PS_INTERP_FRAC_BITS;
                            particle->mColor.b =
                                ((particle->mTargetColor.b << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mColor.b -
                                          particle->mTargetColor.b)) >> PS_INTERP_FRAC_BITS;
                            particle->mColor.a =
                                ((particle->mTargetColor.a << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mColor.a -
                                          particle->mTargetColor.a)) >> PS_INTERP_FRAC_BITS;
                        }
                        if (particle->mEnvColorDuration != 0) {
                            ratio = (particle->mEnvColorFrames << PS_INTERP_FRAC_BITS) /
                                    particle->mEnvColorDuration;
                            particle->mEnvColor.r =
                                ((particle->mTargetEnvColor.r << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mEnvColor.r -
                                          particle->mTargetEnvColor.r)) >> PS_INTERP_FRAC_BITS;
                            particle->mEnvColor.g =
                                ((particle->mTargetEnvColor.g << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mEnvColor.g -
                                          particle->mTargetEnvColor.g)) >> PS_INTERP_FRAC_BITS;
                            particle->mEnvColor.b =
                                ((particle->mTargetEnvColor.b << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mEnvColor.b -
                                          particle->mTargetEnvColor.b)) >> PS_INTERP_FRAC_BITS;
                            particle->mEnvColor.a =
                                ((particle->mTargetEnvColor.a << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mEnvColor.a -
                                          particle->mTargetEnvColor.a)) >> PS_INTERP_FRAC_BITS;
                        }
                        mask = *stream++;
                        intervals = *stream++;
                        if (intervals != 0) {
                            operand = (f32)(s32)((intervals + 1) * HSD_Randf()) /
                                    intervals;
                        } else {
                            operand = HSD_Randf();
                        }
                        if (mask & PS_RED) {
                            secondOperand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) * operand;
                            if (mask & PS_PRIMARY_COLOR) {
                                particle->mTargetColor.r =
                                    U8ClampAdd(particle->mTargetColor.r, secondOperand);
                            }
                            if (mask & PS_ENV_COLOR) {
                                particle->mTargetEnvColor.r =
                                    U8ClampAdd(particle->mTargetEnvColor.r,
                                               secondOperand);
                            }
                        }
                        if (mask & PS_GREEN) {
                            secondOperand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) * operand;
                            if (mask & PS_PRIMARY_COLOR) {
                                particle->mTargetColor.g =
                                    U8ClampAdd(particle->mTargetColor.g, secondOperand);
                            }
                            if (mask & PS_ENV_COLOR) {
                                particle->mTargetEnvColor.g =
                                    U8ClampAdd(particle->mTargetEnvColor.g,
                                               secondOperand);
                            }
                        }
                        if (mask & PS_BLUE) {
                            secondOperand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) * operand;
                            if (mask & PS_PRIMARY_COLOR) {
                                particle->mTargetColor.b =
                                    U8ClampAdd(particle->mTargetColor.b, secondOperand);
                            }
                            if (mask & PS_ENV_COLOR) {
                                particle->mTargetEnvColor.b =
                                    U8ClampAdd(particle->mTargetEnvColor.b,
                                               secondOperand);
                            }
                        }
                        if (mask & PS_ALPHA) {
                            if (intervals != 0) {
                                operand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) *
                                        (f32)(s32)((intervals + 1) * HSD_Randf()) /
                                        intervals;
                            } else {
                                operand = ((s8)*stream++ * PS_COLOR_DELTA_SCALE) * HSD_Randf();
                            }
                            if (mask & PS_PRIMARY_COLOR) {
                                particle->mTargetColor.a =
                                    U8ClampAdd(particle->mTargetColor.a, operand);
                            }
                            if (mask & PS_ENV_COLOR) {
                                particle->mTargetEnvColor.a =
                                    U8ClampAdd(particle->mTargetEnvColor.a,
                                               operand);
                            }
                        }
                        if (particle->mColorDuration == 0) {
                            particle->mColor = particle->mTargetColor;
                        }
                        particle->mColorFrames = particle->mColorDuration;
                        if (particle->mEnvColorDuration == 0) {
                            particle->mEnvColor = particle->mTargetEnvColor;
                        }
                        particle->mEnvColorFrames =
                            particle->mEnvColorDuration;
                        break;
                    }
                    case PS_CMD_ENABLE_Z_WRITE:
                        particle->flags |= PS_FLAG_Z_WRITE;
                        break;
                    case PS_CMD_SET_PALETTE:
                        particle->mPaletteIndex = *stream++;
                        break;
                    case PS_CMD_FLIP_S:
                        switch ((enum psFlagMode)(*stream++ & PS_FLAG_MODE_MASK)) {
                        case PS_FLAG_CLEAR:
                            particle->flags &= ~PS_FLAG_FORM_FLIP_U;
                            break;
                        case PS_FLAG_SET:
                            particle->flags |= PS_FLAG_FORM_FLIP_U;
                            break;
                        case PS_FLAG_TOGGLE:
                            particle->flags ^= PS_FLAG_FORM_FLIP_U;
                            break;
                        case PS_FLAG_RANDOMIZE:
                            if (HSD_Randf() < PS_FLIP_CLEAR_PROBABILITY) {
                                particle->flags &= ~PS_FLAG_FORM_FLIP_U;
                            } else {
                                particle->flags |= PS_FLAG_FORM_FLIP_U;
                            }
                            break;
                        }
                        break;
                    case PS_CMD_FLIP_T:
                        switch ((enum psFlagMode)(*stream++ & PS_FLAG_MODE_MASK)) {
                        case PS_FLAG_CLEAR:
                            particle->flags &= ~PS_FLAG_FORM_FLIP_V;
                            break;
                        case PS_FLAG_SET:
                            particle->flags |= PS_FLAG_FORM_FLIP_V;
                            break;
                        case PS_FLAG_TOGGLE:
                            particle->flags ^= PS_FLAG_FORM_FLIP_V;
                            break;
                        case PS_FLAG_RANDOMIZE:
                            if (HSD_Randf() < PS_FLIP_CLEAR_PROBABILITY) {
                                particle->flags &= ~PS_FLAG_FORM_FLIP_V;
                            } else {
                                particle->flags |= PS_FLAG_FORM_FLIP_V;
                            }
                            break;
                        }
                        break;
                    case PS_CMD_ENABLE_VELOCITY_ALIGNMENT:
                        particle->flags |= PS_FLAG_ALIGN_VELOCITY;
                        break;
                    case PS_CMD_DISABLE_VELOCITY_ALIGNMENT:
                        particle->flags &= ~PS_FLAG_ALIGN_VELOCITY;
                        break;
                    case PS_CMD_SET_ALPHA_SCALE:
                        stream = getFloat(stream, &operand);
                        if (operand < 0.0f) {
                            particle->flags &= ~PS_FLAG_TEV_RASTER_COLOR;
                        } else {
                            particle->flags |= PS_FLAG_TEV_RASTER_COLOR;
                            particle->mAlphaScale = operand;
                        }
                        break;
                    case PS_CMD_SET_TEVREG2_INTENSITY_ALPHA:
                        if (particle->mTevBlendDuration != 0) {
                            ratio = (particle->mTevBlendFrames << PS_INTERP_FRAC_BITS) /
                                    particle->mTevBlendDuration;
                            particle->mTevBlend.intensity =
                                ((particle->mTargetTevBlend.intensity
                                   << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mTevBlend.intensity -
                                          particle->mTargetTevBlend
                                              .intensity)) >>
                                PS_INTERP_FRAC_BITS;
                            particle->mTevBlend.alpha =
                                ((particle->mTargetTevBlend.alpha
                                   << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mTevBlend.alpha -
                                          particle->mTargetTevBlend
                                              .alpha)) >>
                                PS_INTERP_FRAC_BITS;
                        }
                        stream =
                            getTime(stream, &particle->mTevBlendDuration);
                        {
                            u8 mask = *stream++;

                            particle->mTargetTevBlend.intensity =
                                particle->mTevBlend.intensity;
                            if (mask & PS_BLEND_INTENSITY) {
                                particle->mTargetTevBlend.intensity =
                                    *stream++;
                            }
                            if (mask & PS_BLEND_ALPHA_CHANNEL) {
                                particle->mTargetTevBlend.alpha = *stream++;
                            }
                        }
                        if (particle->mTevBlendDuration == 0) {
                            particle->mTevBlend.intensity =
                                particle->mTargetTevBlend.intensity;
                            particle->mTevBlendFrames = 0;
                        } else {
                            particle->mTevBlendFrames =
                                particle->mTevBlendDuration;
                        }
                        break;
                    case PS_CMD_SET_CHANNEL_AMBIENT_INTENSITY_ALPHA:
                        if (particle->mChannelBlendDuration != 0) {
                            ratio = (particle->mChannelBlendFrames << PS_INTERP_FRAC_BITS) /
                                    particle->mChannelBlendDuration;
                            particle->mChannelBlend.intensity =
                                ((particle->mTargetChannelBlend
                                       .intensity
                                   << PS_INTERP_FRAC_BITS) +
                                 ratio *
                                     (particle->mChannelBlend.intensity -
                                      particle->mTargetChannelBlend
                                          .intensity)) >>
                                PS_INTERP_FRAC_BITS;
                            particle->mChannelBlend.alpha =
                                ((particle->mTargetChannelBlend.alpha
                                   << PS_INTERP_FRAC_BITS) +
                                 ratio * (particle->mChannelBlend.alpha -
                                          particle->mTargetChannelBlend
                                              .alpha)) >>
                                PS_INTERP_FRAC_BITS;
                        }
                        stream =
                            getTime(stream, &particle->mChannelBlendDuration);
                        {
                            u8 mask = *stream++;

                            particle->mTargetChannelBlend.intensity =
                                particle->mChannelBlend.intensity;
                            if (mask & PS_BLEND_INTENSITY) {
                                particle->mTargetChannelBlend.intensity =
                                    *stream++;
                            }
                            if (mask & PS_BLEND_ALPHA_CHANNEL) {
                                particle->mTargetChannelBlend.alpha = *stream++;
                            }
                        }
                        if (particle->mChannelBlendDuration == 0) {
                            particle->mChannelBlend.intensity =
                                particle->mTargetChannelBlend.intensity;
                            particle->mChannelBlendFrames = 0;
                        } else {
                            particle->mChannelBlendFrames =
                                particle->mChannelBlendDuration;
                        }
                        break;
                    case PS_CMD_ADD_RANDOM_ROTATION: {
                        s32 intervals;

                        stream = getFloat(stream, &operand);
                        stream = getFloat(stream, &secondOperand);
                        intervals = *stream++;
                        if (intervals != 0) {
                            operand += secondOperand *
                                     (f32)(s32)((intervals + 1) * HSD_Randf()) /
                                     intervals;
                        } else {
                            operand += secondOperand * HSD_Randf();
                        }
                        particle->mRotationTargetOrVelocity += operand;
                        particle->mRotation += operand;
                        break;
                    }
                    case PS_CMD_ANGULAR_ACCEL: {
                        s32 reverse;

                        reverse = *stream++;
                        stream =
                            getFloat(stream, &particle->mRotationTargetOrVelocity);
                        stream = getFloat(stream, &particle->mAngularAccel);
                        stream = getTime(stream, &particle->mRotationFrames);
                        if (particle->mRotationFrames != 0) {
                            if (reverse == 0) {
                                particle->mRotationTargetOrVelocity +=
                                    particle->mAngularAccel / 2.0;
                            } else {
                                particle->mRotationTargetOrVelocity *= -1.0f;
                                particle->mRotationTargetOrVelocity -=
                                    particle->mAngularAccel / 2.0;
                            }
                        } else {
                            particle->mRotationTargetOrVelocity = 0.0f;
                            particle->mAngularAccel = 0.0f;
                        }
                        break;
                    }
                    case PS_CMD_LOOP_BEGIN:
                        particle->mLoopCount = *stream++;
                        particle->mLoopOffset =
                            stream - particle->mCommandStream;
                        break;
                    case PS_CMD_LOOP_END:
                        if (--particle->mLoopCount != 0) {
                            stream = (u8 *)particle->mCommandStream +
                                     particle->mLoopOffset;
                        }
                        break;
                    case PS_CMD_MARK:
                        particle->mReturnOffset =
                            stream - particle->mCommandStream;
                        break;
                    case PS_CMD_RETURN:
                        stream = (u8 *)particle->mCommandStream +
                                 particle->mReturnOffset;
                        break;
                    case PS_CMD_END:
                    case PS_CMD_END_ALT:
                        particle->mNumFrames = PS_EXPIRE_AT_LIFETIME_CHECK;
                        goto commandDone;
                    default:
                        break;
                    }
                }
            } while (delay == 0);
commandDone:
            particle->mCommandOffset = stream - particle->mCommandStream;
            particle->mCommandDelay = delay;
        }
    }
    if (--particle->mNumFrames == 0) {
        _psParticle *next;

        generator = particle->mGenerator;
        if (generator != NULL) {
            generator->mNumChildParticles--;
        }
        next = _psListGetNext(particle);
        if (particle->appSRT != NULL && psRemoveParticleAppSRT(particle) == 0 &&
            previous == NULL) {
            if (_psListGetFirst(particle->linkNo) != next) {
                next = _psListGetFirst(particle->linkNo);
            }
        }
        psDeletePntJObjwithParticle(particle);
        _psListDelete(particle, previous);
        return next;
    }
    if (particle->flags & PS_FLAG_TORNADO_MOTION) {
        f32 sinYZ;
        f32 sinX;
        f32 cosYZ;
        f32 cosX;
        f32 radius;
        f32 spread;
        f32 x;
        f32 y;
        f32 vz;
        generator = particle->mGenerator;
        sinYZ = sinf(particle->mGravity);
        sinX = sinf(particle->mVelocityMultiplier);
        cosYZ = cosf(particle->mGravity);
        cosX = cosf(particle->mVelocityMultiplier);
        particle->mVelocity.z += generator->mEmission.axialSpeed;
        radius = generator->mEmissionRadius;
        if (radius < 0.0f) {
            radius = -radius;
        }
        spread = generator->mSpread;
        if (spread < 0.0f) {
            spread = -spread;
        }
        radius += particle->mVelocity.z * tanf(spread);
        radius *= particle->mVelocity.y;
        particle->mVelocity.x += generator->mGravity;
        x = radius * cosf(particle->mVelocity.x);
        y = radius * sinf(particle->mVelocity.x);
        vz = particle->mVelocity.z;
        particle->mPosition.x = x * cosX + vz * sinX + generator->mPosition.x;
        particle->mPosition.y = vz * sinYZ * cosX +
                                (sinX * (-x * sinYZ) + y * cosYZ) + generator->mPosition.y;
        particle->mPosition.z = vz * cosYZ * cosX +
                                (sinX * (-x * cosYZ) - y * sinYZ) + generator->mPosition.z;
    } else {
        if (particle->flags & PS_FLAG_GRAVITY) {
            particle->mVelocity.y -= particle->mGravity;
        }
        if (particle->flags & PS_FLAG_VELOCITY_MULTIPLIER) {
            particle->mVelocity.x *= particle->mVelocityMultiplier;
            particle->mVelocity.y *= particle->mVelocityMultiplier;
            particle->mVelocity.z *= particle->mVelocityMultiplier;
        }
        particle->mPosition.x += particle->mVelocity.x;
        particle->mPosition.y += particle->mVelocity.y;
        particle->mPosition.z += particle->mVelocity.z;
    }
    if (particle->flags & PS_FLAG_POINT_JOBJ) {
        s32 index = (particle->flags & PS_POINT_JOBJ_INDEX_MASK) >>
                    PS_POINT_JOBJ_INDEX_SHIFT;

        if (psPointJObj[index] == NULL) {
            _HSD_JObj *jobj = HSD_JObjAlloc();

            if (jobj != NULL) {
                psSetPointJObj(index + 1, jobj);
                HSD_JObjUnref(jobj);
            }
        }
        if (psPointJObj[index] != NULL) {
            HSD_JObjSetupMatrix(psPointJObj[index]);
            HSD_JObjAddTx(psPointJObj[index],
                          particle->mPosition.x -
                              psPointJObj[index]->mtx[0][3]);
            HSD_JObjAddTy(psPointJObj[index],
                          particle->mPosition.y -
                              psPointJObj[index]->mtx[1][3]);
            HSD_JObjAddTz(psPointJObj[index],
                          particle->mPosition.z -
                              psPointJObj[index]->mtx[2][3]);
        }
    }
    return _psListGetNext(particle);
}

u8 U8ClampAdd(u8 value, f32 delta)
{
    f32 sum = value + delta;

    if (sum < 0.0f) {
        sum = 0.0f;
    }
    if (sum > UCHAR_MAX) {
        sum = UCHAR_MAX;
    }
    return sum;
}

void HSD_MTXSRT(Mtx m, Vec *scale, Vec *rotation, Vec *translation, Vec *parent_scale)
{
    HSD_MtxSRT(m, scale, rotation, translation, parent_scale);
}

_psParticle *_psListGetNext(_psParticle *particle)
{
    return particle->next;
}

void psCopyGeneratorData(_psGenerator *dst, _psGenerator *src)
{
    if (src == NULL || dst == NULL) {
        return;
    }
    if (src->flags & PS_FLAG_HIDDEN) {
        dst->flags |= PS_FLAG_HIDDEN;
    }
    dst->mRotation.x = src->mRotation.x;
    dst->mRotation.y = src->mRotation.y;
    dst->mRotation.z = src->mRotation.z;
    dst->mScale.x = src->mScale.x;
    dst->mScale.y = src->mScale.y;
    dst->mScale.z = src->mScale.z;
    dst->mOptionFlags = src->mOptionFlags;
    dst->mOptionFlags &= ~PS_OPTION_JOINT_SYNC_DISABLED;
    dst->mJObj = src->mJObj;
    if (src->mOptionFlags & PS_OPTION_DYNAMICS_SCALING) {
        psSetGeneratorAngleRadiusScale(dst, &src->mEmissionScale.x, 1);
    } else {
        psSetGeneratorAngleRadiusScale(dst, &src->mEmissionScale.x, 0);
    }
}

void psApplyOffsetLocalRotation(_psParticle *particle, Vec *vec)
{
    Mtx rotX;
    Mtx rotY;
    Mtx rotZ;
    Mtx scale;

    if (particle->mGenerator == NULL ||
        !(particle->mGenerator->mOptionFlags & PS_OPTION_OFFSET_ROTATION_IN_LOCAL)) {
        return;
    }
    if (particle->mGenerator->mOptionFlags & PS_OPTION_OFFSET_ROTATION_IN_LOCAL_MODE) {
        PSMTXIdentity(scale);
    } else {
        PSMTXScale(scale, particle->mGenerator->mScale.x, particle->mGenerator->mScale.y,
                   particle->mGenerator->mScale.z);
    }
    PSMTXRotRad(rotX, 'X', particle->mGenerator->mRotation.x);
    PSMTXRotRad(rotY, 'Y', particle->mGenerator->mRotation.y);
    PSMTXRotRad(rotZ, 'Z', particle->mGenerator->mRotation.z);
    PSMTXConcat(rotY, rotX, rotX);
    PSMTXConcat(rotZ, rotX, rotX);
    PSMTXConcat(scale, rotX, rotX);
    PSMTXMultVec(rotX, vec, vec);
}

void psApplyVelocityLocalRotation(_psParticle *particle)
{
    Mtx rotX;
    Mtx rotY;
    Mtx rotZ;
    Vec velocity;

    if (particle->mGenerator == NULL ||
        !(particle->mGenerator->mOptionFlags & PS_OPTION_VELOCITY_ROTATION_IN_LOCAL)) {
        return;
    }
    velocity.x = particle->mVelocity.x;
    velocity.y = particle->mVelocity.y;
    velocity.z = particle->mVelocity.z;
    PSMTXRotRad(rotX, 'X', particle->mGenerator->mRotation.x);
    PSMTXRotRad(rotY, 'Y', particle->mGenerator->mRotation.y);
    PSMTXRotRad(rotZ, 'Z', particle->mGenerator->mRotation.z);
    PSMTXConcat(rotY, rotX, rotX);
    PSMTXConcat(rotZ, rotX, rotX);
    PSMTXMultVec(rotX, &velocity, &velocity);
    particle->mVelocity.x = velocity.x;
    particle->mVelocity.y = velocity.y;
    particle->mVelocity.z = velocity.z;
}

BOOL applyForceJObj(_psParticle *particle, _HSD_JObj *jobj, f32 force, f32 radius)
{
    f32 dy;
    f32 dx;
    f32 dz;
    f32 distSq;
    f32 scale;

    if (jobj == NULL || radius < 0.0f) {
        return FALSE;
    }
    HSD_JObjSetupMatrix(jobj);
    dx = jobj->mtx[0][3] - particle->mPosition.x;
    dy = jobj->mtx[1][3] - particle->mPosition.y;
    dz = jobj->mtx[2][3] - particle->mPosition.z;
    distSq = dx * dx + dy * dy + dz * dz;
    if (distSq <= radius * radius) {
        return TRUE;
    }
    if (distSq == 0.0f) {
        return FALSE;
    }
    scale = force / distSq;
    particle->mVelocity.x += scale * dx;
    particle->mVelocity.y += scale * dy;
    particle->mVelocity.z += scale * dz;
    return FALSE;
}

void setVelToJObj(_psParticle *particle, _HSD_JObj *jobj)
{
    f32 dx;
    f32 dy;
    f32 dz;
    f32 speed;
    f32 distSq;

    if (jobj == NULL) {
        return;
    }
    HSD_JObjSetupMatrix(jobj);
    dx = jobj->mtx[0][3] - particle->mPosition.x;
    dy = jobj->mtx[1][3] - particle->mPosition.y;
    dz = jobj->mtx[2][3] - particle->mPosition.z;
    speed = sqrtf(particle->mVelocity.x * particle->mVelocity.x +
                  particle->mVelocity.y * particle->mVelocity.y +
                  particle->mVelocity.z * particle->mVelocity.z);
    distSq = dx * dx + dy * dy + dz * dz;
    if (distSq != 0.0f) {
        f32 scale = speed / sqrtf(distSq);
        particle->mVelocity.x = dx * scale;
        particle->mVelocity.y = dy * scale;
        particle->mVelocity.z = dz * scale;
    }
}

void modifyDir(_psParticle *particle, f32 angle)
{
    f32 vy;
    f32 cosTheta;
    f32 perpSin;
    f32 perpCos;
    f32 perpMagnitude;
    f32 phi;
    f32 sinPhi;
    f32 cosPhi;
    f32 yzProjection;
    f32 theta;
    f32 vx;
    f32 sinTheta;
    f32 vz;
    f32 cosAngle;
    f32 sinAngle;
    f32 randomAngle;
    f32 magnitude;
    f32 sinRandom;
    f32 parallelMagnitude;
    f32 negPerpCos;
    f32 cosRandom;

    vx = particle->mVelocity.x;
    vy = particle->mVelocity.y;
    vz = particle->mVelocity.z;

    if (fabsf(vz) < FLT_MIN) {
        if (vy >= 0.0f) {
            theta = PS_PI / 2;
        } else {
            theta = -PS_PI / 2;
        }
    } else {
        f32 atanAngle = atan2(vy, vz);
        theta = atanAngle;
    }
    sinTheta = psSin(theta);
    cosTheta = psCos(theta);
    yzProjection = vy * sinTheta + vz * cosTheta;
    if (fabsf(yzProjection) < FLT_MIN) {
        if (vx >= 0.0f) {
            phi = PS_PI / 2;
        } else {
            phi = -PS_PI / 2;
        }
    } else {
        f32 atanAngle = atan2(vx, yzProjection);
        phi = atanAngle;
    }
    sinPhi = psSin(phi);
    cosPhi = psCos(phi);
    magnitude = sqrtf(vx * vx + vy * vy + vz * vz);
    randomAngle = 2.0 * (PS_PI * HSD_Randf());
    sinAngle = psSin(angle);
    perpMagnitude = magnitude * sinAngle;
    cosRandom = psCos(randomAngle);
    perpCos = perpMagnitude * cosRandom;
    sinRandom = psSin(randomAngle);
    perpSin = perpMagnitude * sinRandom;
    cosAngle = psCos(angle);
    parallelMagnitude = magnitude * cosAngle;
    negPerpCos = -perpCos;
    particle->mVelocity.x = perpCos * cosPhi + parallelMagnitude * sinPhi;
    particle->mVelocity.y = cosPhi * (parallelMagnitude * sinTheta) + (sinPhi * (negPerpCos * sinTheta) + perpSin * cosTheta);
    particle->mVelocity.z = cosPhi * (parallelMagnitude * cosTheta) + (sinPhi * (negPerpCos * cosTheta) - perpSin * sinTheta);
}

void modifyDirGenBase(_psParticle *particle, f32 angle, f32 offsetX, f32 offsetY, f32 offsetZ)
{
    f32 sinTheta;
    f32 vy;
    f32 cosTheta;
    f32 perpSin;
    f32 perpCos;
    f32 perpMagnitude;
    f32 phi;
    f32 sinPhi;
    f32 cosPhi;
    f32 yzProjection;
    f32 theta;
    f32 vx;
    f32 vz;
    f32 cosAngle;
    f32 sinAngle;
    f32 randomAngle;
    f32 magnitude;
    f32 sinRandom;
    f32 parallelMagnitude;
    f32 negPerpCos;
    f32 cosRandom;

    vx = particle->mGenerator->mVelocity.x + offsetX;
    vy = particle->mGenerator->mVelocity.y + offsetY;
    vz = particle->mGenerator->mVelocity.z + offsetZ;

    if (fabsf(vz) < FLT_MIN) {
        if (vy >= 0.0f) {
            theta = PS_PI / 2;
        } else {
            theta = -PS_PI / 2;
        }
    } else {
        f32 atanAngle = atan2(vy, vz);
        theta = atanAngle;
    }
    sinTheta = psSin(theta);
    cosTheta = psCos(theta);
    yzProjection = vy * sinTheta + vz * cosTheta;
    if (fabsf(yzProjection) < FLT_MIN) {
        if (vx >= 0.0f) {
            phi = PS_PI / 2;
        } else {
            phi = -PS_PI / 2;
        }
    } else {
        f32 atanAngle = atan2(vx, yzProjection);
        phi = atanAngle;
    }
    sinPhi = psSin(phi);
    cosPhi = psCos(phi);
    magnitude = sqrtf(particle->mVelocity.x * particle->mVelocity.x +
                      particle->mVelocity.y * particle->mVelocity.y +
                      particle->mVelocity.z * particle->mVelocity.z);
    randomAngle = 2.0 * (PS_PI * HSD_Randf());
    sinAngle = psSin(angle);
    perpMagnitude = magnitude * sinAngle;
    cosRandom = psCos(randomAngle);
    perpCos = perpMagnitude * cosRandom;
    sinRandom = psSin(randomAngle);
    perpSin = perpMagnitude * sinRandom;
    cosAngle = psCos(angle);
    parallelMagnitude = magnitude * cosAngle;
    negPerpCos = -perpCos;
    particle->mVelocity.x = perpCos * cosPhi + parallelMagnitude * sinPhi;
    particle->mVelocity.y = cosPhi * (parallelMagnitude * sinTheta) + (sinPhi * (negPerpCos * sinTheta) + perpSin * cosTheta);
    particle->mVelocity.z = cosPhi * (parallelMagnitude * cosTheta) + (sinPhi * (negPerpCos * cosTheta) - perpSin * sinTheta);
}

u8 *getTime(u8 *data, u16 *time)
{
    *time = *data;
    data++;
    if (*time & PS_TIME_EXTENDED) {
        *time = ((*time & PS_TIME_MASK) << CHAR_BIT) + *data;
        data++;
    }
    return data;
}

u8 *getFloat(u8 *data, f32 *out)
{
    BYTEF32.bytes[0] = *data++;
    BYTEF32.bytes[1] = *data++;
    BYTEF32.bytes[2] = *data++;
    BYTEF32.bytes[3] = *data++;
    *out = BYTEF32.value;
    return data;
}
