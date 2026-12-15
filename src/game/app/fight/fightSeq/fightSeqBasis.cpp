/* fightSeqBasis - waza action sequencer. */
#include <types.h>
#include <fightSeq.h>
#include <fightTarget.h>
#include <fightSide.h>
#include <fightFloor.h>
#include <fightMenu.h>
#include <pokemonDB.h>
#include <waza.h>
#include <sequence.h>
#include <wazaSequence.h>
#include <battleGrid.h>
#include <GSthread.h>
#include <fight.h>
#include <FightResult.h>
#include <app/fight/fightTimer/fightTimer.h>


/* Ordered post-move processing stages. */
enum FightSeqAfterMoveStep {
    FIGHT_SEQ_AFTER_MOVE_RAGE = 0,
    FIGHT_SEQ_AFTER_MOVE_THAW = 1,
    FIGHT_SEQ_AFTER_MOVE_SYNCHRONIZE_DEFENDER = 2,
    FIGHT_SEQ_AFTER_MOVE_HIT_ABILITY = 3,
    FIGHT_SEQ_AFTER_MOVE_ALL_HIT_ABILITIES = 4,
    FIGHT_SEQ_AFTER_MOVE_SYNCHRONIZE_ATTACKER = 5,
    FIGHT_SEQ_AFTER_MOVE_CHOICE_LOCK = 6,
    FIGHT_SEQ_AFTER_MOVE_STOCK_ITEM = 7,
    FIGHT_SEQ_AFTER_MOVE_ALL_HIT_ITEMS = 8,
    FIGHT_SEQ_AFTER_MOVE_HIT_ITEM = 9,
    FIGHT_SEQ_AFTER_MOVE_ATTACKER_VISIBILITY = 10,
    FIGHT_SEQ_AFTER_MOVE_ATTACKER_STATUS = 11,
    FIGHT_SEQ_AFTER_MOVE_DEFENDER_VISIBILITY = 12,
    FIGHT_SEQ_AFTER_MOVE_SUBSTITUTE = 13,
    FIGHT_SEQ_AFTER_MOVE_HISTORY = 14,
    FIGHT_SEQ_AFTER_MOVE_COUNTER_MOVE = 15,
    FIGHT_SEQ_AFTER_MOVE_OTHER_TARGET = 16,
    FIGHT_SEQ_AFTER_MOVE_FINISH = 17
};
enum FightSeqAfterMoveMode {
    FIGHT_SEQ_AFTER_MOVE_MODE_ALL = 0,
    FIGHT_SEQ_AFTER_MOVE_MODE_UNTIL_NO_SEQUENCE = 1,
    FIGHT_SEQ_AFTER_MOVE_MODE_UNTIL_STAGE = 2
};
enum { FIGHT_SEQ_AFTER_MOVE_TERMINAL = FIGHT_SEQ_AFTER_MOVE_FINISH };

enum { MODEL_SEQUENCE_STATUS_FLYING = 3 };

static const u32 FIGHT_SEQ_USER_WORK_ADDRESS_TAG_MASK = 0xFF000000;
static const u32 FIGHT_SEQ_USER_WORK_ADDRESS_TAG = 0xFF000000;
static const u32 FIGHT_SEQ_USER_WORK_ADDRESS_OFFSET_MASK = 0x00FFFFFF;

enum FightSeqCompareKind {
    FIGHT_SEQ_COMPARE_EQUAL = 0,
    FIGHT_SEQ_COMPARE_NOT_EQUAL,
    FIGHT_SEQ_COMPARE_GREATER,
    FIGHT_SEQ_COMPARE_LESS,
    FIGHT_SEQ_COMPARE_ANY_BIT,
    FIGHT_SEQ_COMPARE_NO_BIT
};

/* Cursor into the move routine script of the running waza sequence. */
struct MOVE_ROUTINE_STEP {
    u8 opcode;
    u8 mode;
    u8 value;
    u8 flags;
};

extern "C" u8 fightSeqCondChgEffectPlayed;

enum FightSeqCondChgFlag {
    COND_CHG_FLAG_LOWER = 1,
    COND_CHG_FLAG_MULTIPLE = 2,
    COND_CHG_FLAG_ONLY_MULTIPLE = 4,
    COND_CHG_FLAG_IGNORE_GUARD = 8
};

u8 _WsWkcActSubJoutaiMigawari(void *data, u16 mode, void *argument);
u8 _WsWkcActSubSetStockItem(void *data, u16 mode, void *argument);
void _fightSeqStatusUpDownEffect(u16 messageId, u8 target);
u16 _fightSeqFightEffectStatusUpDown(u8 kind, u8 stat);

extern "C" void WS_TYPE_CHECK_NO_HIT(void)
{
    fightSeq_GetWazaSeq();
    fightSeqTypeCheck(0, 1, 1, 0, 1);
}

