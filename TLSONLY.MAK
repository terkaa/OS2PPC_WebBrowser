# M7FULL17 NSPR TLS repair (PowerPC): NO DosAllocThreadLocalMemory.
# Reuses all working M7FULL16 .OBJ files except XKTHRED and XKSOCK.
# The socket_error field is APPENDED in TEST\PRIMPL.H, so original
# PRSOCK, PRMETH, PRLAY, PRFD, PRATOM and other .OBJ offsets stay valid.
# Requires prior M7FULL16 objects and tests in current build directory.
CC=HCOPPC
CF=-DXK_MD_NATIVE -DXP_PC -DXP_OS2 -DNSPR_XKSOCK -DXK_OS2PPC -ITEST -IINC -IPATCH
OBJ=PRSOCK.OBJ PRMETH.OBJ PRLAY.OBJ PRFD.OBJ PRATOM.OBJ XKBASE.OBJ XKTHRED.OBJ XKSYNC.OBJ XKMON.OBJ XKONCE.OBJ XKNETDB.OBJ XKMDIO.OBJ XKMDPL.OBJ XKSOCK.OBJ
all:
	$(CC) $(CF) -c -o XKTHRED.OBJ CORE\XKTHRED.C
	$(CC) $(CF) -c -o XKSOCK.OBJ PATCH\xksock.c
	$(CC) -dy -Bdynamic -Hdef=M7RTH.DEF -o M7RTH.EXE M7RTH.OBJ $(OBJ)
	$(CC) -dy -Bdynamic -Hdef=M7PAIR.DEF -o M7PAIR.EXE M7PAIR.OBJ $(OBJ)
	$(CC) -dy -Bdynamic -Hdef=M7DNS.DEF -o M7DNS.EXE M7DNS.OBJ $(OBJ)
	$(CC) -dy -Bdynamic -Hdef=M7PR.DEF -o M7PR.EXE M7PR.OBJ $(OBJ)
	$(CC) -dy -Bdynamic -Hdef=M7DIAG.DEF -o M7DIAG.EXE M7DIAG.OBJ $(OBJ)
