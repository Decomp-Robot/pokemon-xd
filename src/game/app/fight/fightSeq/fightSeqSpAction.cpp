#include <types.h>
#include <GSmsg.h>
#include <GSsndPlayback.h>
#include <GSthread.h>
#include <Pokemon.h>
#include <battleGrid.h>
#include <darkPokemon.h>
#include <fightEncountData.h>
#include <fightFloor.h>
#include <fightMenu.h>
#include <fightOutPokemon.h>
#include <fightPokemonBios.h>
#include <fightPokemon.h>
#include <fightSeq.h>
#include <fightSide.h>
#include <fightTarget.h>
#include <fightTrainer.h>
#include <fightTrainerDB.h>
#include <fightWaza.h>
#include <hero.h>
#include <itemFightItem.h>
#include <itemUse2Pokemon.h>
#include <joutaiData.h>
#include <messageIds.h>
#include <menuFace.h>
#include <msgctrl.h>
#include <pokemonDB.h>
#include <script.h>
#include <sound.h>
#include <musyx/musyx.h>
#include <soundIds.h>
#include <waza.h>
#include <wazaDB.h>
#include <wazaSequence.h>
#include <winMsg.h>
#include <zokusei.h>
#include <app/fight/fightTrainerBios.h>

enum FightSeqSubroutine {
    FIGHT_SEQ_SUBROUTINE_CLEAR_RETAINED_STATUS,
    FIGHT_SEQ_SUBROUTINE_FOLLOW_ME,
    FIGHT_SEQ_SUBROUTINE_CHECK_ESCAPE,
    FIGHT_SEQ_SUBROUTINE_SELECT_DEFENDER,
    FIGHT_SEQ_SUBROUTINE_CHECK_FAINT,
    FIGHT_SEQ_SUBROUTINE_NO_ACTION,
    FIGHT_SEQ_SUBROUTINE_CLEAR_INVALID_CHOICE_LOCK,
    FIGHT_SEQ_SUBROUTINE_REFRESH_STATUS_MENU
};

enum FightSeqHpRate {
    FIGHT_SEQ_HP_RATE_SAFE,
    FIGHT_SEQ_HP_RATE_CAUTION,
    FIGHT_SEQ_HP_RATE_DANGER,
    FIGHT_SEQ_HP_RATE_CRITICAL,
    FIGHT_SEQ_HP_RATE_NON_HERO,
    FIGHT_SEQ_HP_RATE_LINK_OR_NO_TRAINER_PREFIX
};

enum FightSeqReshuffleMessage {
    FIGHT_SEQ_RESHUFFLE_MESSAGE_NO_UPDATE = 1,
    FIGHT_SEQ_RESHUFFLE_MESSAGE_SET_NAMES
};

extern "C" void WS_TOKUSEI_SET(void) {
    u8 *seq = fightSeq_GetWazaSeq();
    FightOutPokemon *target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);
    FightPokemon *pokemon = fightOutPokemon_GetFightPokemonPtr(target);
    FIGHT_TRAINER *trainer = fightFloorGetFightPokemonPtrToFightTrainerPtr(0, pokemon);
    FIGHT_TRAINER *opponent1 = (FIGHT_TRAINER *)fightTargetGetPtr(FIGHT_TARGET_ID_OPPONENT_TRAINER_1, trainer, fightFloor_GetFightType(0));
    FIGHT_TRAINER *opponent2 = (FIGHT_TRAINER *)fightTargetGetPtr(FIGHT_TARGET_ID_OPPONENT_TRAINER_2, trainer, fightFloor_GetFightType(0));
    s16 entryId = fightPokemon_GetEntryId(pokemon);

    if (opponent1 != NULL && fightTrainerAiDB_GetParamStoreFlag(fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(opponent1))) == 1) {
        fightTrainer_SetEnemyTokuseiFlag(opponent1, entryId, 1);
        fightTrainer_SetEnemyStoreTokuseiData(opponent1, entryId, fightOutPokemon_GetTokuseiDataId(target));
    }
    if (opponent2 != NULL && fightTrainerAiDB_GetParamStoreFlag(fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(opponent2))) == 1) {
        fightTrainer_SetEnemyTokuseiFlag(opponent2, entryId, 1);
        fightTrainer_SetEnemyStoreTokuseiData(opponent1, entryId, fightOutPokemon_GetTokuseiDataId(target));
    }
    fightSeq_NextWazaSeq(2);
}

