#ifndef SYSVARS_H
#define SYSVARS_H

#include <types.h>

struct StartupSettings {
    s32 debugSysvars;
    s32 consoleMemoryMode;
    s32 perfbar;
    s32 errorTrap;
    s32 displayMemorySize;
    s32 battleDebugMenuFlag;
    s32 battleDebugDeckGroup;
    s32 battleDebugEncounterId;
    s32 battleDebugStoryEncounterId;
    s32 battleDebugHundredEncounterId;
    s32 battleDebugImmediateEncounterId;
    s32 battleDebugVirtualEncounterId;
    s32 battleDebugBingoEncounterId;
    s32 battleDebugColosseumEncounterId;
    s32 battleDebugItemSet1;
    s32 battleDebugAutoEncounter;
    s32 fieldDebugPokedoru;
    s32 fieldDebugPokecoupon;
    char localIp[16];
    char gamecubeIp[16];
    s32 serverPort;
    s32 outputPort;
    char netmask[16];
    char gateway[16];
    s32 heroCollisionDisableButton;
};

extern "C" StartupSettings startupSettings;

#endif
