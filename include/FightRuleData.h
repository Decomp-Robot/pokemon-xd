#ifndef FIGHT_RULE_DATA_H
#define FIGHT_RULE_DATA_H

#include <types.h>

typedef struct FightRuleData FightRuleData;

static const u16 FIGHT_RULE_TIME_LIMIT_DISABLED = 0x8000;
static const int FIGHT_RULE_REGULATION_ITEM_COUNT = 62;
static const s16 FIGHT_RULE_BATTLE_TIME_MIN_MINUTES = 1;
static const s16 FIGHT_RULE_BATTLE_TIME_MAX_MINUTES = 99;
static const s16 FIGHT_RULE_COMMAND_TIME_MIN_UNITS = 10;
static const s16 FIGHT_RULE_COMMAND_TIME_MAX_UNITS = 99;

/* Held-item policy values stored in FightRuleData::mHeldItemMode. */
enum HeldItemMode {
    HELD_ITEMS_ALLOWED = 0,
    HELD_ITEMS_FORBIDDEN = 1,
    HELD_ITEMS_RESTRICTED = 2,
};

enum FightRuleEntryCountMode {
    FIGHT_RULE_ENTRY_COUNT_CONFIGURED = 0,
    FIGHT_RULE_ENTRY_COUNT_SINGLE_MINIMUM = 1
};

// FightRuleData -- one battle regulation record: the entry fees, time limits
// and restriction lists a link battle enforces, plus the message shown for
// it. The colosseum keeps a table of six of these in the save
// (savedataGetStatus(0, 0xE)), the _MENUCBWORK work area
// mirrors it, and the read-only defaults live in rodata. One record is 0x90
// bytes; the title and restriction list follow the battle settings.
struct FightRuleData {
    s16 mPokemonLevelMin; // 0x00: lowest level an entered Pokemon may have.
    s16 mPokemonLevelMax; // 0x02: highest level an entered Pokemon may have.
    s16 mPokemonLevelSumMax; // 0x04: highest level sum a party may total.
    s16 m06;
    s32 mHeldItemMode; // HeldItemMode policy for entered Pokemon.
    u8 mAllowSameSpecies; // 0x0C: lets a party hold the same species.
    u8 mAllowSameItem; // 0x0D: lets a party hold the same held item.
    u8 mEnableSbToSleep; // 0x0E: menuCBRule_EnableSbToSleep reads it.
    u8 mEnableSbToIceed; // 0x0F: menuCBRule_EnableSbToIceed reads it.
    u8 mEnableSkillSwap; // 0x10: menuCBRule_EnableSkillSwap reads it.
    u8 mProhibitionSuicide; // 0x11: menuCBRule_ProhibitionSuicide reads it.
    u8 mEnableSkillMichidure; // 0x12: menuCBRule_EnableSkill_Michidure reads it.
    u8 mEnableSkillSonicBoom; // 0x13: menuCBRule_EnableSkill_SonicBoom reads it.
    s16 mBattleTimeLimitMinutes;
    s16 mCommandTimeLimit;
    u8 mAllowLegendPokemon; // 0x18: lets legendary Pokemon be entered.
    u8 mDeoxysCamouflage; // 0x19: menuCBRule_DEOKISISUCamouflage reads it.
    s16 mPokemonCount; // 0x1A: normal number of Pokemon to enter.
    s16 mPokemonCountMode; // FightRuleEntryCountMode policy for mPokemonCount.
    u16 mTitle[21]; // 0x1E: custom rule title.
    u32 m48[2];
    u16 mMsgId; // 0x50: message ID of the rule set; also marks initialized slots.
    /* One flag per item in the regulation list. */
    u8 mRegulationItemFlags[FIGHT_RULE_REGULATION_ITEM_COUNT];
};

extern "C" {
const FightRuleData *menuCBRule_GetDefaultRuleData(s32 index);
u32 menuCBRule_ParticipationPokemonMax(void);
FightRuleData *menuCBRule_ConstantRule2(s32 ruleId);
}

#endif
