#include <libc/memory.h>
#include <fight.h>
#include <GSmsg.h>
#include <GSfsys.h>
#include <GSres.h>
#include <GSsnd.h>
#include <fade.h>
#include <menu.h>
#include <itemData.h>
#include <menuCB_Sub1.h>
#include <menuCB.h>
#include <menuCBPokemonEntry.h>
#include <menuPokemonStatus.h>
#include <messageIds.h>
#include <menuBBS.h>
#include <menuPocketTool.h>
#include <winMsg.h>
#include <winSpriteDisplay.h>
#include <types.h>
#include <savedata.h>
#include <textureBios.h>

#include <GSgfx.h>
#include <Pokemon.h>
#include <PokemonData.h>
#include <waza.h>
#include <zokusei.h>
#include <pokemonBios.h>
#include <CAnt.h>
#include <winSprite.h>
#include <menuItemBios.h>
#include <menuCBBios.h>
#include <hero.h>
#include <heroBios.h>
#include <heroItem.h>
#include <menuPocket2.h>
#include <menuSub.h>
#include <msgctrl.h>
#include <menuPokemonMessages.h>
#include <menuCBCommon.h>
#include <menuPokemonStatus.h>
#include <menuTop.h>
#include <pokecolo.h>
#include <pause.h>
#include <toolentry.h>
#include <pcbox.h>

extern "C" {
#include <libc/stdio.h>
}

enum {
    menuCBMsgConfirmHeldItemReplacement = 0x3ACA,
    menuCBMsgHeldItemReplaced = 0x3ACB,
    menuCBMsgHeldItemGiven = 0x3ACC,
    menuCBMsgHeldItemTaken = 0x3ACD,
    menuCBMsgNoHeldItem = 0x3ACE,
    menuCBMsgItemTransferFailed = 0x3ACF,
    menuCBMsgEmptyMoveSlot = 0x3AF4,
    menuCBMsgAttackLabel = 0x43F5,
    menuCBMsgDefenseLabel = 0x43F6,
    menuCBMsgSpecialAttackLabel = 0x43F7,
    menuCBMsgSpecialDefenseLabel = 0x43F8,
    menuCBMsgSpeedLabel = 0x43F9,
    menuCBMsgEggName = 0x56B,
    menuCBMsgInvalidPokemonName = 0x56C,
    menuCBMsgCompactPokemonName = 0x4279,
    menuCBMsgLargePanelNumber = 0x427B,
    menuCBMsgPanelNumber = 0x427C,
    menuCBMsgRegionalLargePanelNumber = 0x4351,
    menuCBMsgRegionalPanelNumber = 0x4352,
    menuCBMsgAbilityLabel = 0x435A,
    menuCBMsgRegionalAbilityLabel = 0x445B,
    menuCBMsgHPLabel = 0x43EA,
    menuCBMsgLevelLabel = 0x43E9,
    menuCBMsgLargeHPLabel = 0x4397,
};

/*
 * menuCB_Sub1.cpp
 *
 * Callbacks shared by the link battle (Taisen) entry screens: the menus that
 * show the trainers and their Pokemon while the battle is being set up. The
 * menu system (menuOpen/menuCloseCustom) drives those screens through the
 * hooks in this file, which draw the messages, the trainer names, the
 * condition marks and the status numbers of the windows and animate the 2D
 * Pokemon models.
 *
 * The Pokemon themselves are read from wherever they currently live -- the
 * trainer parties, the hero party, the PC box or the Relive hall -- through
 * menuCBPokemonGetPtr, whose bank argument selects the source.
 */

/* -------------------------------------------------------------------------
 * Engine and library entry points
 * ---------------------------------------------------------------------- */

class CReliveStage;

class CReliveHall {
public:
    static CReliveHall *getPointer();
    CReliveStage *getStage(long stage);
};

class CReliveStage {
public:
    Pokemon *getVisitorPointer();
    Pokemon *getDancerPointer(long slot);
    void insertDancer(Pokemon &pokemon, long slot);
    void pickupDancer(Pokemon &pokemon, long slot);
};

extern "C" {
void GSthreadSwitch(void);
double fmod(double x, double y);

s32 pokecoloGetCountryCode(void);

void menuCB_MenuDispCheckONorOFF(tagWINDOW_WORK *window, bool on);
struct tagWINDOW_KEY *windowGetKeyInfo(void);
void spriteSetScissor(s32 layer, s32 x, s32 y, s32 w, s32 h);
void spriteClearScissor(s32 layer);
// Draw texture `textureID` at its own size and the given window colour.
f32 timeGetLastFrameSec(void);
// Texture bios: the table of texture `id`, and its entry for the current
// language. The entry +4/+6 halfwords are the texture width/height.

// The full-screen base window (menu 0x119) the entry screens open on entry
// and close on exit: a single item, a 640x480 sprite, which the flash start
// drops to window level 0 so it stays under the screen's other windows.
void menuTopJumpVSMode(void);
// Source bank/index the 2D Pokemon screen takes its selected Pokemon from.
void menuCB2DPokemonSetSource(void);
// Return the Pokemon the 2D screen has selected to its party.
void menuCBGCDelPokemon(void);
// Run the current rule set's checks over `src` against the party based at
// `hero` and record them as the conditions of entry slot `index`.
void menuCBRule_ErrorFlagSetPokemonGetTiming(Hero *hero, Pokemon *src, s32 index);
Pokemon *toolentryTaisenGetPokemonPtr(s32 bank, u32 index);
u16 menuCBRule_RegulationItemID(s32 index);
void pokemonAllKaihuku(Pokemon *pokemon);

}


/* -------------------------------------------------------------------------
 * Work areas
 * ---------------------------------------------------------------------- */

/* Bank/index pairs the entry screens park Pokemon in while they are moved
   around; _menuCBGCDelPokemon compacts them. */
extern u32 backup_type[6];
extern u32 backup_index[6];

/* 2D Pokemon model states of the entry screens: the three rows of CAnt models
   the screens animate. */
CAnt ant[36];
CAnt antR[30];
CAnt antL[30];

/* Item lists of the submenus the entry screens open: the choice message IDs of
   the rule submenu and of the three entry submenus, and the item positions of
   the first of them. */
u32 submenurule_msg1[3] = { 0x4391, 0x4392, 0x4395 };
u32 submenurule_msg2[4] = { 0x4391, 0x4393, 0x4394, 0x4395 };
static u32 submenu_msg1[3] = { 0x4398, 0x4399, 0x439A };
static u32 submenu_msg2[4] = { 0x439B, 0x4399, 0x439C, 0x439A };
static u32 submenu_msg3[3] = { 0x439D, 0x439E, 0x439A };
/* Item positions of the first submenu, indexed with the cursor: its x table
   holds every item at 0x28, and its y table the first eighteen at 0x136 and
   the remaining twelve at 0x64. */
static s16 submenu1_x[30] = {
    0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28,
    0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28,
    0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28,
};
static s16 submenu1_y[30] = {
    0x136, 0x136, 0x136, 0x136, 0x136, 0x136, 0x136, 0x136, 0x136, 0x136,
    0x136, 0x136, 0x136, 0x136, 0x136, 0x136, 0x136, 0x136, 0x64, 0x64,
    0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64,
};
/* Alpha the rule cursor mark fades through: 0xFF down to 0x80 and back. */
static u8 _ruleCursolDispColorATbl[64] = {
    0xFF, 0xFB, 0xF7, 0xF3, 0xEF, 0xEA, 0xE6, 0xE2,
    0xDE, 0xD9, 0xD5, 0xD1, 0xCD, 0xC8, 0xC4, 0xC0,
    0xBC, 0xB8, 0xB3, 0xAF, 0xAB, 0xA7, 0xA2, 0x9E,
    0x9A, 0x96, 0x91, 0x8D, 0x89, 0x85, 0x80, 0x80,
    0x85, 0x89, 0x8D, 0x91, 0x96, 0x9A, 0x9E, 0xA2,
    0xA7, 0xAB, 0xAF, 0xB3, 0xB8, 0xBC, 0xC0, 0xC4,
    0xC8, 0xCD, 0xD1, 0xD5, 0xD9, 0xDE, 0xE2, 0xE6,
    0xEA, 0xEF, 0xF3, 0xF7, 0xFB, 0xFF, 0xFF, 0xFF,
};

/* -------------------------------------------------------------------------
 * Functions of this module
 * ---------------------------------------------------------------------- */

extern "C" {
void menuCB2DItemMsgDraw(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
u32 menuCBRegionMsgID(u32 msgID);
Pokemon *menuCBPokemonGetPtr(unsigned long bank, unsigned long index);
void menuCBDrawStringCenter(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, u16 *str,
                            long x, long y, unsigned long msgID);
void menuCB_SE_Play(unsigned long seID);
void menuCB_Cursol_Disp_AlphaSet(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite,
                          bool flag);
void menuCB_AlphaGet(tagWINDOW_WORK *window);
void menuCBTrainerNameDraw(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, s32 trainer);
void menuCB_RuleDispColorChenge(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, u32 value);
void menuCB_RuleItemFlagDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
void menuCB_RuleItemNameEntry(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
void menuCBMessageCenterDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite,
                              unsigned long msgID);
void menuCBMsgDrawOnSprite(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite,
                           unsigned long msgID);
void menuCBMessageYCenterDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite,
                              unsigned long msgID);
void menuCB_GCPokemonHPandWAZA_MAX(void);
}

void _menuCB2DPokemonNewSet(unsigned char key);
void _menuCB_PokemonStatusDispAfterJob(unsigned long load);
void _menuCB_PokemonStatusDispBeforeJob(unsigned long unload);
u8 menuCBGCEntry_ErrorDisp(unsigned long bank, unsigned long index);
void _menuCB2DPokemonNewSet2(unsigned long bank, unsigned long page,
                             unsigned long count, unsigned char mode);
void _menuCB_errorMsgDisp(unsigned long msgID);
u8 _menuCBPokemonEntryGetlevel(Pokemon *pokemon);
unsigned long menuCBPokemonGetIndex(unsigned long menuID, unsigned long index);
extern "C" void menuCB_SE_Stop(unsigned long seID);
void _drawStrings(tagWINDOW_WORK *window, u16 *str, long x, long y,
                  unsigned long msgID);

/* Frame countdowns the entry screens arm for a sprite fade, at 30 and 135
   frames, and run down one per unpaused frame. The fade itself only starts on
   the frame the first one reaches zero, the frame it also plays SE 0x5D0; the
   second one stops that SE once it is down to 55 frames. */
u16 battleEndHPStartFlag;
u16 battleEndHPEndFlag;

/* Phase of the access flash the entry screens show while loading. */
f32 _f_menuCB_circleAnimationTime = 0.0f;

static const u32 battleXPTextures[4] = {527,526,525,524};
static const u32 battleHPBarTextures[3] = {696,697,698};
static const u32 battleFacePanelTextures[2] = {563,564};

/* Blink timing and strength of the loading-access indicator. */
static const f32 menuCBAccessFlashCyclePeriod = 0.5f;
static const f32 menuCBAccessFlashUnity = 1.0f;
static const f32 menuCBAccessFlashGain = 2.0f;
static const f64 menuCBAccessFlashWrapPeriod = 0.5;
static const f32 menuCBAccessFlashSizeScale = 5.0f;

/* Draw the message some fixed items of the entry screens show, or queue it
   on the sprite. */
void menuCB2DItemMsgDraw(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    switch (sprite->mItemID) {
    case 0x2B7:
        menuCBMsgDrawOnSprite(window, sprite, 0xD11E);
        break;
    case 0x2B8:
        menuCBMsgDrawOnSprite(window, sprite, 0xD11F);
        break;
    case 0x4D1:
        sprite->mMsgID = 0xD160;
        break;
    case 0x433:
        menuCBMsgDrawOnSprite(window, sprite, 0x3BD6);
        break;
    }
}

u32 menuCBRegionMsgID(u32 msgID)
{
    switch (pokecoloGetCountryCode()) {
    case 0:
        return msgID;

    case 1:
    case 2:
        switch (msgID) {
        case MSG_FIGHT_STATUS_TEXT:
            return menuCBMsgCompactPokemonName;
        case MSG_PRINT_TEXT:
            return MSG_POKEMON_NAME;
        case menuCBMsgPanelNumber:
            return menuCBMsgRegionalPanelNumber;
        case menuCBMsgLargePanelNumber:
            return menuCBMsgRegionalLargePanelNumber;
        }
        break;
    }

    return menuCBMsgInvalidPokemonName;
}

long _menuCB_NotDarkWaza(long wazaID)
{
    if (wazaID >= 0x176)
        return wazaID;
    if (wazaID < 0x164)
        return wazaID;
    return 0;
}

void _menuCB_ErrorTAMAGOCheck(void)
{
    s32 i;

    for (i = 0; i < 6; i++) {
        if (_CB.entryFlags[_CB.mEntry.entryNo][i].eggOrInvalidPokemon) {
            _CB.entryFlags[_CB.mEntry.entryNo][i].levelBelowMinimum = 0;
            _CB.entryFlags[_CB.mEntry.entryNo][i].levelAboveMaximum = 0;
            _CB.entryFlags[_CB.mEntry.entryNo][i].partyLevelSumExceeded = 0;
        }

        if (_CB.entryFlags[_CB.mEntry.entryNo][i].invalidPokemon) {
            _CB.entryFlags[_CB.mEntry.entryNo][i].levelBelowMinimum = 0;
            _CB.entryFlags[_CB.mEntry.entryNo][i].levelAboveMaximum = 0;
            _CB.entryFlags[_CB.mEntry.entryNo][i].partyLevelSumExceeded = 0;
            _CB.entryFlags[_CB.mEntry.entryNo][i].eggOrInvalidPokemon = 1;
        }

        if (_CB.entryFlags[_CB.mEntry.entryNo][i].invalidHeldItem &&
            _CB.entryFlags[_CB.mEntry.entryNo][i].heldItemRestricted)
            _CB.entryFlags[_CB.mEntry.entryNo][i].heldItemRestricted = 0;
    }
}

void _menuCB2DPokemonNewSet2(unsigned long bank, unsigned long page,
                             unsigned long count, unsigned char mode)
{
    /* Row the screens show: 0 is the +36 row, 1 the +66 row, 2 the +0 row. */
    CAnt *row36 = antR;
    CAnt *row66 = antL;
    CAnt *row00 = ant;

    unsigned long row = mode;
    Pokemon *pokemon;
    unsigned long i;

    for (i = 0; i < count; i++) {
        pokemon = menuCBPokemonGetPtr(bank, page | i);

        if (pokemon != 0 && (u8)pokemonCheckValid(pokemon) != 0) {
            switch (row) {
            case 0:
                row36->initByPokemonAndSetColorAnimationInAny(pokemon);
                row36->setAnimation(0);
                break;
            case 1:
                row66->initByPokemonAndSetColorAnimationInAny(pokemon);
                row66->setAnimation(0);
                break;
            case 2:
                row00->initByPokemonAndSetColorAnimationInAny(pokemon);
                row00->setAnimation(0);
                break;
            }
        }

        row36++;
        row66++;
        row00++;
    }
}

/* Page the 2D Pokemon screens when the cursor leaves a page edge. */
void _menuCB2DPokemonNewSet(unsigned char key)
{
    if (key == 2) {
        _menuCB2DPokemonNewSet2(MENU_CB_POKEMON_BANK_TRAINER_PARTY, 0, GC_ENTRY_GRID_COLUMNS, key);
        return;
    }

    long lastPage2D = GC_ENTRY_PC_BOX_PAGE_LAST;

    switch (_CB.mEntry.battleMode2D) {
    case GC_ENTRY_PAGE_TRAINER_PARTY:
        switch (key) {
        case 0:
            _menuCB2DPokemonNewSet2(MENU_CB_POKEMON_BANK_PC_BOX, 0, GC_ENTRY_GRID_SIZE, key);
            break;
        case 1:
            if (_CB.pageWrap == 1)
                _menuCB2DPokemonNewSet2(MENU_CB_POKEMON_BANK_RELIVE_HALL, GC_ENTRY_RELIVE_STAGE_LAST << MENU_CB_POKEMON_PAGE_SHIFT, MENU_CB_RELIVE_STAGE_SLOT_COUNT, key);
            else
                _menuCB2DPokemonNewSet2(MENU_CB_POKEMON_BANK_PC_BOX, GC_ENTRY_PC_BOX_PAGE_LAST << MENU_CB_POKEMON_PAGE_SHIFT, GC_ENTRY_GRID_SIZE, key);
            break;
        }
        break;

    case GC_ENTRY_PAGE_PC_BOX:
        switch (key) {
        case 0:
            if (_CB.mEntry.page2D == lastPage2D) {
                if (_CB.pageWrap == 1)
                    _menuCB2DPokemonNewSet2(MENU_CB_POKEMON_BANK_RELIVE_HALL, 0, MENU_CB_RELIVE_STAGE_SLOT_COUNT, key);
                else
                    _menuCB2DPokemonNewSet2(MENU_CB_POKEMON_BANK_TRAINER_PARTY, 0, GC_ENTRY_GRID_COLUMNS, key);
            } else {
                _menuCB2DPokemonNewSet2(MENU_CB_POKEMON_BANK_PC_BOX,
                                       (_CB.mEntry.page2D + 1) << MENU_CB_POKEMON_PAGE_SHIFT,
                                       GC_ENTRY_GRID_SIZE, key);
            }
            break;
        case 1:
            if (_CB.mEntry.page2D == 0)
                _menuCB2DPokemonNewSet2(MENU_CB_POKEMON_BANK_TRAINER_PARTY, 0, GC_ENTRY_GRID_COLUMNS, key);
            else
                _menuCB2DPokemonNewSet2(MENU_CB_POKEMON_BANK_PC_BOX,
                                       (_CB.mEntry.page2D - 1) << MENU_CB_POKEMON_PAGE_SHIFT,
                                       GC_ENTRY_GRID_SIZE, key);
            break;
        }
        break;

    case GC_ENTRY_PAGE_RELIVE_HALL:
        switch (key) {
        case 0:
            if (_CB.mEntry.page2DSub == GC_ENTRY_RELIVE_STAGE_LAST)
                _menuCB2DPokemonNewSet2(MENU_CB_POKEMON_BANK_TRAINER_PARTY, 0, GC_ENTRY_GRID_COLUMNS, key);
            else
                _menuCB2DPokemonNewSet2(MENU_CB_POKEMON_BANK_RELIVE_HALL,
                                       (_CB.mEntry.page2DSub + 1) << MENU_CB_POKEMON_PAGE_SHIFT,
                                       MENU_CB_RELIVE_STAGE_SLOT_COUNT, key);
            break;
        case 1:
            if (_CB.mEntry.page2DSub == 0)
                _menuCB2DPokemonNewSet2(MENU_CB_POKEMON_BANK_PC_BOX, GC_ENTRY_PC_BOX_PAGE_LAST << MENU_CB_POKEMON_PAGE_SHIFT, GC_ENTRY_GRID_SIZE, key);
            else
                _menuCB2DPokemonNewSet2(MENU_CB_POKEMON_BANK_RELIVE_HALL,
                                       (_CB.mEntry.page2DSub - 1) << MENU_CB_POKEMON_PAGE_SHIFT,
                                       MENU_CB_RELIVE_STAGE_SLOT_COUNT, key);
            break;
        }
        break;
    }
}

