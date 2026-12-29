#include <string.h>
#include <Pokemon.h>
#include <menuModel.h>
#include <hero.h>
#include <PokemonStatus.h>
#include <CState.h>
#include <menuSeqBios.h>
#include <menuItemBios.h>
#include <window.h>
#include <fade.h>
#include <time.h>
#include <GSsnd.h>
#include <soundIds.h>
#include <GSmodel.h>
#include <GSres.h>
#include <GSfsys.h>
#include <GSthread.h>
#include <camera.h>
#include <floor.h>
#include <floorManager.h>
#include <fsysResourceIds.h>
#include <memcard.h>
#include <gamedata.h>
#include <menuSub.h>
#include <menuPocketTool.h>
#include <winMsg.h>
#include <menu.h>
#include <menuDataBios.h>
#include <menuFace.h>
#include <itemDataBios.h>
#include <menuPokemonChange.h>
#include <menuPokemon.h>
#include <menuPokemonMessages.h>
#include <menuPtSpriteWork.h>
#include <menuGBA.h>
#include <menuCBRule.h>
#include <menuCB_Sub1.h>
#include <GSmsg.h>
#include <savedata.h>
#include <hsdRandom.h>
#include <pokemonBios.h>
#include <pokemonEvolution.h>
#include <pokemonDataBios.h>
#include <pokemonDB.h>
#include <darkPokemon.h>
#include <gbaCommand.h>
#include <memo.h>
#include <msgctrl.h>
#include <scriptModel.h>
#include <dolphin/dvd.h>
#include <libc/math.h>
#include <pokecolo.h>
#include <waza.h>

namespace {
static const s32 CHANGE_WINDOW_PARAM_PLAYER = 0;

enum PokemonChangeGlyph {
    CHANGE_GLYPH_MALE = 0x2642,
    CHANGE_GLYPH_FEMALE = 0x2640
};

enum PokemonChangeResourceGroup {
    CHANGE_BACKGROUND_RESOURCE_GROUP = 0x37C,
    CHANGE_RESOURCE_GROUP = 0x88C
};

enum PokemonChangeMessage {
    CHANGE_MSG_EGG = 1387,
    CHANGE_MSG_CORRUPT,
    CHANGE_MSG_YES = 17002,
    CHANGE_MSG_NO,
    CHANGE_MSG_LEVEL = 17007,
    CHANGE_MSG_NOT_READY_DETAIL = 17045,
    CHANGE_MSG_PARTY_TOO_SMALL = 50306,
    CHANGE_MSG_PARTY_SHADOW_RESTRICTED,
    CHANGE_MSG_PARTY_ITEM_RESTRICTED,
    CHANGE_MSG_SAVE_BEFORE_EXCHANGE = 50318,
    CHANGE_MSG_SELECT_POKEMON = 50321,
    CHANGE_MSG_EGG_STATUS_RESTRICTED,
    CHANGE_MSG_CORRUPT_STATUS_RESTRICTED,
    CHANGE_MSG_ACTION_STATUS,
    CHANGE_MSG_ACTION_EXCHANGE,
    CHANGE_MSG_ITEM_EXCHANGE_RESTRICTED,
    CHANGE_MSG_SHADOW_EXCHANGE_RESTRICTED,
    CHANGE_MSG_NO_REMAINING_BATTLE_POKEMON,
    CHANGE_MSG_CONFIRM_EXIT,
    CHANGE_MSG_FIRST_DEPARTURE,
    CHANGE_MSG_SECOND_DEPARTURE,
    CHANGE_MSG_EXCHANGE_COMPLETE,
    CHANGE_MSG_TRADE_SAVE_IN_PROGRESS,
    CHANGE_MSG_TRADE_SAVE_FAILED,
    CHANGE_MSG_EXCHANGE_FAILED,
    CHANGE_MSG_TRADE_SAVE_COMPLETE,
    CHANGE_MSG_EXCHANGE_AGAIN,
    CHANGE_MSG_EXIT,
    CHANGE_MSG_CONNECTION_LOST,
    CHANGE_MSG_NO_EXCHANGE_POKEMON = 50341,
    CHANGE_MSG_PARTY_INVALID = 50343,
    CHANGE_MSG_PARTY_DATA_RESTRICTED = 50346,
    CHANGE_MSG_DATA_EXCHANGE_RESTRICTED,
    CHANGE_MSG_ACTION_CANCEL
};

enum PokemonChangeCapacity {
    CHANGE_PARTY_CAPACITY = 6,
    CHANGE_FACE_CAPACITY = 13,
    CHANGE_MENU_CAPACITY = 8,
    CHANGE_ACTION_CAPACITY = 3
};

enum enumPlayerIndex { PLAYER_LOCAL, PLAYER_GBA, PLAYER_COUNT };
enum enumMenuState {
    MENU_CLOSED, MENU_BACKGROUND, MENU_CONNECT, MENU_SELECT_FIRST,
    MENU_SELECT_SECOND, MENU_CONFIRM, MENU_EXCHANGE
};
enum MENU_POKEMONCHANGE_USERTYPE { USER_LOCAL, USER_GBA };
enum PokemonChangeState {
    STATE_IDLE, STATE_START, STATE_SAVE_ERROR, STATE_CONNECTION_ERROR, STATE_EXIT,
    STATE_CONNECT, STATE_SELECT_START, STATE_SELECT_FIRST, STATE_FIRST_SELECTED,
    STATE_FIRST_CANCEL, STATE_FIRST_STATUS, STATE_FIRST_EXCHANGE,
    STATE_SELECT_SECOND, STATE_SECOND_SELECTED, STATE_SECOND_STATUS,
    STATE_SECOND_EXCHANGE, STATE_SECOND_DECIDE_WAIT, STATE_CONFIRM_EXCHANGE,
    STATE_EXCHANGE_START, STATE_EXCHANGE_MAIN, STATE_EXCHANGE_OK,
    STATE_EVOLUTION, STATE_SAVE_REPORT, STATE_CHECK_NEXT
};
enum PokemonExchangeState {
    POKEMON_INVALID, POKEMON_CORRUPT, POKEMON_EGG, POKEMON_SHADOW,
    POKEMON_ITEM_RESTRICTED, POKEMON_EVENT_RESTRICTED,
    POKEMON_DATA_RESTRICTED, POKEMON_EXCHANGE_OK
};

struct PokemonFaceList {
    Pokemon* mPokemon[CHANGE_FACE_CAPACITY];
    unsigned long mIndex;
};

class CMenuPokemonChange {
public:
    enumMenuState mMenuState;
    long mMenus[CHANGE_MENU_CAPACITY];
    Hero* mHero;
    Hero mGbaHero;
    enumPlayerIndex mPlayerIndex;
    CState mState;
    long mOpeningMenu;
    void* mSaveData;
    bool mPlayerReady[PLAYER_COUNT];
    unsigned long mBgModelID;
    _GSmodel* mBgModel;
    long mCursor[PLAYER_COUNT];
    long mStatusIndex;
    MENU_MODEL mPokemonModels[PLAYER_COUNT];
    long mGbaPreEvolutionSpecies;
    u64 mDrawTime;
    bool mSelectionActive;
    u8 mReopenSelection;

    inline Hero* getHero(enumPlayerIndex player)
    {
        if (player == PLAYER_LOCAL)
            return mHero;
        else
            return &mGbaHero;
    }

    inline Pokemon* getPokemon(long index);

    inline Pokemon* getSelectPokemon(long player)
    {
        return getPokemon(mCursor[player]);
    }

    inline void releasePokemonModels()
    {
        for (long player = 0; player < PLAYER_COUNT; ++player) {
            menuModelFree(&mPokemonModels[player]);
            menuModelTerm(&mPokemonModels[player]);
        }
    }

    inline void loadPokemonModels(tagMENU_ITEM_DATA* item)
    {
        for (long player = 0; player < PLAYER_COUNT; ++player) {
            menuModelInit(&mPokemonModels[player], item->mWidth, item->mHeight);
            menuModelLoad(&mPokemonModels[player], getPokemon(mCursor[player]));
            menuModelCheck(&mPokemonModels[player], 1);
        }
    }

    inline long getHeroPokemonIndex(long index)
    {
        if (index >= getQuantityHeroPokemon(PLAYER_LOCAL))
            index -= getQuantityHeroPokemon(PLAYER_LOCAL);
        return index;
    }
    inline void loadSelectedPokemonModels(long menu, unsigned long itemID)
    {
        tagMENU_ITEM_DATA* item = menuPtItemGetByMenuIdAndItemId(menu, itemID, 0);
        for (long player = 0; player < PLAYER_COUNT; ++player) {
            menuModelInit(&mPokemonModels[player], item->mWidth, item->mHeight);
            menuModelLoad(&mPokemonModels[player], getPokemon(mCursor[player]));
            menuModelCheck(&mPokemonModels[player], 1);
        }
    }
    inline float calcAnimationTimeRate0to1(float seconds);
    inline float calcAnimationTimeRate0to1to0(float seconds);

