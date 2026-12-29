#include <types.h>
#include <fightSeq.h>
#include <fightAction.h>
#include <Pokemon.h>
#include <GSgfx.h>
#include <fightTrainer.h>
#include <heroItem.h>
#include <fightTarget.h>
#include <fightFloor.h>
#include <fightSide.h>
#include <fight.h>
#include <fightMenu.h>
#include <fightEncountData.h>
#include <fightPokemon.h>
#include <pokemonDB.h>
#include <pokemonBios.h>
#include <itemData.h>
#include <itemFightItem.h>
#include <fightPokemonBios.h>
#include <wazaSequenceSys.h>
#include <itemParam.h>
#include <GSmsg.h>
#include <waza.h>
#include <fightWaza.h>
#include <hsdRandom.h>
#include <app/fight/fightKind.h>
#include <limits.h>

/*
 * fightSeqWSWaza.cpp
 *
 * The waza phase of the fight sequence: the calls the message and menu layers
 * make while a turn is played out. fightSeqInit resets the sequence work and
 * the fight sides, fightSeqPre/fightSeqExec step the sequence table of the
 * waza the attacker chose, and the SCA helpers end a sequence and report its
 * result. The damage entry points evaluate a waza on a reserve Pokemon without
 * disturbing the state of the turn that is being played.
 */


enum FightEscapeResult {
    FIGHT_ESCAPE_ALLOWED = 0,
    FIGHT_ESCAPE_BLOCKED = 1,
    FIGHT_ESCAPE_BLOCKED_BY_ABILITY = 2
};

// Selectors stored in the item-effect sequence work slot.
enum FightSeqItemEffectSelector {
    FIGHT_SEQ_ITEM_EFFECT_CONFUSION = 0,
    FIGHT_SEQ_ITEM_EFFECT_PARALYSIS = 1,
    FIGHT_SEQ_ITEM_EFFECT_FREEZE = 2,
    FIGHT_SEQ_ITEM_EFFECT_BURN = 3,
    FIGHT_SEQ_ITEM_EFFECT_POISON = 4,
    FIGHT_SEQ_ITEM_EFFECT_SLEEP = 5,
    FIGHT_SEQ_ITEM_EFFECT_CRITICAL = 5,
    FIGHT_SEQ_ITEM_EFFECT_STAT_CHANGE = 4
};
enum FightStatMessageResource {
    FIGHT_STAT_TEXT_ONE_STAGE = 20380,
    FIGHT_STAT_TEXT_LOWER_MULTIPLE = 20241,
    FIGHT_STAT_TEXT_RAISE_MULTIPLE = 20239,
    FIGHT_STAT_TEXT_LOWER_DIRECTION = 20242,
    FIGHT_STAT_TEXT_RAISE_DIRECTION = 20240
};

enum FightSeqCallMessageId {
    FIGHT_CALL_MSG_CAME_TO_SENSES = 20434,
    FIGHT_CALL_MSG_EAGER_RESPONSE = 20435,
    FIGHT_CALL_MSG_IGNORING_ORDERS = 20436,
    FIGHT_CALL_MSG_TRAINER_CALLS_POKEMON = 20432,
    FIGHT_CALL_MSG_CALLED_POKEMON_NAME = 20433,
    FIGHT_CALL_MSG_STAT_RAISE = 20243,
    FIGHT_CALL_MSG_STAT_LIMIT = 20248,
    FIGHT_CALL_MSG_ACCURACY = 20345
};
enum { POKEMON_RELIVE_FILTER_CALL = 2 };

// Sequence flag bits an ended sequence clears.
#define FIGHT_SEQ_END_CLEAR_BITS (FIGHT_SEQ_FLAG_ACTION_IN_PROGRESS | FIGHT_SEQ_FLAG_TAME_WAZA_TURN | \
                                  FIGHT_SEQ_FLAG_SKIP_PP_DECREMENT | SEQ_ATTACK_MESSAGE_SHOWN | \
                                  FIGHT_SEQ_FLAG_FAINT_PENDING | FIGHT_SEQ_FLAG_SKIP_HIT_BLINK | \
                                  FIGHT_SEQ_FLAG_SYNCHRONIZE_PENDING | FIGHT_SEQ_FLAG_SKIP_DAMAGE_ACCOUNTING | \
                                  0x04072010)

