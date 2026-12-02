/* Mozilla M7 OS/2 PowerPC: explicitly disabled optional browser features.
 * Not a general browser cache/cookie implementation. The HTTP-only build
 * has no disk or memory cache, no stored cookies, no PAC/JS proxy scripts,
 * no prefetch and no optional raw sockstub protocol.
 * Original M7 netlib functions and signatures are retained so netlib takes
 * its direct-network path, without secretly fetching/storing browser data.
 */
#include "XP.H"
#include "NET.H"
#include "COOKIES.H"
#include "MKEXTCAC.H"
#include "MKAUTOCF.H"
#include "MKPADPAC.H"
#include "PREFETCH.H"
#include "SECSTUBT.H"
#include "prinrval.h"
#include "prtime.h"
#include <stdlib.h>
#include <time.h>

/* No network caches in this low-memory, streaming client. */
int NET_FindURLInExtCache(URL_Struct *url, MWContext *context)
{ (void)url; (void)context; return 0; }
int NET_FindURLInMemCache(URL_Struct *url, MWContext *context)
{ (void)url; (void)context; return 0; }
Bool NET_IsURLInMemCache(URL_Struct *url)
{ (void)url; return FALSE; }
Bool NET_IsURLInDiskCache(URL_Struct *url)
{ (void)url; return FALSE; }
int32 NET_GetMemoryCacheSize(void) { return 0; }
int32 NET_GetDiskCacheSize(void) { return 0; }
void NET_SetMemoryCacheSize(int32 requested) { (void)requested; }
void NET_SetDiskCacheSize(int32 requested) { (void)requested; }

/* No persistent cookies or script-visible cookie data. */
void NET_RegisterCookiePrefCallbacks(void) { }
void NET_RemoveAllCookies(void) { }
char *NET_GetCookie(MWContext *context, char *url)
{ (void)context; (void)url; return NULL; }
void NET_SetCookieString(MWContext *context, char *url, char *value)
{ (void)context; (void)url; (void)value; }
void NET_SetCookieStringFromHttp(FO_Present_Types fmt, URL_Struct *url_s,
                                 MWContext *context, char *url, char *header)
{ (void)fmt; (void)url_s; (void)context; (void)url; (void)header; }

/* PAC requires JS; in the HTTP-only build all requests go direct. */
char *pacf_find_proxies_for_url(MWContext *context, URL_Struct *url)
{ (void)context; (void)url; return NULL; }
Bool pacf_get_proxy_addr(MWContext *context, char *list, char **proxy,
                         unsigned long *socks, short *port)
{
  (void)context; (void)list;
  if (proxy) *proxy = NULL;
  if (socks) *socks = 0;
  if (port) *port = 0;
  return FALSE;
}
PRBool NET_LoadingPac(void) { return PR_FALSE; }
Bool NET_GetNoProxyFailover(void) { return FALSE; }
/* Prefetch disabled: the normal requested URL is still fetched. */
void PRE_Enable(PRUint8 max_requests) { (void)max_requests; }

/* Original M7 sockstub protocol is not the XKernel NSPR socket backend.
 * The unsupported nsSocketTransport operation must fail (NULL), never
 * report success or hand out an unrelated socket.
 */
PRFileDesc *NET_GetSocketToHashTable(URL_Struct *url)
{ (void)url; return NULL; }

/* M7 freenav's noncryptographic RNG replacement, used by netlib only to
 * create temporary unique IDs. This is NOT suitable for keys or TLS.
 * This helper is only for legacy netlib identifiers; never use for TLS.
 */
SECStatus M7_LegacyRandomBytes(void *dest, size_t count)
{
    static unsigned long state = 0;
    unsigned char *out = (unsigned char *)dest;
    size_t i;
    if (!out && count) return SECFailure;
    if (!state) {
        state = ((unsigned long)PR_IntervalNow() ^
                 (unsigned long)time(NULL) ^ (unsigned long)(size_t)dest) | 1UL;
    }
    for (i = 0; i < count; ++i) {
        state ^= (state << 13);
        state ^= (state >> 17);
        state ^= (state << 5);
        out[i] = (unsigned char)(state & 255UL);
    }
    return SECSuccess;
}
