#include <string.h>

#include <dolphin/gx.h>
#include <dolphin/mtx.h>

#include <hsd/cobj.h>
#include <hsd/debug.h>
#include <hsd/fog.h>

static inline HSD_FogAdj *HSD_FogGetAdj(HSD_Fog *fog)
{
    return fog != NULL ? fog->adjust : NULL;
}

static inline enum HSD_FogAdjFlags HSD_FogAdjGetFlags(HSD_FogAdj *adjust)
{
    return adjust != NULL ? adjust->flags : HSD_FOGADJ_FLAG_NONE;
}

static inline s32 HSD_FogAdjGetCenter(HSD_FogAdj *adjust)
{
    return adjust != NULL ? adjust->center : -1;
}

static inline s32 HSD_FogAdjGetWidth(HSD_FogAdj *adjust)
{
    return adjust != NULL ? adjust->width : -1;
}

static inline Mtx44Ptr HSD_FogAdjGetProjection(HSD_FogAdj *adjust)
{
    if (adjust != NULL) {
        return adjust->mtx;
    }
    return NULL;
}

static void DisableFog(void)
{
    GXColor color = { 0 };

    GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, color);
}

static inline void SetFogForCamera(HSD_Fog *fog, HSD_CObj *camera)
{
    GXSetFog(fog->type, fog->start, fog->end, HSD_CObjGetNear(camera),
             HSD_CObjGetFar(camera), fog->color);
}

static void MakeOrthographicFogProjection(Mtx44 matrix, const f32 projection[7])
{
    matrix[0][0] = projection[1];
    matrix[0][3] = projection[2];
    matrix[1][1] = projection[3];
    matrix[1][3] = projection[4];
    matrix[2][2] = projection[5];
    matrix[2][3] = projection[6];
    matrix[3][3] = 1.0f;
}

void HSD_FogSet(HSD_Fog *fog)
{
    HSD_FogAdj *adjust;
    enum HSD_FogAdjFlags flags;
    HSD_CObj *camera;
    GXFogAdjTable table;
    Mtx44 matrix;
    Mtx44Ptr projmtx;
    f32 viewport[6];
    f32 projection[7];
    s32 center;
    s32 width;

    if (fog == NULL) {
        DisableFog();
        return;
    }

    camera = HSD_CObjGetCurrent();

    if (camera == NULL) {
        HSD_Panic(__FILE__, 87, "You must specify CObj first.\n");
    }

    SetFogForCamera(fog, camera);

    adjust = HSD_FogGetAdj(fog);
    flags = HSD_FogAdjGetFlags(adjust);

    if (adjust != NULL && (flags & HSD_FOGADJ_FLAG_ANY) != 0) {
        GXGetViewportv(viewport);

        if (flags & HSD_FOGADJ_FLAG_CENTER) {
            const s32 HSD_FOG_ADJ_OFFSET_BIAS = 320;
            const f32 HSD_FOG_ADJ_FIELD_WIDTH = 640.0f;
            s32 offset = HSD_FogAdjGetCenter(adjust);

            center = (s32)(viewport[0] + viewport[2] *
                           (f32)(offset + HSD_FOG_ADJ_OFFSET_BIAS) / HSD_FOG_ADJ_FIELD_WIDTH);
        } else {
            center = (s32)(viewport[0] + viewport[2] / 2.0f);
        }

        if (flags & HSD_FOGADJ_FLAG_WIDTH) {
            width = HSD_FogAdjGetWidth(adjust);
        } else {
            width = (s32)viewport[2];
        }

        if (flags & HSD_FOGADJ_FLAG_MTX) {
            projmtx = HSD_FogAdjGetProjection(adjust);
        } else {
            projmtx = matrix;
            memset(matrix, 0, sizeof(matrix));
            GXGetProjectionv(projection);

            switch ((s32)projection[0]) {
            case GX_PERSPECTIVE:
                matrix[0][0] = projection[1];
                matrix[0][2] = projection[2];
                matrix[1][1] = projection[3];
                matrix[1][2] = projection[4];
                matrix[2][2] = projection[5];
                matrix[2][3] = projection[6];
                matrix[3][2] = -1.0f;
                break;
            default:
                MakeOrthographicFogProjection(matrix, projection);
                break;
            }
        }

        GXInitFogAdjTable(&table, (u16)width, projmtx);
        GXSetFogRangeAdj(GX_TRUE, (u16)center, &table);
    } else {
        GXSetFogRangeAdj(GX_FALSE, 0, NULL);
    }
}