extern "C" void WS_SUBROUTINE_CALL(void) {
    FightOutPokemon *defender;
    FIGHT_TRAINER *trainer;
    FightOutPokemon *fightOut;
    u16 lockedMoveId;
    Pokemon *pokemon;
    u8 *seq;
    FightOutPokemon *target;
    u8 fightType;
    FightPokemon *expPokemon;
    u16 wazaId;
    fightType = (u8)fightFloor_GetFightType(0);
    seq = fightSeq_GetWazaSeq();
    target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);
    wazaId = fightOutPokemon_GetUseWazaDataId(target);

    switch (seq[2]) {
    case FIGHT_SEQ_SUBROUTINE_CLEAR_RETAINED_STATUS:
        fightOutPokemonInitJoutaiKeep(target);
        break;
    case FIGHT_SEQ_SUBROUTINE_FOLLOW_ME: {
        fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
        defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
        fightFloor_SetAttackPokemonPtr(0, defender);
        defender = fightSeqGetEnemyFightSideKonoyubitomareFightOutPokemonPtr(defender);
        if (defender == NULL) {
            defender = target;
        }
        fightFloor_SetDefPokemonAndAtkFightWazaTargetId(0, defender);
        break;
    }
    case FIGHT_SEQ_SUBROUTINE_CHECK_ESCAPE:
        fightSeqWazaWork[0] = EscapeNGCheck((FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0));
        break;
    case FIGHT_SEQ_SUBROUTINE_SELECT_DEFENDER: {
        FightOutPokemon *defense = fightSeqSelectDefensePokemonPtr(target, wazaId, fightType, NULL, FIGHT_WAZA_TARGET_SELECT,
            FIGHT_WAZA_TARGET_CHECK_REDIRECT, FIGHT_WAZA_RANGE_DEFAULT);
        if (defense != NULL) {
            fightFloor_SetDefPokemonAndAtkFightWazaTargetId(0, defense);
        }
        break;
    }
    case FIGHT_SEQ_SUBROUTINE_CHECK_FAINT:
        if (fightOutPokemon_GetKizetuFlag(target) == 1) {
            fightSeqWazaWork[0] = 1;
        } else {
            fightSeqWazaWork[0] = 0;
        }
        break;
    case FIGHT_SEQ_SUBROUTINE_NO_ACTION:
        break;
    case FIGHT_SEQ_SUBROUTINE_CLEAR_INVALID_CHOICE_LOCK: {
        if ((expPokemon = get_exp_fight_pokemon_ptr) != NULL) {
            trainer = fightFloorGetFightPokemonPtrToFightTrainerPtr(0, expPokemon);
            if (trainer != NULL) {
                fightOut = fightTrainerCheckFightPokemonFightOut(trainer, expPokemon);
                if (fightOut != NULL && fightOutPokemonIsJoutaiDataId(fightOut, JOUTAI_CHOICE_ITEM_LOCK) == 1) {
                    lockedMoveId = fightOutPokemonGetIdBuffJoutaiDataId(fightOut, JOUTAI_CHOICE_ITEM_LOCK);
                    pokemon = fightOutPokemonGetPokemonPtr(fightOut);
                    if (pokemonSearchWazaDataId(pokemon, lockedMoveId) < 0) {
                        fightOutPokemonInitJoutaiDataId(fightOut, JOUTAI_CHOICE_ITEM_LOCK);
                    }
                }
            }
        }
        break;
    }
    case FIGHT_SEQ_SUBROUTINE_REFRESH_STATUS_MENU:
        fightMenuFightOutPokemonOpenStatusMenu(target, fightType, 1);
        fightMenuFightOutPokemonCloseStatusMenuAnotherMine(0, target, fightType, 0, 1);
        break;
    }
    fightSeq_NextWazaSeq(3);
}

extern "C" void WS_STATUS_RECOVER(void) {
    ITEMUSE2POKEMON_LOG1 log[ITEMUSE2POKEMON_LOG_MAX];
    FightOutPokemon *target;
    FightPokemon *fightPokemon;
    FightPokemon *motoPokemon;
    Pokemon *pokemon;
    FIGHT_WAZA *wazaPtr;
    s32 recoveredHp;
    u16 itemId;
    u16 oldHp;
    u8 itemType;
    NullSequence *seqPtr;
    s16 count;
    u16 i;

    recoveredHp = 0;
    fightSeq_GetWazaSeq();
    target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    wazaPtr = fightOutPokemon_GetFightWazaPtr(target);
    fightPokemon = fightOutPokemon_GetFightPokemonPtr(target);
    motoPokemon = fightOutPokemon_GetMotoFightPokemonPtr(target);
    pokemon = fightPokemonGetPokemonPtr(fightPokemon);
    oldHp = pokemon_GetHp(pokemon);
    itemId = fightItem_GetItemDataId(fightOutPokemon_GetFightItemPtr(target));
    itemType = fightSeqGetItemType(itemId, target);
    seqPtr = fightOutPokemon_GetSequencePtr(target);

    count = itemUse2Pokemon(log, NULL, motoPokemon, itemId, 0);

    if (itemType == FIGHT_SEQ_ITEM_TYPE_SPECIAL || itemType == FIGHT_SEQ_ITEM_TYPE_HP_UP) {
        for (i = 0; i < count; i++) {
            if (log[i].mEffect == ITEMUSE_EFFECT_HP_RECOVERED) {
                recoveredHp = log[i].mValue;
            }
        }
        pokemon_SetHp(pokemon, oldHp);
        recoveredHp = -recoveredHp;
        fightWaza_SetDamage(wazaPtr, recoveredHp);
    }
    for (i = 0; i < count; i++) {
        if (log[i].mEffect == ITEMUSE_EFFECT_FREEZE_CURED) {
            Sequence_ResetStatus(seqPtr, MODEL_SEQUENCE_STATUS_FREEZE);
        }
        if (log[i].mEffect == ITEMUSE_EFFECT_SLEEP_CURED) {
            Sequence_ResetStatus(seqPtr, MODEL_SEQUENCE_STATUS_SLEEP);
        }
    }
    fightSeq_NextWazaSeq(1);
}

extern "C" void WS_POKE_HPDEC_RATE(void) {
    u8 *seq = fightSeq_GetWazaSeq();
    FightOutPokemon *target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);
    FIGHT_TRAINER *trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, target);
    bool isGcHero = fightOutPokemonIsGcHeroFightOutPokemon(target) == 1;
    bool isLinkOrNoTrainerPrefix = fightFloorIsNowEncountTuusinTaisen(0) == 1;

    if (fightTrainerGetPrefixNamePtr(trainer) == NULL && isGcHero == 0) {
        isLinkOrNoTrainerPrefix = 1;
    }
    fightMsgctrlSetValue(MSGCTRL_VALUE_ENEMY_MONS, (u32)fightOutPokemonGetNicknamePtr(target));
    fightMsgctrlSetValue(MSGCTRL_VALUE_EV_STRING_0, (u32)fightOutPokemonGetNicknamePtr(target));
    fightMsgctrlSetValue(MSGCTRL_VALUE_TRAINER_TYPE, (u32)fightTrainerGetPrefixNamePtr(trainer));
    fightMsgctrlSetValue(MSGCTRL_VALUE_TRAINER_NAME, (u32)fightTrainerGetNamePtr(trainer));
    fightMsgctrlSetValue(MSGCTRL_VALUE_TRAINER_ENEMY_NAME, (u32)fightTrainerGetNamePtr(trainer));

    if (isLinkOrNoTrainerPrefix == 1) {
        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_HP_RATE_LINK_OR_NO_TRAINER_PREFIX;
    } else if (isGcHero == 1) {
        s32 rate = fightFloorGetEnemyFightSideManyDamageHpRate(0, target);
        if (rate < 0) {
            fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_HP_RATE_CAUTION;
        } else if (rate == 0) {
            fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_HP_RATE_SAFE;
        } else if (rate < 30) {
            fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_HP_RATE_CAUTION;
        } else if (rate < 70) {
            fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_HP_RATE_DANGER;
        } else {
            fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_HP_RATE_CRITICAL;
        }
    } else {
        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_HP_RATE_NON_HERO;
    }
    fightSeq_NextWazaSeq(2);
}

