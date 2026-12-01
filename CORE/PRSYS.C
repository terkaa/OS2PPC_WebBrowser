/* NSPR PR_GetSystemInfo implementation for OS/2 PowerPC.
 * PRSysInfo values and OS/2 sysinfo semantics from original M7 prsystem.c.
 * XKernel does not provide OS/2 TCP/IP socket functions in-process.
 */
#include "prsystem.h"
#include "prerror.h"
#include "prprf.h"
#include "primpl.h"
#include <stdlib.h>
#include <string.h>

PRStatus PR_GetSystemInfo(PRSysInfo cmd, char *buf, PRUint32 buflen)
{
    const char *value = NULL;
    char version[48];
    ULONG ver[2];
    if (!buf || buflen == 0) {
        PR_SetError(PR_INVALID_ARGUMENT_ERROR, 0);
        return PR_FAILURE;
    }
    buf[0] = '\0';
    switch (cmd) {
      case PR_SI_HOSTNAME:
        value = getenv("HOSTNAME");
        if (!value || !*value) value = getenv("COMPUTERNAME");
        if (!value || !*value) {
            PR_SetError(PR_DIRECTORY_LOOKUP_ERROR, 0);
            return PR_FAILURE;
        }
        break;
      case PR_SI_SYSNAME:
        value = "OS/2";
        break;
      case PR_SI_RELEASE:
        ver[0] = ver[1] = 0;
        if (DosQuerySysInfo(QSV_VERSION_MINOR, QSV_VERSION_REVISION,
                            ver, sizeof(ver)) != 0) {
            PR_SetError(PR_IO_ERROR, 0);
            return PR_FAILURE;
        }
        if (ver[0] < 30)
            PR_snprintf(version, sizeof(version), "2.%lu", ver[0]);
        else
            PR_snprintf(version, sizeof(version), "%lu.%lu", ver[0]/10, ver[1]);
        value = version;
        break;
      case PR_SI_ARCHITECTURE:
        value = "powerpc";
        break;
      default:
        PR_SetError(PR_INVALID_ARGUMENT_ERROR, 0);
        return PR_FAILURE;
    }
    if (strlen(value) + 1 > buflen) {
        PR_SetError(PR_BUFFER_OVERFLOW_ERROR, 0);
        return PR_FAILURE;
    }
    strcpy(buf, value);
    return PR_SUCCESS;
}
