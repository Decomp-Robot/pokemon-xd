#include <esaba.h>
#include <menu.h>
#include <app/menu/menuNintendoWarning.h>
#include <dbgMenu.h>
#include <menuIds.h>
#include <GSflag.h>
#include <GSthread.h>
#include <Pokemon.h>
#include <pokemonBios.h>
#include <gamedata.h>
#include <hero.h>
#include <WorldMap.h>
#include <types.h>
#include <winSprite.h>
#include <menuSub.h>
#include <menuInterrupt.h>
#include <menuMoveDemo.h>
#include <menuOrre.h>
#include <fightEncountData.h>
#include <menuScript.h>
#include <menuMewWaza.h>
#include <darkPokemon.h>
#include <floorManager.h>
#include <heroBios.h>
#include <savedata.h>
#include <memo.h>
#include <menuPcBox.h>
#include <app/pcbox/pcbox.h>
#include <menuPokemon.h>
#include <menuPokemonChange.h>
#include <menuPokemonStatus.h>
#include <menuPocketTool.h>
#include <menuBattleDisk.h>
#include <menuShop.h>
#include <menuNameEntry.h>
#include <app/d2present/d2present.h>
#include <evolution.h>
#include <fade.h>
#include <messageIds.h>
#include <msgctrl.h>
#include <reliveHall.h>
#include <undertaker.h>
#include <waza.h>

struct WorldMapMenuArg {
    u16 mMapIndex;
    u16 mFlagValue;
    u16 mMapCount;
};

static u32 _undertakerFloorID[8];

#define TEST_ENCOUNT_MAX 28
u16 _testEncount[TEST_ENCOUNT_MAX] = {
    FIGHT_ENCOUNT_ID_UNK_87, FIGHT_ENCOUNT_ID_UNK_88, FIGHT_ENCOUNT_ID_UNK_89,
    FIGHT_ENCOUNT_ID_UNK_90, FIGHT_ENCOUNT_ID_UNK_91, FIGHT_ENCOUNT_ID_UNK_92,
    FIGHT_ENCOUNT_ID_UNK_93, FIGHT_ENCOUNT_ID_UNK_94, FIGHT_ENCOUNT_ID_UNK_95,
    FIGHT_ENCOUNT_ID_UNK_96, FIGHT_ENCOUNT_ID_UNK_97, FIGHT_ENCOUNT_ID_UNK_98,
    FIGHT_ENCOUNT_ID_UNK_99, FIGHT_ENCOUNT_ID_UNK_100, FIGHT_ENCOUNT_ID_UNK_101,
    FIGHT_ENCOUNT_ID_UNK_102, FIGHT_ENCOUNT_ID_UNK_103, FIGHT_ENCOUNT_ID_UNK_104,
    FIGHT_ENCOUNT_ID_UNK_105, FIGHT_ENCOUNT_ID_UNK_106, FIGHT_ENCOUNT_ID_UNK_107,
    FIGHT_ENCOUNT_ID_UNK_108, FIGHT_ENCOUNT_ID_UNK_109, FIGHT_ENCOUNT_ID_UNK_110,
    FIGHT_ENCOUNT_ID_UNK_111, FIGHT_ENCOUNT_ID_UNK_112, FIGHT_ENCOUNT_ID_UNK_113,
    FIGHT_ENCOUNT_ID_UNK_114,
};

static WorldMapMenuArg _debugWorldMapData;
static u32 _undertakerFloorCount;
static s32 _esabaPlace;
static u16 _esabaSelectPokemon;

static const s16 NUMBER_INPUT_X = 50;
static const s16 NUMBER_INPUT_Y = 50;

#define UNDERTAKER_ICON_FLAG 1453

void _pokemonCreate(Pokemon *pokemon, u16 species, u32 rnd);
void _esabaSetPokemon(long place, long species);
void _dbgMenuMenuTestPdaFlagSet(u32 flag);
u16 _getDPPokemonID(long darkID);
void _setDPStatus(long darkID, darkPokemonStatus status);
darkPokemonStatus _getDPStatus(long darkID);

s32 _getWorldMapFlagData(long mapIndex)
{
    WorldMapMapData *map = worldmapXD_data;

    map += mapIndex;

    if (map->mFlagID == 0) {
        return -1;
    }
    return GSflagGet(map->mFlagID);
}

