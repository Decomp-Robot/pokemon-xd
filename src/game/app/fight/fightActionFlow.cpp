#include <FightResult.h>
#include <GSflag.h>
#include <GSmsg.h>
#include <GSsndPlayback.h>
#include <GSthread.h>
#include <Pokemon.h>
#include <app/fight/fightKind.h>
#include <app/fight/fightKouka.h>
#include <camera.h>
#include <darkPokemon.h>
#include <deck.h>
#include <deckDataVirtualBios.h>
#include <fight.h>
#include <fightAction.h>
#include <fightEncountData.h>
#include <fightFloor.h>
#include <fightMenu.h>
#include <fightPokemon.h>
#include <fightPokemonBios.h>
#include <fightSeq.h>
#include <fightSide.h>
#include <fightTarget.h>
#include <fightTrainer.h>
#include <fightTrainerAi.h>
#include <fightTrainerDB.h>
#include <flagIds.h>
#include <floor.h>
#include <genericWzxIds.h>
#include <hero.h>
#include <heroBios.h>
#include <heroMove.h>
#include <menuCBBios.h>
#include <messageIds.h>
#include <msgctrl.h>
#include <pokemonDB.h>
#include <pokemonEvolution.h>
#include <savedata.h>
#include <sound.h>
#include <trainerPKXData.h>
#include <wazaSequence.h>
#include "app/tenkou/tenkouBios.h"

u8 fightResultReadyFlag;
GSthread *_gSoundThread;
u8 fightMenuCancelFlag;
WazaSequence *fightEnemyTrainerWazaSeqHdl;
u8 fightNekoniKobanFlag;
u16 _fight_kaisi_pre_trainer_intr_wzx_data_id;

u8 _fightActionFlowTenkouInitSubGetSeqFightOutPokemonPtr(void *pokemon, u16 index,
                                                         void *result);

void _darkPokemonSetUnderTaker(DeckDarkPokemon *deck, Pokemon *pokemon, u16 trainerNameId);

extern "C" u8 fightActionFlowWazaKiaipantiPre(FIGHT_ACTION *action)
{
    fightFloor_SetAttackPokemonPtr(0, fightActionBiosGetActorFightTargetPtr(action));
    fightSeqExec(action, (u8 *)fightActionBiosGetBuffDataPtr(action), 0);
    return FIGHT_ACTION_RESULT_OK;
}

extern "C" u8 fightActionFlowTenkouInit(FIGHT_ACTION *action)
{
    fightKoukaDoFightKoukaJoukenAndKouka(0, FIGHT_KOUKA_ID_INITIAL_WEATHER);
    u32 weatherId = fightFloorGetNowTenkouDataId(0, 0);
    FightOutPokemon *pokemon = 0;
    fightFloorLoopValidFightOutPokemon(0,
        _fightActionFlowTenkouInitSubGetSeqFightOutPokemonPtr, &pokemon, 0);
    if (weatherId != 0) {
        fightFloor_SetAttackPokemonPtr(0, pokemon);
        u32 messageId = tenkouDataBiosGetFightInitMsgId(weatherId);
        fightFloor_SetAppointMsgPtr(0, messageId);
        fightSeqExec(action, (u8 *)fightActionBiosGetBuffDataPtr(action), 0);
    }
    return FIGHT_ACTION_RESULT_OK;
}

u8 _fightActionFlowTenkouInitSubGetSeqFightOutPokemonPtr(void *pokemon, u16 index, void *result)
{
    if (fightOutPokemon_GetSequencePtr((FightOutPokemon *)pokemon) != 0) {
        if (result != 0) {
            *(FightOutPokemon **)result = (FightOutPokemon *)pokemon;
        }
        return 0;
    }
    return 1;
}

extern "C" u8 fightActionFlowHeijou(FIGHT_ACTION *action)
{
    return FIGHT_ACTION_RESULT_OK;
}

