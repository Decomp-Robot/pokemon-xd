#include <CAnt.h>
#include <GSmsg.h>
#include <gbaCommand.h>
#include <menu.h>
#include <menuCBCommon.h>
#include <menuCB_externDB.h>
#include <menuCB_Sub1.h>
#include <menuCBBios.h>
#include <menuCBBattleStart.h>
#include <menuCBPokemonEntry.h>
#include <menuGBA.h>
#include <menuIds.h>
#include <menuItemBios.h>
#include <menuSpriteBios.h>
#include <menuSub.h>
#include <messageIds.h>
#include <pause.h>
#include <toolentry.h>
#include <winSprite.h>
#include <window.h>

struct FIELD_ANIME_PANEL {
    s16 mX;
    s16 mY;
    s16 mWidth;
    s16 mHeight;
    u32 mColor;
    u16 mSpriteID;
    s16 mSpriteX;
    s16 mSpriteY;
    u32 mFlags;
};

// Slide work of the tunaide disp callbacks: the panel the field moved to, and
// the one it is pushing out of the window.
struct FIELD_ANIME_WORK {
    FIELD_ANIME_PANEL mPanel;
    FIELD_ANIME_PANEL mOutgoing;
};

FIELD_ANIME_WORK field_anime;


enum FieldSlideState {
    FIELD_SLIDE_IDLE = 0,
    FIELD_SLIDE_FROM_TOP_START = 1,
    FIELD_SLIDE_FROM_TOP = 2,
    FIELD_SLIDE_FROM_BOTTOM_START = 3,
    FIELD_SLIDE_FROM_BOTTOM = 4
};

enum {
    TUNAIDE_FIELD_ITEM = 675,
    TUNAIDE_FIELD_OUTGOING_ITEM = 728,
    TUNAIDE_FIELD_INCOMING_ITEM = 729,
    TUNAIDE_FIELD_NEXT_ARROW_ITEM = 673,
    TUNAIDE_FIELD_PREVIOUS_ARROW_ITEM = 674,
    TUNAIDE_CURSOR_ITEM_FIRST = 1005,
    TUNAIDE_CURSOR_ITEM_SECOND = 1006,
    TUNAIDE_CURSOR_ITEM_THIRD = 1007
};


enum BattleBeforeAfterItem {
    BA_AFTER_FACE_TRAINER_0_SLOT_0 = 255,
    BA_AFTER_FACE_TRAINER_0_SLOT_1 = 256,
    BA_AFTER_FACE_TRAINER_0_SLOT_2 = 257,
    BA_AFTER_FACE_TRAINER_0_SLOT_3 = 258,
    BA_AFTER_FACE_TRAINER_0_SLOT_4 = 259,
    BA_AFTER_FACE_TRAINER_0_SLOT_5 = 260,
    BA_AFTER_FACE_TRAINER_1_SLOT_0 = 692,
    BA_AFTER_FACE_TRAINER_1_SLOT_1 = 693,
    BA_AFTER_FACE_TRAINER_1_SLOT_2 = 694,
    BA_AFTER_FACE_TRAINER_1_SLOT_3 = 695,
    BA_AFTER_FACE_TRAINER_1_SLOT_4 = 696,
    BA_AFTER_FACE_TRAINER_1_SLOT_5 = 697,
    BA_AFTER_FACE_TRAINER_2_SLOT_0 = 698,
    BA_AFTER_FACE_TRAINER_2_SLOT_1 = 699,
    BA_AFTER_FACE_TRAINER_2_SLOT_2 = 700,
    BA_AFTER_FACE_TRAINER_2_SLOT_3 = 701,
    BA_AFTER_FACE_TRAINER_2_SLOT_4 = 702,
    BA_AFTER_FACE_TRAINER_2_SLOT_5 = 703,
    BA_AFTER_FACE_TRAINER_3_SLOT_0 = 704,
    BA_AFTER_FACE_TRAINER_3_SLOT_1 = 705,
    BA_AFTER_FACE_TRAINER_3_SLOT_2 = 706,
    BA_AFTER_FACE_TRAINER_3_SLOT_3 = 707,
    BA_AFTER_FACE_TRAINER_3_SLOT_4 = 708,
    BA_AFTER_FACE_TRAINER_3_SLOT_5 = 709,
    BA_BEFORE_FACE_TRAINER_0_SLOT_0 = 686,
    BA_BEFORE_FACE_TRAINER_0_SLOT_1 = 687,
    BA_BEFORE_FACE_TRAINER_0_SLOT_2 = 688,
    BA_BEFORE_FACE_TRAINER_0_SLOT_3 = 689,
    BA_BEFORE_FACE_TRAINER_0_SLOT_4 = 690,
    BA_BEFORE_FACE_TRAINER_0_SLOT_5 = 691,
    BA_BEFORE_FACE_TRAINER_1_SLOT_0 = 267,
    BA_BEFORE_FACE_TRAINER_1_SLOT_1 = 268,
    BA_BEFORE_FACE_TRAINER_1_SLOT_2 = 269,
    BA_BEFORE_FACE_TRAINER_1_SLOT_3 = 270,
    BA_BEFORE_FACE_TRAINER_1_SLOT_4 = 271,
    BA_BEFORE_FACE_TRAINER_1_SLOT_5 = 272,
    BA_BEFORE_FACE_TRAINER_2_SLOT_0 = 279,
    BA_BEFORE_FACE_TRAINER_2_SLOT_1 = 280,
    BA_BEFORE_FACE_TRAINER_2_SLOT_2 = 281,
    BA_BEFORE_FACE_TRAINER_2_SLOT_3 = 282,
    BA_BEFORE_FACE_TRAINER_2_SLOT_4 = 283,
    BA_BEFORE_FACE_TRAINER_2_SLOT_5 = 284,
    BA_BEFORE_FACE_TRAINER_3_SLOT_0 = 291,
    BA_BEFORE_FACE_TRAINER_3_SLOT_1 = 292,
    BA_BEFORE_FACE_TRAINER_3_SLOT_2 = 293,
    BA_BEFORE_FACE_TRAINER_3_SLOT_3 = 294,
    BA_BEFORE_FACE_TRAINER_3_SLOT_4 = 295,
    BA_BEFORE_FACE_TRAINER_3_SLOT_5 = 296,
    BA_PLAYER_NAME_TRAINER_3 = 334,
    BA_PLAYER_NAME_TRAINER_2 = 333,
    BA_PLAYER_NAME_TRAINER_1 = 332,
    BA_PLAYER_NAME_TRAINER_0 = 331,
    BA_FAINT_MARK_TRAINER_3_SLOT_0 = 303,
    BA_FAINT_MARK_TRAINER_3_SLOT_1 = 304,
    BA_FAINT_MARK_TRAINER_3_SLOT_2 = 305,
    BA_FAINT_MARK_TRAINER_3_SLOT_3 = 306,
    BA_FAINT_MARK_TRAINER_3_SLOT_4 = 307,
    BA_FAINT_MARK_TRAINER_3_SLOT_5 = 308,
    BA_FAINT_MARK_TRAINER_2_SLOT_0 = 309,
    BA_FAINT_MARK_TRAINER_2_SLOT_1 = 310,
    BA_FAINT_MARK_TRAINER_2_SLOT_2 = 311,
    BA_FAINT_MARK_TRAINER_2_SLOT_3 = 312,
    BA_FAINT_MARK_TRAINER_2_SLOT_4 = 313,
    BA_FAINT_MARK_TRAINER_2_SLOT_5 = 314,
    BA_FAINT_MARK_TRAINER_1_SLOT_0 = 315,
    BA_FAINT_MARK_TRAINER_1_SLOT_1 = 316,
    BA_FAINT_MARK_TRAINER_1_SLOT_2 = 317,
    BA_FAINT_MARK_TRAINER_1_SLOT_3 = 318,
    BA_FAINT_MARK_TRAINER_1_SLOT_4 = 319,
    BA_FAINT_MARK_TRAINER_1_SLOT_5 = 320,
    BA_FAINT_MARK_TRAINER_0_SLOT_0 = 321,
    BA_FAINT_MARK_TRAINER_0_SLOT_1 = 322,
    BA_FAINT_MARK_TRAINER_0_SLOT_2 = 323,
    BA_FAINT_MARK_TRAINER_0_SLOT_3 = 324,
    BA_FAINT_MARK_TRAINER_0_SLOT_4 = 325,
    BA_FAINT_MARK_TRAINER_0_SLOT_5 = 326,
    BA_TRAINER_FACE_TRAINER_3 = 328,
    BA_TRAINER_FACE_TRAINER_2 = 327,
    BA_TRAINER_FACE_TRAINER_1 = 329,
    BA_TRAINER_FACE_TRAINER_0 = 330,
    BA_FACE_PANEL_TRAINER_0_SLOT_0 = 261,
    BA_FACE_PANEL_TRAINER_0_SLOT_1 = 262,
    BA_FACE_PANEL_TRAINER_0_SLOT_2 = 263,
    BA_FACE_PANEL_TRAINER_0_SLOT_3 = 264,
    BA_FACE_PANEL_TRAINER_0_SLOT_4 = 265,
    BA_FACE_PANEL_TRAINER_0_SLOT_5 = 266,
    BA_FACE_PANEL_TRAINER_1_SLOT_0 = 273,
    BA_FACE_PANEL_TRAINER_1_SLOT_1 = 274,
    BA_FACE_PANEL_TRAINER_1_SLOT_2 = 275,
    BA_FACE_PANEL_TRAINER_1_SLOT_3 = 276,
    BA_FACE_PANEL_TRAINER_1_SLOT_4 = 277,
    BA_FACE_PANEL_TRAINER_1_SLOT_5 = 278,
    BA_FACE_PANEL_TRAINER_2_SLOT_0 = 285,
    BA_FACE_PANEL_TRAINER_2_SLOT_1 = 286,
    BA_FACE_PANEL_TRAINER_2_SLOT_2 = 287,
    BA_FACE_PANEL_TRAINER_2_SLOT_3 = 288,
    BA_FACE_PANEL_TRAINER_2_SLOT_4 = 289,
    BA_FACE_PANEL_TRAINER_2_SLOT_5 = 290,
    BA_FACE_PANEL_TRAINER_3_SLOT_0 = 297,
    BA_FACE_PANEL_TRAINER_3_SLOT_1 = 298,
    BA_FACE_PANEL_TRAINER_3_SLOT_2 = 299,
    BA_FACE_PANEL_TRAINER_3_SLOT_3 = 300,
    BA_FACE_PANEL_TRAINER_3_SLOT_4 = 301,
    BA_FACE_PANEL_TRAINER_3_SLOT_5 = 302,
    BA_HP_BAR_TRAINER_0_SLOT_0 = 468,
    BA_HP_BAR_TRAINER_0_SLOT_1 = 469,
    BA_HP_BAR_TRAINER_0_SLOT_2 = 470,
    BA_HP_BAR_TRAINER_0_SLOT_3 = 471,
    BA_HP_BAR_TRAINER_0_SLOT_4 = 472,
    BA_HP_BAR_TRAINER_0_SLOT_5 = 473,
    BA_HP_BAR_TRAINER_1_SLOT_0 = 474,
    BA_HP_BAR_TRAINER_1_SLOT_1 = 475,
    BA_HP_BAR_TRAINER_1_SLOT_2 = 476,
    BA_HP_BAR_TRAINER_1_SLOT_3 = 477,
    BA_HP_BAR_TRAINER_1_SLOT_4 = 478,
    BA_HP_BAR_TRAINER_1_SLOT_5 = 479,
    BA_HP_BAR_TRAINER_2_SLOT_0 = 480,
    BA_HP_BAR_TRAINER_2_SLOT_1 = 481,
    BA_HP_BAR_TRAINER_2_SLOT_2 = 482,
    BA_HP_BAR_TRAINER_2_SLOT_3 = 483,
    BA_HP_BAR_TRAINER_2_SLOT_4 = 484,
    BA_HP_BAR_TRAINER_2_SLOT_5 = 485,
    BA_HP_BAR_TRAINER_3_SLOT_0 = 486,
    BA_HP_BAR_TRAINER_3_SLOT_1 = 487,
    BA_HP_BAR_TRAINER_3_SLOT_2 = 488,
    BA_HP_BAR_TRAINER_3_SLOT_3 = 489,
    BA_HP_BAR_TRAINER_3_SLOT_4 = 490,
    BA_HP_BAR_TRAINER_3_SLOT_5 = 491,
    BA_XP_TRAINER_0 = 682,
    BA_XP_TRAINER_1 = 683,
    BA_XP_TRAINER_2 = 684,
    BA_XP_TRAINER_3 = 685,
};

enum GBAConnectMenuItem {
    GBACONNECT_PORT1_FRAME = 222,
    GBACONNECT_PORT3_FRAME = 224,
    GBACONNECT_PORT4_FRAME = 225,
    GBACONNECT_PORT1_LABEL = 226,
    GBACONNECT_PORT3_LABEL = 228,
    GBACONNECT_PORT4_LABEL = 229,
    GBACONNECT_PORT1_ICON = 230,
    GBACONNECT_PORT2_ICON = 231,
    GBACONNECT_PORT3_ICON = 232,
    GBACONNECT_PORT4_ICON = 233,
    GBACONNECT_PORT1_CABLE = 234,
    GBACONNECT_PORT3_CABLE = 236,
    GBACONNECT_PORT4_CABLE = 237,
    GBACONNECT_SAVE_0 = 238,
    GBACONNECT_SAVE_1 = 239,
    GBACONNECT_SAVE_2 = 240,
    GBACONNECT_PORT1_OK = 241,
    GBACONNECT_PORT2_OK = 242,
    GBACONNECT_PORT3_OK = 243,
    GBACONNECT_PORT4_OK = 244,
    GBACONNECT_PORT1_NG = 245,
    GBACONNECT_PORT2_NG = 246,
    GBACONNECT_PORT3_NG = 247,
    GBACONNECT_PORT4_NG = 248,
    GBACONNECT_MESSAGE_0 = 251,
    GBACONNECT_MESSAGE_1 = 252,
    GBACONNECT_MESSAGE_2 = 253
};

enum Tunaide03SpriteItemID {
    ITEM_TRAINER_FACE_0_A = 1531,
    ITEM_TRAINER_FACE_1_A = 1532,
    ITEM_TRAINER_FACE_2_A = 1540,
    ITEM_TRAINER_FACE_3_A = 1541,
    ITEM_TRAINER_FACE_0_B = 1549,
    ITEM_TRAINER_FACE_2_B = 1550,
    ITEM_TRAINER_FACE_1_B = 1558,
    ITEM_TRAINER_FACE_3_B = 1559,
    ITEM_TRAINER_FACE_0_C = 1567,
    ITEM_TRAINER_FACE_3_C = 1568,
    ITEM_TRAINER_FACE_1_C = 1576,
    ITEM_TRAINER_FACE_2_C = 1577,
    ITEM_TEAM_LAYOUT_0_A = 1581,
    ITEM_TEAM_LAYOUT_0_B = 1582,
    ITEM_TEAM_LAYOUT_0_C = 1583,
    ITEM_TEAM_LAYOUT_0_D = 1584,
    ITEM_TEAM_LAYOUT_1_A = 1585,
    ITEM_TEAM_LAYOUT_1_B = 1586,
    ITEM_TEAM_LAYOUT_1_C = 1587,
    ITEM_TEAM_LAYOUT_1_D = 1588,
    ITEM_TEAM_LAYOUT_2_A = 1589,
    ITEM_TEAM_LAYOUT_2_B = 1590,
    ITEM_TEAM_LAYOUT_2_C = 1591,
    ITEM_TEAM_LAYOUT_2_D = 1592,
    ITEM_TEAM_LAYOUT_3 = 1593,
    ITEM_TRAINER_NAME_0_A = 1598,
    ITEM_TRAINER_NAME_1_A = 1599,
    ITEM_TRAINER_NAME_2_A = 1600,
    ITEM_TRAINER_NAME_3_A = 1601,
    ITEM_TRAINER_NAME_0_B = 1602,
    ITEM_TRAINER_NAME_2_B = 1603,
    ITEM_TRAINER_NAME_1_B = 1604,
    ITEM_TRAINER_NAME_3_B = 1605,
    ITEM_TRAINER_NAME_0_C = 1606,
    ITEM_TRAINER_NAME_3_C = 1607,
    ITEM_TRAINER_NAME_1_C = 1608,
    ITEM_TRAINER_NAME_2_C = 1609,
    ITEM_TEAM_GUIDE = 1597,
    ITEM_MESSAGE = 1610
};

enum RuleMenuItem {
    RULE_SECOND_OPTION_CHECK_0 = 987,
    RULE_SECOND_OPTION_CHECK_1 = 988,
    RULE_SECOND_OPTION_CHECK_2 = 989,
    RULE_SECOND_OPTION_CHECK_3 = 990,
    RULE_SECOND_OPTION_CHECK_4 = 991,
    RULE_SECOND_OPTION_CHECK_5 = 992,
    RULE_FIRST_OPTION_CHECK_0 = 993,
    RULE_FIRST_OPTION_CHECK_1 = 994,
    RULE_FIRST_OPTION_CHECK_2 = 995,
    RULE_FIRST_OPTION_CHECK_3 = 996,
    RULE_FIRST_OPTION_CHECK_4 = 997,
    RULE_FIRST_OPTION_CHECK_5 = 998,
    RULE_TRAINER_NAME_0 = 999,
    RULE_TRAINER_NAME_1 = 1000,
    RULE_TRAINER_NAME_2 = 1001,
    RULE_TRAINER_NAME_3 = 1002,
    RULE_TRAINER_NAME_4 = 1003,
    RULE_TRAINER_NAME_5 = 1004
};

enum {
    MENU_ID_CB_ERROR01 = 167, // per-slot error detail window opened from error00
};

enum { ERROR00_CURSOR_OK = 6 };

enum { ERROR01_COLUMN_ROWS = 7, ERROR01_ITEM_COUNT = 14 };

enum Error00Item {
    ERROR00_ITEM_FACE_0 = 4,
    ERROR00_ITEM_PANEL_0 = 5,
    ERROR00_ITEM_FACE_1 = 6,
    ERROR00_ITEM_PANEL_1 = 7,
    ERROR00_ITEM_FACE_2 = 8,
    ERROR00_ITEM_PANEL_2 = 9,
    ERROR00_ITEM_FACE_3 = 10,
    ERROR00_ITEM_PANEL_3 = 11,
    ERROR00_ITEM_FACE_4 = 12,
    ERROR00_ITEM_PANEL_4 = 13,
    ERROR00_ITEM_FACE_5 = 14,
    ERROR00_ITEM_PANEL_5 = 15,
    ERROR00_ITEM_OK_BUTTON = 16,
    ERROR00_ITEM_OK_CURSOR = 17,
    ERROR00_ITEM_CURSOR_0_A = 18,
    ERROR00_ITEM_CURSOR_0_B = 19,
    ERROR00_ITEM_CURSOR_0_C = 20,
    ERROR00_ITEM_CURSOR_1_A = 21,
    ERROR00_ITEM_CURSOR_1_B = 22,
    ERROR00_ITEM_CURSOR_1_C = 23,
    ERROR00_ITEM_CURSOR_2_A = 24,
    ERROR00_ITEM_CURSOR_2_B = 25,
    ERROR00_ITEM_CURSOR_2_C = 26,
    ERROR00_ITEM_CURSOR_3_A = 27,
    ERROR00_ITEM_CURSOR_3_B = 28,
    ERROR00_ITEM_CURSOR_3_C = 29,
    ERROR00_ITEM_CURSOR_4_A = 30,
    ERROR00_ITEM_CURSOR_4_B = 31,
    ERROR00_ITEM_CURSOR_4_C = 32,
    ERROR00_ITEM_CURSOR_5_A = 33,
    ERROR00_ITEM_CURSOR_5_B = 34,
    ERROR00_ITEM_CURSOR_5_C = 35,
    ERROR00_ITEM_HELD_ITEM_0 = 36,
    ERROR00_ITEM_GUIDE = 37,
    ERROR00_ITEM_HELD_ITEM_1 = 38,
    ERROR00_ITEM_HELD_ITEM_2 = 39,
    ERROR00_ITEM_HELD_ITEM_3 = 40,
    ERROR00_ITEM_HELD_ITEM_5 = 41,
    ERROR00_ITEM_LEVEL_0 = 42,
    ERROR00_ITEM_NAME_0 = 43,
    ERROR00_ITEM_LEVEL_1 = 44,
    ERROR00_ITEM_NAME_1 = 45,
    ERROR00_ITEM_LEVEL_2 = 46,
    ERROR00_ITEM_NAME_2 = 47,
    ERROR00_ITEM_LEVEL_3 = 48,
    ERROR00_ITEM_NAME_3 = 49,
    ERROR00_ITEM_HELD_ITEM_4 = 50,
    ERROR00_ITEM_LEVEL_4 = 51,
    ERROR00_ITEM_NAME_4 = 52,
    ERROR00_ITEM_LEVEL_5 = 53,
    ERROR00_ITEM_NAME_5 = 54,
    ERROR00_ITEM_TITLE = 55,
    ERROR00_ITEM_MARU_WAKU_0 = 56,
    ERROR00_ITEM_MARU_WAKU_1 = 203,
    ERROR00_ITEM_MARU_WAKU_2 = 204,
    ERROR00_ITEM_MARU_WAKU_3 = 205,
    ERROR00_ITEM_MARU_WAKU_4 = 206,
    ERROR00_ITEM_MARU_WAKU_5 = 207,
    ERROR00_ITEM_HIDDEN_0 = 732,
    ERROR00_ITEM_HIDDEN_1 = 733,
    ERROR00_ITEM_HIDDEN_2 = 734,
    ERROR00_ITEM_HIDDEN_3 = 735,
    ERROR00_ITEM_HIDDEN_4 = 736,
    ERROR00_ITEM_HIDDEN_5 = 737,
};

enum Error01Item {
    ERROR01_ITEM_CURSOR = 1244,
    ERROR01_ITEM_RIGHT_COLUMN = 1259,
    ERROR01_ITEM_LEFT_COLUMN = 1260,
    ERROR01_ITEM_TITLE = 1261,
};

