/*
 * menuCBRule.cpp
 *
 * The colosseum regulations of the link (GBA) battles: the checks a rule set
 * runs over an entered party and over a single Pokemon, the per-slot
 * condition records the entry screens report the failures of, and the policy
 * and time limits the battle screens read back from the rule set.
 */

#include <heroBios.h>
#include <FightRuleData.h>
#include <itemData.h>
#include <menuCBItemList.h>
#include <string.h>
#include <GSmsg.h>
#include <menuCBBios.h>
#include <menuCBRule.h>
#include <Pokemon.h>
#include <pokemonBios.h>
#include <types.h>
#include <waza.h>

/* -------------------------------------------------------------------------
 * External data and functions
 * ---------------------------------------------------------------------- */

/* The fixed rule set the ore colosseum plays. */
extern const FightRuleData oreRule;

enum {
    MAX_TOTAL_EFFORT = 510,
    MAX_STAT_EFFORT = 255,
    MSG_RULE_TITLE_3 = 17290,
    MSG_RULE_TITLE_4 = 17291,
    MSG_RULE_TITLE_5 = 17292
};

/* Count and flat species-ID list for the legendary Pokemon restriction. */
extern u32 *legendPokemonData_number;
extern u16 *legendPokemonData;

extern "C" {
extern bool menuCBRule_CheckRegulationItem(u16 itemID);
extern u32 menuCBRule_RegulationItems(void);
}

/* -------------------------------------------------------------------------
 * Forward declarations
 * ---------------------------------------------------------------------- */

u8 _menuCBRule_IsTamagoPokemon(Pokemon *pokemon);

/* -------------------------------------------------------------------------
 * Entry condition reports
 * ---------------------------------------------------------------------- */

/* Refreshes the entry-count flag of every slot from the rule set. */
extern "C" void menuCBRule_GetTaikaiFieldFirstDraw(Hero *hero)
{
    FightRuleData *rule = menuCBBios_CurrentRule();
    u32 i;

    for (i = 0; i < 6; i++) {
        _CB.entryFlags[0][i].insufficientPokemon =
            !menuCBRule_CheckTrainerRegulation(hero, rule, REGULATION_TRAINER_POKEMON_NUM);
    }
}

/* Refreshes the held-item flags of one entry slot from the rule set. */
extern "C" void menuCBRule_ErrorFlagSetItemGetTiming(Hero *hero, Pokemon *pokemon, s32 slot)
{
    FightRuleData *rule = menuCBBios_CurrentRule();

    pokemonBiosGetItemDataId(pokemon);

    if (!menuCBRule_CheckPokemonRegulation(pokemon, rule, REGULATION_POKEMON_ITEM)) {
        switch (rule->mHeldItemMode) {
        case HELD_ITEMS_FORBIDDEN:
            _CB.entryFlags[0][slot].heldItemForbidden = 1;
            break;

        case HELD_ITEMS_RESTRICTED:
            _CB.entryFlags[0][slot].heldItemRestricted = 1;
            break;

        case HELD_ITEMS_ALLOWED:
            break;

        default:
            break;
        }
    }

    _CB.entryFlags[0][slot].invalidHeldItem =
        !menuCBRule_CheckPokemonKind(pokemon, POKEMON_CONDITION_HELD_ITEM);
    _CB.entryFlags[0][slot].duplicateHeldItem =
        !menuCBRule_CheckTrainerRegulationAt(hero, pokemon, rule, REGULATION_TRAINER_SAME_ITEM);
}

