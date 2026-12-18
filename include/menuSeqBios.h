#ifndef MENU_SEQ_BIOS_H
#define MENU_SEQ_BIOS_H

#include <types.h>

// One command of a menu window sequence. The sequence player walks the records
// by index, so each record is a command header followed by its two operands.
typedef struct MenuSeqData {
    u8 mFlags;         // Bit flags tested when the command is played.
    u8 mCommand;       // Command code, 0-11.
    s16 mCount;        // Command-dependent count: frames to wait or
                       // interpolate over, or the repeat count of a command
                       // that loops back to the index in mOperands[0].
    s32 mOperands[2];  // Command operands, read according to the command code.
} MenuSeqData;

enum MenuSequenceId {
    MENU_SEQ_SHOP_OPEN = 120,
    MENU_SEQ_SHOP_CLOSE = 124,
    MENU_SEQ_FIGHT_STATUS_LEFT_DOWN_OUT = 413,
    MENU_SEQ_FIGHT_STATUS_UP_RIGHT_OUT = 417,
    MENU_SEQ_FIGHT_STATUS_LEFT_DOWN_IN = 421,
    MENU_SEQ_FIGHT_STATUS_UP_RIGHT_IN = 425,
    MENU_SEQ_POKEMON_TRADE_SELECT_SLIDE_IN = 444,
    MENU_SEQ_PC_BOX_OPEN = 452,
    MENU_SEQ_PC_BOX_CLOSE = 456
};

#ifdef __cplusplus
extern "C" {
#endif

MenuSeqData *menuSeqBiosGetPtr(u32 sequenceID);

#ifdef __cplusplus
}
#endif

#endif