extern u8 fightSeqWazaEffectFlag;
extern u8 fightSeqWazaHitFlag;
extern u8 fightSeqAttackJoutaiStep;
extern u8 fightSeqTurnWazaSeq[];
extern u8 fightSeqIrekaeWazaSeq[];
extern void (*const WazaSequenceTbl[WAZA_OPCODE_COUNT])(void) = {
    WS_BADGECHECK,                  /* WAZA_OPCODE_BADGECHECK */
    WS_HITCHECK,                    /* WAZA_OPCODE_HITCHECK */
    WS_ATTACK_MESSAGE,              /* WAZA_OPCODE_ATTACK_MESSAGE */
    WS_ATTACK_MESSAGE2,             /* WAZA_OPCODE_ATTACK_MESSAGE2 */
    WS_PP_DEC,                      /* WAZA_OPCODE_PP_DEC */
    WS_CRITICAL_CHECK,              /* WAZA_OPCODE_CRITICAL_CHECK */
    WS_DAMAGE_CALC,                 /* WAZA_OPCODE_DAMAGE_CALC */
    WS_TYPE_CHECK,                  /* WAZA_OPCODE_TYPE_CHECK */
    WS_DAMAGE_LOSS,                 /* WAZA_OPCODE_DAMAGE_LOSS */
    WS_DAMAGE_LOSS_ONLY,            /* WAZA_OPCODE_DAMAGE_LOSS_ONLY */
    WS_WAZA_EFFECT,                 /* WAZA_OPCODE_WAZA_EFFECT */
    WS_EFFECT_WAIT,                 /* WAZA_OPCODE_EFFECT_WAIT */
    WS_HP_DEC,                      /* WAZA_OPCODE_HP_DEC */
    WS_HP_DEC_WAIT,                 /* WAZA_OPCODE_HP_DEC_WAIT */
    WS_CRITICAL_MESSAGE,            /* WAZA_OPCODE_CRITICAL_MESSAGE */
    WS_WAZAKOUKA_SE,                /* WAZA_OPCODE_WAZAKOUKA_SE */
    WS_WAZAKOUKA_MESSAGE,           /* WAZA_OPCODE_WAZAKOUKA_MESSAGE */
    WS_MESSAGE,                     /* WAZA_OPCODE_MESSAGE */
    WS_ALERT_MESSAGE,               /* WAZA_OPCODE_ALERT_MESSAGE */
    WS_MESSAGE_WAIT,                /* WAZA_OPCODE_MESSAGE_WAIT */
    WS_MESSAGE_TBL,                 /* WAZA_OPCODE_MESSAGE_TBL */
    WS_ALERT_MESSAGE_TBL,           /* WAZA_OPCODE_ALERT_MESSAGE_TBL */
    WS_TSUIKA_CHECK,                /* WAZA_OPCODE_TSUIKA_CHECK */
    WS_TSUIKA_DIRECT_ACT,           /* WAZA_OPCODE_TSUIKA_DIRECT_ACT */
    WS_TSUIKA_INDIRECT_ACT,         /* WAZA_OPCODE_TSUIKA_INDIRECT_ACT */
    WS_SAKUJO,                      /* WAZA_OPCODE_SAKUJO */
    WS_KIZETSU_CHECK,               /* WAZA_OPCODE_KIZETSU_CHECK */
    WS_KIZETSU,                     /* WAZA_OPCODE_KIZETSU */
    WS_KIZETSU_WAIT,                /* WAZA_OPCODE_KIZETSU_WAIT */
    WS_CONDITION_CHECK,             /* WAZA_OPCODE_CONDITION_CHECK */
    WS_CONDITION2_CHECK,            /* WAZA_OPCODE_CONDITION2_CHECK */
    WS_SPEABI_CHECK,                /* WAZA_OPCODE_SPEABI_CHECK */
    WS_SIDECONDITION_CHECK,         /* WAZA_OPCODE_SIDECONDITION_CHECK */
    WS_CONDCHG_CHECK,               /* WAZA_OPCODE_CONDCHG_CHECK */
    WS_WAZAKOUKA_CHECK,             /* WAZA_OPCODE_WAZAKOUKA_CHECK */
    WS_CHECK_TYPE,                  /* WAZA_OPCODE_CHECK_TYPE */
    WS_GET_EXP,                     /* WAZA_OPCODE_GET_EXP */
    WS_ZENMETSU_CHECK,              /* WAZA_OPCODE_ZENMETSU_CHECK */
    WS_LOOP_INIT,                   /* WAZA_OPCODE_LOOP_INIT */
    WS_LOOPCNT,                     /* WAZA_OPCODE_LOOPCNT */
    WS_LOOP,                        /* WAZA_OPCODE_LOOP */
    WS_JUMP,                        /* WAZA_OPCODE_JUMP */
    WS_IF8,                         /* WAZA_OPCODE_IF8 */
    WS_IF16,                        /* WAZA_OPCODE_IF16 */
    WS_IF32,                        /* WAZA_OPCODE_IF32 */
    WS_IFWEQ,                       /* WAZA_OPCODE_IFWEQ */
    WS_IFWNE,                       /* WAZA_OPCODE_IFWNE */
    WS_SETVALUE,                    /* WAZA_OPCODE_SETVALUE */
    WS_ADDVALUE,                    /* WAZA_OPCODE_ADDVALUE */
    WS_SUBVALUE,                    /* WAZA_OPCODE_SUBVALUE */
    WS_SETWORK,                     /* WAZA_OPCODE_SETWORK */
    WS_SETWORKOFS,                  /* WAZA_OPCODE_SETWORKOFS */
    WS_SET8BIT,                     /* WAZA_OPCODE_SET8BIT */
    WS_SET16BIT,                    /* WAZA_OPCODE_SET16BIT */
    WS_SET32BIT,                    /* WAZA_OPCODE_SET32BIT */
    WS_RESET8BIT,                   /* WAZA_OPCODE_RESET8BIT */
    WS_RESET16BIT,                  /* WAZA_OPCODE_RESET16BIT */
    WS_RESET32BIT,                  /* WAZA_OPCODE_RESET32BIT */
    WS_WAIT,                        /* WAZA_OPCODE_WAIT */
    WS_CLIENT_BIT_WAIT,             /* WAZA_OPCODE_CLIENT_BIT_WAIT */
    WS_HP_GAUGE_REDRAW,             /* WAZA_OPCODE_HP_GAUGE_REDRAW */
    WS_SEQRET,                      /* WAZA_OPCODE_SEQRET */
    WS_WAZAEND,                     /* WAZA_OPCODE_WAZAEND */
    WS_SEQEND,                      /* WAZA_OPCODE_SEQEND */
    WS_SPEABIEND,                   /* WAZA_OPCODE_SPEABIEND */
    WS_GUARDCHECK,                  /* WAZA_OPCODE_GUARDCHECK */
    WS_GOSUB,                       /* WAZA_OPCODE_GOSUB */
    WS_MONS_TYPE,                   /* WAZA_OPCODE_MONS_TYPE */
    WS_SPEABI_HAVE_CHECK,           /* WAZA_OPCODE_SPEABI_HAVE_CHECK */
    WS_ALERTEND,                    /* WAZA_OPCODE_ALERTEND */
    WS_FIGHT_EFFECT,                /* WAZA_OPCODE_FIGHT_EFFECT */
    WS_FIGHT_EFFECT2,               /* WAZA_OPCODE_FIGHT_EFFECT2 */
    WS_COND_CHG_WORK_SET,           /* WAZA_OPCODE_COND_CHG_WORK_SET */
    WS_COND_CHG_BIT_CHECK,          /* WAZA_OPCODE_COND_CHG_BIT_CHECK */
    WS_WKC_ACT,                     /* WAZA_OPCODE_WKC_ACT */
    WS_TYPE_CHECK_NO_HIT,           /* WAZA_OPCODE_TYPE_CHECK_NO_HIT */
    WS_MODOSU_EFFECT,               /* WAZA_OPCODE_MODOSU_EFFECT */
    WS_APPEAR_EFFECT_INIT,          /* WAZA_OPCODE_APPEAR_EFFECT_INIT */
    WS_APPEAR_EFFECT,               /* WAZA_OPCODE_APPEAR_EFFECT */
    WS_APPEAR_EFFECT_WAIT,          /* WAZA_OPCODE_APPEAR_EFFECT_WAIT */
    WS_RESHUFFLE_CHECK,             /* WAZA_OPCODE_RESHUFFLE_CHECK */
    WS_POKE_RESHUFFLE,              /* WAZA_OPCODE_POKE_RESHUFFLE */
    WS_POKE_RESHUFFLE_WAIT,         /* WAZA_OPCODE_POKE_RESHUFFLE_WAIT */
    WS_POKE_RESHUFFLE_END,          /* WAZA_OPCODE_POKE_RESHUFFLE_END */
    WS_TRAINER_APPEAR,              /* WAZA_OPCODE_TRAINER_APPEAR */
    WS_SE_PLAY,                     /* WAZA_OPCODE_SE_PLAY */
    WS_ME_PLAY,                     /* WAZA_OPCODE_ME_PLAY */
    WS_VOICE,                       /* WAZA_OPCODE_VOICE */
    WS_END_FIGHT,                   /* WAZA_OPCODE_END_FIGHT */
    WS_POKEDELACTOR,                /* WAZA_OPCODE_POKEDELACTOR */
    WS_WAZAOBOE_CHECK,              /* WAZA_OPCODE_WAZAOBOE_CHECK */
    WS_WAZAWASURE_CHECK,            /* WAZA_OPCODE_WAZAWASURE_CHECK */
    WS_WAZAAKIRAME_CHECK,           /* WAZA_OPCODE_WAZAAKIRAME_CHECK */
    WS_POKE_BLINK,                  /* WAZA_OPCODE_POKE_BLINK */
    WS_OKODUKAI_CALC,               /* WAZA_OPCODE_OKODUKAI_CALC */
    WS_WAZA_GET,                    /* WAZA_OPCODE_WAZA_GET */
    WS_SWITCH_A_D,                  /* WAZA_OPCODE_SWITCH_A_D */
    WS_INC_RECORD,                  /* WAZA_OPCODE_INC_RECORD */
    WS_BALL_GAUGE_SET,              /* WAZA_OPCODE_BALL_GAUGE_SET */
    WS_BALL_GAUGE_OFF,              /* WAZA_OPCODE_BALL_GAUGE_OFF */
    WS_WAZASEQADRS,                 /* WAZA_OPCODE_WAZASEQADRS */
    WS_STATUS_EFFECT,               /* WAZA_OPCODE_STATUS_EFFECT */
    WS_STATUS_EFFECT2,              /* WAZA_OPCODE_STATUS_EFFECT2 */
    WS_STATUS_EFFECT_DIRECT,        /* WAZA_OPCODE_STATUS_EFFECT_DIRECT */
    WS_YES_NO_WINDOW,               /* WAZA_OPCODE_YES_NO_WINDOW */
    WS_SCA_END_SET,                 /* WAZA_OPCODE_SCA_END_SET */
    WS_KORAERU_CHECK,               /* WAZA_OPCODE_KORAERU_CHECK */
    WS_KILLITEM,                    /* WAZA_OPCODE_KILLITEM */
    WS_RESHUFFLE_NICKNAME,          /* WAZA_OPCODE_RESHUFFLE_NICKNAME */
    WS_STATUS_WINDOW,               /* WAZA_OPCODE_STATUS_WINDOW */
    WS_EXPFLAG_CLEAR,               /* WAZA_OPCODE_EXPFLAG_CLEAR */
    WS_GET_RESHUFFLE_CLIENT,        /* WAZA_OPCODE_GET_RESHUFFLE_CLIENT */
    WS_VANISH_OFF,                  /* WAZA_OPCODE_VANISH_OFF */
    WS_TOKUSYUNO_SET,               /* WAZA_OPCODE_TOKUSYUNO_SET */
    WS_OBOEWAZANO_SET,              /* WAZA_OPCODE_OBOEWAZANO_SET */
    WS_ESCAPE_CHECK,                /* WAZA_OPCODE_ESCAPE_CHECK */
    WS_POKE_HPMAX_RATE,             /* WAZA_OPCODE_POKE_HPMAX_RATE */
    WS_POKE_HPDEC_RATE,             /* WAZA_OPCODE_POKE_HPDEC_RATE */
    WS_STATUS_RECOVER,              /* WAZA_OPCODE_STATUS_RECOVER */
    WS_SUBROUTINE_CALL,             /* WAZA_OPCODE_SUBROUTINE_CALL */
    WS_TOKUSEI_SET,                 /* WAZA_OPCODE_TOKUSEI_SET */
    WS_GUARD_SUCCESS_CHECK,         /* WAZA_OPCODE_GUARD_SUCCESS_CHECK */
    WS_JIBAKU_INIT,                 /* WAZA_OPCODE_JIBAKU_INIT */
    WS_JIBAKU,                      /* WAZA_OPCODE_JIBAKU */
    WS_JIBAKU_LOOP,                 /* WAZA_OPCODE_JIBAKU_LOOP */
    WS_KAIFUKU,                     /* WAZA_OPCODE_KAIFUKU */
    WS_OUMU_CHECK,                  /* WAZA_OPCODE_OUMU_CHECK */
    WS_REFLEC,                      /* WAZA_OPCODE_REFLEC */
    WS_YADORIGI,                    /* WAZA_OPCODE_YADORIGI */
    WS_DAMAGE_CHG,                  /* WAZA_OPCODE_DAMAGE_CHG */
    WS_NEMURU,                      /* WAZA_OPCODE_NEMURU */
    WS_NEKODAMASHI,                 /* WAZA_OPCODE_NEKODAMASHI */
    WS_SAWAGU,                      /* WAZA_OPCODE_SAWAGU */
    WS_SAWAGU_CHECK,                /* WAZA_OPCODE_SAWAGU_CHECK */
    WS_TAKUWAERU,                   /* WAZA_OPCODE_TAKUWAERU */
    WS_HAKIDASU,                    /* WAZA_OPCODE_HAKIDASU */
    WS_NOMIKOMU,                    /* WAZA_OPCODE_NOMIKOMU */
    WS_SUITORI,                     /* WAZA_OPCODE_SUITORI */
    WS_CONDCHG,                     /* WAZA_OPCODE_CONDCHG */
    WS_KUROIKIRI,                   /* WAZA_OPCODE_KUROIKIRI */
    WS_GAMAN,                       /* WAZA_OPCODE_GAMAN */
    WS_ABARERU,                     /* WAZA_OPCODE_ABARERU */
    WS_RENZOKU,                     /* WAZA_OPCODE_RENZOKU */
    WS_RENZOKU_NUM_INIT,            /* WAZA_OPCODE_RENZOKU_NUM_INIT */
    WS_HUKITOBASHI,                 /* WAZA_OPCODE_HUKITOBASHI */
    WS_TEXTURE,                     /* WAZA_OPCODE_TEXTURE */
    WS_KOBAN_CHECK,                 /* WAZA_OPCODE_KOBAN_CHECK */
    WS_HIKARINOKABE,                /* WAZA_OPCODE_HIKARINOKABE */
    WS_ICHIGEKI,                    /* WAZA_OPCODE_ICHIGEKI */
    WS_HPHALF,                      /* WAZA_OPCODE_HPHALF */
    WS_WEATHER_CHANGE,              /* WAZA_OPCODE_WEATHER_CHANGE */
    WS_WEATHER_KEEP,                /* WAZA_OPCODE_WEATHER_KEEP */
    WS_MEROMERO,                    /* WAZA_OPCODE_MEROMERO */
    WS_CONDITION_GAUGE,             /* WAZA_OPCODE_CONDITION_GAUGE */
    WS_SHIROIKIRI,                  /* WAZA_OPCODE_SHIROIKIRI */
    WS_KIAIDAME,                    /* WAZA_OPCODE_KIAIDAME */
    WS_HENSHIN,                     /* WAZA_OPCODE_HENSHIN */
    WS_MIGAWARI,                    /* WAZA_OPCODE_MIGAWARI */
    WS_MONOMANE,                    /* WAZA_OPCODE_MONOMANE */
    WS_YUBIWOHURU,                  /* WAZA_OPCODE_YUBIWOHURU */
    WS_CHIKYUUNAGE,                 /* WAZA_OPCODE_CHIKYUUNAGE */
    WS_PSYCHOWAVE,                  /* WAZA_OPCODE_PSYCHOWAVE */
    WS_COUNTER,                     /* WAZA_OPCODE_COUNTER */
    WS_MIRRORCOAT,                  /* WAZA_OPCODE_MIRRORCOAT */
    WS_KANASHIBARI,                 /* WAZA_OPCODE_KANASHIBARI */
    WS_ENCORE,                      /* WAZA_OPCODE_ENCORE */
    WS_ITAMIWAKE,                   /* WAZA_OPCODE_ITAMIWAKE */
    WS_TEXTURE2,                    /* WAZA_OPCODE_TEXTURE2 */
    WS_LOCKON,                      /* WAZA_OPCODE_LOCKON */
    WS_SKETCH,                      /* WAZA_OPCODE_SKETCH */
    WS_NEGOTO,                      /* WAZA_OPCODE_NEGOTO */
    WS_MICHIDURE,                   /* WAZA_OPCODE_MICHIDURE */
    WS_MICHIDURE_CHECK,             /* WAZA_OPCODE_MICHIDURE_CHECK */
    WS_JITABATA,                    /* WAZA_OPCODE_JITABATA */
    WS_URAMI,                       /* WAZA_OPCODE_URAMI */
    WS_IYASHINOSUZU,                /* WAZA_OPCODE_IYASHINOSUZU */
    WS_NOROI,                       /* WAZA_OPCODE_NOROI */
    WS_MAKIBISHI,                   /* WAZA_OPCODE_MAKIBISHI */
    WS_MIYABURU,                    /* WAZA_OPCODE_MIYABURU */
    WS_HOROBINOUTA,                 /* WAZA_OPCODE_HOROBINOUTA */
    WS_KOROGARU,                    /* WAZA_OPCODE_KOROGARU */
    WS_IBARU,                       /* WAZA_OPCODE_IBARU */
    WS_RENZOKUGIRI,                 /* WAZA_OPCODE_RENZOKUGIRI */
    WS_NATSUKI,                     /* WAZA_OPCODE_NATSUKI */
    WS_PRESENT,                     /* WAZA_OPCODE_PRESENT */
    WS_SHINPINOMAMORI,              /* WAZA_OPCODE_SHINPINOMAMORI */
    WS_MAGNITUDE,                   /* WAZA_OPCODE_MAGNITUDE */
    WS_OIUCHI_CHECK,                /* WAZA_OPCODE_OIUCHI_CHECK */
    WS_HARADAIKO,                   /* WAZA_OPCODE_HARADAIKO */
    WS_JIKOANJI,                    /* WAZA_OPCODE_JIKOANJI */
    WS_KOUSOKUSPIN,                 /* WAZA_OPCODE_KOUSOKUSPIN */
    WS_MARUKUNARU,                  /* WAZA_OPCODE_MARUKUNARU */
    WS_WEATHERKAIFUKU,              /* WAZA_OPCODE_WEATHERKAIFUKU */
    WS_MEZAMERUPOWER,               /* WAZA_OPCODE_MEZAMERUPOWER */
    WS_JISIN,                       /* WAZA_OPCODE_JISIN */
    WS_MIRAIYOCHI,                  /* WAZA_OPCODE_MIRAIYOCHI */
    WS_HUKURODATAKI,                /* WAZA_OPCODE_HUKURODATAKI */
    WS_KIERUTAME,                   /* WAZA_OPCODE_KIERUTAME */
    WS_KIERUTAME_AFTAR,             /* WAZA_OPCODE_KIERUTAME_AFTAR */
    WS_CHIISAKUNARU,                /* WAZA_OPCODE_CHIISAKUNARU */
    WS_OKIMIYAGE,                   /* WAZA_OPCODE_OKIMIYAGE */
    WS_KONOYUBITOMARE,              /* WAZA_OPCODE_KONOYUBITOMARE */
    WS_JUUDEN,                      /* WAZA_OPCODE_JUUDEN */
    WS_SHIZENNOCHIKARA,             /* WAZA_OPCODE_SHIZENNOCHIKARA */
    WS_REFLESH,                     /* WAZA_OPCODE_REFLESH */
    WS_ICHAMON,                     /* WAZA_OPCODE_ICHAMON */
    WS_KIAIPUNCH,                   /* WAZA_OPCODE_KIAIPUNCH */
    WS_CHOUHATSU,                   /* WAZA_OPCODE_CHOUHATSU */
    WS_TEDASUKE,                    /* WAZA_OPCODE_TEDASUKE */
    WS_TRICK,                       /* WAZA_OPCODE_TRICK */
    WS_NARIKIRI,                    /* WAZA_OPCODE_NARIKIRI */
    WS_NEGAIGOTO,                   /* WAZA_OPCODE_NEGAIGOTO */
    WS_NEWOHARU,                    /* WAZA_OPCODE_NEWOHARU */
    WS_REVENGE,                     /* WAZA_OPCODE_REVENGE */
    WS_AKUBI,                       /* WAZA_OPCODE_AKUBI */
    WS_GAMUSYARA,                   /* WAZA_OPCODE_GAMUSYARA */
    WS_HUNKA,                       /* WAZA_OPCODE_HUNKA */
    WS_SKILLSWAP,                   /* WAZA_OPCODE_SKILLSWAP */
    WS_HUUIN,                       /* WAZA_OPCODE_HUUIN */
    WS_ONNEN,                       /* WAZA_OPCODE_ONNEN */
    WS_KETAGURI,                    /* WAZA_OPCODE_KETAGURI */
    WS_NEKONOTE,                    /* WAZA_OPCODE_NEKONOTE */
    WS_MAGICCORT,                   /* WAZA_OPCODE_MAGICCORT */
    WS_YOKODORI,                    /* WAZA_OPCODE_YOKODORI */
    WS_IKAKU,                       /* WAZA_OPCODE_IKAKU */
    WS_SIZENKAIHUKU,                /* WAZA_OPCODE_SIZENKAIHUKU */
    WS_HP_CHECK,                    /* WAZA_OPCODE_HP_CHECK */
    WS_HIMITUNOTIKARA,              /* WAZA_OPCODE_HIMITUNOTIKARA */
    WS_MONOHIROI,                   /* WAZA_OPCODE_MONOHIROI */
    WS_TENKIYA,                     /* WAZA_OPCODE_TENKIYA */
    WS_TENKIYA_CHECK,               /* WAZA_OPCODE_TENKIYA_CHECK */
    WS_ASOBI,                       /* WAZA_OPCODE_ASOBI */
    WS_WEATHER_BALL,                /* WAZA_OPCODE_WEATHER_BALL */
    WS_RECYCLE,                     /* WAZA_OPCODE_RECYCLE */
    WS_HOGOSYOKU,                   /* WAZA_OPCODE_HOGOSYOKU */
    WS_HUKITOBASHI_OIUCHI,          /* WAZA_OPCODE_HUKITOBASHI_OIUCHI */
    WS_YOKODORI_CLIENT_SET,         /* WAZA_OPCODE_YOKODORI_CLIENT_SET */
    WS_KAWARAWARI,                  /* WAZA_OPCODE_KAWARAWARI */
    WS_DARKREMOVE,                  /* WAZA_OPCODE_DARKREMOVE */
    WS_TELEPORT,                    /* WAZA_OPCODE_TELEPORT */
    WS_BALL_THROW,                  /* WAZA_OPCODE_BALL_THROW */
    WS_ADD_POKE,                    /* WAZA_OPCODE_ADD_POKE */
    WS_ZUKAN_CHECK,                 /* WAZA_OPCODE_ZUKAN_CHECK */
    WS_ZUKAN,                       /* WAZA_OPCODE_ZUKAN */
    WS_NICKNAME,                    /* WAZA_OPCODE_NICKNAME */
    WS_ITEM_HP_KAIFUKU,             /* WAZA_OPCODE_ITEM_HP_KAIFUKU */
    WS_ITEM_CONDITION_RECOVER,      /* WAZA_OPCODE_ITEM_CONDITION_RECOVER */
    WS_ITEMEND,                     /* WAZA_OPCODE_ITEMEND */
    WS_GETEND,                      /* WAZA_OPCODE_GETEND */
    WS_STATUS_GET8,                 /* WAZA_OPCODE_STATUS_GET8 */
    WS_STATUS_GET16,                /* WAZA_OPCODE_STATUS_GET16 */
    WS_STATUS_GET32,                /* WAZA_OPCODE_STATUS_GET32 */
    WS_STATUS_SET8,                 /* WAZA_OPCODE_STATUS_SET8 */
    WS_STATUS_SET16,                /* WAZA_OPCODE_STATUS_SET16 */
    WS_STATUS_SET32,                /* WAZA_OPCODE_STATUS_SET32 */
};
extern u8 *fightSeqItemWazaSeqTbl[13];
extern u8 *fightSeqItemTypeWazaSeqTbl[8];
extern u8 *fightSeqItemSpecialWazaSeqTbl[];
extern const s32 AbiCntMsgTbl[9];



