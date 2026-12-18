#ifndef FLOOR_EVENT_H
#define FLOOR_EVENT_H

#include <types.h>

struct FloorDoorEntry {
    s8 openMotion;
    s8 closeMotion;
    s8 middleMotion;
    s8 alternateMotion;
    u8 reserved04;
    s8 enterMotion;
    s8 exitMotion;
    u8 soundKind;
    u8 modelPart;
    u8 reserved09;
    s16 collisionIndex;
    u8 reserved0C;
    u8 reserved0D;
    u16 openFlag;
    u16 closeFlag;
    u16 reserved12;
    u32 modelResourceID;
};

enum TreasureKind {
    TREASURE_KIND_ITEM = 1,
    TREASURE_KIND_MONEY = 2,
    TREASURE_KIND_ITEM_VARIANT = 4
};

enum ElevatorMode {
    ELEVATOR_MODE_BOARD = 0x01,
    ELEVATOR_MODE_DISEMBARK = 0x02,
    ELEVATOR_MODE_ENTER = 0x04,
    ELEVATOR_MODE_EXIT = 0x08,
    ELEVATOR_MODE_FINAL_FRAME = 0x10,
    ELEVATOR_MODE_ATTACH = 0x20,
    ELEVATOR_MODE_WAIT = 0x40,
    ELEVATOR_MODE_SOUND = 0x80,
    ELEVATOR_MODE_BOARD_WITH_SOUND = ELEVATOR_MODE_BOARD | ELEVATOR_MODE_SOUND,
    ELEVATOR_MODE_DISEMBARK_WITH_SOUND = ELEVATOR_MODE_DISEMBARK | ELEVATOR_MODE_SOUND,
    ELEVATOR_MODE_STOP = ELEVATOR_MODE_WAIT | ELEVATOR_MODE_SOUND,
    ELEVATOR_MODE_GET_DURATION = 256
};

extern "C" {
extern u32* floor_door_list_number;
extern FloorDoorEntry* floor_door_list;

s32 floorEventGetTresure(u8 kind, u32 item, s32 count);
s32 floorEventGetTresureEx(u8 kind, u32 item, s32 count, u8 mode);
void floorEventSetTresureDisp(u32 index, bool disp);
s32 floorEventChangeTresure(u32 index, u16 value, u8 count);
s32 floorEventCtrlDoor(u32 floor, u32 index, u8 mode);
s32 floorEventCtrlElevator(u32 floor, u32 index, u16 mode, u32 group, u32 id);
}

#endif
