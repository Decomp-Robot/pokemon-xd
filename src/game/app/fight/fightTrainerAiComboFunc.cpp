#include <fightTrainerAiCombo.h>
#include <fightFloor.h>
#include <fightPokemon.h>
#include <fightSeq.h>
#include <hsdRandom.h>
#include <pokemonDB.h>
#include <waza.h>

static const s16 COMBO_ENEMY_RESIST_PENALTY = 10;
static const s16 COMBO_ENEMY_IMMUNE_PENALTY = 30;
static const s16 COMBO_PINCH_BONUS = 10;
static const s32 BELLY_DRUM_MAX_HP_PERCENT = 50;
static const s32 HELPING_HAND_DAMAGE_RATE = 150;

u8 fightAiCombo_Haradaiko_Zikoanzi_2(FIGHT_TRAINER *trainer, FightOutPokemon **allies,
    u16 allyCount, FightOutPokemon **enemies, u16 enemyCount,
    AI_ALLWAZA_VALID_TBL *output, u8 activation)
{
    AI_ALLWAZA_VALID_TBL records[FIGHT_AI_MAX_COMBINATIONS];
    u8 tieList[FIGHT_AI_MAX_COMBINATIONS];
    u8 count = 0;
    u8 i;
    s16 bestScore;
    u8 pokeNo;
    s16 value;
    u8 tieCount;

    for (i = 0; i < FIGHT_AI_MAX_COMBINATIONS; i++) {
        fightAi_InitAllWazaValidSub(&records[i]);
    }
    if (ai_allwaza_valid_work.mPokemonCount < 2) {
        return 0;
    }
    if (allyCount < 2) {
        return 0;
    }
    for (i = 0; i < ai_allwaza_valid_work.mPokemonCount; i++) {
        if (allies[i] != NULL) {
            if (fightOutPokemon_GetAbicntPhyAtk(allies[i]) >= FIGHT_STAT_STAGE_LIMIT) {
                return 0;
            }
        }
    }
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_BELLY_DRUM, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_PSYCH_UP);
    fightAi_AllWazaValid_DelListFromSpeed(trainer, records, &count,
        WAZA_DATA_ID_BELLY_DRUM, FIGHT_AI_COMBO_MOVE_FIRST);
    if (count == 0) {
        return 0;
    }
    value = fightAiCombo_GetValidValue(allies, allyCount, enemies, enemyCount);
    bestScore = 0;
    for (i = 0; i < count; i++) {
        for (pokeNo = 0; pokeNo < ai_allwaza_valid_work.mPokemonCount; pokeNo++) {
            if (records[i].mWazaDataId[pokeNo] == WAZA_DATA_ID_PSYCH_UP) {
                records[i].mTarget[pokeNo] = records[i].mAttacker[fightAi_getAnotherPokeNo(pokeNo)];
            }
        }
        s16 score = fightAiCombo_GetAllWazaValueTable(&records[i], value, trainer, allies, enemies,
            FIGHT_AI_WEATHER_CURRENT);
        for (pokeNo = 0; pokeNo < ai_allwaza_valid_work.mPokemonCount; pokeNo++) {
            if (records[i].mWazaDataId[pokeNo] == WAZA_DATA_ID_PSYCH_UP) {
                FightTrainerAiWazaHitFunc hitFunc = wazaDB_GetFightTrainerAiWazaHitFuncPtr(records[i].mWazaDataId[pokeNo]);
                if (hitFunc(trainer, records[i].mAttacker[pokeNo], records[i].mWazaDataId[pokeNo], records[i].mTarget[pokeNo]) == 0) {
                    score = 0;
                }
            }
            if (records[i].mWazaDataId[pokeNo] == WAZA_DATA_ID_BELLY_DRUM) {
                if (fightOutPokemonGetNowHpPercentage(records[i].mAttacker[pokeNo]) <= BELLY_DRUM_MAX_HP_PERCENT) {
                    score = 0;
                }
            }
        }
        if (bestScore < score) {
            tieList[0] = i;
            bestScore = score;
            tieCount = 1;
        } else if (bestScore == score && bestScore > 0) {
            tieList[tieCount] = i;
            tieCount++;
        }
    }
    u16 randomValue = HSD_Rand();
    fightAi_CopyAllWazaValidTable(output, &records[tieList[randomValue % tieCount]]);
    randomValue = HSD_Rand();
    u8 randomPercent = randomValue % FIGHT_AI_RATE_PERCENT;
    if (bestScore != 0 && bestScore + activation > randomPercent) {
        for (i = 0; i < allyCount; i++) {
            allies[i]->setComboFuncId(FIGHT_AI_COMBO_ID_NONE);
        }
        return 1;
    }
    return 0;
}

