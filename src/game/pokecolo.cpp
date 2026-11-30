#include <gameRuntime.h>

#include <pokecolo.h>
#include <gamedata.h>
#include <savedata.h>
#include <GScamera.h>
#include <GScolsys2.h>
#include <GSdvd.h>
#include <GSeffect.h>
#include <GSfilter.h>
#include <GSflag.h>
#include <GSfsys.h>
#include <GSAPI/GSgapp/GSgapp.h>
#include <GSgfx.h>
#include <GSgfxVideo.h>
#include <GSinput.h>
#include <GSlensFlare.h>
#include <GSlight.h>
#include <GSmaterial.h>
#include <GSmodel.h>
#include <GSmovie.h>
#include <GSmsg.h>
#include <GSnetwork.h>
#include <GSpart.h>
#include <GSparticle.h>
#include <GSres.h>
#include <GSshape.h>
#include <GSsnd.h>
#include <GSthread.h>
#include <GSAPI/GSvtr/GSvtr.h>
#include <app/camera/camera.h>
#include <dbgMenu.h>
#include <deck.h>
#include <esaba.h>
#include <fade.h>
#include <fight.h>
#include <floor.h>
#include <floorFieldCamera.h>
#include <floorLayerConfig.h>
#include <gbaCommand.h>
#include <hero.h>
#include <heroMove.h>
#include <light.h>
#include <memcard.h>
#include <menu.h>
#include <menuFace.h>
#include <menuIds.h>
#include <messageIds.h>
#include <msgctrl.h>
#include <msgData.h>
#include <pause.h>
#include <people.h>
#include <relglobal.h>
#include <relivehall.h>
#include <roomData.h>
#include <savedataBios.h>
#include <sodateya.h>
#include <sysvars.h>
#include <app/tableRes/tableResBios.h>
#include <time.h>
#include <dolphin/dvd.h>
#include <dolphin/pad.h>
#include <dolphin/os.h>

GamedataSaveMetadata *_getSaveSystemDataPtr(void);

static const u8 PLAY_TIME_COUNTING = 1;

enum GameGappPriority {
    GAPP_PRIORITY_PAD_READ = 0,
    GAPP_PRIORITY_GBA_READ = 1,
    GAPP_PRIORITY_THREAD_EXEC = 10,
    GAPP_PRIORITY_ANTI_ACTION_REPLAY = 253,
    GAPP_PRIORITY_DAEMON = 254,
    GAPP_PRIORITY_RENDER = 255
};

enum TableResource {
    TABLE_RES_EMPTY_FONT = 0,
    TABLE_RES_MSG_US = 1,
    TABLE_RES_COMMON_SCRIPT = 2
};

static const s32 MAIN_APP_COUNT = 20;
static const s32 BACKGROUND_APP_COUNT = 4;
static const u32 SOFTWARE_RESET_FLAG = 0x80000000u;

static const u8 FLOOR_THREAD_PRIORITY = 0;
static const u32 FLOOR_THREAD_GROUP_ID = 1000;
static const u32 FLOOR_THREAD_STACK_SIZE = 16384;
static const u32 SAVE_BUFFER_OFFSET_MASK = 0x7E0;
static const u32 FILE_READ_GROUP_ID = 10;
static const u32 MARUKAGE_TEXTURE_RESOURCE_ID = 0x1F3A1200;
static const s32 ANTI_ACTION_REPLAY_INTERVAL = 100;
static const u32 ACTION_REPLAY_FLOOR_CLEAR_START = 0x80001803;
static const u32 ACTION_REPLAY_PERIODIC_CLEAR_START = 0x80001801;
static const u32 ACTION_REPLAY_LOW_MEMORY_END = 0x80003000;

static const f64 PLAY_TIME_MAX = 3599940.0;
static const f32 RESET_TIME_LIMIT = 0.5f;
static const f32 MICROSECONDS_PER_MILLISECOND = 1000.0f;
static const f32 MILLISECONDS_PER_SECOND = 1000.0f;

