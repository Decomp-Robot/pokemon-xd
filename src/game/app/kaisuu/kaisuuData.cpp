#include "app/kaisuu/kaisuuBios.h"

KaisuuData kaisuu_data[] = {
    { -1, -1 }, // KAISUU_DATA_ID_UNTIMED
    {  0,  0 }, // KAISUU_DATA_ID_0_TURNS
    {  1,  1 }, // KAISUU_DATA_ID_1_TURN
    {  2,  2 }, // KAISUU_DATA_ID_2_TURNS
    {  3,  3 }, // KAISUU_DATA_ID_3_TURNS
    {  5,  5 }, // KAISUU_DATA_ID_5_TURNS
    {  2,  3 }, // KAISUU_DATA_ID_2_TO_3_TURNS
    {  2,  5 }, // KAISUU_DATA_ID_2_TO_5_TURNS
    {  3,  5 }, // KAISUU_DATA_ID_3_TO_5_TURNS
    {  3,  6 }  // KAISUU_DATA_ID_3_TO_6_TURNS
};

u32 kaisuu_data_number = sizeof(kaisuu_data) / sizeof(KaisuuData);
