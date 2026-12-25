#include <app/fight/fightAbicnt.h>
#include <GSmsg.h>
#include <fightPokemon.h>
#include <fightFloor.h>
#include <fightPokemonBios.h>
#include <fightPokemonEnemy.h>
#include <fightSeq.h>
#include <fightSide.h>
#include <fightTarget.h>
#include <fightTrainer.h>
#include <hero.h>
#include <itemData.h>
#include <joutaiData.h>
#include <sequence.h>
#include <battleGrid.h>
#include <relglobal.h>
#include <fightItem.h>
#include <fightWaza.h>
#include <FightResult.h>
#include <fight.h>
#include <wazaSequence.h>
#include <GSsndPlayback.h>
#include <fightMenu.h>
#include <GSthread.h>
#include <itemBios.h>
#include <menuPokemon.h>
#include <dbgMenuFight.h>
#include <menu.h>
#include <menuSub.h>
#include <menuWazaStatus.h>
#include <winMsg.h>
#include <msgctrl.h>
#include <app/fight/fightKind.h>
#include <pokemonDB.h>
#include <pokemonPkxIds.h>
#include <waza.h>
#include <genericWzxIds.h>
#include <messageIds.h>
#include <musyx/musyx.h>
#include <soundIds.h>
#include <GSsnd.h>
#include <fightTrainerAi.h>

namespace {

const u16 FIGHT_OUT_POKEMON_INITIAL_TURN_COUNT = 2;
const u8 CAPTURE_MAX_SHAKES = 3;
const u8 CAPTURE_SUCCESS_COUNT = CAPTURE_MAX_SHAKES + 1;
const f32 WILD_FAINT_FADE_SECONDS = 0.5f;
const u8 DAMAGE_FLASH_COUNT = 8;
const s32 DAMAGE_FLASH_VISIBLE_FRAMES = 3;
const s32 DAMAGE_FLASH_HIDDEN_FRAMES = 2;

}

FightOutPokemon *_fightOutPokemonCheckFightActionSelectSub(FightOutPokemon *pokemon, u16 wazaDataId, u16 fightType);
u8 _fightOutPokemonRegWzxFreeSub(void *target, u16 fightType, void *argument);
PokemonPkxID _fightOutPokemonGetTenkiyaPkxDataId(u16 tenkou);

struct FightStatStageTable {
    u16 statusIds[7];
};

struct FightJoutaiKieTable {
    u16 joutaiIds[3];
};

struct FightJoutaiKeepTable {
    u16 joutaiIds[9];
};

struct FightNoAttackStatusTable {
    u16 statusIds[9];
};

struct FightHensinStatusTable {
    u16 statusIds[14];
};

struct FightHensinAfterLevelUpStatusTable {
    u16 statusIds[18];
};

static inline FightStatStageTable getInitAbiCntAllTable(void)
{
    FightStatStageTable table = {{
        POKEMON_STATUS_FIELD_ATTACK_STAGE,
        POKEMON_STATUS_FIELD_DEFENSE_STAGE,
        POKEMON_STATUS_FIELD_SP_ATTACK_STAGE,
        POKEMON_STATUS_FIELD_SP_DEFENSE_STAGE,
        POKEMON_STATUS_FIELD_SPEED_STAGE,
        POKEMON_STATUS_FIELD_ACCURACY_STAGE,
        POKEMON_STATUS_FIELD_EVASION_STAGE
    }};

    return table;
}

static inline FightStatStageTable getCopyAllAbiCntTable(void)
{
    FightStatStageTable table = {{
        POKEMON_STATUS_FIELD_ATTACK_STAGE,
        POKEMON_STATUS_FIELD_DEFENSE_STAGE,
        POKEMON_STATUS_FIELD_SP_ATTACK_STAGE,
        POKEMON_STATUS_FIELD_SP_DEFENSE_STAGE,
        POKEMON_STATUS_FIELD_SPEED_STAGE,
        POKEMON_STATUS_FIELD_ACCURACY_STAGE,
        POKEMON_STATUS_FIELD_EVASION_STAGE
    }};

    return table;
}

static inline FightStatStageTable getAllAbiCntTable(void)
{
    FightStatStageTable table = {{
        POKEMON_STATUS_FIELD_ATTACK_STAGE,
        POKEMON_STATUS_FIELD_DEFENSE_STAGE,
        POKEMON_STATUS_FIELD_SP_ATTACK_STAGE,
        POKEMON_STATUS_FIELD_SP_DEFENSE_STAGE,
        POKEMON_STATUS_FIELD_SPEED_STAGE,
        POKEMON_STATUS_FIELD_ACCURACY_STAGE,
        POKEMON_STATUS_FIELD_EVASION_STAGE
    }};

    return table;
}

static inline FightJoutaiKeepTable getInitJoutaiKeepTable(void)
{
    FightJoutaiKeepTable table = {{
        JOUTAI_CONTINUING_MOVE,
        JOUTAI_PETAL_DANCE,
        JOUTAI_UPROAR,
        JOUTAI_THRASH,
        JOUTAI_FLYING,
        JOUTAI_DIGGING,
        JOUTAI_DIVING,
        JOUTAI_FURY_CUTTER,
        JOUTAI_ROLLOUT
    }};

    return table;
}

static inline FightNoAttackStatusTable getCheckNoAttackFlagTable(void)
{
    FightNoAttackStatusTable table = {{
        POKEMON_STATUS_FIELD_MAHI_NO_ATTACK_FLAG,
        POKEMON_STATUS_FIELD_OUT_WAZA_KOUKANAI_FLAG,
        POKEMON_STATUS_FIELD_HUUN_NO_ATTACK_FLAG,
        POKEMON_STATUS_FIELD_MERO_MERO_NO_ATTACK_FLAG,
        POKEMON_STATUS_FIELD_KANASHIBARI_NO_ATTACK_FLAG,
        POKEMON_STATUS_FIELD_CHOUHATSU_NO_ATTACK_FLAG,
        POKEMON_STATUS_FIELD_ICHAMON_NO_ATTACK_FLAG,
        POKEMON_STATUS_FIELD_HIRUMU_NO_ATTACK_FLAG,
        POKEMON_STATUS_FIELD_KONRAN_MYSELF_ATTACK_FLAG
    }};

    return table;
}

static inline FightHensinStatusTable getCopyHensinStatusTable(void)
{
    FightHensinStatusTable table = {{
        POKEMON_STATUS_FIELD_SPECIES,
        POKEMON_STATUS_FIELD_ATTACK,
        POKEMON_STATUS_FIELD_DEFENSE,
        POKEMON_STATUS_FIELD_SP_ATTACK,
        POKEMON_STATUS_FIELD_SP_DEFENSE,
        POKEMON_STATUS_FIELD_SPEED,
        POKEMON_STATUS_FIELD_HP_IV,
        POKEMON_STATUS_FIELD_ATTACK_IV,
        POKEMON_STATUS_FIELD_DEFENSE_IV,
        POKEMON_STATUS_FIELD_SP_ATTACK_IV,
        POKEMON_STATUS_FIELD_SP_DEFENSE_IV,
        POKEMON_STATUS_FIELD_SPEED_IV,
        POKEMON_STATUS_FIELD_TAMAGO_FLAG,
        POKEMON_STATUS_FIELD_ABILITY_SLOT
    }};

    return table;
}

static inline FightStatStageTable getCopyHensinWazaStatusTable(void)
{
    FightStatStageTable table = {{
        POKEMON_STATUS_FIELD_ATTACK_STAGE,
        POKEMON_STATUS_FIELD_DEFENSE_STAGE,
        POKEMON_STATUS_FIELD_SP_ATTACK_STAGE,
        POKEMON_STATUS_FIELD_SP_DEFENSE_STAGE,
        POKEMON_STATUS_FIELD_SPEED_STAGE,
        POKEMON_STATUS_FIELD_ACCURACY_STAGE,
        POKEMON_STATUS_FIELD_EVASION_STAGE
    }};

    return table;
}

static inline FightHensinAfterLevelUpStatusTable getHensinStatusAfterLevelUpTable(void)
{
    FightHensinAfterLevelUpStatusTable table = {{
        POKEMON_STATUS_FIELD_LEVEL,
        POKEMON_STATUS_FIELD_HP,
        POKEMON_STATUS_FIELD_HP_MAX,
        POKEMON_STATUS_FIELD_ATTACK,
        POKEMON_STATUS_FIELD_DEFENSE,
        POKEMON_STATUS_FIELD_SP_ATTACK,
        POKEMON_STATUS_FIELD_SP_DEFENSE,
        POKEMON_STATUS_FIELD_SPEED,
        POKEMON_STATUS_FIELD_HP_EFFORT,
        POKEMON_STATUS_FIELD_ATTACK_EFFORT,
        POKEMON_STATUS_FIELD_DEFENSE_EFFORT,
        POKEMON_STATUS_FIELD_SP_ATTACK_EFFORT,
        POKEMON_STATUS_FIELD_SP_DEFENSE_EFFORT,
        POKEMON_STATUS_FIELD_SPEED_EFFORT,
        POKEMON_STATUS_FIELD_FRIEND_LEVEL,
        POKEMON_STATUS_FIELD_POOL_FRIEND,
        POKEMON_STATUS_FIELD_EXP,
        POKEMON_STATUS_FIELD_POOL_EXP
    }};

    return table;
}

static inline FightJoutaiKieTable getIsJoutaiKieTable(void)
{
    FightJoutaiKieTable table = {{
        JOUTAI_FLYING,
        JOUTAI_DIGGING,
        JOUTAI_DIVING
    }};

    return table;
}

static inline FightJoutaiKieTable getInitJoutaiKieTable(void)
{
    FightJoutaiKieTable table = {{
        JOUTAI_FLYING,
        JOUTAI_DIGGING,
        JOUTAI_DIVING
    }};

    return table;
}

extern "C" {

u8 fightNonTrainerPokemonIsActiveFlag;

void fightPokemonSetNonTrainerPokemonIsActiveFlag(u8 flag)
{
    fightNonTrainerPokemonIsActiveFlag = flag;
}

u8 fightPokemonGetNonTrainerPokemonIsActiveFlag(void)
{
    return fightNonTrainerPokemonIsActiveFlag;
}

void fightOutPokemonGetRndStatus(FightOutPokemon *pokemon, u32 *random1, u32 *random2)
{
    Pokemon *pokemonPtr;
    u32 rnd1;
    u32 rnd2;
    u8 kaisuu;
    u8 nowKaisuu;
    u16 idBuff;

    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_HENSHIN) == 1) {
        rnd1 = fightOutPokemonGetBuffJoutaiDataId(pokemon, JOUTAI_HENSHIN);
        kaisuu = (u8)fightOutPokemonGetKaisuuJoutaiDataId(pokemon, JOUTAI_HENSHIN);
        nowKaisuu = (u8)fightOutPokemonGetNowKaisuuJoutaiDataId(pokemon, JOUTAI_HENSHIN);
        idBuff = (u16)fightOutPokemonGetIdBuffJoutaiDataId(pokemon, JOUTAI_HENSHIN);
        rnd2 = kaisuu | nowKaisuu << 8 | idBuff << 16;
    } else {
        pokemonPtr = fightOutPokemonGetPokemonPtr(pokemon);
        rnd2 = pokemon_GetCatchTrainerRnd(pokemonPtr);
        rnd1 = pokemon_GetRnd(pokemonPtr);
    }
    if (random1 != NULL) {
        *random1 = rnd1;
    }
    if (random2 != NULL) {
        *random2 = rnd2;
    }
}

void fightOutPokemonToMenuPokemonStatus(FightOutPokemon *pokemon, MENU_POKEMON_STATUS *status)
{
    Pokemon *motoPokemon;
    FightPokemon *fightPokemon;
    s8 rareOverride;
    Pokemon pokemonCopy;

    rareOverride = -1;
    fightPokemon = fightOutPokemon_GetFightPokemonPtr(pokemon);

    pokemonBiosCopy(&pokemonCopy, fightPokemonGetPokemonPtr(fightPokemon));
    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_HENSHIN) == 1) {
        u32 rnd1;
        u32 rnd2;
        fightOutPokemonGetRndStatus(pokemon, &rnd1, &rnd2);
        pokemon_SetRnd(&pokemonCopy, rnd1);
        pokemon_SetCatchTrainerRnd(&pokemonCopy, rnd2);
        rareOverride = pokemonCheckRare2(fightPokemonGetPokemonPtr(
            fightOutPokemon_GetMotoFightPokemonPtr(pokemon)));
    }
    pokemonToMenuPokemonStatus(&pokemonCopy, fightPokemon, status, rareOverride);
    motoPokemon = fightPokemonGetPokemonPtr(
        fightOutPokemon_GetMotoFightPokemonPtr(pokemon));
    if (motoPokemon != NULL) {
        pokemonToMenuPokemonStatusSubBar(motoPokemon, status);
        status->mSex = menuSubGetPokemonSexForFightDisp(motoPokemon);
    }
    status->mHideSubbar = 1;
    if (fightOutPokemonIsGcHeroFightOutPokemon(pokemon) == 1) {
        status->mHideSubbar = 0;
    }
    if (fightFloor_GetFightKindPokemonStatusMenuSubbarFlag(NULL) == 0) {
        status->mHideSubbar = 1;
    }
    status->mHideLevelInfo = 0;
}

void fightOutPokemonToMenuWazaStatus(FightOutPokemon *pokemon, MENU_WAZA_STATUS *status)
{
    fightPokemonToMenuWazaStatus(fightOutPokemon_GetFightPokemonPtr(pokemon), status);
    status->fightOutPokemon = pokemon;
}

void fightPokemonToMenuWazaStatus(FightPokemon *pokemon, MENU_WAZA_STATUS *status)
{
    Pokemon *pokemonPtr = fightPokemonGetPokemonPtr(pokemon);
    if (pokemonPtr != NULL) {
        pokemonToMenuWazaStatus(pokemonPtr, status);
    }
}

void fightPokemonToMenuLvupStatus(FightPokemon *pokemon, MENU_LVUP_STATUS *status)
{
    if (pokemon == NULL) {
        return;
    }
    if (status == NULL) {
        return;
    }
    Pokemon *pokemonPtr = fightPokemonGetPokemonPtr(pokemon);
    status->mHp = pokemon_GetMaxHp(pokemonPtr);
    status->mAttack = pokemon_GetPhyAtk(pokemonPtr);
    status->mDefense = pokemon_GetPhyDef(pokemonPtr);
    status->mSpAttack = pokemon_GetSpeAtk(pokemonPtr);
    status->mSpDefense = pokemon_GetSpeDef(pokemonPtr);
    status->mSpeed = pokemon_GetNimbleness(pokemonPtr);
    status->mShowPlus = 0;
}

void fightOutPokemonAddFightOutPokemonEnemyDamage(FightOutPokemon *target,
                                                  FightOutPokemon *attacker, u16 damage)
{
    FightOutPokemonEnemy *enemy;

    if (target != NULL && attacker != NULL && target != attacker) {
        enemy = fightOutPokemonEnemySearchAry(
            fightOutPokemon_GetFightOutPokemonEnemyPtr(attacker, 0), 4, target);
        if (enemy != NULL) {
            u16 newDamage = fightOutPokemonEnemyBiosGetDamage(enemy);
            newDamage += damage;
            fightOutPokemonEnemyBiosSetDamage(enemy, newDamage);
        }
    }
}

void fightOutPokemonSetHensinStatusAfterLevelUp(FightOutPokemon *pokemon)
{
    FightHensinAfterLevelUpStatusTable table = getHensinStatusAfterLevelUpTable();
    u8 i;

    for (i = 0; i < 18; i++) {
        fightOutPokemonSetHensinPokemonStatusId(pokemon, table.statusIds[i], 0, 1);
    }
}

void fightOutPokemonSetHensinFightPokemonStatusId(FightOutPokemon *pokemon, u16 statusId, u8 flag)
{
    FightPokemon *source;
    FightPokemon *destination;

    if (flag == 1) {
        source = fightOutPokemon_GetMotoFightPokemonPtr(pokemon);
        destination = fightOutPokemon_GetFightPokemonHensinBuffPtr(pokemon);
    } else {
        source = fightOutPokemon_GetFightPokemonHensinBuffPtr(pokemon);
        destination = fightOutPokemon_GetMotoFightPokemonPtr(pokemon);
    }
    if (source != NULL && destination != NULL) {
        s32 status = pokemonGetStatus(source, 0, statusId, 0);
        pokemonSetStatus(destination, 0, statusId, 0, status);
    }
}

void fightOutPokemonSetHensinPokemonStatusId(FightOutPokemon *pokemon, u16 statusId, u16 index,
                                             u8 flag)
{
    FightPokemon *source;
    FightPokemon *destination;

    if (flag == 1) {
        source = fightOutPokemon_GetMotoFightPokemonPtr(pokemon);
        destination = fightOutPokemon_GetFightPokemonHensinBuffPtr(pokemon);
    } else {
        source = fightOutPokemon_GetFightPokemonHensinBuffPtr(pokemon);
        destination = fightOutPokemon_GetMotoFightPokemonPtr(pokemon);
    }
    if (source == NULL) {
        return;
    }
    if (destination == NULL) {
        return;
    }
    Pokemon *sourcePokemon = fightPokemonGetPokemonPtr(source);
    Pokemon *destinationPokemon = fightPokemonGetPokemonPtr(destination);
    if (statusId == POKEMON_STATUS_CONDITION) {
        destinationPokemon->copyCondition(sourcePokemon);
    } else if (statusId == POKEMON_STATUS_FIELD_REVERSE_MODE) {
        destinationPokemon->setReversMode(sourcePokemon->isReversMode());
    } else {
        s32 status = pokemonGetStatus(sourcePokemon, 0, statusId, index);
        pokemonSetStatus(destinationPokemon, 0, statusId, index, status);
    }
}

