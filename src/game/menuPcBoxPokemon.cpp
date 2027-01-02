#include <CMenuGlobalState.h>
#include <CMetaMenu.h>
#include <GSgfxVideo.h>
#include <GSmem.h>
#include <GSmsg.h>
#include <GSprim.h>
#include <GSres.h>
#include <GSfsys.h>
#include <GSthread.h>
#include <fsysGroupIds.h>
#include <menu.h>
#include <menuIds.h>
#include <menuNameEntry.h>
#include <window.h>
#include <Pokemon.h>
#include <PokemonData.h>
#include <app/pcbox/pcbox.h>
#include <darkPokemon.h>
#include <hero.h>
#include <itemData.h>
#include <menuModel.h>
#include <menuPcBoxPokemon.h>
#include <menuPocketTool.h>
#include <menuPokemonCursor.h>
#include <menuPokemonMessages.h>
#include <messageIds.h>
#include <menuPokemonStatus.h>
#include <menuPtSpriteWork.h>
#include <menuReliveHall.h>
#include <menuReliveMeter.h>
#include <menuSub.h>
#include <msgctrl.h>
#include <new.h>
#include <pokecolo.h>
#include <pokemonDataBios.h>
#include <soundIds.h>
#include <savedata.h>
#include <sprite.h>
#include <string.h>
#include <winSprite.h>
#include <zokusei.h>

extern "C" long menuMetaDefaults[] = {
    SOUND_SE_UI_TICK,    // cursor
    SOUND_SE_PC_CONFIRM, // WINDOW_INFO_DECIDE_SE
    SOUND_SE_PC_CANCEL,  // cancel
    SOUND_SE_MENU_OPEN,  // open
    SOUND_SE_MENU_CLOSE  // close
};

namespace {
class CMenuPokemonLeave;
}

CMenuPokemonLeave *_lastViewBox;

namespace {

static const int UseSelectedPcBox = -1;

class CMenuPokemonLeave : public CMetaMenu {
public:
    void main(CMenuGlobalState &state);
    virtual void drawAll();
    virtual bool isAnimationStateNone();
    Pokemon *pokemonStatusMenuCallback(Pokemon *pokemon, MENU_POKEMON_CB_TYPE type);
    void depositMenuDraw(long windowID);
    void markingMenuItemCallBack(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);

private:
    enum PokemonArea {
        PokemonAreaNone = 0,
        PokemonAreaCursor = 1,
        PokemonAreaParty = 2,
        PokemonAreaBox = 3
    };
public:
    enum CursorPosition {
        BoxNamePosition,
        OpenPartyPosition,
        ExitPosition,
        ClosePartyPosition,
        PartyPositionFirst,
        PartyLeftPositionLast,
        PartyRightPositionFirst,
        PartyPositionLast = PartyPositionFirst + HERO_PARTY_POKEMON_COUNT - 1,
        BoxPositionFirst
    };
    enum AnimationState {
        ANIMATION_NONE,
        ANIMATION_CURSOR_REMOVED,
        ANIMATION_CURSOR_MOVE,
        ANIMATION_PARTY_OPEN,
        ANIMATION_PARTY_CLOSE,
        ANIMATION_BOX_SCROLL,
        ANIMATION_CURSOR_EXCHANGE,
        ANIMATION_CURSOR_REMOVE,
        ANIMATION_PARTY_INSERT,
        ANIMATION_PARTY_SHIFT
    };
    enum MenuState {
        MENU_STATE_NONE,
        MENU_STATE_INIT,
        MENU_STATE_SELECT,
        MENU_STATE_OPEN_PARTY,
        MENU_STATE_CLOSE_PARTY,
        MENU_STATE_BOX_NAME,
        MENU_STATE_CHANGE_NAME,
        MENU_STATE_ACTION,
        MENU_STATE_INFO,
        MENU_STATE_DEPOSIT,
        MENU_STATE_MARKING,
        MENU_STATE_CONFIRM_RELEASE,
        MENU_STATE_RELEASE,
        MENU_STATE_WITHDRAW,
        MENU_STATE_STATUS,
        MENU_STATE_CANNOT_EXIT,
        MENU_STATE_CONFIRM_EXIT,
        MENU_STATE_EXIT,
        MENU_STATE_RETURN
    };

private:
    void rememberCursorPosition(long position);
    void stateMainProc();
    void stateBoxNameChangeExecProc();
    void stateStatusProc();
    void stateMarkingProc();
    void stateDepositToPcBoxProc();
    void infoMessageDisplay(unsigned long messageID);
    void actionExecByMsgID(unsigned long messageID);
    bool confirmWindow(unsigned long messageID, long cursor);
    void stateActionMenuMainProc();
    void directActionExec();
    void loop();
    void menuModelTerm();
    void menuModelInit();
    void init(CMenuGlobalState &state);
    void resetViewAntAll();
    void drawTemochiArea();
    void drawBoxArea(int box, float slide);
    void drawStatusArea();
    void animationStateUpdate();
    bool animationProcessButtonInterrupt(const tagWINDOW_KEY *keys);
    void waitAnimationStateEnd();
    void boxScroll(bool left);
    bool cursorMoveWhenInPcBoxR(long &position);
    bool cursorMoveWhenInPcBoxL(long &position);
    void cursorMoveLeft(long &position);
    void cursorMoveRight(long &position);
    bool cursorMoveDown(long &position);
    bool cursorMoveUp(long &position);

    void boxNameDraw(int box, long windowID, unsigned long itemID);
    PocketVec<short> getPcBoxSlotPosition(int slot);
    PocketVec<short> getTemochiSlotPosition(int slot);

    void setAnimationState(AnimationState state) {
        setAnimationState(state, mBoxAnimation.mWork);
    }

    void setAnimationState(AnimationState state, long *work) {
        mBoxAnimation.mNext = state;
        memset(work, 0, sizeof(mBoxAnimation.mWork));
    }

    CAnt *currentAntGetPointer();
    void currentPokemonDel(bool release);
    Pokemon *getStatusAndModelDisplayPokemonGetPointer();
    void resetStatusAndModelDisplayPokemon();
    void setStatusAndModelDisplayPokemon(Pokemon *pokemon);
    Pokemon *currentPokemonGetPointer();
    PokemonArea currentPokemonGetArea();
    void cursorUnderPokemonSet(Pokemon *pokemon, bool replace);
    void cursorUnderPokemonDel();
    Pokemon *cursorUnderPokemonGetPointer();
    CAnt *cursorUnderPokemonGetAntPointer();
    int pcBoxUsedQuantity(int box);
    int pcBoxEmptyQuantity(int box);
    void pcBoxPokemonSet(Pokemon *pokemon, int index);
    bool pcBoxPokemonAdd(Pokemon *pokemon, int box);
    void pcBoxPokemonDel(int index);
    Pokemon *pcBoxPokemonGetPointer(int box, int index);
    Pokemon *pcBoxPokemonGetPointer(int index);

    int searchTemochiPokemonBlankSlot();
    bool temochiPokemonIsFull();
    bool temochiPokemonAddAble();
    int temochiPokemonQuantity();
    int temochiPokemonLiveQuantity(bool skipCursorSlot);
    void temochiPokemonDelShift(int index);
    void temochiPokemonDel(int index);
    void temochiPokemonSet(Pokemon *pokemon, int index);
    bool temochiPokemonAdd(Pokemon *pokemon);
    int temochiPokemonGetFreePosition();
    Pokemon *temochiPokemonGetPointer(int index);
    bool pokemonPcBoxMarkGetIndex(Pokemon *pokemon, int index);
    u8 currentPokemonPcBoxMarkGet();
    void currentPokemonPcBoxMarkSet(u8 mark);

    long mReserved;
    CState mBoxAnimation;
    int mSelectedBox;
    int mPreviousBox;
    int mDepositBox;
    CAnt mBoxAnt[PCBOX::PokemonBoxCount][PCBOX::PokemonPerBox];
    struct PartyPanel {
        int mOffsetY;
        bool mOpen;
        CAnt mAnt[HERO_PARTY_POKEMON_COUNT];
    };

    PartyPanel mParty;
    u8 mPendingMarks;
    float mBoxScrollProgress;
    CInfoWindow mBoxInfo;
    MENU_MODEL mStatusModel;
    bool mStatusModelLoadRequested;
    Pokemon mDisplayPokemon;
    bool mUseDisplayPokemon;
    bool mHideStatusAndModel;
    long mLastBoxColumn;
    long mLastLeftPartyPosition;
    long mLastRightPartyPosition;
    long mSavedCursorPosition;
    CMenuPokemonCursor *mCursor;
    int mBoxOriginX;
    int mBoxOriginY;
    PocketVec<short> mCursorPositions[BoxPositionFirst + PCBOX::PokemonPerBox];
    long mReservedEnd;
};

CMenuPokemonLeave *pMenuPokemonLeave;

void thisExec(CMenuGlobalState &state);
Pokemon *_cbMenuPokemonStatus(Pokemon *pokemon, MENU_POKEMON_CB_TYPE type, long param);
void _depositMenuDrawHook(CMetaMenu *menu, long windowID);
void thisFree();
void thisNew();

inline void initButtonPositions(PocketVec<short> *positions) {
    static PocketVec<short> defaultCursorPositions[] = {
        {356, 58},  // BoxNamePosition
        {271, 428}, // OpenPartyPosition
        {510, 428}, // ExitPosition
        {354, 429}  // ClosePartyPosition
    };
    memcpy(positions, defaultCursorPositions, sizeof(defaultCursorPositions));
}

inline CMenuPokemonLeave::MenuState getButtonState(long position) {
    static CMenuPokemonLeave::MenuState buttonStates[] = {
        CMenuPokemonLeave::MENU_STATE_BOX_NAME,     // BoxNamePosition
        CMenuPokemonLeave::MENU_STATE_OPEN_PARTY,   // OpenPartyPosition
        CMenuPokemonLeave::MENU_STATE_CONFIRM_EXIT, // ExitPosition
        CMenuPokemonLeave::MENU_STATE_CLOSE_PARTY   // ClosePartyPosition
    };
    return buttonStates[position];
}

static const int PartyPanelTravel = MENU_CANVAS_HEIGHT;
static const int PcBoxMarkCount = 4;

enum PcBoxInfoWork {
    PC_BOX_INFO_MESSAGE,
    PC_BOX_INFO_NEXT_STATE
};

enum PcBoxNameRow {
    PC_BOX_NAME_CHANGE,
    PC_BOX_NAME_KEEP,
    PC_BOX_NAME_ROW_COUNT
};

enum PcBoxActionRow {
    PC_BOX_ACTION_PRIMARY,
    PC_BOX_ACTION_STATUS,
    PC_BOX_ACTION_TRANSFER,
    PC_BOX_ACTION_MARKING,
    PC_BOX_ACTION_RELEASE,
    PC_BOX_ACTION_CANCEL,
    PC_BOX_ACTION_ROW_COUNT
};

enum PcBoxConfirmRow {
    PC_BOX_CONFIRM_YES,
    PC_BOX_CONFIRM_NO,
    PC_BOX_CONFIRM_ROW_COUNT
};

static const int BoxNameMenuX = 492;
static const int BoxNameMenuY = 262;
static const int ActionMenuX = 454;
static const int ActionMenuY = 138;
static const int ConfirmMenuX = 509;
static const int ConfirmMenuY = 262;

static const float WithdrawalPauseSeconds = 0.1f;
static const float CursorMoveSeconds = 0.1f;
static const float PartyPanelSeconds = 0.25f;
static const float BoxScrollSeconds = 0.5f;
static const float CursorExchangeSeconds = 0.25f;
static const float CursorRemoveSeconds = 0.5f;
static const float PartyInsertSeconds = 0.2f;
static const float PartyShiftSeconds = 0.2f;

enum PcBoxMarkingRow {
    PC_BOX_MARKING_ROW_NONE = -1,
    PC_BOX_MARKING_ROW_MARK0,
    PC_BOX_MARKING_ROW_MARK1,
    PC_BOX_MARKING_ROW_MARK2,
    PC_BOX_MARKING_ROW_MARK3,
    PC_BOX_MARKING_ROW_DECIDE,
    PC_BOX_MARKING_ROW_CANCEL
};
static const int BoxClipX = 218;
static const int BoxClipY = 0;
static const int BoxClipWidth = MENU_CANVAS_WIDTH - BoxClipX;
static const int BoxClipHeight = 406;
static const int LevelNumberInset = 36;
static const int BoxColumnCount = 6;
static const int PcBoxCellSize = 64;
static const int PartySlotItemStride = 4;

inline void requestState(CState &state, long next)
{
    state.mNext = next;
    memset(state.mWork, 0, sizeof(state.mWork));
}

inline void CMenuPokemonLeave::rememberCursorPosition(long position)
{
    if (position >= BoxPositionFirst) {
        mLastBoxColumn = (position - BoxPositionFirst) % BoxColumnCount;
    } else if (position >= PartyPositionFirst && position <= PartyLeftPositionLast) {
        mLastLeftPartyPosition = position;
    } else if (position >= PartyRightPositionFirst && position <= PartyPositionLast) {
        mLastRightPartyPosition = position;
    }
}

} // namespace

