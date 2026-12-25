#include <types.h>
#include <menuIds.h>
#include <menuGBA.h>
#include <gbaAgb.h>
#include <gbaCommand.h>
#include <gbaPokemon.h>
#include <menu.h>
#include <menuCBBios.h>
#include <menuCBCommon.h>
#include <menuCBRule.h>
#include <menuCB_Sub1.h>
#include <winSprite.h>
#include <winMsg.h>
#include <gamedata.h>
#include <savedata.h>
#include <pokecolo.h>
#include <msgctrl.h>
#include <messageIds.h>
#include <GSinput.h>
#include <GSsndPlayback.h>
#include <soundIds.h>
#include <GSthread.h>
#include <GSgfx.h>
#include <hero.h>
#include <heroBios.h>

enum _GBA_WAIT_FLAG {
    GBA_WAIT_MESSAGE = 1,
    GBA_WAIT_CANCEL = 2,
    GBA_WAIT_MESSAGE_CANCEL = 3,
    GBA_WAIT_INSERT = 4,
    GBA_WAIT_CANCEL_INSERT = 6,
    GBA_WAIT_ALL = 7
};

enum _GBA_HEADER_FLAG {
    GBA_HEADER_PARTY_VALID = 1 << 0,
    GBA_HEADER_RECEIVED = 1 << 1,
    GBA_HEADER_READY_FRLG = 1 << 3,
    GBA_HEADER_READY_RS = 1 << 14
};

#define GBA_HEADER_LANGUAGE(h) (((h) >> 4) & 0xF)
#define GBA_HEADER_ERROR(h) (((h) >> 8) & 0x3)
#define GBA_HEADER_ROM_VER(h) (((h) >> 10) & 0xF)

enum _GBA_MULTIBOOT_LANGUAGE {
    GBA_MULTIBOOT_JAPANESE,
    GBA_MULTIBOOT_ENGLISH,
    GBA_MULTIBOOT_FRENCH,
    GBA_MULTIBOOT_GERMAN,
    GBA_MULTIBOOT_ITALIAN,
    GBA_MULTIBOOT_SPANISH,
    GBA_MULTIBOOT_LANGUAGE_COUNT
};

enum _GBA_MULTIBOOT_PROGRAM {
    GBA_MULTIBOOT_BATTLE,
    GBA_MULTIBOOT_TRADE,
    GBA_MULTIBOOT_PROGRAM_COUNT
};

static const f32 GBAC_MESSAGE_WAIT = 1.0f;
static const long GBAC_CONNECT_WAIT = 300;
static const long GBAC_DISCONNECT_WAIT = 15;

u8 _mainFlow(_MENU_GBAC_TYPE type, unsigned long flags, Hero **heroes);
u8 _check_langarea(u8 language);
_GBA_Connect_WORK *_open_menu(_MENU_GBAC_TYPE type, unsigned long flags, long start);
u8 _poweroff(_GBA_Connect_WORK *work, _GBA_PHASE phase);
u8 _error(_GBA_Connect_WORK *work, unsigned long msg, _GBA_PHASE phase);
u8 _showDisconnected(_GBA_Connect_WORK *work);
u8 _checkDisconnect(_GBA_Connect_WORK *work);
long _waitComplete(_GBA_Connect_WORK *work);
u8 _waitAction(_GBA_Connect_WORK *work, _GBA_WAIT_FLAG flag);
void _menuWait(f32 seconds);
void _message_type2(unsigned long msg, long port);
void _message(unsigned long msg, long port);
u8 _get_langarea(void);

const _GBA_PHASE _initial_phase[4][4] = {
    { GBA_PHASE_SAVE_LOAD, GBA_PHASE_WAIT, GBA_PHASE_NONE, GBA_PHASE_NONE },
    { GBA_PHASE_SAVE_LOAD, GBA_PHASE_WAIT, GBA_PHASE_WAIT, GBA_PHASE_NONE },
    { GBA_PHASE_SAVE_LOAD, GBA_PHASE_WAIT, GBA_PHASE_WAIT, GBA_PHASE_WAIT },
    { GBA_PHASE_WAIT, GBA_PHASE_WAIT, GBA_PHASE_WAIT, GBA_PHASE_WAIT },
};