u8 fightAiCombo_Zisin_Mamoru_2(FIGHT_TRAINER *trainer, FightOutPokemon **allies,
    u16 allyCount, FightOutPokemon **enemies, u16 enemyCount,
    AI_ALLWAZA_VALID_TBL *output, u8 activation)
{
    AI_ALLWAZA_VALID_TBL records[FIGHT_AI_MAX_COMBINATIONS];
    u8 count = 0;
    u8 tieAry[FIGHT_AI_MAX_COMBINATIONS];
    u8 i;
    u8 j;
    u8 k;
    s16 score;
    s16 value;
    s16 recordValue;
    u8 tieNum;

    for (i = 0; i < FIGHT_AI_MAX_COMBINATIONS; i++) {
        fightAi_InitAllWazaValidSub(&records[i]);
    }
    if (ai_allwaza_valid_work.mPokemonCount < 2) {
        return 0;
    }
    if (allyCount < 2) {
        return 0;
    }
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_EXPLOSION, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_PROTECT);
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_SELF_DESTRUCT, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_PROTECT);
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_EARTHQUAKE, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_PROTECT);
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_MAGNITUDE, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_PROTECT);
    if (count == 0) {
        return 0;
    }
    value = fightAiCombo_GetValidValue(allies, allyCount, enemies, enemyCount);
    score = 0;
    for (i = 0; i < count; i++) {
        recordValue = fightAiCombo_GetAllWazaValueTable(&records[i], value,
            trainer, allies, enemies, FIGHT_AI_WEATHER_CURRENT);
        for (j = 0; j < ai_allwaza_valid_work.mPokemonCount; j++) {
            if (records[i].mWazaDataId[j] == WAZA_DATA_ID_PROTECT) {
                if (fightOutPokemon_GetLastUseWazaDataId(records[i].mAttacker[j]) == WAZA_DATA_ID_PROTECT) {
                    recordValue = 0;
                }
            }
            if (records[i].mWazaDataId[j] == WAZA_DATA_ID_EARTHQUAKE || records[i].mWazaDataId[j] == WAZA_DATA_ID_MAGNITUDE) {
                for (k = 0; k < enemyCount; k++) {
                    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[k], ZOKUSEI_DATA_ID_FLYING) == 1) {
                        recordValue -= COMBO_ENEMY_RESIST_PENALTY;
                    }
                }
                if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer,
                        records[i].mAttacker[fightAi_getAnotherPokeNo(j)], ZOKUSEI_DATA_ID_FLYING) == 1) {
                    recordValue = 0;
                }
                if (fightAi_GetTokuseiHaveFlag(trainer,
                        records[i].mAttacker[fightAi_getAnotherPokeNo(j)], TOKUSEI_DATA_ID_LEVITATE) == FIGHT_AI_TOKUSEI_KNOWN) {
                    recordValue = 0;
                }
            }
            if (records[i].mWazaDataId[j] == WAZA_DATA_ID_EXPLOSION || records[i].mWazaDataId[j] == WAZA_DATA_ID_SELF_DESTRUCT) {
                if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, records[i].mAttacker[j], TOKUSEI_DATA_ID_DAMP) == 1
                    || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, records[i].mAttacker[j], TOKUSEI_DATA_ID_DAMP) == 1) {
                    recordValue = 0;
                }
                for (k = 0; k < enemyCount; k++) {
                    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[k], ZOKUSEI_DATA_ID_GHOST) == 1) {
                        recordValue -= COMBO_ENEMY_IMMUNE_PENALTY;
                    }
                    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[k], ZOKUSEI_DATA_ID_ROCK) == 1
                        || fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[k], ZOKUSEI_DATA_ID_STEEL) == 1) {
                        recordValue -= COMBO_ENEMY_RESIST_PENALTY;
                    }
                    if (fightAi_GetTokuseiHaveFlag(trainer, enemies[k], TOKUSEI_DATA_ID_DAMP) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                        recordValue = 0;
                    }
                }
            }
        }
        if (score < recordValue) {
            tieAry[0] = i;
            score = recordValue;
            tieNum = 1;
        } else if (score == recordValue && score > 0) {
            tieAry[tieNum] = i;
            tieNum++;
        }
    }
    u16 randomValue = HSD_Rand();
    i = tieAry[randomValue % tieNum];
    fightAi_CopyAllWazaValidTable(output, &records[i]);
    randomValue = HSD_Rand();
    u8 randomPercent = randomValue % FIGHT_AI_RATE_PERCENT;
    if (score != 0 && score + activation > randomPercent) {
        for (i = 0; i < allyCount; i++) {
            allies[i]->setComboFuncId(FIGHT_AI_COMBO_ID_NONE);
        }
        return 1;
    }
    return 0;
}

u8 fightAiCombo_Tedasuke_Iryoku_2(FIGHT_TRAINER *trainer, FightOutPokemon **allies,
    u16 allyCount, FightOutPokemon **enemies, u16 enemyCount,
    AI_ALLWAZA_VALID_TBL *output, u8 activation)
{
    AI_ALLWAZA_VALID_TBL records[FIGHT_AI_MAX_COMBINATIONS];
    u8 count = 0;
    u8 tieAry[FIGHT_AI_MAX_COMBINATIONS];
    u8 i;
    u8 j;
    s16 score;
    s16 value;
    s16 recordValue;
    u8 tieNum;

    for (i = 0; i < FIGHT_AI_MAX_COMBINATIONS; i++) {
        fightAi_InitAllWazaValidSub(&records[i]);
    }
    if (ai_allwaza_valid_work.mPokemonCount < 2) {
        return 0;
    }
    if (allyCount < 2) {
        return 0;
    }
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_HELPING_HAND, FIGHT_AI_COMBO_MATCH_WAZA_TYPE, WAZA_TYPE_ID_IRYOKU);
    if (count == 0) {
        return 0;
    }
    value = fightAiCombo_GetValidValue(allies, allyCount, enemies, enemyCount);
    for (i = 0; i < count; i++) {
        for (j = 0; j < ai_allwaza_valid_work.mPokemonCount; j++) {
            if (records[i].mWazaDataId[j] == WAZA_DATA_ID_HELPING_HAND) {
                if (fightFloorCmpfightOutPokemonNimbleness(0, records[i].mAttacker[j], records[i].mTarget[j], 1) == 1) {
                    if (fightFloorCmpfightOutPokemonNimbleness(0, records[i].mAttacker[fightAi_getAnotherPokeNo(j)],
                            records[i].mTarget[j], 1) == 0) {
                        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_COMBO_TEDASUKE_IRYOKU);
                    }
                }
            }
        }
    }
    score = 0;
    for (i = 0; i < count; i++) {
        recordValue = fightAiCombo_GetAllWazaValueTable(&records[i], value,
            trainer, allies, enemies, FIGHT_AI_WEATHER_CURRENT);
        for (j = 0; j < ai_allwaza_valid_work.mPokemonCount; j++) {
            if (records[i].mWazaDataId[j] != WAZA_DATA_ID_HELPING_HAND) {
                u16 hp = records[i].mTarget[j]->getFightPokemonPtr()->getPokemonBuffPtr()->getHp();
                if (fightTrainerAiWazaDoWazaDamageFunc(trainer, records[i].mAttacker[j],
                        records[i].mWazaDataId[j], records[i].mTarget[j],
                        FIGHT_AI_DAMAGE_TARGET_SPECIFIED)
                    > hp) {
                    recordValue = 0;
                }
                hp = records[i].mTarget[j]->getFightPokemonPtr()->getPokemonBuffPtr()->getHp();
                if (fightTrainerAiWazaDoWazaDamageFunc(trainer, records[i].mAttacker[j],
                        records[i].mWazaDataId[j], records[i].mTarget[j],
                        FIGHT_AI_DAMAGE_TARGET_SPECIFIED) * HELPING_HAND_DAMAGE_RATE / FIGHT_AI_RATE_PERCENT
                    < hp) {
                    recordValue = 0;
                }
            }
        }
        if (score < recordValue) {
            tieAry[0] = i;
            score = recordValue;
            tieNum = 1;
        } else if (score == recordValue && score > 0) {
            tieAry[tieNum] = i;
            tieNum++;
        }
    }
    u16 randomValue = HSD_Rand();
    i = tieAry[randomValue % tieNum];
    fightAi_CopyAllWazaValidTable(output, &records[i]);
    randomValue = HSD_Rand();
    u8 randomPercent = randomValue % FIGHT_AI_RATE_PERCENT;
    if (score != 0 && score + activation > randomPercent) {
        for (i = 0; i < allyCount; i++) {
            allies[i]->setComboFuncId(FIGHT_AI_COMBO_ID_NONE);
        }
        return 1;
    }
    return 0;
}

