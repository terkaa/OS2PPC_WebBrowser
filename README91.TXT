Stage 91: use NMAKE /F NET91.MAK link91 > LINK91.LOG 2>&1
No BUILD90.CMD. No included makefiles. This makefile compiles missing
14 NSPR/XKernel and 7 XPCOM objects and reuses existing object files.
It never invokes NET75.MAK or compiles the 45 Stage 87 network OBJs.
Link output is M7LK89.EXE; this is still only a linker test, not an HTTP client.

The support object rules intentionally omit source/header prerequisites.
Consequently pre-existing support OBJs are NOT rebuilt due to timestamps.
For an intentionally changed support source, delete only its corresponding OBJ.
If any of the 45 Stage 87 objects are missing, the link reports that fact
instead of initiating an expensive rebuild.
