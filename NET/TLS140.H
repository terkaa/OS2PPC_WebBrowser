/* Direct client transport for M7 netlib. Caller retains socket ownership. */
#ifndef M7_TLS140_H
#define M7_TLS140_H
#include "prio.h"
#ifdef __cplusplus
extern "C" {
#endif
PRStatus M7_TLSInit(void);
PRStatus M7_TLSConnect(PRFileDesc **socket, const char *host);
#ifdef __cplusplus
}
#endif
#endif
