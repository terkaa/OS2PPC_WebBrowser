#include "NSIIMG.H"
#include <stdio.h>
/* M7 rendering API to native OS/2 PM GPI; unfinished methods return explicit errors. */
#include "PMREN.H"
extern nsresult M7DrawBitmap(HPS,PRInt32,nsIImage*,const nsRect&,const nsRect&);
#include "NSIDEV.H"
#include "NSIFONT.H"
#include "PMFMT.H"
#include "NSFONT.H"
#include "NSUNIT.H"
#include "NSSTRING.H"
#include "NSISUP.H"
#include "NSERROR.H"
#include <string.h>
#include <stdlib.h>
static const nsIID kPMRenderIID = NS_IRENDERING_CONTEXT_IID;
NS_IMPL_ISUPPORTS(PMRender, kPMRenderIID)
PMRender::PMRender():mClip(0),mStack(0),mClipTouched(PR_FALSE),mContext(0),mFontMetrics(0),mOwnPS(PR_FALSE),mPS(0),mHeight(0),mColor(NS_RGB(0,0,0)),mLine(nsLineStyle_kSolid),mXOffset(0),mYOffset(0) { NS_INIT_REFCNT(); }
PMRender::~PMRender() {
  while(mStack) { PMClipState* n=mStack->prev; if(mStack->clip)mStack->clip->Release();delete mStack;mStack=n; }
  if(mClip)mClip->Release();
  if(mClipTouched && mPS) {HRGN old=0;GpiSetClipRegion(mPS,0,&old);if(old && old!=HRGN_ERROR)GpiDestroyRegion(mPS,old);}
  if(mFontMetrics)mFontMetrics->Release();
  if(mOwnPS && mPS)WinReleasePS(mPS);
}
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
NS_IMETHODIMP PMRender::PushState(void) {
  PMClipState* state=new PMClipState;
  if(!state)return NS_ERROR_OUT_OF_MEMORY;
  state->prev=mStack;state->clip=0;
  state->x=mXOffset;state->y=mYOffset;state->color=mColor;state->line=mLine;
  if(mClip) {
    state->clip=M7NewRegion();
    if(!state->clip){delete state;return NS_ERROR_OUT_OF_MEMORY;}
    state->clip->SetTo(*mClip);
  }
  mStack=state;
  return NS_OK;
}
NS_IMETHODIMP PMRender::PopState(PRBool &aClipEmpty) {
  aClipEmpty=PR_FALSE;
  if(!mStack)return NS_ERROR_FAILURE;
  PMClipState* s=mStack;mStack=s->prev;
  mXOffset=s->x;mYOffset=s->y;mLine=s->line;
  if(mClip)mClip->Release();
  mClip=s->clip;
  nsresult rv=ApplyClip(aClipEmpty);
  SetColor(s->color);
  delete s;
  return rv;
}
NS_IMETHODIMP PMRender::IsVisibleRect(const nsRect& aRect, PRBool &aIsVisible) {
  aIsVisible=(aRect.width>0 && aRect.height>0)?PR_TRUE:PR_FALSE;
  if(aIsVisible && mClip) {
    PMRegion* t=M7NewRegion();
    if(!t)return NS_ERROR_OUT_OF_MEMORY;
    t->SetTo(*mClip);
    float app2dev=1.0f; if(mContext)mContext->GetAppUnitsToDevUnits(app2dev);
    nsRect r(aRect);r.x+=mXOffset;r.y+=mYOffset;r.ScaleRoundOut(app2dev);
    t->Intersect(r.x,r.y,r.width,r.height);
    aIsVisible=!t->IsEmpty();t->Release();
  }
  return NS_OK;
}
NS_IMETHODIMP PMRender::SetClipRect(const nsRect& rect, nsClipCombine mode, PRBool &empty) {
  if(!mClip) {mClip=M7NewRegion();if(!mClip)return NS_ERROR_OUT_OF_MEMORY;
    if(mode==nsClipCombine_kIntersect || mode==nsClipCombine_kSubtract)
      mClip->SetTo(0,0,32767,32767);
  }
  float app2dev=1.0f; if(mContext)mContext->GetAppUnitsToDevUnits(app2dev);
  nsRect r(rect);r.x+=mXOffset;r.y+=mYOffset;r.ScaleRoundOut(app2dev);
  PRInt32 x=r.x,y=r.y;
  if(mode==nsClipCombine_kReplace)mClip->SetTo(x,y,r.width,r.height);
  else if(mode==nsClipCombine_kIntersect)mClip->Intersect(x,y,r.width,r.height);
  else if(mode==nsClipCombine_kUnion)mClip->Union(x,y,r.width,r.height);
  else if(mode==nsClipCombine_kSubtract)mClip->Subtract(x,y,r.width,r.height);
  else return NS_ERROR_FAILURE;
  return ApplyClip(empty);
}
NS_IMETHODIMP PMRender::GetClipRect(nsRect &r, PRBool &exists) {
  exists=mClip?PR_TRUE:PR_FALSE;
  if(mClip){mClip->GetBoundingBox(&r.x,&r.y,&r.width,&r.height);float dev2app=1.0f;if(mContext)mContext->GetDevUnitsToAppUnits(dev2app);r.ScaleRoundOut(dev2app);r.x-=mXOffset;r.y-=mYOffset;}
  else r.SetRect(0,0,0,0);
  return NS_OK;
}
NS_IMETHODIMP PMRender::SetLineStyle(nsLineStyle aLineStyle) { mLine=aLineStyle; return NS_OK; }
NS_IMETHODIMP PMRender::GetLineStyle(nsLineStyle &aLineStyle) { aLineStyle=mLine; return NS_OK; }
NS_IMETHODIMP PMRender::SetClipRegion(const nsIRegion& r, nsClipCombine mode, PRBool &empty) {
  if(!mClip) {mClip=M7NewRegion();if(!mClip)return NS_ERROR_OUT_OF_MEMORY;
    if(mode==nsClipCombine_kIntersect || mode==nsClipCombine_kSubtract)
      mClip->SetTo(0,0,32767,32767);
  }
  if(mode==nsClipCombine_kReplace)mClip->SetTo(r);
  else if(mode==nsClipCombine_kIntersect)mClip->Intersect(r);
  else if(mode==nsClipCombine_kUnion)mClip->Union(r);
  else if(mode==nsClipCombine_kSubtract)mClip->Subtract(r);
  else return NS_ERROR_FAILURE;
  return ApplyClip(empty);
}
NS_IMETHODIMP PMRender::GetClipRegion(nsIRegion **r) {
  if(!r)return NS_ERROR_NULL_POINTER;
  *r=0;
  if(mClip){PMRegion* copy=M7NewRegion();if(!copy)return NS_ERROR_OUT_OF_MEMORY;copy->SetTo(*mClip);*r=copy;}
  return NS_OK;
}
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
NS_IMETHODIMP PMRender::SetFont(nsIFontMetrics *aFontMetrics) {if(aFontMetrics)aFontMetrics->AddRef();if(mFontMetrics)mFontMetrics->Release();mFontMetrics=aFontMetrics;return mFontMetrics?NS_OK:NS_ERROR_NULL_POINTER;}
NS_IMETHODIMP PMRender::GetFontMetrics(nsIFontMetrics *&aFontMetrics) {aFontMetrics=mFontMetrics;if(mFontMetrics)mFontMetrics->AddRef();return mFontMetrics?NS_OK:NS_ERROR_FAILURE;}
NS_IMETHODIMP PMRender::Translate(nscoord aX, nscoord aY) { mXOffset+=aX; mYOffset+=aY; return NS_OK; }
NS_IMETHODIMP PMRender::Scale(float aSx, float aSy) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::GetCurrentTransform(nsTransform2D *&aTransform) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::CreateDrawingSurface(nsRect *aBounds, PRUint32 aSurfFlags, nsDrawingSurface &aSurface) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::DestroyDrawingSurface(nsDrawingSurface aDS) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::DrawLine(nscoord aX0, nscoord aY0, nscoord aX1, nscoord aY1) { if (!mPS) return NS_ERROR_FAILURE; float app2dev=1.0f;if(mContext)mContext->GetAppUnitsToDevUnits(app2dev); POINTL p; p.x=NSToCoordRound((aX0+mXOffset)*app2dev); p.y=mHeight-NSToCoordRound((aY0+mYOffset)*app2dev)-1; GpiMove(mPS,&p); p.x=NSToCoordRound((aX1+mXOffset)*app2dev); p.y=mHeight-NSToCoordRound((aY1+mYOffset)*app2dev)-1; GpiLine(mPS,&p); return NS_OK; }
NS_IMETHODIMP PMRender::DrawPolyline(const nsPoint aPoints[], PRInt32 aNumPoints) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMRender::DrawRect(const nsRect& aRect) { return DrawRect(aRect.x,aRect.y,aRect.width,aRect.height); }
NS_IMETHODIMP PMRender::DrawRect(nscoord aX, nscoord aY, nscoord aWidth, nscoord aHeight) { if (!mPS) return NS_ERROR_FAILURE; /* IBM NS2PM_ININ: inclusive GPI rectangle. */ float app2dev=1.0f;if(mContext)mContext->GetAppUnitsToDevUnits(app2dev); nsRect r(aX+mXOffset,aY+mYOffset,aWidth,aHeight);r.ScaleRoundOut(app2dev);if(r.width<=0 || r.height<=0)return NS_OK; POINTL p; p.x=r.x; p.y=mHeight-r.y-1; GpiMove(mPS,&p); p.x+=r.width-1; p.y-=r.height-1; GpiBox(mPS,DRO_OUTLINE,&p,0L,0L); return NS_OK; }
NS_IMETHODIMP PMRender::FillRect(const nsRect& aRect) { return FillRect(aRect.x,aRect.y,aRect.width,aRect.height); }
NS_IMETHODIMP PMRender::FillRect(nscoord aX, nscoord aY, nscoord aWidth, nscoord aHeight) { if (!mPS) return NS_ERROR_FAILURE; /* IBM NS2PM_ININ: inclusive GPI rectangle. */ float app2dev=1.0f;if(mContext)mContext->GetAppUnitsToDevUnits(app2dev); nsRect r(aX+mXOffset,aY+mYOffset,aWidth,aHeight);r.ScaleRoundOut(app2dev);if(r.width<=0 || r.height<=0)return NS_OK; POINTL p; p.x=r.x; p.y=mHeight-r.y-1; GpiMove(mPS,&p); p.x+=r.width-1; p.y-=r.height-1; LONG gr=GpiBox(mPS,DRO_FILL,&p,0L,0L); fprintf(stderr,"AG GPI fill ps=%lx rect=%ld,%ld %ldx%ld off=%ld,%ld result=%ld\n",(unsigned long)mPS,(long)aX,(long)aY,(long)aWidth,(long)aHeight,(long)mXOffset,(long)mYOffset,(long)gr); return NS_OK; }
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
/* Adapt IBM SetupFontAndColor / SelectIntoPS to the existing transient
 * PM presentation spaces. Use a temporary logical font and restore it
 * after each native operation, since the HPS is shared with PM. */
