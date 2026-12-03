#include <types.h>
#include <fightAction.h>
#include <joutaiData.h>
#include <fightTrainer.h>
#include <fightTrainerAi.h>
#include <fightTrainerAiCombo.h>
#include <hsdRandom.h>
#include <fightTrainerDB.h>
#include <pokemonDB.h>
#include <waza.h>
#include <zokusei.h>
#include <deck.h>
#include <fightFloor.h>
#include <fightOutPokemon.h>
#include <fightPokemon.h>
#include <fightPokemonBios.h>
#include <dbgMenuFight.h>

static const int FIGHT_AI_IREKAE_CANDIDATE_COUNT = 6;
static const int FIGHT_AI_COMBO_SLOT_COUNT = 4;
static const int FIGHT_AI_ZOKUSEI_REVISE_COUNT = 2;
static const int FIGHT_AI_WAZA_LIST_CAPACITY = 8;

static const s32 MIN_AISYOU_VALUE = -65535;
static const u16 MAX_TRAINER_POKEMON_DATA_ID = 65535;
static const s16 WEAKNESS_PROBE_POWER = 1;
static const u16 UNSCALED_HP_DIVISOR = 1;

static const s32 IREKAE_SELECT_VOLUNTARY = 1;
static const s32 IREKAE_TURN_ACTION_VARIANT = 0;
static const bool CHECK_WEATHER_ABILITIES = true;
static const bool CHECK_WAZA_USABILITY = true;
static const bool SKIP_WAZA_USABILITY_CHECK = false;
static const bool RANDOMIZE_SCORE_TIES = true;
static const u8 WAZA_HIT_SUCCESS = 1;

u8 fightTrainerAiIrekae_SelComboPartner(FIGHT_TRAINER *trainer, FightPokemon *pokemon, FightOutPokemon *partner)
{
    Pokemon *incomingPokemon = fightPokemonGetPokemonPtr(pokemon);
    DeckTrainer *deckTrainer = DeckTrainer::getDeckTrainerObj(fightTrainer_GetFightTrainerDataId(trainer));

    for (u8 slot = 0; slot < FIGHT_AI_COMBO_SLOT_COUNT; slot++) {
        FightAiComboId comboId = static_cast<FightAiComboId>(deckTrainer->getComboID(slot));
        if (comboId == FIGHT_AI_COMBO_ID_NONE) {
            continue;
        }
        FightAiComboData *combo = &comboid[comboId];
        u8 order = combo->mOrder;
        if (combo->mKind == FIGHT_AI_COMBO_KIND_TWO_POKEMON) {
            if (partner == 0) {
                continue;
            }
            Pokemon *partnerPokemon = fightOutPokemonGetPokemonPtr(partner);
            u8 partnerFirstRole = pokemon_GetComboPartner(partnerPokemon, slot, FIGHT_AI_COMBO_ROLE_FIRST);
            u8 partnerSecondRole = pokemon_GetComboPartner(partnerPokemon, slot, FIGHT_AI_COMBO_ROLE_SECOND);
            u8 incomingFirstRole = pokemon_GetComboPartner(incomingPokemon, slot, FIGHT_AI_COMBO_ROLE_FIRST);
            u8 incomingSecondRole = pokemon_GetComboPartner(incomingPokemon, slot, FIGHT_AI_COMBO_ROLE_SECOND);
            if (order == FIGHT_AI_COMBO_ORDER_EITHER) {
                if ((partnerFirstRole == 1 && incomingSecondRole == 1)
                    || (partnerSecondRole == 1 && incomingFirstRole == 1)) {
                    return FIGHT_AI_COMBO_PARTNER_MATCH;
                }
            }
            if (order == FIGHT_AI_COMBO_ORDER_RESTRICTED) {
                if (partnerFirstRole == 1 && incomingSecondRole == 1) {
                    return FIGHT_AI_COMBO_PARTNER_RESTRICTED;
                }
            }
        }
        if (combo->mKind == FIGHT_AI_COMBO_KIND_ONE_POKEMON) {
            u8 incomingFirstRole = pokemon_GetComboPartner(incomingPokemon, slot, FIGHT_AI_COMBO_ROLE_FIRST);
            u8 incomingSecondRole = pokemon_GetComboPartner(incomingPokemon, slot, FIGHT_AI_COMBO_ROLE_SECOND);
            if (incomingFirstRole == 1 || incomingSecondRole == 1) {
                if (order == FIGHT_AI_COMBO_ORDER_EITHER) {
                    return FIGHT_AI_COMBO_PARTNER_MATCH;
                }
                if (order == FIGHT_AI_COMBO_ORDER_RESTRICTED) {
                    return FIGHT_AI_COMBO_PARTNER_NONE;
                }
            }
        }
    }
    return FIGHT_AI_COMBO_PARTNER_NONE;
}

