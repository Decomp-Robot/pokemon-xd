#ifndef MENU_CB_SUB1_H
#define MENU_CB_SUB1_H

#include <types.h>
#include <Pokemon.h>
#include <winSprite.h>
#include <window.h>

enum MenuCBPokemonBank {
    MENU_CB_POKEMON_BANK_LINK_TRAINER_1,
    MENU_CB_POKEMON_BANK_LINK_TRAINER_2,
    MENU_CB_POKEMON_BANK_LINK_TRAINER_3,
    MENU_CB_POKEMON_BANK_LINK_TRAINER_4,
    MENU_CB_POKEMON_BANK_TRAINER_PARTY,
    MENU_CB_POKEMON_BANK_PC_BOX,
    MENU_CB_POKEMON_BANK_RELIVE_HALL,
    MENU_CB_POKEMON_BANK_SELECTED_PARTY
};

static const int MENU_CB_RELIVE_VISITOR_SLOT = 4;
static const int MENU_CB_RELIVE_STAGE_SLOT_COUNT = MENU_CB_RELIVE_VISITOR_SLOT + 1;

static const int MENU_CB_POKEMON_PAGE_SHIFT = 16;
static const u32 MENU_CB_POKEMON_PAGE_MASK = 0xFFFF0000;
static const u32 MENU_CB_POKEMON_SLOT_MASK = 0xFFFF;

enum RuleNumberSelector {
    RULE_NUMBER_LEVEL_MIN_HUNDREDS,
    RULE_NUMBER_LEVEL_MIN_TENS,
    RULE_NUMBER_LEVEL_MIN_ONES,
    RULE_NUMBER_LEVEL_MAX_HUNDREDS,
    RULE_NUMBER_LEVEL_MAX_TENS,
    RULE_NUMBER_LEVEL_MAX_ONES,
    RULE_NUMBER_LEVEL_TOTAL_HUNDREDS,
    RULE_NUMBER_LEVEL_TOTAL_TENS,
    RULE_NUMBER_LEVEL_TOTAL_ONES,
    RULE_NUMBER_BATTLE_TIME_TENS,
    RULE_NUMBER_BATTLE_TIME_ONES,
    RULE_NUMBER_COMMAND_TIME_TENS,
    RULE_NUMBER_COMMAND_TIME_ONES,
    RULE_NUMBER_ENTRY_COUNT
};

enum MenuCBPokemonStatField {
    MENU_CB_STAT_ATTACK,
    MENU_CB_STAT_DEFENSE,
    MENU_CB_STAT_SPECIAL_ATTACK,
    MENU_CB_STAT_SPECIAL_DEFENSE,
    MENU_CB_STAT_SPEED
};

enum MenuCBEffectSequence {
    MENU_CB_EFFECT_OPEN = 393,
    MENU_CB_EFFECT_CLOSE = 397,
    MENU_CB_EFFECT_MASK_CLOSE = 401
};

static const int MENU_CB_POKEMON_CLIP_LEFT = 18;
static const int MENU_CB_POKEMON_CLIP_TOP = 81;
static const int MENU_CB_POKEMON_CLIP_WIDTH = 384;
static const int MENU_CB_POKEMON_CLIP_HEIGHT = 320;

enum ToolBattleTrainerFace {
    TOOLBATTLE_FACE_GAMECUBE,
    TOOLBATTLE_FACE_EMERALD_FIRERED_MALE,
    TOOLBATTLE_FACE_EMERALD_FIRERED_FEMALE,
    TOOLBATTLE_FACE_SAPPHIRE_RUBY_MALE,
    TOOLBATTLE_FACE_SAPPHIRE_RUBY_FEMALE,
    TOOLBATTLE_FACE_LEAFGREEN_MALE,
    TOOLBATTLE_FACE_LEAFGREEN_FEMALE
};

typedef u32 ToolBattleTrainerFaceIndex;