/* -------------------------------------------------------------------------
 * Message helpers
 * ---------------------------------------------------------------------- */

/* Show message msgID in the message window without waiting for it. */
void _menuCB_errorMsgDisp2(unsigned long msgID)
{
    winMsgOpen(2, msgID, 1, 0);
    winMsgClose(1);
}

/* Show message msgID in the message window and wait for a button press. */
void _menuCB_errorMsgDisp(unsigned long msgID)
{
    winMsgOpen(2, msgID, 1, 1);

    do {
        GSthreadSwitch();
    } while ((windowGetKeyInfo()->mKeyTrg & 0x30) == 0);

    winMsgClose(1);
}

void _menuCB_PokemonStatusDispAfterJob(unsigned long load)
{
    if (load == 0) {
        GSfsysReadWait(0x88C);
        menuTopJumpVSMode();
        menuCB_FlashStart(0);
        fadeSet(2, 0.5f);
    }

    menuCB_SE_Play(0x14);
    menuOpen(0xBB, 0);
    menuOpen(0xBD, 0);
    menuOpen(0xBE, 0);
    menuOpen(0xBF, 0);
    menuOpen(0x10D, 0);
    menuOpen(0x10F, 0);
    menuOpen(0x10E, 0);
    menuOpen(0xC2, 0);
}

void _menuCB_PokemonStatusDispBeforeJob(unsigned long unload)
{
    if (unload == 0)
        menuCB_FlashEnd(1);

    menuCB_SE_Play(0x15);
    menuCloseCustom(0xBC, 0, 0);
    menuCloseCustom(0xC2, 0, 0);
    menuCloseCustom(0x10E, 0, 0);
    menuCloseCustom(0x10F, 0, 0);
    menuCloseCustom(0x10D, 0, 0);
    menuCloseCustom(0xBF, 0, 0);
    menuCloseCustom(0xBE, 0, 0);
    menuCloseCustom(0xBD, 0, 0);
    menuCloseCustom(0xBB, 0, 1);

    if (unload == 0) {
        GSfsysFree(0x88C);
        GSresFreeGroup(0x88C);
    }
}

void _menuCBGCDelPokemon(void)
{
    u32 sel;
    u32 index;
    Pokemon *dst;
    Pokemon *next;

    switch (_CB.mEntry.pokeSelect) {
    case GC_ENTRY_POSITION_PARTY_FIRST:
        sel = 0;
        break;
    case GC_ENTRY_POSITION_PARTY_FIRST + 1:
        sel = 1;
        break;
    case GC_ENTRY_POSITION_PARTY_FIRST + 2:
        sel = 2;
        break;
    case GC_ENTRY_POSITION_PARTY_FIRST + 3:
        sel = 3;
        break;
    case GC_ENTRY_POSITION_PARTY_FIRST + 4:
        sel = 4;
        break;
    case GC_ENTRY_POSITION_PARTY_LAST:
        sel = 5;
        break;
    }

    {
        {
            u32 bank = backup_type[sel];

            index = backup_index[sel];

            backup_type[sel] = 0;
            backup_index[sel] = 0;
            menuCB2DPokemonSetSource();

            dst = menuCBPokemonGetPtr(_CB.dstBank, _CB.dstIndex);
            s32 region = pokecoloGetCountryCode();

            switch (region) {
            case 0:
                if (bank != MENU_CB_POKEMON_BANK_RELIVE_HALL) {
                    next = menuCBPokemonGetPtr(bank, index);

                    memcpy(next, dst, sizeof(Pokemon));
                    pokemonInit(dst);
                } else {
                    CReliveStage *stage =
                        CReliveHall::getPointer()->getStage(index >> MENU_CB_POKEMON_PAGE_SHIFT);
                    stage->insertDancer(*dst, 0);
                }
                break;
            case 1:
            case 2: {
                next = menuCBPokemonGetPtr(bank, index);

                memcpy(next, dst, sizeof(Pokemon));
                pokemonInit(dst);
                break;
            }
            }
        }

        for (; sel < 5; sel++) {
            Pokemon *slot = menuCBPokemonGetPtr(MENU_CB_POKEMON_BANK_SELECTED_PARTY, sel);

            backup_type[sel] = backup_type[sel + 1];
            backup_index[sel] = backup_index[sel + 1];
            backup_type[sel + 1] = 0;
            backup_index[sel + 1] = 0;

            next = menuCBPokemonGetPtr(MENU_CB_POKEMON_BANK_SELECTED_PARTY, sel + 1);
            memcpy(slot, next, sizeof(Pokemon));
            pokemonInit(next);

        }
    }

    _CB.mEntry.selectCount--;
}

u8 menuCBGCEntry_ErrorDisp(unsigned long bank, unsigned long index)
{
    s32 sel = _CB.mEntry.selectCount - 1;
    Pokemon *pokemon = menuCBPokemonGetPtr(bank, index);

    menuCBEntrySlotFlagsClear(0, sel);
    menuCBRule_ErrorFlagSetPokemonGetTiming(&_CB.mHero, pokemon, sel);

    _CB.mEntry.entryNo = 0;
    if (menuCBEntrySlotConditionGet(sel, MENU_CB_ENTRY_CONDITION_ANY) != 0) {
        menuCBGCDelPokemon();
        _CB.mEntry.dispState = MENU_CB_ENTRY_DISPLAY_ERROR;

        if (_CB.entryFlags[_CB.mEntry.entryNo][sel].legendPokemon) {
            _CB.pokeMsgID = MSG_CB_ENTRY_POKEMON_INELIGIBLE;
            return 0;
        }
        if (_CB.entryFlags[_CB.mEntry.entryNo][sel].duplicateSpecies) {
            _CB.pokeMsgID = MSG_CB_ENTRY_NO_DUPLICATE_SPECIES;
            return 0;
        }
        if (_CB.entryFlags[_CB.mEntry.entryNo][sel].levelBelowMinimum || _CB.entryFlags[_CB.mEntry.entryNo][sel].levelAboveMaximum) {
            _CB.pokeMsgID = MSG_CB_ENTRY_LEVEL_INELIGIBLE;
            return 0;
        }
        if (_CB.entryFlags[_CB.mEntry.entryNo][sel].shadowPokemon) {
            _CB.pokeMsgID = MSG_CB_ENTRY_NO_SHADOW_POKEMON;
            return 0;
        }
        if (_CB.entryFlags[_CB.mEntry.entryNo][sel].eggOrInvalidPokemon) {
            _CB.pokeMsgID = MSG_CB_ENTRY_NO_EGGS;
            return 0;
        }
        if (_CB.entryFlags[_CB.mEntry.entryNo][sel].invalidMove) {
            _CB.pokeMsgID = MSG_CB_ENTRY_POKEMON_DISQUALIFIED;
            return 0;
        }
        if (_CB.entryFlags[_CB.mEntry.entryNo][sel].illegalPokemon || _CB.entryFlags[_CB.mEntry.entryNo][sel].invalidPokemon) {
            _CB.pokeMsgID = MSG_CB_ENTRY_NO_ILLEGAL_POKEMON;
            return 0;
        }
        if (_CB.entryFlags[_CB.mEntry.entryNo][sel].heldItemForbidden) {
            _CB.pokeMsgID = MSG_CB_ENTRY_NO_HELD_ITEMS;
            return 0;
        }
        if (_CB.entryFlags[_CB.mEntry.entryNo][sel].heldItemRestricted) {
            _CB.pokeMsgID = MSG_CB_ENTRY_PROHIBITED_ITEM;
            return 0;
        }
        if (_CB.entryFlags[_CB.mEntry.entryNo][sel].duplicateHeldItem) {
            _CB.pokeMsgID = MSG_CB_ENTRY_NO_DUPLICATE_ITEMS;
            return 0;
        }
        if (_CB.entryFlags[_CB.mEntry.entryNo][sel].invalidHeldItem) {
            _CB.pokeMsgID = MSG_CB_ENTRY_NO_ILLEGAL_ITEMS;
            return 0;
        }
        if (_CB.entryFlags[_CB.mEntry.entryNo][sel].partyLevelSumExceeded) {
            _CB.pokeMsgID = MSG_CB_ENTRY_OVER_TOTAL_LEVEL_LIMIT;
            return 0;
        }
        if (_CB.entryFlags[_CB.mEntry.entryNo][sel].insufficientPokemon) {
            _CB.pokeMsgID = MSG_CB_ENTRY_INCORRECT_PARTY_COUNT;
            return 0;
        }
        return 0;
    }

    return 1;
}

/* Level of pokemon, as the entry screens read it. */
u8 _menuCBPokemonEntryGetlevel(Pokemon *pokemon)
{
    return pokemonGetStatus(pokemon, 0, POKEMON_QUERY_LEVEL, 0);
}

unsigned long menuCBPokemonGetIndex(unsigned long menuID, unsigned long index)
{
    unsigned long ret = index;

    switch (menuID) {
    case MENU_CB_POKEMON_BANK_TRAINER_PARTY:
        break;

    case MENU_CB_POKEMON_BANK_PC_BOX:
        ret = (unsigned short)index;
        break;

    case MENU_CB_POKEMON_BANK_RELIVE_HALL:
        ret = (unsigned short)index;
        break;

    case MENU_CB_POKEMON_BANK_SELECTED_PARTY:
        ret = index + GC_ENTRY_POSITION_PARTY_FIRST;
        break;

    default:
        ret = index;
        break;
    }

    return ret;
}

Pokemon *menuCBPokemonGetPtr(unsigned long bank, unsigned long index)
{
    u16 boxSlot;
    u32 box;
    Pokemon *pokemon;
    u16 slot = (u16)index;

    if (slot >= GC_ENTRY_POKEMON_POSITION_COUNT)
        return 0;

    if (slot >= GC_ENTRY_POSITION_PARTY_FIRST && slot <= GC_ENTRY_POSITION_PARTY_LAST) {
        bank = MENU_CB_POKEMON_BANK_SELECTED_PARTY;
        index = slot - GC_ENTRY_POSITION_PARTY_FIRST;
    }

    switch (bank) {
    case MENU_CB_POKEMON_BANK_TRAINER_PARTY:
        pokemon = heroBiosGetPokemonPtr((Hero *)savedataGetStatus(0, 2),
                                        (u16)index);
        break;

    case MENU_CB_POKEMON_BANK_PC_BOX:
        pokemon = PCBOX::getPointer()->getPokemon((signed char)(index >> MENU_CB_POKEMON_PAGE_SHIFT),
                                                  (signed char)(u16)index);
        break;

    case MENU_CB_POKEMON_BANK_RELIVE_HALL: {
        CReliveHall *hall = CReliveHall::getPointer();
        box = index >> MENU_CB_POKEMON_PAGE_SHIFT;
        CReliveStage *stage = hall->getStage(box);
        boxSlot = (u16)index;

        if (boxSlot == 4) {
            pokemon = stage->getVisitorPointer();
        } else {
            s32 region = pokecoloGetCountryCode();

            switch (region) {
            case 0:
                pokemon = stage->getDancerPointer(boxSlot);
                break;
            case 1:
            case 2:
                pokemon = _CB.reliveDancers[box][boxSlot];
                break;
            }
        }
        break;
    }

    case MENU_CB_POKEMON_BANK_SELECTED_PARTY:
        pokemon = heroBiosGetPokemonPtr(&_CB.mHero, (u16)index);
        break;

    case MENU_CB_POKEMON_BANK_LINK_TRAINER_1:
    case MENU_CB_POKEMON_BANK_LINK_TRAINER_2:
    case MENU_CB_POKEMON_BANK_LINK_TRAINER_3:
    case MENU_CB_POKEMON_BANK_LINK_TRAINER_4:
        pokemon = toolentryTaisenGetPokemonPtr(bank, index);
        break;

    default:
        break;
    }

    return pokemon;
}

void menuCBDrawStringCenter(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, u16 *str,
                            long x, long y, unsigned long msgID)
{
    s32 width;

    msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)str);
    width = (s16)(GSmsgGetMessageSize(msgID) >> 16);
    GSmsgPrint2(window->mLayerID, (s16)(sprite->mWidth / 2 - width / 2), y,
                window->mRgba.mColorA | 0xFFFFFF00, msgID);
}

/* Print str at x/y; the message msgID picks the frame drawn around it. */
void _drawStrings(tagWINDOW_WORK *window, u16 *str, long x, long y,
                  unsigned long msgID)
{
    msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)str);
    GSmsgPrint2(window->mLayerID, x, y, window->mRgba.mColorA | 0xFFFFFF00, msgID);
}

/* -------------------------------------------------------------------------
 * Sound
 * ---------------------------------------------------------------------- */

/* Stop the sound effect seID. */
void menuCB_SE_Stop(unsigned long seID)
{
    GSsndStop(seID, 0, 0);
}

/* Play the screen sound effect seID. */
void menuCB_SE_Play(unsigned long seID)
{
    GSsndPlay(seID, 0, 0);
}

/* Alpha the sprite is drawn with, from the saved window colour. */
void menuCB_Cursol_Disp_AlphaSet(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite,
                          bool flag)
{
    if (flag != 0) {
        if (window->mRgba.mColorA == 0xFF)
            sprite->mRgba.mAlpha = _CB.mEntry.savedColor;
        else
            sprite->mRgba.mAlpha = window->mRgba.mColorA;
    } else {
        if ((u32)window->mRgba.mColorA >= 0x7F)
            sprite->mRgba.mAlpha = 0x7F;
        else
            sprite->mRgba.mAlpha = window->mRgba.mColorA;
    }
}

void menuCB_AlphaGet(tagWINDOW_WORK *window)
{
    if (window->mRgba.mColorA == 0xFF)
        _CB.mEntry.savedColor = menuSubAnimAlpha() & 0xFF;
    else
        _CB.mEntry.savedColor = window->mRgba.mColorA;
}

/* -------------------------------------------------------------------------
 * Access flash
 * ---------------------------------------------------------------------- */

/* Blink the access marks around the sprite while the disc is being read. */
void menuCB_GCEntryCursolDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite,
                           bool flag)
{
    if (flag != 0) {
        f32 phase = _f_menuCB_circleAnimationTime;
        f32 tri;
        s32 size;

        phase /= menuCBAccessFlashCyclePeriod;

        if (phase > menuCBAccessFlashCyclePeriod)
            phase = menuCBAccessFlashUnity - phase;
        tri = menuCBAccessFlashGain * phase;

        _f_menuCB_circleAnimationTime = _f_menuCB_circleAnimationTime + timeGetLastFrameSec();
        if (_f_menuCB_circleAnimationTime >= menuCBAccessFlashCyclePeriod)
            _f_menuCB_circleAnimationTime =
                fmod(_f_menuCB_circleAnimationTime, menuCBAccessFlashWrapPeriod);

        u32 color = window->mRgba.mColorA | 0xFFFFFF00;
        MenuSpriteValue *image = menuSpriteBiosGetValPtr(menuSpriteBiosGetPtr(0x216));
        s32 w = image->mWidth;
        s32 h = image->mHeight;

        size = (s16)(menuCBAccessFlashSizeScale * tri);
        if (size > 4)
            size = 4;

        menuPtSpriteDrawColor(0x216, (s16)(size + 4), (s16)(size + 4), w, h, color);
        menuPtSpriteDrawColor(0x216, (s16)(0x32 - size), (s16)(size + 4), -w, h,
                              color);
        menuPtSpriteDrawColor(0x216, (s16)(size + 4), (s16)(0x32 - size), w, -h,
                              color);
        menuPtSpriteDrawColor(0x216, (s16)(0x32 - size), (s16)(0x32 - size), -w,
                              -h, color);
        menuPtSpriteDrawColor(0x214, 7, 0x23, color);
    }
}

