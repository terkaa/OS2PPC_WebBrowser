#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
CFLAGS='-x c -std=gnu89 -fsyntax-only -Wno-unknown-pragmas -Wno-int-to-pointer-cast -Wno-pointer-to-int-cast -DXK_MD_NATIVE -DXP_PC -DXP_OS2 -DNSPR_XKSOCK -DXK_OS2PPC -ITEST/NATIVE -ITEST -IINC -IPATCH'
for src in CORE/PRSOCKET.C CORE/PRIOMETH.C CORE/PRLAYER.C CORE/PRFDCACH.C CORE/PRATOM.C CORE/XKBASE.C CORE/XKTHRED.C CORE/XKSYNC.C CORE/XKMON.C CORE/XKONCE.C CORE/XKNETDB.C PATCH/xkmdio.c PATCH/xkmdpl.c PATCH/xksock.c TEST/RUNTIME.C TEST/PAIR.C TEST/REALPPC.C; do
 gcc $CFLAGS "$src" >/dev/null
done
printf 'POWERPC ABI-SHAPE GCC SYNTAX PASS (SDK/compiler verification still required)\n'