// File local loops run once per fight side Pokemon.
static u8 _fightSeqInitSubFightOutPokemon(void *pokemon, u16 index, void *arg);
static u8 _fightSeqPreSub(void *entry, u16 index, void *arg);
static u8 _fightSeqTurnCheckSubFightOutPokemon(void *pokemon, u16 index, void *arg);
static u8 _fightSeqClearOneTurnCountSub(void *pokemon, u16 index, void *arg);
static u8 _fightSeqClearOneSelfTurnCountSub(void *pokemon, u16 index, void *arg);

extern "C" s32 fightSeqGetWazaDamageHikaePokemon(FIGHT_TRAINER *trainer, u16 wazaDataId,
                                                 FightOutPokemon *fightOutPokemon, FightPokemon *fightPokemon,
                                                 u8 criticalFlag, FightSeqWazaFunc preFunc, FightSeqWazaFunc postFunc)
{
    u8 savedWork[sizeof(fightSeqWazaWork)];
    FightOutPokemon savedFightOutPokemon;
    Pokemon savedPokemon;
    FIGHT_WAZA savedWaza;
    FIGHT_WAZA *waza;
    u8 *savedPosition;
    FightOutPokemon *savedAttackPokemon;
    u32 savedServerStatusFlag;
    s32 damage;

    savedAttackPokemon = fightFloor_GetAttackPokemonPtr(0);
    savedPosition = fightSeq_GetWazaSeq();
    savedServerStatusFlag = ServerStatusFlag;
    for (u32 i = 0; i < sizeof(fightSeqWazaWork); i++) {
        savedWork[i] = fightSeqWazaWork[i];
    }

    fightOutPokemonBiosCopy(&savedFightOutPokemon, fightOutPokemon);
    pokemonBiosCopy(&savedPokemon, fightPokemon_GetPokemonBuffPtr(fightPokemon));
    fightFloor_SetAttackPokemonPtr(0, fightOutPokemon);
    waza = fightOutPokemon_GetFightWazaPtr(fightOutPokemon);
    fightWazaBiosCopy(&savedWaza, waza);
    fightWazaInit(waza);
    fightWazaCreate(waza, 0, wazaDataId, 0, 0);
    ServerStatusFlag = 0;
    for (u32 i = 0; i < sizeof(fightSeqWazaWork); i++) {
        fightSeqWazaWork[i] = 0;
    }

    if (preFunc != 0) {
        preFunc(trainer, wazaDataId, fightOutPokemon, fightPokemon);
    }
    if (criticalFlag == 1) {
        CriticalCheckHikaePokemon(fightPokemon);
    }
    DamageCalcHikaePokemon(fightPokemon);
    fightSeqTypeCheckHikaePokemon(fightPokemon, 1, 1, 0);
    if (postFunc != 0) {
        postFunc(trainer, wazaDataId, fightOutPokemon, fightPokemon);
    }

    if (fightWazaIsHit(waza) == 1) {
        damage = fightWaza_GetDamage(waza);
    } else {
        damage = 0;
    }

    fightFloor_SetAttackPokemonPtr(0, savedAttackPokemon);
    fightWazaBiosCopy(waza, &savedWaza);
    fightSeq_JumpWazaSeq(savedPosition);
    ServerStatusFlag = savedServerStatusFlag;
    for (u32 i = 0; i < sizeof(fightSeqWazaWork); i++) {
        fightSeqWazaWork[i] = savedWork[i];
    }
    fightOutPokemonBiosCopy(fightOutPokemon, &savedFightOutPokemon);
    pokemonBiosCopy(fightPokemon_GetPokemonBuffPtr(fightPokemon), &savedPokemon);
    return damage;
}

