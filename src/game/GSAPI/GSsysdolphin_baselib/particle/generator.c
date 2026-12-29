#include <GSAPI/GSsysdolphin_baselib/particle/particle.h>
#include <GSAPI/GSsysdolphin_baselib/particle/psappsrt.h>
#include <hsd/cobj.h>
#include <hsd/jobj.h>
#include <hsd/memory.h>
#include <hsd/list.h>
#include <hsd/assert.h>
#include <dolphin/mtx.h>

#include <hsdRandom.h>
#include <math.h>
#include <string.h>
#include <libc/float.h>

static const f32 PS_PARTICLE_CREDIT = 1.0f;
static const u32 PS_RESERVED_SPAWN_ARG = 0;
static const f32 PS_BOX_CENTER = 0.5f;
static const f64 PS_PI = 3.14159265358979323846;
static const u16 PS_GENERATOR_NO_EXPIRATION = 0;
static const u16 PS_GENERATOR_RETIRE_RETRY_FRAMES = 1;
static const u16 PS_FIRST_DYNAMIC_FAMILY_ID = 256;
static const int PS_GENERATOR_LIST_GROUP_SHIFT = 16;

enum psBoxFaceAxes {
    PS_BOX_INTERIOR = 0,
    PS_BOX_FACE_X = 0x1,
    PS_BOX_FACE_Y = 0x2,
    PS_BOX_FACE_Z = 0x4
};

enum psGeneratorFlags {
    PS_FLAG_PRIME_EMISSION = 0x0100,
    PS_FLAG_STOPPED = 0x0800,
    PS_FLAG_BILLBOARD = 0x10000,
    PS_FLAG_CREATE_CAMERA_RELATIVE_APPSRT = 0x20000
};

u16 psIDNum = PS_FIRST_DYNAMIC_FAMILY_ID;

void (*psExtExecGenFunc)(_psGenerator *gen, Mtx mtx);
void (*psExtCreateGenFunc)(_psGenerator *gen);
_HSD_CObj *psCamera;
_psGenerator *freeGenerator;
_psGenerator *activeGenerator;
_psGenerator *lastGP;
HSD_SList *standbyGenerator;

static inline void syncGeneratorPosition(_psGenerator *gen)
{
    if (gen == NULL)
        return;

    if (gen->mOptionFlags & PS_OPTION_JOINT_SYNC_DISABLED)
        return;
    if (!(gen->mOptionFlags & PS_OPTION_CHILD_GENS_ATTACHED))
        return;
    if (gen->mJObj == NULL)
        return;

    HSD_JObjSetupMatrix(gen->mJObj);
    gen->mPosition.x = gen->mJObj->mtx[0][3];
    gen->mPosition.y = gen->mJObj->mtx[1][3];
    gen->mPosition.z = gen->mJObj->mtx[2][3];
}

static inline void retireGenerator(_psGenerator *gen, _psGenerator *prev)
{
    if (gen->mType & PS_TYPE_KILL_CHILDREN) {
        psKillGeneratorChild(gen);
    }
    if (gen->mNumChildParticles != 0) {
        gen->mRate = 0.0f;
        gen->mRemainFrames = PS_GENERATOR_RETIRE_RETRY_FRAMES;
        prev = gen;
    } else if ((gen->mType & PS_TYPE_APPSRT_MASK) != 0 && gen->mAppSRT != NULL &&
               gen->mAppSRT->generator == gen &&
               gen->mAppSRT->referenceCount != PS_APPSRT_OWNER_ONLY_REFS) {
        gen->mRate = 0.0f;
        gen->mRemainFrames = PS_GENERATOR_RETIRE_RETRY_FRAMES;
        prev = gen;
    } else {
        if (prev == NULL) {
            activeGenerator = gen->next;
        } else {
            prev->next = gen->next;
        }
        if (gen->mAppSRT != NULL) {
            psRemoveGeneratorAppSRT(gen);
        }
        gen->next = freeGenerator;
        freeGenerator = gen;
        numActiveGenerators--;
    }
    lastGP = prev;
}

_GScamera *psGeneratorGetCamera(_psGenerator *generator)
{
    return generator->mCamera;
}

void psGeneratorSetCamera(_psGenerator *gen, _GScamera *camera)
{
    gen->mCamera = camera;
}

static inline void setBillboardCamera(_HSD_CObj *cobj)
{
    if (cobj != psCamera) {
        if (psCamera) {
            HSD_CObjUnref(psCamera);
        }
        if (cobj) {
            HSD_CObjRef(cobj);
        }
        psCamera = cobj;
    }
}

void psSetBillboardCamera(_HSD_CObj *cobj)
{
    setBillboardCamera(cobj);
}

static inline _psGenerator *allocGenerator(void)
{
    _psGenerator *gen;

    if (freeGenerator == NULL) {
        freeGenerator = (_psGenerator *) HSD_Alloc(sizeof(_psGenerator));
        memset(freeGenerator, 0, sizeof(_psGenerator));
    }

    gen = freeGenerator;
    if (gen == NULL)
        return NULL;

    numActiveGenerators++;
    if (numActiveGenerators > numPeakGenerators)
        numPeakGenerators = numActiveGenerators;

    freeGenerator = gen->next;
    if (lastGP == NULL || lastGP->next == NULL) {
        if (activeGenerator == NULL) {
            gen->next = NULL;
            activeGenerator = gen;
        } else {
            gen->next = activeGenerator->next;
            activeGenerator->next = gen;
        }
    } else {
        gen->next = lastGP->next->next;
        lastGP->next->next = gen;
    }

    psIDNum++;
    if (psIDNum < PS_FIRST_DYNAMIC_FAMILY_ID)
        psIDNum = PS_FIRST_DYNAMIC_FAMILY_ID;
    gen->mFamilyID = psIDNum;
    gen->mAppSRT = NULL;
    gen->mKeepOnExpire = 0;
    return gen;
}

