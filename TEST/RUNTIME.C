/* Integration regression for native NSPR PowerPC adapter. C89. */
#include "primpl.h"
#include "pratom.h"
#include "prmon.h"
#include "obsolete/prsem.h"
#include "prlong.h"
static PRLock *lock;
static PRMonitor *mon;
static PRSemaphore *sem;
static PRCallOnceType once;
static int moncounter,initcalls;
static PRStatus oncefn(void){initcalls++;return PR_SUCCESS;}
static PRCondVar *cv;
static PRUintn private_index;
static int started,proceed,finished,bad,destructed;
#define WORKERS 4
#ifdef XK_MD_NATIVE
#define LOOPS 16
#else
#define LOOPS 120
#endif
static void dtor(void *p){
 PR_Lock(lock);destructed++;PR_Unlock(lock);
 free(p);
}
static void worker(void *arg)
{
 int i;PRFileDesc *fd;
 int *v=(int*)malloc(sizeof(int));
 (void)arg;
 if(!v){PR_Lock(lock);bad++;PR_Unlock(lock);return;}
 *v=23;
 if(PR_SetThreadPrivate(private_index,v)!=PR_SUCCESS){PR_Lock(lock);bad++;PR_Unlock(lock);return;}
 PR_SetError(PR_INVALID_ARGUMENT_ERROR,3456);
 if(PR_GetError()!=PR_INVALID_ARGUMENT_ERROR || PR_GetOSError()!=3456){PR_Lock(lock);bad++;PR_Unlock(lock);}
 PR_Lock(lock);started++;PR_NotifyAllCondVar(cv);
 while(!proceed){
  if(PR_WaitCondVar(cv,PR_SecondsToInterval(6))!=PR_SUCCESS){bad++;break;}
 }
 PR_Unlock(lock);
 for(i=0;i<LOOPS;i++){
  if(PR_CallOnce(&once,oncefn)!=PR_SUCCESS){PR_Lock(lock);bad++;PR_Unlock(lock);}
  if(PR_WaitSem(sem)!=PR_SUCCESS){PR_Lock(lock);bad++;PR_Unlock(lock);break;}
  PR_EnterMonitor(mon);PR_EnterMonitor(mon);
  moncounter++;
  PR_ExitMonitor(mon);PR_ExitMonitor(mon);
  PR_PostSem(sem);
  fd=PR_NewTCPSocket();
  if(!fd){PR_Lock(lock);bad++;PR_Unlock(lock);break;}
  if(PR_Close(fd)!=PR_SUCCESS){PR_Lock(lock);bad++;PR_Unlock(lock);break;}
 }
 if(PR_GetThreadPrivate(private_index)!=v){PR_Lock(lock);bad++;PR_Unlock(lock);}
 PR_Lock(lock);finished++;PR_NotifyAllCondVar(cv);PR_Unlock(lock);
}
static int network_check(const char *h)
{
 PRHostEnt e;PRNetAddr a;char buf[1024],out[24];PRIntn next=0,count=0;
 if(PR_GetHostByName(h,buf,sizeof(buf),&e)!=PR_SUCCESS){
  printf("M7RTH DNS FAIL host=%s PRerr=%ld OSerr=%ld\n",h,(long)PR_GetError(),(long)PR_GetOSError());
  return 1;
 }
 do{
  next=PR_EnumerateHostEnt(next,&e,80,&a);
  if(PR_NetAddrToString(&a,out,sizeof(out))!=PR_SUCCESS)return 1;
  printf("M7RTH DNS host=%s ip=%s\n",h,out);
  count++;
 }while(next && count<4);
 return count?0:1;
}
int main(int argc,char **argv)
{
 PRThread *threads[WORKERS];int i;
 PR_Init(PR_USER_THREAD,PR_PRIORITY_NORMAL,0);
 lock=PR_NewLock();cv=PR_NewCondVar(lock);mon=PR_NewMonitor();sem=PR_NewSem(2);
 if(!lock || !cv || !mon || !sem){puts("M7RTH setup failed");return 2;}
 if(PR_NewThreadPrivateIndex(&private_index,dtor)!=PR_SUCCESS)return 3;
 {PRNetAddr invalid;
  if(PR_StringToNetAddr("999.1.2.3",&invalid)==PR_SUCCESS)return 4;
 }
 for(i=0;i<WORKERS;i++){
  threads[i]=PR_CreateThread(PR_USER_THREAD,worker,NULL,PR_PRIORITY_NORMAL,
   PR_GLOBAL_THREAD,PR_JOINABLE_THREAD,65536);
  if(!threads[i]){printf("M7RTH create failed n=%d prerr=%ld\n",i,(long)PR_GetError());return 5;}
 }
 PR_Lock(lock);
 while(started<WORKERS){if(PR_WaitCondVar(cv,PR_SecondsToInterval(6))!=PR_SUCCESS){bad++;break;}}
 proceed=1;PR_NotifyAllCondVar(cv);PR_Unlock(lock);
 for(i=0;i<WORKERS;i++)if(PR_JoinThread(threads[i])!=PR_SUCCESS)bad++;
 if(moncounter!=WORKERS*LOOPS || initcalls!=1 || PR_GetValueSem(sem)!=2)bad++;
 PR_EnterMonitor(mon);PR_EnterMonitor(mon);
 if(PR_Wait(mon,PR_MillisecondsToInterval(1))!=PR_FAILURE || PR_GetError()!=PR_IO_TIMEOUT_ERROR)bad++;
 if(PR_ExitMonitor(mon)!=PR_SUCCESS || PR_ExitMonitor(mon)!=PR_SUCCESS)bad++;
 if(started!=WORKERS || finished!=WORKERS || destructed!=WORKERS || bad){
  printf("M7RTH FAIL started=%d finished=%d dtors=%d bad=%d\n",started,finished,destructed,bad);
  return 6;
 }
 PR_Lock(lock);
 if(PR_WaitCondVar(cv,PR_MillisecondsToInterval(10))!=PR_FAILURE || PR_GetError()!=PR_IO_TIMEOUT_ERROR)bad++;
 PR_Unlock(lock);
 if(network_check("localhost"))bad++;
 if(network_check("127.0.0.1"))bad++;
 if(argc>1 && network_check(argv[1]))bad++;
 {PRTime now=PR_Now();
  if(LL_IS_ZERO(now))bad++;
 }
 if(PR_Interrupt(PR_GetCurrentThread())!=PR_SUCCESS)bad++;
 if(PR_Sleep(PR_MillisecondsToInterval(1))!=PR_FAILURE || PR_GetError()!=PR_PENDING_INTERRUPT_ERROR)bad++;
 PR_ClearInterrupt();
 PR_DestroyCondVar(cv);PR_DestroyLock(lock);
 PR_DestroyMonitor(mon);PR_DestroySem(sem);
 if(bad){printf("M7RTH FAIL bad=%d\n",bad);return 7;}
 printf("M7RTH OK threads=%d sockets=%d dtors=%d tls=1 locks=1 cv=1 timeout=1 mon=1 sem=1 once=1 netdb=1\n",
  WORKERS,WORKERS*LOOPS,destructed);
 return 0;
}