extern "C" void WS_POKE_HPMAX_RATE(void) {
    u8 *seq = fightSeq_GetWazaSeq();
    FightOutPokemon *target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);
    FIGHT_TRAINER *trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, target);
    bool isGcHero = fightOutPokemonIsGcHeroFightOutPokemon(target) == 1;
    bool isLinkOrNoTrainerPrefix = fightFloorIsNowEncountTuusinTaisen(0) == 1;

    if (fightTrainerGetPrefixNamePtr(trainer) == NULL && isGcHero == 0) {
        isLinkOrNoTrainerPrefix = 1;
    }
    fightMsgctrlSetValue(MSGCTRL_VALUE_ENEMY_MONS, (u32)fightOutPokemonGetNicknamePtr(target));
    fightMsgctrlSetValue(MSGCTRL_VALUE_EV_STRING_0, (u32)fightOutPokemonGetNicknamePtr(target));
    fightMsgctrlSetValue(MSGCTRL_VALUE_TRAINER_TYPE, (u32)fightTrainerGetPrefixNamePtr(trainer));
    fightMsgctrlSetValue(MSGCTRL_VALUE_TRAINER_NAME, (u32)fightTrainerGetNamePtr(trainer));
    fightMsgctrlSetValue(MSGCTRL_VALUE_TRAINER_ENEMY_NAME, (u32)fightTrainerGetNamePtr(trainer));

    if (isLinkOrNoTrainerPrefix == 1) {
        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_HP_RATE_LINK_OR_NO_TRAINER_PREFIX;
    } else if (isGcHero == 1) {
        s32 rate = fightFloorGetEnemyFightSideLittleNokoriHpRate(0, target);
        if (rate >= 70 || rate < 0) {
            fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_HP_RATE_SAFE;
        } else if (rate >= 40) {
            fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_HP_RATE_CAUTION;
        } else if (rate >= 10) {
            fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_HP_RATE_DANGER;
        } else {
            fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_HP_RATE_CRITICAL;
        }
    } else {
        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_HP_RATE_NON_HERO;
    }
    fightSeq_NextWazaSeq(2);
}

extern "C" void WS_ESCAPE_CHECK(void) {
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(5);
}

extern "C" void WS_TOKUSYUNO_SET(void) {
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(1);
}

extern "C" void WS_VANISH_OFF(void) {
    u8 *seq = fightSeq_GetWazaSeq();
    FightOutPokemon *target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);
    if (target != NULL) {
        fightSeqVanishOff(target);
    }
    fightSeq_NextWazaSeq(2);
}

void fightSeqVanishOff(FightOutPokemon *pokemon) {
    fightOutPokemonSetVisibility(pokemon, 1);
    NullSequence *seqPtr = fightOutPokemon_GetSequencePtr(pokemon);
    if (seqPtr != NULL) {
        Sequence_ResetStatus(seqPtr, MODEL_SEQUENCE_STATUS_VANISH);
    }
}

extern "C" void WS_GET_RESHUFFLE_CLIENT(void) {
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(1);
}

extern "C" void WS_EXPFLAG_CLEAR(void) {
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(1);
}

extern "C" void WS_STATUS_WINDOW(void) {
    FightPokemon *expPokemon = get_exp_fight_pokemon_ptr;
    fightSeq_GetWazaSeq();
    MENU_LVUP_STATUS status;
    MENU_LVUP_STATUS diff;
    fightPokemonToMenuLvupStatus(expPokemon, &status);
    fightMenuSubMenuLvupStatus(&status, &old_menu_lvup_status, &diff);
    fightMenuOpenLevelUpStatusMenu(&diff, 1);
    fightMenuOpenLevelUpStatusMenu(&status, 0);
    fightMenuCloseLevelUpStatusMenu();
    fightSeq_NextWazaSeq(1);
}

extern "C" void WS_RESHUFFLE_NICKNAME(void) {
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(1);
}

extern "C" void WS_KILLITEM(void) {
    u8 *seq = fightSeq_GetWazaSeq();
    FightOutPokemon *target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);
    fightOutPokemonDoItemSoubi(target, ITEM_NONE, 0, 1);
    fightSeqCheckSetHensinBuffToMotoPokemon(target, POKEMON_STATUS_FIELD_HELD_ITEM);
    fightSeq_NextWazaSeq(2);
}

extern "C" void WS_KORAERU_CHECK(void) {
    fightSeq_GetWazaSeq();
    fightSeqDamageLoss(1, 0);
    fightSeq_NextWazaSeq(1);
}

u8 _WsScaEndSetSub(void *pokemon, u16 value, void *arg);

extern "C" void WS_SCA_END_SET(void) {
    fightSeq_GetWazaSeq();
    fightFloorLoopValidFightOutPokemon(0, _WsScaEndSetSub, 0, 0);
    fightSeq_NextWazaSeq(1);
}

u8 _WsScaEndSetSub(void *pokemon, u16 value, void *arg) {
    fightOutPokemon_SetFightActionFlag((FightOutPokemon *)pokemon, 1);
    return 1;
}

extern "C" void WS_YES_NO_WINDOW(void) {
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(1);
}

extern "C" void WS_STATUS_EFFECT_DIRECT(void) {
    u8 *seq = fightSeq_GetWazaSeq();
    FightOutPokemon *target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);
    u32 effect = *(u32 *)(seq + 3);
    if ((ServerStatusFlag & FIGHT_SEQ_EFFECT_ANIMATION_FLAG) == 0 && effect == WAZA_FIGHT_EFFECT_CONFUSION) {
        fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_CONFUSION, target, 0, 1);
    }
    fightSeq_NextWazaSeq(7);
}