void _setWorldMapFlagData(long mapIndex, long value)
{
    WorldMapMapData *map = worldmapXD_data;

    map += mapIndex;

    if (map->mFlagID != 0) {
        GSflagSet(map->mFlagID, value);
    }
}

extern "C" s32 dbgMenuMenuTestUsohachi2(void)
{
    menuScriptUsohachi2();
    return 0;
}

extern "C" s32 dbgMenuMenuTestUsohachi(void)
{
    menuScriptUsohachi();
    return 0;
}

extern "C" s32 dbgMenuMenuTestWorlMapShow(void)
{
    s32 result;

    _debugWorldMapData.mMapIndex = 0;
    _debugWorldMapData.mFlagValue = 0;
    _debugWorldMapData.mMapCount = (u16)*worldmapXD_data_number;

    result = menuOpenCustom(MENU_ID_DEBUG_WORLDMAP_SHOW, windowGetActiveID(), 0, 0, 1, 1,
                            &_debugWorldMapData);
    menuClose(MENU_ID_DEBUG_WORLDMAP_SHOW);
    menuCloseSync(MENU_ID_DEBUG_WORLDMAP_SHOW, 1);

    if (result >= 0) {
        menuScriptOpenWorldMap(_debugWorldMapData.mMapIndex);
    }
    return 0;
}

extern "C" s32 dbgMenuMenuWorldMapCursor(tagWINDOW_WORK *window)
{
    tagWINDOW_KEY *key = windowGetKeyInfo();
    WorldMapMenuArg *arg = (WorldMapMenuArg *)window->mArg;

    if (window->mMenuID != MENU_ID_DEBUG_WORLDMAP_SHOW) {
        if (key->mKeyRepeat & 0x1) {
            if (--window->mCursor.y < 0) {
                window->mCursor.y = 0;
            }
        } else if (key->mKeyRepeat & 0x2) {
            if (++window->mCursor.y > 1) {
                window->mCursor.y = 1;
            }
        }
    }

    switch (window->mCursor.y) {
    case 0:
        if (key->mKeyRepeat & 0x8) {
            if (arg->mMapIndex < (u16)(arg->mMapCount - 1)) {
                arg->mMapIndex++;
            }
        } else if (key->mKeyRepeat & 0x4) {
            if (arg->mMapIndex != 0) {
                arg->mMapIndex--;
            }
        }
        break;

    case 1: {
        s32 flagValue = _getWorldMapFlagData(arg->mMapIndex);

        if (flagValue < 0) {
            break;
        }
        if (key->mKeyRepeat & 0x8) {
            if (flagValue < 2) {
                flagValue++;
            }
        } else if (key->mKeyRepeat & 0x4) {
            if (flagValue != 0) {
                flagValue--;
            }
        }
        _setWorldMapFlagData(arg->mMapIndex, flagValue);
        break;
    }
    }
    return 0;
}

extern "C" s32 dbgMenuMenuTestWorlMapFlagSet(void)
{
    _debugWorldMapData.mMapIndex = 0;
    _debugWorldMapData.mFlagValue = 0;
    _debugWorldMapData.mMapCount = (u16)*worldmapXD_data_number;

    while (menuOpenCustom(MENU_ID_DEBUG_WORLDMAP_FLAG_SET, windowGetActiveID(), 0, 0, 1, 1,
                          &_debugWorldMapData) != -1) {
    }
    menuClose(MENU_ID_DEBUG_WORLDMAP_FLAG_SET);
    menuCloseSync(MENU_ID_DEBUG_WORLDMAP_FLAG_SET, 1);
    return 0;
}

extern "C" s32 dbgMenuEsabaDebugCursor(tagWINDOW_WORK *window)
{
    tagWINDOW_KEY *key = windowGetKeyInfo();
    u16 count = esabaGetPokemonMax((u16)_esabaPlace);

    if (key->mKeyRepeat & 0x5) {
        if (--window->mCursor.y < 0) {
            window->mCursor.y = 0;
        }
    } else if (key->mKeyRepeat & 0xA) {
        u16 maxRow = count + 3;

        if (++window->mCursor.y >= maxRow) {
            window->mCursor.y = (s16)(maxRow - 1);
        }
    }
    return 0;
}

