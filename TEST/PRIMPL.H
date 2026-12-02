/* M7 NSPR source-compatible integration scaffold: public Mozilla M7 API,
 * compact single-threaded bootstrap. Original M7 descriptor-cache code
 * is compiled, but native NSPR threading, DNS and file runtime are NOT.
 */
#ifndef XK_PRIMPL_H
#define XK_PRIMPL_H
#include "nspr.h"
#include "prio.h"
#include "prerror.h"
#include "prlog.h"
#include "prmem.h"
#include "prthread.h"
#include "prlock.h"
#include "prcvar.h"
#include "prtime.h"
#include "prinit.h"
#include "prnetdb.h"
#include "obsolete/probslet.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <time.h>
#ifndef XK_MD_NATIVE
#include <pthread.h>
#endif
#ifndef TCP_NODELAY
#define TCP_NODELAY XKS_TCP_NODELAY
#endif
#ifdef XK_MD_NATIVE
#define INCL_DOS
#include <os2.h>
#else
#include <sys/time.h>
#include <unistd.h>
#endif
#include "xksock.h"
struct PRFilePrivate {
 PRInt32 state;
 PRBool nonblocking;
 PRBool inheritable;
 PRFileDesc *next;
 PRIntn lockCount;
 struct {PRInt32 osfd;} md;
};
/* Needed fields of original PRThread for socket paths, per-thread state.
 * Non-threaded scaffold: single process/one active NSPR logical thread.
 */
