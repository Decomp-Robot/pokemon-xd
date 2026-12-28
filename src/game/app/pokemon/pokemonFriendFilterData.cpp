#include <pokemonBios.h>

// Friendship change values indexed by friendship filter id.
PokemonFriendFilterData pokemon_friend_filter_data[] = {
    // POKEMON_FRIEND_FILTER_LEVEL_UP
    {{5, 3, 2}},
    // POKEMON_FRIEND_FILTER_UNK1
    {{5, 3, 2}},
    // POKEMON_FRIEND_FILTER_UNK2
    {{1, 1, 0}},
    // POKEMON_FRIEND_FILTER_ENTER_FIGHT
    {{3, 2, 1}},
    // POKEMON_FRIEND_FILTER_LEARN_MOVE
    {{1, 1, 0}},
    // POKEMON_FRIEND_FILTER_WALK
    {{1, 1, 1}},
    // POKEMON_FRIEND_FILTER_FAINT_IN_FIGHT
    {{-1, -1, -1}},
    // POKEMON_FRIEND_FILTER_FAINT_FROM_POISON
    {{-5, -5, -10}},
    // POKEMON_FRIEND_FILTER_FAINT_LEVEL_GAP
    {{-5, -5, -10}}
};

u32 pokemon_friend_filter_data_number = sizeof(pokemon_friend_filter_data) / sizeof(pokemon_friend_filter_data[0]);