/* Refreshes the species, level and validity flags of one entry slot. */
extern "C" void menuCBRule_ErrorFlagSetPokemonGetTiming(Hero *hero, Pokemon *pokemon, s32 slot)
{
    FightRuleData *rule = menuCBBios_CurrentRule();

    _CB.entryFlags[0][slot].levelBelowMinimum =
        !menuCBRule_CheckPokemonRegulation(pokemon, rule, REGULATION_POKEMON_LEVEL_MIN);
    _CB.entryFlags[0][slot].levelAboveMaximum =
        !menuCBRule_CheckPokemonRegulation(pokemon, rule, REGULATION_POKEMON_LEVEL_MAX);
    _CB.entryFlags[0][slot].illegalPokemon =
        !menuCBRule_CheckPokemonKind(pokemon, POKEMON_CONDITION_ILLEGAL);
    _CB.entryFlags[0][slot].shadowPokemon =
        !menuCBRule_CheckPokemonKind(pokemon, POKEMON_CONDITION_SHADOW);
    _CB.entryFlags[0][slot].eggOrInvalidPokemon =
        !menuCBRule_CheckPokemonKind(pokemon, POKEMON_CONDITION_TAMAGO);
    _CB.entryFlags[0][slot].invalidPokemon =
        !menuCBRule_CheckPokemonKind(pokemon, POKEMON_CONDITION_VALID);
    _CB.entryFlags[0][slot].invalidMove =
        !menuCBRule_CheckPokemonKind(pokemon, POKEMON_CONDITION_ILLEGAL_MOVE);
    _CB.entryFlags[0][slot].partyLevelSumExceeded =
        !menuCBRule_CheckTrainerRegulation(hero, rule, REGULATION_TRAINER_LEVEL_SUM);
    _CB.entryFlags[0][slot].legendPokemon = !menuCBRule_CheckLegendPokemon(pokemon, rule);
    _CB.entryFlags[0][slot].duplicateSpecies =
        !menuCBRule_CheckTrainerRegulationAt(hero, pokemon, rule, REGULATION_TRAINER_SAME_SPECIES);
}

/* -------------------------------------------------------------------------
 * Rule set checks
 * ---------------------------------------------------------------------- */

/* Whether the species is one a legend rule set bars from the entry. */
extern "C" u8 menuCBRule_CheckLegendPokemon(Pokemon *pokemon, FightRuleData *rule)
{
    u32 count;
    const u16 *list;
    s32 i;
    u16 species;

    if (rule->mAllowLegendPokemon == 1) {
        return 1;
    }

    species = pokemonBiosGetPokemonDataId(pokemon);
    count = *legendPokemonData_number;
    list = legendPokemonData;

    for (i = 0; i < count; i++) {
        if (list[i] == species) {
            return 0;
        }
    }

    return 1;
}

