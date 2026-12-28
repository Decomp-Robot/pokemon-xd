#ifndef APP_KAISUU_KAISUU_BIOS_H
#define APP_KAISUU_KAISUU_BIOS_H

#include "types.h"

enum KaisuuDataId {
    KAISUU_DATA_ID_UNTIMED,
    KAISUU_DATA_ID_0_TURNS,
    KAISUU_DATA_ID_1_TURN,
    KAISUU_DATA_ID_2_TURNS,
    KAISUU_DATA_ID_3_TURNS,
    KAISUU_DATA_ID_5_TURNS,
    KAISUU_DATA_ID_2_TO_3_TURNS,
    KAISUU_DATA_ID_2_TO_5_TURNS,
    KAISUU_DATA_ID_3_TO_5_TURNS,
    KAISUU_DATA_ID_3_TO_6_TURNS
};

typedef struct KaisuuData {
    s32 min;
    s32 max;
} KaisuuData;

extern KaisuuData kaisuu_data[];
extern u32 kaisuu_data_number;

#ifdef __cplusplus
extern "C" {
#endif
s32 kaisuuBiosGetMax(s32 dataId);
s32 kaisuuBiosGetMin(s32 dataId);
#ifdef __cplusplus
}
#endif

#endif
