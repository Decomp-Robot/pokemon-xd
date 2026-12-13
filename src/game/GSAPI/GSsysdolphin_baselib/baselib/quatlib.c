#include <GSAPI/GSsysdolphin_baselib/baselib/quatlib.h>
#include <math.h>

#define QUATLIB_EPSILON 1e-10f
#define QUATLIB_PI 3.14159265358979323846

static inline void QuatWeightedSum(Quaternion *out, const Quaternion *first, const Quaternion *second,
                                   f32 firstWeight, f32 secondWeight)
{
    out->x = firstWeight * first->x + secondWeight * second->x;
    out->y = firstWeight * first->y + secondWeight * second->y;
    out->z = firstWeight * first->z + secondWeight * second->z;
    out->w = firstWeight * first->w + secondWeight * second->w;
}

static void QuatArcWeights(f32 dot, f32 blend, f32 *firstWeight, f32 *secondWeight)
{
    f32 sinAngle;
    f32 complement;
    f32 angle;

    angle = acos(dot);
    sinAngle = sin(angle);
    complement = 1.0f - blend;
    *firstWeight = (f32)sin(complement * angle) / sinAngle;
    *secondWeight = (f32)sin(blend * angle) / sinAngle;
}

static inline void QuatHalfArcBlend(Quaternion *out, const Quaternion *first, const Quaternion *second,
                                    f32 segmentBlend)
{
    const f64 halfPi = QUATLIB_PI / 2.0;
    f32 firstAngle;
    f32 secondAngle;
    f32 firstWeight;
    f32 secondWeight;

    firstAngle = halfPi * (1.0f - segmentBlend);
    firstWeight = sin(firstAngle);
    secondAngle = halfPi * segmentBlend;
    secondWeight = sin(secondAngle);
    QuatWeightedSum(out, first, second, firstWeight, secondWeight);
}

static void EulerHalfAngleSinCos(const GSvec *rotation, GSvec *cosines, GSvec *sines)
{
    cosines->x = cos(rotation->x * 0.5f);
    cosines->y = cos(rotation->y * 0.5f);
    cosines->z = cos(rotation->z * 0.5f);
    sines->x = sin(rotation->x * 0.5f);
    sines->y = sin(rotation->y * 0.5f);
    sines->z = sin(rotation->z * 0.5f);
}

int QuatSlerp(Quaternion *first, Quaternion *second, Quaternion *out, f32 blend)
{
    f32 dot;

    dot = first->x * second->x + first->y * second->y + first->z * second->z + first->w * second->w;

    if (1.0f + dot > QUATLIB_EPSILON) {
        f32 firstWeight;
        f32 secondWeight;

        if (1.0f - dot > QUATLIB_EPSILON) {
            QuatArcWeights(dot, blend, &firstWeight, &secondWeight);
        } else {
            firstWeight = 1.0 - blend;
            secondWeight = blend;
        }
        QuatWeightedSum(out, first, second, firstWeight, secondWeight);
    } else {
        const f32 midpoint = 0.5f;
        const f32 segmentScale = 1.0f / midpoint;

        out->x = -first->y;
        out->y = first->x;
        out->z = -first->w;
        out->w = first->z;

        if (blend < midpoint) {
            QuatHalfArcBlend(out, first, second, segmentScale * blend);
        } else {
            blend -= midpoint;
            QuatHalfArcBlend(out, first, second, segmentScale * blend);
        }
    }
    return 1;
}

int EulerToQuat(const GSvec *rotation, f32 *quaternion)
{
    enum QuaternionComponent {
        QUATERNION_X,
        QUATERNION_Y,
        QUATERNION_Z,
        QUATERNION_W
    };

    GSvec cosines;
    GSvec sines;
    f32 cosYcosZ;
    f32 sinYsinZ;

    EulerHalfAngleSinCos(rotation, &cosines, &sines);

    cosYcosZ = cosines.y * cosines.z;
    sinYsinZ = sines.y * sines.z;
    quaternion[QUATERNION_W] = cosines.x * cosYcosZ + sines.x * sinYsinZ;
    quaternion[QUATERNION_X] = sines.x * cosYcosZ - cosines.x * sinYsinZ;
    quaternion[QUATERNION_Y] = cosines.z * (cosines.x * sines.y)
                            + sines.z * (sines.x * cosines.y);
    quaternion[QUATERNION_Z] = sines.z * (cosines.x * cosines.y)
                            - cosines.z * (sines.x * sines.y);
    return 1;
}
