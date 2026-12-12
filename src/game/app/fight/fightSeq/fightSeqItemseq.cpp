#include <fightSeq.h>


void WS_GETEND(void)
{
    fightSeqEndFlag = FIGHT_SEQ_END_FLAG_RUNNING_END_CHECK;
}


void WS_ITEMEND(void)
{
    fightSeqEndFlag = FIGHT_SEQ_END_FLAG_RUNNING_END_CHECK;
}


void WS_ITEM_CONDITION_RECOVER(void)
{
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(1);
}


void WS_ITEM_HP_KAIFUKU(void)
{
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(1);
}


void WS_NICKNAME(void)
{
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(5);
}


void WS_ZUKAN(void)
{
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(1);
}


void WS_ZUKAN_CHECK(void)
{
    fightSeq_GetWazaSeq();
    fightSeq_NextWazaSeq(5);
}