    bool pokemonExchangeCheck(enumPlayerIndex);
    bool pokmonSelectCheck(enumPlayerIndex);
    bool isPokemonLookAbleStatus(long);
    void stateFunctionError(Pokemon*, unsigned long);
    void stateFunctionCheckNext();
    bool gbaConnectionCheckIsError();
    void stateFunctionSaveReport();
    void stateFunctionEvolution();
    void _pokemonChangeEvolutionEffect(Pokemon*, MENU_POKEMONCHANGE_USERTYPE,
                                       u16, POKEMON_EVOLUTION_INFO);
    void stateFunctionExChangeOK();
    void stateFunctionExChangeMain();
    void stateFunctionExChangeStart();
    void stateFunctionConfirmExChange();
    void stateFunctionSelectPokemon2DecideAfterWait();
    void stateFunctionSelectPokemon2PokeExChange();
    void stateFunctionSelectPokemon2CheckStatus();
    void stateFunctionSelectPokemon2Selected();
    void stateFunctionSelectPokemon2Main();
    void stateFunctionSelectPokemon1PokeExChange();
    void stateFunctionSelectPokemon1CheckStatus();
    void stateFunctionSelectPokemon1Chanceld();
    void stateFunctionSelectPokemon1Selected();
    void stateFunctionSelectPokemon1Main();
    void stateFunctionSelectPokemonStart();
    void stateFunctionSelectPokemon2Reset();
    void stateFunctionCheckconnection();
    void selectItemHookPrime(tagWINDOW_WORK*, tagSPRITE_WORK*, unsigned long);
    void selectItemHook(tagWINDOW_WORK*, tagSPRITE_WORK*);
    void selectDrawHook(tagWINDOW_WORK*);
    void ctrlHook(tagWINDOW_WORK*);
    long getQuantityAllPokemon();
    int getQuantityHeroPokemon(enumPlayerIndex);
    long selectPokemonMenuOpen();
    void waitMenuOpen();
    void oneMenuLoad(long);
    void menuStateChange(enumMenuState);
    void bgDrawFadeIn(float);
    void bgDrawFadeIn();
    u8 bgDrawFadeIsLive();
    void bgDrawFadeOut();
    void setMenuByTbl(long*);
    void requestPokemonFaceLoad();
    Pokemon* pokemonStatusCallback(Pokemon*, MENU_POKEMON_CB_TYPE, enumPlayerIndex);
    long pokemonStatusSearch(long, long);
    void menuPokemonStatusExecute(enumPlayerIndex);
    void loop();
    void main();
    void bgModelRelease();
    void bgModelLoad();
    void init();
};

CMenuPokemonChange MenuPokemonChange;

inline Pokemon* CMenuPokemonChange::getPokemon(long index)
{
    enumPlayerIndex player = PLAYER_LOCAL;
    if (index >= getQuantityHeroPokemon(PLAYER_LOCAL)) {
        index -= getQuantityHeroPokemon(PLAYER_LOCAL);
        player = PLAYER_GBA;
    }
    Hero* hero;
    if (player == PLAYER_LOCAL)
        hero = mHero;
    else
        hero = &mGbaHero;
    return hero->getPokemon(index);
}

static const unsigned long TRADE_SAVE_COMPLETION_WAIT_FRAME_LIMIT = 60;
static const GBAChannel TRADE_GBA_PORT = GBA_CHANNEL_2;
static const u16 EXCHANGE_FRIEND_LEVEL = 70;
static const u16 POKEMON_SPECIES_NONE = 0;
static const u16 POKEMON_SPECIES_INVALID = 0xFFFF;

enum PokemonChangeColor {
    CHANGE_COLOR_WHITE = 0xFFFFFF00,
    CHANGE_COLOR_ALPHA_MASK = 0xFF,
    CHANGE_COLOR_NORMAL = 0xFFFFFFFF,
    CHANGE_COLOR_SHADOW = 0xB473C8FF,
    CHANGE_COLOR_RESTRICTED = 0xDC6464FF,
    CHANGE_COLOR_ITEM_RESTRICTED = 0xFF0000FF
};

long _getQuantityBattleAbleWoIt(Hero* hero, long excludedSlot, enumPlayerIndex player);
bool _isPokemonExchangeAble(Pokemon* pokemon, enumPlayerIndex player);
bool _isPokemonValid(Pokemon* pokemon, enumPlayerIndex player);
bool _isPokemonBattleAble(Pokemon* pokemon, enumPlayerIndex player);
bool _pokemonChangeGetHinsi(Pokemon* pokemon);
bool _isPokemonItemExchangeOk(Pokemon* pokemon, enumPlayerIndex player);
PokemonExchangeState _getPokemonState(Pokemon* pokemon, enumPlayerIndex player);
short _selectDisplay_2p_offset();
Pokemon* pokemonChangeRequestPokemonFaceLoadCallBack(void* work);
Pokemon* _cbMenuPokemonStatus(Pokemon* pokemon, MENU_POKEMON_CB_TYPE type, long player);
void _setInfo(unsigned long message);
void _menuSetMsg(long menu, unsigned short item, unsigned long message);
void _pokemonChangeFadeIn(float duration);
void _pokemonChangeFadeOut(float duration);
void _menuWait(float duration);
bool _isTemochiPokemonCheck();

inline void selectTradeActionMessage(unsigned long first, unsigned long second, unsigned long third, long& choice)
{
    const unsigned long messages[CHANGE_ACTION_CAPACITY] = {first, second, third};
    menuOpenCustom(MENU_ID_POKEMON_CHANGE_ACTION_BACKGROUND, windowGetActiveID(), 0, 0, 0, 0);
    const MenuID menu = third == MSG_NONE ? MENU_ID_POKEMON_CHANGE_TWO_ACTIONS : MENU_ID_POKEMON_CHANGE_THREE_ACTIONS;
    menuOpenCustom(menu, windowGetActiveID(), 0, 0, 0, 0);
    if (third == MSG_NONE) {
        _menuSetMsg(menu, MX_ITEM_TRADE_TWO_ACTION_LABEL_1, first);
        _menuSetMsg(menu, MX_ITEM_TRADE_TWO_ACTION_LABEL_2, second);
    } else {
        _menuSetMsg(menu, MX_ITEM_TRADE_THREE_ACTION_LABEL_1, first);
        _menuSetMsg(menu, MX_ITEM_TRADE_THREE_ACTION_LABEL_2, second);
        _menuSetMsg(menu, MX_ITEM_TRADE_THREE_ACTION_LABEL_3, third);
    }
    windowCheckCursor(menu, true);
    choice = windowGetValue(menu);
    menuClose(menu);
    menuClose(MENU_ID_POKEMON_CHANGE_ACTION_BACKGROUND);
    if (choice == WINDOW_RESULT_CANCELLED)
        choice = third == MSG_NONE ? 1 : 2;
    choice = messages[choice];
}

long _actionSelect2or3(unsigned long first, unsigned long second, unsigned long third);

inline unsigned long randomRange(unsigned long limit);
}

extern "C" u8 menuPokemonChangeCursor(u8 sex, Pokemon* pokemon)
{
    u16* nextCharacter;
    u16 character;
    u16 ownCount;
    u16 otherCount;
    u16* nickname = reinterpret_cast<u16*>(pokemonGetStatus(pokemon, 0, POKEMON_STATUS_NICKNAME, 0));
    unsigned long length = GSmsgGetCharLength(nickname);
    otherCount = 0;
    ownCount = 0;
    u16 ownSymbol;
    u16 otherSymbol;
    switch (sex) {
    case POKEMON_SEX_MALE:
        ownSymbol = CHANGE_GLYPH_MALE;
        otherSymbol = CHANGE_GLYPH_FEMALE;
        break;
    case POKEMON_SEX_FEMALE:
        ownSymbol = CHANGE_GLYPH_FEMALE;
        otherSymbol = CHANGE_GLYPH_MALE;
        break;
    default:
        return sex;
    }
    nextCharacter = nickname;
    for (unsigned long i = 0; i < length; ++i) {
        character = *nextCharacter;
        if (ownSymbol == character)
            ++ownCount;
        if (otherSymbol == character)
            ++otherCount;
        ++nextCharacter;
    }
    if (otherCount == 0 && ownCount != 0)
        return 2;
    return sex;
}

extern "C" void menuPokemonChangeWindowCursor(tagWINDOW_WORK* window)
{
    if (!winSeqCheckMove(window->mMenuID)) {
        u16 primary = winSysWork.mKey.mKeyOn;
        u16 secondary = winSysWork2.mKey.mKeyOn;
        u16 combined = primary | secondary;
        if ((combined & WINDOW_KEY_DIRECTION_HORIZONTAL) != 0 &&
            (combined & WINDOW_KEY_DIRECTION_VERTICAL) != 0) {
            u16 primaryRepeat = winSysWork.mKey.mKeyRepeat;
            u16 secondaryRepeat = winSysWork2.mKey.mKeyRepeat;
            winSysWork.mKey.mKeyOn = primary & WINDOW_KEY_DIRECTION_HORIZONTAL;
            winSysWork.mKey.mKeyRepeat = primaryRepeat & WINDOW_KEY_DIRECTION_HORIZONTAL;
            winSysWork2.mKey.mKeyOn = secondary & WINDOW_KEY_DIRECTION_HORIZONTAL;
            winSysWork2.mKey.mKeyRepeat = secondaryRepeat & WINDOW_KEY_DIRECTION_HORIZONTAL;
            menuCursorNormal(window, 1);
            winSysWork.mKey.mKeyOn = primary & WINDOW_KEY_DIRECTION_VERTICAL;
            winSysWork.mKey.mKeyRepeat = primaryRepeat & WINDOW_KEY_DIRECTION_VERTICAL;
            winSysWork2.mKey.mKeyOn = secondary & WINDOW_KEY_DIRECTION_VERTICAL;
            winSysWork2.mKey.mKeyRepeat = secondaryRepeat & WINDOW_KEY_DIRECTION_VERTICAL;
            menuCursorNormal(window, 1);
            winSysWork.mKey.mKeyOn = primary;
            winSysWork.mKey.mKeyRepeat = primaryRepeat;
            winSysWork2.mKey.mKeyOn = secondary;
            winSysWork2.mKey.mKeyRepeat = secondaryRepeat;
        } else {
            menuCursorNormal(window, 1);
        }
    }
}

extern "C" long menuPokemonChangeWindowHook(tagWINDOW_WORK* window)
{
    MenuPokemonChange.ctrlHook(window);
    return 0;
}

extern "C" void menuPokemonChangeItemHook(tagWINDOW_WORK* window, tagSPRITE_WORK* sprite)
{
    MenuPokemonChange.selectItemHook(window, sprite);
}

extern "C" void menuPokemonChangeDraw(tagWINDOW_WORK* window)
{
    MenuPokemonChange.selectDrawHook(window);
}

extern "C" __declspec(export) void menuPokemonChangeExit() {}

extern "C" __declspec(export) void menuPokemonChangeMain()
{
    MenuPokemonChange.main();
}

extern "C" __declspec(export) void menuPokemonChangeInit()
{
    floorMapSetDisp(0);
    scriptModelStopMotion(FSYS_RESOURCE_ID_POKEMON_TRADE_EXCHANGE_MODEL);
}

extern "C" void menuPokemonChange()
{
    unsigned long group;
    if (_isTemochiPokemonCheck()) {
        group = GSfloorGetCurrentFloorGroupID();
        winMsgOpenWithSE(WINMSG_WINDOW_FIELD, CHANGE_MSG_SAVE_BEFORE_EXCHANGE, 1, 0, 2);
        if (menuSubOpenYesNoField() == 0) {
            long nextFloor = floorGetNextFloorID();
            gamedatasaveSetStatus(0, 5, nextFloor);
            long result = memcardTaskCall(MEMCARD_TASK_WRITE, WINMSG_WINDOW_MENU, 0);
            winMsgClose(1);
            if (result == 4) {
                GSfloorPush(FLOOR_ID_POKEMON_TRADE);
                floorWaitForChange();
            }
            return;
        }
    }
    winMsgClose(1);
    GSthreadUnblockGroup(group);
}