#ifdef __cplusplus
class Hero;
u8 _menuCBPokemon_ErrorDispSet(long slot);
long _menuCB_NotDarkWaza(long wazaID);
void _menuCB_ErrorTAMAGOCheck(void);
void _menuCBGCDelPokemon(void);
extern "C" {
void menuCB_ShowPartyErrors(Hero *hero, s32 entry);
void menuCB2DItemMsgDraw(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
u32 menuCBRegionMsgID(u32 msgID);
}

void _menuCB2DPokemonNewSet2(unsigned long bank, unsigned long page, unsigned long count, unsigned char mode);
void _menuCB2DPokemonNewSet(unsigned char key);
void _menuCB_errorMsgDisp2(unsigned long msgID);
void _menuCB_errorMsgDisp(unsigned long msgID);
void _menuCB_PokemonStatusDispAfterJob(unsigned long load);
void _menuCB_PokemonStatusDispBeforeJob(unsigned long unload);
u8 menuCBGCEntry_ErrorDisp(unsigned long bank, unsigned long index);
u8 _menuCBPokemonEntryGetlevel(Pokemon *pokemon);
unsigned long menuCBPokemonGetIndex(unsigned long menuID, unsigned long index);
extern "C" {
Pokemon *menuCBPokemonGetPtr(unsigned long bank, unsigned long index);
void menuCBDrawStringCenter(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, u16 *str, long x, long y, unsigned long msgID);
}

void _drawStrings(tagWINDOW_WORK *window, u16 *str, long x, long y, unsigned long msgID);
extern "C" {
void menuCB_SE_Stop(unsigned long seID);
void menuCB_SE_Play(unsigned long seID);
void menuCB_Cursol_Disp_AlphaSet(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, bool flag);
void menuCB_AlphaGet(tagWINDOW_WORK *window);
void menuCB_GCEntryCursolDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, bool flag);
void menuCB_GCPokemonHPandWAZA_MAX(void);
void toolbattle_drawHeroID(tagWINDOW_WORK *window, s32 trainer);
bool toolBattle_tunaideMenu02menuTempBuffGet(u32 mask);
void toolBattle_tunaideMenu02menuTempBuffSet(u32 mask);
void menuCBPokemonMaruWaku_ErrorSet(tagSPRITE_WORK *sprite, long slot);
void menuCBPokemonItem_ErrorSet(tagSPRITE_WORK *sprite, long slot);
u8 menuCBPokemon_ErrorDispSet(tagSPRITE_WORK *sprite, long slot);
void menuCBPokemon_ErrorListDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, long slot, long column);
void menuCBBattleHeroNameDraw(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, s32 trainer);
void toobattle_drawHeroName(tagWINDOW_WORK *window, s32 trainer);
void toobattle_drawHeroNames(tagWINDOW_WORK *window, s32 trainer);
ToolBattleTrainerFaceIndex toolbattle_trainerFace(s32 trainer);
void menuCBTrainerNameDraw(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, s32 trainer);
void menuCB_RuleDispColorChenge_flag(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, bool flag);
void menuCB_RuleDispColorChenge(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, u32 value);
void menuCB_RuleItemFlagDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
void menuCB_RuleItemNameEntry(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
void menuCBRuleNumberDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, RuleNumberSelector kind);
void menuCBMessageYCenterDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, unsigned long msgID);
void menuCBMessageCenterDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, unsigned long msgID);
void menuCBMsgDrawOnSprite(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, unsigned long msgID);
void menuCB_RuleNameChengeAfterJob(u8 load);
void menuCB_RuleNameChengeBeforeJob(u8 unload);
void menuCB_MenuDispCheckONorOFF_RULE(tagWINDOW_WORK *window, s32 index);
void menuCB_MenuDispCheckONorOFF_TUNAIDESUB(tagWINDOW_WORK *window, s32 index);
void menuCB_MenuDispCheckONorOFF(tagWINDOW_WORK *window, bool on);
void menuCB_SpriteDispCheckONorOFF(tagSPRITE_WORK *sprite, bool on);
void menuCB_GCEntry_ItemKeepJob(void);
void menuCB_GCEntry_ItemGiveJob(void);
void menuCBRULE_EditNameDispLarge(tagWINDOW_WORK *window, s32 trainer);
void menuCBRULE_EditNameDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, s32 trainer);
void menuCB_GCEntry_PokemonStatusDisp(void);
s32 menuCB_GCEntry_SubWindow_Disp(void);
void menuCB_TUNAIDE01_Rule_SELECT(void);
void menuCB_GCEntry_OkPushErrorCheck(void);
void menuCB_WaitGCControler1(void);
void menuCB_GBADisconnectedErrorJob(void);
void menuCBPokemonEntryGCControlDisp(tagSPRITE_WORK *sprite, s32 slot);
void menuCBPokemonEntryBallAnaDisp(tagSPRITE_WORK *sprite, s32 port, u32 slot);
void menuCBPokemonEntryBallDisp(tagSPRITE_WORK *sprite, s32 port, u32 slot);
u8 menuCBPokemonEntryDispPokemonFace_AFTER(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, s32 arg, s32 slot);
u8 menuCBPokemonEntryDispPokemonFace_BEFORE(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, s32 arg, s32 slot);
void menuCB_BattleEntryPokemonSelectDisp(tagSPRITE_WORK *sprite, s32 bank, s32 index);
enum GCStatusDisplayMode {
    GC_STATUS_DISPLAY_MULTI = 0,
    GC_STATUS_DISPLAY_NON_MULTI = 1
};