static PRBool BeginNativeFont(HPS ps,nsIFontMetrics* metrics,LONG& old,SIZEF& box,BOOL& havebox)
{
  if(!metrics)return PR_FALSE;
  nsFontHandle h=0;
  if(NS_FAILED(metrics->GetFontHandle(h)) || !h)return PR_FALSE;
  old=GpiQueryCharSet(ps);havebox=GpiQueryCharBox(ps,&box);
  PRBool ok=((PMFontHandle*)h)->SelectIntoPS(ps,1);
  if(!ok && havebox)GpiSetCharBox(ps,&box);
  return ok;
}
static void EndNativeFont(HPS ps,PRBool selected,LONG old,SIZEF& box,BOOL havebox)
{
  if(selected){GpiSetCharSet(ps,old);GpiDeleteSetId(ps,1);if(havebox)GpiSetCharBox(ps,&box);}
}
NS_IMETHODIMP PMRender::GetWidth(char aC, nscoord &aWidth) { return GetWidth(&aC,(PRUint32)1,aWidth); }
/* IBM nsRenderingContextOS2 Unicode overload sequence; use M7 nsString
 * ASCII conversion for initial ASCII-only pages, not the newer IBM ULS API. */
NS_IMETHODIMP PMRender::GetWidth(PRUnichar aC, nscoord &aWidth, PRInt32 *aFontID) { PRUnichar buf[1]; buf[0]=aC; return GetWidth(buf,1,aWidth,aFontID); }
NS_IMETHODIMP PMRender::GetWidth(const nsString& aString, nscoord &aWidth, PRInt32 *aFontID) { return GetWidth(aString.GetUnicode(),aString.Length(),aWidth,aFontID); }
NS_IMETHODIMP PMRender::GetWidth(const char* aString, nscoord& aWidth) { return GetWidth(aString,(PRUint32)(aString?strlen(aString):0),aWidth); }
/* IBM Warpzilla nsGfxFactoryOS2.cpp GetTextExtentPoint32: GPI chunks. */
NS_IMETHODIMP PMRender::GetWidth(const char* aString, PRUint32 aLength, nscoord& aWidth)
{
  aWidth=0;
  if(!aLength)return NS_OK;
  if(!mPS || !aString)return NS_ERROR_FAILURE;
  LONG old=0; SIZEF box; BOOL havebox=FALSE;
  PRBool selected=BeginNativeFont(mPS,mFontMetrics,old,box,havebox);
  POINTL pts[TXTBOX_COUNT]; LONG width=0; BOOL ok=TRUE;
  while(aLength) {
    ULONG chunk=aLength>512?512:aLength;
    if(!GpiQueryTextBox(mPS,chunk,(PCH)aString,TXTBOX_COUNT,pts)){ok=FALSE;break;}
    width+=pts[TXTBOX_CONCAT].x;
    aLength-=chunk; aString+=chunk;
  }
  EndNativeFont(mPS,selected,old,box,havebox);
  if(!ok)return NS_ERROR_FAILURE;
  float dev2app=1.0f;if(mContext)mContext->GetDevUnitsToAppUnits(dev2app);
  aWidth=NSToCoordRound(float(width)*dev2app);return NS_OK;
}
NS_IMETHODIMP PMRender::GetWidth(const PRUnichar *aString, PRUint32 aLength, nscoord &aWidth, PRInt32 *aFontID) { 
  aWidth=0; if(aFontID)*aFontID=0;
  if(!aLength)return NS_OK;
  if(!aString)return NS_ERROR_NULL_POINTER;
  for(PRUint32 i=0;i<aLength;i++)if(aString[i]>0x7f)return NS_ERROR_NOT_IMPLEMENTED;
  nsAutoString text; text.Append(aString,(PRInt32)aLength);
  char* buf=text.ToNewCString(); if(!buf)return NS_ERROR_OUT_OF_MEMORY;
  nsresult rv=GetWidth(buf,aLength,aWidth); delete[] buf; return rv;
 }
