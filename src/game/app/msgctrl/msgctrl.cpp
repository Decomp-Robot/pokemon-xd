#include <app/msgctrl/msgctrl.h>

#include "GSmsg.h"
#include "GSsndPlayback.h"
#include "heroBios.h"
#include "itemData.h"
#include "fightFloor.h"
#include "fightSeq.h"
#include "fightSide.h"
#include "fightTarget.h"
#include "fightTrainer.h"
#include "app/fight/fightTrainerBios.h"
#include "messageIds.h"
#include "relglobal.h"
#include "savedata.h"
#include "sound.h"
#include "waza.h"
#include "pokemonDataBios.h"
#include "peopleTalk.h"
#include "pokecolo.h"
#include "menuIds.h"
#include "menu.h"

static const s32 MSGCTRL_PALETTE_CHANNELS = 4;
static const u32 MSGCTRL_PALETTE_MAX_CHANNEL = 255;
static const u32 SECONDS_PER_MINUTE = 60;
static const u32 SECONDS_PER_HOUR = 3600;

enum MSGCTRL_SIDE_NAME_FORM {
    MSGCTRL_SIDE_NAME_HA = 0,
    MSGCTRL_SIDE_NAME_WO = 1,
    MSGCTRL_SIDE_NAME_NO = 2,
};

enum MSGCTRL_RUBY_STATE { MSGCTRL_RUBY_OFF, MSGCTRL_RUBY_BASE, MSGCTRL_RUBY_TOP };
static const u8 MSGCTRL_FLAG_AUTO_ADVANCE = 0x02;

enum MSGCTRL_COLOR_MASK {
    MSGCTRL_COLOR_MASK_ALPHA = 0xFF,
    MSGCTRL_COLOR_MASK_RGB = 0xFFFFFF00,
};

enum MSGCTRL_NUMBER_MODE {
    MSGCTRL_NUMBER_SIGNED = 0,
    MSGCTRL_NUMBER_UNSIGNED = 1,
    MSGCTRL_NUMBER_ZERO_PAD = 2,
    MSGCTRL_NUMBER_HEX = 3,
    MSGCTRL_NUMBER_MONEY = 4,
    MSGCTRL_NUMBER_FULL = 5,
    MSGCTRL_NUMBER_HALF_SIGNED = 6,
    MSGCTRL_NUMBER_HALF_UNSIGNED = 7,
    MSGCTRL_NUMBER_HALF_ZERO_PAD = 8,
    MSGCTRL_NUMBER_HALF_HEX = 9,
    MSGCTRL_NUMBER_HALF_MONEY = 10
};

static inline u16 *msgctrlFightPokemonName(FightOutPokemon *pokemon) {
    FIGHT_TRAINER *trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(NULL, pokemon);
    if (fightFloorIsNowEncountTuusinTaisen(NULL) == TRUE && trainer != NULL) {
        msgctrlSetValue(MSGCTRL_VALUE_MESSAGE_STRING, (unsigned long)fightTrainerGetNamePtr(trainer));
        msgctrlSetValue(MSGCTRL_VALUE_MESSAGE_STRING2, (unsigned long)fightOutPokemonGetNicknamePtr(pokemon));
        return GSmsgGetStringPtr(MSG_FIGHT_LINK_POKEMON_NICKNAME);
    }
    return fightOutPokemonGetNicknamePtr(pokemon);
}

