Stage 137 Fix R - JavaScript-free HTML link preparation

The 43-symbol linker log after Fix Q shows JavaScript binding factories
which are never needed for a text-only local HTML document.

This patch retains original M7 DOM, CSS, style, range and option-element
implementations. ONLY the JavaScript-specific methods have guarded
XK_OS2PPC branches returning NS_ERROR_NOT_IMPLEMENTED or PR_FALSE.
Non-PPC branches retain the original source unchanged.

Seven new .OBJ names replace seven former inputs in PM137.RSP.
Existing compiled objects are preserved, as are MOZ.EXE and M7W133.EXE.

Copy over existing Stage 137, preserving fixes A-Q.
NMAKE /F R137.MAK > R137.LOG 2>&1
NMAKE /F PM137.MAK > PM137.LOG 2>&1

This is not a complete HTML display link. Expect remaining unresolved
image, parser auxiliary, event, file-stream, Unicode and timer services.
Only host syntax checked; PowerStack HCOPPC/link/runtime remain untested.
