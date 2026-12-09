#include <GSmsg.h>
#include <Pokemon.h>
#include <floorManager.h>
#include <menuPokemonMessages.h>
#include <menuSub.h>
#include <messageIds.h>
#include <msgctrl.h>
#include <pokemonBios.h>
#include <pokemonDB.h>
#include <types.h>
#include <waza.h>
#include <winSprite.h>
#include <window.h>
#include <zokusei.h>

#include <app/menu/menuBingo.h>

static const u32 kFloorBattleBingo = 904;

static const s32 kBingoLabelX = 90;
static const u32 kBingoLabelWhite = (255u << 24) | (255u << 16) | (255u << 8);

cBingo::PokemonPanel cBingo::mPokemon[BINGO_PANEL_COUNT];
cBingo gBingo;

extern "C" u8 menuBattleDeBingoGetMode(void) { return gBingo.mMode; }

extern "C" u8 menuBattleDeBingoGetMball(void) { return gBingo.mMball; }

extern "C" u8 menuBattleDeBingoGetEpoint(void)
{
    return gBingo.getEpoint();
}

extern "C" u8 menuBattleDeBingoGetNum(void)
{
    if (bingo_bios::getStaticSheet() != 0) {
        return gBingo.getNo(bingo_bios::getStaticSheet());
    }
    return 0;
}

extern "C" u8 menuBattleDeBingoGetLine(void)
{
    return bingo_bios::getStaticResult() & 15;
}

extern "C" u8 menuBattleDeBingoGetResult(void)
{
    u8 result = bingo_bios::getStaticResult();
    return (result >> 4) & 15;
}

extern "C" void menuBattleDeBingo(void)
{
    GSfloorPush(kFloorBattleBingo);
}

static inline cBingo::PokemonPanel* stagePanelOf(u32 stage)
{
    return &cBingo::mPokemon[gBingo.findPokemonByStage(stage)];
}

static inline u16 getStageAbility(s16 stage)
{
    if (stage < 0) {
        return gBingo.getPanelTokusei(gBingo.mSheet, gBingo.findPokemonByStage(gBingo.mStage));
    }
    return gBingo.getPanelTokusei(gBingo.mSheet, gBingo.findPokemonByStage(stage));
}

static inline int countStagesFilled()
{
    int stage;
    for (stage = 0; stage < cBingo::STAGE_COUNT; stage++) {
        if (gBingo.findPokemonByStage(stage) == -1) {
            break;
        }
    }
    return stage;
}

