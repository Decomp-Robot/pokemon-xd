#ifndef GSVEC_H
#define GSVEC_H

#include <types.h>
#include <GSmtx.h>

#ifndef GSVEC_IVEC2_DEFINED
#define GSVEC_IVEC2_DEFINED

struct GSivec2 {
    s16 x;
    s16 y;
};

#endif

#ifdef __cplusplus
struct GSvec;
#else
typedef struct GSvec GSvec;
#endif

#ifndef GSVEC_STRUCT_DEFINED
#define GSVEC_STRUCT_DEFINED
struct GSvec {
    f32 x;
    f32 y;
    f32 z;
#ifdef __cplusplus
    GSvec() {}
    void clear();
    void set(f32 positionX, f32 positionY, f32 positionZ) {
        x = positionX;
        y = positionY;
        z = positionZ;
    }
    GSvec(const GSvec &other) : x(other.x), y(other.y), z(other.z) {}
    GSvec &operator=(const GSvec &other) {
        x = other.x;
        y = other.y;
        z = other.z;
        return *this;
    }
    GSvec(f32 positionX, f32 positionY, f32 positionZ)
        : x(positionX), y(positionY), z(positionZ) {}

#endif

};
#endif

#ifdef __cplusplus
extern "C" {
#endif

void GSvecCopy(GSvec *out, const GSvec *value);

void GSvecMakeFromQuat(GSvec *euler, const f32 *quat);
void GSvecTransformQuat(GSvec *out, const f32 *quat, const GSvec *value);

#ifdef __cplusplus
}
#endif

extern GSvec xAxisVector;
extern GSvec yAxisVector;
extern GSvec zAxisVector;
extern GSvec zeroVector;
extern GSvec unitScaleVector;

#endif