_psGenerator *psCreateGeneratorID(int listGroup, int bankID, int commandIndex)
{
    f32 horizontalSpeed;
    _psGenerator *gen;

    if (bankID >= PS_NUM_BANK)
        return NULL;
    if (listGroup >= PS_NUM_PARTICLE_LINK)
        return NULL;
    if (commandIndex >= psNumCmdList[bankID])
        return NULL;
    if (psCmdListArray[bankID][commandIndex] == NULL)
        return NULL;

    gen = allocGenerator();

    if (gen != NULL) {
        gen->mType = psCmdListArray[bankID][commandIndex]->mType;
        gen->mBankID = bankID;
        gen->mListGroup = listGroup;
        gen->mIndex = commandIndex;
        gen->mCamera = NULL;
        gen->flags = psCmdListArray[bankID][commandIndex]->mFlags;
        gen->mTexGroup = psCmdListArray[bankID][commandIndex]->mTexGroup;
        gen->mParticleLife = psCmdListArray[bankID][commandIndex]->mParticleLife;
        gen->mRemainFrames = psCmdListArray[bankID][commandIndex]->mRemainFrames;
        gen->mPosition.x = gen->mPosition.y = gen->mPosition.z = 0.0f;
        gen->mVelocity.x = psCmdListArray[bankID][commandIndex]->mVelocity.x;
        gen->mVelocity.y = psCmdListArray[bankID][commandIndex]->mVelocity.y;
        gen->mVelocity.z = psCmdListArray[bankID][commandIndex]->mVelocity.z;
        gen->mGravity = psCmdListArray[bankID][commandIndex]->mGravity;
        gen->mVelocityMultiplier = psCmdListArray[bankID][commandIndex]->mVelocityMultiplier;
        gen->mSize = psCmdListArray[bankID][commandIndex]->mSize;
        gen->mCommands = psCmdListArray[bankID][commandIndex]->commands;
        gen->mEmissionRadius = psCmdListArray[bankID][commandIndex]->radius;
        gen->mSpread = psCmdListArray[bankID][commandIndex]->mSpread;
        gen->mRate = psCmdListArray[bankID][commandIndex]->mRate;

        if (gen->flags & PS_FLAG_PRIME_EMISSION) {
            if (gen->mRate < 0.0f) {
                gen->mCredit = PS_PARTICLE_CREDIT + gen->mRate > __float_epsilon[0] ? PS_PARTICLE_CREDIT : 0.0f;
            } else {
                gen->mCredit = PS_PARTICLE_CREDIT - __float_epsilon[0];
            }
        } else if (gen->mRate < 0.0f) {
            gen->mCredit = 0.0f;
        } else {
            gen->mCredit = HSD_Randf();
        }

        if (psTexGroupArray[bankID][gen->mTexGroup] != NULL &&
            psTexGroupArray[bankID][gen->mTexGroup]->mFlags != 0) {
            gen->flags |= PS_FLAG_SHARED_PALETTE;
        }

        gen->mNumChildParticles = 0;

        switch (gen->mType & PS_EMISSION_SHAPE_MASK) {
        case PS_EMIT_RADIAL:
        case PS_EMIT_DISK_RADIAL_SPEED:
        case PS_EMIT_DISK:
            if (psCmdListArray[bankID][commandIndex]->mEmission.radial.azimuthStart == 0.0f &&
                psCmdListArray[bankID][commandIndex]->mEmission.radial.azimuthEnd == 0.0f) {
                gen->mEmission.radial.azimuthStart = 0.0f;
                gen->mEmission.radial.azimuthEnd = PS_PI * 2;
            } else {
                gen->mEmission.radial.azimuthStart =
                    psCmdListArray[bankID][commandIndex]->mEmission.radial.azimuthStart;
                gen->mEmission.radial.azimuthEnd =
                    psCmdListArray[bankID][commandIndex]->mEmission.radial.azimuthEnd;
            }
            break;
        case PS_EMIT_LINE:
            gen->mEmission.line.x = psCmdListArray[bankID][commandIndex]->mEmission.line.x;
            gen->mEmission.line.y = psCmdListArray[bankID][commandIndex]->mEmission.line.y;
            gen->mEmission.line.z = psCmdListArray[bankID][commandIndex]->mEmission.line.z;
            break;
        case PS_EMIT_TORNADO:
            break;
        case PS_EMIT_CONE:
        case PS_EMIT_CYLINDER:
            if (psCmdListArray[bankID][commandIndex]->mEmission.radial.azimuthStart == 0.0f &&
                psCmdListArray[bankID][commandIndex]->mEmission.radial.azimuthEnd == 0.0f) {
                gen->mEmission.radial.azimuthStart = 0.0f;
                gen->mEmission.radial.azimuthEnd = PS_PI * 2;
            } else {
                gen->mEmission.radial.azimuthStart =
                    psCmdListArray[bankID][commandIndex]->mEmission.radial.azimuthStart;
                gen->mEmission.radial.azimuthEnd =
                    psCmdListArray[bankID][commandIndex]->mEmission.radial.azimuthEnd;
            }
            gen->mEmission.radial.height =
                psCmdListArray[bankID][commandIndex]->mEmission.radial.height;
            break;
        case PS_EMIT_BOX:
            gen->mEmission.box.basis[0][0] = gen->mEmission.box.dimensions.x =
                psCmdListArray[bankID][commandIndex]->mEmission.boxDimensions.x;
            gen->mEmission.box.basis[1][1] = gen->mEmission.box.dimensions.y =
                psCmdListArray[bankID][commandIndex]->mEmission.boxDimensions.y;
            gen->mEmission.box.basis[2][2] = gen->mEmission.box.dimensions.z =
                psCmdListArray[bankID][commandIndex]->mEmission.boxDimensions.z;
            gen->mEmission.box.basis[0][1] = gen->mEmission.box.basis[0][2] =
                gen->mEmission.box.basis[1][0] = gen->mEmission.box.basis[1][2] =
                gen->mEmission.box.basis[2][0] = gen->mEmission.box.basis[2][1] = 0.0f;
            gen->mBoxFaceAxes = PS_BOX_INTERIOR;
            if (psCmdListArray[bankID][commandIndex]->mEmission.boxDimensions.x < 0.0f)
                gen->mBoxFaceAxes |= PS_BOX_FACE_X;
            if (psCmdListArray[bankID][commandIndex]->mEmission.boxDimensions.y < 0.0f)
                gen->mBoxFaceAxes |= PS_BOX_FACE_Y;
            if (psCmdListArray[bankID][commandIndex]->mEmission.boxDimensions.z < 0.0f)
                gen->mBoxFaceAxes |= PS_BOX_FACE_Z;
            break;
        case PS_EMIT_SPHERE:
            gen->mEmission.sphere.radialVelocity =
                sqrtf(gen->mVelocity.x * gen->mVelocity.x +
                           gen->mVelocity.y * gen->mVelocity.y +
                           gen->mVelocity.z * gen->mVelocity.z);
            horizontalSpeed = sqrtf(gen->mVelocity.x * gen->mVelocity.x +
                                    gen->mVelocity.z * gen->mVelocity.z);
            if (horizontalSpeed < FLT_MIN) {
                if (gen->mVelocity.y >= 0.0f) {
                    gen->mEmission.sphere.velocityElevation = PS_PI / 2;
                } else {
                    gen->mEmission.sphere.velocityElevation = -PS_PI / 2;
                }
            } else {
                gen->mEmission.sphere.velocityElevation = atan2(gen->mVelocity.y, horizontalSpeed);
            }
            if (fabsf(gen->mVelocity.x) < FLT_MIN) {
                if (gen->mVelocity.z >= 0.0f) {
                    gen->mEmission.sphere.velocityAzimuth = PS_PI / 2;
                } else {
                    gen->mEmission.sphere.velocityAzimuth = -PS_PI / 2;
                }
            } else {
                gen->mEmission.sphere.velocityAzimuth = atan2(gen->mVelocity.z, gen->mVelocity.x);
            }
            gen->mEmission.sphere.polarRange =
                psCmdListArray[bankID][commandIndex]->mEmission.sphere.polarRange;
            if (gen->mEmission.sphere.polarRange < 0.0f) {
                gen->mEmission.sphere.polarRange = -gen->mEmission.sphere.polarRange;
                gen->mEmission.sphere.radialVelocity = -gen->mEmission.sphere.radialVelocity;
            }
            gen->mEmission.sphere.secondaryParameter =
                psCmdListArray[bankID][commandIndex]->mEmission.sphere.secondaryParameter;
            break;
        default:
            if (psExtCreateGenFunc != NULL)
                psExtCreateGenFunc(gen);
            break;
        }

        if (gen->flags & PS_FLAG_CREATE_CAMERA_RELATIVE_APPSRT) {
            gen->mType |= PS_TYPE_CREATE_APPSRT;
            psAddGeneratorAppSRT(gen, PS_APP_SRT_MATRIX_DYNAMIC);
            if (gen->mAppSRT != NULL) {
                gen->mAppSRT->cameraRelative = 1;
                gen->mAppSRT->generator = gen;
            }
        }

        gen->mOptionFlags = PS_OPTION_JOINT_SYNC_DISABLED;
        gen->mJObj = NULL;
        gen->mRotation.x = gen->mRotation.y = gen->mRotation.z = 0.0f;
        gen->mScale.x = gen->mScale.y = gen->mScale.z = 1.0f;
        gen->mEmissionScale.x = gen->mEmissionScale.y = gen->mEmissionScale.z = 1.0f;
    }

    return gen;
}