void fightOutPokemonCopyHensinStatus(FightOutPokemon *source, FightOutPokemon *destination)
{
    FightHensinStatusTable statusTable = getCopyHensinStatusTable();
    FightStatStageTable wazaStatusTable = getCopyHensinWazaStatusTable();
    u8 i;
    s32 status;

    if (source == NULL) {
        return;
    }
    if (destination == NULL) {
        return;
    }
    Pokemon *sourcePokemon = fightOutPokemonGetPokemonPtr(source);
    Pokemon *destinationPokemon = fightOutPokemonGetPokemonPtr(destination);
    for (i = 0; i < 14; i++) {
        status = pokemonGetStatus(sourcePokemon, 0, statusTable.statusIds[i], 0);
        pokemonSetStatus(destinationPokemon, 0, statusTable.statusIds[i], 0, status);
    }
    for (i = 0; i < 4; i++) {
        u16 wazaId = (u16)pokemon_GetPokemonWazaDataId(sourcePokemon, i);
        pokemon_SetPokemonWazaDataId(destinationPokemon, i, wazaId);
        if (wazaDB_GetPp(wazaId) < 5) {
            pokemon_SetPokemonWazaPp(destinationPokemon, i, wazaDB_GetPp(wazaId));
        } else {
            pokemon_SetPokemonWazaPp(destinationPokemon, i, 5);
        }
    }
    for (i = 0; i < 7; i++) {
        pokemonSetStatus(destination, 0, wazaStatusTable.statusIds[i], 0,
                         pokemonGetStatus(source, 0, wazaStatusTable.statusIds[i], 0));
    }
    fightOutPokemonSetTokuseiDataId(destination, fightOutPokemonGetTokuseiDataId(source));
    for (i = 0; i < 2; i++) {
        fightOutPokemonSetZokuseiDataId(destination, i,
                                        fightOutPokemonGetZokuseiDataId(source, i));
    }
}

u8 fightOutPokemonUseHensinBuff(FightOutPokemon *pokemon)
{
    if (pokemon == NULL) {
        return 0;
    }
    FightPokemon *moto = fightOutPokemon_GetMotoFightPokemonPtr(pokemon);
    FightPokemon *hensin = fightOutPokemon_GetFightPokemonHensinBuffPtr(pokemon);
    if (moto == NULL) {
        return 0;
    }
    if (hensin == NULL) {
        return 0;
    }
    *hensin = *moto;
    fightOutPokemon_SetFightPokemonPtr(pokemon, hensin);
    return 1;
}

u8 fightOutPokemonIsUseHensinBuff(FightOutPokemon *pokemon)
{
    if (pokemon == NULL) {
        return 0;
    }
    FightPokemon *fightPokemon = fightOutPokemon_GetFightPokemonPtr(pokemon);
    FightPokemon *hensin = fightOutPokemon_GetFightPokemonHensinBuffPtr(pokemon);
    return fightPokemon == hensin;
}

void fightOutPokemonSetJoutaiMigawariHp(FightOutPokemon *pokemon, u32 hp)
{
    if (pokemon != NULL && fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_SUBSTITUTE) == 1) {
        fightOutPokemonSetBuffJoutaiDataId(pokemon, JOUTAI_SUBSTITUTE, hp);
    }
}

s32 fightOutPokemonGetJoutaiMigawariHp(FightOutPokemon *pokemon)
{
    if (pokemon == NULL) {
        return 0;
    }
    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_SUBSTITUTE) == 1) {
        return fightOutPokemonGetBuffJoutaiDataId(pokemon, JOUTAI_SUBSTITUTE);
    }
    return 0;
}

u8 fightOutPokemonCheckFightActionWazaSelect(FightOutPokemon *pokemon, u8 checkFlag)
{
    u8 fightType = (u8)fightFloor_GetFightType(NULL);

    if (pokemon == NULL) {
        return 0;
    }
    if (fightOutPokemonCheckFightOut(pokemon) == 0) {
        return 0;
    }
    Pokemon *pokemonPtr = fightOutPokemonGetPokemonPtr(pokemon);
    if (fightOutPokemonCheckWaruagaki(pokemon) == 1) {
        if (checkFlag != 0) {
            FightOutPokemon *target = fightSeqSelectDefensePokemonPtr(
                pokemon, WAZA_DATA_ID_STRUGGLE, fightType, 0, 1, 1, -1);
            u16 targetId = fightTargetGetTragetPtrToRelativeHostSideFightTargetId(
                target, fightType);
            fightOutPokemonCreateFightActionAttackWaza(
                pokemon, NULL, FIGHT_ACTION_KIND_FIGHT_OUT_POKEMON_WAZA, 0,
                fight_action_data_waza, WAZA_DATA_ID_STRUGGLE, targetId, -1, 1);
        }
        return 1;
    }
    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_ENCORE) == 1) {
        u16 idBuff = fightOutPokemonGetIdBuffJoutaiDataId(pokemon, JOUTAI_ENCORE);
        u32 buff = fightOutPokemonGetBuffJoutaiDataId(pokemon, JOUTAI_ENCORE);
        u16 wazaId = pokemon_GetPokemonWazaDataId(pokemonPtr, (u16)buff);
        wazaDB_GetPri(wazaId);
        if (checkFlag != 0) {
            if ((u16)idBuff != wazaId) {
                fightOutPokemonInitJoutaiDataId(pokemon, JOUTAI_ENCORE);
            }
            FightOutPokemon *target = fightSeqSelectDefensePokemonPtr(
                pokemon, wazaId, fightType, 0, 1, 1, -1);
            u16 targetId = fightTargetGetTragetPtrToRelativeHostSideFightTargetId(
                target, fightType);
            fightOutPokemonCreateFightActionAttackWaza(
                pokemon, NULL, FIGHT_ACTION_KIND_FIGHT_OUT_POKEMON_WAZA, 0,
                fight_action_data_waza, wazaId, targetId, (s8)buff, 1);
        }
        return 2;
    }
    return 0;
}

u8 fightOutPokemonCheckWaruagaki(FightOutPokemon *pokemon)
{
    if (fightOutPokemonGetOutOkWazaBanmeAry(pokemon, NULL) == 0) {
        return 1;
    }
    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_ENCORE) == 1) {
        u32 buff = fightOutPokemonGetBuffJoutaiDataId(pokemon, JOUTAI_ENCORE);
        if (fightOutPokemonCheckCanOutOkWazaBanme(pokemon, (u16)buff, 0, 0) != 0) {
            return 1;
        }
    }
    return 0;
}

u8 fightOutPokemonGetOutOkWazaBanmeAry(FightOutPokemon *pokemon, s16 *wazaBanmeAry)
{
    if (pokemon == NULL) {
        return 0;
    }
    u8 i;
    u8 count = 0;
    for (i = 0; i < 4; i++) {
        if (wazaBanmeAry != NULL) {
            wazaBanmeAry[i] = -1;
        }
    }
    count = 0;
    for (i = 0; i < 4; i++) {
        if (!pokemonWazaCheckValid(fightOutPokemonGetPokemonPtr(pokemon), i)) {
            continue;
        }
        u16 wazaId = pokemon_GetPokemonWazaDataId(fightOutPokemonGetPokemonPtr(pokemon), i);
        if (wazaId == 0 || wazaId == WAZA_DATA_ID_SHADOW_SPECIAL ||
            wazaId == WAZA_DATA_ID_NORMAL_END) {
            continue;
        }
        if (fightOutPokemonCheckCanOutOkWazaBanme(pokemon, i, 0, 0) == 0) {
            if (wazaBanmeAry != NULL) {
                wazaBanmeAry[count] = i;
            }
            count++;
        }
    }
    return count;
}

u8 fightOutPokemonCheckCanOutOkWazaBanme(FightOutPokemon *pokemon, u16 wazaIndex,
                                      u8 resetJoutaiKeep, u16 *forcedWazaId)
{
    Pokemon *pokemonPtr;
    u16 wazaDataId;
    u16 iryoku;
    u16 soubiDataId;
    u16 lastWazaDataId;
    u16 forced;
    u8 result = 0;

    if (pokemon == NULL) {
        return 6;
    }
    pokemonPtr = fightOutPokemonGetPokemonPtr(pokemon);
    wazaDataId = pokemon_GetPokemonWazaDataId(pokemonPtr, wazaIndex);
    iryoku = wazaDB_GetIryoku(wazaDataId);
    u8 pp = pokemon_GetPokemonWazaPp(pokemonPtr, wazaIndex);
    soubiDataId = fightOutPokemonGetSoubiItemSoubiDataId(pokemon);
    lastWazaDataId = fightOutPokemon_GetLastSelectWazaDataId(pokemon);

    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_DISABLE) == 1) {
        u16 disabledWaza = fightOutPokemonGetIdBuffJoutaiDataId(pokemon, JOUTAI_DISABLE);
        if (disabledWaza != 0 && disabledWaza == wazaDataId &&
            disabledWaza != WAZA_DATA_ID_SHADOW_SPECIAL) {
            result = 1;
        }
    }
    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_TORMENT) == 1) {
        if ((u16)wazaDataId == (u16)lastWazaDataId &&
            wazaDataId != WAZA_DATA_ID_STRUGGLE) {
            if (resetJoutaiKeep == 1) {
                fightOutPokemonInitJoutaiKeep(pokemon);
            }
            result = 2;
        }
    }
    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_TYOUHATU) == 1 && iryoku == 0) {
        result = 3;
    }
    if (fightFloorCheckHuuinWazaFightOutPokemon(NULL, pokemon, wazaDataId) == 1) {
        result = 4;
    }
    if (soubiDataId == ITEM_SOUBI_DATA_CHOICE_BAND) {
        if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_CHOICE_ITEM_LOCK) == 1) {
            forced = fightOutPokemonGetIdBuffJoutaiDataId(pokemon, JOUTAI_CHOICE_ITEM_LOCK);
        } else {
            forced = 0;
        }
        if (forced != 0 && forced != WAZA_DATA_ID_SHADOW_SPECIAL &&
            forced != WAZA_DATA_ID_INVALID && forced != wazaDataId) {
            result = 5;
        }
        if (forcedWazaId != NULL) {
            *forcedWazaId = forced;
        }
    }
    if (!pokemonWazaCheckValid(pokemonPtr, wazaIndex) || pp == 0) {
        result = 6;
    }
    return result;
}

u8 fightOutPokemonCheckNoAttackFlag(FightOutPokemon *pokemon)
{
    FightNoAttackStatusTable table = getCheckNoAttackFlagTable();
    u8 i;

    if (pokemon == NULL) {
        return 0;
    }
    for (i = 0; i < 9; i++) {
        if (pokemonGetStatus(pokemon, 0, table.statusIds[i], 0) == 1) {
            return 1;
        }
    }
    return 0;
}

void fightOutPokemonInitJoutaiKeep(FightOutPokemon *pokemon)
{
    FightJoutaiKeepTable table = getInitJoutaiKeepTable();
    u8 i;

    if (pokemon == NULL) {
        return;
    }
    for (i = 0; i < 9; i++) {
        if (fightOutPokemonIsJoutaiDataId(pokemon, table.joutaiIds[i]) == 1) {
            fightOutPokemonInitJoutaiDataId(pokemon, table.joutaiIds[i]);
        }
    }
}

void fightOutPokemonInitJoutaiKie(FightOutPokemon *pokemon)
{
    FightJoutaiKieTable table = getInitJoutaiKieTable();
    u8 i;

    if (pokemon == NULL) {
        return;
    }
    for (i = 0; i < 3; i++) {
        if (fightOutPokemonIsJoutaiDataId(pokemon, table.joutaiIds[i]) == 1) {
            fightOutPokemonInitJoutaiDataId(pokemon, table.joutaiIds[i]);
        }
    }
}

u16 fightOutPokemonIsJoutaiKie(FightOutPokemon *pokemon)
{
    FightJoutaiKieTable table = getIsJoutaiKieTable();
    u8 i;

    if (pokemon == NULL) {
        return 0;
    }
    for (i = 0; i < 3; i++) {
        if (fightOutPokemonIsJoutaiDataId(pokemon, table.joutaiIds[i]) == 1) {
            return table.joutaiIds[i];
        }
    }
    return 0;
}

u8 fightOutPokemonGetFightOutPokemonEnemyOumuWazaDataIdAry(FightOutPokemon *pokemon,
                                                            u16 *oumuWazaDataIdAry)
{
    FightOutPokemonEnemy *enemyAry;
    FightOutPokemonEnemy *enemy;
    u8 count;
    u8 i;

    if (pokemon == NULL) {
        return 0;
    }
    enemyAry = fightOutPokemon_GetFightOutPokemonEnemyPtr(pokemon, 0);
    for (i = 0; i < 4; i++) {
        if (oumuWazaDataIdAry != NULL) {
            oumuWazaDataIdAry[i] = 0;
        }
    }
    count = 0;
    for (i = 0; i < 4; i++) {
        enemy = &enemyAry[i];
        if (!fightOutPokemonEnemyCheckValid(enemy)) {
            continue;
        }
        u16 wazaDataId = fightOutPokemonEnemyBiosGetOumuWazaDataId(enemy);
        if (wazaDataId == 0 || wazaDataId == WAZA_DATA_ID_SHADOW_SPECIAL) {
            continue;
        }
        if (oumuWazaDataIdAry != NULL) {
            oumuWazaDataIdAry[count] = wazaDataId;
        }
        count++;
    }
    return count;
}

void fightOutPokemonSetOumuWazaDataId(FightOutPokemon *defender,
                                      FightOutPokemon *attacker, u16 wazaDataId)
{
    FightOutPokemonEnemy *enemyAry;
    FightOutPokemonEnemy *enemy;
    u32 i;

    fightFloor_GetFightType(0);
    if (defender == NULL) {
        return;
    }
    if (fightOutPokemonIsAlly(defender, attacker) && attacker != defender) {
        fightOutPokemon_SetOumuWazaAllyDataId(defender, wazaDataId);
        fightOutPokemon_SetOumuWazaDataId(defender, wazaDataId);
    } else {
        fightOutPokemon_SetOumuWazaDataId(defender, wazaDataId);
    }
    enemyAry = fightOutPokemon_GetFightOutPokemonEnemyPtr(defender, 0);
    if (attacker != NULL) {
        enemy = fightOutPokemonEnemySearchAry(enemyAry, 4, attacker);
        if (enemy != NULL) {
            fightOutPokemonEnemyBiosSetOumuWazaDataId(enemy, wazaDataId);
        }
    } else {
        for (i = 0; i < 4; i++) {
            enemy = &enemyAry[i];
            if (fightOutPokemonEnemyCheckValid(enemy)) {
                fightOutPokemonEnemyBiosSetOumuWazaDataId(enemy, wazaDataId);
            }
        }
    }
}

s8 fightOutPokemonGetTasteLike(FightOutPokemon *pokemon, u16 taste)
{
    FightPokemon *fightPokemon = fightOutPokemon_GetFightPokemonPtr(pokemon);
    if (fightPokemon == 0) {
        return -1;
    }
    return fightPokemonGetTasteLike(fightPokemon, taste);
}

s8 fightPokemonGetTasteLike(FightPokemon *pokemon, u16 taste)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);
    if (record == 0) {
        return -1;
    }
    return pokemonGetTasteLike(record, taste);
}

u16 fightOutPokemonDoItemSoubi(FightOutPokemon *pokemon, u16 item, u8 equip,
                               u8 recordUsedItem)
{
    FightPokemon *fightPokemon = fightOutPokemon_GetFightPokemonPtr(pokemon);
    u16 result;

    if (fightPokemon == 0) {
        return 0;
    }
    result = fightPokemonDoItemSoubi(fightPokemon, item, equip);
    if (recordUsedItem == 1) {
        if (equip == 0 && result != 0) {
            fightOutPokemon_SetUsedItemDataId(pokemon, result);
        }
        if (equip == 1 && item != 0) {
            fightOutPokemon_SetUsedItemDataId(pokemon, 0);
        }
    }
    return result;
}

u16 fightPokemonDoItemSoubi(FightPokemon *pokemon, u16 item, u8 equip)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);
    if (record == 0) {
        return 0;
    }
    return pokemonDoItemSoubi(record, item, equip);
}

u16 fightOutPokemonGetAllAbiCnt(FightOutPokemon *pokemon)
{
    FightStatStageTable table = getAllAbiCntTable();
    u8 i;
    u16 total = 0;

    for (i = 0; i < 7; i++) {
        total += pokemonGetStatus(pokemon, 0, table.statusIds[i], 0);
    }
    return total;
}