s32 fightTrainerAiSelectFightActionIrekae(FIGHT_TRAINER *trainer, FightOutPokemon *pokemon, u16 fightType)
{
    fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));
    fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, pokemon);
    if (fightTrainerAiGetFightPokemonIrekaeModosuValue(trainer, pokemon, fightType) <= 0) {
        return 0;
    }
    s16 entryId = fightTrainerAiSelectIrekaeDasuFightPokemon(trainer, fightType, IREKAE_SELECT_VOLUNTARY, pokemon);
    if (entryId < 0) {
        return 0;
    }
    fightOutPokemonCreateFightAction(pokemon, 0, FIGHT_ACTION_KIND_FIGHT_OUT_POKEMON_IREKAE,
        IREKAE_TURN_ACTION_VARIANT, fight_action_data_turn, entryId);
    return 1;
}

s16 fightTrainerAiSelectIrekaeDasuFightPokemon(FIGHT_TRAINER *trainer, u16 fightType, s32 selectType, FightOutPokemon *pokemon)
{
    u16 aiDataId;
    u16 wazaDataId;
    u8 candidateIndex;
    u16 wazaIndex;
    u8 partyIndex;
    u8 enemyIndex;
    FightPokemon *candidatePokemon;
    FightOutPokemon *enemy;
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    FightPokemon *irekaePokemonAry[FIGHT_AI_IREKAE_CANDIDATE_COUNT];
    s32 valueAry[FIGHT_AI_IREKAE_CANDIDATE_COUNT];
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    FightOutPokemon *allies[FIGHT_OUT_POKEMON_COUNT];
    FightPokemon *fightPokemonAry[FIGHT_AI_FIGHT_POKEMON_MAX];
    FightOutPokemon bios;
    u16 irekaeNum;

    aiDataId = fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));
    u8 lastValueRevise = fightTrainerAiDB_GetLastValueRevise(aiDataId);
    u8 tenkou = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, CHECK_WEATHER_ABILITIES);
    for (candidateIndex = 0; candidateIndex < FIGHT_AI_IREKAE_CANDIDATE_COUNT; candidateIndex++) valueAry[candidateIndex] = 0;
    fightOutPokemonBiosCopy(&bios, pokemon);
    if (fightOutPokemonCheckFightOut(pokemon) == 1) {
        fightOutPokemonIsFightActionAttackWazaOut(pokemon, WAZA_DATA_ID_BATON_PASS, 0);
    }
    irekaeNum = fightTrainerGetIrekaeFightPokemonAry(trainer, irekaePokemonAry);
    u16 enemyNum = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    u16 fightPokemonNum = fightFloorGetFightTrainerFightPokemonPtrAry(0, trainer, fightPokemonAry,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, allies,
        FIGHT_FLOOR_TRAINER_SIDE_OWN, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    if (irekaeNum == 0) return FIGHT_OUT_POKEMON_IREKAE_TARGET_NONE;
    if (fightTrainerAiDB_GetPokemonSelectRandomFlag(aiDataId) == 1) {
        u16 randomValue = HSD_Rand();
        u16 randomIndex = randomValue % irekaeNum;
        candidatePokemon = irekaePokemonAry[randomIndex];
        if (candidatePokemon != 0) {
            fightFloorGetFightPokemonPtrToFightTrainerPtr(0, candidatePokemon);
            return fightPokemon_GetEntryId(candidatePokemon);
        }
    }
    u32 maxSubayasa = 0;
    s32 maxAisyouValue = MIN_AISYOU_VALUE;
    u16 minTrainerPokemonDataId = MAX_TRAINER_POKEMON_DATA_ID;
    for (candidateIndex = 0; candidateIndex < irekaeNum; candidateIndex++) {
        candidatePokemon = irekaePokemonAry[candidateIndex];
        if (candidatePokemon == 0) continue;
        if (fightPokemon_GetEntryId(candidatePokemon) < 0) continue;
        u32 subayasa = fightTrainerAiGetFightPokemonSubayasa(trainer, candidatePokemon);
        s32 aisyouValue = fightTrainerAiGetFightPokemonZokuseiAisyouValue(trainer, candidatePokemon, FIGHT_AI_ZOKUSEI_AISYOU_MODE_WEAKNESS);
        u16 trainerPokemonDataId = pokemon_GetFightTrainerPokemonDataId(fightPokemonGetPokemonPtr(candidatePokemon));
        if (maxSubayasa < subayasa) maxSubayasa = subayasa;
        if (maxAisyouValue < aisyouValue) maxAisyouValue = aisyouValue;
        if (minTrainerPokemonDataId > trainerPokemonDataId) minTrainerPokemonDataId = trainerPokemonDataId;
    }
    if (fightTrainerAiDB_GetPokemonDataOrderOutFlag(aiDataId) == 1) {
        for (candidateIndex = 0; candidateIndex < irekaeNum; candidateIndex++) {
            candidatePokemon = irekaePokemonAry[candidateIndex];
            if (candidatePokemon == 0) continue;
            if (fightPokemon_GetEntryId(candidatePokemon) < 0) continue;
            fightFloorGetFightPokemonPtrToFightTrainerPtr(0, candidatePokemon);
            if (minTrainerPokemonDataId < pokemon_GetFightTrainerPokemonDataId(fightPokemonGetPokemonPtr(candidatePokemon))) continue;
            fightFloorGetFightPokemonPtrToFightTrainerPtr(0, candidatePokemon);
            return fightPokemon_GetEntryId(candidatePokemon);
        }
    }
    for (candidateIndex = 0; candidateIndex < irekaeNum; candidateIndex++) {
        candidatePokemon = irekaePokemonAry[candidateIndex];
        if (candidatePokemon == 0) continue;
        if (fightPokemon_GetEntryId(candidatePokemon) < 0) continue;
        fightFloorGetFightPokemonPtrToFightTrainerPtr(0, candidatePokemon);
        fightOutPokemonCreate(pokemon, candidatePokemon, 0);
        u16 wazaNum = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, pokemon, wazaDataIdAry, 0,
            CHECK_WAZA_USABILITY);
        u8 hitFlag = 0;
        for (enemyIndex = 0; enemyIndex < enemyNum; enemyIndex++) {
            enemy = enemies[enemyIndex];
            if (enemy == 0) continue;
            for (wazaIndex = 0; wazaIndex < wazaNum; wazaIndex++) {
                wazaDataId = wazaDataIdAry[wazaIndex];
                if (wazaDataId == WAZA_DATA_ID_NONE) continue;
                if (wazaDataId == WAZA_SHADOW_SPECIAL) continue;
                if (fightTrainerAiWazaDoWazaHitFunc(trainer, pokemon, wazaDataId, enemy) == WAZA_HIT_SUCCESS) {
                    hitFlag = 1;
                    break;
                }
            }
            if (hitFlag == 1) break;
        }
        fightOutPokemonBiosCopy(pokemon, &bios);
        const bool CHECK_BENCH_WAZA_PP = true;
        u16 fightWazaNum = fightTrainerAiGetFightPokemonWazaDataIdAry(trainer, candidatePokemon, wazaDataIdAry, 0,
            CHECK_BENCH_WAZA_PP);
        u8 comboPartner = fightTrainerAiIrekae_SelComboPartner(trainer, candidatePokemon, allies[0]);
        if (comboPartner == FIGHT_AI_COMBO_PARTNER_MATCH) valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_COMBO_PARTNER);
        if (comboPartner == FIGHT_AI_COMBO_PARTNER_RESTRICTED) valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_COMBO_PARTNER_KATAOMOTE);
        u8 keyPlayerFlag = fightTrainerAiGetFightPokemonKeyPlayerFlag(trainer, candidatePokemon);
        if (keyPlayerFlag == FIGHT_AI_KEY_PLAYER_STANDARD) valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_IREKAE_KEY_PLAYER);
        if (keyPlayerFlag == FIGHT_AI_KEY_PLAYER_ACE) valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_ACE);
        if (keyPlayerFlag == FIGHT_AI_KEY_PLAYER_BOSS) valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_BOSS);
        for (u8 reviseIndex = 0; reviseIndex < FIGHT_AI_ZOKUSEI_REVISE_COUNT; reviseIndex++) {
            u8 reviseZokuseiDataId = fightTrainerAiDB_GetZokuseiReviseZokuseiDataId(aiDataId, reviseIndex);
            if (reviseZokuseiDataId == ZOKUSEI_DATA_ID_MYSTERY) continue;
            if (fightTrainerAiIsFightPokemonZokuseiDataId(trainer, candidatePokemon, reviseZokuseiDataId) == 1) {
                valueAry[candidateIndex] = fightTrainerAiReviseValueByAddsubDataId(valueAry[candidateIndex],
                    fightTrainerAiDB_GetZokuseiReviseValue(aiDataId, reviseIndex), trainer, AI_ADDSUB_ZOKUSEI_REVISE);
            }
        }
        if (fightTrainerAiIsFightPokemonNokoriHpHikui(trainer, candidatePokemon) == 1) {
            valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_NOKORI_HP_HIKUI);
        }
        if (hitFlag == 0) {
            valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_WAZA_ATARANAI);
        }
        if (maxSubayasa <= fightTrainerAiGetFightPokemonSubayasa(trainer, candidatePokemon)) {
            valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_SUBAYASA_ITIBAN_TAKAI);
        }
        if (maxAisyouValue <= fightTrainerAiGetFightPokemonZokuseiAisyouValue(trainer, candidatePokemon, FIGHT_AI_ZOKUSEI_AISYOU_MODE_WEAKNESS)) {
            valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_ZOKUSEI_AISYOU_YOI);
        }
        for (enemyIndex = 0; enemyIndex < enemyNum; enemyIndex++) {
            enemy = enemies[enemyIndex];
            if (enemy == 0) continue;
            for (wazaIndex = 0; wazaIndex < fightWazaNum; wazaIndex++) {
                wazaDataId = wazaDataIdAry[wazaIndex];
                if (wazaDataId == WAZA_DATA_ID_NONE) continue;
                u16 zokuseiDataId = fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataId, pokemon);
                if (zokuseiDataId == ZOKUSEI_DATA_ID_MYSTERY) continue;
                if (fightTrainerAiIsWazaTypeId(trainer, wazaDataId, WAZA_TYPE_ID_IRYOKU) == 0) continue;
                if (fightTrainerAiGetFightOutPokemonZokuseiDataIdWazaJoutaiDataId(trainer, enemy,
                        zokuseiDataId, fightTrainerAiGetWazaIryoku(trainer, wazaDataId)) == JOUTAI_MOVE_SUPER_EFFECTIVE) {
                    valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_KOUKANOMI_WAZA_AISYOU_YOI);
                }
            }
        }
        for (enemyIndex = 0; enemyIndex < enemyNum; enemyIndex++) {
            enemy = enemies[enemyIndex];
            if (enemy == 0) continue;
            u16 enemyWazaNum = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, enemy, wazaDataIdAry, 0,
                SKIP_WAZA_USABILITY_CHECK);
            for (wazaIndex = 0; wazaIndex < enemyWazaNum; wazaIndex++) {
                wazaDataId = wazaDataIdAry[wazaIndex];
                if (wazaDataId == WAZA_DATA_ID_NONE) continue;
                u16 zokuseiDataId = fightTrainerAiGetWazaZokuseiDataId(trainer, wazaDataId, enemy);
                if (zokuseiDataId == ZOKUSEI_DATA_ID_MYSTERY) continue;
                if (fightTrainerAiIsWazaTypeId(trainer, wazaDataId, WAZA_TYPE_ID_IRYOKU) == 0) continue;
                if (fightTrainerAiGetFightPokemonZokuseiDataIdWazaJoutaiDataId(trainer, candidatePokemon,
                        zokuseiDataId, fightTrainerAiGetWazaIryoku(trainer, wazaDataId)) == JOUTAI_MOVE_SUPER_EFFECTIVE) {
                    valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_TEKI_WAZA_AISYOU_WARUI);
                }
            }
        }
        if (fightTrainerAiDB_GetPokemonSelectWeakPointFlag(aiDataId) == 1) {
            for (u16 typeIndex = 0; typeIndex < *zokusei_data_number; typeIndex++) {
                if (typeIndex == ZOKUSEI_DATA_ID_MYSTERY) continue;
                if (fightTrainerAiGetFightPokemonZokuseiDataIdWazaJoutaiDataId(trainer, candidatePokemon, typeIndex, WEAKNESS_PROBE_POWER) != JOUTAI_MOVE_SUPER_EFFECTIVE) continue;
                for (partyIndex = 0; partyIndex < fightPokemonNum; partyIndex++) {
                    FightPokemon *ally = fightPokemonAry[partyIndex];
                    if (ally == 0) continue;
                    FIGHT_TRAINER *allyTrainer = fightFloorGetFightPokemonPtrToFightTrainerPtr(0, ally);
                    if (allyTrainer == 0) continue;
                    u8 irekaeState = fightTrainerCheckCanIrekaeFightPokemon(allyTrainer, ally);
                    if (irekaeState == FIGHT_TRAINER_IREKAE_CANNOT_FIGHT) continue;
                    if (irekaeState != FIGHT_TRAINER_IREKAE_FIGHT_OUT && irekaeState != FIGHT_TRAINER_IREKAE_REFUSED) continue;
                    if (fightTrainerAiGetFightPokemonZokuseiDataIdWazaJoutaiDataId(trainer, ally, typeIndex, WEAKNESS_PROBE_POWER) == JOUTAI_MOVE_SUPER_EFFECTIVE) {
                        valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_MIKATA_TO_ONAZI_YOWAI_ZOKUSEI);
                    }
                }
            }
        }
        u16 tokuseiAddsubDataId = fightTrainerAiGetFightPokemonIrekaeDasuTokuseiAddsubDataId(trainer, candidatePokemon);
        if (tokuseiAddsubDataId != AI_ADDSUB_NONE) {
            valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, tokuseiAddsubDataId);
        }
        if (tenkou == FIGHT_WEATHER_RAIN) {
            if (fightTrainerAiIsFightPokemonTokuseiDataId(trainer, candidatePokemon, TOKUSEI_DATA_ID_SWIFT_SWIM) == 1 || fightTrainerAiIsFightPokemonTokuseiDataId(trainer, candidatePokemon, TOKUSEI_DATA_ID_RAIN_DISH) == 1) {
                valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_TENKOU_AME);
            }
        } else if (tenkou == FIGHT_WEATHER_SUNLIGHT) {
            if (fightTrainerAiIsFightPokemonTokuseiDataId(trainer, candidatePokemon, TOKUSEI_DATA_ID_CHLOROPHYLL) == 1) {
                valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_TENKOU_HARE);
            }
        } else if (tenkou == FIGHT_WEATHER_SANDSTORM) {
            u8 tenkouFlag = 0;
            if (fightTrainerAiIsFightPokemonTokuseiDataId(trainer, candidatePokemon, TOKUSEI_DATA_ID_SAND_VEIL) == 1) tenkouFlag = 1;
            if (fightTrainerAiIsFightPokemonZokuseiDataId(trainer, candidatePokemon, ZOKUSEI_DATA_ID_STEEL) == 1 || fightTrainerAiIsFightPokemonZokuseiDataId(trainer, candidatePokemon, ZOKUSEI_DATA_ID_ROCK) == 1
                || fightTrainerAiIsFightPokemonZokuseiDataId(trainer, candidatePokemon, ZOKUSEI_DATA_ID_GROUND) == 1) {
                tenkouFlag = 1;
            }
            if (tenkouFlag == 1) {
                valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_TENKOU_SUNAARASI);
            }
        } else if (tenkou == FIGHT_WEATHER_HAIL) {
            if (fightTrainerAiIsFightPokemonZokuseiDataId(trainer, candidatePokemon, ZOKUSEI_DATA_ID_ICE) == 1) {
                valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_TENKOU_ARARE);
            }
        }
        for (enemyIndex = 0; enemyIndex < enemyNum; enemyIndex++) {
            enemy = enemies[enemyIndex];
            if (enemy == 0) continue;
            if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemy, JOUTAI_CONTINUING_MOVE) == 1) {
                u16 motoWazaDataId = fightOutPokemon_GetMotoWazaDataId(enemy);
                s32 damage = fightTrainerAiWazaDoWazaDamageFightPokemonFunc(trainer, enemy,
                    motoWazaDataId, candidatePokemon, FIGHT_AI_DAMAGE_TARGET_SPECIFIED);
                if (damage >= pokemon_GetHp(fightPokemon_GetPokemonBuffPtr(candidatePokemon))) {
                    valueAry[candidateIndex] = fightTrainerAiAddValueByAddsubDataId(valueAry[candidateIndex], trainer, AI_ADDSUB_IREKAE_TEKI_CONTINUING_MOVE_DAMAGE);
                }
            }
        }
        if (dbgMenuFightGetFightTrainerAiLastValueReviseFlag() == 1) {
            u16 randomValue = HSD_Rand();
            valueAry[candidateIndex] = fightTrainerAiAddValue(valueAry[candidateIndex], randomValue % (lastValueRevise * 2 + 1) - lastValueRevise);
        }
    }
    s32 selectedIndex = fightTrainerAiGetValueAryMaxBanme(valueAry, irekaeNum, RANDOMIZE_SCORE_TIES);
    if (selectedIndex < 0) return FIGHT_OUT_POKEMON_IREKAE_TARGET_NONE;
    FightPokemon *selectedPokemon = irekaePokemonAry[selectedIndex];
    if (selectedPokemon == 0) return FIGHT_OUT_POKEMON_IREKAE_TARGET_NONE;
    fightFloorGetFightPokemonPtrToFightTrainerPtr(0, selectedPokemon);
    return fightPokemon_GetEntryId(selectedPokemon);
}

