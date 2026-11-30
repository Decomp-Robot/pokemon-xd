#include <GSAPI/GSsysdolphin_baselib/particle/particle.h>
#include <GSAPI/GSsysdolphin_baselib/particle/psappsrt.h>
#include <hsd/jobj.h>

u16 numActiveParticles;
u16 numActiveGenerators;
u16 numActivePSAppSRT;
u16 numPeakParticles;
u16 numPeakGenerators;
u16 numPeakPSAppSRT;
u16 g_ps_token;

_psCommandList **psCmdListArray[PS_NUM_BANK];
u32 psNumTexGroup[PS_NUM_BANK];

/* Instance options of a generator. Every psSet* entry point below toggles a
 * single bit of _psGenerator::mOptionFlags; the generator reads the bits back
 * while it spawns and updates the particles of its family. The mode bits of
 * the tornado scaling and of the local offset rotation only qualify the
 * feature they belong to. */
enum psGeneratorOption {
    PS_OPTION_CHILD_GENS_ATTACHED = 0x1,
    PS_OPTION_VELOCITY_ROTATION_IN_LOCAL = 0x4,
    PS_OPTION_OFFSET_ROTATION_IN_LOCAL = 0x8,
    PS_OPTION_OFFSET_ROTATION_IN_LOCAL_MODE = 0x10,
    PS_OPTION_PARTICLE_TEX_SCALING = 0x20,
    PS_OPTION_TORNADO_SCALING = 0x40,
    PS_OPTION_TORNADO_SCALING_MODE = 0x80,
    PS_OPTION_NODE_SCALING = 0x100,
    PS_OPTION_RANDOM_VELOCITY_SCALING = 0x200,
    PS_OPTION_DYNAMICS_SCALING = 0x1000,
};

void psSetToken(u16 token)
{
    g_ps_token = token;
}

void psSetParticleVisibility(_psGenerator *gen, u8 visible)
{
    _psParticle *particle;
    _psGenerator *generator;

    for (particle = _psListGetFirst(gen->mListGroup); particle != NULL;
         particle = particle->next) {
        if (particle->familyID == gen->mFamilyID) {
            if (visible) {
                particle->flags &= ~PS_FLAG_HIDDEN;
            } else {
                particle->flags |= PS_FLAG_HIDDEN;
            }
        }
    }

    for (generator = activeGenerator; generator != NULL; generator = generator->next) {
        if (generator->mFamilyID == gen->mFamilyID) {
            if (visible) {
                generator->flags &= ~PS_FLAG_HIDDEN;
            } else {
                generator->flags |= PS_FLAG_HIDDEN;
            }
        }
    }
}

void psSetGeneratorAngleRadiusScale(_psGenerator *gen, f32 *scale, u8 scaleDynamics)
{
    f32 average = (scale[0] + scale[1] + scale[2]) / 3.0F;
    int bankID = gen->mBankID;
    int index = gen->mIndex;

    switch (gen->mType & PS_EMISSION_SHAPE_MASK) {
    case PS_EMIT_RADIAL:
    case PS_EMIT_DISK_RADIAL_SPEED:
    case PS_EMIT_DISK:
        gen->mEmission.radial.azimuthStart = average * psCmdListArray[bankID][index]->emissionParameters[0];
        gen->mEmission.radial.azimuthEnd = average * psCmdListArray[bankID][index]->emissionParameters[1];
        break;
    case PS_EMIT_LINE:
        gen->mEmission.line.x = scale[0] * psCmdListArray[bankID][index]->emissionParameters[0];
        gen->mEmission.line.y = scale[1] * psCmdListArray[bankID][index]->emissionParameters[1];
        gen->mEmission.line.z = scale[2] * psCmdListArray[bankID][index]->emissionParameters[2];
        break;
    case PS_EMIT_CONE:
    case PS_EMIT_CYLINDER:
        gen->mEmission.radial.azimuthStart = average * psCmdListArray[bankID][index]->emissionParameters[0];
        gen->mEmission.radial.azimuthEnd = average * psCmdListArray[bankID][index]->emissionParameters[1];
        gen->mEmission.radial.height = average * psCmdListArray[bankID][index]->emissionParameters[2];
        break;
    case PS_EMIT_BOX:
        gen->mEmission.box.basis[0][0] = gen->mEmission.box.dimensions.x = scale[0] * psCmdListArray[bankID][index]->emissionParameters[0];
        gen->mEmission.box.basis[1][1] = gen->mEmission.box.dimensions.y = scale[1] * psCmdListArray[bankID][index]->emissionParameters[1];
        gen->mEmission.box.basis[2][2] = gen->mEmission.box.dimensions.z = scale[2] * psCmdListArray[bankID][index]->emissionParameters[2];
        break;
    case PS_EMIT_SPHERE:
        gen->mEmission.sphere.polarRange = average * psCmdListArray[bankID][index]->emissionParameters[0];
        gen->mEmission.sphere.angle = average * psCmdListArray[bankID][index]->emissionParameters[1];
        break;
    }

    gen->mEmissionRadius = average * psCmdListArray[bankID][index]->radius;
    if (scaleDynamics == 1) {
        gen->mGravity *= average;
        gen->mVelocityMultiplier *= average;
        gen->mOptionFlags |= PS_OPTION_DYNAMICS_SCALING;
    }
    gen->mEmissionScale.x = scale[0];
    gen->mEmissionScale.y = scale[1];
    gen->mEmissionScale.z = scale[2];
}

