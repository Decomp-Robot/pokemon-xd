#include <types.h>
#include <gameRuntime.h>
#include <hero.h>
#include <light.h>
#include <dbgMenu.h>
#include <menu.h>
#include <menuSub.h>
#include <winMsg.h>
#include <sound.h>
#include <floor.h>
#include <floorManager.h>
#include <GSmsg.h>
#include <GSlog.h>
#include <GSgfx.h>
#include <GSthread.h>
#include <GSres.h>
#include <GSmemman.h>
#include <GSgfxVideo.h>
#include <GSmodel.h>
#include <GSdvd.h>
#include <GSmovie.h>
#include <fsysGroupIds.h>
#include <mailMain.h>

extern s32 g_hSysdolphineHeap;

struct MovieResolution {
    u16 width;
    u16 height;
};

static const u16 MOVIE_TEXTURE_WIDTH = 192;
static const u16 MOVIE_TEXTURE_HEIGHT = 144;

static s32 _dbgMenuDispAMemInfoFlag;

extern "C" s32 debugMenuChangePerfBar(void)
{
    GSgfxPerfbarRenderMode mode = GSgfxPerfbarGetRenderMode();

    switch (mode) {
    case GSGFX_PERFBAR_DISABLED:
        mode = GSGFX_PERFBAR_SDK_PERF;
        break;

    case GSGFX_PERFBAR_SDK_PERF:
        mode = GSGFX_PERFBAR_TIMING;
        break;

    case GSGFX_PERFBAR_TIMING:
        mode = GSGFX_PERFBAR_DISABLED;
        break;
    }
    GSgfxPerfbarSetRenderMode(mode);
    return 0;
}

extern "C" s32 debugMenuChangeMemInfo(void)
{
    if (menuIsCheck(MENU_ID_DEBUG_MEMORY_INFO) != 0) {
        menuClose(MENU_ID_DEBUG_MEMORY_INFO);
    } else {
        menuOpenCustom(MENU_ID_DEBUG_MEMORY_INFO, 0, NULL, 0, 0, 0);
    }
    return 0;
}

extern "C" s32 debugMenuNodrawArea(void)
{
    if (menuIsCheck(MENU_ID_DEBUG_NODRAW_AREA) != 0) {
        menuClose(MENU_ID_DEBUG_NODRAW_AREA);
    } else {
        menuOpenCustom(MENU_ID_DEBUG_NODRAW_AREA, 0, NULL, 0, 0, 0);
    }
    return 0;
}

extern "C" s32 debugMenuShadowBorderDisp(void)
{
    static bool shadowBorderEnabled = false;

    shadowBorderEnabled = !shadowBorderEnabled;
    GSmodelSetShadowDebug(shadowBorderEnabled);
    return 0;
}

extern "C" s32 debugMenuColorBarDisp(void)
{
    debugModeFlag = 0;
    menuOpenCustom(MENU_ID_DEBUG_COLOR_BAR, 0, NULL, 0, 1, 0);
    menuClose(MENU_ID_DEBUG_COLOR_BAR);
    debugModeFlag = 1;
    return 0;
}

extern "C" s32 dbgMenuColisionDisp(s32 itemNo)
{
    CollisionDebugFlags *debugFlags;

    debugFlags = (CollisionDebugFlags *)GSresGetResource(0, RESOURCE_ID_COLLISION_DEBUG_FLAGS);
    if (debugFlags == NULL) {
        return 0;
    }
    switch (itemNo) {
    case DEBUG_MENU_ITEM_COLLISION_DISPLAY_ON_OFF:
        if (debugFlags->drawCollision != 0) {
            debugFlags->drawCollision = 0;
        } else {
            debugFlags->drawCollision = 1;
        }
        break;

    case DEBUG_MENU_ITEM_COLLISION_ON_OFF:
        if (debugFlags->drawLineChecks != 0) {
            debugFlags->drawLineChecks = 0;
        } else {
            debugFlags->drawLineChecks = 1;
        }
        break;
    }
    return 0;
}

