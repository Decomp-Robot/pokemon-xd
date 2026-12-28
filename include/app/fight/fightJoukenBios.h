#ifndef APP_FIGHT_FIGHTJOUKENBIOS_H
#define APP_FIGHT_FIGHTJOUKENBIOS_H

enum FightJoukenId {
    FIGHT_JOUKEN_ID_ALWAYS_FALSE,
    FIGHT_JOUKEN_ID_ALWAYS_TRUE,
    FIGHT_JOUKEN_ID_NO_EFFECT,
    FIGHT_JOUKEN_ID_ROLL_ONE_BELOW_2,
    FIGHT_JOUKEN_ID_ROLL_ONE_BELOW_4,
    FIGHT_JOUKEN_ID_ROLL_ONE_BELOW_5,
    FIGHT_JOUKEN_ID_CAN_SET_CLEAR_WEATHER,
    FIGHT_JOUKEN_ID_CAN_SET_SANDSTORM
};

enum FightJoukenForm {
    FIGHT_JOUKEN_FORM_ALWAYS,
    FIGHT_JOUKEN_FORM_EQUAL,
    FIGHT_JOUKEN_FORM_NOT_EQUAL,
    FIGHT_JOUKEN_FORM_GREATER_EQUAL,
    FIGHT_JOUKEN_FORM_LESS_EQUAL,
    FIGHT_JOUKEN_FORM_LESS,
    FIGHT_JOUKEN_FORM_GREATER
};

enum FightJoukenValueKind {
    FIGHT_JOUKEN_VALUE_NONE,
    FIGHT_JOUKEN_VALUE_IMMEDIATE,
    FIGHT_JOUKEN_VALUE_RANDOM_RANGE,
    FIGHT_JOUKEN_VALUE_TARGET_STATUS
};

enum FightJoukenCorrectionMode {
    FIGHT_JOUKEN_CORRECTION_STATUS,
    FIGHT_JOUKEN_CORRECTION_MULTIPLY_DIVIDE
};

static const unsigned short FIGHT_JOUKEN_LINK_NONE = 0;

struct FightJoukenLinkData {
    unsigned char joint;
    unsigned char reserved;
    unsigned short joukenDataId;
    unsigned short nextLinkDataId;
};

struct FightJoukenValue {
    unsigned char kind;
    unsigned char hoseiFlag;
    short kake;
    short waru;
    unsigned short target;
    unsigned short buff;
};

struct FightJoukenData {
    unsigned char form;
    unsigned char reserved;
    unsigned short link;
    FightJoukenValue values[2];
};

#ifdef __cplusplus
extern "C" {
#endif
extern unsigned int fight_jouken_data_number;
extern FightJoukenData fight_jouken_data[];
extern unsigned int fight_jouken_link_data_number;
extern FightJoukenLinkData fight_jouken_link_data[];

unsigned short fightJoukenLinkDataBiosGetNextLinkDataId(unsigned short id);
unsigned short fightJoukenLinkDataBiosGetJoukenDataId(unsigned short id);
unsigned char fightJoukenLinkDataBiosGetJoint(unsigned short id);
FightJoukenLinkData* fightJoukenLinkDataBiosGetDataPtr(unsigned short id);
short fightJoukenDataBiosGetValueWaru(unsigned short id, unsigned short valueIndex);
short fightJoukenDataBiosGetValueKake(unsigned short id, unsigned short valueIndex);
unsigned char fightJoukenDataBiosGetValueHoseiFlag(unsigned short id, unsigned short valueIndex);
unsigned short fightJoukenDataBiosGetValueBuff(unsigned short id, unsigned short valueIndex);
unsigned short fightJoukenDataBiosGetValueTarget(unsigned short id, unsigned short valueIndex);
unsigned char fightJoukenDataBiosGetValueKind(unsigned short id, unsigned short valueIndex);
unsigned short fightJoukenDataBiosGetLink(unsigned short id);
unsigned char fightJoukenDataBiosGetForm(unsigned short id);
FightJoukenValue* fightJoukenDataBiosGetValuePtr(unsigned short id, unsigned short valueIndex);
FightJoukenData* fightJoukenDataBiosGetDataPtr(unsigned short id);
#ifdef __cplusplus
}
#endif

#endif
