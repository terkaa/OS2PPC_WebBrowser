/* Mozilla M7 prsocket.c + priometh.c + prlayer.c test.
 * This test uses public NSPR PR_* calls (not XKSOCK's xks_send/recv).
 * Usage: M7PR.EXE HOST-OR-IPv4 PORT /PATH OUTPUT [1|2|3]
 * Requests two independent HTTP/1.0 responses by default.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nspr.h"
#include "xksock.h"
#define MAXREQ 2
#define BUFSZ 1024
static PRFileDesc *fd[MAXREQ];
static PRInt32 total[MAXREQ], polls=0,hups=0,closed=0;
static char preview[5];
static FILE *saved;
static int fail(int code,const char *msg)
{
 printf("M7PR %02d %s PRerr=%ld OSerr=%ld\n",code,msg,(long)PR_GetError(),(long)PR_GetOSError());
 return code;
}
int main(int argc,char **argv)
{
 PRNetAddr a;
 PRSocketOptionData opt;
 PRPollDesc p[MAXREQ];
 int n=2,i,loops=0,rc,port,nbtest=0,nbwait=0;PRInt32 r;
 PRNetAddr local,peer; PRDescIdentity lid; PRFileDesc *layer;
 char req[600],buf[BUFSZ],dnsbuf[PR_NETDB_BUF_SIZE];
 PRHostEnt hostent;
 if(argc!=5 && argc!=6){puts("M7PR IPv4 PORT /PATH OUTPUT [1|2|3]");return 2;}
 if(argc==6){n=atoi(argv[5]);if(n==3){nbtest=1;n=2;}else if(n<1 || n>2)return fail(2,"n invalid");}
 port=atoi(argv[2]);if(port<1 || port>65535)return fail(2,"port invalid");
 if(strlen(argv[3])>400 || argv[3][0]!='/')return fail(2,"path invalid");
 memset(&a,0,sizeof(a));a.inet.family=XKS_AF_INET;
 a.inet.port=xks_htons((unsigned short)port);
 a.inet.ip=xks_inet_addr(argv[1]);
 if(a.inet.ip==0xffffffffU){
  if(PR_GetHostByName(argv[1],dnsbuf,sizeof(dnsbuf),&hostent)!=PR_SUCCESS)
   return fail(2,"PR_GetHostByName");
  if(!hostent.h_addr_list || !hostent.h_addr_list[0])return fail(2,"DNS no IPv4 A record");
  if(PR_EnumerateHostEnt(0,&hostent,(PRUint16)port,&a)<0)
   return fail(2,"PR_EnumerateHostEnt");
  printf("M7PR resolved host=%s\n",argv[1]);
 }
 saved=fopen(argv[4],"wb");if(!saved)return fail(3,"cannot open output file");
 memset(fd,0,sizeof(fd));memset(total,0,sizeof(total));memset(preview,0,sizeof(preview));
 for(i=0;i<n;i++){
  fd[i]=PR_NewTCPSocket();
  if(!fd[i])return fail(10,"PR_NewTCPSocket");
  if(i==0){
   lid=PR_GetUniqueIdentity("M7_XKSOCK_LAYER");
   if(lid==PR_INVALID_IO_LAYER)return fail(30,"PR_GetUniqueIdentity");
   layer=PR_CreateIOLayerStub(lid,PR_GetDefaultIOMethods());
   if(!layer)return fail(31,"PR_CreateIOLayerStub");
   if(PR_PushIOLayer(fd[i],PR_TOP_IO_LAYER,layer)!=PR_SUCCESS)
    return fail(32,"PR_PushIOLayer");
   if(!PR_GetIdentitiesLayer(fd[i],PR_NSPR_IO_LAYER))
    return fail(33,"PR_GetIdentitiesLayer");
  }
  if(i==1 && nbtest){
   PRPollDesc pc;
   opt.option=PR_SockOpt_Nonblocking;opt.value.non_blocking=PR_TRUE;
   if(PR_SetSocketOption(fd[i],&opt)!=PR_SUCCESS)return fail(34,"set nonblocking");
   rc=PR_Connect(fd[i],&a,PR_SecondsToInterval(10));
   if(rc!=PR_SUCCESS){
    if(PR_GetError()!=PR_IO_PENDING_ERROR && PR_GetError()!=PR_IN_PROGRESS_ERROR)
     return fail(35,"nonblocking PR_Connect unexpected error");
    memset(&pc,0,sizeof(pc));pc.fd=fd[i];
    pc.in_flags=PR_POLL_WRITE|PR_POLL_EXCEPT;
    do {
     rc=PR_Poll(&pc,1,PR_SecondsToInterval(10));
     if(rc<=0)return fail(36,"nonblocking connect PR_Poll");
     rc=PR_GetConnectStatus(&pc);nbwait++;
     if(rc==PR_SUCCESS)break;
     if(PR_GetError()!=PR_IN_PROGRESS_ERROR)return fail(37,"PR_GetConnectStatus");
    }while(nbwait<10);
    if(rc!=PR_SUCCESS)return fail(38,"nonblocking connect incomplete");
   }
   opt.option=PR_SockOpt_Nonblocking;opt.value.non_blocking=PR_FALSE;
   if(PR_SetSocketOption(fd[i],&opt)!=PR_SUCCESS)return fail(39,"reset blocking");
  }else if(PR_Connect(fd[i],&a,PR_SecondsToInterval(10))!=PR_SUCCESS)
   return fail(11,"PR_Connect");
  opt.option=PR_SockOpt_NoDelay;opt.value.no_delay=PR_TRUE;
  if(PR_SetSocketOption(fd[i],&opt)!=PR_SUCCESS)
   return fail(12,"PR_SetSocketOption TCP_NODELAY");
  opt.option=PR_SockOpt_NoDelay;
  if(PR_GetSocketOption(fd[i],&opt)!=PR_SUCCESS || !opt.value.no_delay)
   return fail(14,"PR_GetSocketOption TCP_NODELAY");
  if(PR_GetSockName(fd[i],&local)!=PR_SUCCESS)
   return fail(15,"PR_GetSockName");
  if(PR_GetPeerName(fd[i],&peer)!=PR_SUCCESS || peer.inet.port!=a.inet.port)
   return fail(16,"PR_GetPeerName");
  sprintf(req,"GET %s HTTP/1.0\r\nHost: %s\r\nConnection: close\r\n\r\n",argv[3],argv[1]);
  r=PR_Send(fd[i],req,(PRInt32)strlen(req),0,PR_SecondsToInterval(10));
  if(r!=(PRInt32)strlen(req))return fail(13,"PR_Send HTTP request");
 }
 while(closed<n){
  memset(p,0,sizeof(p));
  for(i=0;i<n;i++)if(fd[i]){p[i].fd=fd[i];p[i].in_flags=PR_POLL_READ;}
  rc=PR_Poll(p,n,PR_SecondsToInterval(10));polls++;
  if(rc<0)return fail(20,"PR_Poll");
  if(rc==0)return fail(21,"PR_Poll timeout");
  for(i=0;i<n;i++){
   if(!fd[i] || !p[i].out_flags)continue;
   if(p[i].out_flags&PR_POLL_NVAL)return fail(22,"PR_POLL_NVAL");
   if(p[i].out_flags&PR_POLL_ERR)return fail(23,"PR_POLL_ERR");
   if(p[i].out_flags&PR_POLL_HUP)hups++;
   /* HUP-only still requires PR_Recv to drain queued TCP data, then EOF. */
   if(p[i].out_flags&(PR_POLL_READ|PR_POLL_HUP)){
    if(i==0)r=PR_Read(fd[i],buf,sizeof(buf));
    else r=PR_Recv(fd[i],buf,sizeof(buf),0,PR_SecondsToInterval(10));
    if(r<0)return fail(24,"PR_Recv after readiness/HUP");
    if(r==0){PR_Close(fd[i]);fd[i]=0;closed++;continue;}
    if(i==0){
     int k;
     for(k=0;k<4 && total[0]+k<4 && k<r;k++)preview[total[0]+k]=buf[k];
     if(fwrite(buf,1,(size_t)r,saved)!=(size_t)r)return fail(25,"file write");
    }
    total[i]+=r;
   }
  }
  if(++loops>20000)return fail(26,"loop limit");
 }
 if(fclose(saved))return fail(27,"file close");
 if(total[0]<=0 || memcmp(preview,"HTTP",4)!=0)return fail(28,"not an HTTP response");
 for(i=1;i<n;i++)if(total[i]<=0)return fail(29,"second response empty");
 printf("M7PR OK bytes=%ld bytes2=%ld polls=%ld hup=%ld requests=%d nb=%d nbwait=%d\n",
  (long)total[0],(long)(n==2?total[1]:0),(long)polls,(long)hups,n,nbtest,nbwait);
 return 0;
}
