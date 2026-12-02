M7NSPR15: Mozilla M7 NSPR DNS integration through TCPSTACK
======================================================
Based on hardware-confirmed M7NSPR14/M7NSPR13 NSPR implementation.
TCPSTACK must be XKDNS33 or newer, with dns= configured there.

CORE\XKNETDB.C now forwards PR_GetHostByName() to XKSOCK's
XKS_OP_RESOLVE request; it does NOT open NETWORK.CNF or use XK_DNS_SERVER.
PATCH\xksock.c, PATCH\xksock.h: add opcode 18 client and xks_resolve().
TEST\M7DNS.C: original Mozilla M7 PR_GetHostByName() test.
DNSUPD.MAK: recompiles XKSOCK.OBJ and XKNETDB.OBJ, and M7DNS.OBJ; links tests using known-good M7NSPR14 objects.
M7PR.MAK also updated for full builds.
Standalone NSQUERY.EXE is now part of TCPSTACK, not M7 NSPR.

NATIVE BUILD
Copy known-good M7NSPR14 .OBJ files into the package root (or copy
changed files into working source tree). Then run:
  NMAKE /F DNSUPD.MAK

NATIVE TESTS (first with upgraded TCPSTACK running):
  M7DNS.EXE example.com    -- original PR_GetHostByName()
  M7RTH.EXE example.com    -- threads, sockets, TLS and DNS regression
  M7PAIR.EXE              -- previous native socket-pair test
No environment variable or Mozilla-side configuration is necessary.

HOST TESTS
  sh DNSHOST.SH
Original Mozilla network, threading and pairing host tests pass.
Host DNS tests use deterministic mock replies; they are NOT real
TCPSTACK / real DNS server tests.

LIMITATIONS
IPv4 A-records only (max four), no DNS caching, no reverse PTR, no AAAA.
TCPSTACK DNS client supports DNS over TCP port 53, not UDP fallback.
MetaWare/PowerStack compile and network behavior have not yet been tested.