extern "C" void DamageCalcHikaePokemon(FightPokemon *fightPokemon)
{
    FightOutPokemon *attacker;
    FIGHT_SIDE *defenderSide;
    u16 wazaDataId;
    u16 iryoku;
    FIGHT_WAZA *waza;
    u16 zokusei;
    s32 damage;

    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    defenderSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OPPOSING_SIDE, attacker);
    wazaDataId = fightOutPokemon_GetUseWazaDataId(attacker);
    waza = fightOutPokemon_GetFightWazaPtr(attacker);
    iryoku = fightWaza_GetIryoku(waza);
    zokusei = fightWaza_GetZokusei(waza);
    damage = fightSeqWazaDamageCalcHikaePokemon(attacker, fightPokemon, defenderSide, wazaDataId, iryoku, zokusei);
    damage *= fightWaza_GetCritical(waza);
    damage *= fightWaza_GetDamageValue(waza);
    if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_CHARGE) == 1 && zokusei == ZOKUSEI_DATA_ID_ELECTRIC) {
        damage *= 2;
    }
    if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_HELPING_HAND) == 1) {
        damage = damage * 15 / 10;
    }
    fightWaza_SetDamage(waza, damage);
}

extern "C" void CriticalCheckHikaePokemon(FightPokemon *pokemon)
{
    const u32 criticalMultiplier = 2;
    const u32 normalMultiplier = 1;
    FightOutPokemon *attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    u8 stickFlag;
    u8 luckyPunchFlag;
    fightOutPokemonGetTokuseiDataId(attacker);
    u16 heldItemId = fightOutPokemonGetSoubiItemSoubiDataId(attacker);
    FIGHT_WAZA *wazaBios = fightOutPokemon_GetFightWazaPtr(attacker);
    u16 wazaDataId = fightOutPokemon_GetUseWazaDataId(attacker);
    u16 species = figthOutPokemonGetPokemonDataId(attacker);
    u16 baseSpecies = pokemon_GetPokemonDataId(fightPokemon_GetPokemonBuffPtr(pokemon));
    u8 abilityIndex = (u8)pokemon_GetTokuseiFlag(fightPokemon_GetPokemonBuffPtr(pokemon));
    u16 rand;

    luckyPunchFlag = 0;
    if (heldItemId == SOUBI_LUCKY_PUNCH && species == POKEMON_DATA_ID_CHANSEY) {
        luckyPunchFlag = 1;
    }
    stickFlag = 0;
    if (heldItemId == SOUBI_STICK && species == POKEMON_DATA_ID_FARFETCHD) {
        stickFlag = 1;
    }

    u16 criticalRatio = (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_FOCUS_ENERGY) == 1) * 2
                      + (wazaDB_GetSeqId(wazaDataId) == WAZA_SEQUENCE_ID_HIGH_CRITICAL)
                      + (wazaDB_GetSeqId(wazaDataId) == WAZA_SEQUENCE_ID_SKY_ATTACK)
                      + (wazaDB_GetSeqId(wazaDataId) == WAZA_SEQUENCE_ID_BLAZE_KICK)
                      + (wazaDB_GetSeqId(wazaDataId) == WAZA_SEQUENCE_ID_POISON_TAIL)
                      + (heldItemId == SOUBI_SCOPE_LENS)
                      + luckyPunchFlag * 2
                      + stickFlag * 2;
    if (criticalRatio > fight_waza_critical_data_number - 1) {
        criticalRatio = fight_waza_critical_data_number - 1;
    }

    if (pokemonDB_GetTokuseiDataId(baseSpecies, abilityIndex) != TOKUSEI_DATA_ID_BATTLE_ARMOR
        && pokemonDB_GetTokuseiDataId(baseSpecies, abilityIndex) != TOKUSEI_DATA_ID_SHELL_ARMOR
        && fightFloor_GetFightKindDoCriticalAttackFlag(0) == 1) {
        rand = HSD_Rand();
        if (rand % fightWazaCriticalDataBiosGetBunbo(fightWazaCriticalDataBiosGetPtr(criticalRatio)) == 0) {
            fightWaza_SetCritical(wazaBios, criticalMultiplier);
        } else {
            fightWaza_SetCritical(wazaBios, normalMultiplier);
        }
    } else {
        fightWaza_SetCritical(wazaBios, normalMultiplier);
    }
}

extern "C" s32 fightSeqGetNromalWazaDamage(FIGHT_TRAINER *trainer, u16 wazaDataId, FightOutPokemon *attackPokemon,
                                           FightOutPokemon *defensePokemon, u8 criticalCheckFlag, u8 damageLossFlag,
                                           FightSeqNormalWazaFunc preFunc, FightSeqNormalWazaFunc postFunc)
{
    FIGHT_WAZA *wazaBios;
    u8 *savedPosition;
    FightOutPokemon *savedAttackPokemon;
    FightOutPokemon *savedDefensePokemon;
    u32 savedServerStatusFlag;
    u8 savedWork[sizeof(fightSeqWazaWork)];
    FightOutPokemon savedAttackBios;
    FightOutPokemon savedDefenseBios;
    FIGHT_WAZA savedWazaBios;
    s32 damage;

    savedAttackPokemon = fightFloor_GetAttackPokemonPtr(0);
    savedDefensePokemon = fightFloor_GetDefensePokemonPtr(0);
    savedPosition = fightSeq_GetWazaSeq();
    savedServerStatusFlag = ServerStatusFlag;
    for (u32 i = 0; i < sizeof(fightSeqWazaWork); i++) {
        savedWork[i] = fightSeqWazaWork[i];
    }

    fightOutPokemonBiosCopy(&savedAttackBios, attackPokemon);
    fightOutPokemonBiosCopy(&savedDefenseBios, defensePokemon);
    fightFloor_SetAttackPokemonPtr(0, attackPokemon);
    fightFloor_SetDefensePokemonPtr(0, defensePokemon);

    wazaBios = fightOutPokemon_GetFightWazaPtr(attackPokemon);
    fightWazaBiosCopy(&savedWazaBios, wazaBios);
    fightWazaInit(wazaBios);
    fightWazaCreate(wazaBios, 0, wazaDataId, 0, 0);

    ServerStatusFlag = 0;
    for (u32 i = 0; i < sizeof(fightSeqWazaWork); i++) {
        fightSeqWazaWork[i] = 0;
    }

    if (preFunc != 0) {
        preFunc(trainer, wazaDataId, attackPokemon, defensePokemon);
    }
    if (criticalCheckFlag == 1) {
        WS_CRITICAL_CHECK();
    }
    WS_DAMAGE_CALC();
    WS_TYPE_CHECK();
    if (damageLossFlag == 1) {
        WS_DAMAGE_LOSS();
    }
    if (postFunc != 0) {
        postFunc(trainer, wazaDataId, attackPokemon, defensePokemon);
    }

    damage = (fightWazaIsHit(wazaBios) == 1) ? fightWaza_GetDamage(wazaBios) : 0;

    fightFloor_SetAttackPokemonPtr(0, savedAttackPokemon);
    fightFloor_SetDefensePokemonPtr(0, savedDefensePokemon);
    fightWazaBiosCopy(wazaBios, &savedWazaBios);
    fightSeq_JumpWazaSeq(savedPosition);
    ServerStatusFlag = savedServerStatusFlag;
    for (u32 i = 0; i < sizeof(fightSeqWazaWork); i++) {
        fightSeqWazaWork[i] = savedWork[i];
    }
    fightOutPokemonBiosCopy(attackPokemon, &savedAttackBios);
    fightOutPokemonBiosCopy(defensePokemon, &savedDefenseBios);
    return damage;
}

extern "C" bool fightSeqGetEffectAminFlag(void) {
    return !(ServerStatusFlag & FIGHT_SEQ_EFFECT_ANIMATION_FLAG);
}

extern "C" void fightSeqSetEffectAminFlag(u8 flag) {
    if (flag == 1) {
        ServerStatusFlag &= ~FIGHT_SEQ_EFFECT_ANIMATION_FLAG;
    } else {
        ServerStatusFlag |= FIGHT_SEQ_EFFECT_ANIMATION_FLAG;
    }
}

extern "C" void fightSeqInit(void)
{
    int i;

    fightSeqClearOneTurnCount(0);
    fightSeqClearOneSelfTurnCount();
    for (i = 0; i < sizeof(fightSeqWazaWork); i++) {
        fightSeqWazaWork[i] = 0;
    }
    fight_seq_now_fight_action_ptr = 0;
    fightFloorLoopValidFightOutPokemon(0, _fightSeqInitSubFightOutPokemon, 0, 0);
}

static u8 _fightSeqInitSubFightOutPokemon(void *data, u16 index, void *arg)
{
    FightOutPokemon *pokemon = (FightOutPokemon *)data;

    if (fightOutPokemonCheckFightOut(pokemon) == 0) {
        return 1;
    }
    fightOutPokemonInitJoutaiDataId(pokemon, JOUTAI_FLINCH);
    return 1;
}

u8 fightSeqFightActionCreateAndFlowFifo(FIGHT_ACTION_DATA_dd_ *currentActionData, FightOutPokemon *pokemon,
                                      u16 kind, s32 bufferSelector, FIGHT_ACTION_DATA_dd_ *nextActionData,
                                      u8 *wazaSequence)
{
    FIGHT_ACTION action;
    u8 result;

    result = fightSeqFightActionCreate(&action, currentActionData, pokemon, kind, bufferSelector, nextActionData, wazaSequence);
    if (result != FIGHT_ACTION_RESULT_OK) {
        return result;
    }
    return fightActionFlowFifo(&action);
}

u8 fightSeqFightActionCreate(FIGHT_ACTION *action, FIGHT_ACTION_DATA_dd_ *currentActionData,
                           FightOutPokemon *pokemon, u16 kind, s32 bufferSelector,
                           FIGHT_ACTION_DATA_dd_ *nextActionData, u8 *wazaSequence)
{
    u8 result;

    result = fightActionCreate(action, currentActionData, pokemon, kind, bufferSelector, nextActionData);
    if (result != FIGHT_ACTION_RESULT_OK) {
        return result;
    }
    fightActionBiosSetBuffDataPtr(action, wazaSequence);
    return FIGHT_ACTION_RESULT_OK;
}

