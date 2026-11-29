#ifndef GS_MATH_IMPL_H
#define GS_MATH_IMPL_H

#include <GSmath.h>
#include <msl/math_inline.h>

extern "C" {
inline void GSvecAdd(GSvec *out, const GSvec *first, const GSvec *second)
{
    PSVECAdd((const Vec*)first, (const Vec*)second, (Vec*)out);
}

inline void GSvecTransform(GSvec *out, const GSmtx *matrix, const GSvec *value)
{
    PSMTXMultVec(matrix->m, (const Vec*)value, (Vec*)out);
}

inline f32 GSvecSquareDistance(const GSvec *first, const GSvec *second)
{
    return PSVECSquareDistance((const Vec*)first, (const Vec*)second);
}

inline f32 GSvec2Length(const GSvec2 *value)
{
    return std::sqrtf(value->x * value->x + value->y * value->y);
}

inline void GSvec2Rot(GSvec2 *out, const GSvec2 *value, f32 angle)
{
    f32 cosine = std::cosf(angle);
    f32 sine = std::sinf(angle);
    f32 xResult = value->x * cosine + value->y * sine;
    f32 yResult = -value->x * sine + value->y * cosine;
    out->x = xResult;
    out->y = yResult;
}

inline void GSvec2Sub(GSvec2 *out, GSvec2 *first, GSvec2 *second)
{
    out->x = first->x - second->x;
    out->y = first->y - second->y;
}

inline void GSvec2Set(GSvec2 *out, f32 x, f32 y)
{
    out->x = x;
    out->y = y;
}

inline void GSmtxMakeYRotation(GSmtx *out, f32 angle)
{
    PSMTXRotRad(out->m, 'Y', angle);
}
}

#include <msl/math_sqrt_impl.h>

#endif
