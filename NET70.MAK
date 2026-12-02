# Stage 70: original Mozilla M7 XPCOM event-queue classes and NSPR cached monitor.
# From the M7 source root: NMAKE /F NET70.MAK
# Object-only dependency stage. The original PLEVENT.C OS/2 PM notifier,
# nsNetThread, nsNetlibService, and mkhttp are not yet linked/executable.
net70: net69 NSEVIMP.OBJ NSEVSVC.OBJ PRCMON.OBJ
!include NET69.MAK

NSEVIMP.OBJ: XPCOM\NSEVIMP.CPP XPCOM\NSEVIMP.H XPCOM\NSEVQ.H INC\PLEVENT.H NET70.MAK
	$(CC) $(XCF) -c -o NSEVIMP.OBJ XPCOM\NSEVIMP.CPP

NSEVSVC.OBJ: XPCOM\NSEVSVC.CPP XPCOM\NSEVSVC.H XPCOM\NSEVQS.H XPCOM\NSCMGR.H XPCOM\NSHASHT.H NET70.MAK
	$(CC) $(XCF) -c -o NSEVSVC.OBJ XPCOM\NSEVSVC.CPP

PRCMON.OBJ: CORE\PRCMON.C INC\prcmon.h INC\prmon.h TEST\primpl.h NET70.MAK
	$(CC) $(CF) -c -o PRCMON.OBJ CORE\PRCMON.C
