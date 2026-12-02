/* Browser-side NSS 3.15.2 client adapter, not an SSL implementation.
 * Compile with N139D before NET in include search order.  Never bypass
 * NSS certificate-chain or DNS-name checks.  The caller owns the FD,
 * including on failure after SSL_ImportFD. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "prio.h"
#include "prerror.h"
#include "prinrval.h"
#include "prtime.h"
#include "../N139D/NSS.H"
#include "../N139D/SSL.H"
#include "../N139D/SSLPROTO.H"
#include "../N139D/CERT.H"
#include "TLS140.H"

/* Diagnostic checkpoints are flushed before entering the next NSS call. */
static void tls_trace(const char *msg)
{
    fprintf(stderr,"140N TLS: %s\n",msg);
    fflush(stderr);
}
static PRBool initialized = PR_FALSE;
static PRBool prepared = PR_FALSE;
static int tls_verbose;
int M7_TLSVerbose(void) { return tls_verbose; }
extern PRStatus M7_SyncUTC(void);
PRStatus M7_TLSPrepare(void);
static SECStatus PR_CALLBACK trace_auth(void *arg,PRFileDesc *fd,PRBool checkSig,PRBool isServer)
{
 SECStatus rc;PRInt32 err,os;PRIntervalTime start=PR_IntervalNow();
 fprintf(stderr,"140Q AUTH begin tick=%lu\n",(unsigned long)start);fflush(stderr);
 rc=SSL_AuthCertificate(arg,fd,checkSig,isServer);
 err=PR_GetError();os=PR_GetOSError();
 fprintf(stderr,"140Q AUTH result=%d err=%ld os=%ld elapsed=%lu ms\n",(int)rc,(long)err,(long)os,(unsigned long)(PR_IntervalNow()-start));fflush(stderr);
 PR_SetError(err,os);return rc;
}
PRStatus M7_TLSInit(void)
{
    const char *db;
    char dbpath[260];
    tls_trace("init entry");
    if (initialized) return PR_SUCCESS;
    db = getenv("M7_CERTDB");
    if (!db || !*db) {
        fprintf(stderr, "140 TLS: set M7_CERTDB to a provisioned NSS trust database\n");
        PR_SetError(PR_INVALID_ARGUMENT_ERROR, 0);
        return PR_FAILURE;
    }
    /* Read-only DBM trust store. No dynamic modules or trust bypass. */
    if (strlen(db) + 5 > sizeof dbpath || !strncmp(db,"sql:",4)) {
        PR_SetError(PR_INVALID_ARGUMENT_ERROR,0); return PR_FAILURE;
    }
    if (!strncmp(db,"dbm:",4)) strcpy(dbpath,db);
    else { strcpy(dbpath,"dbm:"); strcat(dbpath,db); }
    fprintf(stderr,"140N TLS: database %s\n",dbpath);
    fflush(stderr);
    tls_trace("before NSS_IsInitialized/NSS_Initialize");
    if (!NSS_IsInitialized() && NSS_Initialize(dbpath,"","","secmod.db",
        NSS_INIT_READONLY | NSS_INIT_NOMODDB | NSS_INIT_NOROOTINIT) != SECSuccess) {
        fprintf(stderr, "140 TLS: NSS_Init failed error=%ld\n", (long)PR_GetError());
        return PR_FAILURE;
    }
    tls_trace("NSS_Initialize returned success; before certificate DB/policy");
    if (!CERT_GetDefaultCertDB() || NSS_SetDomesticPolicy() != SECSuccess) {
        fprintf(stderr, "140 TLS: no certificate database or policy error=%ld\n", (long)PR_GetError());
        return PR_FAILURE;
    }
    initialized = PR_TRUE;
    tls_trace("certificate DB and policy ready");
    fprintf(stderr, "140 TLS: NSS initialized\n");
    return PR_SUCCESS;
}

/* Called before opening TCP; also used as fallback by direct callers. */
PRStatus M7_TLSPrepare(void)
{
    const char *v = getenv("M7_TLSDEBUG");
    PRIntervalTime start = PR_IntervalNow();
    tls_verbose = (v && *v && strcmp(v,"0") != 0);
    prepared = PR_FALSE;
    if (M7_SyncUTC() != PR_SUCCESS) {
        fprintf(stderr,"140Q NTP sync failed prerr=%ld os=%ld; HTTPS not attempted\n",(long)PR_GetError(),(long)PR_GetOSError());fflush(stderr);return PR_FAILURE;
    }
    {PRExplodedTime utc;PR_ExplodeTime(PR_Now(),PR_GMTParameters,&utc);
     fprintf(stderr,"140Q UTC %04d-%02d-%02d %02d:%02d:%02d\n",(int)utc.tm_year,(int)utc.tm_month+1,(int)utc.tm_mday,(int)utc.tm_hour,(int)utc.tm_min,(int)utc.tm_sec);fflush(stderr);}
    if (M7_TLSInit() != PR_SUCCESS) return PR_FAILURE;
    prepared = PR_TRUE;
    fprintf(stderr,"140T PREPARE elapsed=%lu ms (before TCP)\n",
            (unsigned long)PR_IntervalToMilliseconds(PR_IntervalNow()-start));
    return PR_SUCCESS;
}

