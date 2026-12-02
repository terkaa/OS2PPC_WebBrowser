/* Mozilla M7 OS/2 machine-dependent socket transport via XKSOCK.
 * Opt-in only (NSPR_XKSOCK). No public PR_* functions defined here.
 * Original NSPR manages PRFileDesc, threads, errors and dispatch.
 */
#include "primpl.h"
#include <stdio.h>
#include "xksock.h"
#include <string.h>
#include <limits.h>

static void xk_seterror(int e)
{
 PRInt32 code=PR_IO_ERROR;
 switch(e){
 case XKS_EAGAIN: code=PR_WOULD_BLOCK_ERROR;break;
 case XKS_EINPROGRESS:code=PR_IN_PROGRESS_ERROR;break;
 case XKS_ETIMEDOUT:code=PR_IO_TIMEOUT_ERROR;break;
 case XKS_ECONNREFUSED:code=PR_CONNECT_REFUSED_ERROR;break;
 case XKS_EADDRINUSE:code=PR_ADDRESS_IN_USE_ERROR;break;
 case XKS_ENOTCONN:code=PR_NOT_CONNECTED_ERROR;break;
 case XKS_EBADF:code=PR_BAD_DESCRIPTOR_ERROR;break;
 case XKS_EINVAL:code=PR_INVALID_ARGUMENT_ERROR;break;
 case XKS_ENOTSUP:code=PR_OPERATION_NOT_SUPPORTED_ERROR;break;
 case XKS_ENOPROTOOPT:code=PR_OPERATION_NOT_SUPPORTED_ERROR;break;
 default:break;
 }
 PR_SetError(code,e);
}
static void xk_failed(void){xk_seterror(xks_errno);}
static int xk_ms(PRIntervalTime timeout)
{
 PRUint32 n;
 if(timeout==PR_INTERVAL_NO_TIMEOUT)return -1;
 n=PR_IntervalToMilliseconds(timeout);
 return n>2147483647U?2147483647:(int)n;
}
static int xk_wait(int fd,unsigned short events,PRIntervalTime timeout)
{
 XksPollFd p;
 int rc;
 p.fd=fd;p.events=events;p.revents=0;
 rc=xks_poll(&p,1,xk_ms(timeout));
 if(rc<0){xk_failed();return -1;}
 if(rc==0){PR_SetError(PR_IO_TIMEOUT_ERROR,0);return -1;}
 if(p.revents & XKS_POLLNVAL){xk_seterror(XKS_EBADF);return -1;}
 if(p.revents & XKS_POLLERR){
   int n=0,l=(int)sizeof(n);
   if(xks_getsockopt(fd,XKS_SOL_SOCKET,XKS_SO_ERROR,&n,&l)==0 && n)
     xk_seterror(n);
   else PR_SetError(PR_IO_ERROR,0);
   return -1;
 }
 /* POLLHUP may mean buffered data or ordinary EOF. Always allow recv. */
 if((p.revents & events) || ((events&XKS_POLLIN)&&(p.revents&XKS_POLLHUP)))return 0;
 PR_SetError(PR_IO_ERROR,0);
 return -1;
}
static int xk_remaining(PRIntervalTime start,PRIntervalTime timeout,PRIntervalTime *left)
{
 PRIntervalTime elapsed;
 if(timeout==PR_INTERVAL_NO_TIMEOUT){*left=timeout;return 0;}
 elapsed=PR_IntervalNow()-start;
 if(elapsed>=timeout){PR_SetError(PR_IO_TIMEOUT_ERROR,0);return -1;}
 *left=timeout-elapsed;return 0;
}
static int xk_addr(const PRNetAddr *a,PRUint32 len,struct xks_sockaddr_in *s)
{
 if(!a || len<(PRUint32)sizeof(a->inet) || a->inet.family!=XKS_AF_INET){
  PR_SetError(PR_ADDRESS_NOT_SUPPORTED_ERROR,0);return -1;
 }
 memset(s,0,sizeof(*s));s->sin_family=XKS_AF_INET;
 s->sin_port=a->inet.port;s->sin_addr.s_addr=a->inet.ip;
 return 0;
}
static void xk_outaddr(const struct xks_sockaddr_in *s,PRNetAddr *a)
{
 memset(a,0,sizeof(*a));a->inet.family=s->sin_family;
 a->inet.port=s->sin_port;a->inet.ip=s->sin_addr.s_addr;
}
void _PR_MD_INIT_IO(void) {/* XKSOCK uses the existing named-pipe service. */}
PRInt32 _PR_MD_SOCKET(int family,int type,int protocol)
{
 int s=xks_socket(family,type,protocol);
 if(s<0){xk_failed();return -1;}
 /* NSPR's logical blocking flag is implemented with poll + nonblocking I/O. */
 if(xks_fcntl(s,XKS_F_SETFL,XKS_O_NONBLOCK)<0){
  xk_failed();xks_close(s);return -1;
 }
 return s;
}
PRInt32 _MD_CloseSocket(PRInt32 s)
{int rc=xks_close((int)s);if(rc<0)xk_failed();
 return rc;}
