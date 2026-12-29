#include <app/bingo/bingoBios.h>
#include <relglobal.h>
#include <savedata.h>

namespace {

struct BingoSaveData {
    u32 cardFlags;
    u32 clearPlusFlags;
};

const u32 BINGO_CARD_CLEAR_MASK = 0x1;
const u32 BINGO_CARD_SELECTABLE_MASK = 0x2;
const u32 BINGO_CARD_CLEAR_PLUS_MASK = 0x1;
const s32 BINGO_CARD_FLAG_STRIDE = 2;

}

u8 bingo_bios::mStaticNo;
u8 bingo_bios::mStaticBall;
u8 bingo_bios::mStaticIdx[BINGO_SIDE_INDEX_COUNT];
u8 bingo_bios::mStaticResult;

u8 bingo_bios::isClearPlus(u32 index)
{
    const BingoSaveData *saveData;

    if (index >= *bingo_data_number) {
        return 0;
    }
    saveData = (const BingoSaveData *)savedataGetStatus(0, SAVE_DATA_BINGO);
    return (saveData->clearPlusFlags & (BINGO_CARD_CLEAR_PLUS_MASK << index)) != 0;
}

void bingo_bios::setClearPlus(u32 index)
{
    BingoSaveData *saveData;

    if (index >= *bingo_data_number) {
        return;
    }
    saveData = (BingoSaveData *)savedataGetStatus(0, SAVE_DATA_BINGO);
    saveData->clearPlusFlags |= BINGO_CARD_CLEAR_PLUS_MASK << index;
}

void bingo_bios::setClear(u32 index)
{
    BingoSaveData *saveData;

    if (index >= *bingo_data_number) {
        return;
    }
    saveData = (BingoSaveData *)savedataGetStatus(0, SAVE_DATA_BINGO);
    saveData->cardFlags |= BINGO_CARD_CLEAR_MASK << (index * BINGO_CARD_FLAG_STRIDE);
}

void bingo_bios::setSelect(u32 index)
{
    BingoSaveData *saveData = (BingoSaveData *)savedataGetStatus(0, SAVE_DATA_BINGO);

    saveData->cardFlags |= BINGO_CARD_SELECTABLE_MASK << (index * BINGO_CARD_FLAG_STRIDE);
}

u8 bingo_bios::isSelect(u32 index)
{
    const BingoSaveData *saveData;

    if (index >= *bingo_data_number) {
        return 0;
    }
    saveData = (const BingoSaveData *)savedataGetStatus(0, SAVE_DATA_BINGO);
    return (saveData->cardFlags & (BINGO_CARD_SELECTABLE_MASK << (index * BINGO_CARD_FLAG_STRIDE))) != 0;
}

u8 bingo_bios::isClear(u32 index)
{
    const BingoSaveData *saveData;

    if (index >= *bingo_data_number) {
        return 0;
    }
    saveData = (const BingoSaveData *)savedataGetStatus(0, SAVE_DATA_BINGO);
    return (saveData->cardFlags & (BINGO_CARD_CLEAR_MASK << (index * BINGO_CARD_FLAG_STRIDE))) != 0;
}

u32 bingo_bios::getClearLv()
{
    BingoSaveData *saveData = (BingoSaveData *)savedataGetStatus(0, SAVE_DATA_BINGO);
    s32 i;
    s32 highestClear = 0;
    s32 clearCount = 0;
    s32 levelBonus = 0;
    s32 level;
    BingoClearLevel clearLevels[BINGO_CLEAR_LEVEL_COUNT] = {
        BINGO_CLEAR_LEVEL_NOVICE,
        BINGO_CLEAR_LEVEL_REGULAR,
        BINGO_CLEAR_LEVEL_EXPERT,
        BINGO_CLEAR_LEVEL_EXTRA
    };
    u32 cardLimits[BINGO_CLEAR_LEVEL_COUNT] = {
        BINGO_CARD_REGULAR_START,
        BINGO_CARD_EXPERT_START,
        BINGO_CARD_EXTRA_START,
        0
    };

    cardLimits[BINGO_CLEAR_LEVEL_EXTRA] = *bingo_data_number;
    for (i = 0; i < *bingo_data_number; i++) {
        if (((BINGO_CARD_CLEAR_MASK << (i * BINGO_CARD_FLAG_STRIDE)) & saveData->cardFlags) != 0) {
            if (i != BINGO_CARD_BONSLY) {
                if (highestClear < i) {
                    highestClear = i;
                }
                clearCount++;
            }
        }
    }

    if (highestClear < BINGO_CARD_REGULAR_START) {
        level = BINGO_CLEAR_LEVEL_NOVICE;
    } else if (highestClear < BINGO_CARD_EXPERT_START) {
        level = BINGO_CLEAR_LEVEL_REGULAR;
    } else if (highestClear < BINGO_CARD_EXTRA_START) {
        level = BINGO_CLEAR_LEVEL_EXPERT;
    } else {
        level = BINGO_CLEAR_LEVEL_EXTRA;
    }

    if (clearCount == cardLimits[level]) {
        levelBonus = 1;
    }
    level += levelBonus;

    for (i = 0; i < cardLimits[level]; i++) {
        if (i != BINGO_CARD_BONSLY) {
            saveData->cardFlags |= BINGO_CARD_SELECTABLE_MASK << (i * BINGO_CARD_FLAG_STRIDE);
        }
    }
    return clearLevels[level];
}

