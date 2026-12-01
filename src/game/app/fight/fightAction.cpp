#include <fightAction.h>

FIGHT_ACTION _fight_action_fifo[FIGHT_ACTION_FIFO_NUM];
u32 _fight_action_fifo_head;
u32 _fight_action_fifo_tail;

FIGHT_ACTION_DATA_dd_ *_fightActionDataSearchDataPtr(FIGHT_ACTION_DATA_dd_ *data, u16 kind, s32 buff);
u8 _fightActionFlowSub(FIGHT_ACTION *action);

static const s32 FIGHT_ACTION_FIFO_NOT_QUEUED = -1;

u16 fightActionGetKindDataId(FIGHT_ACTION *action) {
    FIGHT_ACTION_DATA_dd_ *data;

    if (fightActionCheckValid(action) == 0) {
        return FIGHT_ACTION_KIND_END;
    }
    data = fightActionBiosGetFightActionDataPtr(action);
    if (data == 0) {
        return FIGHT_ACTION_KIND_END;
    }
    return fightActionDataBiosGetKind(data);
}

s8 fightActionGetPri(FIGHT_ACTION *action) {
    FIGHT_ACTION_DATA_dd_ *data;
    FIGHT_KIND_DATA *kindData;

    if (fightActionCheckValid(action) == 0) {
        return FIGHT_ACTION_PRI_NONE;
    }
    data = fightActionBiosGetFightActionDataPtr(action);
    if (data == 0) {
        return FIGHT_ACTION_PRI_NONE;
    }
    kindData = fightActionKindDataBiosGetPtr(fightActionDataBiosGetKind(data));
    if (kindData == 0) {
        return FIGHT_ACTION_PRI_NONE;
    }
    return fightActionKindDataBiosGetPri(kindData);
}

void fightActionDispFifoAll(void) {
    u8 result;

    do {
        result = fightActionDispFifo();
    } while (result != FIGHT_ACTION_RESULT_FIFO_EMPTY && result == FIGHT_ACTION_RESULT_OK);
}

u8 fightActionCreateAndFlowFifo(FIGHT_ACTION *action, FIGHT_ACTION_DATA_dd_ *motoActionData,
                              FightOutPokemon *pokemon, u16 kind, s32 bufferSelector,
                              FIGHT_ACTION_DATA_dd_ *actionData) {
    u8 result;

    result = fightActionCreate(action, motoActionData, pokemon, kind, bufferSelector, actionData);
    if (result != FIGHT_ACTION_RESULT_OK) {
        return result;
    }
    return fightActionFlowFifo(action);
}

u8 fightActionDispFifo(void) {
    FIGHT_ACTION action;

    if (fightActionFifoOut(&action) == 0) {
        return FIGHT_ACTION_RESULT_FIFO_EMPTY;
    }
    return fightActionDisp(&action);
}

u8 fightActionFlowFifo(FIGHT_ACTION *action) {
    FIGHT_ACTION removed;
    u8 result;
    FIGHT_ACTION *entry;

    entry = fightActionFifoIn(action);
    if (entry == 0) {
        return FIGHT_ACTION_RESULT_FIFO_FULL;
    }
    result = _fightActionFlowSub(action);
    if (result != FIGHT_ACTION_RESULT_OK) {
        fightActionFifoOut(&removed);
    } else {
        fightActionBiosCopy(entry, action);
    }
    return result;
}

u8 fightActionDisp(FIGHT_ACTION *action) {
    FIGHT_ACTION_FUNC func;

    if (fightActionCheckValid(action) == 0) {
        return FIGHT_ACTION_RESULT_INVALID_ACTION;
    }
    func = fightActionKindDataBiosGetDispFuncPtr(
        fightActionKindDataBiosGetPtr(fightActionDataBiosGetKind(fightActionBiosGetFightActionDataPtr(action))));
    if (func != 0) {
        return func(action);
    } else {
        return FIGHT_ACTION_RESULT_OK;
    }
}

u8 fightActionFifoOut(FIGHT_ACTION *out) {
    FIGHT_ACTION *entry;

    if (_fight_action_fifo_tail != _fight_action_fifo_head) {
        entry = &_fight_action_fifo[_fight_action_fifo_head];
        *out = *entry;
        _fight_action_fifo_head++;
        _fight_action_fifo_head &= FIGHT_ACTION_FIFO_NUM - 1;
    } else {
        return 0;
    }
    return 1;
}

