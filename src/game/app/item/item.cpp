#include <item.h>
#include <itemData.h>
#include <itemBios.h>
#include <fightItemBios.h>
#include <relglobal.h>
#include <menuPocket2.h>

u16* currentPriorityTbl;
s32 currentPriorityTblQuantity;

static inline u8 itemCheckDataId(u16 itemID) {
    if (itemDB_GetName(itemID) == 0) {
        return 0;
    }
    if (itemID >= *item_data_index_number) {
        return 0;
    }
    return 1;
}

static inline u8 itemCheckSlot(ITEM* slot) {
    if (slot == 0) {
        return 0;
    }

    u16 itemID = item_GetItemDataId(slot);

    if (itemID == 0) {
        return 0;
    }
    if (itemCheckDataId(itemID) == 0) {
        return 0;
    }
    return 1;
}

static inline void itemSwapSlot(ITEM* first, ITEM* second) {
    if (first == 0) {
        return;
    }
    if (second == 0) {
        return;
    }

    ITEM tmp;
    tmp.mItemID = first->mItemID;
    tmp.mNum = first->mNum;
    first->mItemID = second->mItemID;
    first->mNum = second->mNum;
    second->mItemID = tmp.mItemID;
    second->mNum = tmp.mNum;
}

static inline s32 itemGetPriorityIndex(s32 itemID) {
    for (u32 i = 0; i < currentPriorityTblQuantity; i++) {
        if (currentPriorityTbl[i] == itemID) {
            return i;
        }
    }
    return 0;
}

static inline s32 itemComparePriority(ITEM* first, ITEM* second) {
    s32 itemID1 = item_GetItemDataId(first);
    s32 itemID2 = item_GetItemDataId(second);

    return itemGetPriorityIndex(itemID1) - itemGetPriorityIndex(itemID2);
}

void _itemSortAry(ITEM* items, u16 num, u8 mode);

static inline u8 itemCheckSlotDataId(ITEM* slot, u16 itemID) {
    if (slot == 0) {
        return 0;
    }
    if (itemCheckSlot(slot) == 0) {
        return 0;
    }
    if (item_GetItemDataId(slot) == itemID) {
        return 1;
    }
    return 0;
}

static inline ITEM* itemSearchSlot(ITEM* items, u16 count, u16 itemID, u8 searchMode, u16 maxQuantity) {
    if (items == 0) {
        return 0;
    }
    if (!itemCheckDataId(itemID)) {
        return 0;
    }

    for (u16 i = 0; i < count; i++) {
        if (searchMode == ITEM_SEARCH_EMPTY) {
            if (!itemCheckSlot(&items[i])) {
                return &items[i];
            }
        } else {
            if (itemCheckSlotDataId(&items[i], itemID)) {
                if (searchMode == ITEM_SEARCH_MATCH_WITH_ROOM) {
                    if (item_GetNum(&items[i]) < maxQuantity) {
                        return &items[i];
                    }
                } else {
                    return &items[i];
                }
            }
        }
    }
    return 0;
}

static inline s32 itemAddSlotNum(ITEM* slot, u16 num, u16 maxQuantity) {
    if (slot == 0) {
        return -1;
    }
    if (!itemCheckSlot(slot)) {
        return -1;
    }

    s32 newNum;
    s32 rest;

    newNum = item_GetNum(slot);
    newNum += num;

    if (newNum > maxQuantity) {
        rest = newNum - maxQuantity;
        newNum = maxQuantity;
    } else {
        rest = 0;
    }
    item_SetNum(slot, newNum);

    return rest;
}

static inline s32 itemAddItemDataId(ITEM* slot, u16 itemID, u16 num, u16 maxQuantity) {
    if (slot == 0) {
        return -1;
    }
    if (!itemCheckDataId(itemID)) {
        return -1;
    }
    if (!itemCheckSlotDataId(slot, itemID)) {
        return -1;
    }
    return itemAddSlotNum(slot, num, maxQuantity);
}