extern "C" long menuPcBoxPokemonGetCurrentBox() {
    PCStorageRecord *storage = static_cast<PCStorageRecord *>(savedataGetStatus(NULL, SAVE_DATA_PCBOX));
    return storage->selectedBox;
}

extern "C" void menuPcBoxPokemonSetCurrentBox(long box) {
    PCStorageRecord *storage = static_cast<PCStorageRecord *>(savedataGetStatus(NULL, SAVE_DATA_PCBOX));
    storage->selectedBox = box;
}

namespace {

PocketVec<short> CMenuPokemonLeave::getTemochiSlotPosition(int slot) {
    tagMENU_ITEM_DATA *item =
        menuPtItemGetByMenuIdAndItemId(MENU_ID_PC_BOX_PARTY, MX_ITEM_PC_BOX_PARTY_SLOT, slot * PartySlotItemStride);
    PocketVec<short> position;
    position.x = item->mX + item->mWidth;
    position.y = item->mY + item->mHeight;
    return position;
}

PocketVec<short> CMenuPokemonLeave::getPcBoxSlotPosition(int slot) {
    PocketVec<short> position;
    position.x = mBoxOriginX + slot % BoxColumnCount * PcBoxCellSize + PcBoxCellSize / 2;
    position.y = mBoxOriginY + slot / BoxColumnCount * PcBoxCellSize + PcBoxCellSize / 2;
    return position;
}

void CMenuPokemonLeave::init(CMenuGlobalState &state) {
    CMetaMenu::init(menuMetaDefaults);
    mBoxAnimation.init();
    mSelectedBox = menuPcBoxPokemonGetCurrentBox();
    mPreviousBox = 0;
    mDepositBox = 0;
    memset(mBoxAnt, 0, sizeof(mBoxAnt));
    memset(&mParty, 0, sizeof(mParty));
    mParty.mOffsetY = PartyPanelTravel;
    mParty.mOpen = false;
    mPendingMarks = 0;
    mBoxScrollProgress = 0.0f;
    memset(&mStatusModel, 0, sizeof(mStatusModel));
    mStatusModelLoadRequested = false;
    pokemonInit(&mDisplayPokemon);
    mUseDisplayPokemon = false;
    if (state.mTutorial) {
        mTutorialInput = true;
    }
    mLastBoxColumn = 0;
    mLastLeftPartyPosition = PartyPositionFirst;
    mLastRightPartyPosition = PartyRightPositionFirst;
    mSavedCursorPosition = BoxPositionFirst;

    tagMENU_ITEM_DATA *origin = menuItemBiosGetPtr(MENU_ID_PC_BOX_CONTENTS, MX_ITEM_PC_BOX_GRID_ORIGIN);
    mBoxOriginX = origin->mX;
    mBoxOriginY = origin->mY;

    initButtonPositions(mCursorPositions);
    for (int i = 0; i < HERO_PARTY_POKEMON_COUNT; i++) {
        mCursorPositions[PartyPositionFirst + i] = getTemochiSlotPosition(i);
    }
    for (int i = 0; i < PCBOX::PokemonPerBox; i++) {
        mCursorPositions[BoxPositionFirst + i] = getPcBoxSlotPosition(i);
    }

    mGlobalState = &state;
    mCursor = &mGlobalState->mCursor;
    mCursor->setPositionTable(mCursorPositions, BoxPositionFirst);
    resetViewAntAll();
    static long localWindowTable[] = {
        MENU_ID_PC_BOX_BACKGROUND, MENU_ID_PC_BOX_CONTENTS, MENU_ID_PC_BOX_STATUS,
        MENU_ID_PC_BOX_PARTY, MENU_ID_PC_BOX_PARTY_CONTROLS, MENU_ID_PC_BOX_INFO,
        MENU_ID_PC_BOX_ACTION, MENU_ID_PC_BOX_DEPOSIT, MENU_ID_TUTORIAL_TALK, MENU_ID_EMPTY_MENU
    };
    localWindowSetTable(localWindowTable);
    localWindowCreateAll();
    mBoxInfo.init(MENU_ID_PC_BOX_INFO, MX_ITEM_PC_BOX_INFO_TEXT);
    mTutorialInfo.initTutorialTalk();
    menuPtSpriteWorkGetByItemID(MENU_ID_PC_BOX_STATUS, MX_ITEM_PC_BOX_STATUS_MODEL, 0);
    menuModelInit();
}

void CMenuPokemonLeave::menuModelInit() {
    if (mStatusModelLoadRequested) {
        menuModelCheck(&mStatusModel, true);
    }
    tagSPRITE_WORK *sprite =
        menuPtSpriteWorkGetByItemID(MENU_ID_PC_BOX_STATUS, MX_ITEM_PC_BOX_STATUS_MODEL, 0);
    ::menuModelInit(&mStatusModel, sprite->mWidth, sprite->mHeight);
    menuModelSetSize(&mStatusModel, sprite->mX, sprite->mY, sprite->mWidth, sprite->mHeight);
}

void CMenuPokemonLeave::menuModelTerm() {
    if (mStatusModelLoadRequested) {
        menuModelCheck(&mStatusModel, true);
    }
    ::menuModelTerm(&mStatusModel);
    mStatusModelLoadRequested = false;
    memset(&mStatusModel, 0, sizeof(mStatusModel));
}

void CMenuPokemonLeave::main(CMenuGlobalState &state) {
    init(state);
    if (mGlobalState->mMode == CMenuGlobalState::TRANSITION_RELIVE_HALL) {
        alphaFadeInKick();
        setAnimationState(ANIMATION_CURSOR_MOVE);
    } else {
        systemFadeInKick();
    }
    loop();
    menuModelTerm();
    localWindowDeleteAll();
    mCursor->setPositionTableDummy();
    menuPcBoxPokemonSetCurrentBox(mSelectedBox);
    CAnt::allRequestCancel();
    CAnt::waitEndOfReading();
}

void CMenuPokemonLeave::loop() {
    u16 nickname[POKEMON_NAME_CAPACITY];
    long *animationWork;
    unsigned long nicknameValue;
    long *work = mState.mWork;

    setState(MENU_STATE_INIT, work);
    animationWork = mBoxAnimation.mWork;
    nicknameValue = reinterpret_cast<unsigned long>(nickname);

    while (true) {
        mState.update();

        switch (mState.mCurrent) {
        case MENU_STATE_INIT:
            setState(MENU_STATE_SELECT, work);
            break;
        case MENU_STATE_SELECT:
            stateMainProc();
            break;
        case MENU_STATE_OPEN_PARTY: {
            Pokemon *pokemon = currentPokemonGetPointer();
            setStatusAndModelDisplayPokemon(pokemon);
            menuPtPlaySe(SOUND_SE_MENU_OPEN);
            mParty.mOpen = true;
            setAnimationState(ANIMATION_PARTY_OPEN, animationWork);
            const int slot = temochiPokemonGetFreePosition();
            long position;
            if (mCursor->isCatchPokemon()) {
                if (slot == HERO_PARTY_POKEMON_COUNT) {
                    position = PartyPositionLast;
                } else {
                    position = PartyPositionFirst + slot;
                }
            } else {
                position = PartyPositionFirst;
            }
            mCursor->setPositionIndex(position);
            setState(MENU_STATE_SELECT, work);
            break;
        }
        case MENU_STATE_CLOSE_PARTY: {
            Pokemon *pokemon = currentPokemonGetPointer();
            setStatusAndModelDisplayPokemon(pokemon);
            menuPtPlaySe(SOUND_SE_MENU_CLOSE);
            mParty.mOpen = false;
            setAnimationState(ANIMATION_PARTY_CLOSE, animationWork);
            mCursor->setPositionIndex(BoxPositionFirst);
            setState(MENU_STATE_SELECT, work);
            break;
        }
        case MENU_STATE_BOX_NAME: {
            menuPtPlaySe(SOUND_SE_MENU_OPEN);
            unsigned long messages[PC_BOX_NAME_ROW_COUNT];
            messages[PC_BOX_NAME_CHANGE] = MSG_PCBOX_CHANGE_NAME;
            messages[PC_BOX_NAME_KEEP] = MSG_PCBOX_KEEP_NAME;
            mBoxInfo.open(MSG_PCBOX_NAME_PROMPT, false);
            mBoxInfo.setMsgCtrlValue(MSGCTRL_VALUE_MESSAGE_STRING,
                                     reinterpret_cast<unsigned long>(PCBOX::getPointer()->getPokemonBoxName(mSelectedBox)));
            const long choice = actionMenu(messages, PC_BOX_NAME_ROW_COUNT, BoxNameMenuX, BoxNameMenuY, PC_BOX_NAME_CHANGE);
            mBoxInfo.close();
            if (choice == PC_BOX_NAME_CHANGE) {
                setState(MENU_STATE_CHANGE_NAME, work);
            } else {
                setState(MENU_STATE_SELECT, work);
            }
            break;
        }
        case MENU_STATE_CHANGE_NAME:
            stateBoxNameChangeExecProc();
            setState(MENU_STATE_SELECT, work);
            break;
        case MENU_STATE_ACTION:
            if (mCursor->getHighlight()) {
                directActionExec();
            } else {
                stateActionMenuMainProc();
            }
            break;
        case MENU_STATE_INFO: {
            menuPtPlaySe(SOUND_SE_MENU_ERROR);
            infoMessageDisplay(mState.mPreviousWork[PC_BOX_INFO_MESSAGE]);
            const unsigned long nextState = mState.mPreviousWork[PC_BOX_INFO_NEXT_STATE];
            if (nextState != MENU_STATE_NONE) {
                setState(nextState, work);
            } else {
                setState(MENU_STATE_SELECT, work);
            }
            break;
        }
        case MENU_STATE_DEPOSIT:
            stateDepositToPcBoxProc();
            break;
        case MENU_STATE_MARKING:
            stateMarkingProc();
            setState(MENU_STATE_SELECT, work);
            break;
        case MENU_STATE_CONFIRM_RELEASE:
            if (currentPokemonGetArea() == PokemonAreaParty && temochiPokemonLiveQuantity(true) <= 0) {
                setState(MENU_STATE_INFO, work);
                mState.mWork[PC_BOX_INFO_MESSAGE] = MSG_PCBOX_LAST_POKEMON;
            } else if (currentPokemonGetPointer()->isDarkPokemon()) {
                setState(MENU_STATE_INFO, work);
                mState.mWork[PC_BOX_INFO_MESSAGE] = MSG_PCBOX_CANNOT_RELEASE_SHADOW;
            } else if (!confirmWindow(MSG_PCBOX_RELEASE_PROMPT, PC_BOX_CONFIRM_NO)) {
                setState(MENU_STATE_SELECT, work);
            } else {
                setState(MENU_STATE_RELEASE, work);
            }
            break;
        case MENU_STATE_RELEASE: {
            Pokemon *pokemon = currentPokemonGetPointer();
            setStatusAndModelDisplayPokemon(pokemon);

            GScharCpy(nickname, pokemon->getNicknamePtr());
            const PokemonArea area = currentPokemonGetArea();
            CAnt ant = *currentAntGetPointer();
            currentPokemonDel(true);
            mCursor->setBeforAnt(ant);
            if (area != PokemonAreaCursor) {
                cursorUnderPokemonGetAntPointer()->init();
            }
            setAnimationState(ANIMATION_CURSOR_REMOVE, animationWork);
            waitAnimationStateEnd();
            resetStatusAndModelDisplayPokemon();
            if (area != PokemonAreaCursor) {
                mHideStatusAndModel = true;
            }
            mBoxInfo.setMsgCtrlValue(MSGCTRL_VALUE_POKEMON, nicknameValue);
            infoMessageDisplay(MSG_PCBOX_RELEASED);
            mBoxInfo.setMsgCtrlValue(MSGCTRL_VALUE_POKEMON, nicknameValue);
            infoMessageDisplay(MSG_PCBOX_FAREWELL);
            if (area == PokemonAreaParty) {
                setAnimationState(ANIMATION_PARTY_SHIFT, animationWork);
            } else {
                setAnimationState(ANIMATION_NONE, animationWork);
            }
            setState(MENU_STATE_SELECT, work);
            break;
        }
        case MENU_STATE_WITHDRAW:
            if (!temochiPokemonAddAble()) {
                setState(MENU_STATE_INFO, work);
                mState.mWork[PC_BOX_INFO_MESSAGE] = MSG_PCBOX_PARTY_FULL;
            } else {
                if (!mCursor->isCatchPokemon()) {
                    Pokemon *pokemon = cursorUnderPokemonGetPointer();
                    mCursor->setPokemon(pokemon);
                    cursorUnderPokemonDel();
                    resetViewAntAll();
                }
                const long position = mCursor->getPositionIndex();
                mParty.mOpen = true;
                setAnimationState(ANIMATION_PARTY_OPEN, animationWork);
                mCursor->setPositionIndex(searchTemochiPokemonBlankSlot() + PartyPositionFirst);
                waitAnimationStateEnd();
                cursorUnderPokemonSet(mCursor->getPokemonPointer(), false);
                mCursor->deletePokemon();
                resetViewAntAll();
                waitAtTime(WithdrawalPauseSeconds);
                mParty.mOpen = false;
                setAnimationState(ANIMATION_PARTY_CLOSE, animationWork);
                mCursor->setPositionIndex(position);
                setState(MENU_STATE_SELECT, work);
            }
            break;
        case MENU_STATE_STATUS:
            stateStatusProc();
            setState(MENU_STATE_SELECT, work);
            break;
        case MENU_STATE_CANNOT_EXIT:
            setState(MENU_STATE_INFO, work);
            mState.mWork[PC_BOX_INFO_MESSAGE] = MSG_PCBOX_HOLDING_POKEMON;
            break;
        case MENU_STATE_CONFIRM_EXIT:
            if (mGlobalState->mMode == CMenuGlobalState::TRANSITION_RELIVE_HALL) {
                setState(MENU_STATE_RETURN, work);
            } else if (mCursor->isCatchPokemon()) {
                setState(MENU_STATE_CANNOT_EXIT, work);
            } else {
                menuPtPlaySe(SOUND_SE_MENU_OPEN);
                if (confirmWindow(MSG_PCBOX_EXIT_PROMPT, PC_BOX_CONFIRM_YES)) {
                    setState(MENU_STATE_SELECT, work);
                } else {
                    setState(MENU_STATE_EXIT, work);
                }
            }
            break;
        case MENU_STATE_EXIT: {
            systemFadeOutSetAndWait(UseDefaultSystemFadeTime);
            CMenuGlobalState &state = *mGlobalState;
            state.mMode = state.mResult;
            state.mResult = CMenuGlobalState::TRANSITION_DEFAULT;
            return;
        }
        case MENU_STATE_RETURN: {
            alphaFadeOutAndWait();
            CMenuGlobalState &state = *mGlobalState;
            state.mMode = state.mResult;
            state.mResult = CMenuGlobalState::TRANSITION_RELIVE_HALL;
            return;
        }
        }
    }
}

void CMenuPokemonLeave::directActionExec() {
    if (mCursor->isCatchPokemon()) {
        if (cursorUnderPokemonGetPointer() != NULL) {
            actionExecByMsgID(MSG_PCBOX_EXCHANGE);
        } else {
            actionExecByMsgID(MSG_PCBOX_PUT_DOWN);
        }
    } else {
        actionExecByMsgID(MSG_PCBOX_PICK_UP);
    }
}

void CMenuPokemonLeave::stateActionMenuMainProc() {
    unsigned long actions[PC_BOX_ACTION_ROW_COUNT];
    if (mCursor->isCatchPokemon()) {
        if (cursorUnderPokemonGetPointer() != NULL) {
            actions[PC_BOX_ACTION_PRIMARY] = MSG_PCBOX_EXCHANGE;
        } else {
            actions[PC_BOX_ACTION_PRIMARY] = MSG_PCBOX_PUT_DOWN;
        }
    } else {
        actions[PC_BOX_ACTION_PRIMARY] = MSG_PCBOX_PICK_UP;
    }
    actions[PC_BOX_ACTION_STATUS] = MSG_PCBOX_STATUS;
    long position = mCursor->getPositionIndex();
    if (position >= PartyPositionFirst && position <= PartyPositionLast) {
        actions[PC_BOX_ACTION_TRANSFER] = MSG_PCBOX_DEPOSIT;
    } else {
        actions[PC_BOX_ACTION_TRANSFER] = MSG_PCBOX_WITHDRAW;
    }
    actions[PC_BOX_ACTION_MARKING] = MSG_PCBOX_MARK;
    actions[PC_BOX_ACTION_RELEASE] = MSG_PCBOX_RELEASE;
    actions[PC_BOX_ACTION_CANCEL] = MSG_PCBOX_CANCEL;
    mBoxInfo.open(MSG_PCBOX_ACTION_PROMPT, false);
    mBoxInfo.setMsgCtrlValue(MSGCTRL_VALUE_POKEMON,
                             reinterpret_cast<unsigned long>(currentPokemonGetPointer()->getNicknamePtr()));
    long choice = actionMenu(actions, PC_BOX_ACTION_ROW_COUNT, ActionMenuX, ActionMenuY, PC_BOX_ACTION_PRIMARY);
    actionExecByMsgID(actions[choice]);
    mBoxInfo.close();
}

bool CMenuPokemonLeave::confirmWindow(unsigned long messageID, long cursor) {
    unsigned long choices[PC_BOX_CONFIRM_ROW_COUNT];
    choices[PC_BOX_CONFIRM_YES] = MSG_PCBOX_YES;
    choices[PC_BOX_CONFIRM_NO] = MSG_PCBOX_NO;
    mBoxInfo.open(messageID, false);
    long choice = actionMenu(choices, PC_BOX_CONFIRM_ROW_COUNT, ConfirmMenuX, ConfirmMenuY, cursor);
    mBoxInfo.close();
    return choice == PC_BOX_CONFIRM_YES;
}

void CMenuPokemonLeave::actionExecByMsgID(unsigned long messageID) {
    switch (messageID) {
    case MSG_PCBOX_EXCHANGE:
        menuPtPlaySe(SOUND_SE_PC_HELD_POKEMON_SELECT);
        if (mCursor->getPokemonPointer()->getHp() == 0 && currentPokemonGetArea() == PokemonAreaCursor &&
            temochiPokemonLiveQuantity(true) <= 0) {
            setState(MENU_STATE_INFO);
            mState.mWork[PC_BOX_INFO_MESSAGE] = MSG_PCBOX_LAST_POKEMON;
        } else {
            setStatusAndModelDisplayPokemon(mCursor->getPokemonPointer());
            Pokemon heldPokemon = *mCursor->getPokemonPointer();
            mCursor->setPokemon(cursorUnderPokemonGetPointer());
            cursorUnderPokemonSet(&heldPokemon, true);
            setAnimationState(ANIMATION_CURSOR_EXCHANGE);
            resetViewAntAll();
        }
        break;
    case MSG_PCBOX_PUT_DOWN: {
        menuPtPlaySe(SOUND_SE_PC_HELD_POKEMON_SELECT);
        cursorUnderPokemonSet(mCursor->getPokemonPointer(), false);
        mCursor->deletePokemon();
        resetViewAntAll();
        long position = mCursor->getPositionIndex();
        if (position >= PartyPositionFirst && position <= PartyPositionLast &&
            position - PartyPositionFirst >= temochiPokemonGetFreePosition()) {
            setAnimationState(ANIMATION_PARTY_INSERT);
        }
        break;
    }
    case MSG_PCBOX_PICK_UP: {
        PokemonArea area = currentPokemonGetArea();
        if (area == PokemonAreaParty && temochiPokemonLiveQuantity(true) <= 0) {
            setState(MENU_STATE_INFO);
            mState.mWork[PC_BOX_INFO_MESSAGE] = MSG_PCBOX_LAST_POKEMON;
        } else {
            menuPtPlaySe(SOUND_SE_PC_POKEMON_PICK_UP);
            Pokemon *pickedPokemon = cursorUnderPokemonGetPointer();
            mCursor->setPokemon(pickedPokemon);
            cursorUnderPokemonDel();
            resetViewAntAll();
            if (area == PokemonAreaParty) {
                setAnimationState(ANIMATION_PARTY_SHIFT);
            }
        }
        break;
    }
    case MSG_PCBOX_STATUS:
        setState(MENU_STATE_STATUS);
        break;
    case MSG_PCBOX_WITHDRAW:
        setState(MENU_STATE_WITHDRAW);
        break;
    case MSG_PCBOX_DEPOSIT:
        if (currentPokemonGetArea() == PokemonAreaParty && temochiPokemonLiveQuantity(true) <= 0) {
            setState(MENU_STATE_INFO);
            mState.mWork[PC_BOX_INFO_MESSAGE] = MSG_PCBOX_LAST_POKEMON;
        } else {
            setState(MENU_STATE_DEPOSIT);
        }
        break;
    case MSG_PCBOX_MARK:
        setState(MENU_STATE_MARKING);
        break;
    case MSG_PCBOX_RELEASE:
        setState(MENU_STATE_CONFIRM_RELEASE);
        break;
    case MSG_PCBOX_CANCEL:
        setState(MENU_STATE_SELECT);
        break;
    }
    if (mState.mNext == CState::NoTransition) {
        setState(MENU_STATE_SELECT);
    }
}

void CMenuPokemonLeave::infoMessageDisplay(unsigned long messageID) {
    mBoxInfo.exec(*this, messageID, true);
}

void _depositMenuDrawHook(CMetaMenu *menu, long windowID) {
    static_cast<CMenuPokemonLeave *>(menu)->depositMenuDraw(windowID);
}

void CMenuPokemonLeave::stateDepositToPcBoxProc() {
    int previousBox = mDepositBox;
    mBoxInfo.open(MSG_PCBOX_DEPOSIT_PROMPT, false);
    localWindowEntry(MENU_ID_PC_BOX_DEPOSIT, 0, _depositMenuDrawHook);
    bool done = false;
    while (!done) {
        switch (getKeyInfo()->mKeyTrg) {
        case WINDOW_KEY_LEFT:
            mDepositBox = (mDepositBox + PCBOX::PokemonBoxCount - 1) % PCBOX::PokemonBoxCount;
            menuPtPlaySe(SOUND_SE_UI_TICK);
            break;
        case WINDOW_KEY_RIGHT:
            mDepositBox = (mDepositBox + 1) % PCBOX::PokemonBoxCount;
            menuPtPlaySe(SOUND_SE_UI_TICK);
            break;
        case WINDOW_KEY_ACCEPT:
            if (pcBoxEmptyQuantity(mDepositBox) != 0) {
                bool held = mCursor->isCatchPokemon();
                Pokemon *pokemon = currentPokemonGetPointer();
                menuPtPlaySe(SOUND_SE_PC_CONFIRM);
                pcBoxPokemonAdd(pokemon, mDepositBox);
                currentPokemonDel(false);
                if (!held) {
                    requestState(mBoxAnimation, ANIMATION_PARTY_SHIFT);
                }
                done = true;
            } else {
                mBoxInfo.close();
                menuPtPlaySe(SOUND_SE_MENU_ERROR);
                infoMessageDisplay(MSG_PCBOX_FULL);
                mBoxInfo.open(MSG_PCBOX_DEPOSIT_PROMPT, false);
                continue;
            }
            break;
        case WINDOW_KEY_CANCEL:
            menuPtPlaySe(SOUND_SE_PC_CANCEL);
            mDepositBox = previousBox;
            done = true;
            break;
        }
        updateAll();
    }
    localWindowRemove(MENU_ID_PC_BOX_DEPOSIT);
    mBoxInfo.close();
    setState(MENU_STATE_SELECT);
}

void CMenuPokemonLeave::depositMenuDraw(long windowID) {
    menuPtWindowWorkDraw(windowID);
    boxNameDraw(mDepositBox, windowID, MX_ITEM_PC_BOX_DEPOSIT_NAME);
    tagWINDOW_WORK *window = windowSearchID(windowID);
    tagSPRITE_WORK *sprite = menuPtSpriteWorkGetByItemID(window, MX_ITEM_PC_BOX_DEPOSIT_COUNT, 0);
    msgctrlSetValue(MSGCTRL_VALUE_NUMBER, pcBoxUsedQuantity(mDepositBox));
    msgctrlSetValue(MSGCTRL_VALUE_MENU_DIGIT2, PCBOX::PokemonPerBox);
    GSmsgPrint2(window->mLayerID, window->mScrollX + sprite->mX, window->mScrollY + sprite->mY,
                WINDOW_COLOR_WHITE, MSG_PCBOX_CAPACITY);
}

void CMenuPokemonLeave::boxNameDraw(int box, long windowID, unsigned long itemID) {
    tagWINDOW_WORK *window = windowSearchID(windowID);
    tagSPRITE_WORK *sprite = menuPtSpriteWorkGetByItemID(window, itemID, 0);
    u16 *name = PCBOX::getPointer()->getPokemonBoxName(box);
    msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, reinterpret_cast<unsigned long>(name));
    u16 width = GSmsgGetMessageSize(MSG_PRINT_TEXT) >> GSmsgMessageSizeWidthShift;
    s16 inset = sprite->mWidth / 2 - (s16)width / 2;
    GSmsgPrint2(window->mLayerID, window->mScrollX + sprite->mX + inset,
                window->mScrollY + sprite->mY, WINDOW_COLOR_WHITE, MSG_PRINT_TEXT);
}