/* Heal every Pokemon of the party copy: HP, status and moves. */
void menuCB_GCPokemonHPandWAZA_MAX(void)
{
    u32 i;

    for (i = 0; i < 6; i++) {
        Pokemon *pokemon = menuCBPokemonGetPtr(MENU_CB_POKEMON_BANK_TRAINER_PARTY, i);

        if (pokemon != 0)
            pokemonAllKaihuku(pokemon);
    }
}

void menuCBTrainerNameDraw(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, s32 trainer)
{
    u16 name[0x1F];
    u32 msgID;
    s16 x;

    if (trainer >= 3) {
        msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE,
                        (unsigned long)(_CB.mRulesetData[trainer].mTitle));
    } else {
        const u16 *src;
        s32 i;

        switch (trainer) {
        case 0:
            src = GSmsgGetStringPtr(0x4387);
            break;
        case 1:
            src = GSmsgGetStringPtr(0x4389);
            break;
        case 2:
            src = GSmsgGetStringPtr(0x4388);
            break;
        default:
            break;
        }

        for (i = 0; i < 0x1F; i++) {
            if (src != 0) {
                if (*src == 0xFFFF)
                    src += 2;
                name[i] = *src;
                if (*src != 0)
                    src++;
            } else {
                name[i] = 0;
            }
        }

        msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)name);
    }

    msgID = menuCBRegionMsgID(MSG_PRINT_TEXT);
    x = sprite->mWidth / 2 - (s16)(GSmsgGetMessageSize(msgID) >> 16) / 2;
    GSmsgPrint2(window->mLayerID, x, 0,
                (sprite->mColor & 0xFFFFFF00) | window->mRgba.mColorA,
                menuCBRegionMsgID(MSG_PRINT_TEXT));
}

void menuCB_RuleDispColorChenge_flag(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite,
                          bool flag)
{
    if (flag != 0) {
        sprite->mRgba.mBlue = 0xFF;
        sprite->mRgba.mGreen = 0xFF;
        sprite->mRgba.mRed = 0xFF;
        sprite->mRgba.mAlpha = _CB.mEntry.savedColor;
    } else {
        sprite->mRgba.mBlue = 0x7F;
        sprite->mRgba.mGreen = 0x7F;
        sprite->mRgba.mRed = 0x7F;
        sprite->mRgba.mAlpha = window->mRgba.mColorA;
    }
}

/* menuCB_RuleDispColorChenge_flag, but white only while value is the selected entry. */
void menuCB_RuleDispColorChenge(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, u32 value)
{
    if (value == _CB.mEntry.selectedValue) {
        sprite->mRgba.mBlue = 0xFF;
        sprite->mRgba.mGreen = 0xFF;
        sprite->mRgba.mRed = 0xFF;
        sprite->mRgba.mAlpha = _CB.mEntry.savedColor;
    } else {
        sprite->mRgba.mBlue = 0x7F;
        sprite->mRgba.mGreen = 0x7F;
        sprite->mRgba.mRed = 0x7F;
        sprite->mRgba.mAlpha = window->mRgba.mColorA;
    }
}

void menuCB_RuleItemFlagDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    s32 layer = winSpriteGetLayerID(window, sprite);
    tagMENU_ITEM_DATA *itemTop = menuItemBiosGetPtr(window->mMenuID, 0x3AB);
    tagMENU_ITEM_DATA *itemRow = menuItemBiosGetPtr(window->mMenuID, sprite->mItemID);
    s32 row = _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL];
    s16 y = -(row * 0x18);
    s32 first;
    s32 last;
    s32 i;

    if (row == 0) {
        first = 0;
    } else {
        first = row - 1;
        y = y + first * 0x18;
    }

    last = first + 0xD;
    if (last >= 0x3E)
        last = 0x3E;

    spriteSetScissor(layer, itemTop->mX - itemRow->mX,
                     itemTop->mY - itemRow->mY, itemRow->mWidth,
                     itemRow->mHeight);

    for (i = first; i <= last; i++, y += 0x18) {
        if (i == 0x3E) {
            GSmsgPrint2(window->mLayerID, 0, y, window->mRgba.mColorA | 0xFFFFFF00,
                        1);
        } else if (_CB.mEntryRule->mRegulationItemFlags[i] != 0) {
            GSmsgPrint2(window->mLayerID, 0, y, window->mRgba.mColorA | 0xFF3F0000,
                        0x43E4);
        } else {
            GSmsgPrint2(window->mLayerID, 0, y, window->mRgba.mColorA | 0xFFFFFF00,
                        0x43E3);
        }
    }

    spriteClearScissor(layer);
}

void menuCB_RuleItemNameEntry(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    s32 layer = winSpriteGetLayerID(window, sprite);
    tagMENU_ITEM_DATA *itemTop = menuItemBiosGetPtr(window->mMenuID, 0x3AC);
    tagMENU_ITEM_DATA *itemRow = menuItemBiosGetPtr(window->mMenuID, sprite->mItemID);
    s32 row = _CB.mVersus.mRuleRowSelect[RULE_ROW_LIST_SCROLL];
    s16 y = -(row * 0x18);
    s32 first;
    s32 last;
    u16 itemID;

    if (row == 0) {
        first = 0;
    } else {
        first = row - 1;
        y = y + first * 0x18;
    }

    last = first + 0xD;
    if (last >= 0x3E)
        last = 0x3E;

    spriteSetScissor(layer, itemTop->mX - itemRow->mX,
                     itemTop->mY - itemRow->mY, itemRow->mWidth,
                     itemRow->mHeight);

    for (s32 i = first; i <= last; i++, y += 0x18) {
        itemID = menuCBRule_RegulationItemID(i);

        if ((u16)itemID == 0) {
            GSmsgPrint2(window->mLayerID, 0, y, window->mRgba.mColorA | 0xFFFFFF00,
                        0x4345);
        } else {
            if (itemDataCheckValid(itemID)) {
                u32 msgID = itemDataBiosGetName(itemDataBiosGetPtr(itemID));

                msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)GSmsgGetStringPtr(msgID));
            }

            GSmsgPrint2(window->mLayerID, 0, y, window->mRgba.mColorA | 0xFFFFFF00,
                        menuCBRegionMsgID(MSG_PRINT_TEXT));
        }
    }

    spriteClearScissor(layer);
}

void menuCBRuleNumberDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, RuleNumberSelector kind)
{
    s16 x;
    s32 num;
    u32 msgID;

    switch (kind) {
    case RULE_NUMBER_LEVEL_MIN_HUNDREDS:
        num = _CB.mEntryRule->mPokemonLevelMin / 100;
        break;
    case RULE_NUMBER_LEVEL_MIN_TENS:
        num = (_CB.mEntryRule->mPokemonLevelMin % 100) / 10;
        break;
    case RULE_NUMBER_LEVEL_MIN_ONES:
        num = _CB.mEntryRule->mPokemonLevelMin % 10;
        break;
    case RULE_NUMBER_LEVEL_MAX_HUNDREDS:
        num = _CB.mEntryRule->mPokemonLevelMax / 100;
        break;
    case RULE_NUMBER_LEVEL_MAX_TENS:
        num = (_CB.mEntryRule->mPokemonLevelMax % 100) / 10;
        break;
    case RULE_NUMBER_LEVEL_MAX_ONES:
        num = _CB.mEntryRule->mPokemonLevelMax % 10;
        break;
    case RULE_NUMBER_LEVEL_TOTAL_HUNDREDS:
        num = _CB.mEntryRule->mPokemonLevelSumMax / 100;
        break;
    case RULE_NUMBER_LEVEL_TOTAL_TENS:
        num = (_CB.mEntryRule->mPokemonLevelSumMax % 100) / 10;
        break;
    case RULE_NUMBER_LEVEL_TOTAL_ONES:
        num = _CB.mEntryRule->mPokemonLevelSumMax % 10;
        break;

    case RULE_NUMBER_BATTLE_TIME_TENS: {
        FightRuleData *rule = _CB.mEntryRule;

        if (rule->mBattleTimeLimitMinutes & FIGHT_RULE_TIME_LIMIT_DISABLED) {
            GSmsgPrint2(window->mLayerID,
                        (s16)(sprite->mWidth / 2 -
                              (s16)(GSmsgGetMessageSize(0x4416) >> 16) / 2),
                        0, window->mRgba.mColorA | 0xFFFFFF00, 0x4416);
            return;
        }
        num = rule->mBattleTimeLimitMinutes / 10;
        break;
    }
    case RULE_NUMBER_BATTLE_TIME_ONES:
        if (_CB.mEntryRule->mBattleTimeLimitMinutes & FIGHT_RULE_TIME_LIMIT_DISABLED) {
            GSmsgPrint2(window->mLayerID,
                        (s16)(sprite->mWidth / 2 -
                              (s16)(GSmsgGetMessageSize(0x4416) >> 16) / 2),
                        0, window->mRgba.mColorA | 0xFFFFFF00, 0x4416);
            return;
        }
        num = _CB.mEntryRule->mBattleTimeLimitMinutes % 10;
        break;
    case RULE_NUMBER_COMMAND_TIME_TENS:
        if (_CB.mEntryRule->mCommandTimeLimit & FIGHT_RULE_TIME_LIMIT_DISABLED) {
            GSmsgPrint2(window->mLayerID,
                        (s16)(sprite->mWidth / 2 -
                              (s16)(GSmsgGetMessageSize(0x4416) >> 16) / 2),
                        0, window->mRgba.mColorA | 0xFFFFFF00, 0x4416);
            return;
        }
        num = _CB.mEntryRule->mCommandTimeLimit / 10;
        break;
    case RULE_NUMBER_COMMAND_TIME_ONES:
        if (_CB.mEntryRule->mCommandTimeLimit & FIGHT_RULE_TIME_LIMIT_DISABLED) {
            GSmsgPrint2(window->mLayerID,
                        (s16)(sprite->mWidth / 2 -
                              (s16)(GSmsgGetMessageSize(0x4416) >> 16) / 2),
                        0, window->mRgba.mColorA | 0xFFFFFF00, 0x4416);
            return;
        }
        num = _CB.mEntryRule->mCommandTimeLimit % 10;
        break;

    case RULE_NUMBER_ENTRY_COUNT:
        if (_CB.mEntryRule->mPokemonCountMode == FIGHT_RULE_ENTRY_COUNT_SINGLE_MINIMUM) {
            GSmsgPrint2(window->mLayerID,
                        (s16)(sprite->mWidth / 2 -
                              (s16)(GSmsgGetMessageSize(0x4416) >> 16) / 2),
                        0, window->mRgba.mColorA | 0xFFFFFF00, 0x4416);
            return;
        }
        num = _CB.mEntryRule->mPokemonCount % 10;
        break;
    }

    msgctrlSetValue(MSGCTRL_VALUE_NUMBER, num);
    msgctrlSetValue(MSGCTRL_VALUE_DIGIT, num);
    msgID = menuCBRegionMsgID(menuCBMsgLargePanelNumber);
    x = (s16)(sprite->mWidth / 2 - (s16)(GSmsgGetMessageSize(msgID) >> 16) / 2);
    GSmsgPrint2(window->mLayerID, x, 0, window->mRgba.mColorA | 0xFFFFFF00,
                menuCBRegionMsgID(menuCBMsgLargePanelNumber));
}

/* Draw message msgID centred on the sprite, both axes. */
void menuCBMessageYCenterDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite,
                              unsigned long msgID)
{
    GSmsgPrint2(window->mLayerID, 0,
                (s16)(sprite->mHeight / 2 - (s16)(u16)GSmsgGetMessageSize(msgID) / 2),
                window->mRgba.mColorA | 0xFFFFFF00, msgID);
}

void menuCBMessageCenterDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite,
                              unsigned long msgID)
{
    s32 region = pokecoloGetCountryCode();

    switch (region) {
    case 0:
        sprite->mMsgID = msgID;
        break;
    case 1:
    case 2:
        menuCBMsgDrawOnSprite(window, sprite, msgID);
        break;
    }
}

void menuCBMsgDrawOnSprite(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite,
                           unsigned long msgID)
{
    u32 color = (sprite->mColor & 0xFFFFFF00) | window->mRgba.mColorA;

    GSmsgPrint2(window->mLayerID,
                (s16)(sprite->mWidth / 2 - (s16)(GSmsgGetMessageSize(msgID) >> 16) / 2),
                0, color, msgID);
}
/* -------------------------------------------------------------------------
 * Entry-screen menus, rows and windows
 *
 * The link battle entry screens (the Pokemon the players bring) run on the
 * menu set menuCB_RuleNameChengeAfterJob/menuCB_RuleNameChengeBeforeJob open and close, and drive their windows
 * through the checks below. The action submenu (menuCB_GCEntry_SubWindow_Disp) and the item
 * submenu (menuCB_GCEntry_ItemGiveJob) are the two ways a Pokemon is worked on; the entry
 * flow in the entry module runs their result.
 * ---------------------------------------------------------------------- */

extern "C" {
/* Entry-screen menu set and the windows' row checks. */
void menuCB_RuleNameChengeAfterJob(u8 load);
void menuCB_RuleNameChengeBeforeJob(u8 unload);
void menuCB_MenuDispCheckONorOFF_RULE(tagWINDOW_WORK *window, s32 index);
void menuCB_MenuDispCheckONorOFF_TUNAIDESUB(tagWINDOW_WORK *window, s32 index);
void menuCB_SpriteDispCheckONorOFF(tagSPRITE_WORK *sprite, bool on);

/* Submenus and the Pokemon work of the entry screens. */
void menuCB_GCEntry_ItemKeepJob(void);
void menuCB_GCEntry_ItemGiveJob(void);
void menuCBRULE_EditNameDispLarge(tagWINDOW_WORK *window, s32 trainer);
void menuCBRULE_EditNameDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, s32 trainer);
void menuCB_GCEntry_PokemonStatusDisp(void);
s32 menuCB_GCEntry_SubWindow_Disp(void);
void menuCB_TUNAIDE01_Rule_SELECT(void);
void menuCB_GCEntry_OkPushErrorCheck(void);
u8 menuCBPokemonEntryDispPokemonFace(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite,
                                       s32 arg, s32 slot);
u8 menuCBPokemonEntryDispPokemonFace_AFTER(tagWINDOW_WORK *window,
                                           tagSPRITE_WORK *sprite, s32 arg, s32 slot);
u8 menuCBPokemonEntryDispPokemonFace_BEFORE(tagWINDOW_WORK *window,
                                            tagSPRITE_WORK *sprite, s32 arg, s32 slot);

/* Entry-slot faces and the entry screens' checks. */
void menuCBPokemonEntryBallAnaDisp(tagSPRITE_WORK *sprite, s32 port, u32 slot);
void menuCBPokemonEntryBallDisp(tagSPRITE_WORK *sprite, s32 port, u32 slot);
void menuCBPokemonEntryGCControlDisp(tagSPRITE_WORK *sprite, s32 slot);
void menuCB2DPokemonSetSource(void);
void menuCBGCDelPokemon(void);
u8 menuCBPokemonCheck(unsigned long bank, unsigned long index);
void menuCB_WaitGCControler1(void);
void menuCB_GBADisconnectedErrorJob(void);
void menuCBGCEntryPokemon(void);
void menuCBReliveHallCursolInit(void);
void menuCBPCBOXTitleNameDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, s32 box,
                              s32 x);
void menuCBReliveTitleNameDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, u32 msgID,
                               s32 x);
void menuCBGCEntryTitleDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, u32 msgID, s32 x);

/* The fight module's archive members: fightReadResource frees the member the
   group held before, reads the requested one in when it is not in memory yet
   and returns 1 when it had to, 0 when it was already there; fightFreeResource
   releases one member. */

/* The condition checks of the entry module: the party-wide trainer regulation,
   the conditions a held item gives one slot, and the rebuild of every slot of
   one entry. */
void menuCBRule_GetTaikaiFieldFirstDraw(Hero *hero);
void menuCBRule_ErrorFlagSetItemGetTiming(Hero *hero, Pokemon *pokemon, s32 slot);
void menuCBEntrySlotConditionsBuildAll(Hero *hero, s32 entry);

/* Held item accessors and the bag of the work party. */
u16 *pokemon_GetNickname(Pokemon *pokemon);

/* Item pocket, submenus and the entry screens' sources. */
FightRuleData *menuCBBios_CurrentRule(void);
u8 menuCBPokemonGetDataId(s32 port, s32 slot);
u8 menuCBPokemonGetDataId_NULL(s32 port, s32 slot);
s32 menuCBBattleStartGetStatus(void);
u32 menuCBBios_ParticipationPokemonMax(void);
u16 toolentryTaisenGetPokemonNum(s32 port);
s32 toolentryTaisengetEtnryPokemonOrderNum(s32 port);
u16 toolentryTaisenGetHomePlace(s32 port);
u8 pauseIsPause(void);
s32 menuCB_GetDisconnectedGBA(void);
u8 gbaCommandIsConnected(s32 port);
u8 GSinputIsConnected(s32 pad);

/* The two-entry message table the entry select falls back on once all six
   slots are filled: the second and third choice of submenu_msg1, the first
   one (0x4398) being unavailable while no slot is left. */
extern u32 submenu_msgFull[2];
}

