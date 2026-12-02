/* Linux-only mock for the real native XKSOCK client. Build/run from root:
 * gcc -x c -std=gnu89 -DNSPR_XKSOCK -ITEST/NATIVE -IPATCH -pthread \
 * PATCH/xksock.c TEST/PIPETST.C -o /tmp/pipetest && /tmp/pipetest
 * Not an OS/2 kernel/ABI test. */
#include <os2.h>
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>
#include "xksock.h"
static __thread int error;
static __thread int owns_mutex;
static pthread_mutex_t ipc=PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t signal_lock=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t signal_cv=PTHREAD_COND_INITIALIZER;
static int busy=8,active,opens,closes,acks,requests,polls,ready,poll_seen;
static int fail_mode,step;
static XksReq request;
int *xk_sock_error(void){return &error;}
APIRET DosCreateMutexSem(PSZ n,HMTX *h,ULONG f,ULONG o)
{(void)n;(void)f;(void)o;*h=1;return 0;}
APIRET DosRequestMutexSem(HMTX h,ULONG t)
{(void)t;assert(h==1&&!owns_mutex);assert(!pthread_mutex_lock(&ipc));owns_mutex=1;return 0;}
APIRET DosReleaseMutexSem(HMTX h)
{assert(h==1&&owns_mutex&&!active);owns_mutex=0;assert(!pthread_mutex_unlock(&ipc));return 0;}
APIRET DosQuerySysInfo(ULONG a,ULONG b,PVOID p,ULONG len)
{struct timeval tv;(void)a;(void)b;assert(len==sizeof(ULONG));gettimeofday(&tv,0);*(ULONG*)p=(ULONG)(tv.tv_sec*1000UL+tv.tv_usec/1000UL);return 0;}
APIRET DosSleep(ULONG ms){assert(!owns_mutex);usleep(ms*1000UL);return 0;}
APIRET DosOpen(PSZ p,HFILE *h,PULONG a,ULONG n,ULONG at,ULONG f,ULONG m,PEAOP2 e)
{
 (void)p;(void)n;(void)at;(void)f;(void)m;(void)e;
 assert(owns_mutex&&!active);
 if(busy){busy--;return 231;}
 if(fail_mode==1)return 5;
 active=1;opens++;step=0;*h=7;*a=1;usleep(100);return 0;
}
APIRET DosWaitNPipe(PSZ p,ULONG ms){(void)p;(void)ms;assert(owns_mutex&&!active);return 0;}
APIRET DosWrite(HFILE h,PVOID p,ULONG len,PULONG n)
{
 assert(h==7&&owns_mutex&&active);
 if(!step){
  assert(len==sizeof(request));
  if(fail_mode==2){*n=0;return 5;}
  memcpy(&request,p,sizeof(request));assert(request.magic==XKS_MAGIC);
  step=1;requests++;
 }else{
  assert(step==2&&len==1&&*(unsigned char*)p==0xa5);
  step=3;acks++;
 }
 *n=len;return 0;
}
APIRET DosRead(HFILE h,PVOID p,ULONG len,PULONG n)
{
 XksRep *r=(XksRep*)p;
 assert(h==7&&owns_mutex&&active&&step==1&&len==sizeof(*r));
 if(fail_mode==3){*n=0;return 5;}
 memset(r,0,sizeof(*r));r->magic=(fail_mode==4)?0:XKS_MAGIC;
 if(request.cmd==XKS_OP_SOCKET)r->status=20;
 if(request.cmd==XKS_OP_SEND){r->status=(int)request.len;ready=1;}
 if(request.cmd==XKS_OP_POLL){
  XksPollFd f[XKS_MAXPOLL];unsigned int i;
  assert(request.port==0);polls++;r->len=request.len*sizeof(XksPollFd);
  memcpy(f,request.data,r->len);
  for(i=0;i<request.len;i++){f[i].revents=ready?XKS_POLLIN:0;if(f[i].revents)r->status++;}
  memcpy(r->data,f,r->len);
  pthread_mutex_lock(&signal_lock);poll_seen=1;pthread_cond_signal(&signal_cv);pthread_mutex_unlock(&signal_lock);
 }
 if(fail_mode==5)r->status=-XKS_EBADF;
 step=2;*n=len;usleep(100);return 0;
}
APIRET DosClose(HFILE h){assert(h==7&&owns_mutex&&active);active=0;closes++;return 0;}
static void *worker(void *arg)
{
 int i,fd;(void)arg;
 for(i=0;i<64;i++){
  fd=xks_socket(XKS_AF_INET,XKS_SOCK_STREAM,0);assert(fd==20&&!error);
  assert(!xks_close(fd)&&!error);
 }
 return 0;
}
static void *blocked_poll(void *arg)
{
 XksPollFd p;(void)arg;p.fd=20;p.events=XKS_POLLIN;p.revents=0;
 assert(xks_poll(&p,1,-1)==1&&p.revents==XKS_POLLIN);return 0;
}
int main(void)
{
 pthread_t workers[4],waiter;int i;XksPollFd p;
 assert(xks_socket(XKS_AF_INET,XKS_SOCK_STREAM,0)==-1&&error==XKS_EIO&&!opens);
 xks_error_init();
 for(i=0;i<4;i++)assert(!pthread_create(&workers[i],0,worker,0));
 for(i=0;i<4;i++)assert(!pthread_join(workers[i],0));
 assert(opens==512&&closes==512&&acks==512&&!busy);
 for(i=1;i<=5;i++){
  fail_mode=i;assert(xks_socket(XKS_AF_INET,XKS_SOCK_STREAM,0)==-1);
  assert(error==(i==5?XKS_EBADF:XKS_EIO));
  fail_mode=0;assert(!xks_close(20));assert(!error);
 }
 p.fd=20;p.events=XKS_POLLIN;p.revents=0;
 assert(xks_poll(&p,1,0)==0&&!p.revents);
 assert(xks_poll(&p,1,45)==0&&!p.revents);
 poll_seen=0;
 assert(!pthread_create(&waiter,0,blocked_poll,0));
 pthread_mutex_lock(&signal_lock);
 while(!poll_seen)pthread_cond_wait(&signal_cv,&signal_lock);
 pthread_mutex_unlock(&signal_lock);
 /* Other thread must be able to send while poll has infinite timeout. */
 assert(xks_send(20,"A",1,0)==1);
 assert(!pthread_join(waiter,0));
 assert(opens==closes&&!active);
 printf("PIPE MOCK PASS workers=4 transactions=%d ACKs=%d polls=%d failure_paths=5 infinite_poll_progress=1\n",opens,acks,polls);
 return 0;
}
