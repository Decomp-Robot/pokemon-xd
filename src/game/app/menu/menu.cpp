#include <menu.h>
#include <menuDataBios.h>
#include <menuItemBios.h>
#include <menuOffScreen.h>
#include <menuSeBios.h>
#include <winSprite.h>
#include <window.h>
#include <GSgfx.h>
#include <GSinput.h>
#include <GSlog.h>
#include <GSres.h>
#include <GSsndPlayback.h>
#include <GStexture.h>
#include <GSthread.h>
#include <dolphin/gx/GXEnum.h>
#include <dolphin/pad.h>
#include <fade.h>
#include <flashsystem.h>
#include <floor.h>
#include <fsysResourceIds.h>
#include <gbaCommand.h>
#include <menuFace.h>
#include <pause.h>
#include <soundIds.h>
#include <sprite.h>
#include <string.h>
#include <time.h>
#include <math.h>

static inline void getPadDevice(s32 portIndex, GSinputDevice &device)
{
    GSinputDevice padIds[PAD_MAX_CONTROLLERS] = {
        GS_INPUT_PORT_1, GS_INPUT_PORT_2, GS_INPUT_PORT_3, GS_INPUT_PORT_4
    };
    device = padIds[portIndex];
}

static u8 connect_bak[PAD_MAX_CONTROLLERS];
static u8 connect[PAD_MAX_CONTROLLERS];
static f32 _currentTime;
static f32 _currentAddTime;
static s32 _menuCount;

static f32 _gettLastTime(void);
static void _menuUpdateKeyInfo(WINDOW_SYS_WORK *sysWork, WINDOW_SYS_WORK *sysWork2);

GSgfxVF menuHyperModeVf;

static const s32 windowFadePriority = 80;
static const s32 cursorToleranceStepX = 16;
static const s32 cursorToleranceStepY = 12;
static const s32 cursorRangeX = 640;
static const s32 cursorRangeY = 480;
static const f32 menuTimeCycle = 1.0f;
static const u8 offScreenMenuPriority = 1;
static const s32 menuFaceCapacity = 25;
static const u32 menuTextureGroup = 0;

extern "C" unsigned char uv_cmn_win_00[] ATTRIBUTE_ALIGN(GS_TEXTURE_IMAGE_ALIGNMENT) = {
#include <menu/uv_cmn_win_00.inc>
};

extern "C" unsigned char tex_warning[] ATTRIBUTE_ALIGN(GS_TEXTURE_IMAGE_ALIGNMENT) = {
#include <menu/tex_warning.inc>
};

extern "C" unsigned char tex_warning_pstar[] ATTRIBUTE_ALIGN(GS_TEXTURE_IMAGE_ALIGNMENT) = {
#include <menu/tex_warning_pstar.inc>
};

extern "C" unsigned char uv_cmn_csr_00[] ATTRIBUTE_ALIGN(GS_TEXTURE_IMAGE_ALIGNMENT) = {
#include <menu/uv_cmn_csr_00.inc>
};

extern "C" unsigned char uv_common_icon_00[] ATTRIBUTE_ALIGN(GS_TEXTURE_IMAGE_ALIGNMENT) = {
#include <menu/uv_common_icon_00.inc>
};

MenuError menuGetLastError(void)
{
    return winSysWork.mLastError;
}

u8 menuGetOffScreenFlag(void)
{
    return menuOffScreenCheckEnable(false);
}

void menuReleaseOffScreen(f32 duration)
{
    menuOffScreenFadeSet(0.0f, duration);
    menuOffScreenFadeSync(true);
    menuOffScreenRelease();
}

void menuCreateOffScreen(f32 duration, f32 endRate)
{
    menuOffScreenCreate(true);
    menuOffScreenSetDisp(true);
    menuOffScreenSetPriority(offScreenMenuPriority);
    menuOffScreenFadeSet(endRate, duration);
}

s32 menuGetSelectItemNum(s32 menuID)
{
    s32 count = 0;
    MenuData *data = menuDataBiosGetPtr(menuID);
    if (data == 0) {
        return 0;
    }

    s16 itemID = data->mFirstItemID;
    while (true) {
        tagMENU_ITEM_DATA *item = menuItemBiosGetPtr(menuID, itemID);
        if (item->mSelectFlag) {
            count++;
        }
        if (item->mChainEndFlag) {
            break;
        }
        itemID = item->mNextID;
    }
    return count;
}

s32 menuGetCursorFromItemID(s32 menuID, s32 itemID)
{
    MenuData *data = menuDataBiosGetPtr(menuID);
    if (data == 0) {
        return MENU_RESULT_NO_DATA;
    }

    s16 currentID;
    s32 cursor = 0;

    currentID = data->mFirstItemID;
    while (true) {
        tagMENU_ITEM_DATA *item = menuItemBiosGetPtr(menuID, currentID);
        if ((u32)currentID == (u32)itemID) {
            if (item->mSelectFlag) {
                return cursor;
            }
            return MENU_RESULT_INVALID;
        }
        if (item->mSelectFlag) {
            cursor++;
        }
        if (item->mChainEndFlag) {
            break;
        }
        currentID = item->mNextID;
    }
    return MENU_RESULT_NOT_FOUND;
}

bool menuGetDisp(s32 menuID)
{
    tagWINDOW_WORK *window = windowSearchID(menuID);
    if (window == 0) {
        return false;
    }
    return (window->mStateFlags & WINDOW_STATE_FLAG_DISP) != 0;
}

