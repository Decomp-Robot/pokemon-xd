#ifndef MENUCBBIOS_H
#define MENUCBBIOS_H

#include <FightRuleData.h>
#include <Pokemon.h>
#include <hero.h>
#include <types.h>

/* Resource groups and IDs shared by the versus-menu translation units. */
enum CbResourceGroup {
    CB_RESOURCE_GROUP = 20,
    CB_BATTLE_RESOURCE_GROUP = 2114,
    CB_BATTLE_MENU_RESOURCE_GROUP = 2188
};

enum CbBattleResource {
    CB_BATTLE_GC_RESOURCE = 0x184F3400,
    CB_BATTLE_GBA_RESOURCE = 0x195F3400
};

enum CbSoundId {
    CB_SOUND_MENU_TRANSITION = 20,
    CB_SOUND_MENU_CLOSE = 21
};

/* Indices of the rule-select entry lists. */
enum RuleRowIndex {
    RULE_ROW_ENTRY = 0,
    RULE_ROW_LIST_SCROLL = 5,
    RULE_ROW_COUNT = 7
};

/* Byte size of the SAVE_DATA_IMAGE block. */
#define MENU_CB_SAVE_IMAGE_SIZE 163792

/* Numbers of 32-bit words in the transient menu state blocks. */
enum MenuCBStateWordCount {
    CB_MENU_RESULT_WORDS = 32,
    CB_MENU_ENTRY_WORDS = 48,
    CB_MENU_GBA_WORDS = 16
};

/* Entry-order value of a party slot that holds no entry. */
enum MenuCBEntryOrder {
    ENTRY_ORDER_UNUSED = 15
};

enum MenuCBConnectionMode {
    MENU_CB_CONNECTION_LINK_BATTLE,
    MENU_CB_CONNECTION_VS_BATTLE
};

enum TunaideBattleStyle {
    TUNAIDE_BATTLE_STYLE_SINGLE,
    TUNAIDE_BATTLE_STYLE_DOUBLE
};

enum TunaideOpponents {
    TUNAIDE_OPPONENTS_GCN_VS_GBA,
    TUNAIDE_OPPONENTS_GBA_VS_GBA,
    TUNAIDE_OPPONENTS_GCN_GBA_VS_GBA_GBA,
    TUNAIDE_OPPONENTS_GBA_GBA_VS_GBA_GBA,
    TUNAIDE_OPPONENTS_COUNT
};

enum Tunaide01Page {
    TUNAIDE01_NO_PAGE = -1,
    TUNAIDE01_OPPONENTS_PAGE,
    TUNAIDE01_BATTLE_STYLE_PAGE,
    TUNAIDE01_FIELD_PAGE,
    TUNAIDE01_RULE_PAGE,
    TUNAIDE01_BACK_PAGE,
    TUNAIDE01_ENTER_PAGE,
    TUNAIDE01_PAGE_COUNT
};

enum TunaideArena {
    TUNAIDE_ARENA_PYRITE,
    TUNAIDE_ARENA_REALGAM,
    TUNAIDE_ARENA_MT_BATTLE,
    TUNAIDE_ARENA_ROCK,
    TUNAIDE_ARENA_OASIS,
    TUNAIDE_ARENA_CAVE,
    TUNAIDE_ARENA_RANDOM,
    TUNAIDE_ARENA_COUNT
};

static const int TUNAIDE_ARENA_PLAYABLE_COUNT = TUNAIDE_ARENA_RANDOM;

enum TunaideRule {
    TUNAIDE_RULE_ANYTHING_GOES,
    TUNAIDE_RULE_LEVEL_50,
    TUNAIDE_RULE_LEVEL_100,
    TUNAIDE_RULE_EDIT_1,
    TUNAIDE_RULE_EDIT_2,
    TUNAIDE_RULE_EDIT_3,
    TUNAIDE_RULE_COUNT
};

enum TunaideRuleSelection {
    TUNAIDE_RULE_SELECT_ADOPT,
    TUNAIDE_RULE_SELECT_EDITING,
    TUNAIDE_RULE_SELECT_CONFIRMED
};

enum TunaideEntryDecision {
    TUNAIDE_ENTRY_PENDING,
    TUNAIDE_ENTRY_CONFIRMED,
    TUNAIDE_ENTRY_CANCELLED
};

enum VsBattleKind {
    VS_BATTLE_CPU,
    VS_BATTLE_TWO_PLAYER,
    VS_BATTLE_BACK,
    VS_BATTLE_KIND_COUNT
};

