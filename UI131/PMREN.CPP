/* M7 rendering API to native OS/2 PM GPI; unfinished methods return explicit errors. */
#include "PMREN.H"
#include "NSIDEV.H"
#include "NSIFONT.H"
#include "NSFONT.H"
#include "NSISUP.H"
#include "NSERROR.H"
#include <string.h>
static const nsIID kPMRenderIID = NS_IRENDERING_CONTEXT_IID;
NS_IMPL_ISUPPORTS(PMRender, kPMRenderIID)
PMRender::PMRender():mContext(0),mFontMetrics(0),mOwnPS(PR_FALSE),mPS(0),mHeight(0),mColor(NS_RGB(0,0,0)),mLine(nsLineStyle_kSolid),mXOffset(0),mYOffset(0) { NS_INIT_REFCNT(); }
PMRender::~PMRender() {if(mFontMetrics)mFontMetrics->Release();if(mOwnPS && mPS)WinReleasePS(mPS);}
void PMRender::AttachOwned(HPS ps,PRInt32 h) {Attach(ps,h);mOwnPS=PR_TRUE;}
void PMRender::Attach(HPS ps,PRInt32 h) { mPS=ps; mHeight=h; mXOffset=0; mYOffset=0; if(mPS) GpiCreateLogColorTable(mPS, 0L, LCOLF_RGB, 0L, 0L, 0L); }
NS_IMETHODIMP PMRender::Init(nsIDeviceContext* aContext, nsIWidget *aWidget) { (void)aWidget; mContext=aContext; return NS_OK; }
NS_IMETHODIMP PMRender::Init(nsIDeviceContext* aContext, nsDrawingSurface aSurface) { mContext=aContext; (void)aSurface; return NS_OK; }
NS_IMETHODIMP PMRender::Reset(void) { mXOffset=0; mYOffset=0; return NS_OK; }
NS_IMETHODIMP PMRender::GetDeviceContext(nsIDeviceContext *& aDeviceContext) { aDeviceContext=mContext;if(mContext)mContext->AddRef();return mContext?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMRender::LockDrawingSurface(PRInt32 aX, PRInt32 aY, PRUint32 aWidth, PRUint32 aHeight, void **aBits, PRInt32 *aStride, PRInt32 *aWidthBytes, PRUint32 aFlags) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::UnlockDrawingSurface(void) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::SelectOffScreenDrawingSurface(nsDrawingSurface aSurface) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::GetDrawingSurface(nsDrawingSurface *aSurface) { if (!aSurface) return NS_ERROR_NULL_POINTER; *aSurface=(nsDrawingSurface)mPS; return NS_OK; }
NS_IMETHODIMP PMRender::GetHints(PRUint32& aResult) { aResult=0; return NS_OK; }
NS_IMETHODIMP PMRender::PushState(void) { return NS_OK; }
NS_IMETHODIMP PMRender::PopState(PRBool &aClipEmpty) { aClipEmpty=PR_FALSE; return NS_OK; }
NS_IMETHODIMP PMRender::IsVisibleRect(const nsRect& aRect, PRBool &aIsVisible) { aIsVisible=(aRect.width>0 && aRect.height>0)?PR_TRUE:PR_FALSE; return NS_OK; }
NS_IMETHODIMP PMRender::SetClipRect(const nsRect& aRect, nsClipCombine aCombine, PRBool &aClipEmpty) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::GetClipRect(nsRect &aRect, PRBool &aHasLocalClip) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::SetLineStyle(nsLineStyle aLineStyle) { mLine=aLineStyle; return NS_OK; }
NS_IMETHODIMP PMRender::GetLineStyle(nsLineStyle &aLineStyle) { aLineStyle=mLine; return NS_OK; }
NS_IMETHODIMP PMRender::SetClipRegion(const nsIRegion& aRegion, nsClipCombine aCombine, PRBool &aClipEmpty) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::GetClipRegion(nsIRegion **aRegion) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::SetColor(nscolor aColor)
{
  mColor = aColor;
  if (!mPS)
    return NS_ERROR_FAILURE;

  /* LCOLF_RGB uses 0x00RRGGBB in GPI, not an RGB macro. */
  LONG rgb = ((LONG)NS_GET_R(aColor) << 16)
           | ((LONG)NS_GET_G(aColor) << 8)
           |  (LONG)NS_GET_B(aColor);
  return GpiSetColor(mPS, rgb) == GPI_ERROR ? NS_ERROR_FAILURE : NS_OK;
}
NS_IMETHODIMP PMRender::GetColor(nscolor &aColor) const { aColor=mColor; return NS_OK; }
NS_IMETHODIMP PMRender::SetFont(const nsFont& aFont) {if(!mContext)return NS_ERROR_FAILURE;nsIFontMetrics* f=0;nsresult rv=mContext->GetMetricsFor(aFont,f);if(NS_FAILED(rv))return rv;rv=SetFont(f);f->Release();return rv;}
NS_IMETHODIMP PMRender::SetFont(nsIFontMetrics *aFontMetrics) {if(mFontMetrics)mFontMetrics->Release();mFontMetrics=aFontMetrics;if(mFontMetrics)mFontMetrics->AddRef();return mFontMetrics?NS_OK:NS_ERROR_NULL_POINTER;}
NS_IMETHODIMP PMRender::GetFontMetrics(nsIFontMetrics *&aFontMetrics) {aFontMetrics=mFontMetrics;if(mFontMetrics)mFontMetrics->AddRef();return mFontMetrics?NS_OK:NS_ERROR_FAILURE;}
NS_IMETHODIMP PMRender::Translate(nscoord aX, nscoord aY) { mXOffset+=aX; mYOffset+=aY; return NS_OK; }
NS_IMETHODIMP PMRender::Scale(float aSx, float aSy) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::GetCurrentTransform(nsTransform2D *&aTransform) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::CreateDrawingSurface(nsRect *aBounds, PRUint32 aSurfFlags, nsDrawingSurface &aSurface) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::DestroyDrawingSurface(nsDrawingSurface aDS) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::DrawLine(nscoord aX0, nscoord aY0, nscoord aX1, nscoord aY1) { if (!mPS) return NS_ERROR_FAILURE; POINTL p; p.x=aX0+mXOffset; p.y=mHeight-aY0-mYOffset; GpiMove(mPS,&p); p.x=aX1+mXOffset; p.y=mHeight-aY1-mYOffset; GpiLine(mPS,&p); return NS_OK; }
NS_IMETHODIMP PMRender::DrawPolyline(const nsPoint aPoints[], PRInt32 aNumPoints) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::DrawRect(const nsRect& aRect) { return DrawRect(aRect.x,aRect.y,aRect.width,aRect.height); }
NS_IMETHODIMP PMRender::DrawRect(nscoord aX, nscoord aY, nscoord aWidth, nscoord aHeight) { if (!mPS) return NS_ERROR_FAILURE; POINTL p; p.x=aX+mXOffset; p.y=mHeight-aY-mYOffset; GpiMove(mPS,&p); p.x+=aWidth-1; p.y-=aHeight-1; GpiBox(mPS,DRO_OUTLINE,&p,0L,0L); return NS_OK; }
NS_IMETHODIMP PMRender::FillRect(const nsRect& aRect) { return FillRect(aRect.x,aRect.y,aRect.width,aRect.height); }
NS_IMETHODIMP PMRender::FillRect(nscoord aX, nscoord aY, nscoord aWidth, nscoord aHeight) { if (!mPS) return NS_ERROR_FAILURE; POINTL p; p.x=aX+mXOffset; p.y=mHeight-aY-mYOffset; GpiMove(mPS,&p); p.x+=aWidth-1; p.y-=aHeight-1; GpiBox(mPS,DRO_FILL,&p,0L,0L); return NS_OK; }
NS_IMETHODIMP PMRender::DrawPolygon(const nsPoint aPoints[], PRInt32 aNumPoints) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::FillPolygon(const nsPoint aPoints[], PRInt32 aNumPoints) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::DrawEllipse(const nsRect& aRect) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::DrawEllipse(nscoord aX, nscoord aY, nscoord aWidth, nscoord aHeight) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::FillEllipse(const nsRect& aRect) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::FillEllipse(nscoord aX, nscoord aY, nscoord aWidth, nscoord aHeight) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::DrawArc(const nsRect& aRect, float aStartAngle, float aEndAngle) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::DrawArc(nscoord aX, nscoord aY, nscoord aWidth, nscoord aHeight, float aStartAngle, float aEndAngle) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::FillArc(const nsRect& aRect, float aStartAngle, float aEndAngle) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::FillArc(nscoord aX, nscoord aY, nscoord aWidth, nscoord aHeight, float aStartAngle, float aEndAngle) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::GetWidth(char aC, nscoord &aWidth) { return GetWidth(&aC,(PRUint32)1,aWidth); }
NS_IMETHODIMP PMRender::GetWidth(PRUnichar aC, nscoord &aWidth, PRInt32 *aFontID) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::GetWidth(const nsString& aString, nscoord &aWidth, PRInt32 *aFontID) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::GetWidth(const char* aString, nscoord& aWidth) { return GetWidth(aString,(PRUint32)(aString?strlen(aString):0),aWidth); }
NS_IMETHODIMP PMRender::GetWidth(const char* aString, PRUint32 aLength, nscoord& aWidth) { if (!mPS || !aString) return NS_ERROR_FAILURE; POINTL pts[TXTBOX_COUNT]; if (!GpiQueryTextBox(mPS,(LONG)aLength,(PCH)aString,TXTBOX_COUNT,pts)) return NS_ERROR_FAILURE; aWidth=pts[TXTBOX_CONCAT].x; return NS_OK; }
NS_IMETHODIMP PMRender::GetWidth(const PRUnichar *aString, PRUint32 aLength, nscoord &aWidth, PRInt32 *aFontID) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::DrawString(const char *aString, PRUint32 aLength, nscoord aX, nscoord aY, const nscoord* aSpacing) { (void)aSpacing; if(!mPS||!aString) return NS_ERROR_FAILURE; POINTL p; p.x=aX+mXOffset; p.y=mHeight-aY-mYOffset; return GpiCharStringAt(mPS,&p,(LONG)aLength,(PCH)aString)==GPI_ERROR ? NS_ERROR_FAILURE : NS_OK; }
NS_IMETHODIMP PMRender::DrawString(const PRUnichar *aString, PRUint32 aLength, nscoord aX, nscoord aY, PRInt32 aFontID, const nscoord* aSpacing) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::DrawString(const nsString& aString, nscoord aX, nscoord aY, PRInt32 aFontID, const nscoord* aSpacing) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::DrawImage(nsIImage *aImage, nscoord aX, nscoord aY) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::DrawImage(nsIImage *aImage, nscoord aX, nscoord aY, nscoord aWidth, nscoord aHeight) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::DrawImage(nsIImage *aImage, const nsRect& aRect) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::DrawImage(nsIImage *aImage, const nsRect& aSRect, const nsRect& aDRect) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::CopyOffScreenBits(nsDrawingSurface aSrcSurf, PRInt32 aSrcX, PRInt32 aSrcY, const nsRect &aDestBounds, PRUint32 aCopyFlags) { return NS_ERROR_NOT_IMPLEMENTED; }