const char *_jb_files_lang[GBA_MULTIBOOT_LANGUAGE_COUNT][GBA_MULTIBOOT_PROGRAM_COUNT] = {
    { "maxbtl.bin", "maxcng.bin" },
    { "maxbtl_english.bin", "maxcng_english.bin" },
    { "maxbtl_france.bin", "maxcng_france.bin" },
    { "maxbtl_germany.bin", "maxcng_germany.bin" },
    { "maxbtl_italy.bin", "maxcng_italy.bin" },
    { "maxbtl_spain.bin", "maxcng_spain.bin" },
};

_GBA_Connect_WORK gbaConectGBA_Connect_WORK;

u8 _menu_ports[4] = { 1, 2, 4, 8 };
s8 chans[4] = { 1, 2, 3, 0 };
u16 _entries[4] = { 1, 2, 3, 0 };
const char *_jb_files[GBA_MULTIBOOT_PROGRAM_COUNT] = { "maxbtl.bin", "maxcng.bin" };
u16 _rom_ver[4] = { 0, 0, 0, 0 };

s8 _disconnect_shown;

extern "C" u16 menuGBACGetRomVer(u16 entry)
{
    if (entry > 3) {
        return 0;
    }
    return _rom_ver[entry];
}

extern "C" void menuGBACSetRomVer(unsigned short version, unsigned short entry)
{
    switch (entry) {
    case 0:
    case 1:
    case 2:
    case 3:
        _rom_ver[entry] = version;
        break;
    default:
        _rom_ver[0] = _rom_ver[1] = _rom_ver[2] = _rom_ver[3] = 0;
        break;
    }

    if (entry == GBA_ROM_ENTRY_ALL) {
        gbaCommandSetKeyState(1, GBA_KEY_COMMAND_NONE);
        gbaCommandSetKeyState(2, GBA_KEY_COMMAND_NONE);
        gbaCommandSetKeyState(3, GBA_KEY_COMMAND_NONE);
        gbaCommandSetKeyState(4, GBA_KEY_COMMAND_NONE);
    }
}

extern "C" long openMenuGBA(long menu, long mode, Hero **heroes)
{
    u8 enablePort;
    u8 result;
    long chan;

    enablePort = menuSetEnablePort(1);
    AGB_FileBuffAlloc();
    result = _mainFlow((_MENU_GBAC_TYPE)menu, mode, heroes);
    winMsgClose(0);

    if (menuIsCheck(MENU_ID_GBA_CONNECT)) {
        menuCB_MessageDispOff();
        menuCB_SE_Play(SOUND_SE_MENU_CLOSE);
        menuCloseCustom(MENU_ID_GBA_CONNECT, 0, true);
    }

    menuSetEnablePort(enablePort);
    for (chan = 0; chan < 3; chan++) {
        AGB_Terminate(chan);
    }
    AGB_FileBuffFree();

    return result ? 0 : -1;
}