extern "C" void WS_WKC_ACT(void)
{
    u16 fightType = fightFloor_GetFightType(0);
    u16 heldItem;
    u16 zokusei;
    u16 useMove;
    u16 seqId;
    u16 useWaza;
    FIGHT_WAZA *waza;
    u8 posMode;
    u8 targets;
    u8 bSeqIssued;
    u8 hit;
    s16 dmgAtk;
    s16 dmgSpe;
    u16 iryoku;
    u16 wazaId;
    FightOutPokemon *atk;
    FightOutPokemon *def;
    u8 posValue;

    MOVE_ROUTINE_STEP *pos;

    bSeqIssued = 0;
    pos = reinterpret_cast<MOVE_ROUTINE_STEP *>(fightSeq_GetWazaSeq());
    posMode = pos->mode;
    posValue = pos->value;
    atk = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);

    if (atk != 0) {
        heldItem = fightOutPokemonGetSoubiItemSoubiDataId(atk);
        waza = fightOutPokemon_GetFightWazaPtr(atk);
        hit = fightWazaIsHit(waza);
        useMove = fightOutPokemon_GetUseWazaDataId(atk);
        useWaza = fightOutPokemon_GetMotoWazaDataId(atk);
        wazaId = (useWaza == WAZA_DATA_ID_INVALID) ? WAZA_DATA_ID_NONE : useWaza;
        zokusei = fightWaza_GetZokusei(waza);
        targets = wazaDB_GetRangeId(useMove);
        seqId = wazaDB_GetSeqId(useMove);
        iryoku = (u16)wazaDB_GetIryoku(useMove);
    } else {
        heldItem = 0;
        waza = 0;
        hit = 0;
        useMove = 0;
        useWaza = 0;
        wazaId = 0;
        zokusei = ZOKUSEI_DATA_ID_MYSTERY;
        targets = 1;
        seqId = 0;
        iryoku = 0;
    }

    def = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    if (def != 0) {
        dmgAtk = fightOutPokemon_GetMyselfDamageAtkValue(def);
        dmgSpe = fightOutPokemon_GetMyselfDamageSpeValue(def);
    } else {
        dmgAtk = 0;
        dmgSpe = 0;
    }

    do {
        switch (fightSeqWkcActStep) {
        case FIGHT_SEQ_AFTER_MOVE_RAGE:
            if (fightOutPokemonIsJoutaiDataId(def, JOUTAI_RAGE_ATTACK_BOOST) == 1 &&
                fightOutPokemonCheckFightOut(def) == 1 &&
                atk != def &&
                !fightOutPokemonIsAlly(atk, def) &&
                hit == 1 &&
                (dmgAtk != 0 || dmgSpe != 0) &&
                iryoku != 0) {
                u16 actType = fightSeqCondChgActTypeToPokemonStatusId(FIGHT_STAT_ATTACK);
                s8 count = (s8)pokemonGetStatus(def, 0, actType, 0);
                if (count < FIGHT_STAT_STAGE_LIMIT) {
                    pokemonSetStatus(def, 0, actType, 0, (s8)(count + 1));
                    fightSeq_CallWazaSeq(fightSeqJoutaiWazaSeq);
                    bSeqIssued = 1;
                }
            }
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_THAW:
            if (fightOutPokemonIsJoutaiDataId(def, JOUTAI_FREEZE) == 1 &&
                fightOutPokemonCheckFightOut(def) == 1 &&
                atk != def &&
                fightOutPokemon_GetMyselfDamageSpeValue(def) != 0 &&
                fightWazaIsHit(waza) == 1 &&
                wazaDB_GetZokuseiDataId(useMove) == ZOKUSEI_DATA_ID_FIRE) {
                fightOutPokemonInitJoutaiDataId(def, JOUTAI_FREEZE);
                fightSeqCheckSetHensinBuffToMotoPokemon(def, POKEMON_STATUS_CONDITION);
                fightSeq_CallWazaSeq(fightSeqHensinWazaSeq);
                bSeqIssued = 1;
            }
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_SYNCHRONIZE_DEFENDER:
            fightSeqFightOutPokemonTokuseiCheckSinkuroDef(atk, def);
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_HIT_ABILITY:
            if (fightSeqFightOutPokemonTokuseiCheckWazaHitAfter(atk, def) != 0)
                bSeqIssued = 1;
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_ALL_HIT_ABILITIES:
            fightSeqFightOutPokemonTokuseiCheckWazaHitAfterAll();
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_SYNCHRONIZE_ATTACKER:
            fightSeqFightOutPokemonTokuseiCheckSinkuroAtk(atk, def);
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_CHOICE_LOCK:
            if ((ServerStatusFlag & FIGHT_SEQ_FLAG_ACTION_IN_PROGRESS) != 0 &&
                heldItem == SOUBI_CHOICE_BAND &&
                useWaza != WAZA_DATA_ID_STRUGGLE &&
                fightOutPokemonCheckWriteJoutaiDataId(atk, JOUTAI_CHOICE_ITEM_LOCK) == JOUTAI_WRITE_ACCEPT) {
                if (useWaza == WAZA_DATA_ID_BATON_PASS &&
                    fightWazaIsJoutaiDataId(waza, JOUTAI_MOVE_RESULT_FAILED) == 1) {
                    fightSeqWkcActStep++;
                    break;
                }
                fightOutPokemonWriteJoutaiDataId(atk, JOUTAI_CHOICE_ITEM_LOCK, 0);
                fightOutPokemonSetIdBuffJoutaiDataId(atk, JOUTAI_CHOICE_ITEM_LOCK, useWaza);
            }
            if (fightOutPokemonIsJoutaiDataId(atk, JOUTAI_CHOICE_ITEM_LOCK) == 1) {
                u16 param = fightOutPokemonGetIdBuffJoutaiDataId(atk, JOUTAI_CHOICE_ITEM_LOCK);
                if (pokemonSearchWazaDataId(fightOutPokemonGetPokemonPtr(atk), param) < 0)
                    fightOutPokemonInitJoutaiDataId(atk, JOUTAI_CHOICE_ITEM_LOCK);
            }
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_STOCK_ITEM:
            (void)fightFloorLoopValidFightOutPokemon(0, _WsWkcActSubSetStockItem, 0, 0);
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_ALL_HIT_ITEMS:
            fightSeqSoubiItemCheckWazaHitAfterAll();
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_HIT_ITEM:
            fightSeqSoubiItemCheckWazaHitAfter(atk, def);
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_ATTACKER_VISIBILITY:
            if (fightOutPokemonCheckFightOut(atk) == 1) {
                u16 kie = fightOutPokemonIsJoutaiKie(atk);
                if (kie != 0) {
                    if (kie != JOUTAI_FLYING)
                        fightOutPokemonSetVisibility(atk, 0);
                    else
                        Sequence_SetStatus(fightOutPokemon_GetSequencePtr(atk), MODEL_SEQUENCE_STATUS_FLYING);
                }
            }
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_ATTACKER_STATUS:
            if (fightOutPokemonCheckFightOut(atk) == 1) {
                if (!hit ||
                    !fightOutPokemonIsJoutaiKie(atk) ||
                    fightOutPokemonCheckNoAttackFlag(atk) == 1) {
                    fightOutPokemonInitJoutaiKie(atk);
                    if (useMove != WAZA_DATA_ID_SURF && useMove != WAZA_DATA_ID_MUDDY_WATER) {
                        fightOutPokemon_SetVanishoffFlag(atk, 1);
                        fightSeqVanishOff(atk);
                    }
                }
            }
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_DEFENDER_VISIBILITY:
            if (fightOutPokemonCheckFightOut(def) == 1 &&
                !fightOutPokemon_GetVanishoffFlag(def) &&
                !fightOutPokemonIsJoutaiKie(def))
                fightSeqVanishOff(def);
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_SUBSTITUTE:
            (void)fightFloorLoopValidFightOutPokemon(0, _WsWkcActSubJoutaiMigawari, 0, 0);
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_HISTORY:
            if ((ServerStatusFlag & FIGHT_SEQ_FLAG_ATTACKER_DEFENDER_SWAPPED) != 0) {
                fightFloorReplaceFightOutPokemonAttackToDefense(0);
                ServerStatusFlag &= ~FIGHT_SEQ_FLAG_ATTACKER_DEFENDER_SWAPPED;
                atk = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
                if (atk != 0) {
                    heldItem = fightOutPokemonGetSoubiItemSoubiDataId(atk);
                    waza = fightOutPokemon_GetFightWazaPtr(atk);
                    hit = fightWazaIsHit(waza);
                    useMove = fightOutPokemon_GetUseWazaDataId(atk);
                    useWaza = fightOutPokemon_GetMotoWazaDataId(atk);
                    wazaId = (useWaza == WAZA_DATA_ID_INVALID) ? WAZA_DATA_ID_NONE : useWaza;
                    zokusei = fightWaza_GetZokusei(waza);
                    targets = wazaDB_GetRangeId(useMove);
                    seqId = wazaDB_GetSeqId(useMove);
                    iryoku = (u16)wazaDB_GetIryoku(useMove);
                } else {
                    heldItem = 0;
                    waza = 0;
                    hit = 0;
                    useMove = 0;
                    useWaza = 0;
                    wazaId = 0;
                    zokusei = ZOKUSEI_DATA_ID_MYSTERY;
                    targets = 1;
                    seqId = 0;
                    iryoku = 0;
                }
                def = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
                if (def != 0) {
                    dmgAtk = fightOutPokemon_GetMyselfDamageAtkValue(def);
                    dmgSpe = fightOutPokemon_GetMyselfDamageSpeValue(def);
                } else {
                    dmgAtk = 0;
                    dmgSpe = 0;
                }
            }
            if (wazaDB_GetSeqId(wazaId) != WAZA_SEQUENCE_ID_BATON_PASS ||
                (wazaDB_GetSeqId(wazaId) == WAZA_SEQUENCE_ID_BATON_PASS && !hit))
                fightOutPokemon_SetSketchWazaDataId(atk, useWaza);
            if (fightOutPokemonCheckFightOut(atk) == 1) {
                if (wazaDB_GetSeqId(wazaId) != WAZA_SEQUENCE_ID_BATON_PASS) {
                    if ((ServerStatusFlag & FIGHT_SEQ_FLAG_ACTION_IN_PROGRESS) != 0) {
                        fightOutPokemon_SetLastSelectWazaDataId(atk, useWaza);
                        fightOutPokemon_SetLastUseWazaDataId(atk, useMove);
                    } else {
                        fightOutPokemon_SetLastSelectWazaDataId(atk, WAZA_DATA_ID_INVALID);
                        fightOutPokemon_SetLastUseWazaDataId(atk, WAZA_DATA_ID_INVALID);
                    }
                    if (fightOutPokemonCheckFightOut(def) == 1)
                        fightOutPokemon_SetLastReceiveWazaTargetDataId(
                            def,
                            fightTargetGetTragetPtrToRelativeHostSideFightTargetId(atk, fightType));
                    if ((ServerStatusFlag & FIGHT_SEQ_FLAG_ACTION_IN_PROGRESS) != 0 && hit == 1) {
                        if (useWaza == WAZA_DATA_ID_INVALID) {
                            fightOutPokemon_SetHitWazaDataId(def, useWaza);
                        } else {
                            fightOutPokemon_SetHitWazaDataId(def, useMove);
                            fightOutPokemon_SetHitWazaZokuseiDataId(def, zokusei);
                        }
                    } else {
                        fightOutPokemon_SetHitWazaDataId(def, WAZA_DATA_ID_INVALID);
                    }
                }
            }
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_COUNTER_MOVE:
            if (fightOutPokemonCheckValid(atk) == 1 &&
                wazaDB_GetOumugaesi(wazaId) == 1 &&
                (ServerStatusFlag & FIGHT_SEQ_FLAG_ACTION_IN_PROGRESS) != 0 &&
                atk != def &&
                fightOutPokemonCheckValid(def) == 1 &&
                hit == 1)
                fightOutPokemonSetOumuWazaDataId(def, atk, useWaza);
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_OTHER_TARGET:
            if ((ServerStatusFlag & FIGHT_SEQ_FLAG_BADGE_CHECK_ABORTED) == 0 &&
                fightFloor_GetFightSideFightOutPokemonSideMax(0) >= 2 &&
                !fightOutPokemon_GetTameWazaFlag(atk) &&
                targets == WAZA_RANGE_OTHER_POKEMON_ON_SIDE &&
                (ServerStatusFlag & FIGHT_SEQ_FLAG_REPLAYING_MOVE_ON_OTHER_BATTLER) == 0) {
                FightOutPokemon *target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OTHER_POKEMON_ON_SIDE, def);
                if (fightOutPokemonCheckFightOut(target) == 1) {
                    fightFloor_SetDefPokemonAndAtkFightWazaTargetId(0, target);
                    fightSeqLoopInitAct(waza);
                    ServerStatusFlag |= FIGHT_SEQ_FLAG_REPLAYING_MOVE_ON_OTHER_BATTLER;
                    fightSeqWkcActStep = 0;
                    fightSeq_CallWazaSeq(fightSeqHitWazaSeq);
                    fightSeq_JumpWazaSeq(wazaSeqJumpTbl[seqId]);
                    return;
                }
                ServerStatusFlag |= FIGHT_SEQ_FLAG_REPLAYING_MOVE_ON_OTHER_BATTLER;
            }
            fightSeqWkcActStep++;
            break;
        case FIGHT_SEQ_AFTER_MOVE_FINISH:
            if (posMode == FIGHT_SEQ_AFTER_MOVE_MODE_ALL) {
                fightMenuAllFightTrainerCloseStatusMenu(0);
                fightMenuAllFightOutPokemonCloseStatusMenu(0);
                fightMenuCloseMsg();
            }
            break;
        }

        if (posMode == FIGHT_SEQ_AFTER_MOVE_MODE_UNTIL_NO_SEQUENCE && !bSeqIssued)
            fightSeqWkcActStep = FIGHT_SEQ_AFTER_MOVE_TERMINAL;
        if (posMode == FIGHT_SEQ_AFTER_MOVE_MODE_UNTIL_STAGE && posValue == fightSeqWkcActStep)
            fightSeqWkcActStep = FIGHT_SEQ_AFTER_MOVE_TERMINAL;
    } while (fightSeqWkcActStep != FIGHT_SEQ_AFTER_MOVE_TERMINAL && !bSeqIssued);

    if (fightSeqWkcActStep == FIGHT_SEQ_AFTER_MOVE_TERMINAL && !bSeqIssued)
        fightSeq_NextWazaSeq(3);
}

