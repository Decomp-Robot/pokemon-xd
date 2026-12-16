#include <GSthread.h>
#include <app/fight/fightKind.h>
#include <darkPokemon.h>
#include <deck.h>
#include <fight.h>
#include <fightFloor.h>
#include <fightMenu.h>
#include <fightSeq.h>
#include <fightTarget.h>
#include <fightTrainer.h>
#include <hero.h>
#include <joutaiData.h>
#include <menu.h>
#include <menuNameEntry.h>
#include <menuSub.h>
#include <messageIds.h>
#include <msgctrl.h>
#include <Pokemon.h>
#include <pokemonDB.h>
#include <window.h>
#include <winMsg.h>

static const int HP_PERCENT_SCALE = 100;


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
