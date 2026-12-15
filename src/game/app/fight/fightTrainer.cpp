#include <GSflag.h>
#include <GSmsg.h>
#include <app/fight/fightTrainer.h>
#include <app/fight/fightTrainerBios.h>
#include <app/fight/fightTrainerEnemy.h>
#include <charNameBios.h>
#include <fightEncountBios.h>
#include <fightKindDataBios.h>
#include <FightResult.h>
#include <dbgMenuFight.h>
#include <fightEncount.h>
#include <fightMenu.h>
#include <fightSeq.h>
#include <fightTarget.h>
#include <fightPokemonBios.h>
#include <fightTrainer.h>
#include <fightTrainerAiCombo.h>
#include <fightTrainerDB.h>
#include <heroItem.h>
#include <item.h>
#include <itemData.h>
#include <msgctrl.h>
#include <pokemonDB.h>
#include <wazaSequence.h>

static const u16 FIGHT_TRAINER_FIGHT_POKEMON_NUM = 6;
static const u16 FIGHT_TRAINER_FIGHTOUT_POKEMON_NUM = 2;
static const u8 FIGHT_TRAINER_ENEMY_POKEMON_NUM = 12;

extern "C" u16 fightTrainerGetSelectedItemDataId(FIGHT_TRAINER *trainer, u16 *itemDataIdAry);

void fightTrainerSetNameHearFlag(u16 encountNo)
{
    FightEncountRecord *encountData = fightEncountDataBiosGetPtr(encountNo);
    u8 fightKind = (u8)fightEncountDataBiosGetFightKind(encountData);
    FIGHT_KIND *fightKindData = fightKindDataBiosGetPtr(fightKind);

    if (fightKindData != 0 && fightKindDataBiosGetHostEnemyMsgFlag(fightKindData) != 0) {
        u16 trainerDataId = fightEncountDataBiosGetFightTrainerDataId(encountData, 1);

        if (fightTrainerDataBiosGetPtr(trainerDataId) != 0) {
            u16 trainerName = fightTrainerDB_GetName(trainerDataId);
            u16 nameIndex = charNameBiosSearchIndex(trainerName);

            if (nameIndex != 0) {
                u32 hearFlag = charNameBiosGetHearFlag(nameIndex);

                if (hearFlag != 0) {
                    GSflagOn(hearFlag);
                }
            }
            fightMsgctrlSetValue(MSGCTRL_VALUE_NPC, trainerName);
        }
    }
}

void fightTrainerToMenuBallStatus(FIGHT_TRAINER *trainer, u8 *ballStatus)
{
    Hero *hero;
    u16 slot;

    if (trainer == 0) {
        return;
    }
    if (fightTrainerCheckValid(trainer) == 0) {
        return;
    }

    hero = fightTrainer_GetHeroPtr(trainer);
    for (slot = 0; slot < 6; ++slot) {
        ballStatus[slot] = FIGHT_TRAINER_MENU_BALL_STATUS_NONE;
    }

    for (slot = 0; slot < 6; ++slot) {
        Pokemon *pokemon = (Pokemon *)heroGetStatus(hero, HERO_STATUS_POKEMON, slot);
        FightPokemon *fightPokemon;

        if (pokemonCheckValid(pokemon) == 0) {
            continue;
        }
        fightPokemon = fightTrainerCheckTemotiPokemonFightEntry(trainer, pokemon);
        if (fightPokemon == 0 || fightPokemonCheckValid(fightPokemon) == 0 ||
            fightPokemon_GetHokakuFlag(fightPokemon) == 1) {
            continue;
        }

        if (fightPokemonCheckFightOut(fightPokemon) == 0) {
            ballStatus[slot] = FIGHT_TRAINER_MENU_BALL_STATUS_FIGHT_OUT;
        } else if (pokemonIsJoutaiNormal(fightPokemonGetPokemonPtr(fightPokemon)) == 0) {
            ballStatus[slot] = FIGHT_TRAINER_MENU_BALL_STATUS_ABNORMAL;
        } else {
            ballStatus[slot] = FIGHT_TRAINER_MENU_BALL_STATUS_NORMAL;
        }
    }
}

