#ifndef APP_MENU_MENUBINGO_H
#define APP_MENU_MENUBINGO_H

#include <types.h>
#include <Pokemon.h>
#include <winSprite.h>
#include <app/bingo/bingoBios.h>

enum BingoRosterItem {
    BINGO_ROSTER_ITEM_STAGE1_INFO1 = 2175,
    BINGO_ROSTER_ITEM_STAGE1_INFO2,
    BINGO_ROSTER_ITEM_STAGE1_INFO3,
    BINGO_ROSTER_ITEM_STAGE1_INFO4,
    BINGO_ROSTER_ITEM_STAGE1_INFO5,
    BINGO_ROSTER_ITEM_STAGE1_INFO6,
    BINGO_ROSTER_ITEM_STAGE1_INFO7,
    BINGO_ROSTER_ITEM_STAGE1_INFO8,
    BINGO_ROSTER_ITEM_STAGE1_INFO9,
    BINGO_ROSTER_ITEM_STAGE1_ABILITY,
    BINGO_ROSTER_ITEM_UNK2185,
    BINGO_ROSTER_ITEM_STAGE1_TYPE,
    BINGO_ROSTER_ITEM_STAGE1_MOVE,
    BINGO_ROSTER_ITEM_UNK2188,
    BINGO_ROSTER_ITEM_STAGE2_INFO1,
    BINGO_ROSTER_ITEM_STAGE2_INFO2,
    BINGO_ROSTER_ITEM_STAGE2_INFO3,
    BINGO_ROSTER_ITEM_STAGE2_INFO4,
    BINGO_ROSTER_ITEM_STAGE2_INFO5,
    BINGO_ROSTER_ITEM_STAGE2_INFO6,
    BINGO_ROSTER_ITEM_STAGE2_INFO7,
    BINGO_ROSTER_ITEM_STAGE2_INFO8,
    BINGO_ROSTER_ITEM_STAGE2_INFO9,
    BINGO_ROSTER_ITEM_STAGE2_ABILITY,
    BINGO_ROSTER_ITEM_UNK2199,
    BINGO_ROSTER_ITEM_STAGE2_TYPE,
    BINGO_ROSTER_ITEM_STAGE2_MOVE,
    BINGO_ROSTER_ITEM_UNK2202,
    BINGO_ROSTER_ITEM_STAGE3_INFO1,
    BINGO_ROSTER_ITEM_STAGE3_INFO2,
    BINGO_ROSTER_ITEM_STAGE3_INFO3,
    BINGO_ROSTER_ITEM_STAGE3_INFO4,
    BINGO_ROSTER_ITEM_STAGE3_INFO5,
    BINGO_ROSTER_ITEM_STAGE3_INFO6,
    BINGO_ROSTER_ITEM_STAGE3_INFO7,
    BINGO_ROSTER_ITEM_STAGE3_INFO8,
    BINGO_ROSTER_ITEM_STAGE3_INFO9,
    BINGO_ROSTER_ITEM_STAGE3_ABILITY,
    BINGO_ROSTER_ITEM_UNK2213,
    BINGO_ROSTER_ITEM_STAGE3_TYPE,
    BINGO_ROSTER_ITEM_STAGE3_MOVE,
    BINGO_ROSTER_ITEM_UNK2216,
    BINGO_ROSTER_ITEM_STAGE4_INFO1,
    BINGO_ROSTER_ITEM_STAGE4_INFO2,
    BINGO_ROSTER_ITEM_STAGE4_INFO3,
    BINGO_ROSTER_ITEM_STAGE4_INFO4,
    BINGO_ROSTER_ITEM_STAGE4_INFO5,
    BINGO_ROSTER_ITEM_STAGE4_INFO6,
    BINGO_ROSTER_ITEM_STAGE4_INFO7,
    BINGO_ROSTER_ITEM_STAGE4_INFO8,
    BINGO_ROSTER_ITEM_STAGE4_INFO9,
    BINGO_ROSTER_ITEM_STAGE4_ABILITY,
    BINGO_ROSTER_ITEM_UNK2227,
    BINGO_ROSTER_ITEM_STAGE4_TYPE,
    BINGO_ROSTER_ITEM_STAGE4_MOVE,
    BINGO_ROSTER_ITEM_UNK2230
};

static const u32 BINGO_ROSTER_ITEM_COUNT = 56;

enum BingoDetailItem {
    BINGO_DETAIL_ITEM_UNK1507 = 1507,
    BINGO_DETAIL_ITEM_UNK1508,
    BINGO_DETAIL_ITEM_UNK1509,
    BINGO_DETAIL_ITEM_UNK1510,
    BINGO_DETAIL_ITEM_UNK1511,
    BINGO_DETAIL_ITEM_UNK1512,
    BINGO_DETAIL_ITEM_UNK1513,
    BINGO_DETAIL_ITEM_UNK1514,
    BINGO_DETAIL_ITEM_ABILITY,
    BINGO_DETAIL_ITEM_UNK1516,
    BINGO_DETAIL_ITEM_TYPE,
    BINGO_DETAIL_ITEM_MOVE,
    BINGO_DETAIL_ITEM_UNK1519
};

static const u32 BINGO_DETAIL_ITEM_COUNT = 13;

class cBingo : public bingo_bios {
public:
    struct PokemonPanel {
        Pokemon pokemon;
        u8 epoint;
        u8 stage;
    };

    enum { STAGE_COUNT = 4 };

    static PokemonPanel mPokemon[BINGO_PANEL_COUNT];
    int findPokemonByStage(u32 stageIndex);
    u8 getEpoint();

    u8 unknownBeforeSheet[4];
    BINGO_DATA_dd_* mSheet;
    u8 unknownBeforeMode[282];
    u8 mMode;
    u8 unknownAfterMode[6];
    u8 mMball;
    u8 mEpoint;
    u8 unknownBeforeStage;
    u8 mStage;
    u8 unknownAfterStage[31];
};

inline int cBingo::findPokemonByStage(u32 stageIndex)
{
    stageIndex++;
    for (int panel = 0; panel < BINGO_PANEL_COUNT; panel++) {
        if (mPokemon[panel].stage == stageIndex) {
            return panel;
        }
    }
    return -1;
}

inline u8 cBingo::getEpoint()
{
    int stage, epoint;
    for (stage = epoint = 0; stage < STAGE_COUNT; stage++) {
        int panel = findPokemonByStage(stage);
        if (panel == -1) {
            break;
        }
        epoint += mPokemon[panel].epoint;
    }
    return epoint + mEpoint;
}

extern cBingo gBingo;

extern "C" void menuBattleDeBingo(void);
extern "C" u8 menuBattleDeBingoGetMode(void);
extern "C" u8 menuBattleDeBingoGetMball(void);
extern "C" u8 menuBattleDeBingoGetEpoint(void);
extern "C" u8 menuBattleDeBingoGetNum(void);
extern "C" u8 menuBattleDeBingoGetLine(void);
extern "C" u8 menuBattleDeBingoGetResult(void);
extern "C" s32 menuBingoPokemonDraw(tagWINDOW_WORK* window, tagSPRITE_WORK* sprite);

#endif