namespace {

inline PokemonFaceList& getPokemonFaceList()
{
    static PokemonFaceList stPokemonListFace;
    return stPokemonListFace;
}

inline unsigned long randomRange(unsigned long limit)
{
    return ((HSD_Rand() << 16) | HSD_Rand()) % limit;
}

bool _isTemochiPokemonCheck()
{
    Hero* hero = Hero::getHeroPtr();
    long slot = 0;
    long exchangeableCount = 0;
    long counts[POKEMON_EXCHANGE_OK + 1];
    memset(counts, 0, sizeof(counts));
    do {
        Pokemon* pokemon = hero->getPokemon(slot);
        if (_isPokemonExchangeAble(pokemon, PLAYER_LOCAL))
            ++exchangeableCount;
        ++counts[_getPokemonState(pokemon, PLAYER_LOCAL)];
        if (!_isPokemonValid(pokemon, PLAYER_LOCAL))
            break;
        ++slot;
    } while (slot < CHANGE_PARTY_CAPACITY);
    if (slot <= 1) {
        GSsndPlayNow(SOUND_SE_MENU_ERROR);
        winMsgOpenWithSE(WINMSG_WINDOW_FIELD, CHANGE_MSG_PARTY_TOO_SMALL, 1, 0, 2);
        winMsgClose(1);
        return false;
    }
    if (exchangeableCount == 0) {
        unsigned long message = CHANGE_MSG_NO_EXCHANGE_POKEMON;
        if (counts[POKEMON_SHADOW])
            message = CHANGE_MSG_PARTY_SHADOW_RESTRICTED;
        else if (counts[POKEMON_ITEM_RESTRICTED])
            message = CHANGE_MSG_PARTY_ITEM_RESTRICTED;
        else if (counts[POKEMON_EGG] || counts[POKEMON_CORRUPT])
            message = CHANGE_MSG_PARTY_INVALID;
        else if (counts[POKEMON_EVENT_RESTRICTED] || counts[POKEMON_DATA_RESTRICTED])
            message = CHANGE_MSG_PARTY_DATA_RESTRICTED;
        GSsndPlayNow(SOUND_SE_MENU_ERROR);
        winMsgOpenWithSE(WINMSG_WINDOW_FIELD, message, 1, 0, 2);
        winMsgClose(1);
        return false;
    }
    return true;
}

bool CMenuPokemonChange::pokemonExchangeCheck(enumPlayerIndex player)
{
    Pokemon* pokemon = getPokemon(mCursor[player]);
    switch (_getPokemonState(pokemon, player)) {
    case POKEMON_INVALID:
    case POKEMON_CORRUPT:
    case POKEMON_EGG:
        break;
    case POKEMON_SHADOW:
        stateFunctionError(pokemon, CHANGE_MSG_SHADOW_EXCHANGE_RESTRICTED);
        return false;
    case POKEMON_ITEM_RESTRICTED:
        stateFunctionError(pokemon, CHANGE_MSG_ITEM_EXCHANGE_RESTRICTED);
        return false;
    case POKEMON_EVENT_RESTRICTED:
    case POKEMON_DATA_RESTRICTED:
        stateFunctionError(pokemon, CHANGE_MSG_DATA_EXCHANGE_RESTRICTED);
        return false;
    case POKEMON_EXCHANGE_OK:
        break;
    }
    Hero* hero = getHero(player);
    long excludedSlot = mCursor[player];
    if (excludedSlot >= getQuantityHeroPokemon(PLAYER_LOCAL))
        excludedSlot -= getQuantityHeroPokemon(PLAYER_LOCAL);
    if (_getQuantityBattleAbleWoIt(hero, excludedSlot, player) == 0) {
        stateFunctionError(pokemon, CHANGE_MSG_NO_REMAINING_BATTLE_POKEMON);
        return false;
    }
    return true;
}

bool CMenuPokemonChange::pokmonSelectCheck(enumPlayerIndex player)
{
    Pokemon* pokemon = getSelectPokemon(player);
    if (isPokemonLookAbleStatus(mCursor[player]))
        return true;
    switch (_getPokemonState(pokemon, player)) {
    case POKEMON_EGG:
        stateFunctionError(pokemon, CHANGE_MSG_EGG_STATUS_RESTRICTED);
        break;
    case POKEMON_CORRUPT:
        stateFunctionError(pokemon, CHANGE_MSG_CORRUPT_STATUS_RESTRICTED);
        break;
    }
    return false;
}

bool CMenuPokemonChange::isPokemonLookAbleStatus(long index)
{
    Pokemon* pokemon = getPokemon(index);
    switch (_getPokemonState(pokemon,
        index >= getQuantityHeroPokemon(PLAYER_LOCAL) ? PLAYER_GBA : PLAYER_LOCAL)) {
    case POKEMON_CORRUPT:
    case POKEMON_EGG:
        return false;
    }
    return true;
}

void CMenuPokemonChange::stateFunctionError(Pokemon* pokemon, unsigned long message)
{
    u16* nickname = pokemon_GetNickname(pokemon);
    msgctrlSetValue(MSGCTRL_VALUE_POKEMON, reinterpret_cast<unsigned long>(nickname));
    _setInfo(message);
    GSsndPlayNow(SOUND_SE_MENU_ERROR);
    _menuWait(1.5f);
    _setInfo(MSG_NONE);
    if (mState.mCurrent >= STATE_SELECT_SECOND) {
        mState.mNext = STATE_SELECT_SECOND;
        memset(mState.mWork, 0, sizeof(mState.mWork));
    } else {
        mState.mNext = STATE_SELECT_FIRST;
        memset(mState.mWork, 0, sizeof(mState.mWork));
    }
}

void CMenuPokemonChange::stateFunctionCheckNext()
{
    winMsgOpen(WINMSG_WINDOW_MENU, CHANGE_MSG_EXCHANGE_AGAIN, 0, 0);
    s8 again = menuSubOpenYesNo(MENU_SUB_YES_NO_DIALOG, -1, -1, 0);
    winMsgClose(1);
    _menuWait(0.5f);
    bgDrawFadeOut();
    releasePokemonModels();
    if (again == 0) {
        mState.mNext = STATE_SELECT_START;
        memset(mState.mWork, 0, sizeof(mState.mWork));
    } else {
        mState.mNext = STATE_SAVE_ERROR;
        memset(mState.mWork, 0, sizeof(mState.mWork));
    }
}

bool CMenuPokemonChange::gbaConnectionCheckIsError()
{
    if (!gbaCommandIsConnected(TRADE_GBA_PORT)) {
        menuSetEnablePort(1);
        GSsndPlayNow(SOUND_SE_MENU_ERROR);
        winMsgOpen(WINMSG_WINDOW_MENU, CHANGE_MSG_CONNECTION_LOST, 1, 0);
        mState.mNext = STATE_SAVE_ERROR;
        memset(mState.mWork, 0, sizeof(mState.mWork));
        return true;
    }
    return false;
}

void CMenuPokemonChange::stateFunctionSaveReport()
{
    u8 gbaPrepared;
    u8 saved;
    saved = 0;
    gbaPrepared = 0;
    winMsgOpen(WINMSG_WINDOW_MENU, CHANGE_MSG_TRADE_SAVE_IN_PROGRESS, 1, 1);
    Pokemon* pokemon = getPokemon(mCursor[PLAYER_GBA]);
    long slot = getHeroPokemonIndex(mCursor[PLAYER_GBA]);
    if (!gbaCommandChangePokemon(TRADE_GBA_PORT, pokemon, slot, mGbaPreEvolutionSpecies)) {
        memcardSetupTask(MEMCARD_TASK_TRADE_SAVE, WINMSG_WINDOW_MENU, 0);
        long result;
        do {
            if (!gbaPrepared && memcardCheckTaskWaitGBA()) {
                long prepared = gbaCommandChangePokemonIsPrepared(TRADE_GBA_PORT);
                if (prepared >= 0) {
                    if (prepared)
                        memcardUnlockWaitGBA(0);
                    else
                        memcardUnlockWaitGBA(1);
                    gbaPrepared = 1;
                }
            }
            GSthreadSwitch();
            result = memcardGetTaskResult();
        } while (result == MEMCARD_RESULT_PENDING);
        gbaCommandSetKeyState(TRADE_GBA_PORT, GBA_KEY_COMMAND_READ);
        memcardFinalizeTask();
        if (result == MEMCARD_RESULT_WRITTEN)
            saved = 1;
    }
    if (!gbaPrepared || !saved) {
        memcpy(savedataGetStatus(0, SAVE_DATA_IMAGE), mSaveData, SAVE_DATA_IMAGE_SIZE);
        GSsndPlayNow(SOUND_SE_MENU_ERROR);
        winMsgOpen(WINMSG_WINDOW_MENU, CHANGE_MSG_TRADE_SAVE_FAILED, 1, 0);
        winMsgClose(1);
        releasePokemonModels();
        mState.mNext = STATE_CONNECTION_ERROR;
        memset(mState.mWork, 0, sizeof(mState.mWork));
    } else {
        unsigned long wait = randomRange(TRADE_SAVE_COMPLETION_WAIT_FRAME_LIMIT);
        while (wait--)
            GSthreadSwitch();
        winMsgOpen(WINMSG_WINDOW_MENU, CHANGE_MSG_TRADE_SAVE_COMPLETE, 1, 0);
        winMsgClose(1);
        mState.mNext = STATE_CHECK_NEXT;
        memset(mState.mWork, 0, sizeof(mState.mWork));
    }
}

void CMenuPokemonChange::stateFunctionEvolution()
{
    mGbaPreEvolutionSpecies = 0;
    u8 evolves = 0;
    u16 additionalSpecies;
    POKEMON_EVOLUTION_INFO firstInfo;
    POKEMON_EVOLUTION_INFO secondInfo;
    u16 firstSpecies = pokemonEvolutionCheck(getPokemon(mCursor[PLAYER_LOCAL]),
                                             EVOLUTION_CHECK_COMMUNICATION, 0, &additionalSpecies, &firstInfo);
    if (firstSpecies != POKEMON_SPECIES_NONE && firstSpecies != POKEMON_SPECIES_INVALID)
        evolves = 1;
    u16 secondSpecies = pokemonEvolutionCheck(getPokemon(mCursor[PLAYER_GBA]),
                                              EVOLUTION_CHECK_COMMUNICATION, 0, &additionalSpecies, &secondInfo);
    if (secondSpecies != POKEMON_SPECIES_NONE && secondSpecies != POKEMON_SPECIES_INVALID) {
        evolves = 1;
        mGbaPreEvolutionSpecies = pokemonBiosGetPokemonDataId(getPokemon(mCursor[PLAYER_GBA]));
    }
    if (evolves) {
        _pokemonChangeFadeOut(0.3f);
        menuStateChange(MENU_CLOSED);
        releasePokemonModels();
        bgModelRelease();
        GSthreadSwitch();
        _pokemonChangeFadeIn(0.0f);
        _pokemonChangeEvolutionEffect(getPokemon(mCursor[PLAYER_LOCAL]), USER_GBA, firstSpecies, firstInfo);
        _pokemonChangeEvolutionEffect(getPokemon(mCursor[PLAYER_GBA]), USER_LOCAL, secondSpecies, secondInfo);
        _pokemonChangeFadeOut(0.0f);
        bgModelLoad();
        loadSelectedPokemonModels(MENU_ID_TRADE_PREVIEW, MX_ITEM_TRADE_PREVIEW_POKEMON_MODEL);
        menuStateChange(MENU_EXCHANGE);
        _pokemonChangeFadeIn(0.3f);
        for (long i = 0; i < 2; ++i) {
            Pokemon* pokemon = getPokemon(mCursor[i]);
            menuFaceLoad(pokemon, 0, 0);
            while (!menuFaceSearchEnable(menuFaceGetID(pokemon)))
                GSthreadSwitch();
        }
    }
    mState.mNext = STATE_SAVE_REPORT;
    memset(mState.mWork, 0, sizeof(mState.mWork));
}

void CMenuPokemonChange::_pokemonChangeEvolutionEffect(Pokemon* pokemon,
    MENU_POKEMONCHANGE_USERTYPE owner, u16 species, POKEMON_EVOLUTION_INFO info)
{
    if (species != POKEMON_SPECIES_NONE && species != POKEMON_SPECIES_INVALID) {
        switch (owner) {
        case USER_LOCAL:
            pokemonEvolutionAll(pokemon, species, 0, &info, 0, 0, 0, 1);
            break;
        case USER_GBA:
            pokemonEvolutionAll(pokemon, species, 0, &info, 0, 1, 0, 1);
            break;
        }
    }
}

void CMenuPokemonChange::stateFunctionExChangeOK()
{
    pokemonBiosSetFriend(getPokemon(mCursor[0]), EXCHANGE_FRIEND_LEVEL);
    pokemonBiosSetFriend(getPokemon(mCursor[1]), EXCHANGE_FRIEND_LEVEL);
    memoDataSet(0, getPokemon(mCursor[0]));
    const u16* localName = (const u16*)heroGetStatus(mHero, HERO_STATUS_NAME, 0);
    const u16* gbaName = (const u16*)heroGetStatus(&mGbaHero, HERO_STATUS_NAME, 0);
    u16* firstNickname = pokemon_GetNickname(getPokemon(mCursor[0]));
    u16* secondNickname = pokemon_GetNickname(getPokemon(mCursor[1]));
    msgctrlSetValue(MSGCTRL_VALUE_MESSAGE_STRING, (unsigned long)localName);
    msgctrlSetValue(MSGCTRL_VALUE_MESSAGE_STRING2, (unsigned long)gbaName);
    msgctrlSetValue(MSGCTRL_VALUE_POKEMON, (unsigned long)firstNickname);
    msgctrlSetValue(MSGCTRL_VALUE_POKEMON2, (unsigned long)secondNickname);
    winMsgOpen(WINMSG_WINDOW_MENU, CHANGE_MSG_EXCHANGE_COMPLETE, 1, 0);
    winMsgClose(1);
    mState.mNext = STATE_EVOLUTION;
    memset(mState.mWork, 0, sizeof(mState.mWork));
}

void CMenuPokemonChange::stateFunctionExChangeMain()
{
    static Pokemon pokemon;
    pokemonInit(&pokemon);
    Pokemon* selected[PLAYER_COUNT];
    for (long player = 0; player < PLAYER_COUNT; ++player)
        selected[player] = getPokemon(mCursor[player]);
    DarkPokemon* darkPokemon = selected[0]->getDarkPokemon();
    if (darkPokemon)
        darkPokemon->setPlace(DARK_POKEMON_WHERE_EXCHANGED, 0);
    pokemonBiosCopy(&pokemon, selected[1]);
    pokemonBiosCopy(selected[1], selected[0]);
    pokemonBiosCopy(selected[0], &pokemon);
    bgDrawFadeIn(2.0f);
    _pokemonChangeFadeOut(0.0f);
    _pokemonChangeFadeIn(1.0f);
    cameraPlayAnime(floorGetCurrentGroupID(), FSYS_RESOURCE_ID_POKEMON_TRADE_EXCHANGE_CAMERA, 0.0f, false);
    GSthreadSwitch();
    GSsndPlayNow(SOUND_SE_POKEMON_EXCHANGE);
    floorMapSetDisp(1);
    scriptModelSetMotion(FSYS_RESOURCE_ID_POKEMON_TRADE_EXCHANGE_MODEL, 0, 0, 0);
    _pokemonChangeFadeIn(3.0f);
    cameraWaitSyncAnime(1);
    _pokemonChangeFadeOut(0.7f);
    floorMapSetDisp(0);
    loadSelectedPokemonModels(MENU_ID_TRADE_PREVIEW, MX_ITEM_TRADE_PREVIEW_POKEMON_MODEL);
    menuStateChange(MENU_EXCHANGE);
    _pokemonChangeFadeIn(0.15f);
    mState.mNext = STATE_EXCHANGE_OK;
    memset(mState.mWork, 0, sizeof(mState.mWork));
}

void CMenuPokemonChange::stateFunctionExChangeStart()
{
    loadSelectedPokemonModels(MENU_ID_TRADE_PREVIEW, MX_ITEM_TRADE_PREVIEW_POKEMON_MODEL);
    menuStateChange(MENU_EXCHANGE);
    bgDrawFadeIn();
    _menuWait(1.0f);
    const u16* localName = (const u16*)heroGetStatus(mHero, HERO_STATUS_NAME, 0);
    const u16* gbaName = (const u16*)heroGetStatus(&mGbaHero, HERO_STATUS_NAME, 0);
    u16* firstNickname = pokemon_GetNickname(getPokemon(mCursor[0]));
    u16* secondNickname = pokemon_GetNickname(getPokemon(mCursor[1]));
    msgctrlSetValue(MSGCTRL_VALUE_MESSAGE_STRING, (unsigned long)gbaName);
    msgctrlSetValue(MSGCTRL_VALUE_MESSAGE_STRING2, (unsigned long)localName);
    msgctrlSetValue(MSGCTRL_VALUE_POKEMON, (unsigned long)firstNickname);
    msgctrlSetValue(MSGCTRL_VALUE_POKEMON2, (unsigned long)secondNickname);
    winMsgOpen(WINMSG_WINDOW_MENU, CHANGE_MSG_FIRST_DEPARTURE, 1, 0);
    winMsgOpen(WINMSG_WINDOW_MENU, CHANGE_MSG_SECOND_DEPARTURE, 1, 0);
    winMsgClose(1);
    bgDrawFadeOut();
    releasePokemonModels();
    menuStateChange(MENU_BACKGROUND);
    mState.mNext = STATE_EXCHANGE_MAIN;
    memset(mState.mWork, 0, sizeof(mState.mWork));
}

void CMenuPokemonChange::stateFunctionConfirmExChange()
{
    mPlayerReady[0] = 0;
    mPlayerReady[1] = 0;
    menuStateChange(MENU_CONFIRM);
    bgDrawFadeIn();
    menuSetEnablePort(3);
    bool localReady = false;
    bool gbaReady = false;
    while (!localReady || !gbaReady) {
        unsigned long localKeys = windowGetPortKeyInfo(1)->mKeyTrg;
        unsigned long gbaKeys = windowGetPortKeyInfo(2)->mKeyTrg;
        if (gbaConnectionCheckIsError())
            goto cleanup;
        if (GSfsysGetDriveStatus() != DVD_STATE_COVER_OPEN) {
            if (localKeys & WINDOW_KEY_ACCEPT) {
                if (!localReady)
                    GSsndPlayNow(SOUND_SE_MENU_CONFIRM);
                localReady = 1;
            } else if (localKeys & WINDOW_KEY_CANCEL) {
                GSsndPlayNow(SOUND_SE_MENU_CANCEL);
                if (!localReady)
                    break;
                localReady = 0;
            }
            if (gbaKeys & WINDOW_KEY_ACCEPT) {
                if (!gbaReady)
                    GSsndPlayNow(SOUND_SE_MENU_CONFIRM);
                gbaReady = 1;
            } else if (gbaKeys & WINDOW_KEY_CANCEL) {
                GSsndPlayNow(SOUND_SE_MENU_CANCEL);
                if (!gbaReady)
                    break;
                gbaReady = 0;
            }
        }
        GSthreadSwitch();
        mPlayerReady[0] = localReady;
        mPlayerReady[1] = gbaReady;
    }
    mPlayerReady[0] = localReady;
    mPlayerReady[1] = gbaReady;
    if (!localReady || !gbaReady) {
        mState.mNext = STATE_SELECT_FIRST;
        memset(mState.mWork, 0, sizeof(mState.mWork));
    } else {
        void* saveData = savedataGetStatus(0, SAVE_DATA_IMAGE);
        memcpy(mSaveData, saveData, SAVE_DATA_IMAGE_SIZE);
        mState.mNext = STATE_EXCHANGE_START;
        memset(mState.mWork, 0, sizeof(mState.mWork));
    }
cleanup:
    bgDrawFadeOut();
    releasePokemonModels();
    menuSetEnablePort(1);
}

void CMenuPokemonChange::stateFunctionSelectPokemon2DecideAfterWait()
{
    _menuWait(0.6f);
    tagMENU_ITEM_DATA* item = menuPtItemGetByMenuIdAndItemId(MENU_ID_POKEMON_CHANGE_CONFIRM, MX_ITEM_TRADE_CONFIRM_POKEMON_MODEL, 0);
    loadPokemonModels(item);
    bgDrawFadeOut();
    mState.mNext = STATE_CONFIRM_EXCHANGE;
    memset(mState.mWork, 0, sizeof(mState.mWork));
}

void CMenuPokemonChange::stateFunctionSelectPokemon2PokeExChange()
{
    if (pokemonExchangeCheck(PLAYER_GBA)) {
        mState.mNext = STATE_SECOND_DECIDE_WAIT;
        memset(mState.mWork, 0, sizeof(mState.mWork));
    }
}

void CMenuPokemonChange::stateFunctionSelectPokemon2CheckStatus()
{
    _pokemonChangeFadeOut(0.3f);
    menuStateChange(MENU_CLOSED);
    menuSetEnablePort(2);
    menuPokemonStatusExecute(PLAYER_GBA);
    menuSetEnablePort(1);
    mReopenSelection = true;
    menuStateChange(MENU_SELECT_SECOND);
    waitMenuOpen();
    _pokemonChangeFadeIn(0.3f);
    fadeCheck(1);
    if (menuGetLastError() == MENU_ERROR_CONTROLLER_DISCONNECTED) {
        GSsndPlayNow(SOUND_SE_MENU_ERROR);
        winMsgOpen(WINMSG_WINDOW_MENU, CHANGE_MSG_CONNECTION_LOST, 1, 0);
        mState.mNext = STATE_SAVE_ERROR;
        memset(mState.mWork, 0, sizeof(mState.mWork));
    } else {
        mState.mNext = STATE_SECOND_SELECTED;
        memset(mState.mWork, 0, sizeof(mState.mWork));
    }
}

void CMenuPokemonChange::stateFunctionSelectPokemon2Selected()
{
    if (!pokmonSelectCheck(PLAYER_GBA))
        return;
    menuSetEnablePort(2);
    long slot = mCursor[mPlayerIndex];
    enumPlayerIndex owner = slot >= getQuantityHeroPokemon(PLAYER_LOCAL) ? PLAYER_GBA : PLAYER_LOCAL;
    long choice;
    if (owner == mPlayerIndex)
        choice = _actionSelect2or3(CHANGE_MSG_ACTION_STATUS, CHANGE_MSG_ACTION_EXCHANGE, CHANGE_MSG_ACTION_CANCEL);
    else
        choice = _actionSelect2or3(CHANGE_MSG_ACTION_STATUS, CHANGE_MSG_ACTION_CANCEL, MSG_NONE);
    menuSetEnablePort(1);
    if (gbaConnectionCheckIsError())
        return;
    switch (choice) {
    case CHANGE_MSG_ACTION_STATUS:
        mState.mNext = STATE_SECOND_STATUS;
        memset(mState.mWork, 0, sizeof(mState.mWork));
        break;
    case CHANGE_MSG_ACTION_EXCHANGE:
        mState.mNext = STATE_SECOND_EXCHANGE;
        memset(mState.mWork, 0, sizeof(mState.mWork));
        break;
    case CHANGE_MSG_ACTION_CANCEL:
        mState.mNext = STATE_SELECT_SECOND;
        memset(mState.mWork, 0, sizeof(mState.mWork));
        break;
    }
}

void CMenuPokemonChange::stateFunctionSelectPokemon2Main()
{
    mPlayerIndex = PLAYER_GBA;
    menuSetEnablePort(2);
    menuStateChange(MENU_SELECT_SECOND);
    mSelectionActive = true;
    windowCheckCursor(MENU_ID_POKEMON_CHANGE_HOOK, 1);
    mSelectionActive = false;
    menuSetEnablePort(1);
    if (!gbaConnectionCheckIsError()) {
        long selection = windowGetValue(MENU_ID_POKEMON_CHANGE_HOOK);
        if (selection == WINDOW_RESULT_CANCELLED || selection >= getQuantityAllPokemon()) {
            mState.mNext = STATE_SELECT_FIRST;
            memset(mState.mWork, 0, sizeof(mState.mWork));
        } else {
            mCursor[mPlayerIndex] = selection;
            mState.mNext = STATE_SECOND_SELECTED;
            memset(mState.mWork, 0, sizeof(mState.mWork));
        }
    }
}

void CMenuPokemonChange::stateFunctionSelectPokemon1PokeExChange()
{
    if (pokemonExchangeCheck(PLAYER_LOCAL)) {
        mState.mNext = STATE_SELECT_SECOND;
        memset(mState.mWork, 0, sizeof(mState.mWork));
        stateFunctionSelectPokemon2Reset();
    }
}

void CMenuPokemonChange::stateFunctionSelectPokemon1CheckStatus()
{
    _pokemonChangeFadeOut(0.3f);
    menuStateChange(MENU_CLOSED);
    menuPokemonStatusExecute(PLAYER_LOCAL);
    mReopenSelection = true;
    menuStateChange(MENU_SELECT_FIRST);
    waitMenuOpen();
    _pokemonChangeFadeIn(0.3f);
    fadeCheck(1);
    mState.mNext = STATE_FIRST_SELECTED;
    memset(mState.mWork, 0, sizeof(mState.mWork));
}

void CMenuPokemonChange::stateFunctionSelectPokemon1Chanceld()
{
    _setInfo(CHANGE_MSG_CONFIRM_EXIT);
    long choice = _actionSelect2or3(CHANGE_MSG_YES, CHANGE_MSG_NO, MSG_NONE);
    _setInfo(MSG_NONE);
    switch (choice) {
    case CHANGE_MSG_YES:
        mState.mNext = STATE_SAVE_ERROR;
        memset(mState.mWork, 0, sizeof(mState.mWork));
        break;
    case CHANGE_MSG_NO:
        mState.mNext = STATE_SELECT_FIRST;
        memset(mState.mWork, 0, sizeof(mState.mWork));
        break;
    }
}

void CMenuPokemonChange::stateFunctionSelectPokemon1Selected()
{
    if (!pokmonSelectCheck(PLAYER_LOCAL))
        return;
    long slot = mCursor[mPlayerIndex];
    enumPlayerIndex owner = slot >= getQuantityHeroPokemon(PLAYER_LOCAL) ? PLAYER_GBA : PLAYER_LOCAL;
    long choice;
    if (owner == mPlayerIndex)
        choice = _actionSelect2or3(CHANGE_MSG_ACTION_STATUS, CHANGE_MSG_ACTION_EXCHANGE, CHANGE_MSG_ACTION_CANCEL);
    else
        choice = _actionSelect2or3(CHANGE_MSG_ACTION_STATUS, CHANGE_MSG_ACTION_CANCEL, MSG_NONE);
    switch (choice) {
    case CHANGE_MSG_ACTION_STATUS:
        mState.mNext = STATE_FIRST_STATUS;
        memset(mState.mWork, 0, sizeof(mState.mWork));
        break;
    case CHANGE_MSG_ACTION_EXCHANGE:
        mState.mNext = STATE_FIRST_EXCHANGE;
        memset(mState.mWork, 0, sizeof(mState.mWork));
        break;
    case CHANGE_MSG_ACTION_CANCEL:
        mState.mNext = STATE_SELECT_FIRST;
        memset(mState.mWork, 0, sizeof(mState.mWork));
        break;
    }
}

void CMenuPokemonChange::stateFunctionSelectPokemon1Main()
{
    stateFunctionSelectPokemon2Reset();
    mPlayerIndex = PLAYER_LOCAL;
    if (bgDrawFadeIsLive()) {
        menuStateChange(MENU_CONNECT);
        bgDrawFadeIn();
    }
    menuStateChange(MENU_SELECT_FIRST);
    mSelectionActive = true;
    windowCheckCursor(MENU_ID_POKEMON_CHANGE_HOOK, 1);
    mSelectionActive = false;
    long selection = windowGetValue(MENU_ID_POKEMON_CHANGE_HOOK);
    if (selection == WINDOW_RESULT_CANCELLED || selection >= getQuantityAllPokemon()) {
        mState.mNext = STATE_FIRST_CANCEL;
        memset(mState.mWork, 0, sizeof(mState.mWork));
    } else {
        mCursor[mPlayerIndex] = selection;
        mState.mNext = STATE_FIRST_SELECTED;
        memset(mState.mWork, 0, sizeof(mState.mWork));
    }
}

void CMenuPokemonChange::stateFunctionSelectPokemonStart()
{
    mCursor[PLAYER_LOCAL] = 0;
    mCursor[PLAYER_GBA] = getQuantityHeroPokemon(PLAYER_LOCAL);
    mState.mNext = mState.mCurrent + 1;
    memset(mState.mWork, 0, sizeof(mState.mWork));
}

void CMenuPokemonChange::stateFunctionSelectPokemon2Reset()
{
    mCursor[PLAYER_GBA] = getQuantityHeroPokemon(PLAYER_LOCAL);
}

void CMenuPokemonChange::stateFunctionCheckconnection()
{
    Hero* heroes[4] = {0};
    heroes[1] = &mGbaHero;
    if (openMenuGBA(MENU_GBAC_TYPE_1GBA, MENU_GBAC_FLAG_CHANGE | MENU_GBAC_FLAG_RETRY, heroes) < 0) {
        mState.mNext = STATE_EXIT;
        memset(mState.mWork, 0, sizeof(mState.mWork));
    } else {
        requestPokemonFaceLoad();
        mState.mNext = mState.mCurrent + 1;
        memset(mState.mWork, 0, sizeof(mState.mWork));
    }
}

inline float CMenuPokemonChange::calcAnimationTimeRate0to1(float seconds)
{
    unsigned long periodFrames = seconds * GSgfxVideoGetVsyncRate();
    unsigned long frame = mDrawTime % periodFrames;
    return static_cast<float>(frame) / periodFrames;
}

inline float CMenuPokemonChange::calcAnimationTimeRate0to1to0(float seconds)
{
    return sin(M_PI * calcAnimationTimeRate0to1(seconds));
}

void CMenuPokemonChange::selectItemHookPrime(tagWINDOW_WORK* window, tagSPRITE_WORK* sprite, unsigned long itemID)
{
    long playerValue = windowGetParam(window, CHANGE_WINDOW_PARAM_PLAYER);
    enumPlayerIndex player = static_cast<enumPlayerIndex>(playerValue);
    Hero* hero = getHero(player);
    Pokemon* selectedPokemon = getPokemon(mCursor[player]);
    u8 alpha = window->mRgba.mColorA;
    sprite->mRgba.mAlpha = alpha;
    unsigned long textColor = CHANGE_COLOR_WHITE | (alpha & CHANGE_COLOR_ALPHA_MASK);
    const unsigned long opaqueAlpha = MENU_ITEM_ALPHA_OPAQUE;
    const unsigned long minCursorAlpha = 50;
    u8 cursorAlpha;
    if (mState.mCurrent == STATE_SECOND_SELECTED || mState.mCurrent == STATE_FIRST_SELECTED) {
        cursorAlpha = opaqueAlpha;
    } else {
        unsigned long pulseAlpha = minCursorAlpha + (opaqueAlpha - minCursorAlpha) * calcAnimationTimeRate0to1to0(1.0f);
        cursorAlpha = (sprite->mRgba.mAlpha * pulseAlpha) / opaqueAlpha;
    }
    switch (itemID) {
    case MX_ITEM_TRADE_PARTY_SLOT_PORTRAIT_1:
    case MX_ITEM_TRADE_PARTY_SLOT_PORTRAIT_2:
    case MX_ITEM_TRADE_PARTY_SLOT_PORTRAIT_3:
    case MX_ITEM_TRADE_PARTY_SLOT_PORTRAIT_4:
    case MX_ITEM_TRADE_PARTY_SLOT_PORTRAIT_5:
    case MX_ITEM_TRADE_PARTY_SLOT_PORTRAIT_6: {
        long slot = menuPtSpriteWorkGetIndexFromId(window, sprite, MX_ITEM_TRADE_PARTY_SLOT_PORTRAIT_1);
        Pokemon* pokemon = hero->getPokemon(slot);
        if (_isPokemonValid(pokemon, player)) {
            menuFaceDisp(window, sprite, pokemon);
            winSpriteSetDisp(sprite, true);
        } else {
            winSpriteSetDisp(sprite, false);
        }
        break;
    }
    case MX_ITEM_TRADE_PARTY_SLOT_BACKGROUND_1:
    case MX_ITEM_TRADE_PARTY_SLOT_BACKGROUND_2:
    case MX_ITEM_TRADE_PARTY_SLOT_BACKGROUND_3:
    case MX_ITEM_TRADE_PARTY_SLOT_BACKGROUND_4:
    case MX_ITEM_TRADE_PARTY_SLOT_BACKGROUND_5:
    case MX_ITEM_TRADE_PARTY_SLOT_BACKGROUND_6: {
        long slot = menuPtSpriteWorkGetIndexFromId(window, sprite, MX_ITEM_TRADE_PARTY_SLOT_BACKGROUND_1);
        Pokemon* pokemon = hero->getPokemon(slot);
        switch (_getPokemonState(pokemon, player)) {
        case POKEMON_INVALID:
        case POKEMON_ITEM_RESTRICTED:
        case POKEMON_EXCHANGE_OK:
            sprite->mColor = CHANGE_COLOR_NORMAL;
            break;
        case POKEMON_SHADOW:
            sprite->mColor = CHANGE_COLOR_SHADOW;
            break;
        default:
            sprite->mColor = CHANGE_COLOR_RESTRICTED;
            break;
        }
        break;
    }
    case MX_ITEM_TRADE_PARTY_SLOT_HELD_ITEM_ICON_1:
    case MX_ITEM_TRADE_PARTY_SLOT_HELD_ITEM_ICON_2:
    case MX_ITEM_TRADE_PARTY_SLOT_HELD_ITEM_ICON_3:
    case MX_ITEM_TRADE_PARTY_SLOT_HELD_ITEM_ICON_4:
    case MX_ITEM_TRADE_PARTY_SLOT_HELD_ITEM_ICON_5:
    case MX_ITEM_TRADE_PARTY_SLOT_HELD_ITEM_ICON_6: {
        long slot = menuPtSpriteWorkGetIndexFromId(window, sprite, MX_ITEM_TRADE_PARTY_SLOT_HELD_ITEM_ICON_1);
        Pokemon* pokemon = hero->getPokemon(slot);
        u16 heldItem = ITEM_NONE;
        if (_isPokemonValid(pokemon, player))
            heldItem = pokemonBiosGetItemDataId(pokemon);
        sprite->mColor = CHANGE_COLOR_NORMAL;
        if (heldItem != ITEM_NONE && !_isPokemonItemExchangeOk(pokemon, player))
            sprite->mColor = CHANGE_COLOR_ITEM_RESTRICTED;
        winSpriteSetDisp(sprite, heldItem != ITEM_NONE);
        break;
    }
    case MX_ITEM_TRADE_PARTY_SLOT_SEX_1:
    case MX_ITEM_TRADE_PARTY_SLOT_SEX_2:
    case MX_ITEM_TRADE_PARTY_SLOT_SEX_3:
    case MX_ITEM_TRADE_PARTY_SLOT_SEX_4:
    case MX_ITEM_TRADE_PARTY_SLOT_SEX_5:
    case MX_ITEM_TRADE_PARTY_SLOT_SEX_6: {
        long slot = menuPtSpriteWorkGetIndexFromId(window, sprite, MX_ITEM_TRADE_PARTY_SLOT_SEX_1);
        Pokemon* pokemon = hero->getPokemon(slot);
        unsigned long message = MSG_NONE;
        switch (_getPokemonState(pokemon, player)) {
        case POKEMON_INVALID:
        case POKEMON_CORRUPT:
        case POKEMON_EGG:
            break;
        default:
            switch (menuPokemonChangeCursor(menuSubGetPokemonSexForFightDisp(pokemon), pokemon)) {
            case POKEMON_SEX_MALE: message = MSG_SEX_MALE; break;
            case POKEMON_SEX_FEMALE: message = MSG_SEX_FEMALE; break;
            }
            break;
        }
        if (message) {
            msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)GSmsgGetStringPtr(message));
            GSmsgPrint2(window->mLayerID, 0, 0, textColor, MSG_PRINT_TEXT);
            winSpriteSetDisp(sprite, true);
        } else {
            winSpriteSetDisp(sprite, false);
        }
        break;
    }
    case MX_ITEM_TRADE_PARTY_SLOT_NICKNAME_1:
    case MX_ITEM_TRADE_PARTY_SLOT_NICKNAME_2:
    case MX_ITEM_TRADE_PARTY_SLOT_NICKNAME_3:
    case MX_ITEM_TRADE_PARTY_SLOT_NICKNAME_4:
    case MX_ITEM_TRADE_PARTY_SLOT_NICKNAME_5:
    case MX_ITEM_TRADE_PARTY_SLOT_NICKNAME_6: {
        long slot = menuPtSpriteWorkGetIndexFromId(window, sprite, MX_ITEM_TRADE_PARTY_SLOT_NICKNAME_1);
        Pokemon* pokemon = hero->getPokemon(slot);
        unsigned long message = MSG_POKEMON_NAME;
        switch (_getPokemonState(pokemon, player)) {
        case POKEMON_CORRUPT:
            msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)GSmsgGetStringPtr(CHANGE_MSG_CORRUPT));
            break;
        case POKEMON_EGG:
            msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)GSmsgGetStringPtr(CHANGE_MSG_EGG));
            break;
        case POKEMON_INVALID:
            message = MSG_NONE;
            break;
        default:
            {
                u16* nickname = pokemon_GetNickname(pokemon);
                msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)nickname);
            }
            break;
        }
        if (message) {
            short width = GSmsgGetMessageSize(message) >> 16;
            short x = sprite->mWidth / 2 - width / 2;
            GSmsgPrint2(window->mLayerID, x - 1, 0, textColor, MSG_POKEMON_NAME);
            winSpriteSetDisp(sprite, true);
        } else {
            winSpriteSetDisp(sprite, false);
        }
        break;
    }
    case MX_ITEM_TRADE_PARTY_TRAINER_NAME: {
        u16* name = heroBiosGetNamePtr(hero);
        msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)name);
        GSmsgPrint2(window->mLayerID, 0, 0, textColor, MSG_POKEMON_NAME);
        break;
    }
    case MX_ITEM_TRADE_ACTIVE_PANEL_BORDER_1:
    case MX_ITEM_TRADE_ACTIVE_PANEL_BORDER_2:
    case MX_ITEM_TRADE_ACTIVE_PANEL_BORDER_3:
    case MX_ITEM_TRADE_ACTIVE_PANEL_BORDER_4:
    case MX_ITEM_TRADE_ACTIVE_PANEL_BORDER_5:
    case MX_ITEM_TRADE_ACTIVE_PANEL_BORDER_6:
    case MX_ITEM_TRADE_ACTIVE_PANEL_BORDER_7:
    case MX_ITEM_TRADE_ACTIVE_PANEL_BORDER_8:
        winSpriteSetDisp(sprite, mPlayerIndex == player);
        break;
    case MX_ITEM_TRADE_SELECTED_SLOT_HIGHLIGHT_1:
    case MX_ITEM_TRADE_SELECTED_SLOT_HIGHLIGHT_2:
    case MX_ITEM_TRADE_SELECTED_SLOT_HIGHLIGHT_3:
    case MX_ITEM_TRADE_SELECTED_SLOT_HIGHLIGHT_4:
    case MX_ITEM_TRADE_SELECTED_SLOT_HIGHLIGHT_5:
    case MX_ITEM_TRADE_SELECTED_SLOT_HIGHLIGHT_6: {
        long slot = getHeroPokemonIndex(mCursor[playerValue]);
        long index = menuPtSpriteWorkGetIndexFromId(window, sprite, MX_ITEM_TRADE_SELECTED_SLOT_HIGHLIGHT_1);
        bool visible = false;
        if (slot == index) {
            long state = mState.mCurrent;
            if (player == PLAYER_LOCAL)
                visible = state >= STATE_SELECT_SECOND && state <= STATE_SECOND_DECIDE_WAIT;
            else if (player == PLAYER_GBA)
                visible = state == STATE_SECOND_DECIDE_WAIT;
        }
        winSpriteSetDisp(sprite, visible);
        break;
    }
    case MX_ITEM_TRADE_SLOT_CURSOR_1:
    case MX_ITEM_TRADE_SLOT_CURSOR_2:
    case MX_ITEM_TRADE_SLOT_CURSOR_3:
    case MX_ITEM_TRADE_SLOT_CURSOR_4:
    case MX_ITEM_TRADE_SLOT_CURSOR_5:
    case MX_ITEM_TRADE_SLOT_CURSOR_6: {
        long cursor = windowGetValue(MENU_ID_POKEMON_CHANGE_HOOK);
        long cursorSlot = cursor;
        if (cursor >= getQuantityHeroPokemon(PLAYER_LOCAL))
            cursorSlot -= getQuantityHeroPokemon(PLAYER_LOCAL);
        enumPlayerIndex cursorPlayer;
        if (cursor >= getQuantityHeroPokemon(PLAYER_LOCAL))
            cursorPlayer = PLAYER_GBA;
        else
            cursorPlayer = PLAYER_LOCAL;
        long index = menuPtSpriteWorkGetIndexFromId(window, sprite, MX_ITEM_TRADE_SLOT_CURSOR_1);
        bool drawCursor = index == cursorSlot && cursorPlayer == player
                          && mState.mCurrent != STATE_SECOND_DECIDE_WAIT
                          && index < getQuantityHeroPokemon(cursorPlayer);
        winSpriteSetDisp(sprite, drawCursor);
        sprite->mRgba.mAlpha = cursorAlpha;
        break;
    }
    case MX_ITEM_TRADE_CANCEL_LABEL:
        winSpriteSetDisp(sprite, mSelectionActive);
        if (mSelectionActive)
            menuCBMsgDrawOnSprite(window, sprite, CHANGE_MSG_ACTION_CANCEL);
        break;
    case MX_ITEM_TRADE_CANCEL_BACKGROUND:
        winSpriteSetDisp(sprite, mSelectionActive);
        break;
    case MX_ITEM_TRADE_CANCEL_CURSOR: {
        long cursor = windowGetValue(MENU_ID_POKEMON_CHANGE_HOOK);
        winSpriteSetDisp(sprite, cursor == getQuantityHeroPokemon(PLAYER_LOCAL) + getQuantityHeroPokemon(PLAYER_GBA));
        sprite->mRgba.mAlpha = cursorAlpha;
        break;
    }
    case MX_ITEM_TRADE_TWO_ACTION_HIGHLIGHT_1:
        winSpriteSetDisp(sprite, windowGetValue(window->mMenuID) == 0);
        break;
    case MX_ITEM_TRADE_TWO_ACTION_HIGHLIGHT_2:
        winSpriteSetDisp(sprite, windowGetValue(window->mMenuID) == 1);
        break;
    case MX_ITEM_TRADE_THREE_ACTION_HIGHLIGHT_1:
        winSpriteSetDisp(sprite, windowGetValue(window->mMenuID) == 0);
        break;
    case MX_ITEM_TRADE_THREE_ACTION_HIGHLIGHT_2:
        winSpriteSetDisp(sprite, windowGetValue(window->mMenuID) == 1);
        break;
    case MX_ITEM_TRADE_THREE_ACTION_HIGHLIGHT_3:
        winSpriteSetDisp(sprite, windowGetValue(window->mMenuID) == 2);
        break;
    case MX_ITEM_TRADE_CONFIRM_POKEMON_MODEL:
        if (window->mRgba.mColorA == opaqueAlpha) {
            MENU_MODEL* model = &mPokemonModels[player];
            menuModelAdjustCamera(model);
            menuModelSetSize(model, window->mScrollX + sprite->mX, sprite->mY, sprite->mWidth, sprite->mHeight);
            float zoom;
            if (pokemonBiosGetPokemonDataId(selectedPokemon) == POKEMON_DATA_ID_BELDUM)
                zoom = 0.4f;
            else
                zoom = 0.65f;
            menuModelSetZoom(model, zoom);
            menuModelRender(model);
        }
        break;
    case MX_ITEM_TRADE_CONFIRM_TRAINER_NAME:
        selectItemHookPrime(window, sprite, MX_ITEM_TRADE_PARTY_TRAINER_NAME);
        break;
    case MX_ITEM_TRADE_CONFIRM_LEVEL:
        msgctrlSetValue(MSGCTRL_VALUE_NUMBER, selectedPokemon->getLevel());
        GSmsgPrint2(window->mLayerID, 0, 0, textColor, CHANGE_MSG_LEVEL);
        break;
    case MX_ITEM_TRADE_CONFIRM_NICKNAME:
        msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)selectedPokemon->getNicknamePtr());
        switch (pokecoloGetCountryCode()) {
        case POKECOLO_COUNTRY_CODE_JAPAN:
            GSmsgPrint2(window->mLayerID, 0, 0, textColor, MSG_PRINT_TEXT);
            break;
        case POKECOLO_COUNTRY_CODE_USA:
        case POKECOLO_COUNTRY_CODE_EUROPE:
            GSmsgPrint2(window->mLayerID, 0, 0, textColor, MSG_POKEMON_NAME);
            break;
        }
        break;
    case MX_ITEM_TRADE_CONFIRM_SEX: {
        unsigned long message;
        switch (menuPokemonChangeCursor(menuSubGetPokemonSexForFightDisp(selectedPokemon), selectedPokemon)) {
        case POKEMON_SEX_MALE: message = MSG_SEX_MALE; break;
        case POKEMON_SEX_FEMALE: message = MSG_SEX_FEMALE; break;
        case POKEMON_SEX_NONE:
        default: message = MSG_NONE; break;
        }
        if (message) {
            msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)GSmsgGetStringPtr(message));
            GSmsgPrint2(window->mLayerID, 0, 0, textColor, MSG_PRINT_TEXT);
            winSpriteSetDisp(sprite, true);
        } else {
            winSpriteSetDisp(sprite, false);
        }
        break;
    }
    case MX_ITEM_TRADE_CONFIRM_SPECIES_NAME:
        msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE,
                        (unsigned long)GSmsgGetStringPtr(pokemonDataBiosGetName(selectedPokemon->getPokemonDataPtr())));
        switch (pokecoloGetCountryCode()) {
        case POKECOLO_COUNTRY_CODE_JAPAN:
            GSmsgPrint2(window->mLayerID, 0, 0, textColor, MSG_PRINT_TEXT);
            break;
        case POKECOLO_COUNTRY_CODE_USA:
        case POKECOLO_COUNTRY_CODE_EUROPE:
            GSmsgPrint2(window->mLayerID, 0, 0, textColor, MSG_POKEMON_NAME);
            break;
        }
        break;
    case MX_ITEM_TRADE_CONFIRM_MOVE_NAME_1:
    case MX_ITEM_TRADE_CONFIRM_MOVE_NAME_2:
    case MX_ITEM_TRADE_CONFIRM_MOVE_NAME_3:
    case MX_ITEM_TRADE_CONFIRM_MOVE_NAME_4: {
        long slot = menuPtSpriteWorkGetIndexFromId(window, sprite, MX_ITEM_TRADE_CONFIRM_MOVE_NAME_1);
        u16 move = pokemonBiosGetPokemonWazaDataId(selectedPokemon, slot);
        if (pokemonWazaCheckValid(selectedPokemon, slot)) {
            unsigned long message = wazaGetStatus(0, move, WAZA_FIELD_NAME, 0);
            if (message) {
                msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)GSmsgGetStringPtr(message));
                GSmsgPrintRect(window->mLayerID, 0, 0, sprite->mWidth, sprite->mHeight, textColor, MSG_POKEMON_NAME);
                winSpriteSetDisp(sprite, true);
            } else {
                winSpriteSetDisp(sprite, false);
            }
        } else {
            winSpriteSetDisp(sprite, false);
        }
        break;
    }
    case MX_ITEM_TRADE_CONFIRM_HELD_ITEM_NAME: {
        u16 heldItem = pokemonGetSoubiItemDataId(selectedPokemon);
        if (heldItem != ITEM_NONE) {
            msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE,
                            (unsigned long)GSmsgGetStringPtr(itemDataBiosGetName(itemDataBiosGetPtr(heldItem))));
            GSmsgPrint2(window->mLayerID, 0, 0, textColor, MSG_POKEMON_NAME);
            winSpriteSetDisp(sprite, true);
        } else {
            winSpriteSetDisp(sprite, false);
        }
        break;
    }
    case MX_ITEM_TRADE_CONFIRM_EXCHANGE_LABEL:
        sprite->mMsgID = CHANGE_MSG_ACTION_EXCHANGE;
        winSpriteSetDisp(sprite, !mPlayerReady[player]);
        break;
    case MX_ITEM_TRADE_CONFIRM_NOT_READY_MESSAGE:
        winSpriteSetDisp(sprite, !mPlayerReady[player]);
        sprite->mMsgID = CHANGE_MSG_NOT_READY_DETAIL;
        break;
    case MX_ITEM_TRADE_CONFIRM_WAITING_ICON_RIGHT:
        winSpriteSetDisp(sprite, !mPlayerReady[player]);
        break;
    case MX_ITEM_TRADE_CONFIRM_WAITING_ICON_LEFT:
        winSpriteSetDisp(sprite, !mPlayerReady[player]);
        break;
    case MX_ITEM_TRADE_CONFIRM_READY_BADGE:
        winSpriteSetDisp(sprite, mPlayerReady[player]);
        break;
    case MX_ITEM_TRADE_PREVIEW_POKEMON_MODEL:
        selectItemHookPrime(window, sprite, MX_ITEM_TRADE_CONFIRM_POKEMON_MODEL);
        break;
    case MX_ITEM_TRADE_PREVIEW_TRAINER_NAME:
        selectItemHookPrime(window, sprite, MX_ITEM_TRADE_PARTY_TRAINER_NAME);
        break;
    }
}

