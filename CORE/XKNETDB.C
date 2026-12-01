/* Mozilla M7 IPv4 netdb interface. TCPSTACK resolves names using
 * dns= from NETWORK.CNF through XKS_OP_RESOLVE; NSPR never reads it. */
#include "primpl.h"
#include <ctype.h>
#define XK_DNS_MAX 1024
#define XK_DNS_A 4
static int is_ip(const char *s)
{
 unsigned int v;int k;
 if(!s || !*s)return 0;
 for(k=0;k<4;k++){
  if(!isdigit((unsigned char)*s))return 0;
  v=0;
  do{v=v*10+(*s-'0');if(v>255)return 0;s++;}while(isdigit((unsigned char)*s));
  if(k!=3){if(*s++!='.')return 0;}
 }
 return *s==0;
}
PRStatus PR_StringToNetAddr(const char *name,PRNetAddr *addr)
{
 if(!addr || !is_ip(name)){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 memset(addr,0,sizeof(*addr));addr->inet.family=XKS_AF_INET;
 addr->inet.ip=xks_inet_addr(name);return PR_SUCCESS;
}
PRStatus PR_NetAddrToString(const PRNetAddr *addr,char *s,PRUint32 n)
{
 const unsigned char *p;
 if(!addr || !s || n<16 || addr->inet.family!=XKS_AF_INET){
  PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;
 }
 p=(const unsigned char*)&addr->inet.ip;
 sprintf(s,"%u.%u.%u.%u",(unsigned int)p[0],(unsigned int)p[1],
   (unsigned int)p[2],(unsigned int)p[3]);return PR_SUCCESS;
}
static PRStatus fill_host(const char *name,const unsigned char a[XK_DNS_A][4],int count,
 char *buf,PRIntn buflen,PRHostEnt *e)
{
 char *p;char **aliases,**list;int i;size_t need;
 unsigned long x;
 if(!name || !buf || !e || count<1 || count>XK_DNS_A){
  PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;
 }
 x=(unsigned long)buf;x=(x+sizeof(void*)-1)&~((unsigned long)sizeof(void*)-1);
 p=(char*)x;
 need=(size_t)(p-buf)+sizeof(char*)*(count+3)+strlen(name)+1+4U*count;
 if(buflen<0 || need>(size_t)buflen){PR_SetError(PR_BUFFER_OVERFLOW_ERROR,0);return PR_FAILURE;}
 aliases=(char**)p;p+=sizeof(char*);aliases[0]=NULL;
 list=(char**)p;p+=sizeof(char*)*(count+1);
 e->h_name=p;strcpy(p,name);p+=strlen(name)+1;
 for(i=0;i<count;i++){list[i]=p;memcpy(p,a[i],4);p+=4;}
 list[count]=NULL;
 e->h_aliases=aliases;e->h_addr_list=list;
 e->h_addrtype=XKS_AF_INET;e->h_length=4;
 return PR_SUCCESS;
}
PRStatus PR_GetHostByName(const char *host,char *buf,PRIntn len,PRHostEnt *entry)
{
 unsigned char a[XK_DNS_A][4];unsigned int ip;int count;
 if(!host || !*host || !buf || !entry){PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;}
 if(!strcmp(host,"localhost")){ip=xks_inet_addr("127.0.0.1");memcpy(a[0],&ip,4);count=1;}
 else if(is_ip(host)){ip=xks_inet_addr(host);memcpy(a[0],&ip,4);count=1;}
 else count=xks_resolve(host,(unsigned char *)a,XK_DNS_A);
 if(count<1){PR_SetError(PR_DIRECTORY_LOOKUP_ERROR,0);return PR_FAILURE;}
 return fill_host(host,(const unsigned char (*)[4])a,count,buf,len,entry);
}
PRIntn PR_EnumerateHostEnt(PRIntn i,const PRHostEnt *host,PRUint16 port,PRNetAddr *out)
{
 if(!host || !out || i<0 || !host->h_addr_list || !host->h_addr_list[i])return 0;
 memset(out,0,sizeof(*out));out->inet.family=XKS_AF_INET;
 out->inet.port=xks_htons(port);
 memcpy(&out->inet.ip,host->h_addr_list[i],4);
 return host->h_addr_list[i+1]?i+1+0:0;
}
PRStatus PR_GetHostByAddr(const PRNetAddr *a,char *buf,PRIntn len,PRHostEnt *out)
{
 unsigned char ip[XK_DNS_A][4];char name[16];
 if(PR_NetAddrToString(a,name,sizeof(name))!=PR_SUCCESS)return PR_FAILURE;
 memcpy(ip[0],&a->inet.ip,4);
 return fill_host(name,(const unsigned char (*)[4])ip,1,buf,len,out);
}
PRStatus PR_GetProtoByName(const char *name,char *buf,PRInt32 n,PRProtoEnt *out)
{
 int proto;
 if(!name || !buf || !out || n<(PRInt32)(strlen(name)+1)){
  PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return PR_FAILURE;
 }
 if(!strcmp(name,"tcp"))proto=6;
 else if(!strcmp(name,"udp"))proto=17;
 else {PR_SetError(PR_DIRECTORY_LOOKUP_ERROR,0);return PR_FAILURE;}
 memset(out,0,sizeof(*out));strcpy(buf,name);out->p_name=buf;out->p_num=proto;
 return PR_SUCCESS;
}
PRStatus PR_GetProtoByNumber(PRInt32 proto,char *buf,PRInt32 n,PRProtoEnt *out)
{return PR_GetProtoByName(proto==6?"tcp":proto==17?"udp":"",buf,n,out);}