u16 fightTrainerGetTemotiNormalItemDataIdAry(FIGHT_TRAINER *trainer,
                                             u16 *itemDataIdAry,
                                             u16 capacity,
                                             u8 excludeSelected)
{
    Hero *hero = fightTrainer_GetHeroPtr(trainer);
    u16 itemSlotCount;
    ItemSlot *itemSlots;
    u16 selectedItemDataIds[2];
    u16 selectedCount;
    u16 slot;
    u16 itemCount;

    if (hero == 0) {
        return 0;
    }

    itemSlots = heroItemGetItemKindToItemAryPtr(hero, ITEM_KIND_NORMAL, &itemSlotCount, 0, 0, 0);
    if (itemSlots == 0) {
        return 0;
    }

    selectedCount = fightTrainerGetSelectedItemDataId(trainer, selectedItemDataIds);
    for (slot = 0; slot < capacity; ++slot) {
        itemDataIdAry[slot] = 0;
    }

    itemCount = 0;
    for (slot = 0; slot < itemSlotCount; ++slot) {
        ItemSlot *itemSlot = &itemSlots[slot];
        u16 itemDataId;
        u16 quantity;

        if (itemCheckValid(itemSlot) == 0) {
            continue;
        }
        itemDataId = item_GetItemDataId(itemSlot);
        if (itemDataId == 0) {
            continue;
        }
        quantity = item_GetNum(itemSlot);
        if (quantity == 0) {
            continue;
        }
        if (excludeSelected == 1) {
            u16 selectedIndex;

            for (selectedIndex = 0; selectedIndex < selectedCount; ++selectedIndex) {
                if (itemDataId == selectedItemDataIds[selectedIndex] && quantity != 0) {
                    --quantity;
                }
            }
            if (quantity == 0) {
                continue;
            }
        }
        if (itemCount < capacity) {
            itemDataIdAry[itemCount] = itemDataId;
            ++itemCount;
        }
    }
    return itemCount;
}

u16 fightTrainerGetSelectedItemDataId(FIGHT_TRAINER *trainer, u16 *itemDataIdAry)
{
    FightOutPokemon *pokemon;
    u16 slot;
    u16 itemCount;

    for (slot = 0; slot < 2; ++slot) {
        itemDataIdAry[slot] = 0;
    }
    itemCount = 0;
    for (slot = 0; slot < 2; ++slot) {
        pokemon = fightTrainer_GetFightoutPokemonPtr(trainer, slot);
        u16 itemDataId;

        if (fightOutPokemonCheckFightOut(pokemon) == 0) {
            continue;
        }
        itemDataId = fightOutPokemonGetFightActionUseItemDataId(pokemon);
        if (itemDataId != 0) {
            itemDataIdAry[itemCount] = itemDataId;
            ++itemCount;
        }
    }
    return itemCount;
}

u8 fightTrainerIsUsedItem(FIGHT_TRAINER *trainer)
{
    FightOutPokemon *pokemon;
    u16 slot;

    for (slot = 0; slot < 2; ++slot) {
        pokemon = fightTrainer_GetFightoutPokemonPtr(trainer, slot);

        if (fightOutPokemonCheckFightOut(pokemon) != 0 &&
            fightOutPokemonIsFightActionUseItemKind(
                pokemon, ITEM_KIND_POKEMON_BALL, FIGHT_ACTION_ITEM_KIND_MISMATCH, 0) == 1) {
            return 1;
        }
    }
    return 0;
}

u8 fightTrainerIsSelectedItemBall(FIGHT_TRAINER *trainer)
{
    FightOutPokemon *pokemon;
    u16 slot;

    for (slot = 0; slot < 2; ++slot) {
        pokemon = fightTrainer_GetFightoutPokemonPtr(trainer, slot);

        if (fightOutPokemonCheckFightOut(pokemon) != 0 &&
            fightOutPokemonIsFightActionUseItemKind(
                pokemon, ITEM_KIND_POKEMON_BALL, FIGHT_ACTION_ITEM_KIND_MATCH, 0) == 1) {
            return 1;
        }
    }
    return 0;
}

