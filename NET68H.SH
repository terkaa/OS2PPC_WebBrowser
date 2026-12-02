#!/bin/sh
# Host-only build checks for original M7 implementations. Not a PPC build.
set -eu
cd "$(dirname "$0")"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
mkdir "$TMP/inc"
printf '#include <iostream>\nusing namespace std;\n' > "$TMP/inc/iostream.h"
printf '#include <unistd.h>\n#include <sys/stat.h>\n' > "$TMP/inc/direct.h"
for dir in INC XPCOM NET; do
  for f in "$dir"/*; do
    test -f "$f" || continue
    basename=${f##*/}
    ln -sf "$(pwd)/$f" "$TMP/inc/$basename"
    lower=$(printf %s "$basename" | tr '[:upper:]' '[:lower:]')
    if test ! -e "$TMP/inc/$lower"; then ln -s "$(pwd)/$f" "$TMP/inc/$lower"; fi
  done
done
F='-std=gnu++98 -fpermissive -Wno-write-strings -D__stdcall= -DXP_OS2 -DXK_OS2PPC -D_IMPL_NS_COM -D_IMPL_NS_BASE'
# Keep declspec compatibility as one quoted argument.
for part in XPCOM/NSVOID.CPP XPCOM/NSSIZE.CPP NET/NSNFILE.CPP; do
  g++ $F '-D_declspec(x)=' -I"$TMP/inc" -IINC -IXPCOM -INET -ffunction-sections -fdata-sections -c "$part" -o "$TMP/$(basename "$part" .CPP).o"
  echo "Host object compiled: $part"
done
g++ $F '-D_declspec(x)=' -I"$TMP/inc" -IINC -IXPCOM -INET -ffunction-sections -fdata-sections -c TEST/NSV68.CPP -o "$TMP/NSV68.o"
g++ -Wl,--gc-sections "$TMP/NSVOID.o" "$TMP/NSV68.o" -o "$TMP/NSV68"
"$TMP/NSV68"
