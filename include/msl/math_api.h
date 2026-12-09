#ifndef MSL_MATH_API_H
#define MSL_MATH_API_H

#define M_PI 3.14159265358979323846f

#ifdef __cplusplus
extern "C" {
#endif

double sin(double x);
double cos(double x);
double tan(double x);
double atan2(double y, double x);
double pow(double base, double exponent);
double ceil(double x);
double fmod(double numerator, double denominator);

double acos(double x);
double asin(double x);
double fabs(double x);
float sinf(float x);
float cosf(float x);
float tanf(float x);
float acosf(float x);
float powf(float base, float exponent);
float atan2f(float y, float x);
double ldexp(double x, int exp);
double scalbn(double x, int n);
double copysign(double x, double y);
double floor(double x);

#ifndef __MWERKS__
float fabsf(float x);
#endif

#ifdef __cplusplus
}

namespace std {
inline float fabsf(float x)
{
    return (float)::fabs(x);
}

inline float fmodf(float x, float y)
{
    return (float)::fmod(x, y);
}

float sinf(float angle);
float cosf(float angle);
float powf(float base, float exponent);
float pow(float base, float exponent);
float atan2f(float y, float x);
float sqrtf(float value);
}
#endif

#endif