void CMenuPokemonLeave::markingMenuItemCallBack(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite) {
    PcBoxMarkingRow row;
    switch (sprite->mItemID) {
    case MX_ITEM_PC_BOX_MARKING_CURSOR_MARK0:
        row = PC_BOX_MARKING_ROW_MARK0;
        break;
    case MX_ITEM_PC_BOX_MARKING_CURSOR_MARK1:
        row = PC_BOX_MARKING_ROW_MARK1;
        break;
    case MX_ITEM_PC_BOX_MARKING_CURSOR_MARK2:
        row = PC_BOX_MARKING_ROW_MARK2;
        break;
    case MX_ITEM_PC_BOX_MARKING_CURSOR_MARK3:
        row = PC_BOX_MARKING_ROW_MARK3;
        break;
    case MX_ITEM_PC_BOX_MARKING_CURSOR_DECIDE:
        row = PC_BOX_MARKING_ROW_DECIDE;
        break;
    case MX_ITEM_PC_BOX_MARKING_CURSOR_CANCEL:
        row = PC_BOX_MARKING_ROW_CANCEL;
        break;
    default:
        row = PC_BOX_MARKING_ROW_NONE;
        break;
    }
    if (row != PC_BOX_MARKING_ROW_NONE) {
        s32 selected = windowGetValue(MENU_ID_PC_BOX_MARKING);
        winSpriteSetDisp(sprite, selected == row);
        return;
    }

    PcBoxMarkingRow mark;
    switch (sprite->mItemID) {
    case MX_ITEM_PC_BOX_MARKING_SET_MARK0:
        mark = PC_BOX_MARKING_ROW_MARK0;
        break;
    case MX_ITEM_PC_BOX_MARKING_SET_MARK1:
        mark = PC_BOX_MARKING_ROW_MARK1;
        break;
    case MX_ITEM_PC_BOX_MARKING_SET_MARK2:
        mark = PC_BOX_MARKING_ROW_MARK2;
        break;
    case MX_ITEM_PC_BOX_MARKING_SET_MARK3:
        mark = PC_BOX_MARKING_ROW_MARK3;
        break;
    default:
        mark = PC_BOX_MARKING_ROW_NONE;
        break;
    }
    if (mark != PC_BOX_MARKING_ROW_NONE) {
        winSpriteSetDisp(sprite, (mPendingMarks & (1 << mark)) != 0);
    }
}