extern "C" {

u16 *_EV_STR_BUF0;
u16 *_EV_STR_BUF1;
u16 *_EV_STR_BUF2;
FightOutPokemon *_ATTACK_MONS;
FightOutPokemon *_DEFENCE_MONS;
FightOutPokemon *_CLIENT_MONS;
FightOutPokemon *_TSUIKA_MONS;
u16 *_MY_NAME;
u16 *_MY_MONS;
u16 *_MY_MONS2;
u16 *_ENEMY_MONS;
u16 *_ENEMY_MONS2;
u16 *_ENEMY_TMONS;
u16 *_ENEMY_TMONS2;
u16 *_SPEABI_NAMEA;
u16 *_SPEABI_NAMED;
u16 *_SPEABI_NAMEC;
u16 *_SPEABI_NAMET;
FightOutPokemon *_CLIENTNOWORK;
FightOutPokemon *_SIDE_ATTACK_NAMEHA;
FightOutPokemon *_SIDE_ATTACK_NAMEWO;
FightOutPokemon *_SIDE_ATTACK_NAMENO;
u16 *_TRAINER_TYPE;
u16 *_TRAINER_NAME;
u16 *_TRAINER_LOSE;
u16 *_TRAINER_ENENAME;
u16 *_TRAINER_ENENAME2;
u16 *_TRAINER_CLIENTNO;
u16 *_WAZA_NAME;
u16 *_ITEM_NAME;
u16 *_PASO_NAME;
FightOutPokemon *_SIDE_DEFENCE_NAMEHA;
FightOutPokemon *_SIDE_DEFENCE_NAMEWO;
FightOutPokemon *_SIDE_DEFENCE_NAMENO;
u16 _Item;
u16 _Item2;
u32 _Digit;
u32 _Digit2;
u32 _MsgID;
u16 *_Pokemon;
u16 *_Pokemon2;
u32 _MenuDigit;
u32 _MenuDigit2;
u16 *_MenuPokemon;
u16 *_MenuMsg;
u16 *_MenuMsg2;
u16 _Waza;
u32 _Money;
u32 _Time;
u16 *_String;
u16 *_String2;
u16 _PokemonID;
u32 _MenuMoney;
u32 _MenuMsgID;
u32 _MenuMsgID2;
u16 _Tribe;
u16 _Npc;
u16 _SndID;

u16 *msgctrlNumStr(u16 *dst, s32 pos, u32 value, enum MSGCTRL_NUMBER_MODE mode);

u16 half_digit_code[16] = {
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'
};

u16 full_digit_code[16] = {
    0xFF10, 0xFF11, 0xFF12, 0xFF13, 0xFF14, 0xFF15, 0xFF16, 0xFF17,
    0xFF18, 0xFF19, 0xFF21, 0xFF22, 0xFF23, 0xFF24, 0xFF25, 0xFF26
};

void msgctrlInitValue(void) {
    _MenuPokemon = 0;
    _MenuMsg = 0;
    _MenuMsg2 = 0;
    _Pokemon = 0;
    _Pokemon2 = 0;
    _String = 0;
    _String2 = 0;
}

void msgctrlSetValue(enum MSGCTRL_VALUE selector, unsigned long value) {
    switch (selector) {
    case MSGCTRL_VALUE_ITEM_ID:
        _Item = (u16)value;
        break;
    case MSGCTRL_VALUE_ITEM_ID2:
        _Item2 = (u16)value;
        break;
    case MSGCTRL_VALUE_DIGIT:
        _Digit = value;
        break;
    case MSGCTRL_VALUE_DIGIT2:
        _Digit2 = value;
        break;
    case MSGCTRL_VALUE_MESSAGE_ID:
        _MsgID = value;
        break;
    case MSGCTRL_VALUE_POKEMON:
        _Pokemon = (u16 *)value;
        break;
    case MSGCTRL_VALUE_POKEMON2:
        _Pokemon2 = (u16 *)value;
        break;
    case MSGCTRL_VALUE_NUMBER:
        _MenuDigit = value;
        break;
    case MSGCTRL_VALUE_MENU_DIGIT2:
        _MenuDigit2 = value;
        break;
    case MSGCTRL_VALUE_MENU_POKEMON:
        _MenuPokemon = (u16 *)value;
        break;
    case MSGCTRL_VALUE_MENU_MESSAGE:
        _MenuMsg = (u16 *)value;
        break;
    case MSGCTRL_VALUE_MENU_MESSAGE2:
        _MenuMsg2 = (u16 *)value;
        break;
    case MSGCTRL_VALUE_WAZA_ID:
        _Waza = (u16)value;
        break;
    case MSGCTRL_VALUE_MESSAGE_STRING:
        _String = (u16 *)value;
        break;
    case MSGCTRL_VALUE_MESSAGE_STRING2:
        _String2 = (u16 *)value;
        break;
    case MSGCTRL_VALUE_POKEMON_ID:
        _PokemonID = (u16)value;
        break;
    case MSGCTRL_VALUE_MONEY:
        _Money = value;
        break;
    case MSGCTRL_VALUE_PLAY_TIME:
        _Time = value;
        break;
    case MSGCTRL_VALUE_MENU_MONEY:
        _MenuMoney = value;
        break;
    case MSGCTRL_VALUE_MENU_MESSAGE_ID:
        _MenuMsgID = value;
        break;
    case MSGCTRL_VALUE_MENU_MESSAGE_ID2:
        _MenuMsgID2 = value;
        break;
    case MSGCTRL_VALUE_TRIBE:
        _Tribe = (u16)value;
        break;
    case MSGCTRL_VALUE_NPC:
        _Npc = (u16)value;
        break;
    case MSGCTRL_VALUE_SOUND_ID:
        _SndID = (u16)value;
        break;
    case MSGCTRL_VALUE_MENU_DIGIT_H:
        _MenuDigit = value;
        break;
    case MSGCTRL_VALUE_MENU_DIGIT_H2:
        _MenuDigit2 = value;
        break;
    case MSGCTRL_VALUE_MONEY_H:
        _Money = value;
        break;
    case MSGCTRL_VALUE_PLAY_TIME_H:
        _Time = value;
        break;
    case MSGCTRL_VALUE_MENU_MONEY_H:
        _MenuMoney = value;
        break;
    case MSGCTRL_VALUE_EV_STRING_0:
        _EV_STR_BUF0 = (u16 *)value;
        break;
    case MSGCTRL_VALUE_EV_STRING_1:
        _EV_STR_BUF1 = (u16 *)value;
        break;
    case MSGCTRL_VALUE_EV_STRING_2:
        _EV_STR_BUF2 = (u16 *)value;
        break;
    case MSGCTRL_VALUE_ATTACK_MONS:
        _ATTACK_MONS = (FightOutPokemon *)value;
        break;
    case MSGCTRL_VALUE_DEFENCE_MONS:
        _DEFENCE_MONS = (FightOutPokemon *)value;
        break;
    case MSGCTRL_VALUE_CLIENT_MONS:
        _CLIENT_MONS = (FightOutPokemon *)value;
        break;
    case MSGCTRL_VALUE_TSUIKA_MONS:
        _TSUIKA_MONS = (FightOutPokemon *)value;
        break;
    case MSGCTRL_VALUE_MY_NAME:
        _MY_NAME = (u16 *)value;
        break;
    case MSGCTRL_VALUE_MY_MONS:
        _MY_MONS = (u16 *)value;
        break;
    case MSGCTRL_VALUE_MY_MONS2:
        _MY_MONS2 = (u16 *)value;
        break;
    case MSGCTRL_VALUE_ENEMY_MONS:
        _ENEMY_MONS = (u16 *)value;
        break;
    case MSGCTRL_VALUE_ENEMY_MONS2:
        _ENEMY_MONS2 = (u16 *)value;
        break;
    case MSGCTRL_VALUE_ENEMY_TMONS:
        _ENEMY_TMONS = (u16 *)value;
        break;
    case MSGCTRL_VALUE_ENEMY_TMONS2:
        _ENEMY_TMONS2 = (u16 *)value;
        break;
    case MSGCTRL_VALUE_SPEABI_NAME_A:
        _SPEABI_NAMEA = (u16 *)value;
        break;
    case MSGCTRL_VALUE_SPEABI_NAME_D:
        _SPEABI_NAMED = (u16 *)value;
        break;
    case MSGCTRL_VALUE_SPEABI_NAME_C:
        _SPEABI_NAMEC = (u16 *)value;
        break;
    case MSGCTRL_VALUE_SPEABI_NAME_T:
        _SPEABI_NAMET = (u16 *)value;
        break;
    case MSGCTRL_VALUE_CLIENT_NO_WORK:
        _CLIENTNOWORK = (FightOutPokemon *)value;
        break;
    case MSGCTRL_VALUE_SIDE_ATTACK_NAME_HA:
        _SIDE_ATTACK_NAMEHA = (FightOutPokemon *)value;
        break;
    case MSGCTRL_VALUE_SIDE_ATTACK_NAME_WO:
        _SIDE_ATTACK_NAMEWO = (FightOutPokemon *)value;
        break;
    case MSGCTRL_VALUE_SIDE_ATTACK_NAME_NO:
        _SIDE_ATTACK_NAMENO = (FightOutPokemon *)value;
        break;
    case MSGCTRL_VALUE_TRAINER_TYPE:
        _TRAINER_TYPE = (u16 *)value;
        break;
    case MSGCTRL_VALUE_TRAINER_NAME:
        _TRAINER_NAME = (u16 *)value;
        break;
    case MSGCTRL_VALUE_TRAINER_LOSE:
        _TRAINER_LOSE = (u16 *)value;
        break;
    case MSGCTRL_VALUE_TRAINER_ENEMY_NAME:
        _TRAINER_ENENAME = (u16 *)value;
        break;
    case MSGCTRL_VALUE_TRAINER_ENEMY_NAME2:
        _TRAINER_ENENAME2 = (u16 *)value;
        break;
    case MSGCTRL_VALUE_TRAINER_CLIENT_NO:
        _TRAINER_CLIENTNO = (u16 *)value;
        break;
    case MSGCTRL_VALUE_WAZA_NAME:
        _WAZA_NAME = (u16 *)value;
        break;
    case MSGCTRL_VALUE_ITEM_NAME:
        _ITEM_NAME = (u16 *)value;
        break;
    case MSGCTRL_VALUE_PASO_NAME:
        _PASO_NAME = (u16 *)value;
        break;
    case MSGCTRL_VALUE_SIDE_DEFENCE_NAME_HA:
        _SIDE_DEFENCE_NAMEHA = (FightOutPokemon *)value;
        break;
    case MSGCTRL_VALUE_SIDE_DEFENCE_NAME_WO:
        _SIDE_DEFENCE_NAMEWO = (FightOutPokemon *)value;
        break;
    case MSGCTRL_VALUE_SIDE_DEFENCE_NAME_NO:
        _SIDE_DEFENCE_NAMENO = (FightOutPokemon *)value;
        break;
    default:
        break;
    }
}

u16 *msgctrlNumStr(u16 *dst, s32 pos, u32 value, MSGCTRL_NUMBER_MODE mode) {
    u8 negative = 0;
    s32 base = 10;
    s32 digitCount = 0;
    s32 minDigits = 1;
    u16 *digits;
    dst[--pos] = 0;
    switch (mode) {
    case MSGCTRL_NUMBER_SIGNED: case MSGCTRL_NUMBER_FULL: case MSGCTRL_NUMBER_HALF_SIGNED:
        if ((s32 &)value < 0) { value = 0u - value; negative = 1; }
        break;
    case MSGCTRL_NUMBER_ZERO_PAD: case MSGCTRL_NUMBER_HALF_ZERO_PAD:
        minDigits = 10; break;
    case MSGCTRL_NUMBER_HEX: case MSGCTRL_NUMBER_HALF_HEX:
        base = 16; minDigits = 8; break;
    case MSGCTRL_NUMBER_HALF_MONEY: break;
    }
    switch (mode) {
    case MSGCTRL_NUMBER_SIGNED: case MSGCTRL_NUMBER_UNSIGNED: case MSGCTRL_NUMBER_ZERO_PAD:
    case MSGCTRL_NUMBER_HEX: case MSGCTRL_NUMBER_MONEY:
        if (pokecoloGetCountryCode() == POKECOLO_COUNTRY_CODE_JAPAN)
            digits = full_digit_code;
        else
            digits = half_digit_code;
        break;
    case MSGCTRL_NUMBER_FULL: digits = full_digit_code; break;
    default: digits = half_digit_code; break;
    }
    while (value != 0) {
        if (mode == MSGCTRL_NUMBER_MONEY || mode == MSGCTRL_NUMBER_HALF_MONEY) {
            if (digitCount != 0 && digitCount % 3 == 0) {
                PokeColoLanguage language = (PokeColoLanguage)pokecoloGetLanguage();
                switch (language) {
                case POKECOLO_LANGUAGE_GERMAN:
                case POKECOLO_LANGUAGE_SPANISH:
                    dst[--pos] = '.';
                    break;
                case POKECOLO_LANGUAGE_FRENCH:
                case POKECOLO_LANGUAGE_ITALIAN:
                    break;
                case POKECOLO_LANGUAGE_ENGLISH:
                default:
                    dst[--pos] = ',';
                    break;
                }
            }
        }
        u32 digit = value % base;
        value = value / base;
        dst[--pos] = digits[digit];
        digitCount++;
    }
    for (; digitCount < minDigits; digitCount++)
        dst[--pos] = digits[0];
    if (negative) dst[--pos] = '-';
    return dst + pos;
}

s32 msgctrlCR(MSG_TASK_WORK *task) {
    task->cursorX = task->originX;
    task->cursorY += task->scaleY * (task->charHeight + task->lineSpace);
    return 0;
}

s32 msgctrlKeyEnd(MSG_TASK_WORK *task) {
    if ((task->flags & MSGCTRL_FLAG_AUTO_ADVANCE) != 0)
        task->keyWait = 1;
    if (menuIsCheck(MENU_ID_PEOPLE_EDITOR) != 0)
        task->keyWait = 0;
    if (task->keyWait != 0)
        task->keyWait = 0;
    else
        task->stream -= 3;
    return 1;
}

s32 msgctrlCheckEnd(MSG_TASK_WORK *task) {
    if ((task->flags & MSGCTRL_FLAG_AUTO_ADVANCE) != 0)
        task->keyWait = 1;
    if (menuIsCheck(MENU_ID_PEOPLE_EDITOR) != 0)
        task->keyWait = 0;
    if (task->keyWait != 0) {
        task->keyWait = 0;
    } else {
        task->stream -= 3;
        task->checkEndWait = 1;
    }
    return 1;
}

s32 msgctrlCheckWait(MSG_TASK_WORK *task) {
    if ((task->flags & MSGCTRL_FLAG_AUTO_ADVANCE) != 0)
        task->keyWait = 1;
    if (menuIsCheck(MENU_ID_PEOPLE_EDITOR) != 0)
        task->keyWait = 0;
    if (task->renderPass == 0) {
        if (task->keyWait != 0) {
            task->keyWait = 0;
            task->savedStream = task->stream;
            if (*task->stream != 0)
                peopleSetTalkKeyWaitCallback();
            if ((task->flags & MSGCTRL_FLAG_AUTO_ADVANCE) == 0)
                GSsndPlayNow(MENU_SE_CONFIRM);
        } else {
            task->stream -= 3;
            task->checkEndWait = 1;
        }
    } else {
        task->cursorX = task->originX;
        task->cursorY = task->originY;
    }
    return 1;
}

s32 msgctrlKeyWait(MSG_TASK_WORK *task) {
    if ((task->flags & MSGCTRL_FLAG_AUTO_ADVANCE) != 0)
        task->keyWait = 1;
    if (menuIsCheck(MENU_ID_PEOPLE_EDITOR) != 0)
        task->keyWait = 0;
    if (task->renderPass == 0) {
        if (task->keyWait != 0) {
            task->keyWait = 0;
            task->savedStream = task->stream;
            if (*task->stream != 0)
                peopleSetTalkKeyWaitCallback();
            if ((task->flags & MSGCTRL_FLAG_AUTO_ADVANCE) == 0)
                GSsndPlayNow(MENU_SE_CONFIRM);
        } else {
            task->stream -= 3;
            task->keyEndWait = 1;
        }
    } else {
        task->cursorX = task->originX;
        task->cursorY = task->originY;
    }
    return 1;
}

s32 msgctrlRubyStart(MSG_TASK_WORK *task) {
    if (task->renderPass != 0)
        GSmsgCalcRubyLayout(task);
    task->ruby = MSGCTRL_RUBY_BASE;
    return 0;
}

s32 msgctrlRubyTop(MSG_TASK_WORK *task) {
    task->ruby = MSGCTRL_RUBY_TOP;
    return 0;
}

s32 msgctrlRubyEnd(MSG_TASK_WORK *task) {
    task->ruby = MSGCTRL_RUBY_OFF;
    return 0;
}

s32 msgctrlFont(MSG_TASK_WORK *task) {
    if (task->renderPass == 0) {
        task->font = *task->stream;
        GSmsgApplyFontMetrics(task);
    } else {
        task->font = *task->stream;
        GSmsgApplyFontMetrics(task);
    }
    task->stream++;
    return 0;
}

s32 msgctrlColor(MSG_TASK_WORK *task) {
    if (task->renderPass != 0) {
        u32 alpha = task->color & MSGCTRL_COLOR_MASK_ALPHA;
        task->color = *(u32 *)task->stream;
        task->color &= MSGCTRL_COLOR_MASK_RGB;
        task->color |= alpha;
        GSmsgSetColor(task);
    }
    task->stream += 4;
    return 0;
}

s32 msgctrlPalette(MSG_TASK_WORK *task) {
    if (task->renderPass != 0) {
        u8 paletteNo = *task->stream;
        u32 color = task->color;

        if (paletteNo >= *msg_palette_number) {
            paletteNo = 0;
        }
        task->color = ((color >> 24) * msg_palette[paletteNo * MSGCTRL_PALETTE_CHANNELS] / MSGCTRL_PALETTE_MAX_CHANNEL << 24) |
                      (((color >> 16) & MSGCTRL_PALETTE_MAX_CHANNEL) * msg_palette[paletteNo * MSGCTRL_PALETTE_CHANNELS + 1] / MSGCTRL_PALETTE_MAX_CHANNEL << 16) |
                      (((color >> 8) & MSGCTRL_PALETTE_MAX_CHANNEL) * msg_palette[paletteNo * MSGCTRL_PALETTE_CHANNELS + 2] / MSGCTRL_PALETTE_MAX_CHANNEL << 8) |
                      ((color & MSGCTRL_PALETTE_MAX_CHANNEL) * msg_palette[paletteNo * MSGCTRL_PALETTE_CHANNELS + 3] / MSGCTRL_PALETTE_MAX_CHANNEL);
        GSmsgSetColor(task);
        task->color = color;
    }
    task->stream++;
    return 0;
}

s32 msgctrlWait(MSG_TASK_WORK *task) {
    if (task->renderPass == 0) {
        if (task->waitCount == 0) {
            task->waitCount = (s16)(*task->stream + 1);
        }
        if (--task->waitCount <= 0) {
            task->waitCount = 0;
        } else {
            task->stream -= 3;
            return 1;
        }
    }
    task->stream++;
    return 0;
}

u16 *msgctrlHero(void) {
    return heroBiosGetNamePtr((Hero *)savedataGetStatus(NULL, SAVE_DATA_HERO));
}

u16 *msgctrlHizuki(void) {
    return heroBiosGetHizukiNamePtr((Hero *)savedataGetStatus(NULL, SAVE_DATA_HERO));
}

u32 msgctrlItem(void) {
    u32 name = itemDataBiosGetName(itemDataBiosGetPtr(_Item));
    if (name == 0) {
        name = MSG_ITEM_NAME_UNKNOWN;
    }
    return name;
}

u32 msgctrlItem2(void) {
    u32 name = itemDataBiosGetName(itemDataBiosGetPtr(_Item2));
    if (name == 0) {
        name = MSG_ITEM_NAME_UNKNOWN;
    }
    return name;
}

u16 *msgctrlDigit(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _Digit, MSGCTRL_NUMBER_SIGNED);
}

