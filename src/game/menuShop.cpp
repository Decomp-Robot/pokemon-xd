#include <relglobal.h>
#include <types.h>
#include <GSgfxVideo.h>
#include <GSmem.h>
#include <GSmsg.h>
#include <GSsnd.h>
#include <GSthread.h>
#include <deckDataVirtualBios.h>
#include <floor.h>
#include <floorManager.h>
#include <hero.h>
#include <heroItem.h>
#include <item.h>
#include <itemDataBios.h>
#include <mailMain.h>
#include <memcard.h>
#include <menu.h>
#include <menuIds.h>
#include <menuItemBios.h>
#include <menuOffScreen.h>
#include <menuPocket2.h>
#include <menuPocketTool.h>
#include <menuSeqBios.h>
#include <menuShop.h>
#include <menuSub.h>
#include <messageIds.h>
#include <msgctrl.h>
#include <pcbox.h>
#include <savedata.h>
#include <soundIds.h>
#include <sprite.h>
#include <stdarg.h>
#include <string.h>
#include <window.h>
#include <winMsg.h>
#include <winSeq.h>
#include <winSprite.h>

// Shop menu. The coupon exchange hands items out of a work area the shop entry
// keeps in its stack frame while the exchange window is open. Leaving the
// window writes the PC box back to the memory card, and because the player can
// only be told afterwards whether that write worked, the PC-box save region and
// the coupon balance are kept for the length of the exchange so a failed write
// can be rolled back.

// Work area of the coupon exchange.
class VPC_BOX {
public:
    // Item pages of the exchange work area.
    ItemSlot mItems[2][PCBOX::ItemSlotCount];
    u32 mReserved[2];
    // Set once the exchange gave an item to the PC box.
    u8 mExchanged;
};

// Size of the PC-box save region the exchange keeps for a rollback.
const int PCBOX_SAVE_SIZE = 48208;

struct SHOP_MENU_ARG {
    s32 mConfirmedIndex;
    u16 mConfirmedItemID;
    u16 *mGoodsList;
    int mItemCount;
    f32 *mScrollOffset;
    s32 *mScrollFlag;
    f32 *mRollArrowPhase;
    u8 mMode;
    u8 mListFlags;
    VPC_BOX mVpcBox;
};

// Message codes of the coupon exchange prompts.
enum MENU_COUPON_MSG_CODE {
    MENU_COUPON_MSG_WELCOME = 0,
    MENU_COUPON_MSG_CONTINUE = 1,
    MENU_COUPON_MSG_FINISH = 2,
    MENU_COUPON_MSG_NOT_ENOUGH_COUPONS = 4,
    MENU_COUPON_MSG_EXCHANGE_CONFIRM = 5,
    MENU_COUPON_MSG_EXCHANGE = 6,
    MENU_COUPON_MSG_THANK_YOU = 7,
    MENU_COUPON_MSG_CANNOT_AFFORD_ITEM = 8,
    MENU_COUPON_MSG_NO_ROOM = 9,
    MENU_COUPON_MSG_LIST = 10,
    MENU_COUPON_MSG_EXPLANATION = 11,
    MENU_COUPON_MSG_QUANTITY = 12,
    // Leaving a window that changed nothing.
    MENU_COUPON_MSG_LEAVE = 13,
    // Leaving a window that still has items to write to the card.
    MENU_COUPON_MSG_LEAVE_AND_SAVE = 15
};

enum SHOP_MODE {
    SHOP_MODE_SHOP = 0,
    SHOP_MODE_VENDING = 1,
    SHOP_MODE_PCBOX = 2,
    SHOP_MODE_UNK_3 = 3,
    SHOP_MODE_COUPON = 4,
    SHOP_MODE_UNK_5 = 5,
    SHOP_MODE_UNK_6 = 6,
    SHOP_MODE_COUNT
};

const int SHOP_MAX_COUPON_POINT = 9999999;
// Placeholder value used when sizing the money message before a row price is known.
const int SHOP_DISPLAY_MONEY_PLACEHOLDER = 99999;

// Height of one row of the list window and the number of rows it shows at once.
const int SHOP_LIST_ROW_HEIGHT = 30;
const int SHOP_LIST_ROWS = 10;
const f32 SHOP_LIST_SCROLL_STEP = 7.0f;
const u8 SHOP_LIST_BROWSE_ONLY = 0x01;

enum ShopListItemID {
    SHOP_LIST_DEFAULT_ROW_ITEM_ID = 100,
    SHOP_LIST_CLIP_ITEM_ID = 102,
    SHOP_POINT_EMBLEM_ITEM_ID = 111
};

const u16 SHOP_BALL_CURSOR_SPRITE_ID = 194;
u16 *getGoodsList(int shopID, int *count);
u32 _msgIdWazaMachineChange(u16 itemID, u32 msgID);

// Shop the list window and the shop procedures work on.
struct ShopWorkData {
    // Shop ID being browsed; a Battle Disk shop resolves its own ID on entry.
    int mShopID;
    // Set while the shop pushed a floor that has to be popped again.
    s32 mFloorPushed;
};

ShopWorkData ShopWork;
static f32 CurPos;
static s32 IsScroll;
static f32 RollUpTime;
static u32 ExplanationMsgID;

// Buy count entered in the shop's number window.
int NumValue;
// PC-box save region as it was when the exchange started.
void *PPcboxBackup;
// Coupon balance as it was when the exchange started.
u32 CouponBackup;

// Writes the current save data to the memory card and reports the task's success.
int memCardSave(VPC_BOX *box)
{
    if (memcardTaskCall(MEMCARD_TASK_WRITE, WINMSG_WINDOW_MENU, 0) == MEMCARD_RESULT_WRITTEN) {
        return 1;
    }
    return 0;
}

// Records that the exchange gave an item to the PC box, so that leaving the
// window has to save.
void memCardDecCouponAddItem(int point, u16 itemID, int num, VPC_BOX *box)
{
    if (box != NULL) {
        box->mExchanged = 1;
    }
}

// Starts an exchange on a fresh work area: both item pages start empty, and the
// PC-box save region and the coupon balance are kept for a rollback. Returns
// nonzero once the rollback state is in place.
int memCardConnect(VPC_BOX *box)
{
    itemInitAry(box->mItems[0], PCBOX::ItemSlotCount);
    itemInitAry(box->mItems[1], PCBOX::ItemSlotCount);
    box->mReserved[0] = 0;
    box->mReserved[1] = 0;
    box->mExchanged = 0;
    void *status = savedataGetStatus(NULL, SAVE_DATA_PCBOX);
    memcpy(PPcboxBackup, status, PCBOX_SAVE_SIZE);
    CouponBackup = heroGetStatus(NULL, HERO_STATUS_POKECOUPON, 0);
    return 1;
}

// Whether the exchange of this work area left items for the PC box.
bool checkExchangeVpc(VPC_BOX *box)
{
    return box->mExchanged != 0;
}

// Ends an exchange: confirms it with the player, saves the PC box when the
// exchange changed it, and rolls the save region and the coupon balance back
// when that save fails. Returns 0 when the player cancels the confirmation.
int writeBackPcBox(int shopID, u8 mode, VPC_BOX *box)
{
    u8 soundEffect;
    u32 msgID;
    int answer;

    if (!checkExchangeVpc(box)) {
        msgID = menuShopGetCouponMsgID(&soundEffect, shopID, MENU_COUPON_MSG_LEAVE, -1);
        winMsgOpenWithSE(WINMSG_WINDOW_MENU, msgID, true, false, soundEffect);
        answer = menuSubOpenYesNo(0, -1, -1, 0);
        winMsgClose(true);
        if (answer == 1 || answer == -1) {
            return 0;
        }
        return 1;
    }

    msgID = menuShopGetCouponMsgID(&soundEffect, shopID, MENU_COUPON_MSG_LEAVE_AND_SAVE, -1);
    winMsgOpenWithSE(WINMSG_WINDOW_MENU, msgID, true, false, soundEffect);
    answer = menuSubOpenYesNo(0, -1, -1, 0);
    winMsgClose(true);
    if (answer == 1 || answer == -1) {
        return 0;
    }
    if (!memCardSave(box)) {
        memcpy(savedataGetStatus(NULL, SAVE_DATA_PCBOX), PPcboxBackup, PCBOX_SAVE_SIZE);
        heroSetStatus(NULL, HERO_STATUS_POKECOUPON, CouponBackup);
    }
    return 1;
}