extern "C" s32 dbgMenuUnderTakerebugCursor(tagWINDOW_WORK *window)
{
    tagWINDOW_KEY *key = windowGetKeyInfo();

    _undertakerFloorCount = undertakerGetPlace(_undertakerFloorID);
    if (_undertakerFloorCount != 0) {
        if (key->mKeyRepeat & 0x5) {
            if (--window->mCursor.y < 0) {
                window->mCursor.y = 0;
            }
        } else if (key->mKeyRepeat & 0xA) {
            if (++window->mCursor.y >= _undertakerFloorCount) {
                window->mCursor.y = (s16)(_undertakerFloorCount - 1);
            }
        }
    }
    return 0;
}

extern "C" s32 dbgMenuMenuTestNintendoWarning(void)
{
    menuNintendoWarning();
    return 0;
}

extern "C" s32 dbgMenuMenuUnderTakerIconAppear(void)
{
    s32 place = menuOpenCustom(MENU_ID_DEBUG_UNDERTAKER_PLACE, windowGetActiveID(), 0, 0, 1, 0);

    if (place >= 0 && _undertakerFloorID[place] != 0) {
        undertakerSetPlace(_undertakerFloorID[place]);
    }
    menuClose(MENU_ID_DEBUG_UNDERTAKER_PLACE);
    menuCloseSync(MENU_ID_DEBUG_UNDERTAKER_PLACE, 1);
    return place < 0;
}

extern "C" s32 dbgMenuMenuUnderTakerIconFlagOnOff(void)
{
    if (GSflagTest(UNDERTAKER_ICON_FLAG)) {
        GSflagOff(UNDERTAKER_ICON_FLAG);
    } else {
        GSflagOn(UNDERTAKER_ICON_FLAG);
    }
    return 0;
}

extern "C" s32 dbgMenuMenuUnderTakerIconOnOff(void)
{
    menuIntUnderTakerOpenIcon();
    return 0;
}

extern "C" s32 dbgMenuMenuUnderTakerDisp(void)
{
    if (menuIsCheck(MENU_ID_DEBUG_UNDERTAKER_DISP)) {
        menuClose(MENU_ID_DEBUG_UNDERTAKER_DISP);
    } else {
        menuOpenCustom(MENU_ID_DEBUG_UNDERTAKER_DISP, 0, 0, 0, 1, 0);
    }
    return 0;
}

extern "C" s32 dbgMenuMenuUnderTakerOnOff(void)
{
    long flag = undertakerGetStartFlagID();

    if (GSflagTest(flag)) {
        GSflagOff(flag);
    } else {
        GSflagOn(flag);
    }
    return 0;
}

extern "C" s32 dbgMenuMenuTestInfoRelive(void)
{
    menuScriptInfoRelive(0, 1);
    return 0;
}

extern "C" s32 dbgMenuMenuTestInfoEsa(void)
{
    menuScriptInfoEsa();
    return 0;
}

extern "C" s32 dbgMenuMenuEsabaDisp(void)
{
    if (menuIsCheck(MENU_ID_DEBUG_ESABA_DISP)) {
        menuClose(MENU_ID_DEBUG_ESABA_DISP);
    } else {
        menuOpenCustom(MENU_ID_DEBUG_ESABA_DISP, 0, 0, 0, 1, 0);
    }
    return 0;
}

extern "C" s32 dbgMenuMenuTestEsabaPokemon(void)
{
    u32 select[] = {MSG_POKESPOT_GENERATE_POKEMON, MSG_POKESPOT_USE_TRAINER_RND};
    Pokemon pokemon;
    u32 trainerRnd;
    u32 rnd;
    s32 result;

    _esabaSelectPokemon = 0;
    trainerRnd = heroGetStatus(0, HERO_STATUS_TRAINER_RND, 0);

    result = menuOpenCustom(MENU_ID_DEBUG_POKESPOT, windowGetActiveID(), 0, 0, 1, 0);
    if (result > 0) {
        if (_esabaSelectPokemon == POKEMON_SPECIES_USOHACHI ||
            _esabaSelectPokemon == POKEMON_SPECIES_GONBE) {
            _esabaSetPokemon(_esabaPlace, _esabaSelectPokemon);
        } else {
            switch (menuSubOpenSelect2(0, select, 2, 150, 150, 0, 2, 1)) {
            case 0:
                _esabaSetPokemon(_esabaPlace, _esabaSelectPokemon);
                _pokemonCreate(&pokemon, _esabaSelectPokemon, trainerRnd);
                rnd = pokemonCreateRndFit(&pokemon, -1, -1, 0, trainerRnd);
                esabaSetPokemonRnd(_esabaPlace, rnd);
                break;

            case 1:
                _esabaSetPokemon(_esabaPlace, _esabaSelectPokemon);
                esabaSetPokemonRnd(_esabaPlace, trainerRnd);
                break;
            }
        }
    } else if (result == 0) {
        _esabaSetPokemon(_esabaPlace, _esabaSelectPokemon);
    }
    menuClose(MENU_ID_DEBUG_POKESPOT);
    menuCloseSync(MENU_ID_DEBUG_POKESPOT, 1);
    return result < 0;
}