void psExecGenerator(u32 mask)
{
    _psGenerator *gen;

    while (standbyGenerator != NULL) {
        standbyGenerator = HSD_SListRemove(standbyGenerator);
    }

    lastGP = NULL;
    gen = activeGenerator;
    while (gen != NULL) {
        if (mask & (1 << (gen->mListGroup + PS_GENERATOR_LIST_GROUP_SHIFT))) {
            lastGP = gen;
            gen = gen->next;
            continue;
        }
        if (gen->flags & PS_FLAG_STOPPED) {
            lastGP = gen;
            gen = gen->next;
            continue;
        }

        syncGeneratorPosition(gen);

        if (gen->mRate < 0.0f) {
            gen->mCredit -= gen->mRate;
        } else {
            gen->mCredit += gen->mRate * HSD_Randf();
        }
        if (gen->mCredit >= PS_PARTICLE_CREDIT) {
            gen->mCredit = generateParticle(gen);
        }

        if (gen->mRemainFrames != PS_GENERATOR_NO_EXPIRATION &&
            --gen->mRemainFrames == 0) {
            if (gen->mKeepOnExpire == 0) {
                retireGenerator(gen, lastGP);
            } else {
                gen->flags |= PS_FLAG_STOPPED;
            }
            if (lastGP != NULL) {
                gen = lastGP->next;
            } else {
                gen = activeGenerator;
            }
        } else {
            lastGP = gen;
            gen = gen->next;
        }
    }
}