void CMenuPokemonChange::selectItemHook(tagWINDOW_WORK* window, tagSPRITE_WORK* sprite)
{
    selectItemHookPrime(window, sprite, sprite->mItemID);
}

void CMenuPokemonChange::selectDrawHook(tagWINDOW_WORK*)
{
    if (mMenuState == MENU_CLOSED)
        return;
    tagWINDOW_WORK* window = windowSearchID(MENU_ID_POKEMON_CHANGE_OVERLAY);
    if (window)
        menuPtWindowWorkDraw(window);
    window = windowSearchID(MENU_ID_POKEMON_CHANGE_PARTY);
    if (window) {
        tagSPRITE_WORK* sprite = menuPtSpriteWorkGetByItemID(window->mMenuID, MX_ITEM_TRADE_PARTY_PANEL_HEADER, 0);
        short x = window->mScrollX;
        window->mScrollX = x;
        menuPtSpriteWorkSetSpriteId(sprite, TOOL_SPRITE_PLAYER_DECIDE_07);
        windowSetParam(window, CHANGE_WINDOW_PARAM_PLAYER, PLAYER_LOCAL);
        menuPtWindowWorkDraw(window);
        window->mScrollX = _selectDisplay_2p_offset() - x;
        menuPtSpriteWorkSetSpriteId(sprite, TOOL_SPRITE_PLAYER_DECIDE_06);
        windowSetParam(window, CHANGE_WINDOW_PARAM_PLAYER, PLAYER_GBA);
        menuPtWindowWorkDraw(window);
        window->mScrollX = x;
        menuPtWindowWorkDraw(MENU_ID_POKEMON_CHANGE_INFO);
    }
    window = windowSearchID(MENU_ID_POKEMON_CHANGE_CONFIRM);
    if (window) {
        tagSPRITE_WORK* sprite = menuPtSpriteWorkGetByItemID(window->mMenuID, MX_ITEM_TRADE_CONFIRM_PANEL_HEADER, 0);
        window->mScrollX = 0;
        menuPtSpriteWorkSetSpriteId(sprite, TOOL_SPRITE_PLAYER_DECIDE_07);
        windowSetParam(window, CHANGE_WINDOW_PARAM_PLAYER, PLAYER_LOCAL);
        menuPtWindowWorkDraw(window);
        window->mScrollX = _selectDisplay_2p_offset();
        menuPtSpriteWorkSetSpriteId(sprite, TOOL_SPRITE_PLAYER_DECIDE_06);
        windowSetParam(window, CHANGE_WINDOW_PARAM_PLAYER, PLAYER_GBA);
        menuPtWindowWorkDraw(window);
    }
    window = windowSearchID(MENU_ID_TRADE_PREVIEW);
    if (window) {
        tagSPRITE_WORK* sprite = menuPtSpriteWorkGetByItemID(window->mMenuID, MX_ITEM_TRADE_PREVIEW_PANEL_HEADER, 0);
        window->mScrollX = 0;
        menuPtSpriteWorkSetSpriteId(sprite, TOOL_SPRITE_PLAYER_DECIDE_07);
        windowSetParam(window, CHANGE_WINDOW_PARAM_PLAYER, PLAYER_LOCAL);
        menuPtWindowWorkDraw(window);
        window->mScrollX = _selectDisplay_2p_offset();
        menuPtSpriteWorkSetSpriteId(sprite, TOOL_SPRITE_PLAYER_DECIDE_06);
        windowSetParam(window, CHANGE_WINDOW_PARAM_PLAYER, PLAYER_GBA);
        menuPtWindowWorkDraw(window);
    }
    mDrawTime += timeGetLastFrameTime();
}

