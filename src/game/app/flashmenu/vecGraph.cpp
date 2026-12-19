#include <flashcalc.h>
#include <flashsystem.h>
#include <GSprim.h>
#include <vecGraph.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <dolphin/os/OSFastCast.h>

static const s32 RASTER_WIDTH = 640;
static const s32 RASTER_HEIGHT = 480;
static const s32 STYLE_SLOT_COUNT = 2;
static const s32 FILLS_PER_SCANLINE_PIXEL = 4;
static const s32 PIXELS_PER_SCANLINE_WORD = sizeof(u32) * CHAR_BIT / FILLS_PER_SCANLINE_PIXEL;
static const u32 SCANLINE_PAIR0_MASK = 0xFF;
static const u32 SCANLINE_PAIR1_MASK = 0xFF00;
static const u32 SCANLINE_PAIR2_MASK = 0xFF0000;
static const u32 SCANLINE_PAIR3_MASK = 0xFF000000UL;
static const s32 SCANLINE_WORDS = RASTER_WIDTH / PIXELS_PER_SCANLINE_WORD;
static const u32 LINE_LIST_VERTEX_CAPACITY = 512;
static const s32 QUAD_VERTEX_COUNT = 4;

static const int GRADIENT_RATIO_BITS = 8;
static const int GRADIENT_RAMP_SIZE = 1 << GRADIENT_RATIO_BITS;
static const int GRADIENT_GRID_ROWS = GRADIENT_RAMP_SIZE;
static const int GRADIENT_MIDPOINT = GRADIENT_RAMP_SIZE / 2;
static const s32 GRADIENT_EXTENT_TWIPS = 32768;
static const u32 OPAQUE_WHITE = 0xFFFFFFFF;
static const s32 BEZIER_SEGMENTS = 10;

enum VecDebugMode {
    VEC_DEBUG_TRACE_POINTS = 0,
    VEC_DEBUG_NORMAL,
    VEC_DEBUG_SKIP_VECTOR_GRAPH = 24,
    VEC_DEBUG_SKIP_SCAN_AND_EDGES = 1919,
    VEC_DEBUG_DROP_LINE_LIST = 4649,
    VEC_DEBUG_SKIP_SCAN = 5963
};

enum BoundsEdge {
    BOUNDS_LEFT,
    BOUNDS_TOP,
    BOUNDS_RIGHT,
    BOUNDS_BOTTOM,
    BOUNDS_EDGE_COUNT
};

enum BoundsMeasure {
    BOUNDS_CENTER_X,
    BOUNDS_CENTER_Y,
    BOUNDS_WIDTH,
    BOUNDS_HEIGHT,
    BOUNDS_MEASURE_COUNT
};

enum GradientAxis {
    GRADIENT_X,
    GRADIENT_Y,
    GRADIENT_AXIS_COUNT
};

enum GradientTransformIndex {
    GRADIENT_SCALE,
    GRADIENT_ANGLE,
    GRADIENT_SIN,
    GRADIENT_COS,
    GRADIENT_INVERSE_SIN,
    GRADIENT_INVERSE_COS,
    GRADIENT_TRANSFORM_COUNT
};

struct VEC_GRAPH_HEADER {
    s32 fillEnabled[STYLE_SLOT_COUNT];
    s32 fillIndex[STYLE_SLOT_COUNT];
    s32 lineIndex[STYLE_SLOT_COUNT];
    s16 bounds[BOUNDS_EDGE_COUNT];
    s16 measures[BOUNDS_MEASURE_COUNT];
    u32 color;
    FLASHCXFORM* colorTransform;
    u32 transformedWhite;
    u32 fillStyleCount;
    _FILLSTYLE* fillStyles;
    _LINESTYLE* lineStyles;
    _FILLGRADIENT* gradient;
    s32 gradientOrigin[GRADIENT_AXIS_COUNT];
    f32 gradientTransform[GRADIENT_TRANSFORM_COUNT];
};

struct VEC_GRAPH_RAMP {
    u32 colors[GRADIENT_RAMP_SIZE];
};

struct VEC_GRAPH_CROSSINGS {
    s16 x[GRADIENT_GRID_ROWS][FLASH_GRADIENT_STOP_CAPACITY];
};

struct VEC_GRAPH_DATA {
    VEC_GRAPH_HEADER header;
    VEC_GRAPH_RAMP ramp;
    VEC_GRAPH_CROSSINGS crossings;
};

struct VEC_RECT {
    s16 x0, y0, x1, y1;
    s16 dx2, dy2, dx, dy;
};

struct LPoint {
    s8 crossCount;
    s16 cross[33];
    VEC_GRAPH_DATA dat;
};

struct VEC_LINELIST {
    u32 count;
    GSgfxColAu8 colors[LINE_LIST_VERTEX_CAPACITY];
    GSvec2 positions[LINE_LIST_VERTEX_CAPACITY];
};

VEC_GRAPH_DATA gVecDat;
u32 scanline_buffer[RASTER_HEIGHT][SCANLINE_WORDS];
VEC_RECT vecRect;
LPoint lPoint[FILLS_PER_SCANLINE_PIXEL];
VEC_LINELIST lList;

u32 bit_value[PIXELS_PER_SCANLINE_WORD * FILLS_PER_SCANLINE_PIXEL] = {
    0x1, 0x2, 0x4, 0x8, 0x10, 0x20, 0x40, 0x80,
    0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x8000,
    0x10000, 0x20000, 0x40000, 0x80000, 0x100000, 0x200000, 0x400000, 0x800000,
    0x1000000, 0x2000000, 0x4000000, 0x8000000, 0x10000000, 0x20000000, 0x40000000, 0x80000000
};

extern s32 debugstep;

void SBdec(u32 mask, s16 wordCol, u32 styleCount);
void calcVecRect(VEC_RECT* rect, VEC_GRAPH_DATA* dat, long index);
void SpriteDisp(GStexture* texture, FLASHMATRIXF* matrixF, FLASHMATRIX* matrix,
                GSvec2* points, VEC_GRAPH_DATA* dat, FLASHCXFORM* cxform);