static inline void itemInitSlot(ITEM* slot) {
    if (slot != 0) {
        item_SetItemDataId(slot, 0);
        item_SetNum(slot, 0);
    }
}

static inline s32 itemAddNewItemDataId(ITEM* slot, u16 itemID, u16 num, u16 maxQuantity) {
    if (slot == 0) {
        return -1;
    }
    if (!itemCheckDataId(itemID)) {
        return -1;
    }
    itemInitSlot(slot);
    item_SetItemDataId(slot, itemID);

    s32 rest = itemAddSlotNum(slot, num, maxQuantity);
    if (rest < 0) {
        return rest;
    }
    return rest;
}

void itemSortAryByPriority(ITEM* items, u16 num, s32 kind) {
    if (kind == ITEM_KIND_NORMAL) {
        currentPriorityTbl = item_dougu_sort;
        currentPriorityTblQuantity = item_dougu_sort_number;
    } else if (kind == ITEM_KIND_POKEMON_BALL) {
        currentPriorityTbl = item_ball_sort;
        currentPriorityTblQuantity = item_ball_sort_number;
    }

    if (items == 0) {
        return;
    }
    if (num == 0) {
        return;
    }

    s32 j;
    s32 i;
    ITEM* other;
    ITEM* slot = items;
    s32 last = num - 1;

    for (i = 0; i < last; i++) {
        if (itemCheckSlot(slot)) {
            j = i + 1;
            other = &items[j];

            for (; j < num; j++) {
                if (itemCheckSlot(other)) {
                    if (itemComparePriority(slot, other) > 0) {
                        itemSwapSlot(slot, other);
                    }
                }

                other++;
            }
        }

        slot++;
    }
}

s32 itemCheckAddItemDataIdAry(ITEM* items, u16 count, u16 itemID, u16 maxQuantity, u8 insertionMode) {
    ITEM* slot;
    s32 total;

    if (items == 0) {
        return -1;
    }
    if (!itemCheckDataId(itemID)) {
        return -1;
    }

    if (insertionMode == ITEM_INSERT_SINGLE_STACK) {
        slot = itemSearchSlot(items, count, itemID, ITEM_SEARCH_MATCH, maxQuantity);

        if (slot != 0) {
            total = maxQuantity - item_GetNum(slot);
        } else {
            slot = itemSearchSlot(items, count, itemID, ITEM_SEARCH_EMPTY, maxQuantity);

            if (slot != 0) {
                total = maxQuantity;
            } else {
                total = 0;
            }
        }
    } else {
        total = 0;

        for (u16 i = 0; i < count; i++) {
            slot = &items[i];

            if (!itemCheckSlot(slot)) {
                total += maxQuantity;
                continue;
            }
            if (itemCheckSlotDataId(slot, itemID) == 1) {
                total += maxQuantity - item_GetNum(slot);
            }
        }
    }
    return total;
}

void itemReplace(ITEM* first, ITEM* second) {
    u16 id;
    u16 num;

    if (first == 0) {
        return;
    }
    if (second == 0) {
        return;
    }

    id = first->mItemID;
    num = first->mNum;
    first->mItemID = second->mItemID;
    first->mNum = second->mNum;
    second->mItemID = id;
    second->mNum = num;
}

static inline s32 itemDecSlotNum(ITEM* slot, u16 quantity) {
    if (slot == 0) {
        return -1;
    }
    if (!itemCheckSlot(slot)) {
        return -1;
    }

    s32 num = item_GetNum(slot);
    s32 rest;

    num -= quantity;
    if (num < 0) {
        rest = quantity - num;
        num = 0;
    } else {
        rest = 0;
    }
    item_SetNum(slot, num);
    if (num <= 0) {
        itemInitSlot(slot);
    }
    return rest;
}

