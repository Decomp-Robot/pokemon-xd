#include <fightAction.h>
#include <fightFloor.h>
#include <fightItem.h>
#include <fightPokemon.h>
#include <fightSeq.h>
#include <fightTarget.h>
#include <fightTrainer.h>
#include <fightTrainerAi.h>
#include <fightTrainerDB.h>
#include <itemData.h>
#include <itemUse2Pokemon.h>
#include <Pokemon.h>
#include <pokemonDB.h>

static u8 _fightTrainerAiSelectFightActionItemSubCheckUseItem(FIGHT_TRAINER *trainer,
                                                              FightOutPokemon *pokemon,
                                                              u16 itemDataId);

s32 fightTrainerAiSelectFightActionItem(FIGHT_TRAINER *trainer, FightOutPokemon *pokemon,
                                        u16 fightType)
{
    FightOutPokemon *fightOutPokemonAry[FIGHT_OUT_POKEMON_COUNT];
    u16 itemDataIdAry[FIGHT_TRAINER_TEMOTI_ITEM_MAX];
    s32 scoreAry[FIGHT_TRAINER_TEMOTI_ITEM_MAX];
    FightPokemon *fightPokemonAry[FIGHT_AI_FIGHT_POKEMON_MAX];
    u16 fightOutPokemonNum;
    u16 fightPokemonNum;
    FightOutPokemon *fightOutPokemon;
    u16 index;
    u16 itemIndex;
    u16 itemNum;
    u16 itemDataId;
    u8 allAbiCntTakai;
    u8 itemType;

    fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));
    allAbiCntTakai = 0;

    itemNum = fightTrainerGetTemotiNormalItemDataIdAry(trainer, itemDataIdAry,
                                                       FIGHT_TRAINER_TEMOTI_ITEM_MAX, 1);
    if (itemNum == 0) {
        return 0;
    }

    fightOutPokemonNum = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer,
                                                                        fightOutPokemonAry, 1, 1);
    fightPokemonNum = fightFloorGetFightTrainerFightPokemonPtrAry(0, trainer,
                                                                  fightPokemonAry, 1, 1);

    for (index = 0; index < fightOutPokemonNum; index++) {
        fightOutPokemon = fightOutPokemonAry[index];

        if (fightOutPokemon != NULL && fightOutPokemonCheckFightOut(fightOutPokemon)) {
            if (fightTrainerAiIsFightOutPokemonAllAbiCntTakai(trainer, fightOutPokemon) == 1) {
                allAbiCntTakai = 0;
            }
        }
    }

    for (itemIndex = 0; itemIndex < FIGHT_TRAINER_TEMOTI_ITEM_MAX; itemIndex++) {
        scoreAry[itemIndex] = 0;
    }

    for (itemIndex = 0; itemIndex < itemNum; itemIndex++) {
        itemDataId = itemDataIdAry[itemIndex];

        if (itemDataId == FIGHT_ITEM_DATA_ID_NONE) {
            continue;
        }
        if (!itemDataCheckValid(itemDataId)) {
            continue;
        }

        itemType = fightSeqGetItemType(itemDataId, pokemon);
        if (itemType == FIGHT_SEQ_ITEM_TYPE_NONE) {
            continue;
        }
        if (_fightTrainerAiSelectFightActionItemSubCheckUseItem(trainer, pokemon, itemDataId) == 0) {
            continue;
        }

        if (itemType == FIGHT_SEQ_ITEM_TYPE_HP_UP ||
            itemType == FIGHT_SEQ_ITEM_TYPE_SPECIAL) {
            if (fightTrainerAiIsFightOutPokemonNokoriHpHikui(trainer, pokemon) == 1 &&
                !pokemonIsDarkPokemon(fightOutPokemonGetPokemonPtr(pokemon))) {
                scoreAry[itemIndex] = fightTrainerAiAddValueByAddsubDataId(
                    scoreAry[itemIndex], trainer, AI_ADDSUB_SELECT_FIGHT_ACTION_ITEM_1);
            }
        }
        if (itemType == FIGHT_SEQ_ITEM_TYPE_STATUS_CURE ||
            itemType == FIGHT_SEQ_ITEM_TYPE_SPECIAL) {
            if (fightTrainerAiIsFightOutPokemonJoutaiNormal(trainer, pokemon) == 0 &&
                !pokemonIsDarkPokemon(fightOutPokemonGetPokemonPtr(pokemon))) {
                scoreAry[itemIndex] = fightTrainerAiAddValueByAddsubDataId(
                    scoreAry[itemIndex], trainer, AI_ADDSUB_SELECT_FIGHT_ACTION_ITEM_2);
            }
        }
        if (itemType == FIGHT_SEQ_ITEM_TYPE_STAT_UP) {
            if (!fightTrainerAiIsFightOutPokemonAllAbiCntTakai(trainer, pokemon)) {
                scoreAry[itemIndex] = fightTrainerAiAddValueByAddsubDataId(
                    scoreAry[itemIndex], trainer, AI_ADDSUB_SELECT_FIGHT_ACTION_ITEM_3);
            }
        }
        if (itemType == FIGHT_SEQ_ITEM_TYPE_CRITICAL) {
            if (fightTrainerAiGetFightOutPokemonPartDataId(trainer, pokemon) ==
                FIGHT_TRAINER_POKEMON_PART_DATA_ID_CRITICAL) {
                scoreAry[itemIndex] = fightTrainerAiAddValueByAddsubDataId(
                    scoreAry[itemIndex], trainer, AI_ADDSUB_SELECT_FIGHT_ACTION_ITEM_4);
            }
        }
        if (itemType == FIGHT_SEQ_ITEM_TYPE_GUARD) {
            if (allAbiCntTakai == 1) {
                scoreAry[itemIndex] = fightTrainerAiAddValueByAddsubDataId(
                    scoreAry[itemIndex], trainer, AI_ADDSUB_SELECT_FIGHT_ACTION_ITEM_5);
            }
        }

        if (fightTrainerAiGetFightOutPokemonKeyPlayerFlag(trainer, pokemon) ==
                FIGHT_AI_KEY_PLAYER_ACE ||
            fightTrainerAiGetFightOutPokemonKeyPlayerFlag(trainer, pokemon) ==
                FIGHT_AI_KEY_PLAYER_BOSS) {
            continue;
        }
        for (index = 0; index < fightPokemonNum; index++) {
            if (fightOutPokemon_GetMotoFightPokemonPtr(pokemon) == fightPokemonAry[index]) {
                continue;
            }
            if (fightTrainerAiGetFightOutPokemonKeyPlayerFlag(trainer, pokemon) !=
                    FIGHT_AI_KEY_PLAYER_ACE &&
                fightTrainerAiGetFightOutPokemonKeyPlayerFlag(trainer, pokemon) !=
                    FIGHT_AI_KEY_PLAYER_BOSS) {
                continue;
            }
            if (fightPokemonCheckFightOut(fightPokemonAry[index]) != 1) {
                continue;
            }
            scoreAry[itemIndex] = fightTrainerAiAddValueByAddsubDataId(
                scoreAry[itemIndex], trainer, AI_ADDSUB_SELECT_FIGHT_ACTION_ITEM_6);
            break;
        }
    }

    for (itemIndex = 0; itemIndex < itemNum; itemIndex++) {
        if (scoreAry[itemIndex] > 0) {
            break;
        }
    }
    if (itemIndex >= itemNum) {
        return 0;
    }
    if (fightTrainerAiGetValueAryMaxBanme(scoreAry, itemNum, 1) < 0) {
        return 0;
    }

    itemDataId = itemDataIdAry[itemIndex];
    if (itemDataId == FIGHT_ITEM_DATA_ID_NONE) {
        return 0;
    }

    fightOutPokemonCreateFightActionUseItem(
        pokemon, 0, FIGHT_ACTION_KIND_FIGHT_TRAINER_USE_ITEM, 0, fight_action_data_item,
        itemDataId, fightTargetGetTragetPtrToRelativeHostSideFightTargetId(pokemon, fightType),
        FIGHT_ITEM_SLOT_NONE, 0);
    return 1;
}

static u8 _fightTrainerAiSelectFightActionItemSubCheckUseItem(FIGHT_TRAINER *trainer,
                                                              FightOutPokemon *pokemon,
                                                              u16 itemDataId)
{
    ITEMUSE2POKEMON_LOG1 log[ITEMUSE2POKEMON_LOG_MAX];

    return itemUse2PokemonSimulation(log, 0, fightOutPokemon_GetMotoFightPokemonPtr(pokemon),
                                     itemDataId, 0) > 0;
}
