#include <Pokemon.h>
#include <PokemonStatus.h>
#include <fightSeq.h>
#include <fightFloor.h>
#include <fightTarget.h>
#include <fightSide.h>
#include <fightAction.h>
#include <fightPokemon.h>
#include <fightWaza.h>
#include <fightMenu.h>
#include <menuFightStatus.h>
#include <hero.h>
#include <fightTrainer.h>
#include <pokemonDB.h>
#include <waza.h>
#include <joutai.h>
#include <GSmsg.h>
#include <msgctrl.h>
#include <hsdRandom.h>
#include <app/tikei/tikeiBios.h>

extern "C" {
extern u8 fightSeqPresentDamageWazaSeq[];
extern u8 fightSeqContinueMoveMissWazaSeq[];
extern u8 fightSeqPresentHealWazaSeq[];
extern u8 fightSeqPresentFullHpWazaSeq[];
extern u8 fightSeqAttackMessageWazaSeq[];
extern u8 fightSeqRapidSpinTrapMsgSeq[];
extern u8 fightSeqRapidSpinLeechSeedMsgSeq[];
extern u8 fightSeqRapidSpinSpikesMsgSeq[];
extern const u8 JitabataTbl[];

s32 fightSeqGetHukuroDatakiDamage(u16 wazaDataId, u16 attackerDataId, u16 level,
                                 u16 defenderDataId, u16 defenderLevel);
}

enum FightTemotiPokemon { TEMOTI_POKEMON_MAX = 6 };

enum FightPokemonSlot { FIGHT_POKEMON_SLOT_COUNT = 8 };

enum HealBellStatus {
    HEAL_BELL_ATTACKER_SOUNDPROOF = 1,
    HEAL_BELL_PARTNER_SOUNDPROOF = 2,
    HEAL_BELL_AROMATHERAPY = 4
};

static inline s16 fightSideGetSpikesCount(FIGHT_SIDE *side)
{
    if (fightSideIsJoutaiDataId(side, JOUTAI_SPIKES) == 1) {
        return fightSideGetCountAsJoutaiDataId(side, JOUTAI_SPIKES);
    }
    return 0;
}


extern "C" void WS_SHIZENNOCHIKARA(void)
{
    u16 sequenceId;
    u16 fightType;
    FightOutPokemon *attacker;
    FIGHT_WAZA *waza;
    u16 move;
    FightOutPokemon *defender;

    fightType = fightFloor_GetFightType(0);
    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    move = tikeiDataBiosGetWazaId(fightFloor_GetTikeiDataId(0));
    sequenceId = wazaDB_GetSeqId(move);
    fightWazaSetUseWazaStatus(waza, move);
    fightMsgctrlSetValue(FIGHT_MSG_SLOT_MOVE_NAME, (unsigned long)GSmsgGetStringPtr(wazaDB_GetName(move)));
    defender = fightSeqSelectDefensePokemonPtr(attacker, move, fightType, NULL, 1, 1, -1);
    fightFloor_SetDefPokemonAndAtkFightWazaTargetId(0, defender);
    ServerStatusFlag &= ~SEQ_ATTACK_MESSAGE_SHOWN;
    fightSeq_CallWazaSeq(fightSeqAttackMessageWazaSeq);
    fightSeq_JumpWazaSeq(wazaSeqJumpTbl[sequenceId]);
}


extern "C" void WS_JUUDEN(void)
{
    FightOutPokemon *attacker;

    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    if (fightOutPokemonCheckWriteJoutaiDataId(attacker, JOUTAI_CHARGE) == JOUTAI_WRITE_ACCEPT) {
        fightOutPokemonWriteJoutaiDataId(attacker, JOUTAI_CHARGE, 0);
    }
    fightSeq_NextWazaSeq(1);
}


extern "C" void WS_KONOYUBITOMARE(void)
{
    FightOutPokemon *attacker;
    FIGHT_SIDE *side;
    u16 targetId;

    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, attacker);
    if (fightSideCheckWriteJoutaiDataId(side, JOUTAI_FOLLOW_ME) == JOUTAI_WRITE_ACCEPT) {
        targetId = fightTargetGetTragetPtrToRelativeHostSideFightTargetId(attacker, fightFloor_GetFightType(0));
        fightSideWriteJoutaiDataId(side, JOUTAI_FOLLOW_ME, targetId);
    }
    fightSeq_NextWazaSeq(1);
}


extern "C" void WS_OKIMIYAGE(void)
{
    u8 *sequence;
    FightOutPokemon *attacker;
    FIGHT_WAZA *waza;
    FightOutPokemon *defender;
    u8 statusAttack;
    u32 statusMenuId;
    u8 statusSpecialAttack;
    u16 fightType;

    fightType = fightFloor_GetFightType(0);
    sequence = fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    statusMenuId = fightMenuGetFightOutPokemonPtrToStatusMenuId(attacker, fightType, true);
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    statusAttack = pokemonGetStatus(defender, 0, fightSeqCondChgActTypeToPokemonStatusId(FIGHT_STAT_ATTACK), 0);
    statusSpecialAttack = pokemonGetStatus(defender, 0,
        fightSeqCondChgActTypeToPokemonStatusId(FIGHT_STAT_SPECIAL_ATTACK), 0);
    if (statusAttack == 0 && statusSpecialAttack == 0 && fightSeqWazaWork[SEQ_MOVE_MISS_REASON] != 1) {
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + 1));
        return;
    }
    fightWaza_SetDamage(waza, (u16)pokemon_GetHp(fightOutPokemonGetPokemonPtr(attacker)));
    menuFightStatusSetHP(statusMenuId, 0);
    fightSeq_NextWazaSeq(5);
}


extern "C" void WS_CHIISAKUNARU(void)
{
    FightOutPokemon *attacker;

    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    if ((ServerStatusFlag & FIGHT_SEQ_FLAG_ACTION_IN_PROGRESS) != 0) {
        if (fightOutPokemonCheckWriteJoutaiDataId(attacker, JOUTAI_MINIMIZE) == JOUTAI_WRITE_ACCEPT) {
            fightOutPokemonWriteJoutaiDataId(attacker, JOUTAI_MINIMIZE, 0);
        }
    }
    fightSeq_NextWazaSeq(1);
}


extern "C" void WS_KIERUTAME_AFTAR(void)
{
    FightOutPokemon *attacker;
    u16 move;

    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    move = fightOutPokemon_GetUseWazaDataId(attacker);
    switch (move) {
    case WAZA_DATA_ID_FLY:
    case WAZA_DATA_ID_BOUNCE:
        if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_FLYING) == 1) {
            fightOutPokemonInitJoutaiDataId(attacker, JOUTAI_FLYING);
        }
        break;
    case WAZA_DATA_ID_DIG:
        if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_DIGGING) == 1) {
            fightOutPokemonInitJoutaiDataId(attacker, JOUTAI_DIGGING);
        }
        break;
    case WAZA_DATA_ID_DIVE:
        if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_DIVING) == 1) {
            fightOutPokemonInitJoutaiDataId(attacker, JOUTAI_DIVING);
        }
        break;
    }
    fightSeq_NextWazaSeq(1);
}


extern "C" void WS_KIERUTAME(void)
{
    FightOutPokemon *attacker;
    u16 move;

    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    move = fightOutPokemon_GetUseWazaDataId(attacker);
    switch (move) {
    case WAZA_DATA_ID_FLY:
    case WAZA_DATA_ID_BOUNCE:
        if (fightOutPokemonCheckWriteJoutaiDataId(attacker, JOUTAI_FLYING) == JOUTAI_WRITE_ACCEPT) {
            fightOutPokemonWriteJoutaiDataId(attacker, JOUTAI_FLYING, 0);
        }
        break;
    case WAZA_DATA_ID_DIG:
        if (fightOutPokemonCheckWriteJoutaiDataId(attacker, JOUTAI_DIGGING) == JOUTAI_WRITE_ACCEPT) {
            fightOutPokemonWriteJoutaiDataId(attacker, JOUTAI_DIGGING, 0);
        }
        break;
    case WAZA_DATA_ID_DIVE:
        if (fightOutPokemonCheckWriteJoutaiDataId(attacker, JOUTAI_DIVING) == JOUTAI_WRITE_ACCEPT) {
            fightOutPokemonWriteJoutaiDataId(attacker, JOUTAI_DIVING, 0);
        }
        break;
    }
    fightSeq_NextWazaSeq(1);
}


