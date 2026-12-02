#ifndef LIGHT_H
#define LIGHT_H
#include <types.h>
#include <GSlight.h>
#ifdef __cplusplus
extern "C" {
#endif
void scriptLightSetMotion(int, int, int, int);
void scriptLightStopMotion(int);
int scriptLighgtWaitMotion(int, int);
GSlight* lightGetLight(int);
int lightGetLightSize(void);
void lightInit(void);
u8 lightIsDebugMode(void);
void lightSetDebugMode(u8 enable);
#ifdef __cplusplus
}
#endif
#endif