FightPokemon *fightTrainerSearchInvalidFightPokemonPtr(FIGHT_TRAINER *trainer,
                                                       u16 entryPokemonNum)
{
    u16 slot;

    if (trainer == 0) {
        return 0;
    }
    for (slot = 0; slot < entryPokemonNum; ++slot) {
        FightPokemon *pokemon = fightTrainer_GetFightPokemonPtr(trainer, slot);

        if (fightPokemonCheckValid(pokemon) == 0) {
            return pokemon;
        }
    }
    return 0;
}

u16 *fightTrainerGetPrefixNamePtr(FIGHT_TRAINER *trainer)
{
    u16 trainerDataId;
    u8 trainerKind;
    void *trainerKindData;

    if (trainer == 0) {
        return 0;
    }
    if (fightTrainerCheckValid(trainer) == 0) {
        return 0;
    }
    trainerDataId = fightTrainer_GetFightTrainerDataId(trainer);
    trainerKind = fightTrainerDB_GetKindDataId(trainerDataId);
    trainerKindData = fightTrainerKindDataBiosGetPtr(trainerKind);
    return GSmsgGetStringPtr(fightTrainerKindDataBiosGetPrefixName(trainerKindData));
}

u16 *fightTrainerGetNamePtr(FIGHT_TRAINER *trainer)
{
    Hero *hero;

    if (trainer == 0) {
        return 0;
    }
    if (fightTrainerCheckValid(trainer) == 0) {
        return 0;
    }
    hero = fightTrainer_GetHeroPtr(trainer);
    if (hero == 0) {
        return 0;
    }
    return (u16 *)heroGetStatus(hero, HERO_STATUS_NAME, 0);
}

s32 fightTrainerGetHikaeFightPokemonNum(
    FIGHT_TRAINER *trainer, u16 pokemonNum, u16 fightoutPokemonNum)
{
    u16 slot;
    s32 hikaeNum;
    u16 fightoutNum;

    if (trainer == 0) {
        return 0;
    }
    hikaeNum = 0;
    fightoutNum = 0;
    for (slot = 0; slot < pokemonNum; slot++) {
        FightPokemon *pokemon = fightTrainerGetValidFightPokemonPtr(trainer, slot);
        u8 state;

        if (pokemon == 0) {
            continue;
        }
        state = fightTrainerCheckCanIrekaeFightPokemon(trainer, pokemon);
        if (state == FIGHT_TRAINER_IREKAE_CANNOT_FIGHT) {
            continue;
        }
        if (state == FIGHT_TRAINER_IREKAE_FIGHT_OUT) {
            fightoutNum++;
        } else {
            hikaeNum++;
        }
    }
    while (true) {
        if (fightoutNum >= fightoutPokemonNum || (u16)hikaeNum < 1) {
            break;
        }
        hikaeNum--;
        fightoutNum++;
    }
    return hikaeNum;
}

u8 fightTrainerIsAllyFightTargetPtr(FIGHT_TRAINER *trainer, void *target, u16 fightType)
{
    void *trainerSide;
    void *targetSide;

    if (trainer == 0) {
        return 0;
    }
    if (target == 0) {
        return 0;
    }
    trainerSide = fightTargetGetPtr(FIGHT_TARGET_ID_OWN_SIDE, trainer, fightType);
    targetSide = fightTargetGetPtr(FIGHT_TARGET_ID_OWN_SIDE, target, fightType);
    return trainerSide == targetSide;
}

