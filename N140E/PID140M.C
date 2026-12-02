/* OS/2 PPC implementation of the POSIX process ID required by NSS.
 * DosGetInfoBlocks is already used by the working M7 NSPR thread backend.
 * Do not substitute thread ID, a constant or random data. */
#define INCL_DOSPROCESS
#include <os2.h>
#include <errno.h>
#ifdef getpid
#undef getpid
#endif
int getpid(void)
{
    PTIB tib = 0;
    PPIB pib = 0;
    if (DosGetInfoBlocks(&tib, &pib) != 0 || !pib) {
        errno = EIO;
        return -1;
    }
    return (int)pib->pib_ulpid;
}
