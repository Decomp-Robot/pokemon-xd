#ifndef APP_MSGCTRL_H
#define APP_MSGCTRL_H

#include <msgctrl.h>

#ifdef __cplusplus
extern "C" {
#endif

s32 msgctrlWait(MSG_TASK_WORK *task);
s32 msgctrlPalette(MSG_TASK_WORK *task);
s32 msgctrlSeOff(MSG_TASK_WORK *task);
s32 msgctrlSeOn(MSG_TASK_WORK *task);
s32 msgctrlShadow(MSG_TASK_WORK *task);
s32 msgctrlAlign(MSG_TASK_WORK *task);
s32 msgctrlTalkSE(MSG_TASK_WORK *task);
s32 msgctrlIndentOff(MSG_TASK_WORK *task);
s32 msgctrlLineSpace(MSG_TASK_WORK *task);
s32 msgctrlBaseLineBias(MSG_TASK_WORK *task);
s32 msgctrlSndPlay(MSG_TASK_WORK *task);
s32 msgctrlSndWait(MSG_TASK_WORK *task);
s32 msgctrlSetPeopleTalkFlag(MSG_TASK_WORK *task);

u16 *msgctrlEvStrBuf0(void);
u16 *msgctrlEvStrBuf1(void);
u16 *msgctrlAttackMons(void);
u16 *msgctrlDeffenceMons(void);
u16 *msgctrlClientMos(void);
u16 *msgctrlTsuikaMons(void);
u16 *msgctrlMyName(void);
u16 *msgctrlMyMons(void);
u16 *msgctrlMyMons2(void);
u16 *msgctrlEnemyMons(void);
u16 *msgctrlEnemyMons2(void);
u16 *msgctrlEnemyTmons(void);
u16 *msgctrlEnemyTmons2(void);
u16 *msgctrlSpeabiNamea(void);
u16 *msgctrlSpeabiNamed(void);
u16 *msgctrlSpeabiNamec(void);
u16 *msgctrlSpeabiNamet(void);
u16 *msgctrlClientnowork(void);
u16 *msgctrlSideAttackNameha(void);
u16 *msgctrlSideAttackNamewo(void);
u16 *msgctrlSideAttackNameno(void);
u16 *msgctrlTrainerType(void);
u16 *msgctrlTrainerName(void);
u16 *msgctrlTrainerLose(void);
u16 *msgctrlTrainerEnename(void);
u16 *msgctrlTrainerEnename2(void);
u16 *msgctrlTrainerClientno(void);
u16 *msgctrlWazaName(void);
u16 *msgctrlItemName(void);
u16 *msgctrlPasoName(void);
u16 *msgctrlHero(void);
u16 *msgctrlHizuki(void);
u16 *msgctrlDigit(void);
u16 *msgctrlDigit2(void);
u16 *msgctrlPokemon(void);
u16 *msgctrlPokemon2(void);
u16 *msgctrlMenuDigit(void);
u16 *msgctrlMenuDigit2(void);
u16 *msgctrlMenuPokemon(void);
u16 *msgctrlMenuMsg(void);
u16 *msgctrlEvStrBuf2(void);
u16 *msgctrlSideDefenceNameha(void);
u16 *msgctrlSideDefenceNamewo(void);
u16 *msgctrlSideDefenceNameno(void);
u16 *msgctrlMenuUDigit(void);
u16 *msgctrlMenuUDigit2(void);
u16 *msgctrlMenuHex(void);
u16 *msgctrlMenuHex2(void);
u16 *msgctrlMenuZDigit(void);
u16 *msgctrlMenuZDigit2(void);
u16 *msgctrlMoney(void);
u16 *msgctrlTime(void);
u16 *msgctrlString(void);
u16 *msgctrlMenuFullDigit(void);
u16 *msgctrlMenuMoney(void);
u16 *msgctrlMenuMsg2(void);
u16 *msgctrlString2(void);
u16 *msgctrlMenuDigitH(void);
u16 *msgctrlMenuDigitH2(void);
u16 *msgctrlMenuUDigitH(void);
u16 *msgctrlMenuUDigitH2(void);
u16 *msgctrlMoneyH(void);
u16 *msgctrlTimeH(void);
u16 *msgctrlMenuHexH(void);
u16 *msgctrlMenuHexH2(void);
u16 *msgctrlMenuZDigitH(void);
u16 *msgctrlMenuZDigitH2(void);
u16 *msgctrlMenuMoneyH(void);
u16 *msgctrlDigitH(void);
u16 *msgctrlDigitH2(void);

u32 msgctrlItem(void);
u32 msgctrlItem2(void);
u32 msgctrlMsgID(void);
u32 msgctrlWaza(void);
u32 msgctrlPokemonID(void);
u32 msgctrlMenuMsgID(void);
u32 msgctrlMenuMsgID2(void);
u32 msgctrlTribe(void);
u16 msgctrlNpc(void);

#ifdef __cplusplus
}
#endif

#endif
