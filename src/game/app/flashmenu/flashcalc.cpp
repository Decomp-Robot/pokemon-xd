#include <flashcalc.h>
#include <limits.h>

#define MIN(a, b) ((a) < (b) ? (a) : (b))

static const s16 CXFORM_MULTIPLIER_SCALE = 1 << CXFORM_MULTIPLIER_FRACTION_BITS;

static void SetIdentity(FLASHMATRIXF* matrix)
{
    matrix->m01 = matrix->m10 = matrix->tx = matrix->ty = 0.0f;
    matrix->m00 = matrix->m11 = 1.0f;
}

static f32 ToReal(s32 value)
{
    return (f32)value;
}

static f32 blend(s32 first, s32 second, f32 t)
{
    return t * (second - first) + first;
}

extern "C" void flcalcBezier3(GSvec2* point, GSvec2* control, f32 t)
{
    f32 inverseSquared = (1.0f - t) * (1.0f - t);
    f32 parameterSquared = t * t;

    point->x = control[0].x * inverseSquared + 2.0f * control[1].x * (1.0f - t) * t + control[2].x * parameterSquared;
    point->y = control[0].y * inverseSquared + 2.0f * control[1].y * (1.0f - t) * t + control[2].y * parameterSquared;
}

extern "C" void flcalcConvFlashMatrix(FLASHMATRIXF* matrix, FLASHMATRIX* flashMatrix)
{
    f32 m00 = ToReal(flashMatrix->m00);
    f32 m01 = ToReal(flashMatrix->m01);
    f32 m10 = ToReal(flashMatrix->m10);
    f32 m11 = ToReal(flashMatrix->m11);
    f32 tx = ToReal(flashMatrix->tx);
    f32 ty = ToReal(flashMatrix->ty);

    matrix->m00 = m00 / FLASH_MATRIX_FIXED_ONE;
    matrix->m01 = m01 / FLASH_MATRIX_FIXED_ONE;
    matrix->m10 = m10 / FLASH_MATRIX_FIXED_ONE;
    matrix->m11 = m11 / FLASH_MATRIX_FIXED_ONE;
    matrix->tx = tx / FLASH_TWIPS_PER_PIXEL;
    matrix->ty = ty / FLASH_TWIPS_PER_PIXEL;
}

static f32 blend(f32 first, f32 second, f32 t)
{
    return t * (second - first) + first;
}

extern "C" u32 flcalcBlendColor(u32 first, u32 second, f32 t)
{
    f32 firstAlpha = (f32)(first & 0xff);
    f32 firstRed = (f32)(first >> 24);
    f32 firstGreen = (f32)((first >> 16) & 0xff);
    f32 firstBlue = (f32)((first >> 8) & 0xff);

    u32 red = (u32)blend(firstRed, (f32)(second >> 24), t);
    u32 alpha = (u32)blend(firstAlpha, (f32)(second & 0xff), t);
    u32 green = (u32)blend(firstGreen, (f32)((second >> 16) & 0xff), t);
    u32 blue = (u32)blend(firstBlue, (f32)((second >> 8) & 0xff), t);

    return alpha | (red << 24) | (green << 16) | (blue << 8);
}

extern "C" s32 flcalcBlend(s32 first, s32 second, f32 t)
{
    return (s32)blend(first, second, t);
}

static inline void resetCxform(FLASHCXFORM* transform)
{
    transform->alphaMultiplier = transform->blueMultiplier = transform->greenMultiplier =
        transform->redMultiplier = 1 << CXFORM_MULTIPLIER_FRACTION_BITS;
    transform->redAddend = 0;
    transform->greenAddend = 0;
    transform->blueAddend = 0;
    transform->alphaAddend = 0;
}

extern "C" void flcalcCreateCxform(FLASHCXFORM* transform, u32 color)
{
    resetCxform(transform);
    transform->redMultiplier = (s16)((color >> 24) & 0xff);
    transform->greenMultiplier = (s16)((color >> 16) & 0xff);
    transform->blueMultiplier = (s16)((color >> 8) & 0xff);
    transform->alphaMultiplier = (s16)(color & 0xff);
}

extern "C" u32 flcalcMultiTransformColor(const FLASHCXFORM* transform, u32 color)
{
    u32 red = (color >> 24) & 0xff;
    u32 green = (color >> 16) & 0xff;
    u32 blue = (color >> 8) & 0xff;
    u32 alpha = color & 0xff;
    red = MIN(((red * transform->redMultiplier) >> CXFORM_MULTIPLIER_FRACTION_BITS) + transform->redAddend, UCHAR_MAX);
    green = MIN(((green * transform->greenMultiplier) >> CXFORM_MULTIPLIER_FRACTION_BITS) + transform->greenAddend, UCHAR_MAX);
    blue = MIN(((blue * transform->blueMultiplier) >> CXFORM_MULTIPLIER_FRACTION_BITS) + transform->blueAddend, UCHAR_MAX);
    alpha = MIN(((alpha * transform->alphaMultiplier) >> CXFORM_MULTIPLIER_FRACTION_BITS) + transform->alphaAddend, UCHAR_MAX);
    return alpha | (red << 24) | (green << 16) | (blue << 8);
}

