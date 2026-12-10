#include <fightFloor.h>
#include <fightEncount.h>
#include <fightEncountBios.h>
#include <fightKindDataBios.h>
#include <fightMenu.h>
#include <fight.h>
#include <fightSeq.h>
#include <fightSide.h>
#include <fightTarget.h>
#include <app/fight/fightTrainer.h>
#include <app/fight/fightType.h>
#include <GSmsg.h>
#include <Pokemon.h>
#include <msgctrl.h>
#include <pokemonBios.h>
#include <itemData.h>
#include <pokemonDB.h>
#include <FightResult.h>
#include <app/fight/fightKind.h>
#include <menuCBRule.h>
#include <menuFight.h>
#include <joutaiData.h>
#include <fightPokemonBios.h>
#include <fightPokemonEnemy.h>
#include <hsdRandom.h>
#include <zokusei.h>
#include <fightTrainerDB.h>
#include <floorManager.h>
#include <GSthread.h>
#include <fightTrainerAi.h>
#include <waza.h>

static const s32 FIGHT_INPUT_THREAD_PRIORITY = 18;
static const u32 FIGHT_INPUT_THREAD_STACK_SIZE = 8192;
static const u16 FIGHT_INPUT_THREAD_LIMIT = 4;

u32 encount_floor_id;
FIGHT_FLOOR fight_floor;
s8 statusMenuCnt[4] = {
    FIGHT_STATUS_MENU_INACTIVE,
    FIGHT_STATUS_MENU_INACTIVE,
    FIGHT_STATUS_MENU_INACTIVE,
    FIGHT_STATUS_MENU_INACTIVE
};

static inline void fightFloorResetTargetPtrs(FIGHT_FLOOR *floor)
{
    const u16 targetReset[] = {
        FIGHT_FLOOR_STATUS_ATTACK_POKEMON_PTR,
        FIGHT_FLOOR_STATUS_DEFENSE_POKEMON_PTR,
        FIGHT_FLOOR_STATUS_ESCAPE_POKEMON_PTR,
        FIGHT_FLOOR_STATUS_IREKAE_POKEMON_PTR,
        FIGHT_FLOOR_STATUS_KIZETU_POKEMON_PTR,
        FIGHT_FLOOR_STATUS_TUIKAKOUKA_POKEMON_PTR,
        FIGHT_FLOOR_STATUS_TOKUSEI_POKEMON_PTR,
        FIGHT_FLOOR_STATUS_ITEM_POKEMON_PTR,
        FIGHT_FLOOR_STATUS_APPOINT_POKEMON_PTR,
        FIGHT_FLOOR_STATUS_APPOINT_TRAINER_PTR,
        FIGHT_FLOOR_STATUS_APPOINT_WAZA_PTR,
        FIGHT_FLOOR_STATUS_APPOINT_SIDE_PTR,
        FIGHT_FLOOR_STATUS_APPOINT_ITEM_PTR
    };

    for (u16 i = 0; i < sizeof(targetReset) / sizeof(targetReset[0]); i++) {
        fightFloorSetStatus(floor, 0, targetReset[i], 0, 0);
    }
}

s16 _fightFloorSetFightOutPokemonPtrAry(FightOutPokemon **pokemonArray, FightOutPokemon *pokemon);
void _fightFloorInitFightOutPokemonPtrAry(FightOutPokemon **pokemonArray);
s32 _fightFloorCreateFightOutPokemonPtrAry(FIGHT_FLOOR *floor, FightOutPokemon **pokemonArray, bool deployedOnly, u8 sideFilter, FightOutPokemon *referencePokemon);

u8 _fightFloorSetTuusinErrorFightResultSub(void *, u16, void *);

void fightFloor_SetStatusMenuCnt(s32 menuID, s8 count)
{
    switch (menuID) {
    case FIGHT_STATUS_MENU_LEFT:
        statusMenuCnt[0] = count;
        break;
    case FIGHT_STATUS_MENU_UP:
        statusMenuCnt[1] = count;
        break;
    case FIGHT_STATUS_MENU_DOWN:
        statusMenuCnt[2] = count;
        break;
    case FIGHT_STATUS_MENU_RIGHT:
        statusMenuCnt[3] = count;
        break;
    }
}

s8 fightFloor_GetStatusMenuCnt(s32 menuID)
{
    s8 count = FIGHT_STATUS_MENU_INACTIVE;

    switch (menuID) {
    case FIGHT_STATUS_MENU_LEFT:
        count = statusMenuCnt[0];
        break;
    case FIGHT_STATUS_MENU_UP:
        count = statusMenuCnt[1];
        break;
    case FIGHT_STATUS_MENU_DOWN:
        count = statusMenuCnt[2];
        break;
    case FIGHT_STATUS_MENU_RIGHT:
        count = statusMenuCnt[3];
        break;
    }
    return count;
}

struct Pokemon *fightFloorGetDefPokemonPtr(FIGHT_FLOOR *floor)
{
    if (floor == 0) {
        floor = fightFloorBiosGetFightFloorPtr();
        if (floor == 0) {
            return 0;
        }
    }
    FightOutPokemon *defensePokemon = fightFloor_GetDefensePokemonPtr(floor);
    if (defensePokemon == 0) {
        return 0;
    }
    return fightOutPokemonGetPokemonPtr(defensePokemon);
}

void fightFloorSetTuusinErrorFightResult(FIGHT_FLOOR *floor)
{
    fightFloorLoopValidFightOutPokemon(floor, _fightFloorSetTuusinErrorFightResultSub, 0, FIGHT_FLOOR_COMBATANT_VISIT_TRAINER_ORDER);
    fightFloorSetFightResultId(floor, kFightResultCommunicationError);
}

u8 _fightFloorSetTuusinErrorFightResultSub(void *pokemon, u16 index, void *argument)
{
    fightOutPokemon_SetFightActionFlag((FightOutPokemon *)pokemon, 1);
    return 1;
}

void fightFloorSetTimeOutAllFightResult(FIGHT_FLOOR *floor)
{
    if (fightGetFightResultId() == kFightResultCommunicationError) {
        return;
    }

    u16 otherNokoriPokemonNum;
    u32 otherNokoriHp;
    u32 hostNokoriHp;
    u16 hostNokoriPokemonNum;
    FIGHT_SIDE *otherSide;
    u32 otherHpRate;
    u32 hostHpRate;
    u16 trainerNum = fightFloor_GetFightTypeTrainerNum(floor);
    u16 pokemonNum = fightFloor_GetFightTypeEntryPokemonNum(floor);

    FIGHT_SIDE *hostSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_HOST_SIDE, 0);
    hostNokoriPokemonNum = fightSideGetNokoriFightPokemonNum(hostSide, trainerNum, pokemonNum);
    hostNokoriHp = fightSideGetFightPokemonNokoriHp(hostSide, trainerNum, pokemonNum);
    hostHpRate = hostNokoriHp * FIGHT_AI_RATE_PERCENT / fightSideGetFightPokemonMaxHp(hostSide, trainerNum, pokemonNum);

    otherSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_HOST_ENEMY_SIDE, 0);
    otherNokoriPokemonNum = fightSideGetNokoriFightPokemonNum(otherSide, trainerNum, pokemonNum);
    otherNokoriHp = fightSideGetFightPokemonNokoriHp(otherSide, trainerNum, pokemonNum);
    otherHpRate = otherNokoriHp * FIGHT_AI_RATE_PERCENT / fightSideGetFightPokemonMaxHp(otherSide, trainerNum, pokemonNum);

    fightFloorSetFightResultId(floor, 0);
    if (hostNokoriPokemonNum > otherNokoriPokemonNum) {
        fightFloorSetFightResultId(floor, kFightResultHostVictory);
    }
    if (hostNokoriPokemonNum < otherNokoriPokemonNum) {
        fightFloorSetFightResultId(floor, kFightResultOtherSideVictory);
    }

    if (fightGetFightResultId() != 0) {
        return;
    }
    if (hostHpRate >= otherHpRate) {
        fightFloorSetFightResultId(floor, kFightResultHostVictory);
    }
    if (hostHpRate <= otherHpRate) {
        fightFloorSetFightResultId(floor, kFightResultOtherSideVictory);
    }
}

u8 fightFloorIsUseFightTimerCommand(FIGHT_FLOOR *floor)
{
    u8 regulationFlag = fightFloor_GetFightKindRegulationFlag(floor);
    s32 timeLimit = menuCBRule_GetCommandTimeLimit();

    if (regulationFlag == 1 && timeLimit > 0) {
        return 1;
    }
    return 0;
}

u8 fightFloorIsUseFightTimerAll(FIGHT_FLOOR *floor)
{
    u8 regulationFlag = fightFloor_GetFightKindRegulationFlag(floor);
    s32 timeLimit = menuCBRule_GetBattleTimeLimit();

    if (regulationFlag == 1 && timeLimit > 0) {
        return 1;
    }
    return 0;
}

void fightFloorInitFightStart(FIGHT_FLOOR *floor)
{
    FIGHT_SIDE *fightSide = 0;
    FIGHT_TRAINER *fightTrainer = 0;
    u16 trainer = 0;
    u16 pokemon = 0;
    u16 side = 0;

    for (side = 0; side < FIGHT_FLOOR_SIDE_COUNT; side++) {
        fightSide = fightFloor_GetFightSidePtr(floor, side);
        if (fightSide == 0) {
            continue;
        }
        for (trainer = 0; trainer < FIGHT_SIDE_TRAINER_COUNT; trainer++) {
            fightTrainer = fightSide_GetFightTrainerPtr(fightSide, trainer);
            if (fightTrainer == 0) {
                continue;
            }
            for (pokemon = 0; pokemon < FIGHT_TRAINER_FIGHTOUT_POKEMON_COUNT; pokemon++) {
                FightOutPokemon *fightOutPokemon = fightTrainer_GetFightoutPokemonPtr(fightTrainer, pokemon);
                if (fightOutPokemon != 0) {
                    fightOutPokemon_SetUsedItemDataId(fightOutPokemon, 0);
                }
            }
        }
    }
}

u8 fightFloorIsNowEncountOpeningVirtualBattle(FIGHT_FLOOR *floor)
{
    u8 fightKind = (u8)fightFloor_GetFightKind(floor);
    u16 diskId = fightEncountDataBiosGetDiskId(fightEncountDataBiosGetPtr(fightGetFightEncountDataId()));

    if (fightKind == FIGHT_KIND_ID_BATTLE_DISK && diskId == 0) {
        return 1;
    }
    return 0;
}

u8 fightFloorIsNowEncountVirtualBattle(FIGHT_FLOOR *floor)
{
    u8 fightKind = (u8)fightFloor_GetFightKind(floor);
    u16 diskId = fightEncountDataBiosGetDiskId(fightEncountDataBiosGetPtr(fightGetFightEncountDataId()));

    if ((fightKind == FIGHT_KIND_ID_BATTLE_DISK || fightKind == FIGHT_KIND_ID_VIRTUAL_TUTORIAL) && diskId != 0) {
        return 1;
    }
    return 0;
}

u8 fightFloorIsNowEncountHostPokemonKime(FIGHT_FLOOR *floor)
{
    fightEncountDataBiosGetPtr(fightFloor_GetEncountDataId(floor));
    return 0;
}

u8 fightFloorIsNowEncountHostEnemyPokemonKime(FIGHT_FLOOR *floor)
{
    u16 encountId = fightFloor_GetEncountDataId(floor);
    s32 fightKind = (u8)fightEncountDataBiosGetFightKind(fightEncountDataBiosGetPtr(encountId));

    switch (fightKind) {
    case FIGHT_KIND_ID_WILD_POKEMON:
    case FIGHT_KIND_ID_BATTLE_BINGO:
        return 1;
    }
    if (encountId == FIGHT_ENCOUNT_ID_UNK_217) {
        return 1;
    }
    return encountId == FIGHT_ENCOUNT_ID_UNK_401;
}

u8 fightFloorIsNowEncountSnatchOnly(FIGHT_FLOOR *floor)
{
    return fightFloor_GetEncountDataId(floor) == FIGHT_ENCOUNT_ID_UNK_224;
}

u8 fightFloorIsNowEncountTuusinTaisen(FIGHT_FLOOR *floor)
{
    return (u8)fightFloor_GetFightKind(floor) == FIGHT_KIND_ID_LINK;
}

u32 fightFloorGetBgmSndDataId(FIGHT_FLOOR *floor)
{
    return fightEncountGetBgmSndDataId(fightFloor_GetEncountDataId(floor));
}

void fightFloorSetMenuFightAction(FIGHT_FLOOR *floor, FightOutPokemon *pokemon, FightMenuTopParam *param)
{
    GScharCpy(param->mNickname, fightOutPokemonGetNicknamePtr(pokemon));
    if (fightFloor_GetFightKindNigeruFlag(floor) == 1) {
        param->mCanPlaySeq = 0;
    } else {
        param->mCanPlaySeq = 1;
    }
}

void fightFloorSetShadow(void)
{
}

typedef struct {
    FIGHT_TRAINER *mTrainer;
    s32 mAllies;
    u32 mCount;
    FightPokemon **mPokemonArray;
    u32 mEntryPokemonNum;
    s32 mDeployedOnly;
} FIGHT_POKEMON_PTR_ARY_WORK;

typedef struct {
    FIGHT_TRAINER *mTrainer;
    FightOutPokemon **mPokemonArray;
    u32 mCount;
    s32 mAllies;
    s32 mDeployedOnly;
} FIGHT_OUT_POKEMON_PTR_ARY_WORK;

typedef struct {
    FightOutPokemon *mPokemon;
    u32 mWazaDataId;
    u32 mFound;
} HUUIN_WAZA_CHECK_WORK;

u8 _fightFloorGetFightTrainerFightPokemonPtrArySub(void *target, u16 fightType, void *argument);
u8 _fightFloorGetFightTrainerFightOutPokemonPtrArySub(void *target, u16 fightType, void *argument);
u8 _fightFloorCheckHuuinWazaFightOutPokemonSub(void *target, u16 fightType, void *argument);