/* IBM nsRenderingContextOS2::SetupFontAndColor / DrawString,
 * and nsGfxFactoryOS2.cpp ExtTextOut. Retain M7/AM coordinate mapping. */
NS_IMETHODIMP PMRender::DrawString(const char *aString, PRUint32 aLength, nscoord aX, nscoord aY, const nscoord* aSpacing)
{
  if(!aLength)return NS_OK;
  if(!mPS || !aString)return NS_ERROR_FAILURE;
  nscoord ascent=0;if(mFontMetrics)mFontMetrics->GetMaxAscent(ascent);
  float app2dev=1.0f;if(mContext)mContext->GetAppUnitsToDevUnits(app2dev);
  POINTL p;
  p.x=NSToCoordRound((aX+mXOffset)*app2dev);
  p.y=mHeight-NSToCoordRound((aY+mYOffset+ascent)*app2dev)-1;
  LONG old=0;SIZEF box;BOOL havebox=FALSE;
  PRBool selected=BeginNativeFont(mPS,mFontMetrics,old,box,havebox);
  CHARBUNDLE cb;memset(&cb,0,sizeof(cb));
  cb.lColor=((LONG)NS_GET_R(mColor)<<16)|((LONG)NS_GET_G(mColor)<<8)|(LONG)NS_GET_B(mColor);
  cb.usMixMode=FM_OVERPAINT;cb.usBackMixMode=BM_LEAVEALONE;
  BOOL ok=GpiSetAttrs(mPS,PRIM_CHAR,CBB_COLOR|CBB_MIX_MODE|CBB_BACK_MIX_MODE,0,&cb);
  if(ok)ok=GpiMove(mPS,&p);
  LONG gr=GPI_ERROR;
  LONG dx[512];
  while(ok && aLength) {
    ULONG chunk=aLength>512?512:aLength;
    if(aSpacing) {
      for(ULONG i=0;i<chunk;i++)dx[i]=NSToCoordRound(aSpacing[i]*app2dev);
      gr=GpiCharStringPos(mPS,0,CHS_VECTOR,chunk,(PCH)aString,dx);
      aSpacing+=chunk;
    } else gr=GpiCharString(mPS,chunk,(PCH)aString);
    if(gr==GPI_ERROR)ok=FALSE;
    aLength-=chunk;aString+=chunk;
  }
  EndNativeFont(mPS,selected,old,box,havebox);
  fprintf(stderr,"AO GPI text x=%ld y=%ld result=%ld ok=%d\n",(long)p.x,(long)p.y,(long)gr,(int)ok);
  return ok?NS_OK:NS_ERROR_FAILURE;
}
NS_IMETHODIMP PMRender::DrawString(const PRUnichar *aString, PRUint32 aLength, nscoord aX, nscoord aY, PRInt32 aFontID, const nscoord* aSpacing) { 
  (void)aFontID; if(!aLength)return NS_OK;
  if(!aString)return NS_ERROR_NULL_POINTER;
  for(PRUint32 i=0;i<aLength;i++)if(aString[i]>0x7f)return NS_ERROR_NOT_IMPLEMENTED;
  nsAutoString text; text.Append(aString,(PRInt32)aLength);
  char* buf=text.ToNewCString(); if(!buf)return NS_ERROR_OUT_OF_MEMORY;
  nsresult rv=DrawString(buf,aLength,aX,aY,aSpacing); delete[] buf; return rv;
 }