u8 fightAiCombo_Daibakuhatu_Koraeru_2(FIGHT_TRAINER *trainer, FightOutPokemon **allies,
    u16 allyCount, FightOutPokemon **enemies, u16 enemyCount,
    AI_ALLWAZA_VALID_TBL *output, u8 activation)
{
    AI_ALLWAZA_VALID_TBL records[FIGHT_AI_MAX_COMBINATIONS];
    u8 count = 0;
    u8 tieAry[FIGHT_AI_MAX_COMBINATIONS];
    u8 i;
    u8 j;
    u8 k;
    s16 score;
    s16 value;
    s16 recordValue;
    u8 tieNum;

    for (i = 0; i < FIGHT_AI_MAX_COMBINATIONS; i++) {
        fightAi_InitAllWazaValidSub(&records[i]);
    }
    if (ai_allwaza_valid_work.mPokemonCount < 2) {
        return 0;
    }
    if (allyCount < 2) {
        return 0;
    }
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_EXPLOSION, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_ENDURE);
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_SELF_DESTRUCT, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_ENDURE);
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_EARTHQUAKE, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_ENDURE);
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_MAGNITUDE, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_ENDURE);
    if (count == 0) {
        return 0;
    }
    value = fightAiCombo_GetValidValue(allies, allyCount, enemies, enemyCount);
    score = 0;
    for (i = 0; i < count; i++) {
        recordValue = fightAiCombo_GetAllWazaValueTable(&records[i], value,
            trainer, allies, enemies, FIGHT_AI_WEATHER_CURRENT);
        for (j = 0; j < ai_allwaza_valid_work.mPokemonCount; j++) {
            if (records[i].mWazaDataId[j] == WAZA_DATA_ID_ENDURE) {
                for (k = 0; k < PINCH_POWER_TOKUSEI_COUNT; k++) {
                    if (fightAi_GetTokuseiHaveFlag(trainer, records[i].mAttacker[j], pinchPowerTokuseiDataIdTbl[k]) == FIGHT_AI_TOKUSEI_KNOWN) {
                        recordValue += COMBO_PINCH_BONUS;
                    }
                }
                if (fightAi_GetWazaHaveFlag(trainer, records[i].mAttacker[j]->getFightPokemonPtr(), WAZA_DATA_ID_REVERSAL) == FIGHT_AI_WAZA_KNOWN
                    || fightAi_GetWazaHaveFlag(trainer, records[i].mAttacker[j]->getFightPokemonPtr(), WAZA_DATA_ID_FLAIL) == FIGHT_AI_WAZA_KNOWN) {
                    recordValue += COMBO_PINCH_BONUS;
                }
                for (k = 0; k < PINCH_BERRY_SOUBI_COUNT; k++) {
                    if (fightTrainerAiGetFightOutPokemonSoubiItemSoubiDataId(trainer, records[i].mAttacker[j]) == pinchBerrySoubiDataIdTbl[k]) {
                        recordValue += COMBO_PINCH_BONUS;
                    }
                }
                if (fightOutPokemon_GetLastUseWazaDataId(records[i].mAttacker[j]) == WAZA_DATA_ID_ENDURE) {
                    recordValue = 0;
                }
            }
            if (records[i].mWazaDataId[j] == WAZA_DATA_ID_EARTHQUAKE || records[i].mWazaDataId[j] == WAZA_DATA_ID_MAGNITUDE) {
                for (k = 0; k < enemyCount; k++) {
                    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[k], ZOKUSEI_DATA_ID_FLYING) == 1) {
                        recordValue -= COMBO_ENEMY_RESIST_PENALTY;
                    }
                }
            }
            if (records[i].mWazaDataId[j] == WAZA_DATA_ID_EXPLOSION || records[i].mWazaDataId[j] == WAZA_DATA_ID_SELF_DESTRUCT) {
                if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, records[i].mAttacker[j], TOKUSEI_DATA_ID_DAMP) == 1
                    || fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, records[i].mAttacker[j], TOKUSEI_DATA_ID_DAMP) == 1) {
                    recordValue = 0;
                }
                for (k = 0; k < enemyCount; k++) {
                    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[k], ZOKUSEI_DATA_ID_GHOST) == 1) {
                        recordValue -= COMBO_ENEMY_IMMUNE_PENALTY;
                    }
                    if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[k], ZOKUSEI_DATA_ID_ROCK) == 1
                        || fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[k], ZOKUSEI_DATA_ID_STEEL) == 1) {
                        recordValue -= COMBO_ENEMY_RESIST_PENALTY;
                    }
                    if (fightAi_GetTokuseiHaveFlag(trainer, enemies[k], TOKUSEI_DATA_ID_DAMP) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                        recordValue = 0;
                    }
                }
            }
        }
        if (score < recordValue) {
            tieAry[0] = i;
            score = recordValue;
            tieNum = 1;
        } else if (score == recordValue && score > 0) {
            tieAry[tieNum] = i;
            tieNum++;
        }
    }
    u16 randomValue = HSD_Rand();
    i = tieAry[randomValue % tieNum];
    fightAi_CopyAllWazaValidTable(output, &records[i]);
    randomValue = HSD_Rand();
    u8 randomPercent = randomValue % FIGHT_AI_RATE_PERCENT;
    if (score != 0 && score + activation > randomPercent) {
        for (i = 0; i < allyCount; i++) {
            allies[i]->setComboFuncId(FIGHT_AI_COMBO_ID_NONE);
        }
        return 1;
    }
    return 0;
}