u8 fightFloorGetFightTrainerFightOutPokemonIsFightActionAttackWazaOut(FIGHT_FLOOR *floor, FIGHT_TRAINER *trainer, u8 allies, u8 deployedOnly, u16 wazaDataId, FightOutPokemon *target)
{
    FightOutPokemon *pokemonArray[FIGHT_OUT_POKEMON_COUNT];
    u16 count = fightFloorGetFightTrainerFightOutPokemonPtrAry(floor, trainer, pokemonArray, allies, deployedOnly);

    for (u16 index = 0; index < count; index++) {
        if (fightOutPokemonIsFightActionAttackWazaOut(pokemonArray[index], wazaDataId, target) == 1) {
            return 1;
        }
    }
    return 0;
}

u16 fightFloorGetFightTrainerFightPokemonPtrAry(FIGHT_FLOOR *floor, FIGHT_TRAINER *trainer, FightPokemon **pokemonArray, u8 allies, u8 deployedOnly)
{
    FIGHT_POKEMON_PTR_ARY_WORK work;

    for (u16 index = 0; index < FIGHT_AI_FIGHT_POKEMON_MAX; index++) {
        pokemonArray[index] = 0;
    }

    work.mTrainer = trainer;
    work.mAllies = allies;
    work.mCount = 0;
    work.mPokemonArray = pokemonArray;
    work.mEntryPokemonNum = fightFloor_GetFightTypeEntryPokemonNum(0);
    work.mDeployedOnly = deployedOnly;

    fightFloorLoopValidFightTrainer(floor, _fightFloorGetFightTrainerFightPokemonPtrArySub, &work, FIGHT_FLOOR_TRAINER_VISIT_SYNCHRONOUS);

    return (u16)work.mCount;
}

u8 _fightFloorGetFightTrainerFightPokemonPtrArySub(void *target, u16 fightType, void *argument)
{
    FIGHT_POKEMON_PTR_ARY_WORK *work = (FIGHT_POKEMON_PTR_ARY_WORK *)argument;
    FIGHT_TRAINER *trainer = (FIGHT_TRAINER *)target;
    FIGHT_TRAINER *workTrainer = work->mTrainer;
    FightPokemon **pokemonArray = work->mPokemonArray;
    u16 index;
    u16 entryPokemonNum;

    if (fightTrainerCheckValid(trainer) == 0) {
        return 1;
    }
    if (work->mAllies == 0) {
        if (fightTrainerIsAllyFightTargetPtr(trainer, workTrainer, fightType) == 1) {
            return 1;
        }
    } else {
        if (fightTrainerIsAllyFightTargetPtr(trainer, workTrainer, fightType) == 0) {
            return 1;
        }
    }
    entryPokemonNum = (u16)work->mEntryPokemonNum;
    for (index = 0; index < entryPokemonNum; index++) {
        FightPokemon *pokemon = fightTrainerGetValidFightPokemonPtr(trainer, index);
        if (pokemon == 0) {
            continue;
        }
        if (work->mDeployedOnly == 1 && fightPokemonCheckFightOut(pokemon) == 0) {
            continue;
        }
        pokemonArray[work->mCount] = pokemon;
        work->mCount++;
    }
    return 1;
}

u16 fightFloorGetFightTrainerFightOutPokemonPtrAry(FIGHT_FLOOR *floor, FIGHT_TRAINER *trainer, FightOutPokemon **pokemonArray, u8 allies, u8 deployedOnly)
{
    FIGHT_OUT_POKEMON_PTR_ARY_WORK work;

    _fightFloorInitFightOutPokemonPtrAry(pokemonArray);

    work.mTrainer = trainer;
    work.mPokemonArray = pokemonArray;
    work.mCount = 0;
    work.mAllies = allies;
    work.mDeployedOnly = deployedOnly;

    fightFloorLoopValidFightOutPokemon(floor, _fightFloorGetFightTrainerFightOutPokemonPtrArySub, &work, FIGHT_FLOOR_COMBATANT_VISIT_TRAINER_ORDER);

    return (u16)work.mCount;
}

u8 _fightFloorGetFightTrainerFightOutPokemonPtrArySub(void *target, u16 fightType, void *argument)
{
    FIGHT_OUT_POKEMON_PTR_ARY_WORK *work = (FIGHT_OUT_POKEMON_PTR_ARY_WORK *)argument;
    FightOutPokemon *pokemon = (FightOutPokemon *)target;
    FIGHT_TRAINER *workTrainer = work->mTrainer;
    FightOutPokemon **pokemonArray = work->mPokemonArray;

    if (work->mDeployedOnly == 1 && fightOutPokemonCheckFightOut(pokemon) == 0) {
        return 1;
    }
    if (work->mAllies == 0) {
        if (fightTrainerIsAllyFightTargetPtr(workTrainer, pokemon, fightType) == 1) {
            return 1;
        }
    } else {
        if (fightTrainerIsAllyFightTargetPtr(workTrainer, pokemon, fightType) == 0) {
            return 1;
        }
    }
    pokemonArray[work->mCount] = pokemon;
    work->mCount++;
    return 1;
}

s32 fightFloorGetFightOutPokemonPtrAry(FIGHT_FLOOR *floor, bool deployedOnly, u8 sideFilter, FightOutPokemon *referencePokemon, FightOutPokemon **pokemonArray)
{
    _fightFloorInitFightOutPokemonPtrAry(pokemonArray);
    return _fightFloorCreateFightOutPokemonPtrAry(floor, pokemonArray, deployedOnly, sideFilter, referencePokemon);
}

u8 fightFloorIsGcHeroWin(FIGHT_FLOOR *floor, u16 result)
{
    if (result == kFightResultHostVictory || result == kFightResultOtherSideVictory) {
        if (fightFloorIsGcHeroHostSide(floor) == 1) {
            if (result == kFightResultHostVictory) {
                return 1;
            }
        } else if (result == kFightResultOtherSideVictory) {
            return 1;
        }
    }
    return 0;
}

u8 fightFloorIsGcHeroHostSide(FIGHT_FLOOR *floor)
{
    u8 fightType = (u8)fightFloor_GetFightType(floor);
    FIGHT_TRAINER *trainer = fightFloorGetGcHeroFightTrainerPtr(floor);

    if (trainer != 0 && fightTargetIsHostSide(trainer, fightType) == 1) {
        return 1;
    }
    return 0;
}

u8 fightFloorCheckHuuinWazaFightOutPokemon(FIGHT_FLOOR *floor, FightOutPokemon *pokemon, u16 wazaDataId)
{
    HUUIN_WAZA_CHECK_WORK work;

    work.mPokemon = pokemon;
    work.mWazaDataId = wazaDataId;
    work.mFound = 0;

    fightFloorLoopValidFightOutPokemon(floor, _fightFloorCheckHuuinWazaFightOutPokemonSub, &work, FIGHT_FLOOR_COMBATANT_VISIT_TRAINER_ORDER);

    return work.mFound != 0;
}

u8 _fightFloorCheckHuuinWazaFightOutPokemonSub(void *target, u16 fightType, void *argument)
{
    HUUIN_WAZA_CHECK_WORK *work = (HUUIN_WAZA_CHECK_WORK *)argument;
    FightOutPokemon *pokemon = (FightOutPokemon *)target;
    FightOutPokemon *workPokemon = work->mPokemon;
    u16 wazaDataId = (u16)work->mWazaDataId;

    if (fightOutPokemonCheckFightOut(pokemon) == 0) {
        return 1;
    }
    if (fightOutPokemonIsAlly(pokemon, workPokemon) == 0
        && fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_IMPRISON) == 1
        && pokemonSearchWazaDataId(fightOutPokemonGetPokemonPtr(pokemon), wazaDataId) >= 0) {
        work->mFound = 1;
        return 0;
    }
    return 1;
}

s32 _fightFloorCreateFightOutPokemonPtrAry(FIGHT_FLOOR *floor, FightOutPokemon **pokemonArray, bool deployedOnly, u8 sideFilter, FightOutPokemon *referencePokemon);
FightOutPokemon *_fightFloorLoopValidFightOutPokemonSub(FIGHT_FLOOR *floor, u16 side, u16 trainer, u16 pokemon);
u8 _fightFloorGetValidFightOutPokemonCountSub(void *pokemon, u16 index, void *argument);
u8 _fightFloorInitFightOutPokemonPtrAryFightWazaJoutaiSub(void *pokemon, u16 index, void *argument);

struct FightOutPokemonCountArgument {
    FightOutPokemon *mReferencePokemon;
    u32 mCount;
    s32 mSide;
    u32 mValidOnly;
};

u8 fightFloorCheckFightActionFightOutPokemonIrekaeSelect(FIGHT_FLOOR *floor, FightOutPokemon *fightOutPokemon, FightOutPokemon **out)
{
    FightOutPokemon *shadowTagPokemon;
    FightOutPokemon *arenaTrapPokemon;
    FightOutPokemon *magnetPullPokemon;
    u8 canEscapeArenaTrap = 0;
    u8 isSteelType = 0;

    if (fightOutPokemonCheckValid(fightOutPokemon) == 0) {
        return FIGHT_FLOOR_SWITCH_ALLOWED;
    }

    shadowTagPokemon = fightFloorGetFightOutPokemonPtrAryPokemonTokuseiDataIdFirst(
        floor, TOKUSEI_DATA_ID_SHADOW_TAG, FIGHT_FLOOR_COMBATANT_VISIT_TRAINER_ORDER, FIGHT_FLOOR_RELATION_REFERENCE_OPPOSING_SIDE, fightOutPokemon);
    arenaTrapPokemon = fightFloorGetFightOutPokemonPtrAryPokemonTokuseiDataIdFirst(
        floor, TOKUSEI_DATA_ID_ARENA_TRAP, FIGHT_FLOOR_COMBATANT_VISIT_TRAINER_ORDER, FIGHT_FLOOR_RELATION_REFERENCE_OPPOSING_SIDE, fightOutPokemon);
    magnetPullPokemon = fightFloorGetFightOutPokemonPtrAryPokemonTokuseiDataIdFirst(
        floor, TOKUSEI_DATA_ID_MAGNET_PULL, FIGHT_FLOOR_COMBATANT_VISIT_TRAINER_ORDER, FIGHT_FLOOR_RELATION_ANY_EXCEPT_REFERENCE, fightOutPokemon);

    if (fightOutPokemonIsZokuseiDataId(fightOutPokemon, ZOKUSEI_DATA_ID_FLYING) == 1 ||
        fightOutPokemonGetTokuseiDataId(fightOutPokemon) == TOKUSEI_DATA_ID_LEVITATE) {
        canEscapeArenaTrap = 1;
    }

    if (fightOutPokemonIsZokuseiDataId(fightOutPokemon, ZOKUSEI_DATA_ID_STEEL) == 1) {
        isSteelType = 1;
    }

    if (fightOutPokemonIsJoutaiDataId(fightOutPokemon, JOUTAI_TRAPPING) == 1 ||
        fightOutPokemonIsJoutaiDataId(fightOutPokemon, JOUTAI_PARTIAL_TRAPPING) == 1 ||
        fightOutPokemonIsJoutaiDataId(fightOutPokemon, JOUTAI_INGRAIN) == 1) {
        return FIGHT_FLOOR_SWITCH_BLOCKED_BY_STATUS;
    }

    if (shadowTagPokemon != 0) {
        if (out != 0) {
            *out = shadowTagPokemon;
        }
        return FIGHT_FLOOR_SWITCH_BLOCKED_BY_ABILITY;
    }
    if (arenaTrapPokemon != 0 && canEscapeArenaTrap == 0) {
        if (out != 0) {
            *out = arenaTrapPokemon;
        }
        return FIGHT_FLOOR_SWITCH_BLOCKED_BY_ABILITY;
    }
    if (magnetPullPokemon != 0 && isSteelType == 1) {
        if (out != 0) {
            *out = magnetPullPokemon;
        }
        return FIGHT_FLOOR_SWITCH_BLOCKED_BY_ABILITY;
    }

    return FIGHT_FLOOR_SWITCH_ALLOWED;
}

u8 fightFloorIsLastActionFightOutPokemon(FIGHT_FLOOR *floor)
{
    FightOutPokemon *pokemon = 0;
    u16 index = 0;
    u8 result = 1;

    for (index = 0; index < FIGHT_OUT_POKEMON_COUNT; index++) {
        pokemon = fightFloor_GetFightOutPokemonPtrAry(floor, index);
        FIGHT_ACTION *fightAction;

        if (pokemon == 0) {
            continue;
        }
        if (fightOutPokemonCheckFightOut(pokemon) == 0) {
            continue;
        }
        fightAction = fightOutPokemon_GetFightActionBuffPtr(pokemon);
        if (fightAction == 0) {
            continue;
        }
        if (!fightActionCheckValid(fightAction)) {
            continue;
        }
        if (fightOutPokemon_GetFightActionFlag(pokemon) != 0) {
            continue;
        }
        result = 0;
        break;
    }

    return result;
}

void fightFloorReplaceFightOutPokemonAttackToDefense(FIGHT_FLOOR *floor)
{
    FightOutPokemon *attacker;
    FightOutPokemon *defender;

    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, floor);
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, floor);

    fightFloor_SetAttackPokemonPtr(floor, defender);
    fightFloor_SetDefPokemonAndAtkFightWazaTargetId(floor, attacker);
}

FightOutPokemon *fightFloorGetFightOutBanmeToValidFightOutPokemon(FIGHT_FLOOR *floor, u16 banme)
{
    u16 trainer = 0;
    u16 pokemon = 0;
    u16 side = 0;

    fightFloor_GetFightType(floor);
    u16 trainerNum = fightFloor_GetFightTypeTrainerNum(floor);
    u16 pokemonNum = fightFloor_GetFightTypeFightoutPokemonNum(floor);
    u16 validIndex = 0;

    for (pokemon = 0; pokemon < pokemonNum; pokemon++) {
        for (trainer = 0; trainer < trainerNum; trainer++) {
            for (side = 0; side < FIGHT_FLOOR_SIDE_COUNT; side++) {
                FightOutPokemon *validPokemon = _fightFloorLoopValidFightOutPokemonSub(floor, side, trainer, pokemon);

                if (validPokemon != 0 && validIndex == banme) {
                    return validPokemon;
                }
                validIndex++;
            }
        }
    }

    return 0;
}

