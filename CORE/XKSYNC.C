/* Mutexes and condition variables for interim NSPR/OS2 PPC bridge.
 * Native uses OS/2 mutex semaphores and a private event per waiter to
 * avoid missed notifications. Host regressions use pthread primitives.
 */
#include "primpl.h"
#ifndef XK_MD_NATIVE
#include <sys/time.h>
#endif
typedef struct XKWaiter XKWaiter;
struct XKWaiter {
 XKWaiter *next;
 int signaled;
#ifdef XK_MD_NATIVE
 HEV event;
#else
 pthread_cond_t event;
#endif
};
struct PRLock {
#ifdef XK_MD_NATIVE
 HMTX mutex;
#else
 pthread_mutex_t mutex;
#endif
 PRThread *owner;
};
struct PRCondVar {PRLock *lock;XKWaiter *head,*tail;};
PRLock *PR_NewLock(void)
{
 PRLock *l=(PRLock*)calloc(1,sizeof(*l));int rc;
 if(!l)return NULL;
#ifdef XK_MD_NATIVE
 rc=DosCreateMutexSem(NULL,&l->mutex,0,FALSE);
#else
 rc=pthread_mutex_init(&l->mutex,NULL);
#endif
 if(rc){free(l);PR_SetError(PR_INSUFFICIENT_RESOURCES_ERROR,rc);return NULL;}
 return l;
}
void PR_DestroyLock(PRLock *l)
{
 if(!l)return;
#ifdef XK_MD_NATIVE
 DosCloseMutexSem(l->mutex);
#else
 pthread_mutex_destroy(&l->mutex);
#endif
 free(l);
}
void PR_Lock(PRLock *l)
{
 if(!l)return;
#ifdef XK_MD_NATIVE
 DosRequestMutexSem(l->mutex,SEM_INDEFINITE_WAIT);
#else
 pthread_mutex_lock(&l->mutex);
#endif
 l->owner=XK_Thread();
}
PRStatus PR_Unlock(PRLock *l)
{
 int rc;
 if(!l || l->owner!=XK_Thread()){
  PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;
 }
 l->owner=NULL;
#ifdef XK_MD_NATIVE
 rc=DosReleaseMutexSem(l->mutex);
#else
 rc=pthread_mutex_unlock(&l->mutex);
#endif
 if(rc){PR_SetError(PR_IO_ERROR,rc);return PR_FAILURE;}
 return PR_SUCCESS;
}
PRCondVar *PR_NewCondVar(PRLock *l)
{
 PRCondVar *c;
 if(!l){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return NULL;}
 c=(PRCondVar*)calloc(1,sizeof(*c));
 if(!c){PR_SetError(PR_OUT_OF_MEMORY_ERROR,0);return NULL;}
 c->lock=l;return c;
}
void PR_DestroyCondVar(PRCondVar *c)
{
 if(!c)return;
 /* Call only after all waiters exit. */
 if(c->head){PR_SetError(PR_INVALID_STATE_ERROR,0);return;}
 free(c);
}
static void xk_wake(XKWaiter *w)
{
 w->signaled=1;
#ifdef XK_MD_NATIVE
 DosPostEventSem(w->event);
#else
 pthread_cond_signal(&w->event);
#endif
}
PRStatus PR_NotifyCondVar(PRCondVar *c)
{
 if(!c || c->lock->owner!=XK_Thread()){
  PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;
 }
 {XKWaiter *w=c->head;while(w && w->signaled)w=w->next;
  if(w)xk_wake(w);}
 return PR_SUCCESS;
}
PRStatus PR_NotifyAllCondVar(PRCondVar *c)
{
 XKWaiter *w;
 if(!c || c->lock->owner!=XK_Thread()){
  PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;
 }
 for(w=c->head;w;w=w->next)if(!w->signaled)xk_wake(w);
 return PR_SUCCESS;
}
PRStatus PR_WaitCondVar(PRCondVar *c,PRIntervalTime ticks)
{
 XKWaiter w,*p;int rc=0,signaled;
 PRLock *l;
 if(!c || c->lock->owner!=XK_Thread()){
  PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;
 }
 if(XK_Thread()->flags&_PR_INTERRUPT){
  XK_Thread()->flags&=~_PR_INTERRUPT;
  PR_SetError(PR_PENDING_INTERRUPT_ERROR,0);return PR_FAILURE;
 }
 l=c->lock;memset(&w,0,sizeof(w));
#ifdef XK_MD_NATIVE
 rc=DosCreateEventSem(NULL,&w.event,0,FALSE);
#else
 rc=pthread_cond_init(&w.event,NULL);
#endif
 if(rc){PR_SetError(PR_INSUFFICIENT_RESOURCES_ERROR,rc);return PR_FAILURE;}
 if(c->tail)c->tail->next=&w;else c->head=&w;
 c->tail=&w;
#ifdef XK_MD_NATIVE
 PR_Unlock(l);
 rc=DosWaitEventSem(w.event,ticks==PR_INTERVAL_NO_TIMEOUT?SEM_INDEFINITE_WAIT:(ULONG)ticks);
 PR_Lock(l);
#else
 l->owner=NULL;
 if(ticks==PR_INTERVAL_NO_TIMEOUT){
  while(!w.signaled && rc==0)rc=pthread_cond_wait(&w.event,&l->mutex);
 }else if(ticks!=PR_INTERVAL_NO_WAIT){
  struct timespec ts;struct timeval now;
  gettimeofday(&now,NULL);
  ts.tv_sec=now.tv_sec+(time_t)(ticks/1000U);
  ts.tv_nsec=(long)now.tv_usec*1000L+(long)(ticks%1000U)*1000000L;
  if(ts.tv_nsec>=1000000000L){ts.tv_sec++;ts.tv_nsec-=1000000000L;}
  while(!w.signaled && rc==0)rc=pthread_cond_timedwait(&w.event,&l->mutex,&ts);
 }
 l->owner=XK_Thread();
#endif
 /* Remove our stack waiter before returning; notifier holds the same lock. */
 p=c->head;
 if(p==&w)c->head=w.next;
 else {while(p && p->next!=&w)p=p->next;if(p)p->next=w.next;}
 if(c->tail==&w)c->tail=p==&w?NULL:p;
 signaled=w.signaled;
#ifdef XK_MD_NATIVE
 DosCloseEventSem(w.event);
#else
 pthread_cond_destroy(&w.event);
#endif
 if(XK_Thread()->flags&_PR_INTERRUPT){
  XK_Thread()->flags&=~_PR_INTERRUPT;
  PR_SetError(PR_PENDING_INTERRUPT_ERROR,0);return PR_FAILURE;
 }
 if(!signaled){PR_SetError(PR_IO_TIMEOUT_ERROR,rc);return PR_FAILURE;}
 return PR_SUCCESS;
}
