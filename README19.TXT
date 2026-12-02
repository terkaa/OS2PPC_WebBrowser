M7FULL19: complete M7 NSPR source tree + M7FIX19 changes
================================================================
Fixes previous M7FIX19 overlay package missing INC\NSPR.H and other
required public Mozilla M7 headers.  This is the merged FULL source tree,
not just the M7FIX19 incremental patch.

For a working incremental build:
  1. Back up existing source tree and compiled .OBJ files.
  2. Extract M7FULL19.ZIP into the SAME source directory as the previously
     built M7FULL17 sources and existing *.OBJ files.
  3. From that root directory, ensure INC\NSPR.H exists.
  4. NMAKE /F M7FIX.MAK

Do NOT extract into a new nested M7FULL19 directory when invoking the
incremental build from the old root.  The .MAK file expects the directories
INC, CORE, PATCH and TEST to be direct children of the current directory.

If the existing .OBJ files are unavailable, M7FIX.MAK cannot fully build
from a clean tree: it is deliberately incremental. Use the original
M7PR.MAK full NSPR build rules first, then M7FIX.MAK. This fresh build
sequence has not been verified on the actual MetaWare PowerPC compiler.

Includes all INC headers, TEST\NATIVE stubs, PATCH sources, original
M7FULL17 files, M7RTD test source and M7FIX19 incremental Makefile.
No TCPSTACK source is changed.

Native OS/2 PowerPC execution of this package is still unverified.