static inline s32 findNearestPoint(GSvec2* points, f32 originX, f32 originY)
{
    f32 minDistance = 1000000000.0f;
    s32 nearest;
    f32 dx;
    f32 dy;
    f32 distance;
    s32 i;
    for (i = 0; i < QUAD_VERTEX_COUNT; ++i) {
        dx = points[i].x - originX;
        dy = points[i].y - originY;
        distance = sqrtf(dx * dx + dy * dy);
        if (minDistance > distance) {
            nearest = i;
            minDistance = distance;
        }
    }
    return nearest;
}

void getUV(GSvec2* vertices, GSvec2* texCoords, GSvec2* points,
           FLASHMATRIXF* vertexMatrix, FLASHMATRIXF* uvMatrix, GStexture* texture);
void gradientline(s16 x1, s16 x2, s16 y, VEC_GRAPH_DATA* dat);
void getCrossPoint(long stopIndex, s16 stopX, s16 startY, s16 endY, s16 centerX, s16 centerY, VEC_GRAPH_DATA* dat);

static inline void flushLineList()
{
    if (debugstep == VEC_DEBUG_DROP_LINE_LIST) {
        lList.count = 0;
        return;
    }
    if (lList.count != 0)
        GSprimDraw2DLineListC(lList.positions, lList.count >> 1, lList.colors);
    lList.count = 0;
}

static inline void appendLinePoint(s16 x, s16 y, u32 color)
{
    if (lList.count >= LINE_LIST_VERTEX_CAPACITY)
        flushLineList();
    memcpy(&lList.colors[lList.count], &color, sizeof(color));
    OSs16tof32(&x, &lList.positions[lList.count].x);
    OSs16tof32(&y, &lList.positions[lList.count].y);
    lList.count++;
}

static inline void drawLineSegment(s16 x1, s16 x2, s16 y, VEC_GRAPH_DATA* dat)
{
    if (dat->header.gradient != NULL) {
        gradientline(x1, x2, y, dat);
    } else {
        appendLinePoint(x1, y, dat->header.color);
        appendLinePoint(x2, y, dat->header.color);
    }
}

void SBscan()
{
    s32 j;
    s16 y;
    VEC_GRAPH_DATA* dat = &gVecDat;
    if (dat->header.fillStyleCount > FILLS_PER_SCANLINE_PIXEL) {
        printf("ERROR:style count %d\n", dat->header.fillStyleCount);
        return;
    }
    if (debugstep == VEC_DEBUG_SKIP_SCAN || debugstep == VEC_DEBUG_SKIP_SCAN_AND_EDGES)
        return;

    GSprimSetLineWidth(1.0f);
    lList.count = 0;

    u32 i;
    for (i = 0; i < dat->header.fillStyleCount; ++i) {
        calcVecRect(&vecRect, dat, i);
        lPoint[i].dat.header = dat->header;
        lPoint[i].dat.ramp = dat->ramp;
        lPoint[i].dat.crossings = dat->crossings;
    }

    for (y = vecRect.y0; y <= vecRect.y1; ++y) {
        lPoint[3].crossCount = 0;
        lPoint[2].crossCount = 0;
        lPoint[1].crossCount = 0;
        lPoint[0].crossCount = 0;

        for (s16 wordCol = vecRect.x0 / PIXELS_PER_SCANLINE_WORD; wordCol <= vecRect.x1 / PIXELS_PER_SCANLINE_WORD; ++wordCol) {
            u32 word = scanline_buffer[y][wordCol];
            if (word != 0)
                SBdec(word, wordCol, dat->header.fillStyleCount);
        }

        for (i = 0; i < dat->header.fillStyleCount; ++i) {

            if (lPoint[i].crossCount % 2 != 0)
                continue;
            for (j = 0; j < lPoint[i].crossCount; j += 2) {
                drawLineSegment(lPoint[i].cross[j], lPoint[i].cross[j + 1], y, &lPoint[i].dat);
            }
        }
    }

    flushLineList();
}

void SBdec(u32 mask, s16 wordCol, u32 styleCount)
{
    if ((mask & SCANLINE_PAIR0_MASK) != 0) {
        for (u32 i = 0; i < styleCount; ++i) {
            if ((bit_value[i] & mask) != 0)
                lPoint[i].cross[lPoint[i].crossCount++] = wordCol * PIXELS_PER_SCANLINE_WORD;
            if ((bit_value[i + FILLS_PER_SCANLINE_PIXEL] & mask) != 0)
                lPoint[i].cross[lPoint[i].crossCount++] = (s16)(wordCol * PIXELS_PER_SCANLINE_WORD) + 1;
        }
    }
    if ((mask & SCANLINE_PAIR1_MASK) != 0) {
        for (u32 i = 0; i < styleCount; ++i) {
            if ((bit_value[i + 2 * FILLS_PER_SCANLINE_PIXEL] & mask) != 0)
                lPoint[i].cross[lPoint[i].crossCount++] = (s16)(wordCol * PIXELS_PER_SCANLINE_WORD) + 2;
            if ((bit_value[i + 3 * FILLS_PER_SCANLINE_PIXEL] & mask) != 0)
                lPoint[i].cross[lPoint[i].crossCount++] = (s16)(wordCol * PIXELS_PER_SCANLINE_WORD) + 3;
        }
    }
    if ((mask & SCANLINE_PAIR2_MASK) != 0) {
        for (u32 i = 0; i < styleCount; ++i) {
            if ((bit_value[i + 4 * FILLS_PER_SCANLINE_PIXEL] & mask) != 0)
                lPoint[i].cross[lPoint[i].crossCount++] = (s16)(wordCol * PIXELS_PER_SCANLINE_WORD) + 4;
            if ((bit_value[i + 5 * FILLS_PER_SCANLINE_PIXEL] & mask) != 0)
                lPoint[i].cross[lPoint[i].crossCount++] = (s16)(wordCol * PIXELS_PER_SCANLINE_WORD) + 5;
        }
    }
    if ((mask & SCANLINE_PAIR3_MASK) != 0) {
        for (u32 i = 0; i < styleCount; ++i) {
            if ((bit_value[i + 6 * FILLS_PER_SCANLINE_PIXEL] & mask) != 0)
                lPoint[i].cross[lPoint[i].crossCount++] = (s16)(wordCol * PIXELS_PER_SCANLINE_WORD) + 6;
            if ((bit_value[i + 7 * FILLS_PER_SCANLINE_PIXEL] & mask) != 0)
                lPoint[i].cross[lPoint[i].crossCount++] = (s16)(wordCol * PIXELS_PER_SCANLINE_WORD) + 7;
        }
    }
}