static inline s32 itemDecItemDataId(ITEM* slot, u16 itemID, u16 quantity) {
    if (slot == 0) {
        return -1;
    }
    if (!itemCheckDataId(itemID)) {
        return -1;
    }
    if (!itemCheckSlotDataId(slot, itemID)) {
        return -1;
    }
    return itemDecSlotNum(slot, quantity);
}

s32 itemDecItemDataIdAry(ITEM* items, u16 count, u16 itemID, u16 quantity, s16 firstSlot, u16 maxQuantity, u8 sortMode) {
    ITEM* slot;
    s32 rest;
    s32 restQuantity;
    u8 sortNeeded;

    if (items == 0) {
        return -1;
    }
    if (!itemCheckDataId(itemID)) {
        return -1;
    }
    sortNeeded = 0;

    if (firstSlot < 0) {
        restQuantity = quantity;
        do {
            slot = itemSearchSlot(items, count, itemID, ITEM_SEARCH_MATCH, maxQuantity);
            if (slot == 0) {
                break;
            }
            rest = itemDecItemDataId(slot, itemID, restQuantity);
            if (rest < 0) {
                return rest;
            }
            if (!itemCheckSlot(slot)) {
                sortNeeded = 1;
            }
            restQuantity = rest;
        } while (rest > 0);
    } else {
        slot = &items[firstSlot];
        restQuantity = itemDecItemDataId(slot, itemID, quantity);
        if (!itemCheckSlot(slot)) {
            sortNeeded = 1;
        }
    }

    if (sortNeeded == 1) {
        _itemSortAry(items, count, sortMode);
    }
    return restQuantity;
}

s32 itemAddItemDataIdAry(ITEM* items, u16 count, u16 itemID, u16 quantity,
                        s16 firstSlot, u16 maxQuantity, u8 sortMode, u8 insertionMode) {
    if (items == 0) {
        return -1;
    }
    if (!itemCheckDataId(itemID)) {
        return -1;
    }

    s32 rest = quantity;
    u8 sortNeeded = 0;
    ITEM* slot;

    if (insertionMode == ITEM_INSERT_SINGLE_STACK) {
        slot = itemSearchSlot(items, count, itemID, ITEM_SEARCH_MATCH, maxQuantity);

        if (slot != 0) {
            if (item_GetNum(slot) < maxQuantity) {
                s32 remaining = itemAddItemDataId(slot, itemID, rest, maxQuantity);

                if (remaining < 0) {
                    return remaining;
                }
                rest = remaining;
            }
        } else {
            slot = itemSearchSlot(items, count, itemID, ITEM_SEARCH_EMPTY, maxQuantity);

            if (slot != 0) {
                s32 remaining = itemAddNewItemDataId(slot, itemID, rest, maxQuantity);

                if (remaining < 0) {
                    return remaining;
                }
                rest = remaining;
                sortNeeded = 1;
            }
        }
    } else if (firstSlot < 0) {
        while (true) {
            slot = itemSearchSlot(items, count, itemID, ITEM_SEARCH_MATCH_WITH_ROOM, maxQuantity);

            if (slot != 0) {
                s32 remaining = itemAddItemDataId(slot, itemID, rest, maxQuantity);

                if (remaining < 0) {
                    return remaining;
                }
                rest = remaining;
            } else {
                slot = itemSearchSlot(items, count, itemID, ITEM_SEARCH_EMPTY, maxQuantity);

                if (slot == 0) {
                    break;
                }

                s32 remaining = itemAddNewItemDataId(slot, itemID, rest, maxQuantity);

                if (remaining < 0) {
                    return remaining;
                }
                sortNeeded = 1;
                rest = remaining;
            }
            if (rest <= 0) {
                break;
            }
        }
    } else {
        rest = itemAddItemDataId(&items[firstSlot], itemID, quantity, maxQuantity);
    }

    if (sortNeeded == 1) {
        _itemSortAry(items, count, sortMode);
    }

    return rest;
}