extern "C" void fightSeqPost(FIGHT_ACTION *action) {
    ServerStatusFlag &= ~FIGHT_SEQ_FLAG_SKIP_DAMAGE_ACCOUNTING;
    fightSeqTurnCheck();
}

extern "C" void fightSeqPre(FIGHT_ACTION *action)
{
    fightFloorLoopValidFightOutPokemon(0, _fightSeqPreSub, 0, 1);
    fightFloorLoopValidFightOutPokemon(0, fightSeqWazaOutBeforeCheckSub, 0, 1);
    fightSeqWazaEffectFlag = 0;
    fightSeqWazaWork[SEQ_WORK_ADDITIONAL_EFFECT] = WAZA_FIGHT_EFFECT_NONE;
    fightSeqWazaWork[4] = 0;
    UserWork[FIGHT_SEQ_WORK_WAZA_EFFECT_VARIATION] = 0;
    UserWork[FIGHT_SEQ_WORK_WAZA_EFFECT_INVOCATION] = 0;
    wazaSequenceSysFreeAllWaza();
}

static u8 _fightSeqPreSub(void *entry, u16 index, void *arg)
{
    FightOutPokemon *pokemon = (FightOutPokemon *)entry;
    FIGHT_ACTION *action;

    if (fightOutPokemonCheckFightOut(pokemon) == 0) {
        return 1;
    }
    action = fightOutPokemon_GetFightActionBuffPtr(pokemon);
    if (action == 0) {
        return 1;
    }
    if (fightActionCheckValid(action) == 0) {
        return 1;
    }
    if (fightOutPokemon_GetMotoWazaDataId(pokemon) == WAZA_DATA_ID_FOCUS_PUNCH &&
        fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_SLEEP) == 0 && fightOutPokemon_GetNamakeFlag(pokemon) == 0) {
        fightSeqFightActionCreateAndFlowFifo(fightActionBiosGetFightActionDataPtr(fight_seq_now_fight_action_ptr), pokemon,
                                          FIGHT_ACTION_KIND_FOCUS_PUNCH_PREPARE, 0, fight_action_data_turn,
                                          fightSeqTurnWazaSeq);
    }
    return 1;
}

extern "C" void fightSeqExec(FIGHT_ACTION *action, u8 *position, u8 checkEnd)
{
    FIGHT_ACTION *savedAction;
    u8 savedState;
    u8 *savedPosition;

    savedAction = fight_seq_now_fight_action_ptr;
    savedState = fightSeqEndFlag;
    savedPosition = fightSeq_GetWazaSeq();
    fightSeq_JumpWazaSeq(position);
    if (checkEnd == 0) {
        fightSeqEndFlag = 0;
    }
    fight_seq_now_fight_action_ptr = action;
    while (true) {
        WazaSequenceOpcode opcode = (WazaSequenceOpcode)*fightSeq_GetWazaSeq();
        (*WazaSequenceTbl[(u16)opcode])();
        if (checkEnd != 0) {
            if (fightSeqEndFlag == FIGHT_SEQ_END_FLAG_RUNNING_END_CHECK) {
                SCA_EndCheck();
            }
            if (fightSeqEndFlag == FIGHT_SEQ_END_FLAG_FINISHED) {
                SCA_End();
                break;
            }
        } else {
            if (fightSeqEndFlag == FIGHT_SEQ_END_FLAG_RUNNING_END_CHECK || fightSeqEndFlag == FIGHT_SEQ_END_FLAG_FINISHED) {
                break;
            }
        }
    }
    if (checkEnd != 0) {
        ServerStatusFlag &= ~FIGHT_SEQ_FLAG_REPLAYING_MOVE_ON_OTHER_BATTLER;
        ServerStatusFlag &= ~FIGHT_SEQ_FLAG_BADGE_CHECK_ABORTED;
    }
    fight_seq_now_fight_action_ptr = savedAction;
    fightSeqEndFlag = savedState;
    fightSeq_JumpWazaSeq(savedPosition);
}

extern "C" void fightSeqItemExec(FIGHT_ACTION *action, u16 itemID)
{
    s32 layout = fightFloor_GetFightType(0);
    FightOutPokemon *user = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    FightOutPokemon *target = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    FIGHT_TRAINER *trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, user);
    Hero *itemOwner = fightTrainer_GetHeroPtr(trainer);
    FIGHT_ITEM *fightItem = fightOutPokemon_GetFightItemPtr(user);
    u8 *info;
    ITEM_PARAM *param;
    s32 itemPosition;
    u8 type;
    u8 savedStatSelector;
    u8 savedMessageEffectId;
    s16 up;
    u8 flag;

    if (fightItem == 0) {
        return;
    }
    fightItem_GetTargetDataId(fightItem);
    itemPosition = fightItem_GetCount(fightItem);
    flag = (fightItem_GetBuff(fightItem) != 0);
    param = itemParamGetPtr(itemDataBiosGetItemEffectParam(itemDataBiosGetPtr(itemID)));
    savedStatSelector = UserWork[FIGHT_SEQ_WORK_STAT_ACTION];
    savedMessageEffectId = UserWork[FIGHT_SEQ_WORK_STAT_MESSAGE];
    fightSeqSpecificationActionCounterInit(user);

    if (flag == 1) {
        info = fightSeqItemTypeWazaSeqTbl[FIGHT_SEQ_ITEM_TYPE_DEFAULT];
    } else if (itemDB_GetKind(itemID) == ITEM_KIND_POKEMON_BALL) {
        info = fightSeqItemWazaSeqTbl[itemID];
    } else if (itemID == ITEM_POKE_DOLL || itemID == ITEM_FLUFFY_TAIL) {
        info = fightSeqItemSpecialWazaSeqTbl[0];
    } else {
        type = fightSeqGetItemType(itemID, user);
        if (type == FIGHT_SEQ_ITEM_TYPE_NONE) {
            info = fightSeqItemTypeWazaSeqTbl[FIGHT_SEQ_ITEM_TYPE_DEFAULT];
        } else {
            fightFloor_SetAppointPokemonPtr(0, user);
            fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_ITEM_EFFECT_CONFUSION;
            switch (type) {
            case FIGHT_SEQ_ITEM_TYPE_SPECIAL:
            case FIGHT_SEQ_ITEM_TYPE_HP_UP:
                break;
            case FIGHT_SEQ_ITEM_TYPE_STATUS_CURE:
                if (itemParamGetSleepFlag(param) == 1 && itemParamGetPoisonFlag(param) == 1 &&
                    itemParamGetBurnFlag(param) == 1 && itemParamGetFreezeFlag(param) == 1 &&
                    itemParamGetParalyzeFlag(param) == 1) {
                    if (fightOutPokemonIsJoutaiDataId(user, JOUTAI_SLEEP) == 1) {
                        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_ITEM_EFFECT_SLEEP;
                    } else if (fightOutPokemonIsJoutaiDataId(user, JOUTAI_POISON) == 1) {
                        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_ITEM_EFFECT_POISON;
                    } else if (fightOutPokemonIsJoutaiDataId(user, JOUTAI_BAD_POISON) == 1) {
                        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_ITEM_EFFECT_POISON;
                    } else if (fightOutPokemonIsJoutaiDataId(user, JOUTAI_BURN) == 1) {
                        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_ITEM_EFFECT_BURN;
                    } else if (fightOutPokemonIsJoutaiDataId(user, JOUTAI_FREEZE) == 1) {
                        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_ITEM_EFFECT_FREEZE;
                    } else if (fightOutPokemonIsJoutaiDataId(user, JOUTAI_PARALYSIS) == 1) {
                        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_ITEM_EFFECT_PARALYSIS;
                    }
                } else if (itemParamGetSleepFlag(param) == 1) {
                    fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_ITEM_EFFECT_SLEEP;
                } else if (itemParamGetPoisonFlag(param) == 1) {
                    fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_ITEM_EFFECT_POISON;
                } else if (itemParamGetBurnFlag(param) == 1) {
                    fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_ITEM_EFFECT_BURN;
                } else if (itemParamGetFreezeFlag(param) == 1) {
                    fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_ITEM_EFFECT_FREEZE;
                } else if (itemParamGetParalyzeFlag(param) == 1) {
                    fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_ITEM_EFFECT_PARALYSIS;
                } else if (itemParamGetConfuseFlag(param) == 1) {
                    fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_ITEM_EFFECT_CONFUSION;
                }
                break;
            case FIGHT_SEQ_ITEM_TYPE_CRITICAL:
                fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_ITEM_EFFECT_CRITICAL;
                break;
            case FIGHT_SEQ_ITEM_TYPE_STAT_UP:
                fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_SEQ_ITEM_EFFECT_STAT_CHANGE;
                up = itemParamGetAttackUp(param);
                if (up > 0) {
                    fightMsgctrlSetValue(FIGHT_MSG_STATUS_NAME, (u32)GSmsgGetStringPtr(AbiCntMsgTbl[FIGHT_STAT_ATTACK]));
                    UserWork[FIGHT_SEQ_WORK_STAT_ACTION] = FIGHT_STAT_ATTACK;
                } else {
                    up = itemParamGetDefenceUp(param);
                    if (up > 0) {
                        fightMsgctrlSetValue(FIGHT_MSG_STATUS_NAME, (u32)GSmsgGetStringPtr(AbiCntMsgTbl[FIGHT_STAT_DEFENSE]));
                        UserWork[FIGHT_SEQ_WORK_STAT_ACTION] = FIGHT_STAT_DEFENSE;
                    } else {
                        up = itemParamGetQuickUp(param);
                        if (up > 0) {
                            fightMsgctrlSetValue(FIGHT_MSG_STATUS_NAME, (u32)GSmsgGetStringPtr(AbiCntMsgTbl[FIGHT_STAT_SPEED]));
                            UserWork[FIGHT_SEQ_WORK_STAT_ACTION] = FIGHT_STAT_SPEED;
                        } else {
                            up = itemParamGetHitUp(param);
                            if (up > 0) {
                                fightMsgctrlSetValue(FIGHT_MSG_STATUS_NAME, (u32)GSmsgGetStringPtr(AbiCntMsgTbl[FIGHT_STAT_ACCURACY]));
                                UserWork[FIGHT_SEQ_WORK_STAT_ACTION] = FIGHT_STAT_ACCURACY;
                            } else {
                                up = itemParamGetSpAttackUp(param);
                                if (up > 0) {
                                    fightMsgctrlSetValue(FIGHT_MSG_STATUS_NAME, (u32)GSmsgGetStringPtr(AbiCntMsgTbl[FIGHT_STAT_SPECIAL_ATTACK]));
                                    UserWork[FIGHT_SEQ_WORK_STAT_ACTION] = FIGHT_STAT_SPECIAL_ATTACK;
                                }
                            }
                        }
                    }
                }
                if (up < 0) {
                    if (up == 1 || up == -1) {
                        fightMsgctrlSetValue(FIGHT_MSG_STATUS_DEGREE, (u32)GSmsgGetStringPtr(FIGHT_STAT_TEXT_ONE_STAGE));
                        UserWork[FIGHT_SEQ_WORK_STAT_ACTION] =
                            (UserWork[FIGHT_SEQ_WORK_STAT_ACTION] & FIGHT_STAT_ACTION_STAT_MASK) +
                            (WAZA_FIGHT_EFFECT_ATTACK_DOWN - FIGHT_STAT_ATTACK);
                    } else {
                        fightMsgctrlSetValue(FIGHT_MSG_STATUS_DEGREE, (u32)GSmsgGetStringPtr(FIGHT_STAT_TEXT_LOWER_MULTIPLE));
                        UserWork[FIGHT_SEQ_WORK_STAT_MESSAGE] =
                            (UserWork[FIGHT_SEQ_WORK_STAT_ACTION] & FIGHT_STAT_ACTION_STAT_MASK) +
                            (WAZA_FIGHT_EFFECT_ATTACK_DOWN_TWO - FIGHT_STAT_ATTACK);
                    }
                    fightMsgctrlSetValue(FIGHT_MSG_STATUS_DIRECTION, (u32)GSmsgGetStringPtr(FIGHT_STAT_TEXT_LOWER_DIRECTION));
                } else {
                    if (up == 1 || up == -1) {
                        fightMsgctrlSetValue(FIGHT_MSG_STATUS_DEGREE, (u32)GSmsgGetStringPtr(FIGHT_STAT_TEXT_ONE_STAGE));
                        UserWork[FIGHT_SEQ_WORK_STAT_MESSAGE] =
                            (UserWork[FIGHT_SEQ_WORK_STAT_ACTION] & FIGHT_STAT_ACTION_STAT_MASK) +
                            (WAZA_FIGHT_EFFECT_ATTACK_UP - FIGHT_STAT_ATTACK);
                    } else {
                        fightMsgctrlSetValue(FIGHT_MSG_STATUS_DEGREE, (u32)GSmsgGetStringPtr(FIGHT_STAT_TEXT_RAISE_MULTIPLE));
                        UserWork[FIGHT_SEQ_WORK_STAT_MESSAGE] =
                            (UserWork[FIGHT_SEQ_WORK_STAT_ACTION] & FIGHT_STAT_ACTION_STAT_MASK) +
                            (WAZA_FIGHT_EFFECT_ATTACK_UP_TWO - FIGHT_STAT_ATTACK);
                    }
                    fightMsgctrlSetValue(FIGHT_MSG_STATUS_DIRECTION, (u32)GSmsgGetStringPtr(FIGHT_STAT_TEXT_RAISE_DIRECTION));
                }
                break;
            case FIGHT_SEQ_ITEM_TYPE_GUARD:
                break;
            }
            info = fightSeqItemTypeWazaSeqTbl[type];
        }
    }
    fightSeqEndFlag = 0;
    fightMsgctrlSetValue(FIGHT_MSG_SLOT_TRAINER_PREFIX, (u32)fightTrainerGetPrefixNamePtr(trainer));
    fightMsgctrlSetValue(FIGHT_MSG_SLOT_ITEM_TRAINER_NAME, (u32)fightTrainerGetNamePtr(trainer));
    fightMsgctrlSetValue(FIGHT_MSG_SLOT_TRAINER_NAME, (u32)fightTrainerGetNamePtr(trainer));
    fightMsgctrlSetValue(FIGHT_MSG_SLOT_ITEM_NAME, (u32)GSmsgGetStringPtr(itemDB_GetName(itemID)));
    fightMainAllCamera(1, 0);
    if (flag == 0) {
        fightMenuFightOutPokemonOpenStatusMenu(target, layout, 1);
        fightMenuFightOutPokemonCloseStatusMenuAnotherMine(0, target, layout, 0, 1);
    }
    fightSeq_CallWazaSeqCustom(action, info, 1);
    if (flag == 0 && heroItemDecItemDataId(itemOwner, itemID, 1, itemPosition) < 0) {
        heroItemDecItemDataId(itemOwner, itemID, 1, ITEM_POSITION_BY_ID);
    }
    UserWork[FIGHT_SEQ_WORK_STAT_ACTION] = savedStatSelector;
    UserWork[FIGHT_SEQ_WORK_STAT_MESSAGE] = savedMessageEffectId;
    wazaSequenceSysFreeAllWaza();
    fightMenuAllFightTrainerCloseStatusMenu(0);
    fightMenuAllFightOutPokemonCloseStatusMenu(0);
    fightMenuCloseMsg();
}