static inline void plotScanlinePoint(s16 x, s16 y)
{
    if (x < 0)
        x = 0;
    if (x >= RASTER_WIDTH)
        x = RASTER_WIDTH - 1;

    if (y < 0 || y >= RASTER_HEIGHT)
        return;

    s32 wordCol = x / PIXELS_PER_SCANLINE_WORD;
    u32* wordPtr = &scanline_buffer[y][wordCol];
    if (gVecDat.header.fillEnabled[0] != 0) {
        u32 bit = bit_value[gVecDat.header.fillIndex[0] + (x % PIXELS_PER_SCANLINE_WORD) * FILLS_PER_SCANLINE_PIXEL];
        if ((*wordPtr & bit) != 0)
            *wordPtr ^= bit;
        else
            *wordPtr |= bit;
    }
    if (gVecDat.header.fillEnabled[1] != 0) {
        u32 bit = bit_value[gVecDat.header.fillIndex[1] + (x % PIXELS_PER_SCANLINE_WORD) * FILLS_PER_SCANLINE_PIXEL];
        if ((*wordPtr & bit) != 0)
            *wordPtr ^= bit;
        else
            *wordPtr |= bit;
    }
    if (debugstep == VEC_DEBUG_TRACE_POINTS)
        printf("x = %3d\t\ty = %3d\n", x, y);
}

static inline void storeVecRect(bool swapped, GSvec2* start, GSvec2* end)
{
    vecRect.x0 = (swapped ? __OSf32tos16(end->x) : __OSf32tos16(start->x));
    vecRect.y0 = (swapped ? __OSf32tos16(end->y) : __OSf32tos16(start->y));
    vecRect.x1 = (swapped ? __OSf32tos16(start->x) : __OSf32tos16(end->x));
    vecRect.y1 = (swapped ? __OSf32tos16(start->y) : __OSf32tos16(end->y));
}

void SBline(GSvec2* start, GSvec2* end)
{
    s16 prevY = -1;
    if (debugstep == VEC_DEBUG_SKIP_SCAN_AND_EDGES)
        return;
    bool swap;
    if (start->y < end->y) {
        swap = false;
        storeVecRect(swap, start, end);
    } else if (start->y > end->y) {
        swap = true;
        storeVecRect(swap, start, end);
    } else {
        return;
    }

    vecRect.dy = (s16)(vecRect.y1 - vecRect.y0);
    if (vecRect.dy == 0)
        return;

    s16 x;
    s16 y;
    s16 dxSign = (vecRect.x1 > vecRect.x0) ? 1 : -1;
    vecRect.dx = (vecRect.x1 > vecRect.x0) ? (vecRect.x1 - vecRect.x0) : (vecRect.x0 - vecRect.x1);
    vecRect.dx2 = (s16)(vecRect.dx * 2);
    vecRect.dy2 = (s16)(vecRect.dy * 2);

    x = vecRect.x0;
    y = vecRect.y0;
    s16 i;
    s16 error;

    if (vecRect.dx == 0) {
        for (i = 0; i < vecRect.dy; ++i)
            plotScanlinePoint(x, y++);
        return;
    }
    if (vecRect.dy < 2) {
        plotScanlinePoint(x, y);
        return;
    }
    if (vecRect.dx >= vecRect.dy) {
        error = (s16)-vecRect.dx;
        for (i = 0; i <= vecRect.dx; ++i) {
            if (y == vecRect.y1)
                break;
            if (prevY != y) {
                plotScanlinePoint(x, y);
                prevY = y;
            }
            x += dxSign;
            error += vecRect.dy2;
            if (error >= 0) {
                ++y;
                error -= vecRect.dx2;
            }
        }
        return;
    }
    error = (s16)-vecRect.dy;
    for (i = 0; i < vecRect.dy; ++i) {
        plotScanlinePoint(x, y);
        ++y;
        error += vecRect.dx2;
        if (error >= 0) {
            x += dxSign;
            error -= vecRect.dy2;
        }
    }
}

static inline void updateBounds(GSvec2* point)
{
    s16 x = __OSf32tos16(point->x);
    s16 y = __OSf32tos16(point->y);
    if (x < gVecDat.header.bounds[BOUNDS_LEFT])
        gVecDat.header.bounds[BOUNDS_LEFT] = x;
    if (x > gVecDat.header.bounds[BOUNDS_RIGHT])
        gVecDat.header.bounds[BOUNDS_RIGHT] = x;
    if (y < gVecDat.header.bounds[BOUNDS_TOP])
        gVecDat.header.bounds[BOUNDS_TOP] = y;
    if (y > gVecDat.header.bounds[BOUNDS_BOTTOM])
        gVecDat.header.bounds[BOUNDS_BOTTOM] = y;
}

enum EdgePointIndex {
    EDGE_PREVIOUS_POINT,
    EDGE_ENDPOINT,
    EDGE_CONTROL_POINT,
    EDGE_POINT_COUNT
};

static void scanCurve(const GSvec2* transformed)
{
    GSvec2 curve[3];
    GSvec2 current;
    GSvec2 sample;
    f32 parameter = 0.0f;
    curve[1] = transformed[EDGE_CONTROL_POINT];
    if (transformed[EDGE_PREVIOUS_POINT].y < transformed[EDGE_ENDPOINT].y) {
        curve[0].x = transformed[EDGE_PREVIOUS_POINT].x;
        curve[0].y = transformed[EDGE_PREVIOUS_POINT].y;
        curve[2].x = transformed[EDGE_ENDPOINT].x;
        curve[2].y = transformed[EDGE_ENDPOINT].y;
    } else {
        curve[0].x = transformed[EDGE_ENDPOINT].x;
        curve[0].y = transformed[EDGE_ENDPOINT].y;
        curve[2].x = transformed[EDGE_PREVIOUS_POINT].x;
        curve[2].y = transformed[EDGE_PREVIOUS_POINT].y;
    }

    current = curve[0];
    for (s32 segment = 0; segment < BEZIER_SEGMENTS - 1; ++segment) {
        parameter += 1.0f / BEZIER_SEGMENTS;
        flcalcBezier3(&sample, curve, parameter);
        SBline(&current, &sample);
        current.x = sample.x;
        current.y = sample.y;
        updateBounds(&sample);
    }
    sample = curve[2];
    SBline(&current, &sample);
    updateBounds(&sample);
}

