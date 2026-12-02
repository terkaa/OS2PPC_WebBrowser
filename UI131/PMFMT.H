/* M7 1999 nsIFontMetrics -> IBM OS/2 GPI, first default-font backend. */
#ifndef PMFMT_H
#define PMFMT_H
#define INCL_PM
#include <os2.h>
#include "NSIFONT.H"
#include "NSFONT.H"
/* Adapted from IBM nsFontHandleOS2: attributes and character box. */
struct PMFontHandle {
 FATTRS fattrs;
 SIZEF charbox;
 PRBool valid;
 PRBool SelectIntoPS(HPS ps, LONG lcid);
};
class PMFontMetrics : public nsIFontMetrics {
public:
 PMFontMetrics(HWND aWindow);
 virtual ~PMFontMetrics();
 NS_DECL_ISUPPORTS
 NS_IMETHOD Init(const nsFont& aFont, nsIDeviceContext *aContext);
 NS_IMETHOD Destroy();
 NS_IMETHOD GetXHeight(nscoord& aResult);
 NS_IMETHOD GetSuperscriptOffset(nscoord& aResult);
 NS_IMETHOD GetSubscriptOffset(nscoord& aResult);
 NS_IMETHOD GetStrikeout(nscoord& aOffset, nscoord& aSize);
 NS_IMETHOD GetUnderline(nscoord& aOffset, nscoord& aSize);
 NS_IMETHOD GetHeight(nscoord &aHeight);
 NS_IMETHOD GetLeading(nscoord &aLeading);
 NS_IMETHOD GetMaxAscent(nscoord &aAscent);
 NS_IMETHOD GetMaxDescent(nscoord &aDescent);
 NS_IMETHOD GetMaxAdvance(nscoord &aAdvance);
 NS_IMETHOD GetFont(const nsFont *&aFont);
 NS_IMETHOD GetFontHandle(nsFontHandle &aHandle);
private:
 HWND mWindow;
 nsFont* mFont;
 FONTMETRICS mNative;
 PMFontHandle mHandle;
 PRBool mValid;
};
#endif