PRInt32 _MD_SocketAvailable(PRFileDesc *fd)
{
 int n=0;
 if(xks_ioctl(fd->secret->md.osfd,XKS_FIONREAD,&n)<0){xk_failed();return -1;}
 return n;
}
PRInt32 _MD_Accept(PRFileDesc *fd,PRNetAddr *addr,PRUint32 *len,PRIntervalTime timeout)
{
 int s,al=(int)sizeof(struct xks_sockaddr_in);
 struct xks_sockaddr_in a;
 PRIntervalTime start=PR_IntervalNow(),left;
 for(;;){
  s=xks_accept(fd->secret->md.osfd,addr?&a:0,addr?&al:0);
  if(s>=0){
   if(xks_fcntl(s,XKS_F_SETFL,XKS_O_NONBLOCK)<0){xk_failed();xks_close(s);return -1;}
   if(addr){if(!len || *len<sizeof(addr->inet)){xks_close(s);PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return -1;}
    xk_outaddr(&a,addr);*len=sizeof(addr->inet);}
   return s;
  }
  if(xks_errno!=XKS_EAGAIN || fd->secret->nonblocking){xk_failed();return -1;}
  if(xk_remaining(start,timeout,&left)<0 || xk_wait(fd->secret->md.osfd,XKS_POLLIN,left)<0)return -1;
 }
}
PRInt32 _PR_MD_CONNECT(PRFileDesc *fd,const PRNetAddr *addr,PRUint32 len,PRIntervalTime timeout)
{
 struct xks_sockaddr_in a;int rc,err=0,errlen=(int)sizeof(err);
 PRIntervalTime start=PR_IntervalNow(),left;
 if(xk_addr(addr,len,&a)<0)return -1;
 rc=xks_connect(fd->secret->md.osfd,&a,sizeof(a));
 {const unsigned char *ip=(const unsigned char *)&a.sin_addr.s_addr;
  fprintf(stderr,"M7SOCK CONNECT %u.%u.%u.%u:%u rc=%d xkerr=%d\n",
   (unsigned int)ip[0],(unsigned int)ip[1],(unsigned int)ip[2],(unsigned int)ip[3],
   (unsigned int)xks_htons(a.sin_port),rc,rc<0?xks_errno:0);
  fflush(stderr);
 }
 if(rc==0)return 0;
 if(xks_errno!=XKS_EINPROGRESS && xks_errno!=XKS_EAGAIN && xks_errno!=XKS_EALREADY){xk_failed();return -1;}
 if(fd->secret->nonblocking){xk_seterror(XKS_EINPROGRESS);return -1;}
 if(xk_remaining(start,timeout,&left)<0 || xk_wait(fd->secret->md.osfd,XKS_POLLOUT,left)<0)return -1;
 if(xks_getsockopt(fd->secret->md.osfd,XKS_SOL_SOCKET,XKS_SO_ERROR,&err,&errlen)<0){xk_failed();return -1;}
 if(err){xk_seterror(err);return -1;}
 return 0;
}
PRInt32 _PR_MD_BIND(PRFileDesc *fd,const PRNetAddr *addr,PRUint32 len)
{
 struct xks_sockaddr_in a;int rc;
 if(xk_addr(addr,len,&a)<0)return -1;
 rc=xks_bind(fd->secret->md.osfd,&a,sizeof(a));
 if(rc<0)xk_failed();
 return rc;
}
PRInt32 _PR_MD_RECV(PRFileDesc *fd,void *buf,PRInt32 amount,PRIntn flags,PRIntervalTime timeout)
{
 int rc;PRIntervalTime start=PR_IntervalNow(),left;
 if(flags || amount<0){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return -1;}
 if(amount==0)return 0;
 for(;;){
  rc=xks_recv(fd->secret->md.osfd,buf,(int)amount,0);
  if(rc>=0)return rc;
  if(xks_errno!=XKS_EAGAIN || fd->secret->nonblocking){xk_failed();return -1;}
  if(xk_remaining(start,timeout,&left)<0 || xk_wait(fd->secret->md.osfd,XKS_POLLIN,left)<0)return -1;
 }
}
PRInt32 _PR_MD_SEND(PRFileDesc *fd,const void *buf,PRInt32 amount,PRIntn flags,PRIntervalTime timeout)
{
 int rc;PRInt32 total=0;const unsigned char *p=(const unsigned char *)buf;
 PRIntervalTime start=PR_IntervalNow(),left;
 if(flags || amount<0){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return -1;}
 if(amount==0)return 0;
 while(total<amount){
  rc=xks_send(fd->secret->md.osfd,p+total,(int)(amount-total),0);
  if(rc>0){total+=rc;if(fd->secret->nonblocking)break;continue;}
  if(rc==0){PR_SetError(PR_IO_ERROR,0);return total?total:-1;}
  if(xks_errno!=XKS_EAGAIN || fd->secret->nonblocking){if(total)return total;xk_failed();return -1;}
  if(xk_remaining(start,timeout,&left)<0 || xk_wait(fd->secret->md.osfd,XKS_POLLOUT,left)<0)return total?total:-1;
 }
 return total;
}
/* XKSOCK currently exposes TCP stream operations, not UDP. */
PRInt32 _PR_MD_SENDTO(PRFileDesc *fd,const void *buf,PRInt32 amount,PRIntn flags,
 const PRNetAddr *addr,PRUint32 addrlen,PRIntervalTime timeout)
{(void)fd;(void)buf;(void)amount;(void)flags;(void)addr;(void)addrlen;(void)timeout;
 PR_SetError(PR_OPERATION_NOT_SUPPORTED_ERROR,0);return -1;}
