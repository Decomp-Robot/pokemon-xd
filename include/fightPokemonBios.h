#ifndef FIGHTPOKEMONBIOS_H
#define FIGHTPOKEMONBIOS_H

#include <fightPokemon.h>
#include <types.h>

#ifdef __cplusplus
extern "C" {
#endif

s16 fightPokemonBiosGetEntryId(FightPokemon *pokemon);
Pokemon *fightPokemonBiosGetMotoPokemonPtr(FightPokemon *pokemon);

u16 fightOutPokemonBiosGetZokuseiDataId(FightOutPokemon *pokemon, u8 index);

void fightOutPokemonBiosCopy(FightOutPokemon *dst, const FightOutPokemon *src);

// Deployed move memory: the remembered move, Bide damage and the last moves
// a Pokemon selected, used and received. A missing record has no stored move.
void fightOutPokemonBiosSetOumuWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId);
void fightOutPokemonBiosSetGamanDamageTargetId(FightOutPokemon *pokemon, u16 targetDataId);
void fightOutPokemonBiosSetGamanDamageValue(FightOutPokemon *pokemon, s16 damage);
void fightOutPokemonBiosSetHitWazaZokuseiDataId(FightOutPokemon *pokemon, u16 zokuseiDataId);
void fightOutPokemonBiosSetHitWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId);
void fightOutPokemonBiosSetLastReceiveWazaTargetDataId(FightOutPokemon *pokemon, u16 targetDataId);
void fightOutPokemonBiosSetLastUseWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId);
void fightOutPokemonBiosSetLastSelectWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId);
void fightOutPokemonBiosSetSketchWazaDataId(FightOutPokemon *pokemon, u16 wazaDataId);

FIGHT_WAZA *fightOutPokemonBiosGetKeepFightWazaPtr(FightOutPokemon *pokemon);
u16 fightOutPokemonBiosGetOumuWazaDataId(FightOutPokemon *pokemon);
u16 fightOutPokemonBiosGetGamanDamageTargetId(FightOutPokemon *pokemon);
s16 fightOutPokemonBiosGetGamanDamageValue(FightOutPokemon *pokemon);
u16 fightOutPokemonBiosGetHitWazaZokuseiDataId(FightOutPokemon *pokemon);
u16 fightOutPokemonBiosGetHitWazaDataId(FightOutPokemon *pokemon);
u16 fightOutPokemonBiosGetLastReceiveWazaTargetDataId(FightOutPokemon *pokemon);
u16 fightOutPokemonBiosGetLastUseWazaDataId(FightOutPokemon *pokemon);
u16 fightOutPokemonBiosGetLastSelectWazaDataId(FightOutPokemon *pokemon);
u16 fightOutPokemonBiosGetSketchWazaDataId(FightOutPokemon *pokemon);

void fightOutPokemonEnemyBiosSetDamage(FightOutPokemonEnemy *enemy, u16 damage);
void fightOutPokemonEnemyBiosSetInitHp(FightOutPokemonEnemy *enemy, u16 initHp);
void fightOutPokemonEnemyBiosSetOumuWazaDataId(FightOutPokemonEnemy *enemy, u16 wazaDataId);
void fightOutPokemonEnemyBiosSetTargetFightOutPokemonPtr(FightOutPokemonEnemy *enemy,
                                                         FightOutPokemon *target);
u16 fightOutPokemonEnemyBiosGetDamage(FightOutPokemonEnemy *enemy);
u16 fightOutPokemonEnemyBiosGetInitHp(FightOutPokemonEnemy *enemy);
u16 fightOutPokemonEnemyBiosGetOumuWazaDataId(FightOutPokemonEnemy *enemy);
FightOutPokemon *fightOutPokemonEnemyBiosGetTargetFightOutPokemonPtr(FightOutPokemonEnemy *enemy);
FightOutPokemonEnemy *fightOutPokemonBiosGetFightOutPokemonEnemyPtr(FightOutPokemon *pokemon,
                                                                   u16 index);

