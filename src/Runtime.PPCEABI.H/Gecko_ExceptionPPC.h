#ifndef MSL_GECKO_EXCEPTION_PPC_H
#define MSL_GECKO_EXCEPTION_PPC_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ExceptionTableInitInfo ExceptionTableInitInfo;

int __register_fragment(ExceptionTableInitInfo *exception_info, char *toc);
void __unregister_fragment(int frag);

#ifdef __cplusplus
}
#endif

#endif
