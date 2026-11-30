#ifndef GAME_RUNTIME_H
#define GAME_RUNTIME_H

#include <types.h>

#ifdef __cplusplus
extern "C" {
#endif

s32 gameRuntimeMain(s32 argc, char **argv);
s32 pokecoloGetMode(void);
void pokecoloIsDVDETHMode(s32 language);
void pokecoloCheckDiskTray(void);
void pokecoloGfxResetShutdownCallback(void);
void pokecoloFloorSetupThread(void);
void pokecoloWaitForFileRead(void);
void pokecoloFloorSetupComplete(void);
void mainAntiActionReplay(u32 appID, u32 userData);
extern u8 debugModeFlag;

#ifdef __cplusplus
}
#endif

#endif