extern "C" s32 dbgMenuSendMail(void)
{
    s32 index;

    while ((index = menuOpen(MENU_ID_NUMBER_INPUT, 1)) != -1) {
        if (mailChkReceiveMail(index) == 0 && mailAddMailbox(index) != 0) {
            mailMainReceiveStart();
        }
    }
    return 0;
}

extern "C" s32 dbgMenuSendAllMail(void)
{
    mailMainSendAllMail();
    return 0;
}

extern "C" s32 dbgMenuFrameRate60(void)
{
    GSgfxVideoSetLockFrameRate(GSGFX_VIDEO_LOCK_FRAME_RATE_60);
    return 0;
}

extern "C" s32 dbgMenuFrameRate30(void)
{
    GSgfxVideoSetLockFrameRate(GSGFX_VIDEO_LOCK_FRAME_RATE_30);
    return 0;
}

extern "C" s32 dbgMenuFrameRate20(void)
{
    GSgfxVideoSetLockFrameRate(GSGFX_VIDEO_LOCK_FRAME_RATE_20);
    return 0;
}

extern "C" s32 dbgMenuFrameRate15(void)
{
    GSgfxVideoSetLockFrameRate(GSGFX_VIDEO_LOCK_FRAME_RATE_15);
    return 0;
}

extern "C" s32 dbgMenuFrameLockToggle(void)
{
    GSgfxVideoSetLockFrameActive(!GSgfxVideoGetLockFrameActive());
    return 0;
}

extern "C" s32 dbgMenuScreenFilterOff(void)
{
    u8 filter[7] = { 0, 0, 21, 22, 21, 0, 0 };

    GSgfxVideoSetFilter(filter);
    return 0;
}

extern "C" s32 dbgMenuScreenFilterDefault(void)
{
    u8 filter[7] = { 8, 8, 10, 12, 10, 8, 8 };

    GSgfxVideoSetFilter(filter);
    return 0;
}

extern "C" s32 dbgMenuScreenFilterLow(void)
{
    u8 filter[7] = { 4, 6, 14, 16, 14, 6, 4 };

    GSgfxVideoSetFilter(filter);
    return 0;
}

extern "C" s32 dbgMenuScreenFilterMed(void)
{
    u8 filter[7] = { 9, 9, 9, 10, 9, 9, 9 };

    GSgfxVideoSetFilter(filter);
    return 0;
}

extern "C" s32 dbgMenuScreenFilterHi(void)
{
    u8 filter[7] = { 13, 9, 7, 6, 7, 9, 13 };

    GSgfxVideoSetFilter(filter);
    return 0;
}

extern "C" s32 dbgMenuGSmemCheck(void)
{
    bool ok;

    GSlogWrite("check fsys heap\n");
    ok = GSmemCheckHeap(0);
    GSlogWrite("%s\n", ok ? "ok" : "error");
    GSlogWrite("check floor heap\n");
    ok = GSmemCheckHeap(floorGetLocalHeapHandle());
    GSlogWrite("%s\n", ok ? "ok" : "error");
    GSlogWrite("check system heap\n");
    ok = GSmemCheckHeap(g_hSysdolphineHeap);
    GSlogWrite("%s\n", ok ? "ok" : "error");
    return 0;
}

extern "C" s32 dbgMenuGSmemDispMap(void)
{
    GSmemDumpHeapInfo();
    GSmemDumpHeap(g_hSysdolphineHeap);
    GSmemDumpHeap(0);
    GSmemDumpPool(0);
    return 0;
}

extern "C" s32 dbgMenuGSmemOptimize(void)
{
    return 0;
}

extern "C" s32 dbgMenuSetPAL50(void)
{
    GSgfxVideoSetMode(GSGFX_VIDEO_MODE_PAL, GSGFX_VIDEO_FRAME_480, false,
                      GSGFX_VIDEO_FILTER_DEFLICKER, false);
    return 0;
}

extern "C" s32 dbgMenuSetPAL60(void)
{
    GSgfxVideoSetMode(GSGFX_VIDEO_MODE_EURGB60, GSGFX_VIDEO_FRAME_480, false,
                      GSGFX_VIDEO_FILTER_DEFLICKER, false);
    return 0;
}

static const u32 MOVIE_TEST_COUNT = 16;