void _pokemonCreate(Pokemon *pokemon, u16 species, u32 rnd)
{
    u32 rndValue;

    pokemonCreate(pokemon, species, 10, gamedataGetStatus(0, GAMEDATA_STATUS_ATTEST));
    rndValue = memoDataGetPokemonRndFromID(0, species);
    pokemonBiosSetRnd(pokemon, rndValue);
    pokemonBiosSetCatchTrainerRnd(pokemon, rnd);
}

void _esabaSetPokemon(long place, long species)
{
    esabaSetPokemon((u16)_esabaPlace, _esabaSelectPokemon);
}

extern "C" s32 dbgMenuMenuTestEsabaGet(void)
{
    esabaGet(_esabaPlace);
    return 0;
}

extern "C" s32 dbgMenuMenuTestEsabaPut(void)
{
    esabaPut(_esabaPlace);
    return 0;
}

extern "C" s32 dbgMenuMenuTestEsabaSet(void)
{
    esabaSet(_esabaPlace);
    return 0;
}

extern "C" s32 dbgMenuMenuSetPlace(s32, s32 place)
{
    _esabaPlace = place;
    return 1;
}

extern "C" s32 dbgMenuMenuMoveDemo(s32, s32 demo)
{
    menuMoveDemo(demo);
    return 0;
}

extern "C" s32 dbgMenuMenuTestMewWazaMenu(void)
{
    mewWazaSequence();
    return 0;
}

extern "C" s32 dbgMenuMenuTestOrreColosseumMenu(void)
{
    u32 encount = 0;

    menuSubOpenNumberInput(0, &encount, 1, NUMBER_INPUT_X, NUMBER_INPUT_Y, true);
    if (encount >= TEST_ENCOUNT_MAX) {
        encount = 0;
    }
    menuOrreColosseum(_testEncount[encount]);
    menuOrreColosseumGetResult();
    return 0;
}

extern "C" s32 dbgMenuMenuTestWazaOshieBasanMenu(void)
{
    bool tutorFlag;

    menuScriptWazaBasan(&tutorFlag);
    return 0;
}

extern "C" s32 dbgMenuMenuTestWazaOshieMeijinMenu(s32, s32 value)
{
    menuScriptWazaMeijin(value);
    return 0;
}

extern "C" s32 dbgMenuMenuTestTutorialMenu(void)
{
    menuScriptTutorial();
    return 0;
}

extern "C" s32 dbgMenuMenuTestEeveeMenu(void)
{
    menuScriptEevee();
    return 0;
}

#define PDA_FUNCTION_MAX 1
#define PDA_SYOUGOU_MAX 7

#define DEBUG_THREAD_STACK_SIZE 16384

enum PdaTestFlag {
    PDA_TEST_FLAG_ENABLE = 1009,
    PDA_TEST_FLAG_DPM,
    PDA_TEST_FLAG_ESABA,
    PDA_TEST_FLAG_MAIL,
    PDA_TEST_FLAG_SYOUGOU = 1730,
};

extern "C" s32 dbgMenuMenuTestPdaAddFunc(void)
{
    u32 func = 0;

    if (menuSubOpenNumberInput(0, &func, 1, NUMBER_INPUT_X, NUMBER_INPUT_Y, false)) {
        menuSubCloseNumberInput();
        menuSubCloseNumberInputWait();
        if (func > PDA_FUNCTION_MAX) {
            func = 0;
        }
        menuScriptPdaAddFunc(func);
    }
    menuSubCloseNumberInput();
    return 0;
}

extern "C" s32 dbgMenuMenuTestMailRead(void)
{
    u32 mailID = 0;

    if (menuSubOpenNumberInput(0, &mailID, 1, NUMBER_INPUT_X, NUMBER_INPUT_Y, false)) {
        menuSubCloseNumberInput();
        menuSubCloseNumberInputWait();
        menuScriptReadMail(mailID);
    }
    menuSubCloseNumberInput();
    return 0;
}