u8 fightAiCombo_Nemurase_Yumekui_2(FIGHT_TRAINER *trainer, FightOutPokemon **allies,
    u16 allyCount, FightOutPokemon **enemies, u16 enemyCount,
    AI_ALLWAZA_VALID_TBL *output, u8 activation)
{
    AI_ALLWAZA_VALID_TBL records[FIGHT_AI_MAX_COMBINATIONS];
    u8 count = 0;
    u8 tieAry[FIGHT_AI_MAX_COMBINATIONS];
    u8 i;
    u8 j;
    s16 score;
    s16 value;
    s16 recordValue;
    u8 tieNum = 0;
    for (i = 0; i < FIGHT_AI_MAX_COMBINATIONS; i++) {
        fightAi_InitAllWazaValidSub(&records[i]);
    }
    if (ai_allwaza_valid_work.mPokemonCount < 2) {
        return 0;
    }
    if (allyCount < 2) {
        return 0;
    }
    u8 awakeCount = 0;
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != NULL) {
            if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_SLEEP) == 0) {
                awakeCount++;
            }
        }
    }
    if (awakeCount == 0) {
        return 0;
    }
    for (i = 0; i < NEMURASE_WAZA_COUNT; i++) {
        fightAi_AllWazaValid_AddComboList(trainer, records, &count,
            FIGHT_AI_COMBO_MATCH_WAZA, NemuraseWazaTbl[i], FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_DREAM_EATER);
        s16 wazaDataId = NemuraseWazaTbl[i];
        fightAi_AllWazaValid_DelListFromSpeed(trainer, records, &count, wazaDataId, FIGHT_AI_COMBO_MOVE_FIRST);
    }
    if (count == 0) {
        return 0;
    }
    value = fightAiCombo_GetValidValue(allies, allyCount, enemies, enemyCount);
    score = 0;
    for (i = 0; i < count; i++) {
        recordValue = fightAiCombo_GetAllWazaValueTable(&records[i], value,
            trainer, allies, enemies, FIGHT_AI_WEATHER_CURRENT);
        for (j = 0; j < ai_allwaza_valid_work.mPokemonCount; j++) {
            if (records[i].mTarget[j] != records[i].mTarget[fightAi_getAnotherPokeNo(j)]
                && records[i].mDefenseSelection[j] != FIGHT_AI_DEFENSE_BOTH_OPPONENTS
                && records[i].mDefenseSelection[fightAi_getAnotherPokeNo(j)] != FIGHT_AI_DEFENSE_BOTH_OPPONENTS) {
                recordValue = 0;
            }
        }
        if (score < recordValue) {
            tieAry[0] = i;
            score = recordValue;
            tieNum = 1;
        } else if (score == recordValue && score > 0) {
            tieAry[tieNum] = i;
            tieNum++;
        }
    }
    u16 randomValue = HSD_Rand();
    i = tieAry[randomValue % tieNum];
    fightAi_CopyAllWazaValidTable(output, &records[i]);
    randomValue = HSD_Rand();
    u8 randomPercent = randomValue % FIGHT_AI_RATE_PERCENT;
    if (score != 0 && score + activation > randomPercent) {
        for (i = 0; i < allyCount; i++) {
            allies[i]->setComboFuncId(FIGHT_AI_COMBO_ID_NONE);
        }
        return 1;
    }
    return 0;
}

u8 fightAiCombo_Kinokonohousi_Kiaipanti_2(FIGHT_TRAINER *trainer, FightOutPokemon **allies,
    u16 allyCount, FightOutPokemon **enemies, u16 enemyCount,
    AI_ALLWAZA_VALID_TBL *output, u8 activation)
{
    AI_ALLWAZA_VALID_TBL records[FIGHT_AI_MAX_COMBINATIONS];
    u8 count = 0;
    u8 i;
    s16 value;
    s16 score;

    for (i = 0; i < FIGHT_AI_MAX_COMBINATIONS; i++) {
        fightAi_InitAllWazaValidSub(&records[i]);
    }
    if (ai_allwaza_valid_work.mPokemonCount < 2) {
        return 0;
    }
    if (allyCount < 2) {
        return 0;
    }
    u8 awakeCount = 0;
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != NULL) {
            if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemies[i], JOUTAI_SLEEP) == 0) {
                awakeCount++;
            }
        }
    }
    if (awakeCount == 0) {
        return 0;
    }
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_SPORE, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_FOCUS_PUNCH);
    if (count == 0) {
        return 0;
    }
    value = fightAiCombo_GetValidValue(allies, allyCount, enemies, enemyCount);
    score = fightAiCombo_GetAllWazaMaxValueTable(records, count, value,
        trainer, allies, enemies, output, FIGHT_AI_WEATHER_CURRENT);
    if (score > 0) {
        u16 randomValue = HSD_Rand();
        if (score + activation > (u8)(randomValue % 100)) {
            for (i = 0; i < allyCount; i++) {
                allies[i]->setComboFuncId(FIGHT_AI_COMBO_ID_NONE);
            }
            return 1;
        }
    }
    return 0;
}