enum VsRank {
    VS_RANK_ULTIMATE,
    VS_RANK_HARD,
    VS_RANK_NORMAL,
    VS_RANK_EASY,
    VS_RANK_CANCEL,
    VS_RANK_COUNT
};

enum CBNameEntryMode {
    CB_NAME_ENTRY_CPU,
    CB_NAME_ENTRY_SHARED_CONTROLLER,
    CB_NAME_ENTRY_SECOND_CONTROLLER
};

// Trainer records entered through the link-battle menus.
struct _MENUCBTRAINER {
    _MENUCBTRAINER() {}

    u16 mDataId;
    u16 mPlayerID;
    HeroHomePlace mHomePlace;
    s32 mEntryList[6];
    s32 mEntryCount;
    s32 mControlerID;
    s32 mVersusBattleId;
    Hero mHero;
    Hero mBattleHero;
    u16 mVsTrainerIndex;
    u8 _131E[2];
};

enum MenuCBEntryCondition {
    MENU_CB_ENTRY_CONDITION_ANY = -1,
    MENU_CB_ENTRY_LEGEND_POKEMON,
    MENU_CB_ENTRY_DUPLICATE_SPECIES,
    MENU_CB_ENTRY_LEVEL_BELOW_MINIMUM,
    MENU_CB_ENTRY_LEVEL_ABOVE_MAXIMUM,
    MENU_CB_ENTRY_SHADOW_POKEMON,
    MENU_CB_ENTRY_EGG_OR_INVALID_POKEMON,
    MENU_CB_ENTRY_INVALID_MOVE,
    MENU_CB_ENTRY_ILLEGAL_POKEMON,
    MENU_CB_ENTRY_HELD_ITEM_NOT_ALLOWED,
    MENU_CB_ENTRY_PROHIBITED_ITEM,
    MENU_CB_ENTRY_DUPLICATE_HELD_ITEM,
    MENU_CB_ENTRY_ILLEGAL_HELD_ITEM,
    MENU_CB_ENTRY_PARTY_LEVEL_SUM_EXCEEDED,
    MENU_CB_ENTRY_INSUFFICIENT_POKEMON,
    MENU_CB_ENTRY_INVALID_POKEMON,
};

/* Entry restrictions for one Pokemon. Only the first failed check is reported. */
#pragma push
#pragma cpp_extensions on
typedef union MenuCBEntrySlotFlags {
    struct {
        u8 legendPokemon : 1;
        u8 duplicateSpecies : 1;
        u8 levelBelowMinimum : 1;
        u8 levelAboveMaximum : 1;
        u8 shadowPokemon : 1;
        u8 eggOrInvalidPokemon : 1;
        u8 invalidMove : 1;
        u8 illegalPokemon : 1;
        u8 heldItemForbidden : 1;
        u8 heldItemRestricted : 1;
        u8 duplicateHeldItem : 1;
        u8 invalidHeldItem : 1;
        u8 partyLevelSumExceeded : 1;
        u8 insufficientPokemon : 1;
        u8 invalidPokemon : 1;
        u8 unusedFlag : 1;
        u16 pad;
    };
    u32 all;
} MenuCBEntrySlotFlags;
#pragma pop

struct _MENUCBVersusState {
    VsBattleKind mVsBattleKind;
    VsRank mVsRank;
    /* 0xAFDC */ s32 mBattleStartResult;
    /* 0xAFE0 */ s32 selectResult; // result of the battle-result selection dialogue.
    /* 0xAFE4 */ Tunaide01Page mEntryCursor;
    s32 mReserved0[1];
    /* 0xAFEC */ s32 mTeamSelect;
    /* 0xAFF0 */ s32 mSubmenuConfirm; // set while the entry submenu asks a yes/no question.
    /* 0xAFF4 */ TunaideOpponents mTunaideOpponents;
    /* 0xAFF8 */ TunaideBattleStyle mTunaideBattleStyle;
    union {
        s32 battleStageMode;
        TunaideArena tunaideSelect;
    } mStageMode;
    TunaideArena tunaideSelectPrev;
    TunaideRule mRuleNo;
    /* 0xB008 */ s32 error00Cursor;
    /* 0xB00C */ s32 error01SelectedItem;
    /* 0xB010 */ s32 ruleExitRequest; // 1 = back out, 2 = leave from the rule row.
    /* 0xB014 */ s32 mRuleRowSelect[7]; // selections of the seven rule rows.
    /* 0xB030 */ s32 standardRuleButton;
    /* 0xB034 */ s32 savedRuleButton;
    s32 mReserved1[7];
};

