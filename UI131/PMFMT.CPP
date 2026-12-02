#include "PMFMT.H"
#include "NSISUP.H"
#include "NSERROR.H"
#include "NSIDEV.H"
#include "NSUNIT.H"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
static const nsIID kPMFontIID = NS_IFONT_METRICS_IID;
NS_IMPL_ISUPPORTS(PMFontMetrics,kPMFontIID)
PMFontMetrics::PMFontMetrics(HWND w):mWindow(w),mFont(0),mValid(PR_FALSE) { NS_INIT_REFCNT(); memset(&mNative,0,sizeof(mNative)); memset(&mHandle,0,sizeof(mHandle)); }
PMFontMetrics::~PMFontMetrics() { if(mFont)delete mFont; }
/* IBM nsFontMetricsOS2.cpp: getMetrics, RealizeFont and SelectIntoPS.
 * Use the original OS/2 western generic names (os2pref.js), and the
 * original outline aliases. Prefer an outline for scalable HTML sizes.
 * The M7 interface has no language-group or font-cache service here. */
static PRBool SelectFace(HPS ps, const char* name, LONG points, FATTRS& attr)
{
  LONG want=0;
  LONG count=GpiQueryFonts(ps,QF_PUBLIC|QF_PRIVATE,(PSZ)name,&want,0,0);
  if(count<=0 || count==GPI_ALTERROR)return PR_FALSE;
  FONTMETRICS* fm=new FONTMETRICS[count];
  if(!fm)return PR_FALSE;
  LONG n=count;
  LONG rc=GpiQueryFonts(ps,QF_PUBLIC|QF_PRIVATE,(PSZ)name,&n,sizeof(FONTMETRICS),fm);
  LONG best=-1, delta=0x7fffffffL;
  if(rc!=GPI_ALTERROR)for(LONG i=0;i<n && i<count;i++) {
    if(fm[i].fsDefn & FM_DEFN_OUTLINE){best=i;break;}
    LONG d=abs((int)(fm[i].sNominalPointSize/10-points));
    if(d<delta){best=i;delta=d;}
  }
  if(best>=0) {
    strncpy(attr.szFacename,fm[best].szFacename,sizeof(attr.szFacename)-1);
    attr.usCodePage=fm[best].usCodePage;
    if(fm[best].fsDefn & FM_DEFN_OUTLINE)
      attr.fsFontUse=FATTR_FONTUSE_OUTLINE|FATTR_FONTUSE_TRANSFORMABLE;
    else {
      attr.lMaxBaselineExt=fm[best].lMaxBaselineExt;
      attr.lAveCharWidth=fm[best].lAveCharWidth;
    }
  }
  delete[] fm;
  return best>=0;
}
PRBool PMFontHandle::SelectIntoPS(HPS ps,LONG lcid)
{
  if(!valid || !ps)return PR_FALSE;
  if(GpiCreateLogFont(ps,0,lcid,&fattrs)==GPI_ERROR)return PR_FALSE;
  if((fattrs.fsFontUse & FATTR_FONTUSE_OUTLINE) && !GpiSetCharBox(ps,&charbox)) {
    GpiDeleteSetId(ps,lcid);return PR_FALSE;
  }
  if(!GpiSetCharSet(ps,lcid)){GpiDeleteSetId(ps,lcid);return PR_FALSE;}
  return PR_TRUE;
}
NS_IMETHODIMP PMFontMetrics::Init(const nsFont& aFont, nsIDeviceContext *aContext) { if (!mWindow) return NS_ERROR_FAILURE; if (mFont) delete mFont; mFont=new nsFont(aFont); if(!mFont) return NS_ERROR_OUT_OF_MEMORY; HPS ps=WinGetPS(mWindow); if(!ps) return NS_ERROR_FAILURE;
  memset(&mHandle,0,sizeof(mHandle));
  mHandle.fattrs.usRecordLength=sizeof(FATTRS);
  float app2dev=1.0f, dev2twip=1.0f;
  if(aContext){aContext->GetAppUnitsToDevUnits(app2dev);aContext->GetDevUnitsToTwips(dev2twip);}
  LONG points=NSToCoordRound(aFont.size*app2dev*dev2twip/20.0f);
  LONG pixels=NSToCoordRound(aFont.size*app2dev);if(pixels<1)pixels=1;
  mHandle.charbox.cx=mHandle.charbox.cy=MAKEFIXED(pixels,0);
  nsAutoString family; aFont.GetFirstFamily(family);
  char name[128];family.ToCString(name,sizeof(name));
  const char* face=name;
  const char* fallback="Tms Rmn";
  if(!stricmp(name,"serif") || !stricmp(name,"Times") || !stricmp(name,"Times Roman") || !stricmp(name,"Tms Rmn"))face="Times New Roman";
  else if(!stricmp(name,"sans-serif") || !stricmp(name,"Helv") || !stricmp(name,"Helvetica")){face="Arial";fallback="Helv";}
  else if(!stricmp(name,"monospace") || !stricmp(name,"Courier")){face="Courier New";fallback="Courier";}
  mHandle.valid=SelectFace(ps,face,points,mHandle.fattrs);
  if(!mHandle.valid)mHandle.valid=SelectFace(ps,fallback,points,mHandle.fattrs);
  /* Original Warpzilla fallback for bold/italic when no specific face. */
  if(aFont.weight>NS_FONT_WEIGHT_NORMAL)mHandle.fattrs.fsSelection|=FATTR_SEL_BOLD;
  if(aFont.style==NS_FONT_STYLE_ITALIC || aFont.style==NS_FONT_STYLE_OBLIQUE)mHandle.fattrs.fsSelection|=FATTR_SEL_ITALIC;
  LONG old=GpiQueryCharSet(ps);
  SIZEF oldbox; BOOL havebox=GpiQueryCharBox(ps,&oldbox);
  PRBool selected=mHandle.SelectIntoPS(ps,1);
  if(!selected)mHandle.valid=PR_FALSE;
  mValid=GpiQueryFontMetrics(ps,(LONG)sizeof(mNative),&mNative)?PR_TRUE:PR_FALSE;
  if(selected){GpiSetCharSet(ps,old);GpiDeleteSetId(ps,1);}
  if(havebox)GpiSetCharBox(ps,&oldbox);
  fprintf(stderr,"AN FONT requested=%s face=%s size=%ld weight=%u style=%u selected=%d height=%ld\n",name,mHandle.fattrs.szFacename,(long)pixels,(unsigned)aFont.weight,(unsigned)aFont.style,(int)selected,(long)mNative.lMaxBaselineExt);
  WinReleasePS(ps);
  /* IBM nsFontMetricsOS2: native pixel metrics become app units. */
  if(mValid && aContext) {
    float dev2app=1.0f; aContext->GetDevUnitsToAppUnits(dev2app);
    mNative.lXHeight=NSToCoordRound(mNative.lXHeight*dev2app);
    mNative.lSuperscriptYOffset=NSToCoordRound(mNative.lSuperscriptYOffset*dev2app);
    mNative.lSubscriptYOffset=NSToCoordRound(mNative.lSubscriptYOffset*dev2app);
    mNative.lStrikeoutPosition=NSToCoordRound(mNative.lStrikeoutPosition*dev2app);
    mNative.lStrikeoutSize=NSToCoordRound(mNative.lStrikeoutSize*dev2app);
    mNative.lUnderscorePosition=NSToCoordRound(mNative.lUnderscorePosition*dev2app);
    mNative.lUnderscoreSize=NSToCoordRound(mNative.lUnderscoreSize*dev2app);
    mNative.lMaxBaselineExt=NSToCoordRound(mNative.lMaxBaselineExt*dev2app);
    mNative.lInternalLeading=NSToCoordRound(mNative.lInternalLeading*dev2app);
    mNative.lMaxAscender=NSToCoordRound(mNative.lMaxAscender*dev2app);
    mNative.lMaxDescender=NSToCoordRound(mNative.lMaxDescender*dev2app);
    mNative.lMaxCharInc=NSToCoordRound(mNative.lMaxCharInc*dev2app);
  }
  return mValid?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMFontMetrics::Destroy() { mValid=PR_FALSE; if(mFont) {delete mFont;mFont=0;} return NS_OK; }
NS_IMETHODIMP PMFontMetrics::GetXHeight(nscoord& aResult) { aResult=(nscoord)mNative.lXHeight;return mValid?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMFontMetrics::GetSuperscriptOffset(nscoord& aResult) { aResult=(nscoord)mNative.lSuperscriptYOffset;return mValid?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMFontMetrics::GetSubscriptOffset(nscoord& aResult) { aResult=(nscoord)mNative.lSubscriptYOffset;return mValid?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMFontMetrics::GetStrikeout(nscoord& aOffset, nscoord& aSize) { aOffset=(nscoord)mNative.lStrikeoutPosition;aSize=(nscoord)mNative.lStrikeoutSize;return mValid?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMFontMetrics::GetUnderline(nscoord& aOffset, nscoord& aSize) { aOffset=(nscoord)(-mNative.lUnderscorePosition);aSize=(nscoord)mNative.lUnderscoreSize;return mValid?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMFontMetrics::GetHeight(nscoord &aHeight) { aHeight=(nscoord)mNative.lMaxBaselineExt;return mValid?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMFontMetrics::GetLeading(nscoord &aLeading) { aLeading=(nscoord)mNative.lInternalLeading;return mValid?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMFontMetrics::GetMaxAscent(nscoord &aAscent) { aAscent=(nscoord)mNative.lMaxAscender;return mValid?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMFontMetrics::GetMaxDescent(nscoord &aDescent) { aDescent=(nscoord)mNative.lMaxDescender;return mValid?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMFontMetrics::GetMaxAdvance(nscoord &aAdvance) { aAdvance=(nscoord)mNative.lMaxCharInc;return mValid?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMFontMetrics::GetFont(const nsFont *&aFont) { aFont=mFont;return mFont?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMFontMetrics::GetFontHandle(nsFontHandle &aHandle) { aHandle=(nsFontHandle)&mHandle;return mHandle.valid?NS_OK:NS_ERROR_FAILURE; }