u8 _WsWkcActSubJoutaiMigawari(void *data, u16 mode, void *argument)
{
    FightOutPokemon *pokemon = (FightOutPokemon *)data;
    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_SUBSTITUTE) == 1 &&
        fightOutPokemonGetJoutaiMigawariHp(pokemon) <= 0)
        fightOutPokemonInitJoutaiDataId(pokemon, JOUTAI_SUBSTITUTE);
    return 1;
}

u8 _WsWkcActSubSetStockItem(void *data, u16 mode, void *argument)
{
    FightOutPokemon *pokemon = (FightOutPokemon *)data;
    u16 item = fightOutPokemon_GetStockItemDataId(pokemon);
    if (item != 0) {
        fightOutPokemonDoItemSoubi(pokemon, item, 1, 0);
        fightOutPokemon_SetStockItemDataId(pokemon, 0);
        fightSeqCheckSetHensinBuffToMotoPokemon(pokemon, POKEMON_STATUS_FIELD_HELD_ITEM);
    }
    return 1;
}

extern "C" void WS_COND_CHG_BIT_CHECK(void)
{
    MOVE_ROUTINE_STEP *pos;
    FightOutPokemon *pokemon;
    FIGHT_SIDE *side;
    u16 tokusei;
    u16 base;
    u8 flags;
    u8 mask;
    u8 stage;
    u16 statusId;
    u8 idx;
    u16 message;
    s32 count;

    idx = 0;
    message = 0;
    count = 0;
    pos = (MOVE_ROUTINE_STEP *)fightSeq_GetWazaSeq();
    pokemon = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(pos->mode, 0);
    side = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, pokemon);
    tokusei = fightOutPokemonGetTokuseiDataId(pokemon);
    mask = pos->value;
    flags = pos->flags;

    if ((flags & COND_CHG_FLAG_LOWER) != 0) {
        if ((flags & COND_CHG_FLAG_MULTIPLE) != 0)
            base = WAZA_FIGHT_EFFECT_ATTACK_DOWN_TWO - FIGHT_STAT_ATTACK;
        else
            base = WAZA_FIGHT_EFFECT_ATTACK_DOWN - FIGHT_STAT_ATTACK;
        while (mask != 0) {
            if ((mask & 1) != 0) {
                statusId = fightSeqCondChgActTypeToPokemonStatusId(idx);
                stage = pokemonGetStatus(pokemon, 0, statusId, 0);
                if ((flags & COND_CHG_FLAG_IGNORE_GUARD) != 0) {
                    if (stage != 0) {
                        count++;
                        message = base + idx;
                    }
                } else if (fightSideIsJoutaiDataId(side, JOUTAI_MIST) == 0 &&
                           tokusei != TOKUSEI_DATA_ID_CLEAR_BODY &&
                           tokusei != TOKUSEI_DATA_ID_WHITE_SMOKE &&
                           (tokusei != TOKUSEI_DATA_ID_KEEN_EYE ||
                            statusId != POKEMON_STATUS_FIELD_ACCURACY_STAGE) &&
                           (tokusei != TOKUSEI_DATA_ID_HYPER_CUTTER ||
                            statusId != POKEMON_STATUS_FIELD_ATTACK_STAGE) &&
                           stage != 0) {
                    count++;
                    message = base + idx;
                }
            }
            idx++;
            mask = mask >> 1;
        }
        if (count > 1) {
            if ((flags & COND_CHG_FLAG_MULTIPLE) != 0)
                message = WAZA_FIGHT_EFFECT_MULTI_STAT_DOWN_TWO;
            else
                message = WAZA_FIGHT_EFFECT_MULTI_STAT_DOWN;
        }
    } else {
        if ((flags & COND_CHG_FLAG_MULTIPLE) != 0)
            base = WAZA_FIGHT_EFFECT_ATTACK_UP_TWO - FIGHT_STAT_ATTACK;
        else
            base = WAZA_FIGHT_EFFECT_ATTACK_UP - FIGHT_STAT_ATTACK;
        while (mask != 0) {
            if ((mask & 1) != 0) {
                statusId = fightSeqCondChgActTypeToPokemonStatusId(idx);
                stage = pokemonGetStatus(pokemon, 0, statusId, 0);
                if (stage < FIGHT_STAT_STAGE_LIMIT) {
                    count++;
                    message = base + idx;
                }
            }
            idx++;
            mask = mask >> 1;
        }
        if (count > 1) {
            if ((flags & COND_CHG_FLAG_MULTIPLE) != 0)
                message = WAZA_FIGHT_EFFECT_MULTI_STAT_UP_TWO;
            else
                message = WAZA_FIGHT_EFFECT_MULTI_STAT_UP;
        }
    }

    if ((flags & COND_CHG_FLAG_ONLY_MULTIPLE) != 0 && count < 2) {
        fightSeq_NextWazaSeq(sizeof(MOVE_ROUTINE_STEP));
        return;
    }
    if (count != 0 && fightSeqCondChgEffectPlayed == 0) {
        _fightSeqStatusUpDownEffect(message, pos->mode);
        if ((flags & COND_CHG_FLAG_ONLY_MULTIPLE) != 0 && count > 1)
            fightSeqCondChgEffectPlayed = 1;
        fightSeq_NextWazaSeq(sizeof(MOVE_ROUTINE_STEP));
        return;
    }
    fightSeq_NextWazaSeq(sizeof(MOVE_ROUTINE_STEP));
}

void _fightSeqStatusUpDownEffect(u16 messageId, u8 target)
{
    FightOutPokemon *pokemon = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(target, 0);

    if (messageId == WAZA_FIGHT_EFFECT_MULTI_STAT_UP || messageId == WAZA_FIGHT_EFFECT_MULTI_STAT_UP_TWO) {
        fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_ACCURACY_UP, pokemon, 0, 1);
        return;
    }
    if (messageId == WAZA_FIGHT_EFFECT_MULTI_STAT_DOWN || messageId == WAZA_FIGHT_EFFECT_MULTI_STAT_DOWN_TWO) {
        fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_ACCURACY_DOWN, pokemon, 0, 1);
        return;
    }

    switch (messageId) {
    case WAZA_FIGHT_EFFECT_ATTACK_UP:
    case WAZA_FIGHT_EFFECT_SPECIAL_ATTACK_UP:
    case WAZA_FIGHT_EFFECT_ATTACK_UP_TWO:
    case WAZA_FIGHT_EFFECT_SPECIAL_ATTACK_UP_TWO:
        fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_ATTACK_UP, pokemon, 0, 1);
        break;
    case WAZA_FIGHT_EFFECT_DEFENSE_UP:
    case WAZA_FIGHT_EFFECT_SPECIAL_DEFENSE_UP:
    case WAZA_FIGHT_EFFECT_EVASION_UP:
    case WAZA_FIGHT_EFFECT_DEFENSE_UP_TWO:
    case WAZA_FIGHT_EFFECT_SPECIAL_DEFENSE_UP_TWO:
    case WAZA_FIGHT_EFFECT_EVASION_UP_TWO:
        fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_DEFENSE_UP, pokemon, 0, 1);
        break;
    case WAZA_FIGHT_EFFECT_SPEED_UP:
    case WAZA_FIGHT_EFFECT_SPEED_UP_TWO:
        fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_SPEED_UP, pokemon, 0, 1);
        break;
    case WAZA_FIGHT_EFFECT_ACCURACY_UP:
    case WAZA_FIGHT_EFFECT_ACCURACY_UP_TWO:
        fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_ACCURACY_UP, pokemon, 0, 1);
        break;
    case WAZA_FIGHT_EFFECT_ATTACK_DOWN:
    case WAZA_FIGHT_EFFECT_SPECIAL_ATTACK_DOWN:
    case WAZA_FIGHT_EFFECT_ATTACK_DOWN_TWO:
    case WAZA_FIGHT_EFFECT_SPECIAL_ATTACK_DOWN_TWO:
        fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_ATTACK_DOWN, pokemon, 0, 1);
        break;
    case WAZA_FIGHT_EFFECT_DEFENSE_DOWN:
    case WAZA_FIGHT_EFFECT_SPECIAL_DEFENSE_DOWN:
    case WAZA_FIGHT_EFFECT_EVASION_DOWN:
    case WAZA_FIGHT_EFFECT_DEFENSE_DOWN_TWO:
    case WAZA_FIGHT_EFFECT_SPECIAL_DEFENSE_DOWN_TWO:
    case WAZA_FIGHT_EFFECT_EVASION_DOWN_TWO:
        fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_DEFENSE_DOWN, pokemon, 0, 1);
        break;
    case WAZA_FIGHT_EFFECT_SPEED_DOWN:
    case WAZA_FIGHT_EFFECT_SPEED_DOWN_TWO:
        fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_SPEED_DOWN, pokemon, 0, 1);
        break;
    case WAZA_FIGHT_EFFECT_ACCURACY_DOWN:
    case WAZA_FIGHT_EFFECT_ACCURACY_DOWN_TWO:
        fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_ACCURACY_DOWN, pokemon, 0, 1);
        break;
    }
}