static inline void staggerAzimuth(_psGenerator *gen, f32 *azimuth, f32 *azimuthStep)
{
    f32 start = gen->mEmission.radial.azimuthStart;
    f32 jitter = HSD_Randf();
    f32 step = (gen->mEmission.radial.azimuthEnd - start) / (int)gen->mCredit;

    *azimuth = start + step * jitter;
    *azimuthStep = step;
}

f32 generateParticle(_psGenerator *gen)
{
    Mtx mtx;
    Mtx rotX;
    Mtx rotY;
    Mtx rotZ;
    Mtx dirMtx;
    Vec velocity;
    Vec offset;
    Vec boxOffset;
    Vec workVector;
    Vec lookDir;
    Vec up;
    Vec right;
    Vec direction;

    f32 directionYZAngle;
    f32 directionXAngle;
    f32 sinAxisYZ;
    f32 cosAxisYZ;
    f32 axisYZProjection;
    f32 cosDirectionX;

    f32 cosSpawnAzimuth;
    f32 sinSpawnAzimuth;
    f32 sinSpawnPolar;
    f32 cosSpawnPolar;
    f32 horizontalSpeed;

    f32 scaleX;
    f32 azimuth;
    f32 speed;
    f32 elevation;
    f32 dist;
    f32 azimuthStep;
    f32 radialFraction;
    f32 scaleY;
    f32 tornadoYZAngle = 0.0f;
    f32 tornadoXAngle = 0.0f;
    f32 polar;
    f32 sphereAzimuth;
    f32 radius;
    f32 scaleZ;

    if (gen->mCredit < PS_PARTICLE_CREDIT) {
        return gen->mCredit;
    }

    velocity.x = gen->mVelocity.x;
    velocity.y = gen->mVelocity.y;
    velocity.z = gen->mVelocity.z;
    scaleX = gen->mScale.x;
    scaleY = gen->mScale.y;
    scaleZ = gen->mScale.z;

    if ((gen->mType & PS_EMISSION_SHAPE_MASK) == PS_EMIT_TORNADO && (gen->mOptionFlags & PS_OPTION_TORNADO_VELOCITY_SCALING)) {
        velocity.x *= scaleX;
        velocity.y *= scaleY;
        velocity.z *= scaleZ;
    }

    speed = sqrtf(velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z);

    PSMTXIdentity(mtx);

    if ((gen->flags & (PS_FLAG_BILLBOARD | PS_FLAG_CREATE_CAMERA_RELATIVE_APPSRT)) == 0) {
        PSMTXRotRad(rotX, 'X', gen->mRotation.x);
        PSMTXRotRad(rotY, 'Y', gen->mRotation.y);
        PSMTXRotRad(rotZ, 'Z', gen->mRotation.z);
        PSMTXConcat(rotY, rotX, rotX);
        PSMTXConcat(rotZ, rotX, rotX);

        workVector.x = rotX[0][0];
        workVector.y = rotX[1][0];
        workVector.z = rotX[2][0];
        PSVECNormalize(&workVector, &workVector);
        mtx[0][0] = workVector.x;
        mtx[1][0] = workVector.y;
        mtx[2][0] = workVector.z;

        workVector.x = rotX[0][1];
        workVector.y = rotX[1][1];
        workVector.z = rotX[2][1];
        PSVECNormalize(&workVector, &workVector);
        mtx[0][1] = workVector.x;
        mtx[1][1] = workVector.y;
        mtx[2][1] = workVector.z;

        workVector.x = rotX[0][2];
        workVector.y = rotX[1][2];
        workVector.z = rotX[2][2];
        PSVECNormalize(&workVector, &workVector);
        mtx[0][2] = workVector.x;
        mtx[1][2] = workVector.y;
        mtx[2][2] = workVector.z;
        mtx[0][3] = mtx[1][3] = mtx[2][3] = 0.0f;

    }

    if (gen->flags & PS_FLAG_BILLBOARD) {
        HSD_ASSERTLINE(626, psCamera);
        lookDir.x = psCamera->eyepos->position.x - gen->mPosition.x;
        lookDir.y = psCamera->eyepos->position.y - gen->mPosition.y;
        lookDir.z = psCamera->eyepos->position.z - gen->mPosition.z;
        PSVECNormalize(&lookDir, &lookDir);
        HSD_CObjGetUpVector(psCamera, &up);
        PSVECNormalize(&up, &up);
        PSVECCrossProduct(&up, &lookDir, &right);
        PSVECCrossProduct(&lookDir, &right, &up);
        mtx[0][0] = right.x;
        mtx[1][0] = right.y;
        mtx[2][0] = right.z;
        mtx[0][1] = up.x;
        mtx[1][1] = up.y;
        mtx[2][1] = up.z;
        mtx[0][2] = lookDir.x;
        mtx[1][2] = lookDir.y;
        mtx[2][2] = lookDir.z;
    }

    if ((gen->mType & PS_EMISSION_SHAPE_MASK) != PS_EMIT_LINE && speed > __float_epsilon[0]) {
        f32 negSinDirectionYZ;
        f32 sinDirectionX;

        direction.x = gen->mVelocity.x;
        direction.y = gen->mVelocity.y;
        direction.z = gen->mVelocity.z;
        PSVECNormalize(&direction, &direction);

        if (fabsf(direction.z) < FLT_MIN) {
            if (direction.y >= 0.0f) {
                directionYZAngle = PS_PI / 2;
            } else {
                directionYZAngle = -PS_PI / 2;
            }
        } else {
            f32 angle = atan2(direction.y, direction.z);
            directionYZAngle = angle;
        }

        sinAxisYZ = sin(directionYZAngle);
        cosAxisYZ = cos(directionYZAngle);

        axisYZProjection = direction.y * sinAxisYZ + direction.z * cosAxisYZ;
        if (fabsf(axisYZProjection) < FLT_MIN) {
            if (direction.x >= 0.0f) {
                directionXAngle = PS_PI / 2;
            } else {
                directionXAngle = -PS_PI / 2;
            }
        } else {
            f32 angle = atan2(direction.x, axisYZProjection);
            directionXAngle = angle;
        }

        sinDirectionX = sin(directionXAngle);
        cosDirectionX = cos(directionXAngle);
        negSinDirectionYZ = -sinAxisYZ;

        dirMtx[0][0] = cosDirectionX;
        dirMtx[0][1] = 0.0f;
        dirMtx[0][2] = sinDirectionX;
        dirMtx[0][3] = 0.0f;
        dirMtx[1][0] = negSinDirectionYZ * sinDirectionX;
        dirMtx[1][1] = cosAxisYZ;
        dirMtx[1][2] = sinAxisYZ * cosDirectionX;
        dirMtx[1][3] = 0.0f;
        dirMtx[2][0] = -cosAxisYZ * sinDirectionX;
        dirMtx[2][1] = negSinDirectionYZ;
        dirMtx[2][2] = cosAxisYZ * cosDirectionX;
        dirMtx[2][3] = 0.0f;

        PSMTXConcat(mtx, dirMtx, mtx);
    }

    if ((gen->mType & PS_EMISSION_SHAPE_MASK) == PS_EMIT_TORNADO) {
        if (fabsf(mtx[2][2]) < FLT_MIN) {
            if (mtx[1][2] >= 0.0f) {
                tornadoYZAngle = PS_PI / 2;
            } else {
                tornadoYZAngle = -PS_PI / 2;
            }
        } else {
            f32 angle = atan2(mtx[1][2], mtx[2][2]);
            tornadoYZAngle = angle;
        }

        cosAxisYZ = cos(tornadoYZAngle);
        sinAxisYZ = sin(tornadoYZAngle);

        axisYZProjection = mtx[1][2] * sinAxisYZ + mtx[2][2] * cosAxisYZ;
        if (fabsf(axisYZProjection) < FLT_MIN) {
            if (mtx[0][2] >= 0.0f) {
                tornadoXAngle = PS_PI / 2;
            } else {
                tornadoXAngle = -PS_PI / 2;
            }
        } else {
            f32 angle = atan2(mtx[0][2], axisYZProjection);
            tornadoXAngle = angle;
        }
    }

    if (gen->mSpread < 0.0f) {
        switch (gen->mType & PS_EMISSION_SHAPE_MASK) {
        case PS_EMIT_RADIAL:
        case PS_EMIT_DISK_RADIAL_SPEED:
        case PS_EMIT_DISK:
            staggerAzimuth(gen, &azimuth, &azimuthStep);
            break;
        case PS_EMIT_CONE:
        case PS_EMIT_CYLINDER:
            staggerAzimuth(gen, &azimuth, &azimuthStep);
            break;
        default:
            azimuth = PS_PI * HSD_Randf() * 2.0;
            azimuthStep = PS_PI * 2.0 / (int)gen->mCredit;
            break;
        }
    }

    while (gen->mCredit >= PS_PARTICLE_CREDIT) {
        switch (gen->mType & PS_EMISSION_SHAPE_MASK) {
        case PS_EMIT_RADIAL:
        case PS_EMIT_DISK_RADIAL_SPEED:
        case PS_EMIT_DISK:
        case PS_EMIT_CONE:
        case PS_EMIT_CYLINDER:
            if (gen->mEmissionRadius < 0.0f) {
                dist = -gen->mEmissionRadius;
                radialFraction = 1.0f;
            } else {
                radialFraction = HSD_Randf();
                if ((gen->mType & PS_EMISSION_SHAPE_MASK) == PS_EMIT_DISK_RADIAL_SPEED ||
                    (gen->mType & PS_EMISSION_SHAPE_MASK) == PS_EMIT_DISK) {
                    radialFraction = sqrtf(radialFraction);
                }
                dist = radialFraction * gen->mEmissionRadius;
            }

            switch (gen->mType & PS_EMISSION_SHAPE_MASK) {
            case PS_EMIT_CONE:
                if (gen->mSpread < 0.0f) {
                    azimuth += azimuthStep;
                    radius = fabsf(dist);
                    if (radius < FLT_MIN) {
                        if (gen->mEmission.radial.height >= 0.0f) {
                            elevation = -gen->mSpread;
                        } else {
                            elevation = PS_PI - gen->mSpread;
                        }
                    } else {
                        f32 angle = atan2(gen->mEmission.radial.height, dist);
                        elevation = (PS_PI / 2 - angle) - gen->mSpread;
                    }
                } else {
                    azimuth = (gen->mEmission.radial.azimuthEnd - gen->mEmission.radial.azimuthStart) * HSD_Randf() + gen->mEmission.radial.azimuthStart;
                    radius = fabsf(dist);
                    if (radius < FLT_MIN) {
                        if (gen->mEmission.radial.height >= 0.0f) {
                            elevation = gen->mSpread;
                        } else {
                            elevation = PS_PI + gen->mSpread;
                        }
                    } else {
                        f32 angle = atan2(gen->mEmission.radial.height, dist);
                        elevation = gen->mSpread + (PS_PI / 2 - angle);
                    }
                }
                break;
            case PS_EMIT_CYLINDER:
                if (gen->mSpread < 0.0f) {
                    azimuth += azimuthStep;
                    elevation = PS_PI / 2 - gen->mSpread;
                } else {
                    azimuth = (gen->mEmission.radial.azimuthEnd - gen->mEmission.radial.azimuthStart) * HSD_Randf() + gen->mEmission.radial.azimuthStart;
                    elevation = PS_PI / 2 + gen->mSpread;
                }
                break;
            default:
                if (gen->mSpread < 0.0f) {
                    azimuth += azimuthStep;
                    elevation = radialFraction * -gen->mSpread;
                } else {
                    azimuth = (gen->mEmission.radial.azimuthEnd - gen->mEmission.radial.azimuthStart) * HSD_Randf() + gen->mEmission.radial.azimuthStart;
                    elevation = radialFraction * gen->mSpread;
                }
                break;
            }

            cosSpawnAzimuth = cos(azimuth);
            offset.x = dist * cosSpawnAzimuth;
            sinSpawnAzimuth = sin(azimuth);
            offset.y = dist * sinSpawnAzimuth;

            if ((gen->mType & PS_EMISSION_SHAPE_MASK) == PS_EMIT_CONE || (gen->mType & PS_EMISSION_SHAPE_MASK) == PS_EMIT_CYLINDER) {
                offset.z = HSD_Randf();
                if ((gen->mType & PS_EMISSION_SHAPE_MASK) == PS_EMIT_CONE) {
                    offset.x *= 1.0f - offset.z;
                    offset.y *= 1.0f - offset.z;
                }
                offset.z *= gen->mEmission.radial.height;
            } else {
                offset.z = 0.0f;
            }

            sinSpawnPolar = sin(elevation);
            horizontalSpeed = speed * sinSpawnPolar;
            cosSpawnAzimuth = cos(azimuth);
            workVector.x = horizontalSpeed * cosSpawnAzimuth;
            sinSpawnAzimuth = sin(azimuth);
            workVector.y = horizontalSpeed * sinSpawnAzimuth;
            cosSpawnPolar = cos(elevation);
            workVector.z = speed * cosSpawnPolar;

            if ((gen->mType & PS_EMISSION_SHAPE_MASK) == PS_EMIT_DISK_RADIAL_SPEED) {
                workVector.x *= radialFraction;
                workVector.y *= radialFraction;
                workVector.z *= radialFraction;
            }

            PSMTXMultVec(mtx, &offset, &offset);
            offset.x += gen->mPosition.x;
            offset.y += gen->mPosition.y;
            offset.z += gen->mPosition.z;
            PSMTXMultVec(mtx, &workVector, &workVector);

            psGenerateParticle(gen->mListGroup, gen->mBankID, PS_RESERVED_SPAWN_ARG, gen->flags, gen->mTexGroup,
                               gen->mCommands, gen->mParticleLife, FALSE, offset.x, offset.y, offset.z,
                               workVector.x * scaleX, workVector.y * scaleY, workVector.z * scaleZ, gen->mSize,
                               gen->mGravity, gen->mVelocityMultiplier, gen);
            break;
        case PS_EMIT_LINE: {
            f32 lineFraction = HSD_Randf();
            offset.x = lineFraction * gen->mEmission.line.x;
            offset.y = lineFraction * gen->mEmission.line.y;
            offset.z = lineFraction * gen->mEmission.line.z;
            PSMTXMultVec(mtx, &offset, &offset);
            offset.x += gen->mPosition.x;
            offset.y += gen->mPosition.y;
            offset.z += gen->mPosition.z;
            PSMTXMultVec(mtx, &velocity, &workVector);

            psGenerateParticle(gen->mListGroup, gen->mBankID, PS_RESERVED_SPAWN_ARG, gen->flags, gen->mTexGroup,
                               gen->mCommands, gen->mParticleLife, FALSE, offset.x, offset.y, offset.z,
                               workVector.x * scaleX, workVector.y * scaleY, workVector.z * scaleZ, gen->mSize,
                               gen->mGravity, gen->mVelocityMultiplier, gen);
            break;
        }
        case PS_EMIT_TORNADO:
            if (gen->mEmissionRadius < 0.0f) {
                radialFraction = 1.0f;
            } else {
                radialFraction = HSD_Randf();
            }

            if (gen->mSpread < 0.0f) {
                azimuth += azimuthStep;
            } else {
                azimuth = PS_PI * HSD_Randf() * 2.0;
            }

            gen->mEmission.axialSpeed = speed;

            psGenerateParticle(gen->mListGroup, gen->mBankID, PS_RESERVED_SPAWN_ARG,
                               gen->flags | PS_FLAG_TORNADO_MOTION, gen->mTexGroup,
                               gen->mCommands, gen->mParticleLife, FALSE, 0.0f, 0.0f, 0.0f,
                               azimuth, radialFraction, 0.0f, gen->mSize, tornadoYZAngle, tornadoXAngle, gen);
            break;
        case PS_EMIT_BOX: {
            f32 forwardLength;
            f32 boxAxisSpeedScale;
            f32 invFaceAreaSum;
            f32 faceChoice;
            offset.x = HSD_Randf();
            offset.y = HSD_Randf();
            offset.z = HSD_Randf();

            switch (gen->mBoxFaceAxes) {
            case PS_BOX_FACE_X:
                offset.x = offset.x > PS_BOX_CENTER ? 1.0f : 0.0f;
                break;
            case PS_BOX_FACE_Y:
                offset.y = offset.y > PS_BOX_CENTER ? 1.0f : 0.0f;
                break;
            case PS_BOX_FACE_X | PS_BOX_FACE_Y:
                faceChoice = HSD_Randf();
                if (faceChoice > gen->mEmission.box.dimensions.x / (gen->mEmission.box.dimensions.x + gen->mEmission.box.dimensions.y)) {
                    offset.y = offset.y > PS_BOX_CENTER ? 1.0f : 0.0f;
                } else {
                    offset.x = offset.x > PS_BOX_CENTER ? 1.0f : 0.0f;
                }
                break;
            case PS_BOX_FACE_Z:
                offset.z = offset.z > PS_BOX_CENTER ? 1.0f : 0.0f;
                break;
            case PS_BOX_FACE_X | PS_BOX_FACE_Z:
                faceChoice = HSD_Randf();
                if (faceChoice > gen->mEmission.box.dimensions.x / (gen->mEmission.box.dimensions.x + gen->mEmission.box.dimensions.z)) {
                    offset.z = offset.z > PS_BOX_CENTER ? 1.0f : 0.0f;
                } else {
                    offset.x = offset.x > PS_BOX_CENTER ? 1.0f : 0.0f;
                }
                break;
            case PS_BOX_FACE_Y | PS_BOX_FACE_Z:
                faceChoice = HSD_Randf();
                if (faceChoice > gen->mEmission.box.dimensions.y / (gen->mEmission.box.dimensions.y + gen->mEmission.box.dimensions.z)) {
                    offset.z = offset.z > PS_BOX_CENTER ? 1.0f : 0.0f;
                } else {
                    offset.y = offset.y > PS_BOX_CENTER ? 1.0f : 0.0f;
                }
                break;
            case PS_BOX_FACE_X | PS_BOX_FACE_Y | PS_BOX_FACE_Z:
                faceChoice = HSD_Randf();
                invFaceAreaSum = 1.0f / (gen->mEmission.box.dimensions.x * (gen->mEmission.box.dimensions.y + gen->mEmission.box.dimensions.z) +
                                  gen->mEmission.box.dimensions.y * gen->mEmission.box.dimensions.z);
                if (faceChoice < invFaceAreaSum * (gen->mEmission.box.dimensions.x * gen->mEmission.box.dimensions.y)) {
                    offset.z = offset.z > PS_BOX_CENTER ? 1.0f : 0.0f;
                } else if (faceChoice > 1.0f - invFaceAreaSum * (gen->mEmission.box.dimensions.x * gen->mEmission.box.dimensions.z)) {
                    offset.y = offset.y > PS_BOX_CENTER ? 1.0f : 0.0f;
                } else {
                    offset.x = offset.x > PS_BOX_CENTER ? 1.0f : 0.0f;
                }
                break;
            }

            offset.x -= PS_BOX_CENTER;
            offset.y -= PS_BOX_CENTER;
            offset.z -= PS_BOX_CENTER;

            boxOffset.x = gen->mEmission.box.basis[0][0] * offset.x + gen->mEmission.box.basis[1][0] * offset.y + gen->mEmission.box.basis[2][0] * offset.z;
            boxOffset.y = gen->mEmission.box.basis[0][1] * offset.x + gen->mEmission.box.basis[1][1] * offset.y + gen->mEmission.box.basis[2][1] * offset.z;
            boxOffset.z = gen->mEmission.box.basis[0][2] * offset.x + gen->mEmission.box.basis[1][2] * offset.y + gen->mEmission.box.basis[2][2] * offset.z;

            PSMTXMultVec(mtx, &boxOffset, &offset);
            offset.x += gen->mPosition.x;
            offset.y += gen->mPosition.y;
            offset.z += gen->mPosition.z;

            forwardLength = sqrtf(gen->mEmission.box.basis[2][0] * gen->mEmission.box.basis[2][0] +
                           gen->mEmission.box.basis[2][1] * gen->mEmission.box.basis[2][1] +
                           gen->mEmission.box.basis[2][2] * gen->mEmission.box.basis[2][2]);
            boxAxisSpeedScale = speed / forwardLength;
            workVector.x = gen->mEmission.box.basis[2][0] * boxAxisSpeedScale;
            workVector.y = gen->mEmission.box.basis[2][1] * boxAxisSpeedScale;
            workVector.z = gen->mEmission.box.basis[2][2] * boxAxisSpeedScale;
            PSMTXMultVec(mtx, &workVector, &workVector);

            psGenerateParticle(gen->mListGroup, gen->mBankID, PS_RESERVED_SPAWN_ARG, gen->flags, gen->mTexGroup,
                               gen->mCommands, gen->mParticleLife, FALSE, offset.x, offset.y, offset.z,
                               workVector.x * scaleX, workVector.y * scaleY, workVector.z * scaleZ, gen->mSize,
                               gen->mGravity, gen->mVelocityMultiplier, gen);
            break;
        }
        case PS_EMIT_SPHERE: {
            f32 sinPolar;

            if (gen->mEmission.sphere.polarRange == 0.0f) {
                polar = PS_PI * HSD_Randf();
            } else {
                polar = gen->mEmission.sphere.polarRange * HSD_Randf();
            }

            sphereAzimuth = PS_PI * HSD_Randf() * 2.0;

            dist = gen->mEmissionRadius;
            if (dist < 0.0f) {
                dist = -dist;
            } else {
                dist = dist * HSD_Randf();
            }

            cosSpawnAzimuth = cos(sphereAzimuth);
            sinPolar = sin(polar);
            workVector.x = sinPolar * cosSpawnAzimuth;
            sinSpawnAzimuth = sin(sphereAzimuth);
            sinPolar = sin(polar);
            workVector.y = sinPolar * sinSpawnAzimuth;
            workVector.z = cos(polar);

            PSMTXMultVec(mtx, &workVector, &offset);
            workVector.x = offset.x * gen->mEmission.sphere.radialVelocity;
            workVector.y = offset.y * gen->mEmission.sphere.radialVelocity;
            workVector.z = offset.z * gen->mEmission.sphere.radialVelocity;

            if (gen->mEmissionRadius >= 0.0f && gen->mEmission.sphere.radialVelocity < 0.0f) {
                f32 radiusFraction = dist / gen->mEmissionRadius;
                workVector.x *= radiusFraction;
                workVector.y *= radiusFraction;
                workVector.z *= radiusFraction;
            }

            offset.x = dist * offset.x + gen->mPosition.x;
            offset.y = dist * offset.y + gen->mPosition.y;
            offset.z = dist * offset.z + gen->mPosition.z;

            psGenerateParticle(gen->mListGroup, gen->mBankID, PS_RESERVED_SPAWN_ARG, gen->flags, gen->mTexGroup,
                               gen->mCommands, gen->mParticleLife, FALSE, offset.x, offset.y, offset.z,
                               workVector.x * scaleX, workVector.y * scaleY, workVector.z * scaleZ, gen->mSize,
                               gen->mGravity, gen->mVelocityMultiplier, gen);
            }
            break;
        default:
            if (psExtExecGenFunc != NULL) {
                psExtExecGenFunc(gen, mtx);
            }
            break;
        }

        gen->mCredit -= PS_PARTICLE_CREDIT;
    }

    return gen->mCredit;
}

