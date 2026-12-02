#ifndef FIGHT_ITEM_H
#define FIGHT_ITEM_H

#include <itemFightItem.h>

static const s32 FIGHT_ITEM_COUNT_NONE = -1;

#ifdef __cplusplus
extern "C" {
#endif

void fightItemCreate(FIGHT_ITEM *item, u16 itemDataId, u16 targetDataId, s32 count);
void fightItemInit(FIGHT_ITEM *item);

#ifdef __cplusplus
}
#endif

#endif