static inline void setGradientTrig(VEC_GRAPH_DATA* dat)
{
    dat->header.gradientTransform[GRADIENT_SIN] = sin(dat->header.gradientTransform[GRADIENT_ANGLE]);
    dat->header.gradientTransform[GRADIENT_COS] = cos(dat->header.gradientTransform[GRADIENT_ANGLE]);
    dat->header.gradientTransform[GRADIENT_INVERSE_SIN] = sin(-dat->header.gradientTransform[GRADIENT_ANGLE]);
    dat->header.gradientTransform[GRADIENT_INVERSE_COS] = cos(-dat->header.gradientTransform[GRADIENT_ANGLE]);
}

static inline void writeVecRect(VEC_RECT* rect, VEC_GRAPH_DATA* dat)
{
    rect->y0 = (dat->header.bounds[BOUNDS_TOP] < 0) ? 0 : dat->header.bounds[BOUNDS_TOP];
    rect->y1 = (dat->header.bounds[BOUNDS_BOTTOM] >= RASTER_HEIGHT) ? RASTER_HEIGHT - 1 : dat->header.bounds[BOUNDS_BOTTOM];
    rect->x0 = (dat->header.bounds[BOUNDS_LEFT] < 0) ? 0 : dat->header.bounds[BOUNDS_LEFT];
    rect->x1 = (dat->header.bounds[BOUNDS_RIGHT] >= RASTER_WIDTH) ? RASTER_WIDTH - 1 : dat->header.bounds[BOUNDS_RIGHT];
}

static inline void calcCross(VEC_GRAPH_DATA* dat)
{
    for (s16 i = 0; i < dat->header.gradient->recordCount; ++i) {
        u8 ratio = dat->header.gradient->records[i].ratio;
        f32 stopX = (f32)(ratio - GRADIENT_MIDPOINT);
        stopX = stopX * dat->header.gradientTransform[GRADIENT_SCALE] + GRADIENT_MIDPOINT;
        getCrossPoint(i, (s16)(dat->header.gradientOrigin[GRADIENT_X] + (s16)stopX),
                      -GRADIENT_GRID_ROWS, 2 * GRADIENT_GRID_ROWS,
                      (s16)(dat->header.gradientOrigin[GRADIENT_X] + GRADIENT_MIDPOINT), GRADIENT_MIDPOINT, dat);
    }
}

static inline void calcRamp(VEC_GRAPH_DATA* dat, f32& slopeR, f32& slopeG, f32& slopeB, f32& slopeA)
{
    GSgfxColAu8 color;
    memcpy(&color, &dat->header.gradient->records[0].color, sizeof(color));

    s32 i;
    s32 j;
    s32 total;
    s32 segmentLength;
    for (i = total = 0; i < dat->header.gradient->recordCount; ++i) {
        segmentLength = dat->header.gradient->records[i].ratio - total;
        if (segmentLength != 0) {
            u8* stopColor = (u8*)&dat->header.gradient->records[i].color;
            f32 endR = __OSu8tof32(&stopColor[0]);
            f32 endG = __OSu8tof32(&stopColor[1]);
            f32 endB = __OSu8tof32(&stopColor[2]);
            f32 endA = __OSu8tof32(&stopColor[3]);
            slopeR = (endR - color.r) / segmentLength;
            slopeG = (endG - color.g) / segmentLength;
            slopeB = (endB - color.b) / segmentLength;
            slopeA = (endA - color.a) / segmentLength;
            for (j = 0; j < segmentLength; ++j) {
                u32 packed = ((u32)(u8)(s32)(slopeR * j + color.r) << 24) |
                             ((u32)(u8)(s32)(slopeG * j + color.g) << 16) |
                             ((u32)(u8)(s32)(slopeB * j + color.b) << 8) |
                             (u32)(u8)(s32)(slopeA * j + color.a);
                dat->ramp.colors[j + total] = flcalcMultiTransformColor(dat->header.colorTransform, packed);
            }
        }
        memcpy(&color, &dat->header.gradient->records[i].color, sizeof(color));
        total += segmentLength;
    }

    memcpy(&color, &dat->ramp.colors[total - 1], sizeof(color));
    for (; total < GRADIENT_RAMP_SIZE; ++total)
        memcpy(&dat->ramp.colors[total], &color, sizeof(color));
}

static inline void calcGradientRamp(VEC_GRAPH_DATA* dat, f32& slopeR, f32& slopeG, f32& slopeB,
                                    f32& slopeA)
{
    calcCross(dat);
    calcRamp(dat, slopeR, slopeG, slopeB, slopeA);
}

