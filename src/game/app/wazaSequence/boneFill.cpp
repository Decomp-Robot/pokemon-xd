#include <app/wazaSequence/boneFill.h>
#include <GSAPI/GSvec/GSvec.h>
#include <GSpart.h>
#include <ModelSequence.h>
#include <math.h>

static inline _GSmodel* GetModel(const ModelSequence* sequence)
{
    return sequence->model;
}

boneFillEffect::~boneFillEffect()
{
    Stop();
}

void boneFillEffect::_stop()
{
    mModelSequence = 0;
    if (mGenerator) {
        GSparticleDestroyGenerator(mGenerator, true);
        mGenerator = 0;
    }
}

bool boneFillEffect::_update(f32 delta)
{
    if (!mModelSequence) {
        return false;
    }
    if (!mGenerator) {
        return false;
    }

    _GSmodel* model = GetModel(mModelSequence);
    if (!model) {
        return false;
    }
    if (!GSparticleIsGeneratorAlive(mGenerator)) {
        return false;
    }

    GSvec partPositions[2];
    GSpart* part;
    int i;
    for (i = 0; i < 2; i++) {
        part = GSmodelGetPart(model, mPartIndices[i]);
        if (!part) {
            return false;
        }
        GSpartGetTransform(part, &partPositions[i], 0, 0);
        GSpartFree(part);
    }

    GSparticleSetGeneratorPosition(mGenerator, &partPositions[0]);

    GSvec scale;
    GSvec direction = partPositions[1] - partPositions[0];
    f32 length = PSVECMag(&direction);

    scale.x = scale.y = scale.z = length / mBaseLength;
    GSparticleSetGeneratorScale(mGenerator, &scale, false, false);

    if (length > 0.00001f) {
        if (length != 0.0f) {
            PSVECScale(&direction, &direction, 1.0f / length);
        }
        GSvec rotation;
        rotation.x = -(f32)asin(direction.y);
        rotation.y = atan2(direction.x, direction.z);
        rotation.z = 0.0f;
        GSparticleSetGeneratorRotation(mGenerator, &rotation);
    }
    return true;
}

bool boneFillEffect::_start()
{
    if (!mParticleBank) {
        return false;
    }
    if (!mModelSequence) {
        return false;
    }

    ModelSequence* sequence = mModelSequence;
    if (!GetModel(sequence)) {
        return false;
    }

    const TemplateExpFileHeader* motion = sequence->templates + sequence->motionType;
    if (!motion) {
        return false;
    }

    mPartIndices[0] = motion->cameraParts[mStartJoint];
    if (mPartIndices[0] < 0) {
        return false;
    }
    mPartIndices[1] = motion->cameraParts[mEndJoint];
    if (mPartIndices[1] < 0) {
        return false;
    }

    mGenerator = GSparticleCreateGenerator(mParticleBank, 0, false);
    if (!mGenerator) {
        return false;
    }

    return _update(0.0f);
}

boneFillEffect::boneFillEffect(_GSparticleBank* bank, enumNullJointName startJoint,
                               enumNullJointName endJoint, f32 baseLength)
{
    mParticleBank = bank;
    mGenerator = 0;
    mModelSequence = 0;
    mBaseLength = baseLength;
    mStartJoint = startJoint;
    mEndJoint = endJoint;
}
