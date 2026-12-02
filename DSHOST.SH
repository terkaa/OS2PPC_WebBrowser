#!/bin/sh
set -eu
cd "$(dirname "$0")"
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT HUP INT TERM
CXX=${CXX:-g++}
for f in NSBTREE NSRBTREE NSDEQUE; do
  "$CXX" -std=gnu++98 -fno-exceptions -fno-rtti '-D_declspec(x)=' \
    -D_IMPL_NS_COM -D_IMPL_NS_BASE -IINC -IXPCOM -c "XPCOM/$f.CPP" -o "$build/$f.o"
done
"$CXX" -std=gnu++98 -fno-exceptions -fno-rtti '-D_declspec(x)=' \
  -D_IMPL_NS_COM -D_IMPL_NS_BASE -IINC -IXPCOM \
  XPCOM/M7DS.CPP "$build/NSBTREE.o" "$build/NSRBTREE.o" "$build/NSDEQUE.o" \
  -o "$build/M7DS"
"$build/M7DS"