u8 _playTimeCountStarted;
u8 _mode;
s32 _RomVer;

u64 _frameTime;

f32 _resettimer;
u8 frameRateChangeFlag;
s32 pokecoloFrameCounter;
s32 pokecoloGappThreadHandle;
s32 pokecoloGappPadReadHandle;
s32 pokecoloGappGBAReadHandle;
s32 pokecoloGappMainDeamonHandle;
s32 pokecoloGappRenderHandle;
s32 pokecoloGappAntiActionReplayHandle;
s32 renderReadyFlag;

static s8 frame;
s32 _AntiActionReplayTimer;
s32 _pokecoloCurrentLanguage;

u8 debugModeFlag = 1;

s32 pokecoloGetMode(void)
{
    return _mode;
}

#pragma dont_inline on
void pokecoloIsDVDETHMode(s32 language)
{
    _pokecoloCurrentLanguage = language;
}
#pragma dont_inline reset

s32 pokecoloGetLanguage(void)
{
    if (_pokecoloCurrentLanguage == 0) {
        return POKECOLO_LANGUAGE_ENGLISH;
    }
    return _pokecoloCurrentLanguage;
}

#pragma dont_inline on
void pokecoloStartCountPlayTime(u8 started)
{
    _playTimeCountStarted = started;
}
#pragma dont_inline reset

#pragma dont_inline on
void pokecoloSetPlayTime(f64 playTime)
{
    GamedataSaveMetadata *systemData = _getSaveSystemDataPtr();
    if (systemData != NULL) {
        gamedatasaveBiosSetPlaytime(systemData, playTime);
    }
}
#pragma dont_inline reset

unsigned long pokecoloGetPlayTimeValue(void)
{
    return (unsigned long)pokecoloGetPlayTime();
}

f64 pokecoloGetPlayTime(void)
{
    GamedataSaveMetadata *systemData = _getSaveSystemDataPtr();
    if (systemData != NULL) {
        return gamedatasaveBiosGetPlaytime(systemData);
    }
    return 0.0;
}

#pragma dont_inline on
void pokecoloCountPlayTime(void)
{
    GamedataSaveMetadata *systemData = _getSaveSystemDataPtr();
    if (systemData != NULL && _playTimeCountStarted == PLAY_TIME_COUNTING &&
        GSflagGet(NON_STORY_MODE_FLAG) == 0) {
        f64 playTime = gamedatasaveBiosGetPlaytime(systemData);
        playTime += pokecoloGetFrameTime();
        if (playTime >= PLAY_TIME_MAX) {
            playTime = PLAY_TIME_MAX;
        }
        gamedatasaveBiosSetPlaytime(systemData, playTime);
    }
}
#pragma dont_inline reset

GamedataSaveMetadata *_getSaveSystemDataPtr(void)
{
    void *saveData = savedataBiosGetNowSavedataPtr();
    if (saveData != NULL) {
        GamedataSave *gameData = (GamedataSave *)savedataBiosGetGamedataPtr(saveData);
        if (gameData != NULL) {
            return gamedatasaveBiosGetPtr(gameData);
        }
    }
    return NULL;
}

s32 pokecoloGetCountryCode(void)
{
    return POKECOLO_COUNTRY_CODE_USA;
}

#pragma dont_inline on
s32 _pokecoloCheckExDisc(void)
{
    if (pokecoloGetRomVersion() == POKECOLO_ROM_VERSION_EX) {
        return 1;
    }
    return 0;
}
#pragma dont_inline reset

void pokecoloInitRomVersion(void)
{
    _RomVer = POKECOLO_ROM_VERSION_DEFAULT;
}

s32 pokecoloGetRomVersion(void)
{
    return _RomVer;
}

f32 pokecoloGetFrameTime(void)
{
    return (f32)_frameTime / MICROSECONDS_PER_MILLISECOND / MILLISECONDS_PER_SECOND;
}