u16 *msgctrlDigit2(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _Digit2, MSGCTRL_NUMBER_SIGNED);
}

u32 msgctrlMsgID(void) { return _MsgID; }

u16 *msgctrlPokemon(void) { return _Pokemon; }

u16 *msgctrlPokemon2(void) { return _Pokemon2; }

u16 *msgctrlMenuDigit(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit, MSGCTRL_NUMBER_SIGNED);
}

u16 *msgctrlMenuDigit2(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit2, MSGCTRL_NUMBER_SIGNED);
}

u16 *msgctrlMenuPokemon(void) { return _MenuPokemon; }

u16 *msgctrlMenuMsg(void) { return _MenuMsg; }

u16 *msgctrlMenuMsg2(void) { return _MenuMsg2; }

u32 msgctrlWaza(void) {
    return wazaDataBiosGetName(wazaDataBiosGetPtr(_Waza));
}

u16 *msgctrlMenuDigitH(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit, MSGCTRL_NUMBER_HALF_SIGNED);
}

u16 *msgctrlMenuDigitH2(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit2, MSGCTRL_NUMBER_HALF_SIGNED);
}

u16 *msgctrlMenuUDigitH(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit, MSGCTRL_NUMBER_HALF_UNSIGNED);
}

u16 *msgctrlMenuUDigitH2(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit2, MSGCTRL_NUMBER_HALF_UNSIGNED);
}