enum Tunaide02Item {
    TUNAIDE02_SLOT0_FRAME_0 = 138,
    TUNAIDE02_SLOT0_FRAME_1 = 139,
    TUNAIDE02_SLOT0_FRAME_2 = 140,
    TUNAIDE02_SLOT0_FRAME_3 = 141,
    TUNAIDE02_SLOT0_FRAME_4 = 142,
    TUNAIDE02_SLOT2_FRAME_0 = 148,
    TUNAIDE02_SLOT2_FRAME_1 = 149,
    TUNAIDE02_SLOT2_FRAME_2 = 150,
    TUNAIDE02_SLOT2_FRAME_3 = 151,
    TUNAIDE02_SLOT2_FRAME_4 = 152,
    TUNAIDE02_SLOT3_FRAME_0 = 153,
    TUNAIDE02_SLOT3_FRAME_1 = 154,
    TUNAIDE02_SLOT3_FRAME_2 = 155,
    TUNAIDE02_SLOT3_FRAME_3 = 156,
    TUNAIDE02_SLOT3_FRAME_4 = 157,
    TUNAIDE02_SLOT0_FACE = 158,
    TUNAIDE02_SLOT1_FACE = 159,
    TUNAIDE02_SLOT2_FACE = 160,
    TUNAIDE02_SLOT3_FACE = 161,
    TUNAIDE02_SLOT0_PLATE = 162,
    TUNAIDE02_SLOT2_FRAME_5 = 164,
    TUNAIDE02_SLOT3_FRAME_5 = 165,
    TUNAIDE02_SLOT0_WAIT_0 = 166,
    TUNAIDE02_SLOT0_WAIT_1 = 167,
    TUNAIDE02_SLOT1_WAIT_0 = 168,
    TUNAIDE02_SLOT1_WAIT_1 = 169,
    TUNAIDE02_SLOT2_WAIT_0 = 170,
    TUNAIDE02_SLOT2_WAIT_1 = 171,
    TUNAIDE02_SLOT3_WAIT_0 = 172,
    TUNAIDE02_SLOT3_WAIT_1 = 173,
    TUNAIDE02_SLOT0_FRAME_5 = 174,
    TUNAIDE02_SLOT1_MARK = 175,
    TUNAIDE02_SLOT2_MARK = 176,
    TUNAIDE02_SLOT3_FRAME_6 = 177,
    TUNAIDE02_SLOT0_PROMPT = 178,
    TUNAIDE02_SLOT1_PROMPT = 179,
    TUNAIDE02_SLOT2_PROMPT = 180,
    TUNAIDE02_SLOT3_PROMPT = 181,
    TUNAIDE02_SLOT0_PROMPT_SHADOW = 182,
    TUNAIDE02_SLOT1_PROMPT_SHADOW = 183,
    TUNAIDE02_SLOT2_PROMPT_SHADOW = 184,
    TUNAIDE02_SLOT3_PROMPT_SHADOW = 185,
    TUNAIDE02_SLOT3_HERO_ID = 186,
    TUNAIDE02_SLOT2_HERO_ID = 187,
    TUNAIDE02_SLOT1_HERO_ID = 188,
    TUNAIDE02_SLOT0_HERO_ID = 189,
    TUNAIDE02_SLOT3_HERO_NAME = 190,
    TUNAIDE02_SLOT2_HERO_NAME = 191,
    TUNAIDE02_SLOT1_HERO_NAME = 192,
    TUNAIDE02_SLOT0_HERO_NAME = 193,
    TUNAIDE02_SLOT0_PANEL = 194,
    TUNAIDE02_SLOT1_PANEL = 195,
    TUNAIDE02_SLOT2_PANEL = 196,
    TUNAIDE02_SLOT3_PANEL = 197,
    TUNAIDE02_GUIDE = 198,
    TUNAIDE02_SLOT0_READY = 199,
    TUNAIDE02_SLOT1_READY = 200,
    TUNAIDE02_SLOT2_READY = 201,
    TUNAIDE02_SLOT3_READY = 202,
    TUNAIDE02_SLOT0_EMPTY_0 = 208,
    TUNAIDE02_SLOT0_EMPTY_1 = 209,
    TUNAIDE02_SLOT0_EMPTY_2 = 210,
    TUNAIDE02_SLOT0_START = 730,
    TUNAIDE02_SLOT1_START = 731
};

enum {
    TUNAIDE02_SLOT0_BIT = 1,
    TUNAIDE02_SLOT1_BIT = 2,
    TUNAIDE02_SLOT2_BIT = 4,
    TUNAIDE02_SLOT3_BIT = 8,
    TUNAIDE02_SLOT_ALL = 15
};

enum { TUNAIDE02_BATTLE_MODE_MULTI = 2 };

enum { TUNAIDE02_KEY_START = 0x800 };

extern "C" const u32 tunaideSlotMarkSpriteIDs[] = {527, 526, 525, 524, 523};
static const u32 trainerFaceSpriteIDs[] = {520, 521, 522, 528, 529, 530, 531};
extern const u32 tunaide02_face_sprite[7] = {
    513, 514, 515, 516, 517, 518, 519
};
extern const u32 tunaide_gc_entry_sprite[8] = {
    805, 806, 807, 808, 809, 810, 811, 812
};

extern const u32 field_sprite[7] = {
    679, 681, 680, 678, 677, 676, 727
};
extern "C" const s32 error01MenuItemIds[ERROR01_ITEM_COUNT];
static const u32 tunaide02PlateSpriteIDs[] = {968, 969};
extern "C" const u32 tunaideBattleTypeSummaryMessages[] = {MSG_CB_SINGLE_BATTLE_HELP, MSG_CB_DOUBLE_BATTLE_HELP};
extern "C" const u32 tunaideBattleTypeMessages[] = {MSG_CB_SINGLE_BATTLE, MSG_CB_DOUBLE_BATTLE};
static s16 gbaIconShake[4] = {-1, 0, 1, 0};

// Player slot (1-based) allowed to start once all players have confirmed.
s32 tunaide02_last_kakunin_flag;
s32 _ruleCursol2;

extern "C" void menuCB_BattleBeforeAfter6_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    s32 itemID = sprite->mItemID;

    switch (itemID) {
    case TOOL_ITEM_BA06_PYRITE_NAME:
    case TOOL_ITEM_BA06_PYRITE_COLOSSEUM_SUFFIX:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVsStage == TUNAIDE_ARENA_PYRITE);
        break;

    case TOOL_ITEM_BA06_REALGAM_TOWER_NAME:
    case TOOL_ITEM_BA06_REALGAM_TOWER_COLOSSEUM_SUFFIX:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVsStage == TUNAIDE_ARENA_REALGAM);
        break;

    case TOOL_ITEM_BA06_MT_BATTLE_COLOSSEUM_SUFFIX:
    case TOOL_ITEM_BA06_MT_BATTLE_NAME:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVsStage == TUNAIDE_ARENA_MT_BATTLE);
        break;

    case TOOL_ITEM_BA06_CAVE_NAME:
    case TOOL_ITEM_BA06_CAVE_ARENA_SUFFIX:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVsStage == TUNAIDE_ARENA_CAVE);
        break;

    case TOOL_ITEM_BA06_ROCK_NAME:
    case TOOL_ITEM_BA06_ROCK_ARENA_SUFFIX:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVsStage == TUNAIDE_ARENA_ROCK);
        break;

    case TOOL_ITEM_BA06_OASIS_ARENA_SUFFIX:
    case TOOL_ITEM_BA06_OASIS_NAME:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVsStage == TUNAIDE_ARENA_OASIS);
        break;

    default:
        break;
    }
}

extern "C" void menuTool_BattleBA06_Button(tagWINDOW_WORK *)
{
}

extern "C" void menuTool_BattleBA06_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
}

extern "C" void menuCB_BattleBeforeAfter5_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    s32 itemID = sprite->mItemID;

    switch (itemID) {
    case TOOL_ITEM_BA05_AFTER_FACE_TRAINER_0_SLOT_0:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 0, 0);
        break;

    case TOOL_ITEM_BA05_AFTER_FACE_TRAINER_0_SLOT_1:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 0, 1);
        break;

    case TOOL_ITEM_BA05_AFTER_FACE_TRAINER_0_SLOT_2:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 0, 2);
        break;

    case TOOL_ITEM_BA05_AFTER_FACE_TRAINER_1_SLOT_0:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 1, 0);
        break;

    case TOOL_ITEM_BA05_AFTER_FACE_TRAINER_1_SLOT_1:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 1, 1);
        break;

    case TOOL_ITEM_BA05_AFTER_FACE_TRAINER_1_SLOT_2:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 1, 2);
        break;

    case TOOL_ITEM_BA05_BEFORE_FACE_TRAINER_0_SLOT_0:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 0, 0);
        break;

    case TOOL_ITEM_BA05_BEFORE_FACE_TRAINER_0_SLOT_1:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 0, 1);
        break;

    case TOOL_ITEM_BA05_BEFORE_FACE_TRAINER_0_SLOT_2:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 0, 2);
        break;

    case TOOL_ITEM_BA05_BEFORE_FACE_TRAINER_1_SLOT_0:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 1, 0);
        break;

    case TOOL_ITEM_BA05_BEFORE_FACE_TRAINER_1_SLOT_1:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 1, 1);
        break;

    case TOOL_ITEM_BA05_BEFORE_FACE_TRAINER_1_SLOT_2:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 1, 2);
        break;

    case TOOL_ITEM_BA05_PLAYER_NAME_0:
        menuCBBattleHeroNameDraw(window, sprite, 0);
        break;

    case TOOL_ITEM_BA05_PLAYER_NAME_1:
        menuCBBattleHeroNameDraw(window, sprite, 1);
        break;

    case TOOL_ITEM_BA05_FAINT_MARK_TRAINER_1_SLOT_0:
        menuCBBattleBABatuMark(sprite, 1, 0);
        break;

    case TOOL_ITEM_BA05_FAINT_MARK_TRAINER_1_SLOT_1:
        menuCBBattleBABatuMark(sprite, 1, 1);
        break;

    case TOOL_ITEM_BA05_FAINT_MARK_TRAINER_1_SLOT_2:
        menuCBBattleBABatuMark(sprite, 1, 2);
        break;

    case TOOL_ITEM_BA05_FAINT_MARK_TRAINER_0_SLOT_0:
        menuCBBattleBABatuMark(sprite, 0, 0);
        break;

    case TOOL_ITEM_BA05_FAINT_MARK_TRAINER_0_SLOT_1:
        menuCBBattleBABatuMark(sprite, 0, 1);
        break;

    case TOOL_ITEM_BA05_FAINT_MARK_TRAINER_0_SLOT_2:
        menuCBBattleBABatuMark(sprite, 0, 2);
        break;

    case TOOL_ITEM_BA05_TRAINER_FACE_0:
        menuCBBattleStartDispTrainerFaceSub(window, sprite, 0);
        break;

    case TOOL_ITEM_BA05_TRAINER_FACE_1:
        menuCBBattleStartDispTrainerFaceSub(window, sprite, 1);
        break;

    case TOOL_ITEM_BA05_FACE_PANEL_TRAINER_0_SLOT_0:
        menuCB_BattleBA_FacePanelSet(sprite, 0, 0);
        break;

    case TOOL_ITEM_BA05_FACE_PANEL_TRAINER_0_SLOT_1:
        menuCB_BattleBA_FacePanelSet(sprite, 0, 1);
        break;

    case TOOL_ITEM_BA05_FACE_PANEL_TRAINER_0_SLOT_2:
        menuCB_BattleBA_FacePanelSet(sprite, 0, 2);
        break;

    case TOOL_ITEM_BA05_FACE_PANEL_TRAINER_1_SLOT_0:
        menuCB_BattleBA_FacePanelSet(sprite, 1, 0);
        break;

    case TOOL_ITEM_BA05_FACE_PANEL_TRAINER_1_SLOT_1:
        menuCB_BattleBA_FacePanelSet(sprite, 1, 1);
        break;

    case TOOL_ITEM_BA05_FACE_PANEL_TRAINER_1_SLOT_2:
        menuCB_BattleBA_FacePanelSet(sprite, 1, 2);
        break;

    case TOOL_ITEM_BA05_HP_BAR_TRAINER_0_SLOT_0:
        menuCB_BattleBA_HPBarDispSet(sprite, 0, 0);
        break;

    case TOOL_ITEM_BA05_HP_BAR_TRAINER_0_SLOT_1:
        menuCB_BattleBA_HPBarDispSet(sprite, 0, 1);
        break;

    case TOOL_ITEM_BA05_HP_BAR_TRAINER_0_SLOT_2:
        menuCB_BattleBA_HPBarDispSet(sprite, 0, 2);
        break;

    case TOOL_ITEM_BA05_HP_BAR_TRAINER_1_SLOT_0:
        menuCB_BattleBA_HPBarDispSet(sprite, 1, 0);
        break;

    case TOOL_ITEM_BA05_HP_BAR_TRAINER_1_SLOT_1:
        menuCB_BattleBA_HPBarDispSet(sprite, 1, 1);
        break;

    case TOOL_ITEM_BA05_HP_BAR_TRAINER_1_SLOT_2:
        menuCB_BattleBA_HPBarDispSet(sprite, 1, 2);
        break;

    case TOOL_ITEM_BA05_XP_TRAINER_0:
        menuCB_PrintXP(sprite, 0);
        break;

    case TOOL_ITEM_BA05_XP_TRAINER_1:
        if (_CB.connectMode == MENU_CB_CONNECTION_VS_BATTLE &&
            _CB.mVersus.mVsBattleKind == VS_BATTLE_CPU) {
            menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(tunaideSlotMarkSpriteIDs[4]));
        } else {
            menuCB_PrintXP(sprite, 1);
        }
        break;

    default:
        break;
    }
}

extern "C" void menuTool_BattleBA05_Button(tagWINDOW_WORK *window)
{
    if (pauseIsPause() == 0 && menuCBBattleBANextMenu(window) != 0 &&
        (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) != 0) {
        window->mAccept = 1;
    }
}

extern "C" void menuTool_BattleBA05_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    if (_CB.connectMode == MENU_CB_CONNECTION_LINK_BATTLE &&
        menuCBBattleStartGetStatus() == MENU_CB_BATTLE_START_PARTY &&
        menuCB_GetDisconnectedGBA() != 0) {
        _CB.mGba.battleDisconnected = 1;
        window->mAccept = 1;
        window->mCancel = 1;
    }
}

extern "C" void menuCB_BattleBeforeAfter4_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    s32 itemID = sprite->mItemID;

    switch (itemID) {
    case TOOL_ITEM_BA04_AFTER_FACE_TRAINER_0_SLOT_0:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 0, 0);
        break;

    case TOOL_ITEM_BA04_AFTER_FACE_TRAINER_0_SLOT_1:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 0, 1);
        break;

    case TOOL_ITEM_BA04_AFTER_FACE_TRAINER_0_SLOT_2:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 0, 2);
        break;

    case TOOL_ITEM_BA04_AFTER_FACE_TRAINER_0_SLOT_3:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 0, 3);
        break;

    case TOOL_ITEM_BA04_AFTER_FACE_TRAINER_0_SLOT_4:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 0, 4);
        break;

    case TOOL_ITEM_BA04_AFTER_FACE_TRAINER_0_SLOT_5:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 0, 5);
        break;

    case TOOL_ITEM_BA04_AFTER_FACE_TRAINER_1_SLOT_0:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 1, 0);
        break;

    case TOOL_ITEM_BA04_AFTER_FACE_TRAINER_1_SLOT_1:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 1, 1);
        break;

    case TOOL_ITEM_BA04_AFTER_FACE_TRAINER_1_SLOT_2:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 1, 2);
        break;

    case TOOL_ITEM_BA04_AFTER_FACE_TRAINER_1_SLOT_3:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 1, 3);
        break;

    case TOOL_ITEM_BA04_AFTER_FACE_TRAINER_1_SLOT_4:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 1, 4);
        break;

    case TOOL_ITEM_BA04_AFTER_FACE_TRAINER_1_SLOT_5:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 1, 5);
        break;

    case TOOL_ITEM_BA04_BEFORE_FACE_TRAINER_0_SLOT_0:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 0, 0);
        break;

    case TOOL_ITEM_BA04_BEFORE_FACE_TRAINER_0_SLOT_1:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 0, 1);
        break;

    case TOOL_ITEM_BA04_BEFORE_FACE_TRAINER_0_SLOT_2:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 0, 2);
        break;

    case TOOL_ITEM_BA04_BEFORE_FACE_TRAINER_0_SLOT_3:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 0, 3);
        break;

    case TOOL_ITEM_BA04_BEFORE_FACE_TRAINER_0_SLOT_4:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 0, 4);
        break;

    case TOOL_ITEM_BA04_BEFORE_FACE_TRAINER_0_SLOT_5:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 0, 5);
        break;

    case TOOL_ITEM_BA04_BEFORE_FACE_TRAINER_1_SLOT_0:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 1, 0);
        break;

    case TOOL_ITEM_BA04_BEFORE_FACE_TRAINER_1_SLOT_1:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 1, 1);
        break;

    case TOOL_ITEM_BA04_BEFORE_FACE_TRAINER_1_SLOT_2:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 1, 2);
        break;

    case TOOL_ITEM_BA04_BEFORE_FACE_TRAINER_1_SLOT_3:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 1, 3);
        break;

    case TOOL_ITEM_BA04_BEFORE_FACE_TRAINER_1_SLOT_4:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 1, 4);
        break;

    case TOOL_ITEM_BA04_BEFORE_FACE_TRAINER_1_SLOT_5:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 1, 5);
        break;

    case TOOL_ITEM_BA04_PLAYER_NAME_0:
        menuCBBattleHeroNameDraw(window, sprite, 0);
        break;

    case TOOL_ITEM_BA04_PLAYER_NAME_1:
        menuCBBattleHeroNameDraw(window, sprite, 1);
        break;

    case TOOL_ITEM_BA04_FAINT_MARK_TRAINER_1_SLOT_3:
        menuCBBattleBABatuMark(sprite, 1, 3);
        break;

    case TOOL_ITEM_BA04_FAINT_MARK_TRAINER_1_SLOT_4:
        menuCBBattleBABatuMark(sprite, 1, 4);
        break;

    case TOOL_ITEM_BA04_FAINT_MARK_TRAINER_1_SLOT_5:
        menuCBBattleBABatuMark(sprite, 1, 5);
        break;

    case TOOL_ITEM_BA04_FAINT_MARK_TRAINER_1_SLOT_0:
        menuCBBattleBABatuMark(sprite, 1, 0);
        break;

    case TOOL_ITEM_BA04_FAINT_MARK_TRAINER_1_SLOT_1:
        menuCBBattleBABatuMark(sprite, 1, 1);
        break;

    case TOOL_ITEM_BA04_FAINT_MARK_TRAINER_1_SLOT_2:
        menuCBBattleBABatuMark(sprite, 1, 2);
        break;

    case TOOL_ITEM_BA04_FAINT_MARK_TRAINER_0_SLOT_3:
        menuCBBattleBABatuMark(sprite, 0, 3);
        break;

    case TOOL_ITEM_BA04_FAINT_MARK_TRAINER_0_SLOT_4:
        menuCBBattleBABatuMark(sprite, 0, 4);
        break;

    case TOOL_ITEM_BA04_FAINT_MARK_TRAINER_0_SLOT_5:
        menuCBBattleBABatuMark(sprite, 0, 5);
        break;

    case TOOL_ITEM_BA04_FAINT_MARK_TRAINER_0_SLOT_0:
        menuCBBattleBABatuMark(sprite, 0, 0);
        break;

    case TOOL_ITEM_BA04_FAINT_MARK_TRAINER_0_SLOT_1:
        menuCBBattleBABatuMark(sprite, 0, 1);
        break;

    case TOOL_ITEM_BA04_FAINT_MARK_TRAINER_0_SLOT_2:
        menuCBBattleBABatuMark(sprite, 0, 2);
        break;

    case TOOL_ITEM_BA04_TRAINER_FACE_0:
        menuCBBattleStartDispTrainerFaceSub(window, sprite, 0);
        break;

    case TOOL_ITEM_BA04_TRAINER_FACE_1:
        menuCBBattleStartDispTrainerFaceSub(window, sprite, 1);
        break;

    case TOOL_ITEM_BA04_FACE_PANEL_TRAINER_0_SLOT_0:
        menuCB_BattleBA_FacePanelSet(sprite, 0, 0);
        break;

    case TOOL_ITEM_BA04_FACE_PANEL_TRAINER_0_SLOT_1:
        menuCB_BattleBA_FacePanelSet(sprite, 0, 1);
        break;

    case TOOL_ITEM_BA04_FACE_PANEL_TRAINER_0_SLOT_2:
        menuCB_BattleBA_FacePanelSet(sprite, 0, 2);
        break;

    case TOOL_ITEM_BA04_FACE_PANEL_TRAINER_0_SLOT_3:
        menuCB_BattleBA_FacePanelSet(sprite, 0, 3);
        break;

    case TOOL_ITEM_BA04_FACE_PANEL_TRAINER_0_SLOT_4:
        menuCB_BattleBA_FacePanelSet(sprite, 0, 4);
        break;

    case TOOL_ITEM_BA04_FACE_PANEL_TRAINER_0_SLOT_5:
        menuCB_BattleBA_FacePanelSet(sprite, 0, 5);
        break;

    case TOOL_ITEM_BA04_FACE_PANEL_TRAINER_1_SLOT_0:
        menuCB_BattleBA_FacePanelSet(sprite, 1, 0);
        break;

    case TOOL_ITEM_BA04_FACE_PANEL_TRAINER_1_SLOT_1:
        menuCB_BattleBA_FacePanelSet(sprite, 1, 1);
        break;

    case TOOL_ITEM_BA04_FACE_PANEL_TRAINER_1_SLOT_2:
        menuCB_BattleBA_FacePanelSet(sprite, 1, 2);
        break;

    case TOOL_ITEM_BA04_FACE_PANEL_TRAINER_1_SLOT_3:
        menuCB_BattleBA_FacePanelSet(sprite, 1, 3);
        break;

    case TOOL_ITEM_BA04_FACE_PANEL_TRAINER_1_SLOT_4:
        menuCB_BattleBA_FacePanelSet(sprite, 1, 4);
        break;

    case TOOL_ITEM_BA04_FACE_PANEL_TRAINER_1_SLOT_5:
        menuCB_BattleBA_FacePanelSet(sprite, 1, 5);
        break;

    case TOOL_ITEM_BA04_HP_BAR_TRAINER_0_SLOT_0:
        menuCB_BattleBA_HPBarDispSet(sprite, 0, 0);
        break;

    case TOOL_ITEM_BA04_HP_BAR_TRAINER_0_SLOT_1:
        menuCB_BattleBA_HPBarDispSet(sprite, 0, 1);
        break;

    case TOOL_ITEM_BA04_HP_BAR_TRAINER_0_SLOT_2:
        menuCB_BattleBA_HPBarDispSet(sprite, 0, 2);
        break;

    case TOOL_ITEM_BA04_HP_BAR_TRAINER_0_SLOT_3:
        menuCB_BattleBA_HPBarDispSet(sprite, 0, 3);
        break;

    case TOOL_ITEM_BA04_HP_BAR_TRAINER_0_SLOT_4:
        menuCB_BattleBA_HPBarDispSet(sprite, 0, 4);
        break;

    case TOOL_ITEM_BA04_HP_BAR_TRAINER_0_SLOT_5:
        menuCB_BattleBA_HPBarDispSet(sprite, 0, 5);
        break;

    case TOOL_ITEM_BA04_HP_BAR_TRAINER_1_SLOT_0:
        menuCB_BattleBA_HPBarDispSet(sprite, 1, 0);
        break;

    case TOOL_ITEM_BA04_HP_BAR_TRAINER_1_SLOT_1:
        menuCB_BattleBA_HPBarDispSet(sprite, 1, 1);
        break;

    case TOOL_ITEM_BA04_HP_BAR_TRAINER_1_SLOT_2:
        menuCB_BattleBA_HPBarDispSet(sprite, 1, 2);
        break;

    case TOOL_ITEM_BA04_HP_BAR_TRAINER_1_SLOT_3:
        menuCB_BattleBA_HPBarDispSet(sprite, 1, 3);
        break;

    case TOOL_ITEM_BA04_HP_BAR_TRAINER_1_SLOT_4:
        menuCB_BattleBA_HPBarDispSet(sprite, 1, 4);
        break;

    case TOOL_ITEM_BA04_HP_BAR_TRAINER_1_SLOT_5:
        menuCB_BattleBA_HPBarDispSet(sprite, 1, 5);
        break;

    case TOOL_ITEM_BA04_XP_TRAINER_0:
        menuCB_PrintXP(sprite, 0);
        break;

    case TOOL_ITEM_BA04_XP_TRAINER_1:
        menuCB_PrintXP(sprite, 1);
        break;

    default:
        break;
    }
}

