#include <GSmsg.h>
#include <GSthread.h>
#include <app/fight/fightKind.h>
#include <app/tikei/tikeiBios.h>
#include <darkPokemon.h>
#include <deck.h>
#include <fight.h>
#include <fightFloor.h>
#include <fightMenu.h>
#include <fightSeq.h>
#include <fightTarget.h>
#include <fightTrainer.h>
#include <hero.h>
#include <hsdRandom.h>
#include <itemData.h>
#include <itemFightItem.h>
#include <joutaiData.h>
#include <limits.h>
#include <math.h>
#include <menu.h>
#include <menuNameEntry.h>
#include <menuSub.h>
#include <messageIds.h>
#include <msgctrl.h>
#include <Pokemon.h>
#include <pokemonDB.h>
#include <sound.h>
#include <soundIds.h>
#include <window.h>
#include <winMsg.h>
#include <zokusei.h>

static const int HP_PERCENT_SCALE = 100;
static const int BALL_BONUS_ONE = 10;


void WS_GETEND(void)
{
    fightSeqEndFlag = FIGHT_SEQ_END_FLAG_RUNNING_END_CHECK;
}


void WS_ITEMEND(void)
{
    fightSeqEndFlag = FIGHT_SEQ_END_FLAG_RUNNING_END_CHECK;
}


void WS_ITEM_CONDITION_RECOVER(void)
{
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(1);
}


void WS_ITEM_HP_KAIFUKU(void)
{
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(1);
}


void WS_NICKNAME(void)
{
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(5);
}


void WS_ZUKAN(void)
{
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(1);
}


void WS_ZUKAN_CHECK(void)
{
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(5);
}