void calcVecRect(VEC_RECT* rect, VEC_GRAPH_DATA* dat, long index)
{
    dat->header.measures[BOUNDS_CENTER_X] = (s16)((dat->header.bounds[BOUNDS_RIGHT] + dat->header.bounds[BOUNDS_LEFT]) / 2);
    dat->header.measures[BOUNDS_CENTER_Y] = (s16)((dat->header.bounds[BOUNDS_BOTTOM] + dat->header.bounds[BOUNDS_TOP]) / 2);
    dat->header.measures[BOUNDS_WIDTH] = (s16)(dat->header.bounds[BOUNDS_RIGHT] - dat->header.bounds[BOUNDS_LEFT]);
    dat->header.measures[BOUNDS_HEIGHT] = (s16)(dat->header.bounds[BOUNDS_BOTTOM] - dat->header.bounds[BOUNDS_TOP]);

    if (dat->header.fillStyles != NULL) {
        if (index != 0) {
            switch (dat->header.fillStyles[index].flags) {
            case FILL_STYLE_SOLID:
                dat->header.color = flcalcMultiTransformColor(dat->header.colorTransform, dat->header.fillStyles[index].color);
                dat->header.gradient = NULL;
                break;
            case FILL_STYLE_HAS_GRADIENT:
                dat->header.gradient = &dat->header.fillStyles[index].gradient;
                if (dat->header.gradientTransform[GRADIENT_SCALE] == 0.0f)
                    dat->header.gradientTransform[GRADIENT_SCALE] = 1.0f;

                f32 slopeR;
                f32 slopeG;
                f32 slopeB;
                f32 slopeA;
                calcGradientRamp(dat, slopeR, slopeG, slopeB, slopeA);
                break;
            }
            return;
        }
        f32 m00 = dat->header.fillStyles[index].gradientMatrix.m00;
        f32 m01 = dat->header.fillStyles[index].gradientMatrix.m01;
        dat->header.gradientOrigin[GRADIENT_X] = dat->header.fillStyles[index].gradientMatrix.tx / FLASH_TWIPS_PER_PIXEL - dat->header.measures[BOUNDS_CENTER_X];
        dat->header.gradientOrigin[GRADIENT_Y] = dat->header.fillStyles[index].gradientMatrix.ty / FLASH_TWIPS_PER_PIXEL - dat->header.measures[BOUNDS_CENTER_Y];
        f32 length = sqrtf(m00 * m00 + m01 * m01);
        dat->header.gradientTransform[GRADIENT_ANGLE] = acos(m00 / length);
        if (m01 < 0.0f)
            dat->header.gradientTransform[GRADIENT_ANGLE] = -dat->header.gradientTransform[GRADIENT_ANGLE];
        if (dat->header.measures[BOUNDS_WIDTH] - 1 != 0)
            dat->header.gradientTransform[GRADIENT_SCALE] = ((f32)GRADIENT_EXTENT_TWIPS / FLASH_TWIPS_PER_PIXEL) * (length / FLASH_MATRIX_FIXED_ONE) / (dat->header.measures[BOUNDS_WIDTH] - 1);
        else
            dat->header.gradientTransform[GRADIENT_SCALE] = ((f32)GRADIENT_EXTENT_TWIPS / FLASH_TWIPS_PER_PIXEL) * (length / FLASH_MATRIX_FIXED_ONE);
        setGradientTrig(dat);
        switch (dat->header.fillStyles[index].flags) {
        case FILL_STYLE_SOLID:
            dat->header.color = flcalcMultiTransformColor(dat->header.colorTransform, dat->header.fillStyles[index].color);
            dat->header.gradient = NULL;
            break;
        case FILL_STYLE_HAS_GRADIENT:
            dat->header.gradient = &dat->header.fillStyles[index].gradient;
            if (dat->header.gradientTransform[GRADIENT_SCALE] == 0.0f)
                dat->header.gradientTransform[GRADIENT_SCALE] = 1.0f;

            f32 slopeR;
            f32 slopeG;
            f32 slopeB;
            f32 slopeA;
            calcGradientRamp(dat, slopeR, slopeG, slopeB, slopeA);
            break;
        }
    } else {
        dat->header.gradientOrigin[GRADIENT_Y] = 0;
        dat->header.gradientOrigin[GRADIENT_X] = 0;
        dat->header.gradientTransform[GRADIENT_SCALE] = 0.0f;
        dat->header.gradientTransform[GRADIENT_ANGLE] = 0.0f;
        setGradientTrig(dat);
    }
    writeVecRect(rect, dat);
}

_SHAPERECORD* SpriteCode(u32 resourceId, _SHAPERECORD* record, u16 textureId,
                         FLASHMATRIXF* matrixF, FLASHMATRIX* matrix, s32 x, s32 y,
                         VEC_GRAPH_DATA* dat, FLASHCXFORM* cxform)
{
    GSvec2 points[QUAD_VERTEX_COUNT];
    bool readingEdges = true;
    _SHAPERECORD* last = NULL;
    s32 count;

    count = 0;
    do {
        if (record->code == SHAPE_RECORD_STRAIGHT_EDGE) {
            _STRAIGHTEDGERECORD* edge = (_STRAIGHTEDGERECORD*)record->data;
            x += edge->deltaX;
            y += edge->deltaY;
            GSvec2 newPoint;
            newPoint.x = (f32)x / FLASH_TWIPS_PER_PIXEL;
            newPoint.y = (f32)y / FLASH_TWIPS_PER_PIXEL;
            points[count++] = newPoint;
            last = record;
            record = record->next;
        } else {
            readingEdges = false;
        }
    } while (readingEdges);

    GStexture* texture = FlashSystemGetGStexture(resourceId, textureId);
    SpriteDisp(texture, matrixF, matrix, points, dat, cxform);
    return last;
}

void SpriteDisp(GStexture* texture, FLASHMATRIXF* matrixF, FLASHMATRIX* matrix,
                GSvec2* points, VEC_GRAPH_DATA* dat, FLASHCXFORM* cxform)
{
    if (texture == NULL)
        return;

    FLASHMATRIXF converted;
    converted.m00 = (f32)matrix->m00 / (FLASH_MATRIX_FIXED_ONE * FLASH_TWIPS_PER_PIXEL);
    converted.m01 = (f32)matrix->m01 / (FLASH_MATRIX_FIXED_ONE * FLASH_TWIPS_PER_PIXEL);
    converted.m10 = (f32)matrix->m10 / (FLASH_MATRIX_FIXED_ONE * FLASH_TWIPS_PER_PIXEL);
    converted.m11 = (f32)matrix->m11 / (FLASH_MATRIX_FIXED_ONE * FLASH_TWIPS_PER_PIXEL);
    converted.tx = (f32)matrix->tx / FLASH_TWIPS_PER_PIXEL;
    converted.ty = (f32)matrix->ty / FLASH_TWIPS_PER_PIXEL;

    GSvec2 texCoords[QUAD_VERTEX_COUNT];
    GSvec2 vertices[QUAD_VERTEX_COUNT];
    getUV(vertices, texCoords, points, matrixF, &converted, texture);

    const FLASHCXFORM* transform = cxform;
    GSgfxColAu8 color;
    color.a = (transform->alphaMultiplier * UCHAR_MAX) >> CXFORM_MULTIPLIER_FRACTION_BITS;
    color.r = (transform->redMultiplier * UCHAR_MAX) >> CXFORM_MULTIPLIER_FRACTION_BITS;
    color.g = (transform->greenMultiplier * UCHAR_MAX) >> CXFORM_MULTIPLIER_FRACTION_BITS;
    color.b = (transform->blueMultiplier * UCHAR_MAX) >> CXFORM_MULTIPLIER_FRACTION_BITS;

    GXColorS10 colorAddends;
    colorAddends.a = transform->alphaAddend;
    colorAddends.r = transform->redAddend;
    colorAddends.g = transform->greenAddend;
    colorAddends.b = transform->blueAddend;

    if ((colorAddends.a | colorAddends.r | colorAddends.g | colorAddends.b) == 0) {
        GSprimDraw2DTexQuad4V(vertices, texCoords, texture, color);
    } else {
        GSprimDraw2DTexQuad4VCA(vertices, texCoords, texture, color, colorAddends);
    }
}

