/* Original Mozilla M7 PR_GetHostByName API resolver check. */
#include "primpl.h"
int main(int argc,char **argv)
{
 PRHostEnt host;PRNetAddr a;PRIntn next=0,n=0;char buf[1024],ip[24];
 const char *name=argc>1?argv[1]:"example.com";
 PR_Init(PR_USER_THREAD,PR_PRIORITY_NORMAL,0);
 if(PR_GetHostByName(name,buf,sizeof(buf),&host)!=PR_SUCCESS){
  printf("M7DNS FAIL name=%s PRerr=%ld OSerr=%ld\n",name,
   (long)PR_GetError(),(long)PR_GetOSError());return 1;
 }
 do {
  next=PR_EnumerateHostEnt(next,&host,80,&a);
  if(PR_NetAddrToString(&a,ip,sizeof(ip))!=PR_SUCCESS)return 2;
  printf("M7DNS A %s %s\n",name,ip);n++;
 }while(next && n<4);
 printf("M7DNS OK records=%d\n",(int)n);return n?0:3;
}
