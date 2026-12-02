/* Process-wide NSPR PR_CallOnce serialization. */
#include "primpl.h"
#include "prinit.h"
static PRLock *once_lock;
static PRCondVar *once_cv;
void _PR_XK_ONCE_INIT(void)
{
 if(once_lock)return;
 once_lock=PR_NewLock();once_cv=PR_NewCondVar(once_lock);
 if(!once_lock || !once_cv)abort();
}
PRStatus PR_CallOnce(PRCallOnceType *once,PRCallOnceFN fn)
{
 PRStatus result;
 if(!once || !fn){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 if(!_pr_initialized)_PR_ImplicitInitialization();
 PR_Lock(once_lock);
 while(once->inProgress)PR_WaitCondVar(once_cv,PR_INTERVAL_NO_TIMEOUT);
 if(once->initialized){result=once->status;PR_Unlock(once_lock);return result;}
 once->inProgress=1;PR_Unlock(once_lock);
 result=fn();
 PR_Lock(once_lock);
 once->status=result;once->initialized=1;once->inProgress=0;
 PR_NotifyAllCondVar(once_cv);PR_Unlock(once_lock);
 return result;
}

/* NSS requires the same once synchronization with a callback argument. */
typedef PRStatus (PR_CALLBACK *PRCallOnceWithArgFN)(void *);
PRStatus PR_CallOnceWithArg(PRCallOnceType *once, PRCallOnceWithArgFN fn, void *arg)
{
 PRStatus result;
 if(!once || !fn){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 if(!_pr_initialized)_PR_ImplicitInitialization();
 PR_Lock(once_lock);
 while(once->inProgress)PR_WaitCondVar(once_cv,PR_INTERVAL_NO_TIMEOUT);
 if(once->initialized){result=once->status;PR_Unlock(once_lock);return result;}
 once->inProgress=1;PR_Unlock(once_lock);
 result=fn(arg);
 PR_Lock(once_lock);
 once->status=result;once->initialized=1;once->inProgress=0;
 PR_NotifyAllCondVar(once_cv);PR_Unlock(once_lock);
 return result;
}