void menuSetDisp(s32 menuID, bool visible)
{
    tagWINDOW_WORK *window = windowSearchID(menuID);
    if (window != 0) {
        if (visible) {
            window->mStateFlags |= WINDOW_STATE_FLAG_DISP;
        } else {
            window->mStateFlags &= ~WINDOW_STATE_FLAG_DISP;
        }
    }
}

s32 menuGetCursorItemID(s32 menuID)
{
    s32 cursor = menuGetCursor(menuID);
    if (cursor == MENU_RESULT_INVALID) {
        return 0;
    }

    MenuData *data = menuDataBiosGetPtr(menuID);
    if (data == 0) {
        return 0;
    }

    s16 itemID;
    s32 index = 0;

    itemID = data->mFirstItemID;
    while (true) {
        tagMENU_ITEM_DATA *item = menuItemBiosGetPtr(menuID, itemID);
        if (item->mSelectFlag) {
            if (index == cursor) {
                return (u32)itemID;
            }
            index++;
        }
        if (item->mChainEndFlag) {
            break;
        }
        itemID = item->mNextID;
    }
    return 0;
}

s32 menuSetCursor(s32 menuID, s32 cursor)
{
    tagWINDOW_WORK *window = windowSearchID(menuID);
    if (window != 0) {
        window->mCursor.y = (s8)cursor;
    } else {
        return MENU_RESULT_INVALID;
    }
    return MENU_RESULT_OK;
}

s32 menuGetCursor(s32 menuID)
{
    tagWINDOW_WORK *window = windowSearchID(menuID);
    if (window != 0) {
        return window->mCursor.y + window->mCursor.x;
    }
    return MENU_RESULT_INVALID;
}

s32 menuCloseSync(s32 menuID, bool wait)
{
    if (wait) {
        while (true) {
            if (windowSearchID(menuID) == 0) {
                return 0;
            }
            if (GSthreadGetCurrentThread() == 0) {
                GSlogWrite("%s(0x%08x)  スレッドから呼ぶようにしてください\n", __FUNCTION__, menuID);
                break;
            }
            GSthreadSwitch();
        }
    } else {
        return windowSearchID(menuID) != 0;
    }
    return 0;
}

s32 menuCloseFloor(void)
{
    return windowClose(0, WINDOW_CLOSE_RESPECT_MENU_FLAG);
}

s32 menuClose(s32 menuID)
{
    if (menuID == MENU_CLOSE_ACTIVE) {
        menuID = windowGetActiveID();
    }
    return menuCloseCustom(menuID, WINDOW_CLOSE_DEFAULT, false);
}

s32 menuCloseCustom(s32 menuID, u32 flags, bool wait)
{
    tagWINDOW_WORK *window = windowSearchID(menuID);
    if (window == 0) {
        return 1;
    }
    windowClose(window, flags);
    menuCloseSync(menuID, wait);
    return 0;
}

u8 menuIsCheck(s32 menuID)
{
    return windowSearchID(menuID) != 0;
}

s32 menuOpen(s32 menuID, bool wait)
{
    return menuOpenCustom(menuID, windowGetActiveID(), 0, MENU_OPEN_FLAGS_NONE, wait, 0);
}

s32 menuOpenCustom(s32 menuID, s32 parentID, s32 *cursor, u32 flags, bool wait, s32 argCount, ...)
{
    va_list args;
    va_start(args, argCount);
    s32 result = 0;
    tagWINDOW_WORK *window = windowOpen(cursor, menuID, parentID, flags, argCount, args);
    va_end(args);
    if (wait) {
        windowCheckCursor(menuID, wait);
        result = windowGetValue(menuID);
        MenuData *data = menuDataBiosGetPtr(menuID);
        if (data->mCursorID != MENU_DATA_CURSOR_NONE) {
            CURSOR cursorPos = window->mCursor;
            cursorBiosSetPos(data->mCursorID, cursorPos);
        }
        if (cursor != 0) {
            *cursor = menuGetCursor(menuID);
        }
    }
    if ((flags & MENU_OPEN_FLAG_AUTO_CLOSE) != 0) {
        menuCloseCustom(menuID, WINDOW_CLOSE_DEFAULT, wait);
    }
    return result;
}

void menuSetPosition(s32 menuID, s16 x, s16 y)
{
    tagWINDOW_WORK *window = windowSearchID(menuID);
    if (window != 0) {
        window->mScrollX = x;
        window->mScrollY = y;
    }
}