u8 _mainFlow(_MENU_GBAC_TYPE type, unsigned long flags, Hero **heroes)
{
    Hero hero;
    unsigned long header;
    long i;
    _GBA_MULTIBOOT_PROGRAM program;
    u8 uploaded;
    _GBA_Connect_WORK *work;
    Hero *save;
    s8 port;
    Hero *party;
    s8 *chan;
    long j;
    long status;
    u8 ok;

    program = GBA_MULTIBOOT_BATTLE;
    uploaded = FALSE;
    AGB_Terminate_init();

    if ((flags & MENU_GBAC_FLAG_CHANGE) == MENU_GBAC_FLAG_CHANGE) {
        program = GBA_MULTIBOOT_TRADE;
    }
    if ((flags & MENU_GBAC_FLAG_BATTLE) == MENU_GBAC_FLAG_BATTLE) {
        program = GBA_MULTIBOOT_BATTLE;
    }

    switch (pokecoloGetCountryCode()) {
    case POKECOLO_COUNTRY_CODE_JAPAN:
        while (!AGB_Prepare(_jb_files[program])) {
            GSthreadSwitch();
        }
        break;
    case POKECOLO_COUNTRY_CODE_USA:
        while (!AGB_Prepare(_jb_files_lang[GBA_MULTIBOOT_ENGLISH][program])) {
            GSthreadSwitch();
        }
        break;
    }

    work = _open_menu(type, flags, 0);

    if ((flags & MENU_GBAC_FLAG_LOAD_SAVE) && (type == MENU_GBAC_TYPE_1GBA || type == MENU_GBAC_TYPE_3GBA)) {
        save = (Hero *)savedataGetStatus(NULL, SAVE_DATA_HERO);
        work->mPort = 0;
        work->mPhase[0] = GBA_PHASE_SAVE_LOAD;

        if (flags & MENU_GBAC_FLAG_BATTLE) {
            _message(MSG_CB_GBA_LOAD_SAVE, 0);
            _menuWait(GBAC_MESSAGE_WAIT);
            if (!menuCBRule_CheckHero(save)) {
                menuCBEntrySlotConditionsBuildAll(save, 0);
                menuCB_MessageDispOff();
                menuCB_SE_Play(SOUND_SE_MENU_CLOSE);
                menuCloseCustom(MENU_ID_GBA_CONNECT, 0, true);
                menuCB_ShowPartyErrors(save, 0);
                return FALSE;
            }
        }

        if (heroes != NULL && heroes[0] != NULL) {
            heroBiosCopy(heroes[0], save);
        }
        work->mPhase[0] = GBA_PHASE_SAVE_COMPLETE;
    }

    menuGBACSetRomVer(GBA_ROM_VERSION_UNKNOWN, GBA_ROM_ENTRY_ALL);

    chan = chans;
    for (i = 0; i < sizeof(chans) / sizeof(chans[0]); i++) {
        port = *chan;
        work->mPort = port;

        if (heroes != NULL && heroes[port] != NULL) {
            party = heroes[port];
        } else {
            party = &hero;
        }

        if (port == 0) {
            if (work->mSlot[0] = GBA_SLOT_SAVE_GBA) {
                work->mSlot[0] = GBA_SLOT_GBA_HOST;
                work->mIconPosReset[0] = 1;
            }
        }

        while (true) {
            menuSetEnablePort(menuGetEnablePort() & ~_menu_ports[port]);

            if (work->mResult != GBA_CONNECT_RESULT_INSERTED) {
                work->mPhase[port] = GBA_PHASE_CONNECT;
                _message(MSG_CB_GBA_CONNECT, port);
                if (!_waitAction(work, GBA_WAIT_CANCEL_INSERT)) {
                    return _poweroff(work, GBA_PHASE_ERROR);
                }
            }

            _message(MSG_CB_GBA_UPLOAD, port);
            work->mPhase[port] = GBA_PHASE_UPLOAD;
            _CB.mEntry.gbaConnectPort = port;
            _CB.mEntry.gbaConnectMode = GBA_CONNECT_MODE_PORT_SETUP;

            if (!uploaded) {
                if (_waitComplete(work) == AGB_STATUS_TERMINATED) {
                    return _poweroff(work, GBA_PHASE_ERROR);
                }
                uploaded = TRUE;
            }

            AGB_Upload(port, AGB_UPLOAD_MODE_POKEMON);
            switch (_waitComplete(work)) {
            case AGB_STATUS_COMPLETE:
                break;
            case AGB_STATUS_TERMINATED:
                return _poweroff(work, GBA_PHASE_ERROR);
            case AGB_STATUS_NO_ANSWER:
            default:
                if (_error(work, MSG_CB_GBA_UPLOAD_ERROR, GBA_PHASE_ERROR)) {
                    continue;
                }
                return FALSE;
            }

            work->mPhase[port] = GBA_PHASE_TRANSFER;
            for (j = 0; j < GBAC_CONNECT_WAIT; j++) {
                if (gbaCommandIsConnected(port + 1)) {
                    menuSetEnablePort(menuGetEnablePort() | _menu_ports[port]);
                    break;
                }
                GSthreadSwitch();
            }

            if (!(flags & MENU_GBAC_FLAG_NO_CONNECT_MSG)) {
                _message(MSG_CB_GBA_CONNECTED, port);
                _menuWait(GBAC_MESSAGE_WAIT);
            }

            heroInit(party);
            header = 0;
            AGB_GetPokemon(port, party, &header);
            status = _waitComplete(work);
            switch (status) {
            case AGB_STATUS_TERMINATED:
                return _poweroff(work, GBA_PHASE_ERROR);
            }

            menuGBACSetRomVer(GBA_HEADER_ROM_VER(header), _entries[i]);

            if (GBA_HEADER_ERROR(header)) {
                if (_error(work, MSG_CB_GBA_TRANSFER_ERROR, GBA_PHASE_ERROR)) {
                    continue;
                }
                return FALSE;
            }
            if (!_check_langarea(GBA_HEADER_LANGUAGE(header))) {
                if (_error(work, MSG_CB_GBA_LANGUAGE_ERROR, GBA_PHASE_ERROR)) {
                    continue;
                }
                return FALSE;
            }
            switch (status) {
            case AGB_STATUS_COMPLETE:
                if (header & GBA_HEADER_RECEIVED) {
                    break;
                }
            default:
                if (_error(work, MSG_CB_GBA_TRANSFER_ERROR, GBA_PHASE_ERROR)) {
                    continue;
                }
                return FALSE;
            }

            if (flags & MENU_GBAC_FLAG_CHANGE) {
                ok = TRUE;
                switch (GBA_HEADER_ROM_VER(header)) {
                case GBA_ROM_VERSION_RUBY:
                case GBA_ROM_VERSION_SAPPHIRE:
                    if (!(header & GBA_HEADER_READY_RS)) {
                        ok = FALSE;
                    }
                    if (!ok) {
                        if (_error(work, MSG_CB_GBA_VERSION_ERROR_RS, GBA_PHASE_ERROR)) {
                            continue;
                        }
                        return FALSE;
                    }
                    break;
                case GBA_ROM_VERSION_FIRE_RED:
                case GBA_ROM_VERSION_LEAF_GREEN:
                    if (!(header & GBA_HEADER_READY_FRLG)) {
                        ok = FALSE;
                    }
                    if (!ok) {
                        if (_error(work, MSG_CB_GBA_VERSION_ERROR_FRLG, GBA_PHASE_ERROR)) {
                            continue;
                        }
                        return FALSE;
                    }
                    break;
                case GBA_ROM_VERSION_EMERALD:
                    if (!(header & GBA_HEADER_READY_RS)) {
                        ok = FALSE;
                    }
                    if (!ok) {
                        if (_error(work, MSG_CB_GBA_VERSION_ERROR_EMERALD, GBA_PHASE_ERROR)) {
                            continue;
                        }
                        return FALSE;
                    }
                    break;
                default:
                    if (_error(work, MSG_CB_GBA_UPLOAD_ERROR, GBA_PHASE_ERROR)) {
                        continue;
                    }
                    return FALSE;
                }
            }

            if (flags & MENU_GBAC_FLAG_BATTLE) {
                if (!(header & GBA_HEADER_PARTY_VALID)) {
                    if (_error(work, MSG_CB_GBA_PARTY_ERROR, GBA_PHASE_ERROR)) {
                        continue;
                    }
                    return FALSE;
                }

                if (!menuCBRule_CheckHero(party)) {
                    menuCBEntrySlotConditionsBuildAll(party, _entries[i]);
                    menuCB_MessageDispOff();
                    menuCB_SE_Play(SOUND_SE_MENU_CLOSE);
                    menuCloseCustom(MENU_ID_GBA_CONNECT, 0, true);
                    menuCB_ShowPartyErrors(party, _entries[i]);
                    if (!(flags & MENU_GBAC_FLAG_RETRY)) {
                        return FALSE;
                    }

                    work->mPhaseBackup[0] = work->mPhase[0];
                    work->mPhaseBackup[1] = work->mPhase[1];
                    work->mPhaseBackup[2] = work->mPhase[2];
                    work->mPhaseBackup[3] = work->mPhase[3];
                    work = _open_menu(type, flags, i);
                    if (port == 0) {
                        if (work->mSlot[0] = GBA_SLOT_SAVE_GBA) {
                            work->mSlot[0] = GBA_SLOT_GBA_HOST;
                            work->mIconPosReset[0] = 1;
                        }
                    }
                    work->mPhase[0] = work->mPhaseBackup[0];
                    work->mPhase[1] = work->mPhaseBackup[1];
                    work->mPhase[2] = work->mPhaseBackup[2];
                    work->mPhase[3] = work->mPhaseBackup[3];
                    work->mPhase[port] = GBA_PHASE_ERROR;
                    GSthreadSwitch();

                    for (j = 0; j < i; j++) {
                        if (work->mPhase[chans[j]] == GBA_PHASE_DISCONNECTED) {
                            return _poweroff(work, GBA_PHASE_ERROR);
                        }
                    }
                    _message_type2(MSG_CB_GBA_RULE_ERROR, port);
                    continue;
                }
            }
            break;
        }

        AGB_Terminate(port);
        GSsndPlayNow(SOUND_SE_GBA_TRANSFER_RECEIVED);
        work->mPhase[port] = GBA_PHASE_COMPLETE;
        menuSetEnablePort(menuGetEnablePort() | _menu_ports[port]);
        _message(MSG_CB_GBA_RECEIVED, port);

        switch (type) {
        case MENU_GBAC_TYPE_1GBA:
            if (_waitAction(work, GBA_WAIT_MESSAGE_CANCEL)) {
                return TRUE;
            }
            return _poweroff(work, GBA_PHASE_ERROR);
        case MENU_GBAC_TYPE_2GBA:
            if (port == 2) {
                if (_waitAction(work, GBA_WAIT_MESSAGE_CANCEL)) {
                    return TRUE;
                }
                return _poweroff(work, GBA_PHASE_ERROR);
            }
            break;
        case MENU_GBAC_TYPE_3GBA:
            if (port == 3) {
                if (_waitAction(work, GBA_WAIT_MESSAGE_CANCEL)) {
                    return TRUE;
                }
                return _poweroff(work, GBA_PHASE_ERROR);
            }
            break;
        case MENU_GBAC_TYPE_4GBA:
            if (port == 0) {
                if (_waitAction(work, GBA_WAIT_MESSAGE_CANCEL)) {
                    return TRUE;
                }
                return _poweroff(work, GBA_PHASE_ERROR);
            }
            break;
        }

        work->mPort = chan[1];
        if (!_waitAction(work, GBA_WAIT_ALL)) {
            return _poweroff(work, GBA_PHASE_ERROR);
        }
        chan++;
    }

    return TRUE;
}

