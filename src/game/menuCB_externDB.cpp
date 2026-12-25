#include <CAnt.h>
#include <flashsystem.h>
#include <GSmsg.h>
#include <gbaCommand.h>
#include <menu.h>
#include <menuCBCommon.h>
#include <menuCB_externDB.h>
#include <menuCB_Sub1.h>
#include <menuCBBios.h>
#include <menuCBBattleStart.h>
#include <menuCBPokemonEntry.h>
#include <menuCBRule.h>
#include <menuGBA.h>
#include <menuIds.h>
#include <menuItemBios.h>
#include <menuSpriteBios.h>
#include <menuSub.h>
#include <messageIds.h>
#include <msgctrl.h>
#include <pause.h>
#include <pokecolo.h>
#include <relivehall.h>
#include <soundIds.h>
#include <sprite.h>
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
static const u32 tunaide02PlateSpriteIDs[] = {968, 969};
extern "C" const u32 tunaideBattleTypeSummaryMessages[] = {MSG_CB_SINGLE_BATTLE_HELP, MSG_CB_DOUBLE_BATTLE_HELP};
extern "C" const u32 tunaideBattleTypeMessages[] = {MSG_CB_SINGLE_BATTLE, MSG_CB_DOUBLE_BATTLE};
struct TunaideControllerPorts {
    u8 mask[4];

    u16 keysPressed(s32 trainer) const
    {
        return windowGetPortKeyInfo(mask[toolentryTaisenGetControlerType(trainer) - 1])->mKeyTrg;
    }
};

static inline TunaideControllerPorts tunaideControllerPorts()
{
    TunaideControllerPorts ports = {{ WINDOW_PORT_1, WINDOW_PORT_2, WINDOW_PORT_3, WINDOW_PORT_4 }};
    return ports;
}

static s16 gbaIconShake[4] = {-1, 0, 1, 0};

const u32 CB_FLASH_PORT = 0x214D3000;

// Player slot (1-based) allowed to start once all players have confirmed.
s32 tunaide02_last_kakunin_flag;
s32 _ruleCursol2;

FightRuleData _ruleTempBuff_DB;

enum RuleCursorIndex {
    RULE_CURSOR_LEVEL_RANGE = 0,
    RULE_CURSOR_LEVEL_TOTAL,
    RULE_CURSOR_BATTLE_TIME,
    RULE_CURSOR_COMMAND_TIME,
    RULE_CURSOR_ENTRY_COUNT,
    RULE_CURSOR_COUNT
};

s32 _ruleCursol[RULE_CURSOR_COUNT];

enum RuleLevelRangeDigit {
    RULE_LEVEL_MIN_HUNDREDS,
    RULE_LEVEL_MIN_TENS,
    RULE_LEVEL_MIN_ONES,
    RULE_LEVEL_MAX_HUNDREDS,
    RULE_LEVEL_MAX_TENS,
    RULE_LEVEL_MAX_ONES
};

enum RuleLevelTotalDigit {
    RULE_LEVEL_TOTAL_HUNDREDS,
    RULE_LEVEL_TOTAL_TENS,
    RULE_LEVEL_TOTAL_ONES
};

enum RuleTimeLimitDigit {
    RULE_TIME_TENS,
    RULE_TIME_ONES,
    RULE_TIME_UNLIMITED
};

static const int RULE_ITEM_LIST_LAST_ROW = 10;
static const int RULE_ITEM_LIST_PAGE_STEP = 10;
static const int RULE_ITEM_LIST_LAST_ORIGIN = FIGHT_RULE_REGULATION_ITEM_COUNT - RULE_ITEM_LIST_LAST_ROW;

static const u8 RULE_COLOR_FULL = 255;
static const u8 RULE_COLOR_DIM = RULE_COLOR_FULL / 2;
static const int RULE_CURSOR_ALPHA_FULL = 255;
static const int RULE_CURSOR_ALPHA_DIM = 15;
static const int RULE_CURSOR_ALPHA_STEP = 16;

void menuCB_RuleCustomMainCursolColorChenge(tagSPRITE_WORK *sprite);
void _menuCB_Rule_Page_Chenge_Init(void);
extern "C" int abs(int value);

static const TunaideRule TUNAIDE_RULE_CUSTOM_FIRST = TUNAIDE_RULE_EDIT_1;

static inline void _menuCB_imasugu00_disp_help(tagSPRITE_WORK *sprite)
{
    static const MessageId battleKindHelp[VS_BATTLE_KIND_COUNT] = {
        MSG_CB_QUICK_BATTLE_CPU_HELP,
        MSG_CB_QUICK_BATTLE_TWO_PLAYER_HELP,
        MSG_CB_GO_BACK_HELP,
    };

    static const MessageId rankHelp[VS_RANK_COUNT] = {
        MSG_CB_QUICK_BATTLE_RANK_ULTIMATE_HELP,
        MSG_CB_QUICK_BATTLE_RANK_HARD_HELP,
        MSG_CB_QUICK_BATTLE_RANK_NORMAL_HELP,
        MSG_CB_QUICK_BATTLE_RANK_EASY_HELP,
        MSG_CB_QUICK_BATTLE_RANK_CANCEL_HELP,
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
        MSG_CB_GROUP_BATTLE_OPPONENTS_HELP,
        MSG_CB_GROUP_BATTLE_STYLE_HELP,
        MSG_CB_GROUP_BATTLE_ARENA_HELP,
        MSG_CB_GROUP_BATTLE_RULE_HELP,
        MSG_CB_GO_BACK_HELP,
        MSG_CB_GROUP_BATTLE_HELP,
    };

    static const MessageId opponentHelp[TUNAIDE_OPPONENTS_COUNT] = {
        MSG_CB_OPPONENTS_GCN_VS_GBA_HELP,
        MSG_CB_OPPONENTS_GBA_VS_GBA_HELP,
        MSG_CB_OPPONENTS_GCN_GBA_VS_GBA_GBA_HELP,
        MSG_CB_OPPONENTS_GBA_GBA_VS_GBA_GBA_HELP,
    };

    static const MessageId arenaHelp[TUNAIDE_ARENA_COUNT] = {
        MSG_CB_ARENA_PYRITE_COLOSSEUM_HELP,
        MSG_CB_ARENA_REALGAM_COLOSSEUM_HELP,
        MSG_CB_ARENA_MT_BATTLE_COLOSSEUM_HELP,
        MSG_CB_ARENA_ROCK_HELP,
        MSG_CB_ARENA_OASIS_HELP,
        MSG_CB_ARENA_CAVE_HELP,
        MSG_CB_ARENA_RANDOM_HELP,
    };

    static const MessageId ruleHelp[TUNAIDE_RULE_COUNT] = {
        MSG_CB_RULE_ANYTHING_GOES_HELP,
        MSG_CB_RULE_MAX_LEVEL_50_HELP,
        MSG_CB_RULE_MAX_LEVEL_100_HELP,
        MSG_CB_RULE_CUSTOM_HELP,
        MSG_CB_RULE_CUSTOM_HELP,
        MSG_CB_RULE_CUSTOM_HELP,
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

static inline MessageId tunaideOpponentMessage()
{
    static const MessageId opponentMessages[TUNAIDE_OPPONENTS_COUNT] = {
        MSG_CB_OPPONENTS_GCN_VS_GBA,
        MSG_CB_OPPONENTS_GBA_VS_GBA,
        MSG_CB_OPPONENTS_GCN_GBA_VS_GBA_GBA,
        MSG_CB_OPPONENTS_GBA_GBA_VS_GBA_GBA,
    };

    return opponentMessages[_CB.mVersus.mTunaideOpponents];
}

static inline MessageId tunaideArenaMessage()
{
    static const MessageId arenaMessages[TUNAIDE_ARENA_COUNT] = {
        MSG_CB_ARENA_PYRITE_COLOSSEUM,
        MSG_CB_ARENA_REALGAM_COLOSSEUM,
        MSG_CB_ARENA_MT_BATTLE_COLOSSEUM,
        MSG_CB_ARENA_ROCK,
        MSG_CB_ARENA_OASIS,
        MSG_CB_ARENA_CAVE,
        MSG_CB_ARENA_RANDOM,
    };

    return arenaMessages[_CB.mVersus.mStageMode.tunaideSelect];
}

static inline MessageId tunaideRuleMessage()
{
    static const MessageId ruleMessages[TUNAIDE_RULE_CUSTOM_FIRST] = {
        MSG_CB_RULE_ANYTHING_GOES,
        MSG_CB_RULE_MAX_LEVEL_50,
        MSG_CB_RULE_MAX_LEVEL_100,
    };

    return ruleMessages[_CB.mVersus.mRuleNo];
}

extern const s32 MENU_ITEM_TOOL_SANKA00_RELIVE_TITLE_Tbl[GC_ENTRY_RELIVE_STAGE_COUNT] = {
    MSG_CB_PARTY_SET_1, MSG_CB_PARTY_SET_2, MSG_CB_PARTY_SET_3,
    MSG_CB_PARTY_SET_4, MSG_CB_PARTY_SET_5, MSG_CB_PARTY_SET_6,
    MSG_CB_PARTY_SET_7, MSG_CB_PARTY_SET_8, MSG_CB_PARTY_SET_9
};

extern const s32 error01MenuItemIds[ERROR01_ITEM_COUNT] = {
    TOOL_ITEM_CB_ERROR01_09, TOOL_ITEM_CB_ERROR01_10, TOOL_ITEM_CB_ERROR01_11,
    TOOL_ITEM_CB_ERROR01_12, TOOL_ITEM_CB_ERROR01_13, TOOL_ITEM_CB_ERROR01_14,
    TOOL_ITEM_CB_ERROR01_15, TOOL_ITEM_CB_ERROR01_16, TOOL_ITEM_CB_ERROR01_17,
    TOOL_ITEM_CB_ERROR01_18, TOOL_ITEM_CB_ERROR01_19, TOOL_ITEM_CB_ERROR01_20,
    TOOL_ITEM_CB_ERROR01_21, TOOL_ITEM_CB_ERROR01_22
};

enum GCEntryDetailPosition {
    GC_ENTRY_DETAILS_UPPER,
    GC_ENTRY_DETAILS_LOWER,
    GC_ENTRY_DETAILS_HIDDEN,
    GC_ENTRY_DETAILS_NO_POKEMON
};

extern const s32 GCEntryStatusDispPosition[GC_ENTRY_POSITION_COUNT] = {
    GC_ENTRY_DETAILS_LOWER, GC_ENTRY_DETAILS_LOWER, GC_ENTRY_DETAILS_LOWER,
    GC_ENTRY_DETAILS_LOWER, GC_ENTRY_DETAILS_LOWER, GC_ENTRY_DETAILS_LOWER,
    GC_ENTRY_DETAILS_LOWER, GC_ENTRY_DETAILS_LOWER, GC_ENTRY_DETAILS_LOWER,
    GC_ENTRY_DETAILS_LOWER, GC_ENTRY_DETAILS_LOWER, GC_ENTRY_DETAILS_LOWER,
    GC_ENTRY_DETAILS_LOWER, GC_ENTRY_DETAILS_LOWER, GC_ENTRY_DETAILS_LOWER,
    GC_ENTRY_DETAILS_LOWER, GC_ENTRY_DETAILS_LOWER, GC_ENTRY_DETAILS_LOWER,
    GC_ENTRY_DETAILS_UPPER, GC_ENTRY_DETAILS_UPPER, GC_ENTRY_DETAILS_UPPER,
    GC_ENTRY_DETAILS_UPPER, GC_ENTRY_DETAILS_UPPER, GC_ENTRY_DETAILS_UPPER,
    GC_ENTRY_DETAILS_UPPER, GC_ENTRY_DETAILS_UPPER, GC_ENTRY_DETAILS_UPPER,
    GC_ENTRY_DETAILS_UPPER, GC_ENTRY_DETAILS_UPPER, GC_ENTRY_DETAILS_UPPER,
    GC_ENTRY_DETAILS_UPPER, GC_ENTRY_DETAILS_UPPER, GC_ENTRY_DETAILS_UPPER,
    GC_ENTRY_DETAILS_UPPER, GC_ENTRY_DETAILS_UPPER, GC_ENTRY_DETAILS_UPPER,
    GC_ENTRY_DETAILS_HIDDEN, GC_ENTRY_DETAILS_HIDDEN
};

extern "C" void menuTool_tunaideGCEntry03_1_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_MenuDispCheckONorOFF(window, _CB.mEntry.pageScrollVelocity != 0);
    window->mScrollX = GC_ENTRY_PAGE_SLIDE_OFFSET;
    if (_CB.mEntry.pageScrollVelocity != 0 && _CB.mEntry.previousBattleMode2D == GC_ENTRY_PAGE_TRAINER_PARTY) {
        window->mScrollX = _CB.mEntry.outgoingPageScrollOffset;
    }
}

extern "C" void menuTool_tunaideGCEntry04_1_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_MenuDispCheckONorOFF(window, _CB.mEntry.pageScrollVelocity != 0);
    window->mScrollX = GC_ENTRY_PAGE_SLIDE_OFFSET;
    if (_CB.mEntry.pageScrollVelocity != 0 && _CB.mEntry.previousBattleMode2D == GC_ENTRY_PAGE_RELIVE_HALL) {
        window->mScrollX = _CB.mEntry.outgoingPageScrollOffset;
    }
}

extern "C" void menuTool_tunaideGCEntry02_1_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_MenuDispCheckONorOFF(window, _CB.mEntry.pageScrollVelocity != 0);
    window->mScrollX = GC_ENTRY_PAGE_SLIDE_OFFSET;
    if (_CB.mEntry.pageScrollVelocity != 0 && _CB.mEntry.previousBattleMode2D == GC_ENTRY_PAGE_PC_BOX) {
        window->mScrollX = _CB.mEntry.outgoingPageScrollOffset;
    }
}

extern "C" void menuCB_tunaideGCEntry04_Disp_1(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    s32 page;
    s32 quantity;

    spriteSetOffset(window->mLayerID, 0, 0);
    spriteSetEnv(window->mLayerID);
    spriteSetScissor(window->mLayerID, MENU_CB_POKEMON_CLIP_LEFT, MENU_CB_POKEMON_CLIP_TOP,
                     MENU_CB_POKEMON_CLIP_WIDTH, MENU_CB_POKEMON_CLIP_HEIGHT);
    if (_CB.mEntry.pageScrollVelocity != 0 && _CB.mEntry.previousBattleMode2D == GC_ENTRY_PAGE_RELIVE_HALL) {
        page = _CB.mEntry.previousPage2DSub;
        quantity = CReliveHall::getPointer()->getStage(page)->getDancerQuantity();
        switch (sprite->mItemID) {
        case TOOL_ITEM_GC_ENTRY_BACKDROP_2_04:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | MENU_CB_RELIVE_VISITOR_SLOT);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_2_05:
            if (quantity == 1)
                menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK));
            else
                winSpriteSetDisp(sprite, 0);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_2_06:
            if (quantity == 2)
                menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK));
            else
                winSpriteSetDisp(sprite, 0);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_2_07:
            if (quantity == 2)
                menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 1);
            else
                winSpriteSetDisp(sprite, 0);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_2_08:
            if (quantity == 3)
                menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK));
            else
                winSpriteSetDisp(sprite, 0);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_2_10:
            if (quantity == 3)
                menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 1);
            else
                winSpriteSetDisp(sprite, 0);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_2_09:
            if (quantity == 3)
                menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 2);
            else
                winSpriteSetDisp(sprite, 0);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_2_13:
            if (quantity == 4)
                menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK));
            else
                winSpriteSetDisp(sprite, 0);
            break;
        case TOOL_ITEM_GBA_CONNECT_G2_00:
            if (quantity == 4)
                menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 1);
            else
                winSpriteSetDisp(sprite, 0);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_2_11:
            if (quantity == 4)
                menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 2);
            else
                winSpriteSetDisp(sprite, 0);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_2_12:
            if (quantity == 4)
                menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 3);
            else
                winSpriteSetDisp(sprite, 0);
            break;
        default:
            break;
        }
    }
}

extern "C" void menuCB_tunaideGCEntry03_Disp_1(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    spriteSetOffset(window->mLayerID, 0, 0);
    spriteSetEnv(window->mLayerID);
    spriteSetScissor(window->mLayerID, MENU_CB_POKEMON_CLIP_LEFT, MENU_CB_POKEMON_CLIP_TOP,
                     MENU_CB_POKEMON_CLIP_WIDTH, MENU_CB_POKEMON_CLIP_HEIGHT);
    if (_CB.mEntry.pageScrollVelocity != 0 && _CB.mEntry.previousBattleMode2D == GC_ENTRY_PAGE_TRAINER_PARTY) {
        switch (sprite->mItemID) {
        case TOOL_ITEM_GC_ENTRY_BACKDROP_3_13:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_TRAINER_PARTY, 0);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_3_14:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_TRAINER_PARTY, 1);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_3_15:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_TRAINER_PARTY, 2);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_3_16:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_TRAINER_PARTY, 3);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_3_17:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_TRAINER_PARTY, 4);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_00:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_TRAINER_PARTY, 5);
            break;
        default:
            break;
        }
    }
}

extern "C" void menuCB_tunaideGCEntry02_Disp_1(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    spriteSetOffset(window->mLayerID, 0, 0);
    spriteSetEnv(window->mLayerID);
    spriteSetScissor(window->mLayerID, MENU_CB_POKEMON_CLIP_LEFT, MENU_CB_POKEMON_CLIP_TOP,
                     MENU_CB_POKEMON_CLIP_WIDTH, MENU_CB_POKEMON_CLIP_HEIGHT);
    if (_CB.mEntry.pageScrollVelocity != 0 && _CB.mEntry.previousBattleMode2D == GC_ENTRY_PAGE_PC_BOX) {
        s32 page = _CB.mEntry.previousPage2D;
        switch (sprite->mItemID) {
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_01:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_02:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_03:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_04:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_05:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_06:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_07:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_08:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_09:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_10:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_11:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_12:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_13:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_14:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_15:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_16:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_17:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_18:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_19:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_20:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_21:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_22:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_23:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_24:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_25:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_26:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_27:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_28:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_29:
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_30:
            menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(tunaide_gc_entry_sprite[page]));
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_31:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK));
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_32:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 1);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_33:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 2);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_34:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 3);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_35:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 4);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_36:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 5);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_37:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 6);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_38:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 7);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_39:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 8);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_40:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 9);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_41:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 10);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_42:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 11);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_43:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 12);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_44:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 13);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_45:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 14);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_46:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 15);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_47:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 16);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_48:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 17);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_49:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 18);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_50:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 19);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_51:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 20);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_52:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 21);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_53:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 22);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_54:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 23);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_55:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 24);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_56:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 25);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_57:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 26);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_58:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 27);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_1_59:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 28);
            break;
        case TOOL_ITEM_GC_ENTRY_BACKDROP_2_00:
            menuCB2DPokemonDisp2(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 29);
            break;
        default:
            break;
        }
    }
}

extern "C" void menuCB_Flash_WINLOSE_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_SPARE_G2_00:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.flashStartWinLose == 0);
        if (_CB.mEntry.flashStartWinLose != 0)
            _CB.mEntry.flashStartWinLose--;
        break;
    default:
        break;
    }
}

extern "C" void menuCB_Flash_VS_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    if (_CB.mEntry.flashEndVS != 0) {
        FlashSystemSetPlayFrameLabel(CB_FLASH_VS, "end_keep", "end");
        FlashSystemSetNowFrameLabel(CB_FLASH_VS, "end_keep");
        _CB.mEntry.flashEndVS = 0;
    }
    switch (sprite->mItemID) {
    case TOOL_ITEM_PARTY_TWO_G4_00:
    case TOOL_ITEM_PARTY_ONE_G4_00:
    case TOOL_ITEM_RESULT_00:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.flashStartVS == 0);
        if (_CB.mEntry.flashStartVS != 0)
            _CB.mEntry.flashStartVS--;
        break;
    default:
        break;
    }
}

extern "C" void menuCB_Flash_gba_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    if (_CB.mEntry.gbaConnectMode == GBA_CONNECT_MODE_PORT_SETUP) {
        switch (_CB.mEntry.gbaConnectPort) {
        case 0:
            FlashSystemSetPlayFrameLabel(CB_FLASH_PORT, "01", "01");
            FlashSystemSetNowFrameLabel(CB_FLASH_PORT, "01");
            _CB.mEntry.gbaConnectMode--;
            break;
        case 1:
            FlashSystemSetPlayFrameLabel(CB_FLASH_PORT, "02", "02");
            FlashSystemSetNowFrameLabel(CB_FLASH_PORT, "02");
            _CB.mEntry.gbaConnectMode--;
            break;
        case 2:
            FlashSystemSetPlayFrameLabel(CB_FLASH_PORT, "03", "03");
            FlashSystemSetNowFrameLabel(CB_FLASH_PORT, "03");
            _CB.mEntry.gbaConnectMode--;
            break;
        case 3:
            FlashSystemSetPlayFrameLabel(CB_FLASH_PORT, "04", "04");
            FlashSystemSetNowFrameLabel(CB_FLASH_PORT, "04");
            _CB.mEntry.gbaConnectMode--;
            break;
        default:
            winSpriteSetDisp(sprite, 0);
            return;
        }
        FlashSystemSetLoopFlag(CB_FLASH_PORT, 1);
    }
    if (gbaConectGBA_Connect_WORK.mPhase[_CB.mEntry.gbaConnectPort] != GBA_PHASE_UPLOAD
        && gbaConectGBA_Connect_WORK.mPhase[_CB.mEntry.gbaConnectPort] != GBA_PHASE_TRANSFER) {
        winSpriteSetDisp(sprite, 0);
    } else {
        switch (sprite->mItemID) {
        case TOOL_ITEM_WINLOSE_00:
            menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.gbaConnectMode == GBA_CONNECT_MODE_VISIBLE);
            if (_CB.mEntry.gbaConnectMode != GBA_CONNECT_MODE_VISIBLE)
                _CB.mEntry.gbaConnectMode--;
            break;
        default:
            break;
        }
    }
}

extern "C" void menuCB_Flash02_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_MENU_DATA_226_00:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.flashStart == 0);
        if (_CB.mEntry.flashStart != 0)
            _CB.mEntry.flashStart--;
        break;
    default:
        break;
    }
}

extern "C" void menuCB_Flash01_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_FLASH_00:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mFlashSpriteFrames == 0);
        if (_CB.mEntry.mFlashSpriteFrames != 0)
            _CB.mEntry.mFlashSpriteFrames--;
        break;
    default:
        break;
    }
}

extern "C" void menuTool_FlashCtrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
}