extern "C" void menuTool_BattleBA04_Button(tagWINDOW_WORK *window)
{
    if (pauseIsPause() == 0 && menuCBBattleBANextMenu(window) != 0 &&
        (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) != 0) {
        window->mAccept = 1;
    }
}

extern "C" void menuTool_BattleBA04_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    if (_CB.connectMode == MENU_CB_CONNECTION_LINK_BATTLE &&
        menuCBBattleStartGetStatus() == MENU_CB_BATTLE_START_PARTY &&
        menuCB_GetDisconnectedGBA() != 0) {
        _CB.mGba.battleDisconnected = 1;
        window->mAccept = 1;
        window->mCancel = 1;
    }
}

extern "C" void menuCB_BattleBeforeAfter3_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    s32 itemID = sprite->mItemID;

    switch (itemID) {
    case BA_AFTER_FACE_TRAINER_0_SLOT_0:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 0, 0);
        break;

    case BA_AFTER_FACE_TRAINER_0_SLOT_1:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 0, 1);
        break;

    case BA_AFTER_FACE_TRAINER_0_SLOT_2:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 0, 2);
        break;

    case BA_AFTER_FACE_TRAINER_0_SLOT_3:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 0, 3);
        break;

    case BA_AFTER_FACE_TRAINER_0_SLOT_4:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 0, 4);
        break;

    case BA_AFTER_FACE_TRAINER_0_SLOT_5:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 0, 5);
        break;

    case BA_AFTER_FACE_TRAINER_1_SLOT_0:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 1, 0);
        break;

    case BA_AFTER_FACE_TRAINER_1_SLOT_1:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 1, 1);
        break;

    case BA_AFTER_FACE_TRAINER_1_SLOT_2:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 1, 2);
        break;

    case BA_AFTER_FACE_TRAINER_1_SLOT_3:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 1, 3);
        break;

    case BA_AFTER_FACE_TRAINER_1_SLOT_4:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 1, 4);
        break;

    case BA_AFTER_FACE_TRAINER_1_SLOT_5:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 1, 5);
        break;

    case BA_AFTER_FACE_TRAINER_2_SLOT_0:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 2, 0);
        break;

    case BA_AFTER_FACE_TRAINER_2_SLOT_1:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 2, 1);
        break;

    case BA_AFTER_FACE_TRAINER_2_SLOT_2:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 2, 2);
        break;

    case BA_AFTER_FACE_TRAINER_2_SLOT_3:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 2, 3);
        break;

    case BA_AFTER_FACE_TRAINER_2_SLOT_4:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 2, 4);
        break;

    case BA_AFTER_FACE_TRAINER_2_SLOT_5:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 2, 5);
        break;

    case BA_AFTER_FACE_TRAINER_3_SLOT_0:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 3, 0);
        break;

    case BA_AFTER_FACE_TRAINER_3_SLOT_1:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 3, 1);
        break;

    case BA_AFTER_FACE_TRAINER_3_SLOT_2:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 3, 2);
        break;

    case BA_AFTER_FACE_TRAINER_3_SLOT_3:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 3, 3);
        break;

    case BA_AFTER_FACE_TRAINER_3_SLOT_4:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 3, 4);
        break;

    case BA_AFTER_FACE_TRAINER_3_SLOT_5:
        menuCBPokemonEntryDispPokemonFace_AFTER(window, sprite, 3, 5);
        break;

    case BA_BEFORE_FACE_TRAINER_0_SLOT_0:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 0, 0);
        break;

    case BA_BEFORE_FACE_TRAINER_0_SLOT_1:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 0, 1);
        break;

    case BA_BEFORE_FACE_TRAINER_0_SLOT_2:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 0, 2);
        break;

    case BA_BEFORE_FACE_TRAINER_0_SLOT_3:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 0, 3);
        break;

    case BA_BEFORE_FACE_TRAINER_0_SLOT_4:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 0, 4);
        break;

    case BA_BEFORE_FACE_TRAINER_0_SLOT_5:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 0, 5);
        break;

    case BA_BEFORE_FACE_TRAINER_1_SLOT_0:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 1, 0);
        break;

    case BA_BEFORE_FACE_TRAINER_1_SLOT_1:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 1, 1);
        break;

    case BA_BEFORE_FACE_TRAINER_1_SLOT_2:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 1, 2);
        break;

    case BA_BEFORE_FACE_TRAINER_1_SLOT_3:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 1, 3);
        break;

    case BA_BEFORE_FACE_TRAINER_1_SLOT_4:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 1, 4);
        break;

    case BA_BEFORE_FACE_TRAINER_1_SLOT_5:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 1, 5);
        break;

    case BA_BEFORE_FACE_TRAINER_2_SLOT_0:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 2, 0);
        break;

    case BA_BEFORE_FACE_TRAINER_2_SLOT_1:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 2, 1);
        break;

    case BA_BEFORE_FACE_TRAINER_2_SLOT_2:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 2, 2);
        break;

    case BA_BEFORE_FACE_TRAINER_2_SLOT_3:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 2, 3);
        break;

    case BA_BEFORE_FACE_TRAINER_2_SLOT_4:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 2, 4);
        break;

    case BA_BEFORE_FACE_TRAINER_2_SLOT_5:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 2, 5);
        break;

    case BA_BEFORE_FACE_TRAINER_3_SLOT_0:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 3, 0);
        break;

    case BA_BEFORE_FACE_TRAINER_3_SLOT_1:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 3, 1);
        break;

    case BA_BEFORE_FACE_TRAINER_3_SLOT_2:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 3, 2);
        break;

    case BA_BEFORE_FACE_TRAINER_3_SLOT_3:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 3, 3);
        break;

    case BA_BEFORE_FACE_TRAINER_3_SLOT_4:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 3, 4);
        break;

    case BA_BEFORE_FACE_TRAINER_3_SLOT_5:
        menuCBPokemonEntryDispPokemonFace_BEFORE(window, sprite, 3, 5);
        break;

    case BA_PLAYER_NAME_TRAINER_3:
        menuCBBattleHeroNameDraw(window, sprite, 3);
        break;

    case BA_PLAYER_NAME_TRAINER_2:
        menuCBBattleHeroNameDraw(window, sprite, 2);
        break;

    case BA_PLAYER_NAME_TRAINER_1:
        menuCBBattleHeroNameDraw(window, sprite, 1);
        break;

    case BA_PLAYER_NAME_TRAINER_0:
        menuCBBattleHeroNameDraw(window, sprite, 0);
        break;

    case BA_FAINT_MARK_TRAINER_3_SLOT_0:
        menuCBBattleBABatuMark(sprite, 3, 0);
        break;

    case BA_FAINT_MARK_TRAINER_3_SLOT_1:
        menuCBBattleBABatuMark(sprite, 3, 1);
        break;

    case BA_FAINT_MARK_TRAINER_3_SLOT_2:
        menuCBBattleBABatuMark(sprite, 3, 2);
        break;

    case BA_FAINT_MARK_TRAINER_3_SLOT_3:
        menuCBBattleBABatuMark(sprite, 3, 3);
        break;

    case BA_FAINT_MARK_TRAINER_3_SLOT_4:
        menuCBBattleBABatuMark(sprite, 3, 4);
        break;

    case BA_FAINT_MARK_TRAINER_3_SLOT_5:
        menuCBBattleBABatuMark(sprite, 3, 5);
        break;

    case BA_FAINT_MARK_TRAINER_2_SLOT_0:
        menuCBBattleBABatuMark(sprite, 2, 0);
        break;

    case BA_FAINT_MARK_TRAINER_2_SLOT_1:
        menuCBBattleBABatuMark(sprite, 2, 1);
        break;

    case BA_FAINT_MARK_TRAINER_2_SLOT_2:
        menuCBBattleBABatuMark(sprite, 2, 2);
        break;

    case BA_FAINT_MARK_TRAINER_2_SLOT_3:
        menuCBBattleBABatuMark(sprite, 2, 3);
        break;

    case BA_FAINT_MARK_TRAINER_2_SLOT_4:
        menuCBBattleBABatuMark(sprite, 2, 4);
        break;

    case BA_FAINT_MARK_TRAINER_2_SLOT_5:
        menuCBBattleBABatuMark(sprite, 2, 5);
        break;

    case BA_FAINT_MARK_TRAINER_1_SLOT_0:
        menuCBBattleBABatuMark(sprite, 1, 0);
        break;

    case BA_FAINT_MARK_TRAINER_1_SLOT_1:
        menuCBBattleBABatuMark(sprite, 1, 1);
        break;

    case BA_FAINT_MARK_TRAINER_1_SLOT_2:
        menuCBBattleBABatuMark(sprite, 1, 2);
        break;

    case BA_FAINT_MARK_TRAINER_1_SLOT_3:
        menuCBBattleBABatuMark(sprite, 1, 3);
        break;

    case BA_FAINT_MARK_TRAINER_1_SLOT_4:
        menuCBBattleBABatuMark(sprite, 1, 4);
        break;

    case BA_FAINT_MARK_TRAINER_1_SLOT_5:
        menuCBBattleBABatuMark(sprite, 1, 5);
        break;

    case BA_FAINT_MARK_TRAINER_0_SLOT_0:
        menuCBBattleBABatuMark(sprite, 0, 0);
        break;

    case BA_FAINT_MARK_TRAINER_0_SLOT_1:
        menuCBBattleBABatuMark(sprite, 0, 1);
        break;

    case BA_FAINT_MARK_TRAINER_0_SLOT_2:
        menuCBBattleBABatuMark(sprite, 0, 2);
        break;

    case BA_FAINT_MARK_TRAINER_0_SLOT_3:
        menuCBBattleBABatuMark(sprite, 0, 3);
        break;

    case BA_FAINT_MARK_TRAINER_0_SLOT_4:
        menuCBBattleBABatuMark(sprite, 0, 4);
        break;

    case BA_FAINT_MARK_TRAINER_0_SLOT_5:
        menuCBBattleBABatuMark(sprite, 0, 5);
        break;

    case BA_TRAINER_FACE_TRAINER_3:
        menuCBBattleStartDispTrainerFaceSub(window, sprite, 3);
        break;

    case BA_TRAINER_FACE_TRAINER_2:
        menuCBBattleStartDispTrainerFaceSub(window, sprite, 2);
        break;

    case BA_TRAINER_FACE_TRAINER_1:
        menuCBBattleStartDispTrainerFaceSub(window, sprite, 1);
        break;

    case BA_TRAINER_FACE_TRAINER_0:
        menuCBBattleStartDispTrainerFaceSub(window, sprite, 0);
        break;

    case BA_FACE_PANEL_TRAINER_0_SLOT_0:
        menuCB_BattleBA_FacePanelSet(sprite, 0, 0);
        break;

    case BA_FACE_PANEL_TRAINER_0_SLOT_1:
        menuCB_BattleBA_FacePanelSet(sprite, 0, 1);
        break;

    case BA_FACE_PANEL_TRAINER_0_SLOT_2:
        menuCB_BattleBA_FacePanelSet(sprite, 0, 2);
        break;

    case BA_FACE_PANEL_TRAINER_0_SLOT_3:
        menuCB_BattleBA_FacePanelSet(sprite, 0, 3);
        break;

    case BA_FACE_PANEL_TRAINER_0_SLOT_4:
        menuCB_BattleBA_FacePanelSet(sprite, 0, 4);
        break;

    case BA_FACE_PANEL_TRAINER_0_SLOT_5:
        menuCB_BattleBA_FacePanelSet(sprite, 0, 5);
        break;

    case BA_FACE_PANEL_TRAINER_1_SLOT_0:
        menuCB_BattleBA_FacePanelSet(sprite, 1, 0);
        break;

    case BA_FACE_PANEL_TRAINER_1_SLOT_1:
        menuCB_BattleBA_FacePanelSet(sprite, 1, 1);
        break;

    case BA_FACE_PANEL_TRAINER_1_SLOT_2:
        menuCB_BattleBA_FacePanelSet(sprite, 1, 2);
        break;

    case BA_FACE_PANEL_TRAINER_1_SLOT_3:
        menuCB_BattleBA_FacePanelSet(sprite, 1, 3);
        break;

    case BA_FACE_PANEL_TRAINER_1_SLOT_4:
        menuCB_BattleBA_FacePanelSet(sprite, 1, 4);
        break;

    case BA_FACE_PANEL_TRAINER_1_SLOT_5:
        menuCB_BattleBA_FacePanelSet(sprite, 1, 5);
        break;

    case BA_FACE_PANEL_TRAINER_2_SLOT_0:
        menuCB_BattleBA_FacePanelSet(sprite, 2, 0);
        break;

    case BA_FACE_PANEL_TRAINER_2_SLOT_1:
        menuCB_BattleBA_FacePanelSet(sprite, 2, 1);
        break;

    case BA_FACE_PANEL_TRAINER_2_SLOT_2:
        menuCB_BattleBA_FacePanelSet(sprite, 2, 2);
        break;

    case BA_FACE_PANEL_TRAINER_2_SLOT_3:
        menuCB_BattleBA_FacePanelSet(sprite, 2, 3);
        break;

    case BA_FACE_PANEL_TRAINER_2_SLOT_4:
        menuCB_BattleBA_FacePanelSet(sprite, 2, 4);
        break;

    case BA_FACE_PANEL_TRAINER_2_SLOT_5:
        menuCB_BattleBA_FacePanelSet(sprite, 2, 5);
        break;

    case BA_FACE_PANEL_TRAINER_3_SLOT_0:
        menuCB_BattleBA_FacePanelSet(sprite, 3, 0);
        break;

    case BA_FACE_PANEL_TRAINER_3_SLOT_1:
        menuCB_BattleBA_FacePanelSet(sprite, 3, 1);
        break;

    case BA_FACE_PANEL_TRAINER_3_SLOT_2:
        menuCB_BattleBA_FacePanelSet(sprite, 3, 2);
        break;

    case BA_FACE_PANEL_TRAINER_3_SLOT_3:
        menuCB_BattleBA_FacePanelSet(sprite, 3, 3);
        break;

    case BA_FACE_PANEL_TRAINER_3_SLOT_4:
        menuCB_BattleBA_FacePanelSet(sprite, 3, 4);
        break;

    case BA_FACE_PANEL_TRAINER_3_SLOT_5:
        menuCB_BattleBA_FacePanelSet(sprite, 3, 5);
        break;

    case BA_HP_BAR_TRAINER_0_SLOT_0:
        menuCB_BattleBA_HPBarDispSet(sprite, 0, 0);
        break;

    case BA_HP_BAR_TRAINER_0_SLOT_1:
        menuCB_BattleBA_HPBarDispSet(sprite, 0, 1);
        break;

    case BA_HP_BAR_TRAINER_0_SLOT_2:
        menuCB_BattleBA_HPBarDispSet(sprite, 0, 2);
        break;

    case BA_HP_BAR_TRAINER_0_SLOT_3:
        menuCB_BattleBA_HPBarDispSet(sprite, 0, 3);
        break;

    case BA_HP_BAR_TRAINER_0_SLOT_4:
        menuCB_BattleBA_HPBarDispSet(sprite, 0, 4);
        break;

    case BA_HP_BAR_TRAINER_0_SLOT_5:
        menuCB_BattleBA_HPBarDispSet(sprite, 0, 5);
        break;

    case BA_HP_BAR_TRAINER_1_SLOT_0:
        menuCB_BattleBA_HPBarDispSet(sprite, 1, 0);
        break;

    case BA_HP_BAR_TRAINER_1_SLOT_1:
        menuCB_BattleBA_HPBarDispSet(sprite, 1, 1);
        break;

    case BA_HP_BAR_TRAINER_1_SLOT_2:
        menuCB_BattleBA_HPBarDispSet(sprite, 1, 2);
        break;

    case BA_HP_BAR_TRAINER_1_SLOT_3:
        menuCB_BattleBA_HPBarDispSet(sprite, 1, 3);
        break;

    case BA_HP_BAR_TRAINER_1_SLOT_4:
        menuCB_BattleBA_HPBarDispSet(sprite, 1, 4);
        break;

    case BA_HP_BAR_TRAINER_1_SLOT_5:
        menuCB_BattleBA_HPBarDispSet(sprite, 1, 5);
        break;

    case BA_HP_BAR_TRAINER_2_SLOT_0:
        menuCB_BattleBA_HPBarDispSet(sprite, 2, 0);
        break;

    case BA_HP_BAR_TRAINER_2_SLOT_1:
        menuCB_BattleBA_HPBarDispSet(sprite, 2, 1);
        break;

    case BA_HP_BAR_TRAINER_2_SLOT_2:
        menuCB_BattleBA_HPBarDispSet(sprite, 2, 2);
        break;

    case BA_HP_BAR_TRAINER_2_SLOT_3:
        menuCB_BattleBA_HPBarDispSet(sprite, 2, 3);
        break;

    case BA_HP_BAR_TRAINER_2_SLOT_4:
        menuCB_BattleBA_HPBarDispSet(sprite, 2, 4);
        break;

    case BA_HP_BAR_TRAINER_2_SLOT_5:
        menuCB_BattleBA_HPBarDispSet(sprite, 2, 5);
        break;

    case BA_HP_BAR_TRAINER_3_SLOT_0:
        menuCB_BattleBA_HPBarDispSet(sprite, 3, 0);
        break;

    case BA_HP_BAR_TRAINER_3_SLOT_1:
        menuCB_BattleBA_HPBarDispSet(sprite, 3, 1);
        break;

    case BA_HP_BAR_TRAINER_3_SLOT_2:
        menuCB_BattleBA_HPBarDispSet(sprite, 3, 2);
        break;

    case BA_HP_BAR_TRAINER_3_SLOT_3:
        menuCB_BattleBA_HPBarDispSet(sprite, 3, 3);
        break;

    case BA_HP_BAR_TRAINER_3_SLOT_4:
        menuCB_BattleBA_HPBarDispSet(sprite, 3, 4);
        break;

    case BA_HP_BAR_TRAINER_3_SLOT_5:
        menuCB_BattleBA_HPBarDispSet(sprite, 3, 5);
        break;

    case BA_XP_TRAINER_0:
        menuCB_PrintXP(sprite, 0);
        break;

    case BA_XP_TRAINER_1:
        menuCB_PrintXP(sprite, 1);
        break;

    case BA_XP_TRAINER_2:
        menuCB_PrintXP(sprite, 2);
        break;

    case BA_XP_TRAINER_3:
        menuCB_PrintXP(sprite, 3);
        break;

    default:
        break;
    }
}

extern "C" void menuTool_BattleBA03_Button(tagWINDOW_WORK *window)
{
    if (pauseIsPause() == 0 && menuCBBattleBANextMenu(window) != 0 &&
        (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) != 0) {
        window->mAccept = 1;
    }
}

extern "C" void menuTool_BattleBA03_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    if (_CB.connectMode == 0 && menuCBBattleStartGetStatus() == 0 &&
        menuCB_GetDisconnectedGBA() != 0) {
        _CB.mGba.battleDisconnected = 1;
        window->mAccept = 1;
        window->mCancel = 1;
    }
}

extern "C" void menuTool_BattleBA01_Button(tagWINDOW_WORK *window)
{
    if (pauseIsPause() == 0 && (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) != 0) {
        window->mAccept = 1;
    }
}

extern "C" void menuTool_BattleBA01_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
}