// Wait in render frames, yielding to the other threads between updates.
void waitTime(float seconds)
{
    int frameCount = (u32)(seconds * GSgfxVideoGetVsyncRate());
    int elapsedFrames = 0;

    while (elapsedFrames < frameCount) {
        GSthreadSwitch();
        elapsedFrames += GSgfxVideoGetLastRenderTime();
    }
}

void decCouponAddItem(int point, u16 itemID, int num, u8 mode, VPC_BOX *box)
{
    switch (mode) {
    case SHOP_MODE_PCBOX:
        heroDecPokecoupon(NULL, point);
        pcboxAddItem(NULL, itemID, num);
        memCardDecCouponAddItem(point, itemID, num, box);
        break;
    default:
        heroDecPokecoupon(NULL, point);
        addItem(itemID, num);
        break;
    }
}

int checkAddItem(u16 itemID, u8 mode)
{
    switch (mode) {
    case SHOP_MODE_PCBOX:
        return pcboxGetItemCapacity(NULL, itemID);
    default:
        return heroItemCheckAddItemDataId(NULL, itemID);
    }
}

int getMinPoint(int shopID)
{
    int count;
    u16 *goods;
    int minPoint = SHOP_MAX_COUPON_POINT;
    goods = getGoodsList(shopID, &count);
    while (*goods != 0) {
        int point = getItemCouponPoint(*goods);
        if (point < minPoint) {
            minPoint = point;
        }
        goods++;
    }
    return minPoint;
}

u16 *getGoodsList(int shopID, int *count)
{
    u16 *goods = &shopGoods[shopData[shopID].mGoodsIndex];
    int num = 0;
    u16 *item = goods;
    while (*item != 0) {
        item++;
        num++;
    }
    *count = num;
    return goods;
}

u32 getCouponMsgID(u8 *soundEffect, int shopID, MENU_COUPON_MSG_CODE messageCode,
                   int firstValue, va_list args)
{
    int messageSet;
    u32 *message;
    int value;
    enum MSGCTRL_VALUE selector;
    int isSelector;
    u16 itemID;

    messageSet = shopData[shopID].mMessageSet;
    *soundEffect = shopExchanger[messageSet].mSoundEffect;
    message = shopExchanger[messageSet].mMessages;
    message += messageCode;
    value = firstValue;
    itemID = 0;
    isSelector = 1;
    for (; value >= 0; value = va_arg(args, int)) {
        if (isSelector) {
            selector = static_cast<MSGCTRL_VALUE>(value);
            isSelector = 0;
        } else {
            isSelector = 1;
            msgctrlSetValue(selector, value);
            if (selector == MSGCTRL_VALUE_ITEM_ID) {
                itemID = value;
            }
        }
    }
    return _msgIdWazaMachineChange(itemID, *message);
}

u32 getMsgID(u8 *soundEffect, int shopID, MENU_SHOP_MSG_CODE messageCode,
             int firstValue, va_list args)
{
    int messageSet;
    u32 *message;
    int value;
    enum MSGCTRL_VALUE selector;
    int isSelector;
    u16 itemID;

    messageSet = shopData[shopID].mMessageSet;
    *soundEffect = shopSalesman[messageSet].mSoundEffect;
    message = shopSalesman[messageSet].mMessages;
    message += messageCode;
    value = firstValue;
    itemID = 0;
    isSelector = 1;
    for (; value >= 0; value = va_arg(args, int)) {
        if (isSelector) {
            selector = static_cast<MSGCTRL_VALUE>(value);
            isSelector = 0;
        } else {
            isSelector = 1;
            msgctrlSetValue(selector, value);
            if (selector == MSGCTRL_VALUE_ITEM_ID) {
                itemID = value;
            }
        }
    }
    return _msgIdWazaMachineChange(itemID, *message);
}

u32 _msgIdWazaMachineChange(u16 itemID, u32 msgID)
{
    if (itemID != 0) {
        ItemData *item = itemDataBiosGetPtr(itemID);
        if (item != NULL && itemDataBiosGetKind(item) == ITEM_KIND_WAZA_MACHINE) {
            int machineNo = itemDataBiosGetWazaMachineNo(item);
            msgctrlSetValue(MSGCTRL_VALUE_WAZA_ID,
                itemDataBiosGetWazaIDByWazaMachineNo(machineNo));
            switch (msgID) {
            case MSG_SHOP_BUY_CONFIRM:
                msgID = MSG_SHOP_TM_BUY_CONFIRM;
                break;
            case MSG_SHOP_SELL_QUANTITY:
                msgID = MSG_SHOP_TM_SELL_QUANTITY;
                break;
            case MSG_SHOP_COUPON_EXCHANGE_CONFIRM:
                msgID = MSG_SHOP_TM_COUPON_EXCHANGE_CONFIRM;
                break;
            }
        }
    }
    return msgID;
}

u32 menuShopGetCouponMsgID(u8 *soundEffect, int shopID, s32 messageCode, s32 valueCode, ...)
{
    va_list args;
    va_start(args, valueCode);
    u32 msgID = getCouponMsgID(soundEffect, shopID, (MENU_COUPON_MSG_CODE)messageCode, valueCode, args);
    va_end(args);
    return msgID;
}

u32 menuShopGetMsgID(u8 *soundEffect, int shopID, s32 messageCode, s32 valueCode, ...)
{
    va_list args;
    va_start(args, valueCode);
    u32 msgID = getMsgID(soundEffect, shopID, (MENU_SHOP_MSG_CODE)messageCode, valueCode, args);
    va_end(args);
    return msgID;
}

void openCouponMsgWin(int shopID, MENU_COUPON_MSG_CODE messageCode, int valueCode, ...)
{
    switch (messageCode) {
    case MENU_COUPON_MSG_NOT_ENOUGH_COUPONS:
    case MENU_COUPON_MSG_CANNOT_AFFORD_ITEM:
    case MENU_COUPON_MSG_NO_ROOM:
        menuPtPlaySe(MENU_SE_ERROR);
        break;
    }
    u8 soundEffect;
    va_list args;
    va_start(args, valueCode);
    u32 msgID = getCouponMsgID(&soundEffect, shopID, messageCode, valueCode, args);
    va_end(args);
    winMsgOpenWithSE(WINMSG_WINDOW_MENU, msgID, true, false, soundEffect);
    winMsgClose(true);
}

void openMsgWin(int shopID, MENU_SHOP_MSG_CODE messageCode, int valueCode, ...)
{
    switch (messageCode) {
    case MENU_SHOP_MSG_NOT_ENOUGH_MONEY:
    case MENU_SHOP_MSG_NO_ROOM:
    case MENU_SHOP_MSG_NEED_COLOGNE_CASE:
    case MENU_SHOP_MSG_CANNOT_SELL:
        menuPtPlaySe(MENU_SE_ERROR);
        break;
    }
    u8 soundEffect;
    va_list args;
    va_start(args, valueCode);
    u32 msgID = getMsgID(&soundEffect, shopID, messageCode, valueCode, args);
    va_end(args);
    winMsgOpenWithSE(WINMSG_WINDOW_MENU, msgID, true, false, soundEffect);
    winMsgClose(true);
}

// Menu items of the two digit quantity window and the matching cursor sprites.
enum ShopNumItemID {
    SHOP_NUM_ITEM_DIGIT_TENS = 148,
    SHOP_NUM_ITEM_DIGIT_ONES = 422,
    SHOP_NUM_ITEM_CURSOR_TENS = 146,
    SHOP_NUM_ITEM_CURSOR_ONES = 147
};
const int SHOP_NUM_DIGIT_COUNT = 2;

enum ShopNumSequenceID {
    SHOP_NUM_SEQUENCE_OPEN = 112,
    SHOP_NUM_SEQUENCE_CLOSE = 116
};

const int SHOP_NUM_UNUSED_CURSOR_SOUND = 1101;

// Argument block the quantity window receives from inputBuyNum.
struct ShopNumWinArg {
    int mMax;             // highest quantity the player may enter.
    int mUnitPrice;       // price of one item.
    int *mValue;          // quantity being edited, shared with inputBuyNum.
    int mUseCouponPrice;
};

// Menu item IDs of each quantity digit and of the cursor that selects it.
struct ShopNumWinItem {
    ShopNumItemID mDigitItemID;
    ShopNumItemID mCursorItemID;
};

