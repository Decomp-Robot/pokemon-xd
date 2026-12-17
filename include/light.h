#ifndef LIGHT_H
#define LIGHT_H
#include <types.h>
#include <GSlight.h>
#ifdef __cplusplus
extern "C" {
#endif
void scriptLightSetMotion(unsigned long lightID, int motion, int frame, int loop);
void scriptLightStopMotion(unsigned long lightID);
int scriptLighgtWaitMotion(unsigned long lightID, int wait);
GSlight* lightGetLight(int);
int lightGetLightSize(void);
void lightInit(void);
u8 lightIsDebugMode(void);
void lightSetDebugMode(u8 enable);
#ifdef __cplusplus
}
#endif
#endif
