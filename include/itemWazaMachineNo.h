#ifndef ITEM_WAZA_MACHINE_NO_H
#define ITEM_WAZA_MACHINE_NO_H

#include <types.h>

struct ItemWazaMachineNo {
    u8 mHidenFlag;
    u32 mWazaID;
};

#ifdef __cplusplus
extern "C" {
#endif
extern ItemWazaMachineNo item_waza_machine_no[];
extern u32 item_waza_machine_no_number;
#ifdef __cplusplus
}
#endif

#endif
