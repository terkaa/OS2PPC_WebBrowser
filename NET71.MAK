# Stage 71: Mozilla M7 original NSPR event dispatcher (object-only).
# From M7 source root: NMAKE /F NET71.MAK
# PLEVENT uses the original OS/2 PM native event notifier.
# No executable or HTTP client is linked by this stage.
net71: net70 XKMON.OBJ PLEVENT.OBJ
!include NET70.MAK

PLEVENT.OBJ: CORE\PLEVENT.C INC\PLEVENT.H INC\PPRTHRED.H INC\prerr.h INC\prinit.h INC\prlock.h NET71.MAK
	$(CC) $(CF) -c -o PLEVENT.OBJ CORE\PLEVENT.C