void CMenuPokemonChange::ctrlHook(tagWINDOW_WORK* window)
{
    switch (window->mState) {
    case WINDOW_STATE_INIT:
        if (!window->mFlag) {
            switch (window->mMenuID) {
            case MENU_ID_POKEMON_CHANGE_PARTY:
            case MENU_ID_POKEMON_CHANGE_HOOK:
                winSeqSetMenu(window->mMenuID, MENU_SEQ_POKEMON_TRADE_SELECT_SLIDE_IN);
                break;
            }
            window->mFlag = 1;
        }
        break;
    case WINDOW_STATE_CLOSING:
        if (!window->mFlag)
            window->mFlag = 1;
        break;
    }
}

long CMenuPokemonChange::getQuantityAllPokemon()
{
    return getQuantityHeroPokemon(PLAYER_LOCAL) + getQuantityHeroPokemon(PLAYER_GBA);
}

int CMenuPokemonChange::getQuantityHeroPokemon(enumPlayerIndex player)
{
    Hero* hero;
    if (player == PLAYER_LOCAL)
        hero = mHero;
    else
        hero = &mGbaHero;
    long count;
    for (count = 0; count < CHANGE_PARTY_CAPACITY; ++count) {
        if (!_isPokemonValid(hero->getPokemon(count), player))
            break;
    }
    return count;
}