#pragma dont_inline on
void pokecoloCheckDiskTray(void)
{
    if (menuIsCheck(MENU_ID_ERROR_DIALOG) != 0) {
        if (pauseIsPause() == 0) {
            pauseOn();
        }
    } else {
        long status = GSfsysGetDriveStatus();
        switch (status) {
        case DVD_STATE_RETRY:
        case DVD_STATE_COVER_CLOSED:
        case DVD_STATE_NO_DISK:
        case DVD_STATE_COVER_OPEN:
        case DVD_STATE_WRONG_DISK:
            if (pauseIsPause() == 0) {
                pauseOn();
            }
            break;
        default:
            if (pauseIsPause() != 0) {
                pauseOff();
            }
            break;
        }
    }
}
#pragma dont_inline reset

void _mainRender(u32 appID, u32 userData);
void _mainDaemon(u32 appID, u32 userData);
void _mainThreadExec(u32 appID, u32 userData);
void _mainGBARead(u32 appID, u32 userData);
void _mainPadRead(u32 appID, u32 userData);
static inline s32 wasSoftwareReset(void)
{
    if (OSGetResetCode() & SOFTWARE_RESET_FLAG) {
        return 1;
    }
    return 0;
}

static const u32 ACTION_REPLAY_RANGE_BIAS = 21;
static const u32 ACTION_REPLAY_RANGE_COUNT = 16;

static const u32 actionReplayRanges[ACTION_REPLAY_RANGE_COUNT * 2] = {
    6123, 12266,
    387, 490,
    643, 746,
    899, 1002,
    1155, 1258,
    1411, 1514,
    1667, 1770,
    1923, 2026,
    2179, 2282,
    2435, 3050,
    3203, 3306,
    3459, 3818,
    3971, 4842,
    4995, 5098,
    5251, 5866,
    6019, 6122,
};

