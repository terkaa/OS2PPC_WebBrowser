M7NSPR13 - Native NSPR pair diagnostics for corrected TCPSTACK
===============================================================
Original Mozilla M7 NSPR networking core with the XKSOCK bridge from the
working M7NSPR12 milestone.  No new native NSPR socket semantics are
introduced.  This package adds M7DIAG.EXE and a fixed-port fallback
in M7PAIR.EXE to isolate TCPSTACK listener and loopback failures.

BUILD:
    NMAKE /F M7PR.MAK

FIRST test corrected TCPSTACK (from XKPAIR29.ZIP):
    M7DIAG.EXE
The program tests bind(0), getsockname, listen, connect(127.0.0.1),
accept and a small transfer.  Individual steps and OS errors are printed.

If M7DIAG succeeds, run:
    M7PAIR.EXE
Expected: M7PAIR OK x3 mode=native-pair ...

For differential testing against an uncorrected TCPSTACK service,
M7PAIR can also try explicitly bound high ports:
    M7PAIR.EXE fixed

The existing M7PR.EXE three HTTP modes should continue to work.
Linux host tests: sh HOSTPR.SH (PASS).  Native PPC not verified here.
All filenames in this package conform to case-insensitive DOS 8.3.