extern const ShopNumWinItem NumWinItem[SHOP_NUM_DIGIT_COUNT] = {
    { SHOP_NUM_ITEM_DIGIT_TENS, SHOP_NUM_ITEM_CURSOR_TENS },
    { SHOP_NUM_ITEM_DIGIT_ONES, SHOP_NUM_ITEM_CURSOR_ONES }
};

extern "C" int menuPocketInputNumber(tagWINDOW_WORK *window, int value, int max,
                                     u16 repeatKeys, int digits, int sound,
                                     int unusedCursorSound);

// Prints the total price, right-aligned in the price sprite. Money and coupon
// exchanges use different message templates.
extern "C" s32 menuShopNumDrawPriceText(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    ShopNumWinArg *arg = (ShopNumWinArg *)window->mArg;
    msgctrlSetValue(MSGCTRL_VALUE_MENU_MONEY, arg->mUnitPrice * *arg->mValue);
    MessageId messageID = arg->mUseCouponPrice ? MSG_SHOP_COUPON_PRICE : MSG_SHOP_QUANTITY_PRICE;
    int width = GSmsgGetMessageSize(messageID) >> 16;
    GSmsgPrint2(window->mLayerID, sprite->mWidth - width, 0, -1, messageID);
    return 0;
}

// Prints the digit of the current quantity that this sprite represents.
extern "C" s32 menuShopNumDrawBuyNum(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    ShopNumWinArg *arg = (ShopNumWinArg *)window->mArg;
    const ShopNumWinItem *item = NumWinItem;
    s32 index;
    for (index = 0; index < SHOP_NUM_DIGIT_COUNT; index++, item++) {
        if (sprite->mItemID == item->mDigitItemID) {
            break;
        }
    }
    if (index >= SHOP_NUM_DIGIT_COUNT) {
        return 0;
    }

    int i;
    int divisor = 1;
    for (i = 0; SHOP_NUM_DIGIT_COUNT - index - 1 > i; i++) {
        divisor *= 10;
    }
    int digit = *arg->mValue / divisor;
    digit %= 10;
    msgctrlSetValue(MSGCTRL_VALUE_NUMBER, digit);
    GSmsgPrintRight(window->mLayerID, 0, 0, sprite->mWidth, sprite->mHeight,
                    -1, MSG_SHOP_QUANTITY_DIGIT);
    return 0;
}

// Shows the cursor on the sprite of the digit being edited.
extern "C" s32 menuShopNumDrawCursor(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    s32 cursor = window->mCursor.y;
    if (cursor < 0 || cursor >= SHOP_NUM_DIGIT_COUNT) {
        return 0;
    }
    int itemID = NumWinItem[cursor].mCursorItemID;
    if (itemID == sprite->mItemID) {
        sprite->mRgba.mAlpha = 255;
    } else {
        sprite->mRgba.mAlpha = 0;
    }
    return 0;
}

// Changes the active digit with the shared pocket number editor.
extern "C" s32 menuShopNumCursor(tagWINDOW_WORK *window)
{
    ShopNumWinArg *arg = (ShopNumWinArg *)window->mArg;
    u16 keys = windowGetKeyRepeat();
    *arg->mValue = menuPocketInputNumber(window, *arg->mValue, arg->mMax, keys,
                                         SHOP_NUM_DIGIT_COUNT, SOUND_SE_MENU_CURSOR,
                                         SHOP_NUM_UNUSED_CURSOR_SOUND);
    return 0;
}

// Starts and stops the quantity window's animations.
extern "C" s32 menuShopNumCtrl(tagWINDOW_WORK *window)
{
    switch (window->mState) {
    case WINDOW_SEQUENCE_OPEN:
        if (window->mFlag == 0) {
            winSeqSetMenu(MENU_ID_SHOP_NUM, SHOP_NUM_SEQUENCE_OPEN);
            window->mFlag = 1;
        }
        break;
    case WINDOW_SEQUENCE_CLOSE:
        if (window->mFlag == 0) {
            winSeqSetMenu(MENU_ID_SHOP_NUM, SHOP_NUM_SEQUENCE_CLOSE);
            window->mFlag = 1;
        }
        break;
    }
    return 0;
}

// Opens the quantity window, then returns the chosen quantity, zero when the
// caller supplied no usable range, or -1 when the player cancelled or left
// with an empty quantity.
int inputBuyNum(int initialValue, int max, int unitPrice, int useCouponPrice)
{
    if (max < 0) {
        return 0;
    }
    ShopNumWinArg arg;
    arg.mMax = max;
    arg.mUnitPrice = unitPrice;
    NumValue = initialValue;
    arg.mValue = &NumValue;
    arg.mUseCouponPrice = useCouponPrice;
    s32 startDigit = 1;
    s32 selected = menuOpenCustom(MENU_ID_SHOP_NUM, windowGetActiveID(), &startDigit,
                                  0, true, 1, &arg);
    menuClose(MENU_ID_SHOP_NUM);
    menuCloseSync(MENU_ID_SHOP_NUM, true);
    if (selected == -1 || NumValue == 0) {
        return -1;
    }
    return NumValue;
}

void addItem(u16 itemID, int num)
{
    heroItemAddItemDataId(NULL, itemID, num, -1);
}

int getCouponPoint(u8 mode)
{
    switch (mode) {
    case SHOP_MODE_PCBOX:
        return heroGetStatus(NULL, HERO_STATUS_POKECOUPON, 0);
    default:
        return heroGetStatus(NULL, HERO_STATUS_POKECOUPON, 0);
    }
}

int getMoney()
{
    return heroGetStatus(NULL, HERO_STATUS_POKEDORU, 0);
}

int getItemCouponPoint(u16 itemID)
{
    return itemDataBiosGetCoupon(itemDataBiosGetPtr(itemID));
}

int getItemPrice(u16 itemID)
{
    return itemDataBiosGetPrice(itemDataBiosGetPtr(itemID));
}

int getNbHaveItem(u16 itemID)
{
    u16 slotCount;
    ItemSlot *slot;
    int i;
    int quantity = 0;

    if (itemID == ITEM_NONE) {
        return 0;
    }
    slot = heroItemGetItemKindToItemAryPtr(
        NULL, itemDataBiosGetKind(itemDataBiosGetPtr(itemID)), &slotCount, NULL, NULL, NULL);
    for (i = 0; i < slotCount; i++, slot++) {
        u16 slotItemID = itemGetStatus(slot, 0, ITEM_STATUS_ITEM_DATA_ID, 0);
        if (slotItemID == itemID) {
            quantity += itemGetStatus(slot, 0, ITEM_STATUS_NUM, 0);
        }
    }
    return quantity;
}

u32 shopmode[SHOP_MODE_COUNT] = {
    /* SHOP_MODE_SHOP    */ MSG_SHOP_TITLE_SHOP,
    /* SHOP_MODE_VENDING */ MSG_SHOP_TITLE_VENDING,
    /* SHOP_MODE_PCBOX   */ MSG_SHOP_TITLE_COUPON,
    /* SHOP_MODE_UNK_3   */ MSG_SHOP_TITLE_COUPON,
    /* SHOP_MODE_COUPON  */ MSG_SHOP_TITLE_COUPON,
    /* SHOP_MODE_UNK_5   */ MSG_SHOP_TITLE_UNK_5,
    /* SHOP_MODE_UNK_6   */ MSG_SHOP_TITLE_UNK_6
};

enum BattleDiskShopLevel {
    BATTLE_DISK_SHOP_LEVEL_NONE = -1,
    BATTLE_DISK_SHOP_LEVEL_1,
    BATTLE_DISK_SHOP_LEVEL_2,
    BATTLE_DISK_SHOP_LEVEL_3,
    BATTLE_DISK_SHOP_LEVEL_COUNT
};

const int BATTLE_DISK_SLOTS_PER_LEVEL = 3;

u32 _shopDataBattleDiskTbl[BATTLE_DISK_SHOP_LEVEL_COUNT] = {
    /* BATTLE_DISK_SHOP_LEVEL_1 */ MENU_SHOP_ID_D4_TOWER,
    /* BATTLE_DISK_SHOP_LEVEL_2 */ MENU_SHOP_ID_BATTLE_DISK_LEVEL_2,
    /* BATTLE_DISK_SHOP_LEVEL_3 */ MENU_SHOP_ID_BATTLE_DISK_LEVEL_3
};