void menuCB_RuleNameChengeAfterJob(u8 load)
{
    if (load != 0) {
        GSfsysReadWait(0x88C);
        menuTopJumpVSMode();
        menuCB_FlashStart(0);
        GSthreadSwitch();
        GSthreadSwitch();
        GSthreadSwitch();
        GSthreadSwitch();
    }

    menuCB_SE_Play(0x14);
    menuOpen(0xA9, 0);
    menuOpen(0xCE, 0);
    menuOpen(0xCB, 0);
    menuOpen(0xCC, 0);
    menuOpen(0xCD, 0);
    menuOpen(0xAA, 0);
    menuOpen(0xF7, 0);
}

void menuCB_RuleNameChengeBeforeJob(u8 unload)
{
    if (unload != 0)
        menuCB_FlashEnd(1);

    menuCB_SE_Play(0x15);
    menuCloseCustom(0xF7, 0, 0);
    menuCloseCustom(0xAA, 0, 0);
    menuCloseCustom(0xCD, 0, 0);
    menuCloseCustom(0xCC, 0, 0);
    menuCloseCustom(0xCB, 0, 0);
    menuCloseCustom(0xCE, 0, 0);
    menuCloseCustom(0xA9, 0, 1);

    if (unload != 0) {
        if (fightReadResource(0x842, 0x195F3400) == 0)
            fightFreeResource(0x842, 0x195F3400);

        GSfsysFree(0x88C);
        GSresFreeGroup(0x88C);
    }
}

void menuCB_MenuDispCheckONorOFF_RULE(tagWINDOW_WORK *window, s32 index)
{
    if (_CB.mEntry.mRuleCursorPrev != -1) {
        menuSetDisp(window->mMenuID, 0);

        if (_CB.mEntry.mRuleCursorPrev == index) {
            menuSetDisp(window->mMenuID, 1);
            window->mRgba.mColorA = (u8)_CB.mEntry.mRuleCursorPrevColor;
        }

        if (_CB.mEntry.mRuleCursor == index) {
            menuSetDisp(window->mMenuID, 1);
            window->mRgba.mColorA = (u8)_CB.mEntry.mRuleCursorColor;
        }
    } else if (index == RULE_PAGE_POKEMON) {
        menuCB_MenuDispCheckONorOFF(window, _CB.mEntry.mRuleCursor == index ||
                                               _CB.mEntry.mRuleCursor == RULE_PAGE_RESTRICTED_ITEMS);
    } else {
        menuCB_MenuDispCheckONorOFF(window, _CB.mEntry.mRuleCursor == index);
    }
}

void menuCB_MenuDispCheckONorOFF_TUNAIDESUB(tagWINDOW_WORK *window, s32 index)
{
    if (_CB.mEntry.mEntryCursorPrev != TUNAIDE01_NO_PAGE) {
        menuSetDisp(window->mMenuID, 0);

        if (_CB.mEntry.mEntryCursorPrev == index) {
            menuSetDisp(window->mMenuID, 1);
            window->mRgba.mColorA = (u8)_CB.mEntry.mEntryCursorPrevColor;
        }

        if (_CB.mVersus.mEntryCursor == index) {
            menuSetDisp(window->mMenuID, 1);
            window->mRgba.mColorA = (u8)_CB.mEntry.mEntryCursorColor;
        }
    } else {
        menuCB_MenuDispCheckONorOFF(window, _CB.mVersus.mEntryCursor == index);
    }
}

void menuCB_MenuDispCheckONorOFF(tagWINDOW_WORK *window, bool on)
{
    if (on != 0)
        menuSetDisp(window->mMenuID, 1);
    else
        menuSetDisp(window->mMenuID, 0);
}

void menuCB_SpriteDispCheckONorOFF(tagSPRITE_WORK *sprite, bool on)
{
    if (on != 0)
        winSpriteSetDisp(sprite, 1);
    else
        winSpriteSetDisp(sprite, 0);
}

void menuCB_GCEntry_ItemKeepJob(void)
{
    Pokemon *pokemon = menuCBPokemonGetPtr(_CB.dstBank,
                                           _CB.dstIndex);
    u16 *name;
    Hero *hero;
    u16 itemID;

    name = pokemon_GetNickname(pokemon);
    hero = &_CB.mHero;

    msgctrlSetValue(MSGCTRL_VALUE_POKEMON, (unsigned long)name);

    itemID = pokemonGetSoubiItemDataId(pokemon);

    if ((u16)itemID != 0) {
        if (heroItemCheckAddItemDataId(hero, itemID) <= 0) {
            _menuCB_errorMsgDisp2(menuCBMsgItemTransferFailed);
        } else {
            u16 soubi;

            heroItemAddItemDataId(hero, itemID, 1, -1);
            soubi = pokemonDoItemSoubi(pokemon, 0, 0);
            msgctrlSetValue(MSGCTRL_VALUE_ITEM_ID, (u16)soubi);
            _menuCB_errorMsgDisp2(menuCBMsgHeldItemTaken);
        }
    } else {
        _menuCB_errorMsgDisp2(menuCBMsgNoHeldItem);
    }
}

void menuCB_GCEntry_ItemGiveJob(void)
{
    Pokemon *pokemon = menuCBPokemonGetPtr(_CB.dstBank,
                                           _CB.dstIndex);
    Hero *hero;
    u16 select;
    u8 pocketSlot;
    u16 itemID;
    u16 oldItem;
    s32 answer;
    u16 *name;
    s32 slot;

    name = pokemon_GetNickname(pokemon);
    hero = &_CB.mHero;

    msgctrlSetValue(MSGCTRL_VALUE_POKEMON, (unsigned long)name);

    if (menuCBBios_CurrentRule()->mHeldItemMode == HELD_ITEMS_FORBIDDEN) {
        _menuCB_errorMsgDisp(MSG_CB_ENTRY_NO_HELD_ITEMS);
        return;
    }

    menuOpen(0xE6, 1);
    select = menuPocket2Call(POCKET_MODE_GIVE_FIXED_ORDER, 0, hero);
    pocketSlot = menuPocket2GetLastSlotID();
    menuCloseCustom(0xE6, 0, 1);

    if (select == 0u)
        return;

    slot = (u16)_CB.dstIndex - GC_ENTRY_POSITION_PARTY_FIRST;

    menuCBEntrySlotFlagsClear(0, slot);

    oldItem = pokemonDoItemSoubi(pokemon, 0, 0);
    pokemonDoItemSoubi(pokemon, select, 1);
    menuCBRule_ErrorFlagSetItemGetTiming(hero, pokemon, slot);
    pokemonDoItemSoubi(pokemon, 0, 0);
    pokemonDoItemSoubi(pokemon, oldItem, 1);

    if (menuCBEntrySlotConditionGet(slot, MENU_CB_ENTRY_PROHIBITED_ITEM) != 0) {
        _menuCB_errorMsgDisp(MSG_CB_ENTRY_PROHIBITED_ITEM);
        return;
    }

    if (menuCBEntrySlotConditionGet(slot, MENU_CB_ENTRY_DUPLICATE_HELD_ITEM) != 0) {
        _menuCB_errorMsgDisp(MSG_CB_ENTRY_NO_DUPLICATE_ITEMS);
        return;
    }

    if (menuCBEntrySlotConditionGet(slot, MENU_CB_ENTRY_ILLEGAL_HELD_ITEM) != 0) {
        _menuCB_errorMsgDisp(MSG_CB_ENTRY_NO_ILLEGAL_ITEMS);
        return;
    }

    itemID = pokemonGetSoubiItemDataId(pokemon);

    if ((u16)itemID != 0) {
        msgctrlSetValue(MSGCTRL_VALUE_ITEM_ID, (u16)itemID);
        winMsgOpen(2, menuCBMsgConfirmHeldItemReplacement, 1, 0);

        switch (pokecoloGetCountryCode()) {
        case 0:
            answer = menuSubOpenYesNo(0, 0x3C, 0xD2, 0);
            break;
        case 1:
        case 2:
            answer = menuSubOpenYesNo(0, 0x3C, 0xC8, 0);
            break;
        }

        winMsgClose(1);

        if (answer != 0)
            return;

        if (heroItemDecItemDataId(hero, select, 1, pocketSlot) != 0) {
            _menuCB_errorMsgDisp2(menuCBMsgItemTransferFailed);
            return;
        }

        if (heroItemCheckAddItemDataId(hero, itemID) <= 0) {
            heroItemAddItemDataId(hero, select, 1, -1);
            _menuCB_errorMsgDisp2(menuCBMsgItemTransferFailed);
        } else {
            heroItemAddItemDataId(hero, itemID, 1, -1);

            oldItem = pokemonDoItemSoubi(pokemon, 0, 0);
            pokemonDoItemSoubi(pokemon, select, 1);
            msgctrlSetValue(MSGCTRL_VALUE_ITEM_ID, (u16)oldItem);
            msgctrlSetValue(MSGCTRL_VALUE_ITEM_ID2, (u16)select);
            _menuCB_errorMsgDisp2(menuCBMsgHeldItemReplaced);
        }
    } else {
        if (heroItemDecItemDataId(hero, select, 1, pocketSlot) != 0)
            return;

        pokemonDoItemSoubi(pokemon, select, 1);
        msgctrlSetValue(MSGCTRL_VALUE_ITEM_ID, (u16)select);
        _menuCB_errorMsgDisp2(menuCBMsgHeldItemGiven);
    }
}

void menuCBRULE_EditNameDispLarge(tagWINDOW_WORK *window, s32 trainer)
{
    u16 name[0x1F];
    s32 i;

    if (trainer >= 3) {
        msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)&_CB.mRulesetData[trainer].mTitle);
    } else {
        const u16 *src;

        switch (trainer) {
        case 0:
            src = GSmsgGetStringPtr(0x4387);
            break;
        case 1:
            src = GSmsgGetStringPtr(0x4389);
            break;
        case 2:
            src = GSmsgGetStringPtr(0x4388);
            break;
        default:
            break;
        }

        for (i = 0; i < 0x1F; i++) {
            if (src != 0) {
                if (*src == 0xFFFF)
                    src += 2;
                name[i] = *src;
                if (*src != 0)
                    src++;
            } else {
                name[i] = 0;
            }
        }

        msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)name);
    }

    GSmsgPrint2(window->mLayerID, 0, 0, window->mRgba.mColorA | 0xFFFFFF00, 0x4275);

    if (_CB.mEntry.mRuleCursor == RULE_PAGE_RESTRICTED_ITEMS)
        msgctrlSetValue(MSGCTRL_VALUE_NUMBER, 2);
    else
        msgctrlSetValue(MSGCTRL_VALUE_NUMBER, _CB.mEntry.mRuleCursor + 1);

    msgctrlSetValue(MSGCTRL_VALUE_DIGIT, _CB.mSlotNo);

    GSmsgPrint2(window->mLayerID, 0x1CE, 0, window->mRgba.mColorA | 0xFFFFFF00, 0x427A);
    GSmsgPrint2(window->mLayerID, 0x1E4, 2, window->mRgba.mColorA | 0xFFFFFF00, 0x4417);

    if (_CB.mVersus.mRuleRowSelect[RULE_ROW_ENTRY] != -1)
        i = 5;
    else
        i = 4;

    msgctrlSetValue(MSGCTRL_VALUE_NUMBER, i);
    msgctrlSetValue(MSGCTRL_VALUE_DIGIT, i);

    GSmsgPrint2(window->mLayerID, 0x1FA, 0, window->mRgba.mColorA | 0xFFFFFF00, 0x427A);
}

void menuCBRULE_EditNameDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, s32 trainer)
{
    msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)&_CB.mRulesetData[trainer].mTitle);

    GSmsgPrint2(window->mLayerID, 0, 0,
                (sprite->mColor & 0xFFFFFF00) | window->mRgba.mColorA, MSG_POKEMON_NAME);
}

void menuCB_GCEntry_PokemonStatusDisp(void)
{
    Pokemon *pokemon = menuCBPokemonGetPtr(_CB.dstBank,
                                           _CB.dstIndex);

    _menuCB_PokemonStatusDispBeforeJob(0);
    menuPokemonStatusOpenFromPokemonChange(pokemon, 0, 0);
    _menuCB_PokemonStatusDispAfterJob(0);
}

s32 menuCB_GCEntry_SubWindow_Disp(void)
{
    u16 index;

    if (_CB.mVersus.mSubmenuConfirm == 1) {
        winMsgOpen(2, 0x43A1, 1, 0);

        switch (pokecoloGetCountryCode()) {
        case 0:
            _CB.mVersus.selectResult = menuSubOpenYesNo(0, 0x3C, 0xD2, 0);
            break;
        case 1:
        case 2:
            _CB.mVersus.selectResult = menuSubOpenYesNo(0, 0x3C, 0xC8, 0);
            break;
        }

        if (_CB.mVersus.selectResult == -1)
            _CB.mVersus.selectResult = 1;

        winMsgClose(0);
        return _CB.mVersus.selectResult;
    }

    menuCB2DPokemonSetSource();

    index = (u16)_CB.dstIndex;

    if (index >= GC_ENTRY_POSITION_PARTY_FIRST && index <= GC_ENTRY_POSITION_PARTY_LAST) {
        _CB.mVersus.selectResult =
            menuSubOpenSelect2(0, submenu_msg2, 4, 0x28, 0x64, 0, 4, 1);

        if (_CB.mVersus.selectResult == -1)
            _CB.mVersus.selectResult = 3;

        switch (_CB.mVersus.selectResult) {
        case 0:
            return 1;
        case 1:
            return 2;
        case 2:
            winMsgOpen(2, 0x43A0, 0, 0);
            _CB.mVersus.selectResult =
                menuSubOpenSelect2(0, submenu_msg3, 3, 0x28, 0x64, 0, 3, 1);

            if (_CB.mVersus.selectResult == -1)
                _CB.mVersus.selectResult = 2;

            switch (_CB.mVersus.selectResult) {
            case 0:
                winMsgClose(0);
                return 4;
            case 1:
                return 5;
            case 2:
                winMsgClose(0);
                return 6;
            }
        case 3:
            return 6;
        }
    } else {
        s16 x = 0x104;
        s16 y = 0xC8;

        switch (_CB.mEntry.battleMode2D) {
        case GC_ENTRY_PAGE_PC_BOX:
            x = submenu1_x[index];
            y = submenu1_y[index];
            break;
        case GC_ENTRY_PAGE_TRAINER_PARTY:
        case GC_ENTRY_PAGE_RELIVE_HALL:
        case GC_ENTRY_PAGE_SELECTED_PARTY:
            break;
        }

        if (_CB.mEntry.selectCount == 6) {
            _CB.mVersus.selectResult =
                menuSubOpenSelect2(0, submenu_msgFull, 2, x, y, 0, 2, 1);

            if (_CB.mVersus.selectResult == -1)
                _CB.mVersus.selectResult = 1;
        } else {
            _CB.mVersus.selectResult =
                menuSubOpenSelect2(0, submenu_msg1, 3, x, y, 0, 3, 1);

            if (_CB.mVersus.selectResult == -1)
                _CB.mVersus.selectResult = 2;
        }

        if (_CB.mEntry.selectCount == 6) {
            switch (_CB.mVersus.selectResult) {
            case 0:
                return 2;
            case 1:
                return 6;
            }
        } else {
            switch (_CB.mVersus.selectResult) {
            case 0:
                return 0;
            case 1:
                return 2;
            case 2:
                return 6;
            }
        }
    }

    return 6;
}

void menuCB_TUNAIDE01_Rule_SELECT(void)
{
    switch (_CB.mVersus.mRuleNo) {
    case 0:
    case 1:
    case 2:
        _CB.mVersus.selectResult =
            menuSubOpenSelect2(0, submenurule_msg1, 3, 0x28, 0xF4,
                               _CB.mVersus.selectResult, 3, 1);

        if (_CB.mVersus.selectResult == -1)
            _CB.mVersus.selectResult = 2;
        break;

    case 3:
    case 4:
    case 5:
        _CB.mVersus.selectResult =
            menuSubOpenSelect2(0, submenurule_msg2, 4, 0x28, 0xD4,
                               _CB.mVersus.selectResult, 4, 1);

        if (_CB.mVersus.selectResult == -1)
            _CB.mVersus.selectResult = 3;

        _CB.mVersus.selectResult += 0x10;
        break;
    }

    switch (_CB.mVersus.selectResult) {
    case 0:
    case 0x10:
        _CB.mEntry.mRuleSelect = TUNAIDE_RULE_SELECT_ADOPT;
        break;
    case 2:
    case 0x13:
        _CB.mEntry.mRuleSelect = TUNAIDE_RULE_SELECT_EDITING;
        break;
    }
}