extern "C" s32 menuBingoPokemonDraw(tagWINDOW_WORK* window, tagSPRITE_WORK* sprite)
{
    u32 stage = 0;
    cBingo::PokemonPanel* panel;
    u16 tokusei;
    cBingo::PokemonPanel* stagePanel;

    menuSubCalcColor(window, sprite);

    panel = &cBingo::mPokemon[gBingo.findPokemonByStage(gBingo.mStage)];
    GSgfxLayerID layer = winSpriteGetLayerID(window, sprite);

    switch (sprite->mItemID) {
    case BINGO_DETAIL_ITEM_MOVE: {
        u32 move;
        move = wazaGetStatus(0, gBingo.getPanelWaza(gBingo.mSheet, gBingo.findPokemonByStage(gBingo.mStage)),
                             WAZA_STATUS_NAME_MESSAGE_ID, 0);
        if (move != 0) {
            sprite->mMsgID = MSG_BINGO_MOVE_LABEL;
            msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE,
                            (u32)GSmsgGetStringPtr(MSG_BINGO_MOVE_NAME_FORMAT));
            msgctrlSetValue(MSGCTRL_VALUE_MESSAGE_STRING, (u32)GSmsgGetStringPtr(move));
            GSmsgPrint2(winSpriteGetLayerID(window, sprite), kBingoLabelX, 0,
                        window->mRgba.mColorA | kBingoLabelWhite, MSG_POKEMON_NAME);
        }
        break;
    }
    case BINGO_DETAIL_ITEM_TYPE: {
        u32 typeSpriteID = zokuseiBiosGetSpriteID(
            wazaDB_GetZokuseiDataId(gBingo.getPanelWaza(gBingo.mSheet, gBingo.findPokemonByStage(gBingo.mStage))));
        if (typeSpriteID != 0) {
            windowDrawSprite(0, 0, window, typeSpriteID, 0, layer);
        }
        break;
    }
    case BINGO_DETAIL_ITEM_ABILITY: {
        u16 dataID;
        tokusei = gBingo.getPanelTokusei(gBingo.mSheet, gBingo.findPokemonByStage(gBingo.mStage));
        dataID = pokemonDB_GetTokuseiDataId(pokemon_GetPokemonDataId(&panel->pokemon), tokusei);
        if (dataID != 0) {
            sprite->mMsgID = MSG_BINGO_ABILITY_LABEL;
            msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE,
                            (u32)GSmsgGetStringPtr(MSG_BINGO_ABILITY_NAME_FORMAT));
            msgctrlSetValue(MSGCTRL_VALUE_MESSAGE_STRING,
                            (u32)GSmsgGetStringPtr(
                                pokemonTokuseiDataBiosGetName(pokemonTokuseiDataBiosGetPtr(dataID))));
            GSmsgPrint2(winSpriteGetLayerID(window, sprite), kBingoLabelX, 0,
                        window->mRgba.mColorA | kBingoLabelWhite, MSG_POKEMON_NAME);
        }
        break;
    }
    case BINGO_ROSTER_ITEM_STAGE4_MOVE:
        stage++;
        // fall through
    case BINGO_ROSTER_ITEM_STAGE3_MOVE:
        stage++;
        // fall through
    case BINGO_ROSTER_ITEM_STAGE2_MOVE:
        stage++;
        // fall through
    case BINGO_ROSTER_ITEM_STAGE1_MOVE: {
        u32 move;
        u32 filled = countStagesFilled();
        if (stage < filled) {
            move = wazaGetStatus(0, gBingo.getPanelWaza(gBingo.mSheet, gBingo.findPokemonByStage((u8)stage)),
                                 WAZA_STATUS_NAME_MESSAGE_ID, 0);
            if (move != 0) {
                msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE,
                                (u32)GSmsgGetStringPtr(MSG_BINGO_MOVE_NAME_FORMAT));
                msgctrlSetValue(MSGCTRL_VALUE_MESSAGE_STRING, (u32)GSmsgGetStringPtr(move));
                sprite->mMsgID = MSG_BINGO_MOVE_LABEL;
                GSmsgPrint2(winSpriteGetLayerID(window, sprite), kBingoLabelX, 0,
                            window->mRgba.mColorA | kBingoLabelWhite, MSG_POKEMON_NAME);
            }
        }
        break;
    }
    case BINGO_ROSTER_ITEM_STAGE4_TYPE:
        stage++;
        // fall through
    case BINGO_ROSTER_ITEM_STAGE3_TYPE:
        stage++;
        // fall through
    case BINGO_ROSTER_ITEM_STAGE2_TYPE:
        stage++;
        // fall through
    case BINGO_ROSTER_ITEM_STAGE1_TYPE: {
        u32 filled = countStagesFilled();
        if (stage < filled) {
            stagePanel = stagePanelOf(stage);
            u32 typeSpriteID = zokuseiBiosGetSpriteID(
                wazaDB_GetZokuseiDataId(gBingo.getPanelWaza(gBingo.mSheet, gBingo.findPokemonByStage((u8)stage))));
            if (typeSpriteID != 0) {
                windowDrawSprite(0, 0, window, typeSpriteID, 0, layer);
            }
        }
        break;
    }
    case BINGO_ROSTER_ITEM_STAGE4_ABILITY:
        stage++;
        // fall through
    case BINGO_ROSTER_ITEM_STAGE3_ABILITY:
        stage++;
        // fall through
    case BINGO_ROSTER_ITEM_STAGE2_ABILITY:
        stage++;
        // fall through
    case BINGO_ROSTER_ITEM_STAGE1_ABILITY: {
        u16 dataID;
        u32 filled = countStagesFilled();
        if (stage < filled) {
            stagePanel = stagePanelOf(stage);
            tokusei = getStageAbility(stage);
            dataID = pokemonDB_GetTokuseiDataId(pokemon_GetPokemonDataId(&stagePanel->pokemon), tokusei);
            if (dataID != 0) {
                msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE,
                                (u32)GSmsgGetStringPtr(MSG_BINGO_ABILITY_NAME_FORMAT));
                msgctrlSetValue(MSGCTRL_VALUE_MESSAGE_STRING,
                                (u32)GSmsgGetStringPtr(
                                    pokemonTokuseiDataBiosGetName(pokemonTokuseiDataBiosGetPtr(dataID))));
                sprite->mMsgID = MSG_BINGO_ABILITY_LABEL;
                GSmsgPrint2(winSpriteGetLayerID(window, sprite), kBingoLabelX, 0,
                            window->mRgba.mColorA | kBingoLabelWhite, MSG_POKEMON_NAME);
            }
        }
        break;
    }
    case BINGO_ROSTER_ITEM_STAGE4_INFO1:
    case BINGO_ROSTER_ITEM_STAGE4_INFO2:
    case BINGO_ROSTER_ITEM_STAGE4_INFO3:
    case BINGO_ROSTER_ITEM_STAGE4_INFO4:
    case BINGO_ROSTER_ITEM_STAGE4_INFO5:
    case BINGO_ROSTER_ITEM_STAGE4_INFO6:
    case BINGO_ROSTER_ITEM_STAGE4_INFO7:
    case BINGO_ROSTER_ITEM_STAGE4_INFO8:
    case BINGO_ROSTER_ITEM_STAGE4_INFO9:
        stage++;
        // fall through
    case BINGO_ROSTER_ITEM_STAGE3_INFO1:
    case BINGO_ROSTER_ITEM_STAGE3_INFO2:
    case BINGO_ROSTER_ITEM_STAGE3_INFO3:
    case BINGO_ROSTER_ITEM_STAGE3_INFO4:
    case BINGO_ROSTER_ITEM_STAGE3_INFO5:
    case BINGO_ROSTER_ITEM_STAGE3_INFO6:
    case BINGO_ROSTER_ITEM_STAGE3_INFO7:
    case BINGO_ROSTER_ITEM_STAGE3_INFO8:
    case BINGO_ROSTER_ITEM_STAGE3_INFO9:
        stage++;
        // fall through
    case BINGO_ROSTER_ITEM_STAGE2_INFO1:
    case BINGO_ROSTER_ITEM_STAGE2_INFO2:
    case BINGO_ROSTER_ITEM_STAGE2_INFO3:
    case BINGO_ROSTER_ITEM_STAGE2_INFO4:
    case BINGO_ROSTER_ITEM_STAGE2_INFO5:
    case BINGO_ROSTER_ITEM_STAGE2_INFO6:
    case BINGO_ROSTER_ITEM_STAGE2_INFO7:
    case BINGO_ROSTER_ITEM_STAGE2_INFO8:
    case BINGO_ROSTER_ITEM_STAGE2_INFO9:
        stage++;
        // fall through
    case BINGO_ROSTER_ITEM_STAGE1_INFO1:
    case BINGO_ROSTER_ITEM_STAGE1_INFO2:
    case BINGO_ROSTER_ITEM_STAGE1_INFO3:
    case BINGO_ROSTER_ITEM_STAGE1_INFO4:
    case BINGO_ROSTER_ITEM_STAGE1_INFO5:
    case BINGO_ROSTER_ITEM_STAGE1_INFO6:
    case BINGO_ROSTER_ITEM_STAGE1_INFO7:
    case BINGO_ROSTER_ITEM_STAGE1_INFO8:
    case BINGO_ROSTER_ITEM_STAGE1_INFO9:
        winSpriteSetDisp(sprite, false);
        if (stage < countStagesFilled()) {
            winSpriteSetDisp(sprite, true);
        }
        break;
    }
    return 0;
}
