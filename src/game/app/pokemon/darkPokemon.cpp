#include <darkPokemon.h>
#include <deck.h>
#include <floorManager.h>
#include <savedata.h>

class darkpokemonIterateListener {
public:
    virtual bool exec(u32 darkID, DeckDarkPokemon *deckPokemon, DarkPokemon *pokemon) = 0;
};

static const u32 DARK_POKEMON_MAX = 128;
static const u8 DARK_POKEMON_PARTY_INDEX_MAX = 6;
static const float DARK_POKEMON_POINT_MAX = 65535.0f;

DarkPokemon *darkPokemonGetDarkPokemon(u32 darkID)
{
    DarkPokemon *pokemon = (DarkPokemon *)savedataGetStatus(0, SAVE_DATA_DARK_POKEMON);
    return darkID < DARK_POKEMON_MAX ? &pokemon[darkID] : 0;
}

void DarkPokemon::setDarkPoint(float point)
{
    s32 value = point;

    mDarkPoint = value < DARK_POKEMON_POINT_MAX ? value : DARK_POKEMON_POINT_MAX;
}

float DarkPokemon::getDarkPoint() const
{
    return mDarkPoint;
}

void DarkPokemon::setPlace(darkPokemonWhere where, u8 index)
{
    mPlace = where;
    mPlaceIndex = 0;

    if (where == DARK_POKEMON_WHERE_PARTY) {
        if (index <= DARK_POKEMON_PARTY_INDEX_MAX) {
            mPlaceIndex = index;
        }
    } else if (where == DARK_POKEMON_WHERE_PCBOX) {
        mPlaceIndex = index;
    } else if (where == DARK_POKEMON_WHERE_RELIVE_HALL) {
        mPlaceIndex = index;
    }
}

void darkpokemonValInit(void *save)
{
    deckInitDarkPokemon((DarkPokemon *)savedataGetStatus(0, SAVE_DATA_DARK_POKEMON));
}

bool darkpokemonScenarioPokemonIterate(darkpokemonIterateListener *listener)
{
    if (listener == 0) {
        return false;
    }

    for (u32 darkID = 0; darkID < deckGetDarkPokemonSize(); darkID++) {
        DeckDarkPokemon *deckPokemon = deckGetDeckDarkPokemon(darkID);
        DarkPokemon *pokemon = darkPokemonGetDarkPokemon(darkID);

        if (deckPokemon != 0 && pokemon != 0 && deckPokemon->isScenarioPokemon()) {
            if (!listener->exec(darkID, deckPokemon, pokemon)) {
                return false;
            }
        }
    }
    return true;
}

u32 darkPokemonGetMeetNum(void)
{
    class openDarkPokeInfo : public darkpokemonIterateListener {
    public:
        openDarkPokeInfo() : count(0) {}

        virtual bool exec(u32 darkID, DeckDarkPokemon *deckPokemon, DarkPokemon *pokemon)
        {
            if (pokemon->getStatus() > DARK_POKEMON_STATUS_NONE) {
                count++;
            }
            return true;
        }

        u32 count;
    } listener;

    darkpokemonScenarioPokemonIterate(&listener);
    return listener.count;
}

u32 darkPokemonGetSnatchSuccessNum(void)
{
    class openDarkPokeInfo : public darkpokemonIterateListener {
    public:
        openDarkPokeInfo() : count(0) {}

        virtual bool exec(u32 darkID, DeckDarkPokemon *deckPokemon, DarkPokemon *pokemon)
        {
            if (pokemon->isSnach()) {
                count++;
            }
            return true;
        }

        u32 count;
    } listener;

    darkpokemonScenarioPokemonIterate(&listener);
    return listener.count;
}

s32 darkPokemonGetReliveNum(void)
{
    class openDarkPokeInfo : public darkpokemonIterateListener {
    public:
        openDarkPokeInfo() : count(0) {}

        virtual bool exec(u32 darkID, DeckDarkPokemon *deckPokemon, DarkPokemon *pokemon)
        {
            if (pokemon->isRelive()) {
                count++;
            }
            return true;
        }

        s32 count;
    } listener;

    darkpokemonScenarioPokemonIterate(&listener);
    return listener.count;
}

u8 darkpokemonCheckUnderTaker(void)
{
    class openDarkPokeInfo : public darkpokemonIterateListener {
    public:
        openDarkPokeInfo() : count(0) {}

        virtual bool exec(u32 darkID, DeckDarkPokemon *deckPokemon, DarkPokemon *pokemon)
        {
            if (pokemon->getStatus() == DARK_POKEMON_STATUS_UNKNOWN && !pokemon->isSnach() &&
                deckPokemon->getWorth() &&
                pokemon->getCatchFloorId() != FLOOR_ID_DARK_POKEMON_CAPTURE) {
                count++;
            }
            return true;
        }

        u32 count;
    } listener;

    darkpokemonScenarioPokemonIterate(&listener);
    return listener.count != 0;
}