extern "C" void menuCB_GBAConnect_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case GBACONNECT_PORT1_OK:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mPhase[0] == GBA_PHASE_SAVE_COMPLETE
                                                  || gbaConectGBA_Connect_WORK.mPhase[0] == GBA_PHASE_COMPLETE);
        break;
    case GBACONNECT_PORT2_OK:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mPhase[1] == GBA_PHASE_COMPLETE);
        break;
    case GBACONNECT_PORT3_OK:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mPhase[2] == GBA_PHASE_COMPLETE);
        break;
    case GBACONNECT_PORT4_OK:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mPhase[3] == GBA_PHASE_COMPLETE);
        break;
    case GBACONNECT_PORT1_NG:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mPhase[0] == GBA_PHASE_SAVE_ERROR
                                                  || gbaConectGBA_Connect_WORK.mPhase[0] == GBA_PHASE_ERROR
                                                  || gbaConectGBA_Connect_WORK.mPhase[0] == GBA_PHASE_DISCONNECTED);
        break;
    case GBACONNECT_PORT2_NG:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mPhase[1] == GBA_PHASE_ERROR
                                                  || gbaConectGBA_Connect_WORK.mPhase[1] == GBA_PHASE_DISCONNECTED);
        break;
    case GBACONNECT_PORT3_NG:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mPhase[2] == GBA_PHASE_ERROR
                                                  || gbaConectGBA_Connect_WORK.mPhase[2] == GBA_PHASE_DISCONNECTED);
        break;
    case GBACONNECT_PORT4_NG:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mPhase[3] == GBA_PHASE_ERROR
                                                  || gbaConectGBA_Connect_WORK.mPhase[3] == GBA_PHASE_DISCONNECTED);
        break;
    case GBACONNECT_PORT1_FRAME:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mSlot[0] != GBA_SLOT_SAVE
                                                  && gbaConectGBA_Connect_WORK.mSlot[0] != GBA_SLOT_SAVE_GBA);
        break;
    case GBACONNECT_PORT1_LABEL:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mSlot[0] != GBA_SLOT_SAVE
                                                  && gbaConectGBA_Connect_WORK.mSlot[0] != GBA_SLOT_SAVE_GBA);
        break;
    case GBACONNECT_PORT1_ICON:
        if (gbaConectGBA_Connect_WORK.mSlot[0] == GBA_SLOT_SAVE || gbaConectGBA_Connect_WORK.mSlot[0] == GBA_SLOT_SAVE_GBA) {
            winSpriteSetDisp(sprite, false);
            break;
        }
        winSpriteSetDisp(sprite, true);
        if (gbaConectGBA_Connect_WORK.mIconPosReset[0]) {
            gbaConectGBA_Connect_WORK.mIconX[0] = sprite->mX;
            gbaConectGBA_Connect_WORK.mIconY[0] = sprite->mY;
            gbaConectGBA_Connect_WORK.mIconPosReset[0] = 0;
        }
        if (gbaConectGBA_Connect_WORK.mPhase[0] == GBA_PHASE_CONNECT) {
            if (!pauseIsPause()) {
                gbaConectGBA_Connect_WORK.mShakeCount[0]++;
            }
            sprite->mX = gbaConectGBA_Connect_WORK.mIconX[0] + gbaIconShake[gbaConectGBA_Connect_WORK.mShakeCount[0] & 3];
            sprite->mY = gbaConectGBA_Connect_WORK.mIconY[0];
        } else {
            sprite->mX = gbaConectGBA_Connect_WORK.mIconX[0];
            sprite->mY = gbaConectGBA_Connect_WORK.mIconY[0];
        }
        break;
    case GBACONNECT_PORT1_CABLE:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mSlot[0] != GBA_SLOT_SAVE);
        break;
    case GBACONNECT_SAVE_0:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mSlot[0] == GBA_SLOT_SAVE
                                                  || gbaConectGBA_Connect_WORK.mSlot[0] == GBA_SLOT_SAVE_GBA);
        break;
    case GBACONNECT_SAVE_1:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mSlot[0] == GBA_SLOT_SAVE
                                                  || gbaConectGBA_Connect_WORK.mSlot[0] == GBA_SLOT_SAVE_GBA);
        break;
    case GBACONNECT_SAVE_2:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mSlot[0] == GBA_SLOT_SAVE
                                                  || gbaConectGBA_Connect_WORK.mSlot[0] == GBA_SLOT_SAVE_GBA);
        break;
    case GBACONNECT_PORT2_ICON:
        if (gbaConectGBA_Connect_WORK.mIconPosReset[1]) {
            gbaConectGBA_Connect_WORK.mIconX[1] = sprite->mX;
            gbaConectGBA_Connect_WORK.mIconY[1] = sprite->mY;
            gbaConectGBA_Connect_WORK.mIconPosReset[1] = 0;
        }
        if (gbaConectGBA_Connect_WORK.mPhase[1] == GBA_PHASE_CONNECT) {
            if (!pauseIsPause()) {
                gbaConectGBA_Connect_WORK.mShakeCount[1]++;
            }
            sprite->mX = gbaConectGBA_Connect_WORK.mIconX[1] + gbaIconShake[gbaConectGBA_Connect_WORK.mShakeCount[1] & 3];
            sprite->mY = gbaConectGBA_Connect_WORK.mIconY[1];
        } else {
            sprite->mX = gbaConectGBA_Connect_WORK.mIconX[1];
            sprite->mY = gbaConectGBA_Connect_WORK.mIconY[1];
        }
        break;
    case GBACONNECT_PORT3_FRAME:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mSlot[2] != GBA_SLOT_NONE);
        break;
    case GBACONNECT_PORT3_LABEL:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mSlot[2] != GBA_SLOT_NONE);
        break;
    case GBACONNECT_PORT3_ICON:
        if (gbaConectGBA_Connect_WORK.mSlot[2] == GBA_SLOT_NONE) {
            winSpriteSetDisp(sprite, false);
            break;
        }
        if (gbaConectGBA_Connect_WORK.mIconPosReset[2]) {
            gbaConectGBA_Connect_WORK.mIconX[2] = sprite->mX;
            gbaConectGBA_Connect_WORK.mIconY[2] = sprite->mY;
            gbaConectGBA_Connect_WORK.mIconPosReset[2] = 0;
        }
        if (gbaConectGBA_Connect_WORK.mPhase[2] == GBA_PHASE_CONNECT) {
            if (!pauseIsPause()) {
                gbaConectGBA_Connect_WORK.mShakeCount[2]++;
            }
            sprite->mX = gbaConectGBA_Connect_WORK.mIconX[2] + gbaIconShake[gbaConectGBA_Connect_WORK.mShakeCount[2] & 3];
            sprite->mY = gbaConectGBA_Connect_WORK.mIconY[2];
        } else {
            sprite->mX = gbaConectGBA_Connect_WORK.mIconX[2];
            sprite->mY = gbaConectGBA_Connect_WORK.mIconY[2];
        }
        break;
    case GBACONNECT_PORT3_CABLE:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mSlot[2] != GBA_SLOT_NONE);
        break;
    case GBACONNECT_PORT4_FRAME:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mSlot[3] != GBA_SLOT_NONE);
        break;
    case GBACONNECT_PORT4_LABEL:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mSlot[3] != GBA_SLOT_NONE);
        break;
    case GBACONNECT_PORT4_ICON:
        if (gbaConectGBA_Connect_WORK.mSlot[3] == GBA_SLOT_NONE) {
            winSpriteSetDisp(sprite, false);
            break;
        }
        if (gbaConectGBA_Connect_WORK.mIconPosReset[3]) {
            gbaConectGBA_Connect_WORK.mIconX[3] = sprite->mX;
            gbaConectGBA_Connect_WORK.mIconY[3] = sprite->mY;
            gbaConectGBA_Connect_WORK.mIconPosReset[3] = 0;
        }
        if (gbaConectGBA_Connect_WORK.mPhase[3] == GBA_PHASE_CONNECT) {
            if (!pauseIsPause()) {
                gbaConectGBA_Connect_WORK.mShakeCount[3]++;
            }
            sprite->mX = gbaConectGBA_Connect_WORK.mIconX[3] + gbaIconShake[gbaConectGBA_Connect_WORK.mShakeCount[3] & 3];
            sprite->mY = gbaConectGBA_Connect_WORK.mIconY[3];
        } else {
            sprite->mX = gbaConectGBA_Connect_WORK.mIconX[3];
            sprite->mY = gbaConectGBA_Connect_WORK.mIconY[3];
        }
        break;
    case GBACONNECT_PORT4_CABLE:
        menuCB_SpriteDispCheckONorOFF(sprite, gbaConectGBA_Connect_WORK.mSlot[3] != GBA_SLOT_NONE);
        break;
    case GBACONNECT_MESSAGE_0:
        sprite->mMsgID = MSG_CB_GBA_CONNECTION_TITLE;
        break;
    case GBACONNECT_MESSAGE_1:
        sprite->mMsgID = MSG_CB_GBA_SAVE_LOCATION_REQUIRED;
        break;
    case GBACONNECT_MESSAGE_2:
        sprite->mMsgID = MSG_CB_CANCEL;
        break;
    }
}

extern "C" void menuTool_GBAConnect_Button(tagWINDOW_WORK *)
{
}

extern "C" void menuTool_GBAConnect_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    if (window->mState != WINDOW_STATE_ACTIVE) {
        return;
    }

    if (gbaConectGBA_Connect_WORK.mPhase[0] == GBA_PHASE_COMPLETE && gbaCommandIsConnected(1) == 0) {
        gbaConectGBA_Connect_WORK.mPhase[0] = GBA_PHASE_DISCONNECTED;
        gbaConectGBA_Connect_WORK.mResult = GBA_CONNECT_RESULT_DISCONNECTED;
    }
    if (gbaConectGBA_Connect_WORK.mPhase[1] == GBA_PHASE_COMPLETE && gbaCommandIsConnected(2) == 0) {
        gbaConectGBA_Connect_WORK.mPhase[1] = GBA_PHASE_DISCONNECTED;
        gbaConectGBA_Connect_WORK.mResult = GBA_CONNECT_RESULT_DISCONNECTED;
    }
    if (gbaConectGBA_Connect_WORK.mPhase[2] == GBA_PHASE_COMPLETE && gbaCommandIsConnected(3) == 0) {
        gbaConectGBA_Connect_WORK.mPhase[2] = GBA_PHASE_DISCONNECTED;
        gbaConectGBA_Connect_WORK.mResult = GBA_CONNECT_RESULT_DISCONNECTED;
    }
    if (gbaConectGBA_Connect_WORK.mPhase[3] == GBA_PHASE_COMPLETE && gbaCommandIsConnected(4) == 0) {
        gbaConectGBA_Connect_WORK.mPhase[3] = GBA_PHASE_DISCONNECTED;
        gbaConectGBA_Connect_WORK.mResult = GBA_CONNECT_RESULT_DISCONNECTED;
    }
}

extern "C" void menuCB_error01_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case ERROR01_ITEM_CURSOR: {
        s16 cursor;
        s32 x;

        winSpriteSetDisp(sprite, false);
        cursor = window->mCursor.y;
        if (cursor >= 0) {
            x = 0;
            if (cursor >= ERROR01_COLUMN_ROWS)
                x = 160; // right column
            menuSubDrawCursorBackAnimeOnOffAuto(window, winSpriteGetLayerID(window, sprite), x,
                                                (cursor % ERROR01_COLUMN_ROWS) << 5,
                                                sprite->mWidth, sprite->mHeight,
                                                window->mRgba.mColorA,
                                                MENU_SUB_CURSOR_BACK_STYLE_VARIANT);
        }
        break;
    }
    case ERROR01_ITEM_LEFT_COLUMN:
        menuCBPokemon_ErrorListDisp(window, sprite, _CB.mVersus.error00Cursor, 0);
        break;
    case ERROR01_ITEM_RIGHT_COLUMN:
        menuCBPokemon_ErrorListDisp(window, sprite, _CB.mVersus.error00Cursor, 1);
        break;
    case ERROR01_ITEM_TITLE:
        sprite->mMsgID = MSG_CB_ENTRY_POKEMON_NOT_ALLOWED;
        break;
    }
}

extern "C" void menuTool_error01_Button(tagWINDOW_WORK *window)
{
    _CB.mVersus.error01SelectedItem = window->mCursor.y;
    if (pauseIsPause() == 0) {
        if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) != 0) {
            window->mAccept = 1;
        } else if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) != 0) {
            _CB.mMenuResult.error01Confirmed = 1;
            window->mAccept = 1;
            window->mCancel = 1;
        }
    }
}

extern "C" void menuTool_error01_Ctrl(tagWINDOW_WORK *window)
{
    if (window->mState == WINDOW_STATE_ACTIVE) {
        s32 i;
        for (i = 0; i <= _CB.mEntry.error01LastItem; ++i) {
            menuItemBiosSetSelectFlag(MENU_ID_CB_ERROR01, error01MenuItemIds[i], true);
        }
        for (; i < ERROR01_ITEM_COUNT; ++i) {
            menuItemBiosSetSelectFlag(MENU_ID_CB_ERROR01, error01MenuItemIds[i], false);
        }
    }
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
}

extern "C" void menuCB_error00_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case ERROR00_ITEM_PANEL_0:
        menuCBPokemon_ErrorDispSet(sprite, 0);
        break;
    case ERROR00_ITEM_HIDDEN_0:
        winSpriteSetDisp(sprite, false);
        break;
    case ERROR00_ITEM_FACE_0:
        menuCBPokemonEntryDispPokemonFace(window, sprite, _CB.mEntry.entryNo, 0);
        break;
    case ERROR00_ITEM_CURSOR_0_A:
    case ERROR00_ITEM_CURSOR_0_B:
    case ERROR00_ITEM_CURSOR_0_C:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.error00Cursor == 0);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, _CB.mVersus.error00Cursor == 0 && !window->mAccept);
        break;
    case ERROR00_ITEM_LEVEL_0:
        menuCBPokemonLevel(window, _CB.mEntry.entryNo, 0, 1);
        break;
    case ERROR00_ITEM_NAME_0:
        menuCBPokemonName(window, _CB.mEntry.entryNo, 0, 1);
        break;
    case ERROR00_ITEM_MARU_WAKU_0:
        menuCBPokemonMaruWaku_ErrorSet(sprite, 0);
        break;
    case ERROR00_ITEM_HELD_ITEM_0:
        menuCBPokemonItem_ErrorSet(sprite, 0);
        break;

    case ERROR00_ITEM_PANEL_1:
        menuCBPokemon_ErrorDispSet(sprite, 1);
        break;
    case ERROR00_ITEM_HIDDEN_1:
        winSpriteSetDisp(sprite, false);
        break;
    case ERROR00_ITEM_FACE_1:
        menuCBPokemonEntryDispPokemonFace(window, sprite, _CB.mEntry.entryNo, 1);
        break;
    case ERROR00_ITEM_CURSOR_1_A:
    case ERROR00_ITEM_CURSOR_1_B:
    case ERROR00_ITEM_CURSOR_1_C:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.error00Cursor == 1);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, _CB.mVersus.error00Cursor == 1 && !window->mAccept);
        break;
    case ERROR00_ITEM_LEVEL_1:
        menuCBPokemonLevel(window, _CB.mEntry.entryNo, 1, 1);
        break;
    case ERROR00_ITEM_NAME_1:
        menuCBPokemonName(window, _CB.mEntry.entryNo, 1, 1);
        break;
    case ERROR00_ITEM_MARU_WAKU_1:
        menuCBPokemonMaruWaku_ErrorSet(sprite, 1);
        break;
    case ERROR00_ITEM_HELD_ITEM_1:
        menuCBPokemonItem_ErrorSet(sprite, 1);
        break;

    case ERROR00_ITEM_PANEL_2:
        menuCBPokemon_ErrorDispSet(sprite, 2);
        break;
    case ERROR00_ITEM_HIDDEN_2:
        winSpriteSetDisp(sprite, false);
        break;
    case ERROR00_ITEM_FACE_2:
        menuCBPokemonEntryDispPokemonFace(window, sprite, _CB.mEntry.entryNo, 2);
        break;
    case ERROR00_ITEM_CURSOR_2_A:
    case ERROR00_ITEM_CURSOR_2_B:
    case ERROR00_ITEM_CURSOR_2_C:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.error00Cursor == 2);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, _CB.mVersus.error00Cursor == 2 && !window->mAccept);
        break;
    case ERROR00_ITEM_LEVEL_2:
        menuCBPokemonLevel(window, _CB.mEntry.entryNo, 2, 1);
        break;
    case ERROR00_ITEM_NAME_2:
        menuCBPokemonName(window, _CB.mEntry.entryNo, 2, 1);
        break;
    case ERROR00_ITEM_MARU_WAKU_2:
        menuCBPokemonMaruWaku_ErrorSet(sprite, 2);
        break;
    case ERROR00_ITEM_HELD_ITEM_2:
        menuCBPokemonItem_ErrorSet(sprite, 2);
        break;

    case ERROR00_ITEM_PANEL_3:
        menuCBPokemon_ErrorDispSet(sprite, 3);
        break;
    case ERROR00_ITEM_HIDDEN_3:
        winSpriteSetDisp(sprite, false);
        break;
    case ERROR00_ITEM_FACE_3:
        menuCBPokemonEntryDispPokemonFace(window, sprite, _CB.mEntry.entryNo, 3);
        break;
    case ERROR00_ITEM_CURSOR_3_A:
    case ERROR00_ITEM_CURSOR_3_B:
    case ERROR00_ITEM_CURSOR_3_C:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.error00Cursor == 3);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, _CB.mVersus.error00Cursor == 3 && !window->mAccept);
        break;
    case ERROR00_ITEM_LEVEL_3:
        menuCBPokemonLevel(window, _CB.mEntry.entryNo, 3, 1);
        break;
    case ERROR00_ITEM_NAME_3:
        menuCBPokemonName(window, _CB.mEntry.entryNo, 3, 1);
        break;
    case ERROR00_ITEM_MARU_WAKU_3:
        menuCBPokemonMaruWaku_ErrorSet(sprite, 3);
        break;
    case ERROR00_ITEM_HELD_ITEM_3:
        menuCBPokemonItem_ErrorSet(sprite, 3);
        break;

    case ERROR00_ITEM_PANEL_4:
        menuCBPokemon_ErrorDispSet(sprite, 4);
        break;
    case ERROR00_ITEM_HIDDEN_4:
        winSpriteSetDisp(sprite, false);
        break;
    case ERROR00_ITEM_FACE_4:
        menuCBPokemonEntryDispPokemonFace(window, sprite, _CB.mEntry.entryNo, 4);
        break;
    case ERROR00_ITEM_CURSOR_4_A:
    case ERROR00_ITEM_CURSOR_4_B:
    case ERROR00_ITEM_CURSOR_4_C:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.error00Cursor == 4);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, _CB.mVersus.error00Cursor == 4 && !window->mAccept);
        break;
    case ERROR00_ITEM_LEVEL_4:
        menuCBPokemonLevel(window, _CB.mEntry.entryNo, 4, 1);
        break;
    case ERROR00_ITEM_NAME_4:
        menuCBPokemonName(window, _CB.mEntry.entryNo, 4, 1);
        break;
    case ERROR00_ITEM_MARU_WAKU_4:
        menuCBPokemonMaruWaku_ErrorSet(sprite, 4);
        break;
    case ERROR00_ITEM_HELD_ITEM_4:
        menuCBPokemonItem_ErrorSet(sprite, 4);
        break;

    case ERROR00_ITEM_PANEL_5:
        menuCBPokemon_ErrorDispSet(sprite, 5);
        break;
    case ERROR00_ITEM_HIDDEN_5:
        winSpriteSetDisp(sprite, false);
        break;
    case ERROR00_ITEM_FACE_5:
        menuCBPokemonEntryDispPokemonFace(window, sprite, _CB.mEntry.entryNo, 5);
        break;
    case ERROR00_ITEM_CURSOR_5_A:
    case ERROR00_ITEM_CURSOR_5_B:
    case ERROR00_ITEM_CURSOR_5_C:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.error00Cursor == 5);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, _CB.mVersus.error00Cursor == 5 && !window->mAccept);
        break;
    case ERROR00_ITEM_LEVEL_5:
        menuCBPokemonLevel(window, _CB.mEntry.entryNo, 5, 1);
        break;
    case ERROR00_ITEM_NAME_5:
        menuCBPokemonName(window, _CB.mEntry.entryNo, 5, 1);
        break;
    case ERROR00_ITEM_MARU_WAKU_5:
        menuCBPokemonMaruWaku_ErrorSet(sprite, 5);
        break;
    case ERROR00_ITEM_HELD_ITEM_5:
        menuCBPokemonItem_ErrorSet(sprite, 5);
        break;

    case ERROR00_ITEM_OK_CURSOR:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.error00Cursor == ERROR00_CURSOR_OK);
        menuCB_Cursol_Disp_AlphaSet(window, sprite,
                                    _CB.mVersus.error00Cursor == ERROR00_CURSOR_OK && !window->mAccept);
        break;
    case ERROR00_ITEM_GUIDE:
        if (windowSearchID(MENU_ID_CB_ERROR01) != NULL) {
            sprite->mMsgID = 0;
        } else {
            menuCBMessageCenterDisp(window, sprite, MSG_CB_ENTRY_VIOLATION_CANCEL);
        }
        break;
    case ERROR00_ITEM_OK_BUTTON:
        menuCB_SpriteDispCheckONorOFF(sprite, windowSearchID(MENU_ID_CB_ERROR01) == NULL);
        break;
    case ERROR00_ITEM_TITLE:
        sprite->mMsgID = MSG_CB_ENTRY_RULE_VIOLATION;
        break;
    }
}

extern "C" void menuTool_error00_Button(tagWINDOW_WORK *window)
{
    if (pauseIsPause() != 0) {
        return;
    }
    if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) != 0) {
        window->mAccept = 1;
        menuCB_SE_Play(MENU_SE_CONFIRM);
        return;
    }
    if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) != 0) {
        window->mAccept = 1;
        _CB.mMenuResult.error00Confirmed = 1;
        menuCB_SE_Play(MENU_SE_CANCEL);
        return;
    }
    if (_CB.mEntry.error00LastCursor != -1) {
        if ((windowGetKeyRepeat() & WINDOW_KEY_UP) != 0) {
            if (_CB.mVersus.error00Cursor == ERROR00_CURSOR_OK) {
                _CB.mVersus.error00Cursor = _CB.mEntry.error00LastCursor;
                menuCB_SE_Play(MENU_SE_CURSOR);
                return;
            } else if (_CB.mVersus.error00Cursor != 0) {
                --_CB.mVersus.error00Cursor;
                menuCB_SE_Play(MENU_SE_CURSOR);
                return;
            }
        }
        if ((windowGetKeyRepeat() & WINDOW_KEY_DOWN) != 0) {
            if (_CB.mVersus.error00Cursor < _CB.mEntry.error00LastCursor) {
                ++_CB.mVersus.error00Cursor;
                menuCB_SE_Play(MENU_SE_CURSOR);
                return;
            }
        }
        if (((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) &
             (WINDOW_KEY_LEFT | WINDOW_KEY_RIGHT)) != 0) {
            if (_CB.mVersus.error00Cursor == ERROR00_CURSOR_OK) {
                _CB.mVersus.error00Cursor = 0;
                menuCB_SE_Play(MENU_SE_CURSOR);
            } else {
                _CB.mVersus.error00Cursor = ERROR00_CURSOR_OK;
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
        }
    } else {
        _CB.mVersus.error00Cursor = ERROR00_CURSOR_OK;
    }
}

extern "C" void menuTool_error00_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    menuCB_AlphaGet(window);
}

