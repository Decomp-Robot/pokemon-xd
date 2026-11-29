#ifndef _MATH_H_
#define _MATH_H_

#include <libc/fpclassify.h>
#include <msl/math_api.h>
#include <msl/math_special.h>

#ifdef __cplusplus
extern "C" {
#endif

double asin(double x);
double atan(double x);
double exp(double x);
double log(double x);
double sqrt(double value);

#if defined(__MWERKS__) && !defined(MSL_MATH_IMPLEMENTATION)
#pragma cplusplus on
#endif

#ifndef MSL_MATH_IMPLEMENTATION
extern inline float sqrtf(float value)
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
#else
float sqrtf(float value);
#endif

#if defined(__MWERKS__) && !defined(MSL_MATH_IMPLEMENTATION)
#define fabs(x) __fabs(x)
#endif

#if defined(__MWERKS__)
#define fabsf(x) __fabsf(x)
#endif

#if defined(__MWERKS__) && !defined(MSL_MATH_IMPLEMENTATION)
#pragma cplusplus reset
#endif

#ifdef __cplusplus
}
#endif

#endif