s32 fightFloorGetEnemyFightSideManyDamageHpRate(FIGHT_FLOOR *floor, FightOutPokemon *pokemon)
{
    FightOutPokemonEnemy *enemyArray;
    s32 hpRate;
    FightOutPokemonEnemy *enemy;
    u16 index;
    if (pokemon == 0) {
        return -1;
    }

    enemyArray = fightOutPokemon_GetFightOutPokemonEnemyPtr(pokemon, 0);
    hpRate = -1;
    for (index = 0; index < FIGHT_OUT_POKEMON_ENEMY_MAX; index++) {
        enemy = &enemyArray[index];
        FightOutPokemon *targetPokemon;
        u16 initHp;
        u16 damage;
        s32 damageRate;

        if (!fightOutPokemonEnemyCheckValid(enemy)) {
            continue;
        }
        targetPokemon = fightOutPokemonEnemyBiosGetTargetFightOutPokemonPtr(enemy);
        if (targetPokemon == 0) {
            continue;
        }
        if (fightOutPokemonCheckValid(targetPokemon) == 0) {
            continue;
        }
        initHp = fightOutPokemonEnemyBiosGetInitHp(enemy);
        damage = fightOutPokemonEnemyBiosGetDamage(enemy);
        if (initHp == 0) {
            initHp = 1;
        }
        damageRate = damage * FIGHT_AI_RATE_PERCENT / initHp;
        if (damageRate > hpRate) {
            hpRate = damageRate;
        }
    }

    return hpRate;
}

s32 fightFloorGetEnemyFightSideLittleNokoriHpRate(FIGHT_FLOOR *floor, FightOutPokemon *pokemon)
{
    FightOutPokemon *pokemonArray[FIGHT_OUT_POKEMON_COUNT];
    s32 count;
    s32 hpRate;
    u16 index;
    FightOutPokemon *targetPokemon;

    if (pokemon == 0) {
        return -1;
    }

    _fightFloorInitFightOutPokemonPtrAry(pokemonArray);
    count = _fightFloorCreateFightOutPokemonPtrAry(floor, pokemonArray, true, FIGHT_FLOOR_SIDE_FILTER_OPPOSING_SIDE, pokemon);
    if ((u16)count == 0) {
        return -1;
    }

    for (index = 0; index < (u16)count; index++) {
        targetPokemon = pokemonArray[index];
        u16 nowHp;
        u16 maxHp;

        if (targetPokemon == 0) {
            continue;
        }
        nowHp = fightOutPokemonNowHpWaruValue(targetPokemon, 1);
        maxHp = fightOutPokemonMaxHpWaruValue(targetPokemon, 1);
        if (maxHp == 0) {
            maxHp = 1;
        }
        hpRate = nowHp * FIGHT_AI_RATE_PERCENT / maxHp;
        break;
    }

    for (index = 0; index < (u16)count; index++) {
        targetPokemon = pokemonArray[index];
        u16 nowHp;
        u16 maxHp;
        s32 targetRate;

        if (targetPokemon == 0) {
            continue;
        }
        nowHp = fightOutPokemonNowHpWaruValue(targetPokemon, 1);
        maxHp = fightOutPokemonMaxHpWaruValue(targetPokemon, 1);
        if (maxHp == 0) {
            maxHp = 1;
        }
        targetRate = nowHp * FIGHT_AI_RATE_PERCENT / maxHp;
        if (targetRate < hpRate) {
            hpRate = targetRate;
        }
    }

    return hpRate;
}

FightOutPokemon *fightFloorGetFightOutPokemonPtrRandom(FIGHT_FLOOR *floor, bool validOnly, u8 sideFilter, FightOutPokemon *referencePokemon)
{
    FightOutPokemon *pokemonArray[FIGHT_OUT_POKEMON_COUNT];
    FightOutPokemon *pokemon;
    s32 count;
    u16 randomValue;
    u16 randomIndex;

    _fightFloorInitFightOutPokemonPtrAry(pokemonArray);
    count = _fightFloorCreateFightOutPokemonPtrAry(floor, pokemonArray, validOnly, sideFilter, referencePokemon);
    if ((u16)count == 0) {
        return 0;
    }

    randomValue = HSD_Rand();
    randomIndex = randomValue % (u16)count;
    if (randomIndex >= FIGHT_OUT_POKEMON_COUNT) {
        return 0;
    }

    pokemon = pokemonArray[randomIndex];
    if (pokemon == 0) {
        return 0;
    }

    return pokemon;
}

u16 fightFloorGetValidFightOutPokemonCount(FIGHT_FLOOR *floor, u32 side, FightOutPokemon *pokemon, u32 validOnly)
{
    FightOutPokemonCountArgument argument;

    argument.mReferencePokemon = pokemon;
    argument.mCount = 0;
    argument.mSide = (u8)side;
    argument.mValidOnly = (u8)validOnly;

    fightFloorLoopValidFightOutPokemon(floor, _fightFloorGetValidFightOutPokemonCountSub, &argument, FIGHT_FLOOR_COMBATANT_VISIT_TRAINER_ORDER);

    return argument.mCount;
}

u8 _fightFloorGetValidFightOutPokemonCountSub(void *pokemonVoid, u16 index, void *argumentVoid)
{
    FightOutPokemon *pokemon = (FightOutPokemon *)pokemonVoid;
    FightOutPokemonCountArgument *argument = (FightOutPokemonCountArgument *)argumentVoid;
    FightOutPokemon *referencePokemon = argument->mReferencePokemon;
    u32 validOnly = argument->mValidOnly != 0;
    void *referenceSide;
    void *pokemonSide;

    if (validOnly == 1 && fightOutPokemonCheckFightOut(pokemon) == 0) {
        return 1;
    }

    if (referencePokemon == 0) {
        referenceSide = 0;
    } else if (argument->mSide == FIGHT_FLOOR_SIDE_FILTER_OWN_SIDE) {
        referenceSide = fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, referencePokemon);
    } else if (argument->mSide == FIGHT_FLOOR_SIDE_FILTER_OPPOSING_SIDE) {
        referenceSide = fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OPPOSING_SIDE, referencePokemon);
    } else {
        referenceSide = 0;
    }

    pokemonSide = fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, pokemon);

    if (argument->mSide == FIGHT_FLOOR_SIDE_FILTER_OWN_SIDE ||
        argument->mSide == FIGHT_FLOOR_SIDE_FILTER_OPPOSING_SIDE) {
        if (referenceSide == 0) {
            return 1;
        }
    }

    if (argument->mSide == FIGHT_FLOOR_SIDE_FILTER_ALL) {
        if (referencePokemon != 0 && referencePokemon == pokemon) {
            return 1;
        }
    } else if (argument->mSide == FIGHT_FLOOR_SIDE_FILTER_OWN_SIDE ||
               argument->mSide == FIGHT_FLOOR_SIDE_FILTER_OPPOSING_SIDE) {
        if (referenceSide != pokemonSide) {
            return 1;
        }
    } else {
        return 1;
    }

    argument->mCount++;

    return 1;
}

void fightFloorInitFightOutPokemonPtrAryFightWazaJoutai(FIGHT_FLOOR *floor)
{
    fightFloorLoopValidFightOutPokemon(floor, _fightFloorInitFightOutPokemonPtrAryFightWazaJoutaiSub, 0, FIGHT_FLOOR_COMBATANT_VISIT_TRAINER_ORDER);
}

u8 _fightFloorInitFightOutPokemonPtrAryFightWazaJoutaiSub(void *pokemonVoid, u16 index, void *argument)
{
    fightWazaInitJoutai(fightOutPokemon_GetFightWazaPtr((FightOutPokemon *)pokemonVoid));

    return 1;
}

void fightFloorSetNowKaisuuJoutaiDataId(FIGHT_FLOOR *floor, u16 joutaiDataId, s8 nowKaisuu)
{
    if (joutaiDataBiosGetStatus(joutaiDataId) == FIGHT_FLOOR_STATUS_JOUTAI_PTR) {
        joutaiSetNowKaisuuJoutaiDataId(floor, joutaiDataId, nowKaisuu);
    }
}

s8 fightFloorGetNowKaisuuJoutaiDataId(FIGHT_FLOOR *floor, u16 joutaiDataId)
{
    if (joutaiDataBiosGetStatus(joutaiDataId) != FIGHT_FLOOR_STATUS_JOUTAI_PTR) {
        return -1;
    } else {
        return joutaiGetNowKaisuuJoutaiDataId(floor, joutaiDataId);
    }
}

s8 fightFloorGetKaisuuJoutaiDataId(FIGHT_FLOOR *floor, u16 joutaiDataId)
{
    if (joutaiDataBiosGetStatus(joutaiDataId) != FIGHT_FLOOR_STATUS_JOUTAI_PTR) {
        return -1;
    } else {
        return joutaiGetKaisuuJoutaiDataId(floor, joutaiDataId);
    }
}

void fightFloorWriteJoutaiDataId(FIGHT_FLOOR *floor, u16 joutaiDataId, u16 value)
{
    if (joutaiDataBiosGetStatus(joutaiDataId) == FIGHT_FLOOR_STATUS_JOUTAI_PTR) {
        joutaiWriteJoutaiDataId(floor, joutaiDataId, value);
    }
}

u8 fightFloorCheckWriteJoutaiDataId(FIGHT_FLOOR *floor, u16 joutaiDataId)
{
    if (joutaiDataBiosGetStatus(joutaiDataId) != FIGHT_FLOOR_STATUS_JOUTAI_PTR) {
        return 0;
    } else {
        return joutaiCheckWriteJoutaiDataId(floor, joutaiDataId);
    }
}

u8 fightFloorIsJoutaiDataId(FIGHT_FLOOR *floor, u16 joutaiDataId)
{
    if (joutaiDataBiosGetStatus(joutaiDataId) != FIGHT_FLOOR_STATUS_JOUTAI_PTR) {
        return 0;
    } else {
        return joutaiIsJoutaiDataId(floor, joutaiDataId);
    }
}

void fightFloorInitJoutaiDataId(FIGHT_FLOOR *floor, u16 joutaiDataId)
{
    if (joutaiDataBiosGetStatus(joutaiDataId) == FIGHT_FLOOR_STATUS_JOUTAI_PTR) {
        joutaiInitJoutaiDataId(floor, joutaiDataId);
    }
}

FIGHT_TRAINER *fightFloorGetGcHeroFightTrainerPtr(FIGHT_FLOOR *floor)
{
    FIGHT_SIDE *side = 0;
    u16 trainerIndex = 0;
    u16 sideIndex = 0;
    u8 trainerNum;
    FIGHT_TRAINER *trainer = 0;

    fightFloor_GetFightType(floor);
    trainerNum = (u8)fightFloor_GetFightTypeTrainerNum(floor);
    for (sideIndex = 0; sideIndex < FIGHT_FLOOR_SIDE_COUNT; sideIndex++) {
        side = fightFloorGetValidFightSidePtr(floor, sideIndex);

        if (side == 0) {
            continue;
        }
        for (trainerIndex = 0; trainerIndex < (u32)trainerNum; trainerIndex++) {
            trainer = fightSideGetValidFightTrainerPtr(side, trainerIndex);

            if (trainer == 0) {
                continue;
            }
            if (fightTrainerIsGcHero(trainer) == 1) {
                return trainer;
            }
        }
    }
    return 0;
}

void fightFloorLoopValidFightTrainer(FIGHT_FLOOR *floor, u8 (*callback)(void *, u16, void *), void *argument, u32 mode)
{
    GSthread *threads[FIGHT_INPUT_THREAD_LIMIT];
    u16 threadIndex;
    u16 sideIndex;
    FIGHT_SIDE *side;
    u16 trainerIndex;
    u8 trainerNum;
    u16 fightType;

    fightType = (u16)fightFloor_GetFightType(0);
    trainerNum = (u8)fightFloor_GetFightTypeTrainerNum(0);
    for (threadIndex = 0; threadIndex < FIGHT_INPUT_THREAD_LIMIT; threadIndex++) {
        threads[threadIndex] = 0;
    }

    if ((u8)mode == FIGHT_FLOOR_TRAINER_VISIT_THREADED) {
        u16 threadCount = 0;

        for (sideIndex = 0; sideIndex < FIGHT_FLOOR_SIDE_COUNT; sideIndex++) {
            side = fightFloorGetValidFightSidePtr(floor, sideIndex);

            if (side == 0) {
                continue;
            }
            for (trainerIndex = 0; trainerIndex < (u32)trainerNum; trainerIndex++) {
                FIGHT_TRAINER *trainer = fightSideGetValidFightTrainerPtr(side, trainerIndex);
                u16 aiDataId;

                if (trainer == 0) {
                    continue;
                }
                aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));
                fightTrainer_GetControllerId(trainer);
                if (aiDataId != 0) {
                    continue;
                }
                if (threadCount >= FIGHT_INPUT_THREAD_LIMIT) {
                    continue;
                }
                threads[threadCount] = GSthreadCreate(FIGHT_INPUT_THREAD_PRIORITY, GSfloorGetCurrentFloorGroupID(), FIGHT_INPUT_THREAD_STACK_SIZE, 1, 0,
                                                      (GSthreadEntry)callback);
                if (threads != 0) {
                    GSthreadSetArgs(threads[threadCount], 3, trainer, fightType, argument);
                    GSthreadSetName(threads[threadCount], "fightInput");
                    threadCount++;
                }
            }
        }

        u16 threadSlot;
        do {
            GSthreadSwitch();
            if (fightGetFightResultId() == kFightResultLoseWin || fightGetFightResultId() == kFightResultWinLose) {
                return;
            }
            for (threadSlot = 0; threadSlot < FIGHT_INPUT_THREAD_LIMIT; threadSlot++) {
                GSthread *thread = threads[threadSlot];
                if (thread != 0 && GSthreadIsRunning(thread) == 1) {
                    break;
                }
            }
        } while (threadSlot < FIGHT_INPUT_THREAD_LIMIT);

        for (threadIndex = 0; threadIndex < FIGHT_INPUT_THREAD_LIMIT; threadIndex++) {
            if (threads[threadIndex] != 0) {
                GSthreadClose(threads[threadIndex]);
                threads[threadIndex] = 0;
            }
        }
    } else {
        for (sideIndex = 0; sideIndex < FIGHT_FLOOR_SIDE_COUNT; sideIndex++) {
            side = fightFloorGetValidFightSidePtr(floor, sideIndex);

            if (side == 0) {
                continue;
            }
            for (trainerIndex = 0; trainerIndex < (u32)trainerNum; trainerIndex++) {
                FIGHT_TRAINER *trainer = fightSideGetValidFightTrainerPtr(side, trainerIndex);
                u16 aiDataId;

                if (trainer == 0) {
                    continue;
                }
                aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));
                fightTrainer_GetControllerId(trainer);
                if (aiDataId != 0) {
                    continue;
                }
                callback(trainer, fightType, argument);
            }
        }
    }

    for (sideIndex = 0; sideIndex < FIGHT_FLOOR_SIDE_COUNT; sideIndex++) {
        side = fightFloorGetValidFightSidePtr(floor, sideIndex);

        if (side == 0) {
            continue;
        }
        for (trainerIndex = 0; trainerIndex < (u32)trainerNum; trainerIndex++) {
            FIGHT_TRAINER *trainer = fightSideGetValidFightTrainerPtr(side, trainerIndex);
            u16 aiDataId;

            if (trainer == 0) {
                continue;
            }
            aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));
            fightTrainer_GetControllerId(trainer);
            if (aiDataId == 0) {
                continue;
            }
            callback(trainer, fightType, argument);
        }
    }
}