long CMenuPokemonChange::selectPokemonMenuOpen()
{
    enumPlayerIndex player = mPlayerIndex;
    Hero* hero;
    short offset;
    long flags;
    tagMENU_ITEM_DATA* item;
    long owner;
    windowSearchID(MENU_ID_POKEMON_CHANGE_HOOK);
    MenuData* data = menuDataBiosGetPtr(MENU_ID_POKEMON_CHANGE_HOOK);
    item = menuItemBiosGetPtr(MENU_ID_POKEMON_CHANGE_HOOK, data->mFirstItemID);
    for (owner = 0; owner < PLAYER_COUNT; ++owner) {
        if (owner == PLAYER_LOCAL)
            hero = mHero;
        else
            hero = &mGbaHero;
        for (long slot = 0; slot < CHANGE_PARTY_CAPACITY; ++slot) {
            item->mSelectFlag = _isPokemonValid(hero->getPokemon(slot), player);
            item = menuItemBiosGetPtr(MENU_ID_POKEMON_CHANGE_HOOK, item->mNextID);
        }
    }
    static u8 adjusted = 0;
    if (!adjusted) {
        adjusted = 1;
        offset = _selectDisplay_2p_offset();
        item = menuItemBiosGetPtr(MENU_ID_POKEMON_CHANGE_HOOK, MX_ITEM_TRADE_GBA_SLOT_HITBOX_1);
        for (long slot = 0; slot < CHANGE_PARTY_CAPACITY; ++slot) {
            item->mX += offset;
            item = menuItemBiosGetPtr(MENU_ID_POKEMON_CHANGE_HOOK, item->mNextID);
        }
    }
    if (mReopenSelection)
        flags = MENU_OPEN_FLAG_NO_ACTIVATE;
    else
        flags = 0;
    menuOpenCustom(MENU_ID_POKEMON_CHANGE_HOOK, windowGetActiveID(), &mCursor[player], flags, 0, 0);
    _setInfo(CHANGE_MSG_SELECT_POKEMON);
    return MENU_ID_POKEMON_CHANGE_HOOK;
}

