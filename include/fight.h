#ifndef FIGHT_H
#define FIGHT_H

#include <types.h>
#include <bool.h>
#include <FightResult.h>
#include <fightAction.h>
#include <fightResource.h>
#include <GSthread.h>

enum FightMainCameraMode {
    FIGHT_MAIN_CAMERA_MODE_FULL = 0,
    FIGHT_MAIN_CAMERA_MODE_SIMPLE
};

enum FightColosseumTrainerIndex {
    FIGHT_COLOSSEUM_TRAINER_INDEX_UNSET = -1,
    FIGHT_COLOSSEUM_TRAINER_INDEX_FIRST,
    FIGHT_COLOSSEUM_TRAINER_INDEX_SECOND,
    FIGHT_COLOSSEUM_TRAINER_INDEX_THIRD,
    FIGHT_COLOSSEUM_TRAINER_INDEX_FOURTH,
    FIGHT_COLOSSEUM_TRAINER_INDEX_COUNT
};

#ifdef __cplusplus
class Hero;
struct FloorModuleInterface;
#endif

#ifdef __cplusplus
extern "C" {
#endif

void fightSoundOpenPlayInit(void);
extern s8 fightColosseumTrainerIndex;
extern u8 fightResultReadyFlag;
extern u32 dbgEffLoadFsysGroupID;
extern u8 fightMenuCancelFlag;
extern u8 fightNekoniKobanFlag;
u8 fightActionFlowSyuuryouPre(FIGHT_ACTION *action);
u8 fightActionFlowSyuuryou(FIGHT_ACTION *action);
u8 fightActionFlowSyuuryouPost(FIGHT_ACTION *action);
u8 fightIsFight(void);
void fightSetFightResultId(u16 result);

void fightInit(void);
void fightDataRewrite(void);
void fightFreeDeck(u16 encountNo);
u8 fightReadDeck(u16 encountNo);
void fightCloseAllMenu(void);
void fightSetFightEncountDataId(u16 encountNo);
u16 fightGetFightEncountDataId(void);
void fightSetGsthreadPtrFightMain(GSthread *thread);
void fightSetFightFlag(u8 flag);
void fightMain(void);
void fightRegWzxLoadAll(s8 resourceCategory);
#ifdef __cplusplus
void fightSetMenuCtrlHero(Hero *hero);
Hero *fightGetMenuCtrlHero(void);
FloorModuleInterface *fightGetFloorModule(void);
#endif

u8 fightMainAllCamera(u8 simpleCamera, u8 stopCamera);
void fightMainSetAllDispFlag(bool visible);
void fightMainWaitFrame(s32 frameCount);
void fightMainWaitFrameEffect(u32 frames);
void fightMainDebugMenu(void);

#ifdef __cplusplus
}
#endif

#endif