void menuCB_GCEntry_OkPushErrorCheck(void)
{
    Hero *hero;
    u32 slot;

    for (u32 i = 0; i < 6; i++)
        menuCBEntrySlotFlagsClear(0, i);

    hero = &_CB.mHero;

    menuCBEntrySlotConditionsBuildAll(hero, 0);

    for (slot = 0; slot < 6; slot++) {
        if (menuCBEntrySlotConditionGet(slot, MENU_CB_ENTRY_HELD_ITEM_NOT_ALLOWED) != 0) {
            _CB.pokeMsgID = MSG_CB_ENTRY_NO_HELD_ITEMS;
            _CB.mEntry.dispState = MENU_CB_ENTRY_DISPLAY_ERROR;
            return;
        }

        if (menuCBEntrySlotConditionGet(slot, MENU_CB_ENTRY_PROHIBITED_ITEM) != 0) {
            _CB.mSlotNo = slot + 1;
            _CB.pokeMsgID = 0x4410;
            _CB.mEntry.dispState = MENU_CB_ENTRY_DISPLAY_ERROR;
            return;
        }

        if (menuCBEntrySlotConditionGet(slot, MENU_CB_ENTRY_DUPLICATE_HELD_ITEM) != 0) {
            _CB.pokeMsgID = MSG_CB_ENTRY_NO_DUPLICATE_ITEMS;
            _CB.mEntry.dispState = MENU_CB_ENTRY_DISPLAY_ERROR;
            return;
        }

        if (menuCBEntrySlotConditionGet(slot, MENU_CB_ENTRY_ILLEGAL_HELD_ITEM) != 0) {
            _CB.pokeMsgID = MSG_CB_ENTRY_NO_ILLEGAL_ITEMS;
            _CB.mEntry.dispState = MENU_CB_ENTRY_DISPLAY_ERROR;
            return;
        }
    }

    for (u32 i = 0; i < 6; i++)
        menuCBEntrySlotFlagsClear(0, i);

    menuCBRule_GetTaikaiFieldFirstDraw(hero);

    if (menuCBEntrySlotConditionGet(0, MENU_CB_ENTRY_CONDITION_ANY) != 0) {
        _CB.mEntry.dispState = MENU_CB_ENTRY_DISPLAY_ERROR;

        if (_CB.entryFlags[_CB.mEntry.entryNo][0].insufficientPokemon)
            _CB.pokeMsgID = MSG_CB_ENTRY_INCORRECT_PARTY_COUNT;
    }
}

void menuCB_WaitGCControler1(void)
{
    if (GSinputIsConnected(1) == 0) {
        s32 msgID;

        if (gbaCommandIsConnected(1) != 0)
            msgID = 0x442D;
        else
            msgID = 0x4436;

        winMsgOpen(2, msgID, 0, 0);

        while (GSinputIsConnected(1) == 0)
            GSthreadSwitch();

        winMsgClose(1);
    }
}

void menuCB_GBADisconnectedErrorJob(void)
{
    s32 port = menuCB_GetDisconnectedGBA();

    switch (port) {
    case 0:
        if (gbaCommandIsConnected(1) != 0) {
            winMsgOpen(2, 0x442D, 0, 0);

            while (GSinputIsConnected(1) == 0)
                GSthreadSwitch();
        } else {
            winMsgOpen(2, 0x442C, 1, 0);
        }
        break;

    case 1:
        winMsgOpen(2, 0x4438, 0, 0);

        while (GSinputIsConnected(1) == 0)
            GSthreadSwitch();
        break;

    default:
        if (gbaCommandIsConnected(1) != 0) {
            winMsgOpen(2, 0x442D, 0, 0);

            while (GSinputIsConnected(1) == 0)
                GSthreadSwitch();
        } else {
            msgctrlSetValue(MSGCTRL_VALUE_DIGIT, port);
            winMsgOpen(2, 0x442B, 1, 0);
        }
        break;
    }

    winMsgClose(1);
    menuCB_WaitGCControler1();
}

void menuCBPokemonEntryGCControlDisp(tagSPRITE_WORK *sprite, s32 slot)
{
    if (menuCBPokemonEntryDisp(sprite) != 0 && menuCBPokemonGetDataId(0, slot) == 0)
        winSpriteSetDisp(sprite, 0);
}

void menuCBPokemonEntryBallAnaDisp(tagSPRITE_WORK *sprite, s32 port, u32 slot)
{
    u16 limit = (u16)menuCBBios_ParticipationPokemonMax();
    u16 num = toolentryTaisenGetPokemonNum(port);
    u16 bound;

    _CB.mPartySlotX[port][slot - 1] = sprite->mX;

    if (_CB.mPartySlotFlag[port][slot - 1] == 0)
        _CB.mPartySlotValue[port][slot - 1] = 0x32;

    if (num < limit)
        bound = num;
    else
        bound = limit;

    if (slot > (u16)bound)
        winSpriteSetDisp(sprite, 0);
    else
        winSpriteSetDisp(sprite, 1);
}

void menuCBPokemonEntryBallDisp(tagSPRITE_WORK *sprite, s32 port, u32 slot)
{
    u16 limit = (u16)menuCBBios_ParticipationPokemonMax();
    u16 num = toolentryTaisenGetPokemonNum(port);
    s32 order = (u16)toolentryTaisengetEtnryPokemonOrderNum(port);
    u16 bound;
    s16 x;

    if (num < limit)
        bound = num;
    else
        bound = limit;

    if (slot > bound || slot > order) {
        if (pauseIsPause()) {
            if (_CB.mPartySlotFlag[port][slot - 1] == 0)
                winSpriteSetDisp(sprite, 0);
            else
                winSpriteSetDisp(sprite, 1);
        } else {
            winSpriteSetDisp(sprite, 0);
            _CB.mPartySlotFlag[port][slot - 1] = 0;
        }
        return;
    }

    if (pauseIsPause()) {
        if (_CB.mPartySlotFlag[port][slot - 1] != 1) {
            winSpriteSetDisp(sprite, 0);
            _CB.mPartySlotFlag[port][slot - 1] = 0;
            return;
        }
    }

    _CB.mPartySlotFlag[port][slot - 1] = 1;

    x = _CB.mPartySlotX[port][slot - 1] +
        _CB.mPartySlotValue[port][slot - 1];
    sprite->mX = x;

    if (_CB.mPartySlotValue[port][slot - 1] != 0)
        _CB.mPartySlotValue[port][slot - 1] -= 5;

    winSpriteSetDisp(sprite, 1);

    if (_CB.mTrainer[port].mEntryList[slot - 1] == 0xF)
        winSpriteSetDisp(sprite, 0);
}

u8 menuCBPokemonEntryDispPokemonFace_AFTER(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite,
                                            s32 arg, s32 slot)
{
    if (menuCBBattleStartGetStatus() != 0) {
        menuCBPokemonEntryDispPokemonFace(window, sprite, arg, slot);
        return 1;
    }

    return 0;
}

u8 menuCBPokemonEntryDispPokemonFace_BEFORE(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite,
                                            s32 arg, s32 slot)
{
    if (menuCBBattleStartGetStatus() == 0) {
        menuCBPokemonEntryDispPokemonFace(window, sprite, arg, slot);
        return 1;
    }

    return 0;
}

void menuCB_BattleEntryPokemonSelectDisp(tagSPRITE_WORK *sprite, s32 bank, s32 index)
{
    menuCB_SpriteDispCheckONorOFF(sprite, menuCBPokemonCheck(bank, index) == 0);
}

u8 menuCB_GCStatusDispMode(tagSPRITE_WORK *sprite, s32 mode)
{
    if (_CB.battleMode == 2) {
        if (mode == GC_STATUS_DISPLAY_MULTI) {
            winSpriteSetDisp(sprite, 1);
            return 1;
        }

        winSpriteSetDisp(sprite, 0);
        return 0;
    }

    if (mode == GC_STATUS_DISPLAY_NON_MULTI) {
        winSpriteSetDisp(sprite, 1);
        return 1;
    }

    winSpriteSetDisp(sprite, 0);
    return 0;
}

u8 menuCBPokemonEntryDisp(tagSPRITE_WORK *sprite)
{
    u8 disp = 1;
    s32 home = toolentryTaisenGetHomePlace(0);

    switch (home) {
    case 0:
        winSpriteSetDisp(sprite, 1);
        break;
    default:
        winSpriteSetDisp(sprite, 0);
        disp = 0;
        break;
    }

    return disp;
}

void menuCB2DPokemonSetSource(void)
{
    switch (_CB.mEntry.battleMode2D) {
    case GC_ENTRY_PAGE_TRAINER_PARTY:
        _CB.dstBank = MENU_CB_POKEMON_BANK_TRAINER_PARTY;
        _CB.dstIndex = _CB.mEntry.pokeSelect;
        return;

    case GC_ENTRY_PAGE_PC_BOX:
        _CB.dstBank = MENU_CB_POKEMON_BANK_PC_BOX;
        _CB.dstIndex = (u16)_CB.mEntry.pokeSelect |
                                    ((_CB.mEntry.page2D << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK);
        return;

    case GC_ENTRY_PAGE_RELIVE_HALL:
        _CB.dstBank = MENU_CB_POKEMON_BANK_RELIVE_HALL;
        _CB.dstIndex = (u16)_CB.mEntry.pokeSelect |
                                    ((_CB.mEntry.page2DSub << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK);
        return;

    case GC_ENTRY_PAGE_SELECTED_PARTY:
        _CB.dstBank = MENU_CB_POKEMON_BANK_SELECTED_PARTY;
        _CB.dstIndex = _CB.mEntry.pokeSelect;
        return;
    }
}

void menuCBGCDelPokemon(void)
{
    s32 select = _CB.mEntry.pokeSelect;

    switch (_CB.mEntry.selectCount) {
    case 1:
        _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST;
        break;
    case 2:
        _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST + 1;
        break;
    case 3:
        _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST + 2;
        break;
    case 4:
        _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST + 3;
        break;
    case 5:
        _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST + 4;
        break;
    case 6:
        _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_LAST;
        break;
    }

    _menuCBGCDelPokemon();
    _CB.mEntry.pokeSelect = select;
}

void menuCBGCEntryPokemon(void)
{
    u32 bank;
    u32 index;
    Pokemon *src;
    Pokemon *pokemon;

    menuCB2DPokemonSetSource();

    if (menuCBPokemonCheck(_CB.dstBank, _CB.dstIndex) == 0)
        return;

    if (_CB.mEntry.pokeSelect >= GC_ENTRY_POSITION_PARTY_FIRST) {
        _menuCBGCDelPokemon();
        return;
    }

    if (_CB.mEntry.selectCount == 6)
        return;

    menuCB2DPokemonSetSource();

    bank = _CB.dstBank;
    index = _CB.dstIndex;

    backup_type[_CB.mEntry.selectCount] = bank;
    backup_index[_CB.mEntry.selectCount] = index;

    pokemon = menuCBPokemonGetPtr(MENU_CB_POKEMON_BANK_SELECTED_PARTY, _CB.mEntry.selectCount);

    switch (pokecoloGetCountryCode()) {
    case 0:
        if (bank != MENU_CB_POKEMON_BANK_RELIVE_HALL) {
            src = menuCBPokemonGetPtr(bank, index);

            memcpy(pokemon, src, sizeof(Pokemon));
            pokemonInit(src);
        } else if (_CB.mEntry.pokeSelect == MENU_CB_RELIVE_VISITOR_SLOT) {
            backup_type[_CB.mEntry.selectCount] = 0;
            backup_index[_CB.mEntry.selectCount] = 0;
            _CB.mEntry.dispState = MENU_CB_ENTRY_DISPLAY_ERROR;
            _CB.pokeMsgID = MSG_CB_ENTRY_NO_SHADOW_POKEMON;
            return;
        } else {
            CReliveStage *stage = CReliveHall::getPointer()->getStage(index >> MENU_CB_POKEMON_PAGE_SHIFT);

            stage->pickupDancer(*pokemon, index & MENU_CB_POKEMON_SLOT_MASK);
        }
        break;

    case 1:
    case 2:
        if (bank == MENU_CB_POKEMON_BANK_RELIVE_HALL && _CB.mEntry.pokeSelect == MENU_CB_RELIVE_VISITOR_SLOT) {
            backup_type[_CB.mEntry.selectCount] = 0;
            backup_index[_CB.mEntry.selectCount] = 0;
            _CB.mEntry.dispState = MENU_CB_ENTRY_DISPLAY_ERROR;
            _CB.pokeMsgID = MSG_CB_ENTRY_NO_SHADOW_POKEMON;
            return;
        }

        src = menuCBPokemonGetPtr(bank, index);

        memcpy(pokemon, src, sizeof(Pokemon));
        pokemonInit(src);
        break;
    }

    _CB.mEntry.selectCount++;

    if (menuCBGCEntry_ErrorDisp(bank, GC_ENTRY_POSITION_PARTY_FIRST + _CB.mEntry.selectCount - 1) != 0 &&
        _CB.mEntry.selectCount == 6)
        _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_CONFIRM;
}

void menuCBReliveHallCursolInit(void)
{
    s32 base;
    s32 page;
    u32 i;

    page = _CB.mEntry.page2DSub;

    if (_CB.mEntry.pokeSelect > MENU_CB_RELIVE_VISITOR_SLOT)
        return;

    base = (page << MENU_CB_POKEMON_PAGE_SHIFT) & MENU_CB_POKEMON_PAGE_MASK;

    if (menuCBPokemonCheck(MENU_CB_POKEMON_BANK_RELIVE_HALL, _CB.mEntry.pokeSelect | base) != 0)
        return;

    for (i = 0; i < MENU_CB_RELIVE_STAGE_SLOT_COUNT; i++) {
        if (menuCBPokemonCheck(MENU_CB_POKEMON_BANK_RELIVE_HALL, i | base) != 0) {
            _CB.mEntry.pokeSelect = (s8)i;
            break;
        }
    }

    if (_CB.mEntry.pokeSelect != i)
        _CB.mEntry.pokeSelect = GC_ENTRY_POSITION_PARTY_FIRST;
}

void menuCBPCBOXTitleNameDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, s32 box, s32 x)
{
    s16 x2;
    s16 width;

    spriteSetScissor(window->mLayerID, 0, 0, 0xD1, 0x12);
    msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)PCBOX::getPointer()->getPokemonBoxName((s8)box));

    width = (s16)(GSmsgGetMessageSize(MSG_POKEMON_NAME) >> 16);
    x2 = (s16)(sprite->mWidth / 2 - width / 2);
    x2 += x;
    GSmsgPrint2(window->mLayerID, x2, 0, window->mRgba.mColorA | 0xFFFFFF00, MSG_POKEMON_NAME);

    spriteClearScissor(window->mLayerID);
}

void menuCBReliveTitleNameDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, u32 msgID,
                               s32 x)
{
    s16 width;
    s16 x2;

    spriteSetScissor(window->mLayerID, 0, 0, 0xD1, 0x12);
    msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)GSmsgGetStringPtr(msgID));

    width = (s16)(GSmsgGetMessageSize(MSG_POKEMON_NAME) >> 16);
    x2 = (s16)(sprite->mWidth / 2 - width / 2);
    x2 += x;
    GSmsgPrint2(window->mLayerID, x2, 0, window->mRgba.mColorA | 0xFFFFFF00, MSG_POKEMON_NAME);

    spriteClearScissor(window->mLayerID);
}

void menuCBGCEntryTitleDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, u32 msgID, s32 x)
{
    s16 width;
    s16 x2;

    spriteSetScissor(window->mLayerID, 0, 0, 0xD1, 0x12);
    msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)heroBiosGetNamePtr(
                              &_CB.mHero));

    width = (s16)(GSmsgGetMessageSize(msgID) >> 16);
    x2 = (s16)(sprite->mWidth / 2 - width / 2);
    x2 += x;
    GSmsgPrint2(window->mLayerID, x2, 0, window->mRgba.mColorA | 0xFFFFFF00, msgID);

    spriteClearScissor(window->mLayerID);
}

u8 menuCBPokemonCheck(unsigned long bank, unsigned long index)
{
    Pokemon *pokemon = menuCBPokemonGetPtr(bank, index);

    if (pokemon != 0 && (u8)pokemonCheckValid(pokemon) != 0)
        return 1;

    return 0;
}