void menuDaemon(void)
{
    tagWINDOW_WORK *window;
    bool fadePending = true;
    GSgfxLayerSetActive(GSGFX_LAYER_MENU);
    tagWINDOW_WORK *activeWindow = windowSearchID(windowGetActiveID());
    _menuUpdateKeyInfo(&winSysWork, &winSysWork2);
    menuOffScreenDraw();
    _currentTime = _gettLastTime();
    _menuCount++;
    _currentAddTime += _currentTime;
    if (_currentAddTime > menuTimeCycle) {
        _currentAddTime -= menuTimeCycle;
    }

    for (window = winSysWork.mWindowList; window != 0; window = window->mNext) {
        MenuData *data = menuDataBiosGetPtr(window->mMenuID);
        switch (window->mState) {
        case WINDOW_STATE_INIT:
            window->mState = WINDOW_STATE_WAITING;
            window->mFlag = 0;
            break;
        case WINDOW_STATE_WAITING:
            if (!winSeqCheckMove(window->mMenuID)) {
                if (data->mButtonMode == MENU_DATA_MODE_NONE) {
                    window->mAccept = 1;
                }
                window->mState = WINDOW_STATE_ACTIVE;
                window->mFlag = 0;
            }
            break;
        case WINDOW_STATE_ACTIVE:
            if (window->mCloseRequested) {
                menuPlaySe(window->mMenuID, MENU_SOUND_CLOSE);
                window->mState = WINDOW_STATE_CLOSING;
                window->mFlag = 0;
            }
            break;
        case WINDOW_STATE_CLOSING:
            if (!winSeqCheckMove(window->mMenuID)) {
                window->mState = WINDOW_STATE_CLOSED;
                window->mFlag = 0;
            }
            break;
        case WINDOW_STATE_CLOSED:
            break;
        default:
            break;
        }

        if (!pauseIsPause() && activeWindow != 0 && window == activeWindow) {
            if (!window->mAccept) {
                switch (window->mState) {
                case WINDOW_STATE_ACTIVE: {
                    switch (data->mButtonMode) {
                    case MENU_DATA_MODE_NONE:
                        window->mAccept = 1;
                        break;
                    case MENU_DATA_MODE_NORMAL:
                        menuButtonNormal(window);
                        break;
                    case MENU_DATA_MODE_SCRIPT:
                        floorExecScriptIntegerByName("menu_button", 0, 0, 0, 0);
                        break;
                    case MENU_DATA_MODE_CALLBACK:
                        data->mButtonFunction(window);
                        break;
                    default:
                        break;
                    }
                    if ((window->mOpenFlags & MENU_STATUS_NO_CANCEL) && window->mCancel) {
                        window->mCancel = 0;
                        window->mAccept = 0;
                    }
                    if (window->mAccept) {
                        winSysWork.mLastError = MENU_ERROR_NONE;
                        winSysWork.mLastErrorMenuID = window->mMenuID;
                    } else if (windowGetKeyInfo()->mKeyOn & WINDOW_KEY_DISCONNECT) {
                        winSysWork.mLastError = MENU_ERROR_CONTROLLER_DISCONNECTED;
                        winSysWork.mLastErrorMenuID = window->mMenuID;
                        if (!(window->mOpenFlags & MENU_STATUS_NO_CANCEL_ON_DISCONNECT)) {
                            window->mAccept = 1;
                            window->mCancel = 1;
                        }
                    }
                    break;
                }
                case WINDOW_STATE_CLOSING:
                    break;
                default:
                    break;
                }
                if (window->mCancel) {
                    menuPlaySe(window->mMenuID, MENU_SOUND_CANCEL);
                } else if (window->mAccept) {
                    menuPlaySe(window->mMenuID, MENU_SOUND_ACCEPT);
                }
            }
            if (!window->mAccept) {
                switch (window->mState) {
                case WINDOW_STATE_ACTIVE:
                    window->mPreviousCursor = window->mCursor;
                    if (window->mSelectableItemCount > 0) {
                        switch (window->mCursorMode) {
                        case MENU_DATA_MODE_NORMAL:
                        case MENU_DATA_MODE_WRAP:
                            menuCursorNormal(window, true);
                            break;
                        case MENU_DATA_MODE_SCRIPT:
                            floorExecScriptIntegerByName("menu_cursor", 0, 0, 0, 0);
                            break;
                        case MENU_DATA_MODE_CALLBACK:
                            data->mCursorFunction(window);
                            break;
                        default:
                            break;
                        }
                        if (menuCursorCmp(window->mPreviousCursor, window->mCursor)) {
                            windowCreateCursorSprite(window);
                            menuPlaySe(window->mMenuID, MENU_SOUND_CURSOR);
                        }
                    }
                    break;
                }
            }
        }

        if (window->mStateFlags & WINDOW_RUN_UPDATE) {
            if (!pauseIsPause()) {
                winSeqMoveMenu(window);
            }
            if (data->mControlFunction != 0) {
                data->mControlFunction(window);
            }
        }
    }

    for (window = winSysWork.mWindowList; window != 0; window = window->mNext) {
        if (window->mState == WINDOW_STATE_CLOSED) {
            windowCloseMain(window);
        }
    }

    GSgfxLayerID floorLayer = floorGetMenuLayerID();
    for (window = winSysWork.mWindowList; window != 0; window = window->mNext) {
        if (fadePending && window->mOpenPriority >= windowFadePriority) {
            fadePending = false;
            fadeDaemon();
        }
        if (window->mStateFlags & WINDOW_STATE_FLAG_DISP) {
            GSgfxLayerID layerID = window->mLayerID;
            spriteSetOffset(layerID, window->mScrollX, window->mScrollY);
            spriteClearScissor(layerID);
            spriteSetEnv(layerID);
            spriteSetOffset(floorLayer, window->mScrollX, window->mScrollY);
            spriteClearScissor(floorLayer);
            spriteSetEnv(floorLayer);
            tagSPRITE_WORK *sprite;
            for (sprite = window->mSpriteWork; sprite != 0; sprite = sprite->mNext) {
                winSpriteDraw(window, sprite);
            }
            s32 index = 0;
            for (sprite = window->mCursorSpriteWork; sprite != 0; sprite = sprite->mNext) {
                menuItemBiosGetPtr(window->mMenuID, sprite->mItemID);
                winSpriteDraw(window, sprite);
                if (index != 0 && window->mState == WINDOW_STATE_CLOSING) {
                    winSetSequence(&sprite->mSeq, WINDOW_SEQUENCE_NONE);
                }
                index++;
            }
            MenuData *data = menuDataBiosGetPtr(window->mMenuID);
            if (data->mDrawFunction != 0) {
                data->mDrawFunction(window);
            }
        }
    }

    spriteSetOffset(GSGFX_LAYER_MENU, 0, 0);
    spriteClearScissor(GSGFX_LAYER_MENU);
    spriteClearEnv(GSGFX_LAYER_MENU);
    spriteSetOffset(floorLayer, 0, 0);
    spriteClearScissor(floorLayer);
    spriteClearEnv(floorLayer);
    if (fadePending) {
        fadeDaemon();
    }
    GSgfxLayerSetActive(GSGFX_LAYER_DEFAULT);
}

