#include <types.h>
#include <AppScript.h>
#include <GSmodel.h>
#include <floor.h>
#include <floorEvent.h>
#include <floorManager.h>
#include <hero.h>
#include <menuBattleDisk.h>
#include <menuMoveDemo.h>
#include <menuPcBox.h>
#include <relivehall.h>
#include <script.h>
#include <menuTitle.h>
#include <WorldMap.h>
#include <app/floor/floorDataBios.h>
#include <app/menu/menuBingo.h>

enum FloorCommand {
    FloorCommandGetCurrentFloor = 16,
    FloorCommandGetCurrentGroupID,
    FloorCommandGetPrevFloorID,
    FloorCommandGetNextFloorID,
    FloorCommandGetNextPosIndex,
    FloorCommandSetBattleResume,
    FloorCommandLinkFloor,
    FloorCommandLinkFloorWithSE,
    FloorCommandCtrlDoor,
    FloorCommandCtrlElevator,
    FloorCommandSetTresureDisp,
    FloorCommandChangeTresure,
    FloorCommandSetCharDisp,
    FloorCommandSetCharPos,
    FloorCommandSetFadeScript,
    FloorCommandSetBattleResume2,
    FloorCommandSetBattleResume3,
    FloorCommandClearReturnPoint,
    FloorCommandSetOffscreenIndex,
    FloorCommandSetCharPosVector,
    FloorCommandOpenWorldMap,
    FloorCommandOpenTitle,
    FloorCommandPushFloor,
    FloorCommandPushHologramFloor,
    FloorCommandPushReliveHallFloor,
    FloorCommandCtrlElevatorWithPeople,
    FloorCommandChangePos,
    FloorCommandPushReliveHallTutorialFloor,
    FloorCommandOpenBingoBattle,
    FloorCommandGetBingoResult,
    FloorCommandGetBingoLine,
    FloorCommandGetPosListPosition,
    FloorCommandGetPosListAngle,
    FloorCommandLinkFloorWithFade,
    FloorCommandPlayMovie,
    FloorCommandOpenBattleDisk,
    FloorCommandGetBattleDiskSelectID,
    FloorCommandGetBattleDiskResult,
    FloorCommandGetBingoNum,
    FloorCommandGetBingoEpoint,
    FloorCommandGetBingoMball,
    FloorCommandIsReliveReadyDarkLugiaExist,
    FloorCommandRegisterLight,
    FloorCommandRegisterCamera,
    FloorCommandOpenBattleDiskFight,
    FloorCommandReleaseOffscreen,
    FloorCommandGetReliveHallTutorialIsCancelExit,
    FloorCommandMoveDemo,
    FloorCommandIsReliveReadyDarkLugiaExist2,
    FloorCommandGetBingoMode,
    FloorCommandGetReliveReadyVisitorQuantity,
    FloorCommandSetShadowDistLimits
};

