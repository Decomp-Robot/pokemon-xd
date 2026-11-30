#ifndef WAZA_SEQUENCE_BONEFILL_H
#define WAZA_SEQUENCE_BONEFILL_H

#include <GSeffect.h>
#include <GSparticle.h>
#include <app/wazaSequence/nullJointName.h>

class ModelSequence;

class boneFillEffect : public GSeffect {
public:
    boneFillEffect(_GSparticleBank* bank, enumNullJointName startJoint,
                   enumNullJointName endJoint, f32 baseLength);

    _GSparticleBank* mParticleBank;
    _GSparticleGen* mGenerator;
    ModelSequence* mModelSequence;
    enumNullJointName mStartJoint;
    enumNullJointName mEndJoint;
    s32 mPartIndices[2];
    f32 mBaseLength;

    virtual ~boneFillEffect();
    virtual bool _start();
    virtual void _stop();
    virtual bool _update(f32 delta);
};

#endif
