#include <types.h>
#include <AppScript.h>
#include <GSscript.h>
#include <winMsg.h>
#include <menu.h>
#include <menuSub.h>
#include <msgctrl.h>
#include <GSmsg.h>
#include <GSthread.h>
#include <menuPokemon.h>
#include <menuPokemonChange.h>
#include <menuPocket2.h>
#include <menuPokemonStatus.h>
#include <menuNameEntry.h>
#include <menuOrre.h>
#include <menuScript.h>
#include <script.h>
#include <menuShop.h>
#include <menuPda.h>
#include <menuPanel.h>
#include <menuMewWaza.h>
#include <people.h>

static inline Pokemon* GetPokemon(GSscript::tigaVariant* value)
{
    if (value->kind == GSscript::VariantPokemon)
        return value->pokemon;
    GSscript::tigaErrMessage("pokemon not access");
    return 0;
}

static inline const void* GetMessageText(GSscript::tigaVariant* value, char* buffer)
{
    if (value->kind == GSscript::VariantFunctionPointer)
        return value->object;
    return value->getCnvString(buffer);
}

int AppScript::cmpMenu(int methodId, GSscript::tigaVariant* args, GSscript::tigaVariant* result)
{
    enum MenuMethod {
        MenuMethodOpenFieldMessage = 16,
        MenuMethodOpenFieldMessageWithSE,
        MenuMethodCloseFieldMessage,
        MenuMethodOpenFightMessage,
        MenuMethodCloseFightMessage,
        MenuMethodOpenYesNoField,
        MenuMethodOpenYesNo,
        MenuMethodOpenColosseumEnter,
        MenuMethodOpen,
        MenuMethodClose,
        MenuMethodGetCursor,
        MenuMethodSetCursor,
        MenuMethodSetMessageValue,
        MenuMethodOpenMessageSelection,
        MenuMethodSelectPartySlot = 32,
        MenuMethodSelectPartySlotAlt,
        MenuMethodRunPokemonStatus,
        MenuMethodOpenPokemonMoveList,
        MenuMethodOpenNameEntry,
        MenuMethodRunNameEntry,
        MenuMethodOpenShop = 39,
        MenuMethodOpenPda = 41,
        MenuMethodOpenPokemonExchange,
        MenuMethodOpenItemMenu = 50,
        MenuMethodOpenNumberInput = 56,
        MenuMethodOpenTutorial,
        MenuMethodOpenEevee,
        MenuMethodOpenPositionedSelection,
        MenuMethodOpenWorldMap,
        MenuMethodOpenUnderTakerMenu,
        MenuMethodCloseUnderTakerMenu,
        MenuMethodOpenUsohachi,
        MenuMethodSelectMeijinMove,
        MenuMethodSelectBasanMove,
        MenuMethodSetMoveLearnedFlag,
        MenuMethodOpenMoney,
        MenuMethodCloseMoney,
        MenuMethodGetBasanMoveLearnedFlag,
        MenuMethodOpenCoupon,
        MenuMethodCloseCoupon,
        MenuMethodOpenOrreColosseum,
        MenuMethodOpenUsohachi2,
        MenuMethodGetOrreColosseumResult,
        MenuMethodAddPdaFunction,
        MenuMethodAddPocketItemScript,
        MenuMethodRunMewMoveSequence,
        MenuMethodGetMewMove,
        MenuMethodOpenMoveTutor
    };

    static const int SelectionMessageCapacity = 128;
    u32 messageIDs[SelectionMessageCapacity];

    switch (methodId) {
    case MenuMethodOpenFieldMessage:
        result->setInteger(winMsgOpenField(args[1].getInteger(), args[2].getInteger(),
                                           args[3].getInteger()));
        break;

    case MenuMethodOpenFieldMessageWithSE:
        result->setInteger(winMsgOpenFieldWithSE(args[1].getInteger(), args[2].getInteger(),
                                                 args[3].getInteger(), args[4].getInteger()));
        break;

    case MenuMethodCloseFieldMessage:
        winMsgCloseField(args[1].getInteger());
        break;

    case MenuMethodOpenFightMessage:
        result->setInteger(winMsgOpenFight(args[1].getInteger(), args[2].getInteger(),
                                           args[3].getInteger()));
        break;

    case MenuMethodCloseFightMessage:
        winMsgCloseFight(args[1].getInteger());
        break;

    case MenuMethodOpenYesNoField:
        result->setInteger(menuSubOpenYesNoField());
        break;

    case MenuMethodOpenYesNo:
        result->setInteger(menuSubOpenYesNo(args[1].getInteger(), args[2].getInteger(),
                                            args[3].getInteger(), args[4].getInteger()));
        break;

    case MenuMethodOpenColosseumEnter:
        result->setInteger(menuSubOpenColosseumEnter(args[1].getInteger()));
        break;

    case MenuMethodOpen:
        result->setInteger(menuOpen(args[1].getInteger(), args[2].getInteger()));
        break;

    case MenuMethodClose:
        menuClose(args[1].getInteger());
        break;

    case MenuMethodGetCursor:
        result->setInteger(menuGetCursor(args[1].getInteger()));
        break;

    case MenuMethodSetCursor:
        result->setInteger(menuSetCursor(args[1].getInteger(), args[2].getInteger()));
        break;

    case MenuMethodSetMessageValue:
        if (args[1].getInteger() == MSGCTRL_VALUE_MESSAGE_STRING)
            msgctrlSetValue(MSGCTRL_VALUE_MESSAGE_STRING, (unsigned long)GSmsgGetStringPtr(args[2].getInteger()));
        else if (args[2].kind == GSscript::VariantPokemon)
            msgctrlSetValue(static_cast<MSGCTRL_VALUE>(args[1].getInteger()), (unsigned long)GetPokemon(&args[2]));
        else if (args[2].kind == GSscript::VariantInteger)
            msgctrlSetValue(static_cast<MSGCTRL_VALUE>(args[1].getInteger()), args[2].getInteger());
        else if (args[2].kind == GSscript::VariantFunctionPointer)
            msgctrlSetValue(static_cast<MSGCTRL_VALUE>(args[1].getInteger()),
                            (unsigned long)GetMessageText(&args[2], mStringBuffer));
        else if (args[2].kind == GSscript::VariantSingle)
            msgctrlSetValue(static_cast<MSGCTRL_VALUE>(args[1].getInteger()), args[2].getSingle());
        break;

    case MenuMethodOpenMessageSelection: {
        if (args[2].getInteger() >= SelectionMessageCapacity) {
            result->setInteger(0);
            return GSscript::MethodStopPass;
        }
        for (int i = 0; args[2].getInteger() > i; i++)
            messageIDs[i] = args[1].getArray()->get(i)->getInteger();
        result->setInteger(menuSubOpenSelect2(SELECT_WINDOW_NORMAL, messageIDs, args[2].getInteger(),
                                              args[3].getInteger(), args[4].getInteger(),
                                              args[5].getInteger(), args[2].getInteger(), true));
        break;
    }

    case MenuMethodSelectPartySlot:
        result->setInteger(menuPokemonOpen(PARTY_MODE_SELECT_SLOT, 0, 0));
        break;

    case MenuMethodSelectPartySlotAlt:
        result->setInteger(menuPokemonOpen(PARTY_MODE_SELECT_SLOT, 0, 0));
        break;

    case MenuMethodRunPokemonStatus:
        result->setInteger(menuPokemonStatus());
        break;

    case MenuMethodOpenPokemonMoveList:
        result->setInteger(menuPokemonStatusOpenWazaList(args[1].getInteger()));
        break;

    case MenuMethodOpenNameEntry:
        result->setInteger(menuNameEntryOpen(args[1].getInteger(), args[2].getInteger()));
        break;

    case MenuMethodRunNameEntry:
        menuNameEntry();
        break;

    case MenuMethodOpenShop:
        peopleBlock();
        menuShopOpen(args[1].getInteger());
        peopleUnblock();
        break;

    case MenuMethodOpenPda:
        menuPda();
        break;

    case MenuMethodOpenPokemonExchange:
        mCurrentThread->setSaveFlag(false);
        menuPokemonChange();
        break;

    case MenuMethodOpenItemMenu:
        scriptOpenItemMenu();
        break;

    case MenuMethodOpenNumberInput: {
        static const long NumberInputNoResult = -1;
        u32 enteredNumber;

        if (menuSubOpenNumberInputDigit(args[1].getInteger(), &enteredNumber) == MENU_SUB_NUMBER_INPUT_ACCEPTED) {
            result->setInteger(enteredNumber);
        } else {
            result->setInteger(NumberInputNoResult);
        }
        break;
    }

    case MenuMethodOpenTutorial:
        result->setInteger(menuScriptTutorial());
        break;

    case MenuMethodOpenEevee:
        result->setInteger(menuScriptEevee());
        break;

    case MenuMethodOpenPositionedSelection: {
        if (args[3].getInteger() >= SelectionMessageCapacity) {
            result->setInteger(0);
            return GSscript::MethodStopPass;
        }
        for (int i = 0; args[3].getInteger() > i; i++)
            messageIDs[i] = args[2].getArray()->get(i)->getInteger();
        result->setInteger(menuSubOpenSelect2(args[1].getInteger(), messageIDs,
                                              args[3].getInteger(), args[4].getInteger(),
                                              args[5].getInteger(), args[6].getInteger(),
                                              args[7].getInteger(), args[8].getInteger()));
        break;
    }

    case MenuMethodOpenWorldMap:
        GSthreadSwitch();
        menuScriptOpenWorldMap(args[1].getInteger());
        break;

    case MenuMethodOpenUnderTakerMenu:
        menuIntUnderTakerMenuOpen();
        break;

    case MenuMethodCloseUnderTakerMenu:
        menuIntUnderTakerMenuClose();
        break;

    case MenuMethodOpenUsohachi:
        menuScriptUsohachi();
        break;

    case MenuMethodSelectMeijinMove:
        result->setInteger(menuScriptWazaMeijin(args[1].getInteger()));
        break;

    case MenuMethodSelectBasanMove: {
        bool tutorFlag;

        GSthreadSwitch();
        result->setInteger(menuScriptWazaBasan(&tutorFlag));
        break;
    }

    case MenuMethodSetMoveLearnedFlag:
        GSthreadSwitch();
        menuScriptSetWazaOboetaFlag(args[1].getInteger());
        break;

    case MenuMethodOpenMoney:
        menuScriptMoneyOpen(args[1].getInteger(), args[2].getInteger());
        break;

    case MenuMethodCloseMoney:
        menuScriptMoneyClose();
        break;

    case MenuMethodGetBasanMoveLearnedFlag:
        result->setInteger(menuScriptWazaBasanCheck());
        break;

    case MenuMethodOpenCoupon:
        menuScriptCouponOpen((s8)args[1].getInteger(), (s8)args[2].getInteger());
        break;

    case MenuMethodCloseCoupon:
        menuScriptCouponClose();
        break;

    case MenuMethodOpenOrreColosseum:
        menuOrreColosseum(args[1].getInteger());
        break;

    case MenuMethodOpenUsohachi2:
        menuScriptUsohachi2();
        break;

    case MenuMethodGetOrreColosseumResult:
        result->setInteger(menuOrreColosseumGetResult());
        break;

    case MenuMethodAddPdaFunction:
        menuScriptPdaAddFunc(args[1].getInteger());
        break;

    case MenuMethodAddPocketItemScript:
        menuPocket2AddItemScript(args[1].getInteger(), args[2].getInteger());
        break;

    case MenuMethodRunMewMoveSequence:
        result->setInteger(mewWazaSequence());
        break;

    case MenuMethodGetMewMove:
        result->setInteger(mewWazaGet(args[1].getInteger()));
        break;

    case MenuMethodOpenMoveTutor:
        result->setInteger(menuPokemonOpen(PARTY_MODE_MOVE_TUTOR,
                                           scriptPokemonTeachWazaIndex(args[1].getInteger()), 0));
        break;
    }
    return GSscript::MethodContinue;
}