extern "C" void WS_HUKURODATAKI(void)
{
    u8 *sequence;
    FightOutPokemon *attacker;
    FightOutPokemon *defender;
    FIGHT_TRAINER *trainer;
    Pokemon *pokemon;
    Hero *hero;
    u16 wazaDataId;
    u8 startSlot;
    FIGHT_WAZA *waza;
    FightPokemon *fightPokemon;
    u16 attackerDataId;
    u8 level;
    u16 defenderDataId;
    u8 defenderLevel;
    s32 damage;

    sequence = fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    wazaDataId = fightOutPokemon_GetUseWazaDataId(attacker);
    trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, attacker);
    hero = fightTrainer_GetHeroPtr(trainer);
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    if (fightOutPokemonCheckFightOut(defender) == 0) {
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + 1));
        return;
    }
    startSlot = fightSeqWazaWork[SEQ_HUKURO_DATAKI_SLOT];
    pokemon = 0;
    while (fightSeqWazaWork[SEQ_HUKURO_DATAKI_SLOT] < TEMOTI_POKEMON_MAX) {
        pokemon = (Pokemon *)heroGetStatus(hero, HERO_STATUS_POKEMON, fightSeqWazaWork[SEQ_HUKURO_DATAKI_SLOT]);
        fightPokemon = fightTrainerCheckTemotiPokemonFightEntry(trainer, pokemon);
        if (fightPokemon != 0 && fightPokemonCheckValid(fightPokemon) != 0) {
            pokemon = fightPokemonGetPokemonPtr(fightPokemon);
            if (pokemonCheckFightOut(pokemon) == 1 && pokemonIsJoutaiNormal(pokemon) == 1) {
                break;
            }
        }
        fightSeqWazaWork[SEQ_HUKURO_DATAKI_SLOT]++;
    }
    if (fightSeqWazaWork[SEQ_HUKURO_DATAKI_SLOT] < TEMOTI_POKEMON_MAX) {
        attackerDataId = pokemon_GetPokemonDataId(pokemon);
        level = pokemon_GetLevel(pokemon);
        defenderDataId = figthOutPokemonGetPokemonDataId(defender);
        defenderLevel = figthOutPokemonGetLevel(defender);
        fightMsgctrlSetValue(FIGHT_MSG_STATUS_NAME, (unsigned long)pokemon_GetName(pokemon));
        damage = fightSeqGetHukuroDatakiDamage(wazaDataId, attackerDataId, level, defenderDataId, defenderLevel);
        if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_HELPING_HAND) == 1) {
            damage = damage * 15 / 10;
        }
        fightWaza_SetDamage(waza, damage);
        fightSeqWazaWork[SEQ_HUKURO_DATAKI_SLOT]++;
        fightSeq_NextWazaSeq(9);
    } else if (startSlot != 0) {
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + 1));
    } else {
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + 5));
    }
}


extern "C" s32 fightSeqGetHukuroDatakiDamage(u16 wazaDataId, u16 attackerDataId, u16 level,
                                             u16 defenderDataId, u16 defenderLevel)
{
    s32 damage;
    s32 defense;

    damage = pokemonDB_GetBasisPhyAtk(attackerDataId);
    damage *= (u16)wazaDB_GetIryoku(wazaDataId);
    damage *= level * 2 / 5 + 2;
    defense = pokemonDB_GetBasisPhyDef(defenderDataId);
    if (defense <= 0) {
        defense = 1;
    }
    damage = damage / defense;
    return damage / 50 + 2;
}


extern "C" void WS_MIRAIYOCHI(void)
{
    u16 fightType;
    u8 *sequence;
    FightOutPokemon *attacker;
    FightOutPokemon *defender;
    FIGHT_WAZA *waza;
    u16 targetId;
    u16 wazaDataId;
    u16 iryoku;
    u16 zokusei;
    s32 damage;
    FIGHT_SIDE *defenderSide;

    fightType = fightFloor_GetFightType(0);
    sequence = fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    targetId = fightTargetGetTragetPtrToRelativeHostSideFightTargetId(attacker, fightType);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    wazaDataId = fightOutPokemon_GetUseWazaDataId(attacker);
    iryoku = fightWaza_GetIryoku(waza);
    zokusei = fightWaza_GetZokusei(waza);
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    defenderSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    if (fightOutPokemonCheckWriteJoutaiDataId(defender, JOUTAI_FUTURE_SIGHT) != JOUTAI_WRITE_ACCEPT) {
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + 1));
        return;
    }
    fightOutPokemonWriteJoutaiDataId(defender, JOUTAI_FUTURE_SIGHT, targetId);
    fightOutPokemonSetIdBuffJoutaiDataId(defender, JOUTAI_FUTURE_SIGHT, wazaDataId);
    damage = fightSeqWazaDamageCalc(attacker, defender, defenderSide, wazaDataId, iryoku, zokusei);
    if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_HELPING_HAND) == 1) {
        damage = damage * 15 / 10;
    }
    fightOutPokemonSetBuffJoutaiDataId(defender, JOUTAI_FUTURE_SIGHT, damage);
    if (wazaDataId == WAZA_DATA_ID_DOOM_DESIRE) {
        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = 1;
    } else {
        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = 0;
    }
    fightSeq_NextWazaSeq(5);
}


extern "C" void WS_JISIN(void)
{
    FightOutPokemon *attacker;
    FightOutPokemon *candidate;
    FightOutPokemon *defender;

    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    fightSeq_GetWazaSeq();
    fightSeqJibakuCount = FIGHT_POKEMON_SLOT_COUNT;
    fightSeqJibakuIndex = 0;
    defender = 0;
    while (fightSeqJibakuIndex < fightSeqJibakuCount) {
        candidate = fightFloor_GetFightOutPokemonFromDefaultSortData(fightSeqJibakuIndex);
        if (candidate != 0 && fightOutPokemonCheckFightOut(candidate) != 0 && attacker != candidate) {
            defender = candidate;
            break;
        }
        fightSeqJibakuIndex++;
    }
    if (defender != 0) {
        fightFloor_SetDefPokemonAndAtkFightWazaTargetId(0, defender);
    }
    fightSeq_NextWazaSeq(1);
}


extern "C" void WS_MEZAMERUPOWER(void)
{
    FightOutPokemon *attacker;
    FIGHT_WAZA *waza;
    Pokemon *pokemon;
    u16 iryoku;
    u16 zokusei;

    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    pokemon = fightOutPokemonGetPokemonPtr(attacker);
    pokemonGetMezamerupower(pokemon, &iryoku, &zokusei);
    fightWaza_SetIryoku(waza, iryoku);
    fightWaza_SetZokusei(waza, zokusei);
    fightSeq_NextWazaSeq(1);
}


extern "C" void WS_WEATHERKAIFUKU(void)
{
    u8 *sequence;
    FightOutPokemon *attacker;
    FIGHT_WAZA *waza;
    u16 tenkou;
    s32 heal;

    sequence = fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    fightFloor_SetDefPokemonAndAtkFightWazaTargetId(0, attacker);
    tenkou = fightFloorGetNowTenkouDataId(0, 1);
    if (fightOutPokemonIsHpMantan(attacker) == 0) {
        if (tenkou == FIGHT_WEATHER_NONE) {
            heal = fightOutPokemonMaxHpWaruValue(attacker, 2);
        } else if (tenkou == FIGHT_WEATHER_SUNLIGHT) {
            heal = fightOutPokemonMaxHpWaruValue(attacker, 1) * 20 / 30;
        } else {
            heal = fightOutPokemonMaxHpWaruValue(attacker, 4);
        }
        fightWaza_SetDamage(waza, -heal);
        fightSeq_NextWazaSeq(5);
    } else {
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + 1));
    }
}


