#include "IL_UTIL.H"
#include "PMDC.H"
#include "PMFMT.H"
#include "NSIFONT.H"
#include "NSIREND.H"
#include "NSIVIEW.H"
#include "PMREN.H"
#include "NSCOLOR.H"
#include "NSISUP.H"
#include "NSERROR.H"
#include "NSUNIT.H"
#include <string.h>
static const nsIID kPMDCIID = NS_IDEVICE_CONTEXT_IID;
NS_IMPL_ISUPPORTS(PMDeviceContext,kPMDCIID)
PMDeviceContext::PMDeviceContext():mWindow(0),mApp2Dev(1.0f),mDev2App(1.0f),mZoom(1.0f) {NS_INIT_REFCNT();}
PMDeviceContext::~PMDeviceContext() {}
NS_IMETHODIMP PMDeviceContext::Init(nsNativeWidget aWidget) { mWindow=(HWND)aWidget; return mWindow?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMDeviceContext::CreateRenderingContext(nsIView *aView, nsIRenderingContext *&aContext) { aContext=0;if(!aView)return NS_ERROR_NULL_POINTER;nsIWidget* w=0;nsresult rv=aView->GetWidget(w);if(NS_FAILED(rv)||!w)return NS_ERROR_FAILURE;rv=CreateRenderingContext(w,aContext);w->Release();return rv; }
NS_IMETHODIMP PMDeviceContext::CreateRenderingContext(nsIWidget *aWidget, nsIRenderingContext *&aContext) { aContext=0;if(!aWidget)return NS_ERROR_NULL_POINTER;aContext=aWidget->GetRenderingContext();return aContext?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMDeviceContext::CreateRenderingContext(nsIRenderingContext *&aContext) { aContext=0;if(!mWindow)return NS_ERROR_FAILURE;HPS ps=WinGetPS(mWindow);if(!ps)return NS_ERROR_FAILURE;RECTL r;WinQueryWindowRect(mWindow,&r);PMRender* p=new PMRender;if(!p){WinReleasePS(ps);return NS_ERROR_OUT_OF_MEMORY;}p->AddRef();p->AttachOwned(ps,r.yTop);p->Init(this,(nsDrawingSurface)ps);aContext=p;return NS_OK; }
NS_IMETHODIMP PMDeviceContext::InitRenderingContext(nsIRenderingContext *aContext, nsIWidget *aWindow) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMDeviceContext::SupportsNativeWidgets(PRBool &aSupportsWidgets) { aSupportsWidgets=PR_TRUE;return NS_OK; }
NS_IMETHODIMP PMDeviceContext::GetDevUnitsToTwips(float &aDevUnitsToTwips) const { float t2p; GetTwipsToDevUnits(t2p); aDevUnitsToTwips=1.0f/t2p;return NS_OK; }
NS_IMETHODIMP PMDeviceContext::GetTwipsToDevUnits(float &aTwipsToDevUnits) const { /* IBM nsDeviceContextOS2::CommonInit: vertical font resolution / 1440. */
  LONG dpi=0; HDC dc=mWindow?WinOpenWindowDC(mWindow):0;
  if(dc) DevQueryCaps(dc,CAPS_VERTICAL_FONT_RES,1,&dpi);
  aTwipsToDevUnits=(dpi>0)?float(dpi)/float(NSIntPointsToTwips(72)):1.0f/15.0f; return NS_OK; }
NS_IMETHODIMP PMDeviceContext::SetAppUnitsToDevUnits(float aAppUnits) { if(aAppUnits<=0.0f)return NS_ERROR_FAILURE;mApp2Dev=aAppUnits;mDev2App=1.0f/aAppUnits;return NS_OK; }
NS_IMETHODIMP PMDeviceContext::SetDevUnitsToAppUnits(float aDevUnits) { if(aDevUnits<=0.0f)return NS_ERROR_FAILURE;mDev2App=aDevUnits;mApp2Dev=1.0f/aDevUnits;return NS_OK; }
NS_IMETHODIMP PMDeviceContext::GetAppUnitsToDevUnits(float &aAppUnits) const { aAppUnits=mApp2Dev;return NS_OK; }
NS_IMETHODIMP PMDeviceContext::GetDevUnitsToAppUnits(float &aDevUnits) const { aDevUnits=mDev2App;return NS_OK; }
NS_IMETHODIMP PMDeviceContext::GetCanonicalPixelScale(float &aScale) const { aScale=1.0f;return NS_OK; }
NS_IMETHODIMP PMDeviceContext::GetScrollBarDimensions(float &aWidth, float &aHeight) const { aWidth=16.0f*mDev2App;aHeight=16.0f*mDev2App;return NS_OK; }
NS_IMETHODIMP PMDeviceContext::GetSystemAttribute(nsSystemAttrID anID, SystemAttrStruct * aInfo) const { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMDeviceContext::GetMetricsFor(const nsFont& aFont, nsIFontMetrics*& aMetrics) { if(!mWindow) return NS_ERROR_FAILURE; {PMFontMetrics* p=new PMFontMetrics(mWindow);if(!p)return NS_ERROR_OUT_OF_MEMORY;p->AddRef(); nsresult rc=p->Init(aFont,this);if(NS_FAILED(rc)){p->Release();return rc;}aMetrics=p;} return NS_OK; }
NS_IMETHODIMP PMDeviceContext::SetZoom(float aZoom) { if(aZoom<=0.0f)return NS_ERROR_FAILURE;mZoom=aZoom;return NS_OK; }
NS_IMETHODIMP PMDeviceContext::GetZoom(float &aZoom) const { aZoom=mZoom;return NS_OK; }
NS_IMETHODIMP PMDeviceContext::GetDrawingSurface(nsIRenderingContext &aContext, nsDrawingSurface &aSurface) { return aContext.GetDrawingSurface(&aSurface); }
NS_IMETHODIMP PMDeviceContext::GetGamma(float &aGamms) { aGamms=1.0f;return NS_OK; }
NS_IMETHODIMP PMDeviceContext::SetGamma(float aGamma) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMDeviceContext::GetGammaTable(PRUint8 *&aGammaTable) { aGammaTable=0;return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMDeviceContext::LoadIconImage(PRInt32 aId, nsIImage*& aImage) { aImage=0;return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMDeviceContext::CheckFontExistence(const nsString& aFaceName) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMDeviceContext::FirstExistingFont(const nsFont& aFont, nsString& aFaceName) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMDeviceContext::GetLocalFontName(const nsString& aFaceName, nsString& aLocalName, PRBool& aAliased) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMDeviceContext::FlushFontCache(void) { return NS_OK; }
NS_IMETHODIMP PMDeviceContext::GetDepth(PRUint32& aDepth) { aDepth=24;return NS_OK; }
NS_IMETHODIMP PMDeviceContext::GetILColorSpace(IL_ColorSpace*& aColorSpace) { IL_RGBBits rgb={8,16,8,8,8,0}; aColorSpace=IL_CreateTrueColorSpace(&rgb,24);return aColorSpace?NS_OK:NS_ERROR_OUT_OF_MEMORY; }
NS_IMETHODIMP PMDeviceContext::GetPaletteInfo(nsPaletteInfo& aInfo) { memset(&aInfo,0,sizeof(aInfo));return NS_OK; }
NS_IMETHODIMP PMDeviceContext::ConvertPixel(nscolor aColor, PRUint32 & aPixel) { aPixel=(PRUint32)( ((PRUint32)NS_GET_R(aColor)<<16)|((PRUint32)NS_GET_G(aColor)<<8)|(PRUint32)NS_GET_B(aColor));return NS_OK; }
NS_IMETHODIMP PMDeviceContext::GetDeviceSurfaceDimensions(PRInt32 &aWidth, PRInt32 &aHeight) { if(!mWindow)return NS_ERROR_FAILURE; {RECTL r; if(!WinQueryWindowRect(mWindow,&r))return NS_ERROR_FAILURE; aWidth=(PRInt32)((r.xRight-r.xLeft)*mDev2App);aHeight=(PRInt32)((r.yTop-r.yBottom)*mDev2App);} return NS_OK; }
NS_IMETHODIMP PMDeviceContext::GetDeviceContextFor(nsIDeviceContextSpec *aDevice, nsIDeviceContext *&aContext) { aContext=0;return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMDeviceContext::BeginDocument(void) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMDeviceContext::EndDocument(void) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMDeviceContext::BeginPage(void) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMDeviceContext::EndPage(void) { return NS_ERROR_NOT_IMPLEMENTED; }