struct _MENUCBMenuResult {
    /* 0xB054 */ s32 mVsModeCancel;
    /* 0xB058 */ s32 mVsSelectCancel;
    /* 0xB05C */ s32 mBattleStartCancel;
    /* 0xB060 */ s32 confirmationComplete; // confirmation callback has finished.
    /* 0xB064 */ TunaideEntryDecision mEntryDecision;
    /* 0xB068 */ s32 mTunaide02Cancel;
    /* 0xB06C */ s32 mTeamSelectCancel;
    /* 0xB070 */ s32 mGCEntryCancel;
    TunaideOpponents mSavedTunaideOpponents;
    TunaideBattleStyle mSavedTunaideBattleStyle;
    TunaideArena mSavedTunaideArena;
    s32 mReserved0;
    TunaideRule mSavedTunaideRule;
    /* 0xB088 */ s32 error00Confirmed;
    /* 0xB08C */ s32 error01Confirmed;
    /* 0xB090 */ s32 ruleResult; // 0 while editing, 1 saved, 2 drop the edits.
    /* 0xB094 */ s32 mRuleRowSelectPrev[7]; // selections before the current edit.
    /* 0xB0B0 */ s32 standardRuleRequest;
    /* 0xB0B4 */ s32 savedRuleRequest;
    s32 mReserved1[7];
};

struct _MENUCBEntryState {
    /* 0xB0D4 */ s32 mTunaide02TempBuff;
    /* 0xB0D8 */ s32 entryNo; // entry the entry screens work on.
    /* 0xB0DC */ s32 error00LastCursor;
    /* 0xB0E0 */ CBNameEntryMode nameEntryMode;
    /* 0xB0E4 */ s32 error01LastItem;
    /* 0xB0E8 */ int page2D; // 2D Pokemon page of battle mode 1.
    /* 0xB0EC */ s32 page2DSub; // 2D Pokemon page of battle mode 2.
    /* 0xB0F0 */ s32 battleMode2D; // battle mode the 2D Pokemon pages are laid out for.
    /* 0xB0F4 */ s32 mSubmenuRunning;
    /* 0xB0F8 */ s32 pokeSelect; // Pokemon list selection (item 0x1E..0x23).
    /* 0xB0FC */ s32 dispState; // display state handed to the menus.
    /* 0xB100 */ s32 selectCount; // number of flagged entry slots.
    /* 0xB104 */ s32 mAbortRequest; // abort request of the entry screen.
    /* 0xB108 */ s32 mEntryState; // state of the entry screen.
    /* 0xB10C */ TunaideRuleSelection mRuleSelect;
    /* 0xB110 */ s32 confirmationInputDelay;
    /* 0xB114 */ s32 tunaideSlide;
    /* 0xB118 */ s32 mRuleCursor; // row the rule and port windows' cursor is on.
    /* 0xB11C */ u32 selectedValue; // entry menuCB_RuleDispColorChenge compares.
    s32 mReserved0[1];
    /* 0xB124 */ s32 mRuleCursorPrev; // row that cursor just left; -1 while no row
                                  // transition is pending.
    /* 0xB128 */ u32 mRuleCursorPrevColor; // colour that row is drawn in.
    /* 0xB12C */ u32 mRuleCursorColor; // colour the cursor row is drawn in.
    /* 0xB130 */ s32 ruleListScrollStep;
    /* 0xB134 */ s32 ruleListScrollY;
    /* 0xB138 */ u32 savedColor; // window colour menuCB_AlphaGet stored.
    /* 0xB13C */ s32 mFlashSpriteFrames;
    /* 0xB140 */ s32 flashStart;
    /* 0xB144 */ Tunaide01Page mEntryCursorPrev;
    /* 0xB148 */ u32 mEntryCursorPrevColor; // colour that row is drawn in.
    /* 0xB14C */ u32 mEntryCursorColor; // colour the cursor row is drawn in.
    /* 0xB150 */ s32 pageScrollVelocity; // pixels per update; zero when not scrolling.
    /* 0xB154 */ s32 outgoingPageScrollOffset;
    /* 0xB158 */ s32 incomingPageScrollOffset;
    /* 0xB15C */ s32 previousBattleMode2D; // outgoing page contents during scrolling.
    /* 0xB160 */ s32 previousPage2D;
    /* 0xB164 */ s32 previousPage2DSub;
    /* 0xB168 */ s32 gbaConnectMode;
    /* 0xB16C */ s32 gbaConnectPort; // controller port being linked, -1 for none.
    /* 0xB170 */ s32 flashStartVS;
    /* 0xB174 */ s32 flashEndVS;
    /* 0xB178 */ s32 flashStartWinLose;
    /* 0xB17C */ s32 mVsSelectMenuReopen;
    /* 0xB180 */ s32 hpRecoverySound;
    /* 0xB184 */ s32 skipBattleEffect;
    s32 mReserved1[3];
};