extern "C" void WS_MARUKUNARU(void)
{
    FightOutPokemon *attacker;

    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    if (fightOutPokemonCheckWriteJoutaiDataId(attacker, JOUTAI_DEFENSE_CURL) == JOUTAI_WRITE_ACCEPT) {
        fightOutPokemonWriteJoutaiDataId(attacker, JOUTAI_DEFENSE_CURL, 0);
    }
    fightSeq_NextWazaSeq(1);
}


extern "C" void WS_KOUSOKUSPIN(void)
{
    u16 fightType = fightFloor_GetFightType(0);
    FightOutPokemon *attacker;
    FIGHT_SIDE *side;
    FightOutPokemon *defender;
    u16 trapperId;
    FightOutPokemon *trapper;
    u16 wazaDataId;

    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, attacker);
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_PARTIAL_TRAPPING) == 1) {
        trapperId = fightOutPokemonGetUserFightTargetIdJoutaiDataId(attacker,
                                                                                      JOUTAI_PARTIAL_TRAPPING);
        if (trapperId != 0) {
            trapper = (FightOutPokemon *)fightTargetGetRelativeHostSideFightTargetIdToTragetPtr(trapperId,
                                                                                               fightType);
            if (trapper != 0) {
                fightFloor_SetDefensePokemonPtr(0, trapper);
                wazaDataId = fightOutPokemonGetIdBuffJoutaiDataId(attacker, JOUTAI_PARTIAL_TRAPPING);
                fightMsgctrlSetValue(FIGHT_MSG_STATUS_NAME,
                                     (unsigned long)GSmsgGetStringPtr(wazaDB_GetName(wazaDataId)));
                fightOutPokemonInitJoutaiDataId(attacker, JOUTAI_PARTIAL_TRAPPING);
                fightSeq_CallWazaSeq(fightSeqRapidSpinTrapMsgSeq);
                fightFloor_SetDefensePokemonPtr(0, defender);
            }
        }
    }
    if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_LEECH_SEED) == 1) {
        fightOutPokemonInitJoutaiDataId(attacker, JOUTAI_LEECH_SEED);
        fightSeq_CallWazaSeq(fightSeqRapidSpinLeechSeedMsgSeq);
    }
    if (fightSideIsJoutaiDataId(side, JOUTAI_SPIKES) == 1) {
        fightSideInitJoutaiDataId(side, JOUTAI_SPIKES);
        fightSeq_CallWazaSeq(fightSeqRapidSpinSpikesMsgSeq);
    }
    fightSeq_NextWazaSeq(1);
}


extern "C" void WS_JIKOANJI(void)
{
    FightOutPokemon *attacker;
    FightOutPokemon *defender;

    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    fightOutPokemonCopyAllAbiCnt(attacker, defender);
    fightSeq_NextWazaSeq(5);
}


extern "C" void WS_HARADAIKO(void)
{
    u16 halfHp;
    u16 hp;
    u8 *sequence;
    FightOutPokemon *attacker;
    FIGHT_WAZA *waza;
    u16 actType;
    s8 count;

    sequence = fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    hp = pokemon_GetHp(fightOutPokemonGetPokemonPtr(attacker));
    halfHp = fightOutPokemonMaxHpWaruValue(attacker, 2);
    actType = fightSeqCondChgActTypeToPokemonStatusId(FIGHT_STAT_ATTACK);
    count = pokemonGetStatus(attacker, 0, actType, 0);
    if (count < FIGHT_STAT_STAGE_LIMIT && hp > halfHp) {
        pokemonSetStatus(attacker, 0, actType, 0, FIGHT_STAT_STAGE_LIMIT);
        fightWaza_SetDamage(waza, halfHp);
        fightSeq_NextWazaSeq(5);
    } else {
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + 1));
    }
}


extern "C" void WS_OIUCHI_CHECK(void)
{
    u16 targetId;
    u8 *sequence;
    FightOutPokemon *target;
    FightOutPokemon *candidate;
    FightOutPokemon *defender;
    FIGHT_ACTION *action;
    FIGHT_WAZA *waza;

    sequence = fightSeq_GetWazaSeq();
    target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_IREKAE_POKEMON, 0);
    targetId = fightTargetGetTragetPtrToRelativeHostSideFightTargetId(target, fightFloor_GetFightType(0));
    if (fightOutPokemonCheckFightOut(target) == 0) {
        fightSeqJibakuIndex = fightSeqJibakuCount;
    } else {
        candidate = 0;
        defender = 0;
        while (fightSeqJibakuIndex < fightSeqJibakuCount) {
            candidate = fightFloor_GetFightOutPokemonFromDefaultSortData(fightSeqJibakuIndex);
            if (candidate != 0 && fightOutPokemonCheckFightOut(candidate) != 0 && target != candidate &&
                fightOutPokemonIsAlly(target, candidate) != 1) {
                action = fightOutPokemon_GetFightActionBuffPtr(candidate);
                if (action != 0 && fightActionCheckValid(action) != 0 &&
                    fightActionGetKindDataId(action) == FIGHT_ACTION_KIND_FIGHT_OUT_POKEMON_WAZA) {
                    waza = fightOutPokemon_GetFightWazaPtr(candidate);
                    if (fightOutPokemon_GetUseWazaDataId(candidate) == WAZA_DATA_ID_PURSUIT &&
                        targetId == fightWaza_GetTargetDataId(waza) &&
                        fightOutPokemonIsJoutaiDataId(candidate, JOUTAI_SLEEP) != 1 &&
                        fightOutPokemonIsJoutaiDataId(candidate, JOUTAI_FREEZE) != 1 &&
                        fightOutPokemon_GetNamakeFlag(candidate) != 1) {
                        defender = candidate;
                        break;
                    }
                }
            }
            fightSeqJibakuIndex++;
        }
        if (defender != 0) {
            fightFloor_SetDefensePokemonPtr(0, defender);
            UserWork[FIGHT_SEQ_WORK_WAZA_EFFECT_VARIATION] = 1;
            ServerStatusFlag &= ~SEQ_ATTACK_MESSAGE_SHOWN;
            fightOutPokemon_SetFightActionFlag(candidate, 1);
            fightSeq_NextWazaSeq(5);
            return;
        }
    }
    fightSeq_JumpWazaSeq(*(u8 **)(sequence + 1));
}


extern "C" void WS_MAGNITUDE(void)
{
    u8 magnitude;
    FIGHT_WAZA *waza;
    u16 iryoku;
    u16 random;
    u8 roll;

    fightSeq_GetWazaSeq();
    waza = fightOutPokemon_GetFightWazaPtr((FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0));
    random = HSD_Rand();
    roll = random % 100;
    if (roll < 5) {
        iryoku = 10;
        magnitude = 4;
    } else if (roll < 15) {
        iryoku = 30;
        magnitude = 5;
    } else if (roll < 35) {
        iryoku = 50;
        magnitude = 6;
    } else if (roll < 65) {
        iryoku = 70;
        magnitude = 7;
    } else if (roll < 85) {
        iryoku = 90;
        magnitude = 8;
    } else if (roll < 95) {
        iryoku = 110;
        magnitude = 9;
    } else {
        iryoku = 150;
        magnitude = 10;
    }
    fightWaza_SetIryoku(waza, iryoku);
    fightMsgctrlSetValue(FIGHT_MSG_SLOT_MAGNITUDE, magnitude);
    fightSeq_NextWazaSeq(1);
}


extern "C" void WS_SHINPINOMAMORI(void)
{
    FightOutPokemon *attacker;
    FIGHT_SIDE *side;

    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, attacker);
    if (fightSideCheckWriteJoutaiDataId(side, JOUTAI_SAFEGUARD) != JOUTAI_WRITE_ACCEPT) {
        fightFloor_SetAttackPokemonFightWazaJoutaiDataId(0, JOUTAI_MOVE_RESULT_MISSED);
        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = 0;
    } else {
        fightSideWriteJoutaiDataId(side, JOUTAI_SAFEGUARD, 0);
        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = 5;
    }
    fightSeq_NextWazaSeq(1);
}