u8 _check_langarea(u8 language)
{
    u8 langarea;
    u8 saveLangarea;
    void *saveData;
    GamedataSave *gamedata;
    GamedataAttest *attest;

    switch (pokecoloGetCountryCode()) {
    case POKECOLO_COUNTRY_CODE_JAPAN:
        switch (language) {
        case GBA_POKEMON_LANGUAGE_JAPANESE:
            langarea = GAMEDATA_ATTEST_LANGAREA_JAPANESE;
            break;
        case GBA_POKEMON_LANGUAGE_ENGLISH:
            langarea = GAMEDATA_ATTEST_LANGAREA_ENGLISH;
            break;
        case GBA_POKEMON_LANGUAGE_FRENCH:
            langarea = GAMEDATA_ATTEST_LANGAREA_FRENCH;
            break;
        case GBA_POKEMON_LANGUAGE_ITALIAN:
            langarea = GAMEDATA_ATTEST_LANGAREA_ITALIAN;
            break;
        case GBA_POKEMON_LANGUAGE_GERMAN:
            langarea = GAMEDATA_ATTEST_LANGAREA_GERMAN;
            break;
        case GBA_POKEMON_LANGUAGE_SPANISH:
            langarea = GAMEDATA_ATTEST_LANGAREA_SPANISH;
            break;
        default:
            return FALSE;
        }
        saveData = savedataBiosGetNowSavedataPtr();
        if (saveData != NULL) {
            gamedata = (GamedataSave *)savedataBiosGetGamedataPtr(saveData);
            if (gamedata != NULL) {
                attest = gamedataBiosGetGamedataAtttestPtr(gamedata);
                if (attest != NULL) {
                    saveLangarea = gamedataAttestBiosGetLangareaId(attest);
                    if (saveLangarea == langarea) {
                        return TRUE;
                    }
                }
            }
        }
        break;
    case POKECOLO_COUNTRY_CODE_USA:
    case POKECOLO_COUNTRY_CODE_EUROPE:
        switch (language) {
        case GBA_POKEMON_LANGUAGE_JAPANESE:
            langarea = GAMEDATA_ATTEST_LANGAREA_JAPANESE;
            break;
        case GBA_POKEMON_LANGUAGE_ENGLISH:
            langarea = GAMEDATA_ATTEST_LANGAREA_ENGLISH;
            break;
        case GBA_POKEMON_LANGUAGE_FRENCH:
            langarea = GAMEDATA_ATTEST_LANGAREA_FRENCH;
            break;
        case GBA_POKEMON_LANGUAGE_ITALIAN:
            langarea = GAMEDATA_ATTEST_LANGAREA_ITALIAN;
            break;
        case GBA_POKEMON_LANGUAGE_GERMAN:
            langarea = GAMEDATA_ATTEST_LANGAREA_GERMAN;
            break;
        case GBA_POKEMON_LANGUAGE_SPANISH:
            langarea = GAMEDATA_ATTEST_LANGAREA_SPANISH;
            break;
        default:
            return FALSE;
        }
        if (_get_langarea() == langarea) {
            return TRUE;
        }
        break;
    }

    return FALSE;
}

