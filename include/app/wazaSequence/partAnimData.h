#ifndef PART_ANIM_DATA_H
#define PART_ANIM_DATA_H

#include <types.h>
#include <GSmodel.h>

static const int PART_ANIM_MAX_TARGETS = 8;

enum PartAnimKind {
    PART_ANIM_KIND_MODEL_TEXTURE = 1,
    PART_ANIM_KIND_PART_TARGETS
};

struct PartAnimData {
    u8 kind;
    u8 count;
    u8 partIndices[PART_ANIM_MAX_TARGETS];
    u8 textureIndices[PART_ANIM_MAX_TARGETS];
    u8 animIndex;
};

void wazaSequenceSysPartAnimationStart(GSmodel *model, PartAnimData *data);

#endif