extern "C" void WS_STATUS_EFFECT2(void) {
    fightFloor_GetFightType(0);
    u8 *seq = fightSeq_GetWazaSeq();
    FightOutPokemon *target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);
    u32 status = *(u32 *)(seq + 2);

    if ((ServerStatusFlag & FIGHT_SEQ_EFFECT_ANIMATION_FLAG) == 0) {
        if (status == JOUTAI_CONFUSION) {
            fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_CONFUSION, target, 0, 1);
        }
        if (status == JOUTAI_CURSE) {
            fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_CURSE, target, 0, 1);
        }
        if (status == JOUTAI_AKUMU) {
            fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_NIGHTMARE, target, 0, 1);
        }
        if (status == JOUTAI_INFATUATION) {
            fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_INFATUATION, target, 0, 1);
        }
    }
    fightSeq_NextWazaSeq(6);
}

extern "C" void WS_STATUS_EFFECT(void) {
    fightFloor_GetFightType(0);
    u8 *seq = fightSeq_GetWazaSeq();
    FightOutPokemon *target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);

    if ((ServerStatusFlag & FIGHT_SEQ_EFFECT_ANIMATION_FLAG) == 0) {
        if (fightOutPokemonIsJoutaiDataId(target, JOUTAI_SLEEP) == 1) {
            fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_SLEEP, target, 0, 1);
        }
        if (fightOutPokemonIsJoutaiDataId(target, JOUTAI_PARALYSIS) == 1) {
            fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_PARALYSIS, target, 0, 1);
        }
        if (fightOutPokemonIsJoutaiDataId(target, JOUTAI_FREEZE) == 1) {
            fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_FREEZE, target, 0, 1);
        }
        if (fightOutPokemonIsJoutaiDataId(target, JOUTAI_BURN) == 1) {
            fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_BURN, target, 0, 1);
        }
        if (fightOutPokemonIsJoutaiDataId(target, JOUTAI_POISON) == 1) {
            fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_POISON, target, 0, 1);
        }
        if (fightOutPokemonIsJoutaiDataId(target, JOUTAI_BAD_POISON) == 1) {
            fightSeqFightOutPokemonEffect(FIGHT_SEQ_FIGHT_EFFECT_BAD_POISON, target, 0, 1);
        }
    }
    fightSeq_NextWazaSeq(2);
}

extern "C" void WS_WAZASEQADRS(void) {
    fightFloor_GetFightType(0);
    u8 *seq = fightSeq_GetWazaSeq();
    FightOutPokemon *attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    FIGHT_WAZA *wazaPtr = fightOutPokemon_GetFightWazaPtr(attacker);
    u16 pushWazaNo = PushWazaNo;
    u16 seqId = wazaDB_GetSeqId(pushWazaNo);

    if (seq[1] != 0) {
        fightWazaSetUseWazaStatus(wazaPtr, pushWazaNo);
    } else {
        fightWaza_SetMotoWazaDataId(wazaPtr, pushWazaNo);
        fightWazaSetUseWazaStatus(wazaPtr, pushWazaNo);
    }
    fightSeq_JumpWazaSeq(wazaSeqJumpTbl[seqId]);
}

extern "C" void WS_BALL_GAUGE_OFF(void) {
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(2);
}

extern "C" void WS_BALL_GAUGE_SET(void) {
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(2);
}

extern "C" void WS_INC_RECORD(void) {
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(2);
}

extern "C" void WS_SWITCH_A_D(void) {
    fightSeq_GetWazaSeq();
    fightFloorReplaceFightOutPokemonAttackToDefense(0);
    if ((ServerStatusFlag & FIGHT_SEQ_FLAG_ATTACKER_DEFENDER_SWAPPED) != 0) {
        ServerStatusFlag &= ~FIGHT_SEQ_FLAG_ATTACKER_DEFENDER_SWAPPED;
    } else {
        ServerStatusFlag |= FIGHT_SEQ_FLAG_ATTACKER_DEFENDER_SWAPPED;
    }
    fightSeq_NextWazaSeq(1);
}

extern "C" void WS_WAZA_GET(void) {
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(1);
}

extern "C" void WS_OKODUKAI_CALC(void) {
    u16 bairitu;
    u8 okaneBai;
    u8 *seq;
    FIGHT_TRAINER *trainer;
    Hero *hero;
    u8 maxLevel;
    FIGHT_TRAINER *targetTrainer;
    FightPokemon *pokemon;
    s32 kane;
    s32 i;
    u16 multi;
    seq = fightSeq_GetWazaSeq();
    u32 fightOutSlotCount = fightFloor_GetFightTypeFightoutPokemonNum(0);

    if (fightFloor_GetFightKindGetOkaneFlag(0) == 0) {
        fightSeq_JumpWazaSeq(*(u8 **)(seq + 1));
        return;
    }
    trainer = fightFloorGetGcHeroFightTrainerPtr(0);
    if (trainer == NULL) {
        fightSeq_JumpWazaSeq(*(u8 **)(seq + 1));
        return;
    }
    hero = fightTrainer_GetHeroPtr(trainer);
    if (hero == NULL) {
        fightSeq_JumpWazaSeq(*(u8 **)(seq + 1));
        return;
    }
    okaneBai = fightTrainer_GetOkaneBai(trainer);
    targetTrainer = (FIGHT_TRAINER *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OPPONENT_TRAINER_1, trainer);
    FIGHT_TRAINER_KIND_DATA *kindData = fightTrainerKindDataBiosGetPtr(fightTrainerDB_GetKindDataId(fightTrainer_GetFightTrainerDataId(targetTrainer)));
    bairitu = fightTrainerKindDataBiosGetSyoukinBairitu(kindData);

    maxLevel = 0;
    for (i = 0; i < HERO_PARTY_POKEMON_COUNT; i++) {
        pokemon = fightTrainer_GetFightPokemonPtr(targetTrainer, i);
        if (fightPokemonCheckValid(pokemon) != 0) {
            u8 level = figthPokemonGetLevel(pokemon);
            if (maxLevel < level) {
                maxLevel = level;
            }
        }
    }
    for (i = 0; i < HERO_PARTY_POKEMON_COUNT; i++) {
        pokemon = fightTrainer_GetFightPokemonPtr(trainer, i);
        if (fightPokemonCheckValid(pokemon) != 0) {
            if (fightPokemon_GetCatchEntryFlag(pokemon) == 1) {
                u8 level = figthPokemonGetLevel(pokemon);
                if (maxLevel < level) {
                    maxLevel = level;
                }
            }
        }
    }

    if (fightFloor_GetFightKindOkanePoolFlag(0) == 0) {
        if (fightOutSlotCount <= 1) {
            multi = 1;
        } else {
            multi = 2;
        }
    } else {
        multi = 4;
    }
    kane = multi * (bairitu * (maxLevel * okaneBai));

    if (fightFloor_GetFightKindOkanePoolFlag(0) == 1) {
        scriptAddPremium(kane);
        fightSeq_JumpWazaSeq(*(u8 **)(seq + 1));
        return;
    }
    heroAddPokedoru(hero, kane);
    fightMsgctrlSetValue(MSGCTRL_VALUE_DIGIT, kane);
    fightMsgctrlSetValue(MSGCTRL_VALUE_MONEY, kane);
    fightMsgctrlSetValue(MSGCTRL_VALUE_MY_NAME, heroGetStatus(hero, HERO_STATUS_NAME, 0));
    fightSeq_NextWazaSeq(5);
}

