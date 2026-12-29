#ifndef MENU_TITLE_H
#define MENU_TITLE_H

#include <winSprite.h>

#ifdef __cplusplus
extern "C" {
#endif

void menuTitleHook(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
void menuTitleOptionHook(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
void menuTitleReadWazaSelectMenu(void);
void menuTitleBattleSelectFree(void);
void menuTitleUnloadMapModels(void);
void menuTitleCursorAnime(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
void menuTitleCursorAnimeMain(void);
void menuTitleMainSub(void);

#ifdef __cplusplus
}
#endif

#endif