extern "C" void WS_COND_CHG_WORK_SET(void)
{
    u8 message = 0;
    u8 action;

    fightSeq_GetWazaSeq();
    action = UserWork[FIGHT_SEQ_WORK_STAT_ACTION];
    switch (action & FIGHT_STAT_ACTION_KIND_MASK) {
    case FIGHT_STAT_ACTION_RAISE_ONE:
        message = WAZA_FIGHT_EFFECT_ATTACK_UP;
        break;
    case FIGHT_STAT_ACTION_RAISE_TWO:
        message = WAZA_FIGHT_EFFECT_ATTACK_UP_TWO;
        break;
    case FIGHT_STAT_ACTION_LOWER_ONE:
        message = WAZA_FIGHT_EFFECT_ATTACK_DOWN;
        break;
    case FIGHT_STAT_ACTION_LOWER_TWO:
        message = WAZA_FIGHT_EFFECT_ATTACK_DOWN_TWO;
        break;
    }
    UserWork[FIGHT_SEQ_WORK_STAT_MESSAGE] = message + (action & FIGHT_STAT_ACTION_STAT_MASK) - FIGHT_STAT_ATTACK;
    UserWork[FIGHT_SEQ_WORK_STAT_MESSAGE_MODE] = 0;
    fightSeq_NextWazaSeq(1);
}

