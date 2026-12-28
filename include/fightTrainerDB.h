#ifndef FIGHT_TRAINER_DB_H
#define FIGHT_TRAINER_DB_H

#include <types.h>
#include <bool.h>

enum FightTrainerKindDataId {
    FIGHT_TRAINER_KIND_NONE,
    FIGHT_TRAINER_KIND_PLAYER,
    FIGHT_TRAINER_KIND_VS_MALE,
    FIGHT_TRAINER_KIND_VS_FEMALE,
    FIGHT_TRAINER_KIND_GRAND_MASTER,
    FIGHT_TRAINER_KIND_MYSTERY_MAN,
    FIGHT_TRAINER_KIND_CIPHER_ADMIN,
    FIGHT_TRAINER_KIND_THUG,
    FIGHT_TRAINER_KIND_RECRUIT,
    FIGHT_TRAINER_KIND_SNAGEM_HEAD,
    FIGHT_TRAINER_KIND_ROBO_GROUDON,
    FIGHT_TRAINER_KIND_WANDERER,
    FIGHT_TRAINER_KIND_MYTH_TRAINER,
    FIGHT_TRAINER_KIND_PRE_GYM_LEADER,
    FIGHT_TRAINER_KIND_KAMINKO_AIDE,
    FIGHT_TRAINER_KIND_ROGUE,
    FIGHT_TRAINER_KIND_SPY,
    FIGHT_TRAINER_KIND_CIPHER_PEON,
    FIGHT_TRAINER_KIND_SUPERTRAINER,
    FIGHT_TRAINER_KIND_AREA_LEADER,
    FIGHT_TRAINER_KIND_COOLTRAINER,
    FIGHT_TRAINER_KIND_FUN_OLD_MAN,
    FIGHT_TRAINER_KIND_CURMUDGEON,
    FIGHT_TRAINER_KIND_MATRON,
    FIGHT_TRAINER_KIND_CASUAL_GUY,
    FIGHT_TRAINER_KIND_TEAM_SNAGEM,
    FIGHT_TRAINER_KIND_CHASER,
    FIGHT_TRAINER_KIND_HUNTER,
    FIGHT_TRAINER_KIND_RIDER,
    FIGHT_TRAINER_KIND_WORKER,
    FIGHT_TRAINER_KIND_RESEARCHER,
    FIGHT_TRAINER_KIND_NAVIGATOR,
    FIGHT_TRAINER_KIND_SAILOR,
    FIGHT_TRAINER_KIND_CASUAL_DUDE,
    FIGHT_TRAINER_KIND_BEAUTY,
    FIGHT_TRAINER_KIND_BODYBUILDER,
    FIGHT_TRAINER_KIND_TRENDY_GUY,
    FIGHT_TRAINER_KIND_MT_BATTLE_MASTER,
    FIGHT_TRAINER_KIND_NEWSCASTER,
    FIGHT_TRAINER_KIND_SIM_TRAINER,
    FIGHT_TRAINER_KIND_CIPHER_COMMANDER,
    FIGHT_TRAINER_KIND_CIPHER_RESEARCH_AND_DEVELOPMENT,
    FIGHT_TRAINER_KIND_CIPHER_ADMIN_ALT,
    FIGHT_TRAINER_KIND_SPY_ALT,
    FIGHT_TRAINER_KIND_CIPHER_PEON_ALT,
    FIGHT_TRAINER_KIND_SUPERTRAINER_ALT,
    FIGHT_TRAINER_KIND_AREA_LEADER_ALT,
    FIGHT_TRAINER_KIND_COOLTRAINER_ALT,
    FIGHT_TRAINER_KIND_CHASER_ALT,
    FIGHT_TRAINER_KIND_BODYBUILDER_ALT,
    FIGHT_TRAINER_KIND_SIM_TRAINER_ALT
};