u8 fightAiCombo_DarkWeather_Whezaabooru_2(FIGHT_TRAINER *trainer, FightOutPokemon **allies,
    u16 allyCount, FightOutPokemon **enemies, u16 enemyCount,
    AI_ALLWAZA_VALID_TBL *output, u8 activation)
{
    AI_ALLWAZA_VALID_TBL records[FIGHT_AI_MAX_COMBINATIONS];
    u8 count = 0;
    u8 i;
    s16 value;
    s16 score;

    for (i = 0; i < FIGHT_AI_MAX_COMBINATIONS; i++) {
        fightAi_InitAllWazaValidSub(&records[i]);
    }
    if (ai_allwaza_valid_work.mPokemonCount < 2) {
        return 0;
    }
    if (allyCount < 2) {
        return 0;
    }
    if (fightFloorGetNowTenkouDataId(0, false) == FIGHT_WEATHER_SUNLIGHT) {
        return 0;
    }
    for (i = 0; i < allyCount; i++) {
        if (allies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, allies[i], TOKUSEI_DATA_ID_AIR_LOCK) == FIGHT_AI_TOKUSEI_KNOWN
                || fightAi_GetTokuseiHaveFlag(trainer, allies[i], TOKUSEI_DATA_ID_CLOUD_NINE) == FIGHT_AI_TOKUSEI_KNOWN) {
                return 0;
            }
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_AIR_LOCK) >= FIGHT_AI_TOKUSEI_POSSIBLE
                || fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_CLOUD_NINE) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                return 0;
            }
        }
    }
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_DARK_SKY, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_WEATHER_BALL);
    fightAi_AllWazaValid_DelListFromSpeed(trainer, records, &count, WAZA_DATA_ID_DARK_SKY, FIGHT_AI_COMBO_MOVE_FIRST);
    if (count == 0) {
        return 0;
    }
    value = fightAiCombo_GetValidValue(allies, allyCount, enemies, enemyCount);
    for (i = 0; i < allyCount; i++) {
        if (allies[i] != 0) {
            if (pokemonIsDarkPokemon(fightOutPokemonGetPokemonPtr(allies[i])) == 1) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SHADOW_WEATHER_BALL_ALLY_SHADOW);
            }
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (pokemonIsDarkPokemon(fightOutPokemonGetPokemonPtr(enemies[i])) == 1) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SHADOW_WEATHER_BALL_ENEMY_SHADOW);
            }
        }
    }
    score = fightAiCombo_GetAllWazaMaxValueTable(records, count, value,
        trainer, allies, enemies, output, FIGHT_WEATHER_SHADOW_SKY);
    if (score > 0) {
        u16 randomValue = HSD_Rand();
        if (score + activation > (u8)(randomValue % 100)) {
            for (i = 0; i < allyCount; i++) {
                allies[i]->setComboFuncId(FIGHT_AI_COMBO_ID_NONE);
            }
            return 1;
        }
    }
    return 0;
}

u8 fightAiCombo_Arare_Whezaabooru_2(FIGHT_TRAINER *trainer, FightOutPokemon **allies,
    u16 allyCount, FightOutPokemon **enemies, u16 enemyCount,
    AI_ALLWAZA_VALID_TBL *output, u8 activation)
{
    AI_ALLWAZA_VALID_TBL records[FIGHT_AI_MAX_COMBINATIONS];
    u8 count = 0;
    u8 i;
    s16 value;
    s16 score;

    for (i = 0; i < FIGHT_AI_MAX_COMBINATIONS; i++) {
        fightAi_InitAllWazaValidSub(&records[i]);
    }
    if (ai_allwaza_valid_work.mPokemonCount < 2) {
        return 0;
    }
    if (allyCount < 2) {
        return 0;
    }
    if (fightFloorGetNowTenkouDataId(0, false) == FIGHT_WEATHER_SUNLIGHT) {
        return 0;
    }
    for (i = 0; i < allyCount; i++) {
        if (allies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, allies[i], TOKUSEI_DATA_ID_AIR_LOCK) == FIGHT_AI_TOKUSEI_KNOWN
                || fightAi_GetTokuseiHaveFlag(trainer, allies[i], TOKUSEI_DATA_ID_CLOUD_NINE) == FIGHT_AI_TOKUSEI_KNOWN) {
                return 0;
            }
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_AIR_LOCK) >= FIGHT_AI_TOKUSEI_POSSIBLE
                || fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_CLOUD_NINE) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                return 0;
            }
        }
    }
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_HAIL, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_WEATHER_BALL);
    fightAi_AllWazaValid_DelListFromSpeed(trainer, records, &count, WAZA_DATA_ID_HAIL, FIGHT_AI_COMBO_MOVE_FIRST);
    if (count == 0) {
        return 0;
    }
    value = fightAiCombo_GetValidValue(allies, allyCount, enemies, enemyCount);
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[i], ZOKUSEI_DATA_ID_ICE) == 1) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_HAIL_WEATHER_BALL_ENEMY_ICE);
            }
        }
    }
    score = fightAiCombo_GetAllWazaMaxValueTable(records, count, value,
        trainer, allies, enemies, output, FIGHT_WEATHER_HAIL);
    if (score > 0) {
        u16 randomValue = HSD_Rand();
        if (score + activation > (u8)(randomValue % 100)) {
            for (i = 0; i < allyCount; i++) {
                allies[i]->setComboFuncId(FIGHT_AI_COMBO_ID_NONE);
            }
            return 1;
        }
    }
    return 0;
}

u8 fightAiCombo_Sunaarasi_Whezaabooru_2(FIGHT_TRAINER *trainer, FightOutPokemon **allies,
    u16 allyCount, FightOutPokemon **enemies, u16 enemyCount,
    AI_ALLWAZA_VALID_TBL *output, u8 activation)
{
    AI_ALLWAZA_VALID_TBL records[FIGHT_AI_MAX_COMBINATIONS];
    u8 count = 0;
    u8 i;
    s16 value;
    s16 score;

    for (i = 0; i < FIGHT_AI_MAX_COMBINATIONS; i++) {
        fightAi_InitAllWazaValidSub(&records[i]);
    }
    if (ai_allwaza_valid_work.mPokemonCount < 2) {
        return 0;
    }
    if (allyCount < 2) {
        return 0;
    }
    if (fightFloorGetNowTenkouDataId(0, false) == FIGHT_WEATHER_SUNLIGHT) {
        return 0;
    }
    for (i = 0; i < allyCount; i++) {
        if (allies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, allies[i], TOKUSEI_DATA_ID_AIR_LOCK) == FIGHT_AI_TOKUSEI_KNOWN
                || fightAi_GetTokuseiHaveFlag(trainer, allies[i], TOKUSEI_DATA_ID_CLOUD_NINE) == FIGHT_AI_TOKUSEI_KNOWN) {
                return 0;
            }
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_AIR_LOCK) >= FIGHT_AI_TOKUSEI_POSSIBLE
                || fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_CLOUD_NINE) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                return 0;
            }
        }
    }
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_SANDSTORM, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_WEATHER_BALL);
    fightAi_AllWazaValid_DelListFromSpeed(trainer, records, &count, WAZA_DATA_ID_SANDSTORM, FIGHT_AI_COMBO_MOVE_FIRST);
    if (count == 0) {
        return 0;
    }
    value = fightAiCombo_GetValidValue(allies, allyCount, enemies, enemyCount);
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[i], ZOKUSEI_DATA_ID_ROCK) == 1
                || fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[i], ZOKUSEI_DATA_ID_STEEL) == 1
                || fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[i], ZOKUSEI_DATA_ID_GROUND) == 1) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SAND_WEATHER_BALL_ENEMY_IMMUNE);
            }
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_SAND_VEIL) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SAND_WEATHER_BALL_ENEMY_SAND_VEIL);
            }
        }
    }
    score = fightAiCombo_GetAllWazaMaxValueTable(records, count, value,
        trainer, allies, enemies, output, FIGHT_WEATHER_SANDSTORM);
    if (score > 0) {
        u16 randomValue = HSD_Rand();
        if (score + activation > (u8)(randomValue % 100)) {
            for (i = 0; i < allyCount; i++) {
                allies[i]->setComboFuncId(FIGHT_AI_COMBO_ID_NONE);
            }
            return 1;
        }
    }
    return 0;
}

