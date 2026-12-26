#ifndef FIGHTPOKEMON_H
#define FIGHTPOKEMON_H

#include <fightOutPokemon.h>
#include <fightPokemonRecord.h>
#include <fightAction.h>
#include <joutai.h>
#include <types.h>
#include <bool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FightOutPokemon FightOutPokemon;
struct FIGHT_SIDE;
struct FIGHT_TRAINER;
struct _GSmodel;
struct NullSequence;
struct MENU_POKEMON_STATUS;
struct MENU_LVUP_STATUS;
struct MENU_WAZA_STATUS;
#ifdef __cplusplus
class Hero;
#else
typedef struct Hero Hero;
#endif

enum FIGHT_AI_FIX_WAZA {
    FIGHT_AI_FIX_WAZA_CLEAR,
    FIGHT_AI_FIX_WAZA_SLOT_1,
    FIGHT_AI_FIX_WAZA_SLOT_2,
    FIGHT_AI_FIX_WAZA_SLOT_3,
    FIGHT_AI_FIX_WAZA_SLOT_4,
    FIGHT_AI_FIX_WAZA_FREE,
    FIGHT_AI_FIX_WAZA_DONE,
    FIGHT_AI_FIX_WAZA_REPEAT
};

enum FIGHT_AI_FIX_DEF {
    FIGHT_AI_FIX_DEF_CLEAR,
    FIGHT_AI_FIX_DEF_SELF,
    FIGHT_AI_FIX_DEF_PARTNER,
    FIGHT_AI_FIX_DEF_OPPONENT_FIRST,
    FIGHT_AI_FIX_DEF_OPPONENT_SECOND,
    FIGHT_AI_FIX_DEF_FREE
};

Pokemon *fightPokemonGetPokemonPtr(FightPokemon *pokemon);
void fightPokemonSetBuffJoutaiDataId(FightPokemon *pokemon, u16 dataId, u32 buff);
u32 fightPokemonGetBuffJoutaiDataId(FightPokemon *pokemon, u16 dataId);
void fightPokemonCopyJoutaiDataId(FightPokemon *destination, FightPokemon *source, u16 dataId);
void fightPokemonSetIdBuffJoutaiDataId(FightPokemon *pokemon, u16 dataId, u16 idBuff);
u16 fightPokemonGetIdBuffJoutaiDataId(FightPokemon *pokemon, u16 dataId);
u16 fightPokemonGetUserFightTargetIdJoutaiDataId(FightPokemon *pokemon, u16 dataId);
void fightPokemonSetKaisuuJoutaiDataId(FightPokemon *pokemon, u16 dataId, s8 kaisuu);
void fightPokemonSetNowKaisuuJoutaiDataId(FightPokemon *pokemon, u16 dataId, s8 nowKaisuu);
s8 fightPokemonGetNowKaisuuJoutaiDataId(FightPokemon *pokemon, u16 dataId);
s8 fightPokemonGetKaisuuJoutaiDataId(FightPokemon *pokemon, u16 dataId);
void fightPokemonSetCountAsJoutaiDataId(FightPokemon *pokemon, u16 dataId, s16 count);
s16 fightPokemonGetCountAsJoutaiDataId(FightPokemon *pokemon, u16 dataId);
void fightPokemonWriteJoutaiDataId(FightPokemon *pokemon, u16 dataId, u16 targetId);
u8 fightPokemonCheckWriteJoutaiDataId(FightPokemon *pokemon, u16 dataId);
u8 fightPokemonIsJoutaiDataId(FightPokemon *pokemon, u16 dataId);
void fightPokemonInitJoutaiDataId(FightPokemon *pokemon, u16 dataId);
Pokemon *fightOutPokemonGetPokemonPtr(FightOutPokemon *pokemon);
u8 figthPokemonGetLevel(FightPokemon *pokemon);
u16 figthPokemonGetPokemonDataId(FightPokemon *pokemon);
bool fightPokemonCheckValid(FightPokemon *pokemon);
bool fightPokemonCheckFightOut(FightPokemon *pokemon);
u8 fightPokemonCheckMotoFightPokemon(FightPokemon *pokemon, FightOutPokemon *fightoutPokemon);
u16 fightPokemonGetSoubiItemDataId(FightPokemon *pokemon);
u16 fightPokemonGetSoubiItemSoubiDataId(FightPokemon *pokemon);
s32 fightPokemonGetSoubiItemBuff(FightPokemon *pokemon);
void fightPokemonGetFriendFormPokemonFriendFilterId(FightPokemon *pokemon, u32 filterID);
void fightPokemonGetEffortFromPokemon(FightPokemon *pokemon, u8 pokerus, u16 speciesID);
s32 fightPokemonGetLevelToExp(FightPokemon *pokemon, u8 level);
void figthPokemonSetExp(FightPokemon *pokemon, u32 exp);
u32 figthPokemonGetExp(FightPokemon *pokemon);
void fightPokemonGrowBasisStatus(FightPokemon *pokemon, u32 exp);
void fightPokemonToMenuLvupStatus(FightPokemon *pokemon, struct MENU_LVUP_STATUS *status);
void fightPokemonToMenuWazaStatus(FightPokemon *pokemon, struct MENU_WAZA_STATUS *status);
u32 fightOutPokemonGetVoiceSndId(FightOutPokemon *pokemon);
u16 *fightOutPokemonGetNamePtr(FightOutPokemon *pokemon);
u16 *fightPokemonGetNamePtr(FightPokemon *pokemon);
u8 fightOutPokemonIsUseHensinBuff(FightOutPokemon *pokemon);
u16 fightOutPokemonGetTokuseiDataId(FightOutPokemon *pokemon);
enum FightWazaUseResult {
    FIGHT_WAZA_USE_ALLOWED,
    FIGHT_WAZA_USE_DISABLED,
    FIGHT_WAZA_USE_TORMENT,
    FIGHT_WAZA_USE_TAUNT,
    FIGHT_WAZA_USE_IMPRISONED,
    FIGHT_WAZA_USE_CHOICE_LOCKED,
    FIGHT_WAZA_USE_SLOT_UNAVAILABLE
};