extern "C" u8 fightActionFlowSyuuryouPost(FIGHT_ACTION *action)
{
    u16 linkSideIndex;
    FIGHT_SIDE *linkSide;
    u16 linkTrainerIndex;
    FIGHT_TRAINER *linkTrainer;
    Pokemon *pokemon;
    Hero *menuHero;
    u16 trainerIndex;
    Hero *linkMenuHero;
    u16 slot;
    FIGHT_TRAINER *trainer;
    u16 sideIndex;
    FIGHT_SIDE *side;
    u8 meetDarkPokemonCount;
    Hero *savedHero;
    FightPokemon *fightPokemon;
    u32 trainerNum = fightFloor_GetFightTypeTrainerNum(0);
    if (fightGetFightResultId() == kFightResultCommunicationError) {
        return FIGHT_ACTION_RESULT_OK;
    }

    FIGHT_TRAINER *heroTrainer = fightFloorGetGcHeroFightTrainerPtr(0);
    if (heroTrainer != 0) {
        Hero *hero = fightTrainer_GetHeroPtr(heroTrainer);
        if (hero != 0) {
            fightTrainerBackFightPokemonToTemotiPokemon(heroTrainer, 0);
            if (fightFloorIsGcHeroWin(0, fightGetFightResultId()) == 1) {
                if (fightFloor_GetFightKindGetExpFlag(0) == 1 &&
                    fightTrainerCheckCanGetExp(heroTrainer) == 1) {
                    for (slot = 0; slot < HERO_PARTY_POKEMON_COUNT; ++slot) {
                        pokemon = (Pokemon *)heroGetStatus(hero, HERO_STATUS_POKEMON, slot);
                        if (!pokemonCheckFightOut(pokemon) || pokemonIsDarkPokemon(pokemon) == 1) {
                            continue;
                        }
                        fightPokemon = fightTrainerCheckTemotiPokemonFightEntry(heroTrainer, pokemon);
                        if (fightPokemon == 0 || !fightPokemonCheckFightOut(fightPokemon) ||
                            !fightPokemon_GetLevelUpFlag(fightPokemon)) {
                            continue;
                        }
                        u16 additionalSpecies;
                        POKEMON_EVOLUTION_INFO info;
                        u16 species = pokemonEvolutionCheck(pokemon, EVOLUTION_CHECK_LEVEL_UP, 0,
                                                           &additionalSpecies, &info);
                        if (species != 0) {
                            pokemonEvolutionAll(pokemon, species, additionalSpecies, &info,
                                                hero, 1, 1, 0);
                            fightMainWaitFrameEffect(10);
                        }
                    }
                }
                if (fightFloor_GetFightKindMonohiroiFlag(0) == 1) {
                    heroCheckSetMonohiroiAllTemotiPokemon(hero);
                }
                fightFloor_GetFightKindGetInfectPokerusFlag(0);
            }
            if (fightFloor_GetFightKindBackSaveDataFlag(0) == 1) {
                savedHero = (Hero *)savedataGetStatus(0, SAVE_DATA_HERO);
                if (savedHero != 0) {
                    meetDarkPokemonCount = heroBiosGetMeetDarkPokemonCount(savedHero);
                    heroBiosCopy(savedHero, hero);
                    heroBiosSetMeetDarkPokemonCount(savedHero, meetDarkPokemonCount);
                }
            }
        }
    }

    if (menuCBBios_CurrentlyWorkingToolBattle() == 1) {
        for (sideIndex = 0; sideIndex < FIGHT_FLOOR_SIDE_COUNT; ++sideIndex) {
            side = fightFloorGetValidFightSidePtr(0, sideIndex);
            if (side != 0) {
                for (trainerIndex = 0; trainerIndex < trainerNum; ++trainerIndex) {
                    trainer = fightSideGetValidFightTrainerPtr(side, trainerIndex);
                    if (trainer != 0) {
                        fightTrainerBackFightPokemonToTemotiPokemon(trainer, 0);
                        menuHero = menuCBBios_GetHeroImmediately(
                            (u8)((u32)trainerIndex + sideIndex * trainerNum));
                        if (menuHero != 0) {
                            Hero *trainerHero = fightTrainer_GetHeroPtr(trainer);
                            if (trainerHero != 0) {
                                heroBiosCopy(menuHero, trainerHero);
                            }
                        }
                    }
                }
            }
        }
    }

    if ((u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_MENU_LINK_SINGLE ||
        (u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_MENU_LINK_MULTI) {
        for (linkSideIndex = 0; linkSideIndex < FIGHT_FLOOR_SIDE_COUNT; ++linkSideIndex) {
            linkSide = fightFloorGetValidFightSidePtr(0, linkSideIndex);
            if (linkSide != 0) {
                for (linkTrainerIndex = 0; linkTrainerIndex < trainerNum; ++linkTrainerIndex) {
                    linkTrainer = fightSideGetValidFightTrainerPtr(linkSide, linkTrainerIndex);
                    if (linkTrainer != 0) {
                        if (((u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_MENU_LINK_SINGLE ||
                             (u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_MENU_LINK_MULTI) &&
                            !fightTrainerIsGcHero(linkTrainer)) {
                            continue;
                        }
                        fightTrainerBackFightPokemonToTemotiPokemon(linkTrainer, 0);
                        linkMenuHero = fightGetMenuCtrlHero();
                        if (linkMenuHero != 0) {
                            Hero *trainerHero = fightTrainer_GetHeroPtr(linkTrainer);
                            if (trainerHero != 0) {
                                heroBiosCopy(linkMenuHero, trainerHero);
                            }
                        }
                    }
                }
            }
        }
    }

    if (fightEnemyTrainerWazaSeqHdl != 0) {
        WazaSequence_Free(fightEnemyTrainerWazaSeqHdl);
    }
    return FIGHT_ACTION_RESULT_OK;
}

extern "C" u8 fightActionFlowSyuuryou(FIGHT_ACTION *action)
{
    u8 trainerSequenceSelected = 0;
    FIGHT_TRAINER *hostTrainer;
    FIGHT_TRAINER *enemyTrainer;
    NullSequence *sequence;
    WazaSequence *closingWaza;
    FightEncountRecord *encountData;
    u16 diskId;
    u16 fightResult;
    u16 trainerDataId;
    u16 pkxDataId;
    u16 trainerNameId;
    s32 opponentVictoryMsgId;
    s32 opponentDefeatMsgId;
    s32 hostVictoryMsgId;
    u16 defeatWazaId;

    encountData = fightEncountDataBiosGetPtr(fightGetFightEncountDataId());
    diskId = fightEncountDataBiosGetDiskId(encountData);
    fightResult = fightActionDataBiosGetBuff(fightActionBiosGetFightActionDataPtr(action));
    hostTrainer =
        (FIGHT_TRAINER *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_HOST_TRAINER_1, 0);
    enemyTrainer =
        (FIGHT_TRAINER *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OPPONENT_TRAINER_1, hostTrainer);
    trainerDataId = fightTrainer_GetFightTrainerDataId(enemyTrainer);
    pkxDataId = fightTrainerDB_GetPkxDataId(trainerDataId);
    trainerNameId = fightTrainerDB_GetName(trainerDataId);
    fightTrainer_GetFightPokemonPtr(enemyTrainer, 0);
    sequence = fightTrainer_GetSequencePtr(enemyTrainer);
    if (pkxDataId == FIGHT_TRAINER_PKX_MCGROUDON) {
        defeatWazaId = GENERIC_WZX_ID_LOSE_MCGROUDON;
    } else {
        defeatWazaId = GENERIC_WZX_ID_LOSE;
    }
    opponentVictoryMsgId = fightTrainerDB_GetSerihuMsgId(trainerDataId, FIGHT_TRAINER_DIALOGUE_VICTORY);
    if (fightTrainer_GetNigeruCount(enemyTrainer) == 0) {
        opponentDefeatMsgId = fightTrainerDB_GetSerihuMsgId(trainerDataId, FIGHT_TRAINER_DIALOGUE_DEFEAT);
    } else {
        opponentDefeatMsgId = fightTrainerDB_GetSerihuMsgId(trainerDataId, FIGHT_TRAINER_DIALOGUE_DEFEAT_AFTER_FLEE);
        if (opponentDefeatMsgId == 0) {
            opponentDefeatMsgId = fightTrainerDB_GetSerihuMsgId(trainerDataId, FIGHT_TRAINER_DIALOGUE_DEFEAT);
        }
    }
    switch (fightFloor_GetEncountDataId(0)) {
    case FIGHT_ENCOUNT_ID_ARDOS_VS_ZOOK:
        hostVictoryMsgId = MSG_FIGHT_ARDOS_DEFEATED_ZOOK;
        break;
    case FIGHT_ENCOUNT_ID_ZOOK_VS_BIDEN:
        hostVictoryMsgId = MSG_FIGHT_BIDEN_LOST_TO_ZOOK;
        break;
    default:
        hostVictoryMsgId = MSG_FIGHT_HOST_WON;
        break;
    }
    fightMsgctrlSetValue(MSGCTRL_VALUE_TRAINER_TYPE, (u32)fightTrainerGetPrefixNamePtr(enemyTrainer));
    fightMsgctrlSetValue(MSGCTRL_VALUE_TRAINER_NAME, (u32)fightTrainerGetNamePtr(enemyTrainer));
    fightMsgctrlSetValue(MSGCTRL_VALUE_MY_NAME, (u32)fightTrainerGetNamePtr(hostTrainer));
    fightMsgctrlSetValue(MSGCTRL_VALUE_TRAINER_ENEMY_NAME, (u32)fightTrainerGetNamePtr(enemyTrainer));
    if (menuCBBios_CurrentlyWorkingToolBattle() == 0 || fightKind_CheckFightKind(FIGHT_KIND_ID_VS_FIGHT) != 0) {
        if (fightResult == kFightResultHostVictory) {
            u8 wasSimpleCamera;
            if ((u8)fightFloor_GetTrainer(0) == 0) {
                wasSimpleCamera = battleCameraIsSimple();
                fightMainAllCamera(wasSimpleCamera, 0);
                fightMenuCloseMsg();
            } else {
                Sequence_LoadWaza(sequence, defeatWazaId, WAZA_SEQUENCE_CATEGORY_GENERIC, 0);
                wasSimpleCamera = battleCameraIsSimple();
                fightMsgctrlSetValue(MSGCTRL_VALUE_SOUND_ID, 0);
                const s32 meThreadPriority = 21;
                const u32 meThreadStackSize = 8192;
                const s32 meThreadArgCount = 3;
                _gSoundThread = GSthreadCreate(meThreadPriority, floorGetCurrentGroupID(), meThreadStackSize,
                                               true, true, (GSthreadEntry)soundOpenPlayME);
                if (_gSoundThread != 0) {
                    GSthreadSetArgs(_gSoundThread, meThreadArgCount, SOUND_ME_WIN, 0, SOUND_VOLUME_MAX);
                    GSthreadSetName(_gSoundThread, "fightME");
                }
                if (fightFloor_GetEnvSndId(0) != 0) {
                    GSsndPlayVolume(SOUND_SE_BATTLE_TERRAIN_RESULT_2, 0, SOUND_VOLUME_MAX, 0);
                }
                const s32 victoryMessageDelayFrames = 50;
                fightMainWaitFrame(victoryMessageDelayFrames);
                fightMenuOpenMsg(hostVictoryMsgId);
                fightMenuCloseMsg();
                if (_gSoundThread != 0) {
                    while (GSthreadIsRunning(_gSoundThread) != 0) {
                        GSthreadSwitch();
                    }
                }
                closingWaza = Sequence_GetWaza(sequence, defeatWazaId, WAZA_SEQUENCE_CATEGORY_GENERIC);
                trainerSequenceSelected = 1;
                WazaSequence_Start(closingWaza, true);
                Sequence_Talk(sequence);
                fightMenuOpenTrainerMsg(opponentDefeatMsgId);
                fightMainWaitFrame(0);
                fightMenuCloseMsg();
                while (true) {
                    if (wazaSequenceSysLastWazaIsImpactPoint(WAZA_IMPACT_POINT_PENULTIMATE) == 1) {
                        break;
                    }
                    GSthreadSwitch();
                }
                battleCameraStop();
                fightMainAllCamera(wasSimpleCamera, 0);
            }
            if (fightFloorIsNowEncountVirtualBattle(0) == 1 || fightFloorIsNowEncountOpeningVirtualBattle(0) == 1) {
                if (deckDataVirtualDB_GetTurnLimit(diskId) != 0 &&
                    fightFloor_GetTurnCount(0) > deckDataVirtualDB_GetTurnLimit(diskId)) {
                    fightFloorSetFightResultId(0, kFightResultOtherSideVictory);
                }
            }
        } else if (fightResult == kFightResultOtherSideVictory) {
            u8 wasSimpleCamera;
            closingWaza = 0;
            if ((u8)fightFloor_GetTrainer(0) != 0) {
                closingWaza = Sequence_LoadWaza(
                    sequence, GENERIC_WZX_ID_WIN, WAZA_SEQUENCE_CATEGORY_GENERIC, 0);
                trainerSequenceSelected = 1;
                wasSimpleCamera = battleCameraIsSimple();
            }
            if (fightFloor_GetEnvSndId(0) != 0) {
                GSsndPlayVolume(SOUND_SE_BATTLE_TERRAIN_RESULT_3, 0, SOUND_VOLUME_MAX, 0);
            }
            fightMenuOpenMsg(MSG_FIGHT_OPPONENT_WON);
            fightMenuCloseMsg();
            if ((u8)fightFloor_GetTrainer(0) != 0) {
                WazaSequence_Start(closingWaza, true);
                Sequence_Talk(sequence);
                fightMenuOpenTrainerMsg(opponentVictoryMsgId);
                fightMainWaitFrame(0);
                fightMenuCloseMsg();
                while (true) {
                    if (wazaSequenceSysLastWazaIsImpactPoint(WAZA_IMPACT_POINT_PENULTIMATE) == 1) {
                        break;
                    }
                    GSthreadSwitch();
                }
                battleCameraStop();
                fightMainAllCamera(wasSimpleCamera, 0);
            }
            fightMenuOpenMsg(MSG_FIGHT_PLAYER_WHITED_OUT);
            fightMenuCloseMsg();
        } else if (fightResult == kFightResultLoseWin || fightResult == kFightResultWinLose) {
        } else if (fightResult == kFightResultOtherDraw || fightResult == kFightResultDraw) {
            if (fightFloor_GetEnvSndId(0) != 0) {
                GSsndPlayVolume(SOUND_SE_BATTLE_TERRAIN_DRAW, 0, SOUND_VOLUME_MAX, 0);
            }
            fightMenuOpenMsg(MSG_FIGHT_DRAW);
            const s32 drawMessageHoldFrames = 64;
            fightMainWaitFrame(drawMessageHoldFrames);
            fightMenuCloseMsg();
        }
    }

    if (fightFloorIsGcHeroWin(0, fightGetFightResultId()) == 1) {
        const u8 maxCountedTurns = 8;
        const s32 stepsPerTurn = 30;
        u8 turnCount = fightFloor_GetTurnCount(0);
        if (turnCount > maxCountedTurns) {
            turnCount = maxCountedTurns;
        }
        heroMovePoolCounter(FOOT_STEP_COUNTER_BATTLE, turnCount * stepsPerTurn);
        if (fightFloor_GetFightKindGetOkaneFlag(0) == 1) {
            fightSeqExec(action, fightSeqPrizeMoneyStart, 0);
        }
        if (fightFloor_GetFightKindGetNekoniKobanFlag(0) == 1) {
            if ((u8)fightEncountDataBiosGetFightKind(encountData) != FIGHT_KIND_ID_WILD_POKEMON ||
                fightNekoniKobanFlag != 1) {
                fightSeqExec(action, fightSeqKobanCheckStart, 0);
            }
        }
        if (fightFloorIsNowEncountVirtualBattle(0) == 1) {
            deckDataVirtualDB_SetFlagData(diskId, 1);
        }
        u8 initialStockCount = fightFloor_GetStockPokemonNum(0);
        u8 stockRemaining = initialStockCount;
        u8 index = 0;
        const u8 stockLimit = initialStockCount;
        for (; index < stockLimit; index++) {
            Pokemon *pokemon = fightFloor_GetStockPokemonPtr(0, index);
            if (pokemon != 0) {
                u8 ballId;
                DarkPokemon *darkPokemon;
                darkPokemon = pokemon->getDarkPokemon();
                ballId = fightFloor_GetStockPokemonBallID(0, index);
                darkPokemon->setStatus(DARK_POKEMON_STATUS_SNATCHED);
                darkPokemon->setSnatchTime(Hero::getHeroPtr()->getFootStep());
                darkPokemon->setOrgTrainer(trainerDataId);
                darkPokemon->setTrainerName(GSmsgGetStringPtr(trainerNameId));
                darkPokemon->setCatchBallID(ballId);
                u16 catchFloorId = darkPokemon->getCatchFloorId();
                if (catchFloorId == FLOOR_ID_DARK_POKEMON_CAPTURE || catchFloorId == 0) {
                    darkPokemon->setCatchFloorId(fightFloor_GetEncountFloorId());
                }
                u8 sentToBox = fightSeqItemSeq_AddPoke(pokemon, ballId, hostTrainer, fightTrainer_GetHeroPtr(hostTrainer));
                s32 msgId;
                if (sentToBox == 1) {
                    msgId = MSG_FIGHT_SNATCH_SENT_TO_BOX;
                } else {
                    msgId = MSG_FIGHT_POKEMON_JOINED_PARTY;
                }
                const u16 *name = pokemon_GetName(pokemon);
                fightMsgctrlSetValue(MSGCTRL_VALUE_ENEMY_MONS, (u32)name);
                fightMenuOpenMsg(msgId);
                fightMenuCloseMsg();
                if (--stockRemaining == 0) {
                    break;
                }
            }
        }
        fightFloor_SetStockPokemonNum(0, 0);
        if ((s32)darkPokemonGetSnatchSuccessNum() == (u16)darkpokemonBiosGetScenarioNum() - 1) {
            GSflagSet(GSFLAG_MIROR_B_TRACKING_ENABLED, 0);
        }
    } else {
        if ((u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_UNDERTAKER ||
            fightFloor_GetEncountDataId(0) == FIGHT_ENCOUNT_ID_UNDERTAKER_COLOSSEUM) {
            GSflagSet(GSFLAG_MIROR_B_APPEARANCE_COUNT, 0);
            GSflagSet(GSFLAG_MIROR_B_CURRENT_LOCATION, 0);
            GSflagSet(GSFLAG_MIROR_B_LOCATION_STEPS, 0);
        }
        if (fightFloor_GetEncountDataId(0) != FIGHT_ENCOUNT_ID_ZOOK_D5_OUT) {
            u8 stockCount = fightFloor_GetStockPokemonNum(0);
            for (u8 index = 0; index < stockCount; index++) {
                Pokemon *pokemon = fightFloor_GetStockPokemonPtr(0, index);
                if (pokemon != 0) {
                    DarkPokemon *darkPokemon = pokemon->getDarkPokemon();
                    u16 darkId = darkPokemon->getDarkPokemonID();
                    if (darkId != DARK_POKEMON_ID_NONE) {
                        _darkPokemonSetUnderTaker(DeckDarkPokemon::getDeckDarkPokemonObj(darkId), pokemon, trainerNameId);
                    }
                }
            }
        }
    }
    u8 index;
    Pokemon *pokemon;
    FightPokemon *fightPokemonAry[FIGHT_AI_FIGHT_POKEMON_MAX];
    u8 fightPokemonNum = fightFloorGetFightTrainerFightPokemonPtrAry(0, enemyTrainer, fightPokemonAry,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_ALL);
    if (fightFloor_GetEncountDataId(0) != FIGHT_ENCOUNT_ID_ZOOK_D5_OUT) {
        for (index = 0; index < fightPokemonNum; index++) {
            pokemon = fightPokemonGetPokemonPtr(fightPokemonAry[index]);
            u16 darkId = pokemon->getDarkpokemonDataID();
            if (darkId != DARK_POKEMON_ID_NONE) {
                _darkPokemonSetUnderTaker(DeckDarkPokemon::getDeckDarkPokemonObj(darkId), pokemon, trainerNameId);
            }
        }
    }
    u32 closingWazaAddress = reinterpret_cast<u32>(closingWaza);
    fightEnemyTrainerWazaSeqHdl = reinterpret_cast<WazaSequence *>(
        trainerSequenceSelected == 1 ? closingWazaAddress : 0);
    fightCloseAllMenu();
    return FIGHT_ACTION_RESULT_OK;
}

void _darkPokemonSetUnderTaker(DeckDarkPokemon *deck, Pokemon *pokemon, u16 trainerNameId)
{
    u32 footStep;
    DarkPokemon *darkPokemon;

    darkPokemon = pokemon->getDarkPokemon();
    if (deck->getWorth() == 0) {
        return;
    }
    footStep = Hero::getHeroPtr()->getFootStep();
    if (deck->getUnderTakerFlag() == 0 && fightFloorIsGcHeroWin(0, fightGetFightResultId()) == 0) {
        return;
    }
    if (darkPokemon->getStatus() >= DARK_POKEMON_STATUS_ESCAPED) {
        return;
    }
    darkPokemon->setStatus(DARK_POKEMON_STATUS_ESCAPED);
    darkPokemon->setEscapeTime(footStep);
    if (trainerNameId != MSG_NPC_NAME_MIROR_B) {
        const u16 *name = pokemon_GetName(pokemon);
        fightMsgctrlSetValue(MSGCTRL_VALUE_ENEMY_MONS, (u32)name);
        fightMenuOpenMsg(MSG_FIGHT_DARK_POKEMON_ESCAPED);
        fightMenuCloseMsg();
    }
}

extern "C" u8 fightActionFlowSyuuryouPre(FIGHT_ACTION *action)
{
    if (fightFloor_GetEnvSndId(0) != 0) {
        const s32 fadeTime = 1000;
        soundOpenPlayFadeOutIn(SOUND_SILENT_BGM, fadeTime, fadeTime, SOUND_VOLUME_MAX);
        const s32 fadeWaitFrames = 60;
        fightMainWaitFrame(fadeWaitFrames);
    }
    return FIGHT_ACTION_RESULT_OK;
}

static const int BATTLE_END_TURN_DELAY = 5;

enum FightActionPass {
    FIGHT_ACTION_PASS_ESCAPE,
    FIGHT_ACTION_PASS_REMAINING
};

u8 _fightActionFlowAllFightOutPokemonDoFightActionOneLoop(FIGHT_FLOOR *floor, u8 pass);

static inline FightOutPokemon *getActionActorAndFightType(FIGHT_ACTION *action, u16 *fightType)
{
    *fightType = fightFloor_GetFightType(0);
    return fightActionBiosGetActorFightTargetPtr(action);
}

static inline FightOutPokemon *getRelativeDefender(u16 targetId, u16 fightType)
{
    return static_cast<FightOutPokemon *>(fightTargetGetRelativeHostSideFightTargetIdToTragetPtr(targetId, fightType));
}

extern "C" u8 fightActionFlowFightOutPokemonOutWaza(FIGHT_ACTION *action)
{
    FightOutPokemon *attacker;
    u16 fightType;
    FightOutPokemon *defender;
    u16 wazaDataId;
    FIGHT_WAZA *waza;
    Pokemon *pokemon;
    s8 wazaBanme;

    attacker = getActionActorAndFightType(action, &fightType);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    if (!fightWazaCheckValid(waza)) {
        return FIGHT_ACTION_RESULT_INVALID_ACTION;
    }

    defender = getRelativeDefender(fightWaza_GetTargetDataId(waza), fightType);
    fightFloor_SetAttackPokemonPtr(0, attacker);
    fightFloor_SetDefensePokemonPtr(0, defender);

    pokemon = fightOutPokemonGetPokemonPtr(attacker);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    wazaDataId = fightOutPokemon_GetMotoWazaDataId(attacker);
    wazaBanme = fightWaza_GetWazaBanme(waza);
    if (fightWaza_GetAutoMakeFlag(waza) == 0) {
        if (wazaDataId != pokemon_GetPokemonWazaDataId(pokemon, (u8)wazaBanme)) {
            wazaDataId = pokemon_GetPokemonWazaDataId(pokemon, (u8)wazaBanme);
            fightWaza_SetMotoWazaDataId(waza, wazaDataId);
            fightWazaSetUseWazaStatus(waza, wazaDataId);
            defender = fightSeqSelectDefensePokemonPtr(attacker, wazaDataId, fightType, 0,
                                                       FIGHT_WAZA_TARGET_SELECT, 0, FIGHT_WAZA_RANGE_DEFAULT);
            fightFloor_SetDefPokemonAndAtkFightWazaTargetId(0, defender);
        }
    }

    fightSeqWazaExec(action, wazaDataId);
    if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_DARK_HYPER_MODE) == 0) {
        fightSeqCheckDarkPokemonJoutaiHyperAct(attacker, FIGHT_SEQ_HYPER_MODE_ENTER);
    }
    return FIGHT_ACTION_RESULT_OK;
}

extern "C" u8 fightActionFlowFightTrainerUseItem(FIGHT_ACTION *action)
{
    FightOutPokemon *pokemon;
    FIGHT_ITEM *fightItem;
    u16 itemDataId;
    FightOutPokemon *defender;
    u16 fightType;

    fightType = fightFloor_GetFightType(0);
    pokemon = fightActionBiosGetActorFightTargetPtr(action);
    fightFloor_SetAttackPokemonPtr(0, pokemon);

    fightItem = fightOutPokemon_GetFightItemPtr(pokemon);
    itemDataId = fightItem_GetItemDataId(fightItem);
    if (itemDB_GetKind(itemDataId) == ITEM_KIND_POKEMON_BALL) {
        defender = getRelativeDefender(fightItem_GetTargetDataId(fightItem), fightType);
    } else {
        defender = pokemon;
    }
    fightFloor_SetDefensePokemonPtr(0, defender);

    fightSeqItemExec(action, itemDataId);
    return FIGHT_ACTION_RESULT_OK;
}

extern "C" u8 fightActionFlowFightTrainerCall(FIGHT_ACTION *action)
{
    fightFloor_GetFightType(0);
    FightOutPokemon *pokemon = fightActionBiosGetActorFightTargetPtr(action);
    fightFloor_SetAttackPokemonPtr(0, pokemon);
    fightSeqCallExec(action);
    return FIGHT_ACTION_RESULT_OK;
}

extern "C" u8 fightActionFlowFightOutPokemonIrekae(FIGHT_ACTION *action)
{
    FightOutPokemon *pokemon = fightActionBiosGetActorFightTargetPtr(action);
    fightFloor_SetIrekaePokemonPtr(0, pokemon);
    fightOutPokemon_SetIrekaeTargetEntryId(pokemon, fightActionBiosGetBuffDataId(action));
    fightSeqIrekaeExec(action);
    return FIGHT_ACTION_RESULT_OK;
}

extern "C" u8 fightActionFlowFightNigeru(FIGHT_ACTION *action)
{
    FightOutPokemon *pokemon;
    u16 fightType;
    u8 resultWasSet;

    fightType = fightFloor_GetFightType(0);
    pokemon = fightActionBiosGetActorFightTargetPtr(action);

    fightSeqSpecificationActionCounterInit(pokemon);
    if (fightTargetIsHostSide(pokemon, fightType) == 1) {
        resultWasSet = fightFloorSetFightResultId(0, kFightResultLoseWin);
    } else {
        resultWasSet = fightFloorSetFightResultId(0, kFightResultWinLose);
    }
    if (resultWasSet == 1) {
        fightFloor_SetEscapePokemonPtr(0, pokemon);
    }
    return FIGHT_ACTION_RESULT_OK;
}

extern "C" u8 fightActionFlowOneTurnPost(FIGHT_ACTION *action)
{
    if (fightGetFightResultId() != kFightResultUndecided) {
        return FIGHT_ACTION_RESULT_OK;
    }

    fightSeqPost(action);
    fightMainWaitFrame(BATTLE_END_TURN_DELAY);
    fightFloorInitFightTarget(0);
    return FIGHT_ACTION_RESULT_OK;
}

extern "C" u8 fightActionFlowAllFightOutPokemonDoFightAction(FIGHT_ACTION *action)
{
    u8 result;

    fightFloorCreateFightOutPokemonPtrAry(0);
    fightFloorSortFightOutPokemonPtrAry(0, true);

    result = _fightActionFlowAllFightOutPokemonDoFightActionOneLoop(0, FIGHT_ACTION_PASS_ESCAPE);
    if (result != FIGHT_ACTION_RESULT_OK) {
        return result;
    }
    if (fightGetFightResultId() != kFightResultUndecided) {
        return FIGHT_ACTION_RESULT_OK;
    }

    fightSeqPre(action);
    result = _fightActionFlowAllFightOutPokemonDoFightActionOneLoop(0, FIGHT_ACTION_PASS_REMAINING);
    if (result != FIGHT_ACTION_RESULT_OK) {
        return result;
    }
    return FIGHT_ACTION_RESULT_OK;
}

u8 _fightActionFlowAllFightOutPokemonDoFightActionOneLoop(FIGHT_FLOOR *floor, u8 pass)
{
    FightOutPokemon *pokemon;
    FIGHT_ACTION action;
    FIGHT_ACTION *actionBuff;
    u16 slot;

    for (slot = 0; slot < FIGHT_OUT_POKEMON_COUNT; ++slot) {
        pokemon = fightFloor_GetFightOutPokemonPtrAry(floor, slot);
        if (pokemon == 0) {
            continue;
        }
        if (fightOutPokemonCheckFightOut(pokemon) == 0) {
            fightOutPokemon_SetFightActionFlag(pokemon, 1);
            continue;
        }
        actionBuff = fightOutPokemon_GetFightActionBuffPtr(pokemon);
        if (actionBuff == 0) {
            fightOutPokemon_SetFightActionFlag(pokemon, 1);
            continue;
        }
        if (fightActionCheckValid(actionBuff) == 0) {
            fightOutPokemon_SetFightActionFlag(pokemon, 1);
            continue;
        }

        if (pass == FIGHT_ACTION_PASS_ESCAPE) {
            if (fightActionGetKindDataId(actionBuff) != FIGHT_ACTION_KIND_FIGHT_NIGERU) {
                continue;
            }
        } else {
            if (fightActionGetKindDataId(actionBuff) == FIGHT_ACTION_KIND_FIGHT_NIGERU) {
                continue;
            }
        }
        if (fightOutPokemon_GetFightActionFlag(pokemon) == 1) {
            continue;
        }
        fightOutPokemon_SetFightActionFlag(pokemon, 1);

        action = *actionBuff;
        fightActionFlowFifo(&action);

        if (pass == FIGHT_ACTION_PASS_ESCAPE) {
            continue;
        }

        fightFloorInitFightTarget(0);
        if (fightGetFightResultId() != kFightResultUndecided) {
            fightGetFightResultId();
            return FIGHT_ACTION_RESULT_OK;
        }
    }

    return FIGHT_ACTION_RESULT_OK;
}