extern "C" void menuTool_MASK_Ctrl(tagWINDOW_WORK *window)
{
    switch (window->mState) {
    case WINDOW_SEQUENCE_OPEN:
        if (window->mFlag == 0) {
            winSeqSetMenu(window->mMenuID, MENU_CB_EFFECT_OPEN);
            window->mFlag = 1;
        }
        break;
    case WINDOW_SEQUENCE_CLOSE:
        if (window->mFlag == 0) {
            winSeqSetMenu(window->mMenuID, MENU_CB_EFFECT_MASK_CLOSE);
            window->mFlag = 1;
            spriteClearScissor(window->mLayerID);
        }
        break;
    }
}

extern "C" void menuCB_Rule06_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_RULE_PANEL_5_13:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_HELD_ITEM_MODE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL] != 0);
        break;
    case TOOL_ITEM_RULE_PANEL_5_14:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_HELD_ITEM_MODE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL] != RULE_ITEM_LIST_LAST_ORIGIN);
        break;
    case TOOL_ITEM_RULE_PANEL_5_15:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_HELD_ITEM_MODE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR] == 0);
        break;
    case TOOL_ITEM_RULE_PANEL_5_16:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_HELD_ITEM_MODE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR] == 1);
        break;
    case TOOL_ITEM_RULE_PANEL_5_17:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_HELD_ITEM_MODE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR] == 2);
        break;
    case TOOL_ITEM_RULE_PANEL_5_18:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_HELD_ITEM_MODE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR] == 3);
        break;
    case TOOL_ITEM_RULE_PANEL_5_19:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_HELD_ITEM_MODE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR] == 4);
        break;
    case TOOL_ITEM_RULE_PANEL_5_20:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_HELD_ITEM_MODE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR] == 5);
        break;
    case TOOL_ITEM_RULE_PANEL_5_21:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_HELD_ITEM_MODE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR] == 6);
        break;
    case TOOL_ITEM_RULE_PANEL_5_22:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_HELD_ITEM_MODE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR] == 7);
        break;
    case TOOL_ITEM_RULE_PANEL_5_23:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_HELD_ITEM_MODE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR] == 8);
        break;
    case TOOL_ITEM_RULE_PANEL_5_24:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_HELD_ITEM_MODE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR] == 9);
        break;
    case TOOL_ITEM_RULE_MAIN_00:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_HELD_ITEM_MODE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR] == RULE_ITEM_LIST_LAST_ROW);
        break;
    case TOOL_ITEM_RULE_PANEL_5_G2_03:
        menuCB_RuleItemFlagDisp(window, sprite);
        break;
    case TOOL_ITEM_RULE_MAIN_G2_00:
        menuCB_RuleItemNameEntry(window, sprite);
        break;
    case TOOL_ITEM_RULE_PANEL_5_G2_04:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_ITEM_RESTRICTIONS);
        break;
    }
}

extern "C" void menuTool_Rule06_Button(tagWINDOW_WORK *)
{
}

extern "C" void menuTool_Rule06_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    if (_CB.mEntry.ruleListSlideStep != 0) {
        _CB.mEntry.ruleListSlideX += _CB.mEntry.ruleListSlideStep;
        if (_CB.mEntry.ruleListSlideX <= 0) {
            _CB.mEntry.ruleListSlideX = 0;
            _CB.mEntry.ruleListSlideStep = 0;
        }
        if (_CB.mEntry.ruleListSlideX >= RULE_ITEM_LIST_SLIDE_END) {
            _CB.mEntry.ruleListSlideX = RULE_ITEM_LIST_SLIDE_END;
            _CB.mEntry.ruleListSlideStep = 0;
        }
    }
    window->mScrollX = _CB.mEntry.ruleListSlideX;
}

extern "C" void menuCB_Rule05_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_RULE_PANEL_4_15:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_END);
        break;
    case TOOL_ITEM_RULE_PANEL_4_16:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_RESET_DEFAULT);
        break;
    case TOOL_ITEM_RULE_PANEL_4_17:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_RESET_SAVED);
        break;
    case TOOL_ITEM_RULE_PANEL_4_18:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_YES);
        break;
    case TOOL_ITEM_RULE_PANEL_4_19:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_NO);
        break;
    case TOOL_ITEM_RULE_PANEL_4_20:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_YES);
        break;
    case TOOL_ITEM_RULE_PANEL_5_00:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_NO);
        break;
    case TOOL_ITEM_RULE_PANEL_4_04:
    case TOOL_ITEM_RULE_PANEL_4_05:
    case TOOL_ITEM_RULE_PANEL_4_06:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_4] == 0);
        break;
    case TOOL_ITEM_RULE_PANEL_4_07:
    case TOOL_ITEM_RULE_PANEL_4_08:
    case TOOL_ITEM_RULE_PANEL_4_09:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_4] == 1);
        break;
    case TOOL_ITEM_RULE_PANEL_4_14:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_4] == 2);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_PANEL_4_10:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_STANDARD_RULE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.standardRuleButton == 0);
        break;
    case TOOL_ITEM_RULE_PANEL_4_11:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_STANDARD_RULE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.standardRuleButton == 1);
        break;
    case TOOL_ITEM_RULE_PANEL_4_12:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_SAVED_RULE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.savedRuleButton == 0);
        break;
    case TOOL_ITEM_RULE_PANEL_4_13:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_SAVED_RULE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.savedRuleButton == 1);
        break;
    }
}

extern "C" void menuTool_Rule05_Button(tagWINDOW_WORK *)
{
}

extern "C" void menuTool_Rule05_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    menuCB_MenuDispCheckONorOFF_RULE(window, RULE_PAGE_ACTIONS);
}

extern "C" void menuCB_Rule04_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_RULE_PANEL_3_25:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_SELF_KO_LOSES);
        break;
    case TOOL_ITEM_RULE_PANEL_3_26:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_BAN_LAST_POKEMON_PERISH_SONG_DESTINY_BOND);
        break;
    case TOOL_ITEM_RULE_PANEL_3_27:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_ALLOW_MULTIPLE_FREEZE);
        break;
    case TOOL_ITEM_RULE_PANEL_3_28:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_BAN_FIXED_DAMAGE_MOVES);
        break;
    case TOOL_ITEM_RULE_PANEL_3_29:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_YES);
        break;
    case TOOL_ITEM_RULE_PANEL_3_30:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_NO);
        break;
    case TOOL_ITEM_RULE_PANEL_3_31:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_YES);
        break;
    case TOOL_ITEM_RULE_PANEL_3_32:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_NO);
        break;
    case TOOL_ITEM_RULE_PANEL_3_33:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_ALLOW_SPECIES);
        break;
    case TOOL_ITEM_RULE_PANEL_3_34:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_DISALLOW_SPECIES);
        break;
    case TOOL_ITEM_RULE_PANEL_3_35:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_YES);
        break;
    case TOOL_ITEM_RULE_PANEL_4_00:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_NO);
        break;
    case TOOL_ITEM_RULE_PANEL_3_05:
    case TOOL_ITEM_RULE_PANEL_3_06:
    case TOOL_ITEM_RULE_PANEL_3_07:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_3] == 0);
        break;
    case TOOL_ITEM_RULE_PANEL_3_08:
    case TOOL_ITEM_RULE_PANEL_3_09:
    case TOOL_ITEM_RULE_PANEL_3_10:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_3] == 1);
        break;
    case TOOL_ITEM_RULE_PANEL_3_11:
    case TOOL_ITEM_RULE_PANEL_3_12:
    case TOOL_ITEM_RULE_PANEL_3_13:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_3] == 2);
        break;
    case TOOL_ITEM_RULE_PANEL_3_14:
    case TOOL_ITEM_RULE_PANEL_3_15:
    case TOOL_ITEM_RULE_PANEL_3_16:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_3] == 3);
        break;
    case TOOL_ITEM_RULE_PANEL_3_17:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_SELF_KO_LOSES);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mProhibitionSuicide == 1);
        break;
    case TOOL_ITEM_RULE_PANEL_3_18:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_SELF_KO_LOSES);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mProhibitionSuicide != 1);
        break;
    case TOOL_ITEM_RULE_PANEL_3_19:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_DESTINY_BOND);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mEnableSkillMichidure != 1);
        break;
    case TOOL_ITEM_RULE_PANEL_3_20:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_DESTINY_BOND);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mEnableSkillMichidure == 1);
        break;
    case TOOL_ITEM_RULE_PANEL_3_21:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_FREEZE_CLAUSE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mEnableSbToIceed == 1);
        break;
    case TOOL_ITEM_RULE_PANEL_3_22:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_FREEZE_CLAUSE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mEnableSbToIceed != 1);
        break;
    case TOOL_ITEM_RULE_PANEL_3_23:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_FIXED_DAMAGE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mEnableSkillSonicBoom != 1);
        break;
    case TOOL_ITEM_RULE_PANEL_3_24:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_FIXED_DAMAGE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mEnableSkillSonicBoom == 1);
        break;
    }
}

extern "C" void menuTool_Rule04_Button(tagWINDOW_WORK *)
{
}

extern "C" void menuTool_Rule04_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    menuCB_MenuDispCheckONorOFF_RULE(window, RULE_PAGE_BATTLE);
}

extern "C" void menuCB_Rule03_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_RULE_PANEL_2_19:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_REVEAL_DEOXYS);
        break;
    case TOOL_ITEM_RULE_PANEL_2_20:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_ALLOW_MULTIPLE_SLEEP);
        break;
    case TOOL_ITEM_RULE_PANEL_2_21:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_BAN_SKILL_SWAP);
        break;
    case TOOL_ITEM_RULE_PANEL_2_22:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_REVEAL);
        break;
    case TOOL_ITEM_RULE_PANEL_2_23:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_DONT_REVEAL);
        break;
    case TOOL_ITEM_RULE_PANEL_2_24:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_ALLOW_SPECIES);
        break;
    case TOOL_ITEM_RULE_PANEL_2_25:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_DISALLOW_SPECIES);
        break;
    case TOOL_ITEM_RULE_PANEL_2_26:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_YES);
        break;
    case TOOL_ITEM_RULE_PANEL_3_00:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_NO);
        break;
    case TOOL_ITEM_RULE_PANEL_2_04:
    case TOOL_ITEM_RULE_PANEL_2_05:
    case TOOL_ITEM_RULE_PANEL_2_06:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_2] == 0);
        break;
    case TOOL_ITEM_RULE_PANEL_2_07:
    case TOOL_ITEM_RULE_PANEL_2_08:
    case TOOL_ITEM_RULE_PANEL_2_09:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_2] == 1);
        break;
    case TOOL_ITEM_RULE_PANEL_2_10:
    case TOOL_ITEM_RULE_PANEL_2_11:
    case TOOL_ITEM_RULE_PANEL_2_12:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_2] == 2);
        break;
    case TOOL_ITEM_RULE_PANEL_2_13:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_REVEAL_DEOXYS);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mDeoxysCamouflage == 1);
        break;
    case TOOL_ITEM_RULE_PANEL_2_14:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_REVEAL_DEOXYS);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mDeoxysCamouflage != 1);
        break;
    case TOOL_ITEM_RULE_PANEL_2_15:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_SLEEP_CLAUSE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mEnableSbToSleep == 1);
        break;
    case TOOL_ITEM_RULE_PANEL_2_16:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_SLEEP_CLAUSE);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mEnableSbToSleep != 1);
        break;
    case TOOL_ITEM_RULE_PANEL_2_17:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_SKILL_SWAP);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mEnableSkillSwap != 1);
        break;
    case TOOL_ITEM_RULE_PANEL_2_18:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_SKILL_SWAP);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mEnableSkillSwap == 1);
        break;
    }
}

extern "C" void menuTool_Rule03_Button(tagWINDOW_WORK *)
{
}

extern "C" void menuTool_Rule03_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    menuCB_MenuDispCheckONorOFF_RULE(window, RULE_PAGE_SPECIAL);
}

extern "C" void menuCB_Rule02_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_RULE_PANEL_1_20:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_ALLOW_DUPLICATE_SPECIES);
        break;
    case TOOL_ITEM_RULE_PANEL_1_21:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_ALLOW_HELD_ITEMS);
        break;
    case TOOL_ITEM_RULE_PANEL_1_22:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_ALLOW_DUPLICATE_HELD_ITEMS);
        break;
    case TOOL_ITEM_RULE_PANEL_1_23:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_ALLOW_SPECIES);
        break;
    case TOOL_ITEM_RULE_PANEL_1_24:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_DISALLOW_SPECIES);
        break;
    case TOOL_ITEM_RULE_PANEL_1_25:
        if (_CB.mEntryRule->mHeldItemMode == HELD_ITEMS_RESTRICTED && _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] == -1) {
            winSpriteSetDisp(sprite, 0);
        } else {
            winSpriteSetDisp(sprite, 1);
            menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_ALLOW_ITEMS);
        }
        break;
    case TOOL_ITEM_RULE_PANEL_1_26:
        if (_CB.mEntryRule->mHeldItemMode == HELD_ITEMS_RESTRICTED && _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] == -1) {
            winSpriteSetDisp(sprite, 0);
        } else {
            winSpriteSetDisp(sprite, 1);
            menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_DISALLOW_ITEMS);
        }
        break;
    case TOOL_ITEM_RULE_PANEL_1_27:
        if (_CB.mEntryRule->mHeldItemMode == HELD_ITEMS_RESTRICTED && _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] == -1) {
            winSpriteSetDisp(sprite, 0);
        } else {
            winSpriteSetDisp(sprite, 1);
            menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_LIMIT_RESTRICTED);
        }
        break;
    case TOOL_ITEM_RULE_PANEL_1_G2_01:
        if (_CB.mEntryRule->mHeldItemMode == HELD_ITEMS_RESTRICTED && _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] == -1) {
            winSpriteSetDisp(sprite, 1);
            menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_LIMIT_RESTRICTED);
        } else {
            winSpriteSetDisp(sprite, 0);
        }
        break;
    case TOOL_ITEM_ROOT_BACKDROP_G2_00:
        if (_CB.mEntryRule->mHeldItemMode == HELD_ITEMS_RESTRICTED && _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] == -1) {
            winSpriteSetDisp(sprite, 1);
            menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_RESTRICTED_ITEMS_BACKDROP);
        } else {
            winSpriteSetDisp(sprite, 0);
        }
        break;
    case TOOL_ITEM_RULE_PANEL_1_28:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_ALLOW_ITEMS);
        break;
    case TOOL_ITEM_RULE_PANEL_2_00:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_DISALLOW_ITEMS);
        break;
    case TOOL_ITEM_RULE_PANEL_1_04:
    case TOOL_ITEM_RULE_PANEL_1_05:
    case TOOL_ITEM_RULE_PANEL_1_06:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_1] == 0);
        break;
    case TOOL_ITEM_RULE_PANEL_1_07:
    case TOOL_ITEM_RULE_PANEL_1_08:
    case TOOL_ITEM_RULE_PANEL_1_09:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_1] == 1);
        break;
    case TOOL_ITEM_RULE_PANEL_1_10:
    case TOOL_ITEM_RULE_PANEL_1_11:
    case TOOL_ITEM_RULE_PANEL_1_12:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_1] == 2);
        break;
    case TOOL_ITEM_RULE_PANEL_1_13:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_SAME_SPECIES);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mAllowSameSpecies == 1);
        break;
    case TOOL_ITEM_RULE_PANEL_1_14:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_SAME_SPECIES);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mAllowSameSpecies != 1);
        break;
    case TOOL_ITEM_RULE_PANEL_1_15:
        if (_CB.mEntryRule->mHeldItemMode == HELD_ITEMS_RESTRICTED && _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] == -1) {
            winSpriteSetDisp(sprite, 0);
        } else {
            menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_HELD_ITEM_MODE);
            menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mHeldItemMode == HELD_ITEMS_ALLOWED);
        }
        break;
    case TOOL_ITEM_RULE_PANEL_1_16:
        if (_CB.mEntryRule->mHeldItemMode == HELD_ITEMS_RESTRICTED && _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] == -1) {
            winSpriteSetDisp(sprite, 0);
        } else {
            menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_HELD_ITEM_MODE);
            menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mHeldItemMode == HELD_ITEMS_FORBIDDEN);
        }
        break;
    case TOOL_ITEM_RULE_PANEL_1_17:
        if (_CB.mEntryRule->mHeldItemMode == HELD_ITEMS_RESTRICTED && _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] == -1) {
            winSpriteSetDisp(sprite, 0);
        } else {
            menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_HELD_ITEM_MODE);
            menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mHeldItemMode == HELD_ITEMS_RESTRICTED);
        }
        break;
    case TOOL_ITEM_RULE_PANEL_1_18:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_SAME_HELD_ITEM);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mAllowSameItem == 1);
        break;
    case TOOL_ITEM_RULE_PANEL_1_19:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_SAME_HELD_ITEM);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mAllowSameItem != 1);
        break;
    }
}

extern "C" void menuTool_Rule02_Button(tagWINDOW_WORK *)
{
}

extern "C" void menuTool_Rule02_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    menuCB_MenuDispCheckONorOFF_RULE(window, RULE_PAGE_POKEMON);
}