enum FightWazaCheckMode {
    FIGHT_WAZA_CHECK_NO_RESET,
    FIGHT_WAZA_CHECK_RESET_JOUTAI_KEEP
};

u8 fightOutPokemonCheckCanOutOkWazaBanme(FightOutPokemon *pokemon, u16 wazaIndex,
                                       u8 resetJoutaiKeep, u16 *forcedWazaId);
u8 fightOutPokemonCheckFightActionWazaSelect(FightOutPokemon *pokemon, u8 checkFlag);
u8 fightOutPokemonCheckWaruagaki(FightOutPokemon *pokemon);
u8 fightOutPokemonGetOutOkWazaBanmeAry(FightOutPokemon *pokemon, s16 *wazaBanmeAry);
void fightOutPokemonGetRndStatus(FightOutPokemon *pokemon, u32 *random1, u32 *random2);
u16 fightOutPokemonMaxHpWaruValue(FightOutPokemon *pokemon, u16 divisor);
u16 fightOutPokemonNowHpWaruValue(FightOutPokemon *pokemon, u16 divisor);
s32 fightOutPokemonGetNowHpPercentage(FightOutPokemon *pokemon);
u8 fightOutPokemonIsJoutaiKaragenki(FightOutPokemon *pokemon);
u32 fightOutPokemonGetNowNimbleness(FightOutPokemon *pokemon, u8 doBadgeCheckFlag, u8 tenkouDataId,
                                   u16 firstAttackRnd, Hero *hero);
