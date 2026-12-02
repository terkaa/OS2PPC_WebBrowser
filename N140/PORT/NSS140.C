/* Stage 140 standalone HTTPS test. Original NSS library APIs only.
 * Uses existing XKTCPSTACK through NSPR. Requires a trusted certificate DB.
 * Do not use before target NSPR/entropy and certificate verification are reviewed.
 */
#include "nspr.h"
#include "prnetdb.h"
#include "prerror.h"
#include "NSS.H"
#include "SSL.H"
#include "SSLPROTO.H"
#include "CERT.H"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static void report(const char *where) { fprintf(stderr,"%s: NSS/NSPR error %ld\n",where,(long)PR_GetError()); }
int main(int argc,char **argv) {
    PRFileDesc *fd=0,*ssl=0;
    PRHostEnt he; PRNetAddr addr; PRIntn i=0; PRInt32 n,sent;
    char hostbuf[4096],req[2048],buf[4096];
    const char *host,*path,*db; int status=1,initialized=0;
    SSLVersionRange versions; PRIntervalTime timeout;
    if(argc!=4) { fprintf(stderr,"Usage: NSS140 host /path certdb_directory\n");return 2; }
    host=argv[1];path=argv[2];db=argv[3];
    if(strlen(host)>253||strlen(path)>1500||path[0]!='/'||strpbrk(host,"\r\n \t")||strpbrk(path,"\r\n"))return 2;
    PR_Init(PR_USER_THREAD,PR_PRIORITY_NORMAL,0);
    if(NSS_Init(db)!=SECSuccess){report("NSS_Init");goto done;} initialized=1;
    if(NSS_SetDomesticPolicy()!=SECSuccess){report("NSS_SetDomesticPolicy");goto done;}
    timeout=PR_SecondsToInterval(30);
    if(PR_GetHostByName(host,hostbuf,sizeof(hostbuf),&he)!=PR_SUCCESS){report("DNS");goto done;}
    while((i=PR_EnumerateHostEnt(i,&he,443,&addr))>0) {
        fd=PR_NewTCPSocket(); if(!fd)break;
        if(PR_Connect(fd,&addr,timeout)==PR_SUCCESS)break;
        PR_Close(fd);fd=0;
    }
    if(!fd){report("TCP connect");goto done;}
    ssl=SSL_ImportFD(NULL,fd); if(!ssl){report("SSL_ImportFD");goto done;} fd=0;
    versions.min=versions.max=SSL_LIBRARY_VERSION_TLS_1_2;
    if(SSL_VersionRangeSet(ssl,&versions)!=SECSuccess||
       SSL_OptionSet(ssl,SSL_HANDSHAKE_AS_CLIENT,PR_TRUE)!=SECSuccess||
       SSL_SetURL(ssl,host)!=SECSuccess||
       SSL_AuthCertificateHook(ssl,SSL_AuthCertificate,CERT_GetDefaultCertDB())!=SECSuccess||
       SSL_ResetHandshake(ssl,PR_FALSE)!=SECSuccess||
       SSL_ForceHandshakeWithTimeout(ssl,timeout)!=SECSuccess){report("TLS handshake/certificate");goto done;}
    fprintf(stderr,"TLS 1.2 handshake and certificate validation passed\n");
    sprintf(req,"GET %s HTTP/1.0\r\nHost: %s\r\nConnection: close\r\n\r\n",path,host);
    sent=0;while(sent<(PRInt32)strlen(req)){n=PR_Send(ssl,req+sent,(PRInt32)strlen(req)-sent,0,timeout);if(n<=0){report("TLS send");goto done;}sent+=n;}
    while((n=PR_Recv(ssl,buf,sizeof(buf),0,timeout))>0){if(fwrite(buf,1,n,stdout)!=(size_t)n)goto done;}
    if(n<0){report("TLS receive");goto done;}
    status=0;
done:
    if(ssl)PR_Close(ssl);else if(fd)PR_Close(fd);
    if(initialized&&NSS_Shutdown()!=SECSuccess){report("NSS_Shutdown");status=1;}
    PR_Cleanup();return status;
}