f32 menuGetTotalTime(void)
{
    return _currentAddTime;
}

f32 menuGetLastTime(void)
{
    return _currentTime;
}

static f32 _gettLastTime(void)
{
    return timeGetLastFrameSec();
}

void menuButtonNormal(tagWINDOW_WORK *window)
{
    if (window == 0) {
        return;
    }
    u16 keyTrg = windowGetKeyInfo()->mKeyTrg;
    if (keyTrg & WINDOW_KEY_ACCEPT) {
        window->mAccept = 1;
    }
    if (keyTrg & WINDOW_KEY_CANCEL) {
        window->mAccept = 1;
        window->mCancel = 1;
    }
}

static inline tagMENU_ITEM_DATA *nextCursorItem(const tagWINDOW_WORK *window, const tagMENU_ITEM_DATA *item)
{
    return menuItemBiosGetPtr(window->mMenuID, item->mNextID);
}

void menuCursorNormal(tagWINDOW_WORK *window, bool useSubStick)
{
    s32 index;
    s32 toleranceX;
    s32 toleranceY;
    s32 bestDistance;
    u16 wrapCursor = 0;
    if (window == 0) {
        return;
    }
    if (window->mCursorMode == MENU_DATA_MODE_WRAP) {
        wrapCursor = 1;
    }
    MenuData *data = menuDataBiosGetPtr(window->mMenuID);
    tagMENU_ITEM_DATA *currentItem = windowGetCursorToItem(window);
    if (currentItem == 0) {
        window->mCursor.y = 0;
        return;
    }

    toleranceX = cursorToleranceStepX;
    toleranceY = cursorToleranceStepY;
    u16 keyRepeat = windowGetKeyInfo()->mKeyRepeat;
    u16 keyOn = windowGetKeyInfo()->mKeyOn;
    u16 subStickRepeat;
    if (useSubStick) {
        if ((keyOn & WINDOW_KEY_DIRECTION) != 0) {
            subStickRepeat = 0;
        } else {
            subStickRepeat = windowGetKeyInfo2()->mKeyRepeat;
        }
    } else {
        subStickRepeat = 0;
    }
    keyRepeat |= subStickRepeat;

    do {
        index = 0;
        tagMENU_ITEM_DATA *item = menuItemBiosGetPtr(window->mMenuID, data->mFirstItemID);
        if (keyRepeat & WINDOW_KEY_UP) {
            bestDistance = cursorRangeY;
            while (true) {
                if (item->mSelectFlag) {
                    s32 distance = currentItem->mY - item->mY;
                    if (distance > 0) {
                        s32 crossAxisOffset = currentItem->mX - item->mX;
                        if (crossAxisOffset < 0) {
                            crossAxisOffset = -crossAxisOffset;
                        }
                        if (crossAxisOffset < toleranceX && bestDistance > distance) {
                            window->mCursor.y = (s8)index;
                            bestDistance = distance;
                        }
                    }
                    index++;
                }
                if (item->mChainEndFlag) {
                    break;
                }
                item = nextCursorItem(window, item);
            }
        } else if (keyRepeat & WINDOW_KEY_DOWN) {
            bestDistance = cursorRangeY;
            while (true) {
                if (item->mSelectFlag) {
                    s32 distance = item->mY - currentItem->mY;
                    if (distance > 0) {
                        s32 crossAxisOffset = currentItem->mX - item->mX;
                        if (crossAxisOffset < 0) {
                            crossAxisOffset = -crossAxisOffset;
                        }
                        if (crossAxisOffset < toleranceX && bestDistance > distance) {
                            window->mCursor.y = (s8)index;
                            bestDistance = distance;
                        }
                    }
                    index++;
                }
                if (item->mChainEndFlag) {
                    break;
                }
                item = nextCursorItem(window, item);
            }
        } else if (keyRepeat & WINDOW_KEY_LEFT) {
            bestDistance = cursorRangeX;
            while (true) {
                if (item->mSelectFlag) {
                    s32 distance = currentItem->mX - item->mX;
                    if (distance > 0) {
                        s32 crossAxisOffset = currentItem->mY - item->mY;
                        if (crossAxisOffset < 0) {
                            crossAxisOffset = -crossAxisOffset;
                        }
                        if (crossAxisOffset < toleranceY && bestDistance > distance) {
                            window->mCursor.y = (s8)index;
                            bestDistance = distance;
                        }
                    }
                    index++;
                }
                if (item->mChainEndFlag) {
                    break;
                }
                item = nextCursorItem(window, item);
            }
        } else if (keyRepeat & WINDOW_KEY_RIGHT) {
            bestDistance = cursorRangeX;
            while (true) {
                if (item->mSelectFlag) {
                    s32 distance = item->mX - currentItem->mX;
                    if (distance > 0) {
                        s32 crossAxisOffset = currentItem->mY - item->mY;
                        if (crossAxisOffset < 0) {
                            crossAxisOffset = -crossAxisOffset;
                        }
                        if (crossAxisOffset < toleranceY && bestDistance > distance) {
                            window->mCursor.y = (s8)index;
                            bestDistance = distance;
                        }
                    }
                    index++;
                }
                if (item->mChainEndFlag) {
                    break;
                }
                item = nextCursorItem(window, item);
            }
        }
        if (window->mPreviousCursor.y != window->mCursor.y) {
            break;
        }
        toleranceX += cursorToleranceStepX;
        toleranceY += cursorToleranceStepY;
        if (toleranceX >= cursorRangeX) {
            toleranceX = cursorRangeX;
        }
        if (toleranceY >= cursorRangeY) {
            toleranceY = cursorRangeY;
        }
    } while (toleranceX != cursorRangeX || toleranceY != cursorRangeY);

    if (wrapCursor == 0) {
        return;
    }
    toleranceX = cursorToleranceStepX;
    toleranceY = cursorToleranceStepY;
    do {
        if (window->mPreviousCursor.y != window->mCursor.y) {
            return;
        }
        tagMENU_ITEM_DATA *item = menuItemBiosGetPtr(window->mMenuID, data->mFirstItemID);
        index = 0;
        if (keyRepeat & WINDOW_KEY_UP) {
            bestDistance = 0;
            while (true) {
                if (item->mSelectFlag) {
                    s32 distance = item->mY - currentItem->mY;
                    if (distance > 0) {
                        s32 crossAxisOffset = currentItem->mX - item->mX;
                        if (crossAxisOffset < 0) {
                            crossAxisOffset = -crossAxisOffset;
                        }
                        if (crossAxisOffset < toleranceX && bestDistance < distance) {
                            window->mCursor.y = (s8)index;
                            bestDistance = distance;
                        }
                    }
                    index++;
                }
                if (item->mChainEndFlag) {
                    break;
                }
                item = nextCursorItem(window, item);
            }
        } else if (keyRepeat & WINDOW_KEY_DOWN) {
            bestDistance = 0;
            while (true) {
                if (item->mSelectFlag) {
                    s32 distance = currentItem->mY - item->mY;
                    if (distance > 0) {
                        s32 crossAxisOffset = currentItem->mX - item->mX;
                        if (crossAxisOffset < 0) {
                            crossAxisOffset = -crossAxisOffset;
                        }
                        if (crossAxisOffset < toleranceX && bestDistance < distance) {
                            window->mCursor.y = (s8)index;
                            bestDistance = distance;
                        }
                    }
                    index++;
                }
                if (item->mChainEndFlag) {
                    break;
                }
                item = nextCursorItem(window, item);
            }
        } else if (keyRepeat & WINDOW_KEY_LEFT) {
            bestDistance = 0;
            while (true) {
                if (item->mSelectFlag) {
                    s32 distance = item->mX - currentItem->mX;
                    if (distance > 0) {
                        s32 crossAxisOffset = currentItem->mY - item->mY;
                        if (crossAxisOffset < 0) {
                            crossAxisOffset = -crossAxisOffset;
                        }
                        if (crossAxisOffset < toleranceY && bestDistance < distance) {
                            window->mCursor.y = (s8)index;
                            bestDistance = distance;
                        }
                    }
                    index++;
                }
                if (item->mChainEndFlag) {
                    break;
                }
                item = nextCursorItem(window, item);
            }
        } else if (keyRepeat & WINDOW_KEY_RIGHT) {
            bestDistance = 0;
            while (true) {
                if (item->mSelectFlag) {
                    s32 distance = currentItem->mX - item->mX;
                    if (distance > 0) {
                        s32 crossAxisOffset = currentItem->mY - item->mY;
                        if (crossAxisOffset < 0) {
                            crossAxisOffset = -crossAxisOffset;
                        }
                        if (crossAxisOffset < toleranceY && bestDistance < distance) {
                            window->mCursor.y = (s8)index;
                            bestDistance = distance;
                        }
                    }
                    index++;
                }
                if (item->mChainEndFlag) {
                    break;
                }
                item = nextCursorItem(window, item);
            }
        }
        toleranceX += cursorToleranceStepX;
        toleranceY += cursorToleranceStepY;
        if (toleranceX >= cursorRangeX) {
            toleranceX = cursorRangeX;
        }
        if (toleranceY >= cursorRangeY) {
            toleranceY = cursorRangeY;
        }
    } while (toleranceX != cursorRangeX || toleranceY != cursorRangeY);
}

