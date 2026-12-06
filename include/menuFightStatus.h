#ifndef MENU_FIGHT_STATUS_H
#define MENU_FIGHT_STATUS_H

#include <bool.h>
#include <types.h>

struct tagWINDOW_WORK;
struct tagSPRITE_WORK;

#ifdef __cplusplus
extern "C" {
#endif

void menuFightDrawParam(struct tagWINDOW_WORK *window, struct tagSPRITE_WORK *sprite);
void menuFightDrawCheckDark(struct tagWINDOW_WORK *window, struct tagSPRITE_WORK *sprite);
s32 menuFightStatusCtrl(struct tagWINDOW_WORK *window);

void menuFightStatusSetActive(u32 menuId, bool active);
void menuFightStatusSetHP(u32 menuId, s16 hp);
s32 menuFightStatusWaitAnimeEXP(u32 menuId, u8 wait);
void menuFightStatusStartAnimEXP(u32 menuId, u32 exp);
s32 menuFightStatusWaitAnimeHP(u32 menuId, u8 wait);
void menuFightStatusStartAnimHP(u32 menuId, s16 hp);

#ifdef __cplusplus
}

struct Pokemon;
struct MENU_POKEMON_STATUS;

s32 menuFightDrawDarkPanel(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite,
                         Pokemon *pokemon, MENU_POKEMON_STATUS *status);
void menuUpdateStatusTime(void);
#endif

#endif