u16 *msgctrlMenuHexH(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit, MSGCTRL_NUMBER_HALF_HEX);
}

u16 *msgctrlMenuHexH2(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit, MSGCTRL_NUMBER_HALF_HEX);
}

u16 *msgctrlMenuZDigitH(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit, MSGCTRL_NUMBER_HALF_ZERO_PAD);
}

u16 *msgctrlMenuZDigitH2(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit2, MSGCTRL_NUMBER_HALF_ZERO_PAD);
}

u16 *msgctrlMoneyH(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _Money, MSGCTRL_NUMBER_HALF_MONEY);
}

u16 *msgctrlTimeH(void) {
    static u16 buff[16];
    static u16 buff2[16];
    static u16 *top;
    u32 time = _Time;
    u32 minutes;
    u32 hours;
    s32 i = 0;

    hours = time / SECONDS_PER_HOUR;
    minutes = (time - hours * SECONDS_PER_HOUR) / SECONDS_PER_MINUTE;
    if (hours >= 100) {
        top = msgctrlNumStr(buff2, 16, hours / 100, MSGCTRL_NUMBER_HALF_SIGNED);
        buff[i++] = *top;
    }
    if (hours >= 10) {
        hours %= 100;
        top = msgctrlNumStr(buff2, 16, hours / 10, MSGCTRL_NUMBER_HALF_SIGNED);
        buff[i++] = *top;
    }
    top = msgctrlNumStr(buff2, 16, hours % 10, MSGCTRL_NUMBER_HALF_SIGNED);
    buff[i++] = *top;
    buff[i++] = ':';
    top = msgctrlNumStr(buff2, 16, minutes / 10, MSGCTRL_NUMBER_HALF_SIGNED);
    buff[i++] = *top;
    top = msgctrlNumStr(buff2, 16, minutes % 10, MSGCTRL_NUMBER_HALF_SIGNED);
    buff[i++] = *top;
    buff[i] = 0;
    return buff;
}

