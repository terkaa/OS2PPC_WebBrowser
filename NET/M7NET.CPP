/* Stage 60 test harness for Mozilla M7's original nsLoadAttribs. */
#include <stdio.h>
#include <string.h>
#include "NSILOAD.H"
#include "prmem.h"
extern nsresult NS_NewLoadAttribs(nsILoadAttribs **);
int main(void)
{
    nsILoadAttribs *p = 0;
    PRBool bypass = PR_FALSE;
    PRUint32 ip = 0;
    nsURLReloadType reload = nsURLReload;
    nsURLLoadType load = nsURLLoadNormal;
    char *range = 0;
    if (NS_NewLoadAttribs(&p) != NS_OK || !p) return 1;
    if (p->SetBypassProxy(PR_TRUE) != NS_OK || p->GetBypassProxy(&bypass) != NS_OK || bypass != PR_TRUE) return 2;
    if (p->SetLocalIP(0x7f000001UL) != NS_OK || p->GetLocalIP(&ip) != NS_OK || ip != 0x7f000001UL) return 3;
    if (p->SetReloadType(nsURLReloadBypassCache) != NS_OK || p->GetReloadType(&reload) != NS_OK || reload != nsURLReloadBypassCache) return 4;
    if (p->SetLoadType(nsURLLoadNormal) != NS_OK || p->GetLoadType(&load) != NS_OK || load != nsURLLoadNormal) return 5;
    if (p->SetByteRangeHeader("bytes=0-63") != NS_OK || p->GetByteRangeHeader(&range) != NS_OK || !range || strcmp(range,"bytes=0-63")) return 6;
    PR_Free(range);
    p->Release();
    puts("M7NET original Mozilla nsLoadAttribs PASS");
    return 0;
}