s32 fightTrainerAiGetFightPokemonIrekaeModosuValue(FIGHT_TRAINER *trainer, FightOutPokemon *pokemon, u16 fightType)
{
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    u16 wazaDataIdAry[FIGHT_AI_WAZA_LIST_CAPACITY];
    u16 enemyIndex;
    u16 wazaDataId;
    u16 wazaIndex;
    s32 value;
    u8 canDefeatEnemy;

    fightTrainerDB_GetAiDataId(fightTrainer_GetFightTrainerDataId(trainer));
    value = 0;
    fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, pokemon);
    u16 basisSubayasa = fightTrainerAiGetFightOutPokemonBasisSubayasa(trainer, pokemon);
    u16 wazaCount = fightTrainerAiGetFightOutPokemonWazaDataIdAry(trainer, pokemon, wazaDataIdAry, 0,
        CHECK_WAZA_USABILITY);
    u16 enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    canDefeatEnemy = 0;
    u8 skipNoHitPenalty = 0;
    for (enemyIndex = 0; enemyIndex < enemyCount; enemyIndex++) {
        FightOutPokemon *enemy = enemies[enemyIndex];
        if (enemy == 0) {
            continue;
        }
        u16 enemyHp = fightTrainerAiGetFightOutPokemonNowHp(trainer, enemy);
        for (wazaIndex = 0; wazaIndex < wazaCount; wazaIndex++) {
            wazaDataId = wazaDataIdAry[wazaIndex];
            if (wazaDataId == WAZA_DATA_ID_NONE || wazaDataId == WAZA_SHADOW_SPECIAL) {
                continue;
            }
            u8 hitResult = fightTrainerAiWazaDoWazaHitFunc(trainer, pokemon, wazaDataId, enemy);
            if (hitResult == WAZA_HIT_SUCCESS) {
                skipNoHitPenalty = 1;
            }
            if (fightTrainerAiIsFightOutPokemonJoutaiKie(trainer, enemy) == 1) {
                skipNoHitPenalty = 1;
            }
            if (fightTrainerAiIsWazaTypeId(trainer, wazaDataId, WAZA_TYPE_ID_IRYOKU)
                && enemyHp < fightTrainerAiWazaDoWazaDamageFunc(trainer, pokemon, wazaDataId,
                    enemy, FIGHT_AI_DAMAGE_TARGET_SPECIFIED)
                && hitResult == WAZA_HIT_SUCCESS) {
                canDefeatEnemy = 1;
            }
        }
    }
    if (fightTrainerAiGetFightOutPokemonKeyPlayerFlag(trainer, pokemon)) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KEY_PLAYER);
    }
    if (fightTrainerAiIsFightOutPokemonNokoriHpHikui(trainer, pokemon) == 0) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_NOT_NOKORI_HP_HIKUI);
    } else if (fightTrainerAiGetFightOutPokemonKeyPlayerFlag(trainer, pokemon)) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_KEY_PLAYER_NOKORI_HP_HIKUI);
    }
    if (fightTrainerAiIsFightOutPokemonAllAbiCntTakai(trainer, pokemon) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ALL_ABI_CNT_TAKAI);
    }
    if (fightTrainerAiIsFightOutPokemonAllAbiCntHikui(trainer, pokemon) == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_ALL_ABI_CNT_HIKUI);
    }
    if (!skipNoHitPenalty) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_WAZA_HIT_NASI);
    }
    if (canDefeatEnemy == 1) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TEKI_TAOSERU);
    }
    if (fightTrainerAiIsFightOutPokemonNokoriHpHikui(trainer, pokemon) == 1) {
        for (u16 speedCheckIndex = 0; speedCheckIndex < enemyCount; speedCheckIndex++) {
            if (enemies[speedCheckIndex] == 0) {
                continue;
            }
            if (fightTrainerAiGetFightOutPokemonBasisSubayasa(trainer, enemies[speedCheckIndex]) > basisSubayasa) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TEKI_SUBAYASA_TAKAI);
            }
        }
    }
    u16 addsubDataId = fightTrainerAiGetFightOutPokemonIrekaeJoutaiBadJoutaiAddsbuDataId(trainer, pokemon);
    if (addsubDataId != AI_ADDSUB_NONE) {
        value = fightTrainerAiAddValueByAddsubDataId(value, trainer, addsubDataId);
    }
    for (enemyIndex = 0; enemyIndex < enemyCount; enemyIndex++) {
        FightOutPokemon *enemy = enemies[enemyIndex];
        if (enemy == 0) {
            continue;
        }
        if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, enemy, JOUTAI_CONTINUING_MOVE) == 1) {
            s32 damage = fightTrainerAiWazaDoWazaDamageFunc(trainer, pokemon,
                fightOutPokemon_GetMotoWazaDataId(enemy), enemy, FIGHT_AI_DAMAGE_TARGET_SPECIFIED);
            if (damage >= fightOutPokemonNowHpWaruValue(pokemon, UNSCALED_HP_DIVISOR)) {
                value = fightTrainerAiAddValueByAddsubDataId(value, trainer, AI_ADDSUB_TEKI_CONTINUING_MOVE_DAMAGE);
            }
        }
    }
    return value;
}

