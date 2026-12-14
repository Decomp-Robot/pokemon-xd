#include <camera.h>
#include <dbgMenu.h>
#include <menu.h>
#include <types.h>

void dbgMenuCameraInit(void)
{
}

s32 dbgMenuCameraResetFloor(void)
{
    cameraResetFloor();
    return 0;
}

s32 dbgMenuCameraChangeDisp(void)
{
    if (menuIsCheck(MENU_ID_DEBUG_CAMERA) != 0) {
        menuClose(MENU_ID_DEBUG_CAMERA);
    } else {
        menuOpenCustom(MENU_ID_DEBUG_CAMERA, 0, 0, 0, 1, 0);
        menuSetPosition(MENU_ID_DEBUG_CAMERA, DBG_MENU_CAMERA_WINDOW_X, DBG_MENU_CAMERA_WINDOW_Y);
    }
    return 0;
}

s32 dbgMenuCameraSetType(void* window, s32 index)
{
    switch (index) {
    case 0:
    default:
        cameraSetType(CAMERA_NORMAL);
        break;
    case 1:
        cameraSetType(CAMERA_PAD_ROTATE);
        break;
    case 2:
        cameraSetType(CAMERA_PAD_MOVE);
        break;
    }
    return 0;
}