extern "C" void menuCBEntrySlotConditionsBuildAll(Hero *hero, s32 entry)
{
    FightRuleData *rule = menuCBBios_CurrentRule();
    u32 i;

    for (i = 0; i < 6; i++) {
        Pokemon *pokemon = heroBiosGetPokemonPtr(hero, i);

        pokemonBiosGetItemDataId(pokemon);
        menuCBEntrySlotFlagsClear(entry, i);

        _CB.entryFlags[entry][i].levelBelowMinimum =
            !menuCBRule_CheckPokemonRegulation(pokemon, rule, REGULATION_POKEMON_LEVEL_MIN);
        _CB.entryFlags[entry][i].levelAboveMaximum =
            !menuCBRule_CheckPokemonRegulation(pokemon, rule, REGULATION_POKEMON_LEVEL_MAX);

        if (!menuCBRule_CheckPokemonRegulation(pokemon, rule, REGULATION_POKEMON_ITEM)) {
            switch (rule->mHeldItemMode) {
            case HELD_ITEMS_FORBIDDEN:
                _CB.entryFlags[entry][i].heldItemForbidden = 1;
                break;

            case HELD_ITEMS_RESTRICTED:
                _CB.entryFlags[entry][i].heldItemRestricted = 1;
                break;

            case HELD_ITEMS_ALLOWED:
                break;

            default:
                break;
            }
        }

        _CB.entryFlags[entry][i].illegalPokemon = !menuCBRule_CheckPokemonKind(pokemon, POKEMON_CONDITION_ILLEGAL);
        _CB.entryFlags[entry][i].shadowPokemon = !menuCBRule_CheckPokemonKind(pokemon, POKEMON_CONDITION_SHADOW);
        _CB.entryFlags[entry][i].eggOrInvalidPokemon = !menuCBRule_CheckPokemonKind(pokemon, POKEMON_CONDITION_TAMAGO);
        _CB.entryFlags[entry][i].invalidHeldItem = !menuCBRule_CheckPokemonKind(pokemon, POKEMON_CONDITION_HELD_ITEM);
        _CB.entryFlags[entry][i].invalidMove = !menuCBRule_CheckPokemonKind(pokemon, POKEMON_CONDITION_ILLEGAL_MOVE);
        _CB.entryFlags[entry][i].invalidPokemon = !menuCBRule_CheckPokemonKind(pokemon, POKEMON_CONDITION_VALID);
        _CB.entryFlags[entry][i].partyLevelSumExceeded =
            !menuCBRule_CheckTrainerRegulation(hero, rule, REGULATION_TRAINER_LEVEL_SUM);
        _CB.entryFlags[entry][i].duplicateSpecies =
            !menuCBRule_CheckTrainerRegulationAt(hero, pokemon, rule, REGULATION_TRAINER_SAME_SPECIES);
        _CB.entryFlags[entry][i].duplicateHeldItem =
            !menuCBRule_CheckTrainerRegulationAt(hero, pokemon, rule, REGULATION_TRAINER_SAME_ITEM);
        _CB.entryFlags[entry][i].insufficientPokemon =
            !menuCBRule_CheckTrainerRegulation(hero, rule, REGULATION_TRAINER_POKEMON_NUM);
        _CB.entryFlags[entry][i].legendPokemon =
            !menuCBRule_CheckLegendPokemon(pokemon, rule);
    }
}

/* Mew and Deoxys may only be entered once the event released them. */
extern "C" u8 menuCBRule_CheckPokemonEventFlag(Pokemon *pokemon)
{
    u16 species = pokemonBiosGetPokemonDataId(pokemon);

    switch (species) {
    case POKEMON_SPECIES_DEOXYS:
    case POKEMON_SPECIES_MEW:
        if (!pokemonBiosGetEventGetFlag(pokemon)) {
            return 0;
        }
        break;

    default:
        break;
    }

    return 1;
}

extern "C" u8 menuCBRule_CheckErrorAll(Hero *hero)
{
    u16 i;

    if (!menuCBRule_CheckTrainerErrorAll(hero)) {
        return 0;
    }

    for (i = 0; i < 6; i++) {
        Pokemon *pokemon = heroBiosGetPokemonPtr(hero, i);

        if (!menuCBRule_CheckPokemonErrorAll(pokemon)) {
            return 0;
        }
    }

    return 1;
}

extern "C" u8 menuCBRule_CheckTrainerErrorAll(Hero *hero)
{
    s32 i;

    // There are no trainer-record checks in this version.
    for (i = 0; i < 0; i++) {
        if (!menuCBRule_CheckTrainerError(hero, i)) {
            return 0;
        }
    }

    return 1;
}

/* A trainer record carries no regulation of its own. */
extern "C" u8 menuCBRule_CheckTrainerError(Hero *hero, s32 index)
{
    return 0;
}

/* Every per-Pokemon condition of one Pokemon. */
extern "C" u8 menuCBRule_CheckPokemonErrorAll(Pokemon *pokemon)
{
    s32 i;

    for (i = 0; i < 6; i++) {
        if (!menuCBRule_CheckPokemonKind(pokemon, i)) {
            return 0;
        }
    }

    return 1;
}

