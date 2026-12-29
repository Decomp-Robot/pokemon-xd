#include <menuPocketCologne.h>
#include <menuSeqBios.h>
#include <types.h>
#include <item.h>
#include <itemBios.h>
#include <itemData.h>
#include <heroItem.h>
#include <GSmsg.h>
#include <window.h>
#include <winSprite.h>
#include <menuItemBios.h>
#include <msgctrl.h>
#include <menuSub.h>
#include <menu.h>
#include <menuIds.h>
#include <menuItemMessages.h>

enum PocketCologneRow {
    POCKET_COLOGNE_ROW_JOY,
    POCKET_COLOGNE_ROW_EXCITE,
    POCKET_COLOGNE_ROW_VIVID,
    POCKET_COLOGNE_ROW_CANCEL,
    POCKET_COLOGNE_ROW_COUNT
};

enum PocketCologneItemId {
    POCKET_COLOGNE_ITEM_TITLE = 295,
    POCKET_COLOGNE_ITEM_LINE_CURSOR,
    POCKET_COLOGNE_ITEM_CANCEL_CURSOR,
    POCKET_COLOGNE_ITEM_VIVID_CURSOR,
    POCKET_COLOGNE_ITEM_EXCITE_CURSOR,
    POCKET_COLOGNE_ITEM_JOY_CURSOR,
    POCKET_COLOGNE_ITEM_CANCEL_TEXT,
    POCKET_COLOGNE_ITEM_VIVID_TEXT,
    POCKET_COLOGNE_ITEM_EXCITE_TEXT,
    POCKET_COLOGNE_ITEM_JOY_TEXT,
};

enum PocketCologneMessageId {
    POCKET_COLOGNE_MSG_FORMAT_NUMBER = 17007,
    POCKET_COLOGNE_MSG_CANCEL = 17045,
};

f32 ActMenuCursorBlinkTime;

struct PocketCologneItem {
    u16 mItemID;
    u16 mReserved;
};

struct POCKET_COLOGNE_ARG {
    u32 mMenuParam;
    PocketCologneItem mItems[POCKET_COLOGNE_ROW_COUNT];
    s32 mItemCount;
};

s32 getLineHeight(tagWINDOW_WORK *window);

s32 getItemNum(u16 itemID) {
    u16 slotCount;
    ItemSlot *slot;
    s32 i;
    s32 count = 0;

    slot = heroItemGetItemKindToItemAryPtr(NULL, itemDataBiosGetKind(itemDataBiosGetPtr(itemID)),
                                         &slotCount, NULL, NULL, NULL);
    if (slot == NULL) {
        return 0;
    }

    for (i = 0; i < slotCount; i++, slot++) {
        if (itemCheckValid(slot) && itemID == (u32)itemGetStatus(slot, ITEM_NONE, ITEM_STATUS_ITEM_DATA_ID, 0)) {
            count += itemBiosGetNum(slot);
        }
    }

    return count;
}

s32 getStockMax(u16 itemID) {
    u16 stockMax;

    heroItemGetItemKindToItemAryPtr(NULL, itemDataBiosGetKind(itemDataBiosGetPtr(itemID)),
                                   NULL, &stockMax, NULL, NULL);
    return stockMax;
}

u32 getItemName(u32 itemID) {
    return itemDataBiosGetName(itemDataBiosGetPtr(itemID));
}

extern "C" s32 menuPocketColognDrawLineCursor(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite) {
    tagMENU_ITEM_DATA *item = menuItemBiosGetPtr(window->mMenuID, sprite->mItemID);
    s32 offsetY = getLineHeight(window) * window->mCursor.y;

    sprite->mY = item->mY + offsetY;
    return 0;
}

s32 getLineHeight(tagWINDOW_WORK *window) {
    tagMENU_ITEM_DATA *exciteCursor = menuItemBiosGetPtr(window->mMenuID, POCKET_COLOGNE_ITEM_EXCITE_CURSOR);
    tagMENU_ITEM_DATA *joyCursor = menuItemBiosGetPtr(window->mMenuID, POCKET_COLOGNE_ITEM_JOY_CURSOR);
    s32 height = exciteCursor->mY - joyCursor->mY;

    return height < 0 ? -height : height;
}