u16 *msgctrlMenuMoneyH(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuMoney, MSGCTRL_NUMBER_HALF_MONEY);
}

u16 *msgctrlDigitH(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _Digit, MSGCTRL_NUMBER_HALF_SIGNED);
}

u16 *msgctrlDigitH2(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _Digit2, MSGCTRL_NUMBER_HALF_SIGNED);
}

u16 *msgctrlEvStrBuf0(void) { return _EV_STR_BUF0; }

u16 *msgctrlEvStrBuf1(void) { return _EV_STR_BUF1; }

u16 *msgctrlEvStrBuf2(void) { return _EV_STR_BUF2; }

u16 *msgctrlAttackMons(void) {
    return msgctrlFightPokemonName(_ATTACK_MONS);
}

u16 *msgctrlDeffenceMons(void) {
    return msgctrlFightPokemonName(_DEFENCE_MONS);
}

u16 *msgctrlClientMos(void) {
    return msgctrlFightPokemonName(_CLIENT_MONS);
}

u16 *msgctrlTsuikaMons(void) {
    return msgctrlFightPokemonName(_TSUIKA_MONS);
}

u16 *msgctrlMyName(void) { return _MY_NAME; }

u16 *msgctrlMyMons(void) { return _MY_MONS; }

u16 *msgctrlMyMons2(void) { return _MY_MONS2; }

