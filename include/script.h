#ifndef SCRIPT_H
#define SCRIPT_H

#include <bool.h>
#include <types.h>
#include <scriptModel.h>

struct Pokemon;
struct GSvec;
#ifdef __cplusplus
class Hero;
#endif

enum ElevatorDirection {
    ELEVATOR_DIRECTION_POSITIVE_Z = 2,
    ELEVATOR_DIRECTION_NEGATIVE_Z,
    ELEVATOR_DIRECTION_POSITIVE_X,
    ELEVATOR_DIRECTION_NEGATIVE_X
};

#ifdef __cplusplus
extern "C" {
#endif
void scriptOpenItemMenu(void);
void scriptLightSetDisp(unsigned long lightID, int display);
void scriptPlayPokemonNakigoe(u16);
long scriptContinueSave(void);
long scriptBattleMountainEnd(int);
s32 scriptSoundOpenPlayME(u32, u32, u8);
bool pcBoxAllSearchPokemon(int pokemonDataID);
long scriptHizukiAway(unsigned long group, unsigned long id);
u8 scriptPeopleInsideCheck(struct GSvec* segmentStart, struct GSvec* segmentEnd, float radius, struct GSvec* testPos);
s32 floorEventCtrlElevatorFollower(u32 floor, u32 index, u16 mode, u32 direction);
s32 floorEventCtrlElevatorHero(u32 floor, u32 index, u16 mode, u32 direction);
s32 scriptHeroCtrlElevator(u32 floor, u32 index, u16 mode, u32 direction);
u8 scriptCheckHizukiFollow(void);
u8 scriptPartyChange(u8 join);
int scriptAddPoint(int point);
void scriptSetPoint(int point);
int scriptGetPoint(void);
int scriptAddPremium(int premium);
void scriptSetPremium(int premium);
int scriptGetPremium(void);
int scriptAddPokedoru(int amount);
int scriptGetPokedoru(void);
int scriptHaveItem(int itemId);
int scriptAddItem(int itemId, int count);
int scriptGetItem(int itemId, int count);
#ifdef __cplusplus
u8 scriptCheckTemochiPokemon(Hero *hero);
void scriptStoreTemochiPokemon(Hero *hero);
#endif
s32 scriptGetEarthRibbon(void);
s16 scriptCatchPokemon(u8 giftKind);
int controlTV(int);
int controlTVScreen(void);
int scriptGetRandom(int);
void scriptSetCol(int colID, u8 enable);
int scriptGetEventColID(void);
int scriptSetEventColID(int colID);
void scriptSetEventCol(u8 enable);
int scriptEncount(u16 encountId, bool fadeIn, int suppressReturnFadeIn);
int scriptPokemonRememberWaza(struct Pokemon*, int);
int scriptPokemonTeachWazaIndex(int);
void scriptWaitTime(float);
s32 scriptSetMemoFlag(void);
int scriptIsButtonPush(void);
int scriptIsMoveButtonPush(void);
int scriptIsTrigerPush(void);
u16 *scriptGetPokemonNickName(int slot);
int scriptGetDarkPokemonNum(void);
int scriptGetPokemonNum(void);
int scriptFloorCharSetPos(unsigned long index, float x, float y, float z);
int scriptFloorCharSetDisp(unsigned long index, unsigned long visible);
void scriptGlowStart(float, u8, u8, u8, u8, u8);
void scriptGlowEnd(void);
void scriptSetLensFlare(u32, bool, float, float, float);
int scriptGetDarkPointZeroPokemonNum(void);
int scriptSetEndedMotion(unsigned long group, unsigned long id, long motion, u8 loop);
#ifdef __cplusplus
}
#endif

#endif