extern "C" void WS_PRESENT(void)
{
    FightOutPokemon *defender;
    FIGHT_WAZA *waza;
    u8 roll;

    fightSeq_GetWazaSeq();
    waza = fightOutPokemon_GetFightWazaPtr((FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0));
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    roll = HSD_Rand();
    if (roll < 102) {
        fightWaza_SetIryoku(waza, 40);
    } else if (roll < 178) {
        fightWaza_SetIryoku(waza, 80);
    } else if (roll < 204) {
        fightWaza_SetIryoku(waza, 120);
    } else {
        fightWaza_SetDamage(waza, -fightOutPokemonMaxHpWaruValue(defender, 4));
    }
    if (roll < 204) {
        fightSeq_JumpWazaSeq(fightSeqPresentDamageWazaSeq);
    } else if (fightOutPokemonIsHpMantan(defender) == 1) {
        fightSeq_JumpWazaSeq(fightSeqPresentFullHpWazaSeq);
    } else {
        fightWazaInitJoutaiDataId(waza, JOUTAI_MOVE_RESULT_NO_EFFECT);
        fightSeq_JumpWazaSeq(fightSeqPresentHealWazaSeq);
    }
}


extern "C" void WS_NATSUKI(void)
{
    FightOutPokemon *attacker;
    FIGHT_WAZA *waza;
    Pokemon *pokemon;
    u16 sequenceId;
    u16 friendship;
    u16 iryoku;

    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    pokemon = fightOutPokemonGetPokemonPtr(attacker);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    sequenceId = wazaDB_GetSeqId(fightOutPokemon_GetUseWazaDataId(attacker));
    friendship = pokemon_GetFriend(pokemon);
    if (sequenceId == WAZA_SEQUENCE_ID_RETURN) {
        iryoku = fightSeqGetOngaesiIryoku(friendship);
    } else {
        iryoku = fightSeqGetYatuatariIryoku(friendship);
    }
    fightWaza_SetIryoku(waza, iryoku);
    fightSeq_NextWazaSeq(1);
}


extern "C" u16 fightSeqGetYatuatariIryoku(u16 friendship)
{
    return (255 - friendship) * 10 / 25;
}


extern "C" u16 fightSeqGetOngaesiIryoku(u16 friendship)
{
    return friendship * 10 / 25;
}


extern "C" void WS_RENZOKUGIRI(void)
{
    FightOutPokemon *attacker;
    FIGHT_WAZA *waza;
    u16 move;
    s16 count;
    u32 power;
    int i;

    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    move = fightOutPokemon_GetUseWazaDataId(attacker);
    if (fightWazaIsHit(waza) == 0) {
        if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_FURY_CUTTER) == 1) {
            fightOutPokemonInitJoutaiDataId(attacker, JOUTAI_FURY_CUTTER);
        }
        fightSeq_JumpWazaSeq(fightSeqContinueMoveMissWazaSeq);
        return;
    }
    if (fightOutPokemonCheckWriteJoutaiDataId(attacker, JOUTAI_FURY_CUTTER) == JOUTAI_WRITE_ACCEPT) {
        fightOutPokemonWriteJoutaiDataId(attacker, JOUTAI_FURY_CUTTER, 0);
    }
    count = fightOutPokemonGetCountAsJoutaiDataId(attacker, JOUTAI_FURY_CUTTER);
    power = (u16)wazaDB_GetIryoku(move);
    for (i = 1; i < count; i++) {
        power *= 2;
    }
    fightWaza_SetIryoku(waza, power);
    fightSeq_NextWazaSeq(1);
}


extern "C" void WS_IBARU(void)
{
    u8 *sequence;
    u8 statusKind;
    FightOutPokemon *defender;
    u16 statusId;
    s8 stage;

    sequence = fightSeq_GetWazaSeq();
    statusKind = sequence[1];
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    statusId = fightSeqCondChgActTypeToPokemonStatusId(statusKind);
    stage = pokemonGetStatus(defender, 0, statusId, 0);
    if (fightOutPokemonIsJoutaiDataId(defender, JOUTAI_CONFUSION) == 1 && stage >= FIGHT_STAT_STAGE_LIMIT) {
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + 2));
    } else {
        fightSeq_NextWazaSeq(6);
    }
}


extern "C" void WS_KOROGARU(void)
{
    s32 maxCount;
    FightOutPokemon *attacker;
    FIGHT_WAZA *waza;
    FIGHT_WAZA *keepWaza;
    u16 move;
    s16 count;
    u16 power;
    u16 i;

    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    keepWaza = fightOutPokemon_GetKeepFightWazaPtr(attacker);
    move = fightOutPokemon_GetUseWazaDataId(attacker);
    if (fightWazaIsHit(waza) == 0) {
        fightOutPokemonInitJoutaiKeep(attacker);
        fightSeq_JumpWazaSeq(fightSeqContinueMoveMissWazaSeq);
        return;
    }
    if (fightOutPokemonCheckWriteJoutaiDataId(attacker, JOUTAI_ROLLOUT) == JOUTAI_WRITE_ACCEPT) {
        fightOutPokemonWriteJoutaiDataId(attacker, JOUTAI_ROLLOUT, 0);
        if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_CONTINUING_MOVE) == 0) {
            fightOutPokemonWriteJoutaiDataId(attacker, JOUTAI_CONTINUING_MOVE, 0);
            fightWazaBiosCopy(keepWaza, waza);
        }
    }
    count = 1;
    if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_ROLLOUT) == 1) {
        maxCount = joutaiDataBiosGetMaxCount(JOUTAI_ROLLOUT);
        count = fightOutPokemonGetCountAsJoutaiDataId(attacker, JOUTAI_ROLLOUT);
        if (count == maxCount) {
            fightOutPokemonInitJoutaiDataId(attacker, JOUTAI_ROLLOUT);
            fightOutPokemonInitJoutaiDataId(attacker, JOUTAI_CONTINUING_MOVE);
        }
    }
    power = wazaDB_GetIryoku(move);
    for (i = 1; i < count; i++) {
        power *= 2;
    }
    fightWaza_SetIryoku(waza, power);
    if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_DEFENSE_CURL) == 1) {
        power = fightWaza_GetIryoku(waza);
        fightWaza_SetIryoku(waza, power * 2);
    }
    fightSeq_NextWazaSeq(1);
}


u8 _fightSeqWsHorobinoutaSub(void *pokemon, u16 index, void *arg);

extern "C" void WS_HOROBINOUTA(void)
{
    s32 affectedCount = 0;
    u8 *sequence;
    FightOutPokemon *attacker;
    u16 move;
    FightOutPokemon *defender;

    sequence = fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    move = fightOutPokemon_GetUseWazaDataId(attacker);
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    if (fightSeqRegulationCheck(move, attacker, defender) == 1) {
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + 1));
        return;
    }
    fightFloorLoopValidFightOutPokemon(0, _fightSeqWsHorobinoutaSub, &affectedCount, 0);
    fightSeqPressurePpdecCheckHorobinouta(attacker);
    if (affectedCount == 0) {
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + 1));
    } else {
        fightSeq_NextWazaSeq(5);
    }
}


u8 _fightSeqWsHorobinoutaSub(void *pokemon, u16 index, void *arg)
{
    FightOutPokemon *target = (FightOutPokemon *)pokemon;
    s32 *affectedCount = (s32 *)arg;
    u16 ability;

    if (fightOutPokemonCheckFightOut(target) == 0) {
        return 1;
    }
    ability = fightOutPokemonGetTokuseiDataId(target);
    if (fightOutPokemonCheckWriteJoutaiDataId(target, JOUTAI_PERISH_SONG) != JOUTAI_WRITE_ACCEPT || ability == TOKUSEI_DATA_ID_SOUNDPROOF) {
        return 1;
    }
    fightOutPokemonWriteJoutaiDataId(target, JOUTAI_PERISH_SONG, 0);
    (*affectedCount)++;
    return 1;
}