void fightFloorCreateFightPokemonEnemyAryEnemySideAll(FIGHT_FLOOR *floor)
{
    FIGHT_SIDE *side = 0;
    u16 trainerIndex = 0;
    u16 pokemonIndex = 0;
    u16 sideIndex = 0;
    u16 fightType;
    u16 trainerNum;
    u16 pokemonNum;

    fightType = fightFloor_GetFightType(floor);
    trainerNum = fightFloor_GetFightTypeTrainerNum(floor);
    pokemonNum = fightFloor_GetFightTypeFightoutPokemonNum(floor);
    for (sideIndex = 0; sideIndex < FIGHT_FLOOR_SIDE_COUNT; sideIndex++) {
        side = fightFloorGetValidFightSidePtr(floor, sideIndex);

        if (side == 0) {
            continue;
        }
        for (trainerIndex = 0; trainerIndex < trainerNum; trainerIndex++) {
            FIGHT_TRAINER *trainer = fightSideGetValidFightTrainerPtr(side, trainerIndex);

            if (trainer == 0) {
                continue;
            }
            for (pokemonIndex = 0; pokemonIndex < pokemonNum; pokemonIndex++) {
                FightOutPokemon *pokemon = fightTrainerGetValidFightOutPokemonPtr(trainer, pokemonIndex);
                FIGHT_SIDE *enemySide;

                if (pokemon == 0) {
                    continue;
                }
                if (fightOutPokemonCheckFightOut(pokemon) == 0) {
                    continue;
                }
                enemySide = (FIGHT_SIDE *)fightTargetGetPtr(FIGHT_TARGET_ID_OPPOSING_SIDE, pokemon, fightType);
                fightOutPokemonCreateFightPokemonEnemyAryEnemySideAll(pokemon, enemySide);
            }
        }
    }
}

void fightFloorRegistFightTrainerEnemyPokemonFightSideAll(FIGHT_FLOOR *floor)
{
    FIGHT_SIDE *side = 0;
    u16 trainerIndex = 0;
    u16 sideIndex = 0;
    u16 fightType;
    u16 trainerNum;
    u16 pokemonNum;

    fightType = fightFloor_GetFightType(floor);
    trainerNum = fightFloor_GetFightTypeTrainerNum(floor);
    pokemonNum = fightFloor_GetFightTypeFightoutPokemonNum(floor);
    for (sideIndex = 0; sideIndex < FIGHT_FLOOR_SIDE_COUNT; sideIndex++) {
        side = fightFloorGetValidFightSidePtr(floor, sideIndex);

        if (side == 0) {
            continue;
        }
        for (trainerIndex = 0; trainerIndex < trainerNum; trainerIndex++) {
            FIGHT_TRAINER *trainer = fightSideGetValidFightTrainerPtr(side, trainerIndex);
            FIGHT_SIDE *enemySide;

            if (trainer == 0) {
                continue;
            }
            enemySide = (FIGHT_SIDE *)fightTargetGetPtr(FIGHT_TARGET_ID_OPPOSING_SIDE, trainer, fightType);
            fightSideRegistFightSideEnemyPokemonFightAll(enemySide, trainer, fightType, trainerNum, pokemonNum);
        }
    }
}

void fightFloorSetMeetEnemyFightPokemonEnemySideAll(FIGHT_FLOOR *floor)
{
    FIGHT_SIDE *side = 0;
    u16 trainerIndex = 0;
    u16 pokemonIndex = 0;
    u16 sideIndex = 0;
    u16 fightType;
    u16 trainerNum;
    u16 pokemonNum;

    fightType = fightFloor_GetFightType(floor);
    trainerNum = fightFloor_GetFightTypeTrainerNum(floor);
    pokemonNum = fightFloor_GetFightTypeFightoutPokemonNum(floor);
    for (sideIndex = 0; sideIndex < FIGHT_FLOOR_SIDE_COUNT; sideIndex++) {
        side = fightFloorGetValidFightSidePtr(floor, sideIndex);

        if (side == 0) {
            continue;
        }
        for (trainerIndex = 0; trainerIndex < trainerNum; trainerIndex++) {
            FIGHT_TRAINER *trainer = fightSideGetValidFightTrainerPtr(side, trainerIndex);

            if (trainer == 0) {
                continue;
            }
            for (pokemonIndex = 0; pokemonIndex < pokemonNum; pokemonIndex++) {
                FightOutPokemon *pokemon = fightTrainerGetValidFightOutPokemonPtr(trainer, pokemonIndex);
                FIGHT_SIDE *enemySide;

                if (pokemon == 0) {
                    continue;
                }
                if (fightOutPokemonCheckFightOut(pokemon) == 0) {
                    continue;
                }
                enemySide = (FIGHT_SIDE *)fightTargetGetPtr(FIGHT_TARGET_ID_OPPOSING_SIDE, pokemon, fightType);
                fightOutPokemonSetMeetEnemyFightPokemonEnemySideAll(pokemon, enemySide);
            }
        }
    }
}

struct FightFloorJoutaiCheckWork {
    u32 mJoutaiDataId;
    u32 mCount;
};

struct FightFloorTokuseiFirstWork {
    u32 mTokuseiDataId;
    FightOutPokemon *mFoundPokemon;
    FightFloorPokemonRelation mRelation;
    FightOutPokemon *mReferencePokemon;
};

struct FightFloorTokuseiCheckWork {
    u32 mTokuseiDataId;
    u32 mCount;
    FightFloorPokemonRelation mRelation;
    FightOutPokemon *mReferencePokemon;
};

u8 _fightFloorIsIrekaeFightOutPokemonSub(void *target, u16, void *argument);
u8 _fightFloorCheckFightOutPokemonPtrAryJoutaiDataIdSub(void *target, u16, void *argument);
u8 _fightFloorGetFightOutPokemonPtrAryPokemonTokuseiDataIdFirstSub(void *target, u16, void *argument);
u8 _fightFloorCheckFightOutPokemonPtrAryPokemonTokuseiDataIdSub(void *target, u16, void *argument);

FightFloorIrekaeFightOutPokemonResult fightFloorIsIrekaeFightOutPokemon(FIGHT_FLOOR *floor)
{
    u8 result = FIGHT_FLOOR_IREKAE_RESULT_NONE;

    fightFloorLoopValidFightTrainer(floor, _fightFloorIsIrekaeFightOutPokemonSub, &result, FIGHT_FLOOR_TRAINER_VISIT_SYNCHRONOUS);
    return (FightFloorIrekaeFightOutPokemonResult)result;
}

u8 _fightFloorIsIrekaeFightOutPokemonSub(void *target, u16, void *argument)
{
    FIGHT_TRAINER *trainer = (FIGHT_TRAINER *)target;
    u16 index = 0;
    u16 candidateIndex;
    u16 pokemonNum;
    u8 *result;
    if (fightTrainerCheckValid(trainer) == 0) {
        return 1;
    }
    candidateIndex = 0;
    if (fightTrainerSearchIrekaeFightPokemon(trainer, &candidateIndex) == 0) {
        return 1;
    }
    pokemonNum = fightFloor_GetFightTypeFightoutPokemonNum(0);
    result = (u8 *)argument;
    for (index = 0; index < pokemonNum; index++) {
        FightOutPokemon *pokemon = fightTrainer_GetFightoutPokemonPtr(trainer, index);

        if (pokemon == 0) {
            continue;
        }
        if (fightOutPokemonCheckFightOut(pokemon) != 0) {
            continue;
        }
        if (result == 0) {
            continue;
        }
        if (*result == FIGHT_FLOOR_IREKAE_RESULT_GC_HERO_TRAINER) {
            continue;
        }
        if (fightTrainerIsGcHero(trainer) == 1) {
            *result = FIGHT_FLOOR_IREKAE_RESULT_GC_HERO_TRAINER;
        } else {
            *result = FIGHT_FLOOR_IREKAE_RESULT_NORMAL_TRAINER;
        }
    }
    return 1;
}

u16 fightFloorCheckFightOutPokemonPtrAryJoutaiDataId(FIGHT_FLOOR *floor, u16 joutaiDataId)
{
    FightFloorJoutaiCheckWork work;

    work.mJoutaiDataId = joutaiDataId;
    work.mCount = 0;
    fightFloorLoopValidFightOutPokemon(floor, _fightFloorCheckFightOutPokemonPtrAryJoutaiDataIdSub, &work, FIGHT_FLOOR_COMBATANT_VISIT_TRAINER_ORDER);
    return (u16)work.mCount;
}

u8 _fightFloorCheckFightOutPokemonPtrAryJoutaiDataIdSub(void *target, u16, void *argument)
{
    FightOutPokemon *pokemon = (FightOutPokemon *)target;
    FightFloorJoutaiCheckWork *work = (FightFloorJoutaiCheckWork *)argument;

    if (fightOutPokemonCheckFightOut(pokemon) == 0) {
        return 1;
    }
    if (fightOutPokemonIsJoutaiDataId(pokemon, (u16)work->mJoutaiDataId) == 1) {
        work->mCount++;
    }
    return 1;
}

FightOutPokemon *fightFloorGetFightOutPokemonPtrAryPokemonTokuseiDataIdFirst(FIGHT_FLOOR *floor, u32 ability, u32 iterationMode, u32 relationship, FightOutPokemon *referencePokemon)
{
    FightFloorTokuseiFirstWork work;

    work.mTokuseiDataId = (u16)ability;
    work.mFoundPokemon = 0;
    work.mRelation = (FightFloorPokemonRelation)(u8)relationship;
    work.mReferencePokemon = referencePokemon;
    fightFloorLoopValidFightOutPokemon(floor, _fightFloorGetFightOutPokemonPtrAryPokemonTokuseiDataIdFirstSub, &work, iterationMode);
    return work.mFoundPokemon;
}

u8 _fightFloorGetFightOutPokemonPtrAryPokemonTokuseiDataIdFirstSub(void *target, u16, void *argument)
{
    FightOutPokemon *pokemon = (FightOutPokemon *)target;
    FightFloorTokuseiFirstWork *work = (FightFloorTokuseiFirstWork *)argument;
    FightOutPokemon *referencePokemon = work->mReferencePokemon;
    FIGHT_SIDE *referenceSide;
    FIGHT_SIDE *pokemonSide;

    if (fightOutPokemonCheckFightOut(pokemon) == 0) {
        return 1;
    }
    if (referencePokemon == 0) {
        referenceSide = 0;
    } else if (work->mRelation == FIGHT_FLOOR_RELATION_REFERENCE_OWN_SIDE) {
        referenceSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, referencePokemon);
    } else if (work->mRelation == FIGHT_FLOOR_RELATION_REFERENCE_OPPOSING_SIDE) {
        referenceSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OPPOSING_SIDE, referencePokemon);
    } else {
        referenceSide = 0;
    }
    pokemonSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, pokemon);
    if (work->mRelation == FIGHT_FLOOR_RELATION_REFERENCE_OWN_SIDE ||
        work->mRelation == FIGHT_FLOOR_RELATION_REFERENCE_OPPOSING_SIDE) {
        if (referenceSide == 0) {
            return 1;
        }
    }
    if (work->mRelation == FIGHT_FLOOR_RELATION_ANY_EXCEPT_REFERENCE) {
        if (referencePokemon != 0 && referencePokemon == pokemon) {
            return 1;
        }
    } else if (work->mRelation == FIGHT_FLOOR_RELATION_REFERENCE_OWN_SIDE ||
               work->mRelation == FIGHT_FLOOR_RELATION_REFERENCE_OPPOSING_SIDE) {
        if (referenceSide != pokemonSide) {
            return 1;
        }
    } else {
        return 1;
    }
    if ((u16)work->mTokuseiDataId == fightOutPokemonGetTokuseiDataId(pokemon)) {
        work->mFoundPokemon = pokemon;
        return 0;
    }
    return 1;
}

u16 fightFloorCheckFightOutPokemonPtrAryPokemonTokuseiDataId(FIGHT_FLOOR *floor, u16 tokuseiDataId, u8 relation, FightOutPokemon *referencePokemon)
{
    FightFloorTokuseiCheckWork work;

    work.mTokuseiDataId = tokuseiDataId;
    work.mCount = 0;
    work.mRelation = (FightFloorPokemonRelation)relation;
    work.mReferencePokemon = referencePokemon;
    fightFloorLoopValidFightOutPokemon(floor, _fightFloorCheckFightOutPokemonPtrAryPokemonTokuseiDataIdSub, &work, FIGHT_FLOOR_COMBATANT_VISIT_TRAINER_ORDER);
    return (u16)work.mCount;
}

