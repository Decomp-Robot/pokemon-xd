#include <deck.h>
#include <flagIds.h>
#include <menuCBTrainer.h>
#include <app/bingo/bingoBios.h>
#include <app/fight/fightKind.h>
#include <darkPokemon.h>
#include <deckDataVirtualBios.h>
#include <esaba.h>
#include <fight.h>
#include <fightEncountData.h>
#include <fightFloor.h>
#include <fightResource.h>
#include <floorManager.h>
#include <gamedata.h>
#include <heroBios.h>
#include <hsdRandom.h>
#include <limits.h>
#include <savedata.h>
#include <waza.h>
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

u8 fightTrainerSelectFightAction(FIGHT_TRAINER *trainer, u16 fightType)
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
        fightTrainerAiSelectFightAction(trainer, fightType);
    } else if (_fightTrainerGetHeroKind(trainerDataId) == FIGHT_TRAINER_HERO_KIND_GC) {
        fightMenuFightTrainerGcHeroOpenMenu(trainer, fightType, 0);
    } else if (_fightTrainerGetHeroKind(trainerDataId) == FIGHT_TRAINER_HERO_KIND_AGB) {
        if (fightMenuFightTrainerAgbHeroOpenMenu(trainer, fightType) == 0) {
            return 0;
        }
    } else {
        fightMenuFightTrainerGcHeroOpenMenu(trainer, fightType, 0);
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

void fightTrainerSortFightTrainerDataIdToHeroTemotiPokemon(FIGHT_TRAINER *trainer, u16 count, u16 fightoutPokemonCount)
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
    fightTrainerAiSortFirstSelectPokemonAry(trainer, hero, pokemonPtrAry, count, fightoutPokemonCount);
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

struct DeckPokemonStatusFields {
    u16 field[DECK_POKEMON_STAT_COUNT];
};

static inline DeckPokemonStatusFields deckPokemonIVFields()
{
    DeckPokemonStatusFields fields = { {
        /* HP */ POKEMON_STATUS_FIELD_HP_IV,
        /* Attack */ POKEMON_STATUS_FIELD_ATTACK_IV,
        /* Defense */ POKEMON_STATUS_FIELD_DEFENSE_IV,
        /* Sp. Attack */ POKEMON_STATUS_FIELD_SP_ATTACK_IV,
        /* Sp. Defense */ POKEMON_STATUS_FIELD_SP_DEFENSE_IV,
        /* Speed */ POKEMON_STATUS_FIELD_SPEED_IV
    } };
    return fields;
}

static inline DeckPokemonStatusFields deckPokemonEffortFields()
{
    DeckPokemonStatusFields fields = { {
        /* HP */ POKEMON_STATUS_FIELD_HP_EFFORT,
        /* Attack */ POKEMON_STATUS_FIELD_ATTACK_EFFORT,
        /* Defense */ POKEMON_STATUS_FIELD_DEFENSE_EFFORT,
        /* Sp. Attack */ POKEMON_STATUS_FIELD_SP_ATTACK_EFFORT,
        /* Sp. Defense */ POKEMON_STATUS_FIELD_SP_DEFENSE_EFFORT,
        /* Speed */ POKEMON_STATUS_FIELD_SPEED_EFFORT
    } };
    return fields;
}

static const u8 LINK_BATTLE_LEVEL_THRESHOLD = 60;
static const u16 TRAINER_RND_RETRY_LIMIT = 10000;
static const u16 FIGHT_ENCOUNT_USE_CURRENT = 0;

void _fightTrainerCreateRndCheckRare(Hero *hero, bool rare);
bool _fightTrainerCreateDeckPokemon(Hero *hero, u16 pokemonDataId, u16 darkPokemonId,
                                    u16 ballId, Pokemon *pokemon, u8 slot, u16 battleId);
void _fightTrainerCreateDeckNormal(u16 trainerDataId, Hero *hero, u16 battleId);
void _fightTrainerCreateDeckWildPoke(u16 trainerDataId, Hero *hero);
void _fightTrainerCreateDeckVirtual(u16 trainerDataId, Hero *hero, u16 battleId);
void _fightTrainerCreateDeckBingo(u16 trainerDataId, Hero *hero);
void _fightTrainerCreateDeckUnderTakerInColosseum(u16 trainerDataId, Hero *hero, u16 battleId);
void _fightTrainerCreateDeckUnderTaker(u16 trainerDataId, Hero *hero, u16 battleId);

void fightTrainerCreateFightTrainerDataIdToHero(u16 trainerDataId, s32 controllerId, Hero *hero, u16 battleId)
{
    u8 maxLevel;
    u8 slot;
    u16 playerDiskId, itemId;
    u16 *trainerName;

    if (battleId == FIGHT_ENCOUNT_USE_CURRENT) {
        battleId = fightGetFightEncountDataId();
    }
    u32 fightKind = fightEncountDataBiosGetFightKind(fightEncountDataBiosGetPtr(battleId));
    if (hero == NULL) {
        return;
    }
    if (!fightTrainerCheckTrainerDataIdValid(trainerDataId, controllerId)) {
        return;
    }

    Hero *player = static_cast<Hero *>(savedataGetStatus(0, SAVE_DATA_HERO));
    if (player != NULL) {
        maxLevel = 0;
        for (slot = 0; slot < FIGHT_TRAINER_FIGHT_POKEMON_NUM; ++slot) {
            u8 level = pokemon_GetLevel(heroBiosGetPokemonPtr(player, slot));
            if (maxLevel < level) {
                maxLevel = level;
            }
        }
    }

    if (_fightTrainerGetHeroKind(trainerDataId) == FIGHT_TRAINER_HERO_KIND_GC) {
        if (player == NULL) {
            return;
        }
        if ((u8)fightKind == FIGHT_KIND_ID_BATTLE_BINGO) {
            trainerName = heroBiosGetNamePtr(player);
            heroCreate(hero, trainerName, 0);
            _fightTrainerCreateDeckBingo(trainerDataId, hero);
            _fightTrainerCreateRndCheckRare(hero, false);
        } else if ((u8)fightKind == FIGHT_KIND_ID_BATTLE_DISK || (u8)fightKind == FIGHT_KIND_ID_VIRTUAL_TUTORIAL) {
            trainerName = heroBiosGetNamePtr(player);
            heroCreate(hero, trainerName, 0);
            _fightTrainerCreateDeckVirtual(trainerDataId, hero, battleId);
            playerDiskId = fightEncountDataBiosGetDiskId(fightEncountDataBiosGetPtr(battleId));
            for (slot = 0; slot < DECK_DATA_VIRTUAL_ITEM_COUNT; ++slot) {
                u16 diskItemId = deckDataVirtualDB_GetItemID(playerDiskId, slot);
                if (diskItemId != ITEM_NONE) {
                    u8 num = deckDataVirtualDB_GetItemNum(playerDiskId, slot);
                    if (num != 0 && heroItemAddItemDataId(hero, diskItemId, num, -1) < 0) {
                        return;
                    }
                }
            }
        } else {
            heroBiosCopy(hero, player);
        }
        return;
    }

    _fightTrainerGetHeroKind(trainerDataId);
    u8 sex = fightTrainerDB_GetSexDataId(trainerDataId);
    trainerName = GSmsgGetStringPtr(fightTrainerDB_GetName(trainerDataId));
    heroCreate(hero, trainerName, sex);

    if (battleId == FIGHT_ENCOUNT_ID_UNDERTAKER_COLOSSEUM) {
        _fightTrainerCreateDeckUnderTakerInColosseum(trainerDataId, hero, battleId);
        _fightTrainerCreateRndCheckRare(hero, false);
    } else if ((u8)fightKind == FIGHT_KIND_ID_UNDERTAKER) {
        _fightTrainerCreateDeckUnderTaker(trainerDataId, hero, battleId);
        _fightTrainerCreateRndCheckRare(hero, false);
    } else if ((u8)fightKind == FIGHT_KIND_ID_BATTLE_BINGO) {
        _fightTrainerCreateDeckBingo(trainerDataId, hero);
        _fightTrainerCreateRndCheckRare(hero, false);
    } else if ((u8)fightKind == FIGHT_KIND_ID_WILD_POKEMON) {
        _fightTrainerCreateDeckWildPoke(trainerDataId, hero);
    } else if ((u8)fightKind == FIGHT_KIND_ID_BATTLE_DISK || (u8)fightKind == FIGHT_KIND_ID_VIRTUAL_TUTORIAL) {
        _fightTrainerCreateDeckVirtual(trainerDataId, hero, battleId);
        _fightTrainerCreateRndCheckRare(hero, false);
    } else if ((u8)fightKind == FIGHT_KIND_ID_MENU_LINK_SINGLE || (u8)fightKind == FIGHT_KIND_ID_MENU_LINK_MULTI) {
        _fightTrainerCreateDeckNormal(trainerDataId, hero, battleId);
        _fightTrainerCreateRndCheckRare(hero, false);
        if (maxLevel > LINK_BATTLE_LEVEL_THRESHOLD) {
            for (slot = 0; slot < FIGHT_TRAINER_FIGHT_POKEMON_NUM; ++slot) {
                Pokemon *pokemon = heroBiosGetPokemonPtr(hero, slot);
                if (pokemon != NULL) {
                    pokemon_SetLevel(pokemon, maxLevel);
                    u32 exp = pokemonGetLevelToExp(pokemon, maxLevel);
                    pokemon_SetExp(pokemon, exp);
                    pokemonResetBasisStatus(pokemon);
                }
            }
        }
    } else {
        _fightTrainerCreateDeckNormal(trainerDataId, hero, battleId);
        _fightTrainerCreateRndCheckRare(hero, false);
    }

    if ((u8)fightKind == FIGHT_KIND_ID_BATTLE_DISK || (u8)fightKind == FIGHT_KIND_ID_VIRTUAL_TUTORIAL) {
        u16 diskId = fightEncountDataBiosGetDiskId(fightEncountDataBiosGetPtr(battleId));
        for (u8 itemSlot = 0; itemSlot < DECK_DATA_VIRTUAL_ITEM_COUNT; ++itemSlot) {
            itemId = deckDataVirtualDB_GetItemID(diskId, itemSlot);
            if (itemId != ITEM_NONE) {
                u8 num = deckDataVirtualDB_GetItemNum(diskId, itemSlot);
                if (num != 0 && heroItemAddItemDataId(hero, itemId, num, -1) < 0) {
                    break;
                }
            }
        }
    } else {
        for (slot = 0; slot < TRAINER_ITEM_SLOT_COUNT; ++slot) {
            itemId = fightTrainerDB_GetTemotiItemDataId(trainerDataId, slot);
            if (itemId != ITEM_NONE && heroItemAddItemDataId(hero, itemId, 1, -1) < 0) {
                break;
            }
        }
    }

    heroSetStatus(hero, HERO_STATUS_BADGE_01, 0);
    heroSetStatus(hero, HERO_STATUS_BADGE_02, 0);
    heroSetStatus(hero, HERO_STATUS_BADGE_03, 0);
    heroSetStatus(hero, HERO_STATUS_BADGE_04, 0);
    heroSetStatus(hero, HERO_STATUS_BADGE_05, 0);
    heroSetStatus(hero, HERO_STATUS_BADGE_06, 0);
    heroSetStatus(hero, HERO_STATUS_BADGE_07, 0);
    heroSetStatus(hero, HERO_STATUS_BADGE_08, 0);
}

void _fightTrainerCreateRndCheckRare(Hero *hero, bool rare)
{
    u8 slot;
    Pokemon *party[FIGHT_TRAINER_FIGHT_POKEMON_NUM];
    u16 retries = TRAINER_RND_RETRY_LIMIT;
    for (slot = 0; slot < FIGHT_TRAINER_FIGHT_POKEMON_NUM; ++slot) {
        party[slot] = NULL;
    }

    u32 trainerRnd = heroGetStatus(hero, HERO_STATUS_TRAINER_RND, 0);
    while (true) {
        bool mismatch = false;
        for (slot = 0; slot < FIGHT_TRAINER_FIGHT_POKEMON_NUM; ++slot) {
            party[slot] = heroBiosGetPokemonPtr(hero, slot);
            if (party[slot] != NULL && pokemon_GetPokemonDataId(party[slot]) != POKEMON_DATA_ID_NONE) {
                u32 rnd = pokemon_GetRnd(party[slot]);
                if (rnd != 0 && pokemonCheckRareRnd(trainerRnd, rnd) != rare) {
                    mismatch = true;
                    break;
                }
            }
        }
        if (!mismatch) {
            break;
        }
        trainerRnd = heroCreateRnd();
        if (--retries == 0) {
            trainerRnd = heroGetStatus(NULL, HERO_STATUS_TRAINER_RND, 0);
            break;
        }
    }

    heroSetStatus(hero, HERO_STATUS_TRAINER_RND, trainerRnd);
    for (slot = 0; slot < FIGHT_TRAINER_FIGHT_POKEMON_NUM; ++slot) {
        party[slot] = heroBiosGetPokemonPtr(hero, slot);
        if (party[slot] != NULL) {
            pokemon_SetCatchTrainerRnd(party[slot], trainerRnd);
        }
    }
}

bool _fightTrainerCreateDeckPokemon(Hero *hero, u16 pokemonDataId, u16 darkPokemonId,
                                    u16 ballId, Pokemon *pokemon, u8 slot, u16 battleId)
{
    FIGHT_ENCOUNT *encount;
    DarkPokemon *darkPokemon;
    DeckDarkPokemon *deck;
    DarkPokemon *addedPokemon;
    u32 fightMode;
    u8 addMode;
    u8 addPlace;
    u8 addId;
    u8 swapMode;
    u16 swapDeck;
    darkPokemon = darkPokemonGetDarkPokemon(darkPokemonId);
    encount = fightEncountGetStrObj();
    fightMode = encount->getFightMode();
    addMode = encount->getAddMode();
    addPlace = encount->getAddPlace();
    addId = encount->getAddID();
    swapMode = encount->getSwapMode();
    swapDeck = encount->getSwapDeckNO();

    if (darkPokemon != NULL && darkPokemon->getStatus() >= DARK_POKEMON_STATUS_ESCAPED) {
        if (fightMode == FIGHT_MODE_SKIP_USED_SHADOW) {
            return true;
        }
        if (swapMode == FIGHT_ENCOUNT_SWAP_MODE_POKEMON) {
            u32 swapTrainerId = (u16)swapDeck;
            if (swapTrainerId == 0) {
                return true;
            }
            pokemonDataId = fightTrainerDB_GetTemotiPokemonId(swapTrainerId, slot);
            darkPokemonId = DeckTrainer::getDeckTrainerObj((u16)swapTrainerId)->getDarkPokemonDataID(0);
        }
    }

    if (addMode == FIGHT_ENCOUNT_ADD_MODE_UNK_1 && addPlace == slot) {
        deck = DeckDarkPokemon::getDeckDarkPokemonObj(addId);
        addedPokemon = darkPokemonGetDarkPokemon(addId);
        pokemonDataId = deck->getDeckPokemonID();
        darkPokemonId = addedPokemon->getDarkPokemonID();
    } else if (addMode == FIGHT_ENCOUNT_ADD_MODE_UNK_2 && addPlace == slot) {
        deck = DeckDarkPokemon::getDeckDarkPokemonObj(addId);
        addedPokemon = darkPokemonGetDarkPokemon(addId);
        pokemonDataId = deck->getDeckPokemonID();
        darkPokemonId = addedPokemon->getDarkPokemonID();
    }

    if (!fightTrainerCreateFightTrainerPokemonDataIdToPokemon(pokemonDataId, pokemon, heroGetStatus(hero, HERO_STATUS_TRAINER_RND, 0), darkPokemonId, battleId)) {
        return false;
    }
    deckCreate(pokemonDataId, getDeckPokemonObj(pokemonDataId)->getPokemonID(), pokemon);
    pokemon_SetFightTrainerPokemonDataId(pokemon, pokemonDataId);
    return heroCatchPokemon(hero, pokemon, 0, ballId, false) >= 0;
}

void _fightTrainerCreateDeckNormal(u16 trainerDataId, Hero *hero, u16 battleId)
{
    u8 scanSlot, slot;
    u16 pokemonDataId;
    u16 darkPokemonId;
    Pokemon pokemon;
    bool swapParty = false;
    FIGHT_ENCOUNT *encount = fightEncountGetStrObj();
    u8 swapMode = encount->getSwapMode();
    u16 swapDeck = encount->getSwapDeckNO();

    for (scanSlot = 0; scanSlot < FIGHT_TRAINER_FIGHT_POKEMON_NUM; ++scanSlot) {
        pokemonDataId = fightTrainerDB_GetTemotiPokemonId(trainerDataId, scanSlot);
        darkPokemonId = DeckTrainer::getDeckTrainerObj(trainerDataId)->getDarkPokemonDataID(scanSlot);
        DarkPokemon *darkPokemon = darkPokemonGetDarkPokemon(darkPokemonId);
        if (darkPokemon != NULL && darkPokemon->getStatus() >= DARK_POKEMON_STATUS_ESCAPED) {
            swapParty = true;
            break;
        }
    }

    u16 ballId;
    slot = 0;
    while (true) {
        if (swapMode == FIGHT_ENCOUNT_SWAP_MODE_DECK && swapParty == true) {
            const u32 swapTrainerId = swapDeck;
            pokemonDataId = fightTrainerDB_GetTemotiPokemonId(swapTrainerId, slot);
            darkPokemonId = DeckTrainer::getDeckTrainerObj(swapTrainerId)->getDarkPokemonDataID(slot);
        } else {
            pokemonDataId = fightTrainerDB_GetTemotiPokemonId(trainerDataId, slot);
            darkPokemonId = DeckTrainer::getDeckTrainerObj(trainerDataId)->getDarkPokemonDataID(slot);
        }
        ballId = fightTrainerPokemonDB_GetItemBallId(pokemonDataId);
        if (!_fightTrainerCreateDeckPokemon(hero, pokemonDataId, darkPokemonId, ballId, &pokemon, slot, battleId)) {
            break;
        }
        ++slot;
    }
}

static const u8 POKE_SPOT_SPECIES_COUNT = 3;
static const int WILD_ITEM_ROLL_RANGE = 100;
static const u8 WILD_COMMON_ITEM_ROLL = 45;
static const u8 WILD_RARE_ITEM_ROLL = 95;
static const u8 BINGO_IV = 16;

void _fightTrainerCreateDeckWildPoke(u16 trainerDataId, Hero *hero)
{
    Pokemon pokemon;
    u16 levelRoll;
    u8 speciesIndex;
    u16 pokemonDataId;
    u32 pokemonRnd;
    u16 species;
    u16 floorId;
    u8 itemRoll;
    u32 spotIndex;
    u8 maxLevel;
    u8 minLevel;
    itemRoll = (u16)HSD_Rand() % WILD_ITEM_ROLL_RANGE;
    floorId = fightFloor_GetFightFloorDataId(NULL);
    u32 trainerRnd = heroGetStatus(NULL, HERO_STATUS_TRAINER_RND, 0);
    heroBiosSetRnd(hero, trainerRnd);
    u32 spotFloorId = floorId;

    switch (spotFloorId) {
    case FIGHT_FLOOR_DATA_ID_POKE_SPOT_ROCK:
        spotIndex = ESABA_FIRST_SPOT_INDEX;
        break;
    case FIGHT_FLOOR_DATA_ID_POKE_SPOT_OASIS:
        spotIndex = ESABA_SECOND_SPOT_INDEX;
        break;
    case FIGHT_FLOOR_DATA_ID_POKE_SPOT_CAVE:
        spotIndex = ESABA_THIRD_SPOT_INDEX;
        break;
    }
    species = esabaGetPokemonID(spotIndex);
    pokemonRnd = esabaGetPokemonRnd(spotIndex);
    if (species == POKEMON_DATA_ID_NONE) {
        switch (spotFloorId) {
        case FIGHT_FLOOR_DATA_ID_POKE_SPOT_ROCK:
            species = POKEMON_DATA_ID_SANDSHREW;
            break;
        case FIGHT_FLOOR_DATA_ID_POKE_SPOT_OASIS:
            species = POKEMON_DATA_ID_HOPPIP;
            break;
        case FIGHT_FLOOR_DATA_ID_POKE_SPOT_CAVE:
            species = POKEMON_DATA_ID_GEODUDE;
            break;
        }
    }

    for (u8 slot = 0; slot < POKE_SPOT_SPECIES_COUNT; ++slot) {
        if (species == _esabaGetPokemonSpecies(spotIndex, slot)) {
            speciesIndex = slot;
            break;
        }
    }
    maxLevel = _esabaGetSpotMaxLevel(spotIndex, speciesIndex);
    minLevel = _esabaGetSpotMinLevel(spotIndex, speciesIndex);
    levelRoll = HSD_Rand();
    u8 level = minLevel + levelRoll % (maxLevel - minLevel + 1);
    pokemonDataId = fightTrainerDB_GetTemotiPokemonId(trainerDataId, 0);
    u16 darkPokemonId = DeckTrainer::getDeckTrainerObj(trainerDataId)->getDarkPokemonDataID(0);
    pokemonCreate(&pokemon, species, level,
                  gamedataGetStatus(NULL, GAMEDATA_STATUS_ATTEST));
    if (pokemonRnd != 0) {
        pokemon.setRnd(pokemonRnd);
        pokemonResetBasisStatus(&pokemon);
    }

    u16 commonItem = pokemonDB_GetItemDataId(species, POKEMON_HELD_ITEM_COMMON);
    u16 rareItem = pokemonDB_GetItemDataId(species, POKEMON_HELD_ITEM_RARE);
    if (commonItem == rareItem) {
        pokemon.setItemDataId(commonItem);
    } else if (itemRoll >= WILD_COMMON_ITEM_ROLL) {
        if (itemRoll < WILD_RARE_ITEM_ROLL) {
            pokemon.setItemDataId(commonItem);
        } else {
            pokemon.setItemDataId(rareItem);
        }
    }
    deckCreate(pokemonDataId, species, &pokemon);
    pokemon_SetFightTrainerPokemonDataId(&pokemon, pokemonDataId);
    heroCatchPokemon(hero, &pokemon, 0, POKEMON_CATCH_BALL_NONE, false);
}


void _fightTrainerCreateDeckVirtual(u16 trainerDataId, Hero *hero, u16 battleId)
{
    u32 deckId;
    Pokemon pokemon;
    u8 slot;
    u16 pokemonDataId;
    u16 darkPokemonId;
    u16 ballId;
    u16 diskId;
    FightEncountRecord *encount;

    if (battleId == FIGHT_ENCOUNT_USE_CURRENT) {
        battleId = fightGetFightEncountDataId();
    }
    encount = fightEncountDataBiosGetPtr(battleId);
    diskId = fightEncountDataBiosGetDiskId(encount);
    if (_fightTrainerGetHeroKind(trainerDataId) == FIGHT_TRAINER_HERO_KIND_GC) {
        deckId = deckDataVirtualDB_GetAllyDeck(diskId);
        fightEncountDataBiosSetFightTrainerDataId(encount, FIGHT_ENCOUNT_SOLO_TRAINER_SLOT_HOST, deckId);
    } else {
        deckId = deckDataVirtualDB_GetEnemyDeck(diskId);
        fightEncountDataBiosSetFightTrainerDataId(encount, FIGHT_ENCOUNT_SOLO_TRAINER_SLOT_OPPONENT, deckId);
    }
    fightEncountDataBiosSetPokemon(encount, deckDataVirtualDB_GetPokemonNum(diskId));

    u16 selectedTrainerId = deckId;
    slot = 0;
    while (true) {
        pokemonDataId = fightTrainerDB_GetTemotiPokemonId(selectedTrainerId, slot);
        darkPokemonId = DeckTrainer::getDeckTrainerObj(selectedTrainerId)->getDarkPokemonDataID(slot);
        ballId = fightTrainerPokemonDB_GetItemBallId(pokemonDataId);
        if (!_fightTrainerCreateDeckPokemon(hero, pokemonDataId, darkPokemonId, ballId, &pokemon, slot, battleId)) {
            break;
        }
        ++slot;
    }
}


void _fightTrainerCreateDeckBingo(u16 trainerDataId, Hero *hero)
{
    u8 index;
    u8 panelIndex;
    u8 level;
    u8 ability;
    u16 species;
    u16 move;
    u8 sex;
    u8 nature;
    u16 correction;
    u16 pokemonDataId;
    u32 trainerRnd;
    BINGO_DATA_dd_ *sheet;
    Pokemon pokemon;
    u32 correctionKind;
    u32 correctionValue;
    u32 pokemonRnd;
    pokemonDataId = fightTrainerDB_GetTemotiPokemonId(trainerDataId, 0);
    trainerRnd = heroGetStatus(hero, HERO_STATUS_TRAINER_RND, 0);
    u16 ivFields[DECK_POKEMON_STAT_COUNT] = {
        /* HP */ POKEMON_STATUS_FIELD_HP_IV,
        /* Attack */ POKEMON_STATUS_FIELD_ATTACK_IV,
        /* Defense */ POKEMON_STATUS_FIELD_DEFENSE_IV,
        /* Sp. Attack */ POKEMON_STATUS_FIELD_SP_ATTACK_IV,
        /* Sp. Defense */ POKEMON_STATUS_FIELD_SP_DEFENSE_IV,
        /* Speed */ POKEMON_STATUS_FIELD_SPEED_IV
    };
    u16 correctionFields[BINGO_CORRECTION_KIND_COUNT] = {
        /* No correction */ 0,
        /* HP */ POKEMON_STATUS_FIELD_HP_EFFORT,
        /* Attack */ POKEMON_STATUS_FIELD_ATTACK_EFFORT,
        /* Defense */ POKEMON_STATUS_FIELD_DEFENSE_EFFORT,
        /* Sp. Attack */ POKEMON_STATUS_FIELD_SP_ATTACK_EFFORT,
        /* Sp. Defense */ POKEMON_STATUS_FIELD_SP_DEFENSE_EFFORT,
        /* Speed */ POKEMON_STATUS_FIELD_SPEED_EFFORT
    };
    sheet = bingo_bios::getStaticSheet();
    if (sheet == NULL) {
        return;
    }
    panelIndex = trainerDataId == MENU_CB_TRAINER_DEFAULT_PLAYER
                              ? bingo_bios::getStaticIdx(BINGO_SIDE_INDEX_PLAYER)
                              : bingo_bios::getStaticIdx(BINGO_SIDE_INDEX_OPPONENT);
    level = sheet->level;
    species = sheet->panels[panelIndex].species;
    sex = sheet->panels[panelIndex].sex;
    nature = sheet->panels[panelIndex].nature;
    move = sheet->panels[panelIndex].move;
    ability = sheet->panels[panelIndex].ability;
    correction = sheet->panels[panelIndex].correction;
    correctionKind = bingo_bios::getPanelHoseiKind(sheet, panelIndex);
    correctionValue = bingo_bios::getPanelHoseiVal(sheet, panelIndex);

    pokemonCreate(&pokemon, species, level, gamedataGetStatus(NULL, GAMEDATA_STATUS_ATTEST));
    pokemonSetTokuseiFlag(&pokemon, (bool)ability);
    pokemonRnd = pokemonCreateRndFit(&pokemon, sex, nature, POKEMON_RARE_FIT_ORDINARY, trainerRnd);
    pokemon_SetRnd(&pokemon, pokemonRnd);
    for (index = 0; index < POKEMON_WAZA_COUNT; ++index) {
        pokemonWazaInit(&pokemon, index);
    }
    pokemonWazaCreate(&pokemon, 0, move);
    if (correction != 0) {
        pokemonSetStatus(&pokemon, 0, correctionFields[(u8)correctionKind], 0, correctionValue & BINGO_HOSEI_VALUE_MASK);
    }
    for (index = DECK_POKEMON_STAT_HP; index < DECK_POKEMON_STAT_COUNT; ++index) {
        pokemonSetStatus(&pokemon, 0, ivFields[index], 0, BINGO_IV);
    }
    pokemonResetBasisStatus(&pokemon);
    deckCreate(pokemonDataId, species, &pokemon);
    pokemon_SetFightTrainerPokemonDataId(&pokemon, pokemonDataId);
    if (heroCatchPokemon(hero, &pokemon, 0, ITEM_MASTER_BALL, false) < 0) {
        return;
    }
}

void _fightTrainer_GetUnderTakerDarkPoke(u8 *candidates, u8 candidateCount, u8 partySlot,
                                          Hero *hero, u8 requestedCount, u16 battleId);
void _fightTrainer_SortUnderTakerDarkPoke(u8 *list, u8 count);
u8 _fightTrainer_GetListUnderTakerDarkPoke(u8 *list);

static const u32 FIGHT_STORY_TRAINER_DATA_ID_BASE =
    FIGHT_DECK_GRP_ID_STORY << FIGHT_TRAINER_DATA_ID_DECK_GRP_SHIFT;

enum MirorBStoryDeckGroup {
    MIROR_B_STORY_DECK_GROUP_FIRST,
    MIROR_B_STORY_DECK_GROUP_SECOND,
    MIROR_B_STORY_DECK_GROUP_THIRD
};

enum UnderTakerStoryTrainerId {
    UNDERTAKER_STORY_TRAINER_FIRST_A = 2,
    UNDERTAKER_STORY_TRAINER_FIRST_B,
    UNDERTAKER_STORY_TRAINER_SECOND_A,
    UNDERTAKER_STORY_TRAINER_SECOND_B,
    UNDERTAKER_STORY_TRAINER_THIRD_A,
    UNDERTAKER_STORY_TRAINER_THIRD_B
};

static const u8 UNDERTAKER_TWO_SHADOW_MINIMUM = 7;
static const int UNDERTAKER_MAX_SHADOW_POKEMON = 2;
static const int UNDERTAKER_SHADOW_SLOT_BIAS = 2;
static const int UNDERTAKER_SHADOW_SELECTION_PASS_LIMIT = 100;
static const int UNDERTAKER_SHADOW_ROLL_RANGE = 100;
static const f32 UNDERTAKER_SHADOW_INITIAL_THRESHOLD = 80.0f;
static const f32 UNDERTAKER_SHADOW_FALLOFF_SCALE = 20.0f;

void _fightTrainerCreateDeckUnderTakerInColosseum(u16, Hero *hero, u16 battleId)
{
    u32 selectedTrainer;
    if (fightFloor_GetFightFloorDataId(NULL) == FIGHT_FLOOR_DATA_ID_PYRITE_COLOSSEUM) {
        switch (fightColosseumTrainerIndex) {
        case FIGHT_COLOSSEUM_TRAINER_INDEX_FIRST:
            selectedTrainer = FIGHT_COLOSSEUM_TRAINER_DATA_ID_BASE | DECK_COLOSSEUM_TRAINER_ID_MIROR_B_PYRITE_1;
            break;
        case FIGHT_COLOSSEUM_TRAINER_INDEX_SECOND:
            selectedTrainer = FIGHT_COLOSSEUM_TRAINER_DATA_ID_BASE | DECK_COLOSSEUM_TRAINER_ID_MIROR_B_PYRITE_2;
            break;
        case FIGHT_COLOSSEUM_TRAINER_INDEX_THIRD:
            selectedTrainer = FIGHT_COLOSSEUM_TRAINER_DATA_ID_BASE | DECK_COLOSSEUM_TRAINER_ID_MIROR_B_PYRITE_3;
            break;
        case FIGHT_COLOSSEUM_TRAINER_INDEX_FOURTH:
            selectedTrainer = FIGHT_COLOSSEUM_TRAINER_DATA_ID_BASE | DECK_COLOSSEUM_TRAINER_ID_MIROR_B_PYRITE_4;
            break;
        }
    } else if (fightFloor_GetFightFloorDataId(NULL) == FIGHT_FLOOR_DATA_ID_REALGAM_TOWER_COLOSSEUM) {
        switch (fightColosseumTrainerIndex) {
        case FIGHT_COLOSSEUM_TRAINER_INDEX_FIRST:
            selectedTrainer = FIGHT_COLOSSEUM_TRAINER_DATA_ID_BASE | DECK_COLOSSEUM_TRAINER_ID_MIROR_B_REALGAM_1;
            break;
        case FIGHT_COLOSSEUM_TRAINER_INDEX_SECOND:
            selectedTrainer = FIGHT_COLOSSEUM_TRAINER_DATA_ID_BASE | DECK_COLOSSEUM_TRAINER_ID_MIROR_B_REALGAM_2;
            break;
        case FIGHT_COLOSSEUM_TRAINER_INDEX_THIRD:
            selectedTrainer = FIGHT_COLOSSEUM_TRAINER_DATA_ID_BASE | DECK_COLOSSEUM_TRAINER_ID_MIROR_B_REALGAM_3;
            break;
        case FIGHT_COLOSSEUM_TRAINER_INDEX_FOURTH:
            selectedTrainer = FIGHT_COLOSSEUM_TRAINER_DATA_ID_BASE | DECK_COLOSSEUM_TRAINER_ID_MIROR_B_REALGAM_4;
            break;
        }
    }

    Pokemon pokemon;
    u8 list[DARK_POKEMON_MAX];
    u16 trainerId = selectedTrainer;
    u8 slot = 0;
    u16 pokemonId;
    u16 darkId;
    u16 ballId;
    while (true) {
        pokemonId = fightTrainerDB_GetTemotiPokemonId(trainerId, slot);
        darkId = DeckTrainer::getDeckTrainerObj(trainerId)->getDarkPokemonDataID(slot);
        ballId = fightTrainerPokemonDB_GetItemBallId(pokemonId);
        if (!_fightTrainerCreateDeckPokemon(hero, pokemonId, darkId, ballId, &pokemon, slot, battleId)) {
            break;
        }
        ++slot;
    }

    fightFreeResource(DECK_RESOURCE_GROUP, DECK_RESOURCE_COLOSSEUM);
    fightReadResource(DECK_RESOURCE_GROUP, DECK_RESOURCE_STORY);
    u8 count = _fightTrainer_GetListUnderTakerDarkPoke(list);
    if (count != 0) {
        _fightTrainer_SortUnderTakerDarkPoke(list, count);
        _fightTrainer_GetUnderTakerDarkPoke(list, count, slot, hero, 1, battleId);
    }
    fightFreeResource(DECK_RESOURCE_GROUP, DECK_RESOURCE_STORY);
    fightReadResource(DECK_RESOURCE_GROUP, DECK_RESOURCE_COLOSSEUM);
}

void _fightTrainerCreateDeckUnderTaker(u16, Hero *hero, u16 battleId)
{
    Pokemon pokemon;
    u8 list[DARK_POKEMON_MAX];
    for (u8 i = 0; i < DARK_POKEMON_MAX; ++i) {
        list[i] = 0;
    }
    u32 selectedTrainer;
    switch (GSflagGet(GSFLAG_MIROR_B_DECK_GROUP)) {
    case MIROR_B_STORY_DECK_GROUP_FIRST:
        switch ((u16)HSD_Rand() % 2) {
        case 0: selectedTrainer = FIGHT_STORY_TRAINER_DATA_ID_BASE | UNDERTAKER_STORY_TRAINER_FIRST_A; break;
        case 1: selectedTrainer = FIGHT_STORY_TRAINER_DATA_ID_BASE | UNDERTAKER_STORY_TRAINER_FIRST_B; break;
        }
        break;
    case MIROR_B_STORY_DECK_GROUP_SECOND:
        switch ((u16)HSD_Rand() % 2) {
        case 0: selectedTrainer = FIGHT_STORY_TRAINER_DATA_ID_BASE | UNDERTAKER_STORY_TRAINER_SECOND_A; break;
        case 1: selectedTrainer = FIGHT_STORY_TRAINER_DATA_ID_BASE | UNDERTAKER_STORY_TRAINER_SECOND_B; break;
        }
        break;
    case MIROR_B_STORY_DECK_GROUP_THIRD:
        switch ((u16)HSD_Rand() % 2) {
        case 0: selectedTrainer = FIGHT_STORY_TRAINER_DATA_ID_BASE | UNDERTAKER_STORY_TRAINER_THIRD_A; break;
        case 1: selectedTrainer = FIGHT_STORY_TRAINER_DATA_ID_BASE | UNDERTAKER_STORY_TRAINER_THIRD_B; break;
        }
        break;
    }

    u16 trainerId = selectedTrainer;
    u8 slot = 0;
    u16 pokemonId;
    u16 darkId;
    u16 ballId;
    while (true) {
        pokemonId = fightTrainerDB_GetTemotiPokemonId(trainerId, slot);
        darkId = DeckTrainer::getDeckTrainerObj(trainerId)->getDarkPokemonDataID(slot);
        ballId = fightTrainerPokemonDB_GetItemBallId(pokemonId);
        if (!_fightTrainerCreateDeckPokemon(hero, pokemonId, darkId, ballId, &pokemon, slot, battleId)) {
            break;
        }
        ++slot;
    }

    u8 count = _fightTrainer_GetListUnderTakerDarkPoke(list);
    if (count != 0) {
        _fightTrainer_SortUnderTakerDarkPoke(list, count);
        u8 requestedCount;
        if (count >= UNDERTAKER_TWO_SHADOW_MINIMUM) {
            requestedCount = UNDERTAKER_MAX_SHADOW_POKEMON;
        } else {
            requestedCount = 1;
        }
        _fightTrainer_GetUnderTakerDarkPoke(list, count, slot, hero, requestedCount, battleId);
    }
}

void _fightTrainer_GetUnderTakerDarkPoke(u8 *candidates, u8 candidateCount, u8 partySlot,
                                          Hero *hero, u8 requestedCount, u16 battleId)
{
    u8 selectedIds[UNDERTAKER_MAX_SHADOW_POKEMON] = {0, 0};
    Pokemon pokemon;
    const u8 firstSlot = partySlot;
    u8 candidateIndex;
    DeckDarkPokemon *deckShadow;
    DarkPokemon *savedShadow;
    u8 selectionPass;
    f32 falloffPerPass, threshold, falloff;
    falloff = 0.0f;
    falloffPerPass = UNDERTAKER_SHADOW_FALLOFF_SCALE / candidateCount;
    selectionPass = 0;
    do {
        falloff += falloffPerPass;
        ++selectionPass;
        threshold = UNDERTAKER_SHADOW_INITIAL_THRESHOLD - falloff;
        for (candidateIndex = 0; candidateIndex < candidateCount; ++candidateIndex) {
            if (threshold < (u16)HSD_Rand() % UNDERTAKER_SHADOW_ROLL_RANGE) {
                deckShadow = DeckDarkPokemon::getDeckDarkPokemonObj(candidates[candidateIndex]);
                savedShadow = darkPokemonGetDarkPokemon(candidates[candidateIndex]);
                if (selectedIds[0] != candidates[candidateIndex] && selectedIds[1] != candidates[candidateIndex]) {
                    u16 ballId = fightTrainerPokemonDB_GetItemBallId(deckShadow->getDeckPokemonID());
                    if (!_fightTrainerCreateDeckPokemon(hero, deckShadow->getDeckPokemonID(), savedShadow->getDarkPokemonID(), ballId, &pokemon, partySlot, battleId)) {
                        break;
                    }
                    selectedIds[partySlot++ - firstSlot] = candidates[candidateIndex];
                    if (partySlot >= requestedCount + UNDERTAKER_SHADOW_SLOT_BIAS) {
                        break;
                    }
                }
            }
        }
    } while (partySlot < firstSlot + requestedCount && candidateCount >= requestedCount && selectionPass <= UNDERTAKER_SHADOW_SELECTION_PASS_LIMIT);
}

void _fightTrainer_SortUnderTakerDarkPoke(u8 *list, u8 count)
{
    u8 j;
    for (u8 i = 0; i < count - 1; ++i) {
        for (j = i + 1; j < count; ++j) {
            u8 firstWorth = DeckDarkPokemon::getDeckDarkPokemonObj(list[i])->getWorth();
            u8 secondWorth = DeckDarkPokemon::getDeckDarkPokemonObj(list[j])->getWorth();
            u32 firstEscapeTime = darkPokemonGetDarkPokemon(list[i])->getEscapeTime();
            u32 secondEscapeTime = darkPokemonGetDarkPokemon(list[j])->getEscapeTime();
            u8 firstSortKey = (firstWorth << 16) || firstEscapeTime;
            u8 secondSortKey = (secondWorth << 16) || secondEscapeTime;
            if (firstSortKey > secondSortKey) {
                u8 first = list[i];
                list[i] = list[j];
                list[j] = first;
            }
        }
    }
}

u8 _fightTrainer_GetListUnderTakerDarkPoke(u8 *list)
{
    u8 count = 0;
    for (u8 id = 0; id < DARK_POKEMON_MAX; ++id) {
        DarkPokemon *dark;
        DeckDarkPokemon *deck = DeckDarkPokemon::getDeckDarkPokemonObj(id);
        dark = darkPokemonGetDarkPokemon(id);
        if (dark->getStatus() == DARK_POKEMON_STATUS_ESCAPED &&
            dark->getSnatchFromWho() == DARK_POKEMON_SNATCH_NONE &&
            deck->getWorth() != 0 && deck->getDeckPokemonID() != 0) {
            list[count++] = id;
        }
    }
    return count;
}

static inline u32 fitDeckPokemonPersonality(Pokemon *pokemon, s8 sex, s8 nature, u32 trainerSeed)
{
    return pokemonCreateRndFit(pokemon, sex, nature, POKEMON_RARE_FIT_ORDINARY, trainerSeed);
}

u8 fightTrainerCreateFightTrainerPokemonDataIdToPokemon(u16 pokemonDataId, Pokemon *pokemon,
                                                        u32 trainerRnd, u16 darkPokemonId, u16 battleId)
{
    DeckPokemonStatusFields ivFields = deckPokemonIVFields();
    DeckPokemonStatusFields effortFields = deckPokemonEffortFields();
    u8 ivs[DECK_POKEMON_STAT_COUNT];
    u8 effort[DECK_POKEMON_STAT_COUNT];
    u16 moves[POKEMON_WAZA_COUNT];
    u8 stat;
    DeckPokemon *deckPokemon = getDeckPokemonObj(pokemonDataId);
    u8 reuseDarkValues = 0;
    Hero *player = static_cast<Hero *>(savedataGetStatus(0, SAVE_DATA_HERO));

    if (battleId == FIGHT_ENCOUNT_USE_CURRENT) {
        battleId = fightGetFightEncountDataId();
    }
    u32 fightKind = fightEncountDataBiosGetFightKind(fightEncountDataBiosGetPtr(battleId));
    u16 species = deckPokemon->getPokemonID();
    if (species == POKEMON_DATA_ID_NONE) {
        return 0;
    }

    u8 randomize = deckPokemon->getRandomSetting() != 0;
    const int level = deckPokemon->getLevel();
    u16 friendship = deckPokemon->getFriendLevel();
    u8 sex = deckPokemon->getSex();
    u8 nature = deckPokemon->getSeikakuID();
    u8 ability = deckPokemon->getTokuseiFlag();
    u16 heldItem = deckPokemon->getHoldItem();
    u8 comboPartnerAll = deckPokemon->getComboPartnerAll();
    for (stat = DECK_POKEMON_STAT_HP; stat < DECK_POKEMON_STAT_COUNT; ++stat) {
        ivs[stat] = deckPokemon->getStatusRnd(stat);
    }
    for (stat = DECK_POKEMON_STAT_HP; stat < DECK_POKEMON_STAT_COUNT; ++stat) {
        effort[stat] = deckPokemon->getStatusEffort(stat);
    }
    for (u8 slot = 0; slot < POKEMON_WAZA_COUNT; ++slot) {
        moves[slot] = deckPokemon->getWazaID(slot);
    }
    pokemonCreate(pokemon, species, level, gamedataGetStatus(0, GAMEDATA_STATUS_ATTEST));

    DarkPokemon *darkPokemon = darkPokemonGetDarkPokemon(darkPokemonId);
    if (darkPokemon != 0) {
        u32 catchFloorId = darkPokemon->getCatchFloorId();
        if (darkPokemonBiosGetFightFlag(darkPokemonId) == 1 &&
            catchFloorId != FLOOR_ID_DARK_POKEMON_CAPTURE) {
            reuseDarkValues = 1;
        } else {
            reuseDarkValues = 0;
        }
    }
    const u32 trainerSeed = heroBiosGetRnd(player);
    if (darkPokemonId != 0 && reuseDarkValues == 1) {
        const u16 *ivFieldIds = ivFields.field;
        for (stat = DECK_POKEMON_STAT_HP; stat < DECK_POKEMON_STAT_COUNT; ++stat) {
            pokemonSetStatus(pokemon, 0, ivFieldIds[stat], 0, (u16)(s8)darkPokemonBiosGetStatusRnd(darkPokemonId, stat));
        }
        pokemon_SetRnd(pokemon, darkPokemonBiosGetRnd(darkPokemonId));
    }

    if (darkPokemonId == 0) {
        pokemon_SetFriend(pokemon, friendship);
        if (randomize == 0) {
            pokemon_SetRnd(pokemon, fitDeckPokemonPersonality(pokemon, sex, nature, trainerSeed));
            pokemonSetTokuseiFlag(pokemon, (bool)ability);
            for (stat = DECK_POKEMON_STAT_HP; stat < DECK_POKEMON_STAT_COUNT; ++stat) {
                pokemonSetStatus(pokemon, 0, ivFields.field[stat], 0, ivs[stat]);
            }
            for (stat = DECK_POKEMON_STAT_HP; stat < DECK_POKEMON_STAT_COUNT; ++stat) {
                pokemonSetStatus(pokemon, 0, effortFields.field[stat], 0, effort[stat]);
            }
        }
        if (randomize == 1) {
            pokemon_SetRnd(pokemon, fitDeckPokemonPersonality(pokemon, POKEMON_SEX_FIT_ANY, POKEMON_NATURE_FIT_ANY, trainerSeed));
            for (stat = DECK_POKEMON_STAT_HP; stat < DECK_POKEMON_STAT_COUNT; ++stat) {
                effort[stat] = 0;
            }

            bool accepted;
            const u16 effortTolerance = 20;
            const u16 maxEffortRetries = 100;
            u16 totalEffort;
            u16 retries = 0;
            while (true) {
                totalEffort = 0;
                for (stat = DECK_POKEMON_STAT_HP; stat < DECK_POKEMON_STAT_COUNT; ++stat) {
                    u16 roll = HSD_Rand();
                    effort[stat] += (u8)(roll % (UCHAR_MAX + 1));
                    totalEffort += effort[stat];
                }
                if ((u8)fightKind == FIGHT_KIND_ID_VS_DISTINCT_TRAINERS || (u8)fightKind == FIGHT_KIND_ID_VS_FIGHT) {
                    if (totalEffort == POKEMON_TOTAL_EFFORT_LIMIT) {
                        goto applyEffort;
                    }
                    if (totalEffort > POKEMON_TOTAL_EFFORT_LIMIT - effortTolerance &&
                        totalEffort < POKEMON_TOTAL_EFFORT_LIMIT + effortTolerance) {
                        accepted = false;
                        break;
                    }
                } else {
                    if (totalEffort <= POKEMON_TOTAL_EFFORT_LIMIT) {
                        goto applyEffort;
                    }
                }
                if (totalEffort > POKEMON_TOTAL_EFFORT_LIMIT && retries < maxEffortRetries) {
                    for (stat = DECK_POKEMON_STAT_HP; stat < DECK_POKEMON_STAT_COUNT; ++stat) {
                        effort[stat] = 0;
                    }
                }
                if (retries++ >= maxEffortRetries) {
                    accepted = false;
                    break;
                }
            }
            if (!accepted) {
                while (true) {
                    for (stat = DECK_POKEMON_STAT_HP; stat < DECK_POKEMON_STAT_COUNT; ++stat) {
                        if ((u8)fightKind == FIGHT_KIND_ID_VS_DISTINCT_TRAINERS || (u8)fightKind == FIGHT_KIND_ID_VS_FIGHT) {
                            if (totalEffort < POKEMON_TOTAL_EFFORT_LIMIT && effort[stat] < UCHAR_MAX) {
                                ++effort[stat];
                                ++totalEffort;
                            } else if (totalEffort > POKEMON_TOTAL_EFFORT_LIMIT && effort[stat] != 0) {
                                --effort[stat];
                                --totalEffort;
                            }
                            if (totalEffort == POKEMON_TOTAL_EFFORT_LIMIT) {
                                goto applyEffort;
                            }
                        } else {
                            if (effort[stat] != 0) {
                                --effort[stat];
                                --totalEffort;
                            }
                            if (totalEffort <= POKEMON_TOTAL_EFFORT_LIMIT) {
                                goto applyEffort;
                            }
                        }
                    }
                }
            }
        applyEffort:
            for (stat = DECK_POKEMON_STAT_HP; stat < DECK_POKEMON_STAT_COUNT; ++stat) {
                pokemonSetStatus(pokemon, 0, effortFields.field[stat], 0, effort[stat]);
            }
        }
    }

    pokemon_SetComboPartnerAll(pokemon, comboPartnerAll);
    pokemonDoItemSoubi(pokemon, heldItem, 1);
    for (u8 slot = 0; slot < POKEMON_WAZA_COUNT; ++slot) {
        if (moves[slot] == WAZA_DATA_ID_NONE &&
            wazaCheckDarkWaza(moves[slot]) == 1 &&
            moves[slot] == WAZA_DATA_ID_SHADOW_SPECIAL &&
            moves[slot] == WAZA_DATA_ID_NORMAL_END) {
            pokemonWazaInit(pokemon, slot);
        } else {
            pokemonWazaCreate(pokemon, slot, moves[slot]);
        }
    }
    if (darkPokemonId != 0) {
        pokemonSetDarkPokemonStatus(pokemon, darkPokemonId);
        if (reuseDarkValues == 0) {
            const u32 rnd = fitDeckPokemonPersonality(pokemon, POKEMON_SEX_FIT_ANY, POKEMON_NATURE_FIT_ANY, trainerSeed);
            darkPokemonBiosSetRnd(darkPokemonId, rnd);
            pokemon_SetRnd(pokemon, rnd);
            if (darkPokemon != 0) {
                darkPokemon->setRnd(rnd);
            }
            for (stat = DECK_POKEMON_STAT_HP; stat < DECK_POKEMON_STAT_COUNT; ++stat) {
                u16 iv = pokemonGetStatus(pokemon, 0, ivFields.field[stat], 0);
                darkPokemonBiosSetStatusRnd(darkPokemonId, stat, iv);
            }
        }
    }
    pokemonResetBasisStatus(pokemon);
    return 1;
}
