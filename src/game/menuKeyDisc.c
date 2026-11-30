#include <floor.h>
#include <GSres.h>
#include <types.h>

/* Key disc menu resource. */
enum {
    KEYDISC_RESID = 0x117F0000,
};



void menuKeyDiscExit(void)
{
}

void menuKeyDiscMain(void)
{
    GSresGetResource(floorGetCurrentGroupID(), KEYDISC_RESID);
}

void menuKeyDiscInit(void)
{
}