void fightOutPokemonCopyAllAbiCnt(FightOutPokemon *copy, FightOutPokemon *source)
{
    FightStatStageTable table = getCopyAllAbiCntTable();
    u8 i;

    for (i = 0; i < 7; i++) {
        fightOutPokemonCopyStatus(copy, source, table.statusIds[i]);
    }
}

void fightOutPokemonCopyStatus(FightOutPokemon *destination, FightOutPokemon *source,
                               u16 status)
{
    s32 value = pokemonGetStatus(source, 0, status, 0);
    pokemonSetStatus(destination, 0, status, 0, value);
}

u8 fightOutPokemonGetSex(FightOutPokemon *pokemon)
{
    return fightPokemonGetSex(fightOutPokemon_GetFightPokemonPtr(pokemon));
}

u8 fightPokemonGetSex(FightPokemon *pokemon)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);
    if (record == 0) {
        return 0;
    }
    return pokemonGetSex(record);
}

u8 fightOutPokemonIsHpMantan(FightOutPokemon *pokemon)
{
    return fightPokemonIsHpMantan(fightOutPokemon_GetFightPokemonPtr(pokemon));
}

u8 fightPokemonIsHpMantan(FightPokemon *pokemon)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);
    if (record == 0) {
        return 0;
    }
    return pokemonIsHpMantan(record);
}

void fightOutPokemonSetBuffJoutaiDataId(FightOutPokemon *pokemon,
                                        u16 dataId, u32 buff)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        fightPokemonSetBuffJoutaiDataId(fightOutPokemon_GetFightPokemonPtr(pokemon),
                                        dataId, buff);
        return;
    }
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_FIGHTOUT_JOUTAI) {
        joutaiSetBuff(pokemon, dataId, buff);
    }
}

u32 fightOutPokemonGetBuffJoutaiDataId(FightOutPokemon *pokemon, u16 dataId)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        return fightPokemonGetBuffJoutaiDataId(fightOutPokemon_GetFightPokemonPtr(pokemon),
                                               dataId);
    }
    if (joutaiDataBiosGetStatus(dataId) != POKEMON_STATUS_FIELD_FIGHTOUT_JOUTAI) {
        return 0;
    }
    return joutaiGetBuff(pokemon, dataId);
}

void fightOutPokemonCopyJoutaiDataId(FightOutPokemon *destination,
                                     FightOutPokemon *source, u16 dataId)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        fightPokemonCopyJoutaiDataId(fightOutPokemon_GetFightPokemonPtr(destination),
                                     fightOutPokemon_GetFightPokemonPtr(source), dataId);
        return;
    }
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_FIGHTOUT_JOUTAI) {
        joutaiCopy(destination, source, dataId);
    }
}

void fightOutPokemonSetIdBuffJoutaiDataId(FightOutPokemon *pokemon,
                                          u16 dataId, u16 wazaDataId)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        fightPokemonSetIdBuffJoutaiDataId(fightOutPokemon_GetFightPokemonPtr(pokemon),
                                          dataId, wazaDataId);
        return;
    }
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_FIGHTOUT_JOUTAI) {
        joutaiSetIdBuff(pokemon, dataId, wazaDataId);
    }
}

u16 fightOutPokemonGetIdBuffJoutaiDataId(FightOutPokemon *pokemon, u16 id)
{
    if (joutaiDataBiosGetStatus(id) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(id) == POKEMON_STATUS_FIELD_REVERSE_MODE ||
        joutaiDataBiosGetStatus(id) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        return fightPokemonGetIdBuffJoutaiDataId(fightOutPokemon_GetFightPokemonPtr(pokemon),
                                                 id);
    }
    if (joutaiDataBiosGetStatus(id) != POKEMON_STATUS_FIELD_FIGHTOUT_JOUTAI) {
        return 0;
    }
    return joutaiGetIdBuff(pokemon, id);
}

u16 fightOutPokemonGetUserFightTargetIdJoutaiDataId(FightOutPokemon *pokemon,
                                                    u16 status)
{
    if (joutaiDataBiosGetStatus(status) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(status) == POKEMON_STATUS_FIELD_REVERSE_MODE ||
        joutaiDataBiosGetStatus(status) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        return fightPokemonGetUserFightTargetIdJoutaiDataId(
            fightOutPokemon_GetFightPokemonPtr(pokemon), status);
    }
    if (joutaiDataBiosGetStatus(status) != POKEMON_STATUS_FIELD_FIGHTOUT_JOUTAI) {
        return 0;
    }
    return joutaiGetUserFightTargetId(pokemon, status);
}

void fightOutPokemonSetKaisuuJoutaiDataId(FightOutPokemon *pokemon,
                                          u16 status, s8 count)
{
    if (joutaiDataBiosGetStatus(status) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(status) == POKEMON_STATUS_FIELD_REVERSE_MODE ||
        joutaiDataBiosGetStatus(status) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        fightPokemonSetKaisuuJoutaiDataId(fightOutPokemon_GetFightPokemonPtr(pokemon),
                                          status, count);
        return;
    }
    if (joutaiDataBiosGetStatus(status) == POKEMON_STATUS_FIELD_FIGHTOUT_JOUTAI) {
        joutaiSetKaisuuJoutaiDataId(pokemon, status, count);
    }
}

void fightOutPokemonSetNowKaisuuJoutaiDataId(FightOutPokemon *pokemon,
                                             u16 id, s8 count)
{
    if (joutaiDataBiosGetStatus(id) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(id) == POKEMON_STATUS_FIELD_REVERSE_MODE ||
        joutaiDataBiosGetStatus(id) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        fightPokemonSetNowKaisuuJoutaiDataId(fightOutPokemon_GetFightPokemonPtr(pokemon),
                                             id, count);
        return;
    }
    if (joutaiDataBiosGetStatus(id) == POKEMON_STATUS_FIELD_FIGHTOUT_JOUTAI) {
        joutaiSetNowKaisuuJoutaiDataId(pokemon, id, count);
    }
}

s8 fightOutPokemonGetNowKaisuuJoutaiDataId(FightOutPokemon *pokemon, u16 id)
{
    if (joutaiDataBiosGetStatus(id) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(id) == POKEMON_STATUS_FIELD_REVERSE_MODE ||
        joutaiDataBiosGetStatus(id) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        return fightPokemonGetNowKaisuuJoutaiDataId(fightOutPokemon_GetFightPokemonPtr(pokemon),
                                                    id);
    }
    if (joutaiDataBiosGetStatus(id) != POKEMON_STATUS_FIELD_FIGHTOUT_JOUTAI) {
        return -1;
    }
    return joutaiGetNowKaisuuJoutaiDataId(pokemon, id);
}

s8 fightOutPokemonGetKaisuuJoutaiDataId(FightOutPokemon *pokemon, u16 id)
{
    if (joutaiDataBiosGetStatus(id) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(id) == POKEMON_STATUS_FIELD_REVERSE_MODE ||
        joutaiDataBiosGetStatus(id) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        return fightPokemonGetKaisuuJoutaiDataId(fightOutPokemon_GetFightPokemonPtr(pokemon),
                                                 id);
    }
    if (joutaiDataBiosGetStatus(id) != POKEMON_STATUS_FIELD_FIGHTOUT_JOUTAI) {
        return -1;
    }
    return joutaiGetKaisuuJoutaiDataId(pokemon, id);
}

s16 fightOutPokemonGetCountAsJoutaiDataId(FightOutPokemon *pokemon,
                                          u16 statusId)
{
    if (joutaiDataBiosGetStatus(statusId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(statusId) == POKEMON_STATUS_FIELD_REVERSE_MODE ||
        joutaiDataBiosGetStatus(statusId) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        return fightPokemonGetCountAsJoutaiDataId(fightOutPokemon_GetFightPokemonPtr(pokemon),
                                                  statusId);
    }
    if (joutaiDataBiosGetStatus(statusId) != POKEMON_STATUS_FIELD_FIGHTOUT_JOUTAI) {
        return -1;
    }
    return joutaiGetCountAsJoutaiDataId(pokemon, statusId);
}

void fightOutPokemonWriteJoutaiDataId(FightOutPokemon *pokemon,
                                      u16 status, u16 targetId)
{
    if (joutaiDataBiosGetStatus(status) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(status) == POKEMON_STATUS_FIELD_REVERSE_MODE ||
        joutaiDataBiosGetStatus(status) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        fightPokemonWriteJoutaiDataId(fightOutPokemon_GetFightPokemonPtr(pokemon),
                                      status, targetId);
        return;
    }
    if (joutaiDataBiosGetStatus(status) == POKEMON_STATUS_FIELD_FIGHTOUT_JOUTAI) {
        joutaiWriteJoutaiDataId(pokemon, status, targetId);
    }
}

u8 fightOutPokemonCheckWriteJoutaiDataId(FightOutPokemon *pokemon, u16 status)
{
    if (joutaiDataBiosGetStatus(status) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(status) == POKEMON_STATUS_FIELD_REVERSE_MODE ||
        joutaiDataBiosGetStatus(status) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        return fightPokemonCheckWriteJoutaiDataId(fightOutPokemon_GetFightPokemonPtr(pokemon),
                                                  status);
    }
    if (joutaiDataBiosGetStatus(status) != POKEMON_STATUS_FIELD_FIGHTOUT_JOUTAI) {
        return 0;
    }
    return joutaiCheckWriteJoutaiDataId(pokemon, status);
}

u8 fightOutPokemonIsJoutaiDataId(FightOutPokemon *pokemon, u16 status)
{
    if (pokemon == NULL) {
        return 0;
    }
    if (joutaiDataBiosGetStatus(status) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(status) == POKEMON_STATUS_FIELD_REVERSE_MODE ||
        joutaiDataBiosGetStatus(status) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        return fightPokemonIsJoutaiDataId(fightOutPokemon_GetFightPokemonPtr(pokemon),
                                          status);
    }
    if (joutaiDataBiosGetStatus(status) != POKEMON_STATUS_FIELD_FIGHTOUT_JOUTAI) {
        return 0;
    }
    return joutaiIsJoutaiDataId(pokemon, status);
}

void fightOutPokemonInitJoutaiDataId(FightOutPokemon *pokemon, u16 statusId)
{
    fightOutPokemonResetSeqStatus(pokemon, statusId);
    if (joutaiDataBiosGetStatus(statusId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(statusId) == POKEMON_STATUS_FIELD_REVERSE_MODE ||
        joutaiDataBiosGetStatus(statusId) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        fightPokemonInitJoutaiDataId(fightOutPokemon_GetFightPokemonPtr(pokemon),
                                     statusId);
        return;
    }
    if (joutaiDataBiosGetStatus(statusId) == POKEMON_STATUS_FIELD_FIGHTOUT_JOUTAI) {
        joutaiInitJoutaiDataId(pokemon, statusId);
    }
}

void fightOutPokemonResetSeqStatus(FightOutPokemon *pokemon, u16 status)
{
    struct NullSequence *sequence;

    sequence = fightOutPokemon_GetSequencePtr(pokemon);
    if (status == 0) {
        if (sequence != NULL) {
            Sequence_ResetStatus(sequence, MODEL_SEQUENCE_STATUS_SLEEP);
            Sequence_ResetStatus(sequence, MODEL_SEQUENCE_STATUS_FREEZE);
        }
    } else if (sequence != NULL) {
        if (status == JOUTAI_SLEEP) {
            Sequence_ResetStatus(sequence, MODEL_SEQUENCE_STATUS_SLEEP);
        }
        if (status == JOUTAI_FREEZE) {
            Sequence_ResetStatus(sequence, MODEL_SEQUENCE_STATUS_FREEZE);
        }
    }
}

} // extern "C"

extern "C" {

void fightPokemonSetBuffJoutaiDataId(FightPokemon *pokemon, u16 dataId, u32 buff)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE) {
        return;
    }
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        joutaiSetBuff(pokemon, dataId, buff);
    }
}

u32 fightPokemonGetBuffJoutaiDataId(FightPokemon *pokemon, u16 dataId)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE) {
    }
    if (joutaiDataBiosGetStatus(dataId) != POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        return 0;
    }
    return joutaiGetBuff(pokemon, dataId);
}

void fightPokemonCopyJoutaiDataId(FightPokemon *destination, FightPokemon *source, u16 dataId)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE) {
        pokemonCopyJoutaiDataId(fightPokemonGetPokemonPtr(destination),
                               fightPokemonGetPokemonPtr(source), dataId);
    } else if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        joutaiCopy(destination, source, dataId);
    }
}

void fightPokemonSetIdBuffJoutaiDataId(FightPokemon *pokemon, u16 dataId, u16 idBuff)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE) {
        return;
    }
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        joutaiSetIdBuff(pokemon, dataId, idBuff);
    }
}

u16 fightPokemonGetIdBuffJoutaiDataId(FightPokemon *pokemon, u16 dataId)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE) {
    }
    if (joutaiDataBiosGetStatus(dataId) != POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        return 0;
    }
    return joutaiGetIdBuff(pokemon, dataId);
}

u16 fightPokemonGetUserFightTargetIdJoutaiDataId(FightPokemon *pokemon, u16 dataId)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE) {
    }
    if (joutaiDataBiosGetStatus(dataId) != POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        return 0;
    }
    return joutaiGetUserFightTargetId(pokemon, dataId);
}

void fightPokemonSetKaisuuJoutaiDataId(FightPokemon *pokemon, u16 dataId, s8 kaisuu)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE) {
        pokemonSetKaisuuJoutaiDataId(fightPokemonGetPokemonPtr(pokemon), dataId, kaisuu);
    } else if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        joutaiSetKaisuuJoutaiDataId(pokemon, dataId, kaisuu);
    }
}

void fightPokemonSetNowKaisuuJoutaiDataId(FightPokemon *pokemon, u16 dataId, s8 nowKaisuu)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE) {
        pokemonSetNowKaisuuJoutaiDataId(fightPokemonGetPokemonPtr(pokemon), dataId, nowKaisuu);
    } else if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        joutaiSetNowKaisuuJoutaiDataId(pokemon, dataId, nowKaisuu);
    }
}

s8 fightPokemonGetNowKaisuuJoutaiDataId(FightPokemon *pokemon, u16 dataId)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE) {
        return pokemonGetNowKaisuuJoutaiDataId(fightPokemonGetPokemonPtr(pokemon), dataId);
    }
    if (joutaiDataBiosGetStatus(dataId) != POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        return -1;
    }
    return joutaiGetNowKaisuuJoutaiDataId(pokemon, dataId);
}

s8 fightPokemonGetKaisuuJoutaiDataId(FightPokemon *pokemon, u16 dataId)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE) {
        return pokemonGetKaisuuJoutaiDataId(fightPokemonGetPokemonPtr(pokemon), dataId);
    }
    if (joutaiDataBiosGetStatus(dataId) != POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        return -1;
    }
    return joutaiGetKaisuuJoutaiDataId(pokemon, dataId);
}

void fightPokemonSetCountAsJoutaiDataId(FightPokemon *pokemon, u16 dataId, s16 count)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE) {
        pokemonSetCountAsJoutaiDataId(fightPokemonGetPokemonPtr(pokemon), dataId, count);
    } else if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        joutaiSetCountAsJoutaiDataId(pokemon, dataId, count);
    }
}

s16 fightPokemonGetCountAsJoutaiDataId(FightPokemon *pokemon, u16 dataId)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE) {
        return pokemonGetCountAsJoutaiDataId(fightPokemonGetPokemonPtr(pokemon), dataId);
    }
    if (joutaiDataBiosGetStatus(dataId) != POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        return -1;
    }
    return joutaiGetCountAsJoutaiDataId(pokemon, dataId);
}

void fightPokemonWriteJoutaiDataId(FightPokemon *pokemon, u16 dataId, u16 targetId)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE) {
        pokemonWriteJoutaiDataId(fightPokemonGetPokemonPtr(pokemon), dataId, targetId);
    } else if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        joutaiWriteJoutaiDataId(pokemon, dataId, targetId);
    }
}

u8 fightPokemonCheckWriteJoutaiDataId(FightPokemon *pokemon, u16 dataId)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE) {
        return pokemonCheckWriteJoutaiDataId(fightPokemonGetPokemonPtr(pokemon), dataId);
    }
    if (joutaiDataBiosGetStatus(dataId) != POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        return 0;
    }
    return joutaiCheckWriteJoutaiDataId(pokemon, dataId);
}

u8 fightPokemonIsJoutaiDataId(FightPokemon *pokemon, u16 dataId)
{
    if (pokemon == 0) {
        return 0;
    }

    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE) {
        return pokemonIsJoutaiDataId(fightPokemonGetPokemonPtr(pokemon), dataId);
    }
    if (joutaiDataBiosGetStatus(dataId) != POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        return 0;
    }
    return joutaiIsJoutaiDataId(pokemon, dataId);
}

void fightPokemonInitJoutaiDataId(FightPokemon *pokemon, u16 dataId)
{
    if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_CONDITION ||
        joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_REVERSE_MODE) {
        pokemonInitJoutaiDataId(fightPokemonGetPokemonPtr(pokemon), dataId);
    } else if (joutaiDataBiosGetStatus(dataId) == POKEMON_STATUS_FIELD_FIGHT_JOUTAI) {
        joutaiInitJoutaiDataId(pokemon, dataId);
    }
}