extern "C" u8 fightSeqGetItemType(u16 itemID, FightOutPokemon *pokemon)
{
    ITEM_PARAM *param = itemParamGetPtr(itemDataBiosGetItemEffectParam(itemDataBiosGetPtr(itemID)));

    if (param == 0) {
        return FIGHT_SEQ_ITEM_TYPE_NONE;
    }
    if (itemID == ITEM_FULL_RESTORE) {
        return FIGHT_SEQ_ITEM_TYPE_SPECIAL;
    }
    if (itemParamGetHPUp(param) != 0) {
        return FIGHT_SEQ_ITEM_TYPE_HP_UP;
    }
    if (itemParamGetSleepFlag(param) == 1 || itemParamGetPoisonFlag(param) == 1 ||
        itemParamGetBurnFlag(param) == 1 || itemParamGetFreezeFlag(param) == 1 ||
        itemParamGetParalyzeFlag(param) == 1 || itemParamGetConfuseFlag(param) == 1) {
        return FIGHT_SEQ_ITEM_TYPE_STATUS_CURE;
    }
    if (itemParamGetCriticalFlag(param) == 1) {
        return FIGHT_SEQ_ITEM_TYPE_CRITICAL;
    }
    if (itemParamGetAttackUp(param) != 0 || itemParamGetDefenceUp(param) != 0 ||
        itemParamGetQuickUp(param) != 0 || itemParamGetHitUp(param) != 0 ||
        itemParamGetSpAttackUp(param) != 0) {
        return FIGHT_SEQ_ITEM_TYPE_STAT_UP;
    }
    if (itemParamGetGuardFlag(param) == 1) {
        return FIGHT_SEQ_ITEM_TYPE_GUARD;
    }
    return FIGHT_SEQ_ITEM_TYPE_NONE;
}

extern "C" void fightSeqSpecificationActionCounterInit(FightOutPokemon *pokemon) {
    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_FURY_CUTTER) == 1) {
        fightOutPokemonInitJoutaiDataId(pokemon, JOUTAI_FURY_CUTTER);
    }
    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_DESTINY_BOND) == 1) {
        fightOutPokemonInitJoutaiDataId(pokemon, JOUTAI_DESTINY_BOND);
    }
    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_GRUDGE) == 1) {
        fightOutPokemonInitJoutaiDataId(pokemon, JOUTAI_GRUDGE);
    }
}

extern "C" void fightSeqWazaExec(FIGHT_ACTION *action, u16 waza)
{
    FIGHT_SIDE *attackSide;
    u16 seqId;
    u8 layout;
    FightOutPokemon *attacker;
    FightOutPokemon *defender;
    FIGHT_SIDE *defenseSide;
    FightOutPokemon *selected;

    layout = (u8)fightFloor_GetFightType(0);
    seqId = wazaDB_GetSeqId(waza);
    attacker = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    attackSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, attacker);
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    defenseSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);


    if (fightOutPokemonCheckFightOut(attacker) == 0) {
        return;
    }
    if (fightActionCheckValid(fightOutPokemon_GetFightActionBuffPtr(attacker)) == 0) {
        return;
    }

    fightFloor_SetAttackMsgId(0, 0);
    fightFloor_SetCriticakMsgId(0, 0);
    fightFloor_SetWazakoukaMsgId(0, 0);
    fightSeqWazaWork[SEQ_MOVE_MISS_REASON] = 0;
    fightSeqWazaHitFlag = 0;
    fightSeqAttackJoutaiStep = 0;

    if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_ENCORE) == 1 && waza != WAZA_DATA_ID_STRUGGLE) {
        u32 stockWaza;
        u16 joutaiWaza;
        u16 pokemonWaza;
        joutaiWaza = fightOutPokemonGetIdBuffJoutaiDataId(attacker, JOUTAI_ENCORE);
        stockWaza = fightOutPokemonGetBuffJoutaiDataId(attacker, JOUTAI_ENCORE);
        pokemonWaza = pokemon_GetPokemonWazaDataId(fightOutPokemonGetPokemonPtr(attacker), stockWaza);

        if (joutaiWaza != pokemonWaza) {
            fightOutPokemonInitJoutaiDataId(attacker, JOUTAI_ENCORE);
        }
        selected = fightSeqSelectDefensePokemonPtr(attacker, pokemonWaza, layout, 0, FIGHT_WAZA_TARGET_SELECT,
                                                   FIGHT_WAZA_TARGET_CHECK_REDIRECT, FIGHT_WAZA_RANGE_DEFAULT);
        fightOutPokemonCreateFightActionAttackWaza(attacker, 0, FIGHT_ACTION_KIND_FIGHT_OUT_POKEMON_WAZA, 0, fight_action_data_waza, pokemonWaza,
                                                  fightTargetGetTragetPtrToRelativeHostSideFightTargetId(selected, layout), stockWaza, 1);
        waza = pokemonWaza;
        fightFloor_SetDefensePokemonPtr(0, selected);
        defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
        defenseSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    }

    if (waza == WAZA_DATA_ID_STRUGGLE || wazaCheckDarkWaza(waza) == 1) {
        ServerStatusFlag |= FIGHT_SEQ_FLAG_SKIP_PP_DECREMENT;
    }

    if (fightSeqTameWazaCheck(waza) == 1 && fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_CONTINUING_MOVE) == 0) {
        if (seqId == WAZA_SEQUENCE_ID_SOLAR_BEAM && fightFloorGetNowTenkouDataId(0, true) == FIGHT_WEATHER_SUNLIGHT) {
            selected = fightSeqSelectDefensePokemonPtr(attacker, waza, layout, 0, 0,
                                                       FIGHT_WAZA_TARGET_CHECK_REDIRECT, FIGHT_WAZA_RANGE_DEFAULT);
            if (selected != 0) {
                defender = selected;
                fightFloor_SetDefPokemonAndAtkFightWazaTargetId(0, selected);
                defenseSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, selected);
            }
        }
    } else {
        selected = fightSeqSelectDefensePokemonPtr(attacker, waza, layout, 0, 0,
                                                   FIGHT_WAZA_TARGET_CHECK_REDIRECT, FIGHT_WAZA_RANGE_DEFAULT);
        if (selected != 0) {
            defender = selected;
            fightFloor_SetDefPokemonAndAtkFightWazaTargetId(0, selected);
            defenseSide = (FIGHT_SIDE *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, selected);
        }
    }

    if (fightOutPokemonCheckFightOut(defender) == 0) {
        if (attackSide != defenseSide ||
            fightOutPokemonCheckFightOut(defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OPPOSING_SIDE_FIRST_POKEMON, attacker)) == 0) {
            defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OTHER_POKEMON_ON_SIDE, defender);
            if (defender != 0) {
                if (fightOutPokemonCheckFightOut(defender) == 0) {
                    return;
                }
            } else {
                return;
            }
        }
        fightFloor_SetDefPokemonAndAtkFightWazaTargetId(0, defender);
        fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_OWN_SIDE, defender);
    }

    seqId = wazaDB_GetSeqId(waza);
    fightSeqEndFlag = 0;
    fightMsgctrlSetValue(FIGHT_MSG_SLOT_MOVE_NAME, (u32)GSmsgGetStringPtr(wazaDB_GetName(waza)));
    fightSeq_CallWazaSeqCustom(action, wazaSeqJumpTbl[seqId], 1);
    wazaSequenceSysFreeAllWaza();
    fightMenuAllFightTrainerCloseStatusMenu(0);
    fightMenuAllFightOutPokemonCloseStatusMenu(0);
    fightMenuCloseMsg();
}