void CMenuPokemonChange::waitMenuOpen()
{
    while (winSeqCheckMove(mOpeningMenu))
        GSthreadSwitch();
}

void CMenuPokemonChange::oneMenuLoad(long menu)
{
    mOpeningMenu = menu;
    if (menu == MENU_ID_POKEMON_CHANGE_HOOK) {
        selectPokemonMenuOpen();
    } else {
        menuOpenCustom(menu, windowGetActiveID(), 0, MENU_OPEN_FLAG_NO_ACTIVATE, 0, 0);
        menuSetDisp(menu, menu == MENU_ID_POKEMON_CHANGE_DRAW);
    }
}

void CMenuPokemonChange::menuStateChange(enumMenuState state)
{
    mMenuState = state;
    switch (state) {
    case MENU_CLOSED: {
        static long tbl[] = {0};
        setMenuByTbl(tbl);
        break;
    }
    case MENU_BACKGROUND: {
        static long tbl[] = {MENU_ID_POKEMON_CHANGE_DRAW, 0};
        setMenuByTbl(tbl);
        break;
    }
    case MENU_CONNECT: {
        static long tbl[] = {MENU_ID_POKEMON_CHANGE_DRAW, MENU_ID_POKEMON_CHANGE_OVERLAY, 0};
        setMenuByTbl(tbl);
        break;
    }
    case MENU_SELECT_FIRST:
    case MENU_SELECT_SECOND: {
        static long tbl[] = {MENU_ID_POKEMON_CHANGE_DRAW, MENU_ID_POKEMON_CHANGE_OVERLAY, MENU_ID_POKEMON_CHANGE_PARTY,
                             MENU_ID_POKEMON_CHANGE_INFO, MENU_ID_POKEMON_CHANGE_HOOK, 0};
        setMenuByTbl(tbl);
        break;
    }
    case MENU_CONFIRM: {
        static long tbl[] = {MENU_ID_POKEMON_CHANGE_DRAW, MENU_ID_POKEMON_CHANGE_OVERLAY, MENU_ID_POKEMON_CHANGE_CONFIRM, 0};
        setMenuByTbl(tbl);
        break;
    }
    case MENU_EXCHANGE: {
        static long tbl[] = {MENU_ID_POKEMON_CHANGE_DRAW, MENU_ID_POKEMON_CHANGE_OVERLAY, MENU_ID_TRADE_PREVIEW, 0};
        setMenuByTbl(tbl);
        break;
    }
    }
    mReopenSelection = false;
}

void CMenuPokemonChange::bgDrawFadeIn(float duration)
{
    tagWINDOW_WORK* window = windowSearchID(MENU_ID_POKEMON_CHANGE_FADE);
    if (window) {
        float time = 0.0f;
        while (time < duration) {
            window->mRgba.mColorA = MENU_ITEM_ALPHA_OPAQUE * (1.0f - time / duration);
            GSthreadSwitch();
            time += timeGetLastFrameSec();
        }
        window->mRgba.mColorA = 0;
        menuCloseCustom(MENU_ID_POKEMON_CHANGE_FADE, WINDOW_CLOSE_DEFAULT, true);
    }
}

void CMenuPokemonChange::bgDrawFadeIn()
{
    bgDrawFadeIn(0.3f);
}

u8 CMenuPokemonChange::bgDrawFadeIsLive()
{
    tagWINDOW_WORK* window = windowSearchID(MENU_ID_POKEMON_CHANGE_FADE);
    u8 live;
    if (window)
        live = 1;
    else
        live = 0;
    return live;
}

void CMenuPokemonChange::bgDrawFadeOut()
{
    menuOpenCustom(MENU_ID_POKEMON_CHANGE_FADE, windowGetActiveID(), 0, MENU_OPEN_FLAG_TOP_PRIORITY, 0, 0);
    menuSetDisp(MENU_ID_POKEMON_CHANGE_FADE, 1);
    tagWINDOW_WORK* window = windowSearchID(MENU_ID_POKEMON_CHANGE_FADE);
    float time = 0.0f;
    while (time < 0.3f) {
        window->mRgba.mColorA = MENU_ITEM_ALPHA_OPAQUE * (time / 0.3f);
        GSthreadSwitch();
        time += timeGetLastFrameSec();
    }
    window->mRgba.mColorA = MENU_ITEM_ALPHA_OPAQUE;
}

void CMenuPokemonChange::setMenuByTbl(long* table)
{
    unsigned long count = 0;
    for (long* next = table; *next; ++next, ++count) {}
    unsigned long common = 0;
    for (; common < CHANGE_MENU_CAPACITY; ++common) {
        if (!mMenus[common] || mMenus[common] != table[common])
            break;
    }
    unsigned long firstChanged = common;
    for (; mMenus[common] && common < CHANGE_MENU_CAPACITY; ++common) {
        long menu = mMenus[common];
        long* next = table;
        bool keep = false;
        for (; *next; ++next) {
            if (menu == *next) {
                keep = true;
                break;
            }
        }
        if (!keep)
            menuCloseCustom(menu, WINDOW_CLOSE_KEEP_CHILDREN, false);
    }
    bool opened = false;
    for (common = firstChanged; table[common] && common < CHANGE_MENU_CAPACITY; ++common) {
        oneMenuLoad(table[common]);
        opened = true;
    }
    if (!opened) {
        switch (table[count - 1]) {
        case MENU_ID_POKEMON_CHANGE_HOOK:
            oneMenuLoad(table[count - 1]);
            break;
        }
    }
    memset(mMenus, 0, sizeof(mMenus));
    memcpy(mMenus, table, (count + 1) * sizeof(long));
}

short _selectDisplay_2p_offset()
{
    MENU_ITEM_dd_* first = menuPtItemGetByMenuIdAndItemId(MENU_ID_POKEMON_CHANGE_PARTY, MX_ITEM_TRADE_PARTY_PANEL_HEADER, 0);
    MENU_ITEM_dd_* second = menuPtItemGetByMenuIdAndItemId(MENU_ID_POKEMON_CHANGE_PARTY, MX_ITEM_TRADE_PARTY_SECOND_PANEL_ANCHOR, 0);
    return second->mX - first->mX;
}