PRStatus M7_TLSConnect(PRFileDesc **socket, const char *authority)
{
    PRFileDesc *fd;
    PRSocketOptionData mode;
    SSLVersionRange range;
    SSLChannelInfo info;
    const PRUint16 *suites;
    PRUint16 i, n;
    char host[256];
    const char *port;
    size_t len;
    PRInt32 error, oserror;
    tls_trace("connect entry");
    if (!socket || !*socket || !authority || strchr(authority,'@') ||
        strchr(authority,'[') || strchr(authority,']')) {
        PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);
        return PR_FAILURE;
    }
    /* Existing M7 NET_ParseURL(GET_HOST_PART) supplies hostname[:port].
     * This first port is IPv4/DNS only, like XKTCPSTACK. */
    port = strchr(authority, ':');
    len = port ? (size_t)(port-authority) : strlen(authority);
    if (!len || len >= sizeof(host)) {
        PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);
        return PR_FAILURE;
    }
    memcpy(host,authority,len); host[len]=0;
    if (!prepared && M7_TLSPrepare() != PR_SUCCESS) return PR_FAILURE;
    tls_trace("before SSL_ImportFD");
    fd = SSL_ImportFD(NULL,*socket);
    if (!fd) goto fail;
    *socket = fd;
    tls_trace("SSL_ImportFD succeeded; before SSL options");
    range.min = SSL_LIBRARY_VERSION_TLS_1_2;
    range.max = SSL_LIBRARY_VERSION_TLS_1_2;
    if (SSL_OptionSet(fd,SSL_SECURITY,PR_TRUE) != SECSuccess ||
        SSL_OptionSet(fd,SSL_HANDSHAKE_AS_CLIENT,PR_TRUE) != SECSuccess ||
        SSL_OptionSet(fd,SSL_ENABLE_SSL2,PR_FALSE) != SECSuccess ||
        SSL_OptionSet(fd,SSL_NO_CACHE,PR_TRUE) != SECSuccess ||
        SSL_OptionSet(fd,SSL_ENABLE_SESSION_TICKETS,PR_FALSE) != SECSuccess ||
        SSL_VersionRangeSet(fd,&range) != SECSuccess ||
        SSL_SetURL(fd,host) != SECSuccess ||
        SSL_AuthCertificateHook(fd,trace_auth,CERT_GetDefaultCertDB()) != SECSuccess)
        goto fail;
    /* Limit initial policy to authenticated ECDHE and AES-GCM. */
    tls_trace("SSL options configured; before cipher selection");
    suites = SSL_GetImplementedCiphers(); n = SSL_GetNumImplementedCiphers();
    for (i=0;i<n;i++) {
        PRBool enable = (suites[i]==TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256 ||
                         suites[i]==TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256);
        if (SSL_CipherPrefSet(fd,suites[i],enable) != SECSuccess) goto fail;
    }
    /* Netlib currently has a synchronous viewer and nonblocking HTTP I/O.
     * Temporarily make the underlying NSPR socket logically blocking for
     * the initial handshake, then restore the original mode. */
    tls_trace("ciphers configured; before socket mode");
    mode.option=PR_SockOpt_Nonblocking; mode.value.non_blocking=PR_FALSE;
    if (PR_SetSocketOption(fd,&mode) != PR_SUCCESS) goto fail;
    fprintf(stderr,"140 TLS: handshake %s\n",host);
    fflush(stderr);
    if (SSL_ResetHandshake(fd,PR_FALSE) != SECSuccess ||
        SSL_ForceHandshakeWithTimeout(fd,PR_SecondsToInterval(30)) != SECSuccess) {
        error=PR_GetError(); oserror=PR_GetOSError();
        mode.value.non_blocking=PR_TRUE; PR_SetSocketOption(fd,&mode);
        PR_SetError(error,oserror); goto fail;
    }
    mode.value.non_blocking=PR_TRUE;
    if (PR_SetSocketOption(fd,&mode) != PR_SUCCESS) goto fail;
    memset(&info,0,sizeof(info));
    if (SSL_GetChannelInfo(fd,&info,sizeof(info)) != SECSuccess ||
        info.protocolVersion != SSL_LIBRARY_VERSION_TLS_1_2) goto fail;
    fprintf(stderr,"140 TLS: authenticated %s version=%04x cipher=%04x\n",
            host,(unsigned)info.protocolVersion,(unsigned)info.cipherSuite);
    return PR_SUCCESS;
fail:
    error=PR_GetError(); oserror=PR_GetOSError();
    fprintf(stderr,"140 TLS: failed %s error=%ld os=%ld\n",host,(long)error,(long)oserror);
    PR_SetError(error,oserror);
    return PR_FAILURE;
}
