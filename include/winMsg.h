#ifndef WINMSG_H
#define WINMSG_H
struct tagWINDOW_WORK;
struct tagSPRITE_WORK;
#include <types.h>

enum WinMsgWindow {
    WINMSG_WINDOW_NONE = -1,
    WINMSG_WINDOW_UNK_0,
    WINMSG_WINDOW_FIELD_MENU,
    WINMSG_WINDOW_MENU,
    WINMSG_WINDOW_FIELD,
    WINMSG_WINDOW_FIGHT,
    WINMSG_WINDOW_LEVEL_UP_STATUS,
    WINMSG_WINDOW_ERROR_DIALOG,
    WINMSG_WINDOW_FIELD_STATUS,
    WINMSG_WINDOW_UNK_8,
    WINMSG_WINDOW_LEVEL_UP_FIELD_STATUS
};

#ifdef __cplusplus
typedef bool WinMsgBool;
extern "C" {
#else
typedef u8 WinMsgBool;
#endif
void winMsgOpenWithSE(s8 kind, u32 message, WinMsgBool wait, WinMsgBool flags, u8 sound);

s32 winMsgDraw(struct tagWINDOW_WORK *window, struct tagSPRITE_WORK *sprite);
s32 winMsgCtrl(struct tagWINDOW_WORK *window);
s32 winMsgCtrlYesNo(struct tagWINDOW_WORK *window);
void winMsgButton(struct tagWINDOW_WORK *window);
void winMsgOpenFightNoWait(u32 message, WinMsgBool wait, WinMsgBool flags);
void winMsgOpenFight2(u32 message, WinMsgBool wait, WinMsgBool flags, WinMsgBool fixedPriority);
s32 winMsgOpen(s8 kind, u32 message, WinMsgBool wait, WinMsgBool flags);
void winMsgClose(WinMsgBool wait);
void winMsgOpenError(u32 message, WinMsgBool wait, WinMsgBool flags);
void winMsgCloseError(WinMsgBool wait);
s32 winMsgOpenFight(u32 message, WinMsgBool wait, WinMsgBool flags);
void winMsgCloseFight(WinMsgBool wait);
u8 winMsgCloseCheckFight(void);
#ifdef __cplusplus
}
#endif
struct MENU_LVUP_STATUS {
    WinMsgBool mShowPlus;
    u8 _01;
    s16 mHp;
    s16 mAttack;
    s16 mDefense;
    s16 mSpeed;
    s16 mSpAttack;
    s16 mSpDefense;
};
#ifdef __cplusplus
extern "C" {
#endif
s8 winMsgCheck(void);
s32 winMsgCheckField(void);
s32 winMsgOpenFieldWithSE(u32 message, WinMsgBool wait, WinMsgBool flags, u8 sound);
s32 winMsgOpenField(u32 message, WinMsgBool wait, WinMsgBool flags);
void winMsgCloseField(WinMsgBool wait);
#ifdef __cplusplus
void winMsgOpenLevelUpFiledStatus(struct MENU_LVUP_STATUS *status, bool wait);
void winMsgOpenLevelUpStatus(struct MENU_LVUP_STATUS *status, bool wait);
void winMsgCloseLevelUpStatus(bool wait);
#else
void winMsgOpenLevelUpFiledStatus(struct MENU_LVUP_STATUS *status, u8 wait);
void winMsgCloseLevelUpStatus(u8 wait);
#endif
#ifdef __cplusplus
}
#endif
#endif