extern "C" void WS_POKE_BLINK(void) {
    u8 *seq = fightSeq_GetWazaSeq();
    FightOutPokemon *target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);
    FightOutPokemon *attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);

    if (fightWazaIsHit(fightOutPokemon_GetFightWazaPtr(attacker)) == 1) {
        if ((ServerStatusFlag & FIGHT_SEQ_FLAG_SKIP_HIT_BLINK) != 0) {
            fightSeq_NextWazaSeq(2);
            return;
        }
        if ((ServerStatusFlag & FIGHT_SEQ_EFFECT_ANIMATION_FLAG) != 0) {
            fightOutPokemonDamageEffect(target);
        }
    }
    fightSeq_NextWazaSeq(2);
}

extern "C" void WS_WAZAAKIRAME_CHECK(void) {
    u8 *seq = fightSeq_GetWazaSeq();
    if (fightMenuYesNo() == 1) {
        OboeWazaBanme++;
        fightSeq_NextWazaSeq(5);
    } else {
        fightSeq_JumpWazaSeq(*(u8 **)(seq + 1));
    }
}

extern "C" void WS_WAZAWASURE_CHECK(void) {
    s32 slot;
    u8 *seq;
    u16 wazaId;
    Pokemon *pokemon;
    pokemon = fightPokemonGetPokemonPtr(get_exp_fight_pokemon_ptr);
    seq = fightSeq_GetWazaSeq();

    if (fightMenuYesNo() == 1) {
        while (true) {
            fightMenuCloseMsg();
            slot = fightMenuWazaWasure(pokemon, OboeWazaNo);
            if (slot == POKEMON_WAZA_SLOT_NONE || slot >= POKEMON_WAZA_COUNT) {
                break;
            }
            wazaId = pokemon_GetPokemonWazaDataId(pokemon, slot);
            if (wazaDB_GetHidenFlag(wazaId) == 1) {
                if (fightMenuOpenMsg(MSG_FIGHT_CANNOT_FORGET_HIDDEN_MOVE) == 1) {
                    fightMenuCloseMsg();
                }
            } else {
                pokemonWazaCreate(pokemon, slot, OboeWazaNo);
                u16 *name = GSmsgGetStringPtr(wazaDB_GetName(wazaId));
                fightMsgctrlSetValue(MSGCTRL_VALUE_EV_STRING_1, (u32)name);
                fightMsgctrlSetValue(MSGCTRL_VALUE_SOUND_ID, SOUND_SE_FORGET_MOVE_MESSAGE);
                fightSeq_JumpWazaSeq(*(u8 **)(seq + 1));
                return;
            }
        }
    }
    fightSeq_NextWazaSeq(5);
}

extern "C" void WS_WAZAOBOE_CHECK(void) {
    const s32 exhaustedOffset = FIGHT_WAZA_SEQ_BRANCH_SIZE;
    const s32 initFlagOffset = exhaustedOffset + sizeof(u32);
    const s32 commandSize = initFlagOffset + sizeof(u8);
    u8 *learnedSequence;
    u8 *exhaustedSequence;
    FightPokemon *expPokemon;
    u8 level;
    Pokemon *pokemon;
    u8 *seq;
    expPokemon = get_exp_fight_pokemon_ptr;
    level = figthPokemonGetLevel(expPokemon);
    pokemon = fightPokemonGetPokemonPtr(expPokemon);
    seq = fightSeq_GetWazaSeq();
    learnedSequence = *(u8 **)(seq + FIGHT_WAZA_SEQ_OPCODE_SIZE);
    exhaustedSequence = *(u8 **)(seq + exhaustedOffset);

    if (seq[initFlagOffset] != 0) {
        OboeWazaBanme = pokemonGetOboeWazaDataBanme(pokemon, level);
    }
    while (true) {
        s8 result = pokemonOboeWaza(pokemon, level, 0, &OboeWazaBanme);
        if (result == POKEMON_WAZA_LEARN_NO_FREE_SLOT) {
            OboeWazaNo = pokemonGetOboeWazaDataId(pokemon, level, &OboeWazaBanme);
            fightSeq_NextWazaSeq(commandSize);
            return;
        }
        if (result == POKEMON_WAZA_LEARN_SKIPPED) {
            OboeWazaBanme++;
            continue;
        }
        if (result == POKEMON_WAZA_LEARN_NO_MORE_MOVES) {
            fightSeq_JumpWazaSeq(exhaustedSequence);
            return;
        }
        OboeWazaBanme++;
        OboeWazaNo = pokemon_GetPokemonWazaDataId(pokemon, result);
        fightSeq_JumpWazaSeq(learnedSequence);
        return;
    }
}