void fightTrainerInitEnemyPokemonFightOutStatus(FIGHT_TRAINER *trainer, u8 validOnly)
{
    FightTrainerEnemyPokemon *enemyPokemon;
    u8 index;

    if (trainer == 0) {
        return;
    }
    for (index = 0; index < FIGHT_TRAINER_ENEMY_POKEMON_NUM; index++) {
        enemyPokemon = fightTrainer_GetFightTrainerEnemyPokemonAryPtr(trainer, index);

        if (validOnly == 1 && fightTrainerEnemyPokemonCheckValid(enemyPokemon) == 0) {
            continue;
        }
        fightTrainerEnemyPokemonInitFightOutStatus(enemyPokemon);
    }
}

FightOutPokemon *fightTrainerGetNoActionFightOutPokemonPtr(FIGHT_TRAINER *trainer, u16 slot)
{
    FightOutPokemon *pokemon = fightTrainerGetValidFightOutPokemonPtr(trainer, slot);
    FIGHT_ACTION *action;

    if (pokemon == 0) {
        return 0;
    }
    action = fightOutPokemon_GetFightActionBuffPtr(pokemon);
    if (action == 0) {
        return 0;
    }
    if (fightActionCheckValid(action) == 1) {
        return 0;
    }
    return pokemon;
}

s16 fightTrainerGetFightOutPokemonToTemotiBanme(FIGHT_TRAINER *trainer, FightOutPokemon *pokemon)
{
    s16 slot;

    if (trainer == 0) {
        return -1;
    }
    if (pokemon == 0) {
        return -1;
    }
    for (slot = 0; slot < FIGHT_TRAINER_FIGHTOUT_POKEMON_NUM; slot++) {
        if (pokemon == fightTrainer_GetFightoutPokemonPtr(trainer, slot)) {
            return slot;
        }
    }
    return -1;
}

s16 fightTrainerGetFightPokemonToTemotiBanme(FIGHT_TRAINER *trainer, FightPokemon *pokemon)
{
    s16 slot;

    if (trainer == 0) {
        return -1;
    }
    if (pokemon == 0) {
        return -1;
    }
    for (slot = 0; slot < FIGHT_TRAINER_FIGHT_POKEMON_NUM; slot++) {
        if (pokemon == fightTrainer_GetFightPokemonPtr(trainer, slot)) {
            return slot;
        }
    }
    return -1;
}

void fightTrainerBackFightPokemonToTemotiPokemon(FIGHT_TRAINER *trainer, u8 setItem)
{
    u16 slot;

    if (trainer == 0) {
        return;
    }
    for (slot = 0; slot < FIGHT_TRAINER_FIGHT_POKEMON_NUM; slot++) {
        FightPokemon *fightPokemon = fightTrainerGetValidFightPokemonPtr(trainer, slot);
        Pokemon *pokemon;
        u16 itemDataId;
        Pokemon *motoPokemon;

        if (fightPokemon == 0) {
            continue;
        }
        pokemon = fightPokemon_GetPokemonBuffPtr(fightPokemon);
        if (pokemon == 0) {
            continue;
        }
        itemDataId = pokemonGetSoubiItemDataId(pokemon);
        motoPokemon = fightPokemon_GetMotoPokemonPtr(fightPokemon);
        if (motoPokemon == 0) {
            continue;
        }
        pokemonBiosCopy(motoPokemon, pokemon);
        if (pokemonIsJoutaiDataId(motoPokemon, JOUTAI_BAD_POISON) == 1) {
            pokemonSetCountAsJoutaiDataId(motoPokemon, JOUTAI_BAD_POISON, 1);
        }
        if (setItem == 1) {
            pokemon_SetItemDataId(motoPokemon, itemDataId);
        }
    }
}

u16 fightTrainerGetIrekaeFightPokemonAry(FIGHT_TRAINER *trainer, FightPokemon **pokemonAry)
{
    u16 index;
    u16 count;
    FightPokemon *pokemon;

    for (index = 0; index < FIGHT_TRAINER_FIGHT_POKEMON_NUM; index++) {
        pokemonAry[index] = 0;
    }
    count = 0;
    index = 0;
    while (true) {
        pokemon = fightTrainerSearchIrekaeFightPokemon(trainer, &index);
        if (pokemon == 0) {
            break;
        }
        pokemonAry[count++] = pokemon;
        index++;
    }
    return count;
}