u16 *msgctrlEnemyMons(void) { return _ENEMY_MONS; }

u16 *msgctrlEnemyMons2(void) { return _ENEMY_MONS2; }

u16 *msgctrlEnemyTmons(void) { return _ENEMY_TMONS; }

u16 *msgctrlEnemyTmons2(void) { return _ENEMY_TMONS2; }

u16 *msgctrlSpeabiNamea(void) { return _SPEABI_NAMEA; }

u16 *msgctrlSpeabiNamed(void) { return _SPEABI_NAMED; }

u16 *msgctrlSpeabiNamec(void) { return _SPEABI_NAMEC; }

u16 *msgctrlSpeabiNamet(void) { return _SPEABI_NAMET; }

u16 *msgctrlClientnowork(void) {
    return msgctrlFightPokemonName(_CLIENTNOWORK);
}

}

u16 *_msgctrlSideName(FightOutPokemon *pokemon, u8 form) {
    u16 fightType = fightFloorGetStatus(NULL, 0, FIGHT_FLOOR_STATUS_FIGHT_TYPE, 0);
    FIGHT_SIDE *side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, pokemon);
    FIGHT_TRAINER *trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(NULL, pokemon);
    FIGHT_TRAINER *sideTrainer;
    u16 found = 0;
    u16 i;

    for (i = 0; i < FIGHT_SIDE_TRAINER_COUNT; i++) {
        sideTrainer = fightSideGetValidFightTrainerPtr(side, i);
        if (sideTrainer != NULL && fightTrainerCheckDoFight(sideTrainer)) {
            if (found == 0) {
                msgctrlSetValue(MSGCTRL_VALUE_MESSAGE_STRING, (unsigned long)fightTrainerGetNamePtr(sideTrainer));
            } else if (found == 1) {
                msgctrlSetValue(MSGCTRL_VALUE_MESSAGE_STRING2, (unsigned long)fightTrainerGetNamePtr(sideTrainer));
            }
            found++;
        }
    }

    if (fightFloorIsNowEncountTuusinTaisen(NULL) == TRUE) {
        if (trainer != NULL) {
            if (found <= 1) {
                msgctrlSetValue(MSGCTRL_VALUE_MESSAGE_STRING, (unsigned long)fightTrainerGetNamePtr(trainer));
                if (form == MSGCTRL_SIDE_NAME_HA) {
                    return GSmsgGetStringPtr(MSG_FIGHT_LINK_TRAINER_POKEMON_HA);
                } else if (form == MSGCTRL_SIDE_NAME_WO) {
                    return GSmsgGetStringPtr(MSG_FIGHT_LINK_TRAINER_POKEMON_WO);
                } else {
                    return GSmsgGetStringPtr(MSG_FIGHT_LINK_TRAINER_POKEMON_NO);
                }
            } else {
                if (form == MSGCTRL_SIDE_NAME_HA) {
                    return GSmsgGetStringPtr(MSG_FIGHT_LINK_TWO_TRAINERS_POKEMON_HA);
                } else if (form == MSGCTRL_SIDE_NAME_WO) {
                    return GSmsgGetStringPtr(MSG_FIGHT_LINK_TWO_TRAINERS_POKEMON_WO);
                } else {
                    return GSmsgGetStringPtr(MSG_FIGHT_LINK_TWO_TRAINERS_POKEMON_NO);
                }
            }
        }
    }

    if (fightTargetIsHostSide(pokemon, fightType) == TRUE) {
        if (form == MSGCTRL_SIDE_NAME_HA) {
            return GSmsgGetStringPtr(MSG_FIGHT_ALLY_PARTY_HA);
        } else if (form == MSGCTRL_SIDE_NAME_WO) {
            return GSmsgGetStringPtr(MSG_FIGHT_ALLY_PARTY_WO);
        } else {
            return GSmsgGetStringPtr(MSG_FIGHT_ALLY_PARTY_NO);
        }
    } else {
        if (form == MSGCTRL_SIDE_NAME_HA) {
            return GSmsgGetStringPtr(MSG_FIGHT_FOE_PARTY_HA);
        } else if (form == MSGCTRL_SIDE_NAME_WO) {
            return GSmsgGetStringPtr(MSG_FIGHT_FOE_PARTY_WO);
        } else {
            return GSmsgGetStringPtr(MSG_FIGHT_FOE_PARTY_NO);
        }
    }
}

