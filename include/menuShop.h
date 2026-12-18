#ifndef MENU_SHOP_H
#define MENU_SHOP_H

#include <types.h>

enum MENU_SHOP_MSG_CODE {
    MENU_SHOP_MSG_WELCOME = 0,
    MENU_SHOP_MSG_CONTINUE = 1,
    MENU_SHOP_MSG_FAREWELL = 2,
    MENU_SHOP_MSG_BUY_CONFIRM = 3,
    MENU_SHOP_MSG_THANK_YOU = 4,
    MENU_SHOP_MSG_NOT_ENOUGH_MONEY = 5,
    MENU_SHOP_MSG_NO_ROOM = 6,
    MENU_SHOP_MSG_BONUS = 7,
    MENU_SHOP_MSG_NEED_COLOGNE_CASE = 8,
    MENU_SHOP_MSG_SELL_TOTAL = 9,
    MENU_SHOP_MSG_SELL_COMPLETE = 10,
    MENU_SHOP_MSG_CANNOT_SELL = 11,
    MENU_SHOP_MSG_QUANTITY = 12,
    MENU_SHOP_MSG_SELL_QUANTITY = 13
};

enum MENU_SHOP_ID {
    MENU_SHOP_ID_D4,
    MENU_SHOP_ID_M1_1F,
    MENU_SHOP_ID_M1_2F,
    MENU_SHOP_ID_M2_1F,
    MENU_SHOP_ID_M2_OUT,
    MENU_SHOP_ID_M3,
    MENU_SHOP_ID_M6_1F,
    MENU_SHOP_ID_M6_2F,
    MENU_SHOP_ID_S1,
    MENU_SHOP_ID_COUPON_GC,
    MENU_SHOP_ID_COUPON_AGB,
    MENU_SHOP_ID_COUPON_STORY,
    MENU_SHOP_ID_UNK_12,
    MENU_SHOP_ID_UNK_13,
    MENU_SHOP_ID_UNK_14,
    MENU_SHOP_ID_UNK_15,
    MENU_SHOP_ID_D4_TOWER,
    MENU_SHOP_ID_BATTLE_DISK_LEVEL_2,
    MENU_SHOP_ID_BATTLE_DISK_LEVEL_3
};

#ifdef __cplusplus
extern "C" {
#endif

void menuShopOpen(int shopID);

// Look up a shop message and its sound effect. Pass selector/value pairs starting
// with valueCode, ending the list with -1. Variadic arguments are read as int.
u32 menuShopGetMsgID(u8 *soundEffect, int shopID, s32 messageCode, s32 valueCode, ...);

// Look up a coupon shop message using the same selector/value convention.
u32 menuShopGetCouponMsgID(u8 *soundEffect, int shopID, s32 messageCode, s32 valueCode, ...);

#ifdef __cplusplus
}

void addItem(u16 itemID, int num);
int getCouponPoint(u8 mode);
int getMoney();
int getItemCouponPoint(u16 itemID);
int getItemPrice(u16 itemID);
int getNbHaveItem(u16 itemID);
#endif

#endif