enum ShopDealChoice {
    SHOP_DEAL_BUY,
    SHOP_DEAL_SELL,
    SHOP_DEAL_CANCEL
};

static u32 msgIDTbl[] = {
    /* SHOP_DEAL_BUY    */ MSG_SHOP_DEAL_BUY,
    /* SHOP_DEAL_SELL   */ MSG_SHOP_DEAL_SELL,
    /* SHOP_DEAL_CANCEL */ MSG_SHOP_DEAL_CANCEL
};

const int SHOP_SELECTOR_X = 70;
const int SHOP_SELECTOR_Y = 60;

void setDefMenuItem();
s32 _getIsBattleDiskSellOut(int index);
BattleDiskShopLevel _getBattleDiskShopLevel();
s32 _getBattleDiskShopID();
s32 _getIsBattleDiskShopAllSelWithAllSellOutYet();
void _setBattleDiskSellOut(int index);
s32 _isBattleDiskShop();

static void setExplanationMsgID(u32 messageID)
{
    ExplanationMsgID = messageID;
}

u32 getItemExplanationMsg(u16 itemID)
{
    return itemDataBiosGetDoc(itemDataBiosGetPtr(itemID));
}

static u32 getItemNameMsg(u16 itemID)
{
    return itemDataBiosGetName(itemDataBiosGetPtr(itemID));
}

int getNbItem(SHOP_MENU_ARG *arg)
{
    return arg->mItemCount;
}

u16 getItem(SHOP_MENU_ARG *arg, int index)
{
    if (index < 0 || index >= getNbItem(arg)) {
        return ITEM_NONE;
    }
    return arg->mGoodsList[index];
}

extern "C" s32 menuShopDrawTitleText(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    u32 messageID = shopmode[shopData[ShopWork.mShopID].mShopType];
    s16 width = (s16)(GSmsgGetMessageSize(messageID) >> 16);
    GSmsgPrint2(window->mLayerID, (sprite->mWidth - width) / 2, 0, -1, messageID);
    return 0;
}

extern "C" s32 menuShopDrawPointEmblem(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    SHOP_MENU_ARG *arg = (SHOP_MENU_ARG *)window->mArg;
    bool disp = sprite->mItemID == SHOP_POINT_EMBLEM_ITEM_ID &&
                (arg->mListFlags & SHOP_LIST_BROWSE_ONLY) == 0 &&
                (arg->mMode == SHOP_MODE_PCBOX || arg->mMode == SHOP_MODE_UNK_3 ||
                 arg->mMode == SHOP_MODE_COUPON);
    winSpriteSetDisp(sprite, disp);
    return 0;
}

extern "C" s32 menuShopDrawMoneyText(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    SHOP_MENU_ARG *arg = (SHOP_MENU_ARG *)window->mArg;
    if ((arg->mListFlags & SHOP_LIST_BROWSE_ONLY) != 0) {
        sprite->mRgba.mAlpha = 0;
        return 0;
    }
    if (arg->mMode == SHOP_MODE_SHOP || arg->mMode == SHOP_MODE_VENDING ||
        arg->mMode == SHOP_MODE_UNK_5 || arg->mMode == SHOP_MODE_UNK_6) {
        u32 value = getMoney();
        msgctrlSetValue(MSGCTRL_VALUE_MENU_MONEY, value);
    } else {
        u32 value = getCouponPoint(arg->mMode);
        msgctrlSetValue(MSGCTRL_VALUE_MENU_MONEY, value);
    }
    s16 width = (s16)(GSmsgGetMessageSize(MSG_MONEY_AMOUNT) >> 16);
    GSmsgPrint2(window->mLayerID, sprite->mWidth - width, 0, -1, MSG_MONEY_AMOUNT);
    return 0;
}

extern "C" s32 menuShopDrawMoneyWaku(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    SHOP_MENU_ARG *arg = (SHOP_MENU_ARG *)window->mArg;
    winSpriteSetDisp(sprite, (arg->mListFlags & SHOP_LIST_BROWSE_ONLY) == 0);
    return 0;
}

extern "C" s32 menuShopDrawHaveWakuBack(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    SHOP_MENU_ARG *arg = (SHOP_MENU_ARG *)window->mArg;
    winSpriteSetDisp(sprite, arg->mMode == SHOP_MODE_SHOP || arg->mMode == SHOP_MODE_VENDING ||
                                 arg->mMode == SHOP_MODE_COUPON || arg->mMode == SHOP_MODE_UNK_6);
    return 0;
}

extern "C" s32 menuShopDrawHaveWaku(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    SHOP_MENU_ARG *arg = (SHOP_MENU_ARG *)window->mArg;
    winSpriteSetDisp(sprite, arg->mMode == SHOP_MODE_SHOP || arg->mMode == SHOP_MODE_VENDING ||
                                 arg->mMode == SHOP_MODE_COUPON || arg->mMode == SHOP_MODE_UNK_6);
    return 0;
}

extern "C" s32 menuShopDrawHaveText2(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    SHOP_MENU_ARG *arg = (SHOP_MENU_ARG *)window->mArg;
    if (arg->mMode == SHOP_MODE_SHOP || arg->mMode == SHOP_MODE_VENDING ||
        arg->mMode == SHOP_MODE_COUPON || arg->mMode == SHOP_MODE_UNK_6) {
        u16 itemID = getItem(arg, window->mCursor.y + window->mCursor.x);
        if (itemID != ITEM_NONE) {
            s32 nbItem = getNbHaveItem(itemID);
            msgctrlSetValue(MSGCTRL_VALUE_NUMBER, nbItem);
            msgctrlSetValue(MSGCTRL_VALUE_ITEM_ID, itemID);
            GSmsgPrint2(window->mLayerID, 0, 0, -1, MSG_SHOP_HAVE_ITEM_COUNT);
        }
    }
    return 0;
}

extern "C" s32 menuShopDrawHaveText(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    SHOP_MENU_ARG *arg = (SHOP_MENU_ARG *)window->mArg;
    if (arg->mMode == SHOP_MODE_SHOP || arg->mMode == SHOP_MODE_VENDING ||
        arg->mMode == SHOP_MODE_COUPON || arg->mMode == SHOP_MODE_UNK_6) {
        u16 itemID = getItem(arg, window->mCursor.y + window->mCursor.x);
        if (itemID != ITEM_NONE) {
            msgctrlSetValue(MSGCTRL_VALUE_ITEM_ID, itemID);
            GSmsgPrint2(window->mLayerID, 0, 0, -1, MSG_SHOP_HAVE_ITEM);
        }
    }
    return 0;
}

extern "C" s32 menuShopDrawExpText(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    GSmsgPrint2(window->mLayerID, 0, 0, -1, ExplanationMsgID);
    return 0;
}

extern "C" s32 menuShopDrawRollDown(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    SHOP_MENU_ARG *arg = (SHOP_MENU_ARG *)window->mArg;
    s32 bottomCursor = window->mCursor.x + SHOP_LIST_ROWS;
    if (bottomCursor < getNbItem(arg) + 1 && arg->mConfirmedItemID == ITEM_NONE) {
        sprite->mRgba.mAlpha = (u8)((1.0f - RollUpTime) * MENU_ITEM_ALPHA_OPAQUE);
    } else {
        sprite->mRgba.mAlpha = 0;
    }
    return 0;
}

extern "C" s32 menuShopDrawRollUp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    SHOP_MENU_ARG *arg = (SHOP_MENU_ARG *)window->mArg;
    if (window->mCursor.x > 0 && arg->mConfirmedItemID == ITEM_NONE) {
        sprite->mRgba.mAlpha = (u8)((1.0f - RollUpTime) * MENU_ITEM_ALPHA_OPAQUE);
    } else {
        sprite->mRgba.mAlpha = 0;
    }
    return 0;
}