extern "C" void fightSeqCallExec(FIGHT_ACTION *action)
{
    FightOutPokemon *attacker;
    FIGHT_TRAINER *trainer;
    s32 msgId;
    u8 wokeFromSleep;
    u8 endedHyperMode;
    u8 raisedAccuracy;
    u16 fightType;
    u8 callProbability;
    u16 rand;

    wokeFromSleep = 0;
    endedHyperMode = 0;
    raisedAccuracy = 0;
    fightType = fightFloor_GetFightType(0);
    attacker = fightFloor_GetAttackPokemonPtr(0);
    trainer = fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, attacker);

    fightSeqSpecificationActionCounterInit(attacker);

    if (pokemonIsDarkPokemon(fightOutPokemonGetPokemonPtr(attacker)) == 1) {
        callProbability = pokemonGetDarkPokemonCallKakuritu(fightOutPokemonGetPokemonPtr(attacker));

        if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_DARK_HYPER_MODE) == 1) {
            rand = HSD_Rand();
            if (rand % 100 < (u8)callProbability) {
                msgId = FIGHT_CALL_MSG_EAGER_RESPONSE;
                endedHyperMode = 1;
                if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_SLEEP) == 1) {
                    wokeFromSleep = 1;
                }
            } else {
                msgId = FIGHT_CALL_MSG_IGNORING_ORDERS;
                if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_SLEEP) == 1) {
                    rand = HSD_Rand();
                    if (rand % 100 < callProbability / 2) {
                        wokeFromSleep = 1;
                    }
                }
            }
        } else {
            if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_SLEEP) == 1) {
                msgId = FIGHT_CALL_MSG_CAME_TO_SENSES;
                wokeFromSleep = 1;
            } else {
                raisedAccuracy = 1;
            }
        }
    } else {
        if (fightOutPokemonIsJoutaiDataId(attacker, JOUTAI_SLEEP) == 1) {
            msgId = FIGHT_CALL_MSG_CAME_TO_SENSES;
            wokeFromSleep = 1;
        } else {
            raisedAccuracy = 1;
        }
    }

    if (raisedAccuracy == 1) {
        u8 abicnt = fightOutPokemon_GetAbicntAverage(attacker);

        if (abicnt < FIGHT_STAT_STAGE_LIMIT) {
            msgId = FIGHT_CALL_MSG_STAT_RAISE;
            GSmsgGetStringPtr(wazaGetStatus(0, WAZA_DATA_ID_SAFEGUARD, WAZA_FIELD_NAME, 0));
            fightMsgctrlSetValue(FIGHT_MSG_STATUS_NAME, (u32)GSmsgGetStringPtr(FIGHT_CALL_MSG_ACCURACY));
            fightMsgctrlSetValue(FIGHT_MSG_STATUS_DEGREE, (u32)GSmsgGetStringPtr(FIGHT_STAT_TEXT_ONE_STAGE));
            fightMsgctrlSetValue(FIGHT_MSG_STATUS_DIRECTION, (u32)GSmsgGetStringPtr(FIGHT_STAT_TEXT_RAISE_DIRECTION));
            raisedAccuracy = 1;
            fightOutPokemon_SetAbicntAverage(attacker, abicnt + 1);
        } else {
            msgId = FIGHT_CALL_MSG_STAT_LIMIT;
            raisedAccuracy = 0;
        }
    }

    fightTrainerCallEffect(trainer, FIGHT_SEQUENCE_OPERATION_LOAD);
    fightOutPokemonDarkPokemonKaijoEffect(attacker, wokeFromSleep, endedHyperMode, raisedAccuracy, 0, FIGHT_SEQUENCE_OPERATION_LOAD);
    fightMsgctrlSetValue(FIGHT_MSG_SLOT_TRAINER_NAME, (u32)fightTrainerGetNamePtr(trainer));
    fightMainAllCamera(1, 0);
    fightMenuOpenMsg(FIGHT_CALL_MSG_TRAINER_CALLS_POKEMON);
    fightMainWaitFrame(64);
    fightMenuCloseMsg();
    fightTrainerCallEffect(trainer, FIGHT_SEQUENCE_OPERATION_START);
    fightMenuFightOutPokemonOpenStatusMenu(attacker, fightType, 1);
    fightMenuFightOutPokemonCloseStatusMenuAnotherMine(0, attacker, fightType, 0, 1);
    fightMenuOpenMsg(FIGHT_CALL_MSG_CALLED_POKEMON_NAME);
    fightTrainerCallEffect(trainer, FIGHT_SEQUENCE_OPERATION_WAIT);
    fightMenuCloseMsg();
    if (wokeFromSleep == 1) {
        fightOutPokemonInitJoutaiDataId(attacker, JOUTAI_SLEEP);
        fightOutPokemonInitJoutaiDataId(attacker, JOUTAI_AKUMU);
        fightSeqCheckSetHensinBuffToMotoPokemon(attacker, POKEMON_STATUS_CONDITION);
    }
    if (endedHyperMode == 1) {
        fightOutPokemonInitJoutaiDataId(attacker, JOUTAI_DARK_HYPER_MODE);
        fightSeqCheckSetHensinBuffToMotoPokemon(attacker, POKEMON_STATUS_FIELD_REVERSE_MODE);
        if (fightOutPokemonIsGcHeroFightOutPokemon(attacker) == 1
            && pokemon_GetPokemonDataId(fightOutPokemonGetPokemonPtr(attacker)) != POKEMON_DATA_ID_LUGIA) {
            pokemonAddDpFormPokemonDpFilterId(fightOutPokemonGetPokemonPtr(attacker), 0, POKEMON_RELIVE_FILTER_CALL);
            fightSeqCheckSetHensinBuffToMotoPokemon(attacker, POKEMON_STATUS_FIELD_DARK_POINTS);
        }
    }
    fightOutPokemonDarkPokemonKaijoEffect(attacker, wokeFromSleep, endedHyperMode, raisedAccuracy, msgId, FIGHT_SEQUENCE_OPERATION_START);
    fightOutPokemonDarkPokemonKaijoEffect(attacker, wokeFromSleep, endedHyperMode, raisedAccuracy, 0, FIGHT_SEQUENCE_OPERATION_WAIT);
    fightMenuCloseMsg();
    fightMenuFightOutPokemonCloseStatusMenu(attacker, fightType, 0);
    fightTrainerCallEffect(trainer, FIGHT_SEQUENCE_OPERATION_FREE);
    fightOutPokemonDarkPokemonKaijoEffect(attacker, wokeFromSleep, endedHyperMode, raisedAccuracy, 0, FIGHT_SEQUENCE_OPERATION_FREE);
    wazaSequenceSysFreeAllWaza();
    fightMenuAllFightTrainerCloseStatusMenu(0);
    fightMenuAllFightOutPokemonCloseStatusMenu(0);
    fightMenuCloseMsg();
}

extern "C" void fightSeqIrekaeExec(FIGHT_ACTION *action) {
    FightOutPokemon *pokemon = fightFloor_GetIrekaePokemonPtr(0);

    fightFloor_SetAttackPokemonPtr(0, pokemon);
    fightMsgctrlSetValue(FIGHT_MSG_STATUS_NAME, (u32)fightOutPokemonGetNicknamePtr(pokemon));
    fightSeqEndFlag = 0;
    fightSeqSpecificationActionCounterInit(pokemon);
    fightSeq_CallWazaSeqCustom(action, fightSeqIrekaeWazaSeq, 1);
    wazaSequenceSysFreeAllWaza();
    fightMenuAllFightTrainerCloseStatusMenu(0);
    fightMenuAllFightOutPokemonCloseStatusMenu(0);
    fightMenuCloseMsg();
}

extern "C" u8 fightSeqOpenMsg(s32 msgId) {
    u8 result = fightMenuOpenMsg(msgId);
    if (result == 1) {
        fightSeqWazaWork[SEQ_MESSAGE_SHOWN] = 1;
    }
    return result;
}

extern "C" void SCA_End(void)
{
    FightOutPokemon *attackPokemon;
    FIGHT_WAZA *fightWaza;
    FightOutPokemon *defender;
    FIGHT_WAZA *defenderWaza;
    u8 id;

    attackPokemon = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_ATTACKER, 0);
    fightWaza = fightOutPokemon_GetFightWazaPtr(attackPokemon);
    defender = (FightOutPokemon *)fightTargetGetPtrAsNowFightType(FIGHT_TARGET_ID_DEFENDER, 0);
    defenderWaza = 0;
    if (defender != 0) {
        defenderWaza = fightOutPokemon_GetFightWazaPtr(defender);
    }
    fightSeqClearOneSelfTurnCount();
    ServerStatusFlag &= ~FIGHT_SEQ_END_CLEAR_BITS;
    fightSeqWazaWork[SEQ_WORK_ADDITIONAL_EFFECT] = WAZA_FIGHT_EFFECT_NONE;
    fightSeqWazaEffectFlag = 0;
    fightSeqWazaWork[4] = 0;
    UserWork[FIGHT_SEQ_WORK_WAZA_EFFECT_VARIATION] = 0;
    UserWork[FIGHT_SEQ_WORK_WAZA_EFFECT_INVOCATION] = 0;
    fightOutPokemon_SetHitWazaDataId(attackPokemon, 0);
    fightOutPokemon_SetHitWazaZokuseiDataId(attackPokemon, ZOKUSEI_DATA_ID_MYSTERY);
    fightWaza_SetDamage(fightWaza, 0);
    for (id = JOUTAI_MOVE_RESULT_FIRST; id <= JOUTAI_MOVE_RESULT_LAST; id++) {
        fightWazaInitJoutaiDataId(fightWaza, id);
        if (defenderWaza != 0) {
            fightWazaInitJoutaiDataId(defenderWaza, id);
        }
    }
}