void CMenuPokemonLeave::stateMarkingProc() {
    mPendingMarks = currentPokemonPcBoxMarkGet();
    s32 row = PC_BOX_MARKING_ROW_MARK0;
    mBoxInfo.open(MSG_PCBOX_MARKING_PROMPT, false);
    localWindowEntry(MENU_ID_PC_BOX_MARKING, 0, NULL);
    menuOpenCustom(MENU_ID_PC_BOX_MARKING, windowGetActiveID(), &row, 0, true, 0);

    tagWINDOW_WORK *window = windowSearchID(MENU_ID_PC_BOX_MARKING);
    bool done = false;
    while (!done) {
        if (window->mCancel) {
            done = true;
        } else if (window->mAccept) {
            row = windowGetValue(MENU_ID_PC_BOX_MARKING);
            if (row <= PC_BOX_MARKING_ROW_MARK3) {
                mPendingMarks ^= 1 << row;
                window->mAccept = 0;
            } else if (row == PC_BOX_MARKING_ROW_DECIDE) {
                currentPokemonPcBoxMarkSet(mPendingMarks);
                done = true;
            } else if (row == PC_BOX_MARKING_ROW_CANCEL) {
                done = true;
            }
        }
        updateAll();
    }

    menuClose(MENU_ID_PC_BOX_MARKING);
    menuCloseSync(MENU_ID_PC_BOX_MARKING, true);
    localWindowRemove(MENU_ID_PC_BOX_MARKING);
    mBoxInfo.close();
}

