#ifndef MSL_MATH_SPECIAL_H
#define MSL_MATH_SPECIAL_H

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned long __float_nan[];

#ifdef __cplusplus
}
#endif

#define NAN (*(float *)&__float_nan[0])

#define HUGE_VALF (1.0f / 0.0f)
#define INFINITY  (1.0f / 0.0f)

#endif