void menuPlaySe(s32 menuID, u8 soundEvent)
{
    if (!menuGetDisp(menuID)) {
        return;
    }
    MenuSeData *seData = menuSeBiosGetPtr(menuDataBiosGetPtr(menuID)->mSoundEffectTable);
    if (seData == 0) {
        return;
    }
    u16 soundID = menuSeBiosGetSndId(seData, soundEvent);
    if (soundID != SOUND_NONE) {
        GSsndPlayNow(soundID);
    }
}

static u8 _menuGetAgbKeyInfo(s32 portIndex, u16 *keys)
{
    long channel = portIndex + 1;
    u16 windowKeys = 0;
    if (!gbaCommandIsConnected(channel)) {
        return 0;
    }
    u16 pressed = gbaCommandKeyPressed(channel);
    if (pressed & AGB_BUTTON_UP) {
        windowKeys |= WINDOW_KEY_UP;
    }
    if (pressed & AGB_BUTTON_DOWN) {
        windowKeys |= WINDOW_KEY_DOWN;
    }
    if (pressed & AGB_BUTTON_LEFT) {
        windowKeys |= WINDOW_KEY_LEFT;
    }
    if (pressed & AGB_BUTTON_RIGHT) {
        windowKeys |= WINDOW_KEY_RIGHT;
    }
    if (pressed & AGB_BUTTON_A) {
        windowKeys |= WINDOW_KEY_ACCEPT;
    }
    if (pressed & AGB_BUTTON_B) {
        windowKeys |= WINDOW_KEY_CANCEL;
    }
    if (pressed & AGB_BUTTON_SELECT) {
        windowKeys |= WINDOW_KEY_Z;
    }
    if (pressed & AGB_BUTTON_L) {
        windowKeys |= WINDOW_KEY_TRIGGER_L;
    }
    if (pressed & AGB_BUTTON_R) {
        windowKeys |= WINDOW_KEY_TRIGGER_R;
    }
    if (pressed & AGB_BUTTON_START) {
        windowKeys |= WINDOW_KEY_START;
    }
    *keys = windowKeys;
    return 1;
}