_GBA_Connect_WORK *_open_menu(_MENU_GBAC_TYPE type, unsigned long flags, long start)
{
    _GBA_Connect_WORK *work;
    long i;
    s8 port;

    work = &gbaConectGBA_Connect_WORK;
    work->mFlags = flags;
    work->mType = type;
    work->mPort = chans[start];

    switch (type) {
    case MENU_GBAC_TYPE_1GBA:
        work->mSlot[0] = GBA_SLOT_SAVE;
        work->mSlot[1] = GBA_SLOT_GBA;
        work->mSlot[2] = GBA_SLOT_NONE;
        work->mSlot[3] = GBA_SLOT_NONE;
        break;
    case MENU_GBAC_TYPE_2GBA:
        work->mSlot[0] = GBA_SLOT_SAVE_GBA;
        work->mSlot[1] = GBA_SLOT_GBA;
        work->mSlot[2] = GBA_SLOT_GBA;
        work->mSlot[3] = GBA_SLOT_NONE;
        break;
    case MENU_GBAC_TYPE_3GBA:
        work->mSlot[0] = GBA_SLOT_SAVE;
        work->mSlot[1] = GBA_SLOT_GBA;
        work->mSlot[2] = GBA_SLOT_GBA;
        work->mSlot[3] = GBA_SLOT_GBA;
        break;
    case MENU_GBAC_TYPE_4GBA:
        work->mSlot[0] = GBA_SLOT_SAVE_GBA;
        work->mSlot[1] = GBA_SLOT_GBA;
        work->mSlot[2] = GBA_SLOT_GBA;
        work->mSlot[3] = GBA_SLOT_GBA;
        break;
    }

    for (i = 0; i < 4; i++) {
        port = chans[i];
        work->mPhase[port] = _initial_phase[type][port];
        if (i < start && work->mPhase[port] == GBA_PHASE_WAIT) {
            work->mPhase[port] = GBA_PHASE_COMPLETE;
        }
        work->mIconPosReset[i] = 1;
    }

    menuCB_SE_Play(SOUND_SE_MENU_OPEN);
    menuOpen(MENU_ID_GBA_CONNECT, 0);
    menuCB_MessageDispOn(MSG_BLANK, false);
    _CB.mEntry.gbaConnectPort = -1;
    _CB.mEntry.gbaConnectMode = GBA_CONNECT_MODE_PORT_SETUP;
    return work;
}

