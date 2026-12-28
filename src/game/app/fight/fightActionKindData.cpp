#include <fightAction.h>

FIGHT_KIND_DATA fight_action_kind_data[] = {
    // FIGHT_ACTION_KIND_END
    { FIGHT_ACTION_PRI_UNRANKED, fightActionFlowNullFunc, fightActionDispNullFunc },
    // FIGHT_ACTION_KIND_KAIJOU
    { FIGHT_ACTION_PRI_UNRANKED, fightActionFlowKaijou, fightActionDispKaijou },
    // FIGHT_ACTION_KIND_KAISI_PRE
    { FIGHT_ACTION_PRI_UNRANKED, fightActionFlowKaisiPre, fightActionDispKaisiPre },
    // FIGHT_ACTION_KIND_KAISI_NYUUJOU_TRAINER
    { FIGHT_ACTION_PRI_UNRANKED, fightActionFlowKaisiNyuujouTrainer, fightActionDispKaisiNyuujouTrainer },
    // FIGHT_ACTION_KIND_KAISI_NYUUJOU_POKEMON
    { FIGHT_ACTION_PRI_UNRANKED, fightActionFlowKaisiNyuujouPokemon, fightActionDispKaisiNyuujouPokemon },
    // FIGHT_ACTION_KIND_KAISI_POST
    { FIGHT_ACTION_PRI_UNRANKED, fightActionFlowKaisiPost, fightActionDispKaisiPost },
    // FIGHT_ACTION_KIND_TENKOU_INIT
    { FIGHT_ACTION_PRI_UNRANKED, fightActionFlowTenkouInit, fightActionDispTenkouInit },
    // FIGHT_ACTION_KIND_ALL_FIGHT_TRAINER_SELECT_FIGHT_ACTION
    { FIGHT_ACTION_PRI_UNRANKED, fightActionFlowAllFightTrainerSelectFightAction,
      fightActionDispAllFightTrainerSelectFightAction },
    // FIGHT_ACTION_KIND_FIGHT_NIGERU
    { FIGHT_ACTION_PRI_NIGERU, fightActionFlowFightNigeru, fightActionDispFightNigeru },
    // FIGHT_ACTION_KIND_FIGHT_OUT_POKEMON_IREKAE
    { FIGHT_ACTION_PRI_IREKAE, fightActionFlowFightOutPokemonIrekae, fightActionDispFightOutPokemonIrekae },
    // FIGHT_ACTION_KIND_FIGHT_TRAINER_CALL
    { FIGHT_ACTION_PRI_TRAINER_CALL, fightActionFlowFightTrainerCall, fightActionDispFightTrainerCall },
    // FIGHT_ACTION_KIND_ALL_FIGHT_OUT_POKEMON_DO_FIGHT_ACTION
    { FIGHT_ACTION_PRI_UNRANKED, fightActionFlowAllFightOutPokemonDoFightAction,
      fightActionDispAllFightOutPokemonDoFightAction },
    // FIGHT_ACTION_KIND_FOCUS_PUNCH_PREPARE
    { FIGHT_ACTION_PRI_UNRANKED, fightActionFlowWazaKiaipantiPre, fightActionDispWazaKiaipantiPre },
    // FIGHT_ACTION_KIND_ONE_TURN_POST
    { FIGHT_ACTION_PRI_UNRANKED, fightActionFlowOneTurnPost, fightActionDispOneTurnPost },
    // FIGHT_ACTION_KIND_SYUURYOU_PRE
    { FIGHT_ACTION_PRI_UNRANKED, fightActionFlowSyuuryouPre, fightActionDispSyuuryouPre },
    // FIGHT_ACTION_KIND_SYUURYOU
    { FIGHT_ACTION_PRI_UNRANKED, fightActionFlowSyuuryou, fightActionDispSyuuryou },
    // FIGHT_ACTION_KIND_SYUURYOU_POST
    { FIGHT_ACTION_PRI_UNRANKED, fightActionFlowSyuuryouPost, fightActionDispSyuuryouPost },
    // FIGHT_ACTION_KIND_HEIJOU
    { FIGHT_ACTION_PRI_UNRANKED, fightActionFlowHeijou, fightActionDispHeijou },
    // FIGHT_ACTION_KIND_FIGHT_TRAINER_USE_ITEM
    { FIGHT_ACTION_PRI_TRAINER_USE_ITEM, fightActionFlowFightTrainerUseItem, fightActionDispFightTrainerUseItem },
    // FIGHT_ACTION_KIND_FIGHT_OUT_POKEMON_WAZA
    { FIGHT_ACTION_PRI_WAZA, fightActionFlowFightOutPokemonOutWaza, fightActionDispFightOutPokemonOutWaza },
};

u32 fight_action_kind_data_number = sizeof(fight_action_kind_data) / sizeof(fight_action_kind_data[0]);
