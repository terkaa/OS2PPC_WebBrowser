#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p TEST/OBJ
CF='-std=gnu89 -O1 -Wall -Wno-unused -DXK_MD_NATIVE -DXP_PC -DXP_OS2 -DNSPR_XKSOCK -DXK_OS2PPC -ITEST/NATIVE -ITEST -IINC -IPATCH -ffunction-sections -fdata-sections'
gcc -x c $CF -c CORE/XKTHRED.C -o TEST/OBJ/NTHRED.o
gcc -x c $CF -c PATCH/xksock.c -o TEST/OBJ/NSOCK.o
gcc -x c $CF -c TEST/TLSMOCK.C -o TEST/OBJ/NMOCK.o
gcc -pthread -Wl,--gc-sections TEST/OBJ/NTHRED.o TEST/OBJ/NSOCK.o TEST/OBJ/NMOCK.o -o TEST/TLSMOCK
./TEST/TLSMOCK