extern "C" {
void menuCBPokemonItemName(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode)
{
    Pokemon *pokemon = menuCBPokemonGetPtr(bank, index);
    u32 message = 1;
    if (pokemon && pokemonCheckValid(pokemon)) {
        u16 item = pokemonGetSoubiItemDataId(pokemon);
        if (item) message = itemDataBiosGetName(itemDataBiosGetPtr(item));
    }
    msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)GSmsgGetStringPtr(message));
    switch ((s32)mode) {
    case 0: GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBRegionMsgID(MSG_FIGHT_STATUS_TEXT)); break;
    case 1: GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBRegionMsgID(MSG_PRINT_TEXT)); break;
    }
}
void menuCBPokemonWazaNAME(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long moveSlot)
{
    Pokemon *pokemon = menuCBPokemonGetPtr(bank,index);
    if (pokemon && pokemonCheckValid(pokemon)) {
        u16 move = pokemonGetStatus(pokemon,0,POKEMON_QUERY_MOVE_ID,(u16)moveSlot);
        if (!move) { GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgEmptyMoveSlot); return; }
        u32 name = wazaGetStatus(0,move,WAZA_STATUS_NAME_MESSAGE_ID,0);
        if (name) {
            msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE,(unsigned long)GSmsgGetStringPtr(name));
            GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgCompactPokemonName);
            switch (pokecoloGetCountryCode()) {
            case 0: {
                s32 column = 10;
                u32 pp = pokemonGetStatus(pokemon,0,POKEMON_QUERY_MOVE_PP,(u16)moveSlot);
                if (pp < 10) column = 11;
                msgctrlSetValue(MSGCTRL_VALUE_NUMBER,pp);
                GSmsgPrint2(window->mLayerID,column*13,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgPanelNumber);
                break;
            }
            case 1: case 2:
                msgctrlSetValue(MSGCTRL_VALUE_NUMBER,pokemonGetStatus(pokemon,0,POKEMON_QUERY_MOVE_PP,(u16)moveSlot));
                GSmsgPrintRight(window->mLayerID,130,0,26,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBRegionMsgID(menuCBMsgPanelNumber));
                break;
            }
        }
    }
}
void menuCBPokemonWazaTYPE(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long moveSlot)
{
    Pokemon *pokemon = menuCBPokemonGetPtr(bank,index);
    if (pokemon && pokemonCheckValid(pokemon)) {
        u16 move = (u16)pokemonGetStatus(pokemon,0,POKEMON_QUERY_MOVE_ID,(u16)moveSlot);
        u32 texture;
        switch ((s32)_menuCB_NotDarkWaza(move)) {
        case 0: texture = 0; break;
        case 0x176: texture = 0x193; break;
        default: texture = (u16)zokuseiBiosGetSmallSpriteID((u16)wazaGetStatus(0,move,WAZA_STATUS_TYPE_ID,0)); break;
        }
        if (texture) windowDrawSprite(0,0,window,(u16)texture,0,(GSgfxLayerID)window->mLayerID);
    }
}
void menuCBPokemonTYPE2(tagWINDOW_WORK *window, unsigned long bank, unsigned long index)
{
    PokemonSpeciesStats *data = pokemonDataBiosGetPtr((u16)pokemonGetStatus(menuCBPokemonGetPtr(bank,index),0,POKEMON_QUERY_SPECIES,0));
    u8 firstType = (u8)pokemonDataBiosGetZokuseiDataId(data,0), secondType = (u8)pokemonDataBiosGetZokuseiDataId(data,1);
    if (firstType != secondType) {
        u32 texture = (u16)zokuseiGetPokemonSpriteID(data,1);
        if (texture) windowDrawSprite(0,0,window,(u16)texture,0,(GSgfxLayerID)window->mLayerID);
    }
}
void menuCBPokemonTYPE1(tagWINDOW_WORK *window, unsigned long bank, unsigned long index)
{
    PokemonSpeciesStats *data = pokemonDataBiosGetPtr((u16)pokemonGetStatus(menuCBPokemonGetPtr(bank,index),0,POKEMON_QUERY_SPECIES,0));
    u32 texture = (u16)zokuseiGetPokemonSpriteID(data,0);
    if (texture) windowDrawSprite(0,0,window,(u16)texture,0,(GSgfxLayerID)window->mLayerID);
}
void menuCBPokemonStatusDisp(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode, MenuCBPokemonStatField stat)
{
    Pokemon *pokemon = menuCBPokemonGetPtr(bank,index);
    if (pokemon && pokemonCheckValid(pokemon)) {
        s32 value;
        switch (stat) {
        case MENU_CB_STAT_ATTACK: GSmsgPrint2(window->mLayerID,0,0,MENU_CB_TEXT_WHITE_RGB | window->mRgba.mColorA,menuCBMsgAttackLabel); value = (u16)pokemonGetStatus(pokemon,0,POKEMON_QUERY_ATTACK,0); break;
        case MENU_CB_STAT_DEFENSE: GSmsgPrint2(window->mLayerID,0,0,MENU_CB_TEXT_WHITE_RGB | window->mRgba.mColorA,menuCBMsgDefenseLabel); value = (u16)pokemonGetStatus(pokemon,0,POKEMON_QUERY_DEFENSE,0); break;
        case MENU_CB_STAT_SPECIAL_ATTACK: GSmsgPrint2(window->mLayerID,0,0,MENU_CB_TEXT_WHITE_RGB | window->mRgba.mColorA,menuCBMsgSpecialAttackLabel); value = (u16)pokemonGetStatus(pokemon,0,POKEMON_QUERY_SPECIAL_ATTACK,0); break;
        case MENU_CB_STAT_SPECIAL_DEFENSE: GSmsgPrint2(window->mLayerID,0,0,MENU_CB_TEXT_WHITE_RGB | window->mRgba.mColorA,menuCBMsgSpecialDefenseLabel); value = (u16)pokemonGetStatus(pokemon,0,POKEMON_QUERY_SPECIAL_DEFENSE,0); break;
        case MENU_CB_STAT_SPEED: GSmsgPrint2(window->mLayerID,0,0,MENU_CB_TEXT_WHITE_RGB | window->mRgba.mColorA,menuCBMsgSpeedLabel); value = (u16)pokemonGetStatus(pokemon,0,POKEMON_QUERY_SPEED,0); break;
        }
        msgctrlSetValue(MSGCTRL_VALUE_NUMBER,value); msgctrlSetValue(MSGCTRL_VALUE_DIGIT,value);
        switch (pokecoloGetCountryCode()) {
        case 0: {
            s32 column = 5;
            if (value < 10) column = 6;
            if (value < 100) column++;
            switch ((s32)mode) {
            case 0: GSmsgPrint2(window->mLayerID,column*13,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgPanelNumber); break;
            case 1: GSmsgPrint2(window->mLayerID,column*18,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgLargePanelNumber); break;
            }
            break;
        }
        case 1: case 2:
            switch ((s32)mode) {
            case 0: GSmsgPrintRight(window->mLayerID,58,0,39,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBRegionMsgID(menuCBMsgPanelNumber)); break;
            case 1: GSmsgPrintRight(window->mLayerID,81,0,54,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBRegionMsgID(menuCBMsgLargePanelNumber)); break;
            }
            break;
        }
    }
}
void menuCBPokemonTOKUSEI(tagWINDOW_WORK *window, unsigned long bank, unsigned long index)
{
    Pokemon *pokemon = menuCBPokemonGetPtr(bank,index);
    u32 name = 1;
    if (pokemon && pokemonCheckValid(pokemon)) name = pokemonTokuseiDataBiosGetName(pokemonTokuseiDataBiosGetPtr(pokemonGetTokuseiDataId(pokemon)));
    msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE,(unsigned long)GSmsgGetStringPtr(name));
    switch (pokecoloGetCountryCode()) {
    case 0:
        GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgAbilityLabel);
        GSmsgPrint2(window->mLayerID,90,0,0xFFFFFF00 | window->mRgba.mColorA,MSG_PRINT_TEXT);
        break;
    case 1: case 2:
        GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgRegionalAbilityLabel);
        GSmsgPrint2(window->mLayerID,(s16)(GSmsgGetMessageSize(menuCBMsgRegionalAbilityLabel)>>16),0,0xFFFFFF00 | window->mRgba.mColorA,MSG_POKEMON_NAME);
        break;
    }
}
void menuCBPokemonHP(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode)
{
    Pokemon *pokemon = menuCBPokemonGetPtr(bank,index);
    if (pokemon && pokemonCheckValid(pokemon)) {
        u16 hp = pokemonBiosGetHp(pokemon);
        msgctrlSetValue(MSGCTRL_VALUE_NUMBER,hp); msgctrlSetValue(MSGCTRL_VALUE_DIGIT,hp);
        switch ((s32)mode) {
        case 0:
            GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgHPLabel);
            switch (pokecoloGetCountryCode()) { case 1: case 2: GSmsgPrint2(window->mLayerID,27,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgPanelNumber); break; }
            break;
        case 3: GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBRegionMsgID(menuCBMsgPanelNumber)); break;
        case 1:
            GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgLargeHPLabel);
            switch (pokecoloGetCountryCode()) { case 1: case 2: GSmsgPrint2(window->mLayerID,38,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgLargePanelNumber); break; }
            break;
        case 2: break;

        }
    }
}
void menuCBPokemonLevel(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode)
{
    Pokemon *pokemon = menuCBPokemonGetPtr(bank,index);
    if (!(pokemon && pokemonCheckValid(pokemon) && !pokemonBiosGetTamagoFlag(pokemon)))
        return;
    u8 level = _menuCBPokemonEntryGetlevel(pokemon);
    msgctrlSetValue(MSGCTRL_VALUE_NUMBER,level); msgctrlSetValue(MSGCTRL_VALUE_DIGIT,level);
    switch ((s32)mode) {
    case 0:
        GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgLevelLabel);
        switch (pokecoloGetCountryCode()) { case 1: case 2: GSmsgPrint2(window->mLayerID,27,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgPanelNumber); break; }
        break;
    case 3: GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBRegionMsgID(menuCBMsgPanelNumber)); break;
    case 1:
        GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,MSG_CB_LARGE_LEVEL_LABEL);
        switch (pokecoloGetCountryCode()) { case 1: case 2: GSmsgPrint2(window->mLayerID,38,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgLargePanelNumber); break; }
        break;
    case 2: break;

    }
}
void menuCBPokemonNameOrg(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode)
{
    Pokemon *pokemon = menuCBPokemonGetPtr(bank,index);
    u32 name = 1;
    if (pokemon && pokemonCheckValid(pokemon)) name = pokemonDB_GetName(pokemon_GetPokemonDataId(pokemon));
    msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE,(unsigned long)GSmsgGetStringPtr(name));
    switch ((s32)mode) {
    case 0: GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgCompactPokemonName); break;
    case 1: GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,MSG_POKEMON_NAME); break;
    }
}
void menuCBPokemonSexOnly(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode)
{
    Pokemon *pokemon = menuCBPokemonGetPtr(bank,index);
    if (pokemon && pokemonCheckValid(pokemon)) {
        u32 message;
        switch (menuSubGetPokemonSexForFightDisp(pokemon)) {
        case 0: message = MSG_SEX_MALE; break;
        case 1: message = MSG_SEX_FEMALE; break;
        case 2: default: message = 1; break;
        }
        if (message != 1) {
            msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE,(unsigned long)GSmsgGetStringPtr(message));
            switch ((s32)mode) {
            case 0: GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,MSG_FIGHT_STATUS_TEXT); break;
            case 1: GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,MSG_PRINT_TEXT); break;
            }
        }
    }
}
void menuCBPokemonNameOnly(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode)
{
    Pokemon *pokemon = menuCBPokemonGetPtr(bank,index);
    if (pokemon && pokemonCheckValid(pokemon)) {
        u16 *name = pokemon_GetNickname(pokemon);
        if (!name) name = GSmsgGetStringPtr(1);
        msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE,(unsigned long)name);
        switch ((s32)mode) {
        case 0: GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgCompactPokemonName); break;
        case 1: GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,MSG_POKEMON_NAME); break;
        }
    }
}
}
void _menuCBPokemonName(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode, bool showNidoranSex)
{
    u16 *name;
    Pokemon *pokemon = menuCBPokemonGetPtr(bank,index);
    u8 invalid = 0;
    if (pokemon) {
    if (!pokemonCheckValid(pokemon)) {
        if (!pokemonGetStatus(pokemon,0,POKEMON_QUERY_SPECIES,0)) return;
        name = GSmsgGetStringPtr(menuCBMsgInvalidPokemonName);
        invalid = 1;
    } else {
        name = pokemon_GetNickname(pokemon);
        if (!name) name = GSmsgGetStringPtr(1);
        if (pokemonBiosGetTamagoFlag(pokemon) == 1) name = GSmsgGetStringPtr(menuCBMsgEggName);
    }
    msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE,(unsigned long)name);
    switch ((s32)mode) {
    case 0: GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,menuCBMsgCompactPokemonName); break;
    case 1: GSmsgPrint2(window->mLayerID,0,0,0xFFFFFF00 | window->mRgba.mColorA,MSG_POKEMON_NAME); break;
    }
    if (pokemonBiosGetTamagoFlag(pokemon) == 1 || invalid) return;
    u32 sex;
    if (showNidoranSex) sex = (u8)menuSubGetPokemonSexForDisp(pokemon);
    else sex = (u8)menuSubGetPokemonSexForFightDisp(pokemon);
    u32 message;
    switch (sex) {
    case 0: message = MSG_SEX_MALE; break;
    case 1: message = MSG_SEX_FEMALE; break;
    case 2: default: message = 0; break;
    }
    if (message) {
        msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE,(unsigned long)GSmsgGetStringPtr(message));
        switch (pokecoloGetCountryCode()) {
        case 0:
            switch ((s32)mode) {
            case 0: GSmsgPrint2(window->mLayerID,70,0,0xFFFFFF00 | window->mRgba.mColorA,MSG_FIGHT_STATUS_TEXT); break;
            case 1: GSmsgPrint2(window->mLayerID,90,0,0xFFFFFF00 | window->mRgba.mColorA,MSG_PRINT_TEXT); break;
            }
            break;
        case 1: case 2:
            switch ((s32)mode) {
            case 0: GSmsgPrint2(window->mLayerID,90,0,0xFFFFFF00 | window->mRgba.mColorA,MSG_FIGHT_STATUS_TEXT); break;
            case 1: GSmsgPrint2(window->mLayerID,110,0,0xFFFFFF00 | window->mRgba.mColorA,MSG_PRINT_TEXT); break;
            }
            break;
        }
    }
}
}
extern "C" {
void menuCBPokemonName(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode) { _menuCBPokemonName(window,bank,index,mode,false); }
void menuCBPokemonName_nido(tagWINDOW_WORK *window, unsigned long bank, unsigned long index, unsigned long mode) { _menuCBPokemonName(window,bank,index,mode,true); }
}

#include <menuCBBattleStart.h>
void GSprimSetup2DRender(GSgfxLayer *layer);
extern "C" {
void spriteSetEnv(s32 layer);
u8 menuCB_BattleStartSoundCheck();
u8 FlashSystemIsLastFrame(u32 id);
Pokemon *toolentryTaisenGetEntryPokemonPtr(s32 trainer, s32 slot);

void winSeqSetMenu(s32 menu, s32 sequence);
u16 toolentryTaisenGetBattlePlayerID(s32 trainer);
void menuCB2DPokemonItemDisp(tagSPRITE_WORK *sprite, unsigned long bank, unsigned long index)
{
    Pokemon *pokemon = menuCBPokemonGetPtr(bank,index);
    winSpriteSetDisp(sprite,0);
    if (pokemon && pokemonCheckValid(pokemon)) {
        if (pokemonGetSoubiItemDataId(pokemon)) winSpriteSetDisp(sprite,1);
    }
}
void menuCB2DPokemonClearSHIFT(unsigned long direction)
{
    if (!direction) {
        memcpy(antL,ant,30*sizeof(CAnt));
        memcpy(ant,antR,30*sizeof(CAnt));
        memset(antR,0,30*sizeof(CAnt));
    } else {
        memcpy(antR,ant,30*sizeof(CAnt));
        memcpy(ant,antL,30*sizeof(CAnt));
        memset(antL,0,30*sizeof(CAnt));
    }
    CAnt::systemUsecountReset();
    for (u32 i=0;i<36;i++) ant[i].use();
    for (u32 i=0;i<30;i++) { antR[i].use(); antL[i].use(); }
    CAnt::systemUnUseResourceRelease();
    _CB.mEntry.outgoingPageScrollOffset = 0;
    if (!direction) {
        _CB.mEntry.pageScrollVelocity = -GC_ENTRY_PAGE_SLIDE_VELOCITY;
        _CB.mEntry.incomingPageScrollOffset = GC_ENTRY_PAGE_SLIDE_OFFSET;
    } else {
        _CB.mEntry.pageScrollVelocity = GC_ENTRY_PAGE_SLIDE_VELOCITY;
        _CB.mEntry.incomingPageScrollOffset = -GC_ENTRY_PAGE_SLIDE_OFFSET;
    }
    _CB.mEntry.previousBattleMode2D = _CB.mEntry.battleMode2D;
    _CB.mEntry.previousPage2D = _CB.mEntry.page2D;
    _CB.mEntry.previousPage2DSub = _CB.mEntry.page2DSub;
}
void menuCB2DPokemonALLClear()
{
    CAnt::systemUsecountReset();
    CAnt::systemUnUseResourceRelease();
    memset(ant,0,36*sizeof(CAnt));
    memset(antL,0,30*sizeof(CAnt));
    memset(antR,0,30*sizeof(CAnt));
    _CB.mEntry.battleMode2D = GC_ENTRY_PAGE_TRAINER_PARTY;
    _menuCB2DPokemonNewSet(2);
    _menuCB2DPokemonNewSet(0);
    _menuCB2DPokemonNewSet(1);
    for (u32 i=0;i<36;i++) ant[i].use();
    for (u32 i=0;i<30;i++) { antR[i].use(); antL[i].use(); }
}
void menuCB2DPokemonDisp2(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, unsigned long bank, unsigned long index)
{
    Pokemon *pokemon = menuCBPokemonGetPtr(bank,index);
    u32 modelIndex = menuCBPokemonGetIndex(bank,index);
    if (pokemon && pokemonCheckValid(pokemon)) {
        spriteSetOffset(window->mLayerID,0,0);
        spriteClearScissor(window->mLayerID);
        spriteSetEnv(window->mLayerID);
        if (modelIndex < GC_ENTRY_GRID_SIZE) {
            spriteSetScissor(window->mLayerID, MENU_CB_POKEMON_CLIP_LEFT, MENU_CB_POKEMON_CLIP_TOP,
                             MENU_CB_POKEMON_CLIP_WIDTH, MENU_CB_POKEMON_CLIP_HEIGHT);
        }
        PocketVec<s16> position;
        position.x = 32 + sprite->mX + window->mScrollX;
        position.y = sprite->mY + 32;
        if (_CB.mEntry.pageScrollVelocity < 0) {
            CAnt *pokemonModel = &antR[modelIndex];
            pokemonModel->initByPokemonAndSetColorAnimationInAny(pokemon);
            antR[modelIndex].setPosition(position);
            pokemonModel->setAnimation(0);
            GSprimSetup2DRender(0);
            if (pokemonModel->mResource) {
                antR[modelIndex].mAlpha = window->mRgba.mColorA;
                pokemonModel->drawAndUpdate();
            }
        } else {
            CAnt *pokemonModel = &antL[modelIndex];
            pokemonModel->initByPokemonAndSetColorAnimationInAny(pokemon);
            antL[modelIndex].setPosition(position);
            pokemonModel->setAnimation(0);
            GSprimSetup2DRender(0);
            if (pokemonModel->mResource) {
                antL[modelIndex].mAlpha = window->mRgba.mColorA;
                pokemonModel->drawAndUpdate();
            }
        }
    }
}
void menuCB2DPokemonDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, unsigned long bank, unsigned long index)
{
    CAnt *pokemonModel;
    Pokemon *pokemon = menuCBPokemonGetPtr(bank,index);
    u32 modelIndex = menuCBPokemonGetIndex(bank,index);
    if (modelIndex == 30) { _menuCB2DPokemonNewSet(0); _menuCB2DPokemonNewSet(1); }
    if (pokemon && pokemonCheckValid(pokemon)) {
        spriteSetOffset(window->mLayerID,0,0);
        spriteClearScissor(window->mLayerID);
        spriteSetEnv(window->mLayerID);
        if (modelIndex < GC_ENTRY_GRID_SIZE) {
            spriteSetScissor(window->mLayerID, MENU_CB_POKEMON_CLIP_LEFT, MENU_CB_POKEMON_CLIP_TOP,
                             MENU_CB_POKEMON_CLIP_WIDTH, MENU_CB_POKEMON_CLIP_HEIGHT);
        }
        PocketVec<s16> position;
        position.x = 32 + sprite->mX + window->mScrollX;
        position.y = sprite->mY + 32;
        pokemonModel = &ant[modelIndex];
        pokemonModel->initByPokemonAndSetColorAnimationInAny(pokemon);
        ant[modelIndex].setPosition(position);
        pokemonModel->setAnimation(0);
        GSprimSetup2DRender(0);
        if (pokemonModel->mResource) {
            ant[modelIndex].mAlpha = window->mRgba.mColorA;
            pokemonModel->drawAndUpdate();
        }
    }
}
u8 menuCBBattleBANextMenu(tagWINDOW_WORK *window)
{
    if (pauseIsPause()) return 0;
    if (menuCBBattleStartGetStatus() == 0) {
        if (_CB.battleStartWait == 0) {
            if (menuCB_BattleStartSoundCheck()) window->mAccept = 1;
            if (FlashSystemIsLastFrame(CB_FLASH_VS)) return 1;
            return 0;
        }
        _CB.battleStartWait--;
        return 0;
    } else {
        if (battleEndHPEndFlag == 0) { window->mAccept = 1; return 0; }
        battleEndHPEndFlag--;
        if (battleEndHPEndFlag == 55) {
            if (_CB.mEntry.hpRecoverySound != 0) menuCB_SE_Stop(0x5D0);
        }
        return 0;
    }
}
void menuCBBattleBABatuMark(tagSPRITE_WORK *sprite, s32 port, s32 slot)
{
    if (menuCBBattleStartGetStatus() == 0 || menuCBPokemonGetDataId(port, slot) == 0) {
        winSpriteSetDisp(sprite, 0);
    } else {
        if (_CB.hpDisplay[port][slot] == 0.0f &&
            _CB.hpAfterBattle[port][slot] == 0.0f) {
            winSpriteSetDisp(sprite, 1);
            _CB.faintMarkScale[port][slot] +=
                _CB.faintMarkScaleStep[port][slot];
            if (_CB.faintMarkScale[port][slot] >= 1.0f)
                _CB.faintMarkScale[port][slot] = 1.0f;
            sprite->mScaleX = sprite->mScaleY =
                _CB.faintMarkScale[port][slot];
        } else {
            winSpriteSetDisp(sprite, 0);
        }
    }
}