/* The single per-Pokemon condition `kind` asks for. */
extern "C" bool menuCBRule_CheckPokemonKind(Pokemon *pokemon, s32 kind)
{
    Pokemon basis;
    u32 total;
    s32 i;

    if (menuCBRule_IsBlankPokemon(pokemon)) {
        return 1;
    }

    switch (kind) {
    case POKEMON_CONDITION_ILLEGAL:
        if (!menuCBRule_CheckPokemonKind(pokemon, POKEMON_CONDITION_TAMAGO)) {
            return 1;
        }

        if (!menuCBRule_CheckPokemonEventFlag(pokemon)) {
            return 0;
        }

        /* Stored stats must not exceed the stats recalculated from experience
           and effort values. */
        pokemonBiosCopy(&basis, pokemon);
        pokemonResetBasisStatus(&basis);

        if (pokemonBiosGetMaxHp(&basis) < pokemonBiosGetMaxHp(pokemon) ||
            pokemonBiosGetPhyAtk(&basis) < pokemonBiosGetPhyAtk(pokemon) ||
            pokemonBiosGetPhyDef(&basis) < pokemonBiosGetPhyDef(pokemon) ||
            pokemonBiosGetSpeAtk(&basis) < pokemonBiosGetSpeAtk(pokemon) ||
            pokemonBiosGetSpeDef(&basis) < pokemonBiosGetSpeDef(pokemon) ||
            pokemonBiosGetNimbleness(&basis) < pokemonBiosGetNimbleness(pokemon)) {
            return 0;
        }

        total = pokemonBiosGetMaxHpEffort(pokemon);
        total += pokemonBiosGetPhyAtkEffort(pokemon);
        total += pokemonBiosGetPhyDefEffort(pokemon);
        total += pokemonBiosGetSpeAtkEffort(pokemon);
        total += pokemonBiosGetSpeDefEffort(pokemon);
        total += pokemonBiosGetNimblenessEffort(pokemon);

        if (total > MAX_TOTAL_EFFORT) {
            return 0;
        }

        if (pokemonBiosGetMaxHpEffort(pokemon) > MAX_STAT_EFFORT ||
            pokemonBiosGetPhyAtkEffort(pokemon) > MAX_STAT_EFFORT ||
            pokemonBiosGetPhyDefEffort(pokemon) > MAX_STAT_EFFORT ||
            pokemonBiosGetSpeAtkEffort(pokemon) > MAX_STAT_EFFORT ||
            pokemonBiosGetSpeDefEffort(pokemon) > MAX_STAT_EFFORT ||
            pokemonBiosGetNimblenessEffort(pokemon) > MAX_STAT_EFFORT) {
            return 0;
        }

        return 1;

    case POKEMON_CONDITION_SHADOW:
        return !pokemonIsDarkPokemon(pokemon);

    case POKEMON_CONDITION_TAMAGO:
        return !pokemonBiosGetTamagoFlag(pokemon);

    case POKEMON_CONDITION_HELD_ITEM:
        return menuCBRule_CheckValidItem(pokemonBiosGetItemDataId(pokemon));

    case POKEMON_CONDITION_ILLEGAL_MOVE:
        for (i = 0; i < 4; i++) {
            u16 move = pokemonGetStatus(pokemon, 0, POKEMON_STATUS_MOVE, i);

            if (move != 0 && wazaDataBiosGetPtr(move) == wazaDataBiosGetPtr(0)) {
                return 0;
            }
        }

        return 1;

    case POKEMON_CONDITION_VALID:
        pokemonGetStatus(pokemon, 0, POKEMON_STATUS_SPECIES, 0);
        return pokemonCheckValid(pokemon);

    default:
        break;
    }

    return 0;
}

extern "C" u8 menuCBRule_CheckRegulationAll(Hero *hero, FightRuleData *rule)
{
    s32 i;
    s32 num = 0;

    if (!menuCBRule_CheckTrainerRegulationAll(hero, rule)) {
        return 0;
    }

    for (i = 0; i < 6; i++) {
        Pokemon *pokemon = heroBiosGetPokemonPtr(hero, i);

        if (pokemon == 0 || !pokemonCheckValid(pokemon)) {
            continue;
        }

        if (!menuCBRule_CheckPokemonRegulationAll(pokemon, rule)) {
            return 0;
        }

        if (!menuCBRule_CheckLegendPokemon(pokemon, rule)) {
            return 0;
        }

        num++;
    }

    return num > 0;
}

