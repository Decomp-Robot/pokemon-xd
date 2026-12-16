#ifndef WINDOW_H
#define WINDOW_H

#include <GSgfx.h>
#include <cursorBios.h>
#include <dolphin/pad.h>
#include <menu.h>
#include <winSprite.h>
#include <stdarg.h>

struct WINDOW_SYS_WORK {
    u16 mWindowCapacity;
    u8 mPadding[6];
    s32 mActiveID;
    tagWINDOW_WORK* mWindowPool;
    tagWINDOW_WORK* mWindowList;
    tagWINDOW_KEY mKey;
    tagWINDOW_KEY mPortKeys[PAD_MAX_CONTROLLERS];
    u8 mEnablePortMask;
    MenuError mLastError;
    s32 mLastErrorMenuID;
};

extern WINDOW_SYS_WORK winSysWork;
extern WINDOW_SYS_WORK winSysWork2;

static const s32 WINDOW_RESULT_CANCELLED = -1;

#ifdef __cplusplus
extern "C" {
#endif
void windowInit(u16 capacity);
tagWINDOW_WORK *windowOpen(s32 *cursor, s32 menuID, s32 parentID, u32 flags,
                           s32 argCount, va_list args);
tagWINDOW_KEY* windowGetPortKeyInfo(u8 portMask);
tagWINDOW_KEY* windowGetPortKeyInfo2(u8 portMask);

void windowCreateCursorSprite(tagWINDOW_WORK* window);
tagWINDOW_WORK *windowSearchID(s32 windowID);
tagSPRITE_WORK* windowSearchItemID(tagWINDOW_WORK* window, u16 itemID);
u8 windowCheckCursor(s32 windowID, bool wait);
void windowSetParam(tagWINDOW_WORK *window, s32 index, s32 value);
s32 windowGetParam(tagWINDOW_WORK *window, s32 index);
CURSOR windowGetCursor(s32 windowID);
u16 windowGetKeyTrg(void);
u16 windowGetKeyRepeat(void);
enum WindowDrawFlags {
    WINDOW_DRAW_FLIP_X = 1,
    WINDOW_DRAW_FLIP_Y = 2
};
void windowDrawSprite(s16 x, s16 y, tagWINDOW_WORK *window, u16 spriteID,
                         s32 drawMode, GSgfxLayerID layer);
void windowDrawSprite2(s16 x, s16 y, s16 width, s16 height, u32 color,
                       tagWINDOW_WORK *window, u16 spriteID, s32 drawMode,
                       GSgfxLayerID layer);
void windowDrawSprite3(s16 x, s16 y, s16 width, s16 height, u32 color,
                       tagWINDOW_WORK *window, u16 spriteID, s16 offsetX,
                       s16 offsetY, s16 clipWidth, s16 clipHeight, u32 flags,
                       GSgfxLayerID layer);
s32 windowGetActiveID();
s32 windowGetValue(s32 windowID);
u16 windowGetKeyOn();
enum WindowCloseFlags {
    WINDOW_CLOSE_DEFAULT = 0,
    WINDOW_CLOSE_CHILDREN_ONLY = 1,
    WINDOW_CLOSE_KEEP_CHILDREN = 2,
    WINDOW_CLOSE_RESPECT_MENU_FLAG = 4
};
s32 windowClose(tagWINDOW_WORK *window, u32 flags);
void windowCloseMain(tagWINDOW_WORK *window);
struct WINDOW_FREE_WORK *windowGetFreeWork(tagWINDOW_WORK *window);
void *windowGetAllocPtr(tagWINDOW_WORK *window);
void *windowAllocMemory(tagWINDOW_WORK *window, s32 size);
#ifdef __cplusplus
}
#endif

#endif