extern "C" s32 dbgMenuMenuTestMailReceive(void)
{
    menuScriptReciveMail();
    return 0;
}

extern "C" s32 dbgMenuMenuTestPdaSyougou(void)
{
    u32 flagValue = GSflagGet(PDA_TEST_FLAG_SYOUGOU);

    while (true) {
        if (!menuSubOpenNumberInput(flagValue, &flagValue, 1, NUMBER_INPUT_X,
                                    NUMBER_INPUT_Y, false)) {
            break;
        }
        if (flagValue <= PDA_SYOUGOU_MAX) {
            GSflagSet(PDA_TEST_FLAG_SYOUGOU, flagValue);
        }
    }
    menuSubCloseNumberInput();
    return 0;
}

extern "C" s32 dbgMenuMenuTestPdaMR(void)
{
    _dbgMenuMenuTestPdaFlagSet(PDA_TEST_FLAG_MAIL);
    return 1;
}

extern "C" s32 dbgMenuMenuTestPdaEsa(void)
{
    _dbgMenuMenuTestPdaFlagSet(PDA_TEST_FLAG_ESABA);
    return 1;
}

extern "C" s32 dbgMenuMenuTestPdaDPM(void)
{
    _dbgMenuMenuTestPdaFlagSet(PDA_TEST_FLAG_DPM);
    return 1;
}

extern "C" s32 dbgMenuMenuTestPdaEnable(void)
{
    _dbgMenuMenuTestPdaFlagSet(PDA_TEST_FLAG_ENABLE);
    return 1;
}

void _dbgMenuMenuTestPdaFlagSet(u32 flag)
{
    u32 onOff = GSflagTest(flag);

    while (true) {
        if (!menuSubOpenNumberInput(onOff, &onOff, 1, NUMBER_INPUT_X, NUMBER_INPUT_Y,
                                    false)) {
            break;
        }
        if (onOff != 0) {
            GSflagOn(flag);
        } else {
            GSflagOff(flag);
        }
    }
    menuSubCloseNumberInput();
}

struct NameEntryTestEntry {
    DebugMenuItemID mID;
    NameEntryMode mMode;
};

struct ShopTestEntry {
    DebugMenuItemID mID;
    MENU_SHOP_ID mShop;
};

struct D2PresentTestEntry {
    DebugMenuItemID mID;
    D2PRESENT_MODE mMode;
};

struct NameEntryTestTable {
    NameEntryTestEntry entries[4];
};

static inline NameEntryTestTable getNameEntryTestTable(void)
{
    NameEntryTestTable table = {{
        {DEBUG_MENU_ITEM_NAME_ENTRY_KEN, NAME_ENTRY_MODE_KEN},
        {DEBUG_MENU_ITEM_NAME_ENTRY_HIZUKI, NAME_ENTRY_MODE_HIZUKI},
        {DEBUG_MENU_ITEM_NAME_ENTRY_POKEMON, NAME_ENTRY_MODE_PARTY_POKEMON},
        {DEBUG_MENU_ITEM_NAME_ENTRY_BOX, NAME_ENTRY_MODE_PC_BOX},
    }};

    return table;
}

struct ShopTestTable {
    ShopTestEntry entries[13];
};

static inline ShopTestTable getShopTestTable(void)
{
    ShopTestTable table = {{
        {DEBUG_MENU_ITEM_SHOP_D4, MENU_SHOP_ID_D4},
        {DEBUG_MENU_ITEM_SHOP_D4_TOWER, MENU_SHOP_ID_D4_TOWER},
        {DEBUG_MENU_ITEM_SHOP_M1_1F, MENU_SHOP_ID_M1_1F},
        {DEBUG_MENU_ITEM_SHOP_M1_2F, MENU_SHOP_ID_M1_2F},
        {DEBUG_MENU_ITEM_SHOP_M2_1F, MENU_SHOP_ID_M2_1F},
        {DEBUG_MENU_ITEM_SHOP_M2_OUT, MENU_SHOP_ID_M2_OUT},
        {DEBUG_MENU_ITEM_SHOP_M3, MENU_SHOP_ID_M3},
        {DEBUG_MENU_ITEM_SHOP_M6_1F, MENU_SHOP_ID_M6_1F},
        {DEBUG_MENU_ITEM_SHOP_M6_2F, MENU_SHOP_ID_M6_2F},
        {DEBUG_MENU_ITEM_SHOP_S1, MENU_SHOP_ID_S1},
        {DEBUG_MENU_ITEM_SHOP_COUPON_GC, MENU_SHOP_ID_COUPON_GC},
        {DEBUG_MENU_ITEM_SHOP_COUPON_AGB, MENU_SHOP_ID_COUPON_AGB},
        {DEBUG_MENU_ITEM_SHOP_COUPON_STORY, MENU_SHOP_ID_COUPON_STORY},
    }};

    return table;
}