static inline PocketCologneItem &getRowItem(POCKET_COLOGNE_ARG *arg, s32 row) {
    return arg->mItems[row];
}

static inline s16 getMessageWidth(s32 message) {
    return GSmsgGetMessageSize(message) >> 16;
}

template <typename Item, int Count>
static inline void findItemRow(const Item (&items)[Count], s16 itemID, s32 &row) {
    for (row = 0; row < Count; row++) {
        if (itemID == items[row]) {
            break;
        }
    }
}

extern "C" s32 menuPocketColognDrawItemText(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite) {
    const PocketCologneItemId rowItems[POCKET_COLOGNE_ROW_COUNT] = {
        POCKET_COLOGNE_ITEM_JOY_TEXT,
        POCKET_COLOGNE_ITEM_EXCITE_TEXT,
        POCKET_COLOGNE_ITEM_VIVID_TEXT,
        POCKET_COLOGNE_ITEM_CANCEL_TEXT,
    };
    POCKET_COLOGNE_ARG *arg = (POCKET_COLOGNE_ARG *)window->mArgs[0];
    s32 row;
    u32 message;

    if (sprite->mItemID == POCKET_COLOGNE_ITEM_TITLE) {
        message = getItemName(ITEM_COLOGNE_CASE);
        s32 width = menuItemBiosGetPtr(window->mMenuID, POCKET_COLOGNE_ITEM_TITLE)->mWidth;
        s16 titleWidth = GSmsgGetMessageSize(message) >> 16;
        GSmsgPrint2(winSpriteGetLayerID(window, sprite), (width - titleWidth) / 2,
                    0, WINDOW_COLOR_WHITE, message);
        return 0;
    }

    findItemRow(rowItems, sprite->mItemID, row);
    if (row < 0 || row >= arg->mItemCount) {
        return 0;
    }

    if (getRowItem(arg, row).mItemID == ITEM_NONE) {
        message = POCKET_COLOGNE_MSG_CANCEL;
    } else {
        message = getItemName(getRowItem(arg, row).mItemID);
    }
    GSmsgPrint2(winSpriteGetLayerID(window, sprite), 0, 0, WINDOW_COLOR_WHITE, message);
    if (getRowItem(arg, row).mItemID != ITEM_NONE) {
        s32 width = menuItemBiosGetPtr(window->mMenuID, POCKET_COLOGNE_ITEM_JOY_TEXT)->mWidth;
        s32 stockMax = getStockMax(getRowItem(arg, row).mItemID);
        msgctrlSetValue(MSGCTRL_VALUE_NUMBER, stockMax);
        s16 columnWidth = getMessageWidth(POCKET_COLOGNE_MSG_FORMAT_NUMBER);
        columnWidth += getMessageWidth(MSG_ITEM_QUANTITY_MARKER);
        GSmsgPrint2(winSpriteGetLayerID(window, sprite), width - columnWidth,
                    0, WINDOW_COLOR_WHITE, MSG_ITEM_QUANTITY_MARKER);
        s32 itemCount = getItemNum(getRowItem(arg, row).mItemID);
        msgctrlSetValue(MSGCTRL_VALUE_NUMBER, itemCount);
        s16 countWidth = getMessageWidth(POCKET_COLOGNE_MSG_FORMAT_NUMBER);
        GSmsgPrint2(winSpriteGetLayerID(window, sprite), width - countWidth, 0,
                    WINDOW_COLOR_WHITE, POCKET_COLOGNE_MSG_FORMAT_NUMBER);
    }
    return 0;
}