extern "C" u8 menuCBRule_CheckTrainerRegulationAll(Hero *hero, FightRuleData *rule)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (!menuCBRule_CheckTrainerRegulation(hero, rule, i)) {
            return 0;
        }
    }

    return 1;
}

/* Regulation `kind` of one slot against the party it is entered from. */
extern "C" bool menuCBRule_CheckTrainerRegulationAt(Hero *hero, Pokemon *pokemon,
                                                   FightRuleData *rule, s32 kind)
{
    s32 i;

    switch (kind) {
    case REGULATION_TRAINER_LEVEL_SUM:
        return menuCBRule_CheckTrainerRegulation(hero, rule, kind);

    case REGULATION_TRAINER_SAME_SPECIES:
        if (rule->mAllowSameSpecies != 0) {
            return 1;
        }

        if (menuCBRule_IsBlankPokemon(pokemon) || _menuCBRule_IsTamagoPokemon(pokemon)) {
            return 1;
        }

        for (i = 0; i < 6; i++) {
            Pokemon *other = heroBiosGetPokemonPtr(hero, i);

            if (other == pokemon) {
                continue;
            }

            if (menuCBRule_IsBlankPokemon(other)) {
                continue;
            }

            if (_menuCBRule_IsTamagoPokemon(other)) {
                continue;
            }

            if (pokemonBiosGetPokemonDataId(other) == pokemonBiosGetPokemonDataId(pokemon)) {
                return 0;
            }
        }

        return 1;

    case REGULATION_TRAINER_SAME_ITEM:
        if (rule->mAllowSameItem != 0) {
            return 1;
        }

        if (menuCBRule_IsBlankPokemon(pokemon) || _menuCBRule_IsTamagoPokemon(pokemon)) {
            return 1;
        }

        if (pokemonBiosGetItemDataId(pokemon) == 0) {
            return 1;
        }

        for (i = 0; i < 6; i++) {
            Pokemon *other = heroBiosGetPokemonPtr(hero, i);

            if (other == pokemon) {
                continue;
            }

            if (menuCBRule_IsBlankPokemon(other)) {
                continue;
            }

            if (_menuCBRule_IsTamagoPokemon(other)) {
                continue;
            }

            if (pokemonBiosGetItemDataId(other) == pokemonBiosGetItemDataId(pokemon)) {
                return 0;
            }
        }

        return 1;

    case REGULATION_TRAINER_POKEMON_NUM:
        return menuCBRule_CheckTrainerRegulation(hero, rule, REGULATION_TRAINER_POKEMON_NUM) ||
            menuCBRule_IsBlankPokemon(pokemon) == 0;

    default:
        break;
    }

    return 0;
}

/* The rule set party-wide regulation `kind`. */
extern "C" bool menuCBRule_CheckTrainerRegulation(Hero *hero, FightRuleData *rule,
                                                s32 kind)
{
    s32 levelSum = 0;
    bool sameSpecies = true;
    bool sameItem = true;
    u32 i;
    Pokemon *pokemon;
    u32 j;
    Pokemon *other;

    for (i = 0; i < 6; i++) {
        pokemon = heroBiosGetPokemonPtr(hero, i);

        if (menuCBRule_IsBlankPokemon(pokemon)) {
            continue;
        }

        if (_menuCBRule_IsTamagoPokemon(pokemon)) {
            continue;
        }

        levelSum += pokemonBiosGetLevel(pokemon);

        for (j = i + 1; j < 6; j++) {
            other = heroBiosGetPokemonPtr(hero, j);

            if (menuCBRule_IsBlankPokemon(other)) {
                continue;
            }

            if (_menuCBRule_IsTamagoPokemon(other)) {
                continue;
            }

            if (pokemonBiosGetItemDataId(pokemon) != 0) {
                sameItem &= pokemonBiosGetItemDataId(pokemon) != pokemonBiosGetItemDataId(other);
            }

            sameSpecies &= pokemonBiosGetPokemonDataId(pokemon) != pokemonBiosGetPokemonDataId(other);
        }
    }

    switch (kind) {
    case REGULATION_TRAINER_LEVEL_SUM:
        return levelSum <= rule->mPokemonLevelSumMax;

    case REGULATION_TRAINER_SAME_SPECIES:
        return rule->mAllowSameSpecies != 0 || sameSpecies;

    case REGULATION_TRAINER_SAME_ITEM:
        return rule->mAllowSameItem != 0 || sameItem;

    case REGULATION_TRAINER_POKEMON_NUM: {
        s32 num = 0;
        u16 slot;

        for (slot = 0; slot < 6; slot++) {
            if (!menuCBRule_IsBlankPokemon(heroBiosGetPokemonPtr(hero, slot))) {
                num++;
            }
        }

        if (rule->mPokemonCountMode == FIGHT_RULE_ENTRY_COUNT_SINGLE_MINIMUM) {
            return rule->mPokemonCountMode <= (u16)num;
        }

        return rule->mPokemonCount <= (u16)num;
    }

    default:
        break;
    }

    return 0;
}