extern "C" void menuCB_Rule01_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_RULE_HELP_G4_05:
    case TOOL_ITEM_RULE_HELP_G4_06:
        sprite->mMsgID = MSG_CB_LARGE_LEVEL_LABEL;
        break;
    case TOOL_ITEM_RULE_HELP_46:
        sprite->mMsgID = MSG_CB_RULE_MAXIMUM;
        break;
    case TOOL_ITEM_RULE_HELP_49:
        sprite->mMsgID = MSG_CB_RULE_MINUTES;
        break;
    case TOOL_ITEM_RULE_HELP_50:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_LIMIT_NONE);
        break;
    case TOOL_ITEM_RULE_HELP_53:
        sprite->mMsgID = MSG_CB_RULE_SECONDS;
        break;
    case TOOL_ITEM_RULE_HELP_G2_01:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_RULE_LIMIT_NONE);
        break;
    case TOOL_ITEM_RULE_HELP_54:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_POKEMON_LEVEL);
        break;
    case TOOL_ITEM_RULE_HELP_55:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_TEAM_LEVEL_TOTAL);
        break;
    case TOOL_ITEM_RULE_HELP_56:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_BATTLE_TIME_LIMIT);
        break;
    case TOOL_ITEM_RULE_PANEL_1_00:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_MOVE_TIME_LIMIT);
        break;
    case TOOL_ITEM_RULE_HELP_57:
        menuCBMessageYCenterDisp(window, sprite, MSG_CB_RULE_ENTRY_COUNT);
        break;
    case TOOL_ITEM_RULE_HELP_G2_06:
        menuCBMsgDrawOnSprite(window, sprite, MSG_CB_ENTRY_OPEN);
        break;
    case TOOL_ITEM_DUEL_HELP_00:
        sprite->mMsgID = MSG_CB_ENTRY_BLANK;
        break;
    case TOOL_ITEM_RULE_HELP_37:
        menuCBRuleNumberDisp(window, sprite, RULE_NUMBER_LEVEL_MIN_HUNDREDS);
        break;
    case TOOL_ITEM_RULE_HELP_38:
        menuCBRuleNumberDisp(window, sprite, RULE_NUMBER_LEVEL_MIN_TENS);
        break;
    case TOOL_ITEM_RULE_HELP_39:
        menuCBRuleNumberDisp(window, sprite, RULE_NUMBER_LEVEL_MIN_ONES);
        break;
    case TOOL_ITEM_RULE_HELP_40:
        menuCBRuleNumberDisp(window, sprite, RULE_NUMBER_LEVEL_MAX_HUNDREDS);
        break;
    case TOOL_ITEM_RULE_HELP_41:
        menuCBRuleNumberDisp(window, sprite, RULE_NUMBER_LEVEL_MAX_TENS);
        break;
    case TOOL_ITEM_RULE_HELP_42:
        menuCBRuleNumberDisp(window, sprite, RULE_NUMBER_LEVEL_MAX_ONES);
        break;
    case TOOL_ITEM_RULE_HELP_43:
        menuCBRuleNumberDisp(window, sprite, RULE_NUMBER_LEVEL_TOTAL_HUNDREDS);
        break;
    case TOOL_ITEM_RULE_HELP_44:
        menuCBRuleNumberDisp(window, sprite, RULE_NUMBER_LEVEL_TOTAL_TENS);
        break;
    case TOOL_ITEM_RULE_HELP_45:
        menuCBRuleNumberDisp(window, sprite, RULE_NUMBER_LEVEL_TOTAL_ONES);
        break;
    case TOOL_ITEM_RULE_HELP_47:
        menuCBRuleNumberDisp(window, sprite, RULE_NUMBER_BATTLE_TIME_TENS);
        break;
    case TOOL_ITEM_RULE_HELP_48:
        menuCBRuleNumberDisp(window, sprite, RULE_NUMBER_BATTLE_TIME_ONES);
        break;
    case TOOL_ITEM_RULE_HELP_51:
        menuCBRuleNumberDisp(window, sprite, RULE_NUMBER_COMMAND_TIME_TENS);
        break;
    case TOOL_ITEM_RULE_HELP_52:
        menuCBRuleNumberDisp(window, sprite, RULE_NUMBER_COMMAND_TIME_ONES);
        break;
    case TOOL_ITEM_RULE_HELP_G2_07:
        menuCBRuleNumberDisp(window, sprite, RULE_NUMBER_ENTRY_COUNT);
        break;
    case TOOL_ITEM_RULE_HELP_11:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_RANGE && _ruleCursol[RULE_CURSOR_LEVEL_RANGE] == 0
            && _CB.mEntryRule->mPokemonLevelMin != 100);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_12:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_RANGE && _ruleCursol[RULE_CURSOR_LEVEL_RANGE] == 0
            && _CB.mEntryRule->mPokemonLevelMin != 1);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_13:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_RANGE && _ruleCursol[RULE_CURSOR_LEVEL_RANGE] == 1
            && _CB.mEntryRule->mPokemonLevelMin != 100);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_14:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_RANGE && _ruleCursol[RULE_CURSOR_LEVEL_RANGE] == 1
            && _CB.mEntryRule->mPokemonLevelMin != 1);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_15:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_RANGE && _ruleCursol[RULE_CURSOR_LEVEL_RANGE] == 2
            && _CB.mEntryRule->mPokemonLevelMin != 100);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_16:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_RANGE && _ruleCursol[RULE_CURSOR_LEVEL_RANGE] == 2
            && _CB.mEntryRule->mPokemonLevelMin != 1);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_17:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_RANGE && _ruleCursol[RULE_CURSOR_LEVEL_RANGE] == RULE_LEVEL_MAX_HUNDREDS
            && _CB.mEntryRule->mPokemonLevelMax != 100);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_18:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_RANGE && _ruleCursol[RULE_CURSOR_LEVEL_RANGE] == RULE_LEVEL_MAX_HUNDREDS
            && _CB.mEntryRule->mPokemonLevelMax != 1);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_19:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_RANGE && _ruleCursol[RULE_CURSOR_LEVEL_RANGE] == RULE_LEVEL_MAX_TENS
            && _CB.mEntryRule->mPokemonLevelMax != 100);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_20:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_RANGE && _ruleCursol[RULE_CURSOR_LEVEL_RANGE] == RULE_LEVEL_MAX_TENS
            && _CB.mEntryRule->mPokemonLevelMax != 1);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_21:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_RANGE && _ruleCursol[RULE_CURSOR_LEVEL_RANGE] == RULE_LEVEL_MAX_ONES
            && _CB.mEntryRule->mPokemonLevelMax != 100);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_22:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_RANGE && _ruleCursol[RULE_CURSOR_LEVEL_RANGE] == RULE_LEVEL_MAX_ONES
            && _CB.mEntryRule->mPokemonLevelMax != 1);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_23:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_TOTAL && _ruleCursol[RULE_CURSOR_LEVEL_TOTAL] == RULE_LEVEL_TOTAL_HUNDREDS
            && _CB.mEntryRule->mPokemonLevelSumMax != _CB.mEntryRule->mPokemonLevelMax * HERO_PARTY_POKEMON_COUNT);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_24:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_TOTAL && _ruleCursol[RULE_CURSOR_LEVEL_TOTAL] == RULE_LEVEL_TOTAL_HUNDREDS
            && _CB.mEntryRule->mPokemonLevelSumMax != _CB.mEntryRule->mPokemonLevelMin * HERO_PARTY_POKEMON_COUNT);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_25:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_TOTAL && _ruleCursol[RULE_CURSOR_LEVEL_TOTAL] == RULE_LEVEL_TOTAL_TENS
            && _CB.mEntryRule->mPokemonLevelSumMax != _CB.mEntryRule->mPokemonLevelMax * HERO_PARTY_POKEMON_COUNT);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_26:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_TOTAL && _ruleCursol[RULE_CURSOR_LEVEL_TOTAL] == RULE_LEVEL_TOTAL_TENS
            && _CB.mEntryRule->mPokemonLevelSumMax != _CB.mEntryRule->mPokemonLevelMin * HERO_PARTY_POKEMON_COUNT);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_27:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_TOTAL && _ruleCursol[RULE_CURSOR_LEVEL_TOTAL] == RULE_LEVEL_TOTAL_ONES
            && _CB.mEntryRule->mPokemonLevelSumMax != _CB.mEntryRule->mPokemonLevelMax * HERO_PARTY_POKEMON_COUNT);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_28:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_LEVEL_TOTAL && _ruleCursol[RULE_CURSOR_LEVEL_TOTAL] == RULE_LEVEL_TOTAL_ONES
            && _CB.mEntryRule->mPokemonLevelSumMax != _CB.mEntryRule->mPokemonLevelMin * HERO_PARTY_POKEMON_COUNT);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_29:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_BATTLE_TIME_LIMIT && _ruleCursol[RULE_CURSOR_BATTLE_TIME] == RULE_TIME_TENS
            && _CB.mEntryRule->mBattleTimeLimitMinutes != FIGHT_RULE_BATTLE_TIME_MAX_MINUTES);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_30:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_BATTLE_TIME_LIMIT && _ruleCursol[RULE_CURSOR_BATTLE_TIME] == RULE_TIME_TENS
            && _CB.mEntryRule->mBattleTimeLimitMinutes != FIGHT_RULE_BATTLE_TIME_MIN_MINUTES);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_31:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_BATTLE_TIME_LIMIT && _ruleCursol[RULE_CURSOR_BATTLE_TIME] == RULE_TIME_ONES
            && _CB.mEntryRule->mBattleTimeLimitMinutes != FIGHT_RULE_BATTLE_TIME_MAX_MINUTES);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_32:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_BATTLE_TIME_LIMIT && _ruleCursol[RULE_CURSOR_BATTLE_TIME] == RULE_TIME_ONES
            && _CB.mEntryRule->mBattleTimeLimitMinutes != FIGHT_RULE_BATTLE_TIME_MIN_MINUTES);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_09:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_BATTLE_TIME_LIMIT);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mBattleTimeLimitMinutes & FIGHT_RULE_TIME_LIMIT_DISABLED);
        break;
    case TOOL_ITEM_RULE_HELP_33:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_MOVE_TIME_LIMIT && _ruleCursol[RULE_CURSOR_COMMAND_TIME] == RULE_TIME_TENS
            && _CB.mEntryRule->mCommandTimeLimit != FIGHT_RULE_COMMAND_TIME_MAX_UNITS);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_34:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_MOVE_TIME_LIMIT && _ruleCursol[RULE_CURSOR_COMMAND_TIME] == RULE_TIME_TENS
            && _CB.mEntryRule->mCommandTimeLimit != FIGHT_RULE_COMMAND_TIME_MIN_UNITS);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_35:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_MOVE_TIME_LIMIT && _ruleCursol[RULE_CURSOR_COMMAND_TIME] == RULE_TIME_ONES
            && _CB.mEntryRule->mCommandTimeLimit != FIGHT_RULE_COMMAND_TIME_MAX_UNITS);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_36:
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_MOVE_TIME_LIMIT && _ruleCursol[RULE_CURSOR_COMMAND_TIME] == RULE_TIME_ONES
            && _CB.mEntryRule->mCommandTimeLimit != FIGHT_RULE_COMMAND_TIME_MIN_UNITS);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_10:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_MOVE_TIME_LIMIT);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mCommandTimeLimit & FIGHT_RULE_TIME_LIMIT_DISABLED);
        break;
    case TOOL_ITEM_RULE_HELP_G2_03:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_ENTRY_COUNT);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntryRule->mPokemonCountMode == FIGHT_RULE_ENTRY_COUNT_SINGLE_MINIMUM);
        break;
    case TOOL_ITEM_RULE_HELP_G2_04:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_ENTRY_COUNT);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_ENTRY_COUNT
            && _CB.mEntryRule->mPokemonCountMode != FIGHT_RULE_ENTRY_COUNT_SINGLE_MINIMUM && _ruleCursol[RULE_CURSOR_ENTRY_COUNT] == FIGHT_RULE_ENTRY_COUNT_CONFIGURED
            && _CB.mEntryRule->mPokemonCount != HERO_PARTY_POKEMON_COUNT);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_G2_05:
        menuCB_RuleDispColorChenge(window, sprite, RULE_SELECT_ENTRY_COUNT);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.selectedValue == RULE_SELECT_ENTRY_COUNT
            && _CB.mEntryRule->mPokemonCountMode != FIGHT_RULE_ENTRY_COUNT_SINGLE_MINIMUM && _ruleCursol[RULE_CURSOR_ENTRY_COUNT] == FIGHT_RULE_ENTRY_COUNT_CONFIGURED
            && _CB.mEntryRule->mPokemonCount != 1);
        menuCB_RuleDispColorChenge_flag(window, sprite, 1);
        break;
    case TOOL_ITEM_RULE_HELP_G3_01:
    case TOOL_ITEM_RULE_HELP_G3_02:
    case TOOL_ITEM_RULE_HELP_G3_03:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] == RULE_CURSOR_LEVEL_RANGE);
        break;
    case TOOL_ITEM_RULE_HELP_G3_04:
    case TOOL_ITEM_RULE_HELP_G3_05:
    case TOOL_ITEM_RULE_HELP_G3_06:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] == RULE_CURSOR_LEVEL_TOTAL);
        break;
    case TOOL_ITEM_RULE_HELP_G3_07:
    case TOOL_ITEM_RULE_HELP_G3_08:
    case TOOL_ITEM_RULE_HELP_G3_09:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] == RULE_CURSOR_BATTLE_TIME);
        break;
    case TOOL_ITEM_RULE_HELP_G3_10:
    case TOOL_ITEM_RULE_HELP_G3_11:
    case TOOL_ITEM_RULE_HELP_G3_12:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] == RULE_CURSOR_COMMAND_TIME);
        break;
    case TOOL_ITEM_RULE_HELP_G3_13:
    case TOOL_ITEM_RULE_HELP_G3_14:
    case TOOL_ITEM_RULE_PANEL_1_G2_00:
        menuCB_RuleCustomMainCursolColorChenge(sprite);
        menuCB_SpriteDispCheckONorOFF(sprite, _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] == RULE_CURSOR_ENTRY_COUNT);
        break;
    }
}

extern "C" void menuTool_Rule01_Button(tagWINDOW_WORK *)
{
}

extern "C" void menuTool_Rule01_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    menuCB_MenuDispCheckONorOFF_RULE(window, RULE_PAGE_ENTRY);
}

void menuCB_RuleCustomMainCursolColorChenge(tagSPRITE_WORK *sprite)
{
    if (_CB.mEntry.selectedValue != RULE_SELECT_NONE) {
        sprite->mRgba.mBlue = RULE_COLOR_DIM;
        sprite->mRgba.mGreen = RULE_COLOR_DIM;
        sprite->mRgba.mRed = RULE_COLOR_DIM;
    } else {
        sprite->mRgba.mBlue = RULE_COLOR_FULL;
        sprite->mRgba.mGreen = RULE_COLOR_FULL;
        sprite->mRgba.mRed = RULE_COLOR_FULL;
    }
}

void _menuCB_Rule_Page_Chenge_Init(void)
{
    _CB.mEntry.mRuleCursorPrev = _CB.mEntry.mRuleCursor;
    _CB.mEntry.mRuleCursorPrevColor = RULE_CURSOR_ALPHA_FULL;
    _CB.mEntry.mRuleCursorColor = RULE_CURSOR_ALPHA_DIM;
}

extern "C" void menuCB_Rule00_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_RULE_PANEL_5_G2_00:
        sprite->mMsgID = 0;
        menuCBRULE_EditNameDispLarge(window, _CB.mVersus.mRuleNo);
        break;
    case TOOL_ITEM_RULE_HELP_G2_00:
        if (_CB.mEntry.mRuleCursorPrev != -1) {
            winSpriteSetDisp(sprite, false);
        } else {
            menuCB_RuleDispColorChenge_flag(window, sprite, _CB.mEntry.selectedValue == RULE_SELECT_NONE);
            menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleCursor == RULE_PAGE_ENTRY);
        }
        break;
    case TOOL_ITEM_RULE_MAIN_G2_01:
    case TOOL_ITEM_MENU_DATA_198_00:
        if (_CB.mEntry.mRuleCursorPrev != -1) {
            winSpriteSetDisp(sprite, false);
        } else {
            menuCB_RuleDispColorChenge_flag(window, sprite,
                _CB.mEntry.mRuleCursor == RULE_PAGE_POKEMON && _CB.mEntry.selectedValue == RULE_SELECT_NONE);
            menuCB_SpriteDispCheckONorOFF(sprite,
                _CB.mEntry.mRuleCursor == RULE_PAGE_POKEMON || _CB.mEntry.mRuleCursor == RULE_PAGE_RESTRICTED_ITEMS);
        }
        break;
    case TOOL_ITEM_RULE_MAIN_G2_03:
    case TOOL_ITEM_RULE_MAIN_G2_04:
        if (_CB.mEntry.mRuleCursorPrev != -1) {
            winSpriteSetDisp(sprite, false);
        } else {
            menuCB_RuleDispColorChenge_flag(window, sprite, _CB.mEntry.selectedValue == RULE_SELECT_NONE);
            menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleCursor == RULE_PAGE_SPECIAL);
        }
        break;
    case TOOL_ITEM_RULE_MAIN_G2_05:
        if (_CB.mEntry.mRuleCursorPrev != -1) {
            winSpriteSetDisp(sprite, false);
        } else {
            menuCB_RuleDispColorChenge_flag(window, sprite, _CB.mEntry.selectedValue == RULE_SELECT_NONE);
            menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleCursor == RULE_PAGE_BATTLE);
        }
        break;
    case TOOL_ITEM_RULE_MAIN_G2_02:
        if (_CB.mEntry.mRuleCursorPrev != -1) {
            winSpriteSetDisp(sprite, false);
        } else {
            menuCB_RuleDispColorChenge_flag(window, sprite, _CB.mEntry.selectedValue == RULE_SELECT_NONE);
            menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleCursor == RULE_PAGE_BATTLE
                && _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] != -1);
        }
        break;
    case TOOL_ITEM_RULE_MAIN_G2_06:
        if (_CB.mEntry.mRuleCursorPrev != -1) {
            winSpriteSetDisp(sprite, false);
        } else {
            menuCB_RuleDispColorChenge_flag(window, sprite, _CB.mEntry.selectedValue == RULE_SELECT_NONE);
            menuCB_SpriteDispCheckONorOFF(sprite, _CB.mEntry.mRuleCursor == RULE_PAGE_ACTIONS);
        }
        break;
    }
}

extern "C" void menuTool_Rule00_Button(tagWINDOW_WORK *)
{
}

