/* Native PM main-thread one-shot implementation of original M7 nsITimer. */
#define INCL_PM
#include <os2.h>
#include "NSITIMFB.H"
#include "NSITIMB2.H"
#include "NSERROR.H"
static HAB hab=0; static HWND wnd=0; static ULONG serial=1000;
class PMTimer; static PMTimer* head=0;
class PMTimer: public nsITimer {
public:
  NS_DECL_ISUPPORTS
  PMTimer():next(0),id(0),delay(0),func(0),closure(0),cb(0){NS_INIT_REFCNT();}
  virtual ~PMTimer(){if(cb)cb->Release();}
  PMTimer* next; ULONG id; PRUint32 delay; nsTimerCallbackFunc func; void* closure; nsITimerCallback* cb;
  nsresult Arm(){if(!wnd)return NS_ERROR_FAILURE;ULONG n=++serial;if(n>30000)n=serial=1000;for(PMTimer* t=head;t;t=t->next)if(t->id==n)return NS_ERROR_FAILURE;
    id=WinStartTimer(hab,wnd,n,delay?delay:1);if(!id)return NS_ERROR_FAILURE; AddRef();next=head;head=this;return NS_OK;}
  virtual void Cancel(){if(!id)return; WinStopTimer(hab,wnd,id);PMTimer** t=&head;while(*t && *t!=this)t=&(*t)->next;if(*t)*t=next;next=0;id=0;Release();}
  virtual nsresult Init(nsTimerCallbackFunc f,void* c,PRUint32 d){Cancel();if(cb){cb->Release();cb=0;}func=f;closure=c;delay=d;return Arm();}
  virtual nsresult Init(nsITimerCallback* c,PRUint32 d){Cancel();if(c)c->AddRef();if(cb)cb->Release();cb=c;func=0;closure=0;delay=d;return Arm();}
  virtual PRUint32 GetDelay(){return delay;}
  virtual void SetDelay(PRUint32 d){PRBool active=id!=0;Cancel();delay=d;if(active)Arm();}
  virtual void* GetClosure(){return closure;}
};
NS_IMPL_ADDREF(PMTimer)
NS_IMPL_RELEASE(PMTimer)
NS_IMETHODIMP PMTimer::QueryInterface(REFNSIID iid,void** out){if(!out)return NS_ERROR_NULL_POINTER;*out=0;if(!iid.Equals(nsITimer::GetIID())&&!iid.Equals(nsISupports::GetIID()))return NS_NOINTERFACE;*out=(nsITimer*)this;AddRef();return NS_OK;}
nsresult NS_NewTimer(nsITimer** out){if(!out)return NS_ERROR_NULL_POINTER;*out=new PMTimer;if(!*out)return NS_ERROR_OUT_OF_MEMORY;(*out)->AddRef();return NS_OK;}
void M7TimerStart(unsigned long a,unsigned long w){hab=(HAB)a;wnd=(HWND)w;}
int M7TimerDispatch(unsigned long id){for(PMTimer* t=head;t;t=t->next)if(t->id==id){t->AddRef();t->Cancel();if(t->func)t->func(t,t->closure);else if(t->cb){nsITimerCallback* c=t->cb;c->AddRef();c->Notify(t);c->Release();}t->Release();return 1;}return 0;}
void M7TimerStop(){while(head)head->Cancel();wnd=0;hab=0;}