FIGHT_ACTION *fightActionFifoIn(FIGHT_ACTION *action) {
    u32 tail = _fight_action_fifo_tail;
    u32 nextTail = (tail + 1) & (FIGHT_ACTION_FIFO_NUM - 1);
    FIGHT_ACTION *entry;

    if (nextTail != _fight_action_fifo_head) {
        _fight_action_fifo[_fight_action_fifo_tail] = *action;
        entry = &_fight_action_fifo[_fight_action_fifo_tail];
        _fight_action_fifo_tail++;
        _fight_action_fifo_tail &= FIGHT_ACTION_FIFO_NUM - 1;
    } else {
        return 0;
    }
    fightActionBiosSetFifoBanme(action, tail);
    fightActionBiosSetFifoBanme(entry, tail);
    return entry;
}

void fightActionFifoInit(void) {
    u16 i;

    _fight_action_fifo_head = 0;
    _fight_action_fifo_tail = 0;
    for (i = 0; i < FIGHT_ACTION_FIFO_NUM; i++) {
        fightActionInit(&_fight_action_fifo[i]);
    }
}

bool fightActionCheckValid(FIGHT_ACTION *action) {
    if (action == 0) {
        return false;
    }
    if (fightActionBiosGetKind(action) == FIGHT_ACTION_KIND_END) {
        return false;
    }
    return fightActionBiosGetFightActionDataPtr(action) != 0;
}

u8 fightActionCreate(FIGHT_ACTION *action, FIGHT_ACTION_DATA_dd_ *motoActionData,
                    FightOutPokemon *pokemon, u16 kind, s32 bufferSelector, FIGHT_ACTION_DATA_dd_ *actionData) {
    fightActionInit(action);
    fightActionBiosSetKind(action, kind);
    fightActionBiosSetBuff(action, bufferSelector);
    fightActionBiosSetFightActionDataPtr(action, actionData);
    fightActionBiosSetActorFightTargetPtr(action, pokemon);
    if (fightActionSearchDataPtr(action) == 0) {
        fightActionInit(action);
        return FIGHT_ACTION_RESULT_DATA_NOT_FOUND;
    }
    fightActionBiosSetBuffDataId(action, bufferSelector);
    fightActionBiosSetMotoFightActionDataPtr(action, motoActionData);
    return FIGHT_ACTION_RESULT_OK;
}

void fightActionInit(FIGHT_ACTION *action) {
    u16 i;

    fightActionBiosSetKind(action, FIGHT_ACTION_KIND_END);
    fightActionBiosSetBuff(action, 0);
    fightActionBiosSetFightActionDataPtr(action, 0);
    for (i = 0; i < 4; i++) {
        fightActionBiosSetDispBuff(action, i, 0);
    }
    fightActionBiosSetBuffDataPtr(action, 0);
    fightActionBiosSetBuffDataId(action, 0);
    fightActionBiosSetActorFightTargetPtr(action, 0);
    fightActionBiosSetMotoFightActionDataPtr(action, 0);
    fightActionBiosSetFifoBanme(action, FIGHT_ACTION_FIFO_NOT_QUEUED);
}

FIGHT_ACTION_DATA_dd_ *fightActionSearchDataPtr(FIGHT_ACTION *action) {
    FIGHT_ACTION_DATA_dd_ *data;
    u16 kind;
    s32 buff;

    if (fightActionCheckValid(action) == 0) {
        return 0;
    }
    kind = fightActionBiosGetKind(action);
    buff = fightActionBiosGetBuff(action);
    data = _fightActionDataSearchDataPtr(fightActionBiosGetFightActionDataPtr(action), kind, buff);
    if (data == 0) {
        return 0;
    }
    fightActionBiosSetFightActionDataPtr(action, data);
    return data;
}

u8 _fightActionFlowSub(FIGHT_ACTION *action) {
    FIGHT_ACTION_FUNC func;

    if (fightActionCheckValid(action) == 0) {
        return FIGHT_ACTION_RESULT_INVALID_ACTION;
    }
    func = fightActionKindDataBiosGetFlowFuncPtr(
        fightActionKindDataBiosGetPtr(fightActionDataBiosGetKind(fightActionBiosGetFightActionDataPtr(action))));
    if (func != 0) {
        return func(action);
    } else {
        return FIGHT_ACTION_RESULT_OK;
    }
}

FIGHT_ACTION_DATA_dd_ *_fightActionDataSearchDataPtr(FIGHT_ACTION_DATA_dd_ *data, u16 kind, s32 buff) {
    u16 i;
    FIGHT_ACTION_DATA_dd_ *cur;
    u16 curKind;
    s32 curBuff;

    if (data == 0) {
        return 0;
    }
    i = 0;
    while (true) {
        cur = &data[i];
        curKind = fightActionDataBiosGetKind(cur);
        if (curKind == FIGHT_ACTION_KIND_END) {
            break;
        }
        curBuff = fightActionDataBiosGetBuff(cur);
        if (kind == curKind && buff == curBuff) {
            return cur;
        }
        i++;
    }
    return 0;
}
