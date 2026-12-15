#include "Gecko_ExceptionPPC.h"

extern ExceptionTableInitInfo _eti_init_info;

static const int UNINITIALIZED_FRAGMENT_ID = -2;
static int fragmentID = UNINITIALIZED_FRAGMENT_ID;

static inline char *GetR2(void)
{
    register char *toc;

    asm {
        mr toc, r2
    }
    return toc;
}

extern "C" void __fini_cpp_exceptions(void)
{
    if (fragmentID != UNINITIALIZED_FRAGMENT_ID) {
        __unregister_fragment(fragmentID);
        fragmentID = UNINITIALIZED_FRAGMENT_ID;
    }
}

extern "C" void __init_cpp_exceptions(void)
{
    if (fragmentID == UNINITIALIZED_FRAGMENT_ID) {
        fragmentID = __register_fragment(&_eti_init_info, GetR2());
    }
}

__declspec(section ".ctors") void (*__init_cpp_exceptions_reference)(void) = __init_cpp_exceptions;
static __declspec(section ".dtors") void (*__fini_cpp_exceptions_reference)(void) = __fini_cpp_exceptions;