struct _MENUCBGbaState {
    /* 0xB194 */ s32 mGbaDisconnected; // GBA link dropped while the menu was open.
    /* 0xB198 */ s32 mTeamSelectGbaDisconnected;
    /* 0xB19C */ s32 battleDisconnected;
    /* 0xB1A0 */ s32 mPlayerLeftEntry; // set once a player left the entry.
    s32 mReserved0[12];
};

struct _MENUCBWORK {
    /* 0x0000 */ s32 battleResult;
    /* 0x0004 */ s32 connectMode; // GBA connect-battle flow variant; menuCBBios_InitContext
                                 // opens menu 0xA4 for 1 and 0xA9 otherwise.
    /* 0x0008 */ s32 battleMode; // battle mode the connect-battle menus run in.
    /* 0x000C */ s32 ruleId; // rule set the colosseum screens act on.
    /* 0x0010 */ s32 mVsStage;
    /* 0x0014 */ s32 mStartMenuType; // menu the battle starts in (3 or 4).
    /* 0x0018 */ _MENUCBTRAINER mTrainer[4]; // trainer record of each controller port.
    /* 0x4C98 */ _MENUCBTRAINER mTrainerImmediately[4]; // "fight immediately" records.
    /* 0x9918 */ FightRuleData mRulesetData[6]; // colosseum rule table, mirror of the save table.
    /* 0x9C78 */ FightRuleData *mEntryRule; // regulation record the entry screens show.
    /* 0x9C7C */ u32 mVsBgmIndex;
    /* 0x9C80 */ s32 mReserved0;
    /* 0x9C84 */ MenuCBEntrySlotFlags entryFlags[4][6];
    /* 0x9CE4 */ Hero mHeroBackup;
    /* 0xA65C */ Hero mHero; // hero snapshot the entry screens work on.
    /* 0xAFD4 */ union {
        _MENUCBVersusState mVersus;
        s32 mVersusWords[CB_MENU_RESULT_WORDS];
    };
    /* 0xB054 */ union {
        _MENUCBMenuResult mMenuResult;
        s32 mMenuResultWords[CB_MENU_RESULT_WORDS];
    };
    /* 0xB0D4 */ union {
        _MENUCBEntryState mEntry;
        s32 mEntryWords[CB_MENU_ENTRY_WORDS];
    };
    /* 0xB194 */ union {
        _MENUCBGbaState mGba;
        s32 mGbaWords[CB_MENU_GBA_WORDS];
    };
    /* 0xB1D4 */ s32 dstBank; // bank/index a party copy is taken from.
    /* 0xB1D8 */ s32 dstIndex;
    /* 0xB1DC */ u32 pokeMsgID; // message menuCBGCEntry_ErrorDisp selected.
    /* 0xB1E0 */ u32 mSlotNo; // 1-based number of the entry slot a message reports.
    /* 0xB1E4 */ s16 battleStartWait;
    /* 0xB1E6 */ u8 _B1E6[2];
    /* 0xB1E8 */ f32 hpAfterBattle[4][6];
    /* 0xB248 */ f32 hpDisplay[4][6];
    /* 0xB2A8 */ f32 hpMaximum[4][6];
    /* 0xB308 */ f32 hpRecoveryStep[4][6];
    /* 0xB368 */ f32 faintMarkScale[4][6];
    /* 0xB3C8 */ f32 faintMarkScaleStep[4][6];
    /* 0xB428 */ s16 mPartySlotX[4][6]; // x the slot's face sprite was placed at, one
                                  // per port and slot.

    /* 0xB458 */ s16 mPartySlotValue[4][6]; // party slot values of the four ports.
    /* 0xB488 */ s8 mPartySlotFlag[4][6]; // party slot flags of the four ports,
                                  // one byte per slot.
    /* 0xB4A0 */ u8 pageWrap; // set while the 2D list wraps around.
    /* 0xB4A1 */ s8 mVsHeroNameIndex;
    /* 0xB4A2 */ u16 mVsHeroName[8];
    /* 0xB4B2 */ u8 _B4B2[0xB524 - 0xB4B2];
    /* 0xB524 */ Pokemon *reliveDancers[9][4]; // Relive hall stage dancers.
    /* 0xB5B4 */ u8 _B5B4[0xB5F4 - 0xB5B4];
};

