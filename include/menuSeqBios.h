#ifndef MENU_SEQ_BIOS_H
#define MENU_SEQ_BIOS_H

#include <types.h>

// Command codes stored in MenuSeqData::mCommand.
enum MenuSeqCommand {
    MENU_SEQ_CMD_END = 0,
    MENU_SEQ_CMD_WAIT = 1,
    MENU_SEQ_CMD_DISP = 2,
    MENU_SEQ_CMD_MOVE = 3,
    MENU_SEQ_CMD_SCALE = 6,
    MENU_SEQ_CMD_COLOR = 7,
    MENU_SEQ_CMD_TEXTURE = 8,
    MENU_SEQ_CMD_MOVE_TO_ANCHOR = 9,
    MENU_SEQ_CMD_LOOP = 10,
    MENU_SEQ_CMD_EXCLUDE_FROM_BUSY_CHECK = 11
};

enum MenuSeqMoveOption {
    MENU_SEQ_MOVE_ABSOLUTE,
    MENU_SEQ_MOVE_RELATIVE
};

enum MenuSeqLoopOption {
    MENU_SEQ_LOOP_DECREMENT,
    MENU_SEQ_LOOP_NO_DECREMENT
};

static const s32 MENU_SEQ_NORMAL_SCALE_PERCENT = 100;

enum MenuSeqMoveCurve {
    MENU_SEQ_MOVE_CURVE_LINEAR = 0,
    MENU_SEQ_MOVE_CURVE_QUADRATIC,
    MENU_SEQ_MOVE_CURVE_SQRT,
    MENU_SEQ_MOVE_CURVE_LINEAR_ALIAS
};

// Axis bits stored in MenuSeqData::mAxisHold: the held axis keeps its current
// value instead of moving to the command's target.
enum MenuSeqAxisHold {
    MENU_SEQ_AXIS_HOLD_X = 1,
    MENU_SEQ_AXIS_HOLD_Y = 2
};

// One command of a menu window sequence.
typedef struct MenuSeqData {
    u8 mCommandOption : 1; // MOVE: relative coordinates. LOOP: do not decrement the repeat count.
    u8 mMoveCurve : 2;     // MOVE and MOVE_TO_ANCHOR: MenuSeqMoveCurve.
    u8 mAxisHold : 2;  // Commands 3 and 9: bits from MenuSeqAxisHold.
    u8 mReserved : 3;
    u8 mCommand;       // Command code, see MenuSeqCommand.
    s16 mCount;        // Command-dependent count: frames to wait or
                       // interpolate over, or the repeat count of a command
                       // that loops back to the index in mOperands[0].
    s32 mOperands[2];  // Command operands, read according to the command code.
} MenuSeqData;

enum MenuSequenceId {
    MENU_SEQ_FIGHT_WINDOW_OPEN = 32,
    MENU_SEQ_FIGHT_WINDOW_CLOSE = 34,
    MENU_SEQ_UNK_82 = 82,
    MENU_SEQ_NAME_ENTRY_OPEN = 88,
    MENU_SEQ_NAME_ENTRY_CLOSE = 92,
    MENU_SEQ_POCKET_WINDOW_OPEN = 96,
    MENU_SEQ_POCKET_WINDOW_CLOSE = 100,
    MENU_SEQ_POCKET_ACTION_OPEN = 104,
    MENU_SEQ_POCKET_ACTION_CLOSE = 108,
    MENU_SEQ_QUANTITY_OPEN = 112,
    MENU_SEQ_QUANTITY_CLOSE = 116,
    MENU_SEQ_SHOP_OPEN = 120,
    MENU_SEQ_SHOP_CLOSE = 124,
    MENU_SEQ_UNK_264 = 264,
    MENU_SEQ_CURSOR_FOLLOW = 321,
    MENU_SEQ_SAVE_WINDOW_OPEN = 383,
    MENU_SEQ_SAVE_WINDOW_CLOSE = 389,
    MENU_SEQ_UNK_405 = 405,
    MENU_SEQ_FIGHT_STATUS_LEFT_DOWN_OUT = 413,
    MENU_SEQ_FIGHT_STATUS_UP_RIGHT_OUT = 417,
    MENU_SEQ_FIGHT_STATUS_LEFT_DOWN_IN = 421,
    MENU_SEQ_FIGHT_STATUS_UP_RIGHT_IN = 425,
    MENU_SEQ_POKEMON_TRADE_SELECT_SLIDE_IN = 444,
    MENU_SEQ_PC_BOX_OPEN = 452,
    MENU_SEQ_PC_BOX_CLOSE = 456,
    MENU_SEQ_UNK_476 = 476,
    MENU_SEQ_BATTLE_DISK_POKEMON_LEFT_OPEN = 486,
    MENU_SEQ_BATTLE_DISK_POKEMON_LEFT_CLOSE = 490,
    MENU_SEQ_BATTLE_DISK_POKEMON_RIGHT_OPEN = 494,
    MENU_SEQ_BATTLE_DISK_POKEMON_RIGHT_CLOSE = 498
};

#ifdef __cplusplus
extern "C" {
#endif

extern u32 _menu_seq_number;
extern MenuSeqData _menu_seq[];

MenuSeqData *menuSeqBiosGetPtr(u32 sequenceID);

#ifdef __cplusplus
}
#endif

#endif
