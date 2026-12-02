/* GCC-only ABI-shape preflight for MetaWare OS/2 PPC adapter.
 * NOT a replacement for IBM OS/2 SDK headers. Never ship in native include path.
 */
#ifndef XK_TEST_OS2_H
#define XK_TEST_OS2_H
#include <stddef.h>
#define APIENTRY
#define FALSE 0
#define SEM_INDEFINITE_WAIT 0xffffffffUL
#define DCWW_WAIT 0
#define QSV_MS_COUNT 14
#define FILE_NORMAL 0
#define OPEN_ACTION_OPEN_IF_EXISTS 1
#define OPEN_ACTION_FAIL_IF_NEW 2
#define OPEN_ACCESS_READWRITE 3
#define OPEN_SHARE_DENYNONE 4
#define INCL_DOS
#define INCL_DOSFILEMGR
#define INCL_DOSNMPIPES
#define INCL_DOSSEMAPHORES
#define INCL_DOSPROCESS
#define INCL_DOSMISC
typedef unsigned long ULONG;
typedef unsigned long APIRET;
typedef unsigned long TID;
typedef unsigned long HMTX;
typedef unsigned long HEV;
typedef unsigned long HFILE;
typedef unsigned long *PULONG;
typedef void *PVOID;
typedef char *PSZ;
typedef void *PEAOP2;
typedef void (*PFNTHREAD)(ULONG);
typedef struct {unsigned char hours,minutes,seconds,hundredths; unsigned char day,month; unsigned short year;short timezone;unsigned char weekday;} DATETIME;
typedef struct {ULONG tib2_ultid;} TIB2;
typedef struct {TIB2 *tib_ptib2;} TIB;
typedef TIB *PTIB;
typedef void *PPIB;
APIRET DosGetInfoBlocks(PTIB*,PPIB*);
APIRET DosCreateThread(TID*,PFNTHREAD,ULONG,ULONG,ULONG);
APIRET DosWaitThread(TID*,ULONG);
APIRET DosCreateMutexSem(PSZ,HMTX*,ULONG,ULONG);
APIRET DosRequestMutexSem(HMTX,ULONG);
APIRET DosReleaseMutexSem(HMTX);
APIRET DosCloseMutexSem(HMTX);
APIRET DosCreateEventSem(PSZ,HEV*,ULONG,ULONG);
APIRET DosPostEventSem(HEV);
APIRET DosWaitEventSem(HEV,ULONG);
APIRET DosCloseEventSem(HEV);
APIRET DosSleep(ULONG);
APIRET DosGetDateTime(DATETIME*);
APIRET DosQuerySysInfo(ULONG,ULONG,PVOID,ULONG);
APIRET DosOpen(PSZ,HFILE*,PULONG,ULONG,ULONG,ULONG,ULONG,PEAOP2);
APIRET DosRead(HFILE,PVOID,ULONG,PULONG);
APIRET DosWrite(HFILE,PVOID,ULONG,PULONG);
APIRET DosClose(HFILE);
APIRET DosWaitNPipe(PSZ,ULONG);
#endif