u16 fightTrainerAiGetFightPokemonIrekaeDasuTokuseiAddsubDataId(FIGHT_TRAINER *trainer,
    FightPokemon *pokemon)
{
    FightOutPokemon *enemies[FIGHT_OUT_POKEMON_COUNT];
    u8 weather = fightTrainerAiGetFightFloorNowTenkouDataId(trainer, 0, CHECK_WEATHER_ABILITIES);
    const u16 traceExcludedAbilities[] = {
        TOKUSEI_DATA_ID_STENCH,
        TOKUSEI_DATA_ID_DRIZZLE,
        TOKUSEI_DATA_ID_ILLUMINATE,
        TOKUSEI_DATA_ID_TRACE,
        TOKUSEI_DATA_ID_SAND_STREAM,
        TOKUSEI_DATA_ID_RUN_AWAY,
        TOKUSEI_DATA_ID_PICKUP,
        TOKUSEI_DATA_ID_TRUANT,
        TOKUSEI_DATA_ID_FORECAST,
        TOKUSEI_DATA_ID_DROUGHT
    };
    u16 enemyCount = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, trainer, enemies,
        FIGHT_FLOOR_TRAINER_SIDE_OPPOSING, FIGHT_FLOOR_VALID_ONLY_DEPLOYED);
    u16 enemyIndex;
    u16 abilityIndex;

    if (fightTrainerAiIsFightPokemonTokuseiDataId(trainer, pokemon, TOKUSEI_DATA_ID_INTIMIDATE) == 1) {
        for (enemyIndex = 0; enemyIndex < enemyCount; enemyIndex++) {
            u16 phyAtk = fightTrainerAiGetFightOutPokemonBasisPhyAtk(trainer, enemies[enemyIndex]);
            u16 speAtk = fightTrainerAiGetFightOutPokemonBasisSpeAtk(trainer, enemies[enemyIndex]);
            if (phyAtk >= speAtk) {
                return AI_ADDSUB_TOKUSEI_IKAKU;
            }
        }
    }
    if (fightTrainerAiIsFightPokemonTokuseiDataId(trainer, pokemon, TOKUSEI_DATA_ID_TRACE) == 1) {
        for (enemyIndex = 0; enemyIndex < enemyCount; enemyIndex++) {
            u8 hasExcludedAbility = 0;
            for (abilityIndex = 0;
                 abilityIndex < sizeof(traceExcludedAbilities) / sizeof(traceExcludedAbilities[0]);
                 abilityIndex++) {
                if (fightTrainerAiIsFightOutPokemonTokuseiDataId(trainer, enemies[enemyIndex],
                        traceExcludedAbilities[abilityIndex]) == 1) {
                    hasExcludedAbility = 1;
                    break;
                }
            }
            if (hasExcludedAbility != 1) {
                return AI_ADDSUB_TOKUSEI_TRACE;
            }
        }
    }
    if (weather != FIGHT_WEATHER_NONE) {
        if (fightTrainerAiIsFightPokemonTokuseiDataId(trainer, pokemon, TOKUSEI_DATA_ID_AIR_LOCK) == 1) {
            return AI_ADDSUB_TOKUSEI_AIR_LOCK;
        }
        if (fightTrainerAiIsFightPokemonTokuseiDataId(trainer, pokemon, TOKUSEI_DATA_ID_CLOUD_NINE) == 1) {
            return AI_ADDSUB_TOKUSEI_CLOUD_NINE;
        }
    }
    return AI_ADDSUB_NONE;
}