s8 fightOutPokemonGetFightActionPri(FightOutPokemon *pokemon);
u16 fightOutPokemonGetCmpNimblenessWazaDataId(FightOutPokemon *pokemon);
u8 fightOutPokemonIsJoutaiDataId(FightOutPokemon *pokemon, u16 status);
void fightOutPokemonInitOneTurn(FightOutPokemon *pokemon);
void fightOutPokemonInitOneSelfTurn(FightOutPokemon *pokemon);
void fightOutPokemonInitJoutaiKeep(FightOutPokemon *pokemon);
s8 fightOutPokemonGetNowKaisuuJoutaiDataId(FightOutPokemon *pokemon, u16 id);
s8 fightOutPokemonGetKaisuuJoutaiDataId(FightOutPokemon *pokemon, u16 id);
void fightOutPokemonSetNowKaisuuJoutaiDataId(FightOutPokemon *pokemon, u16 id, s8 count);
s32 fightOutPokemonGetJoutaiMigawariHp(FightOutPokemon *pokemon);
u8 fightOutPokemonIsZokuseiDataId(FightOutPokemon *pokemon, u16 type);
u8 fightOutPokemonIsHpMantan(FightOutPokemon *pokemon);
bool fightOutPokemonCheckFightOut(FightOutPokemon *pokemon);
u8 fightOutPokemonCheckIrekaeReserveFightPokemon(FightOutPokemon *fightoutPokemon,
                                                FightPokemon *pokemon);

enum FightActionItemKindComparison {
    FIGHT_ACTION_ITEM_KIND_MISMATCH,
    FIGHT_ACTION_ITEM_KIND_MATCH
};

u8 fightOutPokemonIsFightActionUseItemKind(FightOutPokemon *pokemon, u8 itemKind,
                                             u8 matchKind, u8 unused);
u8 fightOutPokemonIsFightActionUseItem(FightOutPokemon *pokemon, u16 itemDataId, void *target);
u16 fightOutPokemonGetFightActionUseItemDataId(FightOutPokemon *pokemon);
u16 *fightOutPokemonGetNicknamePtr(FightOutPokemon *pokemon);
u16 *fightPokemonGetNicknamePtr(FightPokemon *pokemon);
u8 fightOutPokemonCheckWriteJoutaiDataId(FightOutPokemon *pokemon, u16 status);
void fightOutPokemonWriteJoutaiDataId(FightOutPokemon *pokemon, u16 status, u16 targetId);
u16 fightOutPokemonGetIdBuffJoutaiDataId(FightOutPokemon *pokemon, u16 id);
void fightOutPokemon_SetHitWazaDataId(FightOutPokemon *pokemon, u16 dataId);
void fightOutPokemon_SetHitWazaZokuseiDataId(FightOutPokemon *pokemon, u16 dataId);
u16 fightOutPokemonGetSoubiItemDataId(FightOutPokemon *pokemon);
u16 fightOutPokemonGetSoubiItemSoubiDataId(FightOutPokemon *pokemon);
s32 figthOutPokemonGetSoubiItemBuff(FightOutPokemon *pokemon);
u8 fightOutPokemonIsJoutaiNormal(FightOutPokemon *pokemon);
void fightOutPokemonResetSeqStatus(FightOutPokemon *pokemon, u16 status);
u8 fightOutPokemonIsNokoriHpFollowing(FightOutPokemon *pokemon, u16 divisor);
s8 fightOutPokemonGetTasteLike(FightOutPokemon *pokemon, u16 taste);
void fightOutPokemonSetKaisuuJoutaiDataId(FightOutPokemon *pokemon, u16 status, s8 count);
void fightOutPokemonLoadWazaEffect(FightOutPokemon *pokemon, u16 wazaId, u16 category, u8 variation);
void fightOutPokemonWazaEffect(FightOutPokemon *pokemon, u16 wazaId, u16 category, bool wait, s32 statusMenuSelector);
void fightOutPokemonFreeWazaEffect(FightOutPokemon *pokemon, u16 wazaId, u16 category);
u8 fightOutPokemonGetFightOutPokemonEnemyOumuWazaDataIdAry(FightOutPokemon *pokemon, u16 *moves);
void fightOutPokemonCreateFightPokemonEnemyAryEnemySideAll(FightOutPokemon *pokemon, struct FIGHT_SIDE *side);
void fightOutPokemonSetMeetEnemyFightPokemonEnemySideAll(FightOutPokemon *pokemon, struct FIGHT_SIDE *side);
void fightOutPokemonInitFightPokemonEnemyAry(FightOutPokemon *pokemon, FightOutPokemon *target);
struct FightOutPokemonEnemy *fightOutPokemonCreateFightPokemonEnemyAry(FightOutPokemon *pokemon,
                                                                       FightOutPokemon *target);