u8 fightOutPokemonIsAlly(FightOutPokemon *pokemon, FightOutPokemon *other)
{
    u16 fightType = fightFloor_GetFightType(0);
    void *pokemonSide;
    void *otherSide;

    if (pokemon == 0) {
        return 0;
    }
    if (other == 0) {
        return 0;
    }
    pokemonSide = fightTargetGetPtr(FIGHT_TARGET_ID_OWN_SIDE, pokemon, fightType);
    otherSide = fightTargetGetPtr(FIGHT_TARGET_ID_OWN_SIDE, other, fightType);
    return pokemonSide == otherSide;
}

void fightOutPokemonCreateFightPokemonEnemyAryEnemySideAll(FightOutPokemon *pokemon, FIGHT_SIDE *side)
{
    FIGHT_TRAINER *trainer;
    FightOutPokemon *target;
    u16 i;
    u16 j;
    u16 trainerNum;
    u16 pokemonNum;

    fightFloor_GetFightType(0);
    trainerNum = fightFloor_GetFightTypeTrainerNum(0);
    pokemonNum = fightFloor_GetFightTypeFightoutPokemonNum(0);
    for (i = 0; i < trainerNum; i++) {
        trainer = fightSide_GetFightTrainerPtr(side, i);
        if (fightTrainerCheckValid(trainer)) {
            for (j = 0; j < pokemonNum; j++) {
                target = fightTrainer_GetFightoutPokemonPtr(trainer, j);
                if (fightOutPokemonCheckFightOut(target)) {
                    fightOutPokemonCreateFightPokemonEnemyAry(pokemon, target);
                }
            }
        }
    }
}

void fightOutPokemonInitFightPokemonEnemyAry(FightOutPokemon *pokemon, FightOutPokemon *target)
{
    FightOutPokemonEnemy *enemy;
    u16 wazaDataId;

    if (pokemon == 0) {
        return;
    }
    enemy = fightOutPokemonEnemySearchAry(fightOutPokemon_GetFightOutPokemonEnemyPtr(pokemon, 0), 4,
                                         target);
    if (enemy == 0) {
        return;
    }
    wazaDataId = fightOutPokemonEnemyBiosGetOumuWazaDataId(enemy);
    fightOutPokemonEnemyInit(enemy);
    if (wazaDataId == WAZA_DATA_ID_NONE) {
        return;
    }
    if (wazaDataId == WAZA_SHADOW_SPECIAL) {
        return;
    }
    if (wazaDataId == WAZA_DATA_ID_INVALID) {
        return;
    }
    if (fightOutPokemon_GetOumuWazaDataId(pokemon) != WAZA_DATA_ID_NONE) {
        return;
    }
    if (fightOutPokemonGetFightOutPokemonEnemyOumuWazaDataIdAry(pokemon, 0)) {
        return;
    }
    fightOutPokemon_SetOumuWazaDataId(pokemon, wazaDataId);
}

FightOutPokemonEnemy *fightOutPokemonCreateFightPokemonEnemyAry(FightOutPokemon *pokemon,
                                                                FightOutPokemon *target)
{
    FightOutPokemonEnemy *enemyAry;
    FightOutPokemonEnemy *enemy;
    u16 i;

    if (pokemon == 0) {
        return 0;
    }
    if (!fightOutPokemonCheckValid(target)) {
        return 0;
    }
    enemyAry = fightOutPokemon_GetFightOutPokemonEnemyPtr(pokemon, 0);
    enemy = fightOutPokemonEnemySearchAry(enemyAry, 4, target);
    if (enemy != 0) {
        return enemy;
    }
    for (i = 0; i < 4; i++) {
        enemy = &enemyAry[i];
        if (!fightOutPokemonEnemyCheckValid(enemy)) {
            fightOutPokemonEnemyCreate(enemy, target);
            return enemy;
        }
    }
    return 0;
}

void fightPokemonGetFriendFormPokemonFriendFilterId(FightPokemon *pokemon, u32 filterID)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);
    u16 heldEffectID;

    if (record == 0) {
        return;
    }
    heldEffectID = fightPokemonGetSoubiItemSoubiDataId(pokemon);
    pokemonGetFriendFormPokemonFriendFilterId(record, heldEffectID, filterID);
}

void fightPokemonGetEffortFromPokemon(FightPokemon *pokemon, u8 pokerus, u16 speciesID)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);
    u16 heldEffectID;

    if (record == 0) {
        return;
    }
    heldEffectID = fightPokemonGetSoubiItemSoubiDataId(pokemon);
    pokemonGetEffortFromPokemon(record, heldEffectID, pokerus, speciesID);
}

s32 fightPokemonGetLevelToExp(FightPokemon *pokemon, u8 level)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return 0;
    }
    return pokemonGetLevelToExp(record, level);
}

void figthPokemonSetExp(FightPokemon *pokemon, u32 exp)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return;
    }
    pokemon_SetExp(record, exp);
}

u32 figthPokemonGetExp(FightPokemon *pokemon)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return 0;
    }
    return pokemon_GetExp(record);
}

void fightPokemonGrowBasisStatus(FightPokemon *pokemon, u32 exp)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return;
    }
    pokemonGrowBasisStatus(record, exp);
}

u32 fightOutPokemonGetVoiceSndId(FightOutPokemon *pokemon)
{
    return pokemonDB_GetVoice(pokemon_GetPokemonDataId(fightOutPokemonGetPokemonPtr(pokemon)));
}

u16 *fightOutPokemonGetNamePtr(FightOutPokemon *pokemon)
{
    return fightPokemonGetNamePtr(fightOutPokemon_GetFightPokemonPtr(pokemon));
}

u16 *fightPokemonGetNamePtr(FightPokemon *pokemon)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return 0;
    }
    return GSmsgGetStringPtr(pokemonDB_GetName(pokemon_GetPokemonDataId(record)));
}

u16 *fightOutPokemonGetNicknamePtr(FightOutPokemon *pokemon)
{
    return fightPokemonGetNicknamePtr(fightOutPokemon_GetFightPokemonPtr(pokemon));
}

u16 *fightPokemonGetNicknamePtr(FightPokemon *pokemon)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return 0;
    }
    return pokemon_GetName(record);
}

u8 fightOutPokemonIsHinsi(FightOutPokemon *pokemon)
{
    Pokemon *record;

    if (fightOutPokemonCheckValid(pokemon) == 0) {
        return 1;
    }
    record = fightOutPokemonGetPokemonPtr(pokemon);
    if (record == 0) {
        return 1;
    }
    return pokemon_GetHinsi(record);
}

s32 fightOutPokemonGetNowHpPercentage(FightOutPokemon *pokemon)
{
    Pokemon *record = fightOutPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return 0;
    }
    return pokemonGetNowHpPercentage(record);
}

u16 fightOutPokemonNowHpWaruValue(FightOutPokemon *pokemon, u16 divisor)
{
    u16 wazaDataId = fightOutPokemon_GetUseWazaDataId(pokemon);
    Pokemon *record = fightOutPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return 0;
    }
    return pokemonGetNowHpWaruValue(record, divisor, wazaDataId);
}

u16 fightOutPokemonMaxHpWaruValue(FightOutPokemon *pokemon, u16 divisor)
{
    Pokemon *record = fightOutPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return 0;
    }
    return pokemonGetMaxHpWaruValue(record, divisor);
}

u8 fightOutPokemonIsNokoriHpFollowing(FightOutPokemon *pokemon, u16 divisor)
{
    Pokemon *record = fightOutPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return 0;
    }
    return pokemonIsNokoriHpFollowing(record, divisor);
}

u8 fightOutPokemonIsJoutaiKaragenki(FightOutPokemon *pokemon)
{
    Pokemon *record = fightOutPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return 0;
    }
    return pokemonIsJoutaiKaragenki(record);
}

u8 fightOutPokemonIsJoutaiNormal(FightOutPokemon *pokemon)
{
    Pokemon *record = fightOutPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return 0;
    }
    return pokemonIsJoutaiNormal(record);
}

u16 figthOutPokemonGetPokemonDataId(FightOutPokemon *pokemon)
{
    return figthPokemonGetPokemonDataId(fightOutPokemon_GetFightPokemonPtr(pokemon));
}

u16 figthPokemonGetPokemonDataId(FightPokemon *pokemon)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return 0;
    }
    return pokemon_GetPokemonDataId(record);
}

u8 figthOutPokemonGetLevel(FightOutPokemon *pokemon)
{
    return figthPokemonGetLevel(fightOutPokemon_GetFightPokemonPtr(pokemon));
}

u8 figthPokemonGetLevel(FightPokemon *pokemon)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return 0;
    }
    return pokemon_GetLevel(record);
}

s32 figthOutPokemonGetSoubiItemBuff(FightOutPokemon *pokemon)
{
    return fightPokemonGetSoubiItemBuff(fightOutPokemon_GetFightPokemonPtr(pokemon));
}

u16 fightOutPokemonGetSoubiItemSoubiDataId(FightOutPokemon *pokemon)
{
    return fightPokemonGetSoubiItemSoubiDataId(fightOutPokemon_GetFightPokemonPtr(pokemon));
}

u16 fightOutPokemonGetSoubiItemDataId(FightOutPokemon *pokemon)
{
    return fightPokemonGetSoubiItemDataId(fightOutPokemon_GetFightPokemonPtr(pokemon));
}

s32 fightPokemonGetSoubiItemBuff(FightPokemon *pokemon)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return 0;
    }
    if (fightPokemonIsJoutaiDataId(pokemon, JOUTAI_HYPER_MODE) == 1) {
        return 0;
    }
    return pokemonGetSoubiItemBuff(record);
}

u16 fightPokemonGetSoubiItemSoubiDataId(FightPokemon *pokemon)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return 0;
    }
    if (fightPokemonIsJoutaiDataId(pokemon, JOUTAI_HYPER_MODE) == 1) {
        return 0;
    }
    return pokemonGetSoubiItemSoubiDataId(record);
}

u16 fightPokemonGetSoubiItemDataId(FightPokemon *pokemon)
{
    Pokemon *record = fightPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return 0;
    }
    if (fightPokemonIsJoutaiDataId(pokemon, JOUTAI_HYPER_MODE) == 1) {
        return 0;
    }
    return pokemonGetSoubiItemDataId(record);
}

static inline u32 getWeatherAdjustedNimbleness(u32 baseNimbleness, u16 tokuseiDataId, u8 tenkouDataId)
{
    u32 nimbleness = baseNimbleness;
    if (tokuseiDataId == TOKUSEI_DATA_ID_SWIFT_SWIM && tenkouDataId == FIGHT_WEATHER_RAIN) {
        nimbleness *= 2;
    } else if (tokuseiDataId == TOKUSEI_DATA_ID_CHLOROPHYLL &&
               tenkouDataId == FIGHT_WEATHER_SUNLIGHT) {
        nimbleness *= 2;
    }
    return nimbleness;
}

u32 fightOutPokemonGetNowNimbleness(FightOutPokemon *pokemon, u8 doBadgeCheckFlag, u8 tenkouDataId,
                                    u16 firstAttackRnd, Hero *hero)
{
    u32 nimbleness;
    u16 tokuseiDataId;
    u16 soubiDataId;
    s32 buff;
    u8 abicnt;
    u8 hasBadge;
    Pokemon *record = fightOutPokemonGetPokemonPtr(pokemon);

    if (record == 0) {
        return 0;
    }
    tokuseiDataId = fightOutPokemonGetTokuseiDataId(pokemon);
    soubiDataId = fightOutPokemonGetSoubiItemSoubiDataId(pokemon);
    buff = figthOutPokemonGetSoubiItemBuff(pokemon);
    abicnt = fightOutPokemon_GetAbicntNimbleness(pokemon);
    if (hero != 0) {
        hasBadge = heroGetStatus(hero, HERO_STATUS_BADGE_03, 0) != 0;
    } else {
        hasBadge = 0;
    }
    nimbleness = getWeatherAdjustedNimbleness(pokemon_GetNimbleness(record), tokuseiDataId,
                                              tenkouDataId);
    nimbleness = fightAbicntDoKakeWaru(abicnt, nimbleness);
    if (doBadgeCheckFlag == 1 && hasBadge == 1) {
        nimbleness = nimbleness * 110 / 100;
    }
    if (soubiDataId == ITEM_SOUBI_DATA_NIMBLENESS_HALF) {
        nimbleness /= 2;
    }
    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_PARALYSIS) == 1) {
        nimbleness /= 4;
    }
    if (soubiDataId == ITEM_SOUBI_DATA_FIRST_ATTACK_CHANCE &&
        firstAttackRnd < buff * 65535 / 100) {
        nimbleness = -1;
    }
    return nimbleness;
}

u8 fightOutPokemonCheckIrekaeReserveFightPokemon(FightOutPokemon *fightoutPokemon,
                                                 FightPokemon *pokemon)
{
    FIGHT_ACTION *action;
    s16 entryId = fightPokemon_GetEntryId(pokemon);

    if (entryId < 0) {
        return 0;
    }
    if (entryId == fightOutPokemon_GetIrekaeTargetEntryId(fightoutPokemon)) {
        return 1;
    }
    action = fightOutPokemon_GetFightActionBuffPtr(fightoutPokemon);
    if (action != 0 && fightActionCheckValid(action) == 1 &&
        fightActionBiosGetKind(action) == FIGHT_ACTION_KIND_FIGHT_OUT_POKEMON_IREKAE &&
        entryId == (s16)fightActionBiosGetBuffDataId(action)) {
        return 1;
    }
    return 0;
}

u8 fightPokemonCheckMotoFightPokemon(FightPokemon *pokemon, FightOutPokemon *fightoutPokemon)
{
    return fightOutPokemon_GetMotoFightPokemonPtr(fightoutPokemon) == pokemon;
}

void fightPokemonReplace(FightPokemon *pokemon, FightPokemon *replacePokemon)
{
    FightPokemon pokemonBuff;

    if (pokemon == 0) {
        return;
    }
    if (replacePokemon == 0) {
        return;
    }
    pokemonBuff = *pokemon;
    *pokemon = *replacePokemon;
    *replacePokemon = pokemonBuff;
}

struct _GSmodel *fightOutPokemonGetGsmodelPtr(FightOutPokemon *pokemon)
{
    struct NullSequence *sequence;

    sequence = fightOutPokemon_GetSequencePtr(pokemon);
    if (sequence == 0) {
        return 0;
    }
    return Sequence_GetGSmodel(sequence);
}

void fightOutPokemonFreeSequence(FightOutPokemon *pokemon)
{
    struct NullSequence *sequence;

    fightOutPokemonRegWzxFree(pokemon);
    sequence = fightOutPokemon_GetSequencePtr(pokemon);
    if (sequence == 0) {
        return;
    }
    fightOutPokemonSetVisibility(pokemon, 0);
    fightOutPokemon_SetSequencePtr(pokemon, 0);
    battleGridRemovePokemon(sequence);
    Sequence_Free(sequence);
}

u8 fightOutPokemonIsGcHeroFightOutPokemon(FightOutPokemon *pokemon)
{
    FIGHT_TRAINER *trainer;

    trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, pokemon);
    if (trainer == 0) {
        return 0;
    }
    return fightTrainerIsGcHero(trainer) == 1;
}

u8 fightOutPokemonIsFightActionUseItemKind(FightOutPokemon *pokemon, u8 itemKind, u8 matchKind, u8 unused)
{
    u16 itemDataId;

    for (itemDataId = 0; itemDataId < *item_data_index_number; ++itemDataId) {
        if (itemDataCheckValid(itemDataId) == 0) {
            continue;
        }
        if (matchKind == FIGHT_ACTION_ITEM_KIND_MATCH) {
            if (itemDB_GetKind(itemDataId) != itemKind) {
                continue;
            }
        } else {
            if (itemDB_GetKind(itemDataId) == itemKind) {
                continue;
            }
        }
        if (fightOutPokemonIsFightActionUseItem(pokemon, itemDataId, 0) == 1) {
            return 1;
        }
    }
    return 0;
}

u8 fightOutPokemonIsFightActionUseItem(FightOutPokemon *pokemon, u16 itemDataId, void *target)
{
    u16 fightType;
    u16 targetId;
    FIGHT_ACTION *action;
    FIGHT_ITEM *item;
    u16 actionItemDataId;
    u16 actionTargetDataId;

    fightType = fightFloor_GetFightType(0);
    if (pokemon == 0) {
        return 0;
    }
    if (target == 0) {
        targetId = FIGHT_TARGET_ID_NONE;
    } else {
        targetId = fightTargetGetTragetPtrToRelativeHostSideFightTargetId(target, fightType);
    }
    action = fightOutPokemon_GetFightActionBuffPtr(pokemon);
    if (action == 0) {
        return 0;
    }
    if (fightActionCheckValid(action) == 0) {
        return 0;
    }
    if (fightActionGetKindDataId(action) != FIGHT_ACTION_KIND_FIGHT_TRAINER_USE_ITEM) {
        return 0;
    }
    item = fightOutPokemon_GetFightItemPtr(pokemon);
    if (item == 0) {
        return 0;
    }
    actionItemDataId = fightItem_GetItemDataId(item);
    actionTargetDataId = fightItem_GetTargetDataId(item);
    if (itemDataId != ITEM_NONE && actionItemDataId != itemDataId) {
        return 0;
    }
    if (targetId != FIGHT_TARGET_ID_NONE && actionTargetDataId != targetId) {
        return 0;
    }
    return 1;
}