u16 bingo_bios::getScore(BINGO_DATA_dd_* sheet, u8 index)
{
    if (index >= BINGO_SCORE_COUNT) {
        return 0;
    }
    return sheet->scores[index];
}

u8 bingo_bios::getGridPos(BINGO_DATA_dd_* sheet, u32 index)
{
    if (index >= BINGO_GRID_COUNT) {
        return 0;
    }
    return sheet->grids[index].position;
}

u8 bingo_bios::getGridGrid(BINGO_DATA_dd_* sheet, u32 index)
{
    if (index >= BINGO_GRID_COUNT) {
        return 0;
    }
    return sheet->grids[index].kind;
}

u32 bingo_bios::getPanelHoseiVal(BINGO_DATA_dd_* sheet, u32 index)
{
    if (index >= BINGO_PANEL_COUNT) {
        return 0;
    }
    return sheet->panels[index].correction & BINGO_HOSEI_VALUE_MASK;
}

u32 bingo_bios::getPanelHoseiKind(BINGO_DATA_dd_* sheet, u32 index)
{
    if (index >= BINGO_PANEL_COUNT) {
        return 0;
    }
    return (sheet->panels[index].correction >> BINGO_HOSEI_KIND_SHIFT) & BINGO_HOSEI_KIND_MASK;
}

u16 bingo_bios::getPanelWaza(BINGO_DATA_dd_* sheet, u32 index)
{
    if (index >= BINGO_PANEL_COUNT) {
        return 0;
    }
    return sheet->panels[index].move;
}

u32 bingo_bios::getPanelNo(BINGO_DATA_dd_* sheet, u32 index)
{
    if (index >= BINGO_PANEL_COUNT) {
        return 0;
    }
    return sheet->panels[index].species;
}

u8 bingo_bios::getPanelTokusei(BINGO_DATA_dd_* sheet, u32 index)
{
    if (index >= BINGO_PANEL_COUNT) {
        return 0;
    }
    return sheet->panels[index].ability;
}

u8 bingo_bios::getPanelType(BINGO_DATA_dd_* sheet, u32 index)
{
    if (index >= BINGO_PANEL_COUNT) {
        return 0;
    }
    return sheet->panels[index].type;
}

u8 bingo_bios::getBall(BINGO_DATA_dd_* sheet)
{
    if (sheet != 0) {
        return sheet->balls;
    }
    return 0;
}

u32 bingo_bios::getLevel(BINGO_DATA_dd_* sheet)
{
    if (sheet != 0) {
        return sheet->level;
    }
    return 0;
}

u8 bingo_bios::getNo(BINGO_DATA_dd_* sheet)
{
    if (sheet != 0) {
        return sheet->number;
    }
    return 0;
}

u8 bingo_bios::getStaticIdx(u8 index)
{
    if (index >= BINGO_SIDE_INDEX_COUNT) {
        return 0;
    }
    return mStaticIdx[index];
}

void bingo_bios::setStaticIdx(u8 playerPanel, u8 opponentPanel)
{
    mStaticIdx[BINGO_SIDE_INDEX_PLAYER] = playerPanel;
    mStaticIdx[BINGO_SIDE_INDEX_OPPONENT] = opponentPanel;
}

u8 bingo_bios::getStaticResult()
{
    return mStaticResult;
}

void bingo_bios::setStaticResult(u8 result)
{
    mStaticResult = result;
}

void bingo_bios::decStaticBall()
{
    if (mStaticBall != 0) {
        mStaticBall--;
    }
}

u8 bingo_bios::getStaticBall()
{
    return mStaticBall;
}

void bingo_bios::setStaticBall(u8 ball)
{
    mStaticBall = ball;
}

BINGO_DATA_dd_* bingo_bios::getStaticSheet()
{
    if (*bingo_data_number <= mStaticNo) {
        return 0;
    }
    return &bingo_data[mStaticNo];
}

void bingo_bios::setStaticNo(u8 no)
{
    mStaticNo = no;
}
