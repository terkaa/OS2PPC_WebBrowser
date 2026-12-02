M7 OS/2 PPC STAGE 92

Use MetaWare NMAKE without an additional target:
  NMAKE /F NET92.MAK > LINK92.LOG 2>&1

NET92.MAK has its default target first, named all.
The executable target is M7LK89.EXE. It depends on the
existing entry point plus 14 NSPR/XKernel and 7 XPCOM objects.
Each support object is compiled only if absent.
The 45 Stage 87 networking objects are LINK INPUTS only.
No include of other makefiles, no CMD wrapper.

Do not delete existing OBJ files.
This is still a linker probe, not yet an HTTP downloader.