s32 gameRuntimeMain(s32 argc, char **argv)
{
    u64 lastTime;
    u64 now;
    u8 progressive;
    s32 port;

    GSgfxRelocToScratch();
    pokecoloFrameCounter = 0;
    switch (startupSettings.perfbar) {
    case GSGFX_PERFBAR_DISABLED:
        GSgfxPerfbarSetRenderMode(GSGFX_PERFBAR_DISABLED);
        break;
    case GSGFX_PERFBAR_TIMING:
        GSgfxPerfbarSetRenderMode(GSGFX_PERFBAR_TIMING);
        break;
    case GSGFX_PERFBAR_SDK_PERF:
        GSgfxPerfbarSetRenderMode(GSGFX_PERFBAR_SDK_PERF);
        break;
    }
    GSthreadInit(20);
    pokecoloIsDVDETHMode(POKECOLO_LANGUAGE_ENGLISH);
    progressive = 0;
    if (_pokecoloCheckExDisc() == 1) {
        if (OSGetProgressiveMode() == 1) {
            progressive = 1;
        }
    } else if (OSGetProgressiveMode() == 1 &&
               wasSoftwareReset() == 1) {
        progressive = 1;
    }
    if (progressive != 0) {
        GSgfxVideoSetMode(GSGFX_VIDEO_MODE_NTSC, GSGFX_VIDEO_FRAME_480, false,
                          GSGFX_VIDEO_FILTER_NONE, true);
    }
    pauseInit();
    GStextureInit(16);
    GSmodelInit();
    GSpartInit(8);
    GSmaterialInit();
    GScameraInit(32);
    GSlightInit(32);
    shapeInit(32);
    GSparticleInit(32);
    GSinputInit();
    for (port = GS_INPUT_PORT_1; port <= GS_INPUT_PORT_4; ++port) {
        GSinputOpen(port);
        GSinputSetClamping((GSinputDevice)port, INPUT_CLAMP_CIRCLE);
        GSinputSetSmoothingRate((GSinputDevice)port, 7);
        GSinputSetSmoothingFunc((GSinputDevice)port, INPUT_SMOOTHING_SNAP);
    }
    GSgappInit(MAIN_APP_COUNT, BACKGROUND_APP_COUNT);
    GSresInit(350);
    GSfloorInit(4, 16, 16, 16);
    GScolsys2Init();
    GSmsgInit(2, 5);
    GSmsgSetCtrlFunc(msgctrlcode);
    GSnetworkInit();
    GSmsgFontOpen(msgFontDataMain);
    GSmsgFontOpen(msgFontDataSub);
    GSmsgOpen(msgDataMain);
    {
        const u16 FONT_CODE_END = 0xFFFF;
        static u32 emptyFont[3] = { (u32)FONT_CODE_END << 16, 0, 0 };
        GSmsgFontOpen(emptyFont);
    }
    GSmsgOpen(msgDataSub);
    GSmsgFontOpen(msgFontDataDebug);
    GSmsgOpen(msgDataDebug);
    GSdvdSetErrorMsg(MSG_DVD_ERROR_COVER_OPEN, MSG_DVD_ERROR_NO_DISC,
                     MSG_DVD_ERROR_WRONG_DISC, MSG_DVD_ERROR_RETRY,
                     MSG_DVD_ERROR_FATAL_ERROR);
    GSvtrInit();
    GSlensFlareInit();
    GSmovieInit();
    menuInit(24);
    GSgfxVideoSetLockFrameRate(0);
    GSgfxVideoSetLockFrameActive(true);
    pokecoloGappRenderHandle = GSgappCreate(GSAPP_STATE_MAIN, GAPP_PRIORITY_RENDER, 0,
                                         _mainRender);
    GSgappSetName(pokecoloGappRenderHandle, "Render");
    pokecoloGappPadReadHandle = GSgappCreate(GSAPP_STATE_MAIN, GAPP_PRIORITY_PAD_READ, 0,
                                          _mainPadRead);
    GSgappSetName(pokecoloGappPadReadHandle, "PADRead");
    pokecoloGappGBAReadHandle = GSgappCreate(GSAPP_STATE_MAIN, GAPP_PRIORITY_GBA_READ, 0,
                                          _mainGBARead);
    GSgappSetName(pokecoloGappGBAReadHandle, "GBARead");
    pokecoloGappThreadHandle = GSgappCreate(GSAPP_STATE_MAIN, GAPP_PRIORITY_THREAD_EXEC, 0,
                                         _mainThreadExec);
    GSgappSetName(pokecoloGappThreadHandle, "mainThread");
    GSgappSetPauseLevel(pokecoloGappThreadHandle, 1);
    GSvtrRegisterGSgapp(pokecoloGappThreadHandle);
    pokecoloGappAntiActionReplayHandle =
        GSgappCreate(GSAPP_STATE_MAIN, GAPP_PRIORITY_ANTI_ACTION_REPLAY, 0,
                     mainAntiActionReplay);
    GSgappSetName(pokecoloGappAntiActionReplayHandle, "AntiActionReplay");
    pokecoloGappMainDeamonHandle = GSgappCreate(GSAPP_STATE_MAIN, GAPP_PRIORITY_DAEMON, 0,
                                             _mainDaemon);
    GSgappSetName(pokecoloGappMainDeamonHandle, "mainDeamon");
    GSgfxResetEnable();
    GSgfxResetSetShutdownCallback(pokecoloGfxResetShutdownCallback);
    fadeInit();
    GSfilterInitialise(8);
    GSeffectInitSystem();
    deckInit();
    GSthreadCreate(FLOOR_THREAD_PRIORITY, FLOOR_THREAD_GROUP_ID, FLOOR_THREAD_STACK_SIZE, 1, 1,
                   pokecoloFloorSetupThread);
    lastTime = OSGetTime();
    while (true) {
        GSgappUpdate();
        pokecoloCheckDiskTray();
        now = OSGetTime();
        _frameTime = OSTicksToMicroseconds(now - lastTime);
        lastTime = OSGetTime();
        ++pokecoloFrameCounter;
    }
}