Pokemon *CMenuPokemonLeave::pokemonStatusMenuCallback(Pokemon *pokemon,
                                                      MENU_POKEMON_CB_TYPE type) {
    if (mCursor->isCatchPokemon()) {
        return mCursor->getPokemonPointer();
    }

    long position = mSavedCursorPosition;
    Pokemon *next = NULL;
    if (position >= PartyPositionFirst && position <= PartyPositionLast) {
        if (type == MENU_POKEMON_CB_CURSOR_LEFT) {
            while (true) {
                if (position <= PartyPositionFirst) {
                    position = PartyPositionFirst;
                } else {
                    position--;
                }
                next = temochiPokemonGetPointer(position - PartyPositionFirst);
                if (next != NULL) {
                    break;
                }
                if (position <= PartyPositionFirst) {
                    break;
                }
            }
        } else if (type == MENU_POKEMON_CB_CURSOR_RIGHT) {
            while (true) {
                if (position >= PartyPositionLast) {
                    position = PartyPositionLast;
                } else {
                    position++;
                }
                next = temochiPokemonGetPointer(position - PartyPositionFirst);
                if (next != NULL) {
                    break;
                }
                if (position >= PartyPositionLast) {
                    break;
                }
            }
        }
    } else if (position >= BoxPositionFirst) {
        if (type == MENU_POKEMON_CB_CURSOR_LEFT) {
            while (true) {
                if (position <= BoxPositionFirst) {
                    position = BoxPositionFirst;
                } else {
                    position--;
                }
                next = pcBoxPokemonGetPointer(position - BoxPositionFirst);
                if (next != NULL) {
                    break;
                }
                if (position <= BoxPositionFirst) {
                    break;
                }
            }
        } else if (type == MENU_POKEMON_CB_CURSOR_RIGHT) {
            do {
                if (position >= BoxPositionFirst + PCBOX::PokemonPerBox - 1) {
                    position = BoxPositionFirst + PCBOX::PokemonPerBox - 1;
                } else {
                    position++;
                }
                next = pcBoxPokemonGetPointer(position - BoxPositionFirst);
            } while (next == NULL && position < BoxPositionFirst + PCBOX::PokemonPerBox - 1);
        }
    }

    if (next != NULL) {
        mSavedCursorPosition = position;
        return next;
    }
    return pokemon;
}

Pokemon *_cbMenuPokemonStatus(Pokemon *pokemon, MENU_POKEMON_CB_TYPE type, long param) {
    return _lastViewBox->pokemonStatusMenuCallback(pokemon, type);
}

void CMenuPokemonLeave::stateStatusProc() {
    systemFadeOutSetAndWait(UseDefaultSystemFadeTime);
    menuModelTerm();
    localWindowDeleteAll();

    GSfsysReadWait(FSYS_GROUP_ID_PCBOX_POCKET_MENU);
    mSavedCursorPosition = mCursor->getPositionIndex();
    menuPokemonStatusOpenFromPcBox(currentPokemonGetPointer(), _cbMenuPokemonStatus, 0);
    mCursor->setPositionIndex(mSavedCursorPosition);
    GSfsysFree(FSYS_GROUP_ID_PCBOX_POCKET_MENU);
    GSresFreeGroup(FSYS_GROUP_ID_PCBOX_POCKET_MENU);

    localWindowCreateAll();
    menuModelInit();
    systemFadeInKick();
}

void CMenuPokemonLeave::stateBoxNameChangeExecProc() {
    systemFadeOutSetAndWait(UseDefaultSystemFadeTime);
    localWindowDeleteAll();
    menuModelRenderOffAll(&mStatusModel);

    GSfsysRead(FSYS_GROUP_ID_PCBOX_NAME_ENTRY_MENU);
    while (GSfsysGetStatus(FSYS_GROUP_ID_PCBOX_NAME_ENTRY_MENU) == GSFSYS_STATUS_BUSY) {
        GSthreadSwitch();
    }
    menuNameEntryCall(NAME_ENTRY_MODE_PC_BOX, mSelectedBox);
    GSfsysFree(FSYS_GROUP_ID_PCBOX_NAME_ENTRY_MENU);
    GSresFreeGroup(FSYS_GROUP_ID_PCBOX_NAME_ENTRY_MENU);

    localWindowCreateAll();
    systemFadeInKick();
}

void CMenuPokemonLeave::stateMainProc()
{
    do {
        const tagWINDOW_KEY *keys = getKeyInfo();
        int repeat = keys->mKeyRepeat;
        int trigger = keys->mKeyTrg;
        bool keyPressed = (trigger | repeat) != 0;
        if (keyPressed && animationProcessButtonInterrupt(keys)) {
            keyPressed = false;
        }
        if (keyPressed) {
            long position = mCursor->getPositionIndex();
            switch (repeat) {
            case WINDOW_KEY_UP:
                cursorMoveUp(position);
                break;
            case WINDOW_KEY_DOWN:
                cursorMoveDown(position);
                break;
            case WINDOW_KEY_RIGHT:
                cursorMoveRight(position);
                break;
            case WINDOW_KEY_LEFT:
                cursorMoveLeft(position);
                break;
            case WINDOW_KEY_UP | WINDOW_KEY_LEFT:
                if (cursorMoveUp(position)) {
                    cursorMoveWhenInPcBoxL(position);
                }
                break;
            case WINDOW_KEY_UP | WINDOW_KEY_RIGHT:
                if (cursorMoveUp(position)) {
                    cursorMoveWhenInPcBoxR(position);
                }
                break;
            case WINDOW_KEY_DOWN | WINDOW_KEY_LEFT:
                if (cursorMoveDown(position)) {
                    cursorMoveWhenInPcBoxL(position);
                }
                break;
            case WINDOW_KEY_DOWN | WINDOW_KEY_RIGHT:
                if (cursorMoveDown(position)) {
                    cursorMoveWhenInPcBoxR(position);
                }
                break;
            case WINDOW_KEY_TRIGGER_L:
            case WINDOW_KEY_TRIGGER_R:
                if (!mParty.mOpen) {
                    boxScroll(repeat == WINDOW_KEY_TRIGGER_L);
                }
                break;
            }

            switch (trigger) {
            case WINDOW_KEY_ACCEPT:
                if ((unsigned long)position < PartyPositionFirst) {
                    if (!mCursor->isCatchPokemon() || mGlobalState->mMode == CMenuGlobalState::TRANSITION_RELIVE_HALL) {
                        menuPtPlaySe(SOUND_SE_PC_CONFIRM);
                    }
                    requestState(mState, getButtonState(position));
                } else if (currentPokemonGetPointer() != NULL) {
                    if (!mCursor->getHighlight()) {
                        menuPtPlaySe(SOUND_SE_PC_CONFIRM);
                    }
                    requestState(mState, MENU_STATE_ACTION);
                }
                break;
            case WINDOW_KEY_CANCEL:
                if (mParty.mOpen) {
                    menuPtPlaySe(SOUND_SE_PC_CANCEL);
                    requestState(mState, MENU_STATE_CLOSE_PARTY);
                } else {
                    if (!mCursor->isCatchPokemon() || mGlobalState->mMode == CMenuGlobalState::TRANSITION_RELIVE_HALL) {
                        menuPtPlaySe(SOUND_SE_PC_CANCEL);
                    }
                    requestState(mState, MENU_STATE_CONFIRM_EXIT);
                }
                break;
            case WINDOW_KEY_X:
            case WINDOW_KEY_Y:
                mCursor->setHighlight(!mCursor->getHighlight());
                break;
            case WINDOW_KEY_Z:
                if (!mParty.mOpen) {
                    menuPtPlaySe(SOUND_SE_PC_CONFIRM);
                    requestState(mState, MENU_STATE_OPEN_PARTY);
                }
                break;
            }

            if (position != mCursor->getPositionIndex()) {
                menuPtPlaySe(SOUND_SE_UI_TICK);
                rememberCursorPosition(position);
                mCursor->setPositionIndex(position);
                requestState(mBoxAnimation, ANIMATION_CURSOR_MOVE);
            }
        }
        updateAll();
    } while (mState.mNext == CState::NoTransition);
}

bool CMenuPokemonLeave::cursorMoveUp(long &position) {
    const long firstRowLast = BoxPositionFirst + BoxColumnCount - 1;
    const int lastRowFirst = BoxPositionFirst + PCBOX::PokemonPerBox - BoxColumnCount;
    const long current = position;
    if (current == BoxNamePosition) {
        position = OpenPartyPosition;
    } else if (current >= BoxPositionFirst && current <= firstRowLast) {
        position = BoxNamePosition;
    } else if (current >= BoxPositionFirst) {
        position -= BoxColumnCount;
    } else if (current >= OpenPartyPosition && current <= ExitPosition) {
        position = lastRowFirst + mLastBoxColumn;
    } else if (current >= ClosePartyPosition && current <= PartyPositionLast) {
        position = current <= ClosePartyPosition ? PartyPositionLast : current - 1;
    } else {
        return false;
    }
    return true;
}

bool CMenuPokemonLeave::cursorMoveDown(long &position) {
    const int lastRowFirst = BoxPositionFirst + PCBOX::PokemonPerBox - BoxColumnCount;
    const long current = position;
    if (current >= OpenPartyPosition && current <= ExitPosition) {
        position = BoxNamePosition;
    } else if (position >= lastRowFirst) {
        const long column = (position - BoxPositionFirst) % BoxColumnCount;
        if (column <= BoxColumnCount / 2 - 1) {
            position = OpenPartyPosition;
        } else {
            position = ExitPosition;
        }
    } else if (position >= BoxPositionFirst) {
        position += BoxColumnCount;
    } else if (position == BoxNamePosition) {
        position = BoxPositionFirst + mLastBoxColumn;
    } else if (current >= ClosePartyPosition && position <= PartyPositionLast) {
        position = position >= PartyPositionLast ? ClosePartyPosition : position + 1;
    } else {
        return false;
    }
    return true;
}

void CMenuPokemonLeave::cursorMoveRight(long &position) {
    if (cursorMoveWhenInPcBoxR(position)) {
        return;
    }
    const long current = position;
    if (current >= OpenPartyPosition && current <= ExitPosition) {
        const long button = current - OpenPartyPosition;
        if (button < ExitPosition - OpenPartyPosition) {
            ++position;
        }
    } else if (position == BoxNamePosition) {
        boxScroll(false);
    } else if (current >= PartyPositionFirst && position <= PartyLeftPositionLast) {
        position = mLastRightPartyPosition;
    } else if (current >= PartyRightPositionFirst && position <= PartyPositionLast) {
        setState(MENU_STATE_CLOSE_PARTY);
    }
}

void CMenuPokemonLeave::cursorMoveLeft(long &position) {
    if (cursorMoveWhenInPcBoxL(position)) {
        return;
    }
    const long current = position;
    if (current >= OpenPartyPosition && current <= ExitPosition) {
        const long button = current - OpenPartyPosition;
        if (button > 0) {
            --position;
        }
    } else if (position == BoxNamePosition) {
        boxScroll(true);
    } else if (current >= PartyRightPositionFirst && position <= PartyPositionLast) {
        position = mLastLeftPartyPosition;
    } else if (current >= PartyPositionFirst && position <= PartyLeftPositionLast) {
        setState(MENU_STATE_CLOSE_PARTY);
    }
}

