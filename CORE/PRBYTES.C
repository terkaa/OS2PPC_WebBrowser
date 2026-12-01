/* M7 NSPR network byte-order API on little-endian OS/2 PowerPC.
 * This implements the four original NSPR entry points from prnetdb.c,
 * without importing OS/2 x86 socket code or requiring a second TCP stack.
 */
#include "prnetdb.h"
PRUint16 PR_htons(PRUint16 x)
{
    return (PRUint16)((x << 8) | (x >> 8));
}
PRUint16 PR_ntohs(PRUint16 x) { return PR_htons(x); }
PRUint32 PR_htonl(PRUint32 x)
{
    return ((x & 0x000000ffUL) << 24) |
           ((x & 0x0000ff00UL) << 8) |
           ((x & 0x00ff0000UL) >> 8) |
           ((x & 0xff000000UL) >> 24);
}
PRUint32 PR_ntohl(PRUint32 x) { return PR_htonl(x); }