extern "C" void SCA_EndCheck(void) {
    fightSeqGetExpCheck();
    fightSeqEndFlag = FIGHT_SEQ_END_FLAG_FINISHED;
}

extern "C" u8 EscapeNGCheck(FightOutPokemon *fightOutPokemon)
{
    u16 itemDataId;
    u16 ability;
    u16 holdItemId;
    u8 cnt;
    s32 i;
    Pokemon *pokemon;
    FightEncountRecord *fightData;
    FightOutPokemon *ary[2];

    pokemon = fightOutPokemonGetPokemonPtr(fightOutPokemon);
    fightData = fightEncountDataBiosGetPtr(fightFloor_GetEncountDataId(0));
    itemDataId = pokemonGetSoubiItemDataId(pokemon);
    ability = pokemonGetTokuseiDataId(pokemon);
    cnt = fightFloorGetFightTrainerFightOutPokemonPtrAry(0, fightFloorGetFightOutPokemonPtrToFightTrainerPtr(0, fightOutPokemon), ary, 0, 1);
    holdItemId = pokemonGetSoubiItemSoubiDataId(pokemon);
    fightMsgctrlSetValue(FIGHT_MSG_SLOT_ITEM_NAME, (u32)GSmsgGetStringPtr(itemDB_GetName(itemDataId)));
    if ((u8)fightEncountDataBiosGetFightKind(fightData) != FIGHT_KIND_ID_WILD_POKEMON) {
        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = 0;
        return FIGHT_ESCAPE_BLOCKED;
    }
    if (holdItemId == SOUBI_ESCAPE_OK
        || fightFloorIsNowEncountTuusinTaisen(0) == 1
        || ability == TOKUSEI_DATA_ID_RUN_AWAY) {
        return FIGHT_ESCAPE_ALLOWED;
    }
    for (i = 0; i < cnt; i++) {
        u16 tokusei = fightOutPokemon_GetTokuseiDataId(ary[i]);

        if (tokusei == TOKUSEI_DATA_ID_SHADOW_TAG) {
            UserWork[FIGHT_SEQ_WORK_ESCAPE_ABILITY_HOLDER_INDEX] = i;
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_BLOCKING_ABILITY_NAME, (u32)GSmsgGetStringPtr(pokemonTokuseiDataBiosGetName(pokemonTokuseiDataBiosGetPtr(tokusei))));
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_BLOCKING_POKEMON, (u32)ary[i]);
            fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_ESCAPE_BLOCKED_BY_ABILITY;
            return FIGHT_ESCAPE_BLOCKED_BY_ABILITY;
        }
        if (tokusei == TOKUSEI_DATA_ID_ARENA_TRAP && ability != TOKUSEI_DATA_ID_LEVITATE
            && fightOutPokemonIsZokuseiDataId(fightOutPokemon, ZOKUSEI_DATA_ID_FLYING) == 0) {
            UserWork[FIGHT_SEQ_WORK_ESCAPE_ABILITY_HOLDER_INDEX] = i;
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_BLOCKING_ABILITY_NAME, (u32)GSmsgGetStringPtr(pokemonTokuseiDataBiosGetName(pokemonTokuseiDataBiosGetPtr(tokusei))));
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_BLOCKING_POKEMON, (u32)ary[i]);
            fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_ESCAPE_BLOCKED_BY_ABILITY;
            return FIGHT_ESCAPE_BLOCKED_BY_ABILITY;
        }
        if (tokusei == TOKUSEI_DATA_ID_MAGNET_PULL && fightOutPokemonIsZokuseiDataId(fightOutPokemon, ZOKUSEI_DATA_ID_STEEL) == 1) {
            UserWork[FIGHT_SEQ_WORK_ESCAPE_ABILITY_HOLDER_INDEX] = i - 1;
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_BLOCKING_ABILITY_NAME, (u32)GSmsgGetStringPtr(pokemonTokuseiDataBiosGetName(pokemonTokuseiDataBiosGetPtr(tokusei))));
            fightMsgctrlSetValue(FIGHT_MSG_SLOT_BLOCKING_POKEMON, (u32)ary[i]);
            fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = FIGHT_ESCAPE_BLOCKED_BY_ABILITY;
            return FIGHT_ESCAPE_BLOCKED_BY_ABILITY;
        }
    }
    if (fightOutPokemonIsJoutaiDataId(fightOutPokemon, JOUTAI_PARTIAL_TRAPPING) == 1
        || fightOutPokemonIsJoutaiDataId(fightOutPokemon, JOUTAI_TRAPPING) == 1
        || fightOutPokemonIsJoutaiDataId(fightOutPokemon, JOUTAI_INGRAIN) == 1) {
        fightSeqWazaWork[SEQ_MULTIPLE_STATUS] = 0;
        return FIGHT_ESCAPE_BLOCKED;
    }
    return FIGHT_ESCAPE_ALLOWED;
}

extern "C" void fightSeqTurnCheck(void)
{
    u8 i;
    u16 turn;

    fightMenuAllFightTrainerCloseStatusMenu(0);
    fightMenuAllFightOutPokemonCloseStatusMenu(0);
    fightMenuCloseMsg();
    for (i = 0; i < sizeof(fightSeqWazaWork); i++) {
        fightSeqWazaWork[i] = 0;
    }
    fightFloorLoopValidFightOutPokemon(0, _fightSeqTurnCheckSubFightOutPokemon, 0, 0);
    fightFloorInitFightOutPokemonPtrAryFightWazaJoutai(0);
    fightSeqClearOneTurnCount(1);
    fightSeqFloorJoutaiCheck();
    fightSeqSideJoutaiCheck();
    fightSeqGetExpCheck();
    fightSeqSideJoutaiCheck2();
    fightSeqClearOneTurnCount(0);
    ServerStatusFlag &= ~FIGHT_SEQ_FLAG_REPLAYING_MOVE_ON_OTHER_BATTLER;
    ServerStatusFlag &= ~FIGHT_SEQ_FLAG_BADGE_CHECK_ABORTED;
    ServerStatusFlag &= ~FIGHT_SEQ_FLAG_FAINTED_POKEMON_HANDLED;
    ServerStatusFlag &= ~FIGHT_SEQ_FLAG_SKIP_DAMAGE_ACCOUNTING;
    UserWork[FIGHT_SEQ_WORK_WAZA_EFFECT_VARIATION] = 0;
    UserWork[FIGHT_SEQ_WORK_WAZA_EFFECT_INVOCATION] = 0;
    for (i = 0; i < 5; i++) {
        fightSeqWazaWork[i] = 0;
    }
    if (fightGetFightResultId() == 0) {
        turn = fightFloor_GetTurnCount(0);
        turn++;
        if (turn > UCHAR_MAX) {
            turn = UCHAR_MAX;
        }
        fightFloor_SetTurnCount(0, turn);
        fightFloor_SetFisstAttackRnd(0, HSD_Rand());
        wazaSequenceSysFreeAllWaza();
        fightMenuAllFightTrainerCloseStatusMenu(0);
        fightMenuAllFightOutPokemonCloseStatusMenu(0);
        fightMenuCloseMsg();
    }
}

static u8 _fightSeqTurnCheckSubFightOutPokemon(void *data, u16 index, void *arg)
{
    FightOutPokemon *pokemon = (FightOutPokemon *)data;

    if (fightOutPokemonCheckFightOut(pokemon) == 0) {
        return 1;
    }
    fightOutPokemonInitJoutaiDataId(pokemon, JOUTAI_FLINCH);
    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_SLEEP) == 1 && fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_CONTINUING_MOVE) == 1) {
        fightOutPokemonInitJoutaiKeep(pokemon);
    }
    return 1;
}

extern "C" void fightSeqClearOneTurnCount(u8 oneTurn) {
    fightFloorLoopValidFightOutPokemon(0, _fightSeqClearOneTurnCountSub, &oneTurn, 0);

    for (u16 i = 0; i < 2; i++) {
        FIGHT_SIDE *side = fightFloorGetValidFightSidePtr(0, i);

        if (side != 0) {
            fightSideInitJoutaiDataId(side, JOUTAI_FOLLOW_ME);
        }
    }
}

static u8 _fightSeqClearOneTurnCountSub(void *data, u16 index, void *arg)
{
    FightOutPokemon *pokemon = (FightOutPokemon *)data;
    u8 flag;
    u16 count;
    s8 num;
    s8 next;

    flag = *(u8 *)arg;
    if (flag == 1) {
        fightOutPokemonInitJoutaiDataId(pokemon, JOUTAI_GUARD);
        fightOutPokemonInitJoutaiDataId(pokemon, JOUTAI_ENDURE);
    } else {
        fightOutPokemonInitOneTurn(pokemon);
        fightOutPokemonInitJoutaiDataId(pokemon, JOUTAI_HELPING_HAND);
        fightOutPokemonInitJoutaiDataId(pokemon, JOUTAI_MAGIC_COAT);
        fightOutPokemonInitJoutaiDataId(pokemon, JOUTAI_SNATCH);
        count = fightOutPokemon_GetFightoutTurnCount(pokemon);
        if (count != 0) {
            fightOutPokemon_SetFightoutTurnCount(pokemon, count - 1);
        }
        if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_TIMED_NO_ACTION) == 1) {
            num = fightOutPokemonGetNowKaisuuJoutaiDataId(pokemon, JOUTAI_TIMED_NO_ACTION);
            if ((next = (s8)num + 1) >= fightOutPokemonGetKaisuuJoutaiDataId(pokemon, JOUTAI_TIMED_NO_ACTION)) {
                fightOutPokemonInitJoutaiDataId(pokemon, JOUTAI_TIMED_NO_ACTION);
            } else {
                fightOutPokemonSetNowKaisuuJoutaiDataId(pokemon, JOUTAI_TIMED_NO_ACTION, next);
            }
        }
    }
    if (fightOutPokemonIsJoutaiDataId(pokemon, JOUTAI_SUBSTITUTE) == 1 && fightOutPokemonGetJoutaiMigawariHp(pokemon) <= 0) {
        fightOutPokemonInitJoutaiDataId(pokemon, JOUTAI_SUBSTITUTE);
    }
    return 1;
}

extern "C" void fightSeqClearOneSelfTurnCount(void) {
    fightFloorLoopValidFightOutPokemon(0, _fightSeqClearOneSelfTurnCountSub, 0, 0);
}

static u8 _fightSeqClearOneSelfTurnCountSub(void *pokemon, u16 index, void *arg)
{
    fightOutPokemonInitOneSelfTurn((FightOutPokemon *)pokemon);
    return 1;
}
