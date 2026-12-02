/* M7 OS/2 PowerPC HTTP-only: Cookie viewer UI intentionally absent.
 * nsNetlibService keeps its original ABI; no data is stored or displayed.
 */
#include "NSSTRING.H"
void COOKIE_DisplayCookieInfoAsHTML(void) { }
void COOKIE_GetCookieListForViewer(nsString& out) { out.SetString(""); }
void COOKIE_GetPermissionListForViewer(nsString& out) { out.SetString(""); }
void COOKIE_CookieViewerReturn(nsAutoString ignored) { (void)ignored; }