extern "C" void menuTool_Rule00_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    if (pauseIsPause() != 0) {
        return;
    }
    menuCB_AlphaGet(window);

    _CB.mEntry.ruleControlTicks++;

    if (_CB.mEntry.mRuleCursorPrev != -1) {
        _CB.mEntry.mRuleCursorPrevColor -= RULE_CURSOR_ALPHA_STEP;
        _CB.mEntry.mRuleCursorColor += RULE_CURSOR_ALPHA_STEP;
        if (_CB.mEntry.mRuleCursorColor >= RULE_CURSOR_ALPHA_FULL) {
            _CB.mEntry.mRuleCursorColor = RULE_CURSOR_ALPHA_FULL;
            _CB.mEntry.mRuleCursorPrevColor = RULE_CURSOR_ALPHA_DIM;
            _CB.mEntry.mRuleCursorPrev = -1;
        }
        return;
    }

    if (_CB.mVersus.ruleExitRequest >= RULE_EXIT_REQUEST_BACK || _CB.mMenuResult.ruleResult >= RULE_RESULT_SAVED)
        return;
    if (_CB.mMenuResult.standardRuleRequest == 0 || _CB.mMenuResult.savedRuleRequest == 0)
        return;

    if (_CB.mEntry.mRuleCursor == RULE_PAGE_RESTRICTED_ITEMS) {
        if (_ruleCursol2 != -1) {
            if (_ruleCursol2 != _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL]) {
                if (_ruleCursol2 > _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL]) {
                    _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL]++;
                    return;
                }
                _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL]--;
                return;
            }
            _ruleCursol2 = -1;
        }
        if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
            u32 i;

            for (i = 0; i < FIGHT_RULE_REGULATION_ITEM_COUNT; i++) {
                _CB.mEntryRule->mRegulationItemFlags[i] = _ruleTempBuff_DB.mRegulationItemFlags[i];
            }
            _CB.mEntry.mRuleCursor = RULE_PAGE_POKEMON;
            _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR] = 0;
            _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL] = 0;
            _CB.mEntry.ruleListSlideStep = RULE_ITEM_LIST_SLIDE_STEP;
            menuCB_SE_Play(SOUND_SE_MENU_CLOSE);
            return;
        }
        if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
            if (_CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL] + _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR] >= FIGHT_RULE_REGULATION_ITEM_COUNT) {
                _CB.mEntry.mRuleCursor = RULE_PAGE_POKEMON;
                _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR] = 0;
                _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL] = 0;
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mEntry.ruleListSlideStep = RULE_ITEM_LIST_SLIDE_STEP;
                menuCB_SE_Play(SOUND_SE_MENU_CLOSE);
                return;
            }
            menuCB_SE_Play(MENU_SE_CONFIRM);
            {
                u8 *flag = &_CB.mEntryRule->mRegulationItemFlags[_CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL] +
                                                                 _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR]];
                *flag ^= 1;
            }
        }
        if (windowGetKeyRepeat() & WINDOW_KEY_UP) {
            if (_CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR] != 0) {
                _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR]--;
                menuCB_SE_Play(MENU_SE_CURSOR);
            } else if (_CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL] != 0) {
                _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL]--;
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            return;
        }
        if (windowGetKeyRepeat() & WINDOW_KEY_DOWN) {
            if (_CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR] != RULE_ITEM_LIST_LAST_ROW) {
                _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_CURSOR]++;
                menuCB_SE_Play(MENU_SE_CURSOR);
                return;
            }
            if (_CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL] != RULE_ITEM_LIST_LAST_ORIGIN) {
                _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL]++;
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            return;
        }
        if (windowGetKeyRepeat() & WINDOW_KEY_LEFT) {
            _ruleCursol2 = _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL] - RULE_ITEM_LIST_PAGE_STEP;
            if (_ruleCursol2 <= 0) {
                _ruleCursol2 = 0;
            }
            if (_ruleCursol2 != _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL]) {
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            return;
        }
        if (windowGetKeyRepeat() & WINDOW_KEY_RIGHT) {
            _ruleCursol2 = _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL] + RULE_ITEM_LIST_PAGE_STEP;
            if (_ruleCursol2 >= RULE_ITEM_LIST_LAST_ORIGIN) {
                _ruleCursol2 = RULE_ITEM_LIST_LAST_ORIGIN;
            }
            if (_ruleCursol2 != _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL]) {
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            return;
        }
        return;
    }

    if (_CB.mEntry.selectedValue != RULE_SELECT_NONE) {
        switch (_CB.mEntry.selectedValue) {
        case RULE_SELECT_LEVEL_RANGE: {
            s16 levelMin = _CB.mEntryRule->mPokemonLevelMin;
            s16 levelMax = _CB.mEntryRule->mPokemonLevelMax;

            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mEntryRule->mPokemonLevelMin = _ruleTempBuff_DB.mPokemonLevelMin;
                _CB.mEntryRule->mPokemonLevelMax = _ruleTempBuff_DB.mPokemonLevelMax;
                _CB.mEntryRule->mPokemonLevelSumMax = _ruleTempBuff_DB.mPokemonLevelSumMax;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                menuCB_SE_Play(MENU_SE_CONFIRM);
                return;
            }
            if (windowGetKeyRepeat() & WINDOW_KEY_LEFT) {
                if (_ruleCursol[RULE_CURSOR_LEVEL_RANGE] != RULE_LEVEL_MIN_HUNDREDS) {
                    _ruleCursol[RULE_CURSOR_LEVEL_RANGE]--;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                    return;
                }
            }
            if (windowGetKeyRepeat() & WINDOW_KEY_RIGHT) {
                if (_ruleCursol[RULE_CURSOR_LEVEL_RANGE] != RULE_LEVEL_MAX_ONES) {
                    _ruleCursol[RULE_CURSOR_LEVEL_RANGE]++;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                    return;
                }
            }
            if (windowGetKeyRepeat() & WINDOW_KEY_UP) {
                switch (_ruleCursol[RULE_CURSOR_LEVEL_RANGE]) {
                case RULE_LEVEL_MIN_HUNDREDS:
                    _CB.mEntryRule->mPokemonLevelMin += 100;
                    break;
                case RULE_LEVEL_MIN_TENS:
                    _CB.mEntryRule->mPokemonLevelMin += 10;
                    break;
                case RULE_LEVEL_MIN_ONES:
                    _CB.mEntryRule->mPokemonLevelMin += 1;
                    break;
                case RULE_LEVEL_MAX_HUNDREDS:
                    _CB.mEntryRule->mPokemonLevelMax += 100;
                    break;
                case RULE_LEVEL_MAX_TENS:
                    _CB.mEntryRule->mPokemonLevelMax += 10;
                    break;
                case RULE_LEVEL_MAX_ONES:
                    _CB.mEntryRule->mPokemonLevelMax += 1;
                    break;
                }
                if (_CB.mEntryRule->mPokemonLevelMin >= 100) {
                    _CB.mEntryRule->mPokemonLevelMin = 100;
                }
                if (_CB.mEntryRule->mPokemonLevelMax >= 100) {
                    _CB.mEntryRule->mPokemonLevelMax = 100;
                }
                if (_CB.mEntryRule->mPokemonLevelMin >= _CB.mEntryRule->mPokemonLevelMax) {
                    _CB.mEntryRule->mPokemonLevelMax = _CB.mEntryRule->mPokemonLevelMin;
                }
                _CB.mEntryRule->mPokemonLevelSumMax = _CB.mEntryRule->mPokemonLevelMax * HERO_PARTY_POKEMON_COUNT;
            }
            if (windowGetKeyRepeat() & WINDOW_KEY_DOWN) {
                switch (_ruleCursol[RULE_CURSOR_LEVEL_RANGE]) {
                case RULE_LEVEL_MIN_HUNDREDS:
                    _CB.mEntryRule->mPokemonLevelMin -= 100;
                    break;
                case RULE_LEVEL_MIN_TENS:
                    _CB.mEntryRule->mPokemonLevelMin -= 10;
                    break;
                case RULE_LEVEL_MIN_ONES:
                    _CB.mEntryRule->mPokemonLevelMin -= 1;
                    break;
                case RULE_LEVEL_MAX_HUNDREDS:
                    _CB.mEntryRule->mPokemonLevelMax -= 100;
                    break;
                case RULE_LEVEL_MAX_TENS:
                    _CB.mEntryRule->mPokemonLevelMax -= 10;
                    break;
                case RULE_LEVEL_MAX_ONES:
                    _CB.mEntryRule->mPokemonLevelMax -= 1;
                    break;
                }
                if (_CB.mEntryRule->mPokemonLevelMin <= 1) {
                    _CB.mEntryRule->mPokemonLevelMin = 1;
                }
                if (_CB.mEntryRule->mPokemonLevelMax <= 1) {
                    _CB.mEntryRule->mPokemonLevelMax = 1;
                }
                if (_CB.mEntryRule->mPokemonLevelMin >= _CB.mEntryRule->mPokemonLevelMax) {
                    _CB.mEntryRule->mPokemonLevelMin = _CB.mEntryRule->mPokemonLevelMax;
                }
                _CB.mEntryRule->mPokemonLevelSumMax = _CB.mEntryRule->mPokemonLevelMax * HERO_PARTY_POKEMON_COUNT;
            }
            if (levelMin != _CB.mEntryRule->mPokemonLevelMin || levelMax != _CB.mEntryRule->mPokemonLevelMax) {
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;
        }
        case RULE_SELECT_LEVEL_TOTAL: {
            s16 levelSum = _CB.mEntryRule->mPokemonLevelSumMax;

            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mEntryRule->mPokemonLevelSumMax = _ruleTempBuff_DB.mPokemonLevelSumMax;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                menuCB_SE_Play(MENU_SE_CONFIRM);
                return;
            }
            if (windowGetKeyRepeat() & WINDOW_KEY_LEFT) {
                if (_ruleCursol[RULE_CURSOR_LEVEL_TOTAL] != RULE_LEVEL_TOTAL_HUNDREDS) {
                    _ruleCursol[RULE_CURSOR_LEVEL_TOTAL]--;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                    return;
                }
            }
            if (windowGetKeyRepeat() & WINDOW_KEY_RIGHT) {
                if (_ruleCursol[RULE_CURSOR_LEVEL_TOTAL] != RULE_LEVEL_TOTAL_ONES) {
                    _ruleCursol[RULE_CURSOR_LEVEL_TOTAL]++;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                    return;
                }
            }
            if (windowGetKeyRepeat() & WINDOW_KEY_UP) {
                switch (_ruleCursol[RULE_CURSOR_LEVEL_TOTAL]) {
                case RULE_LEVEL_TOTAL_HUNDREDS:
                    _CB.mEntryRule->mPokemonLevelSumMax += 100;
                    break;
                case RULE_LEVEL_TOTAL_TENS:
                    _CB.mEntryRule->mPokemonLevelSumMax += 10;
                    break;
                case RULE_LEVEL_TOTAL_ONES:
                    _CB.mEntryRule->mPokemonLevelSumMax += 1;
                    break;
                }
                if (_CB.mEntryRule->mPokemonLevelSumMax <= (s16)(_CB.mEntryRule->mPokemonLevelMin * HERO_PARTY_POKEMON_COUNT)) {
                    _CB.mEntryRule->mPokemonLevelSumMax = (s16)(_CB.mEntryRule->mPokemonLevelMin * HERO_PARTY_POKEMON_COUNT);
                }
                if (_CB.mEntryRule->mPokemonLevelSumMax >= (s16)(_CB.mEntryRule->mPokemonLevelMax * HERO_PARTY_POKEMON_COUNT)) {
                    _CB.mEntryRule->mPokemonLevelSumMax = (s16)(_CB.mEntryRule->mPokemonLevelMax * HERO_PARTY_POKEMON_COUNT);
                }
            }
            if (windowGetKeyRepeat() & WINDOW_KEY_DOWN) {
                switch (_ruleCursol[RULE_CURSOR_LEVEL_TOTAL]) {
                case RULE_LEVEL_TOTAL_HUNDREDS:
                    _CB.mEntryRule->mPokemonLevelSumMax -= 100;
                    break;
                case RULE_LEVEL_TOTAL_TENS:
                    _CB.mEntryRule->mPokemonLevelSumMax -= 10;
                    break;
                case RULE_LEVEL_TOTAL_ONES:
                    _CB.mEntryRule->mPokemonLevelSumMax -= 1;
                    break;
                }
                if (_CB.mEntryRule->mPokemonLevelSumMax <= (s16)(_CB.mEntryRule->mPokemonLevelMin * HERO_PARTY_POKEMON_COUNT)) {
                    _CB.mEntryRule->mPokemonLevelSumMax = (s16)(_CB.mEntryRule->mPokemonLevelMin * HERO_PARTY_POKEMON_COUNT);
                }
                if (_CB.mEntryRule->mPokemonLevelSumMax >= (s16)(_CB.mEntryRule->mPokemonLevelMax * HERO_PARTY_POKEMON_COUNT)) {
                    _CB.mEntryRule->mPokemonLevelSumMax = (s16)(_CB.mEntryRule->mPokemonLevelMax * HERO_PARTY_POKEMON_COUNT);
                }
            }
            if (levelSum != _CB.mEntryRule->mPokemonLevelSumMax) {
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;
        }
        case RULE_SELECT_BATTLE_TIME_LIMIT: {
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mEntryRule->mBattleTimeLimitMinutes = _ruleTempBuff_DB.mBattleTimeLimitMinutes;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                menuCB_SE_Play(MENU_SE_CONFIRM);
                return;
            }
            if (windowGetKeyRepeat() & WINDOW_KEY_LEFT) {
                if (_ruleCursol[RULE_CURSOR_BATTLE_TIME] != RULE_TIME_TENS) {
                    _ruleCursol[RULE_CURSOR_BATTLE_TIME]--;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                }
                _CB.mEntryRule->mBattleTimeLimitMinutes = abs(_CB.mEntryRule->mBattleTimeLimitMinutes);
                if (_ruleCursol[RULE_CURSOR_BATTLE_TIME] == RULE_TIME_UNLIMITED) {
                    _CB.mEntryRule->mBattleTimeLimitMinutes = abs(_CB.mEntryRule->mBattleTimeLimitMinutes) * -1;
                }
                return;
            }
            if (windowGetKeyRepeat() & WINDOW_KEY_RIGHT) {
                if (_ruleCursol[RULE_CURSOR_BATTLE_TIME] != RULE_TIME_UNLIMITED) {
                    _ruleCursol[RULE_CURSOR_BATTLE_TIME]++;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                }
                _CB.mEntryRule->mBattleTimeLimitMinutes = abs(_CB.mEntryRule->mBattleTimeLimitMinutes);
                if (_ruleCursol[RULE_CURSOR_BATTLE_TIME] == RULE_TIME_UNLIMITED) {
                    _CB.mEntryRule->mBattleTimeLimitMinutes = abs(_CB.mEntryRule->mBattleTimeLimitMinutes) * -1;
                }
                return;
            }
            s16 timeLimit = _CB.mEntryRule->mBattleTimeLimitMinutes;
            if (windowGetKeyRepeat() & WINDOW_KEY_UP) {
                switch (_ruleCursol[RULE_CURSOR_BATTLE_TIME]) {
                case RULE_TIME_TENS:
                    _CB.mEntryRule->mBattleTimeLimitMinutes += 10;
                    if (_CB.mEntryRule->mBattleTimeLimitMinutes >= FIGHT_RULE_BATTLE_TIME_MAX_MINUTES) {
                        _CB.mEntryRule->mBattleTimeLimitMinutes = FIGHT_RULE_BATTLE_TIME_MAX_MINUTES;
                    }
                    break;
                case RULE_TIME_ONES:
                    _CB.mEntryRule->mBattleTimeLimitMinutes += 1;
                    if (_CB.mEntryRule->mBattleTimeLimitMinutes >= FIGHT_RULE_BATTLE_TIME_MAX_MINUTES) {
                        _CB.mEntryRule->mBattleTimeLimitMinutes = FIGHT_RULE_BATTLE_TIME_MAX_MINUTES;
                    }
                    break;
                }
            }
            if (windowGetKeyRepeat() & WINDOW_KEY_DOWN) {
                switch (_ruleCursol[RULE_CURSOR_BATTLE_TIME]) {
                case RULE_TIME_TENS:
                    _CB.mEntryRule->mBattleTimeLimitMinutes -= 10;
                    if (_CB.mEntryRule->mBattleTimeLimitMinutes <= FIGHT_RULE_BATTLE_TIME_MIN_MINUTES) {
                        _CB.mEntryRule->mBattleTimeLimitMinutes = FIGHT_RULE_BATTLE_TIME_MIN_MINUTES;
                    }
                    break;
                case RULE_TIME_ONES:
                    _CB.mEntryRule->mBattleTimeLimitMinutes -= 1;
                    if (_CB.mEntryRule->mBattleTimeLimitMinutes <= FIGHT_RULE_BATTLE_TIME_MIN_MINUTES) {
                        _CB.mEntryRule->mBattleTimeLimitMinutes = FIGHT_RULE_BATTLE_TIME_MIN_MINUTES;
                    }
                    break;
                }
            }
            if (timeLimit != _CB.mEntryRule->mBattleTimeLimitMinutes) {
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;
        }
        case RULE_SELECT_MOVE_TIME_LIMIT: {
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mEntryRule->mCommandTimeLimit = _ruleTempBuff_DB.mCommandTimeLimit;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                menuCB_SE_Play(MENU_SE_CONFIRM);
                return;
            }
            if (windowGetKeyRepeat() & WINDOW_KEY_LEFT) {
                if (_ruleCursol[RULE_CURSOR_COMMAND_TIME] != RULE_TIME_TENS) {
                    _ruleCursol[RULE_CURSOR_COMMAND_TIME]--;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                }
                _CB.mEntryRule->mCommandTimeLimit = abs(_CB.mEntryRule->mCommandTimeLimit);
                if (_ruleCursol[RULE_CURSOR_COMMAND_TIME] == RULE_TIME_UNLIMITED) {
                    _CB.mEntryRule->mCommandTimeLimit = abs(_CB.mEntryRule->mCommandTimeLimit) * -1;
                }
                return;
            }
            if (windowGetKeyRepeat() & WINDOW_KEY_RIGHT) {
                if (_ruleCursol[RULE_CURSOR_COMMAND_TIME] != RULE_TIME_UNLIMITED) {
                    _ruleCursol[RULE_CURSOR_COMMAND_TIME]++;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                }
                _CB.mEntryRule->mCommandTimeLimit = abs(_CB.mEntryRule->mCommandTimeLimit);
                if (_ruleCursol[RULE_CURSOR_COMMAND_TIME] == RULE_TIME_UNLIMITED) {
                    _CB.mEntryRule->mCommandTimeLimit = abs(_CB.mEntryRule->mCommandTimeLimit) * -1;
                }
                return;
            }
            s16 cmdTimeLimit = _CB.mEntryRule->mCommandTimeLimit;
            if (windowGetKeyRepeat() & WINDOW_KEY_UP) {
                switch (_ruleCursol[RULE_CURSOR_COMMAND_TIME]) {
                case RULE_TIME_TENS:
                    _CB.mEntryRule->mCommandTimeLimit += 10;
                    if (_CB.mEntryRule->mCommandTimeLimit >= FIGHT_RULE_COMMAND_TIME_MAX_UNITS) {
                        _CB.mEntryRule->mCommandTimeLimit = FIGHT_RULE_COMMAND_TIME_MAX_UNITS;
                    }
                    break;
                case RULE_TIME_ONES:
                    _CB.mEntryRule->mCommandTimeLimit += 1;
                    if (_CB.mEntryRule->mCommandTimeLimit >= FIGHT_RULE_COMMAND_TIME_MAX_UNITS) {
                        _CB.mEntryRule->mCommandTimeLimit = FIGHT_RULE_COMMAND_TIME_MAX_UNITS;
                    }
                    break;
                }
            }
            if (windowGetKeyRepeat() & WINDOW_KEY_DOWN) {
                switch (_ruleCursol[RULE_CURSOR_COMMAND_TIME]) {
                case RULE_TIME_TENS:
                    _CB.mEntryRule->mCommandTimeLimit -= 10;
                    if (_CB.mEntryRule->mCommandTimeLimit <= FIGHT_RULE_COMMAND_TIME_MIN_UNITS) {
                        _CB.mEntryRule->mCommandTimeLimit = FIGHT_RULE_COMMAND_TIME_MIN_UNITS;
                    }
                    break;
                case RULE_TIME_ONES:
                    _CB.mEntryRule->mCommandTimeLimit -= 1;
                    if (_CB.mEntryRule->mCommandTimeLimit <= FIGHT_RULE_COMMAND_TIME_MIN_UNITS) {
                        _CB.mEntryRule->mCommandTimeLimit = FIGHT_RULE_COMMAND_TIME_MIN_UNITS;
                    }
                    break;
                }
            }
            if (cmdTimeLimit != _CB.mEntryRule->mCommandTimeLimit) {
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;
        }
        case RULE_SELECT_ENTRY_COUNT:
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mEntryRule->mPokemonCount = _ruleTempBuff_DB.mPokemonCount;
                _CB.mEntryRule->mPokemonCountMode = _ruleTempBuff_DB.mPokemonCountMode;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                menuCB_SE_Play(MENU_SE_CONFIRM);
                return;
            }
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_LEFT) {
                _ruleCursol[RULE_CURSOR_ENTRY_COUNT] = FIGHT_RULE_ENTRY_COUNT_CONFIGURED;
                if (_CB.mEntryRule->mPokemonCountMode != _ruleCursol[RULE_CURSOR_ENTRY_COUNT]) {
                    _CB.mEntryRule->mPokemonCountMode = _ruleCursol[RULE_CURSOR_ENTRY_COUNT];
                    menuCB_SE_Play(MENU_SE_CURSOR);
                    return;
                }
            }
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_RIGHT) {
                _ruleCursol[RULE_CURSOR_ENTRY_COUNT] = FIGHT_RULE_ENTRY_COUNT_SINGLE_MINIMUM;
                if (_CB.mEntryRule->mPokemonCountMode != _ruleCursol[RULE_CURSOR_ENTRY_COUNT]) {
                    _CB.mEntryRule->mPokemonCountMode = _ruleCursol[RULE_CURSOR_ENTRY_COUNT];
                    menuCB_SE_Play(MENU_SE_CURSOR);
                    return;
                }
            }
            if (windowGetKeyRepeat() & WINDOW_KEY_UP) {
                if (_ruleCursol[RULE_CURSOR_ENTRY_COUNT] == FIGHT_RULE_ENTRY_COUNT_CONFIGURED && _CB.mEntryRule->mPokemonCount != HERO_PARTY_POKEMON_COUNT) {
                    _CB.mEntryRule->mPokemonCount++;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                    return;
                }
            }
            if (windowGetKeyRepeat() & WINDOW_KEY_DOWN) {
                if (_ruleCursol[RULE_CURSOR_ENTRY_COUNT] == FIGHT_RULE_ENTRY_COUNT_CONFIGURED && _CB.mEntryRule->mPokemonCount != 1) {
                    _CB.mEntryRule->mPokemonCount--;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                }
            }
            return;
        case RULE_SELECT_SAME_SPECIES:
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mEntryRule->mAllowSameSpecies = _ruleTempBuff_DB.mAllowSameSpecies;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                menuCB_SE_Play(MENU_SE_CONFIRM);
                return;
            }
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_DIRECTION_VERTICAL) {
                _CB.mEntryRule->mAllowSameSpecies ^= 1;
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;
        case RULE_SELECT_HELD_ITEM_MODE:
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mEntryRule->mHeldItemMode = _ruleTempBuff_DB.mHeldItemMode;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                if (_CB.mEntryRule->mHeldItemMode != HELD_ITEMS_RESTRICTED) {
                    _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                    menuCB_SE_Play(MENU_SE_CONFIRM);
                    return;
                }
                _CB.mEntry.mRuleCursor = RULE_PAGE_RESTRICTED_ITEMS;
                _CB.mEntry.ruleListSlideStep = -RULE_ITEM_LIST_SLIDE_STEP;
                _ruleCursol2 = -1;
                menuCB_SE_Play(MENU_SE_CONFIRM);
                menuCB_SE_Play(SOUND_SE_MENU_OPEN);
                return;
            }
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_UP) {
                if (_CB.mEntryRule->mHeldItemMode != HELD_ITEMS_ALLOWED) {
                    _CB.mEntryRule->mHeldItemMode--;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                    return;
                }
                _CB.mEntryRule->mHeldItemMode = HELD_ITEMS_RESTRICTED;
                menuCB_SE_Play(MENU_SE_CURSOR);
                return;
            }
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_DOWN) {
                if (_CB.mEntryRule->mHeldItemMode != HELD_ITEMS_RESTRICTED) {
                    _CB.mEntryRule->mHeldItemMode++;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                    return;
                }
                _CB.mEntryRule->mHeldItemMode = HELD_ITEMS_ALLOWED;
                menuCB_SE_Play(MENU_SE_CURSOR);
                return;
            }
            break;
        case RULE_SELECT_SAME_HELD_ITEM:
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mEntryRule->mAllowSameItem = _ruleTempBuff_DB.mAllowSameItem;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                menuCB_SE_Play(MENU_SE_CONFIRM);
                return;
            }
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_DIRECTION_VERTICAL) {
                _CB.mEntryRule->mAllowSameItem ^= 1;
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;
        case RULE_SELECT_REVEAL_DEOXYS:
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mEntryRule->mDeoxysCamouflage = _ruleTempBuff_DB.mDeoxysCamouflage;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                menuCB_SE_Play(MENU_SE_CONFIRM);
                return;
            }
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_DIRECTION_VERTICAL) {
                _CB.mEntryRule->mDeoxysCamouflage ^= 1;
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;
        case RULE_SELECT_SLEEP_CLAUSE:
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mEntryRule->mEnableSbToSleep = _ruleTempBuff_DB.mEnableSbToSleep;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                menuCB_SE_Play(MENU_SE_CONFIRM);
                return;
            }
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_DIRECTION_VERTICAL) {
                _CB.mEntryRule->mEnableSbToSleep ^= 1;
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;
        case RULE_SELECT_SKILL_SWAP:
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mEntryRule->mEnableSkillSwap = _ruleTempBuff_DB.mEnableSkillSwap;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                menuCB_SE_Play(MENU_SE_CONFIRM);
                return;
            }
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_DIRECTION_VERTICAL) {
                _CB.mEntryRule->mEnableSkillSwap ^= 1;
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;
        case RULE_SELECT_SELF_KO_LOSES:
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mEntryRule->mProhibitionSuicide = _ruleTempBuff_DB.mProhibitionSuicide;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                menuCB_SE_Play(MENU_SE_CONFIRM);
                return;
            }
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_DIRECTION_VERTICAL) {
                _CB.mEntryRule->mProhibitionSuicide ^= 1;
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;
        case RULE_SELECT_DESTINY_BOND:
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mEntryRule->mEnableSkillMichidure = _ruleTempBuff_DB.mEnableSkillMichidure;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                menuCB_SE_Play(MENU_SE_CONFIRM);
                return;
            }
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_DIRECTION_VERTICAL) {
                _CB.mEntryRule->mEnableSkillMichidure ^= 1;
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;
        case RULE_SELECT_FREEZE_CLAUSE:
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mEntryRule->mEnableSbToIceed = _ruleTempBuff_DB.mEnableSbToIceed;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                menuCB_SE_Play(MENU_SE_CONFIRM);
                return;
            }
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_DIRECTION_VERTICAL) {
                _CB.mEntryRule->mEnableSbToIceed ^= 1;
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;
        case RULE_SELECT_FIXED_DAMAGE:
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mEntryRule->mEnableSkillSonicBoom = _ruleTempBuff_DB.mEnableSkillSonicBoom;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                menuCB_SE_Play(MENU_SE_CONFIRM);
                return;
            }
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_DIRECTION_VERTICAL) {
                _CB.mEntryRule->mEnableSkillSonicBoom ^= 1;
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;
        case RULE_SELECT_STANDARD_RULE:
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mVersus.standardRuleButton = 1;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                if (_CB.mVersus.standardRuleButton == 0) {
                    _CB.mMenuResult.standardRuleRequest = 0;
                }
                menuCB_SE_Play(MENU_SE_CONFIRM);
                return;
            }
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_DIRECTION_VERTICAL) {
                _CB.mVersus.standardRuleButton ^= 1;
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
            break;
        case RULE_SELECT_SAVED_RULE:
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                _CB.mVersus.savedRuleButton = 1;
                menuCB_SE_Play(MENU_SE_CANCEL);
                return;
            }
            if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                _CB.mEntry.selectedValue = RULE_SELECT_NONE;
                if (_CB.mVersus.savedRuleButton == 0) {
                    _CB.mMenuResult.savedRuleRequest = 0;
                }
                menuCB_SE_Play(MENU_SE_CONFIRM);
                return;
            }
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_DIRECTION_VERTICAL) {
                _CB.mVersus.savedRuleButton ^= 1;
                menuCB_SE_Play(MENU_SE_CURSOR);
            }
        default:
            return;
        }
    } else {
        if (windowGetKeyInfo()->mKeyTrg & (WINDOW_KEY_START | WINDOW_KEY_CANCEL)) {
            _CB.mVersus.ruleExitRequest = RULE_EXIT_REQUEST_BACK;
            menuCB_SE_Play(MENU_SE_CANCEL);
            return;
        }
        if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) &&
            _CB.mEntry.mRuleCursor == RULE_PAGE_ACTIONS && _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_4] == 2) {
            _CB.mVersus.ruleExitRequest = RULE_EXIT_REQUEST_LEAVE_ROW;
            menuCB_SE_Play(MENU_SE_CONFIRM);
            return;
        }
        if (_CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] == -1) {
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_UP) {
                if (_CB.mEntry.mRuleCursor != RULE_PAGE_ENTRY) {
                    _menuCB_Rule_Page_Chenge_Init();
                    _CB.mEntry.mRuleCursor--;
                    menuCB_SE_Play(SOUND_SE_MENU_CLOSE);
                    menuCB_SE_Play(SOUND_SE_MENU_OPEN);
                }
                return;
            }
            if ((windowGetKeyInfo()->mKeyTrg | windowGetKeyInfo2()->mKeyTrg) & WINDOW_KEY_DOWN) {
                if (_CB.mEntry.mRuleCursor != RULE_PAGE_BATTLE) {
                    _menuCB_Rule_Page_Chenge_Init();
                    _CB.mEntry.mRuleCursor++;
                    menuCB_SE_Play(SOUND_SE_MENU_CLOSE);
                    menuCB_SE_Play(SOUND_SE_MENU_OPEN);
                }
                return;
            }
            return;
        }
        if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
            menuCBRule_CopyRuleData(&_ruleTempBuff_DB, _CB.mEntryRule);
            _CB.mEntry.selectedValue = (_CB.mEntry.mRuleCursor + 1) << RULE_SELECT_PAGE_SHIFT;
            switch (_CB.mEntry.mRuleCursor) {
            case RULE_PAGE_ENTRY:
                _CB.mEntry.selectedValue += _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY];
                switch (_CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY]) {
                case RULE_CURSOR_LEVEL_RANGE:
                case RULE_CURSOR_LEVEL_TOTAL:
                    _ruleCursol[RULE_CURSOR_LEVEL_RANGE] = RULE_LEVEL_MIN_HUNDREDS;
                    _ruleCursol[RULE_CURSOR_LEVEL_TOTAL] = RULE_LEVEL_TOTAL_HUNDREDS;
                    break;
                case RULE_CURSOR_BATTLE_TIME:
                    if (_CB.mEntryRule->mBattleTimeLimitMinutes & FIGHT_RULE_TIME_LIMIT_DISABLED) {
                        _ruleCursol[RULE_CURSOR_BATTLE_TIME] = RULE_TIME_UNLIMITED;
                    } else {
                        _ruleCursol[RULE_CURSOR_BATTLE_TIME] = RULE_TIME_TENS;
                    }
                    break;
                case RULE_CURSOR_COMMAND_TIME:
                    if (_CB.mEntryRule->mCommandTimeLimit & FIGHT_RULE_TIME_LIMIT_DISABLED) {
                        _ruleCursol[RULE_CURSOR_COMMAND_TIME] = RULE_TIME_UNLIMITED;
                    } else {
                        _ruleCursol[RULE_CURSOR_COMMAND_TIME] = RULE_TIME_TENS;
                    }
                    break;
                case RULE_CURSOR_ENTRY_COUNT:
                    if (_CB.mEntryRule->mPokemonCountMode == FIGHT_RULE_ENTRY_COUNT_SINGLE_MINIMUM) {
                        _ruleCursol[RULE_CURSOR_ENTRY_COUNT] = FIGHT_RULE_ENTRY_COUNT_SINGLE_MINIMUM;
                    } else {
                        _ruleCursol[RULE_CURSOR_ENTRY_COUNT] = FIGHT_RULE_ENTRY_COUNT_CONFIGURED;
                    }
                    break;
                }
                break;
            case RULE_PAGE_POKEMON:
                _CB.mEntry.selectedValue += _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_1];
                break;
            case RULE_PAGE_SPECIAL:
                _CB.mEntry.selectedValue += _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_2];
                break;
            case RULE_PAGE_BATTLE:
                _CB.mEntry.selectedValue += _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_3];
                break;
            case RULE_PAGE_ACTIONS:
                _CB.mEntry.selectedValue += _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_4];
                break;
            }
            menuCB_SE_Play(MENU_SE_CONFIRM);
        }
        if (windowGetKeyRepeat() & WINDOW_KEY_UP) {
            switch (_CB.mEntry.mRuleCursor) {
            case RULE_PAGE_ENTRY:
                if (_CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] != 0) {
                    _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY]--;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                }
                return;
            case RULE_PAGE_POKEMON:
                if (_CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_1] == 0) {
                    _menuCB_Rule_Page_Chenge_Init();
                    _CB.mEntry.mRuleCursor--;
                    menuCB_SE_Play(SOUND_SE_MENU_CLOSE);
                    menuCB_SE_Play(SOUND_SE_MENU_OPEN);
                } else {
                    _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_1]--;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                }
                return;
            case RULE_PAGE_SPECIAL:
                if (_CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_2] == 0) {
                    _menuCB_Rule_Page_Chenge_Init();
                    _CB.mEntry.mRuleCursor--;
                    menuCB_SE_Play(SOUND_SE_MENU_CLOSE);
                    menuCB_SE_Play(SOUND_SE_MENU_OPEN);
                } else {
                    _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_2]--;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                }
                return;
            case RULE_PAGE_BATTLE:
                if (_CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_3] == 0) {
                    _menuCB_Rule_Page_Chenge_Init();
                    _CB.mEntry.mRuleCursor--;
                    menuCB_SE_Play(SOUND_SE_MENU_CLOSE);
                    menuCB_SE_Play(SOUND_SE_MENU_OPEN);
                } else {
                    _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_3]--;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                }
                return;
            case RULE_PAGE_ACTIONS:
                if (_CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_4] == 0) {
                    _menuCB_Rule_Page_Chenge_Init();
                    _CB.mEntry.mRuleCursor--;
                    menuCB_SE_Play(SOUND_SE_MENU_CLOSE);
                    menuCB_SE_Play(SOUND_SE_MENU_OPEN);
                } else {
                    _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_4]--;
                    menuCB_SE_Play(MENU_SE_CURSOR);
                }
                return;
            }
        } else if (windowGetKeyRepeat() & WINDOW_KEY_DOWN) {
            switch (_CB.mEntry.mRuleCursor) {
            case RULE_PAGE_ENTRY:
                _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY]++;
                if (_CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] == RULE_CURSOR_COUNT) {
                    _CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY]--;
                    _menuCB_Rule_Page_Chenge_Init();
                    _CB.mEntry.mRuleCursor++;
                    menuCB_SE_Play(SOUND_SE_MENU_CLOSE);
                    menuCB_SE_Play(SOUND_SE_MENU_OPEN);
                    return;
                }
                menuCB_SE_Play(MENU_SE_CURSOR);
                return;
            case RULE_PAGE_POKEMON:
                _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_1]++;
                if (_CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_1] == 3) {
                    _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_1]--;
                    _menuCB_Rule_Page_Chenge_Init();
                    _CB.mEntry.mRuleCursor++;
                    menuCB_SE_Play(SOUND_SE_MENU_CLOSE);
                    menuCB_SE_Play(SOUND_SE_MENU_OPEN);
                    return;
                }
                menuCB_SE_Play(MENU_SE_CURSOR);
                return;
            case RULE_PAGE_SPECIAL:
                _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_2]++;
                if (_CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_2] == 3) {
                    _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_2]--;
                    _menuCB_Rule_Page_Chenge_Init();
                    _CB.mEntry.mRuleCursor++;
                    menuCB_SE_Play(SOUND_SE_MENU_CLOSE);
                    menuCB_SE_Play(SOUND_SE_MENU_OPEN);
                    return;
                }
                menuCB_SE_Play(MENU_SE_CURSOR);
                return;
            case RULE_PAGE_BATTLE:
                _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_3]++;
                if (_CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_3] == 4) {
                    _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_3]--;
                    _menuCB_Rule_Page_Chenge_Init();
                    _CB.mEntry.mRuleCursor++;
                    menuCB_SE_Play(SOUND_SE_MENU_CLOSE);
                    menuCB_SE_Play(SOUND_SE_MENU_OPEN);
                    return;
                }
                menuCB_SE_Play(MENU_SE_CURSOR);
                return;
            case RULE_PAGE_ACTIONS:
                _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_4]++;
                if (_CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_4] == 3) {
                    _CB.mVersus.mRuleRowSelect[RULE_ROW_PAGE_4]--;
                    return;
                }
                menuCB_SE_Play(MENU_SE_CURSOR);
                return;
            }
        }
        return;
    }
}
extern "C" void menuCB_tunaidePokemonSelect_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    s32 country;
    s16 width;
    s16 width2;
    s16 width3;

    country = pokecoloGetCountryCode();
    if (country != POKECOLO_COUNTRY_CODE_JAPAN && country >= 0 && country < 3) {
        width = GSmsgGetMessageSize(MSG_CB_ENTRY_CONFIRM_CAPTION) >> 16;
        width2 = GSmsgGetMessageSize(MSG_CB_ENTRY_CONFIRM_FIRST_CHOICE) >> 16;
        width3 = GSmsgGetMessageSize(MSG_CB_ENTRY_CONFIRM_SECOND_CHOICE) >> 16;
        if (width < width2)
            width = width2;
        if (width < width3)
            width = width3;

        switch (sprite->mItemID) {
        case TOOL_ITEM_MENU_DATA_226_02:
        case TOOL_ITEM_MENU_DATA_226_05:
        case TOOL_ITEM_MENU_DATA_226_08:
            sprite->mWidth = width + 20;
            break;
        case TOOL_ITEM_MENU_DATA_226_03:
        case TOOL_ITEM_MENU_DATA_226_06:
        case TOOL_ITEM_MENU_DATA_226_09:
            sprite->mX = width + 94;
            break;
        }
    }

    switch (sprite->mItemID) {
    case TOOL_ITEM_MENU_DATA_226_10:
        winSpriteSetDisp(sprite, false);
        if (window->mCursor.y >= 0) {
            menuSubDrawCursorBackAnimeOnOffAuto(window, winSpriteGetLayerID(window, sprite), 0,
                                                window->mCursor.y * 35, sprite->mWidth, sprite->mHeight,
                                                window->mRgba.mColorA, MENU_SUB_CURSOR_BACK_STYLE_VARIANT);
        }
    case TOOL_ITEM_MENU_DATA_226_12:
        sprite->mMsgID = MSG_CB_ENTRY_CONFIRM_FIRST_CHOICE;
        break;
    case TOOL_ITEM_MENU_DATA_226_13:
        sprite->mMsgID = MSG_CB_ENTRY_CONFIRM_SECOND_CHOICE;
        break;
    case TOOL_ITEM_MENU_DATA_226_11:
        sprite->mMsgID = MSG_CB_ENTRY_CONFIRM_CAPTION;
        break;
    default:
        break;
    }
}

