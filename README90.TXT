STAGE 90 - MISSING OBJECT HANDLING AND LINK
==========================================

Keep all 45 compiled Stage 87 objects (44 unique netlib OBJs plus XKMON.OBJ). Do NOT delete OBJ files.

Extract M7NET90.ZIP over Stage 89 in source root. Run:
  BUILD90.CMD > LINK90.LOG 2>&1

The script stops if any of the 45 networking OBJs are absent. It then
checks 14 support OBJs from M7FIX.MAK and 7 from XPCOM.MAK, compiling
ONLY those which are missing, using the individual existing targets.
Finally it invokes the standalone NET90.MAK link90 target.

Neither makefile is included in NET90.MAK; no default targets are run.
If all support objects exist, no support OBJ is rebuilt. M7LK89.OBJ
may be compiled if missing. This is still a link-dependency audit,
not a working downloader.

Potential caveat: compilation/linking requires user confirmation on
HCOPPC OS/2 PPC. Link may report additional undefined symbols.