s32 itemGetQuantityInAry(ITEM* items, u16 num, u16 itemID, u16 max) {
    s32 quantity;
    s32 i;

    if (items == 0) {
        return 0;
    }
    if (!itemCheckDataId(itemID)) {
        return 0;
    }

    quantity = 0;
    for (i = 0; i < num; i++) {
        if (itemCheckSlotDataId(&items[i], itemID)) {
            quantity += item_GetNum(&items[i]);
        }
    }
    return quantity;
}

ITEM* itemSearchItemDataIdAry(ITEM* items, u16 count, u16 itemID, u8 searchMode, u16 maxQuantity) {
    if (items == 0) {
        return 0;
    }
    if (!itemCheckDataId(itemID)) {
        return 0;
    }

    for (u16 i = 0; i < count; i++) {
        if (searchMode == ITEM_SEARCH_EMPTY) {
            if (!itemCheckSlot(&items[i])) {
                return &items[i];
            }
        } else {
            if (itemCheckSlotDataId(&items[i], itemID)) {
                if (searchMode == ITEM_SEARCH_MATCH_WITH_ROOM) {
                    if (item_GetNum(&items[i]) < maxQuantity) {
                        return &items[i];
                    }
                } else {
                    return &items[i];
                }
            }
        }
    }
    return 0;
}

void _itemSortAry(ITEM* items, u16 num, u8 mode) {
    s32 i;
    s32 j;

    if (items == 0) {
        return;
    }
    if (num == 0) {
        return;
    }

    if (mode == ITEM_SORT_COMPACT || mode == ITEM_SORT_BY_ID) {
        for (i = 0; i < num - 1; i++) {
            ITEM* slot = &items[i];

            if (!itemCheckSlot(slot)) {
                for (j = i + 1; j < num; j++) {
                    if (itemCheckSlot(&items[j]) == 1) {
                        itemSwapSlot(slot, &items[j]);
                        break;
                    }
                }
            }
        }
    }

    if (mode == ITEM_SORT_BY_ID) {
        for (i = 0; i < num - 1; i++) {
            ITEM* slot = &items[i];

            if (itemCheckSlot(slot)) {
                for (j = i + 1; j < num; j++) {
                    ITEM* other = &items[j];

                    if (itemCheckSlot(other)) {
                        u16 itemID = item_GetItemDataId(slot);
                        u16 otherItemID = item_GetItemDataId(other);

                        if (itemID > otherItemID) {
                            itemSwapSlot(slot, other);
                        }
                    }
                }
            }
        }
    }
}

bool itemDataCheckValid(u16 itemID) {
    if (itemDB_GetName(itemID) == 0) {
        return 0;
    }
    return *item_data_index_number > itemID;
}

u8 itemCheckValid(ITEM* slot) {
    if (slot == 0) {
        return 0;
    }

    u16 itemID = item_GetItemDataId(slot);

    if (itemID == 0) {
        return 0;
    }
    if (itemCheckDataId(itemID) != 0) {
        return 1;
    }
    return 0;
}

void itemInitAry(ITEM* items, u16 count) {
    if (items == 0) {
        return;
    }

    u16 i;

    for (i = 0; i < count; i++) {
        itemInitSlot(&items[i]);
    }
}

