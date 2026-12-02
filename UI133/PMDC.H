/* M7 June 1999 device context (nsIDeviceContext) for OS/2 PPC. */
#ifndef PMDC_H
#define PMDC_H
#define INCL_PM
#include <os2.h>
#include "NSIDEV.H"
class PMDeviceContext : public nsIDeviceContext {
public:
 PMDeviceContext();
 virtual ~PMDeviceContext();
 NS_DECL_ISUPPORTS
 NS_IMETHOD Init(nsNativeWidget aWidget);
 NS_IMETHOD CreateRenderingContext(nsIView *aView, nsIRenderingContext *&aContext);
 NS_IMETHOD CreateRenderingContext(nsIWidget *aWidget, nsIRenderingContext *&aContext);
 NS_IMETHOD CreateRenderingContext(nsIRenderingContext *&aContext);
 NS_IMETHOD InitRenderingContext(nsIRenderingContext *aContext, nsIWidget *aWindow);
 NS_IMETHOD SupportsNativeWidgets(PRBool &aSupportsWidgets);
 NS_IMETHOD GetDevUnitsToTwips(float &aDevUnitsToTwips) const;
 NS_IMETHOD GetTwipsToDevUnits(float &aTwipsToDevUnits) const;
 NS_IMETHOD SetAppUnitsToDevUnits(float aAppUnits);
 NS_IMETHOD SetDevUnitsToAppUnits(float aDevUnits);
 NS_IMETHOD GetAppUnitsToDevUnits(float &aAppUnits) const;
 NS_IMETHOD GetDevUnitsToAppUnits(float &aDevUnits) const;
 NS_IMETHOD GetCanonicalPixelScale(float &aScale) const;
 NS_IMETHOD GetScrollBarDimensions(float &aWidth, float &aHeight) const;
 NS_IMETHOD GetSystemAttribute(nsSystemAttrID anID, SystemAttrStruct * aInfo) const;
 NS_IMETHOD GetMetricsFor(const nsFont& aFont, nsIFontMetrics*& aMetrics);
 NS_IMETHOD SetZoom(float aZoom);
 NS_IMETHOD GetZoom(float &aZoom) const;
 NS_IMETHOD GetDrawingSurface(nsIRenderingContext &aContext, nsDrawingSurface &aSurface);
 NS_IMETHOD GetGamma(float &aGamms);
 NS_IMETHOD SetGamma(float aGamma);
 NS_IMETHOD GetGammaTable(PRUint8 *&aGammaTable);
 NS_IMETHOD LoadIconImage(PRInt32 aId, nsIImage*& aImage);
 NS_IMETHOD CheckFontExistence(const nsString& aFaceName);
 NS_IMETHOD FirstExistingFont(const nsFont& aFont, nsString& aFaceName);
 NS_IMETHOD GetLocalFontName(const nsString& aFaceName, nsString& aLocalName, PRBool& aAliased);
 NS_IMETHOD FlushFontCache(void);
 NS_IMETHOD GetDepth(PRUint32& aDepth);
 NS_IMETHOD GetILColorSpace(IL_ColorSpace*& aColorSpace);
 NS_IMETHOD GetPaletteInfo(nsPaletteInfo&);
 NS_IMETHOD ConvertPixel(nscolor aColor, PRUint32 & aPixel);
 NS_IMETHOD GetDeviceSurfaceDimensions(PRInt32 &aWidth, PRInt32 &aHeight);
 NS_IMETHOD GetDeviceContextFor(nsIDeviceContextSpec *aDevice, nsIDeviceContext *&aContext);
 NS_IMETHOD BeginDocument(void);
 NS_IMETHOD EndDocument(void);
 NS_IMETHOD BeginPage(void);
 NS_IMETHOD EndPage(void);
 HWND Window() const {return mWindow;}
private:
 HWND mWindow;
 float mApp2Dev, mDev2App, mZoom;
};
#endif