void fightOutPokemonSetTokuseiDataId(FightOutPokemon *pokemon, u16 abilityId);
u16 fightOutPokemonGetZokuseiDataId(FightOutPokemon *pokemon, u8 index);
void fightOutPokemonSetZokuseiDataId(FightOutPokemon *pokemon, u8 index, u16 typeId);
void fightOutPokemonInitJoutaiDataId(FightOutPokemon *pokemon, u16 statusId);
u32 fightOutPokemonGetBuffJoutaiDataId(FightOutPokemon *pokemon, u16 id);

s16 fightOutPokemonGetCountAsJoutaiDataId(FightOutPokemon *pokemon, u16 statusId);
u8 figthOutPokemonGetLevel(FightOutPokemon *pokemon);
enum { FIGHT_POKEMON_RARE_AUTO = -1 };
struct NullSequence *fightOutPokemonCreateSequence(FightOutPokemon *pokemon, u16 tenkou, s8 rare);
u16 figthOutPokemonGetPokemonDataId(FightOutPokemon *pokemon);
FIGHT_ACTION *fightOutPokemonCreateFightActionAttackWaza(FightOutPokemon *pokemon, struct FIGHT_ACTION_DATA_dd_ *motoActionData, u16 actionKind, s32 bufferSelector, struct FIGHT_ACTION_DATA_dd_ *wazaActionData, u32 wazaId, u16 targetId, s8 stockWaza, u8 autoMakeFlag);
FIGHT_ACTION *fightOutPokemonCreateFightActionUseItem(FightOutPokemon *pokemon, struct FIGHT_ACTION_DATA_dd_ *motoActionData, u16 actionKind, s32 bufferSelector, struct FIGHT_ACTION_DATA_dd_ *itemActionData, u32 itemDataId, u16 targetId, s32 stockItem, u8 autoMakeFlag);
void fightOutPokemonCreate(FightOutPokemon *fightOutPokemon, FightPokemon *pokemon, struct NullSequence *sequence);
u8 fightOutPokemonIsFightActionAttackWazaOut(FightOutPokemon *pokemon, u16 wazaDataId, void *target);
FIGHT_ACTION *fightOutPokemonCreateFightAction(FightOutPokemon *pokemon, FIGHT_ACTION_DATA_dd_ *motoActionData, u16 kind, s32 bufferSelector, FIGHT_ACTION_DATA_dd_ *actionData, u32 buffDataId);
void fightOutPokemon_SetAbicntAverage(FightOutPokemon *pokemon, u8 abicnt);
u8 fightOutPokemonIsGcHeroFightOutPokemon(FightOutPokemon *pokemon);
u8 fightOutPokemonIsHinsi(FightOutPokemon *pokemon);
u8 fightOutPokemon_GetFixAiWaza(FightOutPokemon *pokemon);
u8 fightOutPokemon_GetFixAiDef(FightOutPokemon *pokemon);
bool fightOutPokemonCheckValid(FightOutPokemon *pokemon);
void fightOutPokemonInitFightActionBuff(FightOutPokemon *pokemon);
u8 fightOutPokemonIsAlly(FightOutPokemon *a, FightOutPokemon *b);
u16 fightOutPokemonIsJoutaiKie(FightOutPokemon *pokemon);
u8 fightOutPokemonCheckNoAttackFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonGetSex(FightOutPokemon *pokemon);
u8 fightOutPokemon_GetVanishoffFlag(FightOutPokemon *pokemon);
void fightOutPokemonInitJoutaiKie(FightOutPokemon *pokemon);
void fightOutPokemon_SetLastReceiveWazaTargetDataId(FightOutPokemon *pokemon, u16 targetId);
void fightOutPokemon_SetLastSelectWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId);
void fightOutPokemon_SetLastUseWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId);
void fightOutPokemon_SetSketchWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId);
void fightOutPokemonSetIdBuffJoutaiDataId(FightOutPokemon *pokemon, u16 dataId, u16 wazaDataId);
void fightOutPokemonSetVisibility(FightOutPokemon *pokemon, bool visibility);
void fightOutPokemonSetOumuWazaDataId(FightOutPokemon *defender, FightOutPokemon *attacker, u16 wazaDataId);
void fightPokemonSetNonTrainerPokemonIsActiveFlag(u8 flag);
u8 fightPokemonGetNonTrainerPokemonIsActiveFlag(void);

