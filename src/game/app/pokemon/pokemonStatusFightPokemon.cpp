#include <types.h>
#include <Pokemon.h>
#include <fightPokemonRecord.h>
#include <pokemonDB.h>

Pokemon *FightPokemon::getPokemonBuffPtr()
{
    return fightPokemon_GetPokemonBuffPtr(this);
}