extern "C" void WS_MIYABURU(void)
{
    FightOutPokemon *defender;

    fightSeq_GetWazaSeq();
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    if (fightOutPokemonCheckWriteJoutaiDataId(defender, JOUTAI_FORESIGHT) == JOUTAI_WRITE_ACCEPT) {
        fightOutPokemonWriteJoutaiDataId(defender, JOUTAI_FORESIGHT, 0);
    }
    fightSeq_NextWazaSeq(1);
}


extern "C" void WS_MAKIBISHI(void)
{
    u8 *sequence;
    FightOutPokemon *attacker;
    FIGHT_SIDE *side;

    sequence = fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OPPOSING_SIDE, attacker);
    if (fightSideCheckWriteJoutaiDataId(side, JOUTAI_SPIKES) != JOUTAI_WRITE_ACCEPT ||
        fightSideGetSpikesCount(side) == joutaiDataBiosGetMaxCount(JOUTAI_SPIKES)) {
        fightOutPokemon_SetNoPressureFlag(attacker, 1);
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + 1));
    } else {
        fightSideWriteJoutaiDataId(side, JOUTAI_SPIKES, 0);
        fightSeq_NextWazaSeq(5);
    }
}


extern "C" void WS_NOROI(void)
{
    u8 *sequence;
    FightOutPokemon *attacker;
    FightOutPokemon *defender;
    FIGHT_WAZA *waza;

    sequence = fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    if (fightOutPokemonCheckWriteJoutaiDataId(defender, JOUTAI_CURSE) != JOUTAI_WRITE_ACCEPT) {
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + 1));
    } else {
        fightOutPokemonWriteJoutaiDataId(defender, JOUTAI_CURSE, 0);
        fightWaza_SetDamage(waza, fightOutPokemonMaxHpWaruValue(attacker, 2));
        fightSeq_NextWazaSeq(5);
    }
}


extern "C" void WS_IYASHINOSUZU(void)
{
    u16 move;
    FightOutPokemon *attacker;
    FightOutPokemon *partner;
    u32 trainerNum;
    FIGHT_SIDE *side;
    FightPokemon *fightPokemon;
    u32 i;
    u32 j;
    FIGHT_TRAINER *trainer;
    Pokemon *pokemon;
    Hero *hero;

    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    move = fightOutPokemon_GetUseWazaDataId(attacker);
    partner = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OTHER_POKEMON_ON_SIDE, attacker);
    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, attacker);
    trainerNum = fightFloor_GetFightTypeTrainerNum(0);
    if (move == WAZA_DATA_ID_HEAL_BELL) {
        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = 0;
        if (fightOutPokemonGetTokuseiDataId(attacker) != TOKUSEI_DATA_ID_SOUNDPROOF) {
            pokemon = fightOutPokemonGetPokemonPtr(attacker);
            pokemonInitJoutai(pokemon);
            fightOutPokemonResetSeqStatus(attacker, 0);
            fightOutPokemonInitJoutaiDataId(attacker, JOUTAI_AKUMU);
            fightSeqCheckSetHensinBuffToMotoPokemon(attacker, POKEMON_STATUS_CONDITION);
        } else {
            fightSeqWazaWork[SEQ_MULTIPLE_STATUS] |= HEAL_BELL_ATTACKER_SOUNDPROOF;
        }
        if (partner != NULL && fightOutPokemonCheckValid(partner) == 1) {
            fightFloor_SetAppointPokemonPtr(0, partner);
            if (fightOutPokemonGetTokuseiDataId(partner) != TOKUSEI_DATA_ID_SOUNDPROOF) {
                pokemon = fightOutPokemonGetPokemonPtr(partner);
                pokemonInitJoutai(pokemon);
                fightOutPokemonResetSeqStatus(partner, 0);
                fightOutPokemonInitJoutaiDataId(partner, JOUTAI_AKUMU);
                fightSeqCheckSetHensinBuffToMotoPokemon(partner, POKEMON_STATUS_CONDITION);
            } else {
                fightSeqWazaWork[SEQ_MULTIPLE_STATUS] |= HEAL_BELL_PARTNER_SOUNDPROOF;
            }
        }
        for (i = 0; i < trainerNum; i++) {
            trainer = fightSideGetValidFightTrainerPtr(side, i);
            if (trainer != NULL) {
                hero = fightTrainer_GetHeroPtr(trainer);
                for (j = 0; j < TEMOTI_POKEMON_MAX; j++) {
                    fightPokemon = fightTrainerCheckTemotiPokemonFightEntry(
                        trainer, (Pokemon *)heroGetStatus(hero, HERO_STATUS_POKEMON, j));
                    if (fightPokemon != NULL && fightPokemonCheckValid(fightPokemon)) {
                        pokemon = fightPokemonGetPokemonPtr(fightPokemon);
                        if (pokemonGetTokuseiDataId(pokemon) != TOKUSEI_DATA_ID_SOUNDPROOF) {
                            pokemonInitJoutai(pokemon);
                        }
                    }
                }
            }
        }
    } else {
        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = HEAL_BELL_AROMATHERAPY;
        pokemon = fightOutPokemonGetPokemonPtr(attacker);
        pokemonInitJoutai(pokemon);
        fightOutPokemonInitJoutaiDataId(attacker, JOUTAI_AKUMU);
        fightSeqCheckSetHensinBuffToMotoPokemon(attacker, POKEMON_STATUS_CONDITION);
        if (partner != NULL && fightOutPokemonCheckValid(partner) == 1) {
            fightFloor_SetAppointPokemonPtr(0, partner);
            pokemon = fightOutPokemonGetPokemonPtr(partner);
            pokemonInitJoutai(pokemon);
            fightOutPokemonResetSeqStatus(partner, 0);
            fightOutPokemonInitJoutaiDataId(partner, JOUTAI_AKUMU);
            fightSeqCheckSetHensinBuffToMotoPokemon(partner, POKEMON_STATUS_CONDITION);
        }
        for (i = 0; i < trainerNum; i++) {
            trainer = fightSideGetValidFightTrainerPtr(side, i);
            if (trainer != NULL) {
                hero = fightTrainer_GetHeroPtr(trainer);
                for (j = 0; j < TEMOTI_POKEMON_MAX; j++) {
                    fightPokemon = fightTrainerCheckTemotiPokemonFightEntry(
                        trainer, (Pokemon *)heroGetStatus(hero, HERO_STATUS_POKEMON, j));
                    if (fightPokemon != NULL && fightPokemonCheckValid(fightPokemon)) {
                        pokemon = fightPokemonGetPokemonPtr(fightPokemon);
                        pokemonInitJoutai(pokemon);
                    }
                }
            }
        }
    }
    fightSeq_NextWazaSeq(1);
}

extern "C" void WS_URAMI(void)
{
    const s32 minPpLoss = 2;
    const s32 ppLossRange = 4;
    u8 *sequence;
    FightOutPokemon *defender;
    Pokemon *pokemon;
    u16 move;
    u8 wazaSlot;
    u8 pp;
    u8 ppLoss;

    sequence = fightSeq_GetWazaSeq();
    fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    pokemon = fightOutPokemonGetPokemonPtr(defender);
    move = fightOutPokemon_GetLastSelectWazaDataId(defender);
    if (move != WAZA_DATA_ID_NONE && move != WAZA_DATA_ID_SHADOW_SPECIAL && move != WAZA_DATA_ID_INVALID
        && wazaCheckDarkWaza(move) == 0) {
        pp = 0;
        for (wazaSlot = 0; wazaSlot < POKEMON_WAZA_COUNT; wazaSlot++) {
            if (pokemonWazaCheckValid(pokemon, wazaSlot)
                && pokemon_GetPokemonWazaDataId(pokemon, wazaSlot) == move) {
                pp = pokemon_GetPokemonWazaPp(pokemon, wazaSlot);
                break;
            }
        }
        if (wazaSlot >= POKEMON_WAZA_COUNT) {
            fightSeq_JumpWazaSeq(*(u8 **)(sequence + FIGHT_WAZA_SEQ_OPCODE_SIZE));
            return;
        }
        if (pp < minPpLoss) {
            fightSeq_JumpWazaSeq(*(u8 **)(sequence + FIGHT_WAZA_SEQ_OPCODE_SIZE));
            return;
        }
        ppLoss = (u16)HSD_Rand() % ppLossRange + minPpLoss;
        if (pp < ppLoss) {
            ppLoss = pp;
        }
        fightMsgctrlSetValue(MSGCTRL_VALUE_EV_STRING_0,
                             (unsigned long)GSmsgGetStringPtr(wazaDB_GetName(move)));
        fightMsgctrlSetValue(MSGCTRL_VALUE_DIGIT, ppLoss);
        pp -= ppLoss;
        pokemon_SetPokemonWazaPp(pokemon, wazaSlot, pp);
        fightSeqPpdecMonomane(defender, wazaSlot, FIGHT_HENSIN_COPY_TO_ORIGINAL);
        if (pp == 0) {
            fightOutPokemonInitJoutaiKeep(defender);
        }
        fightSeq_NextWazaSeq(FIGHT_WAZA_SEQ_BRANCH_SIZE);
        return;
    }
    fightSeq_JumpWazaSeq(*(u8 **)(sequence + FIGHT_WAZA_SEQ_OPCODE_SIZE));
}