extern "C" {

s32 menuPocketColognDrawCursor(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite) {
    const PocketCologneItemId cursorItems[POCKET_COLOGNE_ROW_COUNT] = {
        POCKET_COLOGNE_ITEM_JOY_CURSOR,
        POCKET_COLOGNE_ITEM_EXCITE_CURSOR,
        POCKET_COLOGNE_ITEM_VIVID_CURSOR,
        POCKET_COLOGNE_ITEM_CANCEL_CURSOR,
    };
    s32 cursor = window->mCursor.y;

    if (sprite->mItemID == cursorItems[cursor]) {
        f32 cursorOffset[2] = { 0.0f, 0.0f };
        s32 followingColor = WINDOW_COLOR_WHITE;
        if (window->mMenuID == windowGetActiveID()) {
            menuSubCursorAnimeValGet(cursorOffset, &followingColor);
        }
        windowDrawSpriteCursor(0, 0, WINDOW_COLOR_WHITE, window, TOOL_SPRITE_LIST_CURSOR, 0,
                               winSpriteGetLayerID(window, sprite), cursorOffset, followingColor);
    }
    winSpriteSetDisp(sprite, false);
    return 0;
}

s32 menuPocketColognCursor(tagWINDOW_WORK *window) {
    const POCKET_COLOGNE_ARG *arg = (const POCKET_COLOGNE_ARG *)window->mArgs[0];
    s16 oldCursor;
    u16 keys = windowGetKeyRepeat();
    s32 count = arg->mItemCount;

    oldCursor = window->mCursor.y;
    if (keys & WINDOW_KEY_DOWN) {
        s32 next = oldCursor + 1;
        if (next >= count) {
            next = count - 1;
        }
        window->mCursor.y = (s8)next;
    }
    if (keys & WINDOW_KEY_UP) {
        s32 next = window->mCursor.y - 1;
        if (next < 0) {
            next = 0;
        }
        window->mCursor.y = (s8)next;
    }
    if (oldCursor != window->mCursor.y) {
        menuSubCursorAnimeStart();
    }
    return 0;
}

}

extern "C" s32 menuPocketColognCtrl(tagWINDOW_WORK *window) {
    const f32 blinkCycleFrames = 30.0f;

    switch (window->mState) {
    case WINDOW_STATE_INIT:
        if (window->mFlag == 0) {
            winSeqSetMenu(MENU_ID_POCKET_COLOGNE, MENU_SEQ_POCKET_WINDOW_OPEN);
            ActMenuCursorBlinkTime = 0.0f;
            window->mFlag = 1;
            menuSubCursorAnimeInit();
        }
        break;
    case WINDOW_STATE_ACTIVE:
        ActMenuCursorBlinkTime += 1.0f / blinkCycleFrames;
        if (ActMenuCursorBlinkTime > 1.0f) {
            ActMenuCursorBlinkTime = 0.0f;
        }
        menuSubCursorAnimeMain();
        break;
    case WINDOW_STATE_CLOSING:
        if (window->mFlag == 0) {
            winSeqSetMenu(MENU_ID_POCKET_COLOGNE, MENU_SEQ_POCKET_WINDOW_CLOSE);
            window->mFlag = 1;
        }
        break;
    }
    return 0;
}

void makePocketCologneArg(POCKET_COLOGNE_ARG *arg, u32 menuParam) {
    arg->mMenuParam = menuParam;
    arg->mItems[POCKET_COLOGNE_ROW_JOY].mItemID = ITEM_JOY_SCENT;
    arg->mItems[POCKET_COLOGNE_ROW_EXCITE].mItemID = ITEM_EXCITE_SCENT;
    arg->mItems[POCKET_COLOGNE_ROW_VIVID].mItemID = ITEM_VIVID_SCENT;
    arg->mItems[POCKET_COLOGNE_ROW_CANCEL].mItemID = ITEM_NONE;
    arg->mItemCount = POCKET_COLOGNE_ROW_COUNT;
}

extern "C" u16 menuPocketCologne(u32 menuParam) {
    static int first = 1;

    if (first) {
        first = 0;
    }

    POCKET_COLOGNE_ARG arg;
    makePocketCologneArg(&arg, menuParam);

    s32 selectedRow = menuOpenCustom(MENU_ID_POCKET_COLOGNE, windowGetActiveID(),
                                     NULL, MENU_OPEN_FLAGS_NONE, true, 1, &arg);
    menuClose(MENU_ID_POCKET_COLOGNE);
    menuCloseSync(MENU_ID_POCKET_COLOGNE, true);

    if (selectedRow >= 0 && selectedRow < arg.mItemCount) {
        u16 itemID = arg.mItems[selectedRow].mItemID;
        if (getItemNum(itemID) != 0) {
            return itemID;
        }
        return ITEM_NONE;
    }
    return ITEM_NONE;
}