extern "C" s32 menuShopDrawListText(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    u16 itemID;
    s32 priceWidth;
    tagMENU_ITEM_DATA *scissorItem;
    s32 rowOffset;
    s32 priceX;
    SHOP_MENU_ARG *arg;
    s32 currentRow;
    s32 index;
    s32 rowY;
    int itemCount;
    s32 row;
    s32 maxRow;
    s32 scroll;
    s32 pricePrefixWidth;
    tagMENU_ITEM_DATA *item;
    row = 0;
    maxRow = SHOP_LIST_ROWS;
    scroll = 0;
    arg = (SHOP_MENU_ARG *)window->mArg;
    scissorItem = menuItemBiosGetPtr(window->mMenuID, SHOP_LIST_CLIP_ITEM_ID);
    item = menuItemBiosGetPtr(window->mMenuID, sprite->mItemID);
    spriteSetScissor(window->mLayerID, scissorItem->mX - item->mX, scissorItem->mY - item->mY,
                     scissorItem->mWidth, scissorItem->mHeight);

    itemCount = getNbItem(arg);
    index = window->mCursor.x;
    msgctrlSetValue(MSGCTRL_VALUE_MENU_MONEY, SHOP_DISPLAY_MONEY_PLACEHOLDER);
    priceWidth = GSmsgGetMessageSize(MSG_MONEY_AMOUNT) >> 16;
    pricePrefixWidth = GSmsgGetMessageSize(MSG_SHOP_PRICE_PREFIX) >> 16;
    u32 posX = sprite->mWidth - priceWidth - pricePrefixWidth;

    if (*arg->mScrollOffset != 0.0f && *arg->mScrollFlag != 0) {
        if (*arg->mScrollOffset < 0.0f) {
            index--;
            row = -1;
        } else {
            maxRow = SHOP_LIST_ROWS + 1;
        }
        scroll = (s32)*arg->mScrollOffset;
    }
    rowOffset = row * SHOP_LIST_ROW_HEIGHT;
    currentRow = row;
    priceX = posX;

    while (currentRow < maxRow && index < itemCount) {
        if (index >= 0) {
            rowY = rowOffset - scroll;
            itemID = getItem(arg, index);
            u32 nameMessage = getItemNameMsg(itemID);
            if (nameMessage != 0) {
                GSmsgPrint2(window->mLayerID, 0, rowY, -1, nameMessage);
            }
            if (arg->mMode == SHOP_MODE_SHOP || arg->mMode == SHOP_MODE_VENDING ||
                arg->mMode == SHOP_MODE_UNK_5 || arg->mMode == SHOP_MODE_UNK_6) {
                if ((u8)_getIsBattleDiskSellOut(currentRow) != 0) {
                    GSmsgPrint2(window->mLayerID, priceX, rowY, -1, MSG_SHOP_SOLD_OUT);
                } else {
                    GSmsgPrint2(window->mLayerID, priceX, rowY, -1, MSG_SHOP_PRICE_PREFIX);
                    s32 price = getItemPrice(itemID);
                    msgctrlSetValue(MSGCTRL_VALUE_MENU_MONEY, price);
                    s32 width = GSmsgGetMessageSize(MSG_MONEY_AMOUNT) >> 16;
                    GSmsgPrint2(window->mLayerID, sprite->mWidth - width, rowY, -1, MSG_MONEY_AMOUNT);
                }
            } else {
                msgctrlSetValue(MSGCTRL_VALUE_MENU_MONEY, getItemCouponPoint(itemID));
                s32 width = GSmsgGetMessageSize(MSG_SHOP_COUPON_PRICE) >> 16;
                GSmsgPrint2(window->mLayerID, sprite->mWidth - width, rowY, -1,
                            MSG_SHOP_COUPON_PRICE);
            }
        }
        rowOffset += SHOP_LIST_ROW_HEIGHT;
        currentRow++;
        index++;
    }
    if (currentRow < maxRow) {
        s32 y = currentRow * SHOP_LIST_ROW_HEIGHT - scroll;
        u32 messageID;
        if ((arg->mListFlags & SHOP_LIST_BROWSE_ONLY) != 0) {
            messageID = MSG_SHOP_LIST_EMPTY_BROWSE_ONLY;
        } else {
            messageID = MSG_SHOP_LIST_EMPTY;
        }
        if (arg->mMode == SHOP_MODE_VENDING) {
            messageID = MSG_SHOP_LIST_VENDING_EMPTY;
        }
        GSmsgPrint2(window->mLayerID, 0, y, -1, messageID);
    }
    spriteClearScissor(window->mLayerID);
    spriteSetEnv(window->mLayerID);
    return 0;
}

extern "C" s32 menuShopDrawBallCursor(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    SHOP_MENU_ARG *arg = (SHOP_MENU_ARG *)window->mArg;
    CURSOR cursor = window->mCursor;
    s32 y = cursor.y * SHOP_LIST_ROW_HEIGHT;
    if (*arg->mScrollFlag == 0) {
        y = (s32)(y + *arg->mScrollOffset);
    }
    f32 cursorOffset[2] = { 0.0f, 0.0f };
    s32 followingColor = -1;
    if (window->mMenuID == windowGetActiveID()) {
        menuSubCursorAnimeValGet(cursorOffset, &followingColor);
    }
    windowDrawSpriteCursor(0, y, (u32)-1, window, SHOP_BALL_CURSOR_SPRITE_ID, 0,
                           winSpriteGetLayerID(window, sprite), cursorOffset, followingColor);
    winSpriteSetDisp(sprite, false);
    return 0;
}

extern "C" s32 menuShopDrawLineCursor(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    SHOP_MENU_ARG *arg = (SHOP_MENU_ARG *)window->mArg;
    CURSOR cursor = window->mCursor;
    s32 y = cursor.y * SHOP_LIST_ROW_HEIGHT;
    if (*arg->mScrollFlag == 0) {
        y += (s32)*arg->mScrollOffset;
    }
    s32 itemY = menuItemBiosGetPtr(window->mMenuID, sprite->mItemID)->mY;
    sprite->mY = itemY + y;
    return 0;
}

extern "C" s32 menuShopCursor(tagWINDOW_WORK *window)
{
    SHOP_MENU_ARG *arg = (SHOP_MENU_ARG *)window->mArg;
    u16 repeatKeys = windowGetKeyRepeat();
    windowGetKeyTrg();
    if (*arg->mScrollOffset != 0.0f) {
        return 0;
    }
    if (winSeqCheckMove(window->mMenuID) != 0) {
        return 0;
    }
    CURSOR previousCursor = window->mCursor;
    int itemCount = getNbItem(arg) + 1;

    if (repeatKeys & WINDOW_KEY_DOWN) {
        window->mCursor.y++;
        if (window->mCursor.y + window->mCursor.x >= itemCount) {
            window->mCursor.y--;
        } else {
            if (window->mCursor.y >= SHOP_LIST_ROWS) {
                window->mCursor.x++;
                window->mCursor.y--;
                *arg->mScrollFlag = 1;
            } else {
                *arg->mScrollFlag = 0;
            }
            *arg->mScrollOffset = -SHOP_LIST_ROW_HEIGHT;
        }
    }
    if (repeatKeys & WINDOW_KEY_UP) {
        if (window->mCursor.y > 0 || window->mCursor.x > 0) {
            if (--window->mCursor.y < 0) {
                window->mCursor.y = 0;
                window->mCursor.x--;
                *arg->mScrollFlag = 1;
            } else {
                *arg->mScrollFlag = 0;
            }
            *arg->mScrollOffset = SHOP_LIST_ROW_HEIGHT;
        }
    }

    if (previousCursor.y != window->mCursor.y || previousCursor.x != window->mCursor.x) {
        menuSubCursorAnimeStart();
    }
    u16 itemID = getItem(arg, window->mCursor.x + window->mCursor.y);
    u32 messageID;
    if (itemID != ITEM_NONE) {
        messageID = getItemExplanationMsg(itemID);
    } else if (arg->mMode == SHOP_MODE_SHOP || arg->mMode == SHOP_MODE_VENDING ||
               arg->mMode == SHOP_MODE_UNK_5 || arg->mMode == SHOP_MODE_UNK_6) {
        messageID = MSG_SHOP_EXPLANATION_MONEY;
    } else if ((arg->mListFlags & SHOP_LIST_BROWSE_ONLY) != 0) {
        messageID = MSG_SHOP_EXPLANATION_BROWSE_ONLY;
    } else {
        messageID = MSG_SHOP_EXPLANATION_COUPON;
    }
    setExplanationMsgID(messageID);
    return 0;
}

