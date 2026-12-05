#include <types.h>
#include <fightOutPokemon.h>
#include <pokemonDB.h>

void FightOutPokemon::setComboFuncId(u8 comboFuncId)
{
    fightOutPokemon_SetComboFuncId(this, comboFuncId);
}

u8 FightOutPokemon::getComboFuncId()
{
    return fightOutPokemon_GetComboFuncId(this);
}

FightPokemon *FightOutPokemon::getFightPokemonPtr()
{
    return fightOutPokemon_GetFightPokemonPtr(this);
}