void getUV(GSvec2* vertices, GSvec2* texCoords, GSvec2* points,
           FLASHMATRIXF* vertexMatrix, FLASHMATRIXF* uvMatrix, GStexture* texture)
{
    GSvec2 zeroPoints[QUAD_VERTEX_COUNT];
    zeroPoints[0].x = 0.0f;
    zeroPoints[0].y = 0.0f;
    f32 originX;
    f32 originY;
    f32 scaleX;
    f32 scaleY;
    s32 nearest;
    s32 i;
    flcalcMatrix(texCoords, uvMatrix, &zeroPoints[0]);
    originX = texCoords[0].x;
    originY = texCoords[0].y;

    scaleX = sqrtf(uvMatrix->m00 * uvMatrix->m00 + uvMatrix->m01 * uvMatrix->m01);
    scaleY = sqrtf(uvMatrix->m10 * uvMatrix->m10 + uvMatrix->m11 * uvMatrix->m11);

    nearest = findNearestPoint(points, originX, originY);

    for (i = 0; i < QUAD_VERTEX_COUNT; ++i) {
        vertices[i] = points[(nearest + i) & (QUAD_VERTEX_COUNT - 1)];

        texCoords[i].x = (vertices[i].x - originX) / texture->mXsize;
        texCoords[i].x /= scaleX;
        if (texCoords[i].x < 0.0f)
            texCoords[i].x = -texCoords[i].x;
        if (texCoords[i].x > 1.0f)
            texCoords[i].x = 1.0f;

        texCoords[i].y = (vertices[i].y - originY) / texture->mYsize;
        texCoords[i].y /= scaleY;
        if (texCoords[i].y < 0.0f)
            texCoords[i].y = -texCoords[i].y;
        if (texCoords[i].y > 1.0f)
            texCoords[i].y = 1.0f;

        flcalcMatrix(&vertices[i], vertexMatrix, &vertices[i]);
    }
}

static inline s32 absDiff(s32 a, s32 b)
{
    if (b > a)
        return b - a;
    return a - b;
}

static inline s16 gradientIndex(s16 x, s16 y, VEC_GRAPH_DATA* dat)
{
    s32 row = ((y - dat->header.bounds[BOUNDS_TOP]) << GRADIENT_RATIO_BITS) / dat->header.measures[BOUNDS_HEIGHT];
    s32 col = ((x - dat->header.bounds[BOUNDS_LEFT]) << GRADIENT_RATIO_BITS) / dat->header.measures[BOUNDS_WIDTH];
    f32 centeredX = (f32)(col - dat->header.gradientOrigin[GRADIENT_X]) - GRADIENT_MIDPOINT;
    f32 centeredY = (f32)(dat->header.gradientOrigin[GRADIENT_Y] + row) - GRADIENT_MIDPOINT;
    f32 value = GRADIENT_MIDPOINT + (centeredX * dat->header.gradientTransform[GRADIENT_INVERSE_COS] - centeredY * dat->header.gradientTransform[GRADIENT_INVERSE_SIN]) / dat->header.gradientTransform[GRADIENT_SCALE];
    s16 index = __OSf32tos16(value);
    if (index < 0)
        index = 0;
    if (index >= GRADIENT_RAMP_SIZE)
        index = GRADIENT_RAMP_SIZE - 1;
    return index;
}

static inline u32 gradientColor(s16 x, s16 y, VEC_GRAPH_DATA* dat)
{
    return dat->ramp.colors[gradientIndex(x, y, dat) % GRADIENT_RAMP_SIZE];
}

void gradientline(s16 x1, s16 x2, s16 y, VEC_GRAPH_DATA* dat)
{
    u8 gradientCount = dat->header.gradient->recordCount;
    u32 color;
    s32 intersectionCount;
    s16 crosses[FLASH_GRADIENT_STOP_CAPACITY];
    s32 i;

    for (i = intersectionCount = 0; i < gradientCount; ++i) {
        s32 row = ((y - dat->header.bounds[BOUNDS_TOP]) << GRADIENT_RATIO_BITS) / dat->header.measures[BOUNDS_HEIGHT];
        s16 cross = dat->header.bounds[BOUNDS_LEFT] + (dat->crossings.x[row][i] * dat->header.measures[BOUNDS_WIDTH]) / GRADIENT_RAMP_SIZE;
        if (x1 < cross && x2 > cross)
            crosses[intersectionCount++] = cross;
    }

    for (i = 0; i < intersectionCount - 1; ++i) {
        for (s32 j = i + 1; j < intersectionCount; ++j) {
            if (crosses[i] > crosses[j]) {
                s16 temp = crosses[i];
                crosses[i] = crosses[j];
                crosses[j] = temp;
            }
        }
    }

    color = gradientColor(x1, y, dat);
    appendLinePoint(x1, y, color);

    for (i = 0; i < intersectionCount; ++i) {
        color = gradientColor(crosses[i], y, dat);
        appendLinePoint(crosses[i], y, color);
        appendLinePoint(crosses[i], y, color);
    }

    color = gradientColor(x2, y, dat);
    appendLinePoint(x2, y, color);
}