extern "C" s32 menuShopButton(tagWINDOW_WORK *window)
{
    SHOP_MENU_ARG *arg = (SHOP_MENU_ARG *)window->mArg;
    u16 trgKeys = windowGetKeyTrg();
    s32 index = window->mCursor.x + window->mCursor.y;
    if (winSeqCheckMove(window->mMenuID) == 0) {
        if ((u8)_getIsBattleDiskSellOut(index) != 0) {
            if ((trgKeys & WINDOW_KEY_CANCEL) != 0) {
                menuButtonNormal(window);
            }
        } else {
            u16 itemID = ITEM_NONE;
            if ((trgKeys & WINDOW_KEY_ACCEPT) != 0) {
                itemID = getItem(arg, window->mCursor.x + window->mCursor.y);
                if ((arg->mListFlags & SHOP_LIST_BROWSE_ONLY) != 0 && itemID != ITEM_NONE) {
                    return 0;
                }
            }
            if (itemID != ITEM_NONE) {
                arg->mConfirmedIndex = window->mCursor.x + window->mCursor.y;
                arg->mConfirmedItemID = itemID;
            }
            menuButtonNormal(window);
        }
    }
    return 0;
}

extern "C" s32 menuShopCtrl(tagWINDOW_WORK *window)
{
    SHOP_MENU_ARG *arg = (SHOP_MENU_ARG *)window->mArg;
    switch (window->mState) {
    case WINDOW_STATE_INIT:
        if (window->mFlag == 0) {
            winSeqSetMenu(MENU_ID_SHOP_MAIN, MENU_SEQ_SHOP_OPEN);
            *arg->mScrollOffset = 0.0f;
            *arg->mScrollFlag = 0;
            *arg->mRollArrowPhase = 0.0f;
            window->mFlag = 1;
            menuSubCursorAnimeInit();
        }
        break;
    case WINDOW_STATE_ACTIVE:
        if (*arg->mScrollOffset > 0.0f) {
            f32 scroll = *arg->mScrollOffset - SHOP_LIST_SCROLL_STEP;
            *arg->mScrollOffset = scroll;
            if (scroll < 0.0f) {
                *arg->mScrollOffset = 0.0f;
            }
        }
        if (*arg->mScrollOffset < 0.0f) {
            f32 scroll = *arg->mScrollOffset;
            scroll += SHOP_LIST_SCROLL_STEP;
            *arg->mScrollOffset = scroll;
            if (scroll > 0.0f) {
                *arg->mScrollOffset = 0.0f;
            }
        }
        *arg->mRollArrowPhase += 1.0f / 15.0f;
        if (*arg->mRollArrowPhase > 1.0f) {
            *arg->mRollArrowPhase = 0.0f;
        }
        menuSubCursorAnimeMain();
        break;
    case WINDOW_STATE_CLOSING:
        if (window->mFlag == 0) {
            winSeqSetMenu(MENU_ID_SHOP_MAIN, MENU_SEQ_SHOP_CLOSE);
            window->mFlag = 1;
        }
        break;
    default:
        break;
    }
    return 0;
}

u16 selectItem(int shopID, u8 mode, u8 listFlags, SHOP_MENU_ARG *arg)
{
    static s32 first = 1;
    if (first != 0) {
        setDefMenuItem();
        first = 0;
    }
    arg->mConfirmedItemID = ITEM_NONE;
    arg->mGoodsList = getGoodsList(shopID, &arg->mItemCount);
    arg->mScrollOffset = &CurPos;
    arg->mScrollFlag = &IsScroll;
    arg->mRollArrowPhase = &RollUpTime;
    arg->mMode = mode;
    arg->mListFlags = listFlags;
    if (menuOpenCustom(MENU_ID_SHOP_MAIN, windowGetActiveID(), NULL,
                       MENU_OPEN_FLAGS_NONE, true, 1, arg) == WINDOW_RESULT_CANCELLED) {
        return ITEM_NONE;
    }
    return arg->mConfirmedItemID;
}

void setDefMenuItem()
{
    struct DefaultMenuItem {
        u32 mItemID;
        s16 mY;
    };
    static DefaultMenuItem defaultItems[] = { { SHOP_LIST_DEFAULT_ROW_ITEM_ID, 0 } };

    for (int i = 0; i < sizeof(defaultItems) / sizeof(defaultItems[0]); i++) {
        tagMENU_ITEM_DATA *item = menuItemBiosGetPtr(MENU_ID_SHOP_MAIN, defaultItems[i].mItemID);
        defaultItems[i].mY = item->mY;
    }
}

// Largest item count the current coupon balance can exchange for. A
// non-positive price returns the cap without reading the balance.
s32 getExchangeMax(u16 itemId, u8 mode)
{
    s32 price;
    s32 max;

    price = getItemCouponPoint(itemId);
    if (price > 0) {
        max = getCouponPoint(mode) / price;
        if (max > 99) {
            max = 99;
        }
    } else {
        max = 99;
    }

    return max;
}

// Largest item count the current money can buy. A non-positive price
// returns the cap without reading the balance.
s32 getBuyMax(u16 itemId)
{
    s32 price;
    s32 max;

    price = getItemPrice(itemId);
    if (price > 0) {
        max = getMoney() / price;
        if (max > 99) {
            max = 99;
        }
    } else {
        max = 99;
    }

    return max;
}

void couponExplanationMain(int shopID, u8 mode)
{
    openCouponMsgWin(shopID, MENU_COUPON_MSG_EXPLANATION, -1);
}

void couponListMain(int shopID, u8 mode)
{
    if (mode != SHOP_MODE_PCBOX) {
        openCouponMsgWin(shopID, MENU_COUPON_MSG_LIST, -1);
    }
    SHOP_MENU_ARG arg;
    selectItem(shopID, mode, SHOP_LIST_BROWSE_ONLY, &arg);
    menuCloseCustom(MENU_ID_SHOP_MAIN, WINDOW_CLOSE_DEFAULT, true);
}

void couponExchangeMain(int shopID, u8 mode)
{
    u16 itemID;
    int quantity;
    s32 max;
    int total;
    int unitPrice;
    s32 result;

    u8 soundEffect;
    SHOP_MENU_ARG arg;
    result = 0;

    s32 connected;
    switch (mode) {
    case SHOP_MODE_PCBOX:
        connected = memCardConnect(&arg.mVpcBox);
        break;
    default:
        connected = 1;
        break;
    }
    if (connected == 0) {
        return;
    }
    if (mode == SHOP_MODE_COUPON && getCouponPoint(mode) < getMinPoint(shopID)) {
        openCouponMsgWin(shopID, MENU_COUPON_MSG_NOT_ENOUGH_COUPONS, -1);
        return;
    }
    while (result == 0) {
        while (true) {
            itemID = selectItem(shopID, mode, 0, &arg);
            if (itemID == ITEM_NONE) {
                break;
            }
            max = getExchangeMax(itemID, mode);
            if (max <= 0) {
                openCouponMsgWin(shopID, MENU_COUPON_MSG_CANNOT_AFFORD_ITEM, -1);
                continue;
            }
            unitPrice = getItemCouponPoint(itemID);
            setExplanationMsgID(menuShopGetCouponMsgID(&soundEffect, shopID, MENU_COUPON_MSG_QUANTITY,
                                                       MSGCTRL_VALUE_ITEM_ID, itemID, -1));
            quantity = inputBuyNum(1, max, unitPrice, true);
            if (quantity < 0) {
                continue;
            }
            total = quantity * unitPrice;
            u32 messageID = menuShopGetCouponMsgID(&soundEffect, shopID, MENU_COUPON_MSG_EXCHANGE_CONFIRM,
                                                  MSGCTRL_VALUE_ITEM_ID, itemID,
                                                  MSGCTRL_VALUE_DIGIT, quantity,
                                                  MSGCTRL_VALUE_MONEY, total, -1);
            winMsgOpenWithSE(WINMSG_WINDOW_MENU, messageID, true, false, soundEffect);
            s8 answer = (s8)menuSubOpenYesNo(MENU_SUB_YES_NO_DIALOG, -1, -1, MENU_SUB_YES_NO_YES);
            winMsgClose(true);
            if (answer == MENU_SUB_YES_NO_NO || answer == MENU_SUB_YES_NO_CANCEL) {
                continue;
            }
            if (checkAddItem(itemID, mode) < quantity) {
                openCouponMsgWin(shopID, MENU_COUPON_MSG_NO_ROOM, -1);
                continue;
            }
            openCouponMsgWin(shopID, MENU_COUPON_MSG_EXCHANGE, -1);
            decCouponAddItem(total, itemID, quantity, mode, &arg.mVpcBox);
            GSsndPlay(SOUND_SE_GBA_TRANSFER_RECEIVED, 0, 0);
            if (mode != SHOP_MODE_COUPON) {
                continue;
            }
            messageID = menuShopGetCouponMsgID(&soundEffect, shopID, MENU_COUPON_MSG_THANK_YOU, -1);
            winMsgOpenWithSE(WINMSG_WINDOW_MENU, messageID, true, false, soundEffect);
            answer = (s8)menuSubOpenYesNo(MENU_SUB_YES_NO_DIALOG, -1, -1, MENU_SUB_YES_NO_YES);
            winMsgClose(true);
            if (answer == MENU_SUB_YES_NO_CANCEL || answer == MENU_SUB_YES_NO_NO) {
                break;
            }
        }
        if (mode == SHOP_MODE_PCBOX) {
            result = writeBackPcBox(shopID, mode, &arg.mVpcBox);
        } else {
            result = 1;
        }
    }
    menuCloseCustom(MENU_ID_SHOP_MAIN, WINDOW_CLOSE_DEFAULT, true);
}