u16 fightOutPokemonGetFightActionUseItemDataId(FightOutPokemon *pokemon)
{
    FIGHT_ACTION *action;
    FIGHT_ITEM *item;

    fightFloor_GetFightType(0);
    if (pokemon == 0) {
        return ITEM_NONE;
    }
    action = fightOutPokemon_GetFightActionBuffPtr(pokemon);
    if (action == 0) {
        return ITEM_NONE;
    }
    if (fightActionCheckValid(action) == 0) {
        return ITEM_NONE;
    }
    if (fightActionGetKindDataId(action) != FIGHT_ACTION_KIND_FIGHT_TRAINER_USE_ITEM) {
        return ITEM_NONE;
    }
    item = fightOutPokemon_GetFightItemPtr(pokemon);
    if (item == 0) {
        return ITEM_NONE;
    }
    return fightItem_GetItemDataId(item);
}

FIGHT_ACTION *fightOutPokemonCreateFightActionUseItem(FightOutPokemon *pokemon,
                                                        FIGHT_ACTION_DATA_dd_ *motoActionData, u16 actionKind,
                                                        s32 bufferSelector,
                                                        FIGHT_ACTION_DATA_dd_ *itemActionData, u32 itemDataId,
                                                        u16 targetId, s32 stockItem, u8 autoMakeFlag)
{
    FIGHT_ITEM *item;
    FIGHT_ACTION *action;
    u16 itemId;

    itemId = itemDataId;
    item = fightOutPokemon_GetFightItemPtr(pokemon);
    if (item == 0) {
        return 0;
    }
    fightItemCreate(item, itemId, targetId, stockItem);
    fightItem_SetBuff(item, autoMakeFlag);
    action = fightOutPokemonCreateFightAction(pokemon, motoActionData, actionKind, bufferSelector,
                                               itemActionData, itemDataId);
    if (action == 0) {
        return 0;
    }
    return action;
}

u8 fightOutPokemonIsFightActionAttackWazaOut(FightOutPokemon *pokemon, u16 wazaDataId, void *target)
{
    FIGHT_ACTION *action;
    FIGHT_WAZA *waza;
    u8 fightType;
    u16 targetId;
    u16 motoWazaDataId;
    u16 seqId;
    u16 wazaTargetId;

    fightType = (u8)fightFloor_GetFightType(0);
    if (pokemon == 0) {
        return 0;
    }
    if (target == 0) {
        targetId = FIGHT_TARGET_ID_NONE;
    } else {
        targetId = fightTargetGetTragetPtrToRelativeHostSideFightTargetId(target, fightType);
    }
    action = fightOutPokemon_GetFightActionBuffPtr(pokemon);
    if (action == 0) {
        return 0;
    }
    if (fightActionCheckValid(action) == 0) {
        return 0;
    }
    if (fightActionGetKindDataId(action) != FIGHT_ACTION_KIND_FIGHT_OUT_POKEMON_WAZA) {
        return 0;
    }
    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    if (waza == 0) {
        return 0;
    }
    motoWazaDataId = fightWaza_GetMotoWazaDataId(waza);
    seqId = wazaDB_GetSeqId(motoWazaDataId);
    if (wazaDataId != WAZA_DATA_ID_NONE && motoWazaDataId != wazaDataId) {
        return 0;
    }
    wazaTargetId = fightWaza_GetTargetDataId(waza);
    if (seqId == WAZA_SEQUENCE_ID_HELPING_HAND) {
        wazaTargetId = fightTargetGetTragetPtrToRelativeHostSideFightTargetId(
            fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OTHER_POKEMON_ON_SIDE, pokemon), fightType);
    }
    if (targetId != FIGHT_TARGET_ID_NONE && wazaTargetId != targetId) {
        return 0;
    }
    return 1;
}

FIGHT_ACTION *fightOutPokemonCreateFightActionAttackWaza(FightOutPokemon *pokemon,
                                                           FIGHT_ACTION_DATA_dd_ *motoActionData, u16 actionKind,
                                                           s32 bufferSelector,
                                                           FIGHT_ACTION_DATA_dd_ *wazaActionData, u32 wazaId,
                                                           u16 targetId, s8 stockWaza, u8 autoMakeFlag)
{
    FIGHT_WAZA *waza;
    FIGHT_ACTION *action;
    u16 wazaDataId;

    wazaDataId = wazaId;
    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    if (waza == 0) {
        return 0;
    }
    fightWazaCreate(waza, stockWaza, wazaDataId, targetId, autoMakeFlag);
    action = fightOutPokemonCreateFightAction(pokemon, motoActionData, actionKind, bufferSelector,
                                               wazaActionData, wazaId);
    if (action == 0) {
        return 0;
    }
    return action;
}

FIGHT_ACTION *fightOutPokemonCreateFightAction(FightOutPokemon *pokemon,
                                                 FIGHT_ACTION_DATA_dd_ *motoActionData, u16 kind,
                                                 s32 bufferSelector, FIGHT_ACTION_DATA_dd_ *actionData,
                                                 u32 buffDataId)
{
    FIGHT_ACTION *action;

    action = fightOutPokemon_GetFightActionBuffPtr(pokemon);
    if (action == 0) {
        return 0;
    }
    if (fightActionCreate(action, motoActionData, pokemon, kind, bufferSelector, actionData) ==
        FIGHT_ACTION_RESULT_OK) {
        fightActionBiosSetBuffDataId(action, buffDataId);
        return action;
    }
    return 0;
}

s8 fightOutPokemonGetFightActionPri(FightOutPokemon *pokemon)
{
    FIGHT_ACTION *action;

    action = fightOutPokemon_GetFightActionBuffPtr(pokemon);
    if (action == 0) {
        return FIGHT_ACTION_PRI_NONE;
    }
    return fightActionGetPri(action);
}

u16 fightOutPokemonGetWazaZokuseiDataId(FightOutPokemon *pokemon)
{
    FIGHT_WAZA *waza;

    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    if (waza == 0) {
        return ZOKUSEI_DATA_ID_MYSTERY;
    }
    return fightWaza_GetZokusei(waza);
}

u16 fightOutPokemonGetUseWazaDataId(FightOutPokemon *pokemon)
{
    FIGHT_WAZA *waza;

    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    if (waza == 0) {
        return WAZA_DATA_ID_NONE;
    }
    return fightWaza_GetUseWazaDataId(waza);
}

u16 fightOutPokemonGetCmpNimblenessWazaDataId(FightOutPokemon *pokemon)
{
    return fightOutPokemonGetMotoWazaDataId(pokemon);
}

u16 fightOutPokemonGetMotoWazaDataId(FightOutPokemon *pokemon)
{
    FIGHT_WAZA *waza;

    waza = fightOutPokemon_GetFightWazaPtr(pokemon);
    if (waza == 0) {
        return WAZA_DATA_ID_NONE;
    }
    return fightWaza_GetMotoWazaDataId(waza);
}

void fightOutPokemonSetMeetEnemyFightPokemonEnemySideAll(FightOutPokemon *pokemon, FIGHT_SIDE *side)
{
    FIGHT_TRAINER *trainer;
    FightOutPokemon *target;
    FightPokemon *motoPokemon;
    u16 i;
    u16 j;
    u16 trainerNum;
    u16 pokemonNum;

    fightFloor_GetFightType(0);
    trainerNum = fightFloor_GetFightTypeTrainerNum(0);
    pokemonNum = fightFloor_GetFightTypeFightoutPokemonNum(0);
    for (i = 0; i < trainerNum; i++) {
        trainer = fightSide_GetFightTrainerPtr(side, i);
        if (fightTrainerCheckValid(trainer)) {
            for (j = 0; j < pokemonNum; j++) {
                target = fightTrainer_GetFightoutPokemonPtr(trainer, j);
                if (fightOutPokemonCheckFightOut(target)) {
                    motoPokemon = fightOutPokemon_GetMotoFightPokemonPtr(target);
                    fightOutPokemonSetMeetEnemyFightPokemon(pokemon, motoPokemon);
                }
            }
        }
    }
}

s8 fightOutPokemonSetMeetEnemyFightPokemon(FightOutPokemon *pokemon, FightPokemon *target)
{
    s16 entryId;
    u8 i;

    if (pokemon == 0) {
        return FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_NONE;
    }
    if (fightPokemonCheckValid(target) == 0) {
        return FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_NONE;
    }
    if (fightOutPokemonCheckMeetEnemyFightPokemon(pokemon, target) == 1) {
        return FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_NONE;
    }
    entryId = fightPokemon_GetEntryId(target);
    for (i = 0; i < FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_COUNT; i++) {
        if (fightOutPokemon_GetMeetEnemyFightPokemonEntryId(pokemon, i) < 0) {
            fightOutPokemon_SetMeetEnemyFightPokemonEntryId(pokemon, i, entryId);
            return i;
        }
    }
    return FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_NONE;
}

u8 fightOutPokemonCheckMeetEnemyFightPokemon(FightOutPokemon *pokemon, FightPokemon *target)
{
    s16 entryId;
    s16 meetEnemyEntryId;
    u8 i;

    if (pokemon == 0) {
        return 0;
    }
    if (fightPokemonCheckValid(target) == 0) {
        return 0;
    }
    entryId = fightPokemon_GetEntryId(target);
    for (i = 0; i < FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_COUNT; i++) {
        meetEnemyEntryId = fightOutPokemon_GetMeetEnemyFightPokemonEntryId(pokemon, i);
        if (meetEnemyEntryId < 0) {
            continue;
        }
        if (meetEnemyEntryId == entryId) {
            return 1;
        }
    }
    return 0;
}

void fightOutPokemonSetOnZukanFlag(FightOutPokemon *pokemon, u8 flag)
{
    if (pokemon == 0) {
        return;
    }
    pokemonSetOnZukanFlag(fightPokemon_GetMotoPokemonPtr(fightOutPokemon_GetMotoFightPokemonPtr(pokemon)),
                          flag);
}

s16 fightOutPokemonGetFightEntryId(FightOutPokemon *pokemon)
{
    FightPokemon *fightPokemon;

    if (pokemon == 0) {
        return FIGHT_POKEMON_ENTRY_NONE;
    }
    fightPokemon = fightOutPokemon_GetMotoFightPokemonPtr(pokemon);
    if (fightPokemon == 0) {
        return FIGHT_POKEMON_ENTRY_NONE;
    }
    return fightPokemon_GetEntryId(fightPokemon);
}

Pokemon *fightOutPokemonGetPokemonPtr(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return fightPokemonGetPokemonPtr(fightOutPokemon_GetFightPokemonPtr(pokemon));
}

Pokemon *fightPokemonGetPokemonPtr(FightPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    return fightPokemon_GetPokemonBuffPtr(pokemon);
}

u8 fightOutPokemonCheckFightActionSelect(FightOutPokemon *pokemon, u8 checkFlag)
{
    u8 fightType;
    FIGHT_WAZA *waza;
    FightOutPokemon *defender;
    u16 wazaDataId;
    u16 targetId;
    s8 wazaBanme;

    fightType = (u8)fightFloor_GetFightType(0);
    if (pokemon == 0) {
        return 0;
    }
    if (fightOutPokemonCheckFightOut(pokemon) == 0) {
        return 0;
    }
    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_TIMED_NO_ACTION) == 1 ||
        fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_CONTINUING_MOVE) == 1) {
        if (checkFlag != 0) {
            waza = fightOutPokemon_GetKeepFightWazaPtr(pokemon);
            if (fightWazaCheckValid(waza)) {
                wazaDataId = fightWaza_GetUseWazaDataId(waza);
                wazaBanme = fightWaza_GetWazaBanme(waza);
                defender = fightSeqSelectDefensePokemonPtr(pokemon, wazaDataId, fightType,
                                                           _fightOutPokemonCheckFightActionSelectSub, 1, 0,
                                                           FIGHT_WAZA_RANGE_DEFAULT);
                targetId = fightTargetGetTragetPtrToRelativeHostSideFightTargetId(defender, fightType);
                fightOutPokemonCreateFightActionAttackWaza(pokemon, 0,
                                                           FIGHT_ACTION_KIND_FIGHT_OUT_POKEMON_WAZA, 0,
                                                           fight_action_data_waza, wazaDataId, targetId,
                                                           wazaBanme, 1);
            }
        }
        return 0;
    }
    return 1;
}

} // extern "C"

FightOutPokemon *_fightOutPokemonCheckFightActionSelectSub(FightOutPokemon *pokemon, u16 wazaDataId, u16 fightType)
{
    return (FightOutPokemon *)fightTargetGetRelativeHostSideFightTargetIdToTragetPtr(
        fightWaza_GetTargetDataId(fightOutPokemon_GetKeepFightWazaPtr(pokemon)), fightType);
}