struct _TOOL_SAVEDATA {
    FightRuleData mRule[6];
    u8 mDirty;
    u8 _361[3];
};

extern _MENUCBWORK _CB;
extern _MENUCBWORK *pGCB;
extern u8 menuCBBiosContextLocked;
extern u32 toolbattle_mode_flag;
extern const s32 staControlerMap[4];

extern "C" {
void menuCB_SetToolBattleModeFlag(u32 flag);
s32 menuCB_GetToolBattleModeFlag(void);
s32 menuCB_GetBattleController2P(void);
u16 *menuCB_RuleTitleNameGet(s32 ruleId);
u16 menuCBTrainerBios_GetPlayerID(_MENUCBTRAINER *trainer);
void menuCBTrainerBios_SetHomePlace(_MENUCBTRAINER *trainer, HeroHomePlace homePlace);
HeroHomePlace menuCBTrainerBios_GetHomePlace(_MENUCBTRAINER *trainer);
void menuCBBios_CopyTrainer(_MENUCBTRAINER *dst, const _MENUCBTRAINER *src);
s32 menuCBTrainerBios_GetControlerID(_MENUCBTRAINER *trainer);
void menuCBTrainerBios_SetControlerID(_MENUCBTRAINER *trainer, s32 controlerID);
void menuCBBios_InitVersusTrainer(_MENUCBTRAINER *trainer, Hero *hero);
void menuCBBios_InitTrainerFromHero(_MENUCBTRAINER *trainer, Hero *hero, u16 dataId);
void menuCBBios_InitTrainerFromDataID(_MENUCBTRAINER *trainer, u16 dataId, u16 battleId);
void menuCBBios_ClearTrainer(_MENUCBTRAINER *trainer);
void menuCBBios_InitTrainer(_MENUCBTRAINER *trainer, u16 dataId);
HeroHomePlace menuCBBios_FightTrainerDataIDToHomePlace(u16 dataId);
_MENUCBTRAINER *menuCBBios_GetTrainerFromVersusBattleID(s32 battleId);
s32 menuCBBios_GetToolBattleTrainerKind(void);
Hero *menuCBBios_GetRegisteredHero(void);
_MENUCBTRAINER *menuCBBios_GetTrainer(s32 controllerId);
_MENUCBTRAINER *menuCBBios_GetTrainerOrgImmediately(s32 index);
_MENUCBTRAINER *menuCBBios_GetTrainerImmediately(s32 index);
Hero *menuCBBios_GetHeroImmediately(s32 index);
s32 menuCBBios_ControlerIDtoPortID(s32 controllerId);
s32 menuCBBios_PortIDtoControlerID(s32 portID);
u32 menuCBBios_ParticipationPokemonMax(void);
s32 menuCBBios_CurrentRuleType(void);
FightRuleData *menuCBBios_CurrentRule(void);
FightRuleData *menuCBBios_GetRule(s32 ruleId);
void menuCBBios_RuleConstRuleSet(void);
void menuCBBios_RuleEditSaveON(u8 set);
void menuCBBios_CurrentlyWorkingToolBattleSet(u8 dirty);
u8 menuCBBios_CurrentlyWorkingToolBattle(void);
_MENUCBWORK *menuCBBios_WorkContext(void);
void menuCBBios_InitContext(_MENUCBWORK *work);
void menuCB_RULE_INIT(_TOOL_SAVEDATA *rules);
u8 menuCBBios_ContextIsLocked(void);
void menuCBBios_UnlockContext(void);
void menuCBBios_LockContext(void);

const FightRuleData *menuCBRule_GetDefaultRuleData(s32 index);
u16 menuCBRule_RegulationItemID(s32 index);
u8 menuCBRule_DEOKISISUCamouflage(void);
void menuCBRule_ErrorFlagSetPokemonGetTiming(Hero *hero, Pokemon *pokemon, s32 index);
void menuCBRule_GetTaikaiFieldFirstDraw(Hero *hero);
void menuCBRule_ErrorFlagSetItemGetTiming(Hero *hero, Pokemon *pokemon, s32 slot);
void menuCBEntrySlotConditionsBuildAll(Hero *hero, s32 entry);
void menuCBEntrySlotFlagsClear(s32 entry, s32 slot);
u8 menuCBEntrySlotConditionGet(s32 slot, MenuCBEntryCondition condition);
}

void _menuCBBios_RecoverAllPokemons(Hero *hero);
void menuCBBios_InitContextAtFirst(_MENUCBWORK *work, _TOOL_SAVEDATA *rules);


#endif