void CMenuPokemonChange::requestPokemonFaceLoad()
{
    long count = 0;
    for (enumPlayerIndex player = PLAYER_LOCAL; player < PLAYER_COUNT; player = static_cast<enumPlayerIndex>(player + 1)) {
        for (long slot = 0; slot < CHANGE_PARTY_CAPACITY; ++slot) {
            Pokemon* pokemon = getHero(player)->getPokemon(slot);
            if (_isPokemonValid(pokemon, player))
                getPokemonFaceList().mPokemon[count++] = pokemon;
        }
    }
    getPokemonFaceList().mPokemon[count] = 0;
    getPokemonFaceList().mIndex = 0;
    menuFaceLoad(0, pokemonChangeRequestPokemonFaceLoadCallBack, &getPokemonFaceList());
}

Pokemon* pokemonChangeRequestPokemonFaceLoadCallBack(void* work)
{
    PokemonFaceList* list = static_cast<PokemonFaceList*>(work);
    if (!list)
        return 0;
    if (list->mIndex >= CHANGE_FACE_CAPACITY)
        return 0;
    return list->mPokemon[list->mIndex++];
}

Pokemon* CMenuPokemonChange::pokemonStatusCallback(Pokemon*, MENU_POKEMON_CB_TYPE type,
                                                   enumPlayerIndex)
{
    getQuantityAllPokemon();
    long current = mStatusIndex;
    long index = current;
    if (type == MENU_POKEMON_CB_CURSOR_LEFT)
        index = pokemonStatusSearch(current, -1);
    else if (type == MENU_POKEMON_CB_CURSOR_RIGHT)
        index = pokemonStatusSearch(current, 1);
    mStatusIndex = index;
    enumPlayerIndex player = PLAYER_LOCAL;
    long slot = mStatusIndex;
    if (slot >= getQuantityHeroPokemon(PLAYER_LOCAL)) {
        slot -= getQuantityHeroPokemon(PLAYER_LOCAL);
        player = PLAYER_GBA;
    }
    Hero* hero;
    if (player == PLAYER_LOCAL)
        hero = mHero;
    else
        hero = &mGbaHero;
    return hero->getPokemon(slot);
}

long CMenuPokemonChange::pokemonStatusSearch(long, long step)
{
    long count = getQuantityAllPokemon();
    long slot = mStatusIndex;
    do {
        slot += step;
        if (slot < 0 || slot >= count)
            return mStatusIndex;
    } while (!isPokemonLookAbleStatus(slot));
    return slot;
}

void CMenuPokemonChange::menuPokemonStatusExecute(enumPlayerIndex player)
{
    mStatusIndex = mCursor[player];
    menuPokemonStatusOpenFromPokemonChange(getPokemon(mCursor[player]), _cbMenuPokemonStatus, player);
    mCursor[player] = mStatusIndex;
}

Pokemon* _cbMenuPokemonStatus(Pokemon* pokemon, MENU_POKEMON_CB_TYPE type, long player)
{
    return MenuPokemonChange.pokemonStatusCallback(pokemon, type,
                                                   static_cast<enumPlayerIndex>(player));
}

void CMenuPokemonChange::loop()
{
    long* stateWork = mState.mWork;
    while (true) {
        mState.update();
        switch (mState.mCurrent) {
        case STATE_START:
            mState.mNext = STATE_CONNECT;
            memset(stateWork, 0, sizeof(mState.mWork));
            break;
        case STATE_SAVE_ERROR:
            menuStateChange(MENU_CONNECT);
            bgDrawFadeIn();
            winMsgOpen(WINMSG_WINDOW_MENU, CHANGE_MSG_EXIT, 1, 0);
            winMsgClose(1);
            mState.mNext = STATE_EXIT;
            memset(stateWork, 0, sizeof(mState.mWork));
            break;
        case STATE_CONNECTION_ERROR:
            menuStateChange(MENU_CONNECT);
            bgDrawFadeIn();
            winMsgOpen(WINMSG_WINDOW_MENU, CHANGE_MSG_EXCHANGE_FAILED, 1, 0);
            winMsgClose(1);
            mState.mNext = STATE_EXIT;
            memset(stateWork, 0, sizeof(mState.mWork));
            break;
        case STATE_EXIT:
            mSaveData = memcardMemFreeForSavedata(mSaveData);
            return;
        case STATE_CONNECT:
            stateFunctionCheckconnection(); break;
        case STATE_SELECT_START:
            stateFunctionSelectPokemonStart(); break;
        case STATE_SELECT_FIRST:
            stateFunctionSelectPokemon1Main(); break;
        case STATE_FIRST_SELECTED:
            stateFunctionSelectPokemon1Selected(); break;
        case STATE_FIRST_CANCEL:
            stateFunctionSelectPokemon1Chanceld(); break;
        case STATE_FIRST_STATUS:
            stateFunctionSelectPokemon1CheckStatus(); break;
        case STATE_FIRST_EXCHANGE:
            stateFunctionSelectPokemon1PokeExChange(); break;
        case STATE_SELECT_SECOND:
            stateFunctionSelectPokemon2Main(); break;
        case STATE_SECOND_SELECTED:
            stateFunctionSelectPokemon2Selected(); break;
        case STATE_SECOND_STATUS:
            stateFunctionSelectPokemon2CheckStatus(); break;
        case STATE_SECOND_EXCHANGE:
            stateFunctionSelectPokemon2PokeExChange(); break;
        case STATE_SECOND_DECIDE_WAIT:
            stateFunctionSelectPokemon2DecideAfterWait(); break;
        case STATE_CONFIRM_EXCHANGE:
            stateFunctionConfirmExChange(); break;
        case STATE_EXCHANGE_START:
            stateFunctionExChangeStart(); break;
        case STATE_EXCHANGE_MAIN:
            stateFunctionExChangeMain(); break;
        case STATE_EXCHANGE_OK:
            stateFunctionExChangeOK(); break;
        case STATE_EVOLUTION:
            stateFunctionEvolution(); break;
        case STATE_SAVE_REPORT:
            stateFunctionSaveReport(); break;
        case STATE_CHECK_NEXT:
            stateFunctionCheckNext(); break;
        }
    }
}

void CMenuPokemonChange::main()
{
    init();
    mSaveData = memcardMemAllocForSavedata();
    mState.mNext = STATE_START;
    memset(mState.mWork, 0, sizeof(mState.mWork));
    loop();
    menuGBACSetRomVer(GBA_ROM_VERSION_UNKNOWN, GBA_ROM_ENTRY_ALL);
    _pokemonChangeFadeOut(0.3f);
    menuStateChange(MENU_CLOSED);
    while (menuFaceCheckLoading())
        GSthreadSwitch();
    bgModelRelease();
    GSfsysFree(CHANGE_RESOURCE_GROUP);
    GSresFreeGroup(CHANGE_RESOURCE_GROUP);
    if (GSfloorIsFloorPushed())
        GSfloorPop();
    else
        floorLink(floorGetPrevFloorID(), 0);
}

void CMenuPokemonChange::bgModelRelease()
{
    scriptModelClose(mBgModelID);
}

void CMenuPokemonChange::bgModelLoad()
{
    unsigned long group = floorGetCurrentGroupID();
    mBgModelID = scriptModelOpen(FSYS_RESOURCE_ID_POKEMON_TRADE_BACKGROUND_MODEL);
    mBgModel = static_cast<_GSmodel*>(GSresGetResource(group, mBgModelID));
    cameraPlayAnime(CHANGE_BACKGROUND_RESOURCE_GROUP, FSYS_RESOURCE_ID_POKEMON_TRADE_BACKGROUND_CAMERA, 0.0f, true);
    cameraSetType(CAMERA_ANIMATION);
    GSmodelSetVisibility(mBgModel, 0);
}

void CMenuPokemonChange::init()
{
    memset(this, 0, sizeof(*this));
    mHero = Hero::getHeroPtr();
    mState.init();
    fadeSet(FADE_OUT_BLACK, 0.0f);
    GSfsysReadWait(CHANGE_RESOURCE_GROUP);
    menuStateChange(MENU_CONNECT);
    bgModelLoad();
    _pokemonChangeFadeIn(0.3f);
}

long _actionSelect2or3(unsigned long first, unsigned long second, unsigned long third)
{
    long choice;
    selectTradeActionMessage(first, second, third, choice);
    return choice;
}

void _setInfo(unsigned long message)
{
    _menuSetMsg(MENU_ID_POKEMON_CHANGE_INFO, MX_ITEM_TRADE_INFO_MESSAGE, message);
}

void _menuSetMsg(long menu, unsigned short item, unsigned long message)
{
    tagWINDOW_WORK* window = windowSearchID(menu);
    tagSPRITE_WORK* sprite = windowSearchItemID(window, item);
    if (message) {
        if (window && sprite) {
            winSpriteSetDisp(sprite, true);
            sprite->mMsgID = message;
        }
    } else {
        if (window && sprite) {
            sprite->mMsgID = 0;
            winSpriteSetDisp(sprite, false);
        }
    }
}

void _pokemonChangeFadeIn(float duration)
{
    fadeSetToBlackInIfBlack(duration);
}

void _pokemonChangeFadeOut(float duration)
{
    fadeSetToBlackOutIfNotBlack(duration);
    fadeCheck(1);
}

void _menuWait(float duration)
{
    float time = 0.0f;
    while (time < duration) {
        GSthreadSwitch();
        time += timeGetLastFrameSec();
    }
}

long _getQuantityBattleAbleWoIt(Hero* hero, long excludedSlot, enumPlayerIndex player)
{
    long count = 0;
    for (long slot = 0; slot < CHANGE_PARTY_CAPACITY; ++slot) {
        if (slot != excludedSlot && _isPokemonBattleAble(hero->getPokemon(slot), player))
            ++count;
    }
    return count;
}

bool _isPokemonExchangeAble(Pokemon* pokemon, enumPlayerIndex player)
{
    return _getPokemonState(pokemon, player) == POKEMON_EXCHANGE_OK;
}

bool _isPokemonValid(Pokemon* pokemon, enumPlayerIndex player)
{
    return _getPokemonState(pokemon, player) != POKEMON_INVALID;
}

bool _isPokemonBattleAble(Pokemon* pokemon, enumPlayerIndex player)
{
    switch (_getPokemonState(pokemon, player)) {
    case POKEMON_INVALID:
    case POKEMON_CORRUPT:
    case POKEMON_EGG:
        return false;
    }
    return !_pokemonChangeGetHinsi(pokemon);
}

bool _pokemonChangeGetHinsi(Pokemon* pokemon)
{
    return pokemon->getHp() == 0;
}

bool _isPokemonItemExchangeOk(Pokemon* pokemon, enumPlayerIndex player)
{
    u16 item = pokemon->getItemDataId();
    if (item == ITEM_NONE)
        return true;
    if (player == PLAYER_LOCAL) {
        if (!itemDataBiosCheckExportable(itemDataBiosGetPtr(item)))
            return false;
    } else {
        if (!itemDataBiosCheckImportable(itemDataBiosGetPtr(item)))
            return false;
    }
    return true;
}

PokemonExchangeState _getPokemonState(Pokemon* pokemon, enumPlayerIndex player)
{
    if (!pokemon)
        return POKEMON_INVALID;
    if (pokemonBiosGetFuseiFlag(pokemon))
        return POKEMON_CORRUPT;
    if (!pokemonCheckValid(pokemon))
        return POKEMON_INVALID;
    if (pokemonBiosGetTamagoFlag(pokemon))
        return POKEMON_EGG;
    if (pokemon->isDarkPokemon())
        return POKEMON_SHADOW;
    if (!menuCBRule_CheckPokemonEventFlag(pokemon))
        return POKEMON_EVENT_RESTRICTED;
    if (!menuCBRule_CheckPokemonKind(pokemon, POKEMON_CONDITION_ILLEGAL))
        return POKEMON_DATA_RESTRICTED;
    if (_isPokemonItemExchangeOk(pokemon, player))
        return POKEMON_EXCHANGE_OK;
    return POKEMON_ITEM_RESTRICTED;
}

}