extern "C" {

bool fightOutPokemonCheckFightOut(FightOutPokemon *pokemon)
{
    if (pokemon == 0) {
        return 0;
    }
    if (fightOutPokemonCheckValid(pokemon) == 0) {
        return 0;
    }
    if (fightOutPokemon_GetKizetuFlag(pokemon) == 1) {
        return 0;
    }
    return fightPokemonCheckFightOut(fightOutPokemon_GetFightPokemonPtr(pokemon)) != 0;
}

bool fightPokemonCheckFightOut(FightPokemon *pokemon)
{
    Pokemon *record;

    if (pokemon == 0) {
        return 0;
    }
    if (fightPokemonCheckValid(pokemon) == 0) {
        return 0;
    }
    if (fightPokemon_GetHokakuFlag(pokemon) == 1) {
        return 0;
    }
    record = fightPokemonGetPokemonPtr(pokemon);
    if (record == 0) {
        return 0;
    }
    return pokemonCheckFightOut(record) != 0;
}

bool fightOutPokemonCheckValid(FightOutPokemon *pokemon)
{
    FightPokemon *fightPokemon;

    if (pokemon == 0) {
        return 0;
    }
    if (fightGetFightResultId() == kFightResultCommunicationError) {
        return 0;
    }
    fightPokemon = fightOutPokemon_GetFightPokemonPtr(pokemon);
    if (fightPokemon == 0) {
        return 0;
    }
    return fightPokemonCheckValid(fightPokemon) != 0;
}

void fightOutPokemonCreate(FightOutPokemon *fightOutPokemon, FightPokemon *pokemon, struct NullSequence *sequence)
{
    Pokemon *record;
    u16 pokemonDataId;
    u16 tokuseiDataId;
    u16 i;

    if (fightOutPokemon == 0) {
        return;
    }
    if (pokemon == 0) {
        return;
    }
    record = fightPokemonGetPokemonPtr(pokemon);
    fightOutPokemonInit(fightOutPokemon);
    fightOutPokemon_SetMotoFightPokemonPtr(fightOutPokemon, pokemon);
    fightOutPokemon_SetFightPokemonPtr(fightOutPokemon, pokemon);
    if (sequence != 0) {
        fightOutPokemon_SetSequencePtr(fightOutPokemon, sequence);
        fightFloorSetShadow();
    }
    pokemonDataId = pokemon_GetPokemonDataId(record);
    for (i = 0; i < FIGHT_OUT_POKEMON_ZOKUSEI_MAX; i++) {
        fightOutPokemonSetZokuseiDataId(fightOutPokemon, i, pokemonDB_GetZokuseiDataId(pokemonDataId, i));
    }
    tokuseiDataId = pokemonGetTokuseiDataId(record);
    fightOutPokemonSetTokuseiDataId(fightOutPokemon, tokuseiDataId);
}

bool fightPokemonCheckValid(FightPokemon *pokemon)
{
    Pokemon *motoPokemon;
    Pokemon *record;
    s16 entryId;

    if (pokemon == 0) {
        return 0;
    }
    if (fightGetFightResultId() == kFightResultCommunicationError) {
        return 0;
    }
    motoPokemon = fightPokemon_GetMotoPokemonPtr(pokemon);
    if (motoPokemon == 0) {
        return 0;
    }
    if (pokemonCheckValid(motoPokemon) == 0) {
        return 0;
    }
    record = fightPokemonGetPokemonPtr(pokemon);
    if (record == 0) {
        return 0;
    }
    if (pokemonCheckValid(record) == 0) {
        return 0;
    }
    entryId = fightPokemon_GetEntryId(pokemon);
    return entryId >= 0;
}

void fightPokemonCreate(FIGHT_TRAINER *trainer, FightPokemon *pokemon, Pokemon *motoPokemon, s16 entryId)
{
    if (pokemon == 0) {
        return;
    }
    if (motoPokemon == 0) {
        return;
    }
    fightPokemonInit(pokemon);
    fightPokemon_SetMotoPokemonPtr(pokemon, motoPokemon);
    pokemonBiosCopy(fightPokemon_GetPokemonBuffPtr(pokemon), motoPokemon);
    fightPokemon_SetEntryId(pokemon, entryId);
}

void fightOutPokemonInitAry(FightOutPokemon *pokemonAry, u16 count)
{
    u16 i;

    if (pokemonAry == 0) {
        return;
    }
    for (i = 0; i < count; i++) {
        fightOutPokemonInit(&pokemonAry[i]);
    }
}

void fightOutPokemonInit(FightOutPokemon *pokemon)
{
    u8 i;
    s32 *wazaMenuCur;

    if (pokemon == 0) {
        return;
    }
    fightOutPokemon_SetMotoFightPokemonPtr(pokemon, 0);
    fightOutPokemon_SetFightPokemonPtr(pokemon, 0);
    fightPokemonInit(fightOutPokemon_GetFightPokemonHensinBuffPtr(pokemon));
    joutaiInitAry(fightOutPokemon_GetFightoutJoutaiPtr(pokemon, 0), FIGHT_OUT_POKEMON_JOUTAI_COUNT);
    fightOutPokemonInitAbiCntAll(pokemon);
    fightOutPokemonBiosSetHensinMotoPkxId(pokemon, POKEMON_PKX_ID_NONE);
    fightOutPokemon_SetFightoutTurnCount(pokemon, FIGHT_OUT_POKEMON_INITIAL_TURN_COUNT);
    fightOutPokemon_SetSequencePtr(pokemon, 0);
    for (i = 0; i < FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_COUNT; i++) {
        fightOutPokemon_SetMeetEnemyFightPokemonEntryId(pokemon, i, FIGHT_OUT_POKEMON_MEET_ENEMY_ENTRY_NONE);
    }
    fightOutPokemonInitFightActionBuff(pokemon);
    fightWazaInit(fightOutPokemon_GetKeepFightWazaPtr(pokemon));
    for (i = 0; i < FIGHT_OUT_POKEMON_ZOKUSEI_MAX; i++) {
        fightOutPokemonSetZokuseiDataId(pokemon, i, ZOKUSEI_DATA_ID_MYSTERY);
    }
    fightOutPokemonSetTokuseiDataId(pokemon, TOKUSEI_DATA_ID_NONE);
    wazaMenuCur = fightOutPokemon_GetWazaMenuCurPtr(pokemon);
    if (wazaMenuCur != 0) {
        *wazaMenuCur = 0;
    }
    fightOutPokemon_SetSketchWazaDataId(pokemon, WAZA_DATA_ID_NONE);
    fightOutPokemon_SetLastSelectWazaDataId(pokemon, WAZA_DATA_ID_NONE);
    fightOutPokemon_SetLastUseWazaDataId(pokemon, WAZA_DATA_ID_NONE);
    fightOutPokemon_SetLastReceiveWazaTargetDataId(pokemon, FIGHT_TARGET_ID_NONE);
    fightOutPokemon_SetHitWazaDataId(pokemon, WAZA_DATA_ID_NONE);
    fightOutPokemon_SetHitWazaZokuseiDataId(pokemon, ZOKUSEI_DATA_ID_MYSTERY);
    fightOutPokemon_SetGamanDamageValue(pokemon, 0);
    fightOutPokemon_SetGamanDamageTargetId(pokemon, FIGHT_TARGET_ID_NONE);
    fightOutPokemon_SetOumuWazaDataId(pokemon, WAZA_DATA_ID_NONE);
    fightOutPokemon_SetOumuWazaAllyDataId(pokemon, WAZA_DATA_ID_NONE);
    fightOutPokemon_SetComboFuncId(pokemon, FIGHT_AI_COMBO_ID_NONE);
    fightOutPokemon_SetFixAiWaza(pokemon, FIGHT_AI_FIX_WAZA_CLEAR);
    fightOutPokemon_SetFixAiDef(pokemon, FIGHT_AI_FIX_DEF_CLEAR);
    pokemon->setComboFuncId(FIGHT_AI_COMBO_ID_NONE);
    fightOutPokemon_SetNamakeFlag(pokemon, 0);
    fightOutPokemon_SetSuccessCnt(pokemon, 0);
    fightOutPokemon_SetStockItemDataId(pokemon, ITEM_NONE);
    fightOutPokemonInitOneTurn(pokemon);
    fightOutPokemonInitOneSelfTurn(pokemon);
    fightOutPokemon_SetKizetuFlag(pokemon, 0);
    fightOutPokemon_SetExpProcessedFlag(pokemon, 0);
    fightOutPokemon_SetIrekaeTargetEntryId(pokemon, FIGHT_OUT_POKEMON_IREKAE_TARGET_NONE);
    fightOutPokemonInitFightOutPokemonEnemyAry(pokemon);
}

void fightOutPokemonInitAbiCntAll(FightOutPokemon *pokemon)
{
    FightStatStageTable table = getInitAbiCntAllTable();
    u8 i;

    for (i = 0; i < 7; i++) {
        pokemonSetStatus(pokemon, 0, table.statusIds[i], 0, STAT_STAGE_NORMAL);
    }
}

void fightOutPokemonInitFightOutPokemonEnemyAry(FightOutPokemon *pokemon)
{
    fightOutPokemonEnemyInitAry(fightOutPokemon_GetFightOutPokemonEnemyPtr(pokemon, 0),
                                FIGHT_OUT_POKEMON_ENEMY_MAX);
}

void fightOutPokemonInitOneSelfTurn(FightOutPokemon *pokemon)
{
    fightOutPokemon_SetDoClearbodyFlag(pokemon, 0);
    fightOutPokemon_SetReceivesWazaHiraishinFlag(pokemon, 0);
    fightOutPokemon_SetVanishoffFlag(pokemon, 0);
    fightOutPokemon_SetDoIkakuFlag(pokemon, 0);
    fightOutPokemon_SetDoTraceFlag(pokemon, 0);
    fightOutPokemon_SetNoPressureFlag(pokemon, 0);
    fightOutPokemon_SetIrekaetaFlag(pokemon, 0);
    fightOutPokemon_SetItemKoraetaFlag(pokemon, 0);
    fightOutPokemon_SetKaigaraDamageValue(pokemon, 0);
    fightOutPokemon_SetMyselfDamageAtkValue(pokemon, 0);
    fightOutPokemon_SetMyselfDamageAtkTargetId(pokemon, FIGHT_TARGET_ID_NONE);
    fightOutPokemon_SetMyselfDamageSpeValue(pokemon, 0);
    fightOutPokemon_SetMyselfDamageSpeTargetId(pokemon, FIGHT_TARGET_ID_NONE);
}

void fightOutPokemonInitOneTurn(FightOutPokemon *pokemon)
{
    fightOutPokemon_SetDamageAtkValue(pokemon, 0);
    fightOutPokemon_SetDamageAtkTargetId(pokemon, FIGHT_TARGET_ID_NONE);
    fightOutPokemon_SetDamageSpeValue(pokemon, 0);
    fightOutPokemon_SetDamageSpeTargetId(pokemon, FIGHT_TARGET_ID_NONE);
    fightOutPokemon_SetMahiNoAttackFlag(pokemon, 0);
    fightOutPokemon_SetKonranMyselfAttackFlag(pokemon, 0);
    fightOutPokemon_SetOutWazaKoukanaiFlag(pokemon, 0);
    fightOutPokemon_SetTameWazaFlag(pokemon, 0);
    fightOutPokemon_SetItemNigeruFlag(pokemon, 0);
    fightOutPokemon_SetHuuinNoAttackFlag(pokemon, 0);
    fightOutPokemon_SetMeroMeroNoAttackFlag(pokemon, 0);
    fightOutPokemon_SetKanashibariNoAttackFlag(pokemon, 0);
    fightOutPokemon_SetChouhatsuNoAttackFlag(pokemon, 0);
    fightOutPokemon_SetIchamonNoAttackFlag(pokemon, 0);
    fightOutPokemon_SetHirumuNoAttackFlag(pokemon, 0);
    fightOutPokemon_SetPassPpdecFlag(pokemon, 0);
    fightOutPokemon_SetFightActionFlag(pokemon, 0);
}

void fightOutPokemonInitFightActionBuff(FightOutPokemon *pokemon)
{
    FIGHT_ACTION *actionBuff;

    actionBuff = fightOutPokemon_GetFightActionBuffPtr(pokemon);
    if (actionBuff == 0) {
        return;
    }
    fightActionInit(actionBuff);
    fightWazaInit(fightOutPokemon_GetFightWazaPtr(pokemon));
    fightItemInit(fightOutPokemon_GetFightItemPtr(pokemon));
}

void fightPokemonInitAry(FightPokemon *pokemon, u16 count)
{
    u16 i;

    if (pokemon == 0) {
        return;
    }
    for (i = 0; i < count; i++) {
        fightPokemonInit(&pokemon[i]);
    }
}

void fightPokemonInit(FightPokemon *pokemon)
{
    u8 i;

    if (pokemon == 0) {
        return;
    }
    fightPokemon_SetMotoPokemonPtr(pokemon, 0);
    pokemonInit(fightPokemon_GetPokemonBuffPtr(pokemon));
    joutaiInitAry(fightPokemon_GetFightJoutaiPtr(pokemon, 0), FIGHT_POKEMON_JOUTAI_SLOT_COUNT);
    fightPokemon_SetEntryId(pokemon, FIGHT_POKEMON_ENTRY_NONE);
    fightPokemon_SetCatchEntryFlag(pokemon, 0);
    fightPokemon_SetLevelUpFlag(pokemon, 0);
    fightPokemon_SetDarkOutFlag(pokemon, 0);
    fightPokemon_SetHokakuFlag(pokemon, 0);
    for (i = 0; i < FIGHT_POKEMON_AI_DAMAGE_MAX; i++) {
        fightPokemon_SetAiDamage(pokemon, i, FIGHT_POKEMON_AI_DAMAGE_TARGET_FIRST, 0);
        fightPokemon_SetAiDamage(pokemon, i, FIGHT_POKEMON_AI_DAMAGE_TARGET_SECOND, 0);
    }
}

u16 fightOutPokemonGetTeikouZokuseiDataIdAry(FightOutPokemon *pokemon, u16 zokuseiDataId,
                                             s32 *zokuseiDataIdAry)
{
    u16 count;
    u16 i;
    u16 joutai;

    for (i = 0; i < ZOKUSEI_DATA_ID_COUNT; i++) {
        zokuseiDataIdAry[i] = ZOKUSEI_LIST_UNUSED_ENTRY;
    }
    count = 0;
    for (i = 0; i < ZOKUSEI_DATA_ID_COUNT; i++) {
        if (fightOutPokemonIsZokuseiDataId(pokemon, i) == 1) {
            continue;
        }
        joutai = zokuseiGetWazaJoutai(zokuseiDataId, i);
        if (joutai == JOUTAI_MOVE_RESULT_NOT_VERY_EFFECTIVE || joutai == JOUTAI_MOVE_RESULT_NO_EFFECT) {
            zokuseiDataIdAry[count] = i;
            count++;
        }
    }
    return count;
}

u8 fightOutPokemonIsZokuseiDataId(FightOutPokemon *pokemon, u16 type)
{
    if (fightOutPokemonGetZokuseiDataId(pokemon, FIGHT_OUT_POKEMON_ZOKUSEI_SLOT_FIRST) == type ||
        fightOutPokemonGetZokuseiDataId(pokemon, FIGHT_OUT_POKEMON_ZOKUSEI_SLOT_SECOND) == type) {
        return 1;
    }
    return 0;
}


void fightOutPokemonSetZokuseiDataId(FightOutPokemon *pokemon, u8 index, u16 typeId)
{
    fightOutPokemon_SetZokuseiDataId(pokemon, index, typeId);
}

u16 fightOutPokemonGetZokuseiDataId(FightOutPokemon *pokemon, u8 index)
{
    return fightOutPokemon_GetZokuseiDataId(pokemon, index);
}

void fightOutPokemonSetTokuseiDataId(FightOutPokemon *pokemon, u16 tokuseiDataId)
{
    fightOutPokemon_SetTokuseiDataId(pokemon, tokuseiDataId);
}

u16 fightOutPokemonGetTokuseiDataId(FightOutPokemon *pokemon)
{
    return fightOutPokemon_GetTokuseiDataId(pokemon);
}

void fightOutPokemonSetWazaEffectDownFlag(FightOutPokemon *pokemon, bool downFlag)
{
    NullSequence *sequence;

    sequence = fightOutPokemon_GetSequencePtr(pokemon);
    if (sequence == 0) {
        return;
    }
    Sequence_SetDownFlag(sequence, downFlag);
}

struct NullSequence *fightOutPokemonCreateSequence(FightOutPokemon *pokemon, u16 tenkou, s8 rare)
{
    Pokemon *record;
    FightPokemon *fightPokemon;
    Pokemon buff;
    u32 random1;
    u32 random2;
    u32 loadRnd;
    u16 dataId;
    u32 pkxDataId;
    NullSequence *sequence;

    record = fightOutPokemonGetPokemonPtr(pokemon);
    fightPokemon = fightOutPokemon_GetFightPokemonPtr(pokemon);
    pokemonBiosCopy(&buff, record);
    dataId = pokemon_GetPokemonDataId(&buff);
    pkxDataId = pokemonDB_GetPkxDataId(dataId);
    if (dataId == POKEMON_DATA_ID_CASTFORM) {
        pkxDataId = _fightOutPokemonGetTenkiyaPkxDataId(tenkou);
    }
    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_SUBSTITUTE) == 1) {
        pkxDataId = POKEMON_PKX_ID_SUBSTITUTE;
    }
    if (pkxDataId == POKEMON_PKX_ID_NONE) {
        return 0;
    }
    fightOutPokemonGetRndStatus(pokemon, &random1, &random2);
    pokemon_SetRnd(&buff, random1);
    pokemon_SetCatchTrainerRnd(&buff, random2);
    if (rare == FIGHT_POKEMON_RARE_AUTO) {
        rare = pokemonCheckRare2(&buff);
    }
    switch (pkxDataId) {
    case POKEMON_PKX_ID_UNOWN:
        loadRnd = pokemonGetAnnonKatati(random1);
        break;
    case POKEMON_PKX_ID_DEOXYS:
        loadRnd = pokemonGetFightPokemonDeoxysSel(fightPokemon);
        break;
    case POKEMON_PKX_ID_LUGIA:
        if (pokemonIsDarkPokemon(record) == 1) {
            pkxDataId = POKEMON_PKX_ID_SHADOW_LUGIA;
        }
        loadRnd = random1;
        break;
    default:
        loadRnd = random1;
        break;
    }
    sequence = Sequence_LoadPokemon(pkxDataId, loadRnd, rare);
    pokemonSetSequenceStatus(&buff, sequence);
    fightOutPokemonRegWzxLoad(pokemon);
    return sequence;
}

} // extern "C"

namespace {

struct RegWzxFreeWork {
    FightOutPokemon *mPokemon;
    u32 mWzxDataId;
    u32 mCount;
};

}

void fightOutPokemonRegWzxFree(FightOutPokemon *pokemon)
{
    RegWzxFreeWork work;
    u32 wzxDataId;

    wzxDataId = itemBallDB_GetDowninWzxDataId(pokemon_GetCatchBallId(fightOutPokemonGetPokemonPtr(pokemon)));
    if (wzxDataId != GENERIC_WZX_ID_NONE) {
        work.mPokemon = pokemon;
        work.mWzxDataId = wzxDataId;
        work.mCount = 0;
        fightFloorLoopValidFightOutPokemon(0, _fightOutPokemonRegWzxFreeSub, &work, FIGHT_FLOOR_COMBATANT_VISIT_TRAINER_ORDER);
    }
}

u8 _fightOutPokemonRegWzxFreeSub(void *target, u16 fightType, void *argument)
{
    RegWzxFreeWork *work = (RegWzxFreeWork *)argument;
    FightOutPokemon *pokemon;
    FightOutPokemon *targetPokemon;
    Pokemon *record;
    u32 wzxDataId;

    pokemon = (FightOutPokemon *)target;
    targetPokemon = work->mPokemon;
    record = fightOutPokemonGetPokemonPtr(pokemon);
    if (pokemon == targetPokemon) {
        return 1;
    }
    wzxDataId = itemBallDB_GetDowninWzxDataId(pokemon_GetCatchBallId(record));
    if (wzxDataId == GENERIC_WZX_ID_NONE) {
        return 1;
    }
    if (work->mWzxDataId == wzxDataId) {
        work->mCount++;
    }
    return 1;
}

extern "C" {


void fightOutPokemonRegWzxLoad(FightOutPokemon *pokemon)
{
    itemBallDB_GetDowninWzxDataId(pokemon_GetCatchBallId(fightOutPokemonGetPokemonPtr(pokemon)));
}

} // extern "C"

PokemonPkxID _fightOutPokemonGetTenkiyaPkxDataId(u16 tenkou)
{
    switch (tenkou) {
    case FIGHT_WEATHER_SUNLIGHT:
        return POKEMON_PKX_ID_CASTFORM_SUN;
    case FIGHT_WEATHER_RAIN:
        return POKEMON_PKX_ID_CASTFORM_RAIN;
    case FIGHT_WEATHER_HAIL:
        return POKEMON_PKX_ID_CASTFORM_HAIL;
    default:
        return POKEMON_PKX_ID_CASTFORM;
    }
}