extern "C" {

u16 *msgctrlSideAttackNameha(void) { return _msgctrlSideName(_SIDE_ATTACK_NAMEHA, MSGCTRL_SIDE_NAME_HA); }

u16 *msgctrlSideAttackNamewo(void) { return _msgctrlSideName(_SIDE_ATTACK_NAMEWO, MSGCTRL_SIDE_NAME_WO); }

u16 *msgctrlSideAttackNameno(void) { return _msgctrlSideName(_SIDE_ATTACK_NAMENO, MSGCTRL_SIDE_NAME_NO); }

u16 *msgctrlSideDefenceNameha(void) { return _msgctrlSideName(_SIDE_DEFENCE_NAMEHA, MSGCTRL_SIDE_NAME_HA); }

u16 *msgctrlSideDefenceNamewo(void) { return _msgctrlSideName(_SIDE_DEFENCE_NAMEWO, MSGCTRL_SIDE_NAME_WO); }

u16 *msgctrlSideDefenceNameno(void) { return _msgctrlSideName(_SIDE_DEFENCE_NAMENO, MSGCTRL_SIDE_NAME_NO); }

u16 *msgctrlTrainerType(void) { return _TRAINER_TYPE; }

u16 *msgctrlTrainerName(void) { return _TRAINER_NAME; }

u16 *msgctrlTrainerLose(void) { return _TRAINER_LOSE; }

u16 *msgctrlTrainerEnename(void) { return _TRAINER_ENENAME; }

u16 *msgctrlTrainerEnename2(void) { return _TRAINER_ENENAME2; }

u16 *msgctrlTrainerClientno(void) { return _TRAINER_CLIENTNO; }

u16 *msgctrlWazaName(void) { return _WAZA_NAME; }

u16 *msgctrlItemName(void) { return _ITEM_NAME; }

u16 *msgctrlPasoName(void) { return _PASO_NAME; }

s32 msgctrlSetPeopleTalkFlag(MSG_TASK_WORK *task) {
    peopleSetTalkFlagCallback();
    return 0;
}

s32 msgctrlSeOff(MSG_TASK_WORK *task) { return 0; }

s32 msgctrlSeOn(MSG_TASK_WORK *task) { return 0; }

u16 *msgctrlMenuUDigit(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit, MSGCTRL_NUMBER_UNSIGNED);
}

