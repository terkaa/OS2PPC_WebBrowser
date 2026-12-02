/* Adapted to Mozilla M7's 1999 nsIRegion interface, OS/2 PPC PM/GPI.
 * OS/2 region coordinate space here is Mozilla pixel space: x right, y down.
 * Conversion to GPI window bottom-left coordinates is done by PMRender.
 * Original design: Warpzilla nsRegionOS2.cpp, John Fairhurst (1999), MPL 1.1.
 */
#include "PMRGN.H"
#include "NSISUP.H"
#include "NSERROR.H"
#include <stdlib.h>
#include <string.h>

static HPS sRegionPS = 0;
static PRInt32 sRegionUsers = 0;
static const nsIID kPMRegionIID = NS_IREGION_IID;
NS_IMPL_ISUPPORTS(PMRegion,kPMRegionIID)

PMRegion::PMRegion():mRegion(0),mType(RGN_NULL),mOwnPS(PR_FALSE)
{ NS_INIT_REFCNT(); }

PMRegion::~PMRegion()
{
  if(mRegion && sRegionPS) GpiDestroyRegion(sRegionPS,mRegion);
  mRegion=0;
  if(mOwnPS && sRegionUsers>0) {
    --sRegionUsers;
    if(sRegionUsers==0 && sRegionPS) { WinReleasePS(sRegionPS); sRegionPS=0; }
  }
}

nsresult PMRegion::Init(void)
{
  if(mRegion) return NS_OK;
  if(!sRegionPS) sRegionPS=WinGetPS(HWND_DESKTOP);
  if(!sRegionPS) return NS_ERROR_FAILURE;
  mRegion=GpiCreateRegion(sRegionPS,0,0);
  if(!mRegion || mRegion==HRGN_ERROR) { mRegion=0; return NS_ERROR_FAILURE; }
  ++sRegionUsers; mOwnPS=PR_TRUE; mType=RGN_NULL;
  return NS_OK;
}

PMRegion* M7NewRegion()
{
  PMRegion* p=new PMRegion;
  if(!p) return 0;
  p->AddRef();
  if(NS_FAILED(p->Init())) {p->Release(); return 0;}
  return p;
}