u8 _fightFloorCheckFightOutPokemonPtrAryPokemonTokuseiDataIdSub(void *target, u16, void *argument)
{
    FightOutPokemon *pokemon = (FightOutPokemon *)target;
    FightFloorTokuseiCheckWork *work = (FightFloorTokuseiCheckWork *)argument;
    FightOutPokemon *referencePokemon = work->mReferencePokemon;
    FIGHT_SIDE *referenceSide;
    FIGHT_SIDE *pokemonSide;

    if (fightOutPokemonCheckFightOut(pokemon) == 0) {
        return 1;
    }
    if (referencePokemon == 0) {
        referenceSide = 0;
    } else if (work->mRelation == FIGHT_FLOOR_RELATION_REFERENCE_OWN_SIDE) {
        referenceSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, referencePokemon);
    } else if (work->mRelation == FIGHT_FLOOR_RELATION_REFERENCE_OPPOSING_SIDE) {
        referenceSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OPPOSING_SIDE, referencePokemon);
    } else {
        referenceSide = 0;
    }
    pokemonSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, pokemon);
    if (work->mRelation == FIGHT_FLOOR_RELATION_REFERENCE_OWN_SIDE ||
        work->mRelation == FIGHT_FLOOR_RELATION_REFERENCE_OPPOSING_SIDE) {
        if (referenceSide == 0) {
            return 1;
        }
    }
    if (work->mRelation == FIGHT_FLOOR_RELATION_ANY_EXCEPT_REFERENCE) {
        if (referencePokemon != 0 && referencePokemon == pokemon) {
            return 1;
        }
    } else if (work->mRelation == FIGHT_FLOOR_RELATION_REFERENCE_OWN_SIDE ||
               work->mRelation == FIGHT_FLOOR_RELATION_REFERENCE_OPPOSING_SIDE) {
        if (referenceSide != pokemonSide) {
            return 1;
        }
    } else {
        return 1;
    }
    if ((u16)work->mTokuseiDataId == fightOutPokemonGetTokuseiDataId(pokemon)) {
        work->mCount++;
    }
    return 1;
}

u8 fightFloorLoopValidFightOutPokemon(FIGHT_FLOOR *floor, u8 (*callback)(void *, u16, void *), void *argument, u32 mode)
{
    u16 trainerIndex;
    u16 pokemonIndex;
    u16 sideIndex;
    u16 fightType;
    u32 trainerNum;
    u32 pokemonNum;
    u16 fightOutIndex;
    u8 completed = 1;

    fightType = fightFloor_GetFightType(floor);
    trainerNum = fightFloor_GetFightTypeTrainerNum(floor);
    pokemonNum = fightFloor_GetFightTypeFightoutPokemonNum(floor);

    if ((u8)mode == FIGHT_FLOOR_COMBATANT_VISIT_DEPLOYED_ARRAY) {
        for (fightOutIndex = 0; fightOutIndex < FIGHT_OUT_POKEMON_COUNT; fightOutIndex++) {
            FightOutPokemon *pokemon = fightFloor_GetFightOutPokemonPtrAry(floor, fightOutIndex);

            if (pokemon == 0 || fightOutPokemonCheckValid(pokemon) == 0) {
                continue;
            }
            if (callback(pokemon, fightType, argument) == 0) {
                completed = 0;
                break;
            }
        }
    } else {
        for (pokemonIndex = 0; pokemonIndex < pokemonNum; pokemonIndex++) {
            for (trainerIndex = 0; trainerIndex < trainerNum; trainerIndex++) {
                for (sideIndex = 0; sideIndex < FIGHT_FLOOR_SIDE_COUNT; sideIndex++) {
                    FightOutPokemon *pokemon = _fightFloorLoopValidFightOutPokemonSub(floor, sideIndex, trainerIndex, pokemonIndex);

                    if (pokemon != 0 && callback(pokemon, fightType, argument) == 0) {
                        completed = 0;
                        goto done;
                    }
                }
            }
        }
    }
done:
    return completed;
}

FightOutPokemon *_fightFloorLoopValidFightOutPokemonSub(FIGHT_FLOOR *floor, u16 sideIndex, u16 trainerIndex, u16 pokemonIndex)
{
    FIGHT_SIDE *side = fightFloorGetValidFightSidePtr(floor, sideIndex);
    FIGHT_TRAINER *trainer;
    FightOutPokemon *pokemon;

    if (side == 0) {
        return 0;
    }
    trainer = fightSideGetValidFightTrainerPtr(side, trainerIndex);
    if (trainer == 0) {
        return 0;
    }
    pokemon = fightTrainerGetValidFightOutPokemonPtr(trainer, pokemonIndex);
    if (pokemon == 0) {
        return 0;
    }
    return pokemon;
}

u8 fightFloorSetFightResultId(FIGHT_FLOOR *floor, u16 resultId)
{
    u16 currentResultId = fightGetFightResultId();
    u8 drawFlag = fightFloor_GetFightKindDrawFlag(floor);

    if (currentResultId == resultId) {
        return 0;
    }
    if (currentResultId == kFightResultCommunicationError) {
        return 1;
    }
    if (resultId == 0 || resultId == kFightResultCommunicationError) {
        fightSetFightResultId(resultId);
        return 1;
    }
    if (drawFlag == 0) {
        if (currentResultId == kFightResultOtherSideVictory || currentResultId == kFightResultWinLose) {
            return 0;
        }
        if (resultId == kFightResultOtherDraw) {
            fightSetFightResultId(kFightResultOtherSideVictory);
            return 1;
        }
        if (resultId == kFightResultDraw) {
            fightSetFightResultId(kFightResultWinLose);
            return 1;
        }
    } else {
        if (currentResultId == kFightResultOtherDraw || currentResultId == kFightResultDraw) {
            return 0;
        }
        if (currentResultId == kFightResultOtherSideVictory && resultId == kFightResultHostVictory) {
            fightSetFightResultId(kFightResultOtherDraw);
            return 1;
        }
        if (currentResultId == kFightResultHostVictory && resultId == kFightResultOtherSideVictory) {
            fightSetFightResultId(kFightResultOtherDraw);
            return 1;
        }
        if (currentResultId == kFightResultLoseWin && resultId == kFightResultWinLose) {
            fightSetFightResultId(kFightResultDraw);
            return 1;
        }
        if (currentResultId == kFightResultWinLose && resultId == kFightResultLoseWin) {
            fightSetFightResultId(kFightResultDraw);
            return 1;
        }
    }
    fightSetFightResultId(resultId);
    return 1;
}

FightOutPokemon *fightFloor_GetFightOutPokemonFromDefaultSortData(u8 index)
{
    FightOutPokemon *pokemonAry[FIGHT_OUT_POKEMON_COUNT];
    FightOutPokemon *tmpPokemon;
    u16 i;
    u16 j;

    fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_HOST_TRAINER_1, 0);
    for (i = 0; (s32)i < FIGHT_OUT_POKEMON_COUNT; i++) {
        pokemonAry[i] = fightFloor_GetFightOutPokemonPtrAry(0, i);
    }
    for (i = 0; (s32)i < FIGHT_OUT_POKEMON_COUNT - 1; i++) {
        for (j = i + 1; (s32)j < FIGHT_OUT_POKEMON_COUNT; j++) {
            if (pokemonAry[i] == 0 && pokemonAry[j] == 0) {
                continue;
            }
            if (pokemonAry[i] == 0) {
                tmpPokemon = pokemonAry[i];
                pokemonAry[i] = pokemonAry[j];
                pokemonAry[j] = tmpPokemon;
            } else if (pokemonAry[j] != 0) {
                if (fightFloorSortFightOutPokemonDefault(pokemonAry[i], pokemonAry[j]) != 0) {
                    tmpPokemon = pokemonAry[i];
                    pokemonAry[i] = pokemonAry[j];
                    pokemonAry[j] = tmpPokemon;
                }
            }
        }
    }
    return pokemonAry[(u8)index];
}

u8 fightFloorSortFightOutPokemonDefault(FightOutPokemon *pokemonA, FightOutPokemon *pokemonB)
{
    const u8 defaultSortKinds[] = {
        FIGHT_TARGET_ID_OWN_SIDE_FIRST_POKEMON,
        FIGHT_TARGET_ID_OPPOSING_SIDE_FIRST_POKEMON,
        FIGHT_TARGET_ID_OWN_SIDE_SECOND_POKEMON,
        FIGHT_TARGET_ID_OPPOSING_SIDE_SECOND_POKEMON
    };
    void *hostTrainer;
    u8 i = 0;
    u8 pokemonAIndex;
    u8 pokemonBIndex;

    hostTrainer = fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_HOST_TRAINER_1, 0);
    for (i = 0; i < sizeof(defaultSortKinds) / sizeof(defaultSortKinds[0]); i++) {
        if (pokemonA == fightTargetGetPtrAsNowFightType(defaultSortKinds[i], hostTrainer)) {
            pokemonAIndex = i;
        }
        if (pokemonB == fightTargetGetPtrAsNowFightType(defaultSortKinds[i], hostTrainer)) {
            pokemonBIndex = i;
        }
    }
    return pokemonAIndex > pokemonBIndex;
}

void fightFloorSortFightOutPokemonPtrAry(FIGHT_FLOOR *floor, u8 checkJoutai)
{
    FightOutPokemon *pokemonAry[FIGHT_OUT_POKEMON_COUNT];
    u16 i;

    for (i = 0; i < FIGHT_OUT_POKEMON_COUNT; i++) {
        pokemonAry[i] = fightFloor_GetFightOutPokemonPtrAry(floor, i);
    }
    fightFloorSortFightOutPokemonPtrArySub(floor, pokemonAry, FIGHT_OUT_POKEMON_COUNT, checkJoutai);
    fightFloor_SetfightoutPokemonPtrAryPtr(floor, pokemonAry);
}

void fightFloorSortFightOutPokemonPtrArySub(FIGHT_FLOOR *floor, FightOutPokemon **pokemonAry, u16 count, u8 checkJoutai)
{
    FightOutPokemon *tmpPokemon;
    s8 pokemonAPri;
    s8 pokemonBPri;
    u16 i;
    u16 j;

    for (i = 0; i < count - 1; i++) {
        for (j = i + 1; j < count; j++) {
            if (pokemonAry[i] == 0 && pokemonAry[j] == 0) {
                continue;
            }
            if (pokemonAry[i] == 0) {
                tmpPokemon = pokemonAry[i];
                pokemonAry[i] = pokemonAry[j];
                pokemonAry[j] = tmpPokemon;
                continue;
            }
            if (pokemonAry[j] == 0) {
                continue;
            }
            if (checkJoutai == 0) {
                pokemonAPri = 0;
                pokemonBPri = 0;
            } else {
                pokemonAPri = fightOutPokemonGetFightActionPri(pokemonAry[i]);
                pokemonBPri = fightOutPokemonGetFightActionPri(pokemonAry[j]);
            }
            if (pokemonAPri < pokemonBPri) {
                continue;
            }
            if (pokemonAPri > pokemonBPri) {
                tmpPokemon = pokemonAry[i];
                pokemonAry[i] = pokemonAry[j];
                pokemonAry[j] = tmpPokemon;
                continue;
            }
            if ((pokemonAPri == FIGHT_ACTION_PRI_TRAINER_CALL && pokemonBPri == FIGHT_ACTION_PRI_TRAINER_CALL) ||
                (pokemonAPri == FIGHT_ACTION_PRI_IREKAE && pokemonBPri == FIGHT_ACTION_PRI_IREKAE)) {
                if (fightFloorSortFightOutPokemonDefault(pokemonAry[i], pokemonAry[j]) != 0) {
                    tmpPokemon = pokemonAry[i];
                    pokemonAry[i] = pokemonAry[j];
                    pokemonAry[j] = tmpPokemon;
                }
            } else if (fightFloorCmpfightOutPokemonNimbleness(floor, pokemonAry[i], pokemonAry[j], checkJoutai) == 0) {
                tmpPokemon = pokemonAry[i];
                pokemonAry[i] = pokemonAry[j];
                pokemonAry[j] = tmpPokemon;
            }
        }
    }
}

u8 fightFloorCmpfightOutPokemonNimbleness(FIGHT_FLOOR *floor, FightOutPokemon *pokemonA, FightOutPokemon *pokemonB, u8 checkJoutai)
{
    u8 tenkouDataId;
    u8 doBadgeCheckFlag;
    u16 firstAttackRnd;
    u32 pokemonANimbleness;
    u32 pokemonBNimbleness;
    u16 pokemonAWazaDataId;
    u16 pokemonBWazaDataId;
    s32 pokemonAPri;
    s32 pokemonBPri;
    u8 result;

    if (pokemonA == 0 || pokemonB == 0) {
        return 1;
    }
    tenkouDataId = fightFloorGetNowTenkouDataId(floor, 1);
    doBadgeCheckFlag = fightFloor_GetFightKindDoBadgeCheckFlag(floor);
    firstAttackRnd = fightFloor_GetFirstAttackRnd(floor);
    Hero *hero = fightFloorGetFightOutPokemonPtrToHeroPtr(floor, pokemonA);

    pokemonANimbleness = fightOutPokemonGetNowNimbleness(pokemonA, doBadgeCheckFlag, tenkouDataId, firstAttackRnd, hero);
    pokemonBNimbleness = fightOutPokemonGetNowNimbleness(pokemonB, doBadgeCheckFlag, tenkouDataId, firstAttackRnd,
                                                          fightFloorGetFightOutPokemonPtrToHeroPtr(floor, pokemonB));
    if (checkJoutai == 0) {
        pokemonAWazaDataId = 0;
        pokemonBWazaDataId = 0;
    } else {
        pokemonAWazaDataId = fightOutPokemonGetCmpNimblenessWazaDataId(pokemonA);
        pokemonBWazaDataId = fightOutPokemonGetCmpNimblenessWazaDataId(pokemonB);
    }
    pokemonAPri = wazaDB_GetPri(pokemonAWazaDataId);
    pokemonBPri = wazaDB_GetPri(pokemonBWazaDataId);
    if ((s8)pokemonAPri != 0 || (s8)pokemonBPri != 0) {
        if ((s8)pokemonAPri > (s8)pokemonBPri) {
            return 1;
        }
        if ((s8)pokemonAPri < (s8)pokemonBPri) {
            return 0;
        }
    }
    if (pokemonANimbleness > pokemonBNimbleness) {
        result = 1;
    } else if (pokemonANimbleness < pokemonBNimbleness) {
        result = 0;
    } else if ((HSD_Rand() & 1) != 0) {
        result = 1;
    } else {
        result = 0;
    }
    return result;
}