extern "C" void menuCB_Tunaide03_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case ITEM_TEAM_GUIDE:
        sprite->mMsgID = MSG_CB_GROUP_BATTLE_SELECT_COMBINATION;
        break;
    case ITEM_MESSAGE:
        menuCBMessageCenterDisp(window, sprite, MSG_CB_CANCEL);
        break;
    case ITEM_TRAINER_FACE_0_A:
    case ITEM_TRAINER_FACE_0_B:
    case ITEM_TRAINER_FACE_0_C: {
        u32 face = toolbattle_trainerFace(0);
        menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(trainerFaceSpriteIDs[face]));
        break;
    }
    case ITEM_TRAINER_FACE_1_A:
    case ITEM_TRAINER_FACE_1_B:
    case ITEM_TRAINER_FACE_1_C: {
        u32 face = toolbattle_trainerFace(1);
        menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(trainerFaceSpriteIDs[face]));
        break;
    }
    case ITEM_TRAINER_FACE_2_A:
    case ITEM_TRAINER_FACE_2_B:
    case ITEM_TRAINER_FACE_2_C: {
        u32 face = toolbattle_trainerFace(2);
        menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(trainerFaceSpriteIDs[face]));
        break;
    }
    case ITEM_TRAINER_FACE_3_A:
    case ITEM_TRAINER_FACE_3_B:
    case ITEM_TRAINER_FACE_3_C: {
        u32 face = toolbattle_trainerFace(3);
        menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(trainerFaceSpriteIDs[face]));
        break;
    }
    case ITEM_TEAM_LAYOUT_0_A:
    case ITEM_TEAM_LAYOUT_0_B:
    case ITEM_TEAM_LAYOUT_0_C:
    case ITEM_TEAM_LAYOUT_0_D:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mTeamSelect == 0);
        break;
    case ITEM_TEAM_LAYOUT_1_A:
    case ITEM_TEAM_LAYOUT_1_B:
    case ITEM_TEAM_LAYOUT_1_C:
    case ITEM_TEAM_LAYOUT_1_D:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mTeamSelect == 1);
        break;
    case ITEM_TEAM_LAYOUT_2_A:
    case ITEM_TEAM_LAYOUT_2_B:
    case ITEM_TEAM_LAYOUT_2_C:
    case ITEM_TEAM_LAYOUT_2_D:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mTeamSelect == 2);
        break;
    case ITEM_TEAM_LAYOUT_3:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mTeamSelect == 3);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, true);
        break;
    case ITEM_TRAINER_NAME_0_A:
    case ITEM_TRAINER_NAME_0_B:
    case ITEM_TRAINER_NAME_0_C:
        toobattle_drawHeroName(window, 0);
        break;
    case ITEM_TRAINER_NAME_1_A:
    case ITEM_TRAINER_NAME_1_B:
    case ITEM_TRAINER_NAME_1_C:
        toobattle_drawHeroName(window, 1);
        break;
    case ITEM_TRAINER_NAME_2_A:
    case ITEM_TRAINER_NAME_2_B:
    case ITEM_TRAINER_NAME_2_C:
        toobattle_drawHeroName(window, 2);
        break;
    case ITEM_TRAINER_NAME_3_A:
    case ITEM_TRAINER_NAME_3_B:
    case ITEM_TRAINER_NAME_3_C:
        toobattle_drawHeroName(window, 3);
        break;
    }
}

extern "C" void menuTool_tunaide03_Button(tagWINDOW_WORK *window)
{
    if (pauseIsPause()) {
        return;
    }

    if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
        window->mAccept = 1;
        menuCB_SE_Play(MENU_SE_CONFIRM);
    } else if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
        window->mAccept = 1;
        window->mCancel = 1;
        _CB.mMenuResult.mTeamSelectCancel = 1;
        menuCB_SE_Play(MENU_SE_CANCEL);
    } else {
        if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & (WINDOW_KEY_UP | WINDOW_KEY_DOWN)) {
            switch (_CB.mVersus.mTeamSelect) {
            case 0:
                _CB.mVersus.mTeamSelect = 2;
                break;
            case 1:
                _CB.mVersus.mTeamSelect = 3;
                break;
            case 2:
                _CB.mVersus.mTeamSelect = 0;
                break;
            case 3:
                _CB.mVersus.mTeamSelect = 1;
                break;
            }
            menuCB_SE_Play(MENU_SE_CURSOR);
        }
        if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & (WINDOW_KEY_LEFT | WINDOW_KEY_RIGHT)) {
            switch (_CB.mVersus.mTeamSelect) {
            case 0:
                _CB.mVersus.mTeamSelect = 1;
                break;
            case 1:
                _CB.mVersus.mTeamSelect = 0;
                break;
            case 2:
                _CB.mVersus.mTeamSelect = 3;
                break;
            case 3:
                _CB.mVersus.mTeamSelect = 2;
                break;
            }
            menuCB_SE_Play(MENU_SE_CURSOR);
        }
    }
}

extern "C" void menuTool_tunaide03_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    if (menuCB_GetDisconnectedGBA() != 0) {
        _CB.mGba.mTeamSelectGbaDisconnected = 1;
        window->mAccept = 1;
        window->mCancel = 1;
    }
    menuCB_AlphaGet(window);
}

extern "C" void menuCB_Tunaide02_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TUNAIDE02_GUIDE:
        if (tunaide02_last_kakunin_flag == 0) {
            sprite->mMsgID = MSG_CB_RULE_CONFIRM_START_HELP;
        } else {
            sprite->mMsgID = MSG_CB_PRESS_START_PLAYER_1;
        }
        break;
    case TUNAIDE02_SLOT0_START:
        menuCB_SpriteDispCheckONorOFF(sprite, tunaide02_last_kakunin_flag == 1);
        break;
    case TUNAIDE02_SLOT1_START:
        menuCB_SpriteDispCheckONorOFF(sprite, tunaide02_last_kakunin_flag == 2);
        break;

    // slot 0: used in multi battles or when trainer 0 has no face.
    case TUNAIDE02_SLOT0_READY:
        menuCB_SpriteDispCheckONorOFF(sprite, (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT0_BIT) && tunaide02_last_kakunin_flag != 1);
        break;
    case TUNAIDE02_SLOT0_EMPTY_0:
    case TUNAIDE02_SLOT0_EMPTY_1:
    case TUNAIDE02_SLOT0_EMPTY_2:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.battleMode != TUNAIDE02_BATTLE_MODE_MULTI && toolbattle_trainerFace(0) != 0);
        break;
    case TUNAIDE02_SLOT0_FRAME_0:
    case TUNAIDE02_SLOT0_FRAME_1:
    case TUNAIDE02_SLOT0_FRAME_2:
    case TUNAIDE02_SLOT0_FRAME_3:
    case TUNAIDE02_SLOT0_FRAME_4:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI || toolbattle_trainerFace(0) == 0);
        break;
    case TUNAIDE02_SLOT0_WAIT_0:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI || toolbattle_trainerFace(0) == 0) {
            if (tunaide02_last_kakunin_flag == 1) {
                winSpriteSetDisp(sprite, true);
            } else {
                menuCB_SpriteDispCheckONorOFF(sprite, (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT0_BIT) == 0);
            }
        } else {
            winSpriteSetDisp(sprite, false);
        }
        break;
    case TUNAIDE02_SLOT0_WAIT_1:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI || toolbattle_trainerFace(0) == 0) {
            menuCB_SpriteDispCheckONorOFF(sprite, (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT0_BIT) == 0);
        } else {
            winSpriteSetDisp(sprite, false);
        }
        break;
    case TUNAIDE02_SLOT0_PROMPT:
        if (tunaide02_last_kakunin_flag == 1) {
            sprite->mMsgID = MSG_CB_ENTRY_EXIT;
        } else if (toolbattle_trainerFace(0) == 0 || _CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            if (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT0_BIT) {
                sprite->mMsgID = 0;
            } else {
                sprite->mMsgID = MSG_CB_ENTRY_NO;
            }
        } else {
            sprite->mMsgID = 0;
        }
        break;
    case TUNAIDE02_SLOT0_PROMPT_SHADOW:
        if (tunaide02_last_kakunin_flag == 1) {
            sprite->mMsgID = MSG_CB_ENTRY_BEGIN;
        } else if (toolbattle_trainerFace(0) == 0 || _CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            if (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT0_BIT) {
                sprite->mMsgID = 0;
            } else {
                sprite->mMsgID = MSG_CB_ENTRY_OKAY;
            }
        } else {
            sprite->mMsgID = 0;
        }
        break;
    case TUNAIDE02_SLOT0_PANEL:
        sprite->mMsgID = MSG_CB_SOCKET_1;
        break;
    case TUNAIDE02_SLOT0_FRAME_5:
        menuCB_SpriteDispCheckONorOFF(sprite, toolbattle_trainerFace(0) == 0 || _CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI);
        break;
    case TUNAIDE02_SLOT0_PLATE:
        if (toolbattle_trainerFace(0) == 0) {
            menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(tunaide02PlateSpriteIDs[1]));
        } else if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(tunaide02PlateSpriteIDs[0]));
        } else {
            menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(tunaide02PlateSpriteIDs[1]));
        }
        break;
    case TUNAIDE02_SLOT0_FACE:
        if (toolbattle_trainerFace(0) == 0 || _CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(tunaide02_face_sprite[toolbattle_trainerFace(0)]));
        } else {
            winSpriteSetDisp(sprite, false);
        }
        break;
    case TUNAIDE02_SLOT0_HERO_ID:
        if (toolbattle_trainerFace(0) == 0 || _CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            toolbattle_drawHeroID(window, 0);
        }
        break;
    case TUNAIDE02_SLOT0_HERO_NAME:
        if (toolbattle_trainerFace(0) == 0 || _CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            toobattle_drawHeroName(window, 0);
        }
        break;

    // slot 1: always used.
    case TUNAIDE02_SLOT1_READY:
        menuCB_SpriteDispCheckONorOFF(sprite, (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT1_BIT) && tunaide02_last_kakunin_flag != 2);
        break;
    case TUNAIDE02_SLOT1_WAIT_0:
        if (tunaide02_last_kakunin_flag == 2) {
            winSpriteSetDisp(sprite, true);
        } else {
            menuCB_SpriteDispCheckONorOFF(sprite, (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT1_BIT) == 0);
        }
        break;
    case TUNAIDE02_SLOT1_WAIT_1:
        menuCB_SpriteDispCheckONorOFF(sprite, (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT1_BIT) == 0);
        break;
    case TUNAIDE02_SLOT1_PROMPT:
        if (tunaide02_last_kakunin_flag == 2) {
            sprite->mMsgID = MSG_CB_ENTRY_EXIT;
        } else if (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT1_BIT) {
            sprite->mMsgID = 0;
        } else {
            sprite->mMsgID = MSG_CB_ENTRY_NO;
        }
        break;
    case TUNAIDE02_SLOT1_PROMPT_SHADOW:
        if (tunaide02_last_kakunin_flag == 2) {
            sprite->mMsgID = MSG_CB_ENTRY_BEGIN;
        } else if (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT1_BIT) {
            sprite->mMsgID = 0;
        } else {
            sprite->mMsgID = MSG_CB_ENTRY_OKAY;
        }
        break;
    case TUNAIDE02_SLOT1_PANEL:
        sprite->mMsgID = MSG_CB_SOCKET_2;
        break;
    case TUNAIDE02_SLOT1_MARK:
        if (toolbattle_trainerFace(0) == 0 || _CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            winSpriteSetDisp(sprite, true);
        } else {
            menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(tunaideSlotMarkSpriteIDs[0]));
        }
        break;
    case TUNAIDE02_SLOT1_FACE:
        if (toolbattle_trainerFace(0) == 0 || _CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(tunaide02_face_sprite[toolbattle_trainerFace(1)]));
        } else {
            menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(tunaide02_face_sprite[toolbattle_trainerFace(0)]));
        }
        break;
    case TUNAIDE02_SLOT1_HERO_ID:
        if (toolbattle_trainerFace(0) == 0 || _CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            toolbattle_drawHeroID(window, 1);
        } else {
            toolbattle_drawHeroID(window, 0);
        }
        break;
    case TUNAIDE02_SLOT1_HERO_NAME:
        if (toolbattle_trainerFace(0) == 0 || _CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            toobattle_drawHeroName(window, 1);
        } else {
            toobattle_drawHeroName(window, 0);
        }
        break;

    // slot 2: used in multi battles or when trainer 0 has a face.
    case TUNAIDE02_SLOT2_READY:
        menuCB_SpriteDispCheckONorOFF(sprite, (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT2_BIT) != 0);
        break;
    case TUNAIDE02_SLOT2_FRAME_0:
    case TUNAIDE02_SLOT2_FRAME_1:
    case TUNAIDE02_SLOT2_FRAME_2:
    case TUNAIDE02_SLOT2_FRAME_3:
    case TUNAIDE02_SLOT2_FRAME_4:
    case TUNAIDE02_SLOT2_FRAME_5:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI || toolbattle_trainerFace(0) != 0);
        break;
    case TUNAIDE02_SLOT2_WAIT_0:
    case TUNAIDE02_SLOT2_WAIT_1:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI || toolbattle_trainerFace(0) != 0) {
            menuCB_SpriteDispCheckONorOFF(sprite, (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT2_BIT) == 0);
        } else {
            winSpriteSetDisp(sprite, false);
        }
        break;
    case TUNAIDE02_SLOT2_PROMPT:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI || toolbattle_trainerFace(0) != 0) {
            if (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT2_BIT) {
                sprite->mMsgID = 0;
            } else {
                sprite->mMsgID = MSG_CB_ENTRY_NO;
            }
        } else {
            sprite->mMsgID = 0;
        }
        break;
    case TUNAIDE02_SLOT2_PROMPT_SHADOW:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI || toolbattle_trainerFace(0) != 0) {
            if (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT2_BIT) {
                sprite->mMsgID = 0;
            } else {
                sprite->mMsgID = MSG_CB_ENTRY_OKAY;
            }
        } else {
            sprite->mMsgID = 0;
        }
        break;
    case TUNAIDE02_SLOT2_PANEL:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI || toolbattle_trainerFace(0) != 0) {
            sprite->mMsgID = MSG_CB_SOCKET_3;
        } else {
            sprite->mMsgID = 0;
        }
        break;
    case TUNAIDE02_SLOT2_MARK:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            winSpriteSetDisp(sprite, true);
        } else if (toolbattle_trainerFace(0) != 0) {
            menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(tunaideSlotMarkSpriteIDs[1]));
        } else {
            winSpriteSetDisp(sprite, false);
        }
        break;
    case TUNAIDE02_SLOT2_FACE:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(tunaide02_face_sprite[toolbattle_trainerFace(2)]));
        } else if (toolbattle_trainerFace(0) != 0) {
            menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(tunaide02_face_sprite[toolbattle_trainerFace(1)]));
        } else {
            winSpriteSetDisp(sprite, false);
        }
        break;
    case TUNAIDE02_SLOT2_HERO_ID:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            toolbattle_drawHeroID(window, 2);
        } else if (toolbattle_trainerFace(0) != 0) {
            toolbattle_drawHeroID(window, 1);
        }
        break;
    case TUNAIDE02_SLOT2_HERO_NAME:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            toobattle_drawHeroName(window, 2);
        } else if (toolbattle_trainerFace(0) != 0) {
            toobattle_drawHeroName(window, 1);
        }
        break;

    // slot 3: multi battles only.
    case TUNAIDE02_SLOT3_READY:
        menuCB_SpriteDispCheckONorOFF(sprite, (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT3_BIT) != 0);
        break;
    case TUNAIDE02_SLOT3_FRAME_0:
    case TUNAIDE02_SLOT3_FRAME_1:
    case TUNAIDE02_SLOT3_FRAME_2:
    case TUNAIDE02_SLOT3_FRAME_3:
    case TUNAIDE02_SLOT3_FRAME_4:
    case TUNAIDE02_SLOT3_FRAME_5:
    case TUNAIDE02_SLOT3_FRAME_6:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI);
        break;
    case TUNAIDE02_SLOT3_WAIT_0:
    case TUNAIDE02_SLOT3_WAIT_1:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            menuCB_SpriteDispCheckONorOFF(sprite, (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT3_BIT) == 0);
        } else {
            winSpriteSetDisp(sprite, false);
        }
        break;
    case TUNAIDE02_SLOT3_PROMPT:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            if (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT3_BIT) {
                sprite->mMsgID = 0;
            } else {
                sprite->mMsgID = MSG_CB_ENTRY_NO;
            }
        } else {
            sprite->mMsgID = 0;
        }
        break;
    case TUNAIDE02_SLOT3_PROMPT_SHADOW:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            if (_CB.mEntry.mTunaide02TempBuff & TUNAIDE02_SLOT3_BIT) {
                sprite->mMsgID = 0;
            } else {
                sprite->mMsgID = MSG_CB_ENTRY_OKAY;
            }
        } else {
            sprite->mMsgID = 0;
        }
        break;
    case TUNAIDE02_SLOT3_PANEL:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            sprite->mMsgID = MSG_CB_SOCKET_4;
        } else {
            sprite->mMsgID = 0;
        }
        break;
    case TUNAIDE02_SLOT3_FACE:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(tunaide02_face_sprite[toolbattle_trainerFace(3)]));
        } else {
            winSpriteSetDisp(sprite, false);
        }
        break;
    case TUNAIDE02_SLOT3_HERO_ID:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            toolbattle_drawHeroID(window, 3);
        }
        break;
    case TUNAIDE02_SLOT3_HERO_NAME:
        if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
            toobattle_drawHeroName(window, 3);
        }
        break;
    }
}

extern "C" void menuTool_tunaide02_Button(tagWINDOW_WORK *window)
{
    u8 ports[4] = { 1, 2, 4, 8 };
    u16 trg[4];
    s32 i;

    if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
        for (i = 0; i < 4; i++) {
            trg[i] = windowGetPortKeyInfo(ports[toolentryTaisenGetControlerType(i) - 1])->mKeyTrg;
        }
        if (_CB.mEntry.mTunaide02TempBuff == TUNAIDE02_SLOT_ALL) {
            tunaide02_last_kakunin_flag = 1;
            if (trg[0] & WINDOW_KEY_CANCEL) {
                window->mAccept = 1;
                window->mCancel = 1;
                _CB.mMenuResult.mTunaide02Cancel = 1;
                menuCB_SE_Play(MENU_SE_CANCEL);
            } else if (trg[0] & TUNAIDE02_KEY_START) {
                window->mAccept = 1;
                menuCB_SE_Play(MENU_SE_CONFIRM);
            }
        } else {
            tunaide02_last_kakunin_flag = 0;
            if ((trg[0] & WINDOW_KEY_ACCEPT) && !toolBattle_tunaideMenu02menuTempBuffGet(TUNAIDE02_SLOT0_BIT)) {
                toolBattle_tunaideMenu02menuTempBuffSet(TUNAIDE02_SLOT0_BIT);
                menuCB_SE_Play(MENU_SE_CONFIRM);
            }
            if ((trg[1] & WINDOW_KEY_ACCEPT) && !toolBattle_tunaideMenu02menuTempBuffGet(TUNAIDE02_SLOT1_BIT)) {
                toolBattle_tunaideMenu02menuTempBuffSet(TUNAIDE02_SLOT1_BIT);
                menuCB_SE_Play(MENU_SE_CONFIRM);
            }
            if ((trg[2] & WINDOW_KEY_ACCEPT) && !toolBattle_tunaideMenu02menuTempBuffGet(TUNAIDE02_SLOT2_BIT)) {
                toolBattle_tunaideMenu02menuTempBuffSet(TUNAIDE02_SLOT2_BIT);
                menuCB_SE_Play(MENU_SE_CONFIRM);
            }
            if ((trg[3] & WINDOW_KEY_ACCEPT) && !toolBattle_tunaideMenu02menuTempBuffGet(TUNAIDE02_SLOT3_BIT)) {
                toolBattle_tunaideMenu02menuTempBuffSet(TUNAIDE02_SLOT3_BIT);
                menuCB_SE_Play(MENU_SE_CONFIRM);
            }
            if ((trg[0] | trg[1] | trg[2] | trg[3]) & WINDOW_KEY_CANCEL) {
                window->mAccept = 1;
                window->mCancel = 1;
                _CB.mMenuResult.mTunaide02Cancel = 1;
                menuCB_SE_Play(MENU_SE_CANCEL);
            }
        }
    } else if (toolbattle_trainerFace(0) != 0) {
        trg[1] = windowGetPortKeyInfo(ports[toolentryTaisenGetControlerType(1) - 1])->mKeyTrg;
        trg[2] = windowGetPortKeyInfo(ports[toolentryTaisenGetControlerType(2) - 1])->mKeyTrg;
        if (_CB.mEntry.mTunaide02TempBuff == (TUNAIDE02_SLOT1_BIT | TUNAIDE02_SLOT2_BIT)) {
            tunaide02_last_kakunin_flag = 2;
            if (trg[1] & WINDOW_KEY_CANCEL) {
                window->mAccept = 1;
                window->mCancel = 1;
                _CB.mMenuResult.mTunaide02Cancel = 1;
                menuCB_SE_Play(MENU_SE_CANCEL);
            } else if (trg[1] & TUNAIDE02_KEY_START) {
                window->mAccept = 1;
                menuCB_SE_Play(MENU_SE_CONFIRM);
            }
        } else {
            tunaide02_last_kakunin_flag = 0;
            if ((trg[1] & WINDOW_KEY_ACCEPT) && !toolBattle_tunaideMenu02menuTempBuffGet(TUNAIDE02_SLOT1_BIT)) {
                toolBattle_tunaideMenu02menuTempBuffSet(TUNAIDE02_SLOT1_BIT);
                menuCB_SE_Play(MENU_SE_CONFIRM);
            }
            if ((trg[2] & WINDOW_KEY_ACCEPT) && !toolBattle_tunaideMenu02menuTempBuffGet(TUNAIDE02_SLOT2_BIT)) {
                toolBattle_tunaideMenu02menuTempBuffSet(TUNAIDE02_SLOT2_BIT);
                menuCB_SE_Play(MENU_SE_CONFIRM);
            }
            if ((trg[1] | trg[2]) & WINDOW_KEY_CANCEL) {
                window->mAccept = 1;
                window->mCancel = 1;
                _CB.mMenuResult.mTunaide02Cancel = 1;
                menuCB_SE_Play(MENU_SE_CANCEL);
            }
        }
    } else {
        trg[0] = windowGetPortKeyInfo(ports[toolentryTaisenGetControlerType(0) - 1])->mKeyTrg;
        trg[1] = windowGetPortKeyInfo(ports[toolentryTaisenGetControlerType(1) - 1])->mKeyTrg;
        if (_CB.mEntry.mTunaide02TempBuff == (TUNAIDE02_SLOT0_BIT | TUNAIDE02_SLOT1_BIT)) {
            tunaide02_last_kakunin_flag = 1;
            if (trg[0] & WINDOW_KEY_CANCEL) {
                window->mAccept = 1;
                window->mCancel = 1;
                _CB.mMenuResult.mTunaide02Cancel = 1;
                menuCB_SE_Play(MENU_SE_CANCEL);
            } else if (trg[0] & TUNAIDE02_KEY_START) {
                window->mAccept = 1;
                menuCB_SE_Play(MENU_SE_CONFIRM);
            }
        } else {
            tunaide02_last_kakunin_flag = 0;
            if ((trg[0] & WINDOW_KEY_ACCEPT) && !toolBattle_tunaideMenu02menuTempBuffGet(TUNAIDE02_SLOT0_BIT)) {
                toolBattle_tunaideMenu02menuTempBuffSet(TUNAIDE02_SLOT0_BIT);
                menuCB_SE_Play(MENU_SE_CONFIRM);
            }
            if ((trg[1] & WINDOW_KEY_ACCEPT) && !toolBattle_tunaideMenu02menuTempBuffGet(TUNAIDE02_SLOT1_BIT)) {
                toolBattle_tunaideMenu02menuTempBuffSet(TUNAIDE02_SLOT1_BIT);
                menuCB_SE_Play(MENU_SE_CONFIRM);
            }
            if ((trg[0] | trg[1]) & WINDOW_KEY_CANCEL) {
                window->mAccept = 1;
                window->mCancel = 1;
                _CB.mMenuResult.mTunaide02Cancel = 1;
                menuCB_SE_Play(MENU_SE_CANCEL);
            }
        }
    }
}