extern "C" void menuTool_tunaideEntryConfirm_Button(tagWINDOW_WORK *window)
{
    if (_CB.mEntry.mEntryState == ENTRY_STATE_CONFIRM) {
        if (_CB.mEntry.confirmationInputDelay != 0) {
            _CB.mEntry.confirmationInputDelay--;
        } else {
            _CB.mVersus.selectResult = window->mCursor.y;
            if (pauseIsPause() == 0) {
                if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) {
                    _CB.mMenuResult.confirmationComplete = 1;
                } else if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
                    _CB.mVersus.selectResult = 1;
                    _CB.mMenuResult.confirmationComplete = 1;
                }
            }
        }
    }
}

extern "C" void menuTool_Cursol_Ctrl(tagWINDOW_WORK *window)
{
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    menuCB_MenuDispCheckONorOFF(window, _CB.mEntry.mEntryState == ENTRY_STATE_CONFIRM);
}

void menuCB_tunaidePokemonSelect1_Disp_Sub(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, u32 playerIndex)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_MENU_DATA_198_10:
    case TOOL_ITEM_MENU_DATA_198_55:
    case TOOL_ITEM_MENU_DATA_198_100:
    case TOOL_ITEM_MENU_DATA_198_145:
        menuCB_BattleEntryPokemonSelectDisp(sprite, playerIndex, 0);
        break;
    case TOOL_ITEM_MENU_DATA_198_11:
    case TOOL_ITEM_MENU_DATA_198_56:
    case TOOL_ITEM_MENU_DATA_198_101:
    case TOOL_ITEM_MENU_DATA_198_146:
        menuCB_BattleEntryPokemonSelectDisp(sprite, playerIndex, 1);
        break;
    case TOOL_ITEM_MENU_DATA_198_12:
    case TOOL_ITEM_MENU_DATA_198_57:
    case TOOL_ITEM_MENU_DATA_198_102:
    case TOOL_ITEM_MENU_DATA_198_147:
        menuCB_BattleEntryPokemonSelectDisp(sprite, playerIndex, 2);
        break;
    case TOOL_ITEM_MENU_DATA_198_13:
    case TOOL_ITEM_MENU_DATA_198_58:
    case TOOL_ITEM_MENU_DATA_198_103:
    case TOOL_ITEM_MENU_DATA_198_148:
        menuCB_BattleEntryPokemonSelectDisp(sprite, playerIndex, 3);
        break;
    case TOOL_ITEM_MENU_DATA_198_14:
    case TOOL_ITEM_MENU_DATA_198_59:
    case TOOL_ITEM_MENU_DATA_198_104:
    case TOOL_ITEM_MENU_DATA_198_149:
        menuCB_BattleEntryPokemonSelectDisp(sprite, playerIndex, 4);
        break;
    case TOOL_ITEM_MENU_DATA_198_15:
    case TOOL_ITEM_MENU_DATA_198_60:
    case TOOL_ITEM_MENU_DATA_198_105:
    case TOOL_ITEM_MENU_DATA_198_150:
        menuCB_BattleEntryPokemonSelectDisp(sprite, playerIndex, 5);
        break;

    case TOOL_ITEM_MENU_DATA_198_16:
    case TOOL_ITEM_MENU_DATA_198_61:
    case TOOL_ITEM_MENU_DATA_198_106:
    case TOOL_ITEM_MENU_DATA_198_151:
        menuCBPokemonEntryDispPokemonFace(window, sprite, playerIndex, 0);
        break;
    case TOOL_ITEM_MENU_DATA_198_17:
    case TOOL_ITEM_MENU_DATA_198_62:
    case TOOL_ITEM_MENU_DATA_198_107:
    case TOOL_ITEM_MENU_DATA_198_152:
        menuCBPokemonEntryDispPokemonFace(window, sprite, playerIndex, 1);
        break;
    case TOOL_ITEM_MENU_DATA_198_18:
    case TOOL_ITEM_MENU_DATA_198_63:
    case TOOL_ITEM_MENU_DATA_198_108:
    case TOOL_ITEM_MENU_DATA_198_153:
        menuCBPokemonEntryDispPokemonFace(window, sprite, playerIndex, 2);
        break;
    case TOOL_ITEM_MENU_DATA_198_19:
    case TOOL_ITEM_MENU_DATA_198_64:
    case TOOL_ITEM_MENU_DATA_198_109:
    case TOOL_ITEM_MENU_DATA_198_154:
        menuCBPokemonEntryDispPokemonFace(window, sprite, playerIndex, 3);
        break;
    case TOOL_ITEM_MENU_DATA_198_20:
    case TOOL_ITEM_MENU_DATA_198_65:
    case TOOL_ITEM_MENU_DATA_198_110:
    case TOOL_ITEM_MENU_DATA_198_155:
        menuCBPokemonEntryDispPokemonFace(window, sprite, playerIndex, 4);
        break;
    case TOOL_ITEM_MENU_DATA_198_21:
    case TOOL_ITEM_MENU_DATA_198_66:
    case TOOL_ITEM_MENU_DATA_198_111:
    case TOOL_ITEM_MENU_DATA_198_156:
        menuCBPokemonEntryDispPokemonFace(window, sprite, playerIndex, 5);
        break;

    case TOOL_ITEM_MENU_DATA_198_22:
    case TOOL_ITEM_MENU_DATA_198_67:
    case TOOL_ITEM_MENU_DATA_198_112:
    case TOOL_ITEM_MENU_DATA_198_157:
        break;

    case TOOL_ITEM_MENU_DATA_198_23:
    case TOOL_ITEM_MENU_DATA_198_68:
    case TOOL_ITEM_MENU_DATA_198_113:
    case TOOL_ITEM_MENU_DATA_198_158:
        menuCBPokemonEntryBallAnaDisp(sprite, playerIndex, 1);
        break;
    case TOOL_ITEM_MENU_DATA_198_24:
    case TOOL_ITEM_MENU_DATA_198_69:
    case TOOL_ITEM_MENU_DATA_198_114:
    case TOOL_ITEM_MENU_DATA_198_159:
        menuCBPokemonEntryBallAnaDisp(sprite, playerIndex, 2);
        break;
    case TOOL_ITEM_MENU_DATA_198_25:
    case TOOL_ITEM_MENU_DATA_198_70:
    case TOOL_ITEM_MENU_DATA_198_115:
    case TOOL_ITEM_MENU_DATA_198_160:
        menuCBPokemonEntryBallAnaDisp(sprite, playerIndex, 3);
        break;
    case TOOL_ITEM_MENU_DATA_198_26:
    case TOOL_ITEM_MENU_DATA_198_71:
    case TOOL_ITEM_MENU_DATA_198_116:
    case TOOL_ITEM_MENU_DATA_198_161:
        menuCBPokemonEntryBallAnaDisp(sprite, playerIndex, 4);
        break;
    case TOOL_ITEM_MENU_DATA_198_27:
    case TOOL_ITEM_MENU_DATA_198_72:
    case TOOL_ITEM_MENU_DATA_198_117:
    case TOOL_ITEM_MENU_DATA_198_162:
        menuCBPokemonEntryBallAnaDisp(sprite, playerIndex, 5);
        break;
    case TOOL_ITEM_MENU_DATA_198_28:
    case TOOL_ITEM_MENU_DATA_198_73:
    case TOOL_ITEM_MENU_DATA_198_118:
    case TOOL_ITEM_MENU_DATA_198_163:
        menuCBPokemonEntryBallAnaDisp(sprite, playerIndex, 6);
        break;

    case TOOL_ITEM_MENU_DATA_198_29:
    case TOOL_ITEM_MENU_DATA_198_74:
    case TOOL_ITEM_MENU_DATA_198_119:
    case TOOL_ITEM_MENU_DATA_198_164:
        menuCBPokemonEntryBallDisp(sprite, playerIndex, 1);
        break;
    case TOOL_ITEM_MENU_DATA_198_30:
    case TOOL_ITEM_MENU_DATA_198_75:
    case TOOL_ITEM_MENU_DATA_198_120:
    case TOOL_ITEM_MENU_DATA_198_165:
        menuCBPokemonEntryBallDisp(sprite, playerIndex, 2);
        break;
    case TOOL_ITEM_MENU_DATA_198_31:
    case TOOL_ITEM_MENU_DATA_198_76:
    case TOOL_ITEM_MENU_DATA_198_121:
    case TOOL_ITEM_MENU_DATA_198_166:
        menuCBPokemonEntryBallDisp(sprite, playerIndex, 3);
        break;
    case TOOL_ITEM_MENU_DATA_198_32:
    case TOOL_ITEM_MENU_DATA_198_77:
    case TOOL_ITEM_MENU_DATA_198_122:
    case TOOL_ITEM_MENU_DATA_198_167:
        menuCBPokemonEntryBallDisp(sprite, playerIndex, 4);
        break;
    case TOOL_ITEM_MENU_DATA_198_33:
    case TOOL_ITEM_MENU_DATA_198_78:
    case TOOL_ITEM_MENU_DATA_198_123:
    case TOOL_ITEM_MENU_DATA_198_168:
        menuCBPokemonEntryBallDisp(sprite, playerIndex, 5);
        break;
    case TOOL_ITEM_MENU_DATA_198_34:
    case TOOL_ITEM_MENU_DATA_198_79:
    case TOOL_ITEM_MENU_DATA_198_124:
    case TOOL_ITEM_MENU_DATA_198_169:
        menuCBPokemonEntryBallDisp(sprite, playerIndex, 6);
        break;

    case TOOL_ITEM_MENU_DATA_198_35:
    case TOOL_ITEM_MENU_DATA_198_80:
    case TOOL_ITEM_MENU_DATA_198_125:
    case TOOL_ITEM_MENU_DATA_198_170:
        menuCB_SpriteDispCheckONorOFF(sprite, menuCBPokemonGetItemDataId(playerIndex, 5));
        break;
    case TOOL_ITEM_MENU_DATA_198_36:
    case TOOL_ITEM_MENU_DATA_198_81:
    case TOOL_ITEM_MENU_DATA_198_126:
    case TOOL_ITEM_MENU_DATA_198_171:
        menuCB_SpriteDispCheckONorOFF(sprite, menuCBPokemonGetItemDataId(playerIndex, 4));
        break;
    case TOOL_ITEM_MENU_DATA_198_37:
    case TOOL_ITEM_MENU_DATA_198_82:
    case TOOL_ITEM_MENU_DATA_198_127:
    case TOOL_ITEM_MENU_DATA_198_172:
        menuCB_SpriteDispCheckONorOFF(sprite, menuCBPokemonGetItemDataId(playerIndex, 3));
        break;
    case TOOL_ITEM_MENU_DATA_198_38:
    case TOOL_ITEM_MENU_DATA_198_83:
    case TOOL_ITEM_MENU_DATA_198_128:
    case TOOL_ITEM_MENU_DATA_198_173:
        menuCB_SpriteDispCheckONorOFF(sprite, menuCBPokemonGetItemDataId(playerIndex, 2));
        break;
    case TOOL_ITEM_MENU_DATA_198_39:
    case TOOL_ITEM_MENU_DATA_198_84:
    case TOOL_ITEM_MENU_DATA_198_129:
    case TOOL_ITEM_MENU_DATA_198_174:
        menuCB_SpriteDispCheckONorOFF(sprite, menuCBPokemonGetItemDataId(playerIndex, 1));
        break;
    case TOOL_ITEM_MENU_DATA_198_40:
    case TOOL_ITEM_MENU_DATA_198_85:
    case TOOL_ITEM_MENU_DATA_198_130:
    case TOOL_ITEM_MENU_DATA_198_175:
        menuCB_SpriteDispCheckONorOFF(sprite, menuCBPokemonGetItemDataId(playerIndex, 0));
        break;

    case TOOL_ITEM_MENU_DATA_198_41:
    case TOOL_ITEM_MENU_DATA_198_86:
    case TOOL_ITEM_MENU_DATA_198_131:
    case TOOL_ITEM_MENU_DATA_198_176:
        menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(tunaideSlotMarkSpriteIDs[_CB.mTrainer[playerIndex].mPlayerID]));
        break;

    case TOOL_ITEM_MENU_DATA_198_42:
    case TOOL_ITEM_MENU_DATA_198_87:
    case TOOL_ITEM_MENU_DATA_198_132:
    case TOOL_ITEM_MENU_DATA_198_177:
        menuCBPokemonSexOnly(window, playerIndex, 5, 1);
        break;
    case TOOL_ITEM_MENU_DATA_198_43:
    case TOOL_ITEM_MENU_DATA_198_88:
    case TOOL_ITEM_MENU_DATA_198_133:
    case TOOL_ITEM_MENU_DATA_198_178:
        menuCBPokemonSexOnly(window, playerIndex, 4, 1);
        break;
    case TOOL_ITEM_MENU_DATA_198_44:
    case TOOL_ITEM_MENU_DATA_198_89:
    case TOOL_ITEM_MENU_DATA_198_134:
    case TOOL_ITEM_MENU_DATA_198_179:
        menuCBPokemonSexOnly(window, playerIndex, 3, 1);
        break;
    case TOOL_ITEM_MENU_DATA_198_45:
    case TOOL_ITEM_MENU_DATA_198_90:
    case TOOL_ITEM_MENU_DATA_198_135:
    case TOOL_ITEM_MENU_DATA_198_180:
        menuCBPokemonSexOnly(window, playerIndex, 2, 1);
        break;
    case TOOL_ITEM_MENU_DATA_198_46:
    case TOOL_ITEM_MENU_DATA_198_91:
    case TOOL_ITEM_MENU_DATA_198_136:
    case TOOL_ITEM_MENU_DATA_198_181:
        menuCBPokemonSexOnly(window, playerIndex, 1, 1);
        break;
    case TOOL_ITEM_MENU_DATA_198_47:
    case TOOL_ITEM_MENU_DATA_198_92:
    case TOOL_ITEM_MENU_DATA_198_137:
    case TOOL_ITEM_MENU_DATA_198_182:
        menuCBPokemonSexOnly(window, playerIndex, 0, 1);
        break;

    case TOOL_ITEM_MENU_DATA_198_48:
    case TOOL_ITEM_MENU_DATA_198_93:
    case TOOL_ITEM_MENU_DATA_198_138:
    case TOOL_ITEM_MENU_DATA_198_183:
        menuCBPokemonNameOnly(window, playerIndex, 5, 0);
        break;
    case TOOL_ITEM_MENU_DATA_198_49:
    case TOOL_ITEM_MENU_DATA_198_94:
    case TOOL_ITEM_MENU_DATA_198_139:
    case TOOL_ITEM_MENU_DATA_198_184:
        menuCBPokemonNameOnly(window, playerIndex, 4, 0);
        break;
    case TOOL_ITEM_MENU_DATA_198_50:
    case TOOL_ITEM_MENU_DATA_198_95:
    case TOOL_ITEM_MENU_DATA_198_140:
    case TOOL_ITEM_MENU_DATA_198_185:
        menuCBPokemonNameOnly(window, playerIndex, 3, 0);
        break;
    case TOOL_ITEM_MENU_DATA_198_51:
    case TOOL_ITEM_MENU_DATA_198_96:
    case TOOL_ITEM_MENU_DATA_198_141:
    case TOOL_ITEM_MENU_DATA_198_186:
        menuCBPokemonNameOnly(window, playerIndex, 2, 0);
        break;
    case TOOL_ITEM_MENU_DATA_198_52:
    case TOOL_ITEM_MENU_DATA_198_97:
    case TOOL_ITEM_MENU_DATA_198_142:
    case TOOL_ITEM_MENU_DATA_198_187:
        menuCBPokemonNameOnly(window, playerIndex, 1, 0);
        break;
    case TOOL_ITEM_MENU_DATA_198_53:
    case TOOL_ITEM_MENU_DATA_198_98:
    case TOOL_ITEM_MENU_DATA_198_143:
    case TOOL_ITEM_MENU_DATA_198_188:
        menuCBPokemonNameOnly(window, playerIndex, 0, 0);
        break;

    case TOOL_ITEM_MENU_DATA_198_54:
    case TOOL_ITEM_MENU_DATA_198_99:
    case TOOL_ITEM_MENU_DATA_198_144:
    case TOOL_ITEM_MENU_DATA_198_189:
        toobattle_drawHeroNames(window, playerIndex);
        break;

    default:
        break;
    }
}