NS_IMETHODIMP PMRender::DrawString(const nsString& aString, nscoord aX, nscoord aY, PRInt32 aFontID, const nscoord* aSpacing) { return DrawString(aString.GetUnicode(),aString.Length(),aX,aY,aFontID,aSpacing); }
NS_IMETHODIMP PMRender::DrawImage(nsIImage *im, nscoord x, nscoord y) {
  if(!im)return NS_ERROR_NULL_POINTER; float f=1; if(mContext)mContext->GetDevUnitsToAppUnits(f);
  return DrawImage(im,x,y,(nscoord)(im->GetWidth()*f),(nscoord)(im->GetHeight()*f));
}
NS_IMETHODIMP PMRender::DrawImage(nsIImage *im, nscoord x, nscoord y, nscoord w, nscoord h) { return DrawImage(im,nsRect(x,y,w,h)); }
NS_IMETHODIMP PMRender::DrawImage(nsIImage *im, const nsRect& d) {
  if(!im)return NS_ERROR_NULL_POINTER; float f=1;if(mContext)mContext->GetAppUnitsToDevUnits(f);
  nsRect dest(d);dest.x+=mXOffset;dest.y+=mYOffset;dest.ScaleRoundOut(f);
  return M7DrawBitmap(mPS,mHeight,im,nsRect(0,0,im->GetWidth(),im->GetHeight()),dest);
}
NS_IMETHODIMP PMRender::DrawImage(nsIImage *im, const nsRect& sr, const nsRect& dr) {
  if(!im)return NS_ERROR_NULL_POINTER;float f=1;if(mContext)mContext->GetAppUnitsToDevUnits(f);
  nsRect src(sr),dst(dr);src.ScaleRoundOut(f);dst.x+=mXOffset;dst.y+=mYOffset;dst.ScaleRoundOut(f);
  return M7DrawBitmap(mPS,mHeight,im,src,dst);
}
NS_IMETHODIMP PMRender::CopyOffScreenBits(nsDrawingSurface aSrcSurf, PRInt32 aSrcX, PRInt32 aSrcY, const nsRect &aDestBounds, PRUint32 aCopyFlags) { return NS_ERROR_NOT_IMPLEMENTED; }

