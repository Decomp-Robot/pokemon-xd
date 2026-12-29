#ifndef MSL_MATH_SQRT_IMPL_H
#define MSL_MATH_SQRT_IMPL_H

#include <libc/fpclassify.h>
#include <msl/math_api.h>
#include <msl/math_special.h>

#ifdef __cplusplus
namespace std {
extern inline float sqrtf(float value)
#else
static inline float sqrtf(float value)
#endif
{
    const double half = 0.5;
    const double three = 3.0;
    if (value > 0.0f) {
        double positiveValue = value;
        double estimate = __frsqrte(positiveValue);
        estimate = half * estimate * (three - estimate * estimate * positiveValue);
        estimate = half * estimate * (three - estimate * estimate * positiveValue);
        estimate = half * estimate * (three - estimate * estimate * positiveValue);
        return (float)(positiveValue * estimate);
    } else if (value < 0.0) {
        return NAN;
    } else if (fpclassify(value) == FP_NAN) {
        return NAN;
    } else {
        return value;
    }
}
#ifdef __cplusplus
}
#endif

#endif