FightPokemon *fightTrainerSearchIrekaeFightPokemon(FIGHT_TRAINER *trainer, u16 *index)
{
    FightPokemon *pokemon;

    if (trainer == 0) {
        return 0;
    }
    if (index == 0) {
        return 0;
    }
    while (*index < FIGHT_TRAINER_FIGHT_POKEMON_NUM) {
        pokemon = fightTrainer_GetFightPokemonPtr(trainer, *index);
        if (fightTrainerCheckCanIrekaeFightPokemon(trainer, pokemon) == FIGHT_TRAINER_IREKAE_SWAPPABLE) {
            break;
        }
        (*index)++;
    }
    if (*index >= FIGHT_TRAINER_FIGHT_POKEMON_NUM) {
        return 0;
    }
    return pokemon;
}

u8 fightTrainerCheckCanIrekaeFightPokemon(FIGHT_TRAINER *trainer, FightPokemon *pokemon)
{
    if (fightPokemonCheckFightOut(pokemon) == 0) {
        return FIGHT_TRAINER_IREKAE_CANNOT_FIGHT;
    }
    if (fightTrainerGetFightPokemonPtrToFightOutPokemonPtr(trainer, pokemon) != 0) {
        return FIGHT_TRAINER_IREKAE_FIGHT_OUT;
    }
    if (fightTrainerCheckIrekaeReserveFightPokemon(trainer, pokemon) == 1) {
        return FIGHT_TRAINER_IREKAE_REFUSED;
    }
    return FIGHT_TRAINER_IREKAE_SWAPPABLE;
}

u8 fightTrainerCheckIrekaeReserveFightPokemon(FIGHT_TRAINER *trainer, FightPokemon *pokemon)
{
    u16 slot;

    if (trainer == 0) {
        return 0;
    }
    if (pokemon == 0) {
        return 0;
    }
    for (slot = 0; slot < FIGHT_TRAINER_FIGHTOUT_POKEMON_NUM; slot++) {
        FightOutPokemon *fightoutPokemon = fightTrainerGetValidFightOutPokemonPtr(trainer, slot);

        if (fightoutPokemon != 0 && fightOutPokemonCheckIrekaeReserveFightPokemon(fightoutPokemon, pokemon) == 1) {
            return 1;
        }
    }
    return 0;
}

FightOutPokemon *fightTrainerGetFightPokemonPtrToFightOutPokemonPtr(FIGHT_TRAINER *trainer,
                                                                  FightPokemon *pokemon)
{
    u16 slot;

    if (trainer == 0) {
        return 0;
    }
    if (pokemon == 0) {
        return 0;
    }
    for (slot = 0; slot < FIGHT_TRAINER_FIGHTOUT_POKEMON_NUM; slot++) {
        FightOutPokemon *fightoutPokemon = fightTrainerGetValidFightOutPokemonPtr(trainer, slot);

        if (fightoutPokemon != 0 && fightPokemonCheckMotoFightPokemon(pokemon, fightoutPokemon) == 1) {
            return fightoutPokemon;
        }
    }
    return 0;
}

FightOutPokemon *fightTrainerCheckFightPokemonFightOut(FIGHT_TRAINER *trainer, FightPokemon *pokemon)
{
    FightOutPokemon *fightoutPokemon;

    if (trainer == 0) {
        return 0;
    }
    if (pokemon == 0) {
        return 0;
    }
    fightoutPokemon = fightTrainerGetFightPokemonPtrToFightOutPokemonPtr(trainer, pokemon);
    if (fightoutPokemon != 0 && fightOutPokemonCheckFightOut(fightoutPokemon) == 0) {
        fightoutPokemon = 0;
    }
    return fightoutPokemon;
}

