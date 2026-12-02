M7NSPR14 - OS/2 PowerPC native NSPR runtime development
=======================================================
BASE: M7NSPR13 and the already tested XKPAIR32 TCPSTACK service.
DO NOT replace the TCPSTACK server. Its native passive-open fix is retained.

WHAT THIS DOES
- Original Mozilla M7 PRSOCKET.C, PRIOMETH.C, PRLAYER.C, PRFDCACH.C,
  PRATOM.C are retained. This is NOT yet the complete Mozilla NSPR library.
- OS/2 PPC native DosCreateThread and DosWaitThread with thread-specific
  PR_GetError/PR_GetOSError, thread-private data and destructors.
- OS/2 mutex semaphore PRLock, event-semaphore-based condition variables,
  PRMonitor, PRSemaphore, PR_CallOnce, and portable PR_Now implementation.
- TCP-based DNS A resolution via the *working XKSOCK* service, with no
  direct dependence on unavailable OS/2 PowerPC BSD sockets.
- PR_EnumerateHostEnt, PR_StringToNetAddr, PR_NetAddrToString,
  PR_GetHostByAddr (numeric reverse only), PR_GetProtoByName/Number.
- XKSOCK error state is per thread rather than global.
- Original M7PR.EXE supports HOSTNAME or IPv4 as its first argument.
- New M7RTH.EXE exercises four threads, real locks, CVs, semaphores,
  nested monitors, call-once, TLS errors, TPD destructors, socket reuse,
  a timeout, localhost conversion, and optional DNS resolution.

NATIVE BUILD (MetaWare on OS/2 x86, target OS/2 PowerPC)
  NMAKE /F M7PR.MAK

Incremental (when you have all five ORIGINAL, already compiled .OBJ files
from M7NSPR13: PRSOCK.OBJ PRMETH.OBJ PRLAY.OBJ PRFD.OBJ PRATOM.OBJ):
  NMAKE /F M7UPD.MAK
This still rebuilds the thread-safe XKSOCK client and the two MD layers,
and the modified bootstrap. Never reuse old XKSOCK/XKMDIO/XKMDPL/XKBASE objects.

POWERSTACK TEST ORDER (TCPSTACK XKPAIR32 service must be running)
  M7RTH.EXE
  M7PAIR.EXE
  M7PR.EXE 192.168.0.20 8000 /index.html ONE.OUT 1
  M7PR.EXE 192.168.0.20 8000 /index.html TWO.OUT 2
  M7PR.EXE 192.168.0.20 8000 /index.html NB.OUT 3
Use your actual HTTP server IP/port.

DNS test (optional, configure DNS server reachable over TCP port 53):
  SET XK_DNS_SERVER=192.168.0.1
  M7RTH.EXE example.com
  M7PR.EXE example.com 80 / INDEX.HTM 1
Resolver uses XK_DNS_SERVER (IPv4[:port]) or dns= from NETWORK.CNF in
current directory. XK_NET_CONFIG can specify another config file.
If names fail but numeric addresses work, verify DNS-over-TCP reachability.
The test is NOT evidence of UDP/53 support. Browser DNS may need further work.

HOST VALIDATION
  sh HOSTPR.SH
  python3 TEST/DNSTEST.PY
  sh TEST/PRECHECK.SH
Host tests pass on Linux, including two A-record DNS/TCP fixture and
existing HTTP/poll/POLLHUP tests. PRECHECK uses a TEST-ONLY dummy os2.h;
it checks C syntax, not the actual IBM SDK binary ABI or MetaWare compiler.

KNOWN LIMITS (IMPORTANT)
- Native OS/2 PPC thread and synchronization code has NOT yet run on
  PowerStack. In particular, TLS and DosWaitThread need native verification.
- NSPR is NOT fully implemented: no all-filesystem I/O, UDP, IPv6,
  full NSPR init/cleanup, process management or all Mozilla features.
- PR_Interrupt marks a pending flag; it does not reliably wake a thread
  already blocked in pipe I/O, semaphore wait, or condition variable wait.
- DNS is IPv4 A only using TCP; numeric and localhost addresses also work.
- OS/2 native scheduler priority is advisory, not enforced here.
- Native time PR_Now uses C time() plus OS/2 hundredths; precision and
  time conversion should be checked against a real clock.
- PR_GetHostByAddr provides numeric name, not a PTR query.
- The OS/2 original M7 source is x86-specific; this compatibility layer
  is not a fully built original nspr3.dll and cannot yet link all Mozilla.
- Do not overwrite the working M7NSPR13 tree or original .OBJ files.

All source filenames are DOS 8.3 and unique case-insensitively.