void getCrossPoint(long stopIndex, s16 stopX, s16 startY, s16 endY, s16 centerX, s16 centerY, VEC_GRAPH_DATA* dat)
{
    s32 relativeStartY = startY - centerY;
    s32 relativeEndY = endY - centerY;
    s32 relativeStopX = stopX - centerX;
    vecRect.x0 = dat->header.gradientTransform[GRADIENT_COS] * relativeStopX - dat->header.gradientTransform[GRADIENT_SIN] * relativeStartY;
    vecRect.y0 = dat->header.gradientTransform[GRADIENT_SIN] * relativeStopX + dat->header.gradientTransform[GRADIENT_COS] * relativeStartY;
    vecRect.x1 = dat->header.gradientTransform[GRADIENT_COS] * relativeStopX - dat->header.gradientTransform[GRADIENT_SIN] * relativeEndY;
    vecRect.y1 = dat->header.gradientTransform[GRADIENT_SIN] * relativeStopX + dat->header.gradientTransform[GRADIENT_COS] * relativeEndY;
    vecRect.dx = absDiff(vecRect.x0, vecRect.x1);
    vecRect.dy = absDiff(vecRect.y0, vecRect.y1);

    if (vecRect.dx == 0 || vecRect.dy == 0) {
        s16 cross = vecRect.x0 + centerX;
        for (s32 row = 0; row < GRADIENT_GRID_ROWS; ++row)
            dat->crossings.x[row][stopIndex] = cross;
        return;
    }

    for (s32 i = 0; i < GRADIENT_GRID_ROWS; ++i) {
        s16 d = i + dat->header.gradientOrigin[GRADIENT_Y] - centerY;
        s16 diff = absDiff(vecRect.y0, d);
        f32 ratio = (f32)diff / vecRect.dy;
        s16 point;
        if (vecRect.x0 < vecRect.x1) {
            point = vecRect.x0 + vecRect.dx * ratio;
            if (vecRect.x1 < point)
                point = vecRect.x1;
        } else {
            point = vecRect.x0 - vecRect.dx * ratio;
            if (vecRect.x1 > point)
                point = vecRect.x1;
        }
        point += centerX;
        dat->crossings.x[i][stopIndex] = point;
    }
}

void vecExec(u32 resourceId, _FILLSTYLEARRAY* fills, _LINESTYLEARRAY*,
             _SHAPERECORD* records, FLASHMATRIXF* parentMatrix,
             FLASHMATRIXF* objectMatrix, FLASHCXFORM* colorTransform)
{
    bool suppressScanConversion = false;
    bool continueLoop = true;

    if ((u32)fills->count == 0 && fills->styles != NULL)
        fills->styles[0].color = OPAQUE_WHITE;

    s32 currentX;
    s32 currentY;
    currentY = 0;
    currentX = 0;

    FLASHMATRIXF combined;
    GSvec2 transformed[EDGE_POINT_COUNT];
    GSvec2 point;
    if (parentMatrix != NULL)
        flcalcMulMatrixf(&combined, objectMatrix, parentMatrix);
    else
        combined = *objectMatrix;

    do {
        switch (records->code) {
        case SHAPE_RECORD_END:
            continueLoop = false;
            break;
        case SHAPE_RECORD_STYLE_CHANGE: {
            suppressScanConversion = false;
            _STYLECHANGERECORD* style = (_STYLECHANGERECORD*)records->data;
            s32 slot;
            if ((style->flags & SHAPE_STYLE_MOVE_TO) != 0) {
                currentX = style->moveX;
                currentY = style->moveY;
                point.x = (f32)currentX / FLASH_TWIPS_PER_PIXEL;
                point.y = (f32)currentY / FLASH_TWIPS_PER_PIXEL;
                flcalcMatrix(&transformed[EDGE_PREVIOUS_POINT], &combined, &point);
            }
            if ((style->flags & SHAPE_STYLE_FILL_STYLE1) != 0) {
                if (style->fillStyle1 != 0) {
                    gVecDat.header.fillIndex[1] = style->fillStyle1 - 1;
                    gVecDat.header.fillEnabled[1] = 1;
                } else {
                    gVecDat.header.fillEnabled[1] = 0;
                }
            }
            if ((style->flags & SHAPE_STYLE_FILL_STYLE0) != 0) {
                if (style->fillStyle0 != 0) {
                    gVecDat.header.fillIndex[0] = style->fillStyle0 - 1;
                    gVecDat.header.fillEnabled[0] = 1;
                } else {
                    gVecDat.header.fillEnabled[0] = 0;
                }
            }
            if ((style->flags & SHAPE_STYLE_LINE_STYLE) != 0) {
                for (slot = 0; slot < STYLE_SLOT_COUNT; ++slot) {
                    if (gVecDat.header.fillEnabled[slot] != 0) {
                        gVecDat.header.lineIndex[slot] = style->lineStyle;
                        if (style->lineStyle != 0 && (style->flags & (SHAPE_STYLE_FILL_STYLE0 | SHAPE_STYLE_FILL_STYLE1)) == 0)
                            suppressScanConversion = true;
                    }
                }
            }
            if ((style->flags & SHAPE_STYLE_NEW_STYLES) != 0 && style->fills != NULL) {
                SBscan();
                gVecDat.header.bounds[BOUNDS_TOP] = SHRT_MAX;
                gVecDat.header.bounds[BOUNDS_LEFT] = SHRT_MAX;
                gVecDat.header.bounds[BOUNDS_BOTTOM] = SHRT_MIN;
                gVecDat.header.bounds[BOUNDS_RIGHT] = SHRT_MIN;
                memset(scanline_buffer, 0, sizeof(scanline_buffer));
                gVecDat.header.fillStyles = style->fills;
                gVecDat.header.fillIndex[1] = 0;
                gVecDat.header.fillIndex[0] = 0;
                gVecDat.header.fillEnabled[1] = 0;
                gVecDat.header.fillEnabled[0] = 0;
                if ((style->flags & SHAPE_STYLE_FILL_STYLE1) == 0) {
                    gVecDat.header.fillIndex[1] = 0;
                    gVecDat.header.fillEnabled[1] = 0;
                }
                if ((style->flags & SHAPE_STYLE_FILL_STYLE0) == 0) {
                    gVecDat.header.fillIndex[0] = 0;
                    gVecDat.header.fillEnabled[0] = 0;
                }
            } else {
                for (slot = 0; slot < STYLE_SLOT_COUNT; ++slot) {
                    if (gVecDat.header.fillEnabled[slot] == 0)
                        continue;
                    if ((gVecDat.header.fillStyles[gVecDat.header.fillIndex[slot]].flags & FILL_STYLE_HAS_BITMAP) == 0)
                        continue;
                    if ((style->flags & SHAPE_STYLE_MOVE_TO) == 0) {
                        currentY = 0;
                        currentX = 0;
                    }
                    _FILLSTYLE* fillStyle = &gVecDat.header.fillStyles[(u32)gVecDat.header.fillIndex[slot]];
                    records = SpriteCode(resourceId, records->next, fillStyle->bitmapID,
                                        &combined, &fillStyle->bitmapMatrix, currentX, currentY,
                                        &gVecDat, colorTransform);
                    suppressScanConversion = true;
                }
            }
            break;
        }
        case SHAPE_RECORD_STRAIGHT_EDGE: {
            _STRAIGHTEDGERECORD* edge = (_STRAIGHTEDGERECORD*)records->data;
            currentX += edge->deltaX;
            currentY += edge->deltaY;
            point.x = (f32)currentX / FLASH_TWIPS_PER_PIXEL;
            point.y = (f32)currentY / FLASH_TWIPS_PER_PIXEL;
            if (!suppressScanConversion) {
                flcalcMatrix(&transformed[EDGE_ENDPOINT], &combined, &point);
                SBline(&transformed[EDGE_PREVIOUS_POINT], &transformed[EDGE_ENDPOINT]);
                updateBounds(&transformed[EDGE_ENDPOINT]);
                transformed[EDGE_PREVIOUS_POINT] = transformed[EDGE_ENDPOINT];
            }
            break;
        }
        case SHAPE_RECORD_CURVED_EDGE: {
            _CURVEDEDGERECORD* edge = (_CURVEDEDGERECORD*)records->data;
            currentX += edge->controlDeltaX;
            currentY += edge->controlDeltaY;
            point.x = (f32)currentX / FLASH_TWIPS_PER_PIXEL;
            point.y = (f32)currentY / FLASH_TWIPS_PER_PIXEL;
            flcalcMatrix(&transformed[EDGE_CONTROL_POINT], &combined, &point);
            currentX += edge->anchorDeltaX;
            currentY += edge->anchorDeltaY;
            point.x = (f32)currentX / FLASH_TWIPS_PER_PIXEL;
            point.y = (f32)currentY / FLASH_TWIPS_PER_PIXEL;
            if (!suppressScanConversion) {
                flcalcMatrix(&transformed[EDGE_ENDPOINT], &combined, &point);

                scanCurve(transformed);
                transformed[EDGE_PREVIOUS_POINT] = transformed[EDGE_ENDPOINT];
            }
            break;
        }
        default:
            printf("error flash record!\n");
            break;
        }

        records = records->next;
        if (records->next == NULL)
            continueLoop = false;
    } while (continueLoop);

    if (!suppressScanConversion)
        SBscan();
}