FightPokemon *fightTrainerGetEntryIdToFightPokemonPtr(FIGHT_TRAINER *trainer, s16 entryId)
{
    u16 slot;

    if (entryId < 0) {
        return 0;
    }
    for (slot = 0; slot < FIGHT_TRAINER_FIGHT_POKEMON_NUM; slot++) {
        FightPokemon *pokemon = fightTrainerGetValidFightPokemonPtr(trainer, slot);

        if (pokemon != 0 && fightPokemon_GetEntryId(pokemon) == entryId) {
            return pokemon;
        }
    }
    return 0;
}

struct ModelSequence *fightTrainerCreateSequence(u16 trainerDataId)
{
    u32 pkxDataId = fightTrainerDB_GetPkxDataId(trainerDataId);
    ModelSequence *sequence = Sequence_LoadTrainer(pkxDataId);

    if (sequence == 0) {
        return 0;
    }
    Sequence_SetVisibility(sequence, false);
    return sequence;
}

u8 fightTrainerCheckCanGetExp(FIGHT_TRAINER *trainer)
{
    return fightTrainerIsGcHero(trainer) == 1;
}

bool fightTrainerIsMineFightPokemon(FIGHT_TRAINER *trainer, FightPokemon *pokemon)
{
    Pokemon *mine = fightPokemonGetPokemonPtr(pokemon);

    if (mine == 0) {
        return 0;
    }
    return fightTrainerIsMinePokemon(trainer, mine);
}

bool fightTrainerIsMinePokemon(FIGHT_TRAINER *trainer, Pokemon *pokemon)
{
    Hero *hero = fightTrainer_GetHeroPtr(trainer);

    if (hero == 0) {
        return 0;
    }
    return heroIsMinePokemon(hero, pokemon);
}

void fightTrainerTimeOutSelectFightAction(FIGHT_TRAINER *trainer, FightOutPokemon *pokemon, u16 fightType)
{
    u16 wazaDataId;
    s8 banme;
    FightOutPokemon *defender;
    u16 targetId;

    if (fightOutPokemonCheckFightActionWazaSelect(pokemon, 1) != 0) {
        return;
    }
    for (banme = 0; banme < POKEMON_WAZA_COUNT; banme++) {
        wazaDataId = pokemon_GetPokemonWazaDataId(fightOutPokemonGetPokemonPtr(pokemon), 0);
        if (fightOutPokemonCheckCanOutOkWazaBanme(pokemon, banme, FIGHT_WAZA_CHECK_RESET_JOUTAI_KEEP, 0)
            == FIGHT_WAZA_USE_ALLOWED) {
            wazaDataId = pokemon_GetPokemonWazaDataId(fightOutPokemonGetPokemonPtr(pokemon), banme);
            break;
        }
    }
    defender = fightSeqSelectDefensePokemonPtr(pokemon, wazaDataId, fightType, 0, 1, 0, -1);
    targetId = fightTargetGetTragetPtrToRelativeHostSideFightTargetId(defender, fightType);
    fightOutPokemonCreateFightActionAttackWaza(pokemon, 0, FIGHT_ACTION_KIND_FIGHT_OUT_POKEMON_WAZA,
        0, fight_action_data_waza, wazaDataId, targetId, banme, 0);
}

u8 fightTrainerSelectFightAction(FIGHT_TRAINER *trainer, FightOutPokemon *pokemon)
{
    u16 trainerDataId;
    u16 aiDataId;
    s32 controllerId;

    fightTrainerAllInitFightActionBuff(trainer);
    if (fightGetFightResultId() == kFightResultCommunicationError) {
        return 0;
    }
    trainerDataId = fightTrainer_GetFightTrainerDataId(trainer);
    aiDataId = fightTrainerDB_GetAiDataId(trainerDataId);
    controllerId = fightTrainer_GetControllerId(trainer);
    if (aiDataId != 0 && controllerId == 0) {
        fightTrainerAiSelectFightAction(trainer, pokemon);
    } else if (_fightTrainerGetHeroKind(trainerDataId) == FIGHT_TRAINER_HERO_KIND_GC) {
        fightMenuFightTrainerGcHeroOpenMenu(trainer, pokemon, 0);
    } else if (_fightTrainerGetHeroKind(trainerDataId) == FIGHT_TRAINER_HERO_KIND_AGB) {
        if (fightMenuFightTrainerAgbHeroOpenMenu(trainer, pokemon) == 0) {
            return 0;
        }
    } else {
        fightMenuFightTrainerGcHeroOpenMenu(trainer, pokemon, 0);
    }
    return 1;
}