static const f32 stickRadiansPerDegree = M_PI / 180.0f;
static const f32 stickDownAngle = 55.0f * stickRadiansPerDegree;
static const f32 stickUpAngle = 125.0f * stickRadiansPerDegree;
static const f32 stickSideMinAngle = 35.0f * stickRadiansPerDegree;
static const f32 stickSideMaxAngle = 145.0f * stickRadiansPerDegree;
static const s32 controlStickDeadZone = 32;
static const s32 cStickDeadZone = 22;
static const s32 unsmoothedStickInput = 0;

static inline f32 stickAngleMagnitude(f32 angle)
{
    return angle > 0.0f ? angle : -angle;
}

static inline void readStickDirections(s8 x, s8 y, s32 deadZone, u16 &keys)
{
    if ((x < 0 ? -x : x) > deadZone || (y < 0 ? -y : y) > deadZone) {
        f32 angle = atan2(x, y);
        if (stickAngleMagnitude(angle) < stickDownAngle) {
            keys |= WINDOW_KEY_DOWN;
        } else if (stickAngleMagnitude(angle) > stickUpAngle) {
            keys |= WINDOW_KEY_UP;
        }
        if (stickSideMinAngle < stickAngleMagnitude(angle) && stickAngleMagnitude(angle) < stickSideMaxAngle) {
            if (angle < 0.0f) {
                keys |= WINDOW_KEY_LEFT;
            } else {
                keys |= WINDOW_KEY_RIGHT;
            }
        }
    }
}

static u8 _menuGetGcKeyInfo(s32 portIndex, u16 *keyInfo, u16 *cStickKeyInfo)
{
    u16 keys = 0;
    u16 cStickKeys = 0;
    GSinputDevice device;
    getPadDevice(portIndex, device);
    if (!GSinputIsConnected(device)) {
        return 0;
    }
    s8 leftY = GSinputGetLeftStickYData(device, unsmoothedStickInput);
    s8 leftX = GSinputGetLeftStickXData(device, unsmoothedStickInput);
    s8 rightY = GSinputGetRightStickYData(device, unsmoothedStickInput);
    s8 rightX = GSinputGetRightStickXData(device, unsmoothedStickInput);
    readStickDirections(leftX, leftY, controlStickDeadZone, keys);
    readStickDirections(rightX, rightY, cStickDeadZone, cStickKeys);
    u32 buttons = GSinputButtonsPressed(device);
    if (buttons & PAD_BUTTON_UP) {
        keys |= WINDOW_KEY_UP;
    }
    if (buttons & PAD_BUTTON_DOWN) {
        keys |= WINDOW_KEY_DOWN;
    }
    if (buttons & PAD_BUTTON_LEFT) {
        keys |= WINDOW_KEY_LEFT;
    }
    if (buttons & PAD_BUTTON_RIGHT) {
        keys |= WINDOW_KEY_RIGHT;
    }
    if (buttons & PAD_BUTTON_A) {
        keys |= WINDOW_KEY_ACCEPT;
    }
    if (buttons & PAD_BUTTON_B) {
        keys |= WINDOW_KEY_CANCEL;
    }
    if (buttons & PAD_BUTTON_X) {
        keys |= WINDOW_KEY_X;
    }
    if (buttons & PAD_BUTTON_Y) {
        keys |= WINDOW_KEY_Y;
    }
    if (buttons & PAD_TRIGGER_Z) {
        keys |= WINDOW_KEY_Z;
    }
    if (buttons & PAD_TRIGGER_L) {
        keys |= WINDOW_KEY_TRIGGER_L;
    }
    if (buttons & PAD_TRIGGER_R) {
        keys |= WINDOW_KEY_TRIGGER_R;
    }
    if (buttons & PAD_BUTTON_START) {
        keys |= WINDOW_KEY_START;
    }
    *keyInfo = keys;
    *cStickKeyInfo = cStickKeys;
    return 1;
}

