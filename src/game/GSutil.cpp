#include <GSutil.h>
#include <math.h>

static const f32 DEG_TO_RAD = M_PI / 180.0f;

static f32 HalfDegreesToDegrees(f32 halfDegrees) {
    return halfDegrees * 0.5f;
}

f32 gCosTable[181];

static const int COS_TABLE_SIZE = sizeof(gCosTable) / sizeof(gCosTable[0]);

void GSmathInitCosTable(void) {
    for (int i = 0; i < COS_TABLE_SIZE; ++i) {
        gCosTable[i] = cos(DEG_TO_RAD * HalfDegreesToDegrees(i));
    }
}