void fightSeqFightEffect(u8 target, u32 effect, u16 wazaEffectId)
{
    FightOutPokemon *attacker;
    FightOutPokemon *defender;
    FightOutPokemon *battler;
    u16 fightType;
    u8 statusAction;
    u8 stat;
    u8 action;

    fightType = fightFloor_GetFightType(0);
    battler = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(target, 0);
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    statusAction = UserWork[FIGHT_SEQ_WORK_STAT_ACTION];
    stat = statusAction & FIGHT_STAT_ACTION_STAT_MASK;
    action = statusAction & FIGHT_STAT_ACTION_KIND_MASK;

    if (effect == FIGHT_SEQ_WAZA_EFFECT_SNATCH ||
        (effect == FIGHT_SEQ_WAZA_EFFECT_STAT_CHANGE || effect == FIGHT_SEQ_WAZA_EFFECT_SUBSTITUTE) ||
        effect == FIGHT_SEQ_WAZA_EFFECT_UNK26) {
        if (effect == FIGHT_SEQ_WAZA_EFFECT_STAT_CHANGE) {
            u16 message;

            if (fightSeqWazaWork != 0) {
                if (fightSeqWazaWork[SEQ_WORK_ADDITIONAL_EFFECT] != 0) {
                    switch (fightSeqWazaWork[SEQ_WORK_ADDITIONAL_EFFECT]) {
                    case WAZA_FIGHT_EFFECT_ATTACK_UP:
                    case WAZA_FIGHT_EFFECT_SPECIAL_ATTACK_UP:
                        message = FIGHT_SEQ_FIGHT_EFFECT_ATTACK_UP;
                        break;
                    case WAZA_FIGHT_EFFECT_DEFENSE_UP:
                    case WAZA_FIGHT_EFFECT_SPECIAL_DEFENSE_UP:
                    case WAZA_FIGHT_EFFECT_EVASION_UP:
                        message = FIGHT_SEQ_FIGHT_EFFECT_DEFENSE_UP;
                        break;
                    case WAZA_FIGHT_EFFECT_SPEED_UP:
                        message = FIGHT_SEQ_FIGHT_EFFECT_SPEED_UP;
                        break;
                    case WAZA_FIGHT_EFFECT_ACCURACY_UP:
                        message = FIGHT_SEQ_FIGHT_EFFECT_ACCURACY_UP;
                        break;
                    case WAZA_FIGHT_EFFECT_ATTACK_DOWN:
                    case WAZA_FIGHT_EFFECT_SPECIAL_ATTACK_DOWN:
                        message = FIGHT_SEQ_FIGHT_EFFECT_ATTACK_DOWN;
                        break;
                    case WAZA_FIGHT_EFFECT_DEFENSE_DOWN:
                    case WAZA_FIGHT_EFFECT_SPECIAL_DEFENSE_DOWN:
                    case WAZA_FIGHT_EFFECT_EVASION_DOWN:
                        message = FIGHT_SEQ_FIGHT_EFFECT_DEFENSE_DOWN;
                        break;
                    case WAZA_FIGHT_EFFECT_SPEED_DOWN:
                        message = FIGHT_SEQ_FIGHT_EFFECT_SPEED_DOWN;
                        break;
                    case WAZA_FIGHT_EFFECT_ACCURACY_DOWN:
                        message = FIGHT_SEQ_FIGHT_EFFECT_ACCURACY_DOWN;
                        break;
                    default:
                        message = _fightSeqFightEffectStatusUpDown(action, stat);
                        break;
                    }
                } else {
                    message = _fightSeqFightEffectStatusUpDown(action, stat);
                }
            } else {
                message = _fightSeqFightEffectStatusUpDown(action, stat);
            }
            fightSeqFightOutPokemonEffect(message, battler, 0, 1);
        }

        if (effect == FIGHT_SEQ_WAZA_EFFECT_UNK26)
            fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_UNK45, battler, 0, 1);

        if (effect == FIGHT_SEQ_WAZA_EFFECT_SNATCH) {
            fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_SNATCH, WAZA_SEQUENCE_CATEGORY_ATTACK, 0);
            fightOutPokemonLoadWazaEffect(attacker, WAZA_DATA_ID_SNATCH, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0);
            fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_SNATCH, WAZA_SEQUENCE_CATEGORY_ATTACK, 1,
                fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_ATTACKER)));
            fightOutPokemonWazaEffect(attacker, WAZA_DATA_ID_SNATCH, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0,
                fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_DEFENDER)));
        }

        if (effect == FIGHT_SEQ_WAZA_EFFECT_SUBSTITUTE)
            fightWazaWzxTypeFuncMigawari(WAZA_DATA_ID_SUBSTITUTE, battler, battler, 0, 0);
    } else {
        if (ServerStatusFlag & FIGHT_SEQ_EFFECT_ANIMATION_FLAG) {
            fightSeq_CallWazaSeq(fightSeqEffectNoneWazaSeq);
            return;
        }

        if (effect == FIGHT_SEQ_WAZA_EFFECT_RAIN_DANCE || effect == FIGHT_SEQ_WAZA_EFFECT_SUNNY_DAY ||
            effect == FIGHT_SEQ_WAZA_EFFECT_SANDSTORM || effect == FIGHT_SEQ_WAZA_EFFECT_HAIL ||
            effect == FIGHT_SEQ_WAZA_EFFECT_DARK_SKY || effect == FIGHT_SEQ_WAZA_EFFECT_UNK32 ||
            effect == FIGHT_SEQ_WAZA_EFFECT_UNK33 || effect == FIGHT_SEQ_WAZA_EFFECT_UNK34 ||
            effect == FIGHT_SEQ_WAZA_EFFECT_WEATHER_BALL) {
            if (effect == FIGHT_SEQ_WAZA_EFFECT_RAIN_DANCE) {
                fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_RAIN_DANCE, WAZA_SEQUENCE_CATEGORY_ATTACK, 0);
                fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_RAIN_DANCE, WAZA_SEQUENCE_CATEGORY_ATTACK, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_ATTACKER)));
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_SUNNY_DAY) {
                fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_SUNNY_DAY, WAZA_SEQUENCE_CATEGORY_ATTACK, 0);
                fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_SUNNY_DAY, WAZA_SEQUENCE_CATEGORY_ATTACK, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_ATTACKER)));
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_SANDSTORM) {
                fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_SANDSTORM, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0);
                fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_SANDSTORM, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_ATTACKER)));
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_HAIL) {
                fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_HAIL, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0);
                fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_HAIL, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_ATTACKER)));
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_DARK_SKY) {
                fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_DARK_SKY, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0);
                fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_DARK_SKY, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_ATTACKER)));
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_UNK32) {
                fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_RAIN_DANCE, WAZA_SEQUENCE_CATEGORY_ATTACK, 0);
                fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_RAIN_DANCE, WAZA_SEQUENCE_CATEGORY_ATTACK, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_ATTACKER)));
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_UNK34) {
                fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_SANDSTORM, WAZA_SEQUENCE_CATEGORY_ATTACK, 0);
                fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_SANDSTORM, WAZA_SEQUENCE_CATEGORY_ATTACK, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_ATTACKER)));
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_UNK33) {
                fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_SUNNY_DAY, WAZA_SEQUENCE_CATEGORY_ATTACK, 0);
                fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_SUNNY_DAY, WAZA_SEQUENCE_CATEGORY_ATTACK, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_ATTACKER)));
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_WEATHER_BALL) {
                if (fightFloorGetNowTenkouDataId(0, 0) == FIGHT_WEATHER_RAIN) {
                    fightSeqFightOutPokemonEffect(WAZA_DATA_ID_CLAMP, battler, 0, 0);
                    return;
                }
                if (fightFloorGetNowTenkouDataId(0, 0) == FIGHT_WEATHER_SUNLIGHT) {
                    fightSeqFightOutPokemonEffect(WAZA_DATA_ID_WATERFALL, battler, 0, 0);
                    return;
                }
                if (fightFloorGetNowTenkouDataId(0, 0) == FIGHT_WEATHER_SANDSTORM) {
                    fightSeqFightOutPokemonEffect(WAZA_DATA_ID_FIRE_BLAST, battler, 0, 0);
                    return;
                }
                if (fightFloorGetNowTenkouDataId(0, 0) == FIGHT_WEATHER_HAIL) {
                    fightSeqFightOutPokemonEffect(WAZA_DATA_ID_BONE_CLUB, battler, 0, 0);
                    return;
                }
                if (fightFloorGetNowTenkouDataId(0, 0) == FIGHT_WEATHER_SHADOW_SKY) {
                    fightSeqFightOutPokemonEffect(WAZA_DATA_ID_PAIN_SPLIT, battler, 0, 0);
                    return;
                }
                fightSeqFightOutPokemonEffect(WAZA_DATA_ID_ROCK_SLIDE, battler, 0, 0);
                return;
            }
        } else {
            if (effect == FIGHT_SEQ_WAZA_EFFECT_THUNDER)
                fightSeqFightOutPokemonEffect(WAZA_DATA_ID_THUNDER, battler, 0, 1);
            if (effect == FIGHT_SEQ_WAZA_EFFECT_ROCK_SLIDE)
                fightSeqFightOutPokemonEffect(WAZA_DATA_ID_ROCK_SLIDE, battler, 0, 0);
            if (effect == FIGHT_SEQ_WAZA_EFFECT_ROCK_THROW)
                fightSeqFightOutPokemonEffect(WAZA_DATA_ID_ROCK_THROW, battler, 0, 1);
            if (effect == FIGHT_SEQ_WAZA_EFFECT_SLASH)
                fightSeqFightOutPokemonEffect(WAZA_DATA_ID_SLASH, battler, 0, 1);
            if (effect == FIGHT_SEQ_WAZA_EFFECT_RETURN)
                fightSeqFightOutPokemonEffect(WAZA_DATA_ID_RETURN, battler, 0, 1);
            if (effect == FIGHT_SEQ_WAZA_EFFECT_POUND) {
                fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_POUND, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0);
                fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_POUND, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_DEFENDER)));
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_HYDRO_PUMP)
                fightSeqFightOutPokemonEffect(WAZA_DATA_ID_HYDRO_PUMP, battler, 0, 1);
            if (effect == FIGHT_SEQ_WAZA_EFFECT_WISH) {
                fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_WISH, WAZA_SEQUENCE_CATEGORY_SPECIAL, 0);
                fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_WISH, WAZA_SEQUENCE_CATEGORY_SPECIAL, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_ATTACKER)));
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_FUTURE_SIGHT) {
                fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_FUTURE_SIGHT, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0);
                fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_FUTURE_SIGHT, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_DEFENDER)));
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_DOOM_DESIRE) {
                fightOutPokemonLoadWazaEffect(defender, WAZA_DATA_ID_DOOM_DESIRE, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0);
                fightOutPokemonWazaEffect(defender, WAZA_DATA_ID_DOOM_DESIRE, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_DEFENDER)));
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_BLIZZARD)
                fightSeqFightOutPokemonEffect(WAZA_DATA_ID_BLIZZARD, battler, 0, 1);
            if (effect == FIGHT_SEQ_WAZA_EFFECT_SURF)
                fightSeqFightOutPokemonEffect(WAZA_DATA_ID_SURF, battler, 0, 1);
            if (effect == FIGHT_SEQ_WAZA_EFFECT_DISABLE)
                fightSeqFightOutPokemonEffect(WAZA_DATA_ID_DISABLE, battler, 0, 1);
            if (effect == FIGHT_SEQ_WAZA_EFFECT_MIST) {
                fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_MIST, WAZA_SEQUENCE_CATEGORY_SPECIAL, 0);
                fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_MIST, WAZA_SEQUENCE_CATEGORY_SPECIAL, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_ATTACKER)));
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_FOCUS_ENERGY) {
                fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_FOCUS_ENERGY, WAZA_SEQUENCE_CATEGORY_SPECIAL, 0);
                fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_FOCUS_ENERGY, WAZA_SEQUENCE_CATEGORY_SPECIAL, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_ATTACKER)));
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_KINESIS)
                fightSeqFightOutPokemonEffect(WAZA_DATA_ID_KINESIS, battler, 0, 1);
            if (effect == FIGHT_SEQ_WAZA_EFFECT_TRAPPING) {
                u16 joutaiId = fightOutPokemonGetIdBuffJoutaiDataId(battler, JOUTAI_PARTIAL_TRAPPING);

                fightOutPokemonLoadWazaEffect(battler, joutaiId, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0);
                fightOutPokemonWazaEffect(battler, joutaiId, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_DEFENDER)));
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_STEAL_ITEM) {
                if (fightOutPokemon_GetUseWazaDataId(battler) == WAZA_DATA_ID_COVET) {
                    fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_COVET, WAZA_SEQUENCE_CATEGORY_SPECIAL, 0);
                    fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_COVET, WAZA_SEQUENCE_CATEGORY_SPECIAL, 0,
                        fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_ATTACKER)));
                }
                if (fightOutPokemon_GetUseWazaDataId(battler) == WAZA_DATA_ID_THIEF) {
                    fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_THIEF, WAZA_SEQUENCE_CATEGORY_SPECIAL, 0);
                    fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_THIEF, WAZA_SEQUENCE_CATEGORY_SPECIAL, 0,
                        fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_ATTACKER)));
                }
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_FORM_CHANGE) {
                u16 weather = fightFloorGetNowTenkouDataId(0, 1);
                u16 formWazaId;
                NullSequence *oldSequence = fightOutPokemon_GetSequencePtr(battler);
                NullSequence *newSequence = fightOutPokemonCreateSequence(battler, weather, -1);

                switch (weather) {
                case FIGHT_WEATHER_SUNLIGHT:
                    formWazaId = WAZA_DATA_ID_CONSTRICT;
                    break;
                case FIGHT_WEATHER_RAIN:
                    formWazaId = WAZA_DATA_ID_AMNESIA;
                    break;
                case FIGHT_WEATHER_HAIL:
                    formWazaId = WAZA_DATA_ID_SKULL_BASH;
                    break;
                default:
                    formWazaId = WAZA_DATA_ID_SPIKE_CANNON;
                    break;
                }

                Sequence_LoadWaza(oldSequence, WAZA_DATA_ID_SWIFT, WAZA_SEQUENCE_CATEGORY_GENERIC, 0);
                Sequence_LoadWaza(newSequence, formWazaId, WAZA_SEQUENCE_CATEGORY_GENERIC, 0);
                fightMenuFightOutPokemonOpenStatusMenu(battler, fightType, 1);
                fightMenuFightOutPokemonCloseStatusMenuAnotherMine(0, battler, fightType, 0, 1);
                fightSeqFightOutPokemonEffect(WAZA_DATA_ID_SWIFT, battler, 1, 0);
                battleGridReplacePokemon(oldSequence, newSequence);
                battleGridUpdate();
                fightOutPokemon_SetSequencePtr(battler, newSequence);
                fightSeqFightOutPokemonEffect(formWazaId, battler, 0, 0);
                Sequence_Free(oldSequence);
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_BIDE) {
                fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_BIDE, WAZA_SEQUENCE_CATEGORY_SPECIAL, 0);
                fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_BIDE, WAZA_SEQUENCE_CATEGORY_SPECIAL, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_ATTACKER)));
            }
            if (effect == FIGHT_SEQ_WAZA_EFFECT_DARK_BLITZ) {
                fightOutPokemonLoadWazaEffect(battler, WAZA_DATA_ID_DARK_BLITZ, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0);
                fightOutPokemonWazaEffect(battler, WAZA_DATA_ID_DARK_BLITZ, WAZA_SEQUENCE_CATEGORY_DEFENSE, 0,
                    fightTargetDataBiosGetBuff(fightTargetDataBiosGetPtr(FIGHT_TARGET_ID_ATTACKER)));
            }
        }
    }
}