enum ShopExchangeChoice {
    SHOP_EXCHANGE_TRADE,
    SHOP_EXCHANGE_LIST,
    SHOP_EXCHANGE_EXPLANATION,
    SHOP_EXCHANGE_BACK,
    SHOP_EXCHANGE_CHOICE_COUNT
};

s32 selectExchangeMode()
{
    static u32 msgIDTbl[SHOP_EXCHANGE_CHOICE_COUNT + 1] = {
        /* SHOP_EXCHANGE_TRADE       */ MSG_SHOP_EXCHANGE,
        /* SHOP_EXCHANGE_LIST        */ MSG_SHOP_EXCHANGE_LIST,
        /* SHOP_EXCHANGE_EXPLANATION */ MSG_SHOP_EXCHANGE_EXPLANATION,
        /* SHOP_EXCHANGE_BACK        */ MSG_SHOP_EXCHANGE_BACK,
        /* Not displayed             */ 0
    };
    s32 selected = menuSubOpenSelect(0, msgIDTbl, SHOP_EXCHANGE_CHOICE_COUNT,
                                     SHOP_SELECTOR_X, SHOP_SELECTOR_Y, 0);
    switch (selected) {
    case SHOP_EXCHANGE_TRADE:
        return SHOP_EXCHANGE_TRADE;
    case SHOP_EXCHANGE_LIST:
        return SHOP_EXCHANGE_LIST;
    case SHOP_EXCHANGE_EXPLANATION:
        return SHOP_EXCHANGE_EXPLANATION;
    default:
        return SHOP_EXCHANGE_BACK;
    }
}

void couponProc(int shopID, u8 mode)
{
    s32 leaveExchange = 0;
    s32 selected;
    u8 soundEffect;
    PPcboxBackup = GSmemAlloc(PCBOX_SAVE_SIZE);
    msgctrlSetValue(MSGCTRL_VALUE_NPC, MSG_NPC_NAME_UNKNOWN);
    u32 messageID = menuShopGetCouponMsgID(&soundEffect, shopID, MENU_COUPON_MSG_WELCOME, -1);
    winMsgOpenWithSE(WINMSG_WINDOW_MENU, messageID, true, false, soundEffect);
    while ((selected = selectExchangeMode()) != SHOP_EXCHANGE_BACK) {
        winMsgClose(true);
        switch (selected) {
        case SHOP_EXCHANGE_TRADE:
            couponExchangeMain(shopID, mode);
            break;
        case SHOP_EXCHANGE_LIST:
            couponListMain(shopID, mode);
            break;
        case SHOP_EXCHANGE_EXPLANATION:
            couponExplanationMain(shopID, mode);
            break;
        case SHOP_EXCHANGE_BACK:
            leaveExchange = 1;
            break;
        }
        if (!leaveExchange) {
            messageID = menuShopGetCouponMsgID(&soundEffect, shopID, MENU_COUPON_MSG_CONTINUE, -1);
            winMsgOpenWithSE(WINMSG_WINDOW_MENU, messageID, true, false, soundEffect);
        } else {
            break;
        }
    }
    if (mode != SHOP_MODE_PCBOX) {
        openCouponMsgWin(shopID, MENU_COUPON_MSG_FINISH, -1);
    } else {
        winMsgClose(true);
    }
    if (PPcboxBackup != NULL) {
        GSmemFree(PPcboxBackup);
        PPcboxBackup = NULL;
    }
}

void vendingMachineProc(int shopID, u8 mode)
{
    SHOP_MENU_ARG arg;
    while (true) {
        menuCloseCustom(MENU_ID_SHOP_MAIN, WINDOW_CLOSE_DEFAULT, true);
        int money = getMoney();
        openMsgWin(shopID, MENU_SHOP_MSG_WELCOME, MSGCTRL_VALUE_MONEY, money, -1);
        waitTime(0.5f);
        u16 itemID = selectItem(shopID, mode, 0, &arg);
        if (itemID == ITEM_NONE) {
            openMsgWin(shopID, MENU_SHOP_MSG_FAREWELL, -1);
            break;
        }
        s32 price = getItemPrice(itemID);
        if (getBuyMax(itemID) <= 0) {
            openMsgWin(shopID, MENU_SHOP_MSG_NOT_ENOUGH_MONEY, -1);
            break;
        }
        if (heroItemCheckAddItemDataId(NULL, itemID) < 1) {
            openMsgWin(shopID, MENU_SHOP_MSG_NO_ROOM, -1);
            break;
        }
        GSsndPlay(SOUND_SE_ITEM_SALE, 0, 0);
        heroDecPokedoru(NULL, price);
        addItem(itemID, 1);
        openMsgWin(shopID, MENU_SHOP_MSG_THANK_YOU, MSGCTRL_VALUE_ITEM_ID, itemID, -1);
    }
    menuCloseCustom(MENU_ID_SHOP_MAIN, WINDOW_CLOSE_DEFAULT, true);
}

void shopBuyMain(int shopID, u8 mode)
{
    u8 soundEffect;
    SHOP_MENU_ARG arg;
    u16 itemID;
    ItemData *item;
    int quantity;
    int price;

    if (_getIsBattleDiskShopAllSelWithAllSellOutYet() != 0) {
        winMsgOpenWithSE(WINMSG_WINDOW_MENU, MSG_SHOP_ALL_SOLD_OUT, true, false,
                         shopSalesman[shopData[shopID].mMessageSet].mSoundEffect);
        winMsgClose(true);
    }
    while (true) {
        itemID = selectItem(shopID, mode, 0, &arg);
        if (itemID == ITEM_NONE) {
            break;
        }
        item = itemDataBiosGetPtr(itemID);
        if (item == NULL) {
            continue;
        }
        if (itemDataBiosGetKind(item) == ITEM_KIND_COLOGNE &&
            heroItemCheckHaveItemDataId(NULL, ITEM_COLOGNE_CASE) == 0) {
            openMsgWin(shopID, MENU_SHOP_MSG_NEED_COLOGNE_CASE, -1);
            continue;
        }
        s32 max = getBuyMax(itemID);
        if (max <= 0) {
            openMsgWin(shopID, MENU_SHOP_MSG_NOT_ENOUGH_MONEY, -1);
            continue;
        }
        price = getItemPrice(itemID);
        if ((u8)_isBattleDiskShop() != 0) {
            quantity = 1;
        } else {
            setExplanationMsgID(menuShopGetMsgID(&soundEffect, shopID, MENU_SHOP_MSG_QUANTITY,
                                                MSGCTRL_VALUE_ITEM_ID,
                                                 itemID, -1));
            quantity = inputBuyNum(1, max, price, false);
            if (quantity < 0) {
                continue;
            }
        }
        int totalCost = quantity * price;
        u32 messageID = menuShopGetMsgID(&soundEffect, shopID, MENU_SHOP_MSG_BUY_CONFIRM,
                                         MSGCTRL_VALUE_ITEM_ID, itemID,
                                         MSGCTRL_VALUE_DIGIT, quantity, MSGCTRL_VALUE_MONEY,
                                         totalCost, -1);
        winMsgOpenWithSE(WINMSG_WINDOW_MENU, messageID, true, false, soundEffect);
        s8 answer = (s8)menuSubOpenYesNo(MENU_SUB_YES_NO_DIALOG, -1, -1, MENU_SUB_YES_NO_YES);
        winMsgClose(true);
        if (answer == MENU_SUB_YES_NO_NO || answer == MENU_SUB_YES_NO_CANCEL) {
            continue;
        }
        if (heroItemCheckAddItemDataId(NULL, itemID) < quantity) {
            openMsgWin(shopID, MENU_SHOP_MSG_NO_ROOM, -1);
            continue;
        }
        GSsndPlay(SOUND_SE_ITEM_SALE, 0, 0);
        heroDecPokedoru(NULL, totalCost);
        addItem(itemID, quantity);
        _setBattleDiskSellOut(arg.mConfirmedIndex);
        openMsgWin(shopID, MENU_SHOP_MSG_THANK_YOU, -1);
        const int PREMIER_BALL_MIN_PURCHASE = 10;
        if (itemID == ITEM_POKE_BALL && quantity >= PREMIER_BALL_MIN_PURCHASE &&
            heroItemCheckAddItemDataId(NULL, ITEM_PREMIER_BALL) >= 1) {
            openMsgWin(shopID, MENU_SHOP_MSG_BONUS, -1);
            addItem(ITEM_PREMIER_BALL, 1);
        }
    }
    menuCloseCustom(MENU_ID_SHOP_MAIN, WINDOW_CLOSE_DEFAULT, true);
}