extern "C" void WS_JITABATA(void)
{
    FightOutPokemon *attacker;
    FIGHT_WAZA *waza;
    Pokemon *pokemon;
    u16 hp;
    u16 maxHp;
    u16 iryoku;

    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    pokemon = fightOutPokemonGetPokemonPtr(attacker);
    hp = pokemon_GetHp(pokemon);
    maxHp = pokemon_GetMaxHp(pokemon);
    iryoku = fightSeqGetJitabataIryoku(hp, maxHp);
    fightWaza_SetIryoku(waza, (u8)iryoku);
    fightSeq_NextWazaSeq(FIGHT_WAZA_SEQ_OPCODE_SIZE);
}




u8 fightSeqGetNumDotto(u16 nowHp, u16 maxHp, u8 dottoMax);


u16 fightSeqGetJitabataIryoku(u16 nowHp, u16 maxHp)
{
    const u8 hpScale = 48;
    const s32 rowSize = 2;
    const s32 rowCount = 6;
    const s32 powerOffset = 1;
    u8 hpDots;
    s32 rowOffset;

    hpDots = fightSeqGetNumDotto(nowHp, maxHp, hpScale);
    for (rowOffset = 0; rowOffset < rowCount * rowSize; rowOffset += rowSize) {
        if (hpDots <= JitabataTbl[rowOffset]) {
            break;
        }
    }
    return JitabataTbl[rowOffset + powerOffset];
}


u8 fightSeqGetNumDotto(u16 nowHp, u16 maxHp, u8 dottoMax)
{
    u8 dotto;

    dotto = (nowHp * dottoMax) / maxHp;
    if (dotto == 0 && nowHp != 0) {
        return 1;
    }
    return dotto;
}


extern "C" void WS_MICHIDURE_CHECK(void)
{
    fightSeq_GetWazaSeq();
    fightSeqMichidureCheckAct();
    fightSeq_NextWazaSeq(FIGHT_WAZA_SEQ_OPCODE_SIZE);
}


void fightSeqMichidureCheckAct(void)
{
    FightOutPokemon *attacker;
    FightOutPokemon *defender;
    FIGHT_SIDE *attackerSide;
    FIGHT_SIDE *defenderSide;

    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    attackerSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, attacker);
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    defenderSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    if (fightOutPokemonIsJoutaiDataId(defender, JOUTAI_DESTINY_BOND) == 1
        && attackerSide != defenderSide
        && (ServerStatusFlag & FIGHT_SEQ_FLAG_MICHIDURE_CHECK) == 0) {
        ServerStatusFlag |= FIGHT_SEQ_FLAG_FAINT_PENDING;
    }
}


extern "C" void WS_MICHIDURE(void)
{
    u8 *sequence;
    FightOutPokemon *attacker;
    FightOutPokemon *defender;
    u16 move;

    sequence = fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    move = fightOutPokemon_GetUseWazaDataId(attacker);
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    if (fightSeqRegulationCheck(move, attacker, defender) == 1) {
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + FIGHT_WAZA_SEQ_OPCODE_SIZE));
        return;
    }
    if (fightOutPokemonCheckWriteJoutaiDataId(attacker, JOUTAI_DESTINY_BOND) == JOUTAI_WRITE_ACCEPT) {
        fightOutPokemonWriteJoutaiDataId(attacker, JOUTAI_DESTINY_BOND, 0);
    }
    fightSeq_NextWazaSeq(FIGHT_WAZA_SEQ_BRANCH_SIZE);
}


extern "C" void WS_NEGOTO(void)
{
    u8 *sequence;
    u16 fightType;
    FightOutPokemon *attacker;
    u8 count;
    s16 wazaBanme;
    FIGHT_WAZA *waza;
    Pokemon *pokemon;
    u8 slot;
    u8 useResult;
    s16 candidates[POKEMON_WAZA_COUNT];
    u16 move;
    FightOutPokemon *defender;

    fightType = fightFloor_GetFightType(0);
    sequence = fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    pokemon = fightOutPokemonGetPokemonPtr(attacker);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    for (slot = 0; slot < POKEMON_WAZA_COUNT; slot++) {
        candidates[slot] = POKEMON_WAZA_SLOT_NONE;
    }
    count = 0;
    for (wazaBanme = 0; wazaBanme < POKEMON_WAZA_COUNT; wazaBanme++) {
        if (!pokemonWazaCheckValid(pokemon, wazaBanme)) {
            continue;
        }
        useResult = fightOutPokemonCheckCanOutOkWazaBanme(attacker, wazaBanme, FIGHT_WAZA_CHECK_NO_RESET, NULL);
        if (useResult == FIGHT_WAZA_USE_ALLOWED || useResult == FIGHT_WAZA_USE_SLOT_UNAVAILABLE) {
            move = pokemon_GetPokemonWazaDataId(pokemon, wazaBanme);
            if (move == WAZA_DATA_ID_NONE || move == WAZA_DATA_ID_SHADOW_SPECIAL || move == WAZA_DATA_ID_NORMAL_END
                || fightSeqRendouWazaCheck(move) != 0 || move == WAZA_DATA_ID_FOCUS_PUNCH
                || move == WAZA_DATA_ID_UPROAR || fightSeqTameWazaCheck(move) != 0) {
                continue;
            }
            candidates[count] = wazaBanme;
            count++;
        }
    }
    if (count == 0) {
next_waza_seq:
        fightSeq_NextWazaSeq(FIGHT_WAZA_SEQ_BRANCH_SIZE);
        return;
    }
    slot = (u16)HSD_Rand() % count;
    wazaBanme = candidates[slot];
    if (wazaBanme < 0) {
        goto next_waza_seq;
    }
    move = pokemon_GetPokemonWazaDataId(pokemon, wazaBanme);
    if (move == WAZA_DATA_ID_NONE || move == WAZA_DATA_ID_SHADOW_SPECIAL || move == WAZA_DATA_ID_NORMAL_END) {
        goto next_waza_seq;
    }
    PushWazaNo = move;
    fightWaza_SetWazaBanme(waza, wazaBanme);
    ServerStatusFlag &= ~SEQ_ATTACK_MESSAGE_SHOWN;
    defender = fightSeqSelectDefensePokemonPtr(attacker, PushWazaNo, fightType, NULL,
        FIGHT_WAZA_TARGET_SELECT, FIGHT_WAZA_TARGET_CHECK_REDIRECT, FIGHT_WAZA_RANGE_DEFAULT);
    fightFloor_SetDefPokemonAndAtkFightWazaTargetId(0, defender);
    fightSeq_JumpWazaSeq(*(u8 **)(sequence + FIGHT_WAZA_SEQ_OPCODE_SIZE));
}


