M7NSPR12: ORIGINAL MOZILLA M7 NSPR CORE + XKSOCK ON OS/2 POWERPC
================================================================
November 19, 2026. Experimental source and native build package.

WHAT WAS VALIDATED
------------------
M7NSPR11's native MD-only test was successfully run by the user:
    M7MD OK bytes=235 polls=2 hup=1

This package is a NEW, larger step. It compiles ORIGINAL Mozilla M7
public NSPR network code, rather than another stand-alone emulation:
    CORE/PRSOCKET.C   actual M7 pr/src/io/prsocket.c (small PPC fix)
    CORE/PRIOMETH.C  unchanged M7 pr/src/io/priometh.c
    CORE/PRLAYER.C   unchanged M7 pr/src/io/prlayer.c
    CORE/PRFDCACH.C  unchanged M7 pr/src/io/prfdcach.c
    CORE/PRATOM.C    unchanged M7 pr/src/misc/pratom.c

CORE/XKBASE.C supplies a temporary SINGLE-THREADED runtime bootstrap:
initialization, error state, intervals, small platform glue, PR_Poll,
and minimal locking/memory helpers. Its lock functions are NOT safe
for concurrent native NSPR threads. Original M7 FD cache and atomic
code is included, but atomics use these non-threadsafe mock locks.

PATCH/XKMDIO.C and PATCH/XKMDPL.C implement the M7 machine-dependent
socket and poll entry points; PATCH/XKSOCK.C communicates over the
already-working named pipe to the x-kernel TCPSTACK service. The server
protocol is NOT changed. The prior M7NSPR10/11 builds are unaffected.

INC/ contains the M7 public NSPR headers, adapted where needed for
OS/2 PowerPC big-endian and for independence from OS/2 x86 TCP/IP SDK.
TEST/primpl.h supplies the limited private structures needed by this
intermediate single-threaded network core; it is NOT original NSPR's
complete private runtime header.

POWERSTACK BUILD
----------------
Extract the ZIP preserving its subdirectories. This build needs the
same IBM OS/2 PowerPC HCOPPC compiler, headers and environment as
M7NSPR11. The x-kernel TCPSTACK / XKSOCK named-pipe server must be
running and reachable before testing. Do not replace or rebuild your
working XKNATIVE service just for this package.

From the package root:

    NMAKE /F M7PR.MAK

Expected executables:

    M7PR.EXE        public NSPR HTTP download test
    M7PAIR.EXE      optional socket-pair and FD-cache smoke test

Each EXE has its OWN explicit .DEF linker definition file as required
for HCOPPC:
    M7PR.DEF  -> M7PR.EXE
    M7PAIR.DEF -> M7PAIR.EXE

TEST COMMANDS
-------------
Use the same HTTP server IP, port and path which worked in M7MD.
Example only; replace 192.168.1.20 / 8000 as appropriate:

    M7PR.EXE 192.168.1.20 8000 /index.html ONE.OUT 1
    M7PR.EXE 192.168.1.20 8000 /index.html TWO.OUT 2
    M7PR.EXE 192.168.1.20 8000 /index.html NB.OUT 3

Mode 1 = one connection. Mode 2 = two parallel HTTP connections,
with one layered NSPR descriptor. Mode 3 = mode 2 plus nonblocking
connect and PR_GetConnectStatus for the second connection.
The executable checks for an HTTP response (starts 'HTTP') and saves
the complete response, including HTTP headers, to the named output.

On success:
    M7PR OK bytes=... bytes2=... polls=... hup=... requests=... nb=... nbwait=...

The exact byte count and HUP count depend on the server and timing.
A final HUP count of zero is not automatically a failure if the HTTP
body and EOF are correctly received. M7PR returns a nonzero error
code on failure and prints PRerr and OSerr. Keep that full output.

Optional, if the TCPSTACK supports TCP loopback to 127.0.0.1:

    M7PAIR.EXE

On success:
    M7PAIR OK x3 paired sockets, FD cache reuse and original PR_Atomic

Do not treat a loopback failure as a failure of the client HTTP path.

HOST REGRESSION
---------------
On Linux with gcc and python3:

    sh HOSTPR.SH

Host tests compile the five genuine M7 sources, XKBASE and MD layers
with a substitute XKSOCK backend that uses localhost TCP sockets.
They verify:
  - one and two independent HTTP/1.0 downloads, > 1 KB each
  - layered NSPR descriptor; PR_PushIOLayer and PR_Read
  - PR_Connect, PR_Send, PR_Recv, PR_GetSockName / PR_GetPeerName
  - socket options (TCP_NODELAY), PR_Close, EOF
  - nonblocking PR_Connect and PR_GetConnectStatus
  - PR_NewTCPSocketPair bidirectional exchange, three repetitions
  - real original M7 FD cache reuse and PR_Atomic operations
  - simulated XKSOCK POLLHUP-only and POLLIN|POLLHUP while reading

Last Linux host run: HOSTPR ALL TESTS PASS. The supplied bundle does
NOT include the Linux executables or build artifacts.

A syntax preflight also compiled the new core and MD sources under the
XK_MD_NATIVE preprocessor configuration, with a stand-in OS/2 header.
That is NOT a real HCOPPC compile, link or PowerStack run.

IMPORTANT LIMITATIONS
---------------------
* This is NOT a complete Mozilla M7 NSPR library or an OS/2 PowerPC
  Mozilla browser. The x86-specific Mozilla/OS2 code still needs work.
* The bootstrap handles only ONE logical NSPR thread; locks are no-ops.
  Do NOT link it into a multithreaded browser or production application.
* DNS resolution, full NSPR file I/O, real threads and real thread-
  local error handling are NOT implemented in this package.
* TCP IPv4 is implemented. UDP socket creation/sendto/recvfrom are
  not available through the present XKSOCK backend.
* Native nonblocking semantics, socket pairs and native build/link
  remain UNVERIFIED on the PowerStack until you test this release.
* The code is experimental. Do not overwrite the working M7NSPR10
  or M7NSPR11 files; build in a separate directory.
* Source code taken from Mozilla M7 retains its NPL 1.1 notices.

HOW TO REPORT A FAILURE
-----------------------
Send the first HCOPPC/NMAKE compiler or linker error exactly as shown,
and the command it occurred on. If the build works, send the complete
M7PR output for modes 1, 2 and 3 (or the first mode that fails).

M7PR12.DIF is the original M7 source comparison for PRSOCKET.C and
prinet.h. Original sources were taken from your uploaded M7 archive.

The next major step after a native M7PR success is to replace XKBASE.C
with original M7 runtime initialization, threading, errors and the
remaining machine-dependent OS/2 PowerPC primitives.