extern "C" void WS_OBOEWAZANO_SET(void) {
    FightPokemon *expPokemon = get_exp_fight_pokemon_ptr;
    u16 *wazaName = GSmsgGetStringPtr(wazaDB_GetName(OboeWazaNo));
    u16 *nickname = fightPokemonGetNicknamePtr(expPokemon);
    fightSeq_GetWazaSeq();
    fightMsgctrlSetValue(MSGCTRL_VALUE_EV_STRING_0, (u32)nickname);
    fightMsgctrlSetValue(MSGCTRL_VALUE_EV_STRING_1, (u32)wazaName);
    fightSeq_NextWazaSeq(1);
}

extern "C" void WS_POKEDELACTOR(void) {
    FightOutPokemon *target;
    u8 fightType;
    u8 *seq;
    fightType = (u8)fightFloor_GetFightType(0);
    seq = fightSeq_GetWazaSeq();
    target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);

    if (fightOutPokemonCheckFightOut(target) == 1) {
        fightOutPokemonModosuEffect(target, FIGHT_WITHDRAW_LOAD);
        fightMenuFightOutPokemonOpenStatusMenu(target, fightType, 1);
        fightMenuFightOutPokemonCloseStatusMenuAnotherMine(0, target, fightType, 0, 1);
        fightOutPokemonModosuEffect(target, FIGHT_WITHDRAW_START);
        fightOutPokemonModosuEffect(target, FIGHT_WITHDRAW_WAIT);
        fightOutPokemonModosuEffect(target, FIGHT_WITHDRAW_FREE_EFFECT);
        fightOutPokemonModosuEffect(target, FIGHT_WITHDRAW_REMOVE_POKEMON);
        fightMenuFightOutPokemonCloseStatusMenu(target, fightType, 0);
    }
    fightSeq_NextWazaSeq(2);
}

extern "C" void WS_END_FIGHT(void) {
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(1);
}

extern "C" void WS_VOICE(void) {
    u8 *seq = fightSeq_GetWazaSeq();
    FightOutPokemon *target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);
    GSsndPlayVolume((u16)fightOutPokemonGetVoiceSndId(target), 0, SND_FX_DEFVOL, 0);
    fightSeq_NextWazaSeq(2);
}

extern "C" void WS_ME_PLAY(void) {
    u8 *seq = fightSeq_GetWazaSeq();
    soundOpenPlayME(*(u16 *)(seq + 1), 0, SND_FX_DEFVOL);
    fightSeq_NextWazaSeq(3);
}

extern "C" void WS_SE_PLAY(void) {
    u8 *seq = fightSeq_GetWazaSeq();
    GSsndPlayVolume(*(u16 *)(seq + 1), 0, SND_FX_DEFVOL, 0);
    fightSeq_NextWazaSeq(3);
}

extern "C" void WS_TRAINER_APPEAR(void) {
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(2);
}

extern "C" void WS_POKE_RESHUFFLE_END(void) {
    u8 *seq = fightSeq_GetWazaSeq();
    FightOutPokemon *target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);
    FIGHT_SIDE *targetSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, target);
    u16 tokuseiId = fightOutPokemonGetTokuseiDataId(target);

    fightFloorSetMeetEnemyFightPokemonEnemySideAll(0);
    fightFloorRegistFightTrainerEnemyPokemonFightSideAll(0);
    fightOutPokemon_SetIrekaetaFlag(target, 0);
    fightOutPokemon_SetIrekaeTargetEntryId(target, FIGHT_OUT_POKEMON_IREKAE_TARGET_NONE);

    if (fightSide_GetMakibisiCheckFlag(targetSide) == 0 && fightSideIsJoutaiDataId(targetSide, JOUTAI_SPIKES) == 1 && fightOutPokemonIsZokuseiDataId(target, ZOKUSEI_DATA_ID_FLYING) == 0 && tokuseiId != TOKUSEI_DATA_ID_LEVITATE) {
        fightSide_SetMakibisiCheckFlag(targetSide, 1);
        ServerStatusFlag &= ~FIGHT_SEQ_FLAG_FAINT_PENDING;
        fightOutPokemonInitJoutaiDataId(target, JOUTAI_DESTINY_BOND);
        u16 damage = (u16)fightOutPokemonMaxHpWaruValue(target, (5 - fightSideGetCountAsJoutaiDataId(targetSide, JOUTAI_SPIKES)) * 2);
        FIGHT_WAZA *wazaPtr = fightOutPokemon_GetFightWazaPtr((FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0));
        FIGHT_WAZA wazaCopy;
        fightWazaBiosCopy(&wazaCopy, wazaPtr);
        fightWaza_SetDamage(wazaPtr, damage);
        fightWazaInitJoutai(wazaPtr);
        fightFloor_SetAppointPokemonPtr(0, target);

        u8 *nextSeq;
        if (seq[1] == FIGHT_TARGET_ID_DEFENDER) {
            nextSeq = seqMakibisiDamageDef;
        } else if (seq[1] == FIGHT_TARGET_ID_ATTACKER || seq[1] == FIGHT_TARGET_ID_IREKAE_POKEMON) {
            nextSeq = seqMakibisiDamageAtk;
        } else {
            nextSeq = seqMakibisiDamageKizetu;
        }
        fightSeq_CallWazaSeq(nextSeq);
        fightWazaBiosCopy(wazaPtr, &wazaCopy);

        if (fightSide_GetMakibisiCheckFlag(targetSide) == 0) {
            fightSeq_NextWazaSeq(2);
            return;
        }
    }

    if (fightOutPokemonGetTokuseiDataId(target) == TOKUSEI_DATA_ID_TRUANT) {
        fightOutPokemon_SetNamakeFlag(target, 1);
    }
    fightSeqFightOutPokemonDarkCheckAppear(target, 0);
    fightSeqFightOutPokemonTokuseiCheckAppear(target);
    fightSeqPokemonSoubiItemCheckAppear(target);
    fightSeqFightOutPokemonDarkCheckAppear(target, 1);
    fightFloorCreateFightPokemonEnemyAryEnemySideAll(0);
    fightSide_SetMakibisiCheckFlag(targetSide, 0);
    fightSeq_NextWazaSeq(2);
}