void psSetRandomVelocityScaling(_psGenerator *gen, u8 enable)
{
    if (enable) {
        gen->mOptionFlags |= PS_OPTION_RANDOM_VELOCITY_SCALING;
    } else {
        gen->mOptionFlags &= ~PS_OPTION_RANDOM_VELOCITY_SCALING;
    }
}

void psSetNodeScaling(_psGenerator *gen, u8 enable)
{
    if (enable) {
        gen->mOptionFlags |= PS_OPTION_NODE_SCALING;
    } else {
        gen->mOptionFlags &= ~PS_OPTION_NODE_SCALING;
    }
}

void psSetTornadoScaling(_psGenerator *gen, u8 enable, u8 mode)
{
    if (enable) {
        gen->mOptionFlags |= PS_OPTION_TORNADO_SCALING;
    } else {
        gen->mOptionFlags &= ~PS_OPTION_TORNADO_SCALING;
    }

    if (mode) {
        gen->mOptionFlags |= PS_OPTION_TORNADO_SCALING_MODE;
    } else {
        gen->mOptionFlags &= ~PS_OPTION_TORNADO_SCALING_MODE;
    }
}

void psSetParticleTexScaling(_psGenerator *gen, u8 enable)
{
    if (enable) {
        gen->mOptionFlags |= PS_OPTION_PARTICLE_TEX_SCALING;
    } else {
        gen->mOptionFlags &= ~PS_OPTION_PARTICLE_TEX_SCALING;
    }
}

void psSetOffsetRotationInLocal(_psGenerator *gen, u8 enable, u8 mode)
{
    if (enable) {
        gen->mOptionFlags |= PS_OPTION_OFFSET_ROTATION_IN_LOCAL;

        if (mode) {
            gen->mOptionFlags |= PS_OPTION_OFFSET_ROTATION_IN_LOCAL_MODE;
        } else {
            gen->mOptionFlags &= ~PS_OPTION_OFFSET_ROTATION_IN_LOCAL_MODE;
        }
    } else {
        gen->mOptionFlags &= ~PS_OPTION_OFFSET_ROTATION_IN_LOCAL;
        gen->mOptionFlags &= ~PS_OPTION_OFFSET_ROTATION_IN_LOCAL_MODE;
    }
}

void psSetVelocityRotationInLocal(_psGenerator *gen, u8 enable)
{
    if (enable) {
        gen->mOptionFlags |= PS_OPTION_VELOCITY_ROTATION_IN_LOCAL;
    } else {
        gen->mOptionFlags &= ~PS_OPTION_VELOCITY_ROTATION_IN_LOCAL;
    }
}

void psUnlinkChildGensFromJObj(_psGenerator *gen)
{
    gen->mOptionFlags &= ~PS_OPTION_CHILD_GENS_ATTACHED;
}

void psLinkChildGensToJObj(_psGenerator *gen, _HSD_JObj *jobj)
{
    gen->mOptionFlags |= PS_OPTION_CHILD_GENS_ATTACHED;
    gen->mJObj = jobj;
}