u8 fightAiCombo_Amagoi_Whezaabooru_2(FIGHT_TRAINER *trainer, FightOutPokemon **allies,
    u16 allyCount, FightOutPokemon **enemies, u16 enemyCount,
    AI_ALLWAZA_VALID_TBL *output, u8 activation)
{
    AI_ALLWAZA_VALID_TBL records[FIGHT_AI_MAX_COMBINATIONS];
    u8 count = 0;
    u8 i;
    s16 value;
    s16 score;

    for (i = 0; i < FIGHT_AI_MAX_COMBINATIONS; i++) {
        fightAi_InitAllWazaValidSub(&records[i]);
    }
    if (ai_allwaza_valid_work.mPokemonCount < 2) {
        return 0;
    }
    if (allyCount < 2) {
        return 0;
    }
    if (fightFloorGetNowTenkouDataId(0, false) == FIGHT_WEATHER_RAIN) {
        return 0;
    }
    for (i = 0; i < allyCount; i++) {
        if (allies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, allies[i], TOKUSEI_DATA_ID_AIR_LOCK) == FIGHT_AI_TOKUSEI_KNOWN
                || fightAi_GetTokuseiHaveFlag(trainer, allies[i], TOKUSEI_DATA_ID_CLOUD_NINE) == FIGHT_AI_TOKUSEI_KNOWN) {
                return 0;
            }
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_AIR_LOCK) >= FIGHT_AI_TOKUSEI_POSSIBLE
                || fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_CLOUD_NINE) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                return 0;
            }
        }
    }
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_RAIN_DANCE, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_WEATHER_BALL);
    fightAi_AllWazaValid_DelListFromSpeed(trainer, records, &count, WAZA_DATA_ID_RAIN_DANCE, FIGHT_AI_COMBO_MOVE_FIRST);
    if (count == 0) {
        return 0;
    }
    value = fightAiCombo_GetValidValue(allies, allyCount, enemies, enemyCount);
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[i], ZOKUSEI_DATA_ID_WATER) == 1) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_RAIN_WEATHER_BALL_ENEMY_WATER);
            }
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_RAIN_DISH) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_RAIN_WEATHER_BALL_ENEMY_RAIN_DISH);
            }
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_SWIFT_SWIM) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_RAIN_WEATHER_BALL_ENEMY_SWIFT_SWIM);
            }
        }
    }
    score = fightAiCombo_GetAllWazaMaxValueTable(records, count, value,
        trainer, allies, enemies, output, FIGHT_WEATHER_RAIN);
    if (score > 0) {
        u16 randomValue = HSD_Rand();
        if (score + activation > (u8)(randomValue % 100)) {
            for (i = 0; i < allyCount; i++) {
                allies[i]->setComboFuncId(FIGHT_AI_COMBO_ID_NONE);
            }
            return 1;
        }
    }
    return 0;
}

u8 fightAiCombo_Nihonbare_Whezaabooru_2(FIGHT_TRAINER *trainer, FightOutPokemon **allies,
    u16 allyCount, FightOutPokemon **enemies, u16 enemyCount,
    AI_ALLWAZA_VALID_TBL *output, u8 activation)
{
    AI_ALLWAZA_VALID_TBL records[FIGHT_AI_MAX_COMBINATIONS];
    u8 count = 0;
    u8 i;
    s16 value;
    s16 score;

    for (i = 0; i < FIGHT_AI_MAX_COMBINATIONS; i++) {
        fightAi_InitAllWazaValidSub(&records[i]);
    }
    if (ai_allwaza_valid_work.mPokemonCount < 2) {
        return 0;
    }
    if (allyCount < 2) {
        return 0;
    }
    if (fightFloorGetNowTenkouDataId(0, false) == FIGHT_WEATHER_SUNLIGHT) {
        return 0;
    }
    for (i = 0; i < allyCount; i++) {
        if (allies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, allies[i], TOKUSEI_DATA_ID_AIR_LOCK) == FIGHT_AI_TOKUSEI_KNOWN
                || fightAi_GetTokuseiHaveFlag(trainer, allies[i], TOKUSEI_DATA_ID_CLOUD_NINE) == FIGHT_AI_TOKUSEI_KNOWN) {
                return 0;
            }
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_AIR_LOCK) >= FIGHT_AI_TOKUSEI_POSSIBLE
                || fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_CLOUD_NINE) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                return 0;
            }
        }
    }
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_SUNNY_DAY, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_WEATHER_BALL);
    fightAi_AllWazaValid_DelListFromSpeed(trainer, records, &count, WAZA_DATA_ID_SUNNY_DAY, FIGHT_AI_COMBO_MOVE_FIRST);
    if (count == 0) {
        return 0;
    }
    value = fightAiCombo_GetValidValue(allies, allyCount, enemies, enemyCount);
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[i], ZOKUSEI_DATA_ID_FIRE) == 1) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SUN_WEATHER_BALL_ENEMY_FIRE);
            }
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_CHLOROPHYLL) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SUN_WEATHER_BALL_ENEMY_CHLOROPHYLL);
            }
        }
    }
    score = fightAiCombo_GetAllWazaMaxValueTable(records, count, value,
        trainer, allies, enemies, output, FIGHT_WEATHER_SUNLIGHT);
    if (score > 0) {
        u16 randomValue = HSD_Rand();
        if (score + activation > (u8)(randomValue % 100)) {
            for (i = 0; i < allyCount; i++) {
                allies[i]->setComboFuncId(FIGHT_AI_COMBO_ID_NONE);
            }
            return 1;
        }
    }
    return 0;
}