void fightOutPokemon_SetStockItemDataId(FightOutPokemon *pokemon, u16 item);
u16 fightOutPokemonGetAllAbiCnt(FightOutPokemon *pokemon);
void fightOutPokemonCopyStatus(FightOutPokemon *destination, FightOutPokemon *source, u16 status);
void fightOutPokemonCopyJoutaiDataId(FightOutPokemon *destination, FightOutPokemon *source, u16 dataId);
s8 fightPokemonGetTasteLike(FightPokemon *pokemon, u16 taste);
u16 fightPokemonDoItemSoubi(FightPokemon *pokemon, u16 item, u8 equip);
u8 fightPokemonGetSex(FightPokemon *pokemon);
u8 fightPokemonIsHpMantan(FightPokemon *pokemon);
u16 fightOutPokemonDoItemSoubi(FightOutPokemon *pokemon, u16 item, u8 equip, u8 recordUsedItem);
void fightOutPokemonCopyAllAbiCnt(FightOutPokemon *copy, FightOutPokemon *source);
void fightOutPokemonSetBuffJoutaiDataId(FightOutPokemon *pokemon, u16 dataId, u32 buff);
u16 fightOutPokemonGetUserFightTargetIdJoutaiDataId(FightOutPokemon *pokemon, u16 status);
void fightOutPokemonToMenuPokemonStatus(FightOutPokemon *pokemon,
                                        struct MENU_POKEMON_STATUS *status);
void fightOutPokemonToMenuWazaStatus(FightOutPokemon *pokemon,
                                    struct MENU_WAZA_STATUS *status);
void fightOutPokemonSetHensinStatusAfterLevelUp(FightOutPokemon *pokemon);
void fightOutPokemonSetHensinFightPokemonStatusId(FightOutPokemon *pokemon, u16 statusId, u8 flag);
void fightOutPokemonSetHensinPokemonStatusId(FightOutPokemon *pokemon, u16 statusId, u16 index, u8 flag);
void fightOutPokemonCopyHensinStatus(FightOutPokemon *source, FightOutPokemon *destination);
u8 fightOutPokemonUseHensinBuff(FightOutPokemon *pokemon);
void fightOutPokemonAddFightOutPokemonEnemyDamage(FightOutPokemon *target,
                                                  FightOutPokemon *attacker, u16 damage);

void fightPokemonReplace(FightPokemon *pokemon, FightPokemon *replacePokemon);
void fightPokemonInit(FightPokemon *pokemon);
void fightPokemonInitAry(FightPokemon *pokemon, u16 count);
void fightPokemonCreate(struct FIGHT_TRAINER *trainer, FightPokemon *pokemon, Pokemon *motoPokemon, s16 entryId);

void fightOutPokemonInit(FightOutPokemon *pokemon);
void fightOutPokemonInitAry(FightOutPokemon *pokemonAry, u16 count);
void fightOutPokemonInitAbiCntAll(FightOutPokemon *pokemon);
void fightOutPokemonInitFightOutPokemonEnemyAry(FightOutPokemon *pokemon);
s8 fightOutPokemonSetMeetEnemyFightPokemon(FightOutPokemon *pokemon, FightPokemon *target);
u8 fightOutPokemonCheckMeetEnemyFightPokemon(FightOutPokemon *pokemon, FightPokemon *target);
void fightOutPokemonSetOnZukanFlag(FightOutPokemon *pokemon, u8 flag);
s16 fightOutPokemonGetFightEntryId(FightOutPokemon *pokemon);
u8 fightOutPokemonCheckFightActionSelect(FightOutPokemon *pokemon, u8 checkFlag);
static const s32 ZOKUSEI_LIST_UNUSED_ENTRY = -1;
u16 fightOutPokemonGetTeikouZokuseiDataIdAry(FightOutPokemon *pokemon, u16 zokuseiDataId, s32 *zokuseiDataIdAry);