s32 selectDealMode()
{
    s32 selected = menuSubOpenSelect(0, msgIDTbl, sizeof(msgIDTbl) / sizeof(msgIDTbl[0]),
                                     SHOP_SELECTOR_X, SHOP_SELECTOR_Y, 0);
    if (selected == -1 || selected == SHOP_DEAL_CANCEL) {
        return SHOP_DEAL_CANCEL;
    }
    return selected != SHOP_DEAL_BUY;
}

void shopProc(int shopID, u8 mode)
{
    u8 soundEffect;
    u32 messageID =
        menuShopGetMsgID(&soundEffect, shopID, MENU_SHOP_MSG_WELCOME, MSGCTRL_VALUE_MONEY, getMoney(), -1);
    msgctrlSetValue(MSGCTRL_VALUE_NPC, MSG_NPC_NAME_UNKNOWN);
    winMsgOpenWithSE(WINMSG_WINDOW_MENU, messageID, true, false, soundEffect);
    s32 selected;
    while ((selected = selectDealMode()) != SHOP_DEAL_CANCEL) {
        winMsgClose(true);
        switch (selected) {
        case SHOP_DEAL_BUY:
            shopBuyMain(shopID, mode);
            break;
        case SHOP_DEAL_SELL:
            menuPocket2Call(POCKET_MODE_SELL, shopID, NULL);
            break;
        default:
            break;
        }
        messageID = menuShopGetMsgID(&soundEffect, shopID, MENU_SHOP_MSG_CONTINUE, -1);
        winMsgOpenWithSE(WINMSG_WINDOW_MENU, messageID, true, false, soundEffect);
    }
    openMsgWin(shopID, MENU_SHOP_MSG_FAREWELL, -1);
}

extern "C" __declspec(export) void menuShopMain(tagWINDOW_WORK *window)
{
    if (ShopWork.mShopID == MENU_SHOP_ID_D4_TOWER) {
        ShopWork.mShopID = _getBattleDiskShopID();
    }
    u8 shopType = shopData[ShopWork.mShopID].mShopType;
    switch (shopType) {
    case SHOP_MODE_SHOP:
        shopProc(ShopWork.mShopID, shopType);
        break;
    case SHOP_MODE_VENDING:
        vendingMachineProc(ShopWork.mShopID, shopType);
        break;
    case SHOP_MODE_UNK_5:
        shopProc(ShopWork.mShopID, shopType);
        break;
    case SHOP_MODE_UNK_6:
        shopProc(ShopWork.mShopID, shopType);
        break;
    default:
        couponProc(ShopWork.mShopID, shopType);
        break;
    }
    if (ShopWork.mFloorPushed != 0) {
        GSfloorPop();
        floorSetFadeScript(0, 0);
    }
}

static const f32 SHOP_FADE_FRAMES = 20.0f;
static const f32 SHOP_BACKGROUND_DIM_PERCENT = 50.0f;

extern "C" void menuShopOpen(int shopID)
{
    mailMainReceiveTerminate();
    menuCreateOffScreen(SHOP_FADE_FRAMES / GSgfxVideoGetVsyncRate(), SHOP_BACKGROUND_DIM_PERCENT);
    ShopWork.mShopID = shopID;
    ShopWork.mFloorPushed = 1;
    GSfloorPush(FLOOR_ID_SHOP);
    floorSetFadeScript(0, 0);
    floorWaitForChange();
    menuReleaseOffScreen(SHOP_FADE_FRAMES / GSgfxVideoGetVsyncRate());
}

s32 _getIsBattleDiskShopAllSelWithAllSellOutYet()
{
    BattleDiskShopLevel level = _getBattleDiskShopLevel();
    if (level == BATTLE_DISK_SHOP_LEVEL_1 || level == BATTLE_DISK_SHOP_LEVEL_2) {
        s32 index = level * BATTLE_DISK_SLOTS_PER_LEVEL;
        for (s32 count = 0; count < BATTLE_DISK_SLOTS_PER_LEVEL; count++) {
            if ((u8)savedataGetBattleDiskSellOut(index) == 0) {
                return 0;
            }
            index++;
        }
        return 1;
    }
    return 0;
}

s32 _getBattleDiskShopID()
{
    u16 diskIDs[BATTLE_DISK_SHOP_LEVEL_COUNT * BATTLE_DISK_SLOTS_PER_LEVEL];
    int count;
    for (u32 level = 0; level < BATTLE_DISK_SHOP_LEVEL_COUNT; level++) {
        u16 *goods = getGoodsList(_shopDataBattleDiskTbl[level], &count);
        for (s32 index = 0; index < BATTLE_DISK_SLOTS_PER_LEVEL; index++) {
            diskIDs[level * BATTLE_DISK_SLOTS_PER_LEVEL + index] = goods[index] - ITEM_BATTLE_DISK_CASE;
        }
    }
    const u16 *firstLevel = &diskIDs[BATTLE_DISK_SHOP_LEVEL_1 * BATTLE_DISK_SLOTS_PER_LEVEL];
    if (deckDataVirtualDB_GetFlagData(firstLevel[0]) == 0 ||
        deckDataVirtualDB_GetFlagData(firstLevel[1]) == 0 ||
        deckDataVirtualDB_GetFlagData(firstLevel[2]) == 0) {
        return MENU_SHOP_ID_D4_TOWER;
    }
    const u16 *secondLevel = &diskIDs[BATTLE_DISK_SHOP_LEVEL_2 * BATTLE_DISK_SLOTS_PER_LEVEL];
    if (deckDataVirtualDB_GetFlagData(secondLevel[0]) == 0 ||
        deckDataVirtualDB_GetFlagData(secondLevel[1]) == 0 ||
        deckDataVirtualDB_GetFlagData(secondLevel[2]) == 0) {
        return MENU_SHOP_ID_BATTLE_DISK_LEVEL_2;
    }
    return MENU_SHOP_ID_BATTLE_DISK_LEVEL_3;
}

void _setBattleDiskSellOut(int index)
{
    BattleDiskShopLevel level = _getBattleDiskShopLevel();
    if (level != BATTLE_DISK_SHOP_LEVEL_NONE) {
        savedataSetBattleDiskSellOut(index + level * BATTLE_DISK_SLOTS_PER_LEVEL);
    }
}

s32 _getIsBattleDiskSellOut(int index)
{
    BattleDiskShopLevel level = _getBattleDiskShopLevel();
    if (level == BATTLE_DISK_SHOP_LEVEL_NONE) {
        return 0;
    }
    return savedataGetBattleDiskSellOut(index + level * BATTLE_DISK_SLOTS_PER_LEVEL);
}

s32 _isBattleDiskShop()
{
    return _getBattleDiskShopLevel() != BATTLE_DISK_SHOP_LEVEL_NONE;
}

BattleDiskShopLevel _getBattleDiskShopLevel()
{
    switch (ShopWork.mShopID) {
    case MENU_SHOP_ID_D4_TOWER:
        return BATTLE_DISK_SHOP_LEVEL_1;
    case MENU_SHOP_ID_BATTLE_DISK_LEVEL_2:
        return BATTLE_DISK_SHOP_LEVEL_2;
    case MENU_SHOP_ID_BATTLE_DISK_LEVEL_3:
        return BATTLE_DISK_SHOP_LEVEL_3;
    default:
        return BATTLE_DISK_SHOP_LEVEL_NONE;
    }
}