void pokecoloGfxResetShutdownCallback(void)
{
    GSsndQuit();
}

void pokecoloFloorSetupThread(void)
{
    const char deckRequestPath[] = "debug/_deckrequest.bin";
    CollisionDebugFlags *debugFlags;

    floorLayerConfig(0, FLOOR_KIND_MENU_EXTRA_A);
    menuNintendo();
    floorLayerConfigLoad();
    GSfloorSetData(floordata, floordata_number->floorCount);
    debugFlags = (CollisionDebugFlags *)GSresAllocResource(sizeof(CollisionDebugFlags), 0,
                                                          RESOURCE_ID_COLLISION_DEBUG_FLAGS, NULL);
    debugFlags->drawCollision = 0;
    debugFlags->drawLineChecks = 0;
    frameRateChangeFlag = 0;
    pokecoloSetPlayTime(0.0);
    pokecoloStartCountPlayTime(0);
    GSmsgFontOpen(tableResBiosGetResPtr(TABLE_RES_EMPTY_FONT));
    GSmsgOpen(tableResBiosGetResPtr(TABLE_RES_MSG_US));
    GSdvdSetErrorMsg(MSG_DVD_ERROR_COVER_OPEN, MSG_DVD_ERROR_NO_DISC,
                     MSG_DVD_ERROR_WRONG_DISC, MSG_DVD_ERROR_RETRY,
                     MSG_DVD_ERROR_FATAL_ERROR);
    floorMappingCommonScript();
    savedataBiosSetNowSavedataPtr(
        (u8 *)savedataBiosGetSavedataBufferPtr() + ((u32)OSGetTime() & SAVE_BUFFER_OFFSET_MASK));
    savedataCreate(0, 0);
    fightInit();
    GSflagInit((u32 *)savedataGetStatus(NULL, SAVE_DATA_FLAG_LEVEL_0),
               (u32)savedataGetStatus(NULL, SAVE_DATA_FLAG_LEVEL_0_WORD_COUNT),
               (u32 *)savedataGetStatus(NULL, SAVE_DATA_FLAG_LEVEL_1),
               (u32)savedataGetStatus(NULL, SAVE_DATA_FLAG_LEVEL_1_WORD_COUNT),
               (u32 *)savedataGetStatus(NULL, SAVE_DATA_FLAG_LEVEL_2),
               (u32)savedataGetStatus(NULL, SAVE_DATA_FLAG_LEVEL_2_WORD_COUNT));
    GSvtrLoadTexture();
    menuFaceAllocMemory();
    GSmodelSetMarukageTexture(
        static_cast<GStexture *>(GSresGetResourceAllGroup(MARUKAGE_TEXTURE_RESOURCE_ID)));
    dbgMenuCameraInit();
    cameraInit();
    lightInit();
    heroMoveAllInit();
    peopleInit(48);
    floorFieldCameraInit();
    sodateyaHeroCallBackInit();
    reliveHallCallBackInit();
    esabaHeroCallBackInit();
    memcardInitialize();
    floorInit();
    pokecoloFloorSetupComplete();
    memset((void *)ACTION_REPLAY_FLOOR_CLEAR_START, 0,
           ACTION_REPLAY_LOW_MEMORY_END - ACTION_REPLAY_FLOOR_CLEAR_START);
}

u32 tableResBiosGetCommonScriptIndex(void)
{
    return TABLE_RES_COMMON_SCRIPT;
}

void _pokecoloShutdown(void)
{
    pokecoloWaitForFileRead();
}

void pokecoloWaitForFileRead(void)
{
    GSfsysReadWait(FILE_READ_GROUP_ID);
}

