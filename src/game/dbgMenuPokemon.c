#include <types.h>
#include <winSprite.h>
#include <dbgMenuPokemon.h>
#include <menu.h>
#include <menuDataBios.h>
#include <Pokemon.h>

void dbgMenuPokemonEditButton(tagWINDOW_WORK *window)
{
    Pokemon *pokemon;
    s32 *deltaPtr;
    s32 delta;
    s32 itemID;

    pokemon = (Pokemon *)window->mArgs[0];
    deltaPtr = (s32 *)window->mArgs[1];
    if (window == NULL) {
        return;
    }
    {
        const u16 keyRepeat = windowGetKeyInfo()->mKeyRepeat;
        const u16 keyOn = windowGetKeyInfo()->mKeyOn;

        if (keyRepeat & WINDOW_KEY_CANCEL) {
            window->mCursorIndex = POKEMON_EDIT_RESULT_CANCEL;
            window->mAccept = 1;
            return;
        }
        if (keyRepeat & WINDOW_KEY_ACCEPT) {
            window->mCursorIndex = POKEMON_EDIT_RESULT_CONFIRM;
            window->mAccept = 1;
            return;
        }
        if (pokemon == NULL) {
            window->mCursorIndex = POKEMON_EDIT_RESULT_CANCEL;
            window->mAccept = 1;
            return;
        }
        delta = 0;
        if ((keyRepeat & WINDOW_KEY_Y) && (keyOn & WINDOW_KEY_TRIGGER_L)
            && (keyOn & WINDOW_KEY_TRIGGER_R)) {
            delta = POKEMON_EDIT_STEP_FASTER;
        } else if ((keyRepeat & WINDOW_KEY_X) && (keyOn & WINDOW_KEY_TRIGGER_L)
                   && (keyOn & WINDOW_KEY_TRIGGER_R)) {
            delta = -POKEMON_EDIT_STEP_FASTER;
        } else if ((keyRepeat & WINDOW_KEY_Y) && (keyOn & WINDOW_KEY_TRIGGER_L)) {
            delta = POKEMON_EDIT_STEP_FAST;
        } else if ((keyRepeat & WINDOW_KEY_X) && (keyOn & WINDOW_KEY_TRIGGER_L)) {
            delta = -POKEMON_EDIT_STEP_FAST;
        } else if (keyRepeat & WINDOW_KEY_Y) {
            delta = POKEMON_EDIT_STEP;
        } else if (keyRepeat & WINDOW_KEY_X) {
            delta = -POKEMON_EDIT_STEP;
        } else if ((keyRepeat & WINDOW_KEY_Z) && (keyOn & WINDOW_KEY_TRIGGER_L)) {
            delta = POKEMON_EDIT_STEP_LIMIT;
        } else if (keyRepeat & WINDOW_KEY_Z) {
            delta = -POKEMON_EDIT_STEP_LIMIT;
        }
    }
    if (!pokemonCheckValid(pokemon)) {
        window->mCursor.y = 0;
        itemID = MENU_ITEM_DEBUG_POKEMON_EDIT_SPECIES;
    } else {
        menuDataBiosGetPtr(window->mMenuID);
        itemID = menuGetCursorItemID(window->mMenuID);
    }
    if (delta != 0) {
        if (deltaPtr != NULL) {
            *deltaPtr = delta;
        }
        window->mCursorIndex = itemID;
        window->mAccept = 1;
    }
}