extern "C" u8 menuCBRule_CheckPokemonRegulationAll(Pokemon *pokemon, FightRuleData *rule)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (!menuCBRule_CheckPokemonRegulation(pokemon, rule, i)) {
            return 0;
        }
    }

    return 1;
}

/* The Pokemon-only regulations of a rule set, for one Pokemon. */
extern "C" bool menuCBRule_CheckPokemonRegulation(Pokemon *pokemon, FightRuleData *rule,
                                                 s32 kind)
{
    if (menuCBRule_IsBlankPokemon(pokemon)) {
        return 1;
    }

    switch (kind) {
    case REGULATION_POKEMON_LEVEL_MIN:
        return pokemonBiosGetLevel(pokemon) >= rule->mPokemonLevelMin;

    case REGULATION_POKEMON_LEVEL_MAX:
        return pokemonBiosGetLevel(pokemon) <= rule->mPokemonLevelMax;

    case REGULATION_POKEMON_ITEM:
        return menuCBRule_CheckRegulationItem(pokemonBiosGetItemDataId(pokemon));

    default:
        break;
    }

    return 0;
}

/* Whether the party may enter a battle under the current rule set. */
extern "C" u8 menuCBRule_CheckHero(Hero *hero)
{
    u8 result = 0;

    if (menuCBRule_CheckErrorAll(hero)) {
        if (menuCBRule_CheckRegulationAll(hero, menuCBBios_CurrentRule())) {
            result = 1;
        }
    }

    return result;
}

/* Whether `pokemon` is still an egg, or an entry that never became one. */
u8 _menuCBRule_IsTamagoPokemon(Pokemon *pokemon)
{
    u8 result;

    if (menuCBRule_IsBlankPokemon(pokemon)) {
        result = 0;
    } else {
        result = 0;

        if (pokemonBiosGetTamagoFlag(pokemon) || !pokemonCheckValid(pokemon)) {
            result = 1;
        }
    }

    return result;
}

/* The fixed rule set the ore colosseum plays, while its rules are clean. */
extern "C" FightRuleData *menuCB_OreRule(void)
{
    if (menuCBBios_CurrentlyWorkingToolBattle()) {
        return 0;
    }

    return (FightRuleData *)&oreRule;
}

/* Whether `pokemon` is an empty party slot. */
extern "C" u8 menuCBRule_IsBlankPokemon(Pokemon *pokemon)
{
    u8 result = 0;

    if (pokemon == 0 || pokemonGetStatus(pokemon, 0, POKEMON_STATUS_SPECIES, 0) == 0) {
        result = 1;
    }

    return result;
}

/* -------------------------------------------------------------------------
 * Current rule queries
 * ---------------------------------------------------------------------- */

/* Whether the rule set allows the SonicBoom skill. */
extern "C" u8 menuCBRule_EnableSkill_SonicBoom(void)
{
    return menuCBBios_CurrentRule()->mEnableSkillSonicBoom;
}