u16 fightTrainerAiGetFightOutPokemonIrekaeJoutaiBadJoutaiAddsbuDataId(FIGHT_TRAINER *trainer,
    FightOutPokemon *pokemon)
{
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_CONFUSION) == 1) {
        return AI_ADDSUB_KONRAN;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_INFATUATION) == 1) {
        return AI_ADDSUB_MERO;
    }
    s8 kaisuu = fightOutPokemonGetKaisuuJoutaiDataId(pokemon, JOUTAI_PERISH_SONG);
    s8 nowKaisuu = fightOutPokemonGetNowKaisuuJoutaiDataId(pokemon, JOUTAI_PERISH_SONG);
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_PERISH_SONG) == 1
        && fightTrainerAiIsFightOutPokemonNokoriHpHikui(trainer, pokemon) == 0
        && nowKaisuu + 1 >= kaisuu) {
        return AI_ADDSUB_PERISH_SONG;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_PARTIAL_TRAPPING) == 1) {
        return AI_ADDSUB_PARTIAL_TRAPPING;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_AKUMU) == 1) {
        return AI_ADDSUB_AKUMU;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_CURSE) == 1) {
        return AI_ADDSUB_NOROI;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_FORESIGHT) == 1) {
        return AI_ADDSUB_MIYABURU;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_TORMENT) == 1) {
        return AI_ADDSUB_TORMENT;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_LEECH_SEED) == 1) {
        return AI_ADDSUB_YADORIGI;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_LOCK_ON) == 1) {
        return AI_ADDSUB_LOCK_ON;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_DROWSY) == 1) {
        return AI_ADDSUB_AKUBI;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_IMPRISON) == 1) {
        return AI_ADDSUB_HUUIN;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_GRUDGE) == 1) {
        return AI_ADDSUB_ONNEN;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_DISABLE) == 1) {
        return AI_ADDSUB_DISABLE;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_ENCORE) == 1) {
        return AI_ADDSUB_ENCORE;
    }
    if (fightTrainerAiIsFightOutPokemonJoutaiDataId(trainer, pokemon, JOUTAI_TYOUHATU) == 1) {
        return AI_ADDSUB_TYOUHATU;
    }
    return AI_ADDSUB_NONE;
}