u8 _poweroff(_GBA_Connect_WORK *work, _GBA_PHASE phase)
{
    unsigned long msg;

    menuSetEnablePort(menuGetEnablePort() | 1);
    if (!_showDisconnected(work)) {
        work->mPhase[work->mPort] = phase;
    }

    if (_disconnect_shown == TRUE) {
        AGB_Terminate(work->mPort);
        return FALSE;
    }

    if (work->mType == MENU_GBAC_TYPE_4GBA) {
        if (GSinputIsConnected(1)) {
            msg = MSG_CB_GBA_POWER_OFF;
        } else {
            msg = MSG_CB_GBA_CONNECT_PAD;
        }
    } else {
        msg = MSG_CB_GBA_POWER_OFF;
    }
    menuCB_MessageDispOn(msg, true);

    if (msg == MSG_CB_GBA_CONNECT_PAD) {
        do {
            GSthreadSwitch();
        } while (!GSinputIsConnected(1));
    }

    AGB_Terminate(work->mPort);
    return FALSE;
}

u8 _error(_GBA_Connect_WORK *work, unsigned long msg, _GBA_PHASE phase)
{
    if (_showDisconnected(work)) {
        return (work->mFlags & MENU_GBAC_FLAG_RETRY) != 0;
    }

    work->mPhase[work->mPort] = phase;
    _message(msg, work->mPort);

    if (!(work->mFlags & MENU_GBAC_FLAG_RETRY)) {
        _waitAction(work, GBA_WAIT_MESSAGE);
    } else if (_waitAction(work, GBA_WAIT_ALL)) {
        return TRUE;
    }

    AGB_Terminate(work->mPort);
    return FALSE;
}

