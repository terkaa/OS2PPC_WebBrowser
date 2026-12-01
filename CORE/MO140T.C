/* Monitor and counting semaphore adapter for M7 NSPR public API. */
#include "primpl.h"
#include "prmon.h"
#include "obsolete/prsem.h"
/* Guard protects logical recursive ownership. Entrants and notification
 * waiters use separate condition queues. The guard is never held across
 * user code. The release/acquire of the guard publishes monitor data. */
struct PRMonitor {
 PRLock *guard;
 PRCondVar *entry;
 PRCondVar *cv;
 PRThread *owner;
 PRUintn depth;
 PRUintn entrants;
};
struct PRSemaphore {PRLock *lock;PRCondVar *cv;PRUintn count;};
PRMonitor *PR_NewMonitor(void)
{
 PRMonitor *m=(PRMonitor*)calloc(1,sizeof(*m));
 if(!m)return NULL;
 m->guard=PR_NewLock();
 if(m->guard){m->entry=PR_NewCondVar(m->guard);m->cv=PR_NewCondVar(m->guard);}
 if(!m->guard || !m->entry || !m->cv){
  if(m->cv)PR_DestroyCondVar(m->cv);
  if(m->entry)PR_DestroyCondVar(m->entry);
  if(m->guard)PR_DestroyLock(m->guard);
  free(m);return NULL;
 }
 return m;
}
void PR_DestroyMonitor(PRMonitor *m)
{
 if(!m)return;
 PR_DestroyCondVar(m->cv);PR_DestroyCondVar(m->entry);
 PR_DestroyLock(m->guard);free(m);
}
/* Entering a monitor is not interruptible. Preserve pending interrupts
 * across the interruptible condition wait used only under contention. */
static void monitor_acquire(PRMonitor *m,PRThread *self)
{
 PRUint32 pending=0;
 while(m->owner && m->owner!=self){
  if(self->flags&_PR_INTERRUPT){pending=_PR_INTERRUPT;self->flags&=~_PR_INTERRUPT;}
  m->entrants++;
  if(PR_WaitCondVar(m->entry,PR_INTERVAL_NO_TIMEOUT)!=PR_SUCCESS &&
     PR_GetError()==PR_PENDING_INTERRUPT_ERROR)pending=_PR_INTERRUPT;
  m->entrants--;
 }
 self->flags|=pending;
 m->owner=self;
}
void PR_EnterMonitor(PRMonitor *m)
{
 PRThread *self;
 if(!m)return;
 self=XK_Thread();PR_Lock(m->guard);
 monitor_acquire(m,self);m->depth++;
 PR_Unlock(m->guard);
}
PRStatus PR_ExitMonitor(PRMonitor *m)
{
 PRThread *self;
 if(!m){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 self=XK_Thread();PR_Lock(m->guard);
 if(m->owner!=self || !m->depth){
  PR_Unlock(m->guard);PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;
 }
 if(--m->depth==0){m->owner=NULL;if(m->entrants)PR_NotifyAllCondVar(m->entry);}
 return PR_Unlock(m->guard);
}
PRStatus PR_Wait(PRMonitor *m,PRIntervalTime ticks)
{
 PRStatus rc;PRUintn depth;PRThread *self;PRErrorCode err;PRInt32 os;
 if(!m){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 self=XK_Thread();PR_Lock(m->guard);
 if(m->owner!=self || !m->depth){
  PR_Unlock(m->guard);PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;
 }
 depth=m->depth;m->depth=0;m->owner=NULL;
 if(m->entrants)PR_NotifyAllCondVar(m->entry);
 rc=PR_WaitCondVar(m->cv,ticks);
 err=PR_GetError();os=PR_GetOSError();
 monitor_acquire(m,self);m->depth=depth;
 PR_Unlock(m->guard);PR_SetError(err,os);return rc;
}
PRStatus PR_Notify(PRMonitor *m)
{
 PRStatus rc;
 if(!m){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 PR_Lock(m->guard);
 if(m->owner!=XK_Thread() || !m->depth){
  PR_Unlock(m->guard);PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;
 }
 rc=PR_NotifyCondVar(m->cv);PR_Unlock(m->guard);return rc;
}
PRStatus PR_NotifyAll(PRMonitor *m)
{
 PRStatus rc;
 if(!m){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 PR_Lock(m->guard);
 if(m->owner!=XK_Thread() || !m->depth){
  PR_Unlock(m->guard);PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;
 }
 rc=PR_NotifyAllCondVar(m->cv);PR_Unlock(m->guard);return rc;
}
PRSemaphore *PR_NewSem(PRUintn value)
{
 PRSemaphore *s=(PRSemaphore*)calloc(1,sizeof(*s));
 if(!s)return NULL;
 s->lock=PR_NewLock();if(s->lock)s->cv=PR_NewCondVar(s->lock);
 if(!s->lock || !s->cv){if(s->lock)PR_DestroyLock(s->lock);free(s);return NULL;}
 s->count=value;return s;
}
void PR_DestroySem(PRSemaphore *s)
{
 if(!s)return;
 PR_DestroyCondVar(s->cv);PR_DestroyLock(s->lock);free(s);
}
PRStatus PR_WaitSem(PRSemaphore *s)
{
 PRStatus rc=PR_SUCCESS;
 if(!s){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 PR_Lock(s->lock);
 while(!s->count){rc=PR_WaitCondVar(s->cv,PR_INTERVAL_NO_TIMEOUT);if(rc!=PR_SUCCESS)break;}
 if(rc==PR_SUCCESS)s->count--;
 PR_Unlock(s->lock);return rc;
}
void PR_PostSem(PRSemaphore *s)
{
 if(!s)return;
 PR_Lock(s->lock);s->count++;PR_NotifyCondVar(s->cv);PR_Unlock(s->lock);
}
PRUintn PR_GetValueSem(PRSemaphore *s)
{
 PRUintn v;
 if(!s)return 0;
 PR_Lock(s->lock);v=s->count;PR_Unlock(s->lock);return v;
}

/* NSPR private monitor APIs required by Mozilla's original PLEVENT.C.
 * The public adapter already manages monitor ownership and recursion. */
PRMonitor *PR_NewNamedMonitor(const char *name)
{
 (void)name;
 return PR_NewMonitor();
}
PRIntn PR_GetMonitorEntryCount(PRMonitor *m)
{
 PRIntn count=0;
 if(!m)return 0;
 PR_Lock(m->guard);
 if(m->owner==XK_Thread())count=(PRIntn)m->depth;
 PR_Unlock(m->guard);
 return count;
}