enum MenuConnection {
    MENU_CONNECTION_NONE,
    MENU_CONNECTION_GC,
    MENU_CONNECTION_AGB,
    MENU_CONNECTION_AGB_DISCONNECTED
};

static const s8 firstRepeatDelay = 15;
static const s8 nextRepeatDelay = 5;

static void _menuUpdateKeyInfo(WINDOW_SYS_WORK *, WINDOW_SYS_WORK *)
{
    s32 button;
    u16 cStickButtonMask;
    tagWINDOW_KEY *primaryKeys;
    tagWINDOW_KEY *cStickKeys;
    s32 port;
    for (port = 0; port < PAD_MAX_CONTROLLERS; port++) {
        primaryKeys = &winSysWork.mPortKeys[port];
        cStickKeys = &winSysWork2.mPortKeys[port];
        connect_bak[port] = connect[port];
        u16 primaryButtons = 0;
        u16 cStickButtons = 0;
        u8 state;
        if (_menuGetGcKeyInfo(port, &primaryButtons, &cStickButtons) == 0) {
            if (_menuGetAgbKeyInfo(port, &primaryButtons) == 0) {
                state = MENU_CONNECTION_NONE;
                primaryButtons = 0;
            } else {
                state = MENU_CONNECTION_AGB;
            }
        } else {
            state = MENU_CONNECTION_GC;
        }
        switch (state) {
        case MENU_CONNECTION_NONE:
            switch (connect_bak[port]) {
            case MENU_CONNECTION_NONE:
            case MENU_CONNECTION_GC:
            default:
                connect[port] = MENU_CONNECTION_NONE;
                break;
            case MENU_CONNECTION_AGB:
            case MENU_CONNECTION_AGB_DISCONNECTED:
                connect[port] = MENU_CONNECTION_AGB_DISCONNECTED;
                primaryButtons = WINDOW_KEY_DISCONNECT;
                break;
            }
            break;
        case MENU_CONNECTION_GC:
            connect[port] = MENU_CONNECTION_GC;
            break;
        case MENU_CONNECTION_AGB:
            switch (connect_bak[port]) {
            case MENU_CONNECTION_NONE:
            case MENU_CONNECTION_AGB:
            case MENU_CONNECTION_AGB_DISCONNECTED:
            default:
                connect[port] = MENU_CONNECTION_AGB;
                break;
            case MENU_CONNECTION_GC:
                connect[port] = MENU_CONNECTION_AGB;
                break;
            }
            break;
        default:
            connect[port] = state;
            break;
        }

        {
            primaryKeys->mKeyOnPrev = primaryKeys->mKeyOn;
            u16 pressedButtons = (primaryKeys->mKeyOnPrev ^ WINDOW_KEY_ALL_BITS) & primaryButtons;
            u16 repeatButtons = 0;
            u16 activeRepeatButtons = 0;
            u16 primaryButtonMask;
            for (button = 0; button < WINDOW_KEY_COUNT; button++) {
                primaryButtonMask = 1 << button;
                if (pressedButtons & primaryButtonMask) {
                    primaryKeys->mKeyRepeatTimer[button] = firstRepeatDelay;
                    repeatButtons |= primaryButtonMask;
                } else if (primaryButtons & primaryButtonMask) {
                    primaryKeys->mKeyRepeatTimer[button] -= timeGetLastFrameTime();
                    if (primaryKeys->mKeyRepeatTimer[button] <= 0) {
                        primaryKeys->mKeyRepeatTimer[button] = nextRepeatDelay;
                        repeatButtons |= primaryButtonMask;
                        activeRepeatButtons |= primaryButtonMask;
                    } else {
                        activeRepeatButtons |= primaryButtonMask & primaryKeys->mKeyRepeatActive;
                    }
                }
            }
            if ((pressedButtons & WINDOW_KEY_DIRECTION) != 0) {
                primaryKeys->mKeyRepeatTimer[WINDOW_DIRECTION_UP] = firstRepeatDelay;
                primaryKeys->mKeyRepeatTimer[WINDOW_DIRECTION_DOWN] = firstRepeatDelay;
                primaryKeys->mKeyRepeatTimer[WINDOW_DIRECTION_LEFT] = firstRepeatDelay;
                primaryKeys->mKeyRepeatTimer[WINDOW_DIRECTION_RIGHT] = firstRepeatDelay;
            }
            primaryKeys->mKeyOn = primaryButtons;
            primaryKeys->mKeyTrg = pressedButtons;
            primaryKeys->mKeyRepeat = repeatButtons;
            primaryKeys->mKeyRepeatActive = activeRepeatButtons;
        }
        {
            cStickKeys->mKeyOnPrev = cStickKeys->mKeyOn;
            u16 pressedButtons = (cStickKeys->mKeyOnPrev ^ WINDOW_KEY_ALL_BITS) & cStickButtons;
            u16 repeatButtons = 0;
            u16 activeRepeatButtons = 0;
            for (button = 0; button < WINDOW_KEY_COUNT; button++) {
                cStickButtonMask = 1 << button;
                if (pressedButtons & cStickButtonMask) {
                    cStickKeys->mKeyRepeatTimer[button] = firstRepeatDelay;
                    repeatButtons |= cStickButtonMask;
                } else if (cStickButtons & cStickButtonMask) {
                    cStickKeys->mKeyRepeatTimer[button] -= timeGetLastFrameTime();
                    if (cStickKeys->mKeyRepeatTimer[button] <= 0) {
                        cStickKeys->mKeyRepeatTimer[button] = nextRepeatDelay;
                        repeatButtons |= cStickButtonMask;
                        activeRepeatButtons |= cStickButtonMask;
                    } else {
                        activeRepeatButtons |= cStickButtonMask & cStickKeys->mKeyRepeatActive;
                    }
                }
            }
            if ((pressedButtons & WINDOW_KEY_DIRECTION) != 0) {
                cStickKeys->mKeyRepeatTimer[WINDOW_DIRECTION_UP] = firstRepeatDelay;
                cStickKeys->mKeyRepeatTimer[WINDOW_DIRECTION_DOWN] = firstRepeatDelay;
                cStickKeys->mKeyRepeatTimer[WINDOW_DIRECTION_LEFT] = firstRepeatDelay;
                cStickKeys->mKeyRepeatTimer[WINDOW_DIRECTION_RIGHT] = firstRepeatDelay;
            }
            cStickKeys->mKeyOn = cStickButtons;
            cStickKeys->mKeyTrg = pressedButtons;
            cStickKeys->mKeyRepeat = repeatButtons;
            cStickKeys->mKeyRepeatActive = activeRepeatButtons;
        }
    }

    tagWINDOW_WORK *window = windowSearchID(windowGetActiveID());
    u8 portMask;
    if (window == 0) {
        portMask = WINDOW_PORT_1;
    } else {
        portMask = window->mEnablePortMask;
    }
    winSysWork.mKey = *windowGetPortKeyInfo(portMask);
    winSysWork2.mKey = *windowGetPortKeyInfo2(portMask);
}