Hero *fightFloorGetFightOutPokemonPtrToHeroPtr(FIGHT_FLOOR *floor, FightOutPokemon *pokemon)
{
    FIGHT_TRAINER *fightTrainer;
    Hero *hero;

    fightTrainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(floor, pokemon);
    if (fightTrainer == 0) {
        return 0;
    }
    hero = fightTrainer_GetHeroPtr(fightTrainer);
    if (hero == 0) {
        return 0;
    }
    return hero;
}

FIGHT_TRAINER *fightFloorGetFightOutPokemonPtrToFightTrainerPtr(FIGHT_FLOOR *floor, FightOutPokemon *pokemon)
{
    FightPokemon *fightPokemon;
    FIGHT_TRAINER *fightTrainer;

    fightPokemon = fightOutPokemon_GetMotoFightPokemonPtr(pokemon);
    if (fightPokemon == 0) {
        return 0;
    }
    fightTrainer = fightFloorGetFightPokemonPtrToFightTrainerPtr(floor, fightPokemon);
    if (fightTrainer == 0) {
        return 0;
    }
    return fightTrainer;
}

FIGHT_TRAINER *fightFloorGetFightPokemonPtrToFightTrainerPtr(FIGHT_FLOOR *floor, FightPokemon *pokemon)
{
    FIGHT_SIDE *fightSide = 0;
    u16 trainer = 0;
    u16 pokemonIndex = 0;
    u16 side = 0;
    FIGHT_TRAINER *fightTrainer = 0;

    for (side = 0; side < FIGHT_FLOOR_SIDE_COUNT; side++) {
        fightSide = fightFloor_GetFightSidePtr(floor, side);
        if (fightSide == 0) {
            continue;
        }
        for (trainer = 0; trainer < FIGHT_SIDE_TRAINER_COUNT; trainer++) {
            fightTrainer = fightSide_GetFightTrainerPtr(fightSide, trainer);
            if (fightTrainer == 0) {
                continue;
            }
            for (pokemonIndex = 0; pokemonIndex < FIGHT_FLOOR_STOCK_POKEMON_COUNT; pokemonIndex++) {
                FightPokemon *fightPokemon = fightTrainer_GetFightPokemonPtr(fightTrainer, pokemonIndex);
                if (fightPokemon != 0 && pokemon == fightPokemon) {
                    return fightTrainer;
                }
            }
        }
    }
    return 0;
}

u8 fightFloorGetNowTenkouDataId(FIGHT_FLOOR *floor, u8 checkWeatherSuppressingAbilities)
{
    if (checkWeatherSuppressingAbilities == 1) {
        if (fightFloorCheckFightOutPokemonPtrAryPokemonTokuseiDataId(floor, TOKUSEI_DATA_ID_CLOUD_NINE, FIGHT_FLOOR_RELATION_ANY_EXCEPT_REFERENCE, 0) != 0) {
            return FIGHT_WEATHER_NONE;
        }
        if (fightFloorCheckFightOutPokemonPtrAryPokemonTokuseiDataId(floor, TOKUSEI_DATA_ID_AIR_LOCK, FIGHT_FLOOR_RELATION_ANY_EXCEPT_REFERENCE, 0) != 0) {
            return FIGHT_WEATHER_NONE;
        }
    }
    if (fightFloor_GetIsJoutaiDataId(floor, JOUTAI_DATA_ID_WEATHER_CLEAR) == 1) {
        return FIGHT_WEATHER_NONE;
    }
    if (fightFloor_GetIsJoutaiDataId(floor, JOUTAI_DATA_ID_WEATHER_SUNLIGHT) == 1) {
        return FIGHT_WEATHER_SUNLIGHT;
    }
    if (fightFloor_GetIsJoutaiDataId(floor, JOUTAI_DATA_ID_WEATHER_RAIN) == 1) {
        return FIGHT_WEATHER_RAIN;
    }
    if (fightFloor_GetIsJoutaiDataId(floor, JOUTAI_DATA_ID_WEATHER_SANDSTORM) == 1) {
        return FIGHT_WEATHER_SANDSTORM;
    }
    if (fightFloor_GetIsJoutaiDataId(floor, JOUTAI_DATA_ID_WEATHER_SHADOW_SKY) == 1) {
        return FIGHT_WEATHER_SHADOW_SKY;
    }
    if (fightFloor_GetIsJoutaiDataId(floor, JOUTAI_DATA_ID_WEATHER_HAIL) == 1) {
        return FIGHT_WEATHER_HAIL;
    }
    if (fightFloor_GetIsJoutaiDataId(floor, JOUTAI_WEATHER_CLEAR_SUNLIGHT) == 1) {
        return FIGHT_WEATHER_SUNLIGHT;
    }
    if (fightFloor_GetIsJoutaiDataId(floor, JOUTAI_WEATHER_CLEAR_RAIN) == 1) {
        return FIGHT_WEATHER_RAIN;
    }
    u8 result;

    if (fightFloor_GetIsJoutaiDataId(floor, JOUTAI_WEATHER_CLEAR_SANDSTORM) == 1) {
        result = FIGHT_WEATHER_SANDSTORM;
    } else {
        result = FIGHT_WEATHER_NONE;
    }
    return result;
}

s32 fightFloorCreateFightOutPokemonPtrAry(FIGHT_FLOOR *floor)
{
    FightOutPokemon **pokemonAry;

    fightFloorInitFightOutPokemonPtrAry(floor);
    pokemonAry = fightFloor_GetFightOutPokemonPtrAryPtr(floor);
    if (pokemonAry == 0) {
        return 0;
    }
    return _fightFloorCreateFightOutPokemonPtrAry(floor, pokemonAry, false, FIGHT_FLOOR_SIDE_FILTER_ALL, 0);
}

void fightFloorInitFightOutPokemonPtrAry(FIGHT_FLOOR *floor)
{
    FightOutPokemon **pokemonAry;

    pokemonAry = fightFloor_GetFightOutPokemonPtrAryPtr(floor);
    if (pokemonAry != 0) {
        _fightFloorInitFightOutPokemonPtrAry(pokemonAry);
    }
}

FIGHT_SIDE *fightFloorGetValidFightSidePtr(FIGHT_FLOOR *floor, u16 sideIndex)
{
    FIGHT_SIDE *fightSide;

    fightSide = fightFloor_GetFightSidePtr(floor, sideIndex);
    if (fightSideCheckValid(fightSide) == 0) {
        return 0;
    }
    return fightSide;
}

s16 fightFloorGetFightPokemonEntryCntInc(FIGHT_FLOOR *floor)
{
    s16 count;

    count = fightFloor_GetFightPokemonEntryCnt(floor);
    fightFloor_SetfightPokemonEntryCnt(floor, count + 1);
    return count;
}

void fightFloorCreate(FIGHT_FLOOR *floor, u16 encountDataId)
{
    if (floor != 0) {
        fightFloorInit(floor);
        fightFloor_SetEncountDataId(floor, encountDataId);
        fightFloor_SetTurnCount(floor, 1);
    }
}

void fightFloorInit(FIGHT_FLOOR *floor)
{
    u8 i;

    joutaiInitAry(fightFloor_GetJoutaiPtr(floor, 0), FIGHT_FLOOR_JOUTAI_COUNT);
    fightFloor_SetTurnCount(floor, 0);
    fightFloor_SetEncountDataId(floor, 0);
    fightSideInitAry(fightFloor_GetFightSidePtr(floor, 0), FIGHT_FLOOR_SIDE_COUNT);
    fightFloorInitFightTarget(floor);
    fightFloor_SetfightPokemonEntryCnt(floor, 0);
    fightFloorInitFightOutPokemonPtrAry(floor);
    fightFloor_SetFisstAttackRnd(floor, 0);
    fightFloor_SetStockPokemonNum(floor, 0);
    for (i = 0; i < FIGHT_FLOOR_STOCK_POKEMON_COUNT; i++) {
        fightFloor_SetStockPokemonPtr(floor, i, 0);
        fightFloor_SetStockPokemonBallID(floor, i, 0);
    }
    fightResultReadyFlag = 0;
}

void fightFloorInitFightTarget(FIGHT_FLOOR *floor)
{
    fightFloorResetTargetPtrs(floor);
    fightFloor_SetAppointMsgPtr(floor, 0);
    fightFloor_SetAttackMsgId(floor, 0);
    fightFloor_SetCriticakMsgId(floor, 0);
    fightFloor_SetWazakoukaMsgId(floor, 0);
    fightFloor_SetAppointPokemonDataId(floor, 0);
    fightFloor_SetAppointPokemonWazaDataId(floor, 0);
    fightFloor_SetAppointItemDataId(floor, 0);
    fightFloor_SetAppointTokuseiDataId(floor, 0);
}