/* Whether the rule set allows the Michidure skill. */
extern "C" u8 menuCBRule_EnableSkill_Michidure(void)
{
    return menuCBBios_CurrentRule()->mEnableSkillMichidure;
}

/* Whether the rule set forbids a Pokemon from taking its own life. */
extern "C" u8 menuCBRule_ProhibitionSuicide(void)
{
    return menuCBBios_CurrentRule()->mProhibitionSuicide;
}

/* Whether the rule set allows the SkillSwap skill. */
extern "C" u8 menuCBRule_EnableSkillSwap(void)
{
    return menuCBBios_CurrentRule()->mEnableSkillSwap;
}

/* Whether the rule set lets a skill reach an already-iced Pokemon. */
extern "C" u8 menuCBRule_EnableSbToIceed(void)
{
    return menuCBBios_CurrentRule()->mEnableSbToIceed;
}

/* Whether the rule set lets a skill put a Pokemon to sleep. */
extern "C" u8 menuCBRule_EnableSbToSleep(void)
{
    return menuCBBios_CurrentRule()->mEnableSbToSleep;
}

/* Whether the rule set allows the camouflage of the Deoxys forms. */
extern "C" u8 menuCBRule_DEOKISISUCamouflage(void)
{
    return menuCBBios_CurrentRule()->mDeoxysCamouflage;
}

/* The command time limit of the rule set. */
extern "C" s32 menuCBRule_GetCommandTimeLimit(void)
{
    return menuCBBios_CurrentRule()->mCommandTimeLimit;
}

/* The battle time limit of the rule set, in seconds. The record keeps it in
   minutes. */
extern "C" s32 menuCBRule_GetBattleTimeLimit(void)
{
    return menuCBBios_CurrentRule()->mBattleTimeLimitMinutes * 60;
}

extern "C" bool menuCBRule_CheckValidItem(u16 itemID)
{
    switch (itemID) {
    case 0:
        return true;
    case 175:
        return false;
    }

    return itemDataCheckValid(itemID);
}

/* Items which may be selected for an item's regulation position. */
extern const u16 menuCBRule_RegulationItemData[];
extern const FightRuleData menuCBRule_DefaultRuleData[];
extern FightRuleData ruleTempBuff;

extern "C" bool menuCBRule_CheckRegulationItem(u16 itemID)
{
    FightRuleData *rule = menuCBBios_CurrentRule();
    u32 count;
    u32 i;

    if (!menuCBRule_CheckValidItem(itemID)) {
        return false;
    }

    switch (rule->mHeldItemMode) {
    case HELD_ITEMS_ALLOWED:
        return true;

    case HELD_ITEMS_FORBIDDEN:
        return itemID == 0;

    case HELD_ITEMS_RESTRICTED:
        count = menuCBRule_RegulationItems();
        for (i = 0; i < count; i++) {
            if (itemID == menuCBRule_RegulationItemData[i]) {
                return rule->mRegulationItemFlags[i] == 0;
            }
        }
        return true;

    default:
        return false;
    }
}

extern "C" u16 menuCBRule_RegulationItemID(s32 index)
{
    if (index < 0 || menuCBRule_RegulationItems() <= (u32)index) {
        return 0;
    } else {
        return menuCBRule_RegulationItemData[index];
    }
}

extern "C" u32 menuCBRule_RegulationItems(void)
{
    return itemtoolbattle_number - 1;
}