void fightOutPokemonBiosSetIrekaeTargetEntryId(FightOutPokemon *pokemon, s16 entryId);
s16 fightOutPokemonBiosGetIrekaeTargetEntryId(FightOutPokemon *pokemon);
void fightOutPokemonBiosSetKizetuFlag(FightOutPokemon *pokemon, u8 flag);
u8 fightOutPokemonBiosGetKizetuFlag(FightOutPokemon *pokemon);
void fightOutPokemonBiosSetMyselfDamageSpeTargetId(FightOutPokemon *pokemon, u16 targetDataId);
void fightOutPokemonBiosSetMyselfDamageSpeValue(FightOutPokemon *pokemon, s16 damage);
void fightOutPokemonBiosSetMyselfDamageAtkTargetId(FightOutPokemon *pokemon, u16 targetDataId);
void fightOutPokemonBiosSetMyselfDamageAtkValue(FightOutPokemon *pokemon, s16 damage);
void fightOutPokemonBiosSetKaigaraDamageValue(FightOutPokemon *pokemon, s32 damage);
void fightOutPokemonBiosSetItemKoraetaFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetIrekaetaFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetNoPressureFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetDoTraceFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetDoIkakuFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetVanishoffFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetReceivesWazaHiraishinFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetDoClearbodyFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetFightActionFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetPassPpdecFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetHirumuNoAttackFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetIchamonNoAttackFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetChouhatsuNoAttackFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetKanashibariNoAttackFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetMeroMeroNoAttackFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetHuuinNoAttackFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetItemNigeruFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetTameWazaFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetOutWazaKoukanaiFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetKonranMyselfAttackFlag(FightOutPokemon *pokemon, u8 flag);
void fightOutPokemonBiosSetMahiNoAttackFlag(FightOutPokemon *pokemon, u8 flag);
u16 fightOutPokemonBiosGetMyselfDamageSpeTargetId(FightOutPokemon *pokemon);
s16 fightOutPokemonBiosGetMyselfDamageSpeValue(FightOutPokemon *pokemon);
u16 fightOutPokemonBiosGetMyselfDamageAtkTargetId(FightOutPokemon *pokemon);
s16 fightOutPokemonBiosGetMyselfDamageAtkValue(FightOutPokemon *pokemon);
s32 fightOutPokemonBiosGetKaigaraDamageValue(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetItemKoraetaFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetIrekaetaFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetNoPressureFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetDoTraceFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetDoIkakuFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetVanishoffFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetReceivesWazaHiraishinFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetDoClearbodyFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetFightActionFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetPassPpdecFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetHirumuNoAttackFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetIchamonNoAttackFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetChouhatsuNoAttackFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetKanashibariNoAttackFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetMeroMeroNoAttackFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetHuuinNoAttackFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetItemNigeruFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetTameWazaFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetOutWazaKoukanaiFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetKonranMyselfAttackFlag(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetMahiNoAttackFlag(FightOutPokemon *pokemon);
s32 *fightOutPokemonBiosGetWazaMenuCurPtr(FightOutPokemon *pokemon);
void fightOutPokemonBiosSetTokuseiDataId(FightOutPokemon *pokemon, u16 tokuseiDataId);
u16 fightOutPokemonBiosGetTokuseiDataId(FightOutPokemon *pokemon);
void fightOutPokemonBiosSetZokuseiDataId(FightOutPokemon *pokemon, u8 index, u16 zokuseiDataId);
FIGHT_ACTION *fightOutPokemonBiosGetFightActionBuffPtr(FightOutPokemon *pokemon);
void fightOutPokemonBiosSetMeetEnemyFightPokemonEntryId(FightOutPokemon *pokemon, u8 index,
                                                        s16 entryId);
s16 fightOutPokemonBiosGetMeetEnemyFightPokemonEntryId(FightOutPokemon *pokemon, u8 index);
void fightOutPokemonBiosSetDamageSpeTargetId(FightOutPokemon *pokemon, u16 targetDataId);
void fightOutPokemonBiosSetDamageSpeValue(FightOutPokemon *pokemon, s16 damage);
void fightOutPokemonBiosSetDamageAtkTargetId(FightOutPokemon *pokemon, u16 targetDataId);
void fightOutPokemonBiosSetDamageAtkValue(FightOutPokemon *pokemon, s16 damage);
void fightOutPokemonBiosSetSuccessCnt(FightOutPokemon *pokemon, u8 cnt);
void fightOutPokemonBiosSetStockItemDataId(FightOutPokemon *pokemon, u16 itemDataId);
void fightOutPokemonBiosSetUsedItemDataId(FightOutPokemon *pokemon, u16 itemDataId);
void fightOutPokemonBiosSetNamakeFlag(FightOutPokemon *pokemon, u8 flag);
u16 fightOutPokemonBiosGetDamageSpeTargetId(FightOutPokemon *pokemon);
s16 fightOutPokemonBiosGetDamageSpeValue(FightOutPokemon *pokemon);
u16 fightOutPokemonBiosGetDamageAtkTargetId(FightOutPokemon *pokemon);
s16 fightOutPokemonBiosGetDamageAtkValue(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetSuccessCnt(FightOutPokemon *pokemon);
u16 fightOutPokemonBiosGetStockItemDataId(FightOutPokemon *pokemon);
u16 fightOutPokemonBiosGetUsedItemDataId(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetNamakeFlag(FightOutPokemon *pokemon);
void fightOutPokemonBiosSetSequencePtr(FightOutPokemon *pokemon, struct NullSequence *sequence);
struct NullSequence *fightOutPokemonBiosGetSequencePtr(FightOutPokemon *pokemon);
void fightOutPokemonBiosSetFightoutTurnCount(FightOutPokemon *pokemon, u16 turnCount);
void fightOutPokemonBiosSetHensinMotoPkxId(FightOutPokemon *pokemon, u16 pkxId);
void fightOutPokemonBiosSetAbicntAvoid(FightOutPokemon *pokemon, u8 abicnt);
void fightOutPokemonBiosSetAbicntAverage(FightOutPokemon *pokemon, u8 abicnt);
void fightOutPokemonBiosSetAbicntNimbleness(FightOutPokemon *pokemon, u8 abicnt);
void fightOutPokemonBiosSetAbicntSpeDef(FightOutPokemon *pokemon, u8 abicnt);
void fightOutPokemonBiosSetAbicntSpeAtk(FightOutPokemon *pokemon, u8 abicnt);
void fightOutPokemonBiosSetAbicntPhyDef(FightOutPokemon *pokemon, u8 abicnt);
void fightOutPokemonBiosSetAbicntPhyAtk(FightOutPokemon *pokemon, u8 abicnt);
void fightOutPokemonBiosSetFightPokemonPtr(FightOutPokemon *pokemon, FightPokemon *fightPokemon);
void fightOutPokemonBiosSetMotoFightPokemonPtr(FightOutPokemon *pokemon,
                                               FightPokemon *fightPokemon);
void fightPokemonBiosSetHokakuFlag(FightPokemon *pokemon, u8 flag);
u8 fightPokemonBiosGetHokakuFlag(FightPokemon *pokemon);
void fightPokemonBiosSetDarkOutFlag(FightPokemon *pokemon, u8 flag);
void fightPokemonBiosSetLevelUpFlag(FightPokemon *pokemon, u8 flag);
void fightPokemonBiosSetCatchEntryFlag(FightPokemon *pokemon, u8 flag);
void fightPokemonBiosSetEntryId(FightPokemon *pokemon, s16 entryId);
void fightPokemonBiosSetMotoPokemonPtr(FightPokemon *pokemon, Pokemon * pokemonPtr);
u16 fightOutPokemonBiosGetFightoutTurnCount(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetAbicntAvoid(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetAbicntAverage(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetAbicntNimbleness(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetAbicntSpeDef(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetAbicntSpeAtk(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetAbicntPhyDef(FightOutPokemon *pokemon);
u8 fightOutPokemonBiosGetAbicntPhyAtk(FightOutPokemon *pokemon);
FIGHT_ITEM *fightOutPokemonBiosGetFightItemPtr(FightOutPokemon *pokemon);
FIGHT_WAZA *fightOutPokemonBiosGetFightWazaPtr(FightOutPokemon *pokemon);
_JOUTAI *fightOutPokemonBiosGetFightoutJoutaiPtr(FightOutPokemon *pokemon, u16 index);
FightPokemon *fightOutPokemonBiosGetFightPokemonHensinBuffPtr(FightOutPokemon *pokemon);
FightPokemon *fightOutPokemonBiosGetFightPokemonPtr(FightOutPokemon *pokemon);
FightPokemon *fightOutPokemonBiosGetMotoFightPokemonPtr(FightOutPokemon *pokemon);
u8 fightPokemonBiosGetDarkOutFlag(FightPokemon *pokemon);
u8 fightPokemonBiosGetLevelUpFlag(FightPokemon *pokemon);
u8 fightPokemonBiosGetCatchEntryFlag(FightPokemon *pokemon);
_JOUTAI *fightPokemonBiosGetFightJoutaiPtr(FightPokemon *pokemon, u16 index);
Pokemon *fightPokemonBiosGetPokemonBuffPtr(FightPokemon *pokemon);

#ifdef __cplusplus
}
#endif

#endif
