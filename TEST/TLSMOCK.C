/* Linux-only POSIX emulation of the OS/2 APIs used by XKTHRED.C.
 * Tests the native #ifdef branch, not the actual PPC kernel ABI.
 */
#include "primpl.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NWORK 12
static __thread TID current_tid;
static __thread TIB tib;
static __thread TIB2 tib2;
static pthread_mutex_t id_guard=PTHREAD_MUTEX_INITIALIZER;
static ULONG new_tid=1;
typedef struct Spawn {
 TID tid;
 PFNTHREAD start;
 ULONG arg;
 pthread_t handle;
 struct Spawn *next;
} Spawn;
static Spawn *spawns;
static int errors,dtors;
/* Emulate OS/2 PPC reclaiming a finished TID before DosWaitThread. */
static int reaped_309;
typedef struct MockEvent {
 pthread_mutex_t mutex;
 pthread_cond_t ready;
 int signaled;
} MockEvent;
APIRET DosCreateEventSem(PSZ name,HEV *handle,ULONG flags,ULONG state)
{
 MockEvent *e=(MockEvent*)malloc(sizeof(*e));
 (void)name;(void)flags;
 if(!e)return 8;
 pthread_mutex_init(&e->mutex,NULL);
 pthread_cond_init(&e->ready,NULL);
 e->signaled=!!state;
 *handle=(HEV)e;return 0;
}
APIRET DosPostEventSem(HEV handle)
{
 MockEvent *e=(MockEvent*)handle;
 pthread_mutex_lock(&e->mutex);
 e->signaled=1;
 pthread_cond_broadcast(&e->ready);
 pthread_mutex_unlock(&e->mutex);
 return 0;
}
APIRET DosWaitEventSem(HEV handle,ULONG timeout)
{
 MockEvent *e=(MockEvent*)handle;
 (void)timeout;
 pthread_mutex_lock(&e->mutex);
 while(!e->signaled)pthread_cond_wait(&e->ready,&e->mutex);
 pthread_mutex_unlock(&e->mutex);
 return 0;
}
APIRET DosCloseEventSem(HEV handle)
{
 MockEvent *e=(MockEvent*)handle;
 pthread_cond_destroy(&e->ready);
 pthread_mutex_destroy(&e->mutex);
 free(e);return 0;
}
static pthread_mutex_t check_lock=PTHREAD_MUTEX_INITIALIZER;
PRBool _pr_initialized=PR_FALSE;
void _PR_ImplicitInitialization(void){_PR_XK_THREAD_INIT();_pr_initialized=PR_TRUE;}
void PR_SetError(PRErrorCode e,PRInt32 os){PRThread *t=XK_Thread();t->errorCode=e;t->osErrorCode=os;}
APIRET DosGetInfoBlocks(PTIB *out,PPIB *pib)
{
 if(!current_tid)current_tid=1;
 tib2.tib2_ultid=current_tid;tib.tib_ptib2=&tib2;
 *out=&tib;*pib=0;return 0;
}
APIRET DosCreateMutexSem(PSZ name,HMTX *h,ULONG attr,ULONG owner)
{
 pthread_mutex_t *p;
 (void)name;(void)attr;(void)owner;
 p=(pthread_mutex_t*)malloc(sizeof(*p));if(!p)return 1;
 if(pthread_mutex_init(p,NULL))return 1;
 *h=(HMTX)p;return 0;
}
APIRET DosRequestMutexSem(HMTX h,ULONG timeout)
{(void)timeout;return pthread_mutex_lock((pthread_mutex_t*)h)!=0;}
APIRET DosReleaseMutexSem(HMTX h)
{return pthread_mutex_unlock((pthread_mutex_t*)h)!=0;}
static void *run_native(void *p)
{
 Spawn *s=(Spawn*)p;
 current_tid=s->tid;
 s->start(s->arg);
 return NULL;
}
APIRET DosCreateThread(TID *tid,PFNTHREAD fn,ULONG arg,ULONG flags,ULONG stack)
{
 Spawn *s=(Spawn*)calloc(1,sizeof(*s));
 (void)flags;(void)stack;
 if(!s)return 1;
 pthread_mutex_lock(&id_guard);
 s->tid=(TID)(++new_tid);
 s->start=fn;s->arg=arg;s->next=spawns;spawns=s;
 pthread_mutex_unlock(&id_guard);
 *tid=s->tid;
 if(pthread_create(&s->handle,NULL,run_native,s))return 1;
 return 0;
}
APIRET DosWaitThread(TID *tid,ULONG wait)
{
 Spawn *s,*p=0;
 (void)wait;
 pthread_mutex_lock(&id_guard);
 for(s=spawns;s;s=s->next){if(s->tid==*tid)break;p=s;}
 if(!s){pthread_mutex_unlock(&id_guard);return 1;}
 if(p)p->next=s->next;else spawns=s->next;
 pthread_mutex_unlock(&id_guard);
 if(pthread_join(s->handle,NULL)){free(s);return 1;}
 free(s);reaped_309++;return 309UL;
}
APIRET DosSleep(ULONG ms){(void)ms;return 0;}
static void note_fail(void){pthread_mutex_lock(&check_lock);errors++;pthread_mutex_unlock(&check_lock);}
static void tpd_destroy(void *v){free(v);pthread_mutex_lock(&check_lock);dtors++;pthread_mutex_unlock(&check_lock);}
static PRUintn key;
static void worker(void *arg)
{
 unsigned long id=(unsigned long)arg;
 int *mine;
 PRThread *self=XK_Thread();
 (void)self;
 mine=(int*)malloc(sizeof(*mine));if(!mine){note_fail();return;}
 *mine=(int)id;
 if(PR_SetThreadPrivate(key,mine)!=PR_SUCCESS)note_fail();
 *xks_error_ptr()=(int)(1000+id);
 PR_SetError(PR_INVALID_ARGUMENT_ERROR,(int)(2000+id));
 {unsigned long spin;for(spin=0;spin<10000;spin++){
   if(*xks_error_ptr()!=(int)(1000+id))note_fail();
   if(XK_Thread()->errorCode!=PR_INVALID_ARGUMENT_ERROR)note_fail();
   if(XK_Thread()->osErrorCode!=(int)(2000+id))note_fail();
   if(PR_GetThreadPrivate(key)!=mine)note_fail();
 }}
}
int main(void)
{
 PRThread *t[NWORK];int i;
 _PR_XK_THREAD_INIT();_pr_initialized=PR_TRUE;
 *xks_error_ptr()=777;
 if(PR_NewThreadPrivateIndex(&key,tpd_destroy)!=PR_SUCCESS)return 1;
 for(i=0;i<NWORK;i++){
  t[i]=PR_CreateThread(PR_USER_THREAD,worker,(void*)(unsigned long)(i+1),
    PR_PRIORITY_NORMAL,PR_GLOBAL_THREAD,PR_JOINABLE_THREAD,65536);
  if(!t[i])return 2;
 }
 for(i=0;i<NWORK;i++)if(PR_JoinThread(t[i])!=PR_SUCCESS)return 3;
 if(*xks_error_ptr()!=777)note_fail();
 if(dtors!=NWORK)note_fail();
 printf("NATIVE TIB2 REGISTRY %s threads=%d destructors=%d errors=%d simulated309=%d\n",
     errors?"FAIL":"PASS",NWORK,dtors,errors,reaped_309);
 if(reaped_309!=NWORK)return 5;
 return errors!=0;
}