bool CMenuPokemonLeave::cursorMoveWhenInPcBoxL(long &position) {
    if (position >= BoxPositionFirst) {
        const long column = (position - BoxPositionFirst) % BoxColumnCount;
        if (column > 0) {
            --position;
        } else {
            position += BoxColumnCount - 1;
        }
        return true;
    }
    return false;
}

bool CMenuPokemonLeave::cursorMoveWhenInPcBoxR(long &position) {
    if (position >= BoxPositionFirst) {
        const long column = (position - BoxPositionFirst) % BoxColumnCount;
        if (column < BoxColumnCount - 1) {
            ++position;
        } else {
            position -= BoxColumnCount - 1;
        }
        return true;
    }
    return false;
}

void CMenuPokemonLeave::boxScroll(bool left)
{
    mPreviousBox = mSelectedBox;
    if (left) {
        mSelectedBox = (mSelectedBox + PCBOX::PokemonBoxCount - 1) % PCBOX::PokemonBoxCount;
    } else {
        mSelectedBox = (mSelectedBox + 1) % PCBOX::PokemonBoxCount;
    }
    PCBOX::getPointer()->setLastScrolledBox(mSelectedBox);
    setAnimationState(ANIMATION_BOX_SCROLL);
    setState(MENU_STATE_SELECT);
    menuPtPlaySe(SOUND_SE_PC_ITEM_PAGE);
}

void CMenuPokemonLeave::waitAnimationStateEnd()
{
    do {
        updateAll();
    } while (mBoxAnimation.mCurrent != ANIMATION_NONE && mBoxAnimation.mCurrent != ANIMATION_CURSOR_REMOVED);
}

bool CMenuPokemonLeave::animationProcessButtonInterrupt(const tagWINDOW_KEY *keys)
{
    if (mBoxAnimation.mCurrent == ANIMATION_BOX_SCROLL) {
        if (keys->mKeyRepeat == WINDOW_KEY_TRIGGER_L || keys->mKeyRepeat == WINDOW_KEY_TRIGGER_R) {
            return true;
        }
        long cursorIndex = mCursor->getPositionIndex();
        if ((keys->mKeyRepeat == WINDOW_KEY_LEFT || keys->mKeyRepeat == WINDOW_KEY_RIGHT) && cursorIndex == BoxNamePosition) {
            return true;
        }
    }
    if (mBoxAnimation.mCurrent != ANIMATION_NONE) {
        setAnimationState(ANIMATION_NONE);
        animationStateUpdate();
    }
    return false;
}

void CMenuPokemonLeave::animationStateUpdate()
{
    mBoxScrollProgress = 0.0f;
    mBoxAnimation.update();
    switch (mBoxAnimation.mCurrent) {
    case ANIMATION_NONE:
        if (!mBoxAnimation.mTime) {
            if (mParty.mOpen) {
                mParty.mOffsetY = 0;
            } else {
                mParty.mOffsetY = PartyPanelTravel;
            }
            resetViewAntAll();
            mCursor->setAnimationOff();
            resetStatusAndModelDisplayPokemon();
            mHideStatusAndModel = false;
        }
        break;

    case ANIMATION_CURSOR_MOVE: {
        if (!mBoxAnimation.mTime) {
            mCursor->setAnimationState(CMenuPokemonCursor::ANIMATION_MOVE);
        }
        float progress = mBoxAnimation.mTime / CursorMoveSeconds;
        mCursor->setAnimationTime(progress < 1.0f ? progress : 1.0f);
        if (progress >= 1.0f) {
            setAnimationState(ANIMATION_NONE);
        }
        break;
    }

    case ANIMATION_PARTY_OPEN: {
        if (!mBoxAnimation.mTime) {
            mCursor->setAnimationState(CMenuPokemonCursor::ANIMATION_MOVE);
            mCursor->setAnimationTime(0.0f);
        }
        float progress = mBoxAnimation.mTime / PartyPanelSeconds;
        mParty.mOffsetY = PartyPanelTravel * (1.0f - (progress < 1.0f ? progress : 1.0f));
        if (progress >= 1.0f) {
            setAnimationState(ANIMATION_CURSOR_MOVE);
        }
        break;
    }

    case ANIMATION_PARTY_CLOSE: {
        if (!mBoxAnimation.mTime) {
            mCursor->setAnimationState(CMenuPokemonCursor::ANIMATION_MOVE);
            mCursor->setAnimationTime(0.0f);
        }
        float progress = mBoxAnimation.mTime / PartyPanelSeconds;
        mParty.mOffsetY = PartyPanelTravel * (progress < 1.0f ? progress : 1.0f);
        if (progress >= 1.0f) {
            setAnimationState(ANIMATION_CURSOR_MOVE);
        }
        break;
    }

    case ANIMATION_BOX_SCROLL: {
        unsigned long duration = BoxScrollSeconds * GSgfxVideoGetVsyncRate();
        unsigned long frame = mBoxAnimation.mFrameCount + 1u;
        float progress = (float)frame / duration;
        if ((float)(frame + 1u) / duration >= 1.0f) {
            setAnimationState(ANIMATION_NONE);
        }
        mBoxScrollProgress = progress < 1.0f ? progress : 1.0f;
        break;
    }

    case ANIMATION_CURSOR_EXCHANGE: {
        if (!mBoxAnimation.mTime) {
            mCursor->setAnimationState(CMenuPokemonCursor::ANIMATION_EXCHANGE);
            CAnt *ant = cursorUnderPokemonGetAntPointer();
            ant->mHideFlag = true;
        }
        float progress = mBoxAnimation.mTime / CursorExchangeSeconds;
        mCursor->setAnimationTime(progress < 1.0f ? progress : 1.0f);
        if (progress >= 1.0f) {
            setAnimationState(ANIMATION_NONE);
        }
        break;
    }

    case ANIMATION_CURSOR_REMOVE: {
        if (!mBoxAnimation.mTime) {
            mCursor->setAnimationState(CMenuPokemonCursor::ANIMATION_REMOVE);
        }
        float progress = mBoxAnimation.mTime / CursorRemoveSeconds;
        mCursor->setAnimationTime(progress < 1.0f ? progress : 1.0f);
        if (progress >= 1.0f) {
            setAnimationState(ANIMATION_CURSOR_REMOVED);
        }
        break;
    }

    case ANIMATION_PARTY_INSERT: {
        float progress = mBoxAnimation.mTime / PartyInsertSeconds;
        long cursorIndex = mCursor->getPositionIndex();
        int lastSlot = temochiPokemonGetFreePosition() - 1;
        PocketVec<short> from = getTemochiSlotPosition(cursorIndex - PartyPositionFirst);
        PocketVec<short> to = getTemochiSlotPosition(lastSlot);
        CAnt &ant = mParty.mAnt[lastSlot];
        PocketVec<short> position;
        position.x = from.x + progress * (to.x - from.x);
        position.y = from.y + progress * (to.y - from.y);
        ant.setPosition(position);
        if (progress >= 1.0f) {
            setAnimationState(ANIMATION_NONE);
        }
        break;
    }

    case ANIMATION_PARTY_SHIFT: {
        if (!mBoxAnimation.mTime) {
            resetViewAntAll();
            if (temochiPokemonIsFull()) {
                setAnimationState(ANIMATION_NONE);
                break;
            }
        }
        float progress = mBoxAnimation.mTime / PartyShiftSeconds;
        for (int slot = mCursor->getPositionIndex() - PartyPositionFirst; slot < HERO_PARTY_POKEMON_COUNT; ++slot) {
            if (mParty.mAnt[slot].mResource != 0) {
                PocketVec<short> to = getTemochiSlotPosition(slot);
                PocketVec<short> from = getTemochiSlotPosition(slot + 1);
                PocketVec<short> position;
                position.x = progress * (to.x - from.x) + from.x;
                position.y = progress * (to.y - from.y) + from.y;
                mParty.mAnt[slot].setPosition(position);
            }
        }
        if (progress >= 1.0f) {
            setAnimationState(ANIMATION_NONE);
        }
        break;
    }
    }
}

void CMenuPokemonLeave::drawAll() {
    animationStateUpdate();
    menuPtWindowWorkDraw(MENU_ID_PC_BOX_BACKGROUND);
    if (mBoxAnimation.mCurrent == ANIMATION_BOX_SCROLL) {
        const int next = (mPreviousBox + 1) % PCBOX::PokemonBoxCount;
        if (next == mSelectedBox) {
            drawBoxArea(mPreviousBox, -mBoxScrollProgress);
            drawBoxArea(mSelectedBox, 1.0f - mBoxScrollProgress);
        } else {
            drawBoxArea(mPreviousBox, mBoxScrollProgress);
            drawBoxArea(mSelectedBox, -1.0f + mBoxScrollProgress);
        }
    } else {
        drawBoxArea(mSelectedBox, 0.0f);
    }
    drawStatusArea();
    drawTemochiArea();
    alphaFadeDraw();
    mCursor->draw();
    localWindowDrawAll();
    CAnt::systemUpdate(true);
    mBoxInfo.draw();
    mTutorialInfo.draw();
}

