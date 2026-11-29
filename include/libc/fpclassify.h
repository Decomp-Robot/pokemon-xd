#ifndef LIBC_FPCLASSIFY_H
#define LIBC_FPCLASSIFY_H

#define FP_NAN       1
#define FP_INFINITE  2
#define FP_ZERO      3
#define FP_NORMAL    4
#define FP_SUBNORMAL 5

#ifdef __cplusplus
extern "C" {
#endif

long __fpclassifyd(double value);
long __fpclassifyf(float value);

#if defined(__MWERKS__) && !defined(MSL_MATH_IMPLEMENTATION)
#if !__option(dont_inline)
extern inline long __fpclassifyf(float value)
{
    switch (*(long *)&value & 0x7f800000) {
    case 0x7f800000:
        if (*(long *)&value & 0x007fffff) return FP_NAN;
        return FP_INFINITE;
    case 0:
        if (*(long *)&value & 0x007fffff) return FP_SUBNORMAL;
        return FP_ZERO;
    }
    return FP_NORMAL;
}
#endif
#endif

#ifdef __cplusplus
}
#endif

#define fpclassify(x) (sizeof(x) == sizeof(float) ? __fpclassifyf((float)(x)) : __fpclassifyd((double)(x)))
#define isfinite(x) ((fpclassify(x) > FP_INFINITE))

#endif