#define XK_TPD_MAX 32
struct PRThread {
 PRUint32 flags; PRBool io_pending;
 PRErrorCode errorCode; PRInt32 osErrorCode;
 PRThreadPriority priority; PRThreadScope scope;
 PRThreadState state; PRThreadType type;
 void (*start)(void*); void *arg;
 PRBool created; PRBool joined;
 void *tpd[XK_TPD_MAX];
#ifdef XK_MD_NATIVE
 TID tid;
#else
 pthread_t tid;
#endif
 int socket_error; /* appended: preserves the offsets used by M7FULL16 .OBJ */
 /* IPC diagnostics appended; never alter preceding PRThread field offsets. */
 unsigned int socket_ipc_stage;
 unsigned long socket_ipc_rc;
#ifdef XK_MD_NATIVE
 HEV exit_event; /* worker completion, posted after TLS destructors */
#endif
};
#define _PR_FILEDESC_OPEN 1
#define _PR_FILEDESC_CLOSED 2
#define _PR_FILEDESC_FREED 3
#define _PR_INTERRUPT 2
#define _PR_PENDING_INTERRUPT(t) (((t)->flags&_PR_INTERRUPT)!=0)
#define _PR_IO_PENDING(t) ((t)->io_pending)
#define _PR_MD_CURRENT_THREAD XK_Thread
#define _PR_MD_SOCKET xkmd_socket
#define _PR_MD_CONNECT xkmd_connect
#define _PR_MD_BIND xkmd_bind
#define _PR_MD_RECV xkmd_recv
#define _PR_MD_SEND xkmd_send
#define _PR_MD_SENDTO xkmd_sendto
#define _PR_MD_RECVFROM xkmd_recvfrom
#define _PR_MD_SHUTDOWN xkmd_shutdown
#define _PR_MD_GETSOCKNAME xkmd_getsockname
#define _PR_MD_GETPEERNAME xkmd_getpeername
#define _PR_MD_GETSOCKOPT xkmd_getsockopt
#define _PR_MD_SETSOCKOPT xkmd_setsockopt
#define _PR_MD_WRITEV xkmd_writev
#define _PR_MD_PR_POLL xkmd_poll
#define _PR_MD_SOCKETAVAILABLE xkmd_socketavailable
#define _PR_MD_ACCEPT xkmd_accept
#define _PR_MD_CLOSE_SOCKET xkmd_closesocket
#define _PR_MD_LISTEN xkmd_listen
#define _PR_MD_MAKE_NONBLOCK xkmd_make_nonblock
#define _MD_MakeNonblock xkmd_make_nonblock
#define _MD_CloseSocket xkmd_closesocket
#define _MD_SocketAvailable xkmd_socketavailable
#define _MD_Accept xkmd_accept
#define _PR_MD_INIT_IO xkmd_init_io
#define _PR_MD_INIT_FILEDESC(fd) ((void)0)
#define _PR_MD_INIT_ATOMIC xkmd_init_atom
#define _PR_MD_ATOMIC_INCREMENT xkmd_atom_inc
#define _PR_MD_ATOMIC_DECREMENT xkmd_atom_dec
#define _PR_MD_ATOMIC_ADD xkmd_atom_add
#define _PR_MD_ATOMIC_SET xkmd_atom_set
#define _PR_MD_MAP_CONNECT_ERROR(err) _PR_XK_MAP_ERROR(err)
#define PR_LOG_MAX 4
#define _PR_MD_TRANSMITFILE xkmd_transmitfile
#define _PR_MD_ACCEPT_READ xkmd_accept_read
#define _PR_MD_SOCKETPAIR(af,type,proto,pair) (-1)
#define PR_IntervalToSeconds XK_IntervalToSeconds
extern PRBool _pr_initialized;
void _PR_InitLayerCache(void);
void _PR_InitFdCache(void);
void _PR_InitAtomic(void);
extern PRIOMethods _pr_faulty_methods;
PRFileDesc *PR_AllocFileDesc(PRInt32, const PRIOMethods*);
void PR_FreeFileDesc(PRFileDesc*);
const PRIOMethods *PR_GetTCPMethods(void);
const PRIOMethods *PR_GetUDPMethods(void);
extern PRLogModuleInfo *_pr_io_lm;
extern PRFileDesc *_pr_stdin,*_pr_stdout,*_pr_stderr;
PRThread *XK_Thread(void);
void _PR_XK_THREAD_INIT(void);
void _PR_XK_ONCE_INIT(void);
void _PR_XK_EXIT_TPD(PRThread *);
void _PR_ImplicitInitialization(void);
PRFileDesc *_PR_Getfd(void);
void _PR_Putfd(PRFileDesc *fd);
PRFileDesc *PR_GetIdentitiesLayer(PRFileDesc *fd, PRDescIdentity identity);
PRBool _PR_Obsolete(const char *before,const char *after);
PRIntn _PR_InvalidInt(void);
PRInt16 _PR_InvalidInt16(void);
PRInt64 _PR_InvalidInt64(void);
PRStatus _PR_InvalidStatus(void);
PRFileDesc *_PR_InvalidDesc(void);
PRInt32 _PR_EmulateTransmitFile(PRFileDesc*,PRFileDesc*,const void*,PRInt32,PRTransmitFileFlags,PRIntervalTime);
PRInt32 _PR_EmulateAcceptRead(PRFileDesc*,PRFileDesc**,PRNetAddr**,void*,PRInt32,PRIntervalTime);
PRStatus _PR_MapOptionName(PRSockOption,PRInt32*,PRInt32*);
PRStatus _PR_SocketGetSocketOption(PRFileDesc*,PRSocketOptionData*);
PRStatus _PR_SocketSetSocketOption(PRFileDesc*,const PRSocketOptionData*);
void _PR_XK_MAP_ERROR(int e);
PRUint32 XK_IntervalToSeconds(PRIntervalTime t);
void xkmd_init_io(void);
PRInt32 xkmd_socket(int,int,int);
PRInt32 xkmd_closesocket(PRInt32);
PRInt32 xkmd_socketavailable(PRFileDesc*);
PRInt32 xkmd_accept(PRFileDesc*,PRNetAddr*,PRUint32*,PRIntervalTime);
PRInt32 xkmd_connect(PRFileDesc*,const PRNetAddr*,PRUint32,PRIntervalTime);
PRInt32 xkmd_bind(PRFileDesc*,const PRNetAddr*,PRUint32);
PRInt32 xkmd_listen(PRFileDesc*,PRIntn);
PRInt32 xkmd_recv(PRFileDesc*,void*,PRInt32,PRIntn,PRIntervalTime);
PRInt32 xkmd_send(PRFileDesc*,const void*,PRInt32,PRIntn,PRIntervalTime);
PRInt32 xkmd_sendto(PRFileDesc*,const void*,PRInt32,PRIntn,const PRNetAddr*,PRUint32,PRIntervalTime);
PRInt32 xkmd_recvfrom(PRFileDesc*,void*,PRInt32,PRIntn,PRNetAddr*,PRUint32*,PRIntervalTime);
PRInt32 xkmd_shutdown(PRFileDesc*,PRIntn);
PRInt32 xkmd_writev(PRFileDesc*,const PRIOVec*,PRInt32,PRIntervalTime);
PRStatus xkmd_getsockname(PRFileDesc*,PRNetAddr*,PRUint32*);
PRStatus xkmd_getpeername(PRFileDesc*,PRNetAddr*,PRUint32*);
PRStatus xkmd_getsockopt(PRFileDesc*,PRInt32,PRInt32,char*,PRInt32*);
PRStatus xkmd_setsockopt(PRFileDesc*,PRInt32,PRInt32,const char*,PRInt32);
PRInt32 xkmd_poll(PRPollDesc*,PRIntn,PRIntervalTime);
void xkmd_make_nonblock(PRFileDesc*);
PRInt32 xkmd_accept_read(PRFileDesc*,PRInt32*,PRNetAddr**,void*,PRInt32,PRIntervalTime);
PRInt32 xkmd_transmitfile(PRFileDesc*,PRFileDesc*,const void*,PRInt32,PRInt32,PRIntervalTime);
PRIntervalTime PR_IntervalNow(void);
PRUint32 PR_IntervalToMilliseconds(PRIntervalTime);

#endif