s32 debugstep = VEC_DEBUG_NORMAL;
GSgfxBlendType _type = GSGFX_BLEND_BLEND;
GSgfxBlendFactor _src = GSGFX_BLEND_SRC_ALPHA;
GSgfxBlendFactor _dst = GSGFX_BLEND_INV_SRC_ALPHA;
GSgfxBlendType _typemask = GSGFX_BLEND_BLEND;
GSgfxBlendFactor _srcmask = GSGFX_BLEND_SRC_ALPHA;
GSgfxBlendFactor _dstmask = GSGFX_BLEND_INV_SRC_ALPHA;

void vectorGraph(u32 resourceId, _FILLSTYLEARRAY* fills, _LINESTYLEARRAY* lines,
                 _SHAPERECORD* records, FLASHMATRIXF* parentMatrix,
                 FLASHMATRIXF* objectMatrix, FLASHCXFORM* colorTransform, u8 flags)
{
    if (debugstep == VEC_DEBUG_SKIP_VECTOR_GRAPH)
        return;

    GSprimSetup2DRender(0);
    GSgfxLayer* layer = GSgfxLayerFindByID(GSgfxLayerGetActive());
    layer->dither(true);
    if (flags & PLACE_OBJECT_MASK_BLEND) {
        layer->blendMode(_typemask, _srcmask, _dstmask, true);
    } else {
        layer->blendMode(_type, _src, _dst, true);
    }
    GSprimSetQuadVertexOrder(GS_PRIM_VERTEX_ORDER_PERIMETER_QUADS);

    for (s32 i = 0; i < STYLE_SLOT_COUNT; ++i) {
        gVecDat.header.fillEnabled[i] = 0;
        gVecDat.header.fillIndex[i] = -1;
        gVecDat.header.lineIndex[i] = -1;
    }
    gVecDat.header.fillStyleCount = fills->count;
    gVecDat.header.colorTransform = colorTransform;
    gVecDat.header.transformedWhite = flcalcMultiTransformColor(colorTransform, OPAQUE_WHITE);
    gVecDat.header.fillStyles = fills->styles;
    gVecDat.header.lineStyles = lines->styles;
    gVecDat.header.bounds[BOUNDS_TOP] = SHRT_MAX;
    gVecDat.header.bounds[BOUNDS_LEFT] = SHRT_MAX;
    gVecDat.header.bounds[BOUNDS_BOTTOM] = SHRT_MIN;
    gVecDat.header.bounds[BOUNDS_RIGHT] = SHRT_MIN;
    memset(scanline_buffer, 0, sizeof(scanline_buffer));
    vecExec(resourceId, fills, lines, records, parentMatrix, objectMatrix, colorTransform);
}

void vectroGraphSetBlendMode(GSgfxBlendFactor source, GSgfxBlendFactor destination)
{
    _src = source;
    _dst = destination;
}
