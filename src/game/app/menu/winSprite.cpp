#include <winSprite.h>

u8 winSpriteGetDisp(tagSPRITE_WORK *sprite)
{
    if (sprite == NULL) {
        return 0;
    }
    return (sprite->mFlags & SPRITE_FLAG_DISP) != 0;
}

void winSpriteSetDisp(tagSPRITE_WORK *sprite, bool visible)
{
    if (sprite == NULL) {
        return;
    }
    if (visible) {
        sprite->mFlags |= SPRITE_FLAG_DISP;
    } else {
        sprite->mFlags &= ~SPRITE_FLAG_DISP;
    }
}

void winSpriteRelease(tagSPRITE_WORK **list)
{
    if (list == NULL) {
        return;
    }
    tagSPRITE_WORK **node = list;
    while (*node != NULL) {
        (*node)->mFlags = 0;
        node = &(*node)->mNext;
    }
    *list = NULL;
}