/* Translate M7's pixel-space regions to the attached OS/2 PM presentation space.
 * Native HRGNs are always created in the TARGET HPS.  HRGNs from the
 * shared region-operations HPS cannot safely be selected into another HPS.
 */
nsresult PMRender::ApplyClip(PRBool& empty)
{
  empty=mClip ? mClip->IsEmpty() : PR_FALSE;
  if(!mPS)return NS_ERROR_FAILURE;
  HRGN native=0;
  if(mClip) {
    nsRegionRectSet* rs=0;
    nsresult rv=mClip->GetRects(&rs);
    if(NS_FAILED(rv))return rv;
    ULONG n=rs ? rs->mNumRects : 0;
    RECTL* r=0;
    if(n) {
      r=(RECTL*)malloc(n*sizeof(RECTL));
      if(!r){mClip->FreeRects(rs);return NS_ERROR_OUT_OF_MEMORY;}
      for(ULONG i=0;i<n;i++) {
        const nsRegionRect& v=rs->mRects[i];
        r[i].xLeft=v.x;r[i].xRight=v.x+v.width;
        r[i].yBottom=mHeight-v.y-v.height;r[i].yTop=mHeight-v.y;
      }
    }
    native=GpiCreateRegion(mPS,(LONG)n,r);
    if(r)free(r);
    mClip->FreeRects(rs);
    if(!native || native==HRGN_ERROR)return NS_ERROR_FAILURE;
  }
  HRGN old=0;
  LONG result=GpiSetClipRegion(mPS,native,&old);
  fprintf(stderr,"AG GPI clip ps=%lx native=%lx result=%ld empty=%d\n",(unsigned long)mPS,(unsigned long)native,(long)result,(int)empty);
  if(result==RGN_ERROR) {if(native)GpiDestroyRegion(mPS,native);return NS_ERROR_FAILURE;}
  if(old && old!=HRGN_ERROR)GpiDestroyRegion(mPS,old);
  mClipTouched=PR_TRUE;
  return NS_OK;
}