extern "C" void menuCB_tunaidePokemonSelect1_Disp_RD(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    if (menuCB_GCStatusDispMode(sprite, GC_STATUS_DISPLAY_MULTI)) {
        menuCB_tunaidePokemonSelect1_Disp_Sub(window, sprite, 3);
    }
}

extern "C" void menuCB_tunaidePokemonSelect1_Disp_RU(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    if (menuCB_GCStatusDispMode(sprite, GC_STATUS_DISPLAY_MULTI)) {
        menuCB_tunaidePokemonSelect1_Disp_Sub(window, sprite, 2);
    }
}

extern "C" void menuCB_tunaidePokemonSelect1_Disp_LD(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    menuCB_tunaidePokemonSelect1_Disp_Sub(window, sprite, 1);
}

extern "C" void menuCB_tunaidePokemonSelect1_Disp_LU(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    menuCB_tunaidePokemonSelect1_Disp_Sub(window, sprite, 0);
}

extern "C" void menuCB_tunaidePokemonSelect1_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_PARTY_BACKGROUND_00: {
        u32 messageID;
        if (pGCB->mRulesetData[pGCB->ruleId].mPokemonCountMode == FIGHT_RULE_ENTRY_COUNT_CONFIGURED) {
            msgctrlSetValue(MSGCTRL_VALUE_DIGIT, pGCB->mRulesetData[pGCB->ruleId].mPokemonCount);
            messageID = MSG_CB_ENTRY_SELECT_POKEMON_COUNT;
        } else {
            messageID = MSG_CB_ENTRY_CHOOSE_POKEMON;
        }
        GSmsgPrint2(window->mLayerID, 0, 0, window->mRgba.mColorA | MENU_CB_TEXT_WHITE_RGB, messageID);
        break;
    }

    case TOOL_ITEM_MENU_DATA_198_196:
        sprite->mMsgID = MSG_CB_PARTY_SUMMARY;
        menuCBPokemonEntryDisp(sprite);
        break;

    case TOOL_ITEM_MENU_DATA_198_197:
        sprite->mMsgID = MSG_CB_PARTY_CONFIRM_POKEMON;
        menuCBPokemonEntryDisp(sprite);
        if (pGCB->mRulesetData[pGCB->ruleId].mPokemonCountMode == FIGHT_RULE_ENTRY_COUNT_CONFIGURED) {
            winSpriteSetDisp(sprite, 0);
        }
        break;

    case TOOL_ITEM_MENU_DATA_198_198:
        sprite->mMsgID = MSG_CB_PARTY_DESELECT;
        menuCBPokemonEntryDisp(sprite);
        break;

    case TOOL_ITEM_MENU_DATA_198_04:
    case TOOL_ITEM_MENU_DATA_198_05:
    case TOOL_ITEM_MENU_DATA_198_06:
    case TOOL_ITEM_MENU_DATA_198_08:
    case TOOL_ITEM_MENU_DATA_198_09:
        menuCBPokemonEntryDisp(sprite);
        break;

    case TOOL_ITEM_MENU_DATA_198_07:
        menuCBPokemonEntryDisp(sprite);
        if (pGCB->mRulesetData[pGCB->ruleId].mPokemonCountMode == FIGHT_RULE_ENTRY_COUNT_CONFIGURED) {
            winSpriteSetDisp(sprite, 0);
        }
        break;

    case TOOL_ITEM_MENU_DATA_198_195:
        menuCBPokemonEntryGCControlDisp(sprite, 0);
        break;

    case TOOL_ITEM_MENU_DATA_198_194:
        menuCBPokemonEntryGCControlDisp(sprite, 1);
        break;

    case TOOL_ITEM_MENU_DATA_198_193:
        menuCBPokemonEntryGCControlDisp(sprite, 2);
        break;

    case TOOL_ITEM_MENU_DATA_198_192:
        menuCBPokemonEntryGCControlDisp(sprite, 3);
        break;

    case TOOL_ITEM_MENU_DATA_198_191:
        menuCBPokemonEntryGCControlDisp(sprite, 4);
        break;

    case TOOL_ITEM_MENU_DATA_198_190:
        menuCBPokemonEntryGCControlDisp(sprite, 5);
        break;

    default:
        break;
    }
}

extern "C" void menuTool_tunaidePokemonSelect1_Button(tagWINDOW_WORK *window)
{
}

extern "C" void menuTool_tunaidePokemonSelect1_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    _CB.mEntry.previewPokemonSlot = -1;
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    if (menuCB_GetDisconnectedGBA() != 0) {
        _CB.mGba.mPlayerLeftEntry = 1;
        return;
    }
    menuCBPokemonEntryButtonTask_20041006();
    if (_CB.mEntry.mEntryState >= ENTRY_STATE_CONFIRM)
        return;
    if (pauseIsPause() != 0)
        return;
    if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) != 0) {
        if (toolentryTaisengetEtnryPokemonOrderNum(0) >= menuCBPokemonEntryPokemonNumMin(0) &&
            toolentryTaisenGetHomePlace(0) == 0) {
            _CB.mEntry.mEntryState = ENTRY_STATE_CONFIRM;
            return;
        }
    }
    if (toolentryTaisenGetHomePlace(0) == 0) {
        u16 limit = menuCBBios_ParticipationPokemonMax();
        u16 num = toolentryTaisenGetPokemonNum(0);
        u16 max = limit;
        if (num < limit)
            max = num;
        if (max == toolentryTaisengetEtnryPokemonOrderNum(0)) {
            _CB.mEntry.mEntryState = ENTRY_STATE_CONFIRM;
            return;
        }
    }
    if ((windowGetKeyInfo()->mKeyOn & WINDOW_KEY_TRIGGER_R) != 0) {
        u32 pressed = GSinputButtonsPressed(GS_INPUT_PORT_1);
        if (pressed & PAD_BUTTON_X)
            _CB.mEntry.previewPokemonSlot = 5;
        if (pressed & PAD_BUTTON_RIGHT)
            _CB.mEntry.previewPokemonSlot = 4;
        if (pressed & PAD_BUTTON_DOWN)
            _CB.mEntry.previewPokemonSlot = 3;
        if (pressed & PAD_BUTTON_Y)
            _CB.mEntry.previewPokemonSlot = 2;
        if (pressed & PAD_BUTTON_UP)
            _CB.mEntry.previewPokemonSlot = 1;
        if (pressed & PAD_BUTTON_LEFT)
            _CB.mEntry.previewPokemonSlot = 0;
    }
}

void menuCB_tunaidePokemonSelect0_Disp_Sub(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, s32 pokemonSlot)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_MENU_DATA_197_01:
    case TOOL_ITEM_MENU_DATA_197_60:
        menuCBPokemonEntryDispPokemonFace(window, sprite, 0, pokemonSlot);
        break;

    case TOOL_ITEM_MENU_DATA_197_17:
    case TOOL_ITEM_MENU_DATA_197_51:
        menuCBPokemonWazaTYPE(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 0);
        break;

    case TOOL_ITEM_MENU_DATA_197_16:
    case TOOL_ITEM_MENU_DATA_197_52:
        menuCBPokemonWazaTYPE(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 1);
        break;

    case TOOL_ITEM_MENU_DATA_197_15:
    case TOOL_ITEM_MENU_DATA_197_54:
        menuCBPokemonWazaTYPE(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 2);
        break;

    case TOOL_ITEM_MENU_DATA_197_14:
    case TOOL_ITEM_MENU_DATA_197_41:
        menuCBPokemonWazaTYPE(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 3);
        break;

    case TOOL_ITEM_MENU_DATA_197_19:
    case TOOL_ITEM_MENU_DATA_197_49:
        menuCBPokemonTYPE1(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot);
        break;

    case TOOL_ITEM_MENU_DATA_197_18:
    case TOOL_ITEM_MENU_DATA_197_50:
        menuCBPokemonTYPE2(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot);
        break;

    case TOOL_ITEM_MENU_DATA_197_20:
    case TOOL_ITEM_MENU_DATA_197_40:
        menuCB_SpriteDispCheckONorOFF(sprite, menuCBPokemonGetItemDataId(0, pokemonSlot));
        break;

    case TOOL_ITEM_MENU_DATA_197_21:
    case TOOL_ITEM_MENU_DATA_197_65:
        menuCBPokemonStatusDisp(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 0, MENU_CB_STAT_SPEED);
        break;

    case TOOL_ITEM_MENU_DATA_197_22:
    case TOOL_ITEM_MENU_DATA_197_39:
        menuCBPokemonStatusDisp(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 0, MENU_CB_STAT_SPECIAL_DEFENSE);
        break;

    case TOOL_ITEM_MENU_DATA_197_23:
    case TOOL_ITEM_MENU_DATA_197_56:
        menuCBPokemonStatusDisp(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 0, MENU_CB_STAT_SPECIAL_ATTACK);
        break;

    case TOOL_ITEM_MENU_DATA_197_24:
    case TOOL_ITEM_DUEL_AUX_1_00:
        menuCBPokemonStatusDisp(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 0, MENU_CB_STAT_DEFENSE);
        break;

    case TOOL_ITEM_MENU_DATA_197_25:
    case TOOL_ITEM_MENU_DATA_197_38:
        menuCBPokemonStatusDisp(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 0, MENU_CB_STAT_ATTACK);
        break;

    case TOOL_ITEM_MENU_DATA_197_26:
    case TOOL_ITEM_MENU_DATA_197_62:
        menuCBPokemonWazaNAME(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 3);
        break;

    case TOOL_ITEM_MENU_DATA_197_27:
    case TOOL_ITEM_MENU_DATA_197_67:
        menuCBPokemonWazaNAME(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 2);
        break;

    case TOOL_ITEM_MENU_DATA_197_28:
    case TOOL_ITEM_MENU_DATA_197_53:
        menuCBPokemonWazaNAME(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 1);
        break;

    case TOOL_ITEM_MENU_DATA_197_29:
    case TOOL_ITEM_MENU_DATA_197_64:
        menuCBPokemonWazaNAME(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 0);
        break;

    case TOOL_ITEM_MENU_DATA_197_30:
    case TOOL_ITEM_MENU_DATA_197_66:
        menuCBPokemonTOKUSEI(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot);
        break;

    case TOOL_ITEM_MENU_DATA_197_31:
    case TOOL_ITEM_MENU_DATA_197_37:
        menuCBPokemonItemName(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 1);
        break;

    case TOOL_ITEM_MENU_DATA_197_32:
    case TOOL_ITEM_MENU_DATA_197_59:
        menuCBPokemonHP(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 1);
        break;

    case TOOL_ITEM_MENU_DATA_197_33:
    case TOOL_ITEM_MENU_DATA_197_36:
        menuCBPokemonLevel(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 1);
        break;

    case TOOL_ITEM_MENU_DATA_197_35:
    case TOOL_ITEM_MENU_DATA_197_63:
        menuCBPokemonName(window, MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot, 1);
        break;

    default:
        break;
    }
}

extern "C" void menuCB_tunaidePokemonSelect0_Disp_R(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    s32 pokemonSlot = _CB.mEntry.previewPokemonSlot;
    if (pokemonSlot == -1) {
        winSpriteSetDisp(sprite, false);
    } else if (!menuCBPokemonCheck(MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot)) {
        winSpriteSetDisp(sprite, false);
    } else if (toolentryTaisenGetHomePlace(0) != 0) {
        winSpriteSetDisp(sprite, false);
    } else if (menuCB_GCStatusDispMode(sprite, GC_STATUS_DISPLAY_NON_MULTI)) {
        menuCB_tunaidePokemonSelect0_Disp_Sub(window, sprite, pokemonSlot);
    }
}

extern "C" void menuCB_tunaidePokemonSelect0_Disp_L(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    s32 pokemonSlot = _CB.mEntry.previewPokemonSlot;
    if (pokemonSlot == -1) {
        winSpriteSetDisp(sprite, false);
    } else if (!menuCBPokemonCheck(MENU_CB_POKEMON_BANK_LINK_TRAINER_1, pokemonSlot)) {
        winSpriteSetDisp(sprite, false);
    } else if (toolentryTaisenGetHomePlace(0) != 0) {
        winSpriteSetDisp(sprite, false);
    } else if (menuCB_GCStatusDispMode(sprite, GC_STATUS_DISPLAY_MULTI)) {
        menuCB_tunaidePokemonSelect0_Disp_Sub(window, sprite, pokemonSlot);
    }
}

extern "C" void menuTool_tunaidePokemonSelect0_Button(tagWINDOW_WORK *window)
{
}

extern "C" void menuTool_tunaidePokemonSelect0_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
}

extern "C" void menuCB_tunaideGCEntry04_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    s32 page = _CB.mEntry.page2DSub;
    s32 quantity = CReliveHall::getPointer()->getStage(page)->getDancerQuantity();

    spriteSetOffset(window->mLayerID, 0, 0);
    spriteSetEnv(window->mLayerID);
    spriteSetScissor(window->mLayerID, MENU_CB_POKEMON_CLIP_LEFT, MENU_CB_POKEMON_CLIP_TOP,
                     MENU_CB_POKEMON_CLIP_WIDTH, MENU_CB_POKEMON_CLIP_HEIGHT);
    switch (sprite->mItemID) {
    case TOOL_ITEM_GC_ENTRY_TRAINER_3_04:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | MENU_CB_RELIVE_VISITOR_SLOT);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_00:
        if (quantity == 1)
            menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK));
        else
            winSpriteSetDisp(sprite, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_3_G2_02:
        if (quantity == 2)
            menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK));
        else
            winSpriteSetDisp(sprite, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_3_G2_01:
        if (quantity == 2)
            menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 1);
        else
            winSpriteSetDisp(sprite, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_3_05:
        if (quantity == 3)
            menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK));
        else
            winSpriteSetDisp(sprite, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_3_07:
        if (quantity == 3)
            menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 1);
        else
            winSpriteSetDisp(sprite, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_3_06:
        if (quantity == 3)
            menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 2);
        else
            winSpriteSetDisp(sprite, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_3_10:
        if (quantity == 4)
            menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK));
        else
            winSpriteSetDisp(sprite, 0);
        break;
    case TOOL_ITEM_PARTY_MULTI_G2_00:
        if (quantity == 4)
            menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 1);
        else
            winSpriteSetDisp(sprite, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_3_08:
        if (quantity == 4)
            menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 2);
        else
            winSpriteSetDisp(sprite, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_3_09:
        if (quantity == 4)
            menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 3);
        else
            winSpriteSetDisp(sprite, 0);
        break;
    default:
        break;
    }
}

extern "C" void menuTool_tunaideGCEntry04_Button(tagWINDOW_WORK *window)
{
}

extern "C" void menuTool_tunaideGCEntry04_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    menuCB_MenuDispCheckONorOFF(window, _CB.mEntry.battleMode2D == GC_ENTRY_PAGE_RELIVE_HALL);
    if (_CB.mEntry.pageScrollVelocity != 0 && _CB.mEntry.battleMode2D == GC_ENTRY_PAGE_RELIVE_HALL) {
        window->mScrollX = _CB.mEntry.incomingPageScrollOffset;
    }
}

extern "C" void menuCB_tunaideGCEntry03_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    spriteSetOffset(window->mLayerID, 0, 0);
    spriteSetScissor(window->mLayerID, MENU_CB_POKEMON_CLIP_LEFT, MENU_CB_POKEMON_CLIP_TOP,
                     MENU_CB_POKEMON_CLIP_WIDTH, MENU_CB_POKEMON_CLIP_HEIGHT);
    spriteSetEnv(window->mLayerID);
    switch (sprite->mItemID) {
    case TOOL_ITEM_GC_ENTRY_TRAINER_2_13:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_TRAINER_PARTY, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_2_14:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_TRAINER_PARTY, 1);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_2_15:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_TRAINER_PARTY, 2);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_2_16:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_TRAINER_PARTY, 3);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_2_17:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_TRAINER_PARTY, 4);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_3_00:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_TRAINER_PARTY, 5);
        break;
    default:
        break;
    }
}

extern "C" void menuTool_tunaideGCEntry03_Button(tagWINDOW_WORK *window)
{
}

extern "C" void menuTool_tunaideGCEntry03_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    menuCB_MenuDispCheckONorOFF(window, _CB.mEntry.battleMode2D == GC_ENTRY_PAGE_TRAINER_PARTY);
    if (_CB.mEntry.pageScrollVelocity != 0 && _CB.mEntry.battleMode2D == GC_ENTRY_PAGE_TRAINER_PARTY) {
        window->mScrollX = _CB.mEntry.incomingPageScrollOffset;
    }
}

extern "C" void menuCB_tunaideGCEntry02_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    s32 page = _CB.mEntry.page2D;

    spriteSetOffset(window->mLayerID, 0, 0);
    spriteSetEnv(window->mLayerID);
    spriteSetScissor(window->mLayerID, MENU_CB_POKEMON_CLIP_LEFT, MENU_CB_POKEMON_CLIP_TOP,
                     MENU_CB_POKEMON_CLIP_WIDTH, MENU_CB_POKEMON_CLIP_HEIGHT);
    switch (sprite->mItemID) {
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_01:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_02:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_03:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_04:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_05:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_06:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_07:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_08:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_09:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_10:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_11:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_12:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_13:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_14:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_15:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_16:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_17:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_18:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_19:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_20:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_21:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_22:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_23:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_24:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_25:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_26:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_27:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_28:
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_29:
    case TOOL_ITEM_GC_ENTRY_TRAINER_2_00:
        menuCBSpriteSetData(sprite, menuSpriteBiosGetPtr(tunaide_gc_entry_sprite[page]));
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_01:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK));
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_02:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 1);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_03:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 2);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_04:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 3);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_05:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 4);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_06:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 5);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_07:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 6);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_08:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 7);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_09:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 8);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_10:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 9);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_11:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 10);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_12:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 11);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_13:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 12);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_14:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 13);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_15:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 14);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_16:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 15);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_17:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 16);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_18:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 17);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_19:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 18);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_20:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 19);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_21:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 20);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_22:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 21);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_23:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 22);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_24:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 23);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_25:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 24);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_26:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 25);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_27:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 26);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_28:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 27);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_1_G2_29:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 28);
        break;
    case TOOL_ITEM_GC_ENTRY_TRAINER_3_G2_00:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_PC_BOX, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | 29);
        break;
    default:
        break;
    }
}

extern "C" void menuTool_tunaideGCEntry02_Button(tagWINDOW_WORK *window)
{
}

extern "C" void menuTool_tunaideGCEntry02_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    menuCB_MenuDispCheckONorOFF(window, _CB.mEntry.battleMode2D == GC_ENTRY_PAGE_PC_BOX);
    if (_CB.mEntry.pageScrollVelocity != 0 && _CB.mEntry.battleMode2D == GC_ENTRY_PAGE_PC_BOX) {
        window->mScrollX = _CB.mEntry.incomingPageScrollOffset;
    }
}

void menuCB_tunaideGCEntry01_Disp_Sub(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, u32 bank, u32 index)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_GC_ENTRY_SUB_01:
    case TOOL_ITEM_GC_ENTRY_SUB_02:
    case TOOL_ITEM_GC_ENTRY_SUB_03:
    case TOOL_ITEM_GC_ENTRY_SUB_04:
    case TOOL_ITEM_GC_ENTRY_SUB_05:
    case TOOL_ITEM_GC_ENTRY_SUB_06:
        break;
    case TOOL_ITEM_GC_ENTRY_SUB_07:
    case TOOL_ITEM_GC_ENTRY_SUB_08:
        menuCB2DPokemonItemDisp(sprite, bank, index);
        break;
    case TOOL_ITEM_GC_ENTRY_SUB_09:
    case TOOL_ITEM_GC_ENTRY_SUB_14:
        menuCBPokemonName_nido(window, bank, index, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_SUB_10:
    case TOOL_ITEM_GC_ENTRY_SUB_15:
        menuCBPokemonNameOrg(window, bank, index, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_SUB_12:
    case TOOL_ITEM_GC_ENTRY_SUB_17:
        menuCBPokemonHP(window, bank, index, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_SUB_11:
    case TOOL_ITEM_GC_ENTRY_SUB_16:
        menuCBPokemonLevel(window, bank, index, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_SUB_13:
    case TOOL_ITEM_GC_ENTRY_SUB_18:
        menuCBPokemonItemName(window, bank, index, 0);
        break;
    default:
        break;
    }
}

extern "C" void menuCB_tunaideGCEntry01_Disp_DOWN(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    u32 bank;
    u32 index;
    u32 detailPosition;

    if (_CB.mEntry.mSubmenuRunning == 1 || _CB.mEntry.pageScrollVelocity != 0) {
        detailPosition = GC_ENTRY_DETAILS_HIDDEN;
    } else {
        menuCB2DPokemonSetSource();
        bank = _CB.dstBank;
        index = _CB.dstIndex;
        if (bank == MENU_CB_POKEMON_BANK_PC_BOX)
            detailPosition = GCEntryStatusDispPosition[_CB.mEntry.pokeSelect];
        else
            detailPosition = GC_ENTRY_DETAILS_UPPER;
        if (menuCBPokemonCheck(bank, index) == 0)
            detailPosition = GC_ENTRY_DETAILS_NO_POKEMON;
    }
    if (detailPosition == GC_ENTRY_DETAILS_LOWER) {
        winSpriteSetDisp(sprite, 1);
        menuCB_tunaideGCEntry01_Disp_Sub(window, sprite, bank, index);
    } else {
        winSpriteSetDisp(sprite, 0);
    }
}

extern "C" void menuCB_tunaideGCEntry01_Disp_UP(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    u32 bank;
    u32 index;
    u32 detailPosition;

    if (_CB.mEntry.mSubmenuRunning == 1 || _CB.mEntry.pageScrollVelocity != 0) {
        detailPosition = GC_ENTRY_DETAILS_HIDDEN;
    } else {
        menuCB2DPokemonSetSource();
        bank = _CB.dstBank;
        index = _CB.dstIndex;
        if (bank == MENU_CB_POKEMON_BANK_PC_BOX)
            detailPosition = GCEntryStatusDispPosition[_CB.mEntry.pokeSelect];
        else
            detailPosition = GC_ENTRY_DETAILS_UPPER;
        if (menuCBPokemonCheck(bank, index) == 0)
            detailPosition = GC_ENTRY_DETAILS_NO_POKEMON;
    }
    if (detailPosition == GC_ENTRY_DETAILS_UPPER) {
        winSpriteSetDisp(sprite, 1);
        menuCB_tunaideGCEntry01_Disp_Sub(window, sprite, bank, index);
    } else {
        winSpriteSetDisp(sprite, 0);
    }
}

extern "C" void menuCB_tunaideGCEntry01_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    if (_CB.mEntry.mSubmenuRunning != 1 && _CB.mEntry.pageScrollVelocity == 0) {
        menuCB2DPokemonSetSource();
        menuCBPokemonCheck(_CB.dstBank, _CB.dstIndex);
    }
    switch (sprite->mItemID) {
    case TOOL_ITEM_GC_ENTRY_SUB_19:
    case TOOL_ITEM_GC_ENTRY_SUB_20:
    case TOOL_ITEM_GC_ENTRY_SUB_21:
    case TOOL_ITEM_GC_ENTRY_SUB_22:
    case TOOL_ITEM_GC_ENTRY_SUB_23:
    case TOOL_ITEM_GC_ENTRY_SUB_24:
    case TOOL_ITEM_GC_ENTRY_SUB_25:
    case TOOL_ITEM_GC_ENTRY_SUB_26:
    case TOOL_ITEM_GC_ENTRY_SUB_27:
        if (_CB.mEntry.dispState >= MENU_CB_ENTRY_DISPLAY_ERROR) {
            _CB.mEntry.dispState = MENU_CB_ENTRY_DISPLAY_ERROR_SHOWN;
            winSpriteSetDisp(sprite, 1);
        } else {
            winSpriteSetDisp(sprite, 0);
        }
        break;
    case TOOL_ITEM_GC_ENTRY_BACKDROP_3_00:
        if (_CB.mEntry.dispState >= MENU_CB_ENTRY_DISPLAY_ERROR) {
            msgctrlSetValue(MSGCTRL_VALUE_NUMBER, _CB.mSlotNo);
            msgctrlSetValue(MSGCTRL_VALUE_DIGIT, _CB.mSlotNo);
            sprite->mMsgID = _CB.pokeMsgID;
            winSpriteSetDisp(sprite, 1);
        } else {
            winSpriteSetDisp(sprite, 0);
        }
        break;
    default:
        break;
    }
}

extern "C" void menuTool_tunaideGCEntry01_Button(tagWINDOW_WORK *window)
{
    if (pauseIsPause())
        return;
    if (_CB.mEntry.dispState == MENU_CB_ENTRY_DISPLAY_ERROR_SHOWN &&
        (windowGetKeyInfo()->mKeyTrg & (WINDOW_KEY_ACCEPT | WINDOW_KEY_CANCEL)) != 0) {
        _CB.mEntry.dispState = MENU_CB_ENTRY_DISPLAY_IDLE;
        return;
    }
    if (_CB.mEntry.mSubmenuRunning == 1)
        window->mAccept = 1;
    else if (_CB.mEntry.dispState == MENU_CB_ENTRY_DISPLAY_ADVANCE)
        window->mAccept = 1;
}

extern "C" void menuTool_tunaideGCEntry01_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
}

