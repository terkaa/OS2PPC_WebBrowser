Stage 99: Fix NSISMGR.H nsnull undeclared.
Original M7 nsnull is defined in XPCOM\NSCORE.H.
Adds only #include "NSCORE.H" to XPCOM\NSISMGR.H.
Keep existing OBJ files. Retry NMAKE /F NET96.MAK.
No HCOPPC test has been performed.