u16 *_dbgMenuMovieTestGetStr(u32 index)
{
    static const char *_test_movie_str[MOVIE_TEST_COUNT] = {
        "tv_news_common", "tv_news_ren", "tv_music_chiril", "tv_deathgold_appear",
        "tv_agent_report", "tv_cyobin_comments", "tv_battle_demo", "tv_colosseum_demo",
        "tv_colosseum_demo_lugia", "tpc_logo", "gs_logo", "auto_demo", "ending",
        "staffroll", "relive_complete", "event_battle_192x144",
    };
    static u16 strbuf[32];

    if (index >= MOVIE_TEST_COUNT) {
        index = MOVIE_TEST_COUNT - 1;
    }
    GScharMakeFromSJIS(strbuf, (char *)_test_movie_str[index]);
    return strbuf;
}

extern "C" s32 dbgMenuMovieTest(void)
{
    static FsysGroupID _test_movie[MOVIE_TEST_COUNT] = {
        FSYS_GROUP_ID_MOVIE_TV_NEWS_COMMON,
        FSYS_GROUP_ID_MOVIE_TV_NEWS_REN,
        FSYS_GROUP_ID_MOVIE_TV_MUSIC_CHIRIL,
        FSYS_GROUP_ID_MOVIE_TV_DEATHGOLD_APPEAR,
        FSYS_GROUP_ID_MOVIE_TV_AGENT_REPORT,
        FSYS_GROUP_ID_MOVIE_TV_CYOBIN_COMMENTS,
        FSYS_GROUP_ID_MOVIE_TV_BATTLE_DEMO,
        FSYS_GROUP_ID_MOVIE_TV_COLOSSEUM_DEMO,
        FSYS_GROUP_ID_MOVIE_TV_COLOSSEUM_DEMO_LUGIA,
        FSYS_GROUP_ID_MOVIE_TPC_LOGO,
        FSYS_GROUP_ID_MOVIE_GS_LOGO,
        FSYS_GROUP_ID_MOVIE_AUTO_DEMO,
        FSYS_GROUP_ID_MOVIE_ENDING,
        FSYS_GROUP_ID_MOVIE_STAFFROLL,
        FSYS_GROUP_ID_MOVIE_RELIVE_COMPLETE,
        FSYS_GROUP_ID_MOVIE_EVENT_BATTLE_192X144,
    };
    static MovieResolution _test_movie_wh[MOVIE_TEST_COUNT] = {
        { MOVIE_TEXTURE_WIDTH, MOVIE_TEXTURE_HEIGHT },  // tv_news_common
        { MOVIE_TEXTURE_WIDTH, MOVIE_TEXTURE_HEIGHT },  // tv_news_ren
        { MOVIE_TEXTURE_WIDTH, MOVIE_TEXTURE_HEIGHT },  // tv_music_chiril
        { MOVIE_TEXTURE_WIDTH, MOVIE_TEXTURE_HEIGHT },  // tv_deathgold_appear
        { MOVIE_TEXTURE_WIDTH, MOVIE_TEXTURE_HEIGHT },  // tv_agent_report
        { MOVIE_TEXTURE_WIDTH, MOVIE_TEXTURE_HEIGHT },  // tv_cyobin_comments
        { MOVIE_TEXTURE_WIDTH, MOVIE_TEXTURE_HEIGHT },  // tv_battle_demo
        { MOVIE_TEXTURE_WIDTH, MOVIE_TEXTURE_HEIGHT },  // tv_colosseum_demo
        { MOVIE_TEXTURE_WIDTH, MOVIE_TEXTURE_HEIGHT },  // tv_colosseum_demo_lugia
        { 640, 480 },                                   // tpc_logo
        { 640, 480 },                                   // gs_logo
        { 640, 480 },                                   // auto_demo
        { 640, 480 },                                   // ending
        { 640, 480 },                                   // staffroll
        { 640, 480 },                                   // relive_complete
        { MOVIE_TEXTURE_WIDTH, MOVIE_TEXTURE_HEIGHT },  // event_battle_192x144
    };
    static u32 _test_movie_index = 0;
    GStexture *texture;
    u32 index;
    u32 i;

    for (i = 0; i < MOVIE_TEST_COUNT; i++) {
        while (GSmoviePlayCheck(_test_movie[i]) == 1) {
            GSmovieStop(_test_movie[i]);
            GSthreadSwitch();
        }
    }
    if (menuSubOpenNumberInputID(_test_movie_index, &index, _dbgMenuMovieTestGetStr) == 0) {
        return 0;
    }
    if (index >= MOVIE_TEST_COUNT) {
        index = MOVIE_TEST_COUNT - 1;
    }
    menuSubCloseNumberInput();
    if (GSfloorGetCurrent() == FLOOR_ID_MOVIE_TEST &&
        _test_movie_wh[index].width == MOVIE_TEXTURE_WIDTH &&
        _test_movie_wh[index].height == MOVIE_TEXTURE_HEIGHT) {
        texture = floorGetActiveOffscreenTexture();
    } else {
        texture = NULL;
    }
    GSdvdFstRefresh();
    GSmoviePlay(_test_movie[index], 0, MOVIE_STREAM_LOOP_FLAG, texture);
    _test_movie_index = index;
    return 0;
}