s16 fightTrainerTimeOutSelectIrekaeFightPokemon(FIGHT_TRAINER *trainer, FightOutPokemon *pokemon, u16 fightType)
{
    u16 index = 0;
    FightPokemon *irekaePokemon = fightTrainerSearchIrekaeFightPokemon(trainer, &index);

    if (irekaePokemon != 0) {
        return fightPokemon_GetEntryId(irekaePokemon);
    }
    return -1;
}

s16 fightTrainerSelectIrekaeFightPokemon(FIGHT_TRAINER *trainer, u16 fightType, u8 allowCancel, FightOutPokemon *pokemon)
{
    u16 trainerDataId;
    u16 aiDataId;
    s32 controllerId;
    s16 result = FIGHT_TRAINER_IREKAE_SELECT_NO_ENTRY;

    trainerDataId = fightTrainer_GetFightTrainerDataId(trainer);
    aiDataId = fightTrainerDB_GetAiDataId(trainerDataId);

    if (dbgMenuFightGetAllFightTrainerOperateFlag() == 1) {
        result = fightMenuFightTrainerGcHeroSelectIrekaeFightPokemon(trainer, 0, fightType, allowCancel, 0);
    } else {
        controllerId = fightTrainer_GetControllerId(trainer);
        if (aiDataId != 0 && controllerId == 0) {
            result = fightTrainerAiSelectIrekaeDasuFightPokemon(trainer, fightType, allowCancel, pokemon);
        } else if (_fightTrainerGetHeroKind(trainerDataId) == FIGHT_TRAINER_HERO_KIND_GC) {
            result = fightMenuFightTrainerGcHeroSelectIrekaeFightPokemon(trainer, 0, fightType, allowCancel, 0);
        } else if (_fightTrainerGetHeroKind(trainerDataId) == FIGHT_TRAINER_HERO_KIND_AGB) {
            result = fightMenuFightTrainerAgbHeroSelectIrekaeFightPokemon(trainer, fightType, allowCancel, pokemon);
        }
    }
    return result;
}

void fightTrainerAllInitFightActionBuff(FIGHT_TRAINER *trainer)
{
    u16 slot;

    fightTrainerInitFightActionBuff(trainer);
    for (slot = 0; slot < FIGHT_TRAINER_FIGHTOUT_POKEMON_NUM; slot++) {
        fightOutPokemonInitFightActionBuff(fightTrainer_GetFightoutPokemonPtr(trainer, slot));
    }
    fightOutPokemonInitFightActionBuff(fightTrainer_GetFightoutPokemonBuffPtr(trainer));
}

FightOutPokemon *fightTrainerGetValidFightOutPokemonPtr(FIGHT_TRAINER *trainer, u16 index)
{
    FightOutPokemon *pokemon = fightTrainer_GetFightoutPokemonPtr(trainer, index);

    if (fightOutPokemonCheckValid(pokemon) == 0) {
        return 0;
    }
    return pokemon;
}

FightPokemon *fightTrainerGetValidFightPokemonPtr(FIGHT_TRAINER *trainer, u16 index)
{
    FightPokemon *pokemon = fightTrainer_GetFightPokemonPtr(trainer, index);

    if (fightPokemonCheckValid(pokemon) == 0) {
        return 0;
    }
    return pokemon;
}

s32 fightTrainerGetDoFightOutFightOutPokemonCount(FIGHT_TRAINER *trainer)
{
    u8 slot;
    s32 count = 0;

    for (slot = 0; slot < FIGHT_TRAINER_FIGHTOUT_POKEMON_NUM; slot++) {
        if (fightOutPokemonCheckFightOut(fightTrainer_GetFightoutPokemonPtr(trainer, slot)) != 0) {
            count++;
        }
    }
    return count;
}

