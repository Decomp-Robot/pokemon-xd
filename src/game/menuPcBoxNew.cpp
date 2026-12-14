#include <CMetaMenu.h>
#include <menuPcBox.h>
#include <Pokemon.h>
#include <pokemonDB.h>
#include <pcbox.h>
#include <savedata.h>
#include <menuPtSpriteWork.h>
#include <menu.h>
#include <CAnt.h>
#include <gamedata.h>
#include <memcard.h>
#include <GSfsys.h>
#include <GSres.h>
#include <fsysGroupIds.h>
#include <floor.h>
#include <menuPocketTool.h>
#include <menuPocket2.h>
#include <menuPcBoxDougu.h>
#include <menuPcBoxPokemon.h>
#include <menuReliveHall.h>
#include <menuHologram.h>
#include <relivehall.h>
#include <CMenuGlobalState.h>
#include <messageIds.h>
#include <menuSeqBios.h>
#include <menuItemBios.h>
#include <soundIds.h>
#include <window.h>

namespace {

enum PcBoxState {
    PCBOX_OPEN,
    PCBOX_MAIN_MENU,
    PCBOX_ITEM_MENU,
    PCBOX_ITEM_MENU_RETURN,
    PCBOX_SELECT,
    PCBOX_POKEMON,
    PCBOX_RELIVE_HALL,
    PCBOX_HOLOGRAM,
    PCBOX_TAKE_ITEM,
    PCBOX_BAG,
    PCBOX_THROW_AWAY_ITEM,
    PCBOX_EXIT
};

static const int TUTORIAL_POKEMON_LEVEL = 25;
static const float TUTORIAL_HEART_GAUGE_RATE = 0.5f;
static const int PCBOX_MENU_ITEM_CAPACITY = 6;

struct MenuInfo {
    MenuID mMenu;
    MXMenuItemID mTitle;
    MessageId mInfo;
    MessageId mItems[PCBOX_MENU_ITEM_CAPACITY];
};

class CmenuPcBox : public CMetaMenu {
public:
    virtual void drawAll() {}
    void main(CMenuGlobalState::enumCallFrom callFrom);
    void ctrl(tagWINDOW_WORK *window);
    void drawItemText(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, long item);
    void drawInfo(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
    void drawTitle(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
    void drawRedBar(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, long item);

private:
    void tutorialPokemonRecover();
    void tutorialPokemonSetup();
    void loop();

    long mUnknown;
    MenuInfo *mMenuInfo;
    bool mReliveHallLoaded;
    bool mPokemonLoaded;
    void *mSavedataBackup;
    long mMainSelection, mItemSelection;
    MenuPtWorkSound mSound;
};

struct PcBoxMenus {
    MenuInfo mMainMenu;
    MenuInfo mMainMenuWithReliveHall;
    MenuInfo mItemMenu;
};

PcBoxMenus menuInfo = {
    { MENU_ID_PC_BOX_MAIN, MX_ITEM_PC_BOX_MAIN_TITLE, MSG_PCBOX_INFO,
      { MSG_PCBOX_POKEMON, MSG_PCBOX_ITEMS, MSG_PCBOX_CLOSE } },
    { MENU_ID_PC_BOX_MAIN_ALT, MX_ITEM_PC_BOX_MAIN_TITLE, MSG_PCBOX_INFO,
      { MSG_PCBOX_POKEMON, MSG_PCBOX_ITEMS, MSG_PCBOX_RELIVE_HALL, MSG_PCBOX_CLOSE } },
    { MENU_ID_PC_BOX_MAIN_ALT, MX_ITEM_PC_BOX_ITEMS_TITLE, MSG_PCBOX_ITEMS_INFO,
      { MSG_PCBOX_TAKE_ITEM, MSG_PCBOX_BAG, MSG_PCBOX_THROW_AWAY_ITEM, MSG_PCBOX_BACK } }
};

CMenuGlobalState _menuGlobalState;
CmenuPcBox _menuPcBox;
long localWindowTable[] = { 0 };

}

bool menuReliveHallTutorialGetIsCancelExit()
{
    return _menuGlobalState.mCancelExit;
}

extern "C" void menuReliveHallTutorialExit() {}

extern "C" void menuReliveHallTutorialMain()
{
    _menuPcBox.main(CMenuGlobalState::CALL_FROM_RELIVE_HALL_TUTORIAL);
}

extern "C" void menuReliveHallTutorialInit() {}
extern "C" void menuHologramExit() {}

extern "C" void menuHologramMain()
{
    _menuPcBox.main(CMenuGlobalState::CALL_FROM_HOLOGRAM);
}

extern "C" void menuHologramInit() {}
extern "C" void menuReliveHallExit() {}

extern "C" void menuReliveHallMain()
{
    _menuPcBox.main(CMenuGlobalState::CALL_FROM_RELIVE_HALL);
}

extern "C" void menuReliveHallInit() {}
extern "C" void menuPcBoxExit() {}

extern "C" void menuPcBoxMain()
{
    _menuPcBox.main(CMenuGlobalState::CALL_FROM_PC_BOX);
}

extern "C" void menuPcBoxInit() {}

extern "C" long menuPcBoxSelectMenuItem(tagWINDOW_WORK *, tagSPRITE_WORK *)
{
    return 0;
}

extern "C" long menuPcBoxCtrl(tagWINDOW_WORK *window)
{
    _menuPcBox.ctrl(window);
    return 0;
}

extern "C" long menuPcBoxItem3(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    _menuPcBox.drawItemText(window, sprite, 3);
    return 0;
}

extern "C" long menuPcBoxItem2(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    _menuPcBox.drawItemText(window, sprite, 2);
    return 0;
}

extern "C" long menuPcBoxItem1(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    _menuPcBox.drawItemText(window, sprite, 1);
    return 0;
}

extern "C" long menuPcBoxItem0(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    _menuPcBox.drawItemText(window, sprite, 0);
    return 0;
}

extern "C" long menuPcBoxInfo(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    _menuPcBox.drawInfo(window, sprite);
    return 0;
}

extern "C" long menuPcBoxTitle(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    _menuPcBox.drawTitle(window, sprite);
    return 0;
}

extern "C" long menuPcBoxBarRed3(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    _menuPcBox.drawRedBar(window, sprite, 3);
    return 0;
}

extern "C" long menuPcBoxBarRed2(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    _menuPcBox.drawRedBar(window, sprite, 2);
    return 0;
}

extern "C" long menuPcBoxBarRed1(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    _menuPcBox.drawRedBar(window, sprite, 1);
    return 0;
}

extern "C" long menuPcBoxBarRed0(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    _menuPcBox.drawRedBar(window, sprite, 0);
    return 0;
}

namespace {

void CmenuPcBox::tutorialPokemonRecover()
{
    memcpy(savedataGetStatus(NULL, SAVE_DATA_IMAGE), mSavedataBackup, SAVE_DATA_IMAGE_SIZE);
    mSavedataBackup = memcardMemFreeForSavedata(mSavedataBackup);
}

void CmenuPcBox::tutorialPokemonSetup()
{
    mSavedataBackup = memcardMemAllocForSavedata();
    memcpy(mSavedataBackup, savedataGetStatus(NULL, SAVE_DATA_IMAGE), SAVE_DATA_IMAGE_SIZE);
    PCBOX::getPointer()->init();
    CReliveHall::getPointer()->init();
    static u16 _darkPokemonTbl[] = { DARK_POKEMON_ID_CARVANHA, DARK_POKEMON_ID_TEDDIURSA };
    static u16 _pokemonTbl[] = {
        POKEMON_DATA_ID_CARVANHA,
        POKEMON_DATA_ID_LOUDRED,
        POKEMON_DATA_ID_TORKOAL,
        POKEMON_DATA_ID_FEEBAS,
        POKEMON_DATA_ID_SHROOMISH,
        POKEMON_DATA_ID_ELECTRIKE,
        POKEMON_DATA_ID_SNORUNT,
        POKEMON_DATA_ID_MAKUHITA,
        POKEMON_DATA_ID_GULPIN,
        POKEMON_DATA_ID_TRAPINCH,
        POKEMON_DATA_ID_TAILLOW,
        POKEMON_DATA_ID_SPOINK,
        POKEMON_DATA_ID_WURMPLE,
        POKEMON_DATA_ID_NOSEPASS,
        POKEMON_DATA_ID_DUSKULL,
        POKEMON_DATA_ID_BAGON,
        POKEMON_DATA_ID_ABSOL,
        POKEMON_DATA_ID_MAWILE
    };
    for (unsigned long slot = 0; slot < sizeof(_pokemonTbl) / sizeof(_pokemonTbl[0]); slot++) {
        Pokemon pokemon;
        pokemonCreate(&pokemon, _pokemonTbl[slot], TUTORIAL_POKEMON_LEVEL, gamedataGetStatus(NULL, GAMEDATA_STATUS_ATTEST));
        if (slot < sizeof(_darkPokemonTbl) / sizeof(_darkPokemonTbl[0])) {
            menuPocketSetDarkPokemon(pokemon, TUTORIAL_HEART_GAUGE_RATE, _darkPokemonTbl[slot]);
        }
        PCBOX::getPointer()->setPokemon(&pokemon, 0, slot);
    }
}

void CmenuPcBox::ctrl(tagWINDOW_WORK *window)
{
    switch (window->mState) {
    case WINDOW_STATE_INIT:
        if (window->mFlag == 0) { winSeqSetMenu(window->mMenuID, MENU_SEQ_PC_BOX_OPEN); window->mFlag = 1; }
        break;
    case WINDOW_STATE_CLOSING:
        if (window->mFlag == 0) { winSeqSetMenu(window->mMenuID, MENU_SEQ_PC_BOX_CLOSE); window->mFlag = 1; }
        break;
    }
}

void CmenuPcBox::drawItemText(tagWINDOW_WORK *, tagSPRITE_WORK *sprite, long item)
{
    sprite->mMsgID = mMenuInfo->mItems[item];
}
void CmenuPcBox::drawInfo(tagWINDOW_WORK *, tagSPRITE_WORK *sprite)
{
    sprite->mMsgID = mMenuInfo->mInfo;
}
void CmenuPcBox::drawTitle(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    menuPtSpriteWorkSetMenuItem(window, sprite, mMenuInfo->mTitle);
}
void CmenuPcBox::drawRedBar(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, long item)
{
    long value = windowGetValue(window->mMenuID);
    winSpriteSetDisp(sprite, item == value);
}

void CmenuPcBox::loop()
{
    long *work = mState.mWork;
    MenuInfo *reliveHallMenu = &menuInfo.mMainMenuWithReliveHall;
    MenuInfo *itemMenu = &menuInfo.mItemMenu;
    while (true) {
        mState.update();
        switch (mState.mCurrent) {
        case PCBOX_OPEN:
            setState(PCBOX_MAIN_MENU, work);
            menuOpen(MENU_ID_PC_BOX_FRAME, 0);
            break;
        case PCBOX_MAIN_MENU:
            if (CReliveHall::isOpen()) mMenuInfo = reliveHallMenu;
            else mMenuInfo = &menuInfo.mMainMenu;
            setState(PCBOX_SELECT, work);
            break;
        case PCBOX_ITEM_MENU:
            mItemSelection = 0;
            mMenuInfo = itemMenu;
            setState(PCBOX_SELECT, work);
            break;
        case PCBOX_ITEM_MENU_RETURN:
            mMenuInfo = itemMenu;
            setState(PCBOX_SELECT, work);
            break;
        case PCBOX_SELECT: {
            long *selection;
            if (mState.mPrevious == PCBOX_MAIN_MENU) selection = &mMainSelection;
            else selection = &mItemSelection;
            menuOpenCustom(mMenuInfo->mMenu, windowGetActiveID(), selection, 0, 1, 0);
            *selection = windowGetValue(mMenuInfo->mMenu);
            menuClose(mMenuInfo->mMenu);
            menuCloseSync(mMenuInfo->mMenu, 1);
            if (mState.mPrevious == PCBOX_MAIN_MENU) {
                if (*selection != -1) {
                    switch (mMenuInfo->mItems[*selection]) {
                    case MSG_PCBOX_POKEMON: systemFadeOutSetAndWait(-1.0f); setState(PCBOX_POKEMON, work); break;
                    case MSG_PCBOX_ITEMS: setState(PCBOX_ITEM_MENU, work); break;
                    case MSG_PCBOX_RELIVE_HALL: systemFadeOutSetAndWait(-1.0f); setState(PCBOX_RELIVE_HALL, work); break;
                    case MSG_PCBOX_CLOSE: setState(PCBOX_EXIT, work); break;
                    }
                } else setState(PCBOX_EXIT, work);
            } else {
                if (*selection != -1) {
                    switch (mMenuInfo->mItems[*selection]) {
                    case MSG_PCBOX_TAKE_ITEM: setState(PCBOX_TAKE_ITEM, work); break;
                    case MSG_PCBOX_BAG: setState(PCBOX_BAG, work); break;
                    case MSG_PCBOX_THROW_AWAY_ITEM: setState(PCBOX_THROW_AWAY_ITEM, work); break;
                    case MSG_PCBOX_BACK: setState(PCBOX_MAIN_MENU, work); break;
                    }
                } else setState(PCBOX_MAIN_MENU, work);
            }
            break;
        }
        case PCBOX_POKEMON:
            if (mState.mPrevious == PCBOX_RELIVE_HALL) {
                _menuGlobalState.mMode = CMenuGlobalState::TRANSITION_RELIVE_HALL;
            } else {
                _menuGlobalState.mMode = CMenuGlobalState::TRANSITION_DEFAULT;
            }
            if (!mPokemonLoaded) { GSfsysReadWait(FSYS_GROUP_ID_PCBOX_MENU); mPokemonLoaded = true; }
            localWindowDeleteAll();
            if (windowSearchID(MENU_ID_PC_BOX_FRAME)) menuClose(MENU_ID_PC_BOX_FRAME);
            menuPcBoxPokemon(_menuGlobalState);
            localWindowCreateAll();
            if (_menuGlobalState.mExit) { setState(PCBOX_EXIT, work); break; }
            if (_menuGlobalState.mResult == CMenuGlobalState::TRANSITION_RELIVE_HALL) {
                setState(PCBOX_RELIVE_HALL, work);
                break;
            }
            systemFadeInKick();
            setState(PCBOX_OPEN, work);
            break;
        case PCBOX_RELIVE_HALL:
            if (mState.mPrevious == PCBOX_POKEMON) {
                _menuGlobalState.mMode = CMenuGlobalState::TRANSITION_PC_BOX_POKEMON;
            } else if (mState.mPrevious == PCBOX_HOLOGRAM) {
                _menuGlobalState.mMode = CMenuGlobalState::TRANSITION_HOLOGRAM;
            } else {
                _menuGlobalState.mMode = CMenuGlobalState::TRANSITION_DEFAULT;
            }
            if (!mReliveHallLoaded) { GSfsysReadWait(FSYS_GROUP_ID_RELIVEHALL_MENU); mReliveHallLoaded = true; }
            localWindowDeleteAll();
            if (windowSearchID(MENU_ID_PC_BOX_FRAME)) menuClose(MENU_ID_PC_BOX_FRAME);
            menuPtPlayBgm(SOUND_BGM_RELIVEHALL);
            menuReliveHallExecFromPcBox(_menuGlobalState);
            localWindowCreateAll();
            if (_menuGlobalState.mExit) { setState(PCBOX_EXIT, work); break; }
            if (_menuGlobalState.mResult == CMenuGlobalState::TRANSITION_PC_BOX_POKEMON) {
                setState(PCBOX_POKEMON, work);
                break;
            }
            if (_menuGlobalState.mResult == CMenuGlobalState::TRANSITION_EXIT) {
                setState(PCBOX_EXIT, work);
                break;
            }
            if (_menuGlobalState.mCallFrom == CMenuGlobalState::CALL_FROM_RELIVE_HALL) { setState(PCBOX_EXIT, work); break; }
            if (_menuGlobalState.mCallFrom == CMenuGlobalState::CALL_FROM_HOLOGRAM) { setState(PCBOX_HOLOGRAM, work); break; }
            menuPtRestoreSound(&mSound);
            systemFadeInKick();
            setState(PCBOX_OPEN, work);
            break;
        case PCBOX_HOLOGRAM:
            _menuGlobalState.mMode = CMenuGlobalState::TRANSITION_DEFAULT;
            localWindowDeleteAll();
            menuHologramExecFromPcBox(_menuGlobalState);
            localWindowCreateAll();
            if (_menuGlobalState.mResult == CMenuGlobalState::TRANSITION_RELIVE_HALL) {
                setState(PCBOX_RELIVE_HALL, work);
                break;
            }
            setState(PCBOX_EXIT, work);
            break;
        case PCBOX_TAKE_ITEM:
            systemFadeOutSetAndWait(-1.0f);
            localWindowDeleteAll();
            menuClose(MENU_ID_PC_BOX_FRAME);
            menuPcBoxDouguHikidashi(MENU_PCBOX_DOUGU_HIKIDASHI_TAKE_OUT);
            menuOpen(MENU_ID_PC_BOX_FRAME, 0);
            localWindowCreateAll();
            systemFadeInKick();
            setState(PCBOX_ITEM_MENU_RETURN, work);
            break;
        case PCBOX_THROW_AWAY_ITEM:
            systemFadeOutSetAndWait(-1.0f);
            localWindowDeleteAll();
            menuClose(MENU_ID_PC_BOX_FRAME);
            menuPcBoxDouguHikidashi(MENU_PCBOX_DOUGU_HIKIDASHI_THROW_AWAY);
            menuOpen(MENU_ID_PC_BOX_FRAME, 0);
            localWindowCreateAll();
            systemFadeInKick();
            setState(PCBOX_ITEM_MENU_RETURN, work);
            break;
        case PCBOX_BAG:
            systemFadeOutSetAndWait(-1.0f);
            GSfsysReadWait(FSYS_GROUP_ID_PCBOX_POCKET_MENU);
            localWindowDeleteAll();
            menuClose(MENU_ID_PC_BOX_FRAME);
            menuOpen(MENU_ID_PC_BOX_DOGU_DRAWER, 0);
            systemFadeInKick();
            systemFadeWaitToEnd();
            menuPocket2Call(POCKET_MODE_DEPOSIT, 0, 0);
            menuClose(MENU_ID_PC_BOX_DOGU_DRAWER);
            menuOpen(MENU_ID_PC_BOX_FRAME, 0);
            localWindowCreateAll();
            GSfsysFree(FSYS_GROUP_ID_PCBOX_POCKET_MENU);
            GSresFreeGroup(FSYS_GROUP_ID_PCBOX_POCKET_MENU);
            systemFadeInKick();
            setState(PCBOX_ITEM_MENU_RETURN, work);
            break;
        case PCBOX_EXIT:
            systemFadeOutSetAndWait(-1.0f);
            if (windowSearchID(MENU_ID_PC_BOX_FRAME)) menuClose(MENU_ID_PC_BOX_FRAME);
            return;
        }
    }
}

void CmenuPcBox::main(CMenuGlobalState::enumCallFrom callFrom)
{
    CAnt::systemInit();
    init(menuMetaDefaults);
    mMenuInfo = 0;
    mReliveHallLoaded = false;
    mPokemonLoaded = false;
    mMainSelection = 0;
    mItemSelection = 0;
    memset(&mSound, 0, sizeof(mSound));
    menuPtSaveSound(&mSound);
    localWindowSetTable(localWindowTable);
    localWindowCreateAll();
    _menuGlobalState.init();
    _menuGlobalState.mCallFrom = callFrom;
    CReliveHall *reliveHall = CReliveHall::getPointer();
    reliveHall->allocMakeBackup();
    switch (_menuGlobalState.mCallFrom) {
    case CMenuGlobalState::CALL_FROM_PC_BOX:
        menuPtPlaySe(SOUND_SE_PC_BOX_OPEN);
        mPokemonLoaded = true;
        setState(PCBOX_OPEN);
        loop();
        localWindowDeleteAll();
        if (mReliveHallLoaded) { GSfsysFree(FSYS_GROUP_ID_RELIVEHALL_MENU); GSresFreeGroup(FSYS_GROUP_ID_RELIVEHALL_MENU); }
        break;
    case CMenuGlobalState::CALL_FROM_RELIVE_HALL:
        mReliveHallLoaded = true;
        setState(PCBOX_RELIVE_HALL);
        loop();
        localWindowDeleteAll();
        if (mPokemonLoaded) { GSfsysFree(FSYS_GROUP_ID_PCBOX_MENU); GSresFreeGroup(FSYS_GROUP_ID_PCBOX_MENU); }
        menuPtRestoreSound(&mSound);
        break;
    case CMenuGlobalState::CALL_FROM_RELIVE_HALL_TUTORIAL: {
        long lastStage = relivehallGetLastViewStage();
        long currentBox = menuPcBoxPokemonGetCurrentBox();
        menuPcBoxPokemonSetCurrentBox(0);
        relivehallSetLastViewStage(0);
        tutorialPokemonSetup();
        _menuGlobalState.mTutorial = true;
        mReliveHallLoaded = true;
        setState(PCBOX_RELIVE_HALL);
        loop();
        localWindowDeleteAll();
        if (mPokemonLoaded) { GSfsysFree(FSYS_GROUP_ID_PCBOX_MENU); GSresFreeGroup(FSYS_GROUP_ID_PCBOX_MENU); }
        tutorialPokemonRecover();
        menuPcBoxPokemonSetCurrentBox(currentBox);
        relivehallSetLastViewStage(lastStage);
        menuPtRestoreSound(&mSound);
        break;
    }
    case CMenuGlobalState::CALL_FROM_HOLOGRAM:
        setState(PCBOX_HOLOGRAM);
        loop();
        localWindowDeleteAll();
        if (mReliveHallLoaded) { GSfsysFree(FSYS_GROUP_ID_RELIVEHALL_MENU); GSresFreeGroup(FSYS_GROUP_ID_RELIVEHALL_MENU); }
        if (mPokemonLoaded) { GSfsysFree(FSYS_GROUP_ID_PCBOX_MENU); GSresFreeGroup(FSYS_GROUP_ID_PCBOX_MENU); }
        break;
    }
    reliveHall->checkWithBackupSet();
    CAnt::systemFree();
    GSfloorPop();
}

}
