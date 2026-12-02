M7FULL17 -- OS/2 PowerPC TLS linker fix for M7FULL16
======================================================

THE ERROR
ldppc: DosAllocThreadLocalMemory is undefined (many executables).
Only XKTHRED.OBJ and XKSOCK.OBJ introduce this OS/2 x86 function;
all NSPR test executable links inherit the same two undefined imports.

THE REPAIR
CORE/XKTHRED.C no longer calls DosAllocThreadLocalMemory. It obtains
current TID from DosGetInfoBlocks() / TIB2 and uses a mutex-protected
TID -> PRThread registry. NSPR-owned workers unregister on exit.
PATCH/XKSOCK.C uses that PRThread's private socket_error, instead of
allocating separate OS/2 TLS. TEST/PRIMPL.H APPENDS that field after
all preexisting PRThread fields to preserve existing object offsets.

SMALLEST UPDATE
Unzip M7TLS17.ZIP into your existing M7FULL16 source directory.
Preserve all existing .OBJ files. Compile/relink using:
    NMAKE /F TLSONLY.MAK
This rebuilds only XKTHRED.OBJ and XKSOCK.OBJ, then links the five
M7 tests. The other objects (including all five original Mozilla M7
code objects) are reused. This assumes the other tests were built.

CLEAN BUILD
    NMAKE /F M7PR.MAK
If HCOPPC traps when recompiling an unchanged object, use the
incremental build described above, as with TCPSTACK.

PPC TEST ORDER
    M7RTH.EXE
    M7PAIR.EXE
    M7DNS.EXE example.com
    M7PR.EXE <HTTP_SERVER_IP> <PORT> /index.html OUT.HTM 1
Run against working XKFULL34 (or DNS33) TCPSTACK. Do not rebuild it.

HOST CHECKS
    sh HOSTPR.SH
    sh DNSHOST.SH
    sh TEST/PRECHECK.SH
    sh TLSHOST.SH
The TLSHOST test compiles the PPC native branch of XKTHRED.C and
XKSOCK.C against a Linux-only emulated OS/2 API. It runs 12 worker
threads and checks separate socket / NSPR errors and TPD destructors.
It cannot verify the PPC ABI or the actual DosGetInfoBlocks() export.

LIMITATIONS
- Native PowerPC link and execution are still unverified.
- Requires DosGetInfoBlocks to be exported in the actual PPC runtime.
- Registry initialization assumes normal NSPR PR_Init occurs before
  concurrent external threads enter NSPR.
- NSPR-created threads are removed at exit. Threads created outside
  NSPR have no automatic deregistration hook and retain registry data.
- No changes to TCPSTACK, XKSOCK wire protocol, or DNS semantics.
- All project file basenames obey DOS 8.3 and are case-insensitively
  unique; avoid introducing differently cased duplicates.
