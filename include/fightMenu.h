#ifndef FIGHTMENU_H
#define FIGHTMENU_H

#include <fightTrainer.h>
#include <bool.h>
#include <types.h>

enum FightMenuInfoMenu {
    FIGHT_MENU_INFO_MENU_COUNTDOWN = -1
};

#ifdef __cplusplus
extern "C" {
#endif
void fightMsgctrlSetValue(u32 selector, unsigned long value);
void fightMenuCloseMsg(void);
void fightMenuOpenLevelUpStatusMenu(struct MENU_LVUP_STATUS *status, u8 showPlus);
void fightMenuSubMenuLvupStatus(struct MENU_LVUP_STATUS *currentStatus, struct MENU_LVUP_STATUS *previousStatus,
                               struct MENU_LVUP_STATUS *difference);
void fightMenuCloseLevelUpStatusMenu(void);
s32 fightMenuWazaWasure(Pokemon *pokemon, u16 wazaDataId);
u8 fightMenuYesNo(void);
void fightMenuOpenInfoMenu(s8 menu);
void fightMenuCloseInfoMenu(u8 menu);
void fightMenuAllFightTrainerCloseStatusMenu(u8 waitForClose);
void fightMenuAllFightOutPokemonCloseStatusMenu(u8 waitForClose);
u8 fightMenuOpenMsg(s32 msgId);
u8 fightMenuOpenTrainerMsg(s32 msgId);
u8 fightMenuOpenMsg2(s32 msgId, u8 fixedPriority);
s32 fightMenuCloseCustom(s32 statusMenuId, s32 mode, u8 wait);
void fightMenuFightOutPokemonCloseStatusMenu(FightOutPokemon *pokemon, u16 fightType, bool unused);
u32 fightMenuGetFightOutPokemonPtrToStatusMenuId(FightOutPokemon *pokemon, u16 fightType, bool unused);

void fightMenuFightOutPokemonRenewStatusMenu(FightOutPokemon *pokemon,
    u16 fightType, bool showDarkStatus);
void fightMenuFightTrainerRenewStatusMenu(FIGHT_TRAINER *trainer, u16 fightType);
void fightMenuFightTrainerOpenStatusMenu(FIGHT_TRAINER *trainer, u16 fightType);
void fightMenuFightTrainerCloseStatusMenu(FIGHT_TRAINER *trainer, u16 fightType, bool waitForClose);
u32 fightMenuGetFightTrainerPtrToStatusMenuId(FIGHT_TRAINER *trainer, u16 fightType);
s32 fightMenuGetFightTrainerPtrToKeyWaitMenuId(FIGHT_TRAINER *trainer, u16 fightType);

void fightMenuFightOutPokemonOpenStatusMenu(FightOutPokemon *pokemon, u16 fightType, bool showDarkStatus);
void fightMenuFightOutPokemonOpenStatusMenuStart(FightOutPokemon *pokemon, u16 fightType, bool showDarkStatus);
void fightMenuFightStatusStartAnimHP(u32 menuId, s16 hp);
void fightMenuFightOutPokemonSetStatusMenuActiveFlag(FightOutPokemon *pokemon, u16 fightType, bool active);
void fightMenuFightOutPokemonCloseStatusMenuAnotherMine(u32 statusMenuId, FightOutPokemon *pokemon, u16 fightType, bool waitForClose, bool unusedLookupFlag);
u8 fightMenuFightTrainerGcHeroOpenMenu(FIGHT_TRAINER *trainer, FightOutPokemon *pokemon, u8 operateAll);
u8 fightMenuFightTrainerAgbHeroOpenMenu(FIGHT_TRAINER *trainer, FightOutPokemon *pokemon);
s16 fightMenuFightTrainerGcHeroSelectIrekaeFightPokemon(FIGHT_TRAINER *trainer, FightOutPokemon *pokemon, u16 fightType, u8 allowCancel, u8 flag);
s16 fightMenuFightTrainerAgbHeroSelectIrekaeFightPokemon(FIGHT_TRAINER *trainer, u16 fightType, u8 allowCancel, FightOutPokemon *pokemon);

#ifdef __cplusplus
}
#endif

#endif