#ifdef __cplusplus
extern "C" {
#endif

void fightTrainerPokemonPartDB_SetWazaTypeRevise(u16 partDataId, u8 index, u8 value);
u8 fightTrainerPokemonPartDB_GetWazaTypeRevise(u16 partDataId, u8 index);
void fightTrainerPokemonPartDB_SetName(u16 partDataId, u32 name);
u32 fightTrainerPokemonPartDB_GetName(u16 partDataId);

void fightTrainerPokemonDB_SetPpCnt(u16 index, u8 wazaIndex, u8 count);
u8 fightTrainerPokemonDB_GetPpCnt(u16 index, u8 wazaIndex);
void fightTrainerPokemonDB_SetDarkPokemonFlag(u16 index, u8 flag);
u8 fightTrainerPokemonDB_GetDarkPokemonFlag(u16 index);
void fightTrainerPokemonDB_SetItemBallId(u16 index, u16 itemBallId);
u16 fightTrainerPokemonDB_GetItemBallId(u16 index);
void fightTrainerPokemonDB_SetNickname(u16 index, u32 name);
u32 fightTrainerPokemonDB_GetNickname(u16 index);
void fightTrainerPokemonDB_SetPartDataId(u16 index, u8 partDataId);
u8 fightTrainerPokemonDB_GetPartDataId(u16 index);
void fightTrainerPokemonDB_SetKeyPlayerFlag(u16 index, u8 flag);
u8 fightTrainerPokemonDB_GetKeyPlayerFlag(u16 index);
void fightTrainerPokemonDB_SetWazaDataId(u16 index, u8 wazaIndex, u16 wazaDataId);
u16 fightTrainerPokemonDB_GetWazaDataId(u16 index, u8 wazaIndex);
void fightTrainerPokemonDB_SetStatusEffort(u16 index, u8 statusIndex, u8 value);
u8 fightTrainerPokemonDB_GetStatusEffort(u16 index, u8 statusIndex);
void fightTrainerPokemonDB_SetStatusRnd(u16 index, u8 statusIndex, u8 value);
u8 fightTrainerPokemonDB_GetStatusRnd(u16 index, u8 statusIndex);
void fightTrainerPokemonDB_SetItemDataId(u16 index, u16 itemDataId);
u16 fightTrainerPokemonDB_GetItemDataId(u16 index);
void fightTrainerPokemonDB_SetTokuseiFlag(u16 index, u8 flag);
u8 fightTrainerPokemonDB_GetTokuseiFlag(u16 index);
void fightTrainerPokemonDB_SetSeikakuDataId(u16 index, u8 seikakuDataId);
u8 fightTrainerPokemonDB_GetSeikakuDataId(u16 index);
void fightTrainerPokemonDB_SetSexDataId(u16 index, u8 sexDataId);
u8 fightTrainerPokemonDB_GetSexDataId(u16 index);
void fightTrainerPokemonDB_SetFriend(u16 index, u8 friendLevel);
u8 fightTrainerPokemonDB_GetFriend(u16 index);
void fightTrainerPokemonDB_SetLevel(u16 index, u8 level);
int fightTrainerPokemonDB_GetLevel(u16 index);
void fightTrainerPokemonDB_SetPokemonDataId(u16 index, u16 pokemonDataId);
u16 fightTrainerPokemonDB_GetPokemonDataId(u16 index);

u8 fightTrainerDB_GetSexDataId(u16 trainerDataId);
void fightTrainerDB_SetTemotiItemDataId(u16 trainerDataId, u8 index, u16 itemDataId);
u16 fightTrainerDB_GetTemotiItemDataId(u16 trainerDataId, u8 index);
void fightTrainerDB_SetAiDataId(u16 trainerDataId, u16 aiDataId);
u16 fightTrainerDB_GetAiDataId(u16 trainerDataId);
void fightTrainerDB_SetTemotiPokemonId(u16 trainerDataId, u8 index, u16 pokemonDataId);
u16 fightTrainerDB_GetTemotiPokemonId(u16 trainerDataId, u8 index);
enum FightTrainerDialogueSlot {
    FIGHT_TRAINER_DIALOGUE_INTRO,
    FIGHT_TRAINER_DIALOGUE_VICTORY,
    FIGHT_TRAINER_DIALOGUE_DEFEAT,
    FIGHT_TRAINER_DIALOGUE_DEFEAT_AFTER_FLEE
};

void fightTrainerDB_SetSerihuMsgId(u16 trainerDataId, u8 index, u16 msgId);
u16 fightTrainerDB_GetSerihuMsgId(u16 trainerDataId, u8 index);
void fightTrainerDB_SetSyoukaiWzxDataId(u16 trainerDataId, u16 wzxDataId);
u16 fightTrainerDB_GetSyoukaiWzxDataId(u16 trainerDataId);
void fightTrainerDB_SetPkxDataId(u16 trainerDataId, u16 pkxDataId);
u16 fightTrainerDB_GetPkxDataId(u16 trainerDataId);
void fightTrainerDB_SetKindDataId(u16 trainerDataId, u8 kindDataId);
u8 fightTrainerDB_GetKindDataId(u16 trainerDataId);
void fightTrainerDB_SetName(u16 trainerDataId, u16 name);
u16 fightTrainerDB_GetName(u16 trainerDataId);

enum FightAiKeyPlayerFlag {
    FIGHT_AI_KEY_PLAYER_NONE = 0,
    FIGHT_AI_KEY_PLAYER_STANDARD = 1,
    FIGHT_AI_KEY_PLAYER_ACE = 2,
    FIGHT_AI_KEY_PLAYER_BOSS = 3
};

#ifdef __cplusplus
}
#endif

#endif