u16 _fightSeqFightEffectStatusUpDown(u8 kind, u8 stat)
{
    u16 message;
    u8 upDown;

    switch (kind) {
    case FIGHT_STAT_ACTION_RAISE_ONE:
        upDown = 1;
        break;
    case FIGHT_STAT_ACTION_RAISE_TWO:
        upDown = 1;
        break;
    case FIGHT_STAT_ACTION_LOWER_ONE:
        upDown = 0;
        break;
    case FIGHT_STAT_ACTION_LOWER_TWO:
        upDown = 0;
        break;
    }

    if (stat == FIGHT_STAT_ATTACK || stat == FIGHT_STAT_SPECIAL_ATTACK) {
        if (upDown == 1)
            message = FIGHT_SEQ_FIGHT_EFFECT_ATTACK_UP;
        else
            message = FIGHT_SEQ_FIGHT_EFFECT_ATTACK_DOWN;
    }
    if (stat == FIGHT_STAT_DEFENSE || stat == FIGHT_STAT_SPECIAL_DEFENSE || stat == FIGHT_STAT_EVASION) {
        if (upDown == 1)
            message = FIGHT_SEQ_FIGHT_EFFECT_DEFENSE_UP;
        else
            message = FIGHT_SEQ_FIGHT_EFFECT_DEFENSE_DOWN;
    }
    if (stat == FIGHT_STAT_SPEED) {
        if (upDown == 1)
            message = FIGHT_SEQ_FIGHT_EFFECT_SPEED_UP;
        else
            message = FIGHT_SEQ_FIGHT_EFFECT_SPEED_DOWN;
    }
    if (stat == FIGHT_STAT_ACCURACY) {
        if (upDown == 1)
            message = FIGHT_SEQ_FIGHT_EFFECT_ACCURACY_UP;
        else
            message = FIGHT_SEQ_FIGHT_EFFECT_ACCURACY_DOWN;
    }
    return message;
}

void fightSeqFightOutPokemonEffect(u16 effectId, FightOutPokemon *pokemon, u8 wait, u8 statusMenu)
{
    NullSequence *sequence;
    WazaSequence *effectSequence;
    u16 fightType;

    fightType = fightFloor_GetFightType(0);
    sequence = fightOutPokemon_GetSequencePtr(pokemon);
    if (sequence == 0)
        return;
    effectSequence = Sequence_LoadWaza(sequence, effectId, WAZA_SEQUENCE_CATEGORY_GENERIC, 0);
    if (effectSequence == 0)
        return;
    WazaSequence_Start(effectSequence, 1);
    if (statusMenu == 1) {
        fightMenuFightOutPokemonOpenStatusMenu(pokemon, fightType, 1);
        fightMenuFightOutPokemonCloseStatusMenuAnotherMine(0, pokemon, fightType, 0, 1);
    }
    if (wait == 1) {
        while (WazaSequence_IsActive(effectSequence))
            GSthreadSwitch();
        WazaSequence_Free(effectSequence);
        if (statusMenu == 1)
            fightMenuFightOutPokemonCloseStatusMenu(pokemon, fightType, 0);
    }
}

extern "C" void WS_FIGHT_EFFECT2(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    u8 *statWork;
    u16 **effectWorkPtr;
    int stat;
    u16 effectId;

    fightTargetGetPtrAsNowFightType(script[1], 0);
    u32 address = *(u32 *)(script + 2);
    if ((address & FIGHT_SEQ_USER_WORK_ADDRESS_TAG_MASK) == FIGHT_SEQ_USER_WORK_ADDRESS_TAG)
        statWork = UserWork + (address & FIGHT_SEQ_USER_WORK_ADDRESS_OFFSET_MASK);
    else
        statWork = (u8 *)address;
    stat = statWork != 0 ? *statWork : 0;
    effectWorkPtr = (u16 **)(script + 6);
    effectId = *effectWorkPtr != 0 ? **effectWorkPtr : 0;
    fightSeqFightEffect(script[1], (u8)stat, effectId);
    fightSeq_NextWazaSeq(10);
}

extern "C" void WS_FIGHT_EFFECT(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    u16 *effectWork;
    u32 address;

    fightTargetGetPtrAsNowFightType(script[1], 0);
    address = *(u32 *)(script + 3);
    if ((address & FIGHT_SEQ_USER_WORK_ADDRESS_TAG_MASK) == FIGHT_SEQ_USER_WORK_ADDRESS_TAG)
        effectWork = (u16 *)(UserWork + (address & FIGHT_SEQ_USER_WORK_ADDRESS_OFFSET_MASK));
    else
        effectWork = (u16 *)address;
    fightSeqFightEffect(script[1], script[2], effectWork != 0 ? *effectWork : 0);
    fightSeq_NextWazaSeq(7);
}

extern "C" void WS_ALERTEND(void)
{
    fightSeqEndFlag = FIGHT_SEQ_END_FLAG_FINISHED;
}

extern "C" void WS_SPEABI_HAVE_CHECK(void)
{
    u8 *script = fightSeq_GetWazaSeq();

    if (fightFloorGetFightOutPokemonPtrAryPokemonTokuseiDataIdFirst(0, script[1], 0, 0, 0) != 0)
        fightSeq_JumpWazaSeq(*(u8 **)(script + 2));
    else
        fightSeq_NextWazaSeq(6);
}

extern "C" void WS_MONS_TYPE(void)
{
    u8 *script = fightSeq_GetWazaSeq();

    if ((u8)fightOutPokemonIsZokuseiDataId((FightOutPokemon *)fightTargetGetPtrAsNowFightType(script[1], 0), script[2]) == 1)
        fightSeq_JumpWazaSeq(*(u8 **)(script + 3));
    else
        fightSeq_NextWazaSeq(7);
}

extern "C" void WS_GOSUB(void)
{
    fightSeq_CallWazaSeq(*(u8 **)(fightSeq_GetWazaSeq() + 1));
    fightSeq_NextWazaSeq(5);
}

extern "C" void WS_SPEABIEND(void)
{
    fightSeqEndFlag = FIGHT_SEQ_END_FLAG_FINISHED;
}

extern "C" void WS_SEQEND(void)
{
    fightSeqEndFlag = FIGHT_SEQ_END_FLAG_RUNNING_END_CHECK;
}

extern "C" void WS_WAZAEND(void)
{
    fightSeqEndFlag = FIGHT_SEQ_END_FLAG_RUNNING_END_CHECK;
}

extern "C" void WS_SEQRET(void)
{
    fightSeqEndFlag = FIGHT_SEQ_END_FLAG_FINISHED;
}

extern "C" void WS_HP_GAUGE_REDRAW(void)
{
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(2);
}

extern "C" void WS_CLIENT_BIT_WAIT(void)
{
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(1);
}

extern "C" void WS_WAIT(void)
{
    fightMainWaitFrame(*(u16 *)(fightSeq_GetWazaSeq() + 1));
    fightSeq_NextWazaSeq(3);
}

extern "C" void WS_RESET32BIT(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    u32 *work = *(u32 **)(script + 1);
    u32 value = *(u32 *)(script + 5);

    *work &= value ^ 0xFFFFFFFF;
    fightSeq_NextWazaSeq(9);
}

extern "C" void WS_RESET16BIT(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    u16 *work = *(u16 **)(script + 1);
    u16 value = *(u16 *)(script + 5);

    *work &= value ^ 0xFFFF;
    fightSeq_NextWazaSeq(7);
}

extern "C" void WS_RESET8BIT(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    u8 *work = *(u8 **)(script + 1);
    u8 value = script[5];

    *work &= value ^ 0xFF;
    fightSeq_NextWazaSeq(6);
}

extern "C" void WS_SET32BIT(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    u32 *work = *(u32 **)(script + 1);

    *work |= *(u32 *)(script + 5);
    fightSeq_NextWazaSeq(9);
}

extern "C" void WS_SET16BIT(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    u16 *work = *(u16 **)(script + 1);

    *work |= *(u16 *)(script + 5);
    fightSeq_NextWazaSeq(7);
}

extern "C" void WS_SET8BIT(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    u8 *work = *(u8 **)(script + 1);

    *work |= script[5];
    fightSeq_NextWazaSeq(6);
}

