#include <GSAPI/GSsysdolphin_baselib/particle/particle.h>
#include <GSAPI/GSsysdolphin_baselib/particle/psappsrt.h>
#include <hsd/jobj.h>
#include <dolphin/os.h>
#include <dolphin/gx/GXEnum.h>

static const int PS_ALPHA_COMPARE_SHIFT = 3;
static const int PS_ALPHA_OP_SHIFT = 6;
static const int PS_DEFAULT_SORT_ORDER = 4;
static const u8 PS_PALETTE_AUTO = 255;
static const u8 PS_COLOR_MAX = 255;
static const u8 PS_ALPHA_NONZERO = 1;
static const int PS_POINT_JOBJ_CLEAR = 0;

u16 g_ps_token;
u16 numPeakPSAppSRT;
u16 numPeakGenerators;
u16 numPeakParticles;
u16 numActivePSAppSRT;
u16 numActiveGenerators;
u16 numActiveParticles;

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
        gen->mEmission.radial.azimuthStart =
            average * psCmdListArray[bankID][index]->mEmission.radial.azimuthStart;
        gen->mEmission.radial.azimuthEnd =
            average * psCmdListArray[bankID][index]->mEmission.radial.azimuthEnd;
        break;
    case PS_EMIT_LINE:
        gen->mEmission.line.x = scale[0] * psCmdListArray[bankID][index]->mEmission.line.x;
        gen->mEmission.line.y = scale[1] * psCmdListArray[bankID][index]->mEmission.line.y;
        gen->mEmission.line.z = scale[2] * psCmdListArray[bankID][index]->mEmission.line.z;
        break;
    case PS_EMIT_CONE:
    case PS_EMIT_CYLINDER:
        gen->mEmission.radial.azimuthStart =
            average * psCmdListArray[bankID][index]->mEmission.radial.azimuthStart;
        gen->mEmission.radial.azimuthEnd =
            average * psCmdListArray[bankID][index]->mEmission.radial.azimuthEnd;
        gen->mEmission.radial.height =
            average * psCmdListArray[bankID][index]->mEmission.radial.height;
        break;
    case PS_EMIT_BOX:
        gen->mEmission.box.basis[0][0] =
            gen->mEmission.box.dimensions.x = scale[0] * psCmdListArray[bankID][index]->mEmission.boxDimensions.x;
        gen->mEmission.box.basis[1][1] =
            gen->mEmission.box.dimensions.y = scale[1] * psCmdListArray[bankID][index]->mEmission.boxDimensions.y;
        gen->mEmission.box.basis[2][2] =
            gen->mEmission.box.dimensions.z = scale[2] * psCmdListArray[bankID][index]->mEmission.boxDimensions.z;
        break;
    case PS_EMIT_SPHERE:
        gen->mEmission.sphere.polarRange =
            average * psCmdListArray[bankID][index]->mEmission.sphere.polarRange;
        gen->mEmission.sphere.secondaryParameter =
            average * psCmdListArray[bankID][index]->mEmission.sphere.secondaryParameter;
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
        gen->mOptionFlags |= PS_OPTION_TORNADO_VELOCITY_SCALING;
    } else {
        gen->mOptionFlags &= ~PS_OPTION_TORNADO_VELOCITY_SCALING;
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

static inline void deleteParticle(_psParticle *particle, _psParticle *previous)
{
    if (particle->mGenerator != NULL) {
        particle->mGenerator->mNumChildParticles--;
    }
    if (particle->appSRT != NULL) {
        psRemoveParticleAppSRT(particle);
    }
    releasePointJObj(particle);
    _psListDelete(particle, previous);
}

void psKillGeneratorChild(_psGenerator *gen)
{
    _psParticle *next;
    _psParticle *previous;
    _psParticle *particle;
    u16 familyID = gen->mFamilyID;

    previous = NULL;
    particle = _psListGetFirst(gen->mListGroup);
    while (particle != NULL) {
        next = particle->next;
        if (particle->familyID == familyID && particle->mGenerator != NULL &&
            particle->mGenerator == gen) {
            deleteParticle(particle, previous);
        } else {
            previous = particle;
        }
        particle = next;
    }
}

void psKillFamily(u16 familyID, int listGroup)
{
    _psParticle *next;
    _psParticle *previous = NULL;
    _psParticle *particle;

    particle = _psListGetFirst(listGroup);
    while (particle != NULL) {
        next = particle->next;
        if (particle->familyID == familyID) {
            deleteParticle(particle, previous);
        } else {
            previous = particle;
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

    if (id == PS_POINT_JOBJ_CLEAR) {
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

    if (id != PS_POINT_JOBJ_CLEAR) {
        if (psPointJObj[id - 1] != jobj) {
            if (psPointJObj[id - 1] != NULL) {
                HSD_JObjUnref(psPointJObj[id - 1]);
            }
            psPointJObj[id - 1] = jobj;
            HSD_JObjRef(jobj);
        }
    } else {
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

void psKillAllParticle(void)
{
    _psParticle *particle;
    _psParticle *found;
    _psParticle *previous;
    _psParticle *next;
    int linkNo;

    for (linkNo = 0; linkNo < PS_NUM_LINK; linkNo++) {
        particle = _psListGetFirst(linkNo);

        while (particle != NULL) {
            next = particle->next;
            previous = NULL;
            found = _psListGetFirst(particle->linkNo);

            while (found != NULL) {
                if (found == particle) {
                    if (particle->mGenerator != NULL) {
                        particle->mGenerator->mNumChildParticles--;
                    }
                    if (particle->appSRT != NULL) {
                        psRemoveParticleAppSRT(particle);
                    }
                    releasePointJObj(found);
                    _psListDelete(found, previous);
                    break;
                }
                previous = found;
                found = found->next;
            }
            particle = next;
        }
    }
}

_psParticle *psGenerateParticle(int linkNo, u32 bankID, u32 reserved,
                                u32 flags, u32 texGroupID, const u8 *command,
                                u32 particleLife, BOOL addSharedPaletteFlag,
                                f32 x, f32 y, f32 z, f32 vx, f32 vy, f32 vz,
                                f32 size, f32 gravity,
                                f32 velocityMultiplier, _psGenerator *generator)
{
    return psGenerateParticle0(NULL, linkNo, bankID, flags, reserved,
                               flags, texGroupID, command, x, y, z, vx, vy, vz,
                               size, gravity, particleLife,
                               velocityMultiplier, addSharedPaletteFlag,
                               generator, TRUE);
}

const s32 *ptclref[PS_NUM_BANK];
_psFormGroup **psFormGroupArray[PS_NUM_BANK];
_psTexGroup **psTexGroupArray[PS_NUM_BANK];
_psCommandList **psCmdListArray[PS_NUM_BANK];
u32 psNumTexGroup[PS_NUM_BANK];
s32 psNumCmdList[PS_NUM_BANK];
_HSD_JObj *psPointJObj[PS_NUM_POINT_JOBJ];

_psParticle *psGenerateParticleID0(_psParticle *previous, int linkNo,
                                   int bankID, int index, BOOL interpret)
{
    _psCommandList *command;
    _psTexGroup *texGroup;
    u16 texGroupID;

    if (linkNo >= PS_NUM_PARTICLE_LINK) {
        return NULL;
    }
    if (bankID >= PS_NUM_BANK) {
        return NULL;
    }
    if (index >= psNumCmdList[bankID]) {
        return NULL;
    }
    command = psCmdListArray[bankID][index];
    if (command == NULL) {
        return NULL;
    }
    texGroup = psTexGroupArray[bankID][command->mTexGroup];
    texGroupID = command->mTexGroup;
    return psGenerateParticle0(previous, linkNo, bankID, (u32)texGroup, 0,
                               command->mFlags, texGroupID,
                               command->commands, 0.0f, 0.0f, 0.0f,
                               command->mVelocity.x, command->mVelocity.y,
                               command->mVelocity.z, command->mSize,
                               command->mGravity, command->mParticleLife,
                               command->mVelocityMultiplier,
                               texGroup != NULL ? texGroup->mFlags : FALSE,
                               NULL, interpret);
}

_psParticle *psGenerateParticle0(_psParticle *previous, int linkNo, u32 bankID,
                                 u32 reservedGroupData, u32 reserved, u32 flags,
                                 u32 texGroupID, const u8 *command,
                                 f32 x, f32 y, f32 z, f32 vx, f32 vy, f32 vz,
                                 f32 size, f32 gravity,
                                 u32 particleLife, f32 velocityMultiplier,
                                 BOOL addSharedPaletteFlag,
                                 _psGenerator *generator, BOOL interpret)
{
    _psParticle *particle;

    particle = _psListNew(previous, linkNo);
    if (particle == NULL) {
        return NULL;
    }
    if (generator != NULL) {
        particle->familyID = generator->mFamilyID;
    } else {
        particle->familyID = psGetNewIDNum();
    }
    particle->appSRT = NULL;
    if (generator != NULL && generator->mAppSRT != NULL) {
        psAttachParticleAppSRT(particle, generator->mAppSRT);
    }

    particle->mBank = bankID;
    particle->linkNo = linkNo;
    particle->flags = flags;
    particle->mTexGroup = texGroupID;

    particle->mPosition.x = x;
    particle->mPosition.y = y;
    particle->mPosition.z = z;
    particle->mVelocity.x = vx;
    particle->mVelocity.y = vy;
    particle->mVelocity.z = vz;
    particle->mSize = size;
    particle->mGravity = gravity;
    particle->mVelocityMultiplier = velocityMultiplier;

    particle->mNumFrames = particleLife + 1;
    particle->mCommandStream = command;
    particle->mReturnOffset = 0;
    particle->mCommandOffset = 0;
    if (addSharedPaletteFlag) {
        particle->flags |= PS_FLAG_SHARED_PALETTE;
    }
    particle->mCommandDelay = command != NULL;

    particle->mTextureIndex = 0;
    particle->mPaletteIndex = PS_PALETTE_AUTO;
    particle->mColor.r = particle->mColor.g =
        particle->mColor.b = particle->mColor.a = PS_COLOR_MAX;
    particle->mEnvColor.r = particle->mEnvColor.g =
        particle->mEnvColor.b = particle->mEnvColor.a = 0;
    particle->mEnvColorDuration = 0;
    particle->mColorDuration = 0;
    particle->mSizeFrames = 0;
    particle->mEnvColorFrames = 0;
    particle->mColorFrames = 0;
    particle->mAlphaCompare = (GX_GEQUAL << PS_ALPHA_COMPARE_SHIFT) |
                            (GX_AOP_AND << PS_ALPHA_OP_SHIFT) | GX_LEQUAL;
    if (((particle->flags >> PS_BLEND_MODE_SHIFT) & PS_BLEND_MODE_MASK) >=
        PS_BLEND_SUBTRACT) {
        particle->mAlphaRef0 = 0;
    } else {
        particle->mAlphaRef0 = PS_ALPHA_NONZERO;
    }

    particle->mAlphaRef1 = PS_COLOR_MAX;
    particle->mAlphaFrames = 0;
    particle->mAlphaDuration = 0;
    particle->mRotationFrames = 0;
    particle->mAngularAccel = 0.0f;
    particle->mRotationTargetOrVelocity = 0.0f;
    particle->mRotation = 0.0f;
    particle->mGenerator = generator;
    if (generator != NULL) {
        generator->mNumChildParticles++;
    }
    particle->mPointIndexBase = 0;
    particle->mTevBlendFrames = 0;
    particle->mTevBlendDuration = 0;
    particle->mTevBlend.intensity = PS_COLOR_MAX;
    particle->mTevBlend.alpha = PS_COLOR_MAX;
    particle->mChannelBlendFrames = 0;
    particle->mChannelBlendDuration = 0;
    particle->mChannelBlend.intensity = PS_COLOR_MAX;
    particle->mChannelBlend.alpha = PS_COLOR_MAX;
    particle->mAlphaScale = 1.0f;

    if (interpret != 0) {
        psInterpretParticle0(particle, NULL);
    }
    return particle;
}

void psRemoveParticle(void)
{
    int linkNo;
    _psParticle *particle;
    _psParticle *current;
    _psParticle *previous;
    _psParticle *next;
    int i;
    _HSD_JObj **jointSlot;

    for (linkNo = 0; linkNo < PS_NUM_LINK; ++linkNo) {
        for (particle = _psListGetFirst(linkNo); particle != NULL;
             particle = next) {
            next = particle->next;
            previous = NULL;
            for (current = _psListGetFirst(particle->linkNo); current != NULL;
                 current = current->next) {
                if (current == particle) {
                    _psGenerator *generator = particle->mGenerator;
                    if (generator != NULL) {
                        --generator->mNumChildParticles;
                    }
                    if (particle->appSRT != NULL) {
                        psRemoveParticleAppSRT(particle);
                    }
                    if (current->flags & PS_FLAG_POINT_JOBJ) {
                        int index = (current->flags & PS_POINT_JOBJ_INDEX_MASK) >>
                                    PS_POINT_JOBJ_INDEX_SHIFT;
                        _HSD_JObj **slot = &psPointJObj[index];
                        if (*slot != NULL) {
                            HSD_JObjUnref(*slot);
                            *slot = NULL;
                        }
                    }
                    _psListDelete(current, previous);
                    break;
                }
                previous = current;
            }
        }
    }

    psKillAllGenerator();
    _psListClear();

    for (i = 0; i < PS_NUM_BANK; ++i) {
        psNumCmdList[i] = 0;
        psNumTexGroup[i] = 0;
        psCmdListArray[i] = NULL;
        psTexGroupArray[i] = NULL;
        psFormGroupArray[i] = NULL;
        ptclref[i] = NULL;
    }
    for (i = 0, jointSlot = psPointJObj; i < PS_NUM_POINT_JOBJ;
         ++i, ++jointSlot) {
        if (*jointSlot != NULL) {
            HSD_JObjUnref(*jointSlot);
            *jointSlot = NULL;
        }
    }
}

void psInitParticle(u32 count)
{
    int i;

    _psLinkInit(count);
    numActiveParticles = 0;
    numPeakParticles = 0;

    for (i = 0; i < PS_NUM_BANK; i++) {
        psNumCmdList[i] = 0;
        psNumTexGroup[i] = 0;
        psCmdListArray[i] = NULL;
        psTexGroupArray[i] = NULL;
        psFormGroupArray[i] = NULL;
        ptclref[i] = NULL;
    }
    for (i = 0; i < PS_NUM_POINT_JOBJ; i++) {
        psPointJObj[i] = NULL;
    }
}

static inline s32 psDataBankFirstList(const _psDataBank *dataBank)
{
    return dataBank->commands.range.firstList;
}

void psInitDataBank(int bankID, _psDataBank *dataBank,
                    _psParticleData *particleData, const s32 *commandRemap,
                    _psFormData *formData)
{
    s32 firstList;
    s32 count;

    if (bankID >= PS_NUM_BANK) {
        return;
    }
    psInitDataBankLocate(dataBank, particleData, formData);
    if (formData != NULL &&
        (s32)formData->mNumFormGroups != (s32)particleData->mNumTexGroups) {
        OSPanic(__FILE__, 98,
                "illigal form data (strange number of group)\n");
    }
    ptclref[bankID] = commandRemap;
    psNumTexGroup[bankID] = particleData->mNumTexGroups;
    psTexGroupArray[bankID] = particleData->mTexGroups;
    if (formData != NULL) {
        psFormGroupArray[bankID] = formData->mFormGroups;
    } else {
        psFormGroupArray[bankID] = NULL;
    }
    switch (dataBank->mVersion) {
    case PS_BANK_WHOLE:
        psNumCmdList[bankID] = dataBank->commands.whole.count;
        psCmdListArray[bankID] = dataBank->commands.whole.lists;
        break;
    case PS_BANK_RANGE_64:
    case PS_BANK_RANGE_65:
    case PS_BANK_RANGE_66:
    case PS_BANK_RANGE_67:
        firstList = psDataBankFirstList(dataBank);
        count = dataBank->commands.range.count;
        psNumCmdList[bankID] = count + firstList;
        psCmdListArray[bankID] = dataBank->commands.range.lists - firstList;
        break;
    default:
        OSPanic(__FILE__, 128, "psInitDataBanks: unknown version\n");
        break;
    }
}

void psInitDataBankLocate(_psDataBank *dataBank,
                          _psParticleData *particleData,
                          _psFormData *formData)
{
    int i;
    int j;
    int numCommands;
    int numTexGroups;
    _psCommandList **commandList;

    switch (dataBank->mVersion) {
    case PS_BANK_WHOLE:
        numCommands = dataBank->commands.whole.count;
        commandList = dataBank->commands.whole.lists;
        i = 0;
        for (j = 0; j < numCommands; j++) {
            dataBank->commands.whole.lists[j] =
                (_psCommandList *)((u32)dataBank->commands.whole.lists[j] +
                                   (u32)dataBank);
        }
        break;
    case PS_BANK_RANGE_64:
    case PS_BANK_RANGE_65:
    case PS_BANK_RANGE_66:
    case PS_BANK_RANGE_67:
        i = dataBank->commands.range.firstList;
        numCommands = dataBank->commands.range.count + i;
        commandList = dataBank->commands.range.lists - i;
        for (j = 0; j < dataBank->commands.range.count; j++) {
            s32 commandOffset = (s32)dataBank->commands.range.lists[j];

            if (commandOffset != 0) {
                dataBank->commands.range.lists[j] =
                    (_psCommandList *)((u32)commandOffset + (u32)dataBank);
            }
        }
        break;
    }

    for (; i < numCommands; i++) {
        if (commandList[i] != NULL) {
            commandList[i]->mFlags &= ~PS_SORT_ORDER_MASK;
            commandList[i]->mFlags |= (PS_DEFAULT_SORT_ORDER << PS_SORT_ORDER_SHIFT);
        }
    }

    numTexGroups = particleData->mNumTexGroups;
    {
        _psTexGroup **texGroups = particleData->mTexGroups;

        for (i = 1; i <= numTexGroups; i++) {
            s32 texGroupOffset = (s32)particleData->mTexGroups[i - 1];

            if (texGroupOffset != 0) {
                particleData->mTexGroups[i - 1] =
                    (_psTexGroup *)((u32)texGroupOffset + (u32)particleData);
            }
        }

        for (i = 0; i < numTexGroups; i++) {
            if (texGroups[i] == NULL) {
                continue;
            }
            for (int image = 0; image < texGroups[i]->mNumImages; image++) {
                void *entry = texGroups[i]->mEntries[image];

                if (entry != NULL) {
                    texGroups[i]->mEntries[image] =
                        (void *)((u32)entry + (u32)particleData);
                }
            }
            if (texGroups[i]->mTexFormat == GX_TF_C4 ||
                texGroups[i]->mTexFormat == GX_TF_C8 ||
                texGroups[i]->mTexFormat == GX_TF_C14X2) {
                if ((texGroups[i]->mFlags & PS_TEX_SHARED_PALETTE) != 0) {
                    void *palette = texGroups[i]->mEntries[texGroups[i]->mNumImages];

                    if (palette != NULL) {
                        texGroups[i]->mEntries[texGroups[i]->mNumImages] =
                            (void *)((u32)palette + (u32)particleData);
                    }
                } else if (texGroups[i]->mNumPalettes != 0) {
                    for (j = texGroups[i]->mNumImages;
                         j < texGroups[i]->mNumImages +
                                 texGroups[i]->mNumPalettes;
                         j++) {
                        void *entry = texGroups[i]->mEntries[j];

                        if (entry != NULL) {
                            texGroups[i]->mEntries[j] =
                                (void *)((u32)entry + (u32)particleData);
                        }
                    }
                } else {
                    for (j = texGroups[i]->mNumImages;
                         j < texGroups[i]->mNumImages * 2;
                         j++) {
                        void *entry = texGroups[i]->mEntries[j];

                        if (entry != NULL) {
                            texGroups[i]->mEntries[j] =
                                (void *)((u32)entry + (u32)particleData);
                        }
                    }
                }
            }
        }
    }
    if (formData != NULL) {
        for (i = 1; i <= numTexGroups; i++) {
            s32 formGroupOffset = (s32)formData->mFormGroups[i - 1];

            if (formGroupOffset != 0) {
                _psFormGroup *formGroup;

                formData->mFormGroups[i - 1] =
                    (_psFormGroup *)((u32)formGroupOffset + (u32)formData);
                formGroup = formData->mFormGroups[i - 1];
                for (j = 0; j < formGroup->mNumEntries; j++) {
                    _psForm *entry = formGroup->mEntries[j];

                    if (entry != NULL) {
                        formGroup->mEntries[j] =
                            (_psForm *)((u32)entry + (u32)formData);
                    }
                }
            }
        }
    }
}