extern "C" void WS_POKE_RESHUFFLE_WAIT(void) {
    u8 *seq = fightSeq_GetWazaSeq();
    FightOutPokemon *target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);

    switch (seq[2]) {
    case FIGHT_SEQ_RESHUFFLE_MESSAGE_NO_UPDATE:
        break;
    case FIGHT_SEQ_RESHUFFLE_MESSAGE_SET_NAMES:
        fightMsgctrlSetValue(MSGCTRL_VALUE_EV_STRING_0, (u32)fightOutPokemonGetNicknamePtr(target));
        fightMsgctrlSetValue(MSGCTRL_VALUE_EV_STRING_1, (u32)fightOutPokemonGetNamePtr(target));
        break;
    default:
        break;
    }
    fightSeq_NextWazaSeq(3);
}

extern "C" void WS_POKE_RESHUFFLE(void) {
    u8 *jump;
    FightOutPokemon *target;
    FIGHT_TRAINER *trainer;
    s16 selectEntryId;
    u8 fightType;
    u8 *seq;
    fightType = (u8)fightFloor_GetFightType(0);
    seq = fightSeq_GetWazaSeq();
    jump = *(u8 **)(seq + 2);
    target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);
    trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, target);

    if (fightOutPokemon_GetIrekaetaFlag(target) == 1) {
        fightSeq_NextWazaSeq(6);
        return;
    }
    u16 searchEntryId = 0;
    if (fightTrainerSearchIrekaeFightPokemon(trainer, &searchEntryId) == NULL) {
        fightSeq_JumpWazaSeq(jump);
        return;
    }
    selectEntryId = fightTrainerSelectIrekaeFightPokemon(trainer, fightType, 0, target);
    if (selectEntryId < 0) {
        if (selectEntryId == FIGHT_TRAINER_IREKAE_SELECT_COMM_ERROR) {
            fightFloorSetTuusinErrorFightResult(0);
        }
        fightSeq_JumpWazaSeq(jump);
        return;
    }
    fightFloor_SetIrekaePokemonPtr(0, target);
    fightOutPokemon_SetIrekaeTargetEntryId(target, selectEntryId);
    fightOutPokemon_SetIrekaetaFlag(target, 1);
    fightSeq_NextWazaSeq(6);
}

extern "C" void WS_RESHUFFLE_CHECK(void) {
    u8 *seq = fightSeq_GetWazaSeq();
    FightOutPokemon *target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);
    FIGHT_TRAINER *trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, target);

    if (seq[6] == 1 && fightFloorCheckFightActionFightOutPokemonIrekaeSelect(0, target, 0) == 1) {
        fightSeq_JumpWazaSeq(*(u8 **)(seq + 2));
        return;
    }
    u16 searchEntryId = 0;
    if (fightTrainerSearchIrekaeFightPokemon(trainer, &searchEntryId) == NULL) {
        fightSeq_JumpWazaSeq(*(u8 **)(seq + 2));
        return;
    }
    fightSeq_NextWazaSeq(7);
}

extern "C" void WS_APPEAR_EFFECT_WAIT(void) {
    u16 encountDataId;
    FightOutPokemon *target;
    FightOutPokemon *previousBattler;
    FIGHT_TRAINER *trainer;
    u8 fightType;
    u8 appearMode;
    Pokemon *pokemon;
    u8 *seq;
    fightType = (u8)fightFloor_GetFightType(0);
    seq = fightSeq_GetWazaSeq();
    appearMode = seq[2];
    target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);
    fightOutPokemon_GetMotoFightPokemonPtr(target);
    trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, target);
    previousBattler = fightTrainer_GetFightoutPokemonBuffPtr(trainer);
    pokemon = fightOutPokemonGetPokemonPtr(target);
    encountDataId = fightFloor_GetEncountDataId(0);

    if (appearMode != FIGHT_SEQ_APPEAR_MODE_SKIP_BALL) {
        fightTrainerBallThrowEffect(trainer, target, FIGHT_SEQUENCE_OPERATION_WAIT);
    }
    if (fightOutPokemonIsGcHeroFightOutPokemon(target) == 0) {
        fightMenuFightOutPokemonOpenStatusMenuStart(target, fightType, 0);
        fightMenuFightOutPokemonCloseStatusMenuAnotherMine(0, target, fightType, 0, 1);
    } else {
        fightMenuFightOutPokemonOpenStatusMenuStart(target, fightType, 1);
        fightMenuFightOutPokemonCloseStatusMenuAnotherMine(0, target, fightType, 0, 1);
    }

    if (appearMode != FIGHT_SEQ_APPEAR_MODE_SKIP_BALL) {
        fightOutPokemonDasuEffect(trainer, target, FIGHT_SEND_OUT_START_BALL_OPEN);
        fightOutPokemonDasuEffect(trainer, target, FIGHT_SEND_OUT_WAIT_BALL_OPEN);
    }
    fightOutPokemonDasuEffect(trainer, target, FIGHT_SEND_OUT_RELEASE_POKEMON);
    fightOutPokemonDasuEffect(trainer, target, FIGHT_SEND_OUT_WAIT_POKEMON);
    fightMenuFightOutPokemonCloseStatusMenu(target, fightType, 0);

    if (appearMode != FIGHT_SEQ_APPEAR_MODE_SKIP_BALL) {
        fightTrainerBallThrowEffect(trainer, target, FIGHT_SEQUENCE_OPERATION_FREE);
    }
    fightOutPokemonDasuEffect(trainer, target, FIGHT_SEND_OUT_FREE);

    if (appearMode == FIGHT_SEQ_APPEAR_MODE_BATON_PASS && fightOutPokemonIsJoutaiDataId(target, JOUTAI_SUBSTITUTE) == 1 && fightOutPokemonGetJoutaiMigawariHp(target) > 0) {
        fightMenuCloseMsg();
        fightWazaWzxTypeFuncMigawari(WAZA_DATA_ID_SUBSTITUTE, target, target, 0, 0);
        while (true) {
            if (wazaSequenceSysLastWazaIsImpactPoint(WAZA_IMPACT_POINT_STOPPED) == 1) {
                break;
            }
            GSthreadSwitch();
        }
        fightOutPokemonFreeAllSequenceWaza(target);
    }

    if (fightFloor_GetFightKindDoZukanMitaFlag(0) == 1 && fightOutPokemonIsGcHeroFightOutPokemon(target) == 0) {
        fightOutPokemonSetOnZukanFlag(target, 0);
        if (encountDataId != FIGHT_ENCOUNT_ID_ARDOS_VS_ZOOK && encountDataId != FIGHT_ENCOUNT_ID_ZOOK_VS_BIDEN
            && pokemonIsDarkPokemon(pokemon) == 1) {
            darkPokemonBiosSetFightFlag(pokemon_GetDarkpokemonDataId(pokemon), 0);
        }
    }
    fightOutPokemonInit(previousBattler);
    fightSeq_NextWazaSeq(3);
}