static inline void updateGeneratorTail(void)
{
    while (lastGP->next != NULL) {
        lastGP = lastGP->next;
    }
}

static inline void killGenerator(_psGenerator *generator)
{
    _psGenerator *gen;

    lastGP = NULL;
    for (gen = activeGenerator; gen != NULL; gen = gen->next) {
        if (gen == generator) {
            _psGenerator *prev = lastGP;
            retireGenerator(generator, prev);
            if (lastGP != NULL) {
                updateGeneratorTail();
            } else if (activeGenerator != NULL) {
                lastGP = activeGenerator;
                updateGeneratorTail();
            }
            break;
        }
        lastGP = gen;
    }
}

void psKillAllGenerator(void)
{
    _psGenerator *gen;
    _psGenerator *next;

    for (gen = activeGenerator; gen != NULL; gen = next) {
        next = gen->next;
        killGenerator(gen);
    }

    while (standbyGenerator != NULL) {
        standbyGenerator = HSD_SListRemove(standbyGenerator);
    }
}

void psKillGeneratorID(u16 id)
{
    _psGenerator *gen;
    _psGenerator *next;

    lastGP = NULL;
    for (gen = activeGenerator; gen != NULL; gen = next) {
        next = gen->next;
        if (gen->mFamilyID == id) {
            retireGenerator(gen, lastGP);
        } else {
            lastGP = gen;
        }
    }
}