PRInt32 _PR_MD_RECVFROM(PRFileDesc *fd,void *buf,PRInt32 amount,PRIntn flags,
 PRNetAddr *addr,PRUint32 *addrlen,PRIntervalTime timeout)
{(void)fd;(void)buf;(void)amount;(void)flags;(void)addr;(void)addrlen;(void)timeout;
 PR_SetError(PR_OPERATION_NOT_SUPPORTED_ERROR,0);return -1;}
PRInt32 _PR_MD_WRITEV(PRFileDesc *fd,const PRIOVec *iov,PRInt32 count,PRIntervalTime timeout)
{
 PRInt32 i,n,total=0;
 for(i=0;i<count;i++){
  n=_PR_MD_SEND(fd,iov[i].iov_base,iov[i].iov_len,0,timeout);
  if(n<0)return total?total:-1;
  total+=n;if(n<iov[i].iov_len)break;
 }
 return total;
}
PRInt32 _PR_MD_SHUTDOWN(PRFileDesc *fd,PRIntn how)
{int rc=xks_shutdown(fd->secret->md.osfd,how);if(rc<0)xk_failed();
 return rc;}
static PRStatus xk_name(PRFileDesc *fd,PRNetAddr *addr,PRUint32 *len,int peer)
{
 struct xks_sockaddr_in a;int n=sizeof(a),rc;
 if(!addr||!len||*len<sizeof(addr->inet)){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 if(peer)rc=xks_getpeername(fd->secret->md.osfd,&a,&n);
 else rc=xks_getsockname(fd->secret->md.osfd,&a,&n);
 if(rc<0){xk_failed();return PR_FAILURE;}
 xk_outaddr(&a,addr);*len=sizeof(addr->inet);return PR_SUCCESS;
}
PRStatus _PR_MD_GETSOCKNAME(PRFileDesc *fd,PRNetAddr *addr,PRUint32 *len)
{return xk_name(fd,addr,len,0);}
PRStatus _PR_MD_GETPEERNAME(PRFileDesc *fd,PRNetAddr *addr,PRUint32 *len)
{return xk_name(fd,addr,len,1);}
static int xk_opt(PRInt32 level,PRInt32 opt,int *l,int *o)
{
 /* Mozilla platform constants can differ from XKSOCK's wire constants. */
 if(level==SOL_SOCKET){
  *l=XKS_SOL_SOCKET;
  if(opt==SO_ERROR)*o=XKS_SO_ERROR;
  else if(opt==SO_TYPE)*o=XKS_SO_TYPE;
  else if(opt==SO_RCVBUF)*o=XKS_SO_RCVBUF;
  else if(opt==SO_SNDBUF)*o=XKS_SO_SNDBUF;
  else return -1;
  return 0;
 }
#ifdef TCP_NODELAY
 if(level==IPPROTO_TCP && opt==TCP_NODELAY){*l=XKS_IPPROTO_TCP_LVL;*o=XKS_TCP_NODELAY;return 0;}
#endif
 return -1;
}
PRStatus _PR_MD_GETSOCKOPT(PRFileDesc *fd,PRInt32 level,PRInt32 option,char *value,PRInt32 *len)
{
 int l,o,n,sz=(int)sizeof(n);
 if(!len || !value || *len<(PRInt32)sizeof(n)){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 if(xk_opt(level,option,&l,&o)<0){PR_SetError(PR_OPERATION_NOT_SUPPORTED_ERROR,0);return PR_FAILURE;}
 if(xks_getsockopt(fd->secret->md.osfd,l,o,&n,&sz)<0){xk_failed();return PR_FAILURE;}
 memcpy(value,&n,sizeof(n));*len=sizeof(n);return PR_SUCCESS;
}
PRStatus _PR_MD_SETSOCKOPT(PRFileDesc *fd,PRInt32 level,PRInt32 option,const char *value,PRInt32 len)
{
 int l,o,n;
 if(!value || len!=(PRInt32)sizeof(n)){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 if(xk_opt(level,option,&l,&o)<0){PR_SetError(PR_OPERATION_NOT_SUPPORTED_ERROR,0);return PR_FAILURE;}
 memcpy(&n,value,sizeof(n));
 if(xks_setsockopt(fd->secret->md.osfd,l,o,&n,sizeof(n))<0){xk_failed();return PR_FAILURE;}
 return PR_SUCCESS;
}
void _MD_MakeNonblock(PRFileDesc *f){(void)f;} /* set during socket creation */
/* Used by original NSPR PR_GetConnectStatus for a nonblocking socket. */
void _PR_XK_MAP_ERROR(int err){xk_seterror(err);}