void itemSetStatus(ITEM* item, u16 itemID, u16 kind, u16 index, s32 value) {
    if (kind == ITEM_STATUS_INVALID || kind >= ITEM_STATUS_LIMIT) {
        return;
    }

    if (kind < ITEM_STATUS_ITEM_DATA_END) {
        item = (ITEM*)itemDataBiosGetPtr(itemID);
        if (item == 0) {
            return;
        }
    } else if (kind < ITEM_STATUS_BALL_DATA_END) {
        item = (ITEM*)itemBallDataBiosGetPtr(itemID);
        if (item == 0) {
            return;
        }
    } else if (item == 0) {
        return;
    }

    switch (kind) {
    case ITEM_STATUS_NAME:
        itemDataBiosSetName((ItemData*)item, value);
        break;
    case ITEM_STATUS_KIND:
        itemDataBiosSetKind((ItemData*)item, value);
        break;
    case ITEM_STATUS_PRICE:
        itemDataBiosSetPrice((ItemData*)item, value);
        break;
    case ITEM_STATUS_IMPORTANT:
        itemDataBiosSetImportant((ItemData*)item, value != 0);
        break;
    case ITEM_STATUS_USEFUL:
        itemDataBiosSetUseful((ItemData*)item, value != 0);
        break;
    case ITEM_STATUS_DOC:
        itemDataBiosSetDoc((ItemData*)item, value);
        break;
    case ITEM_STATUS_ITEM_SOUBI_DATA_ID:
        itemDataBiosSetItemSoubiDataId((ItemData*)item, value);
        break;
    case ITEM_STATUS_FIGHT_USE_KOUKA_DATA_ID:
        itemDataBiosSetFightUseKoukaDataId((ItemData*)item, value);
        break;
    case ITEM_STATUS_USE_FRIEND:
        itemDataBiosSetUseFriend((ItemData*)item, index, value);
        break;
    case ITEM_STATUS_BUFF:
        itemDataBiosSetBuff((ItemData*)item, value);
    case ITEM_STATUS_BALL_FIGHT_KOUKA_DATA_ID:
        itemBallDataBiosSetFightKoukaDataId((ItemBallData*)item, value);
        break;
    case ITEM_STATUS_ITEM_DATA_ID:
        itemBiosSetItemDataId(item, value);
        break;
    case ITEM_STATUS_NUM:
        itemBiosSetNum(item, value);
        break;
    case ITEM_STATUS_FIGHT_ITEM_DATA_ID:
        fightItemBiosSetItemDataId((FIGHT_ITEM*)item, value);
        break;
    case ITEM_STATUS_FIGHT_TARGET_DATA_ID:
        fightItemBiosSetTargetDataId((FIGHT_ITEM*)item, value);
        break;
    case ITEM_STATUS_FIGHT_COUNT:
        fightItemBiosSetCount((FIGHT_ITEM*)item, value);
        break;
    case ITEM_STATUS_FIGHT_BUFF:
        fightItemBiosSetBuff((FIGHT_ITEM*)item, value);
        break;
    default:
        return;
    }
}

