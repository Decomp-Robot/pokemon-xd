#include <types.h>
#include <AppScript.h>
#include <GSscript.h>
#include <darkPokemon.h>
#include <floorEvent.h>
#include <hero.h>
#include <heroMove.h>
#include <people.h>
#include <recovery.h>
#include <relivehall.h>
#include <script.h>
#include <string.h>
#include <app/pcbox/pcbox.h>
#include <app/recovery/recoveryEvent.h>

static inline Pokemon* GetPokemon(GSscript::tigaVariant* value)
{
    if (value->kind == GSscript::VariantPokemon)
        return value->pokemon;
    GSscript::tigaErrMessage("pokemon not access");
    return 0;
}

int AppScript::cmpHero(int methodId, GSscript::tigaVariant* args, GSscript::tigaVariant* result)
{
    enum HeroMethod {
        HeroMethodMoveInit = 16,
        HeroMethodMoveMain,
        HeroMethodMoveInitEvent,
        HeroMethodMoveTermEvent,
        HeroMethodMoveAddAutoEvent,
        HeroMethodPartyChange,
        HeroMethodMoveSetNeckMode,
        HeroMethodCheckHizukiFollow,
        HeroMethodHeroCtrlElevator,
        HeroMethodHizukiAway,
        HeroMethodGetItem,
        HeroMethodAddItem,
        HeroMethodHaveItem,
        HeroMethodAddPokedoru,
        HeroMethodGetPokedoru,
        HeroMethodGetPremium,
        HeroMethodSetPremium,
        HeroMethodAddPremium,
        HeroMethodGetPokemonNum,
        HeroMethodGetDarkPokemonNum,
        HeroMethodGetPokemonNickName,
        HeroMethodCatchPokemon,
        HeroMethodGetDarkPointZeroPokemonNum,
        HeroMethodRecoveryPokemon,
        HeroMethodBattleMountainEnd,
        HeroMethodGetLivingPokemonCount,
        HeroMethodGetEmptySlot,
        HeroMethodGetPartyPokemonCount,
        HeroMethodGetPokemon,
        HeroMethodIsMinePokemon,
        HeroMethodPeopleChangeFollower,
        HeroMethodGetFollower,
        HeroMethodSetFollower,
        HeroMethodGetSnatchSuccessNum,
        HeroMethodMoveSlowStop,
        HeroMethodIsReliveReadyPokemonExist,
        HeroMethodIsPokemonBoxFull,
        HeroMethodGetLegendPokemonSize,
        HeroMethodSetFollowerWithID,
        HeroMethodStoreTemochiPokemon,
        HeroMethodCheckTemochiPokemon,
        HeroMethodRecoveryEventCommon,
        HeroMethodRecoveryEventPC,
        HeroMethodGetDarkPokemonReliveNum,
        HeroMethodGetEarthRibbon,
        HeroMethodGetPoint,
        HeroMethodSetPoint,
        HeroMethodAddPoint,
        HeroMethodGetScenarioPokemonCount,
        HeroMethodSetHeroStyle,
        HeroMethodMoveSetSmoothFloorLink,
        HeroMethodGetTreasure,
        HeroMethodSearchPcBoxPokemon,
        HeroMethodDeletePokemon
    };

    Hero* hero = Hero::getHeroPtr();

    switch (methodId) {
    case HeroMethodMoveInit:
        result->setInteger(heroMoveInit(args[1].getVector(), args[2].getVector()));
        break;

    case HeroMethodMoveMain:
        result->setInteger(heroMoveMain());
        break;

    case HeroMethodMoveInitEvent:
        heroMoveInitEvent();
        break;

    case HeroMethodMoveTermEvent:
        heroMoveTermEvent();
        break;

    case HeroMethodMoveAddAutoEvent:
        heroMoveAddAutoEvent(args[1].getInteger(), args[2].getInteger(), args[3].getInteger(),
                             args[4].getInteger(), args[5].getInteger());
        break;

    case HeroMethodPartyChange:
        scriptPartyChange(args[1].getInteger() != 0);
        break;

    case HeroMethodMoveSetNeckMode:
        result->setInteger(heroMoveSetNeckMode(args[1].getInteger(), args[2].getInteger()));
        break;

    case HeroMethodCheckHizukiFollow:
        result->setInteger(scriptCheckHizukiFollow());
        break;

    case HeroMethodHeroCtrlElevator:
        result->setInteger(scriptHeroCtrlElevator((u16)args[1].getInteger(), args[2].getInteger(),
                                                  args[3].getInteger(), args[4].getInteger()));
        break;

    case HeroMethodHizukiAway: {
        GSresID* people = args[1].getPeople();
        result->setInteger(scriptHizukiAway(people->groupId, people->resourceId));
        break;
    }

    case HeroMethodGetItem:
        result->setInteger(scriptGetItem(args[1].getInteger(), args[2].getInteger()));
        break;

    case HeroMethodAddItem:
        result->setInteger(scriptAddItem(args[1].getInteger(), args[2].getInteger()));
        break;

    case HeroMethodHaveItem:
        result->setInteger(scriptHaveItem(args[1].getInteger()));
        break;

    case HeroMethodAddPokedoru:
        result->setInteger(scriptAddPokedoru(args[1].getInteger()));
        break;

    case HeroMethodGetPokedoru:
        result->setInteger(scriptGetPokedoru());
        break;

    case HeroMethodGetPremium:
        result->setInteger(scriptGetPremium());
        break;

    case HeroMethodSetPremium:
        scriptSetPremium(args[1].getInteger());
        break;

    case HeroMethodAddPremium:
        result->setInteger(scriptAddPremium(args[1].getInteger()));
        break;

    case HeroMethodGetPokemonNum:
        result->setInteger(scriptGetPokemonNum());
        break;

    case HeroMethodGetDarkPokemonNum:
        result->setInteger(scriptGetDarkPokemonNum());
        break;

    case HeroMethodGetPokemonNickName:
        strncpy(mResultContext->stringBuffer,
                reinterpret_cast<const char*>(scriptGetPokemonNickName(args[1].getInteger())),
                sizeof(mResultContext->stringBuffer) - 1);
        mResultContext->result.string = mResultContext->stringBuffer;
        mResultContext->result.kind = GSscript::VariantString;
        break;

    case HeroMethodCatchPokemon:
        result->setInteger(scriptCatchPokemon(args[1].getInteger()));
        break;

    case HeroMethodGetDarkPointZeroPokemonNum:
        result->setInteger(scriptGetDarkPointZeroPokemonNum());
        break;

    case HeroMethodRecoveryPokemon:
        recoveryPokemon();
        break;

    case HeroMethodBattleMountainEnd:
        result->setInteger(scriptBattleMountainEnd(args[1].getInteger() != 0) != 0);
        break;

    case HeroMethodGetLivingPokemonCount:
        result->setInteger(heroGetLivingPokemonCount(hero));
        break;

    case HeroMethodGetEmptySlot:
        result->setInteger(heroGetEmptySlot(hero));
        break;

    case HeroMethodGetPartyPokemonCount:
        result->setInteger(heroGetPokeomCount(hero));
        break;

    case HeroMethodGetPokemon: {
        Pokemon* pokemon = hero->getPokemon((u16)args[1].getInteger());
        result->kind = GSscript::VariantPokemon;
        result->pokemon = pokemon;
        break;
    }

    case HeroMethodIsMinePokemon:
        result->setInteger(heroIsMinePokemon(hero, GetPokemon(&args[1])));
        break;

    case HeroMethodPeopleChangeFollower:
        peopleChangeFollower(args[1].getInteger());
        break;

    case HeroMethodGetFollower:
        result->setInteger(heroGetFollower());
        break;

    case HeroMethodSetFollower: {
        GSresID* people = args[1].getPeople();
        heroSetFollower(people->groupId, people->resourceId, args[2].getInteger());
        break;
    }

    case HeroMethodSetFollowerWithID:
        heroSetFollowerWithID(args[1].getInteger(), args[2].getInteger());
        // Fall through.
    case HeroMethodGetSnatchSuccessNum:
        result->setInteger(darkPokemonGetSnatchSuccessNum());
        break;

    case HeroMethodMoveSlowStop:
        heroMoveSlowStop();
        break;

    case HeroMethodIsReliveReadyPokemonExist:
        result->setInteger(CReliveHall::getPointer()->isReliveReadyPokemonExist());
        break;

    case HeroMethodIsPokemonBoxFull:
        result->setInteger(PCBOX::getPointer()->isPokemonFull());
        break;

    case HeroMethodGetLegendPokemonSize:
        result->setInteger((u8)hero->getLegendPokemonSize());
        break;

    case HeroMethodStoreTemochiPokemon:
        scriptStoreTemochiPokemon(hero);
        break;

    case HeroMethodCheckTemochiPokemon:
        result->setInteger(scriptCheckTemochiPokemon(hero));
        break;

    case HeroMethodRecoveryEventCommon:
        recoveryEventCommon(args[1].getInteger());
        break;

    case HeroMethodRecoveryEventPC: {
        long ballParts[HERO_PARTY_POKEMON_COUNT];
        for (u16 i = 0; i < HERO_PARTY_POKEMON_COUNT; i++)
            ballParts[i] = args[2].getArray()->get(i)->getInteger();
        long motions[RECOVERY_MOTION_COUNT];
        for (u16 i = 0; i < RECOVERY_MOTION_COUNT; i++)
            motions[i] = args[3].getArray()->get(i)->getInteger();
        recoveryEventPC(PEOPLE_GROUP_GLOBAL, 0, args[1].getInteger(), ballParts, motions);
        break;
    }

    case HeroMethodGetDarkPokemonReliveNum:
        result->setInteger(darkPokemonGetReliveNum());
        break;

    case HeroMethodGetEarthRibbon:
        result->setInteger(scriptGetEarthRibbon());
        break;

    case HeroMethodGetPoint:
        result->setInteger(scriptGetPoint());
        break;

    case HeroMethodSetPoint:
        scriptSetPoint(args[1].getInteger());
        break;

    case HeroMethodAddPoint:
        scriptAddPoint(args[1].getInteger());
        break;

    case HeroMethodGetScenarioPokemonCount:
        result->setInteger((u16)darkpokemonBiosGetScenarioNum());
        break;

    case HeroMethodSetHeroStyle:
        hero->setHeroStyle(args[1].getInteger(), args[2].getInteger());
        break;

    case HeroMethodMoveSetSmoothFloorLink:
        heroMoveSetSmoothFloorLink(args[1].getInteger());
        break;

    case HeroMethodGetTreasure:
        result->setInteger(floorEventGetTresureEx(args[1].getInteger(), args[2].getInteger(),
                                                  args[3].getInteger(), static_cast<bool>(args[4].getInteger())));
        break;

    case HeroMethodSearchPcBoxPokemon:
        result->setInteger(pcBoxAllSearchPokemon(args[1].getInteger()));
        break;

    case HeroMethodDeletePokemon:
        result->setInteger(hero->deletePokemon(args[1].getInteger()));
        break;
    }

    return GSscript::MethodContinue;
}
