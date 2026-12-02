#!/bin/sh
# Compile four ORIGINAL M7 sources on a contemporary host. No links to HCOPPC.
set -eu
cd "$(dirname "$0")"
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT HUP INT TERM
mkdir "$T/inc"
for path in XPCOM/*.H INC/*.h; do
  test -f "$path" || continue
  b=$(basename "$path")
  ln -s "$(pwd)/$path" "$T/inc/$b" 2>/dev/null || :
  lo=$(echo "$b" | tr '[:upper:]' '[:lower:]')
  ln -s "$(pwd)/$path" "$T/inc/$lo" 2>/dev/null || :
done
# Only a host compatibility shim: the historical HCOPPC provides iostream.h.
printf '#include <iostream>\nusing namespace std;\n' > "$T/inc/iostream.h"
for part in 'NSISUP.H:nsISupports.h' 'NSCORE.H:nscore.h' 'NSDEBUG.H:nsDebug.h' 'NSISMGR.H:nsIServiceManager.h'; do
  a=${part%%:*}; b=${part#*:}
  ln -sf "$(pwd)/XPCOM/$a" "$T/inc/$b"
done
for part in NSCRT NSSTR NSSTR2 NSSTRING; do
  g++ -std=gnu++98 -fpermissive -Wno-write-strings -D__stdcall= '-D_declspec(x)=' -DXP_OS2 -D_IMPL_NS_COM -D_IMPL_NS_BASE -I"$T/inc" -IXPCOM -IINC -c "XPCOM/$part.CPP" -o "$T/$part.o"
  echo "$part object compiled"
done