u16 *msgctrlMenuUDigit2(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit2, MSGCTRL_NUMBER_UNSIGNED);
}

u16 *msgctrlMenuHex(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit, MSGCTRL_NUMBER_HEX);
}

u16 *msgctrlMenuHex2(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit, MSGCTRL_NUMBER_HEX);
}

u16 *msgctrlMenuZDigit(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit, MSGCTRL_NUMBER_ZERO_PAD);
}

u16 *msgctrlMenuZDigit2(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit2, MSGCTRL_NUMBER_ZERO_PAD);
}

u16 *msgctrlMoney(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _Money, MSGCTRL_NUMBER_MONEY);
}

u16 *msgctrlTime(void) {
    static u16 buff[16];
    static u16 buff2[16];
    static u16 *top;
    u32 time = _Time;
    u32 minutes;
    u32 hours;
    s32 i = 0;

    hours = time / SECONDS_PER_HOUR;
    minutes = (time - hours * SECONDS_PER_HOUR) / SECONDS_PER_MINUTE;
    if (hours >= 100) {
        top = msgctrlNumStr(buff2, 16, hours / 100, MSGCTRL_NUMBER_SIGNED);
        buff[i++] = *top;
    }
    if (hours >= 10) {
        hours %= 100;
        top = msgctrlNumStr(buff2, 16, hours / 10, MSGCTRL_NUMBER_SIGNED);
        buff[i++] = *top;
    }
    top = msgctrlNumStr(buff2, 16, hours % 10, MSGCTRL_NUMBER_SIGNED);
    buff[i++] = *top;
    buff[i++] = ':';
    top = msgctrlNumStr(buff2, 16, minutes / 10, MSGCTRL_NUMBER_SIGNED);
    buff[i++] = *top;
    top = msgctrlNumStr(buff2, 16, minutes % 10, MSGCTRL_NUMBER_SIGNED);
    buff[i++] = *top;
    buff[i] = 0;
    return buff;
}

u16 *msgctrlString(void) { return _String; }

u32 msgctrlPokemonID(void) {
    return pokemonDataBiosGetName(pokemonDataBiosGetPtr(_PokemonID));
}

u16 *msgctrlMenuFullDigit(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuDigit, MSGCTRL_NUMBER_FULL);
}

u16 *msgctrlMenuMoney(void) {
    static u16 buff[16];
    return msgctrlNumStr(buff, 16, _MenuMoney, MSGCTRL_NUMBER_MONEY);
}

s32 msgctrlShadow(MSG_TASK_WORK *task) {
    if (task->renderPass != 0) {
        task->shadowMode = *task->stream;
    }
    task->stream++;
    return 0;
}

s32 msgctrlAlign(MSG_TASK_WORK *task) {
    if (task->renderPass != 0) {
        task->align = *task->stream;
        GSmsgAdjustAlign(task);
    }
    task->stream++;
    return 0;
}

s32 msgctrlTalkSE(MSG_TASK_WORK *task) {
    if (task->renderPass == 0) {
        task->talkSe = *task->stream;
    }
    task->stream++;
    return 0;
}

u32 msgctrlMenuMsgID(void) {
    return _MenuMsgID;
}

u32 msgctrlMenuMsgID2(void) {
    return _MenuMsgID2;
}

u16 *msgctrlString2(void) {
    return _String2;
}

u32 msgctrlTribe(void) {
    return fightTrainerKindDataBiosGetPrefixName(fightTrainerKindDataBiosGetPtr(_Tribe));
}

u16 msgctrlNpc(void) {
    return _Npc;
}

s32 msgctrlIndentOff(MSG_TASK_WORK *task) {
    task->indentOff = 1;
    return 0;
}

s32 msgctrlLineSpace(MSG_TASK_WORK *task) {
    if (task->renderPass != 0) {
        task->lineSpace = (s8)*task->stream;
    }
    task->stream++;
    return 0;
}

s32 msgctrlBaseLineBias(MSG_TASK_WORK *task) {
    if (task->renderPass != 0) {
        task->baseLineBias = (s8)*task->stream;
    }
    task->stream++;
    return 0;
}

s32 msgctrlSndPlay(MSG_TASK_WORK *task) {
    if (task->renderPass == 0) {
        u16 soundId = _SndID;
        if (soundId != 0) {
            soundOpenPlay(soundId, 0, SOUND_VOLUME_MAX);
        }
    }
    return 0;
}

s32 msgctrlSndWait(MSG_TASK_WORK *task) {
    if (task->renderPass == 0) {
        u16 soundId = _SndID;
        if (soundId == 0) {
            return 0;
        }
        if (GSsndGetStatus(soundId) == GSSND_PLAYING) {
            task->stream -= 3;
        }
    }
    return 1;
}

}