void PMRegion::SetTo(const nsIRegion& other)
{
  if(!mRegion) return;
  void* h=0;
  if(NS_FAILED(other.GetNativeRegion(h)) || !h) return;
  mType=GpiCombineRegion(sRegionPS,mRegion,(HRGN)h,0,CRGN_COPY);
}
void PMRegion::SetTo(PRInt32 x,PRInt32 y,PRInt32 w,PRInt32 h)
{
  if(!mRegion) return;
  if(w<=0 || h<=0) { GpiSetRegion(sRegionPS,mRegion,0,0); mType=RGN_NULL; return; }
  RECTL r={x,y,x+w,y+h};
  if(GpiSetRegion(sRegionPS,mRegion,1,&r)) mType=RGN_RECT;
  else mType=RGN_ERROR;
}
void PMRegion::RectOp(LONG op,PRInt32 x,PRInt32 y,PRInt32 w,PRInt32 h)
{
  if(!mRegion) return;
  if(w<=0 || h<=0) {
    if(op==CRGN_AND) SetTo(0,0,0,0);
    return;
  }
  RECTL r={x,y,x+w,y+h};
  HRGN tmp=GpiCreateRegion(sRegionPS,1,&r);
  if(!tmp || tmp==HRGN_ERROR) return;
  mType=GpiCombineRegion(sRegionPS,mRegion,mRegion,tmp,op);
  GpiDestroyRegion(sRegionPS,tmp);
}
void PMRegion::RegionOp(LONG op,const nsIRegion& other)
{
  if(!mRegion) return;
  void* h=0;
  if(NS_FAILED(other.GetNativeRegion(h)) || !h) return;
  mType=GpiCombineRegion(sRegionPS,mRegion,mRegion,(HRGN)h,op);
}
void PMRegion::Intersect(const nsIRegion& other) {RegionOp(CRGN_AND,other);}
void PMRegion::Intersect(PRInt32 x,PRInt32 y,PRInt32 w,PRInt32 h){RectOp(CRGN_AND,x,y,w,h);}
void PMRegion::Union(const nsIRegion& other) {RegionOp(CRGN_OR,other);}
void PMRegion::Union(PRInt32 x,PRInt32 y,PRInt32 w,PRInt32 h){RectOp(CRGN_OR,x,y,w,h);}
void PMRegion::Subtract(const nsIRegion& other){RegionOp(CRGN_DIFF,other);}
void PMRegion::Subtract(PRInt32 x,PRInt32 y,PRInt32 w,PRInt32 h){RectOp(CRGN_DIFF,x,y,w,h);}
PRBool PMRegion::IsEmpty(void) {return mType==RGN_NULL ? PR_TRUE:PR_FALSE;}
PRBool PMRegion::IsEqual(const nsIRegion& other)
{
  void* h=0;
  if(!mRegion || NS_FAILED(other.GetNativeRegion(h)) || !h) return PR_FALSE;
  return GpiEqualRegion(sRegionPS,mRegion,(HRGN)h)==EQRGN_EQUAL?PR_TRUE:PR_FALSE;
}
void PMRegion::GetBoundingBox(PRInt32* x,PRInt32* y,PRInt32* w,PRInt32* h)
{
  if(!x||!y||!w||!h) return;
  *x=*y=*w=*h=0;
  if(!mRegion||mType==RGN_NULL) return;
  RECTL r;
  if(GpiQueryRegionBox(sRegionPS,mRegion,&r)==RGN_ERROR)return;
  *x=r.xLeft;*y=r.yBottom;*w=r.xRight-r.xLeft;*h=r.yTop-r.yBottom;
}
void PMRegion::Offset(PRInt32 x,PRInt32 y)
{ if(mRegion){POINTL pt={x,y};GpiOffsetRegion(sRegionPS,mRegion,&pt);} }
PRBool PMRegion::ContainsRect(PRInt32 x,PRInt32 y,PRInt32 w,PRInt32 h)
{
  if(!mRegion || w<=0 || h<=0) return PR_FALSE;
  RECTL r={x,y,x+w,y+h};
  return GpiRectInRegion(sRegionPS,mRegion,&r)==RRGN_INSIDE?PR_TRUE:PR_FALSE;
}
NS_IMETHODIMP PMRegion::GetRects(nsRegionRectSet** result)
{
  if(!result) return NS_ERROR_NULL_POINTER;
  nsRegionRectSet* set=*result;
  PRUint32 capacity=set?set->mRectsLen:0;
  if(capacity==0) {
    set=(nsRegionRectSet*)malloc(sizeof(nsRegionRectSet)+7*sizeof(nsRegionRect));
    if(!set)return NS_ERROR_OUT_OF_MEMORY;
    capacity=8;set->mRectsLen=capacity;
  }
  set->mNumRects=0;set->mArea=0;
  if(mRegion && mType!=RGN_NULL) {
    RGNRECT query={1,16,0,RECTDIR_LFRT_TOPBOT};
    RECTL batch[16];
    for(;;) {
      if(!GpiQueryRegionRects(sRegionPS,mRegion,0,&query,batch))break;
      ULONG n=query.crcReturned;
      for(ULONG i=0;i<n;i++) {
        if(set->mNumRects>=capacity) {
          PRUint32 newcap=capacity*2;
          void* p=realloc(set,sizeof(nsRegionRectSet)+(newcap-1)*sizeof(nsRegionRect));
          if(!p) { *result=set; return NS_ERROR_OUT_OF_MEMORY; }
          set=(nsRegionRectSet*)p;capacity=newcap;set->mRectsLen=capacity;
        }
        nsRegionRect* r=&set->mRects[set->mNumRects++];
        r->x=batch[i].xLeft;r->y=batch[i].yBottom;
        r->width=batch[i].xRight-batch[i].xLeft;
        r->height=batch[i].yTop-batch[i].yBottom;
        set->mArea+=(PRUint32)r->width*(PRUint32)r->height;
      }
      if(n<query.crc || n==0) break;
      query.ircStart+=n;
    }
  }
  *result=set;
  return NS_OK;
}
NS_IMETHODIMP PMRegion::FreeRects(nsRegionRectSet* set)
{ if(set)free(set);return NS_OK;}
NS_IMETHODIMP PMRegion::GetNativeRegion(void*& r) const
{ r=(void*)mRegion;return mRegion?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMRegion::GetRegionComplexity(nsRegionComplexity& result) const
{
  if(mType==RGN_NULL) result=eRegionComplexity_empty;
  else if(mType==RGN_RECT) result=eRegionComplexity_rect;
  else result=eRegionComplexity_complex;
  return NS_OK;
}