tagWINDOW_KEY menuGetKeyInfo(GSinputDevice device)
{
    u8 mask;
    switch (device) {
    case GS_INPUT_PORT_1:
        mask = WINDOW_PORT_1;
        break;
    case GS_INPUT_PORT_2:
        mask = WINDOW_PORT_2;
        break;
    case GS_INPUT_PORT_3:
        mask = WINDOW_PORT_3;
        break;
    case GS_INPUT_PORT_4:
        mask = WINDOW_PORT_4;
        break;
    default:
        mask = WINDOW_PORT_NONE;
        break;
    }

    tagWINDOW_KEY keys;
    if (mask != WINDOW_PORT_NONE) {
        keys = *windowGetPortKeyInfo(mask);
    } else {
        memset(&keys, 0, sizeof(keys));
    }
    return keys;
}

s32 menuSetStatus(s32 menuID, u8 status)
{
    tagWINDOW_WORK *window = windowSearchID(menuID);
    if (window == 0) {
        return 0;
    }
    window->mOpenFlags = status;
    return 1;
}

u8 menuCursorCmp(CURSOR previous, CURSOR current)
{
    if (previous.x == current.x && previous.y == current.y) {
        return 0;
    }
    return 1;
}

u8 menuGetEnablePort(void)
{
    return winSysWork.mEnablePortMask;
}

u8 menuSetEnablePort(u8 enablePort)
{
    u8 prev = winSysWork.mEnablePortMask;
    winSysWork.mEnablePortMask = enablePort;
    return prev;
}

void menuInit(u16 windowCapacity)
{
    windowInit(windowCapacity);
    cursorBiosInit();
    menuOffScreenInit();
    menuFaceInit(menuFaceCapacity);
    menuSetEnablePort(WINDOW_PORT_1);
    for (s32 port = 0; port < PAD_MAX_CONTROLLERS; port++) {
        connect[port] = MENU_CONNECTION_NONE;
        connect_bak[port] = MENU_CONNECTION_NONE;
    }
    GSgfxVFInit(&menuHyperModeVf);
    GSgfxVFCreate(&menuHyperModeVf);
    GSgfxVFSetElement(&menuHyperModeVf, GX_VA_POS, GX_POS_XY, GX_S16, 0);
    GSgfxVFSetElement(&menuHyperModeVf, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GSgfxVFSetElement(&menuHyperModeVf, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GSgfxVFSetElement(&menuHyperModeVf, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
    GSgfxVFSetElement(&menuHyperModeVf, GX_VA_TEX2, GX_TEX_ST, GX_F32, 0);
    GSresRegisterResource(GStextureLoad(uv_cmn_win_00), menuTextureGroup, FSYS_RESOURCE_ID_UV_CMN_WIN_00, 0);
    GSresRegisterResource(GStextureLoad(uv_cmn_csr_00), menuTextureGroup, FSYS_RESOURCE_ID_UV_CMN_CSR_00, 0);
    GSresRegisterResource(GStextureLoad(uv_common_icon_00), menuTextureGroup, FSYS_RESOURCE_ID_UV_COMMON_ICON_00, 0);
    GSresRegisterResource(GStextureLoad(tex_warning), menuTextureGroup, FSYS_RESOURCE_ID_TEX_WARNING, 0);
    GSresRegisterResource(GStextureLoad(tex_warning_pstar), menuTextureGroup, FSYS_RESOURCE_ID_TEX_WARNING_PSTAR, 0);
    FlashSystemInitAll();
}
