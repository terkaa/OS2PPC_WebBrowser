#!/bin/sh
# Host validation of ORIGINAL Mozilla M7 nsLoadAttribs implementation.
set -eu
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT HUP INT TERM
mkdir "$d/include"
for f in INC/* XPCOM/*.H NET/*.H; do
  [ -f "$f" ] || continue
  n=$(basename "$f")
  ln -s "$(pwd)/$f" "$d/include/$n" 2>/dev/null || :
  lower=$(printf '%s' "$n" | tr '[:upper:]' '[:lower:]')
  ln -s "$(pwd)/$f" "$d/include/$lower" 2>/dev/null || :
done
for pair in 'NSISUP.H:nsISupports.h' 'NSCORE.H:nscore.h' 'NSDEBUG.H:nsDebug.h' 'NSID.H:nsID.h' 'NSCOMPTR.H:nsCOMPtr.h' 'NSISUPUT.H:nsISupportsUtils.h'; do
 n=${pair%%:*}; alias=${pair#*:}
 ln -sf "$(pwd)/XPCOM/$n" "$d/include/$alias"
done
flags="-std=gnu++98 -fpermissive -Wno-write-strings -D__stdcall= -D_declspec(x)= -DXP_OS2 -D_IMPL_NS_COM -D_IMPL_NS_BASE -D_IMPL_NS_NET -I$d/include -IXPCOM -INET -IINC"
cflags="-std=gnu89 -I$d/include -IINC"
g++ $flags -c NET/NSLOAD.CPP -o "$d/nsload.o"
g++ $flags -c NET/M7NET.CPP -o "$d/m7net.o"
g++ $flags -c XPCOM/NSCOMPTR.CPP -o "$d/nscomptr.o"
for src in PLSDUP PLSLEN PLSCPY; do
  gcc $cflags -x c CORE/$src.C -o "$d/$src.o" -c
done
printf '%s\n' '#include <stdlib.h>' 'void PR_Free(void *p){free(p);}' > "$d/free.c"
gcc -c "$d/free.c" -o "$d/free.o"
g++ "$d/nsload.o" "$d/m7net.o" "$d/nscomptr.o" "$d/PLSDUP.o" "$d/PLSLEN.o" "$d/PLSCPY.o" "$d/free.o" -o "$d/m7net"
"$d/m7net"
