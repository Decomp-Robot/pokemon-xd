#ifndef PESPLINE_H
#define PESPLINE_H

#include <GSgfx.h>

static const f32 PE_SPLINE_CACHE_TIME_EPSILON = 0.00001f;

/* Mode a spline runs in, kept in the low bits of flags. Mode 0 leaves the
 * spline unused: the callers keep their constant multiplier instead. */
enum peSplineMode {
    PE_SPLINE_MODE_NONE = 0,
    PE_SPLINE_MODE_LINEAR = 1,
    PE_SPLINE_MODE_STEP = 2,
    PE_SPLINE_MODE_HERMITE = 3,
    PE_SPLINE_MODE_MASK = 3
};

struct peSpline {
    u8 flags;
    u8 knotCount;
    u8 reserved[2];
    f32 value;
    f32 time;
};
struct peColorSpline;


extern "C" {
f32 peSplineGetValue(peSpline *spline, f32 time);
void peColorSplineGetValue(GScolor *color, peColorSpline *spline, f32 time);
}

#endif
