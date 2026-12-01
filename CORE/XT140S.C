/* NSPR-compatible OS/2 PPC thread and TLS adapter. New code, not original M7. */
#include "primpl.h"
#ifndef XK_MD_NATIVE
#include <sched.h>
#endif
#ifdef XK_MD_NATIVE
/*
 * OS/2 PowerPC does not provide a linkable DosAllocThreadLocalMemory in
 * the user's SDK.  Use the supported TIB2 thread identifier and a protected
 * registry instead.  The current thread never frees its record while it
 * is using it.  NSPR-owned workers unregister before exit.
 * Initialization is done by PR_Init on the primordial thread.
 */
typedef struct XKReg {
 TID tid;
 PRThread *thread;
 struct XKReg *next;
} XKReg;
static XKReg *xk_registry;
static HMTX xk_reg_lock;
static PRThread mainthread;
static PRThreadPrivateDTOR destructors[XK_TPD_MAX];
static PRUintn next_tpd;
static HMTX tpd_lock;
static int xk_reg_ready;
static TID xk_current_tid(void)
{
 PTIB tib=0;
 PPIB pib=0;
 if(DosGetInfoBlocks(&tib,&pib)!=0 || !tib || !tib->tib_ptib2)
  abort();
 return (TID)tib->tib_ptib2->tib2_ultid;
}
static void xk_reg_enter(void)
{
 if(DosRequestMutexSem(xk_reg_lock,SEM_INDEFINITE_WAIT)!=0) abort();
}
static void xk_reg_leave(void)
{
 if(DosReleaseMutexSem(xk_reg_lock)!=0) abort();
}
/* May be called with NULL at NSPR worker exit. */
static void xk_set_thread(PRThread *t)
{
 TID tid=xk_current_tid();
 XKReg *r,*prev;
 xk_reg_enter();
 prev=0;
 for(r=xk_registry;r;r=r->next){
  if(r->tid==tid)break;
  prev=r;
 }
 if(!t){
  if(r){
   if(prev)prev->next=r->next;
   else xk_registry=r->next;
   free(r);
  }
 }else if(r){
  r->thread=t;
 }else{
  r=(XKReg*)malloc(sizeof(*r));
  if(!r){xk_reg_leave();abort();}
  r->tid=tid;r->thread=t;r->next=xk_registry;
  xk_registry=r;
 }
 xk_reg_leave();
}
void _PR_XK_THREAD_INIT(void)
{
 if(xk_reg_ready)return;
 if(DosCreateMutexSem(NULL,&xk_reg_lock,0,FALSE)!=0)abort();
 if(DosCreateMutexSem(NULL,&tpd_lock,0,FALSE)!=0)abort();
 memset(&mainthread,0,sizeof(mainthread));
 mainthread.priority=PR_PRIORITY_NORMAL;
 mainthread.scope=PR_GLOBAL_THREAD;
 mainthread.type=PR_USER_THREAD;
 mainthread.state=PR_UNJOINABLE_THREAD;
 mainthread.tid=xk_current_tid();
 xk_reg_ready=1;
 xk_set_thread(&mainthread);
}
PRThread *XK_Thread(void)
{
 TID tid;
 XKReg *r;
 PRThread *t;
 if(!xk_reg_ready)_PR_XK_THREAD_INIT();
 tid=xk_current_tid();
 /* The primordial thread record has process lifetime; unlike worker
  * records it is never removed or freed. No registry lock needed. */
 if(tid==mainthread.tid)return &mainthread;
 xk_reg_enter();
 for(r=xk_registry;r;r=r->next){
  if(r->tid==tid){
   t=r->thread;
   xk_reg_leave();
   return t;
  }
 }
 /* A thread created outside NSPR may call NSPR APIs.  Such threads
  * retain their record until process termination (no exit hook).
  */
 t=(PRThread*)calloc(1,sizeof(*t));
 r=(XKReg*)malloc(sizeof(*r));
 if(!t || !r){free(t);free(r);xk_reg_leave();abort();}
 t->tid=tid;t->priority=PR_PRIORITY_NORMAL;
 t->scope=PR_GLOBAL_THREAD;
 t->type=PR_USER_THREAD;
 t->state=PR_UNJOINABLE_THREAD;
 r->tid=tid;r->thread=t;r->next=xk_registry;
 xk_registry=r;
 xk_reg_leave();
 return t;
}
static void xk_tpd_enter(void){DosRequestMutexSem(tpd_lock,SEM_INDEFINITE_WAIT);}
static void xk_tpd_leave(void){DosReleaseMutexSem(tpd_lock);}
static void APIENTRY xk_thread_start(ULONG p)
{
 PRThread *t=(PRThread*)p;
 xk_set_thread(t);
 t->start(t->arg);
 _PR_XK_EXIT_TPD(t);
 xk_set_thread(NULL);
 if(t->state==PR_UNJOINABLE_THREAD){
  if(t->exit_event)(void)DosCloseEventSem(t->exit_event);
  free(t);
 }else{
  /* Last access to t; signal after all TPD destructors and registry cleanup.
   * DosWaitThread can return 309 if OS/2 already reaped this native TID. */
  (void)DosPostEventSem(t->exit_event);
 }
}
#else
static pthread_key_t xk_tls_key;
static pthread_once_t xk_tls_once=PTHREAD_ONCE_INIT;
static PRThread mainthread;
static PRThreadPrivateDTOR destructors[XK_TPD_MAX];
static PRUintn next_tpd;
static pthread_mutex_t tpd_lock=PTHREAD_MUTEX_INITIALIZER;
static void xk_tls_make(void){if(pthread_key_create(&xk_tls_key,NULL))abort();}
void _PR_XK_THREAD_INIT(void)
{
 pthread_once(&xk_tls_once,xk_tls_make);
 if (!pthread_getspecific(xk_tls_key)){
  memset(&mainthread,0,sizeof(mainthread));
  mainthread.tid=pthread_self();mainthread.priority=PR_PRIORITY_NORMAL;
  mainthread.scope=PR_GLOBAL_THREAD;mainthread.type=PR_USER_THREAD;
  mainthread.state=PR_UNJOINABLE_THREAD;
  pthread_setspecific(xk_tls_key,&mainthread);
 }
}
PRThread *XK_Thread(void)
{
 PRThread *t;
 pthread_once(&xk_tls_once,xk_tls_make);
 t=(PRThread*)pthread_getspecific(xk_tls_key);
 if(!t){
  t=(PRThread*)calloc(1,sizeof(*t));if(!t)abort();
  t->tid=pthread_self();t->priority=PR_PRIORITY_NORMAL;
  t->scope=PR_GLOBAL_THREAD;t->state=PR_UNJOINABLE_THREAD;
  pthread_setspecific(xk_tls_key,t);
 }
 return t;
}
static void xk_set_thread(PRThread *t){pthread_setspecific(xk_tls_key,t);}
static void xk_tpd_enter(void){pthread_mutex_lock(&tpd_lock);}
static void xk_tpd_leave(void){pthread_mutex_unlock(&tpd_lock);}
static void *xk_thread_start(void *p)
{
 PRThread *t=(PRThread*)p;
 xk_set_thread(t);
 t->start(t->arg);
 _PR_XK_EXIT_TPD(t);
 xk_set_thread(NULL);
 if(t->state==PR_UNJOINABLE_THREAD)free(t);
 return NULL;
}
#endif
void _PR_XK_EXIT_TPD(PRThread *t)
{
 PRUintn i;
 for(i=0;i<XK_TPD_MAX;i++){
  void *v=t->tpd[i];
  if(v && destructors[i]){t->tpd[i]=NULL;destructors[i](v);}
 }
}
PRThread *PR_CreateThread(PRThreadType type, void (*start)(void *),void *arg,
 PRThreadPriority priority,PRThreadScope scope,PRThreadState state,PRUint32 stackSize)
{
 PRThread *t;int rc;
 if(!start || (state!=PR_JOINABLE_THREAD && state!=PR_UNJOINABLE_THREAD)){
  PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return NULL;
 }
 if(!_pr_initialized)_PR_ImplicitInitialization();
 t=(PRThread*)calloc(1,sizeof(*t));if(!t){PR_SetError(PR_OUT_OF_MEMORY_ERROR,0);return NULL;}
 t->start=start;t->arg=arg;t->priority=priority;
 t->type=type;t->scope=scope;t->state=state;t->created=PR_TRUE;
#ifdef XK_MD_NATIVE
 {TID tid=0;
  rc=DosCreateEventSem((PSZ)0,&t->exit_event,0,FALSE);
  if(rc){free(t);PR_SetError(PR_INSUFFICIENT_RESOURCES_ERROR,rc);return NULL;}
  rc=DosCreateThread(&tid,xk_thread_start,(ULONG)t,0,
    (ULONG)(stackSize?stackSize:65536UL));t->tid=tid;
  if(rc)(void)DosCloseEventSem(t->exit_event);
 }
#else
 {pthread_attr_t attr;pthread_attr_init(&attr);
  if(stackSize>=16384)pthread_attr_setstacksize(&attr,(size_t)stackSize);
  if(state==PR_UNJOINABLE_THREAD)pthread_attr_setdetachstate(&attr,PTHREAD_CREATE_DETACHED);
  rc=pthread_create(&t->tid,&attr,xk_thread_start,t);
  pthread_attr_destroy(&attr);}
#endif
 if(rc){free(t);PR_SetError(PR_INSUFFICIENT_RESOURCES_ERROR,rc);return NULL;}
 return t;
}
PRStatus PR_JoinThread(PRThread *t)
{
 int rc;
 if(!t || !t->created || t->state!=PR_JOINABLE_THREAD || t->joined || t==XK_Thread()){
  PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;
 }
 t->joined=PR_TRUE;
#ifdef XK_MD_NATIVE
 {TID tid=t->tid;
  /* Portable join completion even when the finished OS/2 thread's TID
   * disappears before DosWaitThread is called. Never accept 309 without
   * observing our own worker-completion event first. */
  rc=DosWaitEventSem(t->exit_event,SEM_INDEFINITE_WAIT);
  if(!rc){
   int wrc=DosWaitThread(&tid,DCWW_WAIT);
   if(wrc && wrc!=309UL)rc=wrc; /* ERROR_INVALID_THREADID: already reaped */
  }
  if(!rc)(void)DosCloseEventSem(t->exit_event);
 }
#else
 rc=pthread_join(t->tid,NULL);
#endif
 if(rc){t->joined=PR_FALSE;PR_SetError(PR_IO_ERROR,rc);return PR_FAILURE;}
 free(t);return PR_SUCCESS;
}
PRThreadPriority PR_GetThreadPriority(const PRThread *t){return t?t->priority:PR_PRIORITY_NORMAL;}
void PR_SetThreadPriority(PRThread *t,PRThreadPriority p)
{
 if(t && p>=PR_PRIORITY_LOW && p<=PR_PRIORITY_URGENT)t->priority=p;
 /* Priority is advisory in this interim port; OS2 scheduler unchanged. */
}
PRThreadScope PR_GetThreadScope(const PRThread *t){return t?t->scope:PR_GLOBAL_THREAD;}
PRThreadType PR_GetThreadType(const PRThread *t){return t?t->type:PR_USER_THREAD;}
PRThreadState PR_GetThreadState(const PRThread *t){return t?t->state:PR_UNJOINABLE_THREAD;}
PRStatus PR_NewThreadPrivateIndex(PRUintn *index,PRThreadPrivateDTOR dtor)
{
 if(!index){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 if(!_pr_initialized)_PR_ImplicitInitialization();
 xk_tpd_enter();
 if(next_tpd>=XK_TPD_MAX){xk_tpd_leave();PR_SetError(PR_INSUFFICIENT_RESOURCES_ERROR,0);return PR_FAILURE;}
 *index=next_tpd;destructors[next_tpd++]=dtor;
 xk_tpd_leave();return PR_SUCCESS;
}
PRStatus PR_SetThreadPrivate(PRUintn i,void *v)
{
 PRThread *t=XK_Thread();void *old;
 if(i>=next_tpd){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 old=t->tpd[i];t->tpd[i]=NULL;
 if(old && destructors[i])destructors[i](old);
 t->tpd[i]=v;return PR_SUCCESS;
}
void *PR_GetThreadPrivate(PRUintn i){return i<next_tpd?XK_Thread()->tpd[i]:NULL;}
PRStatus PR_Interrupt(PRThread *t)
{
 if(!t){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 t->flags|=_PR_INTERRUPT;return PR_SUCCESS;
}
void PR_ClearInterrupt(void){XK_Thread()->flags&=~_PR_INTERRUPT;}
PRStatus PR_Yield(void)
{
#ifdef XK_MD_NATIVE
 DosSleep(0);
#else
 sched_yield();
#endif
 return PR_SUCCESS;
}

/* Thread-local socket errors share the NSPR thread record.  This removes
 * the second unavailable OS/2 TLS allocation from XKSOCK.C. */
int *xk_sock_error(void){return &XK_Thread()->socket_error;}
void xk_sock_ipcdiag(unsigned int stage,unsigned long native_rc)
{
 PRThread *t=XK_Thread();
 t->socket_ipc_stage=stage;
 t->socket_ipc_rc=native_rc;
}
