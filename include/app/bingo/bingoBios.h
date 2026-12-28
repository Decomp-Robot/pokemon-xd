#ifndef APP_BINGO_BINGOBIOS_H
#define APP_BINGO_BINGOBIOS_H

#include <types.h>

enum {
    BINGO_SCORE_COUNT = 10,
    BINGO_PANEL_COUNT = 14,
    BINGO_GRID_COUNT = 3,
    BINGO_HOSEI_VALUE_MASK = 0xFF,
    BINGO_HOSEI_KIND_MASK = 0xF,
    BINGO_HOSEI_KIND_SHIFT = 12
};

enum BingoSideIndex {
    BINGO_SIDE_INDEX_PLAYER,
    BINGO_SIDE_INDEX_OPPONENT,
    BINGO_SIDE_INDEX_COUNT
};

enum BingoCorrectionKind {
    BINGO_CORRECTION_KIND_NONE,
    BINGO_CORRECTION_KIND_HP,
    BINGO_CORRECTION_KIND_ATTACK,
    BINGO_CORRECTION_KIND_DEFENSE,
    BINGO_CORRECTION_KIND_SP_ATTACK,
    BINGO_CORRECTION_KIND_SP_DEFENSE,
    BINGO_CORRECTION_KIND_SPEED,
    BINGO_CORRECTION_KIND_COUNT
};

enum BingoCardId {
    BINGO_CARD_REGULAR_START = 3,
    BINGO_CARD_EXPERT_START = 6,
    BINGO_CARD_EXTRA_START = 9,
    BINGO_CARD_BONSLY
};

enum BingoClearLevel {
    BINGO_CLEAR_LEVEL_NOVICE,
    BINGO_CLEAR_LEVEL_REGULAR,
    BINGO_CLEAR_LEVEL_EXPERT,
    BINGO_CLEAR_LEVEL_EXTRA,
    BINGO_CLEAR_LEVEL_COUNT
};

struct BINGO_DATA_dd_ {
    struct Panel {
        u8 type;
        u8 ability;
        u8 nature;
        u8 sex;
        u16 species;
        u16 move;
        u16 correction;
    };

    struct Grid {
        u8 kind;
        u8 position;
    };

    u8 number;
    u8 unknownHeader[2];
    u8 level;
    u8 unknownBeforeBalls;
    u8 balls;
    u8 unknownBeforeScores[10];
    u16 scores[BINGO_SCORE_COUNT];
    Panel panels[BINGO_PANEL_COUNT];
    Grid grids[BINGO_GRID_COUNT];
    u8 unknownTail[2];
};

class bingo_bios {
public:
    u8 isClearPlus(u32 index);
    void setClearPlus(u32 index);
    void setClear(u32 index);
    static void setSelect(u32 index);
    u8 isSelect(u32 index);
    u8 isClear(u32 index);
    u32 getClearLv();

    u16 getScore(BINGO_DATA_dd_* sheet, u8 index);
    u8 getGridPos(BINGO_DATA_dd_* sheet, u32 index);
    u8 getGridGrid(BINGO_DATA_dd_* sheet, u32 index);
    static u32 getPanelHoseiVal(BINGO_DATA_dd_* sheet, u32 index);
    static u32 getPanelHoseiKind(BINGO_DATA_dd_* sheet, u32 index);
    u16 getPanelWaza(BINGO_DATA_dd_* sheet, u32 index);
    u32 getPanelNo(BINGO_DATA_dd_* sheet, u32 index);
    u8 getPanelTokusei(BINGO_DATA_dd_* sheet, u32 index);
    u8 getPanelType(BINGO_DATA_dd_* sheet, u32 index);
    u8 getBall(BINGO_DATA_dd_* sheet);
    u32 getLevel(BINGO_DATA_dd_* sheet);
    u8 getNo(BINGO_DATA_dd_* sheet);

    static u8 getStaticIdx(u8 index);
    static void setStaticIdx(u8 playerPanel, u8 opponentPanel);
    static u8 getStaticResult();
    static void setStaticResult(u8 result);
    static void decStaticBall();
    static u8 getStaticBall();
    static void setStaticBall(u8 ball);
    static BINGO_DATA_dd_* getStaticSheet();
    static void setStaticNo(u8 no);

private:
    static u8 mStaticNo;
    static u8 mStaticBall;
    static u8 mStaticIdx[BINGO_SIDE_INDEX_COUNT];
    static u8 mStaticResult;
};

#endif