extern "C" void flcalcUnitCxform(FLASHCXFORM* transform)
{
    resetCxform(transform);
}

extern "C" void flcalcMulCxform(FLASHCXFORM* destination,
                                FLASHCXFORM* first,
                                FLASHCXFORM* second)
{
    destination->redMultiplier = (s16)((first->redMultiplier * second->redMultiplier) / CXFORM_MULTIPLIER_SCALE);
    destination->greenMultiplier = (s16)((first->greenMultiplier * second->greenMultiplier) / CXFORM_MULTIPLIER_SCALE);
    destination->blueMultiplier = (s16)((first->blueMultiplier * second->blueMultiplier) / CXFORM_MULTIPLIER_SCALE);
    destination->alphaMultiplier = (s16)((first->alphaMultiplier * second->alphaMultiplier) / CXFORM_MULTIPLIER_SCALE);
    destination->redAddend = (s16)(first->redAddend + second->redAddend);
    destination->greenAddend = (s16)(first->greenAddend + second->greenAddend);
    destination->blueAddend = (s16)(first->blueAddend + second->blueAddend);
    destination->alphaAddend = (s16)(first->alphaAddend + second->alphaAddend);
}

void flcalcMulMatrixf(FLASHMATRIXF* destination, FLASHMATRIXF* first, FLASHMATRIXF* second)
{
    destination->m00 = first->m00 * second->m00 + first->m01 * second->m10;
    destination->m01 = first->m00 * second->m01 + first->m01 * second->m11;
    destination->m10 = first->m10 * second->m00 + first->m11 * second->m10;
    destination->m11 = first->m10 * second->m01 + first->m11 * second->m11;
    destination->tx = second->tx + (first->tx * second->m00 + first->ty * second->m10);
    destination->ty = second->ty + (first->tx * second->m01 + first->ty * second->m11);
}

void flcalcUnitMatrix2(FLASHMATRIX* matrix)
{
    matrix->m00 = FLASH_MATRIX_FIXED_ONE;
    matrix->m01 = 0;
    matrix->m10 = 0;
    matrix->m11 = FLASH_MATRIX_FIXED_ONE;
    matrix->tx = 0;
    matrix->ty = 0;
}

void flcalcUnitMatrix(FLASHMATRIXF* matrix)
{
    matrix->m00 = 1.0f;
    matrix->m01 = 0.0f;
    matrix->m10 = 0.0f;
    matrix->m11 = 1.0f;
    matrix->tx = 0.0f;
    matrix->ty = 0.0f;
}

void flcalcMatrixCopy(FLASHMATRIXF* destination, FLASHMATRIXF* source)
{
    *destination = *source;
}

void flcalcMatrixTranslate(FLASHMATRIXF* destination, FLASHMATRIXF* matrix, GSvec2* translation)
{
    f32 x = translation->x;
    f32 y = translation->y;
    FLASHMATRIXF local;
    SetIdentity(&local);
    local.tx = x;
    local.ty = y;
    flcalcMulMatrixf(destination, matrix, &local);
}

void flcalcMatrixScale(FLASHMATRIXF* destination, FLASHMATRIXF* matrix, GSvec2* scale)
{
    f32 scaleX = scale->x;
    f32 scaleY = scale->y;
    FLASHMATRIXF local;
    SetIdentity(&local);
    local.m00 = scaleX;
    local.m11 = scaleY;
    destination->m00 = matrix->m00 * local.m00 + matrix->m01 * local.m10;
    destination->m01 = matrix->m00 * local.m01 + matrix->m01 * local.m11;
    destination->m10 = matrix->m10 * local.m00 + matrix->m11 * local.m10;
    destination->m11 = matrix->m10 * local.m01 + matrix->m11 * local.m11;
    destination->tx = matrix->tx;
    destination->ty = matrix->ty;
}

void flcalcMatrix(GSvec2* destination, FLASHMATRIXF* matrix, GSvec2* point)
{
    GSvec2 source = *point;
    f32 m00 = matrix->m00;
    f32 m01 = matrix->m01;
    f32 m10 = matrix->m10;
    f32 m11 = matrix->m11;
    destination->x = matrix->tx + (m00 * source.x + m10 * source.y);
    destination->y = matrix->ty + (m01 * source.x + m11 * source.y);
}
