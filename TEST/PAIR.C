/* Original M7 PR_NewTCPSocketPair plus explicit-port fallback.
 * Only test code: original Mozilla M7 PRSOCKET.C remains untouched.
 */
#include <stdio.h>
#include <string.h>
#include "nspr.h"
#include "xksock.h"

static int fail(int n,const char *s)
{
 printf("M7PAIR %02d %s PRerr=%ld OSerr=%ld\n",n,s,
  (long)PR_GetError(),(long)PR_GetOSError());
 return n;
}
static void report(const char *stage)
{
 printf("M7PAIR stage=%s PRerr=%ld OSerr=%ld\n",stage,
  (long)PR_GetError(),(long)PR_GetOSError());
}
/* Distinguishes an unsupported bind-to-port-zero implementation from
 * a stack that cannot listen or route connections to 127.0.0.1 at all.
 * No privileged/reserved port; collision is handled with retries.
 */
static PRStatus fixed_pair(PRFileDesc *pair[2])
{
 PRFileDesc *listener=NULL, *client=NULL, *accepted=NULL;
 PRNetAddr addr;
 PRUint32 offset;
 PRUint16 port;
 int attempt;
 pair[0]=pair[1]=NULL;
 offset=(PRUint32)(PR_IntervalNow()%7000U);
 for(attempt=0;attempt<12;attempt++){
  port=(PRUint16)(50000U+(offset+(PRUint32)attempt)%7000U);
  listener=PR_NewTCPSocket();
  if(!listener){report("create-listener");goto failed;}
  if(PR_InitializeNetAddr(PR_IpAddrAny,port,&addr)!=PR_SUCCESS)
  {report("addr-listener");goto failed;}
  if(PR_Bind(listener,&addr)!=PR_SUCCESS){
   if(PR_GetError()==PR_ADDRESS_IN_USE_ERROR){
    PR_Close(listener);listener=NULL;continue;
   }
   report("bind-fixed");goto failed;
  }
  printf("M7PAIR bound fixed port=%u\n",(unsigned)port);
  if(PR_GetSockName(listener,&addr)!=PR_SUCCESS)
  {report("getsockname-fixed");goto failed;}
  printf("M7PAIR getsockname port=%u\n",(unsigned)xks_htons(addr.inet.port));
  if(PR_Listen(listener,5)!=PR_SUCCESS)
  {report("listen-fixed");goto failed;}
  client=PR_NewTCPSocket();
  if(!client){report("create-client");goto failed;}
  if(PR_InitializeNetAddr(PR_IpAddrLoopback,port,&addr)!=PR_SUCCESS)
  {report("addr-loopback");goto failed;}
  if(PR_Connect(client,&addr,PR_SecondsToInterval(5))!=PR_SUCCESS)
  {report("connect-loopback");goto failed;}
  accepted=PR_Accept(listener,NULL,PR_SecondsToInterval(5));
  if(!accepted){report("accept-loopback");goto failed;}
  PR_Close(listener);listener=NULL;
  pair[0]=client;pair[1]=accepted;
  return PR_SUCCESS;
 }
 report("no-free-test-ports");
failed:
 if(listener)PR_Close(listener);
 if(client)PR_Close(client);
 if(accepted)PR_Close(accepted);
 return PR_FAILURE;
}
int main(int argc,char **argv)
{
 PRFileDesc *pair[2]={0,0};PRPollDesc pd;
 char buf[32];PRInt32 rc,atom=0;int pass,force=0,used_fixed=0;
 if(argc>2){puts("M7PAIR [fixed]");return 2;}
 if(argc==2){if(strcmp(argv[1],"fixed")){puts("M7PAIR [fixed]");return 2;}force=1;}
 if(PR_AtomicIncrement(&atom)!=1 || PR_AtomicAdd(&atom,4)!=5
    || PR_AtomicDecrement(&atom)!=4 || PR_AtomicSet(&atom,0)!=4)
  return fail(9,"original PR_Atomic operations");
 for(pass=0;pass<3;pass++){
  pair[0]=pair[1]=NULL;
  if(force){
   if(fixed_pair(pair)!=PR_SUCCESS)return fail(10,"fixed_pair");
   used_fixed++;
  }else if(PR_NewTCPSocketPair(pair)!=PR_SUCCESS){
   report("PR_NewTCPSocketPair failed, trying fixed port");
   /* The original OS/2 M7 error exit closes pair[0] without
    * resetting it. Discard the stale returned pointers. */
   pair[0]=pair[1]=NULL;
   if(fixed_pair(pair)!=PR_SUCCESS)return fail(10,"fixed_pair fallback");
   used_fixed++;
  }
  if(PR_Send(pair[0],"XKPAIR",6,0,PR_SecondsToInterval(3))!=6)
   return fail(11,"PR_Send first");
  memset(&pd,0,sizeof(pd));pd.fd=pair[1];pd.in_flags=PR_POLL_READ;
  if(PR_Poll(&pd,1,PR_SecondsToInterval(5))<=0)
   return fail(12,"PR_Poll first");
  if((rc=PR_Read(pair[1],buf,6))!=6 || memcmp(buf,"XKPAIR",6))
   return fail(13,"PR_Read first");
  if(PR_Write(pair[1],"REPLY",5)!=5)
   return fail(14,"PR_Write reply");
  memset(&pd,0,sizeof(pd));pd.fd=pair[0];pd.in_flags=PR_POLL_READ;
  if(PR_Poll(&pd,1,PR_SecondsToInterval(5))<=0)
   return fail(15,"PR_Poll reply");
  if((rc=PR_Recv(pair[0],buf,5,0,PR_SecondsToInterval(5)))!=5 || memcmp(buf,"REPLY",5))
   return fail(16,"PR_Recv reply");
  if(PR_Close(pair[0])!=PR_SUCCESS || PR_Close(pair[1])!=PR_SUCCESS)
   return fail(17,"PR_Close");
 }
 printf("M7PAIR OK x3 mode=%s original-M7-NSPR, FD cache, PR_Atomic\n",
  used_fixed?(force?"fixed":"fallback-fixed"):"native-pair");
 return 0;
}