void CMenuPokemonLeave::drawStatusArea() {
    tagWINDOW_WORK *window = windowSearchID(MENU_ID_PC_BOX_STATUS);
    bool loadStarted = false;
    Pokemon *pokemon = getStatusAndModelDisplayPokemonGetPointer();
    if (pokemon != NULL && !menuModelComparePokemon(&mStatusModel, pokemon) && !menuModelCheck(&mStatusModel, false)) {
        menuModelLoad(&mStatusModel, pokemon);
        mStatusModelLoadRequested = true;
        loadStarted = true;
    }
    if (pokemon != NULL && menuModelComparePokemon(&mStatusModel, pokemon) && !menuModelCheck(&mStatusModel, false) && !loadStarted) {
        menuPtSpriteWorkGetByItemID(window, MX_ITEM_PC_BOX_STATUS_MODEL, 0);
        menuModelAdjustCamera(&mStatusModel);
        float angle[3];
        angle[0] = -0.1f;
        angle[1] = 0.3f;
        angle[2] = 0.0f;
        menuModelSetAngle(&mStatusModel, angle);
        menuModelRender(&mStatusModel);
    } else {
        menuModelRenderOffAll(&mStatusModel);
    }

    unsigned long sexMessage = MSG_NONE;
    if (pokemon != NULL) {
        u8 sex = menuSubGetPokemonSexForDisp(pokemon);
        if (sex == POKEMON_SEX_MALE) {
            sexMessage = MSG_SEX_MALE;
        } else if (sex == POKEMON_SEX_FEMALE) {
            sexMessage = MSG_SEX_FEMALE;
        }
    } else {
        sexMessage = MSG_NONE;
    }
    menuPtSpriteWorkSetMsgId(MENU_ID_PC_BOX_STATUS, MX_ITEM_PC_BOX_SEX, 0, sexMessage);
    u16 heldItem = ITEM_NONE;
    if (pokemon != NULL) {
        heldItem = pokemon->getItemDataId();
    }
    menuPtSpriteWorkSetSw(window, MX_ITEM_PC_BOX_HELD_ITEM_VISIBLE, 0, heldItem != ITEM_NONE);
    for (int i = 0; i < PcBoxMarkCount; ++i) {
        menuPtSpriteWorkSetSw(window, MX_ITEM_PC_BOX_MARK_OUTLINE, i, pokemon != NULL);
    }
    for (int i = 0; i < PcBoxMarkCount; ++i) {
        menuPtSpriteWorkSetSw(window, MX_ITEM_PC_BOX_MARK_FILLED, i, pokemonPcBoxMarkGetIndex(pokemon, i));
    }
    menuPtSpriteWorkSetSw(window, MX_ITEM_PC_BOX_LEVEL, 0, pokemon != NULL);
    menuPtWindowWorkDraw(MENU_ID_PC_BOX_STATUS);

    tagSPRITE_WORK *caption = menuPtSpriteWorkGetByItemID(window, MX_ITEM_PC_BOX_LOCATION, 0);
    unsigned long captionMessage = MSG_PCBOX_STORAGE_CAPTION;
    if (mGlobalState->mMode == CMenuGlobalState::TRANSITION_RELIVE_HALL) {
        long stage = relivehallGetLastViewStage() + 1;
        captionMessage = MSG_PCBOX_RELIVE_STAGE_CAPTION;
        msgctrlSetValue(MSGCTRL_VALUE_NUMBER, stage);
    }
    s16 captionWidth = GSmsgGetMessageSize(captionMessage) >> GSmsgMessageSizeWidthShift;
    GSmsgPrint2(window->mLayerID, caption->mX + static_cast<s16>((caption->mWidth - captionWidth) / 2),
                caption->mY, WINDOW_COLOR_WHITE, captionMessage);

    if (pokemon != NULL) {
        unsigned long textMessage;
        unsigned long levelMessage;
        switch (pokecoloGetCountryCode()) {
        case POKECOLO_COUNTRY_CODE_JAPAN:
            textMessage = MSG_PRINT_TEXT;
            levelMessage = MSG_LARGE_PANEL_NUMBER;
            break;
        case POKECOLO_COUNTRY_CODE_USA:
        case POKECOLO_COUNTRY_CODE_EUROPE:
            textMessage = MSG_POKEMON_NAME;
            levelMessage = MSG_PRINT_NUMBER;
            break;
        }

        if (heldItem != ITEM_NONE) {
            ItemData *data = itemDataBiosGetPtr(heldItem);
            if (data != NULL) {
                msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, reinterpret_cast<unsigned long>(GSmsgGetStringPtr(itemDataBiosGetName(data))));
                tagSPRITE_WORK *item = menuPtSpriteWorkGetByItemID(window, MX_ITEM_PC_BOX_HELD_ITEM_NAME, 0);
                GSmsgPrint2(window->mLayerID, window->mScrollX + item->mX, window->mScrollY + item->mY, WINDOW_COLOR_WHITE, textMessage);
            }
        }
        msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, reinterpret_cast<unsigned long>(GSmsgGetStringPtr(pokemonDataBiosGetName(pokemon->getPokemonDataPtr()))));
        tagSPRITE_WORK *species = menuPtSpriteWorkGetByItemID(window, MX_ITEM_PC_BOX_SPECIES, 0);
        GSmsgPrint2(window->mLayerID, window->mScrollX + species->mX, window->mScrollY + species->mY, WINDOW_COLOR_WHITE, textMessage);

        msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, reinterpret_cast<unsigned long>(pokemon->getNicknamePtr()));
        tagSPRITE_WORK *nickname = menuPtSpriteWorkGetByItemID(window, MX_ITEM_PC_BOX_NICKNAME, 0);
        GSmsgPrint2(window->mLayerID, window->mScrollX + nickname->mX, window->mScrollY + nickname->mY, WINDOW_COLOR_WHITE, textMessage);

        tagSPRITE_WORK *level = menuPtSpriteWorkGetByItemID(window, MX_ITEM_PC_BOX_LEVEL, 0);
        msgctrlSetValue(MSGCTRL_VALUE_NUMBER, pokemon->getLevel());
        GSmsgPrint2(window->mLayerID, window->mScrollX + level->mX + LevelNumberInset,
                    window->mScrollY + level->mY, WINDOW_COLOR_WHITE, levelMessage);

        if (pokemon->isDarkPokemon()) {
            tagSPRITE_WORK *meter = menuPtSpriteWorkGetByItemID(window, MX_ITEM_PC_BOX_RELIVE_METER, 0);
            menuDrawReliveMeter3(pokemon, window->mScrollX + meter->mX, window->mScrollY + meter->mY,
                                 meter->mWidth, meter->mHeight, RGBA8_CHANNEL_MAX, window->mLayerID);
        }

        u16 typeSprites[POKEMON_DATA_TYPE_COUNT];
        for (int i = 0; i < POKEMON_DATA_TYPE_COUNT; ++i) {
            typeSprites[i] = zokuseiGetPokemonSpriteID(pokemon->getPokemonDataPtr(), i);
        }
        tagSPRITE_WORK *first = menuPtSpriteWorkGetByItemID(window, MX_ITEM_PC_BOX_TYPE_FIRST, 0);
        tagSPRITE_WORK *second = menuPtSpriteWorkGetByItemID(window, MX_ITEM_PC_BOX_TYPE_SECOND, 0);
        if (typeSprites[0] == typeSprites[1]) {
            menuPtSpriteDraw(typeSprites[0], (first->mX + second->mX) / 2, (first->mY + second->mY) / 2);
        } else {
            menuPtSpriteDraw(typeSprites[0], first->mX, first->mY);
            menuPtSpriteDraw(typeSprites[1], second->mX, second->mY);
        }
        menuDrawReliveUpdate();
    }
}

void CMenuPokemonLeave::drawBoxArea(int box, float slide) {
    tagWINDOW_WORK *window = windowSearchID(MENU_ID_PC_BOX_CONTENTS);
    tagSPRITE_WORK *panel = menuPtSpriteWorkGetByItemID(window, MX_ITEM_PC_BOX_PANEL_WIDTH, 0);
    short offsetX = panel->mWidth * slide;
    window->mScrollX = offsetX;
    MenuSpriteData *boxSprite = menuSpriteBiosGetPtr(TOOL_SPRITE_PSC_BOXBG_01 + box);
    for (tagSPRITE_WORK *sprite = window->mSpriteWork; sprite != NULL; sprite = sprite->mNext) {
        if (menuPtItemGetBySpriteWork(window, sprite)->mSpriteID == TOOL_SPRITE_PSC_BOXBG_01) {
            menuPtSpriteWorkSetSpriteData(sprite, boxSprite);
        }
    }
    menuPtWindowWorkDraw(window);
    boxNameDraw(box, MENU_ID_PC_BOX_CONTENTS, MX_ITEM_PC_BOX_NAME);
    GSprimSetup2DRender(NULL);
    spriteSetScissor(window->mLayerID, BoxClipX, BoxClipY, BoxClipWidth, BoxClipHeight);
    CAnt *ants = mBoxAnt[box];
    for (int slot = 0; slot < PCBOX::PokemonPerBox; ++slot) {
        if (ants[slot].mResource != 0) {
            PocketVec<short> offset;
            offset.x = offsetX;
            offset.y = 0;
            ants[slot].drawAndUpdateWithOffset(offset);
        }
    }
    spriteSetOffset(window->mLayerID, 0, 0);
    spriteClearScissor(window->mLayerID);
    spriteSetEnv(window->mLayerID);
}

void CMenuPokemonLeave::drawTemochiArea() {
    if (mParty.mOffsetY != PartyPanelTravel) {
        tagWINDOW_WORK *window = windowSearchID(MENU_ID_PC_BOX_PARTY);
        window->mScrollY = mParty.mOffsetY;
        menuPtWindowWorkDraw(MENU_ID_PC_BOX_PARTY);
        GSprimSetup2DRender(NULL);
        for (int i = 0; i < HERO_PARTY_POKEMON_COUNT; ++i) {
            CAnt &ant = mParty.mAnt[i];
            if (ant.mResource != 0) {
                PocketVec<short> offset;
                offset.x = 0;
                offset.y = mParty.mOffsetY;
                ant.drawAndUpdateWithOffset(offset);
            }
        }
    }
}

void CMenuPokemonLeave::resetViewAntAll() {
    CAnt::systemUsecountReset();
    for (int i = 0; i < HERO_PARTY_POKEMON_COUNT; ++i) {
        CAnt &ant = mParty.mAnt[i];
        ant.init();
        Pokemon *pokemon = temochiPokemonGetPointer(i);
        if (pokemon != NULL) {
            ant.initByPokemonAndSetColorAnimationInAny(pokemon);
            ant.setPosition(getTemochiSlotPosition(i));
            ant.setAnimation(ANT_POKEMON_ANIM_DEFAULT);
        }
    }

    const int previous = (mSelectedBox + PCBOX::PokemonBoxCount - 1) % PCBOX::PokemonBoxCount;
    const int next = (mSelectedBox + 1) % PCBOX::PokemonBoxCount;
    for (int box = 0; box < PCBOX::PokemonBoxCount; ++box) {
        bool visible = (previous == box || mSelectedBox == box) || next == box;
        for (int slot = 0; slot < PCBOX::PokemonPerBox; ++slot) {
            CAnt &ant = mBoxAnt[box][slot];
            ant.init();
            if (visible) {
                Pokemon *pokemon = pcBoxPokemonGetPointer(static_cast<s8>(box), static_cast<s8>(slot));
                if (pokemon != NULL) {
                    ant.initByPokemonAndSetColorAnimationInAny(pokemon);
                    ant.setPosition(getPcBoxSlotPosition(slot));
                    ant.setAnimation(ANT_POKEMON_ANIM_DEFAULT);
                }
            }
        }
    }
    mCursor->getAntPointer()->use();
    mCursor->getBeforAnt()->use();
    CAnt::systemUnUseResourceRelease();
}

Pokemon *CMenuPokemonLeave::temochiPokemonGetPointer(int index) {
    Pokemon *pokemon = Hero::getHeroPtr()->getPokemon(index);
    if (pokemon->checkValid()) {
        return pokemon;
    }
    return NULL;
}

