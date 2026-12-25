#ifndef MENU_CB_COMMON_H
#define MENU_CB_COMMON_H

#include <types.h>

static const u32 MENU_CB_TEXT_WHITE_RGB = (255u << 24) | (255u << 16) | (255u << 8);

struct tagSPRITE_WORK;
struct MenuSpriteData;

#ifdef __cplusplus
extern "C" {
#endif

s8 menuCB_MessageDispCheck(void);
void menuCB_MessageDispOff(void);
void menuCB_MessageDispOn(s32 msgID, bool mode);
s32 menuCB_GetDisconnectedGBA(void);
void menuCBSpriteSetData(struct tagSPRITE_WORK *sprite, struct MenuSpriteData *data);
s32 menuCB_MenuRollback(s32 menuID);
s32 menuCB_MenuPop(void);
void menuCB_MenuPush(s32 menuID);
s32 menuCB_CurrentMenuID(void);
void menuCB_InitMenu(s32 menuID);

#ifdef __cplusplus
}
#endif

#endif