extern "C" void menuTool_tunaide02_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    if (menuCB_GetDisconnectedGBA() != 0) {
        _CB.mGba.mGbaDisconnected = 1;
        window->mAccept = 1;
        window->mCancel = 1;
    }
}

extern "C" void menuCB_Tunaide01_4_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case RULE_SECOND_OPTION_CHECK_0: menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_EDITING && _CB.mVersus.mRuleNo == TUNAIDE_RULE_ANYTHING_GOES); break;
    case RULE_SECOND_OPTION_CHECK_1: menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_EDITING && _CB.mVersus.mRuleNo == TUNAIDE_RULE_LEVEL_50); break;
    case RULE_SECOND_OPTION_CHECK_2: menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_EDITING && _CB.mVersus.mRuleNo == TUNAIDE_RULE_LEVEL_100); break;
    case RULE_SECOND_OPTION_CHECK_3: menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_EDITING && _CB.mVersus.mRuleNo == TUNAIDE_RULE_EDIT_1); break;
    case RULE_SECOND_OPTION_CHECK_4: menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_EDITING && _CB.mVersus.mRuleNo == TUNAIDE_RULE_EDIT_2); break;
    case RULE_SECOND_OPTION_CHECK_5: menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_EDITING && _CB.mVersus.mRuleNo == TUNAIDE_RULE_EDIT_3); break;
    case RULE_FIRST_OPTION_CHECK_0: menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleSelect != TUNAIDE_RULE_SELECT_EDITING && _CB.mVersus.mRuleNo == TUNAIDE_RULE_ANYTHING_GOES); break;
    case RULE_FIRST_OPTION_CHECK_1: menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleSelect != TUNAIDE_RULE_SELECT_EDITING && _CB.mVersus.mRuleNo == TUNAIDE_RULE_LEVEL_50); break;
    case RULE_FIRST_OPTION_CHECK_2: menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleSelect != TUNAIDE_RULE_SELECT_EDITING && _CB.mVersus.mRuleNo == TUNAIDE_RULE_LEVEL_100); break;
    case RULE_FIRST_OPTION_CHECK_3: menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleSelect != TUNAIDE_RULE_SELECT_EDITING && _CB.mVersus.mRuleNo == TUNAIDE_RULE_EDIT_1); break;
    case RULE_FIRST_OPTION_CHECK_4: menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleSelect != TUNAIDE_RULE_SELECT_EDITING && _CB.mVersus.mRuleNo == TUNAIDE_RULE_EDIT_2); break;
    case RULE_FIRST_OPTION_CHECK_5: menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleSelect != TUNAIDE_RULE_SELECT_EDITING && _CB.mVersus.mRuleNo == TUNAIDE_RULE_EDIT_3); break;
    case RULE_TRAINER_NAME_0:
        menuCBRuleSetSpriteColor(sprite, _CB.mVersus.mRuleNo == TUNAIDE_RULE_ANYTHING_GOES);
        menuCBTrainerNameDraw(window, sprite, 0);
        break;
    case RULE_TRAINER_NAME_1:
        menuCBRuleSetSpriteColor(sprite, _CB.mVersus.mRuleNo == TUNAIDE_RULE_LEVEL_50);
        menuCBTrainerNameDraw(window, sprite, 1);
        break;
    case RULE_TRAINER_NAME_2:
        menuCBRuleSetSpriteColor(sprite, _CB.mVersus.mRuleNo == TUNAIDE_RULE_LEVEL_100);
        menuCBTrainerNameDraw(window, sprite, 2);
        break;
    case RULE_TRAINER_NAME_3:
        menuCBRuleSetSpriteColor(sprite, _CB.mVersus.mRuleNo == TUNAIDE_RULE_EDIT_1);
        menuCBTrainerNameDraw(window, sprite, 3);
        break;
    case RULE_TRAINER_NAME_4:
        menuCBRuleSetSpriteColor(sprite, _CB.mVersus.mRuleNo == TUNAIDE_RULE_EDIT_2);
        menuCBTrainerNameDraw(window, sprite, 4);
        break;
    case RULE_TRAINER_NAME_5:
        menuCBRuleSetSpriteColor(sprite, _CB.mVersus.mRuleNo == TUNAIDE_RULE_EDIT_3);
        menuCBTrainerNameDraw(window, sprite, 5);
        break;
    }
}

extern "C" void menuTool_tunaide01_4_Button(tagWINDOW_WORK *)
{
}

extern "C" void menuTool_tunaide01_4_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    menuCB_MenuDispCheckONorOFF_TUNAIDESUB(window, TUNAIDE01_RULE_PAGE);
}

extern "C" {
void menuCB_Tunaide01_3_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
}

// Disp callback of the tunaide carousel. The window shows one entry of
// the field sprite table; when the selection moves, the two panels are slid past each
// other by _CB.mEntry.tunaideSlide before the new entry is shown.
void menuCB_Tunaide01_3_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TUNAIDE_FIELD_ITEM:
        if (_CB.mEntry.tunaideSlide == FIELD_SLIDE_IDLE) {
            menuCBSpriteSetData(
                sprite, menuSpriteBiosGetPtr(field_sprite[_CB.mVersus.mStageMode.tunaideSelect]));
            break;
        }
        winSpriteSetDisp(sprite, false);
        if (_CB.mEntry.tunaideSlide != FIELD_SLIDE_IDLE) {
            switch (_CB.mEntry.tunaideSlide) {
            case FIELD_SLIDE_FROM_TOP_START:
                field_anime.mPanel.mX = 0;
                field_anime.mPanel.mY = 0;
                field_anime.mPanel.mWidth = 278;
                field_anime.mPanel.mHeight = 0;
                field_anime.mPanel.mColor = 0xFFFFFFFF;
                field_anime.mPanel.mSpriteID =
                    (u16)field_sprite[_CB.mVersus.mStageMode.tunaideSelect];
                field_anime.mPanel.mSpriteX = 0;
                field_anime.mPanel.mSpriteY = 167;
                field_anime.mPanel.mFlags = 0;
                field_anime.mOutgoing.mX = 0;
                field_anime.mOutgoing.mY = 0;
                field_anime.mOutgoing.mWidth = 278;
                field_anime.mOutgoing.mHeight = 167;
                field_anime.mOutgoing.mColor = 0xFFFFFFFF;
                field_anime.mOutgoing.mSpriteID =
                    (u16)field_sprite[_CB.mVersus.tunaideSelectPrev];
                field_anime.mOutgoing.mSpriteX = 0;
                field_anime.mOutgoing.mSpriteY = 0;
                field_anime.mOutgoing.mFlags = 0;
                _CB.mEntry.tunaideSlide = FIELD_SLIDE_FROM_TOP;
                break;
            case FIELD_SLIDE_FROM_BOTTOM_START:
                field_anime.mPanel.mX = 0;
                field_anime.mPanel.mY = 167;
                field_anime.mPanel.mWidth = 278;
                field_anime.mPanel.mHeight = 0;
                field_anime.mPanel.mColor = 0xFFFFFFFF;
                field_anime.mPanel.mSpriteID =
                    (u16)field_sprite[_CB.mVersus.mStageMode.tunaideSelect];
                field_anime.mPanel.mSpriteX = 0;
                field_anime.mPanel.mSpriteY = 0;
                field_anime.mPanel.mFlags = 0;
                field_anime.mOutgoing.mX = 0;
                field_anime.mOutgoing.mY = 0;
                field_anime.mOutgoing.mWidth = 278;
                field_anime.mOutgoing.mHeight = 167;
                field_anime.mOutgoing.mColor = 0xFFFFFFFF;
                field_anime.mOutgoing.mSpriteID =
                    (u16)field_sprite[_CB.mVersus.tunaideSelectPrev];
                field_anime.mOutgoing.mSpriteX = 0;
                field_anime.mOutgoing.mSpriteY = 0;
                field_anime.mOutgoing.mFlags = 0;
                _CB.mEntry.tunaideSlide = FIELD_SLIDE_FROM_BOTTOM;
                break;
            case FIELD_SLIDE_FROM_TOP:
                field_anime.mPanel.mHeight += 15;
                if (field_anime.mPanel.mHeight >= 167) {
                    field_anime.mPanel.mHeight = 0;
                    _CB.mEntry.tunaideSlide = FIELD_SLIDE_IDLE;
                    winSpriteSetDisp(sprite, true);
                    menuCBSpriteSetData(
                        sprite,
                        menuSpriteBiosGetPtr(field_sprite[_CB.mVersus.mStageMode.tunaideSelect]));
                }
                {
                    FIELD_ANIME_PANEL *panel = &field_anime.mPanel;
                    panel->mSpriteY = 167 - panel->mHeight;
                    field_anime.mOutgoing.mY = panel->mHeight;
                    field_anime.mOutgoing.mHeight = 167 - panel->mHeight;
                }
                break;
            case FIELD_SLIDE_FROM_BOTTOM:
                field_anime.mPanel.mHeight += 15;
                if (field_anime.mPanel.mHeight >= 167) {
                    field_anime.mPanel.mHeight = 0;
                    _CB.mEntry.tunaideSlide = FIELD_SLIDE_IDLE;
                    winSpriteSetDisp(sprite, true);
                    menuCBSpriteSetData(
                        sprite,
                        menuSpriteBiosGetPtr(field_sprite[_CB.mVersus.mStageMode.tunaideSelect]));
                }
                {
                    FIELD_ANIME_PANEL *panel = &field_anime.mPanel;
                    panel->mY = 167 - panel->mHeight;
                    field_anime.mOutgoing.mSpriteY = panel->mHeight;
                    field_anime.mOutgoing.mHeight = 167 - panel->mHeight;
                }
                break;
            }
        }
        break;
    case TUNAIDE_FIELD_INCOMING_ITEM:
        if (_CB.mEntry.tunaideSlide != FIELD_SLIDE_IDLE) {
            windowDrawSprite3(field_anime.mPanel.mX, field_anime.mPanel.mY,
                        field_anime.mPanel.mWidth, field_anime.mPanel.mHeight,
                        field_anime.mPanel.mColor, window,
                        field_anime.mPanel.mSpriteID,
                        field_anime.mPanel.mSpriteX,
                        field_anime.mPanel.mSpriteY,
                        field_anime.mPanel.mWidth,
                        field_anime.mPanel.mHeight,
                        field_anime.mPanel.mFlags, window->mLayerID);
        }
        break;
    case TUNAIDE_FIELD_OUTGOING_ITEM:
        if (_CB.mEntry.tunaideSlide != FIELD_SLIDE_IDLE) {
            windowDrawSprite3(field_anime.mOutgoing.mX,
                        field_anime.mOutgoing.mY,
                        field_anime.mOutgoing.mWidth,
                        field_anime.mOutgoing.mHeight,
                        field_anime.mOutgoing.mColor, window,
                        field_anime.mOutgoing.mSpriteID,
                        field_anime.mOutgoing.mSpriteX,
                        field_anime.mOutgoing.mSpriteY,
                        field_anime.mOutgoing.mWidth,
                        field_anime.mOutgoing.mHeight,
                        field_anime.mOutgoing.mFlags, window->mLayerID);
        }
        break;
    case TUNAIDE_FIELD_NEXT_ARROW_ITEM:
        if (_CB.mEntry.mRuleSelect != TUNAIDE_RULE_SELECT_EDITING) {
            sprite->mRgba.mAlpha = 127;
        }
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mStageMode.tunaideSelect != TUNAIDE_ARENA_RANDOM);
        break;
    case TUNAIDE_FIELD_PREVIOUS_ARROW_ITEM:
        if (_CB.mEntry.mRuleSelect != TUNAIDE_RULE_SELECT_EDITING) {
            sprite->mRgba.mAlpha = 127;
        }
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mStageMode.tunaideSelect != TUNAIDE_ARENA_PYRITE);
        break;
    case TUNAIDE_CURSOR_ITEM_FIRST:
    case TUNAIDE_CURSOR_ITEM_SECOND:
    case TUNAIDE_CURSOR_ITEM_THIRD:
        if (_CB.mEntry.tunaideSlide != FIELD_SLIDE_IDLE) {
            winSpriteSetDisp(sprite, false);
        } else {
            winSpriteSetDisp(sprite, true);
            menuCB_Cursol_Disp_AlphaSet(window, sprite, _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_EDITING);
        }
        break;
    }
}

extern "C" void menuTool_tunaide01_3_Button(tagWINDOW_WORK *)
{
}

extern "C" void menuTool_tunaide01_3_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    menuCB_MenuDispCheckONorOFF_TUNAIDESUB(window, TUNAIDE01_FIELD_PAGE);
}

extern "C" void menuCB_Tunaide01_2_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_DUEL_AUX_1_01:
    case TOOL_ITEM_DUEL_AUX_1_02:
    case TOOL_ITEM_DUEL_AUX_1_03:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mTunaideBattleStyle == TUNAIDE_BATTLE_STYLE_SINGLE);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_EDITING);
        break;
    case TOOL_ITEM_DUEL_AUX_1_04:
    case TOOL_ITEM_DUEL_AUX_1_05:
    case TOOL_ITEM_DUEL_AUX_1_06:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mTunaideBattleStyle == TUNAIDE_BATTLE_STYLE_DOUBLE);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_EDITING);
        break;
    case TOOL_ITEM_RULE_HELP_G3_00:
        menuCBRuleSetSpriteColor(sprite, _CB.mVersus.mTunaideBattleStyle == TUNAIDE_BATTLE_STYLE_SINGLE);
        break;
    case TOOL_ITEM_DUEL_AUX_2_00:
        menuCBRuleSetSpriteColor(sprite, _CB.mVersus.mTunaideBattleStyle == TUNAIDE_BATTLE_STYLE_DOUBLE);
        break;
    }
}

extern "C" void menuTool_tunaide01_2_Button(tagWINDOW_WORK *)
{
}

extern "C" void menuTool_tunaide01_2_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    menuCB_MenuDispCheckONorOFF_TUNAIDESUB(window, TUNAIDE01_BATTLE_STYLE_PAGE);
}

extern "C" void menuCB_Tunaide01_1_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_DUEL_HELP_17:
    case TOOL_ITEM_DUEL_HELP_18:
    case TOOL_ITEM_DUEL_HELP_19:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mTunaideOpponents == TUNAIDE_OPPONENTS_GCN_VS_GBA);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_EDITING);
        break;
    case TOOL_ITEM_DUEL_HELP_20:
    case TOOL_ITEM_DUEL_HELP_21:
    case TOOL_ITEM_DUEL_HELP_22:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mTunaideOpponents == TUNAIDE_OPPONENTS_GBA_VS_GBA);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_EDITING);
        break;
    case TOOL_ITEM_DUEL_HELP_23:
    case TOOL_ITEM_DUEL_HELP_24:
    case TOOL_ITEM_DUEL_HELP_25:
        menuCB_SpriteDispCheckONorOFF(sprite,
                                      _CB.mVersus.mTunaideOpponents == TUNAIDE_OPPONENTS_GCN_GBA_VS_GBA_GBA);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_EDITING);
        break;
    case TOOL_ITEM_DUEL_HELP_26:
    case TOOL_ITEM_DUEL_HELP_27:
    case TOOL_ITEM_DUEL_PANEL_00:
        menuCB_SpriteDispCheckONorOFF(sprite,
                                      _CB.mVersus.mTunaideOpponents == TUNAIDE_OPPONENTS_GBA_GBA_VS_GBA_GBA);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_EDITING);
        break;
    case TOOL_ITEM_DUEL_HELP_01:
    case TOOL_ITEM_DUEL_HELP_14:
    case TOOL_ITEM_DUEL_HELP_16:
        menuCBRuleSetSpriteColor(sprite, _CB.mVersus.mTunaideOpponents == TUNAIDE_OPPONENTS_GCN_VS_GBA);
        break;
    case TOOL_ITEM_DUEL_HELP_02:
    case TOOL_ITEM_DUEL_HELP_05:
    case TOOL_ITEM_DUEL_HELP_06:
        menuCBRuleSetSpriteColor(sprite, _CB.mVersus.mTunaideOpponents == TUNAIDE_OPPONENTS_GBA_VS_GBA);
        break;
    case TOOL_ITEM_DUEL_HELP_03:
    case TOOL_ITEM_DUEL_HELP_07:
    case TOOL_ITEM_DUEL_HELP_08:
    case TOOL_ITEM_DUEL_HELP_09:
    case TOOL_ITEM_DUEL_HELP_15:
        menuCBRuleSetSpriteColor(sprite,
                                 _CB.mVersus.mTunaideOpponents == TUNAIDE_OPPONENTS_GCN_GBA_VS_GBA_GBA);
        break;
    case TOOL_ITEM_DUEL_HELP_04:
    case TOOL_ITEM_DUEL_HELP_10:
    case TOOL_ITEM_DUEL_HELP_11:
    case TOOL_ITEM_DUEL_HELP_12:
    case TOOL_ITEM_DUEL_HELP_13:
        menuCBRuleSetSpriteColor(sprite,
                                 _CB.mVersus.mTunaideOpponents == TUNAIDE_OPPONENTS_GBA_GBA_VS_GBA_GBA);
        break;
    }
}

extern "C" void menuTool_tunaide01_1_Button(tagWINDOW_WORK *)
{
}

extern "C" void menuTool_tunaide01_1_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    menuCB_MenuDispCheckONorOFF_TUNAIDESUB(window, TUNAIDE01_OPPONENTS_PAGE);
}

extern "C" void menuTool_tunaide_back_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
}

enum SpriteBrightness {
    SPRITE_BRIGHTNESS_FULL = 255,
    SPRITE_BRIGHTNESS_DIM = SPRITE_BRIGHTNESS_FULL / 2
};

static const TunaideRule TUNAIDE_RULE_CUSTOM_FIRST = TUNAIDE_RULE_EDIT_1;
static const TunaideRule TUNAIDE_BATTLE_TYPE_RULE_NO_LAST = TUNAIDE_RULE_EDIT_3;

static const int TUNAIDE_CURSOR_ALPHA_FULL = 255;
static const int TUNAIDE_CURSOR_ALPHA_DIM = 15;
static const int TUNAIDE_CURSOR_ALPHA_STEP = 40;

void _menuCB_tunaide01_disp_sub3(tagSPRITE_WORK *sprite, s8 row);
void _menuCB_tunaide01_disp_sub2(tagSPRITE_WORK *sprite, s8 row);
void _menuCB_tunaide01_disp_sub1(tagSPRITE_WORK *sprite, s8 row);
void _menuCB_tunaide01_disp_sub(tagSPRITE_WORK *sprite, s8 row, u8 brightness);
void _menuCB_tunaide01_disp_sub_color(tagSPRITE_WORK *sprite, u8 brightness);

static inline void _menuCB_imasugu00_disp_help(tagSPRITE_WORK *sprite)
{
    static const MessageId battleKindHelp[VS_BATTLE_KIND_COUNT] = {
        MSG_CB_QUICK_BATTLE_CPU_HELP,        // VS_BATTLE_CPU
        MSG_CB_QUICK_BATTLE_TWO_PLAYER_HELP, // VS_BATTLE_TWO_PLAYER
        MSG_CB_GO_BACK_HELP,                 // VS_BATTLE_BACK
    };

    static const MessageId rankHelp[VS_RANK_COUNT] = {
        MSG_CB_QUICK_BATTLE_RANK_ULTIMATE_HELP, // VS_RANK_ULTIMATE
        MSG_CB_QUICK_BATTLE_RANK_HARD_HELP,     // VS_RANK_HARD
        MSG_CB_QUICK_BATTLE_RANK_NORMAL_HELP,   // VS_RANK_NORMAL
        MSG_CB_QUICK_BATTLE_RANK_EASY_HELP,     // VS_RANK_EASY
        MSG_CB_QUICK_BATTLE_RANK_CANCEL_HELP,   // VS_RANK_CANCEL
    };

    if (windowSearchID(MENU_ID_TOOL_IMASUGU01) != NULL) {
        sprite->mMsgID = rankHelp[_CB.mVersus.mVsRank];
    } else {
        sprite->mMsgID = battleKindHelp[_CB.mVersus.mVsBattleKind];
    }
}

static inline void _menuCB_tunaideBattleType_disp_help(tagSPRITE_WORK *sprite)
{
    static const MessageId pageHelp[TUNAIDE01_PAGE_COUNT] = {
        MSG_CB_GROUP_BATTLE_OPPONENTS_HELP, // TUNAIDE01_OPPONENTS_PAGE
        MSG_CB_GROUP_BATTLE_STYLE_HELP,     // TUNAIDE01_BATTLE_STYLE_PAGE
        MSG_CB_GROUP_BATTLE_ARENA_HELP,     // TUNAIDE01_FIELD_PAGE
        MSG_CB_GROUP_BATTLE_RULE_HELP,      // TUNAIDE01_RULE_PAGE
        MSG_CB_GO_BACK_HELP,                // TUNAIDE01_BACK_PAGE
        MSG_CB_GROUP_BATTLE_HELP,           // TUNAIDE01_ENTER_PAGE
    };

    static const MessageId opponentHelp[TUNAIDE_OPPONENTS_COUNT] = {
        MSG_CB_OPPONENTS_GCN_VS_GBA_HELP,         // TUNAIDE_OPPONENTS_GCN_VS_GBA
        MSG_CB_OPPONENTS_GBA_VS_GBA_HELP,         // TUNAIDE_OPPONENTS_GBA_VS_GBA
        MSG_CB_OPPONENTS_GCN_GBA_VS_GBA_GBA_HELP, // TUNAIDE_OPPONENTS_GCN_GBA_VS_GBA_GBA
        MSG_CB_OPPONENTS_GBA_GBA_VS_GBA_GBA_HELP, // TUNAIDE_OPPONENTS_GBA_GBA_VS_GBA_GBA
    };

    static const MessageId arenaHelp[TUNAIDE_ARENA_COUNT] = {
        MSG_CB_ARENA_PYRITE_COLOSSEUM_HELP,    // TUNAIDE_ARENA_PYRITE
        MSG_CB_ARENA_REALGAM_COLOSSEUM_HELP,   // TUNAIDE_ARENA_REALGAM
        MSG_CB_ARENA_MT_BATTLE_COLOSSEUM_HELP, // TUNAIDE_ARENA_MT_BATTLE
        MSG_CB_ARENA_ROCK_HELP,                // TUNAIDE_ARENA_ROCK
        MSG_CB_ARENA_OASIS_HELP,               // TUNAIDE_ARENA_OASIS
        MSG_CB_ARENA_CAVE_HELP,                // TUNAIDE_ARENA_CAVE
        MSG_CB_ARENA_RANDOM_HELP,              // TUNAIDE_ARENA_RANDOM
    };

    static const MessageId ruleHelp[TUNAIDE_RULE_COUNT] = {
        MSG_CB_RULE_ANYTHING_GOES_HELP, // TUNAIDE_RULE_ANYTHING_GOES
        MSG_CB_RULE_MAX_LEVEL_50_HELP,  // TUNAIDE_RULE_LEVEL_50
        MSG_CB_RULE_MAX_LEVEL_100_HELP, // TUNAIDE_RULE_LEVEL_100
        MSG_CB_RULE_CUSTOM_HELP,        // TUNAIDE_RULE_EDIT_1
        MSG_CB_RULE_CUSTOM_HELP,        // TUNAIDE_RULE_EDIT_2
        MSG_CB_RULE_CUSTOM_HELP,        // TUNAIDE_RULE_EDIT_3
    };

    if (_CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_ADOPT) {
        sprite->mMsgID = pageHelp[_CB.mVersus.mEntryCursor];
    } else {
        switch (_CB.mVersus.mEntryCursor) {
        case TUNAIDE01_OPPONENTS_PAGE:
            sprite->mMsgID = opponentHelp[_CB.mVersus.mTunaideOpponents];
            break;

        case TUNAIDE01_BATTLE_STYLE_PAGE:
            sprite->mMsgID = tunaideBattleTypeSummaryMessages[_CB.mVersus.mTunaideBattleStyle];
            break;

        case TUNAIDE01_FIELD_PAGE:
            sprite->mMsgID =
                arenaHelp[_CB.mVersus.mStageMode.tunaideSelect];
            break;

        case TUNAIDE01_RULE_PAGE:
            sprite->mMsgID = ruleHelp[_CB.mVersus.mRuleNo];
            break;

        default:
            break;
        }
    }
}

