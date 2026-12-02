/* NSPR file and interval API adapters for the existing M7 file backend.
 * Semantics from M7 prfile.c / prdir.c; do not change existing ABI. */
#include "prio.h"
#include "prerror.h"
#include "prinrval.h"
#include <stdio.h>
#include <errno.h>
#include <sys/stat.h>
#ifdef M7_HOST_TEST
#include <unistd.h>
#else
#include <io.h>
#define INCL_DOSFILEMGR
#include <os2.h>
#endif
PRStatus PR_Access(const char *name, PRAccessHow how)
{
    int mode;
    switch (how) {
    case PR_ACCESS_EXISTS: mode = 0; break;
    case PR_ACCESS_READ_OK: mode = 4; break;
    case PR_ACCESS_WRITE_OK: mode = 2; break;
    default: PR_SetError(PR_INVALID_ARGUMENT_ERROR,0); return PR_FAILURE;
    }
    if (name && access(name,mode) == 0) return PR_SUCCESS;
    PR_SetError(PR_IO_ERROR,errno); return PR_FAILURE;
}
PRStatus PR_Rename(const char *from, const char *to)
{
#ifdef M7_HOST_TEST
    if (from && to && rename(from,to) == 0) return PR_SUCCESS;
    PR_SetError(PR_IO_ERROR,errno); return PR_FAILURE;
#else
    APIRET rc;
    if (!from || !to) { PR_SetError(PR_INVALID_ARGUMENT_ERROR,0); return PR_FAILURE; }
    rc=DosMove((PSZ)from,(PSZ)to);
    if (!rc) return PR_SUCCESS;
    PR_SetError(PR_IO_ERROR,(PRInt32)rc); return PR_FAILURE;
#endif
}
PRStatus PR_MkDir(const char *name, PRIntn mode)
{
#ifdef M7_HOST_TEST
    if (name && mkdir(name,(mode_t)mode) == 0) return PR_SUCCESS;
#else
    APIRET rc;
    (void)mode;
    if (!name) { PR_SetError(PR_INVALID_ARGUMENT_ERROR,0); return PR_FAILURE; }
    rc=DosCreateDir((PSZ)name,NULL);
    if (!rc) return PR_SUCCESS;
    PR_SetError(PR_IO_ERROR,(PRInt32)rc); return PR_FAILURE;
#endif
    PR_SetError(PR_IO_ERROR,errno); return PR_FAILURE;
}
PRUint32 PR_IntervalToSeconds(PRIntervalTime ticks)
{
    return PR_IntervalToMilliseconds(ticks)/1000U;
}
