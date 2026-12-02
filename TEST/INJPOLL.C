/* Host-only xks_poll shim: ensure public Mozilla PR_Poll drains EOF when
 * XKSOCK reports HUP alone or POLLIN|HUP. Never compile for OS/2 PPC.
 */
#include <stdlib.h>
#include <string.h>
#include "xksock.h"
int host_basepoll(XksPollFd*,int,int);
int xks_poll(XksPollFd *p,int n,int ms)
{
 int rc=host_basepoll(p,n,ms),i;
 const char *mode=getenv("M7_INJ");
 if(rc<=0 || !mode)return rc;
 for(i=0;i<n;i++){
  if((p[i].events&XKS_POLLIN) && (p[i].revents&XKS_POLLIN)){
   if(strcmp(mode,"HUP")==0)p[i].revents=(p[i].revents&~XKS_POLLIN)|XKS_POLLHUP;
   if(strcmp(mode,"INHUP")==0)p[i].revents|=XKS_POLLHUP;
  }
 }
 return rc;
}
