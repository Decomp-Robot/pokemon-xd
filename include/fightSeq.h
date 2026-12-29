#ifndef FIGHT_SEQ_H
#define FIGHT_SEQ_H

#include <types.h>
#include <bool.h>
#include <fightPokemon.h>
#include <fightAction.h>
#include <itemData.h>
#include <joutaiData.h>

struct FIGHT_TRAINER;
typedef struct FIGHT_SIDE FIGHT_SIDE;
typedef FightOutPokemon *(*FightPokemonSelectCallback)(FightOutPokemon *pokemon,
    u16 waza, u16 fightType);

typedef struct FIGHT_ACTION FIGHT_ACTION;
typedef u8 (*FightSeqCallback)(void *pokemon, u16 index, void *arg);
typedef void (*FightSeqWazaFunc)(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attackPokemon,
                                 FightPokemon *defensePokemon);
typedef void (*FightSeqNormalWazaFunc)(FIGHT_TRAINER *, u16, FightOutPokemon *, FightOutPokemon *);

#ifdef __cplusplus
extern "C" {
#endif

enum FightSeqFightEffect {
    FIGHT_SEQ_FIGHT_EFFECT_ATTACK_UP = 38,
    FIGHT_SEQ_FIGHT_EFFECT_ATTACK_DOWN,
    FIGHT_SEQ_FIGHT_EFFECT_DEFENSE_UP,
    FIGHT_SEQ_FIGHT_EFFECT_DEFENSE_DOWN,
    FIGHT_SEQ_FIGHT_EFFECT_SPEED_UP,
    FIGHT_SEQ_FIGHT_EFFECT_SPEED_DOWN,
    FIGHT_SEQ_FIGHT_EFFECT_ACCURACY_UP,
    FIGHT_SEQ_FIGHT_EFFECT_UNK45,
    FIGHT_SEQ_FIGHT_EFFECT_SLEEP,
    FIGHT_SEQ_FIGHT_EFFECT_PARALYSIS,
    FIGHT_SEQ_FIGHT_EFFECT_FREEZE,
    FIGHT_SEQ_FIGHT_EFFECT_BURN,
    FIGHT_SEQ_FIGHT_EFFECT_POISON,
    FIGHT_SEQ_FIGHT_EFFECT_DRAIN_RECOVERY = FIGHT_SEQ_FIGHT_EFFECT_POISON,
    FIGHT_SEQ_FIGHT_EFFECT_BAD_POISON,
    FIGHT_SEQ_FIGHT_EFFECT_CONFUSION,
    FIGHT_SEQ_FIGHT_EFFECT_CURSE,
    FIGHT_SEQ_FIGHT_EFFECT_NIGHTMARE,
    FIGHT_SEQ_FIGHT_EFFECT_INFATUATION,
    FIGHT_SEQ_FIGHT_EFFECT_UNK56,
    FIGHT_SEQ_FIGHT_EFFECT_UNK57,
    FIGHT_SEQ_FIGHT_EFFECT_UNK58,
    FIGHT_SEQ_FIGHT_EFFECT_UNK59,
    FIGHT_SEQ_FIGHT_EFFECT_ACCURACY_DOWN
};
enum FightSeqWazaEffect {
    FIGHT_SEQ_WAZA_EFFECT_FORM_CHANGE,
    FIGHT_SEQ_WAZA_EFFECT_STAT_CHANGE,
    FIGHT_SEQ_WAZA_EFFECT_SUBSTITUTE,
    FIGHT_SEQ_WAZA_EFFECT_UNK3,
    FIGHT_SEQ_WAZA_EFFECT_UNK4,
    FIGHT_SEQ_WAZA_EFFECT_UNK5,
    FIGHT_SEQ_WAZA_EFFECT_TRAPPING,
    FIGHT_SEQ_WAZA_EFFECT_SURF,
    FIGHT_SEQ_WAZA_EFFECT_UNK8,
    FIGHT_SEQ_WAZA_EFFECT_KINESIS,
    FIGHT_SEQ_WAZA_EFFECT_RAIN_DANCE,
    FIGHT_SEQ_WAZA_EFFECT_SUNNY_DAY,
    FIGHT_SEQ_WAZA_EFFECT_SANDSTORM,
    FIGHT_SEQ_WAZA_EFFECT_HAIL,
    FIGHT_SEQ_WAZA_EFFECT_HYDRO_PUMP,
    FIGHT_SEQ_WAZA_EFFECT_UNK15,
    FIGHT_SEQ_WAZA_EFFECT_STEAL_ITEM,
    FIGHT_SEQ_WAZA_EFFECT_SNATCH,
    FIGHT_SEQ_WAZA_EFFECT_FUTURE_SIGHT,
    FIGHT_SEQ_WAZA_EFFECT_DOOM_DESIRE,
    FIGHT_SEQ_WAZA_EFFECT_BIDE,
    FIGHT_SEQ_WAZA_EFFECT_BLIZZARD,
    FIGHT_SEQ_WAZA_EFFECT_WISH,
    FIGHT_SEQ_WAZA_EFFECT_THUNDER,
    FIGHT_SEQ_WAZA_EFFECT_ROCK_THROW,
    FIGHT_SEQ_WAZA_EFFECT_POUND,
    FIGHT_SEQ_WAZA_EFFECT_UNK26,
    FIGHT_SEQ_WAZA_EFFECT_DISABLE,
    FIGHT_SEQ_WAZA_EFFECT_MIST,
    FIGHT_SEQ_WAZA_EFFECT_FOCUS_ENERGY,
    FIGHT_SEQ_WAZA_EFFECT_WEATHER_BALL,
    FIGHT_SEQ_WAZA_EFFECT_ROCK_SLIDE,
    FIGHT_SEQ_WAZA_EFFECT_UNK32,
    FIGHT_SEQ_WAZA_EFFECT_UNK33,
    FIGHT_SEQ_WAZA_EFFECT_UNK34,
    FIGHT_SEQ_WAZA_EFFECT_SLASH,
    FIGHT_SEQ_WAZA_EFFECT_RETURN,
    FIGHT_SEQ_WAZA_EFFECT_DARK_SKY,
    FIGHT_SEQ_WAZA_EFFECT_DARK_BLITZ
};

void fightSeqFightOutPokemonEffect(u16 effectId, FightOutPokemon *pokemon, u8 wait, u8 statusMenu);
void fightSeqFightEffect(u8 target, u32 effect, u16 wazaEffectId);

s32 fightSeqGetNromalWazaDamage(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attackPokemon,
                                FightOutPokemon *defensePokemon, u8 criticalCheckFlag, u8 damageLossFlag,
                                FightSeqNormalWazaFunc preFunc, FightSeqNormalWazaFunc postFunc);
s32 fightSeqGetWazaDamageHikaePokemon(FIGHT_TRAINER *trainer, u16 wazaDataId,
                                                 FightOutPokemon *fightOutPokemon, FightPokemon *fightPokemon,
                                                 u8 criticalFlag, FightSeqWazaFunc preFunc, FightSeqWazaFunc postFunc);

struct ModelSequence;

// Sequence the battle floor event plays its scene with.
struct ModelSequence *fightEvtGetSequence(void);
void fightEvtSetSequence(struct ModelSequence *sequence);

enum {
    SOUBI_ESCAPE_OK = 37,
    SOUBI_SCOPE_LENS = 41,
    SOUBI_LUCKY_PUNCH = 63,
    SOUBI_STICK = 66,
    SOUBI_CHOICE_BAND = 29
};
enum FightTargetId {
    FIGHT_TARGET_ID_NONE = 0,
    FIGHT_TARGET_ID_FLOOR = 1,
    FIGHT_TARGET_ID_OWN_SIDE = 2,
    FIGHT_TARGET_ID_OPPOSING_SIDE = 3,
    /* sides 0 and 1 of the floor, selected independently of the attacker */
    FIGHT_TARGET_ID_HOST_SIDE = 4,
    FIGHT_TARGET_ID_HOST_ENEMY_SIDE = 5,
    FIGHT_TARGET_ID_OWN_SIDE_TRAINER_1 = 6,
    FIGHT_TARGET_ID_OWN_SIDE_TRAINER_2 = 7,
    /* the trainer of the own side the target does not belong to */
    FIGHT_TARGET_ID_OTHER_TRAINER_ON_SIDE = 8,
    FIGHT_TARGET_ID_OPPONENT_TRAINER_1 = 9,
    FIGHT_TARGET_ID_OPPONENT_TRAINER_2 = 10,
    FIGHT_TARGET_ID_HOST_TRAINER_1 = 11,
    FIGHT_TARGET_ID_OWN_SIDE_FIRST_POKEMON = 12,
    FIGHT_TARGET_ID_OWN_SIDE_SECOND_POKEMON = 13,
    FIGHT_TARGET_ID_OTHER_POKEMON_ON_SIDE = 14,
    FIGHT_TARGET_ID_OPPOSING_SIDE_FIRST_POKEMON = 15,
    FIGHT_TARGET_ID_OPPOSING_SIDE_SECOND_POKEMON = 16,
    FIGHT_TARGET_ID_ATTACKER = 17,
    FIGHT_TARGET_ID_DEFENDER = 18,
    FIGHT_TARGET_ID_ESCAPE_POKEMON = 19,
    FIGHT_TARGET_ID_IREKAE_POKEMON = 20,
    FIGHT_TARGET_ID_KIZETU_POKEMON = 21,
    FIGHT_TARGET_ID_TUIKAKOUKA_POKEMON = 22,
    FIGHT_TARGET_ID_TOKUSEI_POKEMON = 23,
    FIGHT_TARGET_ID_ITEM_POKEMON = 24,
    FIGHT_TARGET_ID_APPOINT_POKEMON = 25,
    FIGHT_TARGET_ID_APPOINT_TRAINER = 26,
    FIGHT_TARGET_ID_APPOINT_WAZA = 27,
    FIGHT_TARGET_ID_APPOINT_SIDE = 28,
    FIGHT_TARGET_ID_APPOINT_ITEM = 29
};
enum FightSeqServerFlag {
    FIGHT_SEQ_FLAG_FAINT_PENDING = 0x40,
    FIGHT_SEQ_FLAG_SKIP_HIT_BLINK = 0x100,
    FIGHT_SEQ_FLAG_ATTACKER_DEFENDER_SWAPPED = 0x1000,
    FIGHT_SEQ_FLAG_SYNCHRONIZE_PENDING = 0x4000,
    FIGHT_SEQ_FLAG_SKIP_DAMAGE_ACCOUNTING = 0x00100000,
    FIGHT_SEQ_FLAG_TAME_WAZA_TURN = 0x08000000,
    FIGHT_SEQ_FLAG_MICHIDURE_CHECK = 0x01000000
};
enum FightMsgStatusSlot {
    FIGHT_MSG_STATUS_NAME = 13,
    FIGHT_MSG_STATUS_DEGREE = 14,
    FIGHT_MSG_STATUS_DIRECTION = 65
};
enum FightSeqKureinEvent {
    FIGHT_SEQ_KUREIN_LOAD = 0,
    FIGHT_SEQ_KUREIN_SETUP,
    FIGHT_SEQ_KUREIN_START = 3,
    FIGHT_SEQ_KUREIN_FINISH,
    FIGHT_SEQ_KUREIN_PLAY_RELEASE,
    FIGHT_SEQ_KUREIN_HOLD,
    FIGHT_SEQ_KUREIN_RELEASE
};
enum FightSeqHyperModeAction {
    FIGHT_SEQ_HYPER_MODE_ENTER,
    FIGHT_SEQ_HYPER_MODE_ACTION,
    FIGHT_SEQ_HYPER_MODE_RELEASE
};
enum FightSeqWorkSlot {
    FIGHT_SEQ_WORK_WAZA_EFFECT_VARIATION = 90114,
    FIGHT_SEQ_WORK_STAT_ACTION = 90142,
    FIGHT_SEQ_WORK_FORECAST_FORM = 90267,
    FIGHT_SEQ_WORK_WAZA_EFFECT_INVOCATION = 90273,
    FIGHT_SEQ_WORK_STAT_MESSAGE = 90276,
    FIGHT_SEQ_WORK_STAT_MESSAGE_MODE = 90277
};
static const u8 STAT_STAGE_NORMAL = 6;
enum { FIGHT_STAT_STAGE_LIMIT = 12, FIGHT_STAT_ATTACK=1, FIGHT_STAT_DEFENSE=2, FIGHT_STAT_SPEED=3, FIGHT_STAT_SPECIAL_ATTACK=4, FIGHT_STAT_SPECIAL_DEFENSE=5, FIGHT_STAT_ACCURACY=6, FIGHT_STAT_EVASION=7 };
enum FightStatActionMask {
    FIGHT_STAT_ACTION_KIND_MASK = 0xF0,
    FIGHT_STAT_ACTION_STAT_MASK = 0x0F
};
enum FightStatActionKind {
    FIGHT_STAT_ACTION_RAISE_ONE = 0x10,
    FIGHT_STAT_ACTION_RAISE_TWO = 0x20,
    FIGHT_STAT_ACTION_LOWER_ONE = 0x90,
    FIGHT_STAT_ACTION_LOWER_TWO = 0xA0
};
enum WAZA_SEQUENCE_ID {
    WAZA_SEQUENCE_ID_HIT,
    WAZA_SEQUENCE_ID_SLEEP,
    WAZA_SEQUENCE_ID_POISON_HIT,
    WAZA_SEQUENCE_ID_ABSORB,
    WAZA_SEQUENCE_ID_BURN_HIT,
    WAZA_SEQUENCE_ID_FREEZE_HIT,
    WAZA_SEQUENCE_ID_PARALYZE_HIT,
    WAZA_SEQUENCE_ID_EXPLOSION,
    WAZA_SEQUENCE_ID_DREAM_EATER,
    WAZA_SEQUENCE_ID_MIRROR_MOVE,
    WAZA_SEQUENCE_ID_ATTACK_UP,
    WAZA_SEQUENCE_ID_DEFENSE_UP,
    WAZA_SEQUENCE_ID_UNK12,
    WAZA_SEQUENCE_ID_SPECIAL_ATTACK_UP,
    WAZA_SEQUENCE_ID_UNK14,
    WAZA_SEQUENCE_ID_UNK15,
    WAZA_SEQUENCE_ID_EVASION_UP,
    WAZA_SEQUENCE_ID_ALWAYS_HIT,
    WAZA_SEQUENCE_ID_ATTACK_DOWN,
    WAZA_SEQUENCE_ID_DEFENSE_DOWN,
    WAZA_SEQUENCE_ID_SPEED_DOWN,
    WAZA_SEQUENCE_ID_UNK21,
    WAZA_SEQUENCE_ID_UNK22,
    WAZA_SEQUENCE_ID_ACCURACY_DOWN,
    WAZA_SEQUENCE_ID_EVASION_DOWN,
    WAZA_SEQUENCE_ID_HAZE,
    WAZA_SEQUENCE_ID_BIDE,
    WAZA_SEQUENCE_ID_RAMPAGE,
    WAZA_SEQUENCE_ID_FORCE_SWITCH,
    WAZA_SEQUENCE_ID_MULTI_HIT,
    WAZA_SEQUENCE_ID_CONVERSION,
    WAZA_SEQUENCE_ID_FLINCH_HIT,
    WAZA_SEQUENCE_ID_HEAL_USER,
    WAZA_SEQUENCE_ID_TOXIC,
    WAZA_SEQUENCE_ID_PAY_DAY,
    WAZA_SEQUENCE_ID_LIGHT_SCREEN,
    WAZA_SEQUENCE_ID_TRI_ATTACK,
    WAZA_SEQUENCE_ID_REST,
    WAZA_SEQUENCE_ID_ONE_HIT_KO,
    WAZA_SEQUENCE_ID_RAZOR_WIND,
    WAZA_SEQUENCE_ID_SUPER_FANG,
    WAZA_SEQUENCE_ID_FIXED_DAMAGE,
    WAZA_SEQUENCE_ID_PARTIAL_TRAP,
    WAZA_SEQUENCE_ID_HIGH_CRITICAL,
    WAZA_SEQUENCE_ID_DOUBLE_HIT,
    WAZA_SEQUENCE_ID_CRASH_ON_MISS,
    WAZA_SEQUENCE_ID_MIST,
    WAZA_SEQUENCE_ID_FOCUS_ENERGY,
    WAZA_SEQUENCE_ID_RECOIL,
    WAZA_SEQUENCE_ID_CONFUSE,
    WAZA_SEQUENCE_ID_ATTACK_UP_TWO,
    WAZA_SEQUENCE_ID_DEFENSE_UP_TWO,
    WAZA_SEQUENCE_ID_SPEED_UP_TWO,
    WAZA_SEQUENCE_ID_SPECIAL_ATTACK_UP_TWO,
    WAZA_SEQUENCE_ID_SPECIAL_DEFENSE_UP_TWO,
    WAZA_SEQUENCE_ID_UNK55,
    WAZA_SEQUENCE_ID_UNK56,
    WAZA_SEQUENCE_ID_TRANSFORM,
    WAZA_SEQUENCE_ID_ATTACK_DOWN_TWO,
    WAZA_SEQUENCE_ID_DEFENSE_DOWN_TWO,
    WAZA_SEQUENCE_ID_SPEED_DOWN_TWO,
    WAZA_SEQUENCE_ID_UNK61,
    WAZA_SEQUENCE_ID_SPECIAL_DEFENSE_DOWN_TWO,
    WAZA_SEQUENCE_ID_UNK63,
    WAZA_SEQUENCE_ID_UNK64,
    WAZA_SEQUENCE_ID_REFLECT,
    WAZA_SEQUENCE_ID_POISON,
    WAZA_SEQUENCE_ID_PARALYZE,
    WAZA_SEQUENCE_ID_ATTACK_DOWN_HIT,
    WAZA_SEQUENCE_ID_DEFENSE_DOWN_HIT,
    WAZA_SEQUENCE_ID_SPEED_DOWN_HIT,
    WAZA_SEQUENCE_ID_SPECIAL_ATTACK_DOWN_HIT,
    WAZA_SEQUENCE_ID_SPECIAL_DEFENSE_DOWN_HIT,
    WAZA_SEQUENCE_ID_ACCURACY_DOWN_HIT,
    WAZA_SEQUENCE_ID_UNK74,
    WAZA_SEQUENCE_ID_SKY_ATTACK,
    WAZA_SEQUENCE_ID_CONFUSE_HIT,
    WAZA_SEQUENCE_ID_TWINEEDLE,
    WAZA_SEQUENCE_ID_ALWAYS_HIT_ALTERNATE,
    WAZA_SEQUENCE_ID_SUBSTITUTE,
    WAZA_SEQUENCE_ID_RECHARGE,
    WAZA_SEQUENCE_ID_RAGE,
    WAZA_SEQUENCE_ID_MIMIC,
    WAZA_SEQUENCE_ID_METRONOME,
    WAZA_SEQUENCE_ID_LEECH_SEED,
    WAZA_SEQUENCE_ID_SPLASH,
    WAZA_SEQUENCE_ID_DISABLE,
    WAZA_SEQUENCE_ID_LEVEL_DAMAGE,
    WAZA_SEQUENCE_ID_PSYWAVE,
    WAZA_SEQUENCE_ID_COUNTER,
    WAZA_SEQUENCE_ID_ENCORE,
    WAZA_SEQUENCE_ID_PAIN_SPLIT,
    WAZA_SEQUENCE_ID_SNORE,
    WAZA_SEQUENCE_ID_CONVERSION_2,
    WAZA_SEQUENCE_ID_LOCK_ON,
    WAZA_SEQUENCE_ID_SKETCH,
    WAZA_SEQUENCE_ID_UNK96,
    WAZA_SEQUENCE_ID_SLEEP_TALK,
    WAZA_SEQUENCE_ID_DESTINY_BOND,
    WAZA_SEQUENCE_ID_LOW_HP_POWER,
    WAZA_SEQUENCE_ID_SPITE,
    WAZA_SEQUENCE_ID_FALSE_SWIPE,
    WAZA_SEQUENCE_ID_HEAL_BELL,
    WAZA_SEQUENCE_ID_PRIORITY_HIT,
    WAZA_SEQUENCE_ID_TRIPLE_KICK,
    WAZA_SEQUENCE_ID_STEAL_HELD_ITEM,
    WAZA_SEQUENCE_ID_PREVENT_ESCAPE,
    WAZA_SEQUENCE_ID_NIGHTMARE,
    WAZA_SEQUENCE_ID_MINIMIZE,
    WAZA_SEQUENCE_ID_CURSE,
    WAZA_SEQUENCE_ID_UNK110,
    WAZA_SEQUENCE_ID_PROTECT,
    WAZA_SEQUENCE_ID_SPIKES,
    WAZA_SEQUENCE_ID_FORESIGHT,
    WAZA_SEQUENCE_ID_PERISH_SONG,
    WAZA_SEQUENCE_ID_SANDSTORM,
    WAZA_SEQUENCE_ID_ENDURE,
    WAZA_SEQUENCE_ID_ROLLOUT,
    WAZA_SEQUENCE_ID_SWAGGER,
    WAZA_SEQUENCE_ID_FURY_CUTTER,
    WAZA_SEQUENCE_ID_ATTRACT,
    WAZA_SEQUENCE_ID_RETURN,
    WAZA_SEQUENCE_ID_PRESENT,
    WAZA_SEQUENCE_ID_FRUSTRATION,
    WAZA_SEQUENCE_ID_SAFEGUARD,
    WAZA_SEQUENCE_ID_BURN_HIT_ALTERNATE,
    WAZA_SEQUENCE_ID_MAGNITUDE,
    WAZA_SEQUENCE_ID_BATON_PASS,
    WAZA_SEQUENCE_ID_PURSUIT,
    WAZA_SEQUENCE_ID_RAPID_SPIN,
    WAZA_SEQUENCE_ID_SONICBOOM,
    WAZA_SEQUENCE_ID_UNK131,
    WAZA_SEQUENCE_ID_MORNING_SUN,
    WAZA_SEQUENCE_ID_SYNTHESIS,
    WAZA_SEQUENCE_ID_MOONLIGHT,
    WAZA_SEQUENCE_ID_HIDDEN_POWER,
    WAZA_SEQUENCE_ID_RAIN_DANCE,
    WAZA_SEQUENCE_ID_SUNNY_DAY,
    WAZA_SEQUENCE_ID_DEFENSE_UP_HIT,
    WAZA_SEQUENCE_ID_ATTACK_UP_HIT,
    WAZA_SEQUENCE_ID_CORE_STATS_UP_HIT,
    WAZA_SEQUENCE_ID_UNK141,
    WAZA_SEQUENCE_ID_BELLY_DRUM,
    WAZA_SEQUENCE_ID_PSYCH_UP,
    WAZA_SEQUENCE_ID_MIRROR_COAT,
    WAZA_SEQUENCE_ID_SKULL_BASH,
    WAZA_SEQUENCE_ID_TWISTER,
    WAZA_SEQUENCE_ID_EARTHQUAKE,
    WAZA_SEQUENCE_ID_FUTURE_SIGHT,
    WAZA_SEQUENCE_ID_GUST,
    WAZA_SEQUENCE_ID_HIT_MINIMIZED,
    WAZA_SEQUENCE_ID_SOLAR_BEAM,
    WAZA_SEQUENCE_ID_THUNDER,
    WAZA_SEQUENCE_ID_TELEPORT,
    WAZA_SEQUENCE_ID_BEAT_UP,
    WAZA_SEQUENCE_ID_SEMI_INVULNERABLE,
    WAZA_SEQUENCE_ID_DEFENSE_CURL,
    WAZA_SEQUENCE_ID_HEAL_TARGET,
    WAZA_SEQUENCE_ID_FAKE_OUT,
    WAZA_SEQUENCE_ID_UPROAR,
    WAZA_SEQUENCE_ID_STOCKPILE,
    WAZA_SEQUENCE_ID_SPIT_UP,
    WAZA_SEQUENCE_ID_SWALLOW,
    WAZA_SEQUENCE_ID_UNK163,
    WAZA_SEQUENCE_ID_HAIL,
    WAZA_SEQUENCE_ID_TORMENT,
    WAZA_SEQUENCE_ID_FLATTER,
    WAZA_SEQUENCE_ID_WILL_O_WISP,
    WAZA_SEQUENCE_ID_MEMENTO,
    WAZA_SEQUENCE_ID_FACADE,
    WAZA_SEQUENCE_ID_FOCUS_PUNCH,
    WAZA_SEQUENCE_ID_SMELLING_SALTS,
    WAZA_SEQUENCE_ID_FOLLOW_ME,
    WAZA_SEQUENCE_ID_NATURE_POWER,
    WAZA_SEQUENCE_ID_CHARGE,
    WAZA_SEQUENCE_ID_TAUNT,
    WAZA_SEQUENCE_ID_HELPING_HAND,
    WAZA_SEQUENCE_ID_TRICK,
    WAZA_SEQUENCE_ID_ROLE_PLAY,
    WAZA_SEQUENCE_ID_WISH,
    WAZA_SEQUENCE_ID_ASSIST,
    WAZA_SEQUENCE_ID_INGRAIN,
    WAZA_SEQUENCE_ID_SUPERPOWER,
    WAZA_SEQUENCE_ID_MAGIC_COAT,
    WAZA_SEQUENCE_ID_RECYCLE,
    WAZA_SEQUENCE_ID_REVENGE,
    WAZA_SEQUENCE_ID_BRICK_BREAK,
    WAZA_SEQUENCE_ID_YAWN,
    WAZA_SEQUENCE_ID_KNOCK_OFF,
    WAZA_SEQUENCE_ID_ENDEAVOR,
    WAZA_SEQUENCE_ID_ERUPTION,
    WAZA_SEQUENCE_ID_SKILL_SWAP,
    WAZA_SEQUENCE_ID_IMPRISON,
    WAZA_SEQUENCE_ID_REFRESH,
    WAZA_SEQUENCE_ID_GRUDGE,
    WAZA_SEQUENCE_ID_SNATCH,
    WAZA_SEQUENCE_ID_LOW_KICK,
    WAZA_SEQUENCE_ID_SECRET_POWER,
    WAZA_SEQUENCE_ID_RECOIL_THIRD,
    WAZA_SEQUENCE_ID_TEETER_DANCE,
    WAZA_SEQUENCE_ID_BLAZE_KICK,
    WAZA_SEQUENCE_ID_MUD_SPORT,
    WAZA_SEQUENCE_ID_BAD_POISON_HIT,
    WAZA_SEQUENCE_ID_WEATHER_BALL,
    WAZA_SEQUENCE_ID_OVERHEAT,
    WAZA_SEQUENCE_ID_TICKLE,
    WAZA_SEQUENCE_ID_COSMIC_POWER,
    WAZA_SEQUENCE_ID_SKY_UPPERCUT,
    WAZA_SEQUENCE_ID_BULK_UP,
    WAZA_SEQUENCE_ID_POISON_TAIL,
    WAZA_SEQUENCE_ID_WATER_SPORT,
    WAZA_SEQUENCE_ID_CALM_MIND,
    WAZA_SEQUENCE_ID_DRAGON_DANCE,
    WAZA_SEQUENCE_ID_CAMOUFLAGE,
    WAZA_SEQUENCE_ID_EVASION_DOWN_TWO,
    WAZA_SEQUENCE_ID_DARK_SKY,
    WAZA_SEQUENCE_ID_DARK_SHED,
    WAZA_SEQUENCE_ID_DARK_HALF
};
static const s8 FIGHT_WAZA_RANGE_DEFAULT = -1;
enum WAZA_RANGE_ID {
    WAZA_RANGE_SELECT_TARGET,
    WAZA_RANGE_SPECIAL,
    WAZA_RANGE_UNK_2,
    WAZA_RANGE_RANDOM_OPPONENT,
    WAZA_RANGE_OTHER_POKEMON_ON_SIDE,
    WAZA_RANGE_SELF,
    WAZA_RANGE_ALL_OTHER_POKEMON,
    WAZA_RANGE_OPPOSING_SIDE
};
// Result of the played move. It is kept as joutai data of the fighting move
// itself and read back when the sequence picks the message of the move.
enum JOUTAI_MOVE_RESULT {
    JOUTAI_MOVE_RESULT_NORMAL = 63,
    JOUTAI_MOVE_RESULT_MISSED = 64,
    JOUTAI_MOVE_RESULT_SUPER_EFFECTIVE = 65,
    JOUTAI_MOVE_RESULT_NOT_VERY_EFFECTIVE = 66,
    JOUTAI_MOVE_RESULT_NO_EFFECT = 67,
    JOUTAI_MOVE_RESULT_ONE_HIT_KO = 68,
    JOUTAI_MOVE_RESULT_FAILED = 69,
    JOUTAI_MOVE_RESULT_ENDURED = 70,
    JOUTAI_MOVE_RESULT_ENDURED_BY_ITEM = 71,
    JOUTAI_MOVE_RESULT_FIRST = JOUTAI_MOVE_RESULT_NORMAL,
    JOUTAI_MOVE_RESULT_LAST = JOUTAI_MOVE_RESULT_ENDURED_BY_ITEM
};
enum FIGHT_SEQ_WORK_SLOT {
    SEQ_HUKURO_DATAKI_SLOT = 0,
    SEQ_WORK_ADDITIONAL_EFFECT = 3,
    SEQ_MULTIPLE_STATUS = 5,
    SEQ_MESSAGE_SHOWN = 7,
    SEQ_MOVE_MISS_REASON = 6,
    SEQ_ATTACK_MESSAGE_SHOWN = 0x400,
    FIGHT_SEQ_EFFECT_ANIMATION_FLAG = 0x80,
    FIGHT_SEQ_FLAG_ACTION_IN_PROGRESS = 0x02000000,
    FIGHT_SEQ_FLAG_SKIP_PP_DECREMENT = 0x800,
    FIGHT_SEQ_FLAG_BADGE_CHECK_ABORTED = 0x80000,
    FIGHT_SEQ_FLAG_REPLAYING_MOVE_ON_OTHER_BATTLER = 0x200,
    FIGHT_SEQ_FLAG_FAINTED_POKEMON_HANDLED = 0x400000
};
enum {
    FIGHT_SEQ_END_FLAG_RUNNING_END_CHECK = 1,
    FIGHT_SEQ_END_FLAG_FINISHED = 2
};
/* Message values the battle sequences and floor setters fill. The attack,
 * defense and switch-in Pokemon are held under several values: the battle
 * templates reference the same Pokemon through each of them. */
enum FIGHT_MSG_SLOT {
    FIGHT_MSG_SLOT_ATTACK_POKEMON = 15,
    FIGHT_MSG_SLOT_DEFENSE_POKEMON = 16,
    FIGHT_MSG_SLOT_TUIKAKOUKA_POKEMON = 18,
    FIGHT_MSG_SLOT_TRAINER_NAME = 19,
    FIGHT_MSG_SLOT_ATTACK_ABILITY_NAME = 26,
    FIGHT_MSG_SLOT_DEFENSE_ABILITY_NAME = 27,
    FIGHT_MSG_SLOT_BLOCKING_ABILITY_NAME = 28,
    FIGHT_MSG_SLOT_TUIKAKOUKA_ABILITY_NAME = 29,
    FIGHT_MSG_SLOT_BLOCKING_POKEMON = 30,
    FIGHT_MSG_SLOT_ATTACK_POKEMON_SECOND = 31,
    FIGHT_MSG_SLOT_ATTACK_POKEMON_THIRD = 32,
    FIGHT_MSG_SLOT_ATTACK_POKEMON_FOURTH = 33,
    FIGHT_MSG_SLOT_TRAINER_PREFIX = 34,
    FIGHT_MSG_SLOT_ITEM_TRAINER_NAME = 35,
    FIGHT_MSG_SLOT_MOVE_NAME = 40,
    FIGHT_MSG_SLOT_ITEM_NAME = 41,
    FIGHT_MSG_SLOT_MAGNITUDE = 47,
    FIGHT_MSG_SLOT_DEFENSE_POKEMON_SECOND = 66,
    FIGHT_MSG_SLOT_DEFENSE_POKEMON_THIRD = 67,
    FIGHT_MSG_SLOT_DEFENSE_POKEMON_FOURTH = 68
};
enum {
    FIGHT_SEQ_WORK_ESCAPE_ABILITY_HOLDER_INDEX = 90115
};
enum {
    FIGHT_SEQ_WAZA_WORK_MESSAGE_STATE = 7,
    FIGHT_SEQ_MESSAGE_IDLE = 0,
    FIGHT_SEQ_MESSAGE_WAIT_FRAMES = 2
};
extern s16 msgFrame;
extern u8 fightSeqEndFlag;
extern u8 fightSeqWazaWork[8];
extern u8 *UserWork;
extern s32 WazaDamage;
extern u16 PushWazaNo;
extern u8 *_wazaSeqAdrs;
extern u32 ServerStatusFlag;
extern u8 fightSeqJibakuIndex;
extern u8 fightSeqJibakuCount;
extern u16 OboeWazaNo;
extern u8 OboeWazaBanme;
extern FightPokemon *get_exp_fight_pokemon_ptr;
extern struct MENU_LVUP_STATUS old_menu_lvup_status;
extern u8 seqMakibisiDamageAtk[];
extern u8 seqMakibisiDamageDef[];
extern u8 seqMakibisiDamageKizetu[];
s32 fightSeqWazaDamageCalc(FightOutPokemon *attacker, FightOutPokemon *defender,
                           FIGHT_SIDE *defenderSide, u16 wazaDataId, u16 iryoku, s32 zokusei);
void fightSeqPressurePpdecCheckHorobinouta(FightOutPokemon *attacker);
u16 fightSeqGetOngaesiIryoku(u16 friendship);
u16 fightSeqGetYatuatariIryoku(u16 friendship);
u16 fightSeqGetKetaguriIryoku(u16 weight);
u16 fightSeqGetJitabataIryoku(u16 nowHp, u16 maxHp);
FightOutPokemon *fightSeqGetEnemyFightSideKonoyubitomareFightOutPokemonPtr(FightOutPokemon *pokemon);
s32 fightSeqGetHukuroDatakiDamage(u16 wazaDataId, u16 attackerDataId, u16 level,
                                 u16 defenderDataId, u16 defenderLevel);
void fightWazaWzxTypeFuncAllAlly(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncAllEnemy(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncAtt(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncAttDef(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncAttDefSpc(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncHensin(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncHuuin(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncItamiwake(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncKawarawari(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncMagiccort(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncMigawari(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncNegaigoto(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncNormal(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncNormal2(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncSpc(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncTame(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncTedasuke(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
void fightWazaWzxTypeFuncVampire(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation, u8 variation);
u8 fightWazaWzxVariationFuncHakidasu(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);
u8 fightWazaWzxVariationFuncIceball(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);
u8 fightWazaWzxVariationFuncKawarawari(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);
u8 fightWazaWzxVariationFuncKetaguri(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);
u8 fightWazaWzxVariationFuncKorogaru(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);
u8 fightWazaWzxVariationFuncMagnitude(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);
u8 fightWazaWzxVariationFuncNomikomu(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);
u8 fightWazaWzxVariationFuncNormal(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);
u8 fightWazaWzxVariationFuncOiuchi(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);
u8 fightWazaWzxVariationFuncOngaesi(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);
u8 fightWazaWzxVariationFuncPresent(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);
u8 fightWazaWzxVariationFuncRenzokugiri(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);
u8 fightWazaWzxVariationFuncTikyuunage(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);
u8 fightWazaWzxVariationFuncTripleKick(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);
u8 fightWazaWzxVariationFuncWeatherBall(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);
u8 fightWazaWzxVariationFuncWeatherHP(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);
u8 fightWazaWzxVariationFuncYatuatari(u16 wazaId, FightOutPokemon *attacker, FightOutPokemon *defender, u16 invocation);

extern u8 *wazaSeqJumpTbl[];
extern u8 fightSeqWkcActStep;
extern u8 fightSeqJoutaiWazaSeq[];
extern u8 fightSeqHensinWazaSeq[];
extern u8 fightSeqHitWazaSeq[];
extern u8 fightSeqEffectNoneWazaSeq[];
extern u8 fightSeqPrizeMoneyStart[];
extern u8 fightSeqKobanCheckStart[];
extern u8 seqTokuseiIkakuMessage[];
extern u8 seqTokuseiIkakuAttackDown[];
extern u8 seqTokuseiTrace[];
extern u8 seqTokuseiRainDish[];
extern u8 seqTokuseiShedSkin[];
extern u8 seqTokuseiSpeedBoost[];
extern u8 seqTokuseiAbsorbPpDecOff[];
extern u8 seqTokuseiAbsorbPpDecOn[];
extern u8 seqTokuseiAbsorbFullHpPpDecOff[];
extern u8 seqTokuseiAbsorbFullHpPpDecOn[];
extern u8 seqTokuseiFlashFirePpDecOff[];
extern u8 seqTokuseiFlashFirePpDecOn[];
extern u8 seqTokuseiSoundproof[];
extern u8 seqBallThrowSuccess[];
extern u8 seqBallThrowFail[];
extern const s32 GetFailMsgTbl[5];
extern const s32 GetYaseiFailMsgTbl[5];
extern FIGHT_ACTION *fight_seq_now_fight_action_ptr;
u8 *fightSeq_GetWazaSeq(void);
void fightSeq_CallWazaSeq(u8 *sequence);
void fightSeq_CallWazaSeqCustom(FIGHT_ACTION *action, u8 *script, u8 mode);
u8 fightSeqFightActionCreate(FIGHT_ACTION *action, FIGHT_ACTION_DATA_dd_ *currentActionData,
                           FightOutPokemon *pokemon, u16 kind, s32 bufferSelector,
                           FIGHT_ACTION_DATA_dd_ *nextActionData, u8 *wazaSequence);
u8 fightSeqFightActionCreateAndFlowFifo(FIGHT_ACTION_DATA_dd_ *currentActionData, FightOutPokemon *pokemon,
                                      u16 kind, s32 bufferSelector, FIGHT_ACTION_DATA_dd_ *nextActionData,
                                      u8 *wazaSequence);
void fightSeqTypeCheck(s32 modifyTypeDamage, s32 advanceSequence, s32 updateMoveResult,
                       s32 skipZeroPowerMoves, s32 scriptBytesToAdvance);
void fightSeqExec(FIGHT_ACTION *action, u8 *sequence, u8 mode);
void fightSeqWazaExec(FIGHT_ACTION *action, u16 waza);
void fightSeqItemExec(FIGHT_ACTION *action, u16 itemID);
void fightSeqCallExec(FIGHT_ACTION *action);
void fightSeqIrekaeExec(FIGHT_ACTION *action);
void fightSeqPre(FIGHT_ACTION *action);
void fightSeqPost(FIGHT_ACTION *action);
enum FightHensinCopyDirection {
    FIGHT_HENSIN_COPY_TO_ORIGINAL,
    FIGHT_HENSIN_COPY_TO_TRANSFORMED
};

void fightSeqPpdecMonomane(FightOutPokemon *pokemon, u8 slot, u8 direction);
s32 fightSeqWazaDamageCalcHikaePokemon(FightOutPokemon *attacker, FightPokemon *reservePokemon,
                                      FIGHT_SIDE *defenderSide, u16 wazaDataId, u16 iryoku, s32 zokusei);
u8 fightSeqSoubiItemCheckWazaHitAfter(FightOutPokemon *attacker, FightOutPokemon *defender);
void fightSeqFightOutPokemonTokuseiCheckSinkuroAtk(FightOutPokemon *attacker, FightOutPokemon *defender);
void fightSeqFightOutPokemonTokuseiCheckSinkuroDef(FightOutPokemon *attacker, FightOutPokemon *defender);
u8 fightSeqFightOutPokemonTokuseiCheckWazaHit(FightOutPokemon *attacker, FightOutPokemon *defender, u16 wazaDataId);
u8 fightSeqFightOutPokemonTokuseiCheckWazaHitBefore(FightOutPokemon *attacker, FightOutPokemon *defender);
void fightSeqFightOutPokemonTokuseiCheckTrace(void);
void fightSeqFightOutPokemonTokuseiCheckAppear(FightOutPokemon *pokemon);
void fightSeqFightOutPokemonDarkCheckAppear(FightOutPokemon *pokemon, u8 skipOpponentReveal);
u8 fightSeqPokemonSoubiItemCheckAppear(FightOutPokemon *pokemon);
enum FightSeqAppearMode {
    FIGHT_SEQ_APPEAR_MODE_NORMAL,
    FIGHT_SEQ_APPEAR_MODE_BATON_PASS,
    FIGHT_SEQ_APPEAR_MODE_SKIP_BALL
};

void fightSeqIrekaeInit(FightOutPokemon *pokemon, FightOutPokemon *previousBattler, u8 appearMode);
enum FightSeqIkakuMode {
    FIGHT_SEQ_IKAKU_MODE_ATTACK_DOWN = 0,
    FIGHT_SEQ_IKAKU_MODE_MESSAGE = 1
};
void fightSeqFightOutPokemonTokuseiCheckIkaku(u8 mode);
u8 fightSeqFightOutPokemonTokuseiCheckWazaHitAfter(FightOutPokemon *attacker, FightOutPokemon *defender);
void fightSeqFightOutPokemonTokuseiCheckWazaHitAfterAll(void);
void fightSeqSoubiItemCheckWazaHitAfterAll(void);
u16 fightSeqCondChgActTypeToPokemonStatusId(u8 type);
s8 fightSeqCondChgActParaIdToValue(u8 paraId);
u8 fightSeqGetTextureZokuseiAry(FightOutPokemon *pokemon, s32 *zokuseiAry);
u8 fightSeqIsGuard(FightOutPokemon *pokemon, u16 wazaDataId);
u8 fightSeqIsTenkouHit(u16 wazaDataId);
u8 fightSeqIsAllwaysHit(u16 wazaDataId);
u8 fightSeqRegulationZenmetuCheck(u16 wazaDataId);
u8 fightSeqRendouWazaCheck(u16 wazaDataId);

enum FightTameWazaTurn {
    FIGHT_TAME_WAZA_CHARGE_TURN = 1,
    FIGHT_TAME_WAZA_ATTACK_TURN
};

s32 fightSeqTameWazaTurnCheck(FightOutPokemon *pokemon, u16 wazaDataId);
void fightSeqMichidureCheckAct(void);
u8 fightSeqIsSketchNgWazaDataId(u16 wazaDataId);
u8 fightSeqIsEncoreNgWazaDataId(u16 wazaDataId);
u8 fightSeqMonomaneNGCheck(u16 wazaDataId);
static const s32 FIGHT_WAZA_SEQ_OPCODE_SIZE = 1;
static const s32 FIGHT_WAZA_SEQ_BRANCH_SIZE = FIGHT_WAZA_SEQ_OPCODE_SIZE + sizeof(u32);

void fightSeq_NextWazaSeq(s32 count);
void fightSeq_JumpWazaSeq(u8 *sequence);
u8 fightSeqOpenMsg(s32 msgId);
void fightSeqKizetuInit(FightOutPokemon *pokemon);
void fightSeqCheckSetHensinBuffToMotoPokemon(FightOutPokemon *pokemon, u32 field);
void fightSeqCheckSetMotoPokemonToHensinBuff(FightOutPokemon *pokemon, u32 field);
void fightSeqCheckSetHensinBuffToMotoFightPokemon(FightOutPokemon *pokemon, u32 field);
void fightSeqTuikaAct(u8 action, u8 mode);
bool fightSeqGetEffectAminFlag(void);
void fightSeqSetEffectAminFlag(u8 enabled);
u8 fightSeqCheckYubiwohuruWazaDataId(u16 wazaId);
u8 fightSeqRegulationCheck(u16 wazaDataId, FightOutPokemon *attacker, FightOutPokemon *defender);
u8 fightSeqRegulationOverTwoCheck(u16 joutaiDataId, FightOutPokemon *defender);
s32 fightSeqGetTemotiPokemonNekonoteWazaDataAry(FIGHT_TRAINER *trainer, u16 *wazaDataIdAry, u16 count,
                                                FightOutPokemon *attacker);

static const u8 FIGHT_WAZA_TARGET_SELECT = 1;
static const u8 FIGHT_WAZA_TARGET_CHECK_REDIRECT = 1;

FightOutPokemon *fightSeqSelectDefensePokemonPtr(FightOutPokemon *pokemon,
    u16 waza, u16 fightType, FightPokemonSelectCallback selectCallback,
    u8 selectPokemon, u8 checkRedirect, s8 targetType);

void CriticalCheckHikaePokemon(FightPokemon *pokemon);
void DamageCalcHikaePokemon(FightPokemon *fightPokemon);
void fightSeqTypeCheckHikaePokemon(FightPokemon *pokemon, u32 modifyTypeDamage,
                                   u32 updateMoveResult, u32 skipZeroPowerMoves);
u8 fightSeqTameWazaCheck(u16 waza);
void fightSeqFloorJoutaiCheck(void);
void fightSeqSideJoutaiCheck(void);
void fightSeqSideJoutaiCheck2(void);
void fightSeqGetExpCheck(void);
u8 fightSeqWazaOutBeforeCheckSub(void *pokemon, u16 index, void *arg);
void fightSeqClearOneTurnCount(u8 oneTurn);
void fightSeqSpecificationActionCounterInit(FightOutPokemon *pokemon);
void fightSeqTurnCheck(void);
void fightSeqClearOneSelfTurnCount(void);
void SCA_End(void);
void SCA_EndCheck(void);

enum FightSeqItemType {
    FIGHT_SEQ_ITEM_TYPE_DEFAULT,
    FIGHT_SEQ_ITEM_TYPE_SPECIAL,
    FIGHT_SEQ_ITEM_TYPE_HP_UP,
    FIGHT_SEQ_ITEM_TYPE_STATUS_CURE,
    FIGHT_SEQ_ITEM_TYPE_CRITICAL,
    FIGHT_SEQ_ITEM_TYPE_STAT_UP,
    FIGHT_SEQ_ITEM_TYPE_GUARD,
    FIGHT_SEQ_ITEM_TYPE_NONE
};

u8 fightSeqGetItemType(u16 itemID, FightOutPokemon *pokemon);
void fightSeqLoopInitAct(FIGHT_WAZA *waza);

enum WazaSequenceOpcode {
    WAZA_OPCODE_BADGECHECK,
    WAZA_OPCODE_HITCHECK,
    WAZA_OPCODE_ATTACK_MESSAGE,
    WAZA_OPCODE_ATTACK_MESSAGE2,
    WAZA_OPCODE_PP_DEC,
    WAZA_OPCODE_CRITICAL_CHECK,
    WAZA_OPCODE_DAMAGE_CALC,
    WAZA_OPCODE_TYPE_CHECK,
    WAZA_OPCODE_DAMAGE_LOSS,
    WAZA_OPCODE_DAMAGE_LOSS_ONLY,
    WAZA_OPCODE_WAZA_EFFECT,
    WAZA_OPCODE_EFFECT_WAIT,
    WAZA_OPCODE_HP_DEC,
    WAZA_OPCODE_HP_DEC_WAIT,
    WAZA_OPCODE_CRITICAL_MESSAGE,
    WAZA_OPCODE_WAZAKOUKA_SE,
    WAZA_OPCODE_WAZAKOUKA_MESSAGE,
    WAZA_OPCODE_MESSAGE,
    WAZA_OPCODE_ALERT_MESSAGE,
    WAZA_OPCODE_MESSAGE_WAIT,
    WAZA_OPCODE_MESSAGE_TBL,
    WAZA_OPCODE_ALERT_MESSAGE_TBL,
    WAZA_OPCODE_TSUIKA_CHECK,
    WAZA_OPCODE_TSUIKA_DIRECT_ACT,
    WAZA_OPCODE_TSUIKA_INDIRECT_ACT,
    WAZA_OPCODE_SAKUJO,
    WAZA_OPCODE_KIZETSU_CHECK,
    WAZA_OPCODE_KIZETSU,
    WAZA_OPCODE_KIZETSU_WAIT,
    WAZA_OPCODE_CONDITION_CHECK,
    WAZA_OPCODE_CONDITION2_CHECK,
    WAZA_OPCODE_SPEABI_CHECK,
    WAZA_OPCODE_SIDECONDITION_CHECK,
    WAZA_OPCODE_CONDCHG_CHECK,
    WAZA_OPCODE_WAZAKOUKA_CHECK,
    WAZA_OPCODE_CHECK_TYPE,
    WAZA_OPCODE_GET_EXP,
    WAZA_OPCODE_ZENMETSU_CHECK,
    WAZA_OPCODE_LOOP_INIT,
    WAZA_OPCODE_LOOPCNT,
    WAZA_OPCODE_LOOP,
    WAZA_OPCODE_JUMP,
    WAZA_OPCODE_IF8,
    WAZA_OPCODE_IF16,
    WAZA_OPCODE_IF32,
    WAZA_OPCODE_IFWEQ,
    WAZA_OPCODE_IFWNE,
    WAZA_OPCODE_SETVALUE,
    WAZA_OPCODE_ADDVALUE,
    WAZA_OPCODE_SUBVALUE,
    WAZA_OPCODE_SETWORK,
    WAZA_OPCODE_SETWORKOFS,
    WAZA_OPCODE_SET8BIT,
    WAZA_OPCODE_SET16BIT,
    WAZA_OPCODE_SET32BIT,
    WAZA_OPCODE_RESET8BIT,
    WAZA_OPCODE_RESET16BIT,
    WAZA_OPCODE_RESET32BIT,
    WAZA_OPCODE_WAIT,
    WAZA_OPCODE_CLIENT_BIT_WAIT,
    WAZA_OPCODE_HP_GAUGE_REDRAW,
    WAZA_OPCODE_SEQRET,
    WAZA_OPCODE_WAZAEND,
    WAZA_OPCODE_SEQEND,
    WAZA_OPCODE_SPEABIEND,
    WAZA_OPCODE_GUARDCHECK,
    WAZA_OPCODE_GOSUB,
    WAZA_OPCODE_MONS_TYPE,
    WAZA_OPCODE_SPEABI_HAVE_CHECK,
    WAZA_OPCODE_ALERTEND,
    WAZA_OPCODE_FIGHT_EFFECT,
    WAZA_OPCODE_FIGHT_EFFECT2,
    WAZA_OPCODE_COND_CHG_WORK_SET,
    WAZA_OPCODE_COND_CHG_BIT_CHECK,
    WAZA_OPCODE_WKC_ACT,
    WAZA_OPCODE_TYPE_CHECK_NO_HIT,
    WAZA_OPCODE_MODOSU_EFFECT,
    WAZA_OPCODE_APPEAR_EFFECT_INIT,
    WAZA_OPCODE_APPEAR_EFFECT,
    WAZA_OPCODE_APPEAR_EFFECT_WAIT,
    WAZA_OPCODE_RESHUFFLE_CHECK,
    WAZA_OPCODE_POKE_RESHUFFLE,
    WAZA_OPCODE_POKE_RESHUFFLE_WAIT,
    WAZA_OPCODE_POKE_RESHUFFLE_END,
    WAZA_OPCODE_TRAINER_APPEAR,
    WAZA_OPCODE_SE_PLAY,
    WAZA_OPCODE_ME_PLAY,
    WAZA_OPCODE_VOICE,
    WAZA_OPCODE_END_FIGHT,
    WAZA_OPCODE_POKEDELACTOR,
    WAZA_OPCODE_WAZAOBOE_CHECK,
    WAZA_OPCODE_WAZAWASURE_CHECK,
    WAZA_OPCODE_WAZAAKIRAME_CHECK,
    WAZA_OPCODE_POKE_BLINK,
    WAZA_OPCODE_OKODUKAI_CALC,
    WAZA_OPCODE_WAZA_GET,
    WAZA_OPCODE_SWITCH_A_D,
    WAZA_OPCODE_INC_RECORD,
    WAZA_OPCODE_BALL_GAUGE_SET,
    WAZA_OPCODE_BALL_GAUGE_OFF,
    WAZA_OPCODE_WAZASEQADRS,
    WAZA_OPCODE_STATUS_EFFECT,
    WAZA_OPCODE_STATUS_EFFECT2,
    WAZA_OPCODE_STATUS_EFFECT_DIRECT,
    WAZA_OPCODE_YES_NO_WINDOW,
    WAZA_OPCODE_SCA_END_SET,
    WAZA_OPCODE_KORAERU_CHECK,
    WAZA_OPCODE_KILLITEM,
    WAZA_OPCODE_RESHUFFLE_NICKNAME,
    WAZA_OPCODE_STATUS_WINDOW,
    WAZA_OPCODE_EXPFLAG_CLEAR,
    WAZA_OPCODE_GET_RESHUFFLE_CLIENT,
    WAZA_OPCODE_VANISH_OFF,
    WAZA_OPCODE_TOKUSYUNO_SET,
    WAZA_OPCODE_OBOEWAZANO_SET,
    WAZA_OPCODE_ESCAPE_CHECK,
    WAZA_OPCODE_POKE_HPMAX_RATE,
    WAZA_OPCODE_POKE_HPDEC_RATE,
    WAZA_OPCODE_STATUS_RECOVER,
    WAZA_OPCODE_SUBROUTINE_CALL,
    WAZA_OPCODE_TOKUSEI_SET,
    WAZA_OPCODE_GUARD_SUCCESS_CHECK,
    WAZA_OPCODE_JIBAKU_INIT,
    WAZA_OPCODE_JIBAKU,
    WAZA_OPCODE_JIBAKU_LOOP,
    WAZA_OPCODE_KAIFUKU,
    WAZA_OPCODE_OUMU_CHECK,
    WAZA_OPCODE_REFLEC,
    WAZA_OPCODE_YADORIGI,
    WAZA_OPCODE_DAMAGE_CHG,
    WAZA_OPCODE_NEMURU,
    WAZA_OPCODE_NEKODAMASHI,
    WAZA_OPCODE_SAWAGU,
    WAZA_OPCODE_SAWAGU_CHECK,
    WAZA_OPCODE_TAKUWAERU,
    WAZA_OPCODE_HAKIDASU,
    WAZA_OPCODE_NOMIKOMU,
    WAZA_OPCODE_SUITORI,
    WAZA_OPCODE_CONDCHG,
    WAZA_OPCODE_KUROIKIRI,
    WAZA_OPCODE_GAMAN,
    WAZA_OPCODE_ABARERU,
    WAZA_OPCODE_RENZOKU,
    WAZA_OPCODE_RENZOKU_NUM_INIT,
    WAZA_OPCODE_HUKITOBASHI,
    WAZA_OPCODE_TEXTURE,
    WAZA_OPCODE_KOBAN_CHECK,
    WAZA_OPCODE_HIKARINOKABE,
    WAZA_OPCODE_ICHIGEKI,
    WAZA_OPCODE_HPHALF,
    WAZA_OPCODE_WEATHER_CHANGE,
    WAZA_OPCODE_WEATHER_KEEP,
    WAZA_OPCODE_MEROMERO,
    WAZA_OPCODE_CONDITION_GAUGE,
    WAZA_OPCODE_SHIROIKIRI,
    WAZA_OPCODE_KIAIDAME,
    WAZA_OPCODE_HENSHIN,
    WAZA_OPCODE_MIGAWARI,
    WAZA_OPCODE_MONOMANE,
    WAZA_OPCODE_YUBIWOHURU,
    WAZA_OPCODE_CHIKYUUNAGE,
    WAZA_OPCODE_PSYCHOWAVE,
    WAZA_OPCODE_COUNTER,
    WAZA_OPCODE_MIRRORCOAT,
    WAZA_OPCODE_KANASHIBARI,
    WAZA_OPCODE_ENCORE,
    WAZA_OPCODE_ITAMIWAKE,
    WAZA_OPCODE_TEXTURE2,
    WAZA_OPCODE_LOCKON,
    WAZA_OPCODE_SKETCH,
    WAZA_OPCODE_NEGOTO,
    WAZA_OPCODE_MICHIDURE,
    WAZA_OPCODE_MICHIDURE_CHECK,
    WAZA_OPCODE_JITABATA,
    WAZA_OPCODE_URAMI,
    WAZA_OPCODE_IYASHINOSUZU,
    WAZA_OPCODE_NOROI,
    WAZA_OPCODE_MAKIBISHI,
    WAZA_OPCODE_MIYABURU,
    WAZA_OPCODE_HOROBINOUTA,
    WAZA_OPCODE_KOROGARU,
    WAZA_OPCODE_IBARU,
    WAZA_OPCODE_RENZOKUGIRI,
    WAZA_OPCODE_NATSUKI,
    WAZA_OPCODE_PRESENT,
    WAZA_OPCODE_SHINPINOMAMORI,
    WAZA_OPCODE_MAGNITUDE,
    WAZA_OPCODE_OIUCHI_CHECK,
    WAZA_OPCODE_HARADAIKO,
    WAZA_OPCODE_JIKOANJI,
    WAZA_OPCODE_KOUSOKUSPIN,
    WAZA_OPCODE_MARUKUNARU,
    WAZA_OPCODE_WEATHERKAIFUKU,
    WAZA_OPCODE_MEZAMERUPOWER,
    WAZA_OPCODE_JISIN,
    WAZA_OPCODE_MIRAIYOCHI,
    WAZA_OPCODE_HUKURODATAKI,
    WAZA_OPCODE_KIERUTAME,
    WAZA_OPCODE_KIERUTAME_AFTAR,
    WAZA_OPCODE_CHIISAKUNARU,
    WAZA_OPCODE_OKIMIYAGE,
    WAZA_OPCODE_KONOYUBITOMARE,
    WAZA_OPCODE_JUUDEN,
    WAZA_OPCODE_SHIZENNOCHIKARA,
    WAZA_OPCODE_REFLESH,
    WAZA_OPCODE_ICHAMON,
    WAZA_OPCODE_KIAIPUNCH,
    WAZA_OPCODE_CHOUHATSU,
    WAZA_OPCODE_TEDASUKE,
    WAZA_OPCODE_TRICK,
    WAZA_OPCODE_NARIKIRI,
    WAZA_OPCODE_NEGAIGOTO,
    WAZA_OPCODE_NEWOHARU,
    WAZA_OPCODE_REVENGE,
    WAZA_OPCODE_AKUBI,
    WAZA_OPCODE_GAMUSYARA,
    WAZA_OPCODE_HUNKA,
    WAZA_OPCODE_SKILLSWAP,
    WAZA_OPCODE_HUUIN,
    WAZA_OPCODE_ONNEN,
    WAZA_OPCODE_KETAGURI,
    WAZA_OPCODE_NEKONOTE,
    WAZA_OPCODE_MAGICCORT,
    WAZA_OPCODE_YOKODORI,
    WAZA_OPCODE_IKAKU,
    WAZA_OPCODE_SIZENKAIHUKU,
    WAZA_OPCODE_HP_CHECK,
    WAZA_OPCODE_HIMITUNOTIKARA,
    WAZA_OPCODE_MONOHIROI,
    WAZA_OPCODE_TENKIYA,
    WAZA_OPCODE_TENKIYA_CHECK,
    WAZA_OPCODE_ASOBI,
    WAZA_OPCODE_WEATHER_BALL,
    WAZA_OPCODE_RECYCLE,
    WAZA_OPCODE_HOGOSYOKU,
    WAZA_OPCODE_HUKITOBASHI_OIUCHI,
    WAZA_OPCODE_YOKODORI_CLIENT_SET,
    WAZA_OPCODE_KAWARAWARI,
    WAZA_OPCODE_DARKREMOVE,
    WAZA_OPCODE_TELEPORT,
    WAZA_OPCODE_BALL_THROW,
    WAZA_OPCODE_ADD_POKE,
    WAZA_OPCODE_ZUKAN_CHECK,
    WAZA_OPCODE_ZUKAN,
    WAZA_OPCODE_NICKNAME,
    WAZA_OPCODE_ITEM_HP_KAIFUKU,
    WAZA_OPCODE_ITEM_CONDITION_RECOVER,
    WAZA_OPCODE_ITEMEND,
    WAZA_OPCODE_GETEND,
    WAZA_OPCODE_STATUS_GET8,
    WAZA_OPCODE_STATUS_GET16,
    WAZA_OPCODE_STATUS_GET32,
    WAZA_OPCODE_STATUS_SET8,
    WAZA_OPCODE_STATUS_SET16,
    WAZA_OPCODE_STATUS_SET32,
    WAZA_OPCODE_COUNT
};

void WS_BADGECHECK(void);
void WS_HITCHECK(void);
void WS_ATTACK_MESSAGE(void);
void WS_ATTACK_MESSAGE2(void);
void WS_PP_DEC(void);
void WS_DAMAGE_LOSS_ONLY(void);
void WS_WAZA_EFFECT(void);
void WS_EFFECT_WAIT(void);
void WS_HP_DEC(void);
void WS_HP_DEC_WAIT(void);
void WS_CRITICAL_MESSAGE(void);
void WS_WAZAKOUKA_SE(void);
void WS_WAZAKOUKA_MESSAGE(void);
void WS_MESSAGE(void);
void WS_ALERT_MESSAGE(void);
void WS_MESSAGE_WAIT(void);
void WS_MESSAGE_TBL(void);
void WS_ALERT_MESSAGE_TBL(void);
void WS_TSUIKA_CHECK(void);
void WS_TSUIKA_DIRECT_ACT(void);
void WS_TSUIKA_INDIRECT_ACT(void);
void WS_SAKUJO(void);
void WS_KIZETSU_CHECK(void);
void WS_KIZETSU(void);
void WS_KIZETSU_WAIT(void);
void WS_CONDITION_CHECK(void);
void WS_CONDITION2_CHECK(void);
void WS_SPEABI_CHECK(void);
void WS_SIDECONDITION_CHECK(void);
void WS_CONDCHG_CHECK(void);
void WS_WAZAKOUKA_CHECK(void);
void WS_CHECK_TYPE(void);
void WS_GET_EXP(void);
void WS_ZENMETSU_CHECK(void);
void WS_LOOP_INIT(void);
void WS_LOOPCNT(void);
void WS_LOOP(void);
void WS_JUMP(void);
void WS_IF8(void);
void WS_IF16(void);
void WS_IF32(void);
void WS_IFWEQ(void);
void WS_IFWNE(void);
void WS_SETVALUE(void);
void WS_ADDVALUE(void);
void WS_SUBVALUE(void);
void WS_SETWORK(void);
void WS_SETWORKOFS(void);
void WS_SET8BIT(void);
void WS_SET16BIT(void);
void WS_SET32BIT(void);
void WS_RESET8BIT(void);
void WS_RESET16BIT(void);
void WS_RESET32BIT(void);
void WS_WAIT(void);
void WS_CLIENT_BIT_WAIT(void);
void WS_HP_GAUGE_REDRAW(void);
void WS_SEQRET(void);
void WS_WAZAEND(void);
void WS_SEQEND(void);
void WS_SPEABIEND(void);
void WS_GUARDCHECK(void);
void WS_GOSUB(void);
void WS_MONS_TYPE(void);
void WS_SPEABI_HAVE_CHECK(void);
void WS_ALERTEND(void);
void WS_FIGHT_EFFECT(void);
void WS_FIGHT_EFFECT2(void);
void WS_COND_CHG_WORK_SET(void);
void WS_COND_CHG_BIT_CHECK(void);
void WS_WKC_ACT(void);
void WS_TYPE_CHECK_NO_HIT(void);
void WS_MODOSU_EFFECT(void);
void WS_APPEAR_EFFECT_INIT(void);
void WS_APPEAR_EFFECT(void);
void WS_APPEAR_EFFECT_WAIT(void);
void WS_RESHUFFLE_CHECK(void);
void WS_POKE_RESHUFFLE(void);
void WS_POKE_RESHUFFLE_WAIT(void);
void WS_POKE_RESHUFFLE_END(void);
void WS_TRAINER_APPEAR(void);
void WS_SE_PLAY(void);
void WS_ME_PLAY(void);
void WS_VOICE(void);
void WS_END_FIGHT(void);
void WS_POKEDELACTOR(void);
void WS_WAZAOBOE_CHECK(void);
void WS_WAZAWASURE_CHECK(void);
void WS_WAZAAKIRAME_CHECK(void);
void WS_POKE_BLINK(void);
void WS_OKODUKAI_CALC(void);
void WS_WAZA_GET(void);
void WS_SWITCH_A_D(void);
void WS_INC_RECORD(void);
void WS_BALL_GAUGE_SET(void);
void WS_BALL_GAUGE_OFF(void);
void WS_WAZASEQADRS(void);
void WS_STATUS_EFFECT(void);
void WS_STATUS_EFFECT2(void);
void WS_STATUS_EFFECT_DIRECT(void);
void WS_YES_NO_WINDOW(void);
void WS_SCA_END_SET(void);
void WS_KORAERU_CHECK(void);
void WS_KILLITEM(void);
void WS_RESHUFFLE_NICKNAME(void);
void WS_STATUS_WINDOW(void);
void WS_EXPFLAG_CLEAR(void);
void WS_GET_RESHUFFLE_CLIENT(void);
void WS_VANISH_OFF(void);
void WS_TOKUSYUNO_SET(void);
void WS_OBOEWAZANO_SET(void);
void WS_ESCAPE_CHECK(void);
void WS_POKE_HPMAX_RATE(void);
void WS_POKE_HPDEC_RATE(void);
void WS_STATUS_RECOVER(void);
void WS_SUBROUTINE_CALL(void);
void WS_TOKUSEI_SET(void);
void WS_GUARD_SUCCESS_CHECK(void);
void WS_JIBAKU_INIT(void);
void WS_JIBAKU(void);
void WS_JIBAKU_LOOP(void);
void WS_KAIFUKU(void);
void WS_OUMU_CHECK(void);
void WS_REFLEC(void);
void WS_YADORIGI(void);
void WS_DAMAGE_CHG(void);
void WS_NEMURU(void);
void WS_NEKODAMASHI(void);
void WS_SAWAGU(void);
void WS_SAWAGU_CHECK(void);
void WS_TAKUWAERU(void);
void WS_HAKIDASU(void);
void WS_NOMIKOMU(void);
void WS_SUITORI(void);
void WS_CONDCHG(void);
void WS_KUROIKIRI(void);
void WS_GAMAN(void);
void WS_ABARERU(void);
void WS_RENZOKU(void);
void WS_RENZOKU_NUM_INIT(void);
void WS_HUKITOBASHI(void);
void WS_TEXTURE(void);
void WS_KOBAN_CHECK(void);
void WS_HIKARINOKABE(void);
void WS_ICHIGEKI(void);
void WS_HPHALF(void);
void WS_WEATHER_CHANGE(void);
void WS_WEATHER_KEEP(void);
void WS_MEROMERO(void);
void WS_CONDITION_GAUGE(void);
void WS_SHIROIKIRI(void);
void WS_KIAIDAME(void);
void WS_HENSHIN(void);
void WS_MIGAWARI(void);
void WS_MONOMANE(void);
void WS_YUBIWOHURU(void);
void WS_CHIKYUUNAGE(void);
void WS_PSYCHOWAVE(void);
void WS_COUNTER(void);
void WS_MIRRORCOAT(void);
void WS_KANASHIBARI(void);
void WS_ENCORE(void);
void WS_ITAMIWAKE(void);
void WS_TEXTURE2(void);
void WS_LOCKON(void);
void WS_SKETCH(void);
void WS_NEGOTO(void);
void WS_MICHIDURE(void);
void WS_MICHIDURE_CHECK(void);
void WS_JITABATA(void);
void WS_URAMI(void);
void WS_IYASHINOSUZU(void);
void WS_NOROI(void);
void WS_MAKIBISHI(void);
void WS_MIYABURU(void);
void WS_HOROBINOUTA(void);
void WS_KOROGARU(void);
void WS_IBARU(void);
void WS_RENZOKUGIRI(void);
void WS_NATSUKI(void);
void WS_PRESENT(void);
void WS_SHINPINOMAMORI(void);
void WS_MAGNITUDE(void);
void WS_OIUCHI_CHECK(void);
void WS_HARADAIKO(void);
void WS_JIKOANJI(void);
void WS_KOUSOKUSPIN(void);
void WS_MARUKUNARU(void);
void WS_WEATHERKAIFUKU(void);
void WS_MEZAMERUPOWER(void);
void WS_JISIN(void);
void WS_MIRAIYOCHI(void);
void WS_HUKURODATAKI(void);
void WS_KIERUTAME(void);
void WS_KIERUTAME_AFTAR(void);
void WS_CHIISAKUNARU(void);
void WS_OKIMIYAGE(void);
void WS_KONOYUBITOMARE(void);
void WS_JUUDEN(void);
void WS_SHIZENNOCHIKARA(void);
void WS_REFLESH(void);
void WS_ICHAMON(void);
void WS_KIAIPUNCH(void);
void WS_CHOUHATSU(void);
void WS_TEDASUKE(void);
void WS_TRICK(void);
void WS_NARIKIRI(void);
void WS_NEGAIGOTO(void);
void WS_NEWOHARU(void);
void WS_REVENGE(void);
void WS_AKUBI(void);
void WS_GAMUSYARA(void);
void WS_HUNKA(void);
void WS_SKILLSWAP(void);
void WS_HUUIN(void);
void WS_ONNEN(void);
void WS_KETAGURI(void);
void WS_NEKONOTE(void);
void WS_MAGICCORT(void);
void WS_YOKODORI(void);
void WS_IKAKU(void);
void WS_SIZENKAIHUKU(void);
void WS_HP_CHECK(void);
void WS_HIMITUNOTIKARA(void);
void WS_MONOHIROI(void);
void WS_TENKIYA(void);
void WS_TENKIYA_CHECK(void);
void WS_ASOBI(void);
void WS_WEATHER_BALL(void);
void WS_RECYCLE(void);
void WS_HOGOSYOKU(void);
void WS_HUKITOBASHI_OIUCHI(void);
void WS_YOKODORI_CLIENT_SET(void);
void WS_KAWARAWARI(void);
void WS_DARKREMOVE(void);
void WS_TELEPORT(void);
void WS_STATUS_GET8(void);
void WS_STATUS_GET16(void);
void WS_STATUS_GET32(void);
void WS_STATUS_SET8(void);
void WS_STATUS_SET16(void);
void WS_STATUS_SET32(void);
void WS_CRITICAL_CHECK(void);
void WS_DAMAGE_CALC(void);
void WS_TYPE_CHECK(void);
void fightSeqDamageLoss(u8 capNonlethalMoveDamage, u8 randomizeDamage);
u8 EscapeNGCheck(FightOutPokemon *pokemon);
void WS_DAMAGE_LOSS(void);
void WS_ZUKAN_CHECK(void);
void WS_ZUKAN(void);
void WS_NICKNAME(void);
void WS_ITEM_HP_KAIFUKU(void);
void WS_ITEM_CONDITION_RECOVER(void);
void WS_GETEND(void);
void WS_ITEMEND(void);
void WS_ADD_POKE(void);
void WS_BALL_THROW(void);
void fightSeqVanishOff(FightOutPokemon *pokemon);
void fightSeqEventKurein(u8 event);
u8 fightSeqFightOutPokemonTokuseiCheckTenkiya(void);
u8 fightSeqCheckDarkPokemonJoutaiHyperAct(FightOutPokemon *pokemon, u8 actKind);
void fightSeq_ClearUserWork(void);
u8 fightSeqIsDoItemGetWaza(FightOutPokemon *pokemon);

#ifdef __cplusplus
}

u8 fightSeqItemSeq_AddPoke(Pokemon *pokemon, u8 ballId, FIGHT_TRAINER *trainer, Hero *hero);
#endif

#endif