u32 fightFloorSetStatus(FIGHT_FLOOR *floor, u16 floorDataId, u16 status, u16 index, u32 value)
{
    u8 result = 0;
    u16 fightType = fightFloor_GetFightType(floor);

    if (status == FIGHT_FLOOR_STATUS_FIGHT_FLOOR_PTR || status >= FIGHT_FLOOR_STATUS_SELECTOR_LIMIT) {
        return 0;
    }
    void *statusTarget = floor;
    if (status < FIGHT_FLOOR_STATUS_FIGHT_FLOOR_DATA_LIMIT) {
        statusTarget = fightFloorDataBiosGetPtr(floorDataId);
        if (statusTarget == 0) {
            return 0;
        }
    } else if (status < FIGHT_FLOOR_STATUS_RESERVED && statusTarget == 0) {
        statusTarget = fightFloorBiosGetFightFloorPtr();
        if (statusTarget == 0) {
            return 0;
        }
    }

    FIGHT_FLOOR_DATA *floorData = static_cast<FIGHT_FLOOR_DATA *>(statusTarget);
    floor = static_cast<FIGHT_FLOOR *>(statusTarget);
    switch (status) {
    case FIGHT_FLOOR_STATUS_NAME:
        fightFloorDataBiosSetName(floorData, value);
        break;
    case FIGHT_FLOOR_STATUS_FLOOR_DATA_ID:
        fightFloorDataBiosSetFloorDataId(floorData, value);
        break;
    case FIGHT_FLOOR_STATUS_FIGHT_SIDE_DATA_ID:
        fightFloorDataBiosSetFightSideDataId(floorData, index, value);
        break;
    case FIGHT_FLOOR_STATUS_TIKEI_DATA_ID:
        fightFloorDataBiosSetTikeiDataId(floorData, value);
        break;
    case FIGHT_FLOOR_STATUS_SYOUKAI_WZX_DATA_ID:
        fightFloorDataBiosSetSyoukaiWzxDataId(floorData, value);
        break;
    case FIGHT_FLOOR_STATUS_BGM_SND_ID:
        fightFloorDataBiosSetBgmSndId(floorData, value);
        break;
    case FIGHT_FLOOR_STATUS_ENV_SND_ID:
        fightFloorDataBiosSetEnvSndId(floorData, value);
        break;
    case FIGHT_FLOOR_STATUS_JOUTAI_DATA_ID:
        result = fightFloorCheckWriteJoutaiDataId(floor, value);
        if (result == JOUTAI_WRITE_ACCEPT) {
            fightFloorWriteJoutaiDataId(floor, value, index);
        }
        break;
    case FIGHT_FLOOR_STATUS_TURN_COUNT:
        fightFloorBiosSetTurnCount(floor, value);
        break;
    case FIGHT_FLOOR_STATUS_ENCOUNT_DATA_ID:
        fightFloorBiosSetEncountDataId(floor, value);
        break;
    case FIGHT_FLOOR_STATUS_ATTACK_POKEMON_PTR:
        if (value != 0) {
            if (fightOutPokemonCheckValid((FightOutPokemon *)value) == 1) {
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_ATTACK_POKEMON, value);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_ATTACK_ABILITY_NAME, (u32)GSmsgGetStringPtr(pokemonTokuseiDataBiosGetName(pokemonTokuseiDataBiosGetPtr(fightOutPokemonGetTokuseiDataId((FightOutPokemon *)value)))));
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_ATTACK_POKEMON_SECOND, value);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_ATTACK_POKEMON_FOURTH, value);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_ATTACK_POKEMON_THIRD, value);
            } else {
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_ATTACK_POKEMON, 0);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_ATTACK_ABILITY_NAME, 0);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_ATTACK_POKEMON_SECOND, 0);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_ATTACK_POKEMON_FOURTH, 0);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_ATTACK_POKEMON_THIRD, 0);
            }
        } else {
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_ATTACK_POKEMON, 0);
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_ATTACK_ABILITY_NAME, 0);
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_ATTACK_POKEMON_SECOND, 0);
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_ATTACK_POKEMON_FOURTH, 0);
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_ATTACK_POKEMON_THIRD, 0);
        }
        fightFloorBiosSetAttackPokemonPtr(floor, (FightOutPokemon *)value);
        break;
    case FIGHT_FLOOR_STATUS_USE_WAZA_DATA_ID:
        fightOutPokemon_SetUseWazaDataId(fightFloorBiosGetAttackPokemonPtr(floor), value);
        break;
    case FIGHT_FLOOR_STATUS_MOTO_WAZA_DATA_ID:
        fightOutPokemon_SetMotoWazaDataId(fightFloorBiosGetAttackPokemonPtr(floor), value);
        break;
    case FIGHT_FLOOR_STATUS_WAZA_DAMAGE_VALUE:
        fightOutPokemon_SetWazaDamageValue(fightFloorBiosGetAttackPokemonPtr(floor), value);
        break;
    case FIGHT_FLOOR_STATUS_WAZA_CRITICAL:
        fightOutPokemon_SetWazaCritical(fightFloorBiosGetAttackPokemonPtr(floor), (u8)value);
        break;
    case FIGHT_FLOOR_STATUS_WAZA_JOUTAI_DATA_ID:
        fightOutPokemon_SetWazaJoutaiDataId(fightFloorBiosGetAttackPokemonPtr(floor), value);
        break;
    case FIGHT_FLOOR_STATUS_WAZA_INIT_JOUTAI_DATA_ID:
        fightOutPokemon_SetWazaInitJoutaiDataId(fightFloorBiosGetAttackPokemonPtr(floor), (u8)value);
        break;
    case FIGHT_FLOOR_STATUS_IS_HIT:
        pokemonSetStatus(fightFloorBiosGetAttackPokemonPtr(floor), 0, POKEMON_STATUS_FIELD_IS_HIT, 0, value);
        break;
    case FIGHT_FLOOR_STATUS_WAZA_DAMAGE:
        fightOutPokemon_SetWazaDamage(fightFloorBiosGetAttackPokemonPtr(floor), value);
        break;
    case FIGHT_FLOOR_STATUS_WAZA_IRYOKU:
        fightOutPokemon_SetWazaIryoku(fightFloorBiosGetAttackPokemonPtr(floor), value);
        break;
    case FIGHT_FLOOR_STATUS_WAZA_TARGET_ID:
        fightOutPokemon_SetWazaTargetId(fightFloorBiosGetAttackPokemonPtr(floor), value);
        break;
    case FIGHT_FLOOR_STATUS_WAZA_HIT_DAMAGE:
        fightOutPokemon_SetWazaHitDamage(fightFloorBiosGetAttackPokemonPtr(floor), value);
        break;
    case FIGHT_FLOOR_STATUS_DEFENSE_POKEMON_PTR:
        if (value != 0) {
            if (fightOutPokemonCheckValid((FightOutPokemon *)value) == 1) {
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_DEFENSE_POKEMON, value);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_DEFENSE_ABILITY_NAME, (u32)GSmsgGetStringPtr(pokemonTokuseiDataBiosGetName(pokemonTokuseiDataBiosGetPtr(fightOutPokemonGetTokuseiDataId((FightOutPokemon *)value)))));
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_DEFENSE_POKEMON_SECOND, value);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_DEFENSE_POKEMON_FOURTH, value);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_DEFENSE_POKEMON_THIRD, value);
            } else {
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_DEFENSE_POKEMON, 0);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_DEFENSE_ABILITY_NAME, 0);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_DEFENSE_POKEMON_SECOND, 0);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_DEFENSE_POKEMON_FOURTH, 0);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_DEFENSE_POKEMON_THIRD, 0);
            }
        } else {
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_DEFENSE_POKEMON, 0);
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_DEFENSE_ABILITY_NAME, 0);
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_DEFENSE_POKEMON_SECOND, 0);
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_DEFENSE_POKEMON_FOURTH, 0);
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_DEFENSE_POKEMON_THIRD, 0);
        }
        fightFloorBiosSetDefensePokemonPtr(floor, (FightOutPokemon *)value);
        break;
    case FIGHT_FLOOR_STATUS_DEFENSE_POKEMON_PTR_AND_WAZA_TARGET:
        fightFloor_SetDefensePokemonPtr(floor, (FightOutPokemon *)value);
        fightFloor_SetAttackPokemonFightWazaTargetId(floor, fightTargetGetTragetPtrToRelativeHostSideFightTargetId((void *)value, fightType));
        break;
    case FIGHT_FLOOR_STATUS_ESCAPE_POKEMON_PTR:
        fightFloorBiosSetEscapePokemonPtr(floor, (FightOutPokemon *)value);
        break;
    case FIGHT_FLOOR_STATUS_IREKAE_POKEMON_PTR:
        fightFloorBiosSetIrekaePokemonPtr(floor, (FightOutPokemon *)value);
        break;
    case FIGHT_FLOOR_STATUS_KIZETU_POKEMON_PTR:
        fightFloorBiosSetKizetuPokemonPtr(floor, (FightOutPokemon *)value);
        break;
    case FIGHT_FLOOR_STATUS_TUIKAKOUKA_POKEMON_PTR:
        if (value != 0) {
            if (fightOutPokemonCheckValid((FightOutPokemon *)value) == 1) {
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_TUIKAKOUKA_POKEMON, value);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_TUIKAKOUKA_ABILITY_NAME, (u32)GSmsgGetStringPtr(pokemonTokuseiDataBiosGetName(pokemonTokuseiDataBiosGetPtr(fightOutPokemonGetTokuseiDataId((FightOutPokemon *)value)))));
            } else {
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_TUIKAKOUKA_POKEMON, 0);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_TUIKAKOUKA_ABILITY_NAME, 0);
            }
        } else {
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_TUIKAKOUKA_POKEMON, 0);
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_TUIKAKOUKA_ABILITY_NAME, 0);
        }
        fightFloorBiosSetTuikakoukaPokemonPtr(floor, (FightOutPokemon *)value);
        break;
    case FIGHT_FLOOR_STATUS_TOKUSEI_POKEMON_PTR:
        fightFloorBiosSetTokuseiPokemonPtr(floor, (FightOutPokemon *)value);
        break;
    case FIGHT_FLOOR_STATUS_ITEM_POKEMON_PTR:
        if (value != 0 && fightOutPokemonCheckValid((FightOutPokemon *)value) == 1) {
            fightFloor_SetAppointItemDataId(floor, fightOutPokemonGetSoubiItemDataId((FightOutPokemon *)value));
        }
        fightFloorBiosSetItemPokemonPtr(floor, (FightOutPokemon *)value);
        break;
    case FIGHT_FLOOR_STATUS_ENCOUNT_FLOOR_ID:
        fightFloorBiosSetEncountFloorId(value);
        break;
    case FIGHT_FLOOR_STATUS_APPOINT_POKEMON_PTR:
        if (value != 0) {
            if (fightOutPokemonCheckValid((FightOutPokemon *)value) == 1) {
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_BLOCKING_POKEMON, value);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_BLOCKING_ABILITY_NAME, (u32)GSmsgGetStringPtr(pokemonTokuseiDataBiosGetName(pokemonTokuseiDataBiosGetPtr(fightOutPokemonGetTokuseiDataId((FightOutPokemon *)value)))));
            } else {
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_BLOCKING_POKEMON, 0);
                fightMsgctrlSetValue(FIGHT_MSG_SLOT_BLOCKING_ABILITY_NAME, 0);
            }
        } else {
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_BLOCKING_POKEMON, 0);
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_BLOCKING_ABILITY_NAME, 0);
        }
        fightFloorBiosSetAppointPokemonPtr(floor, (FightOutPokemon *)value);
        break;
    case FIGHT_FLOOR_STATUS_APPOINT_TRAINER_PTR:
        fightFloorBiosSetAppointTrainerPtr(floor, (FIGHT_TRAINER *)value);
        break;
    case FIGHT_FLOOR_STATUS_APPOINT_WAZA_PTR:
        fightFloorBiosSetAppointWazaPtr(floor, (FIGHT_WAZA *)value);
        break;
    case FIGHT_FLOOR_STATUS_APPOINT_SIDE_PTR:
        fightFloorBiosSetAppointSidePtr(floor, (FIGHT_SIDE *)value);
        break;
    case FIGHT_FLOOR_STATUS_APPOINT_ITEM_PTR:
        fightFloorBiosSetAppointItemPtr(floor, (void *)value);
        break;
    case FIGHT_FLOOR_STATUS_APPOINT_MSG_ID:
        fightFloorBiosSetAppointMsgId(floor, value);
        break;
    case FIGHT_FLOOR_STATUS_ATTACK_MSG_ID:
        fightFloorBiosSetAttackMsgId(floor, value);
        break;
    case FIGHT_FLOOR_STATUS_CRITICAL_MSG_ID:
        fightFloorBiosSetCriticalMsgId(floor, value);
        break;
    case FIGHT_FLOOR_STATUS_WAZAKOUKA_MSG_ID:
        fightFloorBiosSetWazakoukaMsgId(floor, value);
        break;
    case FIGHT_FLOOR_STATUS_APPOINT_POKEMON_DATA_ID:
        fightFloorBiosSetAppointPokemonDataId(floor, value);
        break;
    case FIGHT_FLOOR_STATUS_APPOINT_WAZA_DATA_ID:
        fightFloorBiosSetAppointWazaDataId(floor, value);
        break;
    case FIGHT_FLOOR_STATUS_APPOINT_ITEM_DATA_ID:
        fightMsgctrlSetValue(FIGHT_MSG_SLOT_ITEM_NAME, (u32)GSmsgGetStringPtr(itemDB_GetName(value)));
        fightFloorBiosSetAppointItemDataId(floor, value);
        break;
    case FIGHT_FLOOR_STATUS_APPOINT_TOKUSEI_DATA_ID:
        fightMsgctrlSetValue(FIGHT_MSG_SLOT_BLOCKING_ABILITY_NAME, (u32)GSmsgGetStringPtr(pokemonTokuseiDataBiosGetName(pokemonTokuseiDataBiosGetPtr(value))));
        fightFloorBiosSetAppointTokuseiDataId(floor, value);
        break;
    case FIGHT_FLOOR_STATUS_FIGHT_POKEMON_ENTRY_CNT:
        fightFloorBiosSetFightPokemonEntryCnt(floor, value);
        break;
    case FIGHT_FLOOR_STATUS_FIGHT_OUT_POKEMON_PTR:
        fightFloorBiosSetFightOutPokemonPtrAry(floor, index, (FightOutPokemon *)value);
        break;
    case FIGHT_FLOOR_STATUS_FIGHT_OUT_POKEMON_PTR_ARY_PTR:
        fightFloorBiosSetFightOutPokemonPtrAryPtr(floor, (FightOutPokemon **)value);
        break;
    case FIGHT_FLOOR_STATUS_FIRST_ATTACK_RND:
        fightFloorBiosSetFirstAttackRnd(floor, value);
        break;
    case FIGHT_FLOOR_STATUS_FIGHT_RESULT_ID:
        fightFloorSetFightResultId(floor, value);
        break;
    case FIGHT_FLOOR_STATUS_ITEM_QUANTITY_MSG_VALUE:
        fightMsgctrlSetValue(MSGCTRL_VALUE_DIGIT, value);
        break;
    }
    return result;
}

