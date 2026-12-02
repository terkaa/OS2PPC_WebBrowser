/* Stage 47 bridge: only PR_strtod, needed by original PR_sscanf.
 * Full NSPR dtoa initialization and remaining APIs are not supplied. */
#include <stdlib.h>
#include "prdtoa.h"
PR_IMPLEMENT(PRFloat64) PR_strtod(const char *text, char **end)
{
    return strtod(text,end);
}
