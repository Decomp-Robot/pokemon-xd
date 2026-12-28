#ifndef GS_SCRIPT_TVARIANT_INL
#define GS_SCRIPT_TVARIANT_INL

#include <GSscript.h>

inline void GSscript::tigaVariant::setPeople(GSresID* people)
{
    kind = VariantPeople;
    this->people = people;
}

#endif