int AppScript::cmpFloor(int command, GSscript::tigaVariant* args, GSscript::tigaVariant* result)
{
    Hero* hero = Hero::getHeroPtr();

    switch (command) {
    case FloorCommandGetCurrentFloor:
        result->setInteger(GSfloorGetCurrent());
        break;

    case FloorCommandGetCurrentGroupID:
        result->setInteger(floorGetCurrentGroupID());
        break;

    case FloorCommandGetPrevFloorID:
        result->setInteger(floorGetPrevFloorID());
        break;

    case FloorCommandGetNextFloorID:
        result->setInteger(floorGetNextFloorID());
        break;

    case FloorCommandGetNextPosIndex:
        result->setInteger(floorGetNextPosIndex());
        break;

    case FloorCommandSetBattleResume:
        hero->setBattleResumeFloorID(args[1].getInteger());
        hero->setBattleResumeFloorIndex(args[3].getInteger());
        break;

    case FloorCommandLinkFloor:
        floorLink(args[1].getInteger(), args[2].getInteger());
        floorWaitForChange();
        break;

    case FloorCommandLinkFloorWithSE:
        floorLinkWithSE(args[1].getInteger(), args[2].getInteger(), args[3].getInteger());
        floorWaitForChange();
        break;

    case FloorCommandCtrlDoor:
        result->setInteger(floorEventCtrlDoor(args[1].getInteger(), args[2].getInteger(), args[3].getInteger()));
        break;

    case FloorCommandCtrlElevator:
        result->setInteger(floorEventCtrlElevator(args[1].getInteger(), args[2].getInteger(), args[3].getInteger(), 0, 0));
        break;

    case FloorCommandCtrlElevatorWithPeople: {
        GSresID* people = args[4].getPeople();
        result->setInteger(floorEventCtrlElevator(args[1].getInteger(), args[2].getInteger(), args[3].getInteger(), people->groupId, people->resourceId));
        break;
    }

    case FloorCommandSetTresureDisp:
        floorEventSetTresureDisp(args[1].getInteger(), args[2].getInteger());
        break;

    case FloorCommandChangeTresure:
        result->setInteger(floorEventChangeTresure(args[1].getInteger(), args[2].getInteger(), args[3].getInteger()));
        break;

    case FloorCommandSetCharDisp:
        result->setInteger(scriptFloorCharSetDisp(args[1].getInteger(), args[2].getInteger()));
        break;

    case FloorCommandSetCharPos:
        result->setInteger(scriptFloorCharSetPos(args[1].getInteger(), args[2].getSingle(), args[3].getSingle(), args[4].getSingle()));
        break;

    case FloorCommandSetFadeScript:
        floorSetFadeScript(args[1].getInteger(), args[2].getInteger());
        break;

    case FloorCommandSetBattleResume2:
        hero->setBattleResumeFloorID(args[1].getInteger());
        hero->setBattleResumeFloorIndex(args[3].getInteger());
        break;

    case FloorCommandSetBattleResume3:
        hero->setBattleResumeFloorID(args[1].getInteger());
        hero->setBattleResumeFloorIndex(args[3].getInteger());
        break;

    case FloorCommandClearReturnPoint:
        floorClearReturnPoint();
        break;

    case FloorCommandSetOffscreenIndex:
        result->setInteger(floorSetOffscreenIndex(args[1].getInteger()));
        floorOffscreenPlayWait();
        break;

    case FloorCommandSetCharPosVector: {
        GSvec* vector = args[1].getVector();
        result->setInteger(scriptFloorCharSetPos(args[1].getInteger(), vector->x, vector->y, vector->z));
        break;
    }

    case FloorCommandOpenTitle:
        menuTitleMainSub();
        break;

    case FloorCommandOpenWorldMap:
        menuWorldMapMXMain();
        break;

    case FloorCommandPushFloor:
        GSfloorPush(args[1].getInteger());
        floorWaitForChange();
        break;

    case FloorCommandPushHologramFloor:
        GSfloorPush(FLOOR_ID_HOLOGRAM);
        floorWaitForChange();
        break;

    case FloorCommandPushReliveHallFloor:
        GSfloorPush(FLOOR_ID_RELIVE_HALL);
        floorWaitForChange();
        break;

    case FloorCommandChangePos: {
        long floorID = args[1].getInteger();
        f32 x = args[2].getSingle();
        f32 y = args[3].getSingle();
        f32 z = args[4].getSingle();
        floorChangePos(floorID, args[5].getInteger(), x, y, z);
        break;
    }

    case FloorCommandPushReliveHallTutorialFloor:
        GSfloorPush(FLOOR_ID_RELIVE_HALL_TUTORIAL);
        floorWaitForChange();
        break;

    case FloorCommandOpenBingoBattle:
        menuBattleDeBingo();
        floorWaitForChange();
        break;

    case FloorCommandGetBingoResult:
        result->setInteger(menuBattleDeBingoGetResult());
        break;

    case FloorCommandGetBingoLine:
        result->setInteger(menuBattleDeBingoGetLine());
        break;

    case FloorCommandGetPosListPosition: {
        GSvec position;
        if (!floorDataBiosGetPosListData(args[1].getInteger(), &position, 0)) {
            result->setInteger(0);
            return GSscript::MethodStopPass;
        }
        setRpVec(&position);
        break;
    }

    case FloorCommandGetPosListAngle: {
        f32 angle;
        if (!floorDataBiosGetPosListData(args[1].getInteger(), 0, &angle)) {
            result->setInteger(0);
            return GSscript::MethodStopPass;
        }
        result->setSingle(angle);
        break;
    }

    case FloorCommandLinkFloorWithFade:
        floorLink(args[1].getInteger(), args[2].getInteger());
        floorSetFadeScript(args[3].getInteger(), args[4].getInteger());
        floorWaitForChange();
        break;

    case FloorCommandPlayMovie:
        floorMoviePlay(args[1].getInteger(), args[2].getInteger() != 0, args[3].getInteger() != 0, args[4].getInteger(), args[5].getInteger(), args[6].getInteger());
        floorOffscreenPlayWait();
        break;

    case FloorCommandOpenBattleDisk:
        menuBattleDiskOpen();
        floorWaitForChange();
        break;

    case FloorCommandGetBattleDiskSelectID:
        result->setInteger(menuBattleDiskGetSelectID());
        break;

    case FloorCommandGetBattleDiskResult:
        result->setInteger(menuBattleDiskGetResult());
        break;

    case FloorCommandGetBingoNum:
        result->setInteger(menuBattleDeBingoGetNum());
        break;

    case FloorCommandGetBingoEpoint:
        result->setInteger(menuBattleDeBingoGetEpoint());
        break;

    case FloorCommandGetBingoMball:
        result->setInteger(menuBattleDeBingoGetMball());
        break;

    case FloorCommandIsReliveReadyDarkLugiaExist:
        result->setInteger(CReliveHall::getPointer()->isReliveReadyDarkLugiaExist());
        break;

    case FloorCommandRegisterLight:
        floorRegisterLight(floorGetCurrentGroupID(), args[1].getInteger());
        break;

    case FloorCommandRegisterCamera:
        floorRegisterCamera(floorGetCurrentGroupID(), args[1].getInteger());
        break;

    case FloorCommandOpenBattleDiskFight:
        menuBattleDiskOpenFight();
        floorWaitForChange();
        break;

    case FloorCommandReleaseOffscreen:
        floorReleaseOffscreen();
        break;

    case FloorCommandGetReliveHallTutorialIsCancelExit:
        result->setInteger(menuReliveHallTutorialGetIsCancelExit());
        break;

    case FloorCommandMoveDemo:
        menuMoveDemo(args[1].getInteger());
        break;

    case FloorCommandIsReliveReadyDarkLugiaExist2:
        result->setInteger(CReliveHall::getPointer()->isReliveReadyDarkLugiaExist());
        break;

    case FloorCommandGetBingoMode:
        result->setInteger(menuBattleDeBingoGetMode());
        break;

    case FloorCommandGetReliveReadyVisitorQuantity:
        result->setInteger(CReliveHall::getPointer()->getReliveReadyVisitorQuantity());
        break;

    case FloorCommandSetShadowDistLimits:
        GSmodelSetShadowDistLimits(args[1].getSingle(), args[2].getSingle());
        break;
    }

    return GSscript::MethodContinue;
}
