/* M7 nsIImage adapter: opaque 24-bit bottom-up DIB and OS/2 GPI drawing.
 * PM point mapping follows IBM Warpzilla nsImageOS2::Draw.
 * No alpha, palette or native bitmap caching in this first JPEG stage. */
#define INCL_PM
#include <os2.h>
#include <string.h>
#include "NSIIMG.H"
#include "NSIREND.H"
#include "NSIDEV.H"
#include "NSRECT.H"
#include "NSERROR.H"
#include "NSGFXC35.H"
#include "NSIGFACT.H"
#include "NSICMGR.H"
#include "NSJP0788.H"
#include "PNGCID.H"
#include "GIFCID.H"
class PMImage: public nsIImage {
public:
  NS_DECL_ISUPPORTS
  PMImage():bits(0),w(0),h(0),stride(0){NS_INIT_REFCNT();memset(&info,0,sizeof(info));}
  virtual ~PMImage(){delete [] bits;}
  PRUint8* bits;PRInt32 w,h,stride;BITMAPINFO2 info;
  virtual nsresult Init(PRInt32 x,PRInt32 y,PRInt32 depth,nsMaskRequirements mask){if(bits || x<=0 || y<=0 || x>4096 || y>4096 || depth!=24 || mask!=nsMaskRequirements_kNoMask)return NS_ERROR_FAILURE;stride=(x*3+3)&~3;if(stride*y>16*1024*1024)return NS_ERROR_OUT_OF_MEMORY;bits=new PRUint8[stride*y];if(!bits)return NS_ERROR_OUT_OF_MEMORY;memset(bits,255,stride*y);w=x;h=y;info.cbFix=sizeof(BITMAPINFOHEADER2);info.cx=w;info.cy=h;info.cPlanes=1;info.cBitCount=24;return NS_OK;}
  virtual PRInt32 GetBytesPix(){return 3;}
  virtual PRBool GetIsRowOrderTopToBottom(){return PR_FALSE;}
  virtual PRInt32 GetWidth(){return w;}
  virtual PRInt32 GetHeight(){return h;}
  virtual PRUint8* GetBits(){return bits;}
  virtual PRInt32 GetLineStride(){return stride;}
  virtual PRUint8* GetAlphaBits(){return 0;}
  virtual PRInt32 GetAlphaWidth(){return 0;}
  virtual PRInt32 GetAlphaHeight(){return 0;}
  virtual PRInt32 GetAlphaLineStride(){return 0;}
  virtual void ImageUpdated(nsIDeviceContext*,PRUint8,nsRect*){}
  virtual PRBool IsOptimized(){return PR_FALSE;}
  virtual nsresult Optimize(nsIDeviceContext*){return NS_OK;}
  virtual nsColorMap* GetColorMap(){return 0;}
  virtual void SetAlphaLevel(PRInt32){}
  virtual PRInt32 GetAlphaLevel(){return 100;}
  virtual void* GetBitInfo(){return &info;}
  NS_IMETHOD Draw(nsIRenderingContext&,nsDrawingSurface,PRInt32,PRInt32,PRInt32,PRInt32);
  NS_IMETHOD Draw(nsIRenderingContext&,nsDrawingSurface,PRInt32,PRInt32,PRInt32,PRInt32,PRInt32,PRInt32,PRInt32,PRInt32);
};
NS_IMPL_ADDREF(PMImage)
NS_IMPL_RELEASE(PMImage)
NS_IMETHODIMP PMImage::QueryInterface(REFNSIID iid,void** out){if(!out)return NS_ERROR_NULL_POINTER;*out=0;if(!iid.Equals(nsIImage::GetIID())&&!iid.Equals(nsISupports::GetIID()))return NS_NOINTERFACE;*out=(nsIImage*)this;AddRef();return NS_OK;}
nsresult M7DrawBitmap(HPS ps,PRInt32 height,nsIImage* im,const nsRect& s,const nsRect& d){if(!ps||!im||!im->GetBits())return NS_ERROR_FAILURE;if(s.width<=0||s.height<=0||d.width<=0||d.height<=0)return NS_OK;POINTL p[4];p[0].x=d.x;p[0].y=height-d.y-d.height;p[1].x=d.x+d.width-1;p[1].y=height-d.y-1;p[2].x=s.x;p[2].y=im->GetHeight()-s.y-s.height;p[3].x=s.x+s.width;p[3].y=im->GetHeight()-s.y;return GpiDrawBits(ps,im->GetBits(),(PBITMAPINFO2)im->GetBitInfo(),4,p,ROP_SRCCOPY,BBO_IGNORE)==GPI_ERROR?NS_ERROR_FAILURE:NS_OK;}
NS_IMETHODIMP PMImage::Draw(nsIRenderingContext& c,nsDrawingSurface ds,PRInt32 x,PRInt32 y,PRInt32 dw,PRInt32 dh){return Draw(c,ds,0,0,w,h,x,y,dw,dh);}
NS_IMETHODIMP PMImage::Draw(nsIRenderingContext& c,nsDrawingSurface ds,PRInt32 sx,PRInt32 sy,PRInt32 sw,PRInt32 sh,PRInt32 dx,PRInt32 dy,PRInt32 dw,PRInt32 dh){nsIDeviceContext* dc=0;PRInt32 aw=0,ah=0;float f=1;if(NS_FAILED(c.GetDeviceContext(dc))||!dc)return NS_ERROR_FAILURE;dc->GetDeviceSurfaceDimensions(aw,ah);dc->GetAppUnitsToDevUnits(f);dc->Release();return M7DrawBitmap((HPS)ds,(PRInt32)(ah*f),this,nsRect(sx,sy,sw,sh),nsRect(dx,dy,dw,dh));}
static nsresult CreateImage(nsISupports* outer,REFNSIID iid,void** out){if(!out)return NS_ERROR_NULL_POINTER;*out=0;if(outer)return NS_ERROR_NO_AGGREGATION;PMImage* im=new PMImage;if(!im)return NS_ERROR_OUT_OF_MEMORY;im->AddRef();nsresult rv=im->QueryInterface(iid,out);im->Release();return rv;}
extern "C" nsresult M7GetJPGFactory(nsISupports*,const nsCID&,const char*,const char*,nsIFactory**);
extern "C" nsresult M7GetPNGFactory(nsISupports*,const nsCID&,const char*,const char*,nsIFactory**);
extern "C" nsresult M7GetGIFFactory(nsISupports*,const nsCID&,const char*,const char*,nsIFactory**);
nsresult M7RegisterImageFactories(){nsIComponentManager* cm=0;nsresult rv=NS_GetGlobalComponentManager(&cm);if(NS_FAILED(rv)||!cm)return NS_ERROR_FAILURE;static NS_DEFINE_CID(imageCID,NS_IMAGE_CID);nsIGenericFactory* f=0;rv=NS_NewGenericFactory(&f,CreateImage);if(NS_SUCCEEDED(rv)){rv=cm->RegisterFactory(imageCID,"M7 PM bitmap",0,f,PR_TRUE);f->Release();}if(NS_SUCCEEDED(rv)){nsIFactory* j=0;rv=M7GetJPGFactory(0,kJPGDecoderCID,0,0,&j);if(NS_SUCCEEDED(rv)){rv=cm->RegisterFactory(kJPGDecoderCID,"M7 JPEG decoder","component://netscape/image/decoder&type=image/jpeg",j,PR_TRUE);j->Release();}}if(NS_SUCCEEDED(rv)){nsIFactory* j=0;rv=M7GetPNGFactory(0,kPNGDecoderCID,0,0,&j);if(NS_SUCCEEDED(rv)){rv=cm->RegisterFactory(kPNGDecoderCID,"M7 PNG decoder","component://netscape/image/decoder&type=image/png",j,PR_TRUE);j->Release();}}if(NS_SUCCEEDED(rv)){nsIFactory* j=0;rv=M7GetGIFFactory(0,kGIFDecoderCID,0,0,&j);if(NS_SUCCEEDED(rv)){rv=cm->RegisterFactory(kGIFDecoderCID,"M7 GIF decoder","component://netscape/image/decoder&type=image/gif",j,PR_TRUE);j->Release();}}cm->Release();return rv;}
