#ifndef MENU_MEW_WAZA_H
#define MENU_MEW_WAZA_H

#include <types.h>

#ifdef __cplusplus
extern "C" {
#endif

u16 mewWazaGet(long index);
long mewWazaSequence(void);
long menuMewWazaGetMenuDataID(void);

#ifdef __cplusplus
}
#endif

#endif