u8 menuCB_GCStatusDispMode(tagSPRITE_WORK *sprite, s32 mode);
u8 menuCBPokemonEntryDisp(tagSPRITE_WORK *sprite);
void menuCB2DPokemonSetSource(void);
void menuCBGCDelPokemon(void);
void menuCBGCEntryPokemon(void);
void menuCBReliveHallCursolInit(void);
void menuCBPCBOXTitleNameDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, s32 box, s32 x);
void menuCBReliveTitleNameDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, u32 msgID, s32 x);
void menuCBGCEntryTitleDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, u32 msgID, s32 x);
u8 menuCBPokemonCheck(unsigned long bank, unsigned long index);
void menuCBPokemonItemName(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode);
void menuCBPokemonWazaNAME(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long moveSlot);
void menuCBPokemonWazaTYPE(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long moveSlot);
void menuCBPokemonTYPE2(tagWINDOW_WORK *window, unsigned long bank, unsigned long index);
void menuCBPokemonTYPE1(tagWINDOW_WORK *window, unsigned long bank, unsigned long index);
void menuCBPokemonStatusDisp(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode, MenuCBPokemonStatField stat);
void menuCBPokemonTOKUSEI(tagWINDOW_WORK *window, unsigned long bank, unsigned long index);
void menuCBPokemonHP(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode);
void menuCBPokemonLevel(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode);
void menuCBPokemonNameOrg(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode);
void menuCBPokemonSexOnly(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode);
void menuCBPokemonNameOnly(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode);
}

void _menuCBPokemonName(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode, bool showNidoranSex);
extern "C" {
void menuCBPokemonName(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode);
void menuCBPokemonName_nido(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode);
void menuCB2DPokemonItemDisp(tagSPRITE_WORK *sprite, unsigned long bank, unsigned long index);
void menuCB2DPokemonClearSHIFT(unsigned long direction);
void menuCB2DPokemonALLClear();
void menuCB2DPokemonDisp2(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, unsigned long bank, unsigned long index);
void menuCB2DPokemonDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, unsigned long bank, unsigned long index);
u8 menuCBBattleBANextMenu(tagWINDOW_WORK *window);
void menuCBBattleBABatuMark(tagSPRITE_WORK *sprite, s32 port, s32 slot);
void menuCBBattleEndSetPokemonHP();
void menuCB_BattleBA_HPBarDispSet(tagSPRITE_WORK *sprite, s32 trainer, s32 slot);
void menuCB_BattleBA_FacePanelSet(tagSPRITE_WORK *sprite, s32 trainer, s32 slot);
void menuCB_DispEffect(tagWINDOW_WORK *window);
u8 menuCB_BattleBA_PokemonEntryNum();
void menuCB_PrintXP(tagSPRITE_WORK *sprite, s32 trainer);
void menuCBBattleStartDispTrainerFaceSub(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, s32 trainer);
}

#endif

#endif