u8 fightAiCombo_Amagoi_Mizu_2(FIGHT_TRAINER *trainer, FightOutPokemon **allies,
    u16 allyCount, FightOutPokemon **enemies, u16 enemyCount,
    AI_ALLWAZA_VALID_TBL *output, u8 activation)
{
    AI_ALLWAZA_VALID_TBL records[FIGHT_AI_MAX_COMBINATIONS];
    u8 count = 0;
    u8 i;
    s16 value;
    s16 score;
    for (i = 0; i < FIGHT_AI_MAX_COMBINATIONS; i++) {
        fightAi_InitAllWazaValidSub(&records[i]);
    }
    if (ai_allwaza_valid_work.mPokemonCount < 2) {
        return 0;
    }
    if (allyCount < 2) {
        return 0;
    }
    if (fightFloorGetNowTenkouDataId(0, false) == FIGHT_WEATHER_RAIN) {
        return 0;
    }
    for (i = 0; i < allyCount; i++) {
        if (allies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, allies[i], TOKUSEI_DATA_ID_AIR_LOCK) == FIGHT_AI_TOKUSEI_KNOWN ||
                fightAi_GetTokuseiHaveFlag(trainer, allies[i], TOKUSEI_DATA_ID_CLOUD_NINE) == FIGHT_AI_TOKUSEI_KNOWN) {
                return 0;
            }
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_AIR_LOCK) >= FIGHT_AI_TOKUSEI_POSSIBLE ||
                fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_CLOUD_NINE) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                return 0;
            }
        }
    }
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_RAIN_DANCE, FIGHT_AI_COMBO_MATCH_ZOKUSEI, ZOKUSEI_DATA_ID_WATER);
    fightAi_AllWazaValid_DelComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_RAIN_DANCE, FIGHT_AI_COMBO_MATCH_WAZA_TYPE,
        WAZA_TYPE_ID_IRYOKU, true);
    fightAi_AllWazaValid_DelListFromSpeed(trainer, records, &count,
        WAZA_DATA_ID_RAIN_DANCE, FIGHT_AI_COMBO_MOVE_FIRST);
    if (count == 0) {
        return 0;
    }
    value = fightAiCombo_GetValidValue(allies, allyCount, enemies, enemyCount);
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[i], ZOKUSEI_DATA_ID_WATER) == 1) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_RAIN_WATER_ENEMY_WATER);
            }
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_RAIN_DISH) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_RAIN_WATER_ENEMY_RAIN_DISH);
            }
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_SWIFT_SWIM) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_RAIN_WATER_ENEMY_SWIFT_SWIM);
            }
        }
    }
    score = fightAiCombo_GetAllWazaMaxValueTable(records, count, value,
        trainer, allies, enemies, output, FIGHT_WEATHER_RAIN);
    if (score > 0) {
        u16 randomValue = HSD_Rand();
        if (score + activation > (u8)(randomValue % 100)) {
            for (i = 0; i < allyCount; i++) {
                allies[i]->setComboFuncId(FIGHT_AI_COMBO_ID_NONE);
            }
            return 1;
        }
    }
    return 0;
}

u8 fightAiCombo_Amagoi_Kaminari_2(FIGHT_TRAINER *trainer, FightOutPokemon **allies,
    u16 allyCount, FightOutPokemon **enemies, u16 enemyCount,
    AI_ALLWAZA_VALID_TBL *output, u8 activation)
{
    AI_ALLWAZA_VALID_TBL records[FIGHT_AI_MAX_COMBINATIONS];
    u8 count = 0;
    u8 i;
    s16 value;
    s16 score;
    for (i = 0; i < FIGHT_AI_MAX_COMBINATIONS; i++) {
        fightAi_InitAllWazaValidSub(&records[i]);
    }
    if (ai_allwaza_valid_work.mPokemonCount < 2) {
        return 0;
    }
    if (allyCount < 2) {
        return 0;
    }
    if (fightFloorGetNowTenkouDataId(0, false) == FIGHT_WEATHER_RAIN) {
        return 0;
    }
    for (i = 0; i < allyCount; i++) {
        if (allies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, allies[i], TOKUSEI_DATA_ID_AIR_LOCK) == FIGHT_AI_TOKUSEI_KNOWN ||
                fightAi_GetTokuseiHaveFlag(trainer, allies[i], TOKUSEI_DATA_ID_CLOUD_NINE) == FIGHT_AI_TOKUSEI_KNOWN) {
                return 0;
            }
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_AIR_LOCK) >= FIGHT_AI_TOKUSEI_POSSIBLE ||
                fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_CLOUD_NINE) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                return 0;
            }
        }
    }
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_RAIN_DANCE, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_THUNDER);
    fightAi_AllWazaValid_DelListFromSpeed(trainer, records, &count,
        WAZA_DATA_ID_RAIN_DANCE, FIGHT_AI_COMBO_MOVE_FIRST);
    if (count == 0) {
        return 0;
    }
    value = fightAiCombo_GetValidValue(allies, allyCount, enemies, enemyCount);
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[i], ZOKUSEI_DATA_ID_WATER) == 1) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_RAIN_THUNDER_ENEMY_WATER);
            }
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_RAIN_DISH) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_RAIN_THUNDER_ENEMY_RAIN_DISH);
            }
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_SWIFT_SWIM) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_RAIN_THUNDER_ENEMY_SWIFT_SWIM);
            }
        }
    }
    score = fightAiCombo_GetAllWazaMaxValueTable(records, count, value,
        trainer, allies, enemies, output, FIGHT_WEATHER_RAIN);
    if (score > 0) {
        u16 randomValue = HSD_Rand();
        if (score + activation > (u8)(randomValue % 100)) {
            for (i = 0; i < allyCount; i++) {
                allies[i]->setComboFuncId(FIGHT_AI_COMBO_ID_NONE);
            }
            return 1;
        }
    }
    return 0;
}

