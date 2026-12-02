/* Stage-by-stage M7 NSPR listener / loopback diagnostic for OS/2 PPC.
 * Does not depend on a working PR_NewTCPSocketPair implementation.
 */
#include <stdio.h>
#include <string.h>
#include "nspr.h"
#include "xksock.h"
static void show(const char *step)
{
 printf("M7DIAG %s PRerr=%ld OSerr=%ld\n",step,
   (long)PR_GetError(),(long)PR_GetOSError());
}
/* Return zero if a complete local socket-pair exchange was verified. */
static int probe(const char *label,PRNetAddrValue which,PRUint16 port)
{
 PRNetAddr addr,local;
 PRFileDesc *lst=NULL,*cli=NULL,*acc=NULL;
 PRInt32 r;char buf[8];int rc=1;
 printf("M7DIAG BEGIN %s bind-port=%u\n",label,(unsigned)port);
 lst=PR_NewTCPSocket();
 if(!lst){show("NEW-LISTENER FAIL");goto done;}
 if(PR_InitializeNetAddr(which,port,&addr)!=PR_SUCCESS)
 {show("INIT-ADDR FAIL");goto done;}
 if(PR_Bind(lst,&addr)!=PR_SUCCESS)
 {show("BIND FAIL");goto done;}
 show("BIND OK");
 if(PR_GetSockName(lst,&local)!=PR_SUCCESS)
 {show("GETSOCKNAME FAIL");goto done;}
 port=xks_htons(local.inet.port);
 printf("M7DIAG GETSOCKNAME port=%u ip-raw=%08lx\n",
  (unsigned)port,(unsigned long)local.inet.ip);
 if(PR_Listen(lst,5)!=PR_SUCCESS)
 {show("LISTEN FAIL");goto done;}
 show("LISTEN OK");
 if(!port){show("GETSOCKNAME still port zero: no dynamic assignment");goto done;}
 cli=PR_NewTCPSocket();
 if(!cli){show("NEW-CLIENT FAIL");goto done;}
 if(PR_InitializeNetAddr(PR_IpAddrLoopback,port,&addr)!=PR_SUCCESS)
 {show("INIT-LOOPBACK FAIL");goto done;}
 if(PR_Connect(cli,&addr,PR_SecondsToInterval(4))!=PR_SUCCESS)
 {show("CONNECT-127.0.0.1 FAIL");goto done;}
 show("CONNECT-127.0.0.1 OK");
 acc=PR_Accept(lst,NULL,PR_SecondsToInterval(4));
 if(!acc){show("ACCEPT FAIL");goto done;}
 show("ACCEPT OK");
 if(PR_Send(cli,"HELLO",5,0,PR_SecondsToInterval(4))!=5)
 {show("SEND FAIL");goto done;}
 r=PR_Recv(acc,buf,5,0,PR_SecondsToInterval(4));
 if(r!=5 || memcmp(buf,"HELLO",5)){show("RECV FAIL");goto done;}
 show("RECV OK");rc=0;
done:
 if(acc)PR_Close(acc);
 if(cli)PR_Close(cli);
 if(lst)PR_Close(lst);
 printf("M7DIAG RESULT %s %s\n",label,rc?"FAIL":"PASS");
 return rc;
}
int main(void)
{
 int a,b,c;
 PRUint16 port=(PRUint16)(50000U+(PR_IntervalNow()%7000U));
 a=probe("ANY-PORT0",PR_IpAddrAny,0);
 b=probe("ANY-FIXED",PR_IpAddrAny,port);
 c=probe("LOOP-FIXED",PR_IpAddrLoopback,(PRUint16)(port+1));
 printf("M7DIAG SUMMARY ephemeral=%s fixed=%s loopbind=%s\n",
  a?"FAIL":"PASS",b?"FAIL":"PASS",c?"FAIL":"PASS");
 return (a&&b&&c)?1:0;
}