extern "C" void WS_SETWORKOFS(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    u8 *destWork = *(u8 **)(script + 1);
    s32 i;
    u8 *srcWork = *(u8 **)(script + 5);
    u8 *ofsWork = *(u8 **)(script + 9);
    u8 count = script[13];

    for (i = 0; i < count; i++)
        destWork[i] = srcWork[i + *ofsWork];
    fightSeq_NextWazaSeq(14);
}

extern "C" void WS_SETWORK(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    u8 *destWork = *(u8 **)(script + 1);
    u8 *srcWork = *(u8 **)(script + 5);
    u8 count = script[9];
    s32 i;

    for (i = 0; i < count; i++)
        destWork[i] = srcWork[i];
    fightSeq_NextWazaSeq(10);
}

extern "C" void WS_SUBVALUE(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    u8 *work = *(u8 **)(script + 1);

    *work -= script[5];
    fightSeq_NextWazaSeq(6);
}

extern "C" void WS_ADDVALUE(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    u8 *work = *(u8 **)(script + 1);

    *work += script[5];
    fightSeq_NextWazaSeq(6);
}

extern "C" void WS_SETVALUE(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    const u32 *encodedAddress = (const u32 *)(script + 1);
    u8 *work;

    if ((*encodedAddress & FIGHT_SEQ_USER_WORK_ADDRESS_TAG_MASK) == FIGHT_SEQ_USER_WORK_ADDRESS_TAG)
        work = UserWork + (*encodedAddress & FIGHT_SEQ_USER_WORK_ADDRESS_OFFSET_MASK);
    else
        work = (u8 *)*encodedAddress;
    *work = script[5];
    fightSeq_NextWazaSeq(6);
}

extern "C" void WS_IFWNE(void)
{
    u8 matchCount = 0;
    u8 *script = fightSeq_GetWazaSeq();
    u8 *work = *(u8 **)(script + 1);
    u8 *value = *(u8 **)(script + 5);
    u8 count = script[9];
    u8 *jump = *(u8 **)(script + 10);
    u8 i;

    for (i = 0; i < count; i++) {
        if (*work == *value)
            matchCount++;
        work++;
        value++;
    }
    if (matchCount != count)
        fightSeq_JumpWazaSeq(jump);
    else
        fightSeq_NextWazaSeq(14);
}

extern "C" void WS_IFWEQ(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    u8 *work = *(u8 **)(script + 1);
    u8 *value = *(u8 **)(script + 5);
    u8 *jump;
    u8 count = script[9];
    u8 i;

    jump = *(u8 **)(script + 10);
    for (i = 0; i < count; i++) {
        if (*work != *value) {
            fightSeq_NextWazaSeq(14);
            break;
        }
        work++;
        value++;
    }
    if (i == count)
        fightSeq_JumpWazaSeq(jump);
}

extern "C" void WS_IF32(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    u8 *jump;
    u32 value;
    u8 condition;
    u32 *work;
    u32 address;

    address = *(u32 *)(script + 2);
    if ((address & FIGHT_SEQ_USER_WORK_ADDRESS_TAG_MASK) == FIGHT_SEQ_USER_WORK_ADDRESS_TAG)
        work = (u32 *)(UserWork + (address & FIGHT_SEQ_USER_WORK_ADDRESS_OFFSET_MASK));
    else
        work = (u32 *)address;
    condition = script[1];
    value = *(u32 *)(script + 6);
    jump = *(u8 **)(script + 10);

    fightSeq_NextWazaSeq(14);
    switch (condition) {
    case FIGHT_SEQ_COMPARE_EQUAL:
        if (*work == value)
            fightSeq_JumpWazaSeq(jump);
        break;
    case FIGHT_SEQ_COMPARE_NOT_EQUAL:
        if (*work != value)
            fightSeq_JumpWazaSeq(jump);
        break;
    case FIGHT_SEQ_COMPARE_GREATER:
        if (*work > value)
            fightSeq_JumpWazaSeq(jump);
        break;
    case FIGHT_SEQ_COMPARE_LESS:
        if (*work < value)
            fightSeq_JumpWazaSeq(jump);
        break;
    case FIGHT_SEQ_COMPARE_ANY_BIT:
        if (*work & value)
            fightSeq_JumpWazaSeq(jump);
        break;
    case FIGHT_SEQ_COMPARE_NO_BIT:
        if ((*work & value) == 0)
            fightSeq_JumpWazaSeq(jump);
        break;
    }
}

extern "C" void WS_IF16(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    u8 *jump;
    u16 value;
    u8 condition;
    u16 *work;
    u32 address;

    address = *(u32 *)(script + 2);
    if ((address & FIGHT_SEQ_USER_WORK_ADDRESS_TAG_MASK) == FIGHT_SEQ_USER_WORK_ADDRESS_TAG)
        work = (u16 *)(UserWork + (address & FIGHT_SEQ_USER_WORK_ADDRESS_OFFSET_MASK));
    else
        work = (u16 *)address;
    condition = script[1];
    value = *(u16 *)(script + 6);
    jump = *(u8 **)(script + 8);

    fightSeq_NextWazaSeq(12);
    switch (condition) {
    case FIGHT_SEQ_COMPARE_EQUAL:
        if (*work == value)
            fightSeq_JumpWazaSeq(jump);
        break;
    case FIGHT_SEQ_COMPARE_NOT_EQUAL:
        if (*work != value)
            fightSeq_JumpWazaSeq(jump);
        break;
    case FIGHT_SEQ_COMPARE_GREATER:
        if (*work > value)
            fightSeq_JumpWazaSeq(jump);
        break;
    case FIGHT_SEQ_COMPARE_LESS:
        if (*work < value)
            fightSeq_JumpWazaSeq(jump);
        break;
    case FIGHT_SEQ_COMPARE_ANY_BIT:
        if (*work & value)
            fightSeq_JumpWazaSeq(jump);
        break;
    case FIGHT_SEQ_COMPARE_NO_BIT:
        if ((*work & value) == 0)
            fightSeq_JumpWazaSeq(jump);
        break;
    }
}

extern "C" void WS_IF8(void)
{
    u8 *script = fightSeq_GetWazaSeq();
    u8 *jump;
    u8 value;
    u8 condition;
    u8 *work;
    u32 address;

    address = *(u32 *)(script + 2);
    if ((address & FIGHT_SEQ_USER_WORK_ADDRESS_TAG_MASK) == FIGHT_SEQ_USER_WORK_ADDRESS_TAG)
        work = UserWork + (address & FIGHT_SEQ_USER_WORK_ADDRESS_OFFSET_MASK);
    else
        work = (u8 *)address;
    condition = script[1];
    value = script[6];
    jump = *(u8 **)(script + 7);

    fightSeq_NextWazaSeq(11);
    switch (condition) {
    case FIGHT_SEQ_COMPARE_EQUAL:
        if (*work == value)
            fightSeq_JumpWazaSeq(jump);
        break;
    case FIGHT_SEQ_COMPARE_NOT_EQUAL:
        if (*work != value)
            fightSeq_JumpWazaSeq(jump);
        break;
    case FIGHT_SEQ_COMPARE_GREATER:
        if (*work > value)
            fightSeq_JumpWazaSeq(jump);
        break;
    case FIGHT_SEQ_COMPARE_LESS:
        if (*work < value)
            fightSeq_JumpWazaSeq(jump);
        break;
    case FIGHT_SEQ_COMPARE_ANY_BIT:
        if (*work & value)
            fightSeq_JumpWazaSeq(jump);
        break;
    case FIGHT_SEQ_COMPARE_NO_BIT:
        if ((*work & value) == 0)
            fightSeq_JumpWazaSeq(jump);
        break;
    }
}

extern "C" void WS_JUMP(void)
{
    fightSeq_JumpWazaSeq(*(u8 **)(fightSeq_GetWazaSeq() + 1));
}

extern "C" void WS_LOOP(void)
{
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr((FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0));
    u8 *script = fightSeq_GetWazaSeq();
    s16 count = fightWaza_GetKaisuu(waza);

    count -= 1;
    if (count < 0)
        count = 0;
    if (count == 0)
        fightSeq_NextWazaSeq(5);
    else
        fightSeq_JumpWazaSeq(*(u8 **)(script + 1));
    fightWaza_SetKaisuu(waza, count);
}

extern "C" void WS_LOOPCNT(void)
{
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr((FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0));

    fightWaza_SetKaisuu(waza, fightSeq_GetWazaSeq()[1]);
    fightSeq_NextWazaSeq(2);
}

extern "C" void WS_LOOP_INIT(void)
{
    FIGHT_WAZA *waza = fightOutPokemon_GetFightWazaPtr((FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0));

    fightSeq_GetWazaSeq();
    fightSeqLoopInitAct(waza);
    fightSeq_NextWazaSeq(1);
}

void fightSeqLoopInitAct(FIGHT_WAZA *waza)
{
    fightWazaInitLoop(waza);
    fightSeqWazaWork[SEQ_WORK_ADDITIONAL_EFFECT] = 0;
    ServerStatusFlag &= ~FIGHT_SEQ_FLAG_FAINT_PENDING;
    fightSeqWazaWork[SEQ_MOVE_MISS_REASON] = 0;
    ServerStatusFlag &= ~FIGHT_SEQ_FLAG_SYNCHRONIZE_PENDING;
}