void menuCBBattleEndSetPokemonHP()
{
    Pokemon *pokemon;
    f32 totalStep = 0.0f;
    for (s32 trainer=0;trainer<4;trainer++) {
        for (s32 slot=0;slot<6;slot++) {
            pokemon = toolentryTaisenGetEntryPokemonPtr(trainer,slot);
            if (pokemon) {
                _CB.hpAfterBattle[trainer][slot] = (u16)pokemonBiosGetHp(pokemon);
                _CB.hpDisplay[trainer][slot] = (u16)pokemonBiosGetMaxHp(pokemon);
                _CB.hpMaximum[trainer][slot] = (u16)pokemonBiosGetMaxHp(pokemon);
                _CB.hpRecoveryStep[trainer][slot] = (_CB.hpMaximum[trainer][slot] - _CB.hpAfterBattle[trainer][slot])/60.0f;
                totalStep += _CB.hpRecoveryStep[trainer][slot];
                _CB.faintMarkScale[trainer][slot] = 0.0f;
                _CB.faintMarkScaleStep[trainer][slot] = 1.0f/15.0f;
            } else {
                _CB.hpMaximum[trainer][slot] = 100.0f;
                _CB.faintMarkScaleStep[trainer][slot] = 0.0f;
                _CB.faintMarkScale[trainer][slot] = 0.0f;
                _CB.hpRecoveryStep[trainer][slot] = 0.0f;
                _CB.hpDisplay[trainer][slot] = 0.0f;
                _CB.hpAfterBattle[trainer][slot] = 0.0f;
            }
        }
    }
    if (totalStep != 0.0f) _CB.mEntry.hpRecoverySound = 0x5D0;
    else _CB.mEntry.hpRecoverySound = 0;
    battleEndHPStartFlag = 30;
    battleEndHPEndFlag = 135;
}
void menuCB_BattleBA_HPBarDispSet(tagSPRITE_WORK *sprite, s32 trainer, s32 slot)
{
    if (menuCBBattleStartGetStatus() != 0 && menuCBPokemonGetDataId(trainer,slot)) {
        winSpriteSetDisp(sprite,1);
        if (battleEndHPStartFlag == 0) {
            _CB.hpDisplay[trainer][slot] -= _CB.hpRecoveryStep[trainer][slot];
            if (_CB.hpDisplay[trainer][slot] < _CB.hpAfterBattle[trainer][slot])
                _CB.hpDisplay[trainer][slot] = _CB.hpAfterBattle[trainer][slot];
        } else {
            if (!pauseIsPause()) battleEndHPStartFlag--;
            if (battleEndHPStartFlag == 0 && _CB.mEntry.hpRecoverySound != 0) menuCB_SE_Play(0x5D0);
        }
        f32 hpMax = _CB.hpMaximum[trainer][slot];
        f32 hp = _CB.hpDisplay[trainer][slot];
        s16 width = 48.0f * ((hpMax - (hpMax-hp))/hpMax);
        if ((20.0f * hpMax)/100.0f >= hp) menuCBSpriteSetData(sprite,menuSpriteBiosGetPtr(battleHPBarTextures[2]));
        else if ((50.0f * hpMax)/100.0f >= hp) menuCBSpriteSetData(sprite,menuSpriteBiosGetPtr(battleHPBarTextures[1]));
        else menuCBSpriteSetData(sprite,menuSpriteBiosGetPtr(battleHPBarTextures[0]));
        sprite->mWidth = width;
    } else winSpriteSetDisp(sprite,0);
}
void menuCB_BattleBA_FacePanelSet(tagSPRITE_WORK *sprite, s32 trainer, s32 slot)
{
    if (menuCBPokemonGetDataId(trainer,slot)) {
        winSpriteSetDisp(sprite,1);
        if (menuCBBattleStartGetStatus() == 0) menuCBSpriteSetData(sprite,menuSpriteBiosGetPtr(battleFacePanelTextures[1]));
        else menuCBSpriteSetData(sprite,menuSpriteBiosGetPtr(battleFacePanelTextures[0]));
    } else winSpriteSetDisp(sprite,0);
}
void menuCB_DispEffect(tagWINDOW_WORK *window)
{
    switch (window->mState) {
    case WINDOW_SEQUENCE_OPEN:
        if (window->mFlag == 0) {
            winSeqSetMenu(window->mMenuID, MENU_CB_EFFECT_OPEN);
            window->mFlag = 1;
        }
        break;
    case WINDOW_SEQUENCE_CLOSE:
        if (window->mFlag == 0) {
            if (_CB.mEntry.skipBattleEffect == 0) {
                winSeqSetMenu(window->mMenuID, MENU_CB_EFFECT_CLOSE);
                window->mFlag = 1;
                spriteClearScissor(window->mLayerID);
            } else {
                window->mFlag = 1;
                menuSetDisp(window->mMenuID,0);
            }
        }
        break;
    }
}
u8 menuCB_BattleBA_PokemonEntryNum()
{
    s32 count[2];
    for (s32 trainer=0;trainer<2;trainer++) {
        count[trainer] = 0;
        for (s32 slot=0;slot<6;slot++) if (menuCBPokemonGetDataId(trainer,slot)) count[trainer]++;
    }
    if (count[0] >= 4 || count[1] >= 4) return 1;
    return 0;
}
void menuCB_PrintXP(tagSPRITE_WORK *sprite, s32 trainer)
{
    u16 item = toolentryTaisenGetBattlePlayerID(trainer);
    menuCBSpriteSetData(sprite,menuSpriteBiosGetPtr(battleXPTextures[item]));
}
}

#include <menuCBBattleStart.h>

extern "C" {

void menuCBBattleStartDispTrainerFaceSub(tagWINDOW_WORK *window,
                                      tagSPRITE_WORK *sprite, s32 trainer)
{
    GStexture *texture;

    u8 alpha = window->mRgba.mColorA;
    GSgfxLayer &layer = *GSgfxLayerFindByID((GSgfxLayerID)window->mLayerID);
    MenuCBBattleFace &face = _menuCBBattleStartWork.face[trainer];
    texture = (GStexture *)face.resource;
    if (texture != 0) {
        layer.mPrimitiveType = GS_GFX_PRIM_TRIANGLE_STRIP;
        layer.setRenderStateAndSelect(GSgfxVFBuildTemp(0, 3, 0, 0, 1, 5, 1, 1, 4));
        layer.texSelect(0, texture);
        layer.beginSurface(4);
        f32 zero = 0.0f, one = 1.0f;
        s16 x, y;
        GXWGFifo.u16 = 0;
        GXWGFifo.u16 = 0;
        GXWGFifo.u8 = 0xFF;
        GXWGFifo.u8 = 0xFF;
        GXWGFifo.u8 = 0xFF;
        GXWGFifo.u8 = alpha;
        GXWGFifo.f32 = zero;
        GXWGFifo.f32 = zero;
        x = sprite->mWidth;
        GXWGFifo.s16 = x;
        GXWGFifo.u16 = 0;
        GXWGFifo.u8 = 0xFF;
        GXWGFifo.u8 = 0xFF;
        GXWGFifo.u8 = 0xFF;
        GXWGFifo.u8 = alpha;
        GXWGFifo.f32 = one;
        GXWGFifo.f32 = zero;
        y = sprite->mHeight;
        GXWGFifo.u16 = 0;
        GXWGFifo.s16 = y;
        GXWGFifo.u8 = 0xFF;
        GXWGFifo.u8 = 0xFF;
        GXWGFifo.u8 = 0xFF;
        GXWGFifo.u8 = alpha;
        GXWGFifo.f32 = zero;
        GXWGFifo.f32 = one;
        y = sprite->mHeight;
        x = sprite->mWidth;
        GXWGFifo.s16 = x;
        GXWGFifo.s16 = y;
        GXWGFifo.u8 = 0xFF;
        GXWGFifo.u8 = 0xFF;
        GXWGFifo.u8 = 0xFF;
        GXWGFifo.u8 = alpha;
        GXWGFifo.f32 = one;
        GXWGFifo.f32 = one;
        layer.endSurface();
    }
}

void menuCBPokemonMaruWaku_ErrorSet(tagSPRITE_WORK *sprite, long slot)
{
    if (menuCBEntrySlotConditionGet(slot, MENU_CB_ENTRY_CONDITION_ANY) == 0) {
        winSpriteSetDisp(sprite, false);
        return;
    }

    if (menuCBPokemonGetDataId(_CB.mEntry.entryNo, slot) != 0) {
        sprite->mRgba.mRed = 191;
        sprite->mRgba.mGreen = 0;
        sprite->mRgba.mBlue = 0;
        winSpriteSetDisp(sprite, true);
    } else if (menuCBPokemonGetDataId_NULL(_CB.mEntry.entryNo, slot) != 0) {
        sprite->mRgba.mRed = 191;
        sprite->mRgba.mGreen = 0;
        sprite->mRgba.mBlue = 0;
        winSpriteSetDisp(sprite, true);
    } else {
        winSpriteSetDisp(sprite, false);
    }
}

void menuCBPokemonItem_ErrorSet(tagSPRITE_WORK *sprite, long slot)
{
    if (menuCBPokemonGetItemDataId(_CB.mEntry.entryNo, slot) != 0) {
        s32 error = menuCBEntrySlotConditionGet(slot, MENU_CB_ENTRY_HELD_ITEM_NOT_ALLOWED);
        error += menuCBEntrySlotConditionGet(slot, MENU_CB_ENTRY_PROHIBITED_ITEM);
        error += menuCBEntrySlotConditionGet(slot, MENU_CB_ENTRY_DUPLICATE_HELD_ITEM);
        error += menuCBEntrySlotConditionGet(slot, MENU_CB_ENTRY_ILLEGAL_HELD_ITEM);
        if (error != 0) {
            sprite->mRgba.mRed = 191;
            sprite->mRgba.mGreen = 0;
            sprite->mRgba.mBlue = 0;
        }
        winSpriteSetDisp(sprite, true);
    } else {
        winSpriteSetDisp(sprite, false);
    }
}

}

u8 _menuCBPokemon_ErrorDispSet(long slot)
{
    if (menuCBPokemonGetDataId(_CB.mEntry.entryNo, slot) == 0) {
        return menuCBPokemonGetDataId_NULL(_CB.mEntry.entryNo, slot) != 0;
    }
    return true;
}

extern "C" {

u8 menuCBPokemon_ErrorDispSet(tagSPRITE_WORK *sprite, long slot)
{
    if (menuCBPokemonGetDataId(_CB.mEntry.entryNo, slot) != 0) {
        winSpriteSetDisp(sprite, true);
    } else if (menuCBPokemonGetDataId_NULL(_CB.mEntry.entryNo, slot) != 0) {
        winSpriteSetDisp(sprite, true);
        return true;
    } else {
        winSpriteSetDisp(sprite, false);
        return false;
    }
    return true;
}

bool toolBattle_tunaideMenu02menuTempBuffGet(u32 mask)
{
    return (_CB.mEntry.mTunaide02TempBuff & mask) != 0;
}

void toolBattle_tunaideMenu02menuTempBuffSet(u32 mask)
{
    if ((_CB.mEntry.mTunaide02TempBuff & mask) != 0) {
        return;
    }
    _CB.mEntry.mTunaide02TempBuff |= mask;
}
}

extern u32 err_msgID[14];
extern u32 err_msgID2[14];

static const u32 menuCBTextWhite = (255u << 24) | (255u << 16) | (255u << 8);