extern "C" {


void fightOutPokemonDarkPokemonKaijoEffect(FightOutPokemon *pokemon, u8 wokeFromSleep, u8 endedHyperMode,
                                           u8 raisedAccuracy, s32 msgId, u8 operation)
{
    WazaSequence *wazaSequence;
    u16 seqId;
    NullSequence *sequence;
    u8 fightType;

    fightType = (u8)fightFloor_GetFightType(0);
    sequence = fightOutPokemon_GetSequencePtr(pokemon);
    if (sequence == 0) {
        return;
    }
    if (operation == FIGHT_SEQUENCE_OPERATION_LOAD) {
        if (wokeFromSleep == 1) {
            Sequence_LoadWaza(sequence, GENERIC_WZX_ID_WAKEUP, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
        }
        if (endedHyperMode == 1) {
            Sequence_LoadWaza(sequence, GENERIC_WZX_ID_NOEFFECT_KIME, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
        }
        if (raisedAccuracy == 1) {
            Sequence_LoadWaza(sequence, GENERIC_WZX_ID_NOEFFECT_KIME, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
            Sequence_LoadWaza(sequence, GENERIC_WZX_ID_GRAYUP_STATUS, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
        }
        if (wokeFromSleep == 0 && endedHyperMode == 0 && raisedAccuracy == 0) {
            Sequence_LoadWaza(sequence, GENERIC_WZX_ID_NOEFFECT_DAMAGE, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
        }
        return;
    }
    if (operation == FIGHT_SEQUENCE_OPERATION_START) {
        if (wokeFromSleep == 1) {
            WazaSequence_Start(Sequence_GetWaza(sequence, GENERIC_WZX_ID_WAKEUP, WAZA_SEQUENCE_CATEGORY_GENERIC), true);
            GSsndPlayVolume((u16)fightOutPokemonGetVoiceSndId(pokemon), 0, SND_FX_DEFVOL, 0);
            fightMenuOpenMsg(msgId);
            if (endedHyperMode == 0) {
                fightMenuFightOutPokemonRenewStatusMenu(pokemon, fightType, 1);
            }
        }
        if (endedHyperMode == 1) {
            if (wokeFromSleep == 1) {
                wazaSequence = Sequence_GetWaza(sequence, GENERIC_WZX_ID_WAKEUP, WAZA_SEQUENCE_CATEGORY_GENERIC);
                while (WazaSequence_IsActive(wazaSequence)) {
                    GSthreadSwitch();
                }
            }
            WazaSequence_Start(Sequence_GetWaza(sequence, GENERIC_WZX_ID_NOEFFECT_KIME, WAZA_SEQUENCE_CATEGORY_GENERIC), true);
            if (wokeFromSleep == 0) {
                GSsndPlayVolume((u16)fightOutPokemonGetVoiceSndId(pokemon), 0, SND_FX_DEFVOL, 0);
                fightMenuOpenMsg(msgId);
            }
            fightMenuFightOutPokemonRenewStatusMenu(pokemon, fightType, 1);
        }
        if (raisedAccuracy == 1) {
            WazaSequence_Start(Sequence_GetWaza(sequence, GENERIC_WZX_ID_GRAYUP_STATUS, WAZA_SEQUENCE_CATEGORY_GENERIC), true);
            fightMenuOpenMsg(msgId);
            if (endedHyperMode == 0) {
                fightMenuFightOutPokemonRenewStatusMenu(pokemon, fightType, 1);
            }
        }
        if (wokeFromSleep == 0 && endedHyperMode == 0 && raisedAccuracy == 0) {
            WazaSequence_Start(Sequence_GetWaza(sequence, GENERIC_WZX_ID_NOEFFECT_DAMAGE, WAZA_SEQUENCE_CATEGORY_GENERIC), true);
            fightMenuOpenMsg(msgId);
        }
        return;
    }
    if (operation == FIGHT_SEQUENCE_OPERATION_WAIT) {
        if (wokeFromSleep == 1) {
            seqId = GENERIC_WZX_ID_WAKEUP;
        }
        if (endedHyperMode == 1) {
            seqId = GENERIC_WZX_ID_NOEFFECT_KIME;
        }
        if (raisedAccuracy == 1) {
            seqId = GENERIC_WZX_ID_GRAYUP_STATUS;
        }
        if (wokeFromSleep == 0 && endedHyperMode == 0 && raisedAccuracy == 0) {
            seqId = GENERIC_WZX_ID_NOEFFECT_DAMAGE;
        }
        wazaSequence = Sequence_GetWaza(sequence, seqId, WAZA_SEQUENCE_CATEGORY_GENERIC);
        while (WazaSequence_IsActive(wazaSequence)) {
            GSthreadSwitch();
        }
        return;
    }
    if (operation == FIGHT_SEQUENCE_OPERATION_FREE) {
        if (wokeFromSleep == 1) {
            WazaSequence_Free(Sequence_GetWaza(sequence, GENERIC_WZX_ID_WAKEUP, WAZA_SEQUENCE_CATEGORY_GENERIC));
        }
        if (endedHyperMode == 1) {
            WazaSequence_Free(Sequence_GetWaza(sequence, GENERIC_WZX_ID_NOEFFECT_KIME, WAZA_SEQUENCE_CATEGORY_GENERIC));
        }
        if (raisedAccuracy == 1) {
            WazaSequence_Free(Sequence_GetWaza(sequence, GENERIC_WZX_ID_GRAYUP_STATUS, WAZA_SEQUENCE_CATEGORY_GENERIC));
        }
        if (wokeFromSleep == 0 && endedHyperMode == 0 && raisedAccuracy == 0) {
            WazaSequence_Free(Sequence_GetWaza(sequence, GENERIC_WZX_ID_NOEFFECT_DAMAGE, WAZA_SEQUENCE_CATEGORY_GENERIC));
        }
        return;
    }
}

void fightOutPokemonDarkPokemonEffect(FightOutPokemon *pokemon, u8 openDarkStatusMenu, u8 kind, u8 operation)
{
    WazaSequence *wazaSequence;
    u16 seqId;
    u8 fightType = (u8)fightFloor_GetFightType(0);
    NullSequence *sequence = fightOutPokemon_GetSequencePtr(pokemon);

    if (sequence == 0) {
        return;
    }
    if (kind == FIGHT_DARK_EFFECT_REVEAL) {
        seqId = GENERIC_WZX_ID_DARK_POKEMON_BATTLE;
    } else if (kind == FIGHT_DARK_EFFECT_ENTER_HYPER_MODE) {
        seqId = GENERIC_WZX_ID_HYPER_POKEMON_BATTLE;
    } else if (kind == FIGHT_DARK_EFFECT_HYPER_MODE_ACTIVE) {
        seqId = GENERIC_WZX_ID_NOEFFECT_DAMAGE;
    } else {
        seqId = GENERIC_WZX_ID_DARK_POKEMON_BATTLE02;
    }
    if (operation == FIGHT_SEQUENCE_OPERATION_LOAD) {
        Sequence_LoadWaza(sequence, seqId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
        return;
    }
    if (operation == FIGHT_SEQUENCE_OPERATION_START) {
        WazaSequence_Start(Sequence_GetWaza(sequence, seqId, WAZA_SEQUENCE_CATEGORY_GENERIC), true);
        if (openDarkStatusMenu == 1) {
            fightMenuFightOutPokemonOpenStatusMenu(pokemon, fightType, 1);
            fightMenuFightOutPokemonCloseStatusMenuAnotherMine(FIGHT_STATUS_MENU_NONE, pokemon, fightType, 0, 1);
        }
        return;
    }
    if (operation == FIGHT_SEQUENCE_OPERATION_WAIT) {
        wazaSequence = Sequence_GetWaza(sequence, seqId, WAZA_SEQUENCE_CATEGORY_GENERIC);
        while (WazaSequence_IsActive(wazaSequence)) {
            GSthreadSwitch();
        }
        return;
    }
    if (operation == FIGHT_SEQUENCE_OPERATION_FREE) {
        WazaSequence_Free(Sequence_GetWaza(sequence, seqId, WAZA_SEQUENCE_CATEGORY_GENERIC));
        return;
    }
    if (operation == FIGHT_SEQUENCE_OPERATION_STOP) {
        WazaSequence_Stop(Sequence_GetWaza(sequence, seqId, WAZA_SEQUENCE_CATEGORY_GENERIC));
        return;
    }
}

void fightOutPokemonWazaEffect(FightOutPokemon *pokemon, u16 wazaId, u16 category, bool wait, s32 statusMenuSelector)
{
    struct MENU_POKEMON_STATUS status;
    NullSequence *sequence;
    u8 fightType;

    fightType = (u8)fightFloor_GetFightType(0);
    sequence = fightOutPokemon_GetSequencePtr(pokemon);
    if (sequence == 0) {
        return;
    }
    fightOutPokemonToMenuPokemonStatus(pokemon, &status);
    if (statusMenuSelector >= 0) {
        statusMenuSelector = fightMenuGetFightOutPokemonPtrToStatusMenuId(pokemon, fightType, 1);
        if (dbgMenuFightGetFightPokeStMenuOpenFlag() == 1) {
            menuOpenCustom(statusMenuSelector, 0, 0, 0, 0, 1, &status);
            fightMenuFightOutPokemonCloseStatusMenuAnotherMine(statusMenuSelector, pokemon, fightType, 0, 1);
            fightFloor_SetStatusMenuCnt(statusMenuSelector, FIGHT_STATUS_MENU_INACTIVE);
        }
    }
    fightWazaDoEffect(sequence, wazaId, category, wait);
    if (wait == 1 && statusMenuSelector >= 0) {
        fightMenuCloseCustom(statusMenuSelector, 0, 0);
    }
}

void fightOutPokemonFreeAllSequenceWaza(FightOutPokemon *pokemon)
{
    NullSequence *sequence;

    sequence = fightOutPokemon_GetSequencePtr(pokemon);
    if (sequence != 0) {
        Sequence_FreeAllWaza(sequence);
    }
}

void fightOutPokemonFreeWazaEffect(FightOutPokemon *pokemon, u16 wazaId, u16 category)
{
    NullSequence *sequence;
    u32 wzxDataId;

    wzxDataId = wazaDB_GetWazawzxdataId(wazaId);
    sequence = fightOutPokemon_GetSequencePtr(pokemon);
    if (sequence == 0) {
        return;
    }
    WazaSequence_Free(Sequence_GetWaza(sequence, wzxDataId, category));
}

void fightOutPokemonLoadWazaEffect(FightOutPokemon *pokemon, u16 wazaId, u16 category, u8 variation)
{
    NullSequence *sequence;
    u32 wzxDataId;
    u16 resourceIndex;

    wzxDataId = wazaDB_GetWazawzxdataId(wazaId);
    sequence = fightOutPokemon_GetSequencePtr(pokemon);
    if (sequence == 0) {
        return;
    }
    Sequence_LoadWaza(sequence, wzxDataId, (u8)category, variation);
    resourceIndex = wazaSequenceSysGetResourceID((sequence->isModel == 1) ? (ModelSequence *)sequence : 0,
                                                   wzxDataId, (u8)category, variation);
    if (resourceIndex == WAZA_RESOURCE_INDEX_NONE) {
        return;
    }
    dbgEffLoadFsysGroupID = waza_resource_data[resourceIndex].groupID;
}

void fightOutPokemonHokakuEffect(FightOutPokemon *pokemon, u8 shakeCount, u16 itemId, u8 phase, u8 *savedFlags)
{
    NullSequence *sequence;
    WazaSequence *wazaSequence;
    u32 snatchWzxDataId;
    u32 ballLandWzxDataId;
    u32 shakeWzxDataId;
    u32 missWzxDataId;
    u32 pokeoutWzxDataId;
    u8 i;

    sequence = fightOutPokemon_GetSequencePtr(pokemon);
    if (sequence == 0) {
        return;
    }
    snatchWzxDataId = itemBallDB_GetSnatchSnatchWzxDataId(itemId);
    ballLandWzxDataId = itemBallDB_GetSnatchBalllandWzxDataId(itemId);
    shakeWzxDataId = itemBallDB_GetSnatchShakeWzxDataId(itemId);
    missWzxDataId = itemBallDB_GetSnatchMissWzxDataId(itemId);
    pokeoutWzxDataId = itemBallDB_GetSnatchPokeoutWzxDataId(itemId);
    if ((u8)fightFloor_GetTrainer(0) == 0) {
        snatchWzxDataId = itemBallDB_GetYaseiGetWzxDataId(itemId);
        pokeoutWzxDataId = itemBallDB_GetYaseiPokeoutWzxDataId(itemId);
        ballLandWzxDataId = itemBallDB_GetYaseiBallLandWzxDataId(itemId);
        shakeWzxDataId = itemBallDB_GetYaseiShakeWzxDataId(itemId);
        missWzxDataId = GENERIC_WZX_ID_NONE;
    }
    if ((u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_BATTLE_BINGO) {
        shakeWzxDataId = GENERIC_WZX_ID_NONE;
    }
    if ((u8)fightFloor_GetTrainer(0) == 0) {
        if (phase == FIGHT_CAPTURE_LOAD) {
            if (pokeoutWzxDataId != GENERIC_WZX_ID_NONE) {
                Sequence_LoadWaza(sequence, pokeoutWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
            }
            if (snatchWzxDataId != GENERIC_WZX_ID_NONE) {
                Sequence_LoadWaza(sequence, snatchWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
            }
            if (ballLandWzxDataId != GENERIC_WZX_ID_NONE) {
                Sequence_LoadWaza(sequence, ballLandWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
            }
            if (shakeWzxDataId != GENERIC_WZX_ID_NONE) {
                Sequence_LoadWaza(sequence, shakeWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
            }
            if (missWzxDataId != GENERIC_WZX_ID_NONE) {
                Sequence_LoadWaza(sequence, missWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
            }
            if (savedFlags == 0) {
                return;
            }
            *savedFlags = Sequence_GetFlags(sequence);
            Sequence_SetDefaultFlags(sequence);
        } else if (phase == FIGHT_CAPTURE_THROW_AND_SHAKE) {
            if (snatchWzxDataId != GENERIC_WZX_ID_NONE) {
                wazaSequence = Sequence_GetWaza(sequence, snatchWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
                WazaSequence_Start(wazaSequence, true);
                while (WazaSequence_IsActive(wazaSequence)) {
                    GSthreadSwitch();
                }
            }
            if (shakeWzxDataId != GENERIC_WZX_ID_NONE) {
                wazaSequence = Sequence_GetWaza(sequence, ballLandWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
                WazaSequence_Start(wazaSequence, true);
                while (WazaSequence_IsActive(wazaSequence)) {
                    GSthreadSwitch();
                }
                i = 0;
                do {
                    wazaSequence = Sequence_GetWaza(sequence, shakeWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
                    WazaSequence_Start(wazaSequence, true);
                    while (WazaSequence_IsActive(wazaSequence)) {
                        GSthreadSwitch();
                    }
                    i++;
                } while (i < CAPTURE_MAX_SHAKES && i < shakeCount);
                WazaSequence_Free(wazaSequence);
            }
            if (shakeCount >= CAPTURE_SUCCESS_COUNT) {
                return;
            }
            if (missWzxDataId == GENERIC_WZX_ID_NONE) {
                return;
            }
            wazaSequence = Sequence_GetWaza(sequence, missWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
            WazaSequence_Start(wazaSequence, true);
            while (WazaSequence_IsActive(wazaSequence)) {
                GSthreadSwitch();
            }
        } else if (phase == FIGHT_CAPTURE_START_BREAKOUT) {
            if (shakeCount >= CAPTURE_SUCCESS_COUNT) {
                return;
            }
            if (pokeoutWzxDataId == GENERIC_WZX_ID_NONE) {
                return;
            }
            wazaSequence = Sequence_GetWaza(sequence, pokeoutWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
            WazaSequence_Start(wazaSequence, true);
        } else if (phase == FIGHT_CAPTURE_WAIT_BREAKOUT) {
            if (shakeCount >= CAPTURE_SUCCESS_COUNT) {
                return;
            }
            if (savedFlags != 0) {
                Sequence_SetFlags(sequence, *savedFlags);
            }
            if (pokeoutWzxDataId == GENERIC_WZX_ID_NONE) {
                return;
            }
            wazaSequence = Sequence_GetWaza(sequence, pokeoutWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
            while (WazaSequence_IsActive(wazaSequence)) {
                GSthreadSwitch();
            }
        } else if (phase == FIGHT_CAPTURE_FREE) {
            if (pokeoutWzxDataId != GENERIC_WZX_ID_NONE) {
                WazaSequence_Free(Sequence_GetWaza(sequence, pokeoutWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC));
            }
            if (snatchWzxDataId != GENERIC_WZX_ID_NONE) {
                WazaSequence_Free(Sequence_GetWaza(sequence, snatchWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC));
            }
            if (ballLandWzxDataId != GENERIC_WZX_ID_NONE) {
                WazaSequence_Free(Sequence_GetWaza(sequence, ballLandWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC));
            }
            if (shakeWzxDataId != GENERIC_WZX_ID_NONE) {
                WazaSequence_Free(Sequence_GetWaza(sequence, shakeWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC));
            }
            if (missWzxDataId != GENERIC_WZX_ID_NONE) {
                WazaSequence_Free(Sequence_GetWaza(sequence, missWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC));
            }
            if (shakeCount >= CAPTURE_SUCCESS_COUNT) {
                fightOutPokemonFreeSequence(pokemon);
                fightMenuFightOutPokemonCloseStatusMenu(pokemon, (u8)fightFloor_GetFightType(0), 1);
            } else {
                if (savedFlags != 0) {
                    Sequence_SetFlags(sequence, *savedFlags);
                }
            }
        }
    } else {
        if (phase == FIGHT_CAPTURE_LOAD) {
            if (pokeoutWzxDataId != GENERIC_WZX_ID_NONE) {
                Sequence_LoadWaza(sequence, pokeoutWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
            }
            if (snatchWzxDataId != GENERIC_WZX_ID_NONE) {
                Sequence_LoadWaza(sequence, snatchWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
            }
            if (ballLandWzxDataId != GENERIC_WZX_ID_NONE) {
                Sequence_LoadWaza(sequence, ballLandWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
            }
            if (shakeWzxDataId != GENERIC_WZX_ID_NONE) {
                Sequence_LoadWaza(sequence, shakeWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
            }
            if (missWzxDataId != GENERIC_WZX_ID_NONE) {
                Sequence_LoadWaza(sequence, missWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
            }
            if (savedFlags == 0) {
                return;
            }
            *savedFlags = Sequence_GetFlags(sequence);
            Sequence_SetDefaultFlags(sequence);
        } else if (phase == FIGHT_CAPTURE_THROW_AND_SHAKE) {
            if (snatchWzxDataId != GENERIC_WZX_ID_NONE) {
                Sequence_LoadWaza(sequence, snatchWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
                wazaSequence = Sequence_GetWaza(sequence, snatchWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
                WazaSequence_Start(wazaSequence, true);
                battleGridRestoreModelVisibilityFlags();
                while (WazaSequence_IsActive(wazaSequence)) {
                    GSthreadSwitch();
                }
                WazaSequence_Free(wazaSequence);
            }
            if (ballLandWzxDataId != GENERIC_WZX_ID_NONE) {
                Sequence_LoadWaza(sequence, ballLandWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
            }
            if (shakeWzxDataId != GENERIC_WZX_ID_NONE) {
                Sequence_LoadWaza(sequence, shakeWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
                wazaSequence = Sequence_GetWaza(sequence, ballLandWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
                WazaSequence_Start(wazaSequence, true);
                while (WazaSequence_IsActive(wazaSequence)) {
                    GSthreadSwitch();
                }
                WazaSequence_Free(wazaSequence);
                i = 0;
                do {
                    wazaSequence = Sequence_GetWaza(sequence, shakeWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
                    WazaSequence_Start(wazaSequence, true);
                    while (WazaSequence_IsActive(wazaSequence)) {
                        GSthreadSwitch();
                    }
                    i++;
                } while (i < CAPTURE_MAX_SHAKES && i < shakeCount);
                WazaSequence_Free(wazaSequence);
            }
            if (shakeCount >= CAPTURE_SUCCESS_COUNT) {
                return;
            }
            if (missWzxDataId == GENERIC_WZX_ID_NONE) {
                return;
            }
            Sequence_LoadWaza(sequence, missWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
            wazaSequence = Sequence_GetWaza(sequence, missWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
            WazaSequence_Start(wazaSequence, true);
            while (WazaSequence_IsActive(wazaSequence)) {
                GSthreadSwitch();
            }
            WazaSequence_Free(wazaSequence);
        } else if (phase == FIGHT_CAPTURE_START_BREAKOUT) {
            if (shakeCount >= CAPTURE_SUCCESS_COUNT) {
                return;
            }
            if (pokeoutWzxDataId == GENERIC_WZX_ID_NONE) {
                return;
            }
            wazaSequence = Sequence_GetWaza(sequence, pokeoutWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
            WazaSequence_Start(wazaSequence, true);
        } else if (phase == FIGHT_CAPTURE_WAIT_BREAKOUT) {
            if (shakeCount >= CAPTURE_SUCCESS_COUNT) {
                return;
            }
            if (savedFlags != 0) {
                Sequence_SetFlags(sequence, *savedFlags);
            }
            if (pokeoutWzxDataId == GENERIC_WZX_ID_NONE) {
                return;
            }
            wazaSequence = Sequence_GetWaza(sequence, pokeoutWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
            while (WazaSequence_IsActive(wazaSequence)) {
                GSthreadSwitch();
            }
        } else if (phase == FIGHT_CAPTURE_FREE) {
            if (pokeoutWzxDataId != GENERIC_WZX_ID_NONE) {
                WazaSequence_Free(Sequence_GetWaza(sequence, pokeoutWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC));
            }
            if (shakeCount >= CAPTURE_SUCCESS_COUNT) {
                fightOutPokemonFreeSequence(pokemon);
                fightMenuFightOutPokemonCloseStatusMenu(pokemon, (u8)fightFloor_GetFightType(0), 1);
            } else {
                if (savedFlags != 0) {
                    Sequence_SetFlags(sequence, *savedFlags);
                }
            }
        }
    }
}

void fightOutPokemonDasuEffect(FIGHT_TRAINER *trainer, FightOutPokemon *pokemon, u8 phase)
{
    WazaSequence *wazaSequence;
    NullSequence *trainerSequence;
    NullSequence *pokemonSequence;
    Pokemon *pokemonPtr;
    ModelSequence *trainerModelSequence;
    ModelSequence *lookTarget;
    u8 catchBallId;
    u32 openWzxDataId;
    u32 outWzxDataId;

    trainerSequence = fightTrainer_GetSequencePtr(trainer);
    pokemonSequence = fightOutPokemon_GetSequencePtr(pokemon);
    if (pokemonSequence == 0) {
        return;
    }
    pokemonPtr = fightOutPokemonGetPokemonPtr(pokemon);
    pokemonPtr = fightOutPokemonGetPokemonPtr(pokemon);
    catchBallId = pokemon_GetCatchBallId(pokemonPtr);
    openWzxDataId = itemBallDB_GetOpenWzxDataId(catchBallId);
    outWzxDataId = itemBallDB_GetOutWzxDataId(catchBallId);
    trainerModelSequence = (ModelSequence *)fightTrainer_GetSequencePtr(trainer);
    lookTarget = (ModelSequence *)fightOutPokemon_GetSequencePtr(pokemon);
    if (phase == FIGHT_SEND_OUT_LOAD) {
        Sequence_LoadWaza(trainerSequence, openWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
        Sequence_LoadWaza(pokemonSequence, outWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
        if (pokemonCheckRare2(fightOutPokemonGetPokemonPtr(pokemon)) != 1) {
            return;
        }
        Sequence_LoadWaza(pokemonSequence, GENERIC_WZX_ID_RAREPOKE, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
    } else if (phase == FIGHT_SEND_OUT_START_BALL_OPEN) {
        WazaSequence_Start(Sequence_GetWaza(trainerSequence, openWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC), true);
    } else if (phase == FIGHT_SEND_OUT_WAIT_BALL_OPEN) {
        wazaSequence = Sequence_GetWaza(trainerSequence, openWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
        while (WazaSequence_IsActive(wazaSequence)) {
            GSthreadSwitch();
        }
    } else if (phase == FIGHT_SEND_OUT_RELEASE_POKEMON) {
        WazaSequence_Start(Sequence_GetWaza(pokemonSequence, outWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC), true);
        if (trainerModelSequence != 0) {
            if (trainerModelSequence->lookTargetEnabled) {
                trainerModelSequence->lookTarget = lookTarget;
            }
        }
    } else if (phase == FIGHT_SEND_OUT_WAIT_POKEMON) {
        if (trainerSequence != 0) {
            Sequence_SetLookTarget(trainerSequence, pokemonSequence);
        }
        Sequence_GetWaza(pokemonSequence, outWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
        while (true) {
            if (wazaSequenceSysLastWazaIsImpactPoint(WAZA_IMPACT_POINT_BASE) == 1) {
                break;
            }
            GSthreadSwitch();
        }
        GSsndPlayVolume((u16)fightOutPokemonGetVoiceSndId(pokemon), 0, SND_FX_DEFVOL, 0);
        if (fightFloor_GetEnvSndId(0) != 0) {
            GSsndPlayVolume(fightOutPokemon_GetKanseiSndId(pokemon), 0, GSSND_MAX_VOLUME, 0);
        }
        wazaSequence = Sequence_GetWaza(pokemonSequence, outWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
        while (WazaSequence_IsActive(wazaSequence)) {
            GSthreadSwitch();
        }
        if (trainerSequence != 0) {
            Sequence_SetLookTarget(trainerSequence, 0);
        }
        if (pokemonCheckRare2(pokemonPtr) == 1) {
            wazaSequence = Sequence_GetWaza(pokemonSequence, GENERIC_WZX_ID_RAREPOKE, WAZA_SEQUENCE_CATEGORY_GENERIC);
            WazaSequence_Start(wazaSequence, true);
            while (WazaSequence_IsActive(wazaSequence)) {
                GSthreadSwitch();
            }
        }
    } else if (phase == FIGHT_SEND_OUT_FREE) {
        if (trainerModelSequence != 0) {
            if (trainerModelSequence->lookTargetEnabled) {
                trainerModelSequence->lookTarget = 0;
            }
        }
        WazaSequence_Free(Sequence_GetWaza(trainerSequence, openWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC));
        WazaSequence_Free(Sequence_GetWaza(pokemonSequence, outWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC));
        WazaSequence_Free(Sequence_GetWaza(pokemonSequence, GENERIC_WZX_ID_RAREPOKE, WAZA_SEQUENCE_CATEGORY_GENERIC));
    }
}

void fightOutPokemonModosuEffect(FightOutPokemon *pokemon, u8 phase)
{
    NullSequence *sequence;
    u32 inWzxDataId;
    WazaSequence *wazaSequence;

    sequence = fightOutPokemon_GetSequencePtr(pokemon);
    if (sequence == 0) {
        return;
    }
    inWzxDataId = itemBallDB_GetInWzxDataId(pokemon_GetCatchBallId(fightOutPokemonGetPokemonPtr(pokemon)));
    if (phase == FIGHT_WITHDRAW_LOAD) {
        Sequence_LoadWaza(sequence, inWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
    } else if (phase == FIGHT_WITHDRAW_START) {
        wazaSequence = Sequence_GetWaza(sequence, inWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
        Sequence_SetDefaultFlags(sequence);
        WazaSequence_Start(wazaSequence, true);
    } else if (phase == FIGHT_WITHDRAW_WAIT) {
        wazaSequence = Sequence_GetWaza(sequence, inWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
        while (WazaSequence_IsActive(wazaSequence)) {
            GSthreadSwitch();
        }
    } else if (phase == FIGHT_WITHDRAW_FREE_EFFECT) {
        WazaSequence_Free(Sequence_GetWaza(sequence, inWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC));
    } else if (phase == FIGHT_WITHDRAW_REMOVE_POKEMON) {
        fightOutPokemonFreeSequence(pokemon);
        fightMenuFightOutPokemonCloseStatusMenu(pokemon, (u8)fightFloor_GetFightType(0), 1);
    }
}

void fightOutPokemonKizetuEffect(FightOutPokemon *pokemon, u8 phase)
{
    WazaSequence *wazaSequence;
    NullSequence *sequence;
    FIGHT_TRAINER *trainer;
    ModelSequence *trainerSequence;
    ModelSequence *lookTarget;
    u32 downWzxDataId;
    u8 wildFlag;
    MessageId messageId;

    wildFlag = 0;
    sequence = fightOutPokemon_GetSequencePtr(pokemon);
    if (sequence == 0) {
        return;
    }
    downWzxDataId = itemBallDB_GetDowninWzxDataId(pokemon_GetCatchBallId(fightOutPokemonGetPokemonPtr(pokemon)));
    trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, pokemon);
    trainerSequence = (ModelSequence *)fightTrainer_GetSequencePtr(trainer);
    lookTarget = (ModelSequence *)fightOutPokemon_GetSequencePtr(pokemon);
    if (fightTrainerIsGcHero(trainer) == 0) {
        if ((u8)fightFloor_GetTrainer(0) == 0 || fightFloor_GetEncountDataId(0) == FIGHT_ENCOUNT_ID_UNK_401) {
            wildFlag = 1;
            downWzxDataId = GENERIC_WZX_ID_DOWN;
        }
    }
    if (phase == FIGHT_FAINT_LOAD) {
        Sequence_LoadWaza(sequence, downWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC, WAZA_SEQUENCE_VARIATION_DEFAULT);
    } else if (phase == FIGHT_FAINT_START) {
        wazaSequence = Sequence_GetWaza(sequence, downWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
        wazaSequenceSysFreeAllWazaExcept(sequence, wazaSequence);
        WazaSequence_Start(wazaSequence, true);
        if (trainerSequence == 0) {
            return;
        }
        if (trainerSequence->lookTargetEnabled) {
            trainerSequence->lookTarget = lookTarget;
        }
        trainerSequence->DoModelAnimation(MODEL_MOTION_TRAINER_DAMAGE_REACTION);
    } else if (phase == FIGHT_FAINT_WAIT) {
        Sequence_GetWaza(sequence, downWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
        if (wildFlag == 1) {
            while (true) {
                if (wazaSequenceSysLastWazaIsImpactPoint(WAZA_IMPACT_POINT_PENULTIMATE) == 1) {
                    break;
                }
                GSthreadSwitch();
            }
            fightMenuFightOutPokemonCloseStatusMenu(pokemon, (u8)fightFloor_GetFightType(0), 1);
            fightPokemonSetNonTrainerPokemonIsActiveFlag(0);
            fadeSet(FADE_OUT_BLACK, WILD_FAINT_FADE_SECONDS);
            fadeCheck(1);
            wazaSequence = Sequence_GetWaza(sequence, downWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
            while (WazaSequence_IsActive(wazaSequence)) {
                wazaSequence = Sequence_GetWaza(sequence, downWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
                GSthreadSwitch();
            }
            if (fightFloor_GetEncountDataId(0) == FIGHT_ENCOUNT_ID_UNK_401) {
                fightMainAllCamera(1, 0);
                fadeSet(FADE_IN_BLACK, WILD_FAINT_FADE_SECONDS);
            } else {
                GSsndPlayVolume(SOUND_SE_BATTLE_FAINT_EFFECT, 0, GSSND_MAX_VOLUME, 0);
                fightMainAllCamera(1, 0);
                fadeSet(FADE_IN_BLACK, WILD_FAINT_FADE_SECONDS);
                if ((u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_WILD_POKEMON) {
                    messageId = MSG_FIGHT_WILD_POKEMON_GREW_TIRED_AND_FLED;
                }
                if ((u8)fightFloor_GetFightKind(0) == FIGHT_KIND_ID_BATTLE_BINGO) {
                    messageId = MSG_FIGHT_BINGO_POKEMON_GREW_TIRED_AND_FLED;
                }
                fightMsgctrlSetValue(MSGCTRL_VALUE_ENEMY_MONS, (unsigned long)fightOutPokemonGetNamePtr(pokemon));
                fightMenuOpenMsg2(messageId, 1);
            }
        } else {
            wazaSequence = Sequence_GetWaza(sequence, downWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
            while (WazaSequence_IsActive(wazaSequence)) {
                wazaSequence = Sequence_GetWaza(sequence, downWzxDataId, WAZA_SEQUENCE_CATEGORY_GENERIC);
                GSthreadSwitch();
            }
        }
        WazaSequence_Free(wazaSequence);
        if (wildFlag == 0) {
            fightMenuFightOutPokemonCloseStatusMenu(pokemon, (u8)fightFloor_GetFightType(0), 1);
        }
        if (wildFlag == 1) {
            fightResultReadyFlag = 1;
            fightMenuCloseMsg();
        }
    } else if (phase == FIGHT_FAINT_REMOVE_POKEMON) {
        if (trainerSequence != 0) {
            if (trainerSequence->lookTargetEnabled) {
                trainerSequence->lookTarget = 0;
            }
        }
        fightOutPokemonFreeSequence(pokemon);
    }
}

void fightOutPokemonDamageEffect(FightOutPokemon *pokemon)
{
    _GSmodel *model;
    u8 i;

    model = fightOutPokemonGetGsmodelPtr(pokemon);
    if (model == 0) {
        return;
    }
    if (GSmodelGetVisibility(model) == 0) {
        return;
    }
    for (i = 0; i < DAMAGE_FLASH_COUNT; i++) {
        fightOutPokemonSetVisibility(pokemon, 1);
        GSmodelSetVisibility(model, 1);
        fightMainWaitFrame(DAMAGE_FLASH_VISIBLE_FRAMES);
        fightOutPokemonSetVisibility(pokemon, 0);
        fightMainWaitFrame(DAMAGE_FLASH_HIDDEN_FRAMES);
    }
    fightOutPokemonSetVisibility(pokemon, 1);
}

void fightOutPokemonSetVisibility(FightOutPokemon *pokemon, bool visibility)
{
    NullSequence *sequence;

    sequence = fightOutPokemon_GetSequencePtr(pokemon);
    if (sequence == 0) {
        return;
    }
    Sequence_SetVisibility(sequence, visibility);
}

} // extern "C"