int CMenuPokemonLeave::temochiPokemonGetFreePosition() {
    int position;
    for (position = 0; position < HERO_PARTY_POKEMON_COUNT; position++) {
        if (temochiPokemonGetPointer(position) == NULL) {
            break;
        }
    }
    if (position == HERO_PARTY_POKEMON_COUNT) {
        return -1;
    }
    return position;
}

bool CMenuPokemonLeave::temochiPokemonAdd(Pokemon *pokemon) {
    return Hero::getHeroPtr()->addPokemon(pokemon) != -1;
}

void CMenuPokemonLeave::temochiPokemonSet(Pokemon *pokemon, int index) {
    Hero::getHeroPtr()->setPokemon(pokemon, index);
}

void CMenuPokemonLeave::temochiPokemonDel(int index) {
    pokemonInit(temochiPokemonGetPointer(index));
}

void CMenuPokemonLeave::temochiPokemonDelShift(int index) {
    int i;
    for (i = index; i < HERO_PARTY_POKEMON_COUNT - 1; i++) {
        Pokemon *current = temochiPokemonGetPointer(i);
        Pokemon *next = temochiPokemonGetPointer(i + 1);
        if (current != NULL) {
            if (next == NULL) {
                temochiPokemonDel(i);
            } else {
                memcpy(current, next, sizeof(Pokemon));
            }
        }
    }
    temochiPokemonDel(HERO_PARTY_POKEMON_COUNT - 1);
}

int CMenuPokemonLeave::temochiPokemonLiveQuantity(bool skipCursorSlot) {
    int skippedSlot = -1;
    if (skipCursorSlot) {
        long position = mCursor->getPositionIndex();
        if (position >= PartyPositionFirst && position <= PartyPositionLast) {
            skippedSlot = position - PartyPositionFirst;
        }
    }
    int count = 0;
    for (int i = 0; i < HERO_PARTY_POKEMON_COUNT; i++) {
        if (i == skippedSlot) {
            continue;
        }
        Pokemon *pokemon = temochiPokemonGetPointer(i);
        if (pokemon == NULL) {
            break;
        }
        if (pokemon->getHp() != 0) {
            count++;
        }
    }
    return count;
}

int CMenuPokemonLeave::temochiPokemonQuantity() {
    int count;
    for (count = 0; count < HERO_PARTY_POKEMON_COUNT; count++) {
        if (temochiPokemonGetPointer(count) == NULL) {
            break;
        }
    }
    return count;
}

bool CMenuPokemonLeave::temochiPokemonAddAble() {
    return temochiPokemonQuantity() < HERO_PARTY_POKEMON_COUNT;
}

bool CMenuPokemonLeave::temochiPokemonIsFull() {
    return temochiPokemonQuantity() >= HERO_PARTY_POKEMON_COUNT;
}

int CMenuPokemonLeave::searchTemochiPokemonBlankSlot() {
    int quantity = temochiPokemonQuantity();
    if (quantity == HERO_PARTY_POKEMON_COUNT) {
        return -1;
    }
    return quantity;
}

Pokemon *CMenuPokemonLeave::pcBoxPokemonGetPointer(int index) {
    return pcBoxPokemonGetPointer(mSelectedBox, index);
}

Pokemon *CMenuPokemonLeave::pcBoxPokemonGetPointer(int box, int index) {
    Pokemon *pokemon = PCBOX::getPointer()->getPokemon(box, index);
    if (pokemon->checkValid()) {
        return pokemon;
    }
    return NULL;
}

void CMenuPokemonLeave::pcBoxPokemonDel(int index) {
    PCBOX::getPointer()->delPokemon(mSelectedBox, index);
}

bool CMenuPokemonLeave::pcBoxPokemonAdd(Pokemon *pokemon, int box) {
    if (box == UseSelectedPcBox) {
        box = mSelectedBox;
    }
    return PCBOX::getPointer()->addPokemon(pokemon, box);
}

void CMenuPokemonLeave::pcBoxPokemonSet(Pokemon *pokemon, int index) {
    PCBOX::getPointer()->setPokemon(pokemon, mSelectedBox, index);
}

int CMenuPokemonLeave::pcBoxEmptyQuantity(int box) {
    return PCBOX::getPointer()->getPokemonBoxNbEmptySlot(box);
}

int CMenuPokemonLeave::pcBoxUsedQuantity(int box) {
    return PCBOX::getPointer()->getPokemonBoxNbUsedSlot(box);
}

CAnt *CMenuPokemonLeave::cursorUnderPokemonGetAntPointer() {
    long position = mCursor->getPositionIndex();
    if (position >= PartyPositionFirst && position <= PartyPositionLast) {
        return &mParty.mAnt[position - PartyPositionFirst];
    }
    if (position >= BoxPositionFirst) {
        return &mBoxAnt[mSelectedBox][position - BoxPositionFirst];
    }
    return NULL;
}

Pokemon *CMenuPokemonLeave::cursorUnderPokemonGetPointer() {
    long position = mCursor->getPositionIndex();
    if (position >= PartyPositionFirst && position <= PartyPositionLast) {
        return temochiPokemonGetPointer(position - PartyPositionFirst);
    }
    if (position >= BoxPositionFirst) {
        return pcBoxPokemonGetPointer(position - BoxPositionFirst);
    }
    return NULL;
}

void CMenuPokemonLeave::cursorUnderPokemonDel() {
    long position = mCursor->getPositionIndex();
    if (position >= PartyPositionFirst && position <= PartyPositionLast) {
        temochiPokemonDelShift(position - PartyPositionFirst);
    } else if (position >= BoxPositionFirst) {
        pcBoxPokemonDel(position - BoxPositionFirst);
    }
}

void CMenuPokemonLeave::cursorUnderPokemonSet(Pokemon *pokemon, bool replace) {
    long position = mCursor->getPositionIndex();
    if (position >= PartyPositionFirst && position <= PartyPositionLast) {
        if (replace) {
            int index = position - PartyPositionFirst;
            temochiPokemonDel(index);
            temochiPokemonSet(pokemon, index);
        } else {
            temochiPokemonAdd(pokemon);
        }
    } else if (position >= BoxPositionFirst) {
        int index = position - BoxPositionFirst;
        pcBoxPokemonDel(index);
        pcBoxPokemonSet(pokemon, index);
    }
}

CMenuPokemonLeave::PokemonArea CMenuPokemonLeave::currentPokemonGetArea() {
    if (mCursor->isCatchPokemon()) {
        return PokemonAreaCursor;
    }
    long position = mCursor->getPositionIndex();
    if (position >= PartyPositionFirst && position <= PartyPositionLast) {
        return PokemonAreaParty;
    }
    if (position >= BoxPositionFirst) {
        return PokemonAreaBox;
    }
    return PokemonAreaNone;
}

Pokemon *CMenuPokemonLeave::currentPokemonGetPointer() {
    if (mCursor->isCatchPokemon()) {
        return mCursor->getPokemonPointer();
    }
    return cursorUnderPokemonGetPointer();
}

void CMenuPokemonLeave::setStatusAndModelDisplayPokemon(Pokemon *pokemon) {
    mUseDisplayPokemon = true;
    if (pokemon == NULL) {
        pokemonInit(&mDisplayPokemon);
    } else {
        memcpy(&mDisplayPokemon, pokemon, sizeof(Pokemon));
    }
}

void CMenuPokemonLeave::resetStatusAndModelDisplayPokemon() {
    pokemonInit(&mDisplayPokemon);
    mUseDisplayPokemon = false;
}

Pokemon *CMenuPokemonLeave::getStatusAndModelDisplayPokemonGetPointer() {
    if (mHideStatusAndModel) {
        return NULL;
    }
    if (mUseDisplayPokemon) {
        if (pokemonCheckValid(&mDisplayPokemon)) {
            return &mDisplayPokemon;
        }
        return NULL;
    }
    return currentPokemonGetPointer();
}

void CMenuPokemonLeave::currentPokemonDel(bool release) {
    Pokemon *pokemon = currentPokemonGetPointer();
    if (pokemon != NULL) {
        if (release) {
            DarkPokemon *darkPokemon = pokemon->getDarkPokemon();
            if (darkPokemon != NULL) {
                darkPokemon->setPlace(DARK_POKEMON_WHERE_RELEASED, 0);
            }
        }
        if (mCursor->isCatchPokemon()) {
            mCursor->deletePokemon();
        } else {
            cursorUnderPokemonDel();
        }
    }
}

CAnt *CMenuPokemonLeave::currentAntGetPointer() {
    if (mCursor->isCatchPokemon()) {
        return mCursor->getAntPointer();
    }
    return cursorUnderPokemonGetAntPointer();
}

void CMenuPokemonLeave::currentPokemonPcBoxMarkSet(u8 mark) {
    Pokemon *pokemon = currentPokemonGetPointer();
    if (pokemon != NULL) {
        pokemon->setPcboxMark(mark);
    }
}

u8 CMenuPokemonLeave::currentPokemonPcBoxMarkGet() {
    Pokemon *pokemon = currentPokemonGetPointer();
    if (pokemon != NULL) {
        return pokemon->getPcboxMark();
    }
    return 0;
}

bool CMenuPokemonLeave::pokemonPcBoxMarkGetIndex(Pokemon *pokemon, int index) {
    if (pokemon != NULL) {
        return (pokemon->getPcboxMark() & static_cast<u8>(1 << index)) != 0;
    }
    return false;
}

void thisNew() {
    _lastViewBox = new (GSmemAllocClr(sizeof(CMenuPokemonLeave))) CMenuPokemonLeave;
}

void thisFree() {
    if (_lastViewBox != NULL) {
        GSmemFree(_lastViewBox);
        _lastViewBox = NULL;
    }
}

void thisExec(CMenuGlobalState &state) {
    thisNew();
    _lastViewBox->main(state);
    thisFree();
}

} // namespace

void menuPcBoxPokemon(CMenuGlobalState &state) {
    thisExec(state);
}

extern "C" long menuPcBoxMarkingCtrl(tagWINDOW_WORK *window) {
    switch (window->mState) {
    case WINDOW_SEQUENCE_OPEN:
        if (window->mFlag == 0) {
            window->mFlag = 1;
        }
        break;
    case WINDOW_SEQUENCE_CLOSE:
        if (window->mFlag == 0) {
            window->mFlag = 1;
        }
        break;
    }
    return 0;
}

extern "C" s32 menuPcBoxMarkingItemCallback(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite) {
    _lastViewBox->markingMenuItemCallBack(window, sprite);
    return 0;
}

namespace {

bool CMenuPokemonLeave::isAnimationStateNone() {
    return mBoxAnimation.mCurrent == ANIMATION_NONE;
}

} // namespace