extern "C" void menuCB_Tunaide01_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    static const MessageId opponentMessages[TUNAIDE_OPPONENTS_COUNT] = {
        MSG_CB_OPPONENTS_GCN_VS_GBA,         // TUNAIDE_OPPONENTS_GCN_VS_GBA
        MSG_CB_OPPONENTS_GBA_VS_GBA,         // TUNAIDE_OPPONENTS_GBA_VS_GBA
        MSG_CB_OPPONENTS_GCN_GBA_VS_GBA_GBA, // TUNAIDE_OPPONENTS_GCN_GBA_VS_GBA_GBA
        MSG_CB_OPPONENTS_GBA_GBA_VS_GBA_GBA, // TUNAIDE_OPPONENTS_GBA_GBA_VS_GBA_GBA
    };

    static const MessageId arenaMessages[TUNAIDE_ARENA_COUNT] = {
        MSG_CB_ARENA_PYRITE_COLOSSEUM,    // TUNAIDE_ARENA_PYRITE
        MSG_CB_ARENA_REALGAM_COLOSSEUM,   // TUNAIDE_ARENA_REALGAM
        MSG_CB_ARENA_MT_BATTLE_COLOSSEUM, // TUNAIDE_ARENA_MT_BATTLE
        MSG_CB_ARENA_ROCK,                // TUNAIDE_ARENA_ROCK
        MSG_CB_ARENA_OASIS,               // TUNAIDE_ARENA_OASIS
        MSG_CB_ARENA_CAVE,                // TUNAIDE_ARENA_CAVE
        MSG_CB_ARENA_RANDOM,              // TUNAIDE_ARENA_RANDOM
    };

    static const MessageId ruleMessages[TUNAIDE_RULE_CUSTOM_FIRST] = {
        MSG_CB_RULE_ANYTHING_GOES, // TUNAIDE_RULE_ANYTHING_GOES
        MSG_CB_RULE_MAX_LEVEL_50,  // TUNAIDE_RULE_LEVEL_50
        MSG_CB_RULE_MAX_LEVEL_100, // TUNAIDE_RULE_LEVEL_100
    };

    switch (sprite->mItemID) {
    case TOOL_ITEM_ROOT_BACKDROP_01:
    case TOOL_ITEM_ROOT_BACKDROP_02:
    case TOOL_ITEM_ROOT_BACKDROP_03:
    case TOOL_ITEM_ROOT_BACKDROP_04:
    case TOOL_ITEM_ROOT_BACKDROP_05:
    case TOOL_ITEM_ROOT_BACKDROP_06:
        _menuCB_tunaide01_disp_sub3(sprite, TUNAIDE01_OPPONENTS_PAGE);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_07:
    case TOOL_ITEM_ROOT_BACKDROP_08:
    case TOOL_ITEM_ROOT_BACKDROP_09:
    case TOOL_ITEM_ROOT_BACKDROP_10:
    case TOOL_ITEM_ROOT_BACKDROP_11:
        _menuCB_tunaide01_disp_sub2(sprite, TUNAIDE01_OPPONENTS_PAGE);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_12:
    case TOOL_ITEM_ROOT_BACKDROP_13:
    case TOOL_ITEM_ROOT_BACKDROP_14:
        _menuCB_tunaide01_disp_sub1(sprite, TUNAIDE01_OPPONENTS_PAGE);
        menuCB_Cursol_Disp_AlphaSet(window, sprite,
                                    _CB.mVersus.mEntryCursor == TUNAIDE01_OPPONENTS_PAGE &&
                                    _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_ADOPT);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_15:
    case TOOL_ITEM_ROOT_BACKDROP_16:
    case TOOL_ITEM_ROOT_BACKDROP_17:
    case TOOL_ITEM_ROOT_BACKDROP_18:
    case TOOL_ITEM_ROOT_BACKDROP_19:
    case TOOL_ITEM_ROOT_BACKDROP_20:
        _menuCB_tunaide01_disp_sub3(sprite, TUNAIDE01_BATTLE_STYLE_PAGE);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_21:
    case TOOL_ITEM_ROOT_BACKDROP_22:
    case TOOL_ITEM_ROOT_BACKDROP_23:
    case TOOL_ITEM_ROOT_BACKDROP_24:
    case TOOL_ITEM_ROOT_BACKDROP_25:
        _menuCB_tunaide01_disp_sub2(sprite, TUNAIDE01_BATTLE_STYLE_PAGE);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_26:
    case TOOL_ITEM_ROOT_BACKDROP_27:
    case TOOL_ITEM_ROOT_BACKDROP_28:
        _menuCB_tunaide01_disp_sub1(sprite, TUNAIDE01_BATTLE_STYLE_PAGE);
        menuCB_Cursol_Disp_AlphaSet(window, sprite,
                                    _CB.mVersus.mEntryCursor == TUNAIDE01_BATTLE_STYLE_PAGE &&
                                    _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_ADOPT);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_29:
    case TOOL_ITEM_ROOT_BACKDROP_30:
    case TOOL_ITEM_ROOT_BACKDROP_31:
    case TOOL_ITEM_ROOT_BACKDROP_32:
    case TOOL_ITEM_ROOT_BACKDROP_33:
    case TOOL_ITEM_ROOT_BACKDROP_34:
        _menuCB_tunaide01_disp_sub3(sprite, TUNAIDE01_FIELD_PAGE);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_35:
    case TOOL_ITEM_ROOT_BACKDROP_36:
    case TOOL_ITEM_ROOT_BACKDROP_37:
    case TOOL_ITEM_ROOT_BACKDROP_38:
    case TOOL_ITEM_ROOT_BACKDROP_39:
        _menuCB_tunaide01_disp_sub2(sprite, TUNAIDE01_FIELD_PAGE);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_40:
    case TOOL_ITEM_ROOT_BACKDROP_41:
    case TOOL_ITEM_ROOT_BACKDROP_42:
        _menuCB_tunaide01_disp_sub1(sprite, TUNAIDE01_FIELD_PAGE);
        menuCB_Cursol_Disp_AlphaSet(window, sprite,
                                    _CB.mVersus.mEntryCursor == TUNAIDE01_FIELD_PAGE &&
                                    _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_ADOPT);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_43:
    case TOOL_ITEM_ROOT_BACKDROP_44:
    case TOOL_ITEM_ROOT_BACKDROP_45:
    case TOOL_ITEM_ROOT_BACKDROP_46:
    case TOOL_ITEM_ROOT_BACKDROP_47:
    case TOOL_ITEM_ROOT_BACKDROP_48:
        _menuCB_tunaide01_disp_sub3(sprite, TUNAIDE01_RULE_PAGE);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_49:
    case TOOL_ITEM_ROOT_BACKDROP_50:
    case TOOL_ITEM_ROOT_BACKDROP_51:
    case TOOL_ITEM_ROOT_BACKDROP_52:
    case TOOL_ITEM_ROOT_BACKDROP_53:
        _menuCB_tunaide01_disp_sub2(sprite, TUNAIDE01_RULE_PAGE);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_54:
    case TOOL_ITEM_ROOT_BACKDROP_55:
    case TOOL_ITEM_ROOT_BACKDROP_56:
        _menuCB_tunaide01_disp_sub1(sprite, TUNAIDE01_RULE_PAGE);
        menuCB_Cursol_Disp_AlphaSet(window, sprite,
                                    _CB.mVersus.mEntryCursor == TUNAIDE01_RULE_PAGE &&
                                    _CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_ADOPT);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_59:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mEntryCursor == TUNAIDE01_BACK_PAGE);
        menuCB_Cursol_Disp_AlphaSet(window, sprite,
                                    _CB.mVersus.mEntryCursor == TUNAIDE01_BACK_PAGE &&
                                    _CB.mMenuResult.mEntryDecision == TUNAIDE_ENTRY_PENDING);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_57:
        _menuCB_tunaide01_disp_sub3(sprite, TUNAIDE01_BACK_PAGE);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_60:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mEntryCursor == TUNAIDE01_ENTER_PAGE);
        menuCB_Cursol_Disp_AlphaSet(window, sprite,
                                    _CB.mVersus.mEntryCursor == TUNAIDE01_ENTER_PAGE &&
                                    _CB.mMenuResult.mEntryDecision == TUNAIDE_ENTRY_PENDING);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_58:
        _menuCB_tunaide01_disp_sub3(sprite, TUNAIDE01_ENTER_PAGE);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_61:
        sprite->mMsgID = MSG_CB_GROUP_BATTLE_OPPONENTS;
        _menuCB_tunaide01_disp_sub3(sprite, TUNAIDE01_OPPONENTS_PAGE);
        break;
    case TOOL_ITEM_RULE_HELP_G4_00:
        sprite->mMsgID = opponentMessages[_CB.mVersus.mTunaideOpponents];
        _menuCB_tunaide01_disp_sub3(sprite, TUNAIDE01_OPPONENTS_PAGE);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_62:
        sprite->mMsgID = MSG_CB_GROUP_BATTLE_STYLE;
        _menuCB_tunaide01_disp_sub3(sprite, TUNAIDE01_BATTLE_STYLE_PAGE);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_63:
        sprite->mMsgID = tunaideBattleTypeMessages[_CB.mVersus.mTunaideBattleStyle];
        if (_CB.mVersus.mTunaideOpponents >= TUNAIDE_OPPONENTS_GCN_GBA_VS_GBA_GBA) {
            sprite->mMsgID = MSG_CB_MULTI_BATTLE;
        }
        _menuCB_tunaide01_disp_sub3(sprite, TUNAIDE01_BATTLE_STYLE_PAGE);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_64:
        sprite->mMsgID = MSG_CB_GROUP_BATTLE_ARENA;
        _menuCB_tunaide01_disp_sub3(sprite, TUNAIDE01_FIELD_PAGE);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_65:
        sprite->mMsgID = arenaMessages[_CB.mVersus.mStageMode.tunaideSelect];
        _menuCB_tunaide01_disp_sub3(sprite, TUNAIDE01_FIELD_PAGE);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_66:
        sprite->mMsgID = MSG_CB_GROUP_BATTLE_RULES;
        _menuCB_tunaide01_disp_sub3(sprite, TUNAIDE01_RULE_PAGE);
        break;
    case TOOL_ITEM_ROOT_BACKDROP_67: {
        if (_CB.mVersus.mRuleNo >= TUNAIDE_RULE_CUSTOM_FIRST) {
            sprite->mMsgID = 0;
            menuCBRULE_EditNameDisp(window, sprite, _CB.mVersus.mRuleNo);
        } else {
            sprite->mMsgID = ruleMessages[_CB.mVersus.mRuleNo];
        }
        _menuCB_tunaide01_disp_sub3(sprite, TUNAIDE01_RULE_PAGE);
        break;
    }
    case TOOL_ITEM_ROOT_BACKDROP_68:
        menuCBMessageCenterDisp(window, sprite, MSG_CB_CANCEL);
        _menuCB_tunaide01_disp_sub3(sprite, TUNAIDE01_BACK_PAGE);
        break;
    case TOOL_ITEM_PLAYER_DECIDE_00:
        menuCBMessageCenterDisp(window, sprite, MSG_CB_GROUP_BATTLE_ENTER);
        _menuCB_tunaide01_disp_sub3(sprite, TUNAIDE01_ENTER_PAGE);
        break;
    }
}

void _menuCB_tunaide01_disp_sub3(tagSPRITE_WORK *sprite, s8 row)
{
    if (_CB.mVersus.mEntryCursor != row) {
        _menuCB_tunaide01_disp_sub_color(sprite, SPRITE_BRIGHTNESS_DIM);
    }
}

void _menuCB_tunaide01_disp_sub2(tagSPRITE_WORK *sprite, s8 row)
{
    _menuCB_tunaide01_disp_sub(sprite, row, SPRITE_BRIGHTNESS_FULL);
}

void _menuCB_tunaide01_disp_sub1(tagSPRITE_WORK *sprite, s8 row)
{
    _menuCB_tunaide01_disp_sub(sprite, row, SPRITE_BRIGHTNESS_FULL);
}

void _menuCB_tunaide01_disp_sub(tagSPRITE_WORK *sprite, s8 row, u8 brightness)
{
    if (_CB.mVersus.mEntryCursor == row) {
        winSpriteSetDisp(sprite, true);
        _menuCB_tunaide01_disp_sub_color(sprite, brightness);
    } else {
        winSpriteSetDisp(sprite, false);
    }
}

extern "C" void menuCBRuleSetSpriteColor(tagSPRITE_WORK *sprite, bool selected)
{
    if (_CB.mEntry.mRuleSelect != TUNAIDE_RULE_SELECT_EDITING && !selected) {
        sprite->mRgba.mBlue = SPRITE_BRIGHTNESS_DIM;
        sprite->mRgba.mGreen = SPRITE_BRIGHTNESS_DIM;
        sprite->mRgba.mRed = SPRITE_BRIGHTNESS_DIM;
    } else {
        sprite->mRgba.mBlue = SPRITE_BRIGHTNESS_FULL;
        sprite->mRgba.mGreen = SPRITE_BRIGHTNESS_FULL;
        sprite->mRgba.mRed = SPRITE_BRIGHTNESS_FULL;
    }
}

void _menuCB_tunaide01_disp_sub_color(tagSPRITE_WORK *sprite, u8 brightness)
{
    if (_CB.mEntry.mRuleSelect != TUNAIDE_RULE_SELECT_ADOPT) {
        sprite->mRgba.mBlue = brightness;
        sprite->mRgba.mGreen = brightness;
        sprite->mRgba.mRed = brightness;
    } else {
        sprite->mRgba.mBlue = SPRITE_BRIGHTNESS_FULL;
        sprite->mRgba.mGreen = SPRITE_BRIGHTNESS_FULL;
        sprite->mRgba.mRed = SPRITE_BRIGHTNESS_FULL;
    }
}

extern "C" void menuTool_tunaide01_Button(tagWINDOW_WORK *)
{
}

extern "C" void menuTool_tunaide01_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    CAnt::systemUpdate(true);
    menuCB_AlphaGet(window);
}

void _menuCB_tunaideBattleType_cursor_move(void);

extern "C" void menuCB_tunaideBattleType_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_ROOT_BACKDROP_00:
        sprite->mMsgID = MSG_CB_GROUP_BATTLE_TITLE;
        break;

    case TOOL_ITEM_ROOT_07:
        sprite->mMsgID = MSG_CB_GROUP_BATTLE_SELECT_HEADING;
        break;

    case TOOL_ITEM_ROOT_08:
        _menuCB_tunaideBattleType_disp_help(sprite);
        break;
    }
}

extern "C" void menuCB_tunaideBattleType_Button(tagWINDOW_WORK *)
{
}

extern "C" void menuCB_tunaideBattleType_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);

    if (_CB.mEntry.tunaideSlide != FIELD_SLIDE_IDLE) {
        return;
    }
    if (_CB.mEntry.mRuleSelect >= TUNAIDE_RULE_SELECT_CONFIRMED) {
        return;
    }
    if (pauseIsPause() != 0) {
        return;
    }

    if (_CB.mEntry.mEntryCursorPrev != TUNAIDE01_NO_PAGE) {
        if ((int)_CB.mEntry.mEntryCursorColor == TUNAIDE_CURSOR_ALPHA_FULL) {
            _CB.mEntry.mEntryCursorPrev = TUNAIDE01_NO_PAGE;
        } else {
            _CB.mEntry.mEntryCursorPrevColor -= TUNAIDE_CURSOR_ALPHA_STEP;
            _CB.mEntry.mEntryCursorColor += TUNAIDE_CURSOR_ALPHA_STEP;
            if ((int)_CB.mEntry.mEntryCursorColor < TUNAIDE_CURSOR_ALPHA_FULL) {
                return;
            }
            _CB.mEntry.mEntryCursorColor = TUNAIDE_CURSOR_ALPHA_FULL;
            _CB.mEntry.mEntryCursorPrevColor = TUNAIDE_CURSOR_ALPHA_DIM;
            return;
        }
    }

    if (_CB.mEntry.mRuleSelect == TUNAIDE_RULE_SELECT_EDITING) {
        switch (_CB.mVersus.mEntryCursor) {
        case TUNAIDE01_OPPONENTS_PAGE:
            if ((windowGetKeyRepeat() & WINDOW_KEY_UP) != 0) {
                if (_CB.mVersus.mTunaideOpponents != TUNAIDE_OPPONENTS_GCN_VS_GBA) {
                    _CB.mVersus.mTunaideOpponents =
                        (TunaideOpponents)(_CB.mVersus.mTunaideOpponents - 1);
                } else {
                    _CB.mVersus.mTunaideOpponents = TUNAIDE_OPPONENTS_GBA_GBA_VS_GBA_GBA;
                }
                menuCB_SE_Play(MENU_SE_CURSOR);
            } else if ((windowGetKeyRepeat() & WINDOW_KEY_DOWN) != 0) {
                if (_CB.mVersus.mTunaideOpponents != TUNAIDE_OPPONENTS_GBA_GBA_VS_GBA_GBA) {
                    _CB.mVersus.mTunaideOpponents =
                        (TunaideOpponents)(_CB.mVersus.mTunaideOpponents + 1);
                } else {
                    _CB.mVersus.mTunaideOpponents = TUNAIDE_OPPONENTS_GCN_VS_GBA;
                }
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;

        case TUNAIDE01_BATTLE_STYLE_PAGE:
            if ((windowGetKeyRepeat() & (WINDOW_KEY_UP | WINDOW_KEY_DOWN)) != 0) {
                _CB.mVersus.mTunaideBattleStyle = (TunaideBattleStyle)(_CB.mVersus.mTunaideBattleStyle ^ 1);
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;

        case TUNAIDE01_FIELD_PAGE:
            if ((windowGetKeyRepeat() & WINDOW_KEY_UP) != 0) {
                _CB.mVersus.tunaideSelectPrev = _CB.mVersus.mStageMode.tunaideSelect;
                if (_CB.mVersus.mStageMode.tunaideSelect != TUNAIDE_ARENA_PYRITE) {
                    _CB.mVersus.mStageMode.tunaideSelect =
                        (TunaideArena)(_CB.mVersus.mStageMode.tunaideSelect - 1);
                }
                if (_CB.mVersus.tunaideSelectPrev != _CB.mVersus.mStageMode.tunaideSelect) {
                    _CB.mEntry.tunaideSlide = FIELD_SLIDE_FROM_TOP_START;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                }
            }
            if ((windowGetKeyRepeat() & WINDOW_KEY_DOWN) != 0) {
                if (_CB.mEntry.tunaideSlide == FIELD_SLIDE_IDLE) {
                    _CB.mVersus.tunaideSelectPrev = _CB.mVersus.mStageMode.tunaideSelect;
                    if (_CB.mVersus.mStageMode.tunaideSelect != TUNAIDE_ARENA_RANDOM) {
                        _CB.mVersus.mStageMode.tunaideSelect =
                            (TunaideArena)(_CB.mVersus.mStageMode.tunaideSelect + 1);
                    }
                    if (_CB.mVersus.tunaideSelectPrev != _CB.mVersus.mStageMode.tunaideSelect) {
                        _CB.mEntry.tunaideSlide = FIELD_SLIDE_FROM_BOTTOM_START;
                        menuCB_SE_Play(MENU_SE_CURSOR);
                    }
                }
            }
            break;

        case TUNAIDE01_RULE_PAGE:
            if ((windowGetKeyRepeat() & WINDOW_KEY_UP) != 0) {
                if (_CB.mVersus.mRuleNo != TUNAIDE_RULE_ANYTHING_GOES) {
                    _CB.mVersus.mRuleNo = (TunaideRule)(_CB.mVersus.mRuleNo - 1);
                } else {
                    _CB.mVersus.mRuleNo = TUNAIDE_BATTLE_TYPE_RULE_NO_LAST;
                }
                menuCB_SE_Play(MENU_SE_CURSOR);
            } else if ((windowGetKeyRepeat() & WINDOW_KEY_DOWN) != 0) {
                if (_CB.mVersus.mRuleNo != TUNAIDE_BATTLE_TYPE_RULE_NO_LAST) {
                    _CB.mVersus.mRuleNo = (TunaideRule)(_CB.mVersus.mRuleNo + 1);
                } else {
                    _CB.mVersus.mRuleNo = TUNAIDE_RULE_ANYTHING_GOES;
                }
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;

        default:
            break;
        }

        if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) != 0) {
            menuCB_SE_Play(MENU_SE_CONFIRM);
            if (_CB.mVersus.mEntryCursor == TUNAIDE01_RULE_PAGE) {
                _CB.mEntry.mRuleSelect = TUNAIDE_RULE_SELECT_CONFIRMED;
            } else {
                _CB.mEntry.mRuleSelect = TUNAIDE_RULE_SELECT_ADOPT;
            }
        } else if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) != 0) {
            menuCB_SE_Play(MENU_SE_CANCEL);
            switch (_CB.mVersus.mEntryCursor) {
            case TUNAIDE01_OPPONENTS_PAGE:
                _CB.mVersus.mTunaideOpponents = _CB.mMenuResult.mSavedTunaideOpponents;
                break;

            case TUNAIDE01_BATTLE_STYLE_PAGE:
                _CB.mVersus.mTunaideBattleStyle = _CB.mMenuResult.mSavedTunaideBattleStyle;
                break;

            case TUNAIDE01_FIELD_PAGE:
                _CB.mVersus.mStageMode.tunaideSelect = _CB.mMenuResult.mSavedTunaideArena;
                break;

            case TUNAIDE01_RULE_PAGE:
                _CB.mVersus.mRuleNo = _CB.mMenuResult.mSavedTunaideRule;
                break;

            default:
                break;
            }
            _CB.mEntry.mRuleSelect = TUNAIDE_RULE_SELECT_ADOPT;
            return;
        } else {
            return;
        }
    } else {
        if (_CB.mMenuResult.mEntryDecision != TUNAIDE_ENTRY_PENDING) {
            return;
        }
        if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) != 0) {
            menuCB_SE_Play(MENU_SE_CANCEL);
            _CB.mMenuResult.mEntryDecision = TUNAIDE_ENTRY_CANCELLED;
        } else if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) != 0) {
            menuCB_SE_Play(MENU_SE_CONFIRM);
            if (_CB.mVersus.mEntryCursor == TUNAIDE01_BACK_PAGE) {
                _CB.mMenuResult.mEntryDecision = TUNAIDE_ENTRY_CANCELLED;
            } else if (_CB.mVersus.mEntryCursor == TUNAIDE01_ENTER_PAGE) {
                _CB.mMenuResult.mEntryDecision = TUNAIDE_ENTRY_CONFIRMED;
            } else {
                switch (_CB.mVersus.mEntryCursor) {
                case TUNAIDE01_OPPONENTS_PAGE:
                    _CB.mMenuResult.mSavedTunaideOpponents = _CB.mVersus.mTunaideOpponents;
                    break;

                case TUNAIDE01_BATTLE_STYLE_PAGE:
                    _CB.mMenuResult.mSavedTunaideBattleStyle = _CB.mVersus.mTunaideBattleStyle;
                    break;

                case TUNAIDE01_FIELD_PAGE:
                    _CB.mMenuResult.mSavedTunaideArena = _CB.mVersus.mStageMode.tunaideSelect;
                    break;

                case TUNAIDE01_RULE_PAGE:
                    _CB.mMenuResult.mSavedTunaideRule = _CB.mVersus.mRuleNo;
                    break;

                default:
                    break;
                }
                _CB.mEntry.mRuleSelect = TUNAIDE_RULE_SELECT_EDITING;
            }
        } else if ((windowGetKeyRepeat() & WINDOW_KEY_UP) != 0) {
            _menuCB_tunaideBattleType_cursor_move();
            if (_CB.mVersus.mEntryCursor == TUNAIDE01_OPPONENTS_PAGE) {
                _CB.mVersus.mEntryCursor = TUNAIDE01_ENTER_PAGE;
            } else {
                _CB.mVersus.mEntryCursor = (Tunaide01Page)(_CB.mVersus.mEntryCursor - 1);
            }
            if (_CB.mVersus.mEntryCursor == TUNAIDE01_BATTLE_STYLE_PAGE) {
                if (_CB.mVersus.mTunaideOpponents >= TUNAIDE_OPPONENTS_GCN_GBA_VS_GBA_GBA) {
                    _CB.mVersus.mEntryCursor = TUNAIDE01_OPPONENTS_PAGE;
                }
            }
        } else if ((windowGetKeyRepeat() & WINDOW_KEY_DOWN) != 0) {
            _menuCB_tunaideBattleType_cursor_move();
            if (_CB.mVersus.mEntryCursor == TUNAIDE01_ENTER_PAGE) {
                _CB.mVersus.mEntryCursor = TUNAIDE01_OPPONENTS_PAGE;
            } else {
                _CB.mVersus.mEntryCursor = (Tunaide01Page)(_CB.mVersus.mEntryCursor + 1);
            }
            if (_CB.mVersus.mEntryCursor == TUNAIDE01_BATTLE_STYLE_PAGE) {
                if (_CB.mVersus.mTunaideOpponents >= TUNAIDE_OPPONENTS_GCN_GBA_VS_GBA_GBA) {
                    _CB.mVersus.mEntryCursor = TUNAIDE01_FIELD_PAGE;
                }
            }
        } else if ((windowGetKeyRepeat() & WINDOW_KEY_RIGHT) != 0) {
            _menuCB_tunaideBattleType_cursor_move();
            switch (_CB.mVersus.mEntryCursor) {
            case TUNAIDE01_OPPONENTS_PAGE:
            case TUNAIDE01_BATTLE_STYLE_PAGE:
            case TUNAIDE01_FIELD_PAGE:
            case TUNAIDE01_RULE_PAGE:
                _CB.mVersus.mEntryCursor = TUNAIDE01_BACK_PAGE;
                break;

            case TUNAIDE01_BACK_PAGE:
                _CB.mVersus.mEntryCursor = TUNAIDE01_ENTER_PAGE;
                break;

            case TUNAIDE01_ENTER_PAGE:
                _CB.mVersus.mEntryCursor = TUNAIDE01_OPPONENTS_PAGE;
                break;

            default:
                break;
            }
        } else if ((windowGetKeyRepeat() & WINDOW_KEY_LEFT) != 0) {
            _menuCB_tunaideBattleType_cursor_move();
            switch (_CB.mVersus.mEntryCursor) {
            case TUNAIDE01_OPPONENTS_PAGE:
            case TUNAIDE01_BATTLE_STYLE_PAGE:
            case TUNAIDE01_FIELD_PAGE:
            case TUNAIDE01_RULE_PAGE:
                _CB.mVersus.mEntryCursor = TUNAIDE01_ENTER_PAGE;
                break;

            case TUNAIDE01_BACK_PAGE:
                _CB.mVersus.mEntryCursor = TUNAIDE01_OPPONENTS_PAGE;
                break;

            case TUNAIDE01_ENTER_PAGE:
                _CB.mVersus.mEntryCursor = TUNAIDE01_BACK_PAGE;
                break;

            default:
                break;
            }
        }
    }
}

