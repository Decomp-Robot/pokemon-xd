#ifndef MENU_POKEMON_CURSOR_H
#define MENU_POKEMON_CURSOR_H

#include <CAnt.h>
#include <PocketVec.h>
#include <Pokemon.h>
#include <types.h>

// Party-menu cursor: the pokemon it currently points at, the position
// table entry it sits on and the model state of both records.
class CMenuPokemonCursor {
public:
    enum AnimationState { ANIMATION_NONE, ANIMATION_EXCHANGE, ANIMATION_REMOVE, ANIMATION_MOVE };

    static PocketVec<short> defaultPositionTbl;
    void init();
    void draw();
    bool isCatchPokemon();
    void deletePokemon();
    void setAnimationOff();
    void setDraw(bool draw) { mDraw = draw; }
    void setAnimationState(AnimationState state) { mAnimationState = state; }
    void setAnimationTime(float time) { mAnimationTime = time; }
    void setBeforAnt(CAnt &ant);
    void setPokemon(Pokemon *pokemon);
    void setPositionTableDummy();
    void setPositionIndex(long index);
    long getPositionIndex() const { return mPositionIndex; }
    void setPositionTable(PocketVec<short> *table, long index);
    PocketVec<short> getPositionEntry() const { return mPositionTable[mPositionIndex]; }
    void setPosition(PocketVec<short> position) {
        mPositionX = position.x;
        mPositionY = position.y;
    }
    bool getHighlight() const { return mHighlight; }
    void setHighlight(bool highlight) { mHighlight = highlight; }
    Pokemon *getPokemonPointer() {
        if (mPokemon.checkValid()) {
            return &mPokemon;
        }
        return NULL;
    }
    CAnt *getAntPointer() { return &mAnt; }
    CAnt *getBeforAnt() { return &mBeforAnt; }

private:
    bool mDraw;
    AnimationState mAnimationState;
    float mAnimationTime;
    long mPositionIndex;                   // current table index
    long mPrevPositionIndex;               // index before the switch
    s16 mPositionX;                        // snapped cursor x
    s16 mPositionY;                        // snapped cursor y
    PocketVec<short> *mPositionTable;
    float mCursorTime;
    Pokemon mPokemon;                      // the pokemon the cursor holds
    CAnt mAnt;                             // its model
    CAnt mBeforAnt;                        // model kept before the switch
    bool mHighlight;
};

#endif
