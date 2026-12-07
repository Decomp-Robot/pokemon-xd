#include <mail.h>
#include <mailMain.h>
#include <heroMove.h>
#include <floor.h>
#include <GSflag.h>
#include <GSsndPlayback.h>
#include <hsdRandom.h>

struct MailReceiveWork {
    s32 active;
    s32 timer;
    u32 soundID;
    s32 reserved;
};

MailReceiveWork ReceiveWork;

s32 chkMailSend(int mailID, float randomValue);
void cbStep(long context, FootStepCounter counter, long steps);

static const u16 MAIL_SEND_RATE_DISABLED = 0xffff;
static const u16 MAIL_SEND_COUNT_DISABLED = 0xffff;
static const u32 MAIL_SEND_COND_ID_NONE = 0xffffffff;
static const s32 MAIL_RECEIVE_TIMEOUT = 600;

enum MailCountCondition {
    MAIL_COUNT_EQUAL,
    MAIL_COUNT_GREATER,
    MAIL_COUNT_LESS,
    MAIL_COUNT_AT_LEAST,
    MAIL_COUNT_AT_MOST,
    MAIL_COUNT_NOT_EQUAL,
    MAIL_COUNT_ALWAYS,
    MAIL_SEND_COUNT_COND_DISABLED = 255
};

enum MailSendCondition {
    MAIL_SEND_ALWAYS,
    MAIL_SEND_FLAG,
    MAIL_SEND_SCRIPT,
    MAIL_SEND_COND_TYPE_DISABLED = 255
};

static inline void startReceivingMail(void)
{
    if (ReceiveWork.active == 0) {
        ReceiveWork.active = 1;
        ReceiveWork.timer = 0;
        ReceiveWork.soundID = 0;
        ReceiveWork.reserved = 0;
    }
}

void mailMainSendByScrpt(u16 mailID)
{
    if (mailGetReceiveNumber(mailID) < 0) {
        mailAddMailbox(mailID);
        startReceivingMail();
    }
}

void mailMainSendAllMail(void)
{
    s32 mailID;
    s32 count = mailGetNbMailData();
    s32 sent = 0;

    for (mailID = 1; mailID < count; mailID++) {
        if (chkMailSend(mailID, -1.0f)) {
            mailAddMailbox(mailID);
            sent = 1;
        }
    }
    if (sent) {
        startReceivingMail();
    }
}

void mailMainReceiveTerminate(void)
{
    ReceiveWork.timer = MAIL_RECEIVE_TIMEOUT;
    if (ReceiveWork.soundID != 0) GSsndStop(ReceiveWork.soundID, 0, 0);
}

void mailMainReceiveStart(void)
{
    startReceivingMail();
}

s32 chkMailSend(int mailID, float randomValue)
{
    if (mailGetReceiveNumber(mailID) >= 0) return 0;
    u16 rate = mailGetSendRate(mailID);
    if (rate == MAIL_SEND_RATE_DISABLED) return 0;
    if (randomValue >= ((1.0f / 64.0f) * rate) / 1000.0f) return 0;
    u8 countConditionCode = mailGetSendCntCond(mailID);
    if (countConditionCode == MAIL_SEND_COUNT_COND_DISABLED) return 0;
    u16 countValue = mailGetSendCntCondValue(mailID);
    if (countValue == MAIL_SEND_COUNT_DISABLED) return 0;
    u16 sendCount = mailGetSendCnt();
    s32 eligible = 0;
    MailCountCondition countCondition = static_cast<MailCountCondition>(countConditionCode);
    switch (countCondition) {
    case MAIL_COUNT_EQUAL:
        if (sendCount == countValue) eligible = 1;
        break;
    case MAIL_COUNT_GREATER:
        if (sendCount > countValue) eligible = 1;
        break;
    case MAIL_COUNT_LESS:
        if (sendCount < countValue) eligible = 1;
        break;
    case MAIL_COUNT_AT_LEAST:
        if (sendCount >= countValue) eligible = 1;
        break;
    case MAIL_COUNT_AT_MOST:
        if (sendCount <= countValue) eligible = 1;
        break;
    case MAIL_COUNT_NOT_EQUAL:
        if (sendCount != countValue) eligible = 1;
        break;
    case MAIL_COUNT_ALWAYS:
        eligible = 1;
        break;
    }
    if (!eligible) return 0;
    u8 conditionCode = mailGetSendCondType(mailID);
    if (conditionCode == MAIL_SEND_COND_TYPE_DISABLED) return 0;
    s32 send = 0;
    MailSendCondition condition = static_cast<MailSendCondition>(conditionCode);
    switch (condition) {
    case MAIL_SEND_ALWAYS:
        send = 1;
        break;
    case MAIL_SEND_FLAG: {
        u32 flag = mailGetSendCondition(mailID);
        if (flag != MAIL_SEND_COND_ID_NONE && GSflagGet(flag) != 0) send = 1;
        break;
    }
    case MAIL_SEND_SCRIPT: {
        u32 script = mailGetSendCondition(mailID);
        if (script != MAIL_SEND_COND_ID_NONE && script != 0) {
            floorExecScriptInteger(script, 0, 0, 0, 0);
            if (floorGetScriptResult()) send = 1;
        }
        break;
    }
    }
    return send;
}

void cbStep(long, FootStepCounter, long)
{
    float randomValue = HSD_Randf();
    s32 mailID;
    s32 count = mailGetNbMailData();
    s32 sent = 0;

    for (mailID = 0; mailID < count; mailID++) {
        if (chkMailSend(mailID, randomValue)) {
            mailAddMailbox(mailID);
            sent = 1;
        }
    }
    if (sent) {
        startReceivingMail();
    }
}

void mailMainInit(void)
{
    heroMoveAddStepCallback(cbStep, 0);
    ReceiveWork.active = 0;
    ReceiveWork.soundID = 0;
    ReceiveWork.reserved = 0;
}