void pokecoloFloorSetupComplete(void)
{
}

void mainAntiActionReplay(u32 appID, u32 userData)
{
    if (_AntiActionReplayTimer == 0) {
        const u32 *ranges = actionReplayRanges;

        for (u32 i = 0; i < ACTION_REPLAY_RANGE_COUNT * 2; i += 2) {
            u32 start = ranges[i];
            u32 last = ranges[i + 1];
            memset(OSPhysicalToCached(start + ACTION_REPLAY_RANGE_BIAS), 0,
                   (last + ACTION_REPLAY_RANGE_BIAS + 1) - (start + ACTION_REPLAY_RANGE_BIAS));
        }
        memset((void *)ACTION_REPLAY_PERIODIC_CLEAR_START, 0,
               ACTION_REPLAY_LOW_MEMORY_END - ACTION_REPLAY_PERIODIC_CLEAR_START);
        _AntiActionReplayTimer = ANTI_ACTION_REPLAY_INTERVAL;
    }
    --_AntiActionReplayTimer;
}

void _mainRender(u32 appID, u32 userData)
{
    if (frame == 0) {
        renderReadyFlag = 0;
        frame = 1;
    }
    GSgfxRender();
}

void _mainDaemon(u32 appID, u32 userData)
{
    dbgMenuGSvtrCaptureUpdate();
    if (GSvtrIsActive() && !dbgMenuIsOpen()) {
        if ((GSinputButtonsPressed(GS_INPUT_PORT_1) & GSinputButtonsChanged(GS_INPUT_PORT_1) &
             PAD_TRIGGER_L) != 0) {
            if (GSvtrGetState() == GSVTR_STATE_PLAY) {
                GSvtrSlowPlay();
            } else if (GSvtrGetState() == GSVTR_STATE_SLOW) {
                GSvtrPause();
            } else {
                GSvtrPlay();
            }
        }
        if ((GSinputButtonsPressed(GS_INPUT_PORT_1) & GSinputButtonsChanged(GS_INPUT_PORT_1) &
             PAD_TRIGGER_Z) != 0) {
            GSvtrSingleStep();
        }
        if ((GSinputButtonsPressed(GS_INPUT_PORT_1) & GSinputButtonsChanged(GS_INPUT_PORT_1) &
             PAD_BUTTON_UP) != 0) {
            GSvtrSetInfoDisp(!GSvtrGetInfoDisp(), 0);
        }
    }
    menuDaemon();
    GSmsgDaemon();
    pokecoloCountPlayTime();
}

void _mainThreadExec(u32 appID, u32 userData)
{
    u8 resetEnabled = GSgfxResetGetStatus();
    if ((GSinputButtonsPressed(GS_INPUT_PORT_1) & (PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_START)) ==
            (PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_START) &&
        resetEnabled != 0) {
        _resettimer += timeGetLastFrameSec();
        if (_resettimer >= RESET_TIME_LIMIT) {
            GSgfxReset(RESET_TYPE_RESTART);
        }
    } else {
        _resettimer = 0.0f;
    }
    GSthreadExecuteAll();
    if (menuFieldIsOpen() == 0 && peopleIsBlock() == 0) {
        peopleDaemon(appID, userData);
    } else {
        peopleUpdateShadow();
    }
}

void _mainGBARead(u32 appID, u32 userData)
{
    s32 port;
    for (port = GS_INPUT_PORT_1; port <= GS_INPUT_PORT_4; ++port) {
        if (GSinputIsConnected(port) == 0) {
            gbaCommandKeyRead(port);
        }
    }
}

void _mainPadRead(u32 appID, u32 userData)
{
    s32 port;
    GSinputReadStart();
    for (port = GS_INPUT_PORT_1; port <= GS_INPUT_PORT_4; ++port) {
        if (gbaCommandIsConnected(port) == 0) {
            GSinputRead((GSinputDevice)port);
        }
    }
    GSinputReadEnd();
}
