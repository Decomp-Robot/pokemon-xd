#include <GSscratch.h>
#include <dolphin/ai.h>
#include <dolphin/ar.h>
#include <dolphin/os.h>
#include <string.h>
#include <GSmem.h>
#include <GSlog.h>
#include <GSdvd.h>
#include <GSgfxInit.h>
#include <pokecolo.h>
#include <sysvars.h>

extern "C" {
void sysvarsReadSettings(int *, char ***);
void *GSmemInit(void *, void *, s32);
u32 GSfsysCreateLocalHeap(void);
u32 GSfsysCreateCacheHeap(void);
u32 floorCreateLocalHeap(void);
void GSmemInitSysdolAllocator(void);
void sysvarsShowDebug(void);
s32 gameRuntimeMain(s32, char **);
extern StartupSettings startupSettings;
}

/* Stack the AI DMA callbacks run on. */
u8 aiStackMem[0x4000];

/* ARAM allocation stack indices ARInit manages. */
u32 aramMemArray[2];

int main(int argc, char **argv)
{
    pokecoloInitRomVersion();
    memset((void *)0x80001800, 0, 0x1800);
    sysvarsReadSettings(&argc, &argv);

    if (OSGetConsoleSimulatedMemSize() > 0x01800000) {
        if (startupSettings.consoleMemoryMode == 0x18) {
            OSSetArenaHi((void *)0x817ED780);
        } else if (startupSettings.consoleMemoryMode == 0x30) {
            OSSetArenaHi((void *)0x82DED720);
        }
    }

    void *arenaLo = OSGetArenaLo();
    OSGetArenaHi();
    OSSetArenaLo(GSmemInit(arenaLo, OSGetArenaHi(), 4));

    GSfsysCreateLocalHeap();
    GSfsysCreateCacheHeap();
    floorCreateLocalHeap();

    arenaLo = OSGetArenaLo();
    void *arenaHi = OSGetArenaHi();
    extern s32 g_hSysdolphineHeap;
    extern s32 g_hFloorHeap;
    GSmemSetCurrentHeap(
        g_hSysdolphineHeap = GSmemCreateHeap(arenaLo, arenaHi));
    OSSetArenaLo(arenaHi);
    g_hFloorHeap = g_hSysdolphineHeap;
    GSmemInitSysdolAllocator();

    _GSgfxInitParms init;
    init.enableErrorTrap = startupSettings.errorTrap != 0;
    init.pass0FifoSize = 320 * 1024;
    init.pass1FifoSize = 320 * 1024;
    init.matrixStackCapacity = 16;
    switch (pokecoloGetCountryCode()) {
    case POKECOLO_COUNTRY_CODE_JAPAN:
    case POKECOLO_COUNTRY_CODE_USA:
        init.video.mode = GSGFX_VIDEO_MODE_NTSC;
        break;
    case POKECOLO_COUNTRY_CODE_EUROPE:
        init.video.mode = GSGFX_VIDEO_MODE_PAL;
        break;
    }
    init.video.xfbCount = 2;
    init.video.efbHeight = 480;
    GSgfxInit(&init);

    if (startupSettings.debugSysvars == 1) {
        sysvarsShowDebug();
    }
    ARInit(aramMemArray, 2);
    ARQInit();
    AIInit(aiStackMem + sizeof(aiStackMem) - 8);
    ARQSetChunkSize(0x8000);
    GSlogInit(0x8000, 2);
    GSscratchInit(0);

    GSdvdSetDVDServer(startupSettings.localIp,
                      (u16)startupSettings.serverPort);
    GSdvdSetReportServer(startupSettings.localIp,
                         (u16)startupSettings.outputPort, 1);
    GSdvdSetGCClient(startupSettings.gamecubeIp,
                     startupSettings.netmask,
                     startupSettings.gateway, 1);
    return gameRuntimeMain(argc, argv);
}