s32 fightSeqTameWazaTurnCheck(FightOutPokemon *pokemon, u16 wazaDataId)
{
    u16 sequenceId;

    sequenceId = wazaDB_GetSeqId(wazaDataId);
    if (sequenceId == WAZA_SEQUENCE_ID_SOLAR_BEAM) {
        if (fightFloorGetNowTenkouDataId(NULL, 0) == FIGHT_WEATHER_SUNLIGHT) {
            return FIGHT_TAME_WAZA_ATTACK_TURN;
        }
    }
    if (sequenceId == WAZA_SEQUENCE_ID_SKULL_BASH || sequenceId == WAZA_SEQUENCE_ID_RAZOR_WIND
        || sequenceId == WAZA_SEQUENCE_ID_SKY_ATTACK || sequenceId == WAZA_SEQUENCE_ID_SOLAR_BEAM
        || sequenceId == WAZA_SEQUENCE_ID_SEMI_INVULNERABLE || sequenceId == WAZA_SEQUENCE_ID_BIDE) {
        if (ServerStatusFlag & FIGHT_SEQ_FLAG_TAME_WAZA_TURN) {
            return FIGHT_TAME_WAZA_CHARGE_TURN;
        }
        return FIGHT_TAME_WAZA_ATTACK_TURN;
    }
    return FIGHT_TAME_WAZA_ATTACK_TURN;
}


u8 fightSeqRendouWazaCheck(u16 wazaDataId)
{
    if (wazaDataId == WAZA_DATA_ID_NONE || wazaDataId == WAZA_DATA_ID_SHADOW_SPECIAL
        || wazaDataId == WAZA_DATA_ID_SLEEP_TALK || wazaDataId == WAZA_DATA_ID_ASSIST
        || wazaDataId == WAZA_DATA_ID_MIRROR_MOVE || wazaDataId == WAZA_DATA_ID_METRONOME) {
        return 1;
    }
    return 0;
}


u8 fightSeqTameWazaCheck(u16 waza)
{
    u16 sequenceId;

    sequenceId = wazaDB_GetSeqId(waza);
    if (sequenceId == WAZA_SEQUENCE_ID_SKULL_BASH || sequenceId == WAZA_SEQUENCE_ID_RAZOR_WIND
        || sequenceId == WAZA_SEQUENCE_ID_SKY_ATTACK || sequenceId == WAZA_SEQUENCE_ID_SOLAR_BEAM
        || sequenceId == WAZA_SEQUENCE_ID_SEMI_INVULNERABLE || sequenceId == WAZA_SEQUENCE_ID_BIDE) {
        return 1;
    }
    return 0;
}


extern "C" void WS_SKETCH(void)
{
    u8 *sequence;
    FightOutPokemon *attacker;
    FIGHT_WAZA *waza;
    FightPokemon *currentFightPokemon;
    FightPokemon *originalFightPokemon;
    Pokemon *originalPokemon;
    Pokemon *currentPokemon;
    u16 move;
    s8 wazaBanme;

    sequence = fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    move = fightOutPokemon_GetSketchWazaDataId(
        (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0));
    fightWaza_SetMotoWazaDataId(waza, WAZA_DATA_ID_INVALID);
    if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_HENSHIN) == 1
        || fightSeqIsSketchNgWazaDataId(move) == 1) {
jump_waza_seq:
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + FIGHT_WAZA_SEQ_OPCODE_SIZE));
    } else {
        originalFightPokemon = fightOutPokemon_GetMotoFightPokemonPtr(attacker);
        currentFightPokemon = fightOutPokemon_GetFightPokemonPtr(attacker);
        originalPokemon = fightPokemonGetPokemonPtr(originalFightPokemon);
        currentPokemon = fightPokemonGetPokemonPtr(currentFightPokemon);
        if (pokemonSearchWazaDataId(originalPokemon, move) >= 0) {
            goto jump_waza_seq;
        }
        wazaBanme = fightWaza_GetWazaBanme(waza);
        if (wazaBanme < 0) {
            goto jump_waza_seq;
        }
        pokemonWazaCreate(originalPokemon, wazaBanme, move);
        if (fightOutPokemonIsUseHensinBuff(attacker) == 1) {
            pokemonWazaCreate(currentPokemon, wazaBanme, move);
        }
        fightMsgctrlSetValue(MSGCTRL_VALUE_EV_STRING_0,
                             (unsigned long)GSmsgGetStringPtr(wazaDB_GetName(move)));
        fightSeq_NextWazaSeq(FIGHT_WAZA_SEQ_BRANCH_SIZE);
    }
}


u8 fightSeqIsSketchNgWazaDataId(u16 wazaDataId)
{
    if (wazaDataId == WAZA_DATA_ID_STRUGGLE || wazaCheckDarkWaza(wazaDataId) == 1
        || wazaDataId == WAZA_DATA_ID_SKETCH || wazaDataId == WAZA_DATA_ID_INVALID
        || wazaDataId == WAZA_DATA_ID_NONE || wazaDataId == WAZA_DATA_ID_SHADOW_SPECIAL) {
        return 1;
    }
    return 0;
}


extern "C" void WS_LOCKON(void)
{
    FightOutPokemon *attacker;
    FightOutPokemon *defender;
    u16 targetId;

    fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    targetId = fightTargetGetTragetPtrToRelativeHostSideFightTargetId(attacker, fightFloor_GetFightType(0));
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    if (fightOutPokemonCheckWriteJoutaiDataId(defender, JOUTAI_LOCK_ON) == JOUTAI_WRITE_ACCEPT) {
        fightOutPokemonWriteJoutaiDataId(defender, JOUTAI_LOCK_ON, targetId);
    }
    fightSeq_NextWazaSeq(FIGHT_WAZA_SEQ_OPCODE_SIZE);
}


extern "C" void WS_TEXTURE2(void)
{
    u16 fightType;
    u8 *sequence;
    FightOutPokemon *attacker;
    u16 move;
    u16 zokusei;
    FightOutPokemon *lastMoveSource;
    s32 teikouZokuseiAry[ZOKUSEI_DATA_ID_COUNT];
    u16 count;
    u16 index;
    u16 newZokusei;
    u16 i;

    fightType = fightFloor_GetFightType(0);
    sequence = fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    fightOutPokemon_GetFightWazaPtr(attacker);
    move = fightOutPokemon_GetHitWazaDataId(attacker);
    fightOutPokemon_GetDamageAtkValue(attacker);
    fightOutPokemon_GetDamageSpeValue(attacker);
    zokusei = fightOutPokemon_GetHitWazaZokuseiDataId(attacker);
    lastMoveSource = (FightOutPokemon *)fightTargetGetRelativeHostSideFightTargetIdToTragetPtr(
        fightOutPokemon_GetLastReceiveWazaTargetDataId(attacker), fightType);
    if (move == WAZA_DATA_ID_NONE || move == WAZA_DATA_ID_SHADOW_SPECIAL || move == WAZA_DATA_ID_INVALID
        || wazaCheckDarkWaza(move) == 1) {
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + FIGHT_WAZA_SEQ_OPCODE_SIZE));
        return;
    }
    if (lastMoveSource != NULL && fightSeqTameWazaCheck(move)
        && fightOutPokemonIsJoutaiDataId(lastMoveSource, JOUTAI_CONTINUING_MOVE) == 1) {
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + FIGHT_WAZA_SEQ_OPCODE_SIZE));
        return;
    }
    count = fightOutPokemonGetTeikouZokuseiDataIdAry(attacker, zokusei, teikouZokuseiAry);
    if (count == 0) {
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + FIGHT_WAZA_SEQ_OPCODE_SIZE));
        return;
    }
    index = (u16)HSD_Rand() % count;
    if (teikouZokuseiAry[index] < 0) {
        fightSeq_JumpWazaSeq(*(u8 **)(sequence + FIGHT_WAZA_SEQ_OPCODE_SIZE));
        return;
    }
    newZokusei = teikouZokuseiAry[index];
    for (i = 0; i < FIGHT_OUT_POKEMON_ZOKUSEI_MAX; i++) {
        fightOutPokemonSetZokuseiDataId(attacker, i, newZokusei);
    }
    fightMsgctrlSetValue(MSGCTRL_VALUE_EV_STRING_0,
                         (unsigned long)GSmsgGetStringPtr(zokuseiBiosGetName(newZokusei)));
    fightSeq_NextWazaSeq(FIGHT_WAZA_SEQ_BRANCH_SIZE);
}