u8 _showDisconnected(_GBA_Connect_WORK *work)
{
    long i;
    unsigned long msg;

    _disconnect_shown = FALSE;
    for (i = 0; i < GBAC_DISCONNECT_WAIT; i++) {
        if (_checkDisconnect(work)) {
            break;
        }
        GSthreadSwitch();
    }
    GSsndPlayNow(SOUND_SE_MENU_ERROR);

    for (i = 0; i < 4; i++) {
        if (work->mPhase[i] == GBA_PHASE_DISCONNECTED) {
            break;
        }
    }
    if (i > 3 && !(work->mResult & GBA_CONNECT_RESULT_DISCONNECTED)) {
        return FALSE;
    }

    menuSetEnablePort(menuGetEnablePort() | 1);
    if (i == 0) {
        msg = MSG_CB_GBA_DISCONNECTED_PAD;
    } else if (work->mType == MENU_GBAC_TYPE_4GBA) {
        if (GSinputIsConnected(1)) {
            msg = MSG_CB_GBA_DISCONNECTED;
        } else {
            msg = MSG_CB_GBA_CONNECT_PAD;
        }
    } else {
        msg = MSG_CB_GBA_DISCONNECTED;
    }

    _disconnect_shown = TRUE;
    msgctrlSetValue(MSGCTRL_VALUE_DIGIT, i + 1);
    menuCB_MessageDispOn(msg, true);

    if (msg == MSG_CB_GBA_DISCONNECTED_PAD || msg == MSG_CB_GBA_CONNECT_PAD) {
        do {
            GSthreadSwitch();
        } while (!GSinputIsConnected(1));
    }

    work->mResult = GBA_CONNECT_RESULT_DISCONNECTED;
    return TRUE;
}

u8 _checkDisconnect(_GBA_Connect_WORK *work)
{
    long i;
    u8 disconnected;

    disconnected = FALSE;
    for (i = 0; i <= 3; i++) {
        if ((work->mPhase[i] == GBA_PHASE_COMPLETE || work->mPhase[i] == GBA_PHASE_TRANSFER) &&
            !gbaCommandIsConnected(i + 1)) {
            menuSetEnablePort(menuGetEnablePort() & ~_menu_ports[i]);
            work->mPhase[i] = GBA_PHASE_DISCONNECTED;
            work->mResult = GBA_CONNECT_RESULT_DISCONNECTED;
        }
        if (work->mPhase[i] == GBA_PHASE_DISCONNECTED) {
            disconnected = TRUE;
        }
    }
    return disconnected;
}

long _waitComplete(_GBA_Connect_WORK *work)
{
    work->mResult = GBA_CONNECT_RESULT_NONE;
    while (!AGB_IsComplete(work->mPort)) {
        if (menuIsCheck(MENU_ID_ERROR_DIALOG)) {
            GSthreadSwitch();
            continue;
        }
        if (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL) {
            work->mResult = GBA_CONNECT_RESULT_CANCEL;
            AGB_Terminate(work->mPort);
            return AGB_STATUS_TERMINATED;
        }
        if (work->mResult == GBA_CONNECT_RESULT_DISCONNECTED) {
            return AGB_STATUS_TERMINATED;
        }
        GSthreadSwitch();
    }

    work->mResult = GBA_CONNECT_RESULT_NONE;
    return AGB_GetStatus(work->mPort);
}