extern "C" void menuCB_tunaideGCEntry00_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case TOOL_ITEM_GC_ENTRY_HELP_23:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_24:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 1);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_25:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 2);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_26:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 3);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_27:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 4);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_28:
        menuCB2DPokemonDisp(window, sprite, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 5);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_29:
        menuCB2DPokemonItemDisp(sprite, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_30:
        menuCB2DPokemonItemDisp(sprite, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 1);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_31:
        menuCB2DPokemonItemDisp(sprite, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 2);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_32:
        menuCB2DPokemonItemDisp(sprite, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 3);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_33:
        menuCB2DPokemonItemDisp(sprite, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 4);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_34:
        menuCB2DPokemonItemDisp(sprite, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 5);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_35:
        menuCBPokemonName(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 0, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_39:
        menuCBPokemonName(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 1, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_43:
        menuCBPokemonName(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 2, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_47:
        menuCBPokemonName(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 3, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_51:
        menuCBPokemonName(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 4, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_55:
        menuCBPokemonName(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 5, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_36:
        menuCBPokemonLevel(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 0, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_40:
        menuCBPokemonLevel(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 1, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_44:
        menuCBPokemonLevel(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 2, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_48:
        menuCBPokemonLevel(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 3, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_52:
        menuCBPokemonLevel(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 4, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_56:
        menuCBPokemonLevel(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 5, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_37:
        menuCBPokemonHP(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 0, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_41:
        menuCBPokemonHP(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 1, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_45:
        menuCBPokemonHP(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 2, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_49:
        menuCBPokemonHP(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 3, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_53:
        menuCBPokemonHP(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 4, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_57:
        menuCBPokemonHP(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 5, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_38:
        menuCBPokemonItemName(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 0, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_42:
        menuCBPokemonItemName(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 1, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_46:
        menuCBPokemonItemName(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 2, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_50:
        menuCBPokemonItemName(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 3, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_54:
        menuCBPokemonItemName(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 4, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_58:
        menuCBPokemonItemName(window, MENU_CB_POKEMON_BANK_SELECTED_PARTY, 5, 0);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_59:
        menuCBMessageCenterDisp(window, sprite, MSG_CB_CANCEL);
        break;
    case TOOL_ITEM_GC_ENTRY_HELP_60:
        menuCBMessageCenterDisp(window, sprite, MSG_CB_GROUP_BATTLE_ENTER);
        break;
    case TOOL_ITEM_GC_ENTRY_SUB_00:
        switch (_CB.mEntry.battleMode2D) {
        case GC_ENTRY_PAGE_TRAINER_PARTY:
        case GC_ENTRY_PAGE_SELECTED_PARTY:
            menuCBGCEntryTitleDisp(window, sprite, MSG_CB_PARTY_OF_TRAINER,
                                   _CB.mEntry.incomingPageScrollOffset);
            break;
        case GC_ENTRY_PAGE_PC_BOX:
            menuCBPCBOXTitleNameDisp(window, sprite, _CB.mEntry.page2D,
                                     _CB.mEntry.incomingPageScrollOffset);
            break;
        case GC_ENTRY_PAGE_RELIVE_HALL:
            menuCBReliveTitleNameDisp(window, sprite,
                                      MENU_ITEM_TOOL_SANKA00_RELIVE_TITLE_Tbl[_CB.mEntry.page2DSub],
                                      _CB.mEntry.incomingPageScrollOffset);
            break;
        default:
            break;
        }
        if (_CB.mEntry.pageScrollVelocity != 0) {
            switch (_CB.mEntry.previousBattleMode2D) {
            case GC_ENTRY_PAGE_TRAINER_PARTY:
            case GC_ENTRY_PAGE_SELECTED_PARTY:
                menuCBGCEntryTitleDisp(window, sprite, MSG_CB_PARTY_OF_TRAINER,
                                       _CB.mEntry.outgoingPageScrollOffset);
                break;
            case GC_ENTRY_PAGE_PC_BOX:
                menuCBPCBOXTitleNameDisp(window, sprite, _CB.mEntry.previousPage2D,
                                         _CB.mEntry.outgoingPageScrollOffset);
                break;
            case GC_ENTRY_PAGE_RELIVE_HALL:
                menuCBReliveTitleNameDisp(window, sprite,
                                          MENU_ITEM_TOOL_SANKA00_RELIVE_TITLE_Tbl[_CB.mEntry.previousPage2DSub],
                                          _CB.mEntry.outgoingPageScrollOffset);
                break;
            default:
                break;
            }
        }
        break;
    default:
        break;
    }
}

extern "C" void menuTool_tunaideGCEntry00_Button(tagWINDOW_WORK *window)
{
}

extern "C" void menuTool_tunaideGCEntry00_Ctrl(tagWINDOW_WORK *window)
{
    s32 quantity;
    s32 prevPokeSelect = _CB.mEntry.pokeSelect;
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    if (window->mState != WINDOW_STATE_ACTIVE)
        return;
    if (pauseIsPause())
        return;
    if (_CB.mEntry.pageScrollVelocity != 0) {
        if (_CB.mEntry.incomingPageScrollOffset == 0) {
            _CB.mEntry.pageScrollVelocity = 0;
        } else {
            _CB.mEntry.outgoingPageScrollOffset += _CB.mEntry.pageScrollVelocity;
            _CB.mEntry.incomingPageScrollOffset += _CB.mEntry.pageScrollVelocity;
        }
        return;
    }

    if (_CB.mEntry.dispState >= MENU_CB_ENTRY_DISPLAY_ERROR)
        return;
    if (_CB.mEntry.dispState == MENU_CB_ENTRY_DISPLAY_ADVANCE)
        return;
    if (_CB.mEntry.mSubmenuRunning == 1)
        return;
    if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) != 0 ||
        ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) != 0 &&
         _CB.mEntry.pokeSelect == GC_ENTRY_POSITION_CANCEL)) {
        menuCB_SE_Play(SOUND_SE_PC_CANCEL);
        if (_CB.mEntry.selectCount == 0) {
            _CB.mVersus.mSubmenuConfirm = 1;
            _CB.mMenuResult.mGCEntryCancel = 1;
            _CB.mEntry.mSubmenuRunning = 1;
            return;
        }
        menuCBGCDelPokemon();
        return;
    }

    if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) != 0) {
        if (_CB.mEntry.pokeSelect == GC_ENTRY_POSITION_CONFIRM) {
            menuCB_SE_Play(SOUND_SE_PC_CONFIRM);
            menuCB_GCEntry_OkPushErrorCheck();
            if (_CB.mEntry.dispState < MENU_CB_ENTRY_DISPLAY_ERROR) {
                _CB.mVersus.mSubmenuConfirm = 1;
                _CB.mEntry.mSubmenuRunning = 1;
            }
            return;
        }
        menuCB2DPokemonSetSource();
        if (menuCBPokemonCheck(_CB.dstBank, _CB.dstIndex) == 0)
            return;
        if (_CB.mEntry.pokeSelect > GC_ENTRY_POSITION_PARTY_LAST)
            return;
        _CB.mEntry.dispState = MENU_CB_ENTRY_DISPLAY_ADVANCE;
        return;
    }

    if ((windowGetKeyInfo()->mKeyRepeat & WINDOW_KEY_TRIGGER_R) != 0) {
        menuCB2DPokemonClearSHIFT(0);
        menuCB_SE_Play(SOUND_SE_PC_ITEM_PAGE);
        switch (_CB.mEntry.battleMode2D) {
        case GC_ENTRY_PAGE_TRAINER_PARTY:
            _CB.mEntry.battleMode2D = GC_ENTRY_PAGE_PC_BOX;
            _CB.mEntry.page2D = 0;
            _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_GRID_FIRST;
            break;
        case GC_ENTRY_PAGE_PC_BOX:
            _CB.mEntry.page2D++;
            if (_CB.mEntry.page2D == GC_ENTRY_PC_BOX_PAGE_COUNT) {
                if (_CB.pageWrap == 1) {
                    _CB.mEntry.battleMode2D = GC_ENTRY_PAGE_RELIVE_HALL;
                    _CB.mEntry.page2DSub = 0;
                } else {
                    _CB.mEntry.battleMode2D = GC_ENTRY_PAGE_TRAINER_PARTY;
                }
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_GRID_FIRST;
                _CB.mEntry.page2D--;
            }
            break;
        case GC_ENTRY_PAGE_RELIVE_HALL:
            _CB.mEntry.page2DSub++;
            if (_CB.mEntry.page2DSub == GC_ENTRY_RELIVE_STAGE_COUNT) {
                _CB.mEntry.battleMode2D = GC_ENTRY_PAGE_TRAINER_PARTY;
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_GRID_FIRST;
                _CB.mEntry.page2DSub--;
            }
            break;
        }
        if (_CB.mEntry.battleMode2D == GC_ENTRY_PAGE_RELIVE_HALL)
            menuCBReliveHallCursolInit();
        if (prevPokeSelect >= GC_ENTRY_POSITION_PARTY_FIRST && prevPokeSelect != _CB.mEntry.pokeSelect)
            _CB.mEntry.pokeSelect = prevPokeSelect;
        return;
    }

    if ((windowGetKeyInfo()->mKeyRepeat & WINDOW_KEY_TRIGGER_L) != 0) {
        menuCB2DPokemonClearSHIFT(1);
        menuCB_SE_Play(SOUND_SE_PC_ITEM_PAGE);
        switch (_CB.mEntry.battleMode2D) {
        case GC_ENTRY_PAGE_TRAINER_PARTY:
            if (_CB.pageWrap == 1) {
                _CB.mEntry.battleMode2D = GC_ENTRY_PAGE_RELIVE_HALL;
                _CB.mEntry.page2DSub = GC_ENTRY_RELIVE_STAGE_LAST;
            } else {
                _CB.mEntry.battleMode2D = GC_ENTRY_PAGE_PC_BOX;
                _CB.mEntry.page2D = GC_ENTRY_PC_BOX_PAGE_LAST;
            }
            _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_GRID_FIRST;
            break;
        case GC_ENTRY_PAGE_PC_BOX:
            if (_CB.mEntry.page2D == 0) {
                _CB.mEntry.battleMode2D = GC_ENTRY_PAGE_TRAINER_PARTY;
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_GRID_FIRST;
            } else {
                _CB.mEntry.page2D--;
            }
            break;
        case GC_ENTRY_PAGE_RELIVE_HALL:
            if (_CB.mEntry.page2DSub == 0) {
                _CB.mEntry.battleMode2D = GC_ENTRY_PAGE_PC_BOX;
                _CB.mEntry.page2D = GC_ENTRY_PC_BOX_PAGE_LAST;
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_GRID_FIRST;
            } else {
                _CB.mEntry.page2DSub--;
            }
            break;
        }
        if (_CB.mEntry.battleMode2D == GC_ENTRY_PAGE_RELIVE_HALL)
            menuCBReliveHallCursolInit();
        if (prevPokeSelect >= GC_ENTRY_POSITION_PARTY_FIRST && prevPokeSelect != _CB.mEntry.pokeSelect)
            _CB.mEntry.pokeSelect = prevPokeSelect;
        return;
    }

    if (_CB.mEntry.battleMode2D == GC_ENTRY_PAGE_RELIVE_HALL) {
        s32 page = _CB.mEntry.page2DSub;
        quantity = CReliveHall::getPointer()->getStage(page)->getDancerQuantity();
    }

    if ((windowGetKeyRepeat() & WINDOW_KEY_UP) != 0) {
        switch (_CB.mEntry.battleMode2D) {
        case GC_ENTRY_PAGE_TRAINER_PARTY:
            switch (_CB.mEntry.pokeSelect) {
            case GC_ENTRY_POSITION_GRID_FIRST:
            case GC_ENTRY_TRAINER_SLOT_2:
            case GC_ENTRY_POSITION_PARTY_FIRST:
                break;
            case GC_ENTRY_POSITION_CONFIRM:
                _CB.mEntry.pokeSelect = GC_ENTRY_TRAINER_SLOT_5;
                break;
            case GC_ENTRY_POSITION_CANCEL:
                _CB.mEntry.pokeSelect = GC_ENTRY_TRAINER_SLOT_1;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST + 1:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST + 2:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST + 1;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST + 3:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST + 2;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST + 4:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST + 3;
                break;
            case GC_ENTRY_POSITION_PARTY_LAST:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST + 4;
                break;
            default:
                _CB.mEntry.pokeSelect--;
                break;
            }
            break;
        case GC_ENTRY_PAGE_PC_BOX:
            switch (_CB.mEntry.pokeSelect) {
            case GC_ENTRY_POSITION_PARTY_FIRST:
            case GC_ENTRY_POSITION_GRID_FIRST:
            case GC_ENTRY_GRID_ROW_0_COL_1:
            case GC_ENTRY_GRID_ROW_0_COL_2:
            case GC_ENTRY_GRID_ROW_0_COL_3:
            case GC_ENTRY_GRID_ROW_0_COL_4:
            case GC_ENTRY_GRID_ROW_0_COL_5:
                break;
            case GC_ENTRY_POSITION_CONFIRM:
                _CB.mEntry.pokeSelect = GC_ENTRY_GRID_ROW_4_COL_5;
                break;
            case GC_ENTRY_POSITION_CANCEL:
                _CB.mEntry.pokeSelect = GC_ENTRY_GRID_ROW_4_COL_0;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST + 1:
            case GC_ENTRY_POSITION_PARTY_FIRST + 2:
            case GC_ENTRY_POSITION_PARTY_FIRST + 3:
            case GC_ENTRY_POSITION_PARTY_FIRST + 4:
            case GC_ENTRY_POSITION_PARTY_LAST:
                _CB.mEntry.pokeSelect--;
                break;
            default:
                _CB.mEntry.pokeSelect -= GC_ENTRY_GRID_COLUMNS;
                break;
            }
            break;
        case GC_ENTRY_PAGE_RELIVE_HALL: {
            s32 page = _CB.mEntry.page2DSub;
            switch (_CB.mEntry.pokeSelect) {
            case 6:
                break;
            case GC_ENTRY_POSITION_CONFIRM:
                switch (quantity) {
                case 0:
                case 1:
                    if (menuCBPokemonCheck(MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | MENU_CB_RELIVE_VISITOR_SLOT) != 0)
                        _CB.mEntry.pokeSelect = MENU_CB_RELIVE_VISITOR_SLOT;
                    else if (quantity == 1)
                        _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_GRID_FIRST;
                    break;
                case 2:
                case 3:
                    _CB.mEntry.pokeSelect = 1;
                    break;
                case 4:
                    _CB.mEntry.pokeSelect = 2;
                    break;
                }
                break;
            case GC_ENTRY_POSITION_CANCEL:
                switch (quantity) {
                case 0:
                case 1:
                    if (menuCBPokemonCheck(MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | MENU_CB_RELIVE_VISITOR_SLOT) != 0)
                        _CB.mEntry.pokeSelect = MENU_CB_RELIVE_VISITOR_SLOT;
                    else if (quantity == 1)
                        _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_GRID_FIRST;
                    break;
                case 2:
                    _CB.mEntry.pokeSelect = 1;
                    break;
                case 3:
                    _CB.mEntry.pokeSelect = 2;
                    break;
                case 4:
                    _CB.mEntry.pokeSelect = 3;
                    break;
                }
                break;
            case 1:
                switch (quantity) {
                case 2:
                case 3:
                    if (menuCBPokemonCheck(MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | MENU_CB_RELIVE_VISITOR_SLOT) != 0)
                        _CB.mEntry.pokeSelect = MENU_CB_RELIVE_VISITOR_SLOT;
                    else
                        _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_GRID_FIRST;
                    break;
                }
                break;
            case 2:
                if (menuCBPokemonCheck(MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | MENU_CB_RELIVE_VISITOR_SLOT) != 0)
                    _CB.mEntry.pokeSelect = MENU_CB_RELIVE_VISITOR_SLOT;
                else if (quantity == 3)
                    _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_GRID_FIRST;
                else
                    _CB.mEntry.pokeSelect = 1;
                break;
            case 3:
                if (menuCBPokemonCheck(MENU_CB_POKEMON_BANK_RELIVE_HALL, ((page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | MENU_CB_RELIVE_VISITOR_SLOT) != 0)
                    _CB.mEntry.pokeSelect = MENU_CB_RELIVE_VISITOR_SLOT;
                else
                    _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_GRID_FIRST;
                break;
            case MENU_CB_RELIVE_VISITOR_SLOT:
                switch (quantity) {
                case 0:
                    break;
                case 1:
                case 2:
                case 3:
                case 4:
                    _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_GRID_FIRST;
                    break;
                }
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST + 1:
            case GC_ENTRY_POSITION_PARTY_FIRST + 2:
            case GC_ENTRY_POSITION_PARTY_FIRST + 3:
            case GC_ENTRY_POSITION_PARTY_FIRST + 4:
            case GC_ENTRY_POSITION_PARTY_LAST:
                _CB.mEntry.pokeSelect--;
                break;
            default:
                break;
            }
            break;
        }
        }
        if (prevPokeSelect != _CB.mEntry.pokeSelect)
            menuCB_SE_Play(SOUND_SE_UI_TICK);
    }
    else if ((windowGetKeyRepeat() & WINDOW_KEY_DOWN) != 0) {
        switch (_CB.mEntry.battleMode2D) {
        case GC_ENTRY_PAGE_TRAINER_PARTY:
            switch (_CB.mEntry.pokeSelect) {
            case GC_ENTRY_TRAINER_SLOT_1:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CANCEL;
                break;
            case GC_ENTRY_TRAINER_SLOT_5:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CONFIRM;
                break;
            case GC_ENTRY_POSITION_GRID_FIRST:
            case GC_ENTRY_TRAINER_SLOT_2:
            case GC_ENTRY_TRAINER_SLOT_3:
            case GC_ENTRY_TRAINER_SLOT_4:
            case GC_ENTRY_POSITION_PARTY_FIRST:
            case GC_ENTRY_POSITION_PARTY_FIRST + 1:
            case GC_ENTRY_POSITION_PARTY_FIRST + 2:
            case GC_ENTRY_POSITION_PARTY_FIRST + 3:
            case GC_ENTRY_POSITION_PARTY_FIRST + 4:
                _CB.mEntry.pokeSelect++;
                break;
            case GC_ENTRY_POSITION_PARTY_LAST:
            case GC_ENTRY_POSITION_CANCEL:
            case GC_ENTRY_POSITION_CONFIRM:
                break;
            default:
                break;
            }
            break;
        case GC_ENTRY_PAGE_PC_BOX:
            switch (_CB.mEntry.pokeSelect) {
            case GC_ENTRY_POSITION_PARTY_FIRST:
            case GC_ENTRY_POSITION_PARTY_FIRST + 1:
            case GC_ENTRY_POSITION_PARTY_FIRST + 2:
            case GC_ENTRY_POSITION_PARTY_FIRST + 3:
            case GC_ENTRY_POSITION_PARTY_FIRST + 4:
                _CB.mEntry.pokeSelect++;
                break;
            case GC_ENTRY_GRID_ROW_4_COL_0:
            case GC_ENTRY_GRID_ROW_4_COL_1:
            case GC_ENTRY_GRID_ROW_4_COL_2:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CANCEL;
                break;
            case GC_ENTRY_GRID_ROW_4_COL_3:
            case GC_ENTRY_GRID_ROW_4_COL_4:
            case GC_ENTRY_GRID_ROW_4_COL_5:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CONFIRM;
                break;
            case GC_ENTRY_POSITION_PARTY_LAST:
            case GC_ENTRY_POSITION_CANCEL:
            case GC_ENTRY_POSITION_CONFIRM:
                break;
            default:
                _CB.mEntry.pokeSelect += GC_ENTRY_GRID_COLUMNS;
                break;
            }
            break;
        case GC_ENTRY_PAGE_RELIVE_HALL: {
            s32 downPage = _CB.mEntry.page2DSub;
            switch (_CB.mEntry.pokeSelect) {
            case GC_ENTRY_POSITION_GRID_FIRST:
                if (menuCBPokemonCheck(MENU_CB_POKEMON_BANK_RELIVE_HALL, ((downPage << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | MENU_CB_RELIVE_VISITOR_SLOT) != 0)
                    _CB.mEntry.pokeSelect = MENU_CB_RELIVE_VISITOR_SLOT;
                else
                    switch (quantity) {
                    case 1:
                        _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CONFIRM;
                        break;
                    case 2:
                        _CB.mEntry.pokeSelect = 1;
                        break;
                    case 3:
                        _CB.mEntry.pokeSelect = 2;
                        break;
                    case 4:
                        _CB.mEntry.pokeSelect = 3;
                        break;
                    default:
                        break;
                    }
                break;
            case 1:
                switch (quantity) {
                case 2:
                case 3:
                    _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CONFIRM;
                    break;
                case 4:
                    if (menuCBPokemonCheck(MENU_CB_POKEMON_BANK_RELIVE_HALL, ((downPage << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | MENU_CB_RELIVE_VISITOR_SLOT) != 0)
                        _CB.mEntry.pokeSelect = MENU_CB_RELIVE_VISITOR_SLOT;
                    else
                        _CB.mEntry.pokeSelect = 2;
                    break;
                }
                break;
            case 2:
                switch (quantity) {
                case 3:
                    _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CANCEL;
                    break;
                case 4:
                    _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CONFIRM;
                    break;
                }
                break;
            case 3:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CANCEL;
                break;
            case MENU_CB_RELIVE_VISITOR_SLOT:
                switch (quantity) {
                case 0:
                case 1:
                    _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CONFIRM;
                    break;
                case 2:
                    _CB.mEntry.pokeSelect = 1;
                    break;
                case 3:
                    _CB.mEntry.pokeSelect = 2;
                    break;
                case 4:
                    _CB.mEntry.pokeSelect = 3;
                    break;
                default:
                    break;
                }
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST:
            case GC_ENTRY_POSITION_PARTY_FIRST + 1:
            case GC_ENTRY_POSITION_PARTY_FIRST + 2:
            case GC_ENTRY_POSITION_PARTY_FIRST + 3:
            case GC_ENTRY_POSITION_PARTY_FIRST + 4:
                _CB.mEntry.pokeSelect++;
                break;
            case GC_ENTRY_POSITION_PARTY_LAST:
            case GC_ENTRY_POSITION_CANCEL:
            case GC_ENTRY_POSITION_CONFIRM:
                break;
            default:
                break;
            }
            break;
        }
        }
        if (prevPokeSelect != _CB.mEntry.pokeSelect)
            menuCB_SE_Play(SOUND_SE_UI_TICK);
    }

    if ((windowGetKeyRepeat() & WINDOW_KEY_LEFT) != 0) {
        switch (_CB.mEntry.battleMode2D) {
        case GC_ENTRY_PAGE_TRAINER_PARTY:
            switch (_CB.mEntry.pokeSelect) {
            case GC_ENTRY_POSITION_CONFIRM:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CANCEL;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST:
                _CB.mEntry.pokeSelect = GC_ENTRY_TRAINER_SLOT_2;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST + 1:
                _CB.mEntry.pokeSelect = GC_ENTRY_TRAINER_SLOT_3;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST + 2:
                _CB.mEntry.pokeSelect = GC_ENTRY_TRAINER_SLOT_4;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST + 3:
                _CB.mEntry.pokeSelect = GC_ENTRY_TRAINER_SLOT_5;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST + 4:
            case GC_ENTRY_POSITION_PARTY_LAST:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CONFIRM;
                break;
            case GC_ENTRY_TRAINER_SLOT_2:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_GRID_FIRST;
                break;
            case GC_ENTRY_TRAINER_SLOT_3:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_GRID_FIRST;
                break;
            case GC_ENTRY_TRAINER_SLOT_4:
                _CB.mEntry.pokeSelect = GC_ENTRY_TRAINER_SLOT_1;
                break;
            case GC_ENTRY_TRAINER_SLOT_5:
                _CB.mEntry.pokeSelect = GC_ENTRY_TRAINER_SLOT_1;
                break;
            default:
                break;
            }
            break;
        case GC_ENTRY_PAGE_PC_BOX:
            switch (_CB.mEntry.pokeSelect) {
            case GC_ENTRY_POSITION_CONFIRM:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CANCEL;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST:
                _CB.mEntry.pokeSelect = GC_ENTRY_GRID_ROW_0_COL_5;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST + 1:
                _CB.mEntry.pokeSelect = GC_ENTRY_GRID_ROW_1_COL_5;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST + 2:
                _CB.mEntry.pokeSelect = GC_ENTRY_GRID_ROW_2_COL_5;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST + 3:
                _CB.mEntry.pokeSelect = GC_ENTRY_GRID_ROW_3_COL_5;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST + 4:
                _CB.mEntry.pokeSelect = GC_ENTRY_GRID_ROW_4_COL_5;
                break;
            case GC_ENTRY_POSITION_PARTY_LAST:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CONFIRM;
                break;
            case GC_ENTRY_POSITION_GRID_FIRST:
            case GC_ENTRY_GRID_ROW_1_COL_0:
            case GC_ENTRY_GRID_ROW_2_COL_0:
            case GC_ENTRY_GRID_ROW_3_COL_0:
            case GC_ENTRY_GRID_ROW_4_COL_0:
            case GC_ENTRY_POSITION_CANCEL:
                break;
            default:
                _CB.mEntry.pokeSelect--;
                break;
            }
            break;
        case GC_ENTRY_PAGE_RELIVE_HALL: {
            s32 leftPage = _CB.mEntry.page2DSub;
            switch (_CB.mEntry.pokeSelect) {
            case GC_ENTRY_POSITION_GRID_FIRST:
                break;
            case 1:
                switch (quantity) {
                case 3:
                    _CB.mEntry.pokeSelect = 2;
                    break;
                case 4:
                    _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_GRID_FIRST;
                    break;
                }
                break;
            case 2:
                switch (quantity) {
                case 4:
                    _CB.mEntry.pokeSelect = 3;
                    break;
                }
                break;
            case 3:
                break;
            case MENU_CB_RELIVE_VISITOR_SLOT:
                switch (quantity) {
                case 3:
                    _CB.mEntry.pokeSelect = 2;
                    break;
                case 4:
                    _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_GRID_FIRST;
                    break;
                }
                break;
            case GC_ENTRY_POSITION_CONFIRM:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CANCEL;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST:
            case GC_ENTRY_POSITION_PARTY_FIRST + 1:
            case GC_ENTRY_POSITION_PARTY_FIRST + 2:
            case GC_ENTRY_POSITION_PARTY_FIRST + 3:
            case GC_ENTRY_POSITION_PARTY_FIRST + 4:
            case GC_ENTRY_POSITION_PARTY_LAST:
                if (menuCBPokemonCheck(MENU_CB_POKEMON_BANK_RELIVE_HALL, ((leftPage << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK) | MENU_CB_RELIVE_VISITOR_SLOT) != 0)
                    _CB.mEntry.pokeSelect = MENU_CB_RELIVE_VISITOR_SLOT;
                else
                    _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CONFIRM;
                break;
            case GC_ENTRY_POSITION_CANCEL:
                break;
            default:
                break;
            }
            break;
        }
        }
        if (prevPokeSelect != _CB.mEntry.pokeSelect)
            menuCB_SE_Play(SOUND_SE_UI_TICK);
    }
    else if ((windowGetKeyRepeat() & WINDOW_KEY_RIGHT) != 0) {
        switch (_CB.mEntry.battleMode2D) {
        case GC_ENTRY_PAGE_TRAINER_PARTY:
            switch (_CB.mEntry.pokeSelect) {
            case GC_ENTRY_POSITION_GRID_FIRST:
                _CB.mEntry.pokeSelect = GC_ENTRY_TRAINER_SLOT_2;
                break;
            case GC_ENTRY_TRAINER_SLOT_1:
                _CB.mEntry.pokeSelect = GC_ENTRY_TRAINER_SLOT_4;
                break;
            case GC_ENTRY_TRAINER_SLOT_2:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST;
                break;
            case GC_ENTRY_TRAINER_SLOT_3:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST + 1;
                break;
            case GC_ENTRY_TRAINER_SLOT_4:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST + 2;
                break;
            case GC_ENTRY_TRAINER_SLOT_5:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST + 3;
                break;
            case 6:
                break;
            case GC_ENTRY_POSITION_CONFIRM:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST + 4;
                break;
            case GC_ENTRY_POSITION_CANCEL:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CONFIRM;
                break;
            default:
                break;
            }
            break;
        case GC_ENTRY_PAGE_PC_BOX:
            switch (_CB.mEntry.pokeSelect) {
            case GC_ENTRY_GRID_ROW_0_COL_5:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST;
                break;
            case GC_ENTRY_GRID_ROW_1_COL_5:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST + 1;
                break;
            case GC_ENTRY_GRID_ROW_2_COL_5:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST + 2;
                break;
            case GC_ENTRY_GRID_ROW_3_COL_5:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST + 3;
                break;
            case GC_ENTRY_GRID_ROW_4_COL_5:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST + 4;
                break;
            case GC_ENTRY_POSITION_CONFIRM:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_LAST;
                break;
            case GC_ENTRY_POSITION_CANCEL:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CONFIRM;
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST:
            case GC_ENTRY_POSITION_PARTY_FIRST + 1:
            case GC_ENTRY_POSITION_PARTY_FIRST + 2:
            case GC_ENTRY_POSITION_PARTY_FIRST + 3:
            case GC_ENTRY_POSITION_PARTY_FIRST + 4:
            case GC_ENTRY_POSITION_PARTY_LAST:
                break;
            default:
                _CB.mEntry.pokeSelect++;
                break;
            }
            break;
        case GC_ENTRY_PAGE_RELIVE_HALL:
            switch (_CB.mEntry.pokeSelect) {
            case GC_ENTRY_POSITION_GRID_FIRST:
                switch (quantity) {
                case 1:
                case 2:
                case 3:
                    _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST;
                    break;
                case 4:
                    _CB.mEntry.pokeSelect = 1;
                    break;
                }
                break;
            case 1:
                switch (quantity) {
                case 2:
                case 3:
                case 4:
                    _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST;
                    break;
                }
                break;
            case 2:
                switch (quantity) {
                case 3:
                    _CB.mEntry.pokeSelect = 1;
                    break;
                case 4:
                    _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST;
                    break;
                }
                break;
            case 3:
                _CB.mEntry.pokeSelect = 2;
                break;
            case 4:
                switch (quantity) {
                case 0:
                case 1:
                case 2:
                    _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST;
                    break;
                case 3:
                case 4:
                    _CB.mEntry.pokeSelect = 1;
                    break;
                }
                break;
            case GC_ENTRY_POSITION_PARTY_FIRST:
            case GC_ENTRY_POSITION_PARTY_FIRST + 1:
            case GC_ENTRY_POSITION_PARTY_FIRST + 2:
            case GC_ENTRY_POSITION_PARTY_FIRST + 3:
            case GC_ENTRY_POSITION_PARTY_FIRST + 4:
            case GC_ENTRY_POSITION_PARTY_LAST:
                break;
            case GC_ENTRY_POSITION_CONFIRM:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_LAST;
                break;
            case GC_ENTRY_POSITION_CANCEL:
                _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CONFIRM;
                break;
            default:
                break;
            }
            break;
        }
        if (prevPokeSelect != _CB.mEntry.pokeSelect)
            menuCB_SE_Play(SOUND_SE_UI_TICK);
    }

    if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_START) != 0 &&
        _CB.mEntry.pokeSelect != GC_ENTRY_POSITION_CONFIRM) {
        _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CONFIRM;
        menuCB_SE_Play(SOUND_SE_UI_TICK);
    }
}

enum GCEntryCursorLayout {
    GC_ENTRY_CURSOR_TRAINER_PARTY,
    GC_ENTRY_CURSOR_PC_BOX,
    GC_ENTRY_CURSOR_RELIVE_EMPTY,
    GC_ENTRY_CURSOR_RELIVE_ONE_DANCER,
    GC_ENTRY_CURSOR_RELIVE_TWO_DANCERS,
    GC_ENTRY_CURSOR_RELIVE_THREE_DANCERS,
    GC_ENTRY_CURSOR_RELIVE_FOUR_DANCERS
};

extern "C" void menuCB_tunaideGCEntry_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    s32 cursorLayout;
    s32 pokeSelect = _CB.mEntry.pokeSelect;

    if (_CB.mEntry.mSubmenuRunning == 1 || _CB.mEntry.pageScrollVelocity != 0) {
        winSpriteSetDisp(sprite, 0);
        return;
    }
    switch (_CB.mEntry.battleMode2D) {
    case GC_ENTRY_PAGE_TRAINER_PARTY:
        cursorLayout = GC_ENTRY_CURSOR_TRAINER_PARTY;
        break;
    case GC_ENTRY_PAGE_PC_BOX:
        cursorLayout = GC_ENTRY_CURSOR_PC_BOX;
        break;
    case GC_ENTRY_PAGE_RELIVE_HALL: {
        s32 page = _CB.mEntry.page2DSub;
        cursorLayout = CReliveHall::getPointer()->getStage(page)->getDancerQuantity() + GC_ENTRY_CURSOR_RELIVE_EMPTY;
        break;
    }
    }
    switch (sprite->mItemID) {
    case TOOL_ITEM_GC_ENTRY_PANEL_01:
        menuCB_SpriteDispCheckONorOFF(sprite, pokeSelect == GC_ENTRY_POSITION_CANCEL);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, true);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_02:
        menuCB_SpriteDispCheckONorOFF(sprite, pokeSelect == GC_ENTRY_POSITION_CONFIRM);
        menuCB_Cursol_Disp_AlphaSet(window, sprite, true);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_03:
        menuCB_GCEntryCursolDisp(window, sprite, pokeSelect == GC_ENTRY_POSITION_PARTY_FIRST);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_04:
        menuCB_GCEntryCursolDisp(window, sprite, pokeSelect == GC_ENTRY_POSITION_PARTY_FIRST + 1);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_05:
        menuCB_GCEntryCursolDisp(window, sprite, pokeSelect == GC_ENTRY_POSITION_PARTY_FIRST + 2);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_06:
        menuCB_GCEntryCursolDisp(window, sprite, pokeSelect == GC_ENTRY_POSITION_PARTY_FIRST + 3);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_07:
        menuCB_GCEntryCursolDisp(window, sprite, pokeSelect == GC_ENTRY_POSITION_PARTY_FIRST + 4);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_08:
        menuCB_GCEntryCursolDisp(window, sprite, pokeSelect == GC_ENTRY_POSITION_PARTY_LAST);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_09:
        menuCB_GCEntryCursolDisp(window, sprite,
                               cursorLayout >= GC_ENTRY_CURSOR_RELIVE_EMPTY && cursorLayout <= GC_ENTRY_CURSOR_RELIVE_FOUR_DANCERS && pokeSelect == MENU_CB_RELIVE_VISITOR_SLOT);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_10:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_RELIVE_ONE_DANCER && pokeSelect == 0);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_11:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_RELIVE_TWO_DANCERS && pokeSelect == 0);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_12:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_RELIVE_TWO_DANCERS && pokeSelect == 1);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_13:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_RELIVE_THREE_DANCERS && pokeSelect == 0);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_15:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_RELIVE_THREE_DANCERS && pokeSelect == 1);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_14:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_RELIVE_THREE_DANCERS && pokeSelect == 2);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_18:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_RELIVE_FOUR_DANCERS && pokeSelect == 0);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_19:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_RELIVE_FOUR_DANCERS && pokeSelect == 1);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_16:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_RELIVE_FOUR_DANCERS && pokeSelect == 2);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_17:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_RELIVE_FOUR_DANCERS && pokeSelect == 3);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_20:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_TRAINER_PARTY && pokeSelect == GC_ENTRY_TRAINER_SLOT_0);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_21:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_TRAINER_PARTY && pokeSelect == GC_ENTRY_TRAINER_SLOT_1);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_22:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_TRAINER_PARTY && pokeSelect == GC_ENTRY_TRAINER_SLOT_2);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_23:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_TRAINER_PARTY && pokeSelect == GC_ENTRY_TRAINER_SLOT_3);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_24:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_TRAINER_PARTY && pokeSelect == GC_ENTRY_TRAINER_SLOT_4);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_25:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_TRAINER_PARTY && pokeSelect == GC_ENTRY_TRAINER_SLOT_5);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_26:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_0_COL_0);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_27:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_0_COL_1);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_28:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_0_COL_2);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_29:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_0_COL_3);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_30:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_0_COL_4);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_31:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_0_COL_5);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_32:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_1_COL_0);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_33:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_1_COL_1);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_34:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_1_COL_2);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_35:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_1_COL_3);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_36:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_1_COL_4);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_37:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_1_COL_5);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_38:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_2_COL_0);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_39:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_2_COL_1);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_40:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_2_COL_2);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_41:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_2_COL_3);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_42:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_2_COL_4);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_43:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_2_COL_5);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_44:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_3_COL_0);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_45:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_3_COL_1);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_46:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_3_COL_2);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_47:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_3_COL_3);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_48:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_3_COL_4);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_49:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_3_COL_5);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_50:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_4_COL_0);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_51:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_4_COL_1);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_52:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_4_COL_2);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_53:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_4_COL_3);
        break;
    case TOOL_ITEM_GC_ENTRY_PANEL_54:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_4_COL_4);
        break;
    case TOOL_ITEM_MENU_DATA_197_00:
        menuCB_GCEntryCursolDisp(window, sprite, cursorLayout == GC_ENTRY_CURSOR_PC_BOX && pokeSelect == GC_ENTRY_GRID_ROW_4_COL_5);
        break;
    default:
        break;
    }
}