u8 _fightSeqZenmetuCheckSubFightOutPokemon(void *data, u16 fightType, void *argument);
u8 _fightSeqZenmetuCheckSubFightTrainer(void *data, u16 fightType, void *argument);

extern u8 fightSeqKizetuIrekaeWazaSeq[];

extern "C" void WS_ZENMETSU_CHECK(void)
{
    const s32 commandSize = FIGHT_WAZA_SEQ_OPCODE_SIZE + sizeof(u32);
    u8 *script;
    u8 bIrekaeCheck;
    FightOutPokemon *attacker;
    u16 trainerNum;
    u16 entryPokemonNum;
    u16 wazaDataId;

    script = fightSeq_GetWazaSeq();
    bIrekaeCheck = (*(u32 *)(script + FIGHT_WAZA_SEQ_OPCODE_SIZE) != 0);
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    wazaDataId = fightOutPokemon_GetUseWazaDataId(attacker);
    trainerNum = fightFloor_GetFightTypeTrainerNum(0);
    entryPokemonNum = fightFloor_GetFightTypeEntryPokemonNum(0);

    if (fightSideGetFightPokemonNokoriHp((FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_HOST_ENEMY_SIDE, 0),
                                         trainerNum, entryPokemonNum) == 0)
        fightFloorSetFightResultId(0, kFightResultHostVictory);
    if (fightSideGetFightPokemonNokoriHp((FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_HOST_SIDE, 0),
                                         trainerNum, entryPokemonNum) == 0)
        fightFloorSetFightResultId(0, kFightResultOtherSideVictory);

    if (fightGetFightResultId() != kFightResultUndecided) {
        if (fightSeqRegulationZenmetuCheck(wazaDataId) == 1 &&
            fightGetFightResultId() == kFightResultOtherDraw) {
            void *ownSide;

            fightFloorSetFightResultId(0, kFightResultUndecided);
            ownSide = fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, attacker);
            if (fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_HOST_SIDE, 0) == ownSide)
                fightFloorSetFightResultId(0, kFightResultOtherSideVictory);
            else
                fightFloorSetFightResultId(0, kFightResultHostVictory);
        }
    } else if (bIrekaeCheck == 1) {
        if (fightFloorIsIrekaeFightOutPokemon(0) != FIGHT_FLOOR_IREKAE_RESULT_NONE) {
            fightMainDebugMenu();
            if (fightGetFightResultId() != kFightResultUndecided) {
                fightSeq_NextWazaSeq(commandSize);
                return;
            }
            if (fightFloorIsUseFightTimerCommand(0) == 1) {
                fightTimerCommandInit();
                fightTimerCommandStart();
            }
            fightMainAllCamera(0, 0);
            fightFloorLoopValidFightTrainer(0, _fightSeqZenmetuCheckSubFightTrainer, 0, FIGHT_FLOOR_TRAINER_VISIT_THREADED);
            fightMenuCloseInfoMenu(0);
            if (fightFloorIsUseFightTimerCommand(0) == 1) {
                fightTimerCommandBlock();
                fightTimerCommandTerminate();
            }
            if (fightGetFightResultId() != kFightResultUndecided) {
                fightSeq_NextWazaSeq(commandSize);
                return;
            }
        }
        fightFloorLoopValidFightOutPokemon(0, _fightSeqZenmetuCheckSubFightOutPokemon, 0, FIGHT_FLOOR_COMBATANT_VISIT_TRAINER_ORDER);
    }
    fightSeq_NextWazaSeq(commandSize);
}

u8 _fightSeqZenmetuCheckSubFightOutPokemon(void *data, u16 fightType, void *argument)
{
    FightOutPokemon *pokemon;
    FightPokemon *motoFightPokemon;
    FightPokemon *fightPokemon;
    Pokemon *motoPokemon;
    Pokemon *buffPokemon;
    u8 kizetuFlag;
    u8 hokakuFlag;
    s16 irekaeTargetEntryId;

    pokemon = (FightOutPokemon *)data;
    fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, pokemon);
    fightFloorGetFightOutPokemonPtrToHeroPtr(0, pokemon);
    motoFightPokemon = fightOutPokemon_GetMotoFightPokemonPtr(pokemon);
    fightPokemon = fightOutPokemon_GetFightPokemonPtr(pokemon);
    motoPokemon = fightPokemon_GetMotoPokemonPtr(motoFightPokemon);
    buffPokemon = fightPokemon_GetPokemonBuffPtr(motoFightPokemon);
    kizetuFlag = fightOutPokemon_GetKizetuFlag(pokemon);
    hokakuFlag = fightPokemon_GetHokakuFlag(fightPokemon);

    if (fightOutPokemonCheckFightOut(pokemon) == 0) {
        irekaeTargetEntryId = fightOutPokemon_GetIrekaeTargetEntryId(pokemon);
        if (irekaeTargetEntryId < 0) {
            if (kizetuFlag == 1) {
                fightOutPokemonInit(pokemon);
            }
            if (hokakuFlag == 1) {
                pokemonInit(motoPokemon);
                pokemonInit(buffPokemon);
                fightPokemonInit(motoFightPokemon);
                fightPokemonInit(fightPokemon);
                fightOutPokemonInit(pokemon);
            }
        } else {
            fightFloor_SetIrekaePokemonPtr(0, pokemon);
            fightFloor_SetKizetuPokemonPtr(0, pokemon);
            if (hokakuFlag == 1) {
                pokemonInit(motoPokemon);
                pokemonInit(buffPokemon);
                fightPokemonInit(motoFightPokemon);
                fightPokemonInit(fightPokemon);
            }
            fightSeq_CallWazaSeq(fightSeqKizetuIrekaeWazaSeq);
        }
    }
    return 1;
}

u8 _fightSeqZenmetuCheckSubFightTrainer(void *data, u16 fightType, void *argument)
{
    u16 index;
    FIGHT_TRAINER *trainer;
    FightOutPokemon *pokemon;
    FightPokemon *temotiFightPokemon;
    FightPokemon *irekaePokemon;
    s16 irekaeTargetEntryId;
    s16 temotiBanme;
    u16 fightoutPokemonNum;

    trainer = (FIGHT_TRAINER *)data;
    if (fightGetFightResultId() != kFightResultUndecided) {
        return 1;
    }
    if (fightTrainerCheckValid(trainer) == 0) {
        return 1;
    }

    fightoutPokemonNum = fightFloor_GetFightTypeFightoutPokemonNum(0);
    for (index = 0; index < fightoutPokemonNum; index++) {
        u16 searchIndex;

        pokemon = fightTrainer_GetFightoutPokemonPtr(trainer, index);
        if (pokemon == 0) {
            continue;
        }
        if (fightOutPokemonCheckFightOut(pokemon) == 1) {
            continue;
        }
        if (fightOutPokemon_GetIrekaetaFlag(pokemon) == 1) {
            continue;
        }

        searchIndex = 0;
        if (fightTrainerSearchIrekaeFightPokemon(trainer, &searchIndex) == 0) {
            break;
        }

        irekaeTargetEntryId = FIGHT_OUT_POKEMON_IREKAE_TARGET_NONE;
        irekaePokemon = 0;
        if (fightOutPokemonCheckValid(pokemon) == 0) {
            temotiBanme = fightTrainerGetFightOutPokemonToTemotiBanme(trainer, pokemon);
            temotiFightPokemon = fightTrainer_GetFightPokemonPtr(trainer, temotiBanme);
            if (fightPokemonCheckFightOut(temotiFightPokemon) == 1) {
                irekaePokemon = temotiFightPokemon;
                irekaeTargetEntryId = fightPokemon_GetEntryId(temotiFightPokemon);
            }
        }

        if (irekaePokemon == 0) {
            irekaeTargetEntryId = fightTrainerSelectIrekaeFightPokemon(trainer, fightType, false, pokemon);
            if (irekaeTargetEntryId < 0) {
                if (irekaeTargetEntryId == FIGHT_TRAINER_IREKAE_SELECT_COMM_ERROR) {
                    fightFloorSetTuusinErrorFightResult(0);
                }
                break;
            }
            fightTrainerGetEntryIdToFightPokemonPtr(trainer, irekaeTargetEntryId);
        }

        if (fightOutPokemonCheckValid(pokemon) == 0) {
            temotiBanme = fightTrainerGetFightOutPokemonToTemotiBanme(trainer, pokemon);
            fightOutPokemonCreate(pokemon,
                                  fightTrainer_GetFightPokemonPtr(trainer, temotiBanme),
                                  0);
            fightOutPokemon_SetKizetuFlag(pokemon, 1);
        }

        fightOutPokemon_SetIrekaeTargetEntryId(pokemon, irekaeTargetEntryId);
        fightOutPokemon_SetIrekaetaFlag(pokemon, 1);
    }
    return 1;
}
