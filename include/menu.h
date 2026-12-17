#ifndef MENU_H
#define MENU_H

#include <GSgfxTypes.h>
#include <GSinput.h>
#include <menuIds.h>
#include <types.h>
#include <bool.h>
#include <cursorBios.h>

struct Pokemon;
struct tagWINDOW_WORK;
struct tagWINDOW_KEY;
struct tagSPRITE_WORK;

#ifdef __cplusplus
extern "C" {
#endif

void menuInit(u16 windowCapacity);
void menuNintendo(void);
void menuDaemon(void);

enum MenuOpenFlags {
    MENU_OPEN_FLAGS_NONE = 0,
    MENU_OPEN_FLAG_AUTO_CLOSE = 1 << 0,
    MENU_OPEN_FLAG_TOP_PRIORITY = 1 << 1,
    MENU_OPEN_FLAG_NO_ACTIVATE = 1 << 2
};

enum MenuStatusFlags {
    MENU_STATUS_NO_CANCEL = 1 << 3,
    MENU_STATUS_NO_CANCEL_ON_DISCONNECT = 1 << 4
};
s32 menuSetStatus(s32 menuID, u8 status);
void menuSetPosition(s32 menuID, s16 x, s16 y);
void menuPlaySe(s32 menuID, u8 soundEvent);

enum FieldMenuMode {
    FIELD_MENU_MODE_NORMAL = 0,
    FIELD_MENU_MODE_DIRECT_ITEM = 1,
    FIELD_MENU_MODE_UNUSED_2 = 2,
    FIELD_MENU_MODE_UNUSED_3 = 3,
};

s32 menuFieldMain(u8 mode);
u8 menuFieldIsOpen(void);
void menuPdaOpen(void);
void menuReport(void);
void menuIntUnderTakerDispIconOff2(void);
void menuIntUnderTakerDispIconRestore2(void);
void menuIntUnderTakerMenuOpen(void);
void menuIntUnderTakerMenuClose(void);
u8 menuSetEnablePort(u8 portMask);
u8 menuGetEnablePort(void);
typedef enum MenuError {
    MENU_ERROR_NONE,
    MENU_ERROR_CONTROLLER_DISCONNECTED
} MenuError;
MenuError menuGetLastError(void);

enum MenuResult {
    MENU_RESULT_NO_DATA = -3,
    MENU_RESULT_NOT_FOUND = -2,
    MENU_RESULT_INVALID = -1,
    MENU_RESULT_OK = 0
};

s32 menuGetSelectItemNum(s32 menuID);
s32 menuGetCursorFromItemID(s32 menuID, s32 itemID);
s32 menuGetCursor(s32 menuID);
s32 menuSetCursor(s32 menuID, s32 cursor);
s32 menuGetCursorItemID(s32 menuID);
u8 menuCursorCmp(CURSOR previous, CURSOR current);
void menuCursorNormal(struct tagWINDOW_WORK *window, bool useSubStick);
u8 menuIsCheck(s32 menuID);
f32 menuGetTotalTime(void);
f32 menuGetLastTime(void);
void menuButtonNormal(struct tagWINDOW_WORK *window);
void menuDataBiosSetXY(s32 id, s16 x, s16 y);
void menuDataBiosGetXY(s32 id, s16 *x, s16 *y);
u8 menuDataBiosGetDispMax(s32 id);

void windowCloseMain(struct tagWINDOW_WORK *window);
#ifdef __cplusplus
bool menuGetDisp(s32 menuID);
void menuSetDisp(s32 menuID, bool visible);
#else
u8 menuGetDisp(s32 menuID);
void menuSetDisp(s32 menuID, u8 visible);
#endif
u16 windowGetKeyOn(void);
void windowDrawSprite2(s16 x, s16 y, s16 width, s16 height, u32 color,
                       struct tagWINDOW_WORK *window, u16 spriteID, s32 flags,
                       GSgfxLayerID layer);

bool menuPanelInputNumber(long initial, long *output, long lower, long upper,
                          bool closeOnExit);

s32 menuOpen(s32 menuID, bool wait);
u16 windowGetKeyTrg(void);
s32 menuOpenCustom(s32 menuID, s32 parentID, s32 *cursor, u32 flags,
                  bool wait, s32 argCount, ...);
static const s32 MENU_CLOSE_ACTIVE = 0;
s32 menuClose(s32 menuID);

s32 menuCloseCustom(s32 menuID, u32 flags, bool wait);
s32 menuCloseSync(s32 menuID, bool wait);
s32 menuCloseFloor(void);
struct tagWINDOW_KEY menuGetKeyInfo(GSinputDevice device);
u16 windowGetKeyRepeat(void);
s32 windowGetActiveID(void);
s32 windowGetValue(s32 menuID);
void windowDrawSprite(s16 x, s16 y, struct tagWINDOW_WORK *window, u16 spriteID,
                      s32 flags, GSgfxLayerID layer);

#ifdef __cplusplus
}
#endif

#endif