extern "C" s32 debugMenuChangeAMemInfo(void)
{
    static s32 _disp = 0;

    switch (_disp) {
    case 0:
    case 1:
        _dbgMenuDispAMemInfoFlag = _disp;
        menuOpenCustom(MENU_ID_DEBUG_ARAM_INFO, 0, NULL, 0, 0, 0);
        _disp++;
        break;

    default:
        if (menuIsCheck(MENU_ID_DEBUG_ARAM_INFO) != 0) {
            menuClose(MENU_ID_DEBUG_ARAM_INFO);
        }
        _disp = 0;
        break;
    }
    return 0;
}

extern "C" s32 dbgMenuScriptDispLine(void)
{
    if (floorIsDispScriptInfo() == 1) {
        floorSetDispScriptInfo(0);
    } else {
        floorSetDispScriptInfo(1);
    }
    return 0;
}

extern "C" s32 dbgMenuScriptMsgTest(void)
{
    static u32 msg_id = 0;

    while (menuSubOpenNumberInputDigit(msg_id, &msg_id) == 1) {
        winMsgOpenField(msg_id, 1, 0);
        winMsgClose(1);
    }
    return 0;
}

extern "C" s32 dbgMenuScriptYesNoMsgTest(void)
{
    static u32 msg_id = 0;

    while (menuSubOpenNumberInputDigit(msg_id, &msg_id) == 1) {
        winMsgOpenField(msg_id, 1, 0);
        menuSubOpenYesNoField();
        winMsgClose(1);
    }
    return 0;
}

extern "C" s32 dbgMenuScriptSoundTest(void)
{
    static u32 snd_id = 0;

    while (menuSubOpenNumberInputDigit(snd_id, &snd_id) == 1) {
        if (snd_id == soundGetBGMID() || snd_id == soundGetEnvID()) {
            soundStop(snd_id, 1000);
        } else {
            soundOpenPlay(snd_id, 0, 127);
        }
    }
    return 0;
}

extern "C" s32 dbgMenuScriptHumanColision(void)
{
    if (floorGetHumanColision() == 1) {
        floorSetHumanColision(0);
    } else {
        floorSetHumanColision(1);
    }
    return 0;
}

// Debug menu entries that bring the partner trainers in and out, and the
// debug light view toggle.

extern "C" s32 dbgMenuScriptLightEdt(void)
{
    if (lightIsDebugMode() == 1) {
        lightSetDebugMode(0);
    } else {
        lightSetDebugMode(1);
    }
    return 0;
}

extern "C" s32 dbgMenuPTout(void)
{
    heroSetFollowerWithID(0, 0);
    return 0;
}

extern "C" s32 dbgMenuManaPTin(void)
{
    heroSetFollowerWithID(1, 0);
    return 0;
}

extern "C" s32 dbgMenuGirlPTin(void)
{
    heroSetFollowerWithID(2, 0);
    return 0;
}

extern "C" s32 dbgMenuKleinPTin(void)
{
    heroSetFollowerWithID(3, 0);
    return 0;
}
