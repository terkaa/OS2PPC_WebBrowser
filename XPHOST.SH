#!/bin/sh
# Compile the selected original M7 modules against the stage-46 host NSPR.
set -eu
cd "$(dirname "$0")"
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT HUP INT TERM
CC=${CC:-gcc}
CXX=${CXX:-g++}
CF='-x c -std=gnu89 -DXP_OS2 -DNSPR_XKSOCK -ITEST -IINC -IPATCH'
for f in CORE/PRSOCKET.C CORE/PRIOMETH.C CORE/PRLAYER.C CORE/PRFDCACH.C CORE/PRATOM.C CORE/XKBASE.C CORE/XKTHRED.C CORE/XKSYNC.C CORE/XKMON.C CORE/XKONCE.C CORE/XKNETDB.C PATCH/xkmdio.c PATCH/xkmdpl.c TEST/HSOCK.C XPCOM/PRPRF.C XPCOM/PRSCANF.C XPCOM/PRLONG.C XPCOM/PRFLOAT.C; do
    name=$(basename "$f"); name=${name%.*}
    "$CC" $CF -DXK_HOST_ARRAY_VA -c "$f" -o "$build/$name.o"
done
for f in XPCOM/NSID.CPP XPCOM/NSCOMPTR.CPP XPCOM/NSQSORT.CPP XPCOM/M7XPC.CPP; do
    name=$(basename "$f"); name=${name%.*}
    "$CXX" -std=gnu++98 -DXK_OS2PPC -D_IMPL_NS_COM -D_IMPL_NS_BASE -IINC -IXPCOM -c "$f" -o "$build/$name.o"
done
"$CXX" -pthread "$build"/*.o -o "$build/M7XPC"
"$build/M7XPC"
