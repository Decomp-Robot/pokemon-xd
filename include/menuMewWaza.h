#ifndef MENU_MEW_WAZA_H
#define MENU_MEW_WAZA_H

#include <types.h>

struct tagWINDOW_WORK;
struct tagSPRITE_WORK;

#ifdef __cplusplus
extern "C" {
#endif

long menuMewWazaDraw(struct tagWINDOW_WORK *window, struct tagSPRITE_WORK *sprite);
u16 mewWazaGet(long index);
long mewWazaSequence(void);
long menuMewWazaGetMenuDataID(void);

#ifdef __cplusplus
}
#endif

#endif