void testD2Present(D2PRESENT_MODE mode)
{
    d2presentOpen(mode);
}

extern "C" s32 dbgMenuMenuTestD2Present(DebugMenuItemID id)
{
    D2PresentTestEntry entries[3] = {
        {DEBUG_MENU_ITEM_D2_PRESENT_PARTY, D2PRESENT_MODE_0},
        {DEBUG_MENU_ITEM_D2_PRESENT_PC, D2PRESENT_MODE_1},
        {DEBUG_MENU_ITEM_D2_PRESENT_FAIL, D2PRESENT_MODE_2},
    };
    u32 entry;
    D2PRESENT_MODE mode;
    GSthread *thread;

    for (entry = 0; entry < 3; entry++) {
        if (entries[entry].mID == id) {
            break;
        }
    }

    mode = entries[entry].mMode;
    thread = GSthreadCreate(1, GSfloorGetCurrentFloorGroupID(), DEBUG_THREAD_STACK_SIZE, 1, 1,
                            (GSthreadEntry)testD2Present);
    GSthreadSetArgs(thread, 1, mode);
    return 0;
}

extern "C" s32 dbgMenuMenuTestWorlMapSetAllFlag(void)
{
    menuWorldMapMXDebug();
    return 0;
}

extern "C" s32 dbgMenuEntrySnatchListRelive(void)
{
    s32 i;

    for (i = 0; i <= (u16)darkpokemonBiosGetScenarioNum(); i++) {
        if (_getDPStatus(i) >= DARK_POKEMON_STATUS_FIGHT) {
            _setDPStatus(i, DARK_POKEMON_STATUS_RELIVED);
        }
    }
    return 1;
}

void _debugPokemonCreate(Pokemon *pokemon, u16 species)
{
    u32 rnd;
    u32 trainerRnd;

    pokemonCreate(pokemon, species, 10, gamedataGetStatus(0, GAMEDATA_STATUS_ATTEST));
    rnd = memoDataGetPokemonRndFromID(0, species);
    trainerRnd = memoDataGetPokemonTrainerRndFromID(0, species);
    pokemonBiosSetRnd(pokemon, rnd);
    pokemonBiosSetCatchTrainerRnd(pokemon, trainerRnd);
}

extern "C" s32 dbgMenuEntrySnatchListSuccess(void)
{
    s32 i;

    for (i = 0; i <= (u16)darkpokemonBiosGetScenarioNum(); i++) {
        if (_getDPStatus(i) >= DARK_POKEMON_STATUS_FIGHT) {
            Pokemon pokemon;
            u16 species = _getDPPokemonID(i);

            _debugPokemonCreate(&pokemon, species);
            pokemonSetDarkPokemonStatus(&pokemon, i);
            heroCatchPokemon(0, &pokemon, 0, POKEMON_CATCH_BALL_POKE_BALL, true);
            _setDPStatus(i, DARK_POKEMON_STATUS_SNATCHED);
        }
    }
    return 1;
}

extern "C" s32 dbgMenuEntrySnatchListAll(void)
{
    s32 i;

    for (i = 0; i <= (u16)darkpokemonBiosGetScenarioNum(); i++) {
        if (_getDPStatus(i) == DARK_POKEMON_STATUS_NONE) {
            _setDPStatus(i, DARK_POKEMON_STATUS_FIGHT);
        }
    }
    return 1;
}

extern "C" s32 dbgMenuEntrySnatchList(void)
{
    u32 darkID = 0;

    while (true) {
        if (!menuSubOpenNumberInput(darkID, &darkID, 1, NUMBER_INPUT_X,
                                    NUMBER_INPUT_Y, false)) {
            break;
        }
        DarkPokemon *dp = darkPokemonGetDarkPokemon((u16)darkID);

        if (dp != 0) {
            darkPokemonBiosSetFightFlag(darkID, true);
            dp->setUpdate(true);
        }
    }
    menuSubCloseNumberInput();
    return 1;
}