s32 itemGetStatus(ITEM* item, u16 itemID, u16 kind, u16 index) {
    void* data = item;

    if (kind == ITEM_STATUS_INVALID || kind >= ITEM_STATUS_LIMIT) {
        return 0;
    }

    if (kind < ITEM_STATUS_ITEM_DATA_END) {
        data = itemDataBiosGetPtr(itemID);
        if (data == 0) {
            return 0;
        }
    } else if (kind < ITEM_STATUS_BALL_DATA_END) {
        data = itemBallDataBiosGetPtr(itemID);
        if (data == 0) {
            return 0;
        }
    } else if (kind < ITEM_STATUS_SOUBI_DATA_END) {
        data = itemSoubiDataBiosGetPtr(itemID);
        if (data == 0) {
            return 0;
        }
    } else if (data == 0) {
        return 0;
    }

    switch (kind) {
    case ITEM_STATUS_NAME:
        return itemDataBiosGetName((ItemData*)data);
    case ITEM_STATUS_KIND:
        return itemDataBiosGetKind((ItemData*)data);
    case ITEM_STATUS_PRICE:
        return itemDataBiosGetPrice((ItemData*)data);
    case ITEM_STATUS_IMPORTANT:
        return itemDataBiosGetImportant((ItemData*)data);
    case ITEM_STATUS_USEFUL:
        return itemDataBiosGetUseful((ItemData*)data);
    case ITEM_STATUS_DOC:
        return itemDataBiosGetDoc((ItemData*)data);
    case ITEM_STATUS_ITEM_SOUBI_DATA_ID:
        return itemDataBiosGetItemSoubiDataId((ItemData*)data);
    case ITEM_STATUS_FIGHT_USE_KOUKA_DATA_ID:
        return itemDataBiosGetFightUseKoukaDataId((ItemData*)data);
    case ITEM_STATUS_USE_FRIEND:
        return itemDataBiosGetUseFriend((ItemData*)data, index);
    case ITEM_STATUS_BUFF:
        return itemDataBiosGetBuff((ItemData*)data);
    case ITEM_STATUS_BALL_FIGHT_KOUKA_DATA_ID:
        return itemBallDataBiosGetFightKoukaDataId((ItemBallData*)data);
    case ITEM_STATUS_BALL_IN_WZX_DATA_ID:
        return itemBallDataBiosGetInWzxDataId((ItemBallData*)data);
    case ITEM_STATUS_BALL_OPEN_WZX_DATA_ID:
        return itemBallDataBiosGetOpenWzxDataId((ItemBallData*)data);
    case ITEM_STATUS_BALL_OUT_WZX_DATA_ID:
        return itemBallDataBiosGetOutWzxDataId((ItemBallData*)data);
    case ITEM_STATUS_BALL_DOWNIN_WZX_DATA_ID:
        return itemBallDataBiosGetDowninWzxDataId((ItemBallData*)data);
    case ITEM_STATUS_BALL_THROW_WZX_DATA_ID:
        return itemBallDataBiosGetThrowWzxDataId((ItemBallData*)data);
    case ITEM_STATUS_BALL_SNATCH_ATTACK_WZX_DATA_ID:
        return itemBallDataBiosGetSnatchAttackWzxDataId((ItemBallData*)data);
    case ITEM_STATUS_BALL_SNATCH_BALLLAND_WZX_DATA_ID:
        return itemBallDataBiosGetSnatchBalllandWzxDataId((ItemBallData*)data);
    case ITEM_STATUS_BALL_SNATCH_MISS_WZX_DATA_ID:
        return itemBallDataBiosGetSnatchMissWzxDataId((ItemBallData*)data);
    case ITEM_STATUS_BALL_SNATCH_POKEOUT_WZX_DATA_ID:
        return itemBallDataBiosGetSnatchPokeoutWzxDataId((ItemBallData*)data);
    case ITEM_STATUS_BALL_SNATCH_SHAKE_WZX_DATA_ID:
        return itemBallDataBiosGetSnatchShakeWzxDataId((ItemBallData*)data);
    case ITEM_STATUS_BALL_SNATCH_SNATCH_WZX_DATA_ID:
        return itemBallDataBiosGetSnatchSnatchWzxDataId((ItemBallData*)data);
    case ITEM_STATUS_SOUBI_FIGHT_KOUKA_DATA_ID:
        return itemSoubiDataBiosGetFightKoukaDataId((ItemSoubiData*)data);
    case ITEM_STATUS_ITEM_DATA_ID:
        return itemBiosGetItemDataId((ITEM*)data);
    case ITEM_STATUS_NUM:
        return itemBiosGetNum((ITEM*)data);
    case ITEM_STATUS_FIGHT_ITEM_DATA_ID:
        return fightItemBiosGetItemDataId((FIGHT_ITEM*)data);
    case ITEM_STATUS_FIGHT_TARGET_DATA_ID:
        return fightItemBiosGetTargetDataId((FIGHT_ITEM*)data);
    case ITEM_STATUS_FIGHT_COUNT:
        return fightItemBiosGetCount((FIGHT_ITEM*)data);
    case ITEM_STATUS_FIGHT_BUFF:
        return fightItemBiosGetBuff((FIGHT_ITEM*)data);
    default:
        return 0;
    }
}