void WS_ADD_POKE(void)
{
    u8 stockNum;
    FightOutPokemon *attacker;
    FightOutPokemon *defender;
    Pokemon *pokemon;
    u8 ballId;
    FIGHT_TRAINER *defenderTrainer;
    FIGHT_TRAINER *attackerTrainer;
    Hero *hero;
    u8 sentToPcBox = 0;
    u8 *wazaSeq;
    u8 fightType;

    fightType = fightFloor_GetFightType(0);
    wazaSeq = fightSeq_GetWazaSeq();
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    ballId = itemDB_GetBuff(fightItem_GetItemDataId(fightOutPokemon_GetFightItemPtr(attacker)));
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    pokemon = fightPokemonGetPokemonPtr(fightOutPokemon_GetMotoFightPokemonPtr(defender));
    defenderTrainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, defender);
    attackerTrainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, attacker);
    hero = fightFloorGetFightOutPokemonPtrToHeroPtr(0, attacker);

    if ((u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_WILD_POKEMON) {
        sentToPcBox = fightSeqItemSeq_AddPoke(pokemon, ballId, attackerTrainer, hero);
    } else if (pokemonIsDarkPokemon(pokemon) == 1) {
        stockNum = fightFloor_GetStockPokemonNum(0);
        fightFloor_SetStockPokemonBallID(0, stockNum, ballId);
        fightFloor_SetStockPokemonPtr(0, stockNum, pokemon);
        fightFloor_SetStockPokemonNum(0, stockNum + 1);
        u8 statusMenuId = fightMenuGetFightOutPokemonPtrToStatusMenuId(defender, fightType, 0);
        if (GSthreadGetCurrentThread() != 0) {
            menuCloseCustom(statusMenuId, WINDOW_CLOSE_KEEP_CHILDREN, true);
        } else {
            menuCloseCustom(statusMenuId, WINDOW_CLOSE_KEEP_CHILDREN, false);
        }
    }

    pokemon_SetHp(pokemon, 0);
    pokemon_SetHp(fightOutPokemonGetPokemonPtr(defender), 0);
    fightSeqKizetuInit(defender);
    fightPokemon_SetHokakuFlag(fightOutPokemon_GetFightPokemonPtr(defender), 1);
    fightSeqCheckSetHensinBuffToMotoFightPokemon(defender, POKEMON_STATUS_FIELD_FIGHT_HOKAKU_FLAG);
    fightTrainer_SetNigeruCount(defenderTrainer, 1);

    if (sentToPcBox == 1) {
        fightMainAllCamera(FIGHT_MAIN_CAMERA_MODE_SIMPLE, false);
        fightSeq_NextWazaSeq(FIGHT_WAZA_SEQ_BRANCH_SIZE);
    } else {
        if ((u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_WILD_POKEMON) {
            fightSeqOpenMsg(MSG_FIGHT_POKEMON_JOINED_PARTY);
            fightMenuCloseMsg();
        }
        fightSeq_JumpWazaSeq(*(u8 **)(wazaSeq + FIGHT_WAZA_SEQ_OPCODE_SIZE));
    }
}

u8 fightSeqItemSeq_AddPoke(Pokemon *pokemon, u8 ballId, FIGHT_TRAINER *trainer, Hero *hero)
{
    FightPokemon *emptySlot;
    Pokemon *storedPokemon;
    u8 sentToPcBox = 0;
    u32 encountFloorId;
    u16 entryNum;
    DarkPokemon *darkPokemon;
    DeckDarkPokemon *deckDarkPokemon;

    encountFloorId = fightFloor_GetEncountFloorId();
    deckDarkPokemon = DeckDarkPokemon::getDeckDarkPokemonObj(pokemon_GetDarkpokemonDataId(pokemon));
    darkPokemon = darkPokemonGetDarkPokemon(pokemon_GetDarkpokemonDataId(pokemon));
    entryNum = fightFloor_GetFightTypeEntryPokemonNum(0);

    if ((u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_WILD_POKEMON) {
        fightNekoniKobanFlag = 1;
        fightMsgctrlSetValue(MSGCTRL_VALUE_ENEMY_MONS, (unsigned long)pokemon_GetName(pokemon));
        winMsgOpenField(MSG_FIGHT_ASK_CAUGHT_POKEMON_NICKNAME, true, true);
        if (menuSubOpenYesNoField() == MENU_SUB_YES_NO_YES) {
            menuNameEntryOpen(NAME_ENTRY_MODE_FIGHT_POKEMON, 0);
        }
    }

    if (pokemonIsDarkPokemon(pokemon) == 1) {
        u16 hp = pokemon_GetHp(pokemon);
        u8 level;
        u16 maxHp = pokemon_GetMaxHp(pokemon);
        u16 adjustedHp = hp * HP_PERCENT_SCALE / maxHp;

        level = darkPokemonBiosGetLevel(pokemon_GetDarkpokemonDataId(pokemon));
        pokemon_SetLevel(pokemon, level);
        u32 exp = pokemonGetLevelToExp(pokemon, level);
        pokemon_SetExp(pokemon, exp);
        pokemonResetBasisStatus(pokemon);
        adjustedHp = adjustedHp * pokemon_GetMaxHp(pokemon) / HP_PERCENT_SCALE;
        if (adjustedHp == 0 && hp != 0) {
            adjustedHp = 1;
        }
        pokemon_SetHp(pokemon, adjustedHp);
    }

    u8 reversPattern = deckDarkPokemon->getRevers();
    darkPokemon->setReversPattern(reversPattern);
    pokemon_SetFightTrainerPokemonDataId(pokemon, 0);

    s16 catchResult = heroCatchPokemon(hero, pokemon, encountFloorId, ballId, true);
    if (catchResult == HERO_POKEMON_TO_BOX) {
        sentToPcBox = 1;
    }

    if (sentToPcBox == 0 && catchResult >= 0) {
        emptySlot = fightTrainerSearchInvalidFightPokemonPtr(trainer, entryNum);
        if (emptySlot != 0) {
            storedPokemon = (Pokemon *)heroGetStatus(hero, HERO_STATUS_POKEMON, catchResult);
            if (storedPokemon != 0 && pokemonCheckValid(storedPokemon) == 1) {
                if (darkPokemon != 0) {
                    darkPokemon->setPlace(DARK_POKEMON_WHERE_PARTY, 0);
                }
                if (pokemonIsJoutaiDataId(storedPokemon, JOUTAI_BAD_POISON) == 1) {
                    pokemonSetCountAsJoutaiDataId(storedPokemon, JOUTAI_BAD_POISON, 1);
                }
                fightPokemonCreate(trainer, emptySlot, storedPokemon, fightFloorGetFightPokemonEntryCntInc(0));
                fightPokemon_SetCatchEntryFlag(emptySlot, 1);
                if (fightFloor_GetFightKindGetFriendFlag(0) == 1 &&
                    fightFloor_GetFightKindBossFlag(0) == 1 &&
                    fightTrainerIsGcHero(trainer) == 1) {
                    fightPokemonGetFriendFormPokemonFriendFilterId(emptySlot, POKEMON_FRIEND_FILTER_ENTER_FIGHT);
                }
            }
        }
    }

    if (fightFloor_GetFightKindDoZukanTukamaetaFlag(0) == 1 && fightTrainerIsGcHero(trainer) == 1) {
        pokemonSetOnZukanFlag(pokemon, 1);
        pokemonSetOnDarkPokemonFlag(pokemon, 1);
    }

    return sentToPcBox;
}

void WS_BALL_THROW(void)
{
    u8 ballBonus;
    u8 shakeCount;
    FightOutPokemon *defender;
    Pokemon *pokemon;
    u16 darkPokemonId;
    u16 itemId;
    FightOutPokemon *attacker;
    u16 terrain;
    u32 level;
    s32 hp;
    s32 maxHp;
    u32 catchValue;
    u32 shakeThreshold;
    u16 species;
    bool isCaughtBefore;
    FIGHT_ITEM *fightItem;
    u8 catchRate;
    FIGHT_TRAINER *trainer;
    u8 savedFlags;

    ballBonus = 0;
    isCaughtBefore = false;
    fightFloor_GetEncountDataId(0);
    fightSeq_GetWazaSeq();
    terrain = fightFloor_GetTikeiDataId(0);
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    fightItem = fightOutPokemon_GetFightItemPtr(attacker);
    fightItem_GetCount(fightItem);
    itemId = fightItem_GetItemDataId(fightItem);
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    pokemon = fightOutPokemonGetPokemonPtr(defender);
    darkPokemonId = pokemon_GetDarkpokemonDataId(pokemon);
    species = pokemon_GetPokemonDataId(pokemon);
    level = figthOutPokemonGetLevel(defender);
    hp = pokemon_GetHp(pokemon);
    maxHp = pokemon_GetMaxHp(pokemon);
    trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, attacker);

    if (pokemonIsDarkPokemon(pokemon) == 1) {
        catchRate = darkPokemonBiosGetHokakuritu(darkPokemonId);
    } else {
        catchRate = pokemonDB_GetGet(species);
    }

    switch (itemId) {
    case ITEM_ULTRA_BALL:
        ballBonus = 20;
        break;
    case ITEM_GREAT_BALL:
        ballBonus = 15;
        break;
    case ITEM_POKE_BALL:
    case ITEM_SAFARI_BALL:
        ballBonus = BALL_BONUS_ONE;
        break;
    case ITEM_NET_BALL:
        if (fightOutPokemonIsZokuseiDataId(defender, ZOKUSEI_DATA_ID_WATER) == 1
            || fightOutPokemonIsZokuseiDataId(defender, ZOKUSEI_DATA_ID_BUG) == 1) {
            ballBonus = 30;
        } else {
            ballBonus = BALL_BONUS_ONE;
        }
        break;
    case ITEM_DIVE_BALL:
        if (terrain == TIKEI_DATA_ID_UNDERWATER || terrain == TIKEI_DATA_ID_WATER
            || terrain == TIKEI_DATA_ID_POND) {
            ballBonus = 35;
        } else {
            ballBonus = BALL_BONUS_ONE;
        }
        break;
    case ITEM_NEST_BALL:
        if (level < 40) {
            ballBonus = 40 - level;
            if (ballBonus < BALL_BONUS_ONE) {
                ballBonus = BALL_BONUS_ONE;
            }
        } else {
            ballBonus = BALL_BONUS_ONE;
        }
        break;
    case ITEM_REPEAT_BALL:
        if (pokemonIsDarkPokemon(pokemon) == 1) {
            if (darkPokemonBiosGetSnatchSuccessFlag(darkPokemonId) == 1) {
                isCaughtBefore = true;
            }
        } else if ((bool)pokemonDB_GetTukamaetaFlag(POKEMON_DATA_ID_NONE) == true) {
            isCaughtBefore = true;
        }
        if (isCaughtBefore == true) {
            ballBonus = 30;
        } else {
            ballBonus = BALL_BONUS_ONE;
        }
        break;
    case ITEM_TIMER_BALL:
        ballBonus = fightFloor_GetTurnCount(0) + BALL_BONUS_ONE;
        if (ballBonus > 40) {
            ballBonus = 40;
        }
        break;
    case ITEM_LUXURY_BALL:
    case ITEM_PREMIER_BALL:
        ballBonus = BALL_BONUS_ONE;
        break;
    }

    if (itemId == ITEM_MASTER_BALL || darkPokemonId == DARK_POKEMON_ID_TEDDIURSA) {
        shakeCount = CAPTURE_SUCCESS_COUNT;
    } else {
        catchValue = catchRate * ballBonus / BALL_BONUS_ONE * (maxHp * 3 - hp * 2) / (maxHp * 3);
        if (fightOutPokemonIsJoutaiDataId(defender, JOUTAI_SLEEP) == 1
            || fightOutPokemonIsJoutaiDataId(defender, JOUTAI_FREEZE) == 1) {
            catchValue *= 2;
        }
        if (fightOutPokemonIsJoutaiDataId(defender, JOUTAI_POISON) == 1
            || fightOutPokemonIsJoutaiDataId(defender, JOUTAI_BAD_POISON) == 1
            || fightOutPokemonIsJoutaiDataId(defender, JOUTAI_PARALYSIS) == 1
            || fightOutPokemonIsJoutaiDataId(defender, JOUTAI_BURN) == 1) {
            catchValue = catchValue * 15 / 10;
        }

        const u32 guaranteedCatchValue = 255;
        if (catchValue >= guaranteedCatchValue) {
            shakeCount = CAPTURE_SUCCESS_COUNT;
        } else {
            const u32 shakeRollFourthRoot = 16;
            shakeThreshold = USHRT_MAX * shakeRollFourthRoot
                / (u32)sqrt((u32)sqrt(guaranteedCatchValue * (USHRT_MAX + 1) / catchValue));
            for (shakeCount = 0; shakeCount < CAPTURE_SUCCESS_COUNT; shakeCount++) {
                if ((u16)HSD_Rand() >= shakeThreshold) {
                    break;
                }
            }
        }
    }

    fightTrainerHokakuThrowEffect(trainer, itemId, FIGHT_TRAINER_HOKAKU_THROW_LOAD_BALL);
    fightOutPokemonHokakuEffect(defender, shakeCount, itemId, FIGHT_CAPTURE_LOAD, &savedFlags);
    if ((u8)fightFloor_GetTrainer(0) == 0) {
        fightTrainerHokakuThrowEffect(trainer, itemId, FIGHT_TRAINER_HOKAKU_THROW_LOAD_SUCCESS);
    }

    if ((u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_WILD_POKEMON
        || (u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_BATTLE_BINGO) {
        fightMsgctrlSetValue(MSGCTRL_VALUE_SOUND_ID, SOUND_NONE);
        fightMsgctrlSetValue(MSGCTRL_VALUE_ITEM_NAME,
                             (unsigned long)GSmsgGetStringPtr(itemDB_GetName(itemId)));
        fightMenuOpenMsg(MSG_FIGHT_WILD_BALL_THROWN);
    } else {
        fightMsgctrlSetValue(MSGCTRL_VALUE_SOUND_ID, SOUND_NONE);
        fightMenuOpenMsg(MSG_FIGHT_SNATCH_BALL_THROWN);
    }

    fightTrainerHokakuThrowEffect(trainer, itemId, FIGHT_TRAINER_HOKAKU_THROW_BALL);
    fightTrainerHokakuThrowEffect(trainer, itemId, FIGHT_TRAINER_HOKAKU_THROW_FREE_BALL);
    if ((u8)fightFloor_GetTrainer(0) != 0) {
        fightTrainerHokakuThrowEffect(trainer, itemId, FIGHT_TRAINER_HOKAKU_THROW_LOAD_SUCCESS);
    }
    fightOutPokemonHokakuEffect(defender, shakeCount, itemId, FIGHT_CAPTURE_THROW_AND_SHAKE,
                                &savedFlags);
    fightMsgctrlSetValue(MSGCTRL_VALUE_ENEMY_MONS,
                         (unsigned long)fightOutPokemonGetNicknamePtr(defender));

    if (shakeCount >= CAPTURE_SUCCESS_COUNT) {
        fightTrainerHokakuThrowEffect(trainer, itemId, FIGHT_TRAINER_HOKAKU_THROW_START_SUCCESS);
        if ((u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_WILD_POKEMON
            || (u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_BATTLE_BINGO) {
            fightMsgctrlSetValue(MSGCTRL_VALUE_SOUND_ID, SOUND_NONE);
            fightMenuOpenMsg(MSG_FIGHT_WILD_CAPTURE_SUCCESS);
        } else {
            fightMsgctrlSetValue(MSGCTRL_VALUE_SOUND_ID, SOUND_NONE);
            fightMenuOpenMsg(MSG_FIGHT_SNATCH_SUCCESS);
        }
        soundOpenPlayME(SOUND_ME_SNATCH, 0, SOUND_VOLUME_MAX);
        fightTrainerHokakuThrowEffect(trainer, itemId, FIGHT_TRAINER_HOKAKU_THROW_WAIT_SUCCESS);
        fightMenuCloseMsg();
        fightSeq_JumpWazaSeq(seqBallThrowSuccess);
    } else {
        fightOutPokemonHokakuEffect(defender, shakeCount, itemId, FIGHT_CAPTURE_START_BREAKOUT,
                                    &savedFlags);
        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = shakeCount;
        if ((u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_WILD_POKEMON
            || (u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_BATTLE_BINGO) {
            fightMenuOpenMsg(GetYaseiFailMsgTbl[fightSeqWazaWork[SEQ_MULTIPLE_STATUS]]);
        } else {
            fightMenuOpenMsg(GetFailMsgTbl[fightSeqWazaWork[SEQ_MULTIPLE_STATUS]]);
        }
        fightOutPokemonHokakuEffect(defender, shakeCount, itemId, FIGHT_CAPTURE_WAIT_BREAKOUT,
                                    &savedFlags);
        fightMenuCloseMsg();
        fightSeq_JumpWazaSeq(seqBallThrowFail);
    }

    fightTrainerHokakuThrowEffect(trainer, itemId, FIGHT_TRAINER_HOKAKU_THROW_FREE_SUCCESS);
    fightOutPokemonHokakuEffect(defender, shakeCount, itemId, FIGHT_CAPTURE_FREE, &savedFlags);
}