extern "C" u32 menuCBRule_ParticipationPokemonMax2(void)
{
    u32 maxPokemon = 6;

    switch (_CB.ruleId) {
    case 0:
        if (_CB.mRulesetData[0].mPokemonCountMode == FIGHT_RULE_ENTRY_COUNT_CONFIGURED) {
            maxPokemon = _CB.mRulesetData[0].mPokemonCount;
        }
        break;
    case 1:
        if (_CB.mRulesetData[1].mPokemonCountMode == FIGHT_RULE_ENTRY_COUNT_CONFIGURED) {
            maxPokemon = _CB.mRulesetData[1].mPokemonCount;
        }
        break;
    case 2:
        if (_CB.mRulesetData[2].mPokemonCountMode == FIGHT_RULE_ENTRY_COUNT_CONFIGURED) {
            maxPokemon = _CB.mRulesetData[2].mPokemonCount;
        }
        break;
    case 3:
        if (_CB.mRulesetData[3].mPokemonCountMode == FIGHT_RULE_ENTRY_COUNT_CONFIGURED) {
            maxPokemon = _CB.mRulesetData[3].mPokemonCount;
        }
        break;
    case 4:
        if (_CB.mRulesetData[4].mPokemonCountMode == FIGHT_RULE_ENTRY_COUNT_CONFIGURED) {
            maxPokemon = _CB.mRulesetData[4].mPokemonCount;
        }
        break;
    case 5:
        if (_CB.mRulesetData[5].mPokemonCountMode == FIGHT_RULE_ENTRY_COUNT_CONFIGURED) {
            maxPokemon = _CB.mRulesetData[5].mPokemonCount;
        }
        break;
    }
    return maxPokemon;
}

extern "C" u32 menuCBRule_ParticipationPokemonMax(void)
{
    return menuCBRule_ParticipationPokemonMax2();
}

extern "C" FightRuleData *menuCBRule_ConstantRule2(s32 ruleId)
{
    const u16 *title;
    s32 preset;
    u32 i;
    u32 j;

    switch (ruleId) {
    case 0:
    case 1:
    case 2:
        preset = ruleId;
        break;
    case 3:
    case 4:
    case 5:
        preset = 2;
        break;
    default:
        preset = 0;
        break;
    }

    memset(&ruleTempBuff, 0, sizeof(FightRuleData));
    memcpy(&ruleTempBuff, &menuCBRule_DefaultRuleData[preset], sizeof(FightRuleData));

    switch (ruleId) {
    case 3:
    case 4:
    case 5:
        ruleTempBuff.mPokemonCountMode = FIGHT_RULE_ENTRY_COUNT_CONFIGURED;
        ruleTempBuff.mPokemonCount = 4;
        break;
    }

    if (ruleId != 0) {
        for (i = 0; i < itemtoolbattle_number; i++) {
            if (menuCBRule_RegulationItemID(i) == ITEM_SOUL_DEW) {
                ruleTempBuff.mRegulationItemFlags[i] = 1;
            }
        }
    }

    switch (ruleId) {
    case 0:
    case 1:
    case 2:
        title = 0;
        break;
    case 3:
        title = GSmsgGetStringPtr(MSG_RULE_TITLE_3);
        break;
    case 4:
        title = GSmsgGetStringPtr(MSG_RULE_TITLE_4);
        break;
    case 5:
        title = GSmsgGetStringPtr(MSG_RULE_TITLE_5);
        break;
    }

    for (j = 0; j < 21; j++) {
        if (title != 0) {
            if (*title == 0xFFFF) {
                title += 2;
            }
            ruleTempBuff.mTitle[j] = *title;
            if (*title != 0) {
                title++;
            }
        } else {
            ruleTempBuff.mTitle[j] = 0;
        }
    }

    return &ruleTempBuff;
}

extern "C" const FightRuleData *menuCBRule_GetDefaultRuleData(s32 index)
{
    switch (index) {
    case 0:
    case 1:
    case 2:
        return &menuCBRule_DefaultRuleData[index];
    default:
        return 0;
    }
}

extern "C" void menuCBRule_CopyRuleData(FightRuleData *dst, const FightRuleData *src)
{
    memcpy(dst, src, sizeof(FightRuleData));
}

extern "C" bool menuCBRule_CompareRuleData(const FightRuleData *lhs, const FightRuleData *rhs)
{
    return memcmp(lhs, rhs, sizeof(FightRuleData)) == 0;
}