extern "C" void menuTool_tunaideGCEntry_Button(tagWINDOW_WORK *window)
{
}

extern "C" void menuTool_tunaideGCEntry_Ctrl(tagWINDOW_WORK *window)
{
    menuCB_DispEffect(window);
    menuSetStatus(window->mMenuID, MENU_STATUS_NO_CANCEL_ON_DISCONNECT);
    CAnt::systemUpdate(true);
    menuCB_AlphaGet(window);
}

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
            menuItemBiosSetSelectFlag(MENU_ID_TOOL_ERROR01, error01MenuItemIds[i], true);
        }
        for (; i < ERROR01_ITEM_COUNT; ++i) {
            menuItemBiosSetSelectFlag(MENU_ID_TOOL_ERROR01, error01MenuItemIds[i], false);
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
        if (windowSearchID(MENU_ID_TOOL_ERROR01) != NULL) {
            sprite->mMsgID = 0;
        } else {
            menuCBMessageCenterDisp(window, sprite, MSG_CB_ENTRY_VIOLATION_CANCEL);
        }
        break;
    case ERROR00_ITEM_OK_BUTTON:
        menuCB_SpriteDispCheckONorOFF(sprite, windowSearchID(MENU_ID_TOOL_ERROR01) == NULL);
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
    TunaideControllerPorts ports = tunaideControllerPorts();
    u16 trg[4];
    s32 i;

    if (_CB.battleMode == TUNAIDE02_BATTLE_MODE_MULTI) {
        for (i = 0; i < 4; i++) {
            trg[i] = ports.keysPressed(i);
        }
        if (_CB.mEntry.mTunaide02TempBuff == TUNAIDE02_SLOT_ALL) {
            tunaide02_last_kakunin_flag = 1;
            if (trg[0] & WINDOW_KEY_CANCEL) {
                window->mAccept = 1;
                window->mCancel = 1;
                _CB.mMenuResult.mTunaide02Cancel = 1;
                menuCB_SE_Play(MENU_SE_CANCEL);
            } else if (trg[0] & WINDOW_KEY_START) {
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
        trg[1] = ports.keysPressed(1);
        trg[2] = ports.keysPressed(2);
        if (_CB.mEntry.mTunaide02TempBuff == (TUNAIDE02_SLOT1_BIT | TUNAIDE02_SLOT2_BIT)) {
            tunaide02_last_kakunin_flag = 2;
            if (trg[1] & WINDOW_KEY_CANCEL) {
                window->mAccept = 1;
                window->mCancel = 1;
                _CB.mMenuResult.mTunaide02Cancel = 1;
                menuCB_SE_Play(MENU_SE_CANCEL);
            } else if (trg[1] & WINDOW_KEY_START) {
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
        trg[0] = ports.keysPressed(0);
        trg[1] = ports.keysPressed(1);
        if (_CB.mEntry.mTunaide02TempBuff == (TUNAIDE02_SLOT0_BIT | TUNAIDE02_SLOT1_BIT)) {
            tunaide02_last_kakunin_flag = 1;
            if (trg[0] & WINDOW_KEY_CANCEL) {
                window->mAccept = 1;
                window->mCancel = 1;
                _CB.mMenuResult.mTunaide02Cancel = 1;
                menuCB_SE_Play(MENU_SE_CANCEL);
            } else if (trg[0] & WINDOW_KEY_START) {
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

static const TunaideRule TUNAIDE_BATTLE_TYPE_RULE_NO_LAST = TUNAIDE_RULE_EDIT_3;

static const int TUNAIDE_CURSOR_ALPHA_FULL = 255;
static const int TUNAIDE_CURSOR_ALPHA_DIM = 15;
static const int TUNAIDE_CURSOR_ALPHA_STEP = 40;

void _menuCB_tunaide01_disp_sub3(tagSPRITE_WORK *sprite, s8 row);
void _menuCB_tunaide01_disp_sub2(tagSPRITE_WORK *sprite, s8 row);
void _menuCB_tunaide01_disp_sub1(tagSPRITE_WORK *sprite, s8 row);
void _menuCB_tunaide01_disp_sub(tagSPRITE_WORK *sprite, s8 row, u8 brightness);
void _menuCB_tunaide01_disp_sub_color(tagSPRITE_WORK *sprite, u8 brightness);

extern "C" void menuCB_Tunaide01_Disp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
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
        sprite->mMsgID = tunaideOpponentMessage();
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
        sprite->mMsgID = tunaideArenaMessage();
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
            sprite->mMsgID = tunaideRuleMessage();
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
        if (_CB.mEntry.mEntryCursorColor == TUNAIDE_CURSOR_ALPHA_FULL) {
            _CB.mEntry.mEntryCursorPrev = TUNAIDE01_NO_PAGE;
        } else {
            _CB.mEntry.mEntryCursorPrevColor -= TUNAIDE_CURSOR_ALPHA_STEP;
            _CB.mEntry.mEntryCursorColor += TUNAIDE_CURSOR_ALPHA_STEP;
            if (_CB.mEntry.mEntryCursorColor < TUNAIDE_CURSOR_ALPHA_FULL) {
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
