#ifndef MSL_MATH_INLINE_H
#define MSL_MATH_INLINE_H

#include <msl/math_api.h>

#ifdef __cplusplus

namespace std {
inline float pow(float base, float exponent)
{
    return powf(base, exponent);
}

inline float powf(float base, float exponent)
{
    return (float)::pow(base, exponent);
}

inline float cosf(float angle)
{
    return (float)::cos(angle);
}

inline float atan2f(float y, float x)
{
    return (float)::atan2(y, x);
}

__declspec(weak) float sinf(float angle)
{
    return (float)::sin(angle);
}
}

#elif defined(__MWERKS__) && !defined(MSL_MATH_IMPLEMENTATION)
#if !__option(dont_inline)
extern inline double fabs(double value)
{
    return __fabs(value);
}
#endif
#endif

#endif