struct _GSmodel *fightOutPokemonGetGsmodelPtr(FightOutPokemon *pokemon);
void fightOutPokemonFreeSequence(FightOutPokemon *pokemon);
void fightOutPokemonRegWzxFree(FightOutPokemon *pokemon);
void fightOutPokemonRegWzxLoad(FightOutPokemon *pokemon);
void fightOutPokemonSetWazaEffectDownFlag(FightOutPokemon *pokemon, bool downFlag);
void fightOutPokemonFreeAllSequenceWaza(FightOutPokemon *pokemon);

enum FightSequenceOperation {
    FIGHT_SEQUENCE_OPERATION_LOAD,
    FIGHT_SEQUENCE_OPERATION_START,
    FIGHT_SEQUENCE_OPERATION_WAIT,
    FIGHT_SEQUENCE_OPERATION_FREE,
    FIGHT_SEQUENCE_OPERATION_STOP
};

enum FightDarkEffectKind {
    FIGHT_DARK_EFFECT_REVEAL,
    FIGHT_DARK_EFFECT_ENTER_HYPER_MODE,
    FIGHT_DARK_EFFECT_HYPER_MODE_ACTIVE
};

static const u8 CAPTURE_MAX_SHAKES = 3;
static const u8 CAPTURE_SUCCESS_COUNT = CAPTURE_MAX_SHAKES + 1;

enum FightCapturePhase {
    FIGHT_CAPTURE_LOAD,
    FIGHT_CAPTURE_THROW_AND_SHAKE,
    FIGHT_CAPTURE_START_BREAKOUT,
    FIGHT_CAPTURE_WAIT_BREAKOUT,
    FIGHT_CAPTURE_FREE
};

enum FightSendOutPhase {
    FIGHT_SEND_OUT_LOAD,
    FIGHT_SEND_OUT_START_BALL_OPEN,
    FIGHT_SEND_OUT_WAIT_BALL_OPEN,
    FIGHT_SEND_OUT_RELEASE_POKEMON,
    FIGHT_SEND_OUT_WAIT_POKEMON,
    FIGHT_SEND_OUT_FREE
};

enum FightWithdrawPhase {
    FIGHT_WITHDRAW_LOAD,
    FIGHT_WITHDRAW_START,
    FIGHT_WITHDRAW_WAIT,
    FIGHT_WITHDRAW_FREE_EFFECT,
    FIGHT_WITHDRAW_REMOVE_POKEMON
};

enum FightFaintPhase {
    FIGHT_FAINT_LOAD,
    FIGHT_FAINT_START,
    FIGHT_FAINT_WAIT,
    FIGHT_FAINT_REMOVE_POKEMON
};

void fightOutPokemonDarkPokemonKaijoEffect(FightOutPokemon *pokemon, u8 wokeFromSleep, u8 endedHyperMode, u8 raisedAccuracy, s32 msgId, u8 operation);
void fightOutPokemonDarkPokemonEffect(FightOutPokemon *pokemon, u8 openDarkStatusMenu, u8 kind, u8 operation);
void fightOutPokemonHokakuEffect(FightOutPokemon *pokemon, u8 shakeCount, u16 itemId, u8 phase, u8 *savedFlags);
void fightOutPokemonDasuEffect(struct FIGHT_TRAINER *trainer, FightOutPokemon *pokemon, u8 phase);
void fightOutPokemonModosuEffect(FightOutPokemon *pokemon, u8 phase);
void fightOutPokemonKizetuEffect(FightOutPokemon *pokemon, u8 phase);
void fightOutPokemonDamageEffect(FightOutPokemon *pokemon);

#ifdef __cplusplus
}
#endif

#endif
