#ifndef FLASHCALC_H
#define FLASHCALC_H

#include <types.h>
#include <GSmathTypes.h>

static const s32 FLASH_TWIPS_PER_PIXEL = 20;
static const s32 FLASH_MATRIX_FIXED_ONE = 65536;
static const int CXFORM_MULTIPLIER_FRACTION_BITS = 8;

typedef struct FLASHCXFORM {
    s16 alphaMultiplier;
    s16 alphaAddend;
    s16 redMultiplier;
    s16 redAddend;
    s16 greenMultiplier;
    s16 greenAddend;
    s16 blueMultiplier;
    s16 blueAddend;
} FLASHCXFORM;

/* Affine transform as stored in a Flash MATRIX record. The linear
 * coefficients are 16.16 fixed point and the translation is in twips. */
typedef struct FLASHMATRIX {
    s32 m00;
    s32 m01;
    s32 m10;
    s32 m11;
    s32 tx;
    s32 ty;
} FLASHMATRIX;

/* The same transform in the float form the renderer transforms points with. */
typedef struct FLASHMATRIXF {
    f32 m00;
    f32 m01;
    f32 m10;
    f32 m11;
    f32 tx;
    f32 ty;
} FLASHMATRIXF;

#ifdef __cplusplus
extern "C" {
#endif

void flcalcBezier3(GSvec2* point, GSvec2* control, f32 t);
void flcalcConvFlashMatrix(FLASHMATRIXF* matrix, FLASHMATRIX* flashMatrix);
u32 flcalcBlendColor(u32 first, u32 second, f32 t);
s32 flcalcBlend(s32 first, s32 second, f32 t);
void flcalcCreateCxform(FLASHCXFORM* transform, u32 color);
u32 flcalcMultiTransformColor(const FLASHCXFORM* transform, u32 color);
void flcalcUnitCxform(FLASHCXFORM* transform);
void flcalcMulCxform(FLASHCXFORM* destination, FLASHCXFORM* first, FLASHCXFORM* second);
void flcalcMulMatrixf(FLASHMATRIXF* destination, FLASHMATRIXF* first, FLASHMATRIXF* second);
void flcalcUnitMatrix2(FLASHMATRIX* matrix);
void flcalcUnitMatrix(FLASHMATRIXF* matrix);
void flcalcMatrixCopy(FLASHMATRIXF* destination, FLASHMATRIXF* source);
void flcalcMatrixTranslate(FLASHMATRIXF* destination, FLASHMATRIXF* matrix, GSvec2* translation);
void flcalcMatrixScale(FLASHMATRIXF* destination, FLASHMATRIXF* matrix, GSvec2* scale);
void flcalcMatrix(GSvec2* destination, FLASHMATRIXF* matrix, GSvec2* point);

#ifdef __cplusplus
}
#endif

#endif
