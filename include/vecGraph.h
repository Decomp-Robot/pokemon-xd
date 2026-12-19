#ifndef VEC_GRAPH_H
#define VEC_GRAPH_H

#include <types.h>
#include <flashcalc.h>
#include <flashmenu.h>
#include <GSgfx.h>

extern "C" {
void vectorGraph(u32 resourceId, _FILLSTYLEARRAY* fills, _LINESTYLEARRAY* lines,
                 _SHAPERECORD* records, FLASHMATRIXF* parentMatrix,
                 FLASHMATRIXF* objectMatrix, FLASHCXFORM* colorTransform, u8 flags);
void vectroGraphSetBlendMode(GSgfxBlendFactor source, GSgfxBlendFactor destination);
}

#endif