u8 fightAiCombo_Nihonbare_Honoo_2(FIGHT_TRAINER *trainer, FightOutPokemon **allies,
    u16 allyCount, FightOutPokemon **enemies, u16 enemyCount,
    AI_ALLWAZA_VALID_TBL *output, u8 activation)
{
    AI_ALLWAZA_VALID_TBL records[FIGHT_AI_MAX_COMBINATIONS];
    u8 count = 0;
    u8 i;
    s16 value;
    s16 score;
    for (i = 0; i < FIGHT_AI_MAX_COMBINATIONS; i++) {
        fightAi_InitAllWazaValidSub(&records[i]);
    }
    if (ai_allwaza_valid_work.mPokemonCount < 2) {
        return 0;
    }
    if (allyCount < 2) {
        return 0;
    }
    if (fightFloorGetNowTenkouDataId(0, false) == FIGHT_WEATHER_SUNLIGHT) {
        return 0;
    }
    for (i = 0; i < allyCount; i++) {
        if (allies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, allies[i], TOKUSEI_DATA_ID_AIR_LOCK) == FIGHT_AI_TOKUSEI_KNOWN ||
                fightAi_GetTokuseiHaveFlag(trainer, allies[i], TOKUSEI_DATA_ID_CLOUD_NINE) == FIGHT_AI_TOKUSEI_KNOWN) {
                return 0;
            }
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_AIR_LOCK) >= FIGHT_AI_TOKUSEI_POSSIBLE ||
                fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_CLOUD_NINE) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                return 0;
            }
        }
    }
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_SUNNY_DAY, FIGHT_AI_COMBO_MATCH_ZOKUSEI, ZOKUSEI_DATA_ID_FIRE);
    fightAi_AllWazaValid_DelComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_SUNNY_DAY, FIGHT_AI_COMBO_MATCH_WAZA_TYPE,
        WAZA_TYPE_ID_IRYOKU, true);
    fightAi_AllWazaValid_DelListFromSpeed(trainer, records, &count,
        WAZA_DATA_ID_SUNNY_DAY, FIGHT_AI_COMBO_MOVE_FIRST);
    if (count == 0) {
        return 0;
    }
    value = fightAiCombo_GetValidValue(allies, allyCount, enemies, enemyCount);
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[i], ZOKUSEI_DATA_ID_FIRE) == 1) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SUN_FIRE_ENEMY_FIRE);
            }
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_CHLOROPHYLL) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SUN_FIRE_ENEMY_CHLOROPHYLL);
            }
        }
    }
    score = fightAiCombo_GetAllWazaMaxValueTable(records, count, value,
        trainer, allies, enemies, output, FIGHT_WEATHER_SUNLIGHT);
    if (score > 0) {
        u16 randomValue = HSD_Rand();
        if (score + activation > (u8)(randomValue % 100)) {
            for (i = 0; i < allyCount; i++) {
                allies[i]->setComboFuncId(FIGHT_AI_COMBO_ID_NONE);
            }
            return 1;
        }
    }
    return 0;
}

u8 fightAiCombo_Nihonbare_Sooraabiimu_2(FIGHT_TRAINER *trainer, FightOutPokemon **allies,
    u16 allyCount, FightOutPokemon **enemies, u16 enemyCount,
    AI_ALLWAZA_VALID_TBL *output, u8 activation)
{
    AI_ALLWAZA_VALID_TBL records[FIGHT_AI_MAX_COMBINATIONS];
    u8 count = 0;
    u8 i;
    s16 value;
    s16 score;
    for (i = 0; i < FIGHT_AI_MAX_COMBINATIONS; i++) {
        fightAi_InitAllWazaValidSub(&records[i]);
    }
    if (ai_allwaza_valid_work.mPokemonCount < 2) {
        return 0;
    }
    if (allyCount < 2) {
        return 0;
    }
    if (fightFloorGetNowTenkouDataId(0, false) == FIGHT_WEATHER_SUNLIGHT) {
        return 0;
    }
    for (i = 0; i < allyCount; i++) {
        if (allies[i] != 0) {
            if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, allies[i], TOKUSEI_DATA_ID_AIR_LOCK) == 1 ||
                fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, allies[i], TOKUSEI_DATA_ID_CLOUD_NINE) == 1) {
                return 0;
            }
        }
    }
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_AIR_LOCK) >= FIGHT_AI_TOKUSEI_POSSIBLE ||
                fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_CLOUD_NINE) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                return 0;
            }
        }
    }
    fightAi_AllWazaValid_AddComboList(trainer, records, &count,
        FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_SUNNY_DAY, FIGHT_AI_COMBO_MATCH_WAZA, WAZA_DATA_ID_SOLAR_BEAM);
    fightAi_AllWazaValid_DelListFromSpeed(trainer, records, &count,
        WAZA_DATA_ID_SUNNY_DAY, FIGHT_AI_COMBO_MOVE_FIRST);
    if (count == 0) {
        return 0;
    }
    value = fightAiCombo_GetValidValue(allies, allyCount, enemies, enemyCount);
    for (i = 0; i < enemyCount; i++) {
        if (enemies[i] != 0) {
            if (fightTrainerAiIsFightOutPokemonZokuseiDataId(trainer, enemies[i], ZOKUSEI_DATA_ID_FIRE) == 1) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SUN_SOLAR_BEAM_ENEMY_FIRE);
            }
            if (fightAi_GetTokuseiHaveFlag(trainer, enemies[i], TOKUSEI_DATA_ID_CHLOROPHYLL) >= FIGHT_AI_TOKUSEI_POSSIBLE) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_SUN_SOLAR_BEAM_ENEMY_CHLOROPHYLL);
            }
        }
    }
    score = fightAiCombo_GetAllWazaMaxValueTable(records, count, value,
        trainer, allies, enemies, output, FIGHT_WEATHER_SUNLIGHT);
    if (score > 0) {
        u16 randomValue = HSD_Rand();
        if (score + activation > (u8)(randomValue % 100)) {
            for (i = 0; i < allyCount; i++) {
                allies[i]->setComboFuncId(FIGHT_AI_COMBO_ID_NONE);
            }
            return 1;
        }
    }
    return 0;
}

u8 fightAiCombo_null(FIGHT_TRAINER *trainer, FightOutPokemon **allies,
    u16 allyCount, FightOutPokemon **enemies, u16 enemyCount,
    AI_ALLWAZA_VALID_TBL *output, u8 activation)
{
    return 0;
}

s8 fightAi_getAnotherPokeNo(u8 pokeNo)
{
    if (pokeNo == 0) {
        return 1;
    }
    if (pokeNo == 1) {
        return 0;
    }
    return -1;
}
