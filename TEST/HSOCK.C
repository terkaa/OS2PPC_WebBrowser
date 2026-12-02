/* POSIX test shim, never included in PowerPC executable. */
#define _POSIX_C_SOURCE 200809L
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/poll.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "xksock.h"
#ifdef NSPR_XKSOCK
static __thread int xks_local_errno;
int *xks_error_ptr(void){return &xks_local_errno;}
void xks_error_init(void){}
#else
int xks_errno;
#endif
static int xks_eph_fd=-1; /* host-only bind(0) failure injection */
unsigned short xks_htons(unsigned short n){return htons(n);}
unsigned int xks_inet_addr(const char *s){return inet_addr(s);}
int xks_socket(int f,int t,int p){int n=socket(f,t,p);if(n<0)xks_errno=errno;return n;}
int xks_fcntl(int f,int op,int val){int old=fcntl(f,F_GETFL,0);int r;if(old<0)return -1;if(op==XKS_F_SETFL)r=fcntl(f,F_SETFL,(val&XKS_O_NONBLOCK)?(old|O_NONBLOCK):(old&~O_NONBLOCK));else r=old;if(r<0)xks_errno=errno;return r;}
int xks_connect(int fd,const struct xks_sockaddr_in *a,int len){struct sockaddr_in b;int r;(void)len;memset(&b,0,sizeof(b));b.sin_family=AF_INET;b.sin_port=a->sin_port;b.sin_addr.s_addr=a->sin_addr.s_addr;r=connect(fd,(struct sockaddr *)&b,sizeof(b));if(r<0)xks_errno=(errno==EINPROGRESS)?XKS_EINPROGRESS:errno;return r;}
int xks_poll(XksPollFd *p,int n,int ms)
{
 struct pollfd q[64];int i,r,count=0;
 const char *force=getenv("XK_TEST_POLL_EVENT");
 unsigned short forced=0;
 if(getenv("XK_TEST_POLL_TIMEOUT")){
  for(i=0;i<n;i++)p[i].revents=0;
  return 0;
 }
 /* Host-only deterministic event injection for PR_Poll flag regression. */
 if(force){
  if(!strcmp(force,"HUP"))forced=XKS_POLLHUP;
  else if(!strcmp(force,"INHUP"))forced=XKS_POLLIN|XKS_POLLHUP;
  else if(!strcmp(force,"ERR"))forced=XKS_POLLERR;
  else if(!strcmp(force,"NVAL"))forced=XKS_POLLNVAL;
  else if(!strcmp(force,"INERR"))forced=XKS_POLLIN|XKS_POLLERR;
  else {xks_errno=XKS_EINVAL;return -1;}
  /* Inject only read polls, not PR_Connect's write-completion poll. */
  for(i=0;i<n;i++){
   p[i].revents=(p[i].fd>=0 && (p[i].events&XKS_POLLIN))?forced:0;
   if(p[i].revents)count++;
  }
  if(count)return count;
 }
 for(i=0;i<n;i++){
  q[i].fd=p[i].fd;q[i].events=0;q[i].revents=0;
  if(p[i].events&XKS_POLLOUT)q[i].events|=POLLOUT;
  if(p[i].events&XKS_POLLIN)q[i].events|=POLLIN;
  q[i].events|=POLLERR;
 }
 r=poll(q,n,ms);
 if(r<0){xks_errno=errno;return -1;}
 for(i=0;i<n;i++){
  p[i].revents=0;
  if(q[i].revents&POLLOUT)p[i].revents|=XKS_POLLOUT;
  if(q[i].revents&POLLIN)p[i].revents|=XKS_POLLIN;
  if(q[i].revents&POLLERR)p[i].revents|=XKS_POLLERR;
  if(q[i].revents&POLLHUP)p[i].revents|=XKS_POLLHUP;
  if(q[i].revents&POLLNVAL)p[i].revents|=XKS_POLLNVAL;
 }
 return r;
}
int xks_getsockopt(int fd,int lev,int opt,int *v,int *l)
{socklen_t n=(socklen_t)*l;int l2=SOL_SOCKET,o2=SO_ERROR,r;
 if(lev==XKS_IPPROTO_TCP_LVL && opt==XKS_TCP_NODELAY){l2=IPPROTO_TCP;o2=TCP_NODELAY;}
 else if(opt==XKS_SO_RCVBUF)o2=SO_RCVBUF;
 else if(opt==XKS_SO_SNDBUF)o2=SO_SNDBUF;
 r=getsockopt(fd,l2,o2,v,&n);*l=(int)n;if(r<0)xks_errno=errno;return r;}