void psKillGenerator(_psGenerator *generator)
{
    killGenerator(generator);
}

void psRemoveGenerator(void)
{
    _psGenerator *next;
    _psGenerator *gen;

    psKillAllParticle();

    for (gen = activeGenerator; gen != NULL; gen = next) {
        next = gen->next;
        killGenerator(gen);
    }

    while (standbyGenerator != NULL) {
        standbyGenerator = HSD_SListRemove(standbyGenerator);
    }

    for (gen = freeGenerator; gen != NULL; gen = next) {
        next = gen->next;
        HSD_Free(gen);
    }
    freeGenerator = NULL;

    setBillboardCamera(NULL);
}

void psInitGenerator(u32 num)
{
    int i;

    activeGenerator = NULL;
    freeGenerator = NULL;

    for (i = num - 1; i >= 0; i--) {
        _psGenerator *generator = (_psGenerator *) HSD_Alloc(sizeof(_psGenerator));

        memset(generator, 0, sizeof(_psGenerator));
        if (generator == NULL)
            return;
        generator->next = freeGenerator;
        freeGenerator = generator;
    }

    numActiveGenerators = 0;
    numPeakGenerators = 0;
    standbyGenerator = NULL;
    psCamera = NULL;
    psExtExecGenFunc = NULL;
    psExtCreateGenFunc = NULL;
    lastGP = NULL;
}

void genPosUpdate(_psGenerator *gen)
{
    syncGeneratorPosition(gen);
}

u16 psGetNewIDNum(void)
{
    psIDNum++;
    if (psIDNum < PS_FIRST_DYNAMIC_FAMILY_ID)
        psIDNum = PS_FIRST_DYNAMIC_FAMILY_ID;
    return psIDNum;
}