u8 _waitAction(_GBA_Connect_WORK *work, _GBA_WAIT_FLAG flag)
{
    u8 unplugged;
    s8 disp;
    u32 type;

    unplugged = TRUE;
    work->mResult = GBA_CONNECT_RESULT_NONE;
    if (work->mPort >= 0 && gba_SIProbe(work->mPort) == SI_GBA) {
        unplugged = FALSE;
    }

    while (true) {
        if (menuIsCheck(MENU_ID_ERROR_DIALOG)) {
            GSthreadSwitch();
            continue;
        }

        if ((flag & GBA_WAIT_CANCEL) && (windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_CANCEL)) {
            work->mResult = GBA_CONNECT_RESULT_CANCEL;
            return FALSE;
        }
        if (work->mResult == GBA_CONNECT_RESULT_DISCONNECTED) {
            return FALSE;
        }
        if (work->mPhase[0] == GBA_PHASE_DISCONNECTED) {
            return FALSE;
        }
        if (work->mPhase[1] == GBA_PHASE_DISCONNECTED) {
            return FALSE;
        }
        if (work->mPhase[2] == GBA_PHASE_DISCONNECTED) {
            return FALSE;
        }
        if (work->mPhase[3] == GBA_PHASE_DISCONNECTED) {
            return FALSE;
        }

        if (flag & GBA_WAIT_MESSAGE) {
            disp = menuCB_MessageDispCheck();
            if (disp == 0) {
                work->mResult = GBA_CONNECT_RESULT_DECIDE;
                return TRUE;
            }
            if ((windowGetKeyInfo()->mKeyTrg & WINDOW_KEY_ACCEPT) && disp == -1) {
                work->mResult = GBA_CONNECT_RESULT_DECIDE;
                return TRUE;
            }
        }

        if (flag & GBA_WAIT_INSERT) {
            type = gba_SIProbe(work->mPort);
            if (type != SI_ERROR_BUSY) {
                if (unplugged) {
                    if (type == SI_GBA) {
                        work->mResult = GBA_CONNECT_RESULT_INSERTED;
                        return TRUE;
                    }
                } else if (type != SI_GBA) {
                    unplugged = TRUE;
                }
            }
        }

        GSthreadSwitch();
    }
}

void _menuWait(f32 seconds)
{
    f32 elapsed;

    elapsed = 0.0f;
    while (elapsed < seconds) {
        GSthreadSwitch();
        elapsed += GSgfxVideoGetLastRenderTime() / GSgfxVideoGetVsyncRate();
    }
}

void _message_type2(unsigned long msg, long port)
{
    msgctrlSetValue(MSGCTRL_VALUE_DIGIT, port + 1);
    menuCB_MessageDispOn(msg, true);
}

void _message(unsigned long msg, long port)
{
    msgctrlSetValue(MSGCTRL_VALUE_DIGIT, port + 1);
    menuCB_MessageDispOn(msg, false);
}

u8 _get_langarea(void)
{
    u8 langarea;
    void *saveData;
    GamedataSave *gamedata;
    GamedataAttest *attest;

    langarea = GAMEDATA_ATTEST_LANGAREA_UNKNOWN;
    saveData = savedataBiosGetNowSavedataPtr();
    if (saveData != NULL) {
        gamedata = (GamedataSave *)savedataBiosGetGamedataPtr(saveData);
        if (gamedata != NULL) {
            attest = gamedataBiosGetGamedataAtttestPtr(gamedata);
            if (attest != NULL) {
                langarea = gamedataAttestBiosGetLangareaId(attest);
                if (langarea == GAMEDATA_ATTEST_LANGAREA_EUROPE) {
                    langarea = GAMEDATA_ATTEST_LANGAREA_ENGLISH;
                }
            }
        }
    }
    return langarea;
}