int xks_setsockopt(int fd,int lev,int opt,const int *v,int len)
{struct timeval_placeholder {long a;long b;} t;int l2=SOL_SOCKET,o2=SO_ERROR,r;
 if(opt==XKS_SO_RCVTIMEO){t.a=*v/1000;t.b=(*v%1000)*1000;
 return setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&t,sizeof(t));}
 if(lev==XKS_IPPROTO_TCP_LVL && opt==XKS_TCP_NODELAY){l2=IPPROTO_TCP;o2=TCP_NODELAY;}
 else if(opt==XKS_SO_RCVBUF)o2=SO_RCVBUF;
 else if(opt==XKS_SO_SNDBUF)o2=SO_SNDBUF;
 else return 0;
 r=setsockopt(fd,l2,o2,v,(socklen_t)len);if(r<0)xks_errno=errno;return r;}
int xks_send(int fd,const void *b,int n,int flags){int r=(int)send(fd,b,n,flags);if(r<0)xks_errno=errno;return r;}
int xks_recv(int fd,void *b,int n,int flags){int r=(int)recv(fd,b,n,flags);if(r<0)xks_errno=errno;return r;}
int xks_close(int fd){if(fd==xks_eph_fd)xks_eph_fd=-1;return close(fd);}

int xks_getsockname(int fd,struct xks_sockaddr_in *a,int *len)
{struct sockaddr_in b; socklen_t l=sizeof(b);int rc;
 if(*len<(int)sizeof(*a))return -1;
 rc=getsockname(fd,(struct sockaddr *)&b,&l);
 if(rc<0){xks_errno=errno;return -1;}
 memset(a,0,sizeof(*a));a->sin_family=XKS_AF_INET;
 a->sin_port=b.sin_port;a->sin_addr.s_addr=b.sin_addr.s_addr;*len=(int)sizeof(*a);return 0;}
int xks_getpeername(int fd,struct xks_sockaddr_in *a,int *len)
{struct sockaddr_in b; socklen_t l=sizeof(b);int rc;
 if(*len<(int)sizeof(*a))return -1;
 rc=getpeername(fd,(struct sockaddr *)&b,&l);
 if(rc<0){xks_errno=errno;return -1;}
 memset(a,0,sizeof(*a));a->sin_family=XKS_AF_INET;
 a->sin_port=b.sin_port;a->sin_addr.s_addr=b.sin_addr.s_addr;*len=(int)sizeof(*a);return 0;}
int xks_bind(int fd,const struct xks_sockaddr_in *a,int len)
{struct sockaddr_in b;int r;(void)len;
 if(a->sin_port==0 && getenv("XK_TEST_EPH_BIND")){xks_errno=XKS_EINVAL;return -1;}
 memset(&b,0,sizeof(b));b.sin_family=AF_INET;b.sin_port=a->sin_port;b.sin_addr.s_addr=a->sin_addr.s_addr;
 r=bind(fd,(struct sockaddr *)&b,sizeof(b));if(r<0)xks_errno=errno;
 else if(a->sin_port==0 && getenv("XK_TEST_EPH_LISTEN"))xks_eph_fd=fd;
 return r;}
int xks_listen(int fd,int backlog){int r;
 if(fd==xks_eph_fd && getenv("XK_TEST_EPH_LISTEN")){xks_errno=XKS_EINVAL;return -1;}
 r=listen(fd,backlog);if(r<0)xks_errno=errno;return r;}
int xks_accept(int fd,struct xks_sockaddr_in *a,int *len)
{struct sockaddr_in b;socklen_t l=sizeof(b);int r=accept(fd,(struct sockaddr *)&b,&l);
 if(r<0){xks_errno=errno;return r;}
 if(a&&len&&*len>=(int)sizeof(*a)){memset(a,0,sizeof(*a));a->sin_family=XKS_AF_INET;a->sin_port=b.sin_port;a->sin_addr.s_addr=b.sin_addr.s_addr;*len=(int)sizeof(*a);}
 return r;}
int xks_ioctl(int fd,unsigned int cmd,int *arg)
{int n=0;
 if(cmd==XKS_FIONREAD){if(ioctl(fd,FIONREAD,&n)<0){xks_errno=errno;return -1;}*arg=n;return 0;}
 xks_errno=XKS_ENOTSUP;return -1;}
int xks_shutdown(int fd,int how){int r=shutdown(fd,how);if(r<0)xks_errno=errno;return r;}

/* Linux-only simulation of TCPSTACK's resolve RPC; NOT an OS/2 resolver. */
int xks_resolve(const char *name,unsigned char *out,int max)
{
 static const unsigned char a[8]={10,10,20,30,10,10,20,31};
 if(!name || !out || max<1){xks_errno=XKS_EINVAL;return -1;}
 if(strcmp(name,"xk.test")){xks_errno=XKS_ENOTSUP;return -1;}
 if(max>2)max=2;
 memcpy(out,a,(size_t)(max*4));return max;
}