void menuCBPokemon_ErrorListDisp(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite,
                                 long slot, long column)
{
    s32 i;

    for (i = 0; i < 14; i++) {
        err_msgID[i] = 0;
        err_msgID2[i] = 0;
    }

    _CB.mEntry.error01LastItem = 0;

    if (_CB.entryFlags[_CB.mEntry.entryNo][slot].legendPokemon) {
        err_msgID[_CB.mEntry.error01LastItem] = MSG_CB_PARTY_CHECK_PROHIBITED_SPECIES;
        err_msgID2[_CB.mEntry.error01LastItem] = MSG_CB_ENTRY_POKEMON_INELIGIBLE;
        _CB.mEntry.error01LastItem++;
    }
    if (_CB.entryFlags[_CB.mEntry.entryNo][slot].duplicateSpecies) {
        err_msgID[_CB.mEntry.error01LastItem] = MSG_CB_PARTY_CHECK_DUPLICATE_SPECIES;
        err_msgID2[_CB.mEntry.error01LastItem] = MSG_CB_ENTRY_NO_DUPLICATE_SPECIES;
        _CB.mEntry.error01LastItem++;
    }
    if (_CB.entryFlags[_CB.mEntry.entryNo][slot].levelBelowMinimum ||
        _CB.entryFlags[_CB.mEntry.entryNo][slot].levelAboveMaximum) {
        err_msgID[_CB.mEntry.error01LastItem] = MSG_CB_PARTY_CHECK_LEVEL_OUT_OF_RANGE;
        err_msgID2[_CB.mEntry.error01LastItem] = MSG_CB_ENTRY_LEVEL_INELIGIBLE;
        _CB.mEntry.error01LastItem++;
    }
    if (_CB.entryFlags[_CB.mEntry.entryNo][slot].shadowPokemon) {
        err_msgID[_CB.mEntry.error01LastItem] = MSG_CB_PARTY_CHECK_SHADOW_POKEMON;
        err_msgID2[_CB.mEntry.error01LastItem] = MSG_CB_ENTRY_NO_SHADOW_POKEMON;
        _CB.mEntry.error01LastItem++;
    }
    if (_CB.entryFlags[_CB.mEntry.entryNo][slot].eggOrInvalidPokemon) {
        err_msgID[_CB.mEntry.error01LastItem] = MSG_CB_PARTY_CHECK_EGG;
        err_msgID2[_CB.mEntry.error01LastItem] = MSG_CB_ENTRY_NO_EGGS;
        _CB.mEntry.error01LastItem++;
    }
    if (_CB.entryFlags[_CB.mEntry.entryNo][slot].invalidMove) {
        err_msgID[_CB.mEntry.error01LastItem] = MSG_CB_PARTY_CHECK_UNKNOWN_MOVE;
        err_msgID2[_CB.mEntry.error01LastItem] = MSG_CB_ENTRY_POKEMON_DISQUALIFIED;
        _CB.mEntry.error01LastItem++;
    }
    if (_CB.entryFlags[_CB.mEntry.entryNo][slot].illegalPokemon ||
        _CB.entryFlags[_CB.mEntry.entryNo][slot].invalidPokemon) {
        err_msgID[_CB.mEntry.error01LastItem] = MSG_CB_PARTY_CHECK_INVALID_POKEMON;
        err_msgID2[_CB.mEntry.error01LastItem] = MSG_CB_ENTRY_NO_ILLEGAL_POKEMON;
        _CB.mEntry.error01LastItem++;
    }
    if (_CB.entryFlags[_CB.mEntry.entryNo][slot].heldItemForbidden) {
        err_msgID[_CB.mEntry.error01LastItem] = MSG_CB_PARTY_CHECK_HELD_ITEM_NOT_ALLOWED;
        err_msgID2[_CB.mEntry.error01LastItem] = MSG_CB_ENTRY_NO_HELD_ITEMS;
        _CB.mEntry.error01LastItem++;
    }
    if (_CB.entryFlags[_CB.mEntry.entryNo][slot].heldItemRestricted) {
        err_msgID[_CB.mEntry.error01LastItem] = MSG_CB_PARTY_CHECK_PROHIBITED_HELD_ITEM;
        err_msgID2[_CB.mEntry.error01LastItem] = MSG_CB_ENTRY_PROHIBITED_ITEM;
        _CB.mEntry.error01LastItem++;
    }
    if (_CB.entryFlags[_CB.mEntry.entryNo][slot].duplicateHeldItem) {
        err_msgID[_CB.mEntry.error01LastItem] = MSG_CB_PARTY_CHECK_DUPLICATE_HELD_ITEM;
        err_msgID2[_CB.mEntry.error01LastItem] = MSG_CB_ENTRY_NO_DUPLICATE_ITEMS;
        _CB.mEntry.error01LastItem++;
    }
    if (_CB.entryFlags[_CB.mEntry.entryNo][slot].invalidHeldItem) {
        err_msgID[_CB.mEntry.error01LastItem] = MSG_CB_PARTY_CHECK_ILLEGAL_HELD_ITEM;
        err_msgID2[_CB.mEntry.error01LastItem] = MSG_CB_ENTRY_NO_ILLEGAL_ITEMS;
        _CB.mEntry.error01LastItem++;
    }
    if (_CB.entryFlags[_CB.mEntry.entryNo][slot].partyLevelSumExceeded) {
        err_msgID[_CB.mEntry.error01LastItem] = MSG_CB_PARTY_CHECK_LEVEL_SUM_TOO_HIGH;
        err_msgID2[_CB.mEntry.error01LastItem] = MSG_CB_ENTRY_OVER_TOTAL_LEVEL_LIMIT;
        _CB.mEntry.error01LastItem++;
    }
    if (_CB.entryFlags[_CB.mEntry.entryNo][slot].insufficientPokemon) {
        err_msgID[_CB.mEntry.error01LastItem] = MSG_CB_PARTY_CHECK_INCORRECT_ENTRY_COUNT;
        err_msgID2[_CB.mEntry.error01LastItem] = MSG_CB_ENTRY_INCORRECT_PARTY_COUNT;
        _CB.mEntry.error01LastItem++;
    }

    err_msgID[_CB.mEntry.error01LastItem] = MSG_CB_CANCEL;
    err_msgID2[_CB.mEntry.error01LastItem] = 0;

    switch (column) {
    case 0:
        slot = 0;
        break;
    case 1:
        slot = 7;
        break;
    }

    sprite->mMsgID = err_msgID[slot];

    if (err_msgID[slot + 1] != 0) {
        GSmsgPrint2(window->mLayerID, 0, 32,
                    window->mRgba.mColorA | menuCBTextWhite, err_msgID[slot + 1]);
    }
    if (err_msgID[slot + 2] != 0) {
        GSmsgPrint2(window->mLayerID, 0, 64,
                    window->mRgba.mColorA | menuCBTextWhite, err_msgID[slot + 2]);
    }
    if (err_msgID[slot + 3] != 0) {
        GSmsgPrint2(window->mLayerID, 0, 96,
                    window->mRgba.mColorA | menuCBTextWhite, err_msgID[slot + 3]);
    }
    if (err_msgID[slot + 4] != 0) {
        GSmsgPrint2(window->mLayerID, 0, 128,
                    window->mRgba.mColorA | menuCBTextWhite, err_msgID[slot + 4]);
    }
    if (err_msgID[slot + 5] != 0) {
        GSmsgPrint2(window->mLayerID, 0, 160,
                    window->mRgba.mColorA | menuCBTextWhite, err_msgID[slot + 5]);
    }
    if (err_msgID[slot + 6] != 0) {
        GSmsgPrint2(window->mLayerID, 0, 192,
                    window->mRgba.mColorA | menuCBTextWhite, err_msgID[slot + 6]);
    }
}

void menuCBEntrySlotFlagsClear(s32 entry, s32 slot)
{
    MenuCBEntrySlotFlags *flags = &_CB.entryFlags[entry][slot];
    flags->all = 0;
}

u8 menuCBEntrySlotConditionGet(s32 slot, MenuCBEntryCondition condition)
{
    switch (condition) {
    case MENU_CB_ENTRY_LEGEND_POKEMON:
        return _CB.entryFlags[_CB.mEntry.entryNo][slot].legendPokemon != 0;
    case MENU_CB_ENTRY_DUPLICATE_SPECIES:
        return _CB.entryFlags[_CB.mEntry.entryNo][slot].duplicateSpecies != 0;
    case MENU_CB_ENTRY_LEVEL_BELOW_MINIMUM:
        return _CB.entryFlags[_CB.mEntry.entryNo][slot].levelBelowMinimum != 0;
    case MENU_CB_ENTRY_LEVEL_ABOVE_MAXIMUM:
        return _CB.entryFlags[_CB.mEntry.entryNo][slot].levelAboveMaximum != 0;
    case MENU_CB_ENTRY_SHADOW_POKEMON:
        return _CB.entryFlags[_CB.mEntry.entryNo][slot].shadowPokemon != 0;
    case MENU_CB_ENTRY_EGG_OR_INVALID_POKEMON:
        return _CB.entryFlags[_CB.mEntry.entryNo][slot].eggOrInvalidPokemon != 0;
    case MENU_CB_ENTRY_INVALID_MOVE:
        return _CB.entryFlags[_CB.mEntry.entryNo][slot].invalidMove != 0;
    case MENU_CB_ENTRY_ILLEGAL_POKEMON:
        return _CB.entryFlags[_CB.mEntry.entryNo][slot].illegalPokemon != 0;
    case MENU_CB_ENTRY_HELD_ITEM_NOT_ALLOWED:
        return _CB.entryFlags[_CB.mEntry.entryNo][slot].heldItemForbidden != 0;
    case MENU_CB_ENTRY_PROHIBITED_ITEM:
        return _CB.entryFlags[_CB.mEntry.entryNo][slot].heldItemRestricted != 0;
    case MENU_CB_ENTRY_DUPLICATE_HELD_ITEM:
        return _CB.entryFlags[_CB.mEntry.entryNo][slot].duplicateHeldItem != 0;
    case MENU_CB_ENTRY_ILLEGAL_HELD_ITEM:
        return _CB.entryFlags[_CB.mEntry.entryNo][slot].invalidHeldItem != 0;
    case MENU_CB_ENTRY_PARTY_LEVEL_SUM_EXCEEDED:
        return _CB.entryFlags[_CB.mEntry.entryNo][slot].partyLevelSumExceeded != 0;
    case MENU_CB_ENTRY_INSUFFICIENT_POKEMON:
        return _CB.entryFlags[_CB.mEntry.entryNo][slot].insufficientPokemon != 0;
    case MENU_CB_ENTRY_INVALID_POKEMON:
        return _CB.entryFlags[_CB.mEntry.entryNo][slot].invalidPokemon != 0;
    case MENU_CB_ENTRY_CONDITION_ANY: {
        MenuCBEntrySlotFlags *flags = &_CB.entryFlags[_CB.mEntry.entryNo][slot];
        return flags->all != 0;
    }
    default:
        return 1;
    }
}

void menuCB_ShowPartyErrors(Hero *hero, s32 entry)
{
    _CB.mEntry.entryNo = (s8)entry;
    menuCBPokemonEntryPokemonFaceFree();
    menuCBBattleStartSetStatus(0);

    heroBiosCopy(&_CB.mHeroBackup, &_CB.mTrainer[entry].mBattleHero);
    heroBiosCopy(&_CB.mTrainer[entry].mBattleHero, hero);
    menuCBPokemonEntryLoadTex();
    menuCBpokemonFaceReadWait();

    _CB.mMenuResult.error00Confirmed = 0;
    _CB.mVersus.error00Cursor = 0;
    _menuCB_ErrorTAMAGOCheck();

    _CB.mEntry.error00LastCursor = 5;
    if (!_menuCBPokemon_ErrorDispSet(5)) {
        _CB.mEntry.error00LastCursor = 4;
    }
    if (!_menuCBPokemon_ErrorDispSet(4)) {
        _CB.mEntry.error00LastCursor = 3;
    }
    if (!_menuCBPokemon_ErrorDispSet(3)) {
        _CB.mEntry.error00LastCursor = 2;
    }
    if (!_menuCBPokemon_ErrorDispSet(2)) {
        _CB.mEntry.error00LastCursor = 1;
    }
    if (!_menuCBPokemon_ErrorDispSet(1)) {
        _CB.mEntry.error00LastCursor = 0;
    }
    if (!_menuCBPokemon_ErrorDispSet(0)) {
        _CB.mEntry.error00LastCursor = -1;
    }

    menuCB_SE_Play(CB_SOUND_MENU_TRANSITION);

    while (true) {
        menuOpen(MENU_ID_TOOL_ERROR00, 1);
        if (_CB.mVersus.error00Cursor == 6 || _CB.mMenuResult.error00Confirmed == 1) {
            break;
        }

        _CB.mMenuResult.error01Confirmed = 0;
        _CB.mVersus.error01SelectedItem = 0;

        while (true) {
            s32 active = windowGetActiveID();
            menuOpenCustom(MENU_ID_TOOL_ERROR01, active, &_CB.mVersus.error01SelectedItem, 0, 1, 0);
            if (_CB.mVersus.error01SelectedItem == _CB.mEntry.error01LastItem ||
                _CB.mMenuResult.error01Confirmed == 1) {
                break;
            }
            _menuCB_errorMsgDisp(err_msgID2[_CB.mVersus.error01SelectedItem]);
        }

        menuCloseCustom(MENU_ID_TOOL_ERROR01, 0, 1);
    }

    menuCB_SE_Play(CB_SOUND_MENU_CLOSE);
    menuCloseCustom(MENU_ID_TOOL_ERROR00, 0, 1);
    menuCBPokemonEntryPokemonFaceFree();
    heroBiosCopy(&_CB.mTrainer[entry].mBattleHero, &_CB.mHeroBackup);
}

extern "C" {

void menuCBtrainerFaceReadWait(void)
{
    while (true) {
        if (_menuCBBattleStartWork.faceIndex == _menuCBBattleStartWork.faceNum) {
            break;
        }
        GSthreadSwitch();
    }
}

void menuCBpokemonFaceReadWait(void)
{
    while (true) {
        if (menuCBPokemonEntryGetReadFlag() != 0) {
            break;
        }
        GSthreadSwitch();
    }
}

void menuCBBattleHeroNameDraw(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite, s32 trainer)
{
    Hero *hero = &_CB.mTrainer[trainer].mBattleHero;

    switch (pokecoloGetCountryCode()) {
    case POKECOLO_COUNTRY_CODE_JAPAN:
        _drawStrings(window, heroBiosGetNamePtr(hero), 0, 0,
                     menuCBRegionMsgID(MSG_PRINT_TEXT));
        break;
    case POKECOLO_COUNTRY_CODE_USA:
    case POKECOLO_COUNTRY_CODE_EUROPE:
        menuCBDrawStringCenter(window, sprite, heroBiosGetNamePtr(hero), 0, 0,
                               menuCBRegionMsgID(MSG_PRINT_TEXT));
        break;
    }
}

void toobattle_drawHeroNames(tagWINDOW_WORK *window, s32 trainer)
{
    _drawStrings(window, heroBiosGetNamePtr(&_CB.mTrainer[trainer].mBattleHero), 0, 0,
                 menuCBRegionMsgID(MSG_FIGHT_STATUS_TEXT));
}

void toobattle_drawHeroName(tagWINDOW_WORK *window, s32 trainer)
{
    _drawStrings(window, heroBiosGetNamePtr(&_CB.mTrainerImmediately[trainer].mBattleHero), 0, 0,
                 menuCBRegionMsgID(MSG_PRINT_TEXT));
}

void toolbattle_drawHeroID(tagWINDOW_WORK *window, s32 trainer)
{
    char buffer[128];
    u16 text[128];
    u32 trainerID = (u16)heroBiosGetRnd(&_CB.mTrainerImmediately[trainer].mBattleHero);
    u8 digits[5];
    s32 i;

    for (i = 0; i < 5; i++) {
        digits[i] = trainerID % 10;
        trainerID /= 10;
    }

    sprintf(buffer, "%1d%1d%1d%1d%1d", digits[4], digits[3], digits[2], digits[1], digits[0]);
    GScharMakeFromSJIS(text, buffer);
    _drawStrings(window, text, 0, 0, MSG_TRAINER_ID_TEXT);
}

ToolBattleTrainerFaceIndex toolbattle_trainerFace(s32 trainer)
{
    _MENUCBTRAINER *trainerData = menuCBBios_GetTrainerOrgImmediately(trainer);

    switch (menuCBTrainerBios_GetHomePlace(trainerData)) {
    case HERO_HOME_PLACE_GAMECUBE:
        return TOOLBATTLE_FACE_GAMECUBE;
    case HERO_HOME_PLACE_SAPPHIRE_RUBY:
        switch (heroBiosGetSexDataId(&trainerData->mBattleHero)) {
        case POKEMON_SEX_MALE:
            return TOOLBATTLE_FACE_SAPPHIRE_RUBY_MALE;
        case POKEMON_SEX_FEMALE:
            return TOOLBATTLE_FACE_SAPPHIRE_RUBY_FEMALE;
        case POKEMON_SEX_NONE:
            break;
        }
        break;
    case HERO_HOME_PLACE_EMERALD_FIRERED:
        switch (heroBiosGetSexDataId(&trainerData->mBattleHero)) {
        case POKEMON_SEX_MALE:
            return TOOLBATTLE_FACE_EMERALD_FIRERED_MALE;
        case POKEMON_SEX_FEMALE:
            return TOOLBATTLE_FACE_EMERALD_FIRERED_FEMALE;
        case POKEMON_SEX_NONE:
            break;
        }
        break;
    case HERO_HOME_PLACE_LEAFGREEN:
        switch (heroBiosGetSexDataId(&trainerData->mBattleHero)) {
        case POKEMON_SEX_MALE:
            return TOOLBATTLE_FACE_LEAFGREEN_MALE;
        case POKEMON_SEX_FEMALE:
            return TOOLBATTLE_FACE_LEAFGREEN_FEMALE;
        case POKEMON_SEX_NONE:
            break;
        }
        break;
    }
    return TOOLBATTLE_FACE_SAPPHIRE_RUBY_MALE;
}

u8 menuCBPokemonGetDataId_NULL(s32 port, s32 slot)
{
    Pokemon *pokemon;

    if (menuCBBattleStartGetStatus() == MENU_CB_BATTLE_START_PARTY) {
        pokemon = toolentryTaisenGetPokemonPtr(port, slot);
    } else {
        if (toolentryTaisenGetEntryPokemonNum(port) <= slot) {
            pokemon = 0;
        } else {
            pokemon = toolentryTaisenGetEntryPokemonPtr(port, slot);
        }
    }
    if (pokemon != 0) {
        return pokemonGetStatus(pokemon, 0, POKEMON_STATUS_SPECIES, 0) != 0;
    }
    return 0;
}

u8 menuCBPokemonGetDataId(s32 port, s32 slot)
{
    Pokemon *pokemon;

    if (menuCBBattleStartGetStatus() == MENU_CB_BATTLE_START_PARTY) {
        pokemon = toolentryTaisenGetPokemonPtr(port, slot);
    } else {
        if (toolentryTaisenGetEntryPokemonNum(port) <= slot) {
            pokemon = 0;
        } else {
            pokemon = toolentryTaisenGetEntryPokemonPtr(port, slot);
        }
    }
    if (pokemon != 0) {
        return pokemonCheckValid(pokemon) != 0;
    }
    return 0;
}

bool menuCBPokemonGetItemDataId(s32 port, s32 slot)
{
    return pokemonGetSoubiItemDataId(toolentryTaisenGetPokemonPtr(port, slot)) != 0;
}

}