u32 psGetParticleChildCount(_psGenerator *gen)
{
    u32 count = 0;
    _psGenerator *generator;

    for (generator = activeGenerator; generator != NULL; generator = generator->next) {
        if (generator->mFamilyID == gen->mFamilyID) {
            count += generator->mNumChildParticles;
        }
    }
    return count;
}

u32 psGetGeneratorChildMaxLife(_psGenerator *gen)
{
    u32 maxLife = gen->mRemainFrames;
    _psGenerator *generator;

    for (generator = activeGenerator; generator != NULL; generator = generator->next) {
        if (generator->mFamilyID == gen->mFamilyID && generator->mRemainFrames > maxLife) {
            maxLife = generator->mRemainFrames;
        }
    }
    return maxLife;
}

static inline void releasePointJObj(_psParticle *particle)
{
    u32 index;

    if (!(particle->flags & PS_FLAG_POINT_JOBJ)) {
        return;
    }

    index = (particle->flags & PS_POINT_JOBJ_INDEX_MASK) >> PS_POINT_JOBJ_INDEX_SHIFT;
    if (psPointJObj[index] != NULL) {
        HSD_JObjUnref(psPointJObj[index]);
        psPointJObj[index] = NULL;
    }
}

void psKillGeneratorChild(_psGenerator *gen)
{
    _psParticle *next;
    _psParticle *parent;
    _psParticle *particle;
    u16 familyID = gen->mFamilyID;

    parent = NULL;
    particle = _psListGetFirst(gen->mListGroup);
    while (particle != NULL) {
        next = particle->next;
        if (particle->familyID == familyID && particle->mGenerator != NULL && particle->mGenerator == gen) {
            if (particle->mGenerator != NULL) {
                particle->mGenerator->mNumChildParticles--;
            }
            if (particle->appSRT != NULL) {
                psRemoveParticleAppSRT(particle);
            }
            releasePointJObj(particle);
            _psListDelete(particle, parent);
        } else {
            parent = particle;
        }
        particle = next;
    }
}

void psKillFamily(u16 familyID, int listGroup)
{
    _psParticle *next;
    _psParticle *parent = NULL;
    _psParticle *particle;

    particle = _psListGetFirst(listGroup);
    while (particle != NULL) {
        next = particle->next;
        if (particle->familyID == familyID) {
            if (particle->mGenerator != NULL) {
                particle->mGenerator->mNumChildParticles--;
            }
            if (particle->appSRT != NULL) {
                psRemoveParticleAppSRT(particle);
            }
            releasePointJObj(particle);
            _psListDelete(particle, parent);
        } else {
            parent = particle;
        }
        particle = next;
    }

    psKillGeneratorID(familyID);
}

void psDeletePntJObjwithParticle(_psParticle *particle)
{
    releasePointJObj(particle);
}

void psSetPointJObjNodup(_HSD_JObj *jobj, int id)
{
    int i;

    if (id < 0 || id > PS_NUM_POINT_JOBJ) {
        return;
    }

    for (i = 0; i < PS_NUM_POINT_JOBJ; i++) {
        _HSD_JObj *old = psPointJObj[i];
        if (old == jobj) {
            HSD_JObjUnref(old);
            psPointJObj[i] = NULL;
        }
    }

    if (id == 0) {
        return;
    }

    if (psPointJObj[id - 1] != NULL) {
        HSD_JObjUnref(psPointJObj[id - 1]);
    }
    psPointJObj[id - 1] = jobj;
    HSD_JObjRef(jobj);
}

void psSetPointJObj(int id, _HSD_JObj *jobj)
{
    if (id < 0 || id > PS_NUM_POINT_JOBJ) {
        return;
    }

    if (id != 0) {
        if (psPointJObj[id - 1] != jobj) {
            if (psPointJObj[id - 1] != NULL) {
                HSD_JObjUnref(psPointJObj[id - 1]);
            }
            psPointJObj[id - 1] = jobj;
            HSD_JObjRef(jobj);
        }
        return;
    }

    {
        int i;

        for (i = 0; i < PS_NUM_POINT_JOBJ; i++) {
            _HSD_JObj *old = psPointJObj[i];
            if (old == jobj) {
                HSD_JObjUnref(old);
                psPointJObj[i] = NULL;
            }
        }
    }
}