u16 _getDPPokemonID(long darkID)
{
    DarkPokemon *dp = darkPokemonGetDarkPokemon((u16)darkID);

    return dp->getPokemonID();
}

void _setDPStatus(long darkID, darkPokemonStatus status)
{
    DarkPokemon *dp = darkPokemonGetDarkPokemon((u16)darkID);

    if (dp->getPokemonID() != 0) {
        dp->setStatus(status);
        dp->setUpdate(true);
    }
}

darkPokemonStatus _getDPStatus(long darkID)
{
    DarkPokemon *dp = darkPokemonGetDarkPokemon((u16)darkID);

    if (dp->getPokemonID() != 0) {
        return dp->getStatus();
    }
    return DARK_POKEMON_STATUS_NONE;
}

extern "C" s32 dbgMenuMenuTestTeacherMemo(void)
{
    memoDataSetMemoFlag(0);
    return 1;
}

extern "C" s32 dbgMenuMenuTestCompleteMemo(void)
{
    memoInitDebug(0);
    return 1;
}

extern "C" s32 dbgMenuMenuTestAddPokemonMemo(void)
{
    u32 species = 0;

    while (true) {
        if (!menuSubOpenNumberInput(species, &species, 1, NUMBER_INPUT_X,
                                    NUMBER_INPUT_Y, false)) {
            break;
        }
        memoDataSetPokemonID(0, species);
    }
    menuSubCloseNumberInput();
    return 1;
}

extern "C" s32 dbgMenuMenuTestEnableMemo(void)
{
    return 1;
}

void testEvolution(void)
{
    Pokemon *before = (Pokemon *)heroGetStatus(0, HERO_STATUS_POKEMON, 0);
    Pokemon *after;
    const s32 MAX_EVOLUTION_MOVES = 20;
    u16 wazaIDs[MAX_EVOLUTION_MOVES];
    u8 learnedSlots[MAX_EVOLUTION_MOVES];

    if (!pokemonCheckValid(before)) {
        return;
    }
    after = (Pokemon *)heroGetStatus(0, HERO_STATUS_POKEMON, 1);
    if (!pokemonCheckValid(after)) {
        return;
    }

    fadeSet(FADE_OUT_BLACK, 0.5f);
    fadeCheck(1);
    wazaIDs[0] = WAZA_DATA_ID_POUND;
    wazaIDs[1] = WAZA_DATA_ID_KARATE_CHOP;
    evolutionOpen(before, after, 1, wazaIDs, 2, learnedSlots);
    fadeSet(FADE_IN_BLACK, 0.5f);
    fadeCheck(1);
}

extern "C" s32 dbgMenuMenuTestEvolution(void)
{
    GSthreadCreate(1, GSfloorGetCurrentFloorGroupID(), DEBUG_THREAD_STACK_SIZE, 1, 1,
                   (GSthreadEntry)testEvolution);
    return 0;
}

extern "C" s32 dbgMenuMenuTestWazaMenu(void)
{
    Hero *hero = (Hero *)savedataGetStatus(0, TRAINER_DATA_HERO);
    Pokemon *pokemon;

    if (hero == 0) {
        return 0;
    }
    pokemon = heroBiosGetPokemonPtr(hero, 0);
    if (!pokemonCheckValid(pokemon)) {
        return 0;
    }
    menuPokemonStatusOpenWazaLearn(pokemon, WAZA_DATA_ID_THRASH);
    return 0;
}

extern "C" s32 dbgMenuMenuTestPokemonChangeMenu(void)
{
    msgctrlSetValue(MSGCTRL_VALUE_NPC, MSG_NPC_NAME_UNKNOWN);
    menuPokemonChange();
    return 0;
}

extern "C" s32 dbgMenuMenuTestPCBox(void)
{
    GSfloorPush(FLOOR_ID_PC_BOX);
    return 0;
}

extern "C" s32 dbgMenuMenuTestRelivehallTutorialMenu(void)
{
    msgctrlSetValue(MSGCTRL_VALUE_NPC, MSG_NPC_NAME_UNKNOWN);
    GSfloorPush(FLOOR_ID_RELIVE_HALL_TUTORIAL);
    return 0;
}