s32 fightTrainerGetDoFightOutFightPokemonCount(FIGHT_TRAINER *trainer)
{
    u8 slot;
    s32 count = 0;

    for (slot = 0; slot < FIGHT_TRAINER_FIGHT_POKEMON_NUM; slot++) {
        if (fightPokemonCheckFightOut(fightTrainer_GetFightPokemonPtr(trainer, slot)) != 0) {
            count++;
        }
    }
    return count;
}

FightPokemon *fightTrainerCheckTemotiPokemonFightEntry(FIGHT_TRAINER *trainer, Pokemon *pokemon)
{
    u16 slot;

    for (slot = 0; slot < FIGHT_TRAINER_FIGHT_POKEMON_NUM; slot++) {
        FightPokemon *fightPokemon = fightTrainer_GetFightPokemonPtr(trainer, slot);
        Pokemon *motoPokemon;

        if (fightPokemonCheckValid(fightPokemon) == 0) {
            continue;
        }
        motoPokemon = fightPokemon_GetMotoPokemonPtr(fightPokemon);
        if (motoPokemon != 0 && pokemon == motoPokemon) {
            return fightPokemon;
        }
    }
    return 0;
}

void fightTrainerSortFightTrainerDataIdToHeroTemotiPokemon(FIGHT_TRAINER *trainer, u16 count, u8 flag)
{
    u16 swapDeckNO = fightEncountGetStrObj()->getSwapDeckNO();
    u16 trainerDataId;
    u16 aiDataId;
    Hero *hero;
    Pokemon *pokemonPtrAry[FIGHT_TRAINER_FIGHT_POKEMON_NUM];
    Pokemon pokemonAry[FIGHT_TRAINER_FIGHT_POKEMON_NUM];
    u8 slot;
    u8 outNum;
    Pokemon *dest;

    if (trainer == 0) {
        return;
    }
    if (fightTrainerCheckValid(trainer) == 0) {
        return;
    }
    trainerDataId = fightTrainer_GetFightTrainerDataId(trainer);
    aiDataId = fightTrainerDB_GetAiDataId(trainerDataId);
    hero = fightTrainer_GetHeroPtr(trainer);
    if (aiDataId == 0) {
        return;
    }
    if (_fightTrainerGetHeroKind(trainerDataId) == FIGHT_TRAINER_HERO_KIND_GC ||
        _fightTrainerGetHeroKind(trainerDataId) == FIGHT_TRAINER_HERO_KIND_AGB) {
        return;
    }
    if (swapDeckNO != 0 && fightTrainerAiDB_GetPokemonDataOrderOutFlag(aiDataId) == 1) {
        return;
    }
    for (slot = 0; slot < FIGHT_TRAINER_FIGHT_POKEMON_NUM; slot++) {
        pokemonPtrAry[slot] = 0;
        pokemonInit(&pokemonAry[slot]);
    }
    if (count > FIGHT_TRAINER_FIGHT_POKEMON_NUM) {
        count = FIGHT_TRAINER_FIGHT_POKEMON_NUM;
    }
    fightTrainerAiSortFirstSelectPokemonAry(trainer, hero, pokemonPtrAry, count, flag);
    outNum = 0;
    for (slot = 0; slot < count; slot++) {
        Pokemon *pokemon = pokemonPtrAry[slot];

        if (pokemon != 0 && pokemonCheckValid(pokemon) != 0) {
            memcpy(&pokemonAry[outNum], pokemon, sizeof(Pokemon));
            outNum++;
        }
    }
    for (slot = 0; slot < FIGHT_TRAINER_FIGHT_POKEMON_NUM; slot++) {
        dest = (Pokemon *)heroGetStatus(hero, HERO_STATUS_POKEMON, slot);
        if (dest != 0) {
            memcpy(dest, &pokemonAry[slot], sizeof(Pokemon));
        }
    }
}
