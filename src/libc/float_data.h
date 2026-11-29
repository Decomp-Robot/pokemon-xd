#ifndef LIBC_FLOAT_DATA_H
#define LIBC_FLOAT_DATA_H

#ifdef __cplusplus
extern "C" {
#endif

extern float __float_huge[];
/* Historical formatter-facing alias required by the shared special-value interface. */
extern float floatInfinity[];
extern double doubleMinNormal[];
extern double doubleMaxFinite[];
extern double conversionInfinity[];
extern double conversionMinNormal[];
extern double conversionMaxFinite[];

#ifdef __cplusplus
}
#endif

#endif