u32 fightFloorGetStatus(FIGHT_FLOOR *floor, u16 dataId, u16 selector, u16 index)
{
    if (selector >= FIGHT_FLOOR_STATUS_SELECTOR_LIMIT) {
        return 0;
    }
    if (selector == FIGHT_FLOOR_STATUS_FIGHT_FLOOR_PTR) {
        return (u32)fightFloorBiosGetFightFloorPtr();
    }
    void *statusTarget = floor;
    if (selector < FIGHT_FLOOR_STATUS_FIGHT_FLOOR_DATA_LIMIT) {
        statusTarget = fightFloorDataBiosGetPtr(dataId);
        if (statusTarget == 0) {
            return 0;
        }
    } else if (selector < FIGHT_FLOOR_STATUS_RESERVED && statusTarget == 0) {
        statusTarget = fightFloorBiosGetFightFloorPtr();
        if (statusTarget == 0) {
            return 0;
        }
    }

    FIGHT_FLOOR_DATA *floorData = static_cast<FIGHT_FLOOR_DATA *>(statusTarget);
    floor = static_cast<FIGHT_FLOOR *>(statusTarget);
    switch (selector) {
    case FIGHT_FLOOR_STATUS_NAME:
        return fightFloorDataBiosGetName(floorData);
    case FIGHT_FLOOR_STATUS_FLOOR_DATA_ID:
        return fightFloorDataBiosGetFloorDataId(floorData);
    case FIGHT_FLOOR_STATUS_FIGHT_SIDE_DATA_ID:
        return fightFloorDataBiosGetFightSideDataId(floorData, index);
    case FIGHT_FLOOR_STATUS_TIKEI_DATA_ID:
        return fightFloorDataBiosGetTikeiDataId(floorData);
    case FIGHT_FLOOR_STATUS_SYOUKAI_WZX_DATA_ID:
        return fightFloorDataBiosGetSyoukaiWzxDataId(floorData);
    case FIGHT_FLOOR_STATUS_BGM_SND_ID:
        return fightFloorDataBiosGetBgmSndId(floorData);
    case FIGHT_FLOOR_STATUS_ENV_SND_ID:
        return fightFloorDataBiosGetEnvSndId(floorData);
    case FIGHT_FLOOR_STATUS_JOUTAI_PTR:
        return (u32)fightFloorBiosGetJoutaiPtr(floor, index);
    case FIGHT_FLOOR_STATUS_JOUTAI_DATA_ID:
        return fightFloorIsJoutaiDataId(floor, index);
    case FIGHT_FLOOR_STATUS_CHECK_WRITE_JOUTAI_DATA_ID:
        return fightFloorCheckWriteJoutaiDataId(floor, index);
    case FIGHT_FLOOR_STATUS_TURN_COUNT:
        return fightFloorBiosGetTurnCount(floor);
    case FIGHT_FLOOR_STATUS_ENCOUNT_DATA_ID:
        return fightFloorBiosGetEncountDataId(floor);
    case FIGHT_FLOOR_STATUS_ENCOUNT_FLOOR_DATA_ID:
        return fightEncountDataBiosGetFightFloorDataId(fightEncountDataBiosGetPtr(fightFloor_GetEncountDataId(floor)));
    case FIGHT_FLOOR_STATUS_NOW_TIKEI_DATA_ID:
        return fightFloorDB_GetTikeiDataId(fightFloor_GetFightFloorDataId(floor));
    case FIGHT_FLOOR_STATUS_NOW_SYOUKAI_WZX_DATA_ID:
        return fightFloorDB_GetSyoukaiWzxDataId(fightFloor_GetFightFloorDataId(floor));
    case FIGHT_FLOOR_STATUS_NOW_BGM_SND_DATA_ID:
        return fightFloorGetBgmSndDataId(floor);
    case FIGHT_FLOOR_STATUS_NOW_ENV_SND_DATA_ID:
        return fightEncountGetEnvSndDataId(fightFloor_GetEncountDataId(floor));
    case FIGHT_FLOOR_STATUS_NOW_TENKOU_DATA_ID:
        return fightFloorGetNowTenkouDataId(floor, index != 0);
    case FIGHT_FLOOR_STATUS_FIGHT_TYPE:
        return fightEncountDataBiosGetFightType(fightEncountDataBiosGetPtr(fightFloor_GetEncountDataId(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_TYPE_NAME:
        return fightTypeDataBiosGetName(fightTypeDataBiosGetPtr(fightFloor_GetFightType(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_TYPE_TRAINER_NUM:
        return fightTypeDataBiosGetTrainerNum(fightTypeDataBiosGetPtr(fightFloor_GetFightType(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_TYPE_ENTRY_POKEMON_NUM:
        return fightTypeDataBiosGetEntryPokemonNum(fightTypeDataBiosGetPtr(fightFloor_GetFightType(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_TYPE_FIGHTOUT_POKEMON_NUM:
        return fightTypeDataBiosGetFightoutPokemonNum(fightTypeDataBiosGetPtr(fightFloor_GetFightType(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_SIDE_FIGHTOUT_POKEMON_MAX:
        return fightTypeGetFightSideFightOutPokemonMax(fightFloor_GetFightType(floor));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND:
        return (u8)fightEncountDataBiosGetFightKind(fightEncountDataBiosGetPtr(fightFloor_GetEncountDataId(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_NAME:
        return fightKindDataBiosGetName(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_BACK_SAVE_DATA_FLAG:
        return fightKindDataBiosGetBackSaveDataFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_DO_BADGE_CHECK_FLAG:
        return fightKindDataBiosGetDoBadgeCheckFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_DO_ZUKAN_MITA_FLAG:
        return fightKindDataBiosGetDoZukanMitaFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_DO_ZUKAN_TUKAMAETA_FLAG:
        return fightKindDataBiosGetDoZukanTukamaetaFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_USE_ITEM_FLAG:
        return fightKindDataBiosGetUseItemFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_CALL_FLAG:
        return fightKindDataBiosGetCallFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_NIGERU_FLAG:
        return fightKindDataBiosGetNigeruFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_DRAW_FLAG:
        return fightKindDataBiosGetDrawFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_GET_EXP_FLAG:
        return fightKindDataBiosGetGetExpFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_OKANE_POOL_FLAG:
        return fightKindDataBiosGetOkanePoolFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_GET_OKANE_FLAG:
        return fightKindDataBiosGetGetOkaneFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_GET_FRIEND_FLAG:
        return fightKindDataBiosGetGetFriendFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_GET_INFECT_POKERUS_FLAG:
        return fightKindDataBiosGetGetInfectPokerusFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_DO_CRITICAL_ATTACK_FLAG:
        return fightKindDataBiosGetDoCriticalAttackFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_DO_HIZUKI_AI_FLAG:
        return fightKindDataBiosGetDoHizukiAiFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_DO_HIZUKI_MIYABURI_FLAG:
        return fightKindDataBiosGetDoHizukiMiyaburiFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_DO_ITEM_SOUBI_TOKUKOUTOKUBOUP_FLAG:
        return fightKindDataBiosGetDoItemSoubiTokukoutokubouupFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_KEIKENTIHUERU_FLAG:
        return fightKindDataBiosGetKeikentihueruFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_BOSS_FLAG:
        return fightKindDataBiosGetBossFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_DOROBOU_FLAG:
        return fightKindDataBiosGetDorobouFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_MONOHIROI_FLAG:
        return fightKindDataBiosGetMonohiroiFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_DARKPOKEMON_HYPERMODE_FLAG:
        return fightKindDataBiosGetDarkpokemonHypermodeFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_POKEMON_STATUS_MENU_SUBBAR_FLAG:
        return fightKindDataBiosGetPokemonStatusMenuSubbarFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_HOST_ENEMY_MSG_FLAG:
        return fightKindDataBiosGetHostEnemyMsgFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_KIND_REGULATION_FLAG:
        return fightKindDataBiosGetRegulationFlag(fightKindDataBiosGetPtr((u8)fightFloor_GetFightKind(floor)));
    case FIGHT_FLOOR_STATUS_FIGHT_SIDE_PTR:
        return (u32)fightFloorBiosGetFightSidePtr(floor, index);
    case FIGHT_FLOOR_STATUS_ATTACK_POKEMON_PTR:
        return (u32)fightFloorBiosGetAttackPokemonPtr(floor);
    case FIGHT_FLOOR_STATUS_USE_WAZA_DATA_ID:
        return fightOutPokemonGetUseWazaDataId(fightFloorBiosGetAttackPokemonPtr(floor));
    case FIGHT_FLOOR_STATUS_MOTO_WAZA_DATA_ID:
        return fightOutPokemonGetMotoWazaDataId(fightFloorBiosGetAttackPokemonPtr(floor));
    case FIGHT_FLOOR_STATUS_WAZA_DAMAGE_VALUE:
        return fightOutPokemon_GetDamageValue(fightFloorBiosGetAttackPokemonPtr(floor));
    case FIGHT_FLOOR_STATUS_WAZA_CRITICAL:
        return fightOutPokemon_GetCritical(fightFloorBiosGetAttackPokemonPtr(floor));
    case FIGHT_FLOOR_STATUS_WAZA_JOUTAI_DATA_ID:
        return fightOutPokemon_GetJoutaiDataId(fightFloorBiosGetAttackPokemonPtr(floor), index);
    case FIGHT_FLOOR_STATUS_IS_HIT:
        return fightOutPokemon_GetIsHit(fightFloorBiosGetAttackPokemonPtr(floor));
    case FIGHT_FLOOR_STATUS_WAZA_DAMAGE:
        return fightOutPokemon_GetDamage(fightFloorBiosGetAttackPokemonPtr(floor));
    case FIGHT_FLOOR_STATUS_WAZA_IRYOKU:
        return fightOutPokemon_GetIryoku(fightFloorBiosGetAttackPokemonPtr(floor));
    case FIGHT_FLOOR_STATUS_WAZA_TARGET_ID:
        return fightOutPokemon_GetTargetId(fightFloorBiosGetAttackPokemonPtr(floor));
    case FIGHT_FLOOR_STATUS_WAZA_HIT_DAMAGE:
        return fightOutPokemon_GetHitDamage(fightFloorBiosGetAttackPokemonPtr(floor));
    case FIGHT_FLOOR_STATUS_DEFENSE_POKEMON_PTR:
        return (u32)fightFloorBiosGetDefensePokemonPtr(floor);
    case FIGHT_FLOOR_STATUS_ESCAPE_POKEMON_PTR:
        return (u32)fightFloorBiosGetEscapePokemonPtr(floor);
    case FIGHT_FLOOR_STATUS_IREKAE_POKEMON_PTR:
        return (u32)fightFloorBiosGetIrekaePokemonPtr(floor);
    case FIGHT_FLOOR_STATUS_KIZETU_POKEMON_PTR:
        return (u32)fightFloorBiosGetKizetuPokemonPtr(floor);
    case FIGHT_FLOOR_STATUS_TUIKAKOUKA_POKEMON_PTR:
        return (u32)fightFloorBiosGetTuikakoukaPokemonPtr(floor);
    case FIGHT_FLOOR_STATUS_TOKUSEI_POKEMON_PTR:
        return (u32)fightFloorBiosGetTokuseiPokemonPtr(floor);
    case FIGHT_FLOOR_STATUS_ITEM_POKEMON_PTR:
        return (u32)fightFloorBiosGetItemPokemonPtr(floor);
    case FIGHT_FLOOR_STATUS_ENCOUNT_FLOOR_ID:
        return fightFloorBiosGetEncountFloorId();
    case FIGHT_FLOOR_STATUS_APPOINT_POKEMON_PTR:
        return (u32)fightFloorBiosGetAppointPokemonPtr(floor);
    case FIGHT_FLOOR_STATUS_APPOINT_TRAINER_PTR:
        return (u32)fightFloorBiosGetAppointTrainerPtr(floor);
    case FIGHT_FLOOR_STATUS_APPOINT_WAZA_PTR:
        return (u32)fightFloorBiosGetAppointWazaPtr(floor);
    case FIGHT_FLOOR_STATUS_APPOINT_SIDE_PTR:
        return (u32)fightFloorBiosGetAppointSidePtr(floor);
    case FIGHT_FLOOR_STATUS_APPOINT_ITEM_PTR:
        return (u32)fightFloorBiosGetAppointItemPtr(floor);
    case FIGHT_FLOOR_STATUS_APPOINT_MSG_ID:
        return fightFloorBiosGetAppointMsgId(floor);
    case FIGHT_FLOOR_STATUS_ATTACK_MSG_ID:
        return fightFloorBiosGetAttackMsgId(floor);
    case FIGHT_FLOOR_STATUS_CRITICAL_MSG_ID:
        return fightFloorBiosGetCriticalMsgId(floor);
    case FIGHT_FLOOR_STATUS_WAZAKOUKA_MSG_ID:
        return fightFloorBiosGetWazakoukaMsgId(floor);
    case FIGHT_FLOOR_STATUS_APPOINT_POKEMON_DATA_ID:
        return fightFloorBiosGetAppointPokemonDataId(floor);
    case FIGHT_FLOOR_STATUS_APPOINT_WAZA_DATA_ID:
        return fightFloorBiosGetAppointWazaDataId(floor);
    case FIGHT_FLOOR_STATUS_APPOINT_ITEM_DATA_ID:
        return fightFloorBiosGetAppointItemDataId(floor);
    case FIGHT_FLOOR_STATUS_APPOINT_TOKUSEI_DATA_ID:
        return fightFloorBiosGetAppointTokuseiDataId(floor);
    case FIGHT_FLOOR_STATUS_FIGHT_POKEMON_ENTRY_CNT:
        return fightFloorBiosGetFightPokemonEntryCnt(floor);
    case FIGHT_FLOOR_STATUS_FIGHT_OUT_POKEMON_PTR:
        return (u32)fightFloorBiosGetFightOutPokemonPtrAry(floor, index);
    case FIGHT_FLOOR_STATUS_FIGHT_OUT_POKEMON_PTR_ARY_PTR:
        return (u32)fightFloorBiosGetFightOutPokemonPtrAryPtr(floor);
    case FIGHT_FLOOR_STATUS_FIRST_ATTACK_RND:
        return fightFloorBiosGetFirstAttackRnd(floor);
    case FIGHT_FLOOR_STATUS_FIGHT_RESULT_ID:
        return fightGetFightResultId();
    case FIGHT_FLOOR_STATUS_FIGHT_OUT_BANME_POKEMON_PTR:
        return (u32)fightFloorGetFightOutBanmeToValidFightOutPokemon(floor, index);
    }
    return 0;
}

void *fightFloorGetNowPtr(void)
{
    return (void *)fightFloorGetStatus(0, 0, FIGHT_FLOOR_STATUS_FIGHT_FLOOR_PTR, 0);
}

s32 _fightFloorCreateFightOutPokemonPtrAry(FIGHT_FLOOR *floor, FightOutPokemon **pokemonArray, bool deployedOnly, u8 sideFilter, FightOutPokemon *referencePokemon)
{
    _fightFloorInitFightOutPokemonPtrAry(pokemonArray);
    FIGHT_SIDE *fightSide;
    FIGHT_SIDE *targetSide;
    u16 trainer;
    u16 pokemon;
    u16 side;
    u16 trainerNum;
    u16 pokemonNum;
    s32 addedCount = 0;
    const u16 fightType = fightFloor_GetFightType(floor);
    trainerNum = fightFloor_GetFightTypeTrainerNum(floor);
    pokemonNum = fightFloor_GetFightTypeFightoutPokemonNum(floor);

    if (sideFilter != FIGHT_FLOOR_SIDE_FILTER_ALL) {
        if (fightOutPokemonCheckValid(referencePokemon) == 0) {
            return 0;
        }
        targetSide = (FIGHT_SIDE *)fightTargetGetPtr(FIGHT_TARGET_ID_OWN_SIDE, referencePokemon, fightType);
    } else {
        targetSide = 0;
    }
    for (side = 0; side < FIGHT_FLOOR_SIDE_COUNT; side++) {
        fightSide = fightFloorGetValidFightSidePtr(floor, side);
        if (fightSide == 0) {
            continue;
        }
        if (sideFilter == FIGHT_FLOOR_SIDE_FILTER_OWN_SIDE) {
            if (targetSide != fightSide) {
                continue;
            }
        } else if (sideFilter == FIGHT_FLOOR_SIDE_FILTER_OPPOSING_SIDE) {
            if (targetSide == fightSide) {
                continue;
            }
        }
        for (trainer = 0; trainer < trainerNum; trainer++) {
            FIGHT_TRAINER *fightTrainer = fightSideGetValidFightTrainerPtr(fightSide, trainer);
            if (fightTrainer == 0) {
                continue;
            }
            for (pokemon = 0; pokemon < pokemonNum; pokemon++) {
                FightOutPokemon *fightOutPokemon = fightTrainerGetValidFightOutPokemonPtr(fightTrainer, pokemon);
                if (fightOutPokemon == 0) {
                    continue;
                }
                if (deployedOnly == true && !fightOutPokemonCheckFightOut(fightOutPokemon)) {
                    continue;
                }
                if (sideFilter == FIGHT_FLOOR_SIDE_FILTER_EXCLUDE_REFERENCE && fightOutPokemon == referencePokemon) {
                    continue;
                }
                if (_fightFloorSetFightOutPokemonPtrAry(pokemonArray, fightOutPokemon) >= 0) {
                    addedCount++;
                }
            }
        }
    }
    return addedCount;
}

s16 _fightFloorSetFightOutPokemonPtrAry(FightOutPokemon **pokemonArray, FightOutPokemon *pokemon)
{
    for (u16 index = 0; index < FIGHT_OUT_POKEMON_COUNT; index++) {
        if (pokemonArray[index] == 0) {
            pokemonArray[index] = pokemon;
            return index;
        }
    }
    return -1;
}

void _fightFloorInitFightOutPokemonPtrAry(FightOutPokemon **pokemonArray)
{
    for (u16 index = 0; index < FIGHT_OUT_POKEMON_COUNT; index++) {
        pokemonArray[index] = 0;
    }
}