extern "C" void WS_APPEAR_EFFECT(void) {
    u8 appearMode;
    FightOutPokemon *target;
    FightOutPokemon *previousBattler;
    FIGHT_TRAINER *trainer;
    FightPokemon *motoPokemon;
    NullSequence *trainerSeq;
    s16 entryId;
    NullSequence *pokemonSeq;
    u8 *seq;
    seq = fightSeq_GetWazaSeq();
    appearMode = seq[2];
    target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);
    entryId = fightOutPokemon_GetIrekaeTargetEntryId(target);
    motoPokemon = fightOutPokemon_GetMotoFightPokemonPtr(target);
    trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, target);
    previousBattler = fightTrainer_GetFightoutPokemonBuffPtr(trainer);

    if (fightPokemonIsJoutaiDataId(motoPokemon, JOUTAI_BAD_POISON) == 1) {
        fightPokemonSetCountAsJoutaiDataId(motoPokemon, JOUTAI_BAD_POISON, 1);
    }
    FightPokemon *newPokemon = fightTrainerGetEntryIdToFightPokemonPtr(trainer, entryId);
    fightPokemonReplace(newPokemon, motoPokemon);
    menuFaceLoadFightPokemon(motoPokemon, 0, 0);
    NullSequence *seqPtr = pokemonCreateSequence(motoPokemon);
    fightOutPokemonCreate(target, motoPokemon, seqPtr);
    fightOutPokemonRegWzxLoad(target);
    fightSeqIrekaeInit(target, previousBattler, appearMode);
    fightMsgctrlSetValue(MSGCTRL_VALUE_EV_STRING_0, (u32)fightOutPokemonGetNicknamePtr(target));

    trainerSeq = fightTrainer_GetSequencePtr(trainer);
    if (trainerSeq != NULL) {
        pokemonSeq = fightOutPokemon_GetSequencePtr(target);
        if (pokemonSeq != NULL) {
            battleGridAddPokemon(trainerSeq, pokemonSeq);
        }
    }
    if (appearMode != FIGHT_SEQ_APPEAR_MODE_SKIP_BALL) {
        fightTrainerBallThrowEffect(trainer, target, FIGHT_SEQUENCE_OPERATION_LOAD);
    }
    fightOutPokemonDasuEffect(trainer, target, FIGHT_SEND_OUT_LOAD);
    battleGridUpdate();
    if (appearMode != FIGHT_SEQ_APPEAR_MODE_SKIP_BALL) {
        fightTrainerBallThrowEffect(trainer, target, FIGHT_SEQUENCE_OPERATION_START);
    }
    fightSeq_NextWazaSeq(3);
}

extern "C" void WS_APPEAR_EFFECT_INIT(void) {
    u8 *seq = fightSeq_GetWazaSeq();
    FightOutPokemon *target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(seq[1], 0);
    FIGHT_TRAINER *trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, target);
    FightOutPokemon *previousBattler = fightTrainer_GetFightoutPokemonBuffPtr(trainer);
    fightOutPokemonBiosCopy(previousBattler, target);
    fightSeq_NextWazaSeq(2);
}

extern "C" void WS_MODOSU_EFFECT(void) {
    FightOutPokemon *target;
    u8 fightType;
    fightType = (u8)fightFloor_GetFightType(0);
    fightSeq_GetWazaSeq();
    target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_IREKAE_POKEMON, 0);

    if (fightOutPokemonCheckFightOut(target) == 1) {
        if (fightOutPokemonIsJoutaiDataId(target, JOUTAI_SUBSTITUTE) == 1 && fightOutPokemonGetJoutaiMigawariHp(target) > 0) {
            fightOutPokemonInitJoutaiDataId(target, JOUTAI_SUBSTITUTE);
            fightOutPokemonFreeAllSequenceWaza(target);
            fightWazaWzxTypeFuncMigawari(WAZA_DATA_ID_SUBSTITUTE, target, target, 0, 0);
            while (true) {
                if (wazaSequenceSysLastWazaIsImpactPoint(WAZA_IMPACT_POINT_STOPPED) == 1) {
                    break;
                }
                GSthreadSwitch();
            }
        }
        fightOutPokemonFreeAllSequenceWaza(target);
        fightOutPokemonModosuEffect(target, FIGHT_WITHDRAW_LOAD);
        fightMenuFightOutPokemonOpenStatusMenu(target, fightType, 1);
        fightMenuFightOutPokemonCloseStatusMenuAnotherMine(0, target, fightType, 0, 1);
        fightOutPokemonModosuEffect(target, FIGHT_WITHDRAW_START);
        fightOutPokemonModosuEffect(target, FIGHT_WITHDRAW_WAIT);
        fightOutPokemonModosuEffect(target, FIGHT_WITHDRAW_FREE_EFFECT);
        fightOutPokemonModosuEffect(target, FIGHT_WITHDRAW_REMOVE_POKEMON);
        fightMenuFightOutPokemonCloseStatusMenu(target, fightType, 0);
    }
    fightSeq_NextWazaSeq(1);
}
