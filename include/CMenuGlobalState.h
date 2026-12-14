#ifndef C_MENU_GLOBAL_STATE_H
#define C_MENU_GLOBAL_STATE_H

#include <types.h>
#include <menuPokemonCursor.h>
#include <CState.h>

class CMenuGlobalState {
public:
    enum enumCallFrom {
        CALL_FROM_PC_BOX,
        CALL_FROM_RELIVE_HALL,
        CALL_FROM_HOLOGRAM,
        CALL_FROM_RELIVE_HALL_TUTORIAL
    };

    enum enumTransition {
        TRANSITION_DEFAULT,
        TRANSITION_PC_BOX_POKEMON,
        TRANSITION_RELIVE_HALL,
        TRANSITION_HOLOGRAM,
        TRANSITION_EXIT
    };

    void init();

    enumCallFrom mCallFrom;
    enumTransition mMode;
    enumTransition mResult;
    CMenuPokemonCursor mCursor;
    bool mTutorial;
    bool mExit;
    bool mCancelExit;
    CState mState;
};

#endif