extern "C" s32 dbgMenuMenuTestPcBoxPokemonSetFull(void)
{
    makePocketDeubugMakeDarkPokemonReset();
    pcboxDebugPokemonSetupFull();
    reliveHallDebugPokemonSetup(RELIVE_HALL_DEBUG_MAX_TEMPO);
    return 0;
}

extern "C" s32 dbgMenuMenuTestReliveHallPokemonSetBest(void)
{
    makePocketDeubugMakeDarkPokemonReset();
    pcboxDebugPokemonSetup();
    reliveHallDebugPokemonSetup(RELIVE_HALL_DEBUG_MAX_TEMPO);
    return 0;
}

extern "C" s32 dbgMenuMenuTestReliveHallPokemonSet1(void)
{
    makePocketDeubugMakeDarkPokemonReset();
    pcboxDebugPokemonSetup();
    reliveHallDebugPokemonSetup(RELIVE_HALL_DEBUG_PARTIAL_PURIFICATION);
    return 0;
}

extern "C" s32 dbgMenuMenuTestReliveHallPokemonSet0(void)
{
    makePocketDeubugMakeDarkPokemonReset();
    pcboxDebugPokemonSetup();
    reliveHallDebugPokemonSetup(RELIVE_HALL_DEBUG_READY_VISITORS);
    return 0;
}

extern "C" s32 dbgMenuMenuTestHologramMenu(void)
{
    GSfloorPush(FLOOR_ID_HOLOGRAM);
    return 0;
}

extern "C" s32 dbgMenuMenuTestReliveHallMenu(void)
{
    GSfloorPush(FLOOR_ID_RELIVE_HALL);
    return 0;
}

#define BINGO_ALL_CLEARED_FLAGS 0x003FFFFF
#define BINGO_ALL_SELECTED_FLAGS 0x002AAAAA

extern "C" s32 dbgMenuMenuTestBingoClear(void)
{
    u32 *bingo = (u32 *)savedataGetStatus(0, SAVE_DATA_SPARE);

    *bingo |= BINGO_ALL_CLEARED_FLAGS;
    return 0;
}

extern "C" s32 dbgMenuMenuTestBingoSelect(void)
{
    u32 *bingo = (u32 *)savedataGetStatus(0, SAVE_DATA_SPARE);

    *bingo |= BINGO_ALL_SELECTED_FLAGS;
    return 0;
}

extern "C" s32 dbgMenuMenuTestBingo(void)
{
    GSfloorPush(FLOOR_ID_BINGO);
    return 0;
}

extern "C" s32 dbgMenuMenuTestBattleDiskExec(void)
{
    menuBattleDiskOpenFight();
    return 0;
}

extern "C" s32 dbgMenuMenuTestBattleDisk(void)
{
    menuBattleDiskOpen();
    return 0;
}

extern "C" s32 dbgMenuMenuTestPokemonMenu(DebugMenuItemID id)
{
    switch (id) {
    case DEBUG_MENU_ITEM_POKEMON_FROM_FIELD:
        menuPokemonOpen(PARTY_MODE_FIELD, 0, 0);
        break;
    case DEBUG_MENU_ITEM_POKEMON_FROM_BATTLE:
        menuPokemonOpen(PARTY_MODE_FIGHT, 0, 0);
        break;
    default:
        menuPokemonOpen(PARTY_MODE_FIGHT, 0, 0);
        break;
    }
    return 0;
}

extern "C" s32 dbgMenuMenuTestShopMenu(DebugMenuItemID id)
{
    ShopTestTable table = getShopTestTable();
    const s32 entryCount = sizeof(table.entries) / sizeof(table.entries[0]);
    s32 entry;

    for (entry = 0; entry < entryCount; entry++) {
        if (id == table.entries[entry].mID) {
            break;
        }
    }
    if (entry >= entryCount) {
        return 0;
    }
    menuShopOpen(table.entries[entry].mShop);
    return 0;
}

extern "C" s32 dbgMenuMenuTestNameEntryMenu(DebugMenuItemID id)
{
    NameEntryTestTable table = getNameEntryTestTable();
    s32 entry;

    for (entry = 0; entry < 4; entry++) {
        if (table.entries[entry].mID == id) {
            break;
        }
    }
    if (entry >= 4) {
        return 0;
    }
    menuNameEntryOpen(table.entries[entry].mMode, 0);
    return 0;
}
