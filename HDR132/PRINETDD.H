/* Original M7 NSPR prinet.h compatibility path for Stage 134.
 * Stage 127 already supplies the XKSOCK-aware prinet.h in INC/.
 * Avoid the OS/2 x86 sys/socket.h dependency from the unpatched copy.
 * Keep the actual prinet_h__ guard in INC/prinet.h.
 */
#include "prinet.h"