extern "C" void WS_ITAMIWAKE(void)
{
    u8 *sequence;
    FightOutPokemon *attacker;
    FightOutPokemon *defender;
    FIGHT_WAZA *waza;
    s32 attackerHp;
    s32 defenderHp;
    s32 sharedHp;

    sequence = fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    attackerHp = pokemon_GetHp(fightOutPokemonGetPokemonPtr(attacker));
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    defenderHp = pokemon_GetHp(fightOutPokemonGetPokemonPtr(defender));
    if (fightOutPokemonIsJoutaiDataId(defender, JOUTAI_SUBSTITUTE) == 0) {
        sharedHp = (attackerHp + defenderHp) / 2;
        WazaDamage = defenderHp - sharedHp;
        fightWaza_SetDamage(waza, attackerHp - sharedHp);
        fightOutPokemon_SetKaigaraDamageValue(defender, FIGHT_OUT_POKEMON_KAIGARA_DAMAGE_INVALID);
        fightSeq_NextWazaSeq(FIGHT_WAZA_SEQ_BRANCH_SIZE);
        return;
    }
    fightSeq_JumpWazaSeq(*(u8 **)(sequence + FIGHT_WAZA_SEQ_OPCODE_SIZE));
}


extern "C" void WS_ENCORE(void)
{
    u8 *sequence;
    FightOutPokemon *defender;
    Pokemon *pokemon;
    u16 move;
    s8 wazaBanme;
    u8 pp;
    u16 wazaDataId;

    sequence = fightSeq_GetWazaSeq();
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    pokemon = fightOutPokemonGetPokemonPtr(defender);
    move = fightOutPokemon_GetLastSelectWazaDataId(defender);
    wazaBanme = pokemonSearchWazaDataId(pokemon, move);
    if (wazaBanme < 0) {
        pp = 0;
    } else {
        pp = pokemon_GetPokemonWazaPp(pokemon, wazaBanme);
    }
    if (fightSeqIsEncoreNgWazaDataId(move) == 1) {
        pp = 0;
        wazaBanme = POKEMON_WAZA_SLOT_NONE;
    }
    if (fightOutPokemonCheckWriteJoutaiDataId(defender, JOUTAI_ENCORE) == JOUTAI_WRITE_ACCEPT
        && wazaBanme >= 0 && pp != 0) {
        fightOutPokemonWriteJoutaiDataId(defender, JOUTAI_ENCORE, 0);
        wazaDataId = pokemon_GetPokemonWazaDataId(pokemon, wazaBanme);
        fightOutPokemonSetIdBuffJoutaiDataId(defender, JOUTAI_ENCORE, wazaDataId);
        fightOutPokemonSetBuffJoutaiDataId(defender, JOUTAI_ENCORE, wazaBanme);
        fightSeq_NextWazaSeq(FIGHT_WAZA_SEQ_BRANCH_SIZE);
        return;
    }
    fightSeq_JumpWazaSeq(*(u8 **)(sequence + FIGHT_WAZA_SEQ_OPCODE_SIZE));
}


u8 fightSeqIsEncoreNgWazaDataId(u16 wazaDataId)
{
    if (wazaDataId == WAZA_DATA_ID_STRUGGLE || wazaDataId == WAZA_DATA_ID_ENCORE
        || wazaDataId == WAZA_DATA_ID_MIRROR_MOVE || wazaDataId == WAZA_DATA_ID_INVALID) {
        return 1;
    }
    return 0;
}


extern "C" void WS_KANASHIBARI(void)
{
    u8 *sequence;
    FightOutPokemon *defender;
    Pokemon *pokemon;
    u16 move;
    s8 wazaBanme;
    u8 pp;
    u16 wazaDataId;

    sequence = fightSeq_GetWazaSeq();
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    pokemon = fightOutPokemonGetPokemonPtr(defender);
    move = fightOutPokemon_GetLastSelectWazaDataId(defender);
    wazaBanme = pokemonSearchWazaDataId(pokemon, move);
    if (wazaBanme < 0) {
        pp = 0;
    } else {
        pp = pokemon_GetPokemonWazaPp(pokemon, wazaBanme);
    }
    if (fightOutPokemonCheckWriteJoutaiDataId(defender, JOUTAI_DISABLE) == JOUTAI_WRITE_ACCEPT
        && wazaBanme >= 0 && pp != 0) {
        wazaDataId = pokemon_GetPokemonWazaDataId(pokemon, wazaBanme);
        fightMsgctrlSetValue(MSGCTRL_VALUE_EV_STRING_0,
                             (unsigned long)GSmsgGetStringPtr(wazaDB_GetName(wazaDataId)));
        fightOutPokemonWriteJoutaiDataId(defender, JOUTAI_DISABLE, 0);
        fightOutPokemonSetIdBuffJoutaiDataId(defender, JOUTAI_DISABLE, wazaDataId);
        fightSeq_NextWazaSeq(FIGHT_WAZA_SEQ_BRANCH_SIZE);
        return;
    }
    fightSeq_JumpWazaSeq(*(u8 **)(sequence + FIGHT_WAZA_SEQ_OPCODE_SIZE));
}


void _fightSeqDamageHanekaesi(u16 targetField, u16 damageField, u8 nextCount, u32 jumpTarget);


extern "C" void WS_MIRRORCOAT(void)
{
    u8 *sequence;

    sequence = fightSeq_GetWazaSeq();
    _fightSeqDamageHanekaesi(POKEMON_STATUS_FIELD_DAMAGE_SPE_TARGET_ID,
                             POKEMON_STATUS_FIELD_DAMAGE_SPE_VALUE, FIGHT_WAZA_SEQ_BRANCH_SIZE,
                             *(u32 *)(sequence + FIGHT_WAZA_SEQ_OPCODE_SIZE));
}


extern "C" void WS_COUNTER(void)
{
    u8 *sequence;

    sequence = fightSeq_GetWazaSeq();
    _fightSeqDamageHanekaesi(POKEMON_STATUS_FIELD_DAMAGE_ATK_TARGET_ID,
                             POKEMON_STATUS_FIELD_DAMAGE_ATK_VALUE, FIGHT_WAZA_SEQ_BRANCH_SIZE,
                             *(u32 *)(sequence + FIGHT_WAZA_SEQ_OPCODE_SIZE));
}


void _fightSeqDamageHanekaesi(u16 targetField, u16 damageField, u8 nextCount, u32 jumpTarget)
{
    FightOutPokemon *attacker;
    u16 targetId;
    FIGHT_WAZA *waza;
    s16 damage;
    FightOutPokemon *defender;
    u16 fightType;

    fightType = fightFloor_GetFightType(0);
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    targetId = pokemonGetStatus(attacker, 0, targetField, 0);
    damage = pokemonGetStatus(attacker, 0, damageField, 0);
    if (targetId != FIGHT_TARGET_ID_NONE && damage != 0) {
        defender = (FightOutPokemon *)fightTargetGetRelativeHostSideFightTargetIdToTragetPtr(targetId, fightType);
        if (defender != NULL && fightOutPokemonIsAlly(attacker, defender) == 0
            && fightOutPokemonCheckFightOut(defender) == 1) {
            FightOutPokemon *redirected;

            fightWaza_SetDamage(waza, damage * 2);
            redirected = fightSeqGetEnemyFightSideKonoyubitomareFightOutPokemonPtr(attacker);
            if (redirected != NULL) {
                defender = redirected;
            }
            fightFloor_SetDefPokemonAndAtkFightWazaTargetId(0, defender);
            fightSeq_NextWazaSeq(nextCount);
            return;
        }
    }
    fightOutPokemon_SetNoPressureFlag(attacker, 1);
    fightSeq_JumpWazaSeq((u8 *)jumpTarget);
}