void _menuCB_tunaideBattleType_cursor_move(void)
{
    _CB.mEntry.mEntryCursorPrev = _CB.mVersus.mEntryCursor;
    _CB.mEntry.mEntryCursorPrevColor = TUNAIDE_CURSOR_ALPHA_FULL;
    _CB.mEntry.mEntryCursorColor = TUNAIDE_CURSOR_ALPHA_DIM;
    menuCB_SE_Play(MENU_SE_CURSOR);
}


extern "C" void menuCB_Imasugu02_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_VS_START_37:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mVsBattleKind != VS_BATTLE_CPU);
        break;
    case TOOL_ITEM_VS_START_36:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mVsBattleKind == VS_BATTLE_CPU);
        break;
    case TOOL_ITEM_VS_RANK_00:
        sprite->mMsgID = MSG_CB_QUICK_BATTLE_TITLE;
        break;
    case TOOL_ITEM_VS_START_58:
        sprite->mMsgID = MSG_CONFIRM_YES;
        break;
    case TOOL_ITEM_VS_START_57:
        sprite->mMsgID = MSG_CONFIRM_NO;
        break;
    case TOOL_ITEM_VS_START_59:
        sprite->mMsgID = MSG_CB_QUICK_BATTLE_START_PROMPT;
        break;
    case TOOL_ITEM_VS_START_15:
        menuCBPokemonEntryDispPokemonFace(window, sprite, 0, 0);
        break;
    case TOOL_ITEM_VS_START_16:
        menuCBPokemonEntryDispPokemonFace(window, sprite, 0, 1);
        break;
    case TOOL_ITEM_VS_START_17:
        menuCBPokemonEntryDispPokemonFace(window, sprite, 1, 0);
        break;
    case TOOL_ITEM_VS_START_18:
        menuCBPokemonEntryDispPokemonFace(window, sprite, 1, 1);
        break;
    case TOOL_ITEM_VS_START_41:
        menuCBPokemonName(window, 0, 0, 1);
        break;
    case TOOL_ITEM_VS_START_42:
        menuCBPokemonLevel(window, 0, 0, 1);
        break;
    case TOOL_ITEM_VS_START_43:
        menuCB_SpriteDispCheckONorOFF(sprite, menuCBPokemonGetItemDataId(0, 0));
        break;
    case TOOL_ITEM_VS_START_44:
        menuCBPokemonHP(window, 0, 0, 1);
        break;
    case TOOL_ITEM_VS_START_45:
        menuCBPokemonName(window, 0, 1, 1);
        break;
    case TOOL_ITEM_VS_START_46:
        menuCBPokemonLevel(window, 0, 1, 1);
        break;
    case TOOL_ITEM_VS_START_47:
        menuCB_SpriteDispCheckONorOFF(sprite, menuCBPokemonGetItemDataId(0, 1));
        break;
    case TOOL_ITEM_VS_START_48:
        menuCBPokemonHP(window, 0, 1, 1);
        break;
    case TOOL_ITEM_VS_START_49:
        menuCBPokemonName(window, 1, 0, 1);
        break;
    case TOOL_ITEM_VS_START_50:
        menuCBPokemonLevel(window, 1, 0, 1);
        break;
    case TOOL_ITEM_VS_START_51:
        menuCB_SpriteDispCheckONorOFF(sprite, menuCBPokemonGetItemDataId(1, 0));
        break;
    case TOOL_ITEM_VS_START_52:
        menuCBPokemonHP(window, 1, 0, 1);
        break;
    case TOOL_ITEM_VS_START_53:
        menuCBPokemonName(window, 1, 1, 1);
        break;
    case TOOL_ITEM_VS_START_54:
        menuCBPokemonLevel(window, 1, 1, 1);
        break;
    case TOOL_ITEM_VS_START_55:
        menuCB_SpriteDispCheckONorOFF(sprite, menuCBPokemonGetItemDataId(1, 1));
        break;
    case TOOL_ITEM_VS_START_56:
        menuCBPokemonHP(window, 1, 1, 1);
        break;
    case TOOL_ITEM_VS_START_38: {
        s16 cursor;

        winSpriteSetDisp(sprite, false);
        cursor = window->mCursor.y;
        if (cursor >= 0) {
            menuSubDrawCursorBackAnimeOnOffAuto(window, winSpriteGetLayerID(window, sprite), 0,
                                                cursor * 37, sprite->mWidth, sprite->mHeight,
                                                window->mRgba.mColorA, MENU_SUB_CURSOR_BACK_STYLE_PLAIN);
        }
        break;
    }
    }
}

extern "C" void menuTool_imasugu02_Button(tagWINDOW_WORK *window)
{
    _CB.mVersus.mBattleStartResult = window->mCursor.y;
    if (pauseIsPause() == 0) {
        if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) != 0) {
            window->mAccept = 1;
        } else if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) != 0) {
            window->mAccept = 1;
            window->mCancel = 1;
            _CB.mMenuResult.mBattleStartCancel = 1;
        }
    }
}

extern "C" void menuTool_imasugu02_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
}

extern "C" void menuCB_Imasugu01_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    const int rowHeight = 37;

    switch (sprite->mItemID) {
    case TOOL_ITEM_GC_ENTRY_HELP_00: {
        const u32 whiteRGB = (255u << 24) | (255u << 16) | (255u << 8);
        sprite->mMsgID = 0;
        GSmsgPrint2(window->mLayerID, 0, rowHeight * VS_RANK_ULTIMATE,
                    whiteRGB | window->mRgba.mColorA, MSG_CB_QUICK_BATTLE_RANK_ULTIMATE);
        GSmsgPrint2(window->mLayerID, 0, rowHeight * VS_RANK_HARD,
                    whiteRGB | window->mRgba.mColorA, MSG_CB_QUICK_BATTLE_RANK_HARD);
        GSmsgPrint2(window->mLayerID, 0, rowHeight * VS_RANK_NORMAL,
                    whiteRGB | window->mRgba.mColorA, MSG_CB_QUICK_BATTLE_RANK_NORMAL);
        GSmsgPrint2(window->mLayerID, 0, rowHeight * VS_RANK_EASY,
                    whiteRGB | window->mRgba.mColorA, MSG_CB_QUICK_BATTLE_RANK_EASY);
        GSmsgPrint2(window->mLayerID, 0, rowHeight * VS_RANK_CANCEL,
                    whiteRGB | window->mRgba.mColorA, MSG_CB_QUICK_BATTLE_RANK_CANCEL);
        break;
    }
    case TOOL_ITEM_VS_RANK_08: {
        s16 cursor;

        winSpriteSetDisp(sprite, false);
        cursor = window->mCursor.y;
        if (cursor >= 0) {
            menuSubDrawCursorBackAnimeOnOffAuto(window, winSpriteGetLayerID(window, sprite), 0,
                                                cursor * rowHeight, sprite->mWidth, sprite->mHeight,
                                                window->mRgba.mColorA,
                                                MENU_SUB_CURSOR_BACK_STYLE_VARIANT);
        }
        break;
    }
    }
}

extern "C" void menuTool_imasugu01_Button(tagWINDOW_WORK *window)
{
    _CB.mVersus.mVsRank = window->mCursor.y;
    if (pauseIsPause() == 0) {
        if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) != 0) {
            window->mAccept = 1;
            menuCBPokemonEntryPokemonFaceFree();
            if (_CB.mVersus.mVsBattleKind == VS_BATTLE_TWO_PLAYER) {
                if (GSinputIsConnected(GS_INPUT_PORT_2) != 0) {
                    _CB.mEntry.nameEntryMode = CB_NAME_ENTRY_SECOND_CONTROLLER;
                } else {
                    _CB.mEntry.nameEntryMode = CB_NAME_ENTRY_SHARED_CONTROLLER;
                }
            } else {
                _CB.mEntry.nameEntryMode = CB_NAME_ENTRY_CPU;
            }
        } else if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) != 0) {
            window->mAccept = 1;
            window->mCancel = 1;
            _CB.mMenuResult.mVsSelectCancel = 1;
        }
    }
}

extern "C" void menuTool_imasugu01_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
}



void _menuCB_imasugu00_disp_sub3(tagSPRITE_WORK *sprite, s8 row);
void _menuCB_imasugu00_disp_sub2(tagSPRITE_WORK *sprite, s8 row);
void _menuCB_imasugu00_disp_sub1(tagSPRITE_WORK *sprite, s8 row);
void _menuCB_imasugu00_disp_sub(tagSPRITE_WORK *sprite, s8 row, u8 brightness);
void _menuCB_imasugu00_disp_sub_color(tagSPRITE_WORK *sprite, u8 brightness);

extern "C" void menuCB_Imasugu00_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_VS_MODE_04:
    case TOOL_ITEM_VS_MODE_05:
    case TOOL_ITEM_VS_MODE_06:
    case TOOL_ITEM_VS_MODE_07:
    case TOOL_ITEM_VS_MODE_08:
    case TOOL_ITEM_VS_MODE_09:
    case TOOL_ITEM_VS_MODE_10:
        _menuCB_imasugu00_disp_sub3(sprite, VS_BATTLE_CPU);
        break;
    case TOOL_ITEM_VS_MODE_18:
    case TOOL_ITEM_VS_MODE_19:
    case TOOL_ITEM_VS_MODE_20:
    case TOOL_ITEM_VS_MODE_21:
    case TOOL_ITEM_VS_MODE_22:
        _menuCB_imasugu00_disp_sub2(sprite, VS_BATTLE_CPU);
        break;
    case TOOL_ITEM_VS_MODE_28:
    case TOOL_ITEM_VS_MODE_29:
    case TOOL_ITEM_VS_MODE_30:
        _menuCB_imasugu00_disp_sub1(sprite, VS_BATTLE_CPU);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, windowSearchID(MENU_ID_TOOL_IMASUGU01) == NULL);
        break;
    case TOOL_ITEM_VS_MODE_11:
    case TOOL_ITEM_VS_MODE_12:
    case TOOL_ITEM_VS_MODE_13:
    case TOOL_ITEM_VS_MODE_14:
    case TOOL_ITEM_VS_MODE_15:
    case TOOL_ITEM_VS_MODE_16:
    case TOOL_ITEM_VS_MODE_17:
        _menuCB_imasugu00_disp_sub3(sprite, VS_BATTLE_TWO_PLAYER);
        break;
    case TOOL_ITEM_VS_MODE_23:
    case TOOL_ITEM_VS_MODE_24:
    case TOOL_ITEM_VS_MODE_25:
    case TOOL_ITEM_VS_MODE_26:
    case TOOL_ITEM_VS_MODE_27:
        _menuCB_imasugu00_disp_sub2(sprite, VS_BATTLE_TWO_PLAYER);
        break;
    case TOOL_ITEM_VS_MODE_31:
    case TOOL_ITEM_VS_MODE_32:
    case TOOL_ITEM_VS_MODE_33:
        _menuCB_imasugu00_disp_sub1(sprite, VS_BATTLE_TWO_PLAYER);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, windowSearchID(MENU_ID_TOOL_IMASUGU01) == NULL);
        break;
    case TOOL_ITEM_VS_MODE_39:
        sprite->mMsgID = MSG_CB_QUICK_BATTLE_TITLE;
        break;
    case TOOL_ITEM_VS_MODE_41:
        if (windowSearchID(MENU_ID_TOOL_IMASUGU01) != NULL) {
            sprite->mMsgID = MSG_CB_QUICK_BATTLE_SELECT_RANK;
        } else {
            sprite->mMsgID = MSG_CB_QUICK_BATTLE_SELECT_STYLE;
        }
        break;
    case TOOL_ITEM_VS_MODE_42:
        sprite->mMsgID = MSG_CB_QUICK_BATTLE_CPU;
        _menuCB_imasugu00_disp_sub3(sprite, VS_BATTLE_CPU);
        break;
    case TOOL_ITEM_VS_MODE_43:
        sprite->mMsgID = MSG_CB_QUICK_BATTLE_TWO_PLAYER;
        _menuCB_imasugu00_disp_sub3(sprite, VS_BATTLE_TWO_PLAYER);
        break;
    case TOOL_ITEM_VS_MODE_40:
        _menuCB_imasugu00_disp_help(sprite);
        break;
    case TOOL_ITEM_VS_MODE_44:
        if (windowSearchID(MENU_ID_TOOL_IMASUGU01) != NULL) {
            winSpriteSetDisp(sprite, false);
        } else {
            winSpriteSetDisp(sprite, true);
        }
        break;
    case TOOL_ITEM_VS_MODE_45:
        if (windowSearchID(MENU_ID_TOOL_IMASUGU01) != NULL) {
            winSpriteSetDisp(sprite, false);
        } else {
            _menuCB_imasugu00_disp_sub1(sprite, VS_BATTLE_BACK);
            menuCB_Cursol_Disp_AlphaSet(window, sprite, true);
        }
        break;
    case TOOL_ITEM_DUEL_AUX_1_G2_00:
        if (windowSearchID(MENU_ID_TOOL_IMASUGU01) != NULL) {
            winSpriteSetDisp(sprite, false);
        } else {
            winSpriteSetDisp(sprite, true);
            menuCBMessageCenterDisp(window, sprite, MSG_CB_CANCEL);
        }
        break;
    case TOOL_ITEM_VS_MODE_35:
        _menuCB_imasugu00_disp_sub3(sprite, VS_BATTLE_CPU);
        break;
    case TOOL_ITEM_VS_MODE_34:
        _menuCB_imasugu00_disp_sub3(sprite, VS_BATTLE_TWO_PLAYER);
        break;
    case TOOL_ITEM_VS_MODE_36:
    case TOOL_ITEM_VS_MODE_37:
    case TOOL_ITEM_VS_MODE_38:
        break;
    }
}

void _menuCB_imasugu00_disp_sub3(tagSPRITE_WORK *sprite, s8 row)
{
    if (_CB.mVersus.mVsBattleKind != row) {
        _menuCB_imasugu00_disp_sub_color(sprite, SPRITE_BRIGHTNESS_DIM);
    }
}

void _menuCB_imasugu00_disp_sub2(tagSPRITE_WORK *sprite, s8 row)
{
    _menuCB_imasugu00_disp_sub(sprite, row, SPRITE_BRIGHTNESS_FULL);
}

void _menuCB_imasugu00_disp_sub1(tagSPRITE_WORK *sprite, s8 row)
{
    _menuCB_imasugu00_disp_sub(sprite, row, SPRITE_BRIGHTNESS_DIM);
}

void _menuCB_imasugu00_disp_sub(tagSPRITE_WORK *sprite, s8 row, u8 brightness)
{
    if (_CB.mVersus.mVsBattleKind == row) {
        winSpriteSetDisp(sprite, true);
        _menuCB_imasugu00_disp_sub_color(sprite, brightness);
    } else {
        winSpriteSetDisp(sprite, false);
    }
}

void _menuCB_imasugu00_disp_sub_color(tagSPRITE_WORK *sprite, u8 brightness)
{
    if (windowSearchID(MENU_ID_TOOL_IMASUGU01) != NULL) {
        sprite->mRgba.mRed = sprite->mRgba.mGreen = sprite->mRgba.mBlue = brightness;
    } else {
        sprite->mRgba.mRed = sprite->mRgba.mGreen = sprite->mRgba.mBlue = SPRITE_BRIGHTNESS_FULL;
    }
}

extern "C" void menuTool_imasugu00_Button(tagWINDOW_WORK *window)
{
    if (pauseIsPause()) {
        return;
    }
    if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
        if (_CB.mVersus.mVsBattleKind == VS_BATTLE_BACK) {
            _CB.mMenuResult.mVsModeCancel = 1;
        }
        window->mAccept = 1;
        menuCB_SE_Play(MENU_SE_CONFIRM);
    } else if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
        window->mAccept = 1;
        _CB.mMenuResult.mVsModeCancel = 1;
        menuCB_SE_Play(MENU_SE_CANCEL);
    } else if (windowGetKeyRepeat() & WINDOW_KEY_UP) {
        VsBattleKind &battleKind = _CB.mVersus.mVsBattleKind;
        if (battleKind == VS_BATTLE_CPU) {
            battleKind = VS_BATTLE_BACK;
        } else {
            battleKind = (VsBattleKind)(battleKind - 1);
        }
        menuCB_SE_Play(MENU_SE_CURSOR);
    } else if (windowGetKeyRepeat() & WINDOW_KEY_DOWN) {
        VsBattleKind &battleKind = _CB.mVersus.mVsBattleKind;
        if (battleKind == VS_BATTLE_BACK) {
            battleKind = VS_BATTLE_CPU;
        } else {
            battleKind = (VsBattleKind)(battleKind + 1);
        }
        menuCB_SE_Play(MENU_SE_CURSOR);
    } else if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & (WINDOW_KEY_LEFT | WINDOW_KEY_RIGHT)) {
        switch (_CB.mVersus.mVsBattleKind) {
        case VS_BATTLE_CPU:
            _CB.mVersus.mVsBattleKind = VS_BATTLE_BACK;
            break;
        case VS_BATTLE_TWO_PLAYER:
            _CB.mVersus.mVsBattleKind = VS_BATTLE_BACK;
            break;
        case VS_BATTLE_BACK:
            _CB.mVersus.mVsBattleKind = VS_BATTLE_CPU;
            break;
        default:
            break;
        }
        menuCB_SE_Play(MENU_SE_CURSOR);
    }
}

extern "C" void menuTool_imasugu00_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    menuCB_AlphaGet(window);
}
