/* M7 NSPR networking integration scaffold.
 * Preserves original M7 prsocket.c, priometh.c and prlayer.c API/method
 * dispatch. This single-threaded bootstrap is NOT a complete NSPR runtime.
 * NPL 1.1 applies to original Mozilla sources; this file is new glue.
 */
#include "primpl.h"
#include "prlong.h"
extern void _PR_InitCMon(void);
PRBool _pr_initialized=PR_FALSE;
#ifdef XK_MD_NATIVE
static HMTX ntp_lock;
static int ntp_lock_ready=0,ntp_valid=0;
static unsigned int ntp_sec,ntp_ms;
static ULONG ntp_tick;
extern int xks_ntp_time(unsigned int *,unsigned int *);
/* Called by the HTTPS adapter before NSS initialization. No IPC in PR_Now. */
PRStatus M7_SyncUTC(void)
{
 unsigned int sec,ms;ULONG tick;
 if(!ntp_lock_ready){PR_SetError(PR_IO_ERROR,0);return PR_FAILURE;}
 if(xks_ntp_time(&sec,&ms)<0){PR_SetError(PR_IO_ERROR,xks_errno);return PR_FAILURE;}
 if(DosQuerySysInfo(QSV_MS_COUNT,QSV_MS_COUNT,&tick,sizeof(tick)) ||
    DosRequestMutexSem(ntp_lock,SEM_INDEFINITE_WAIT)){
    PR_SetError(PR_IO_ERROR,0);return PR_FAILURE;}
 ntp_sec=sec;ntp_ms=ms;ntp_tick=tick;ntp_valid=1;
 (void)DosReleaseMutexSem(ntp_lock);
 return PR_SUCCESS;
}
#endif
PRLogModuleInfo *_pr_io_lm=0;
PRFileDesc *_pr_stdin=0,*_pr_stdout=0,*_pr_stderr=0;
void _PR_ImplicitInitialization(void)
{
 if(_pr_initialized)return;
 _PR_XK_THREAD_INIT();
 xks_error_init();
#ifdef XK_MD_NATIVE
 if(DosCreateMutexSem((PSZ)0,&ntp_lock,0,0)==0)ntp_lock_ready=1;
#endif
 _pr_initialized=PR_TRUE;
 _PR_InitAtomic();
 _PR_InitLayerCache();
 _PR_InitFdCache();
 _PR_XK_ONCE_INIT();
 xkmd_init_io();
 /* The original PR_CEnterMonitor uses the monitor-cache hash and lock.
    Without _PR_InitCMon(), RegisterService dereferences hash_buckets=NULL. */
 _PR_InitCMon();
}
PRFileDesc *PR_AllocFileDesc(PRInt32 osfd,const PRIOMethods *methods)
{
 PRFileDesc *fd=_PR_Getfd();
 if(!fd){PR_SetError(PR_OUT_OF_MEMORY_ERROR,0);return NULL;}
 fd->methods=methods;
 fd->secret->state=_PR_FILEDESC_OPEN;
 fd->secret->md.osfd=osfd;
 return fd;
}
void PR_FreeFileDesc(PRFileDesc *fd){_PR_Putfd(fd);}
/* Public initialization entry points: only a single-threaded bootstrap. */
void PR_Init(PRThreadType type,PRThreadPriority priority,PRUintn maxPTDs)
{
 (void)type;(void)priority;(void)maxPTDs;
 _PR_ImplicitInitialization();
}
PRBool PR_Initialized(void){return _pr_initialized;}
PRStatus PR_Cleanup(void){return PR_SUCCESS;} /* active worker join is caller responsibility */
PRIntn PR_Initialize(PRPrimordialFn root,PRIntn argc,char **argv,PRUintn maxPTDs)
{PR_Init(PR_USER_THREAD,PR_PRIORITY_NORMAL,maxPTDs);return root?root(argc,argv):-1;}
PRBool PR_VersionCheck(const char *v){return v && !strncmp(v,"3.1",3)?PR_TRUE:PR_FALSE;}
PRThread *PR_GetCurrentThread(void){return XK_Thread();}
PRInt32 PR_Poll(PRPollDesc *pds,PRIntn count,PRIntervalTime timeout)
{
 if(!_pr_initialized)_PR_ImplicitInitialization();
 return xkmd_poll(pds,count,timeout);
}
void PR_SetError(PRErrorCode code,PRInt32 oscode)
{
 PRThread *t=XK_Thread(); t->errorCode=code;t->osErrorCode=oscode;
}
PRErrorCode PR_GetError(void){return XK_Thread()->errorCode;}
PRInt32 PR_GetOSError(void){return XK_Thread()->osErrorCode;}
void PR_ClearError(void){PR_SetError(0,0);}
void *PR_Malloc(PRUint32 n){return malloc(n);}
void *PR_Calloc(PRUint32 n, PRUint32 sz){return calloc(n,sz);}
void *PR_Realloc(void *p,PRUint32 n){return realloc(p,n);}
void PR_Free(void *p){free(p);}
PRBool _PR_Obsolete(const char *a,const char *b){(void)a;(void)b;return PR_FALSE;}
char *PR_GetEnv(const char *name){return getenv(name);}
#ifdef XK_MD_NATIVE
PRIntervalTime PR_IntervalNow(void)
{
 ULONG m=0;DosQuerySysInfo(QSV_MS_COUNT,QSV_MS_COUNT,&m,sizeof(m));
 return (PRIntervalTime)m;
}
PRStatus PR_Sleep(PRIntervalTime ticks)
{
 if(ticks==PR_INTERVAL_NO_TIMEOUT){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 if(XK_Thread()->flags&_PR_INTERRUPT){XK_Thread()->flags&=~_PR_INTERRUPT;PR_SetError(PR_PENDING_INTERRUPT_ERROR,0);return PR_FAILURE;}
 DosSleep(ticks);return PR_SUCCESS;
}
#else
PRIntervalTime PR_IntervalNow(void)
{
 struct timeval tv;
 gettimeofday(&tv,0);
 return (PRIntervalTime)(tv.tv_sec*1000UL+tv.tv_usec/1000UL);
}
PRStatus PR_Sleep(PRIntervalTime ticks)
{
 if(ticks==PR_INTERVAL_NO_TIMEOUT){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 if(XK_Thread()->flags&_PR_INTERRUPT){XK_Thread()->flags&=~_PR_INTERRUPT;PR_SetError(PR_PENDING_INTERRUPT_ERROR,0);return PR_FAILURE;}
 usleep(ticks*1000U);return PR_SUCCESS;
}
#endif
PRIntervalTime PR_MillisecondsToInterval(PRUint32 t){return t;}
PRIntervalTime PR_SecondsToInterval(PRUint32 t){return t*1000U;}
PRIntervalTime PR_MicrosecondsToInterval(PRUint32 t){return (t+999U)/1000U;}
PRUint32 PR_IntervalToMilliseconds(PRIntervalTime t){return t;}
PRUint32 XK_IntervalToSeconds(PRIntervalTime t){return t/1000U;}
PRUint32 PR_IntervalToMicroseconds(PRIntervalTime t){return t*1000U;}
PRIntervalTime PR_TicksPerSecond(void){return 1000U;}
PRStatus PR_InitializeNetAddr(PRNetAddrValue val,PRUint16 port,PRNetAddr *out)
{
 PRUint32 oldip;
 if(!out){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 if(val!=PR_IpAddrNull && val!=PR_IpAddrAny && val!=PR_IpAddrLoopback)
 {PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 oldip=out->inet.ip;
 memset(out,0,sizeof(*out));
 out->inet.family=AF_INET;
 out->inet.port=xks_htons(port);
 if(val==PR_IpAddrLoopback)out->inet.ip=xks_inet_addr("127.0.0.1");
 else if(val==PR_IpAddrNull)out->inet.ip=oldip;
 else out->inet.ip=0;
 return PR_SUCCESS;
}
PRInt32 xkmd_listen(PRFileDesc *fd,PRIntn backlog)
{
 int rc=xks_listen(fd->secret->md.osfd,backlog);
 if(rc<0)PR_SetError(PR_IO_ERROR,xks_errno);
 return rc;
}
/* Older PR_SetSockOpt and PR_GetSockOpt use a different option enum
 * than level/optname: support the common integer socket options. */
PRStatus _PR_MapOptionName(PRSockOption opt,PRInt32 *level,PRInt32 *name)
{
 if(!level || !name)return PR_FAILURE;
 switch(opt){
 case PR_SockOpt_NoDelay: *level=IPPROTO_TCP;*name=TCP_NODELAY;return PR_SUCCESS;
 case PR_SockOpt_RecvBufferSize:*level=SOL_SOCKET;*name=SO_RCVBUF;return PR_SUCCESS;
 case PR_SockOpt_SendBufferSize:*level=SOL_SOCKET;*name=SO_SNDBUF;return PR_SUCCESS;
 default:PR_SetError(PR_OPERATION_NOT_SUPPORTED_ERROR,0);return PR_FAILURE;
 }
}
PRStatus _PR_SocketGetSocketOption(PRFileDesc *fd,PRSocketOptionData *data)
{
 PRInt32 lev,opt,len=(PRInt32)sizeof(PRInt32),num;
 if(!fd || !data){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 if(data->option==PR_SockOpt_Nonblocking){data->value.non_blocking=fd->secret->nonblocking;return PR_SUCCESS;}
 if(_PR_MapOptionName(data->option,&lev,&opt)!=PR_SUCCESS)return PR_FAILURE;
 if(xkmd_getsockopt(fd,lev,opt,(char*)&num,&len)!=PR_SUCCESS)return PR_FAILURE;
 if(data->option==PR_SockOpt_NoDelay)data->value.no_delay=(num!=0);
 else if(data->option==PR_SockOpt_RecvBufferSize)data->value.recv_buffer_size=num;
 else if(data->option==PR_SockOpt_SendBufferSize)data->value.send_buffer_size=num;
 return PR_SUCCESS;
}
PRStatus _PR_SocketSetSocketOption(PRFileDesc *fd,const PRSocketOptionData *data)
{
 PRInt32 lev,opt,num;
 if(!fd || !data){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 if(data->option==PR_SockOpt_Nonblocking){fd->secret->nonblocking=data->value.non_blocking;return PR_SUCCESS;}
 if(_PR_MapOptionName(data->option,&lev,&opt)!=PR_SUCCESS)return PR_FAILURE;
 if(data->option==PR_SockOpt_NoDelay)num=data->value.no_delay;
 else if(data->option==PR_SockOpt_RecvBufferSize)num=data->value.recv_buffer_size;
 else if(data->option==PR_SockOpt_SendBufferSize)num=data->value.send_buffer_size;
 else return PR_FAILURE;
 return xkmd_setsockopt(fd,lev,opt,(const char*)&num,sizeof(num));
}

PRTime PR_Now(void)
{
 PRTime result,sec,million,frac;
 PRUint32 fraction=0;
#ifdef XK_MD_NATIVE
 DATETIME d;
 ULONG now,elapsed;
 unsigned int whole,millis;
 if(ntp_lock_ready && DosRequestMutexSem(ntp_lock,SEM_INDEFINITE_WAIT)==0){
  if(ntp_valid && DosQuerySysInfo(QSV_MS_COUNT,QSV_MS_COUNT,&now,sizeof(now))==0){
   elapsed=now-ntp_tick;
   millis=ntp_ms+(unsigned int)(elapsed%1000UL);
   whole=ntp_sec+(unsigned int)(elapsed/1000UL)+millis/1000U;
   fraction=(millis%1000U)*1000U;
   (void)DosReleaseMutexSem(ntp_lock);
   LL_UI2L(sec,whole);LL_UI2L(million,1000000U);LL_UI2L(frac,fraction);
   LL_MUL(result,sec,million);LL_ADD(result,result,frac);return result;
  }
  (void)DosReleaseMutexSem(ntp_lock);
 }
 if(DosGetDateTime(&d)==0)fraction=(PRUint32)d.hundredths*10000U;
#else
 struct timeval v;
 gettimeofday(&v,NULL);
 fraction=(PRUint32)v.tv_usec;
#endif
 LL_I2L(sec,(PRInt32)time(NULL));
 LL_UI2L(million,1000000U);
 LL_UI2L(frac,fraction);
 LL_MUL(result,sec,million);
 LL_ADD(result,result,frac);
 return result;
}
