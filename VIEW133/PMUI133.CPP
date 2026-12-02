/* Stage 130: actual Mozilla M7 nsIWidget event + nsIRenderingContext PM/GPI test.
 * The colored test display is strictly a backend diagnostic, not an HTML
 * rendering replacement and not XPFE browser chrome.
 */
#define INCL_PM
#include <os2.h>
#include <stdio.h>
#include <string.h>
#include "PMAPP.H"
#include "PMWID.H"
#include "NSIREND.H"
#include "NSISUP.H"
#include "NSERROR.H"
#include "NSGUIEV.H"
#include "NSRECT.H"
#include "NSIDEV.H"
#include "NSIFONT.H"
#include "NSFONT.H"
#include "NSVIEW0F.H"
#include "NSVIEW7C.H"
#include "NSIVIE9F.H"
#include "PMRGN.H"

static nsViewManager* gViewManager=0;
static nsView* gRootView=0;
static nsView* gChildView=0;
static PRInt32 gVMpaints=0;
static PRBool gViewOK=PR_FALSE;
static PRInt32 gChildCount=0;
static nsAppShell* gShell=0;
static PMWidget* gWidget=0;
static PRInt32 gWidth=0,gHeight=0,gX=0,gY=0;
static PRInt32 gMoves=0,gClicks=0,gKeys=0,gPaints=0,gResizes=0;
static char gLastKey[60]="none";
static nsIFontMetrics* gMetrics=0;
static nscoord gFontHeight=0,gAsc=0,gDesc=0,gTextWidth=0;
static PRBool gFontOK=PR_FALSE;


/* The original M7 nsView invokes nsIViewObserver::Paint through
 * nsViewManager::RenderViews. This observer is only a backend test fixture;
 * it is NOT an HTML parser and not a replacement for nsPresShell.
 */
class PMViewObserver : public nsIViewObserver {
public:
  PMViewObserver(){NS_INIT_REFCNT();}
  virtual ~PMViewObserver() {}
  NS_DECL_ISUPPORTS
  NS_IMETHOD Paint(nsIView* view,nsIRenderingContext& rc,const nsRect& dirty) {
    (void)dirty;
    ++gVMpaints;
    if(view==(nsIView*)gRootView) {
      nsRect bounds;view->GetBounds(bounds);
      rc.SetColor(NS_RGB(246,247,241));
      rc.FillRect(nsRect(0,0,bounds.width,bounds.height));
      rc.SetColor(NS_RGB(20,54,84));
      rc.FillRect(nsRect(0,0,bounds.width,64));
      rc.SetColor(NS_RGB(255,255,255));
      static const char heading[]="Mozilla M7 original nsViewManager compositor on OS/2 PPC";
      rc.DrawString(heading,(PRUint32)strlen(heading),14,35,0);
      rc.SetColor(NS_RGB(15,35,55));
      static const char msg[]="Real M7 nsView -> nsViewManager -> nsIViewObserver -> OS/2 GPI";
      rc.DrawString(msg,(PRUint32)strlen(msg),17,105,0);
      static const char status[]="GPI region clipping and child-view compositing enabled";
      rc.DrawString(status,(PRUint32)strlen(status),17,130,0);
      static const char info[]="Stage 133: no HTML frame tree connected yet";
      rc.DrawString(info,(PRUint32)strlen(info),17,158,0);
    } else if(view==(nsIView*)gChildView) {
      nsRect bounds;view->GetBounds(bounds);
      rc.SetColor(NS_RGB(210,228,241));
      rc.FillRect(nsRect(0,0,bounds.width,bounds.height));
      rc.SetColor(NS_RGB(17,49,99));
      rc.DrawRect(nsRect(0,0,bounds.width,bounds.height));
      static const char child[]="Composited child view (M7)";
      rc.DrawString(child,(PRUint32)strlen(child),8,24,0);
    }
    return NS_OK;
  }
  NS_IMETHOD HandleEvent(nsIView*,nsGUIEvent*,nsEventStatus& status) {status=nsEventStatus_eIgnore;return NS_OK;}
  NS_IMETHOD Scrolled(nsIView*) {return NS_OK;}
  NS_IMETHOD ResizeReflow(nsIView*,nscoord,nscoord) {return NS_OK;}
};
static const nsIID kObsIID=NS_IVIEWOBSERVER_IID;
NS_IMPL_ISUPPORTS(PMViewObserver,kObsIID)
static PMViewObserver* gObserver=0;

static void Put(nsIRenderingContext* r,PRInt32 x,PRInt32 y,const char* s) {
  if(!s||!r)return;
  r->DrawString(s,(PRUint32)strlen(s),x,y,0);
}

static nsEventStatus PR_CALLBACK OnM7Event(nsGUIEvent *e) {
  if (!e || !e->widget) return nsEventStatus_eIgnore;
  switch(e->message) {
  case NS_PAINT: {
    if(e->eventStructType!=NS_PAINT_EVENT)return nsEventStatus_eIgnore;
    ++gPaints;
    if(gViewOK && gViewManager) {
      nsEventStatus status=nsEventStatus_eIgnore;
      nsresult vr=gViewManager->DispatchEvent(e,status);
      if(NS_SUCCEEDED(vr) && status==nsEventStatus_eConsumeNoDefault)
        return status;  // original M7 compositor has painted the PM window
    }
    nsIRenderingContext* r=((nsPaintEvent*)e)->renderingContext;
    nsRect client;
    if(!r || NS_FAILED(e->widget->GetClientBounds(client)))return nsEventStatus_eIgnore;
    if(gFontOK) r->GetWidth("M7 GPI measured line width",gTextWidth);
    r->SetColor(NS_RGB(248,248,244));r->FillRect(client);
    r->SetColor(NS_RGB(32,59,87));r->FillRect(nsRect(0,0,client.width,50));
    r->SetColor(NS_RGB(255,255,255));Put(r,16,32,"Mozilla M7 OS/2 PPC: original view manager");
    r->SetColor(NS_RGB(24,40,56));
    Put(r,16,86,"Mozilla M7 nsIWidget / nsIDeviceContext / nsIFontMetrics / nsIRenderingContext");
    Put(r,16,115,gViewOK ? "Original M7 nsViewManager + child nsView: PASS" : "Original M7 view tree: pending / failed");
    if(gMetrics) r->SetFont(gMetrics);
    char tmp[160];
    sprintf(tmp,"Client size: %ld x %ld    Resize events: %ld",(long)client.width,(long)client.height,(long)gResizes);
    Put(r,16,160,tmp);
    sprintf(tmp,"Mouse: %ld,%ld    Moves: %ld    Clicks: %ld",(long)gX,(long)gY,(long)gMoves,(long)gClicks);
    Put(r,16,190,tmp);
    sprintf(tmp,"Keyboard events: %ld    Last key: %s",(long)gKeys,gLastKey);
    Put(r,16,220,tmp);
    sprintf(tmp,"Repaint events: %ld",(long)gPaints);
    Put(r,16,250,tmp);
    sprintf(tmp,"GPI font: %s   height=%ld  ascent=%ld  descent=%ld",gFontOK?"OK":"FAIL",(long)gFontHeight,(long)gAsc,(long)gDesc);
    Put(r,16,278,tmp);
    sprintf(tmp,"GPI measured line width: %ld px",(long)gTextWidth);Put(r,16,303,tmp);
    r->SetColor(NS_RGB(30,92,152));r->DrawRect(nsRect(14,320,client.width>30?client.width-28:0,50));
    r->DrawLine(20,345,client.width>35?client.width-20:20,345);
    r->SetColor(NS_RGB(25,25,25));Put(r,23,365,"M7 GPI text metrics verified; layout engine not yet attached");
    return nsEventStatus_eConsumeNoDefault;
  }
  case NS_SIZE:
    ++gResizes;
    if(e->eventStructType==NS_SIZE_EVENT) {nsSizeEvent* s=(nsSizeEvent*)e;gWidth=s->mWinWidth;gHeight=s->mWinHeight;}
    fprintf(stderr,"M7W133: NS_SIZE %ld x %ld\n",(long)gWidth,(long)gHeight);
    if(gViewOK && gViewManager){nsEventStatus status=nsEventStatus_eIgnore;gViewManager->DispatchEvent(e,status);}
    return nsEventStatus_eIgnore;
  case NS_MOUSE_MOVE: {
    nsMouseEvent* m=(nsMouseEvent*)e;gX=m->point.x;gY=m->point.y;++gMoves;
    if((gMoves%8)==0)e->widget->Invalidate(PR_FALSE);
    return nsEventStatus_eIgnore;
  }
  case NS_MOUSE_LEFT_BUTTON_DOWN:case NS_MOUSE_RIGHT_BUTTON_DOWN: {
    nsMouseEvent* m=(nsMouseEvent*)e;gX=m->point.x;gY=m->point.y;++gClicks;
    e->widget->Invalidate(PR_FALSE);
    fprintf(stderr,"M7W132: NS_MOUSE_DOWN %ld %ld\n",(long)gX,(long)gY);
    return nsEventStatus_eIgnore;
  }
  case NS_KEY_PRESS: {
    nsKeyEvent* k=(nsKeyEvent*)e;++gKeys;
    if(k->charCode==27) {if(gShell)gShell->Exit();return nsEventStatus_eConsumeNoDefault;}
    if(k->charCode>=32 && k->charCode<127) sprintf(gLastKey,"'%c' (%lu)",(char)k->charCode,(unsigned long)k->charCode);
    else sprintf(gLastKey,"code %lu",(unsigned long)k->charCode);
    e->widget->Invalidate(PR_FALSE);
    fprintf(stderr,"M7W132: NS_KEY_PRESS %lu\n",(unsigned long)k->charCode);
    return nsEventStatus_eConsumeNoDefault;
  }
  default:return nsEventStatus_eIgnore;
  }
}

int main(int argc,char** argv) {
  gShell=new nsAppShell;
  if(!gShell)return 1;
  gShell->AddRef();
  if(NS_FAILED(gShell->Create(&argc,argv))) {fprintf(stderr,"M7W132: PM shell create failed\n");gShell->Release();return 2;}
  gWidget=new PMWidget;
  if(!gWidget) {gShell->Release();return 3;}
  gWidget->AddRef();
  nsRect bounds(60,65,720,425);
  nsresult rc=gWidget->Create((nsIWidget*)0,bounds,OnM7Event,(nsIDeviceContext*)0,gShell,(nsIToolkit*)0,(nsWidgetInitData*)0);
  if(NS_FAILED(rc)) {fprintf(stderr,"M7W132: M7 nsIWidget create failed 0x%lx\n",(unsigned long)rc);gWidget->Release();gShell->Release();return 4;}
  // Verify that XPCOM QueryInterface returns the real M7 widget IID.
  nsIWidget* q=0;
  if(NS_FAILED(gWidget->QueryInterface(nsIWidget::GetIID(),(void**)&q)) || !q) {
    fprintf(stderr,"M7W132: widget QueryInterface failed\n");gWidget->Release();gShell->Release();return 5;
  }
  q->Release();
  fprintf(stderr,"M7W132: M7 nsIWidget QI passed; enter PM M7 event loop\n");
  /* Real M7 device context and font-metric factory are exercised before paint. */
  nsIDeviceContext* dc=gWidget->GetDeviceContext();
  if(!dc){fprintf(stderr,"M7W132: device context creation failed\n");return 7;}
  nsFont font("Helv",NS_FONT_STYLE_NORMAL,NS_FONT_VARIANT_NORMAL,NS_FONT_WEIGHT_NORMAL,NS_FONT_DECORATION_NONE,240);
  nsresult fr=dc->GetMetricsFor(font,gMetrics);
  if(NS_SUCCEEDED(fr) && gMetrics){
    fr=gMetrics->GetHeight(gFontHeight);
    if(NS_SUCCEEDED(fr))fr=gMetrics->GetMaxAscent(gAsc);
    if(NS_SUCCEEDED(fr))fr=gMetrics->GetMaxDescent(gDesc);
    gFontOK=NS_SUCCEEDED(fr);
    fprintf(stderr,"M7W132: font metrics rc=0x%lx H=%ld A=%ld D=%ld\n",(unsigned long)fr,(long)gFontHeight,(long)gAsc,(long)gDesc);
  } else fprintf(stderr,"M7W132: font metrics factory failed rc=0x%lx\n",(unsigned long)fr);
  /* Test a layout-facing M7 device-context rendering-context factory. */
  nsIRenderingContext* dcr=0;
  nsresult dr=dc->CreateRenderingContext((nsIWidget*)gWidget,dcr);
  if(NS_SUCCEEDED(dr) && dcr){
    dr=dcr->GetWidth("M7 device context factory",gTextWidth);
    fprintf(stderr,"M7W132: context factory width rc=0x%lx pixels=%ld\n",(unsigned long)dr,(long)gTextWidth);
    dcr->Release();
  }else fprintf(stderr,"M7W132: context factory failed 0x%lx\n",(unsigned long)dr);
  /* Verify real OS/2 GPI region operations before enabling M7 compositor. */
  {
    PMRegion* region=M7NewRegion();
    if(region) {
      region->SetTo(0,0,100,100);
      region->Subtract(20,20,60,60);
      nsRegionRectSet* rects=0;
      nsresult rr=region->GetRects(&rects);
      PRBool areaOK=(NS_SUCCEEDED(rr) && rects && rects->mArea==6400)?PR_TRUE:PR_FALSE;
      fprintf(stderr,"M7W133: GPI region subtract area=%lu rects=%lu %s\n",
        rects?(unsigned long)rects->mArea:0UL,
        rects?(unsigned long)rects->mNumRects:0UL,
        areaOK?"PASS":"FAIL");
      if(rects)region->FreeRects(rects);
      region->Union(20,20,60,60);
      fprintf(stderr,"M7W133: GPI region union restores full rect: %s\n",
        region->ContainsRect(0,0,100,100)?"PASS":"FAIL");
      region->Release();
    } else fprintf(stderr,"M7W133: PM region creation FAILED\n");
  }
  /* Native text measuring occurs in paint; GPI PS belongs to paint callback. */
  /* Connect the authentic June 1999 nsViewManager and nsView hierarchy.
   This is not HTML layout. Region and timer backends are still pending. */
  gViewManager=new nsViewManager;
  if (gViewManager) {
    gViewManager->AddRef();
    nsresult vv=gViewManager->Init(dc);
    if(NS_SUCCEEDED(vv)) {
      gObserver=new PMViewObserver;
      if(gObserver){gObserver->AddRef();vv=gViewManager->SetViewObserver(gObserver);}
      else vv=NS_ERROR_OUT_OF_MEMORY;
    }
    if(NS_SUCCEEDED(vv)) {
      gRootView=new nsView;
      if(gRootView) {
        nsRect cr;
        gWidget->GetClientBounds(cr);
        vv=gRootView->Init(gViewManager,cr,(const nsIView*)0);
        if(NS_SUCCEEDED(vv)) vv=gRootView->SetWidget(gWidget);
        if(NS_SUCCEEDED(vv)) vv=gRootView->SetClientData((void*)gRootView);
        if(NS_SUCCEEDED(vv)) vv=gViewManager->SetRootView(gRootView);
        if(NS_SUCCEEDED(vv)) {
          nsView* child=new nsView;
          if(child) {
            vv=child->Init(gViewManager,nsRect(20,190,360,92),gRootView);
            if(NS_SUCCEEDED(vv)) vv=child->SetClientData((void*)child);
            if(NS_SUCCEEDED(vv)) vv=gViewManager->InsertChild(gRootView,child,(PRInt32)0);
            if(NS_SUCCEEDED(vv)) gChildView=child;
            else child->Destroy();
          }else vv=NS_ERROR_OUT_OF_MEMORY;
        }
        if(NS_SUCCEEDED(vv)) {
          nsIView* probe=0;
          gViewManager->GetRootView(probe);
          gRootView->GetChildCount(gChildCount);
          gViewOK=(probe==(nsIView*)gRootView && gChildCount==1)?PR_TRUE:PR_FALSE;
        }
      } else vv=NS_ERROR_OUT_OF_MEMORY;
    }
    fprintf(stderr,"M7W132: original nsViewManager init 0x%lx; root=%s children=%ld\n",
      (unsigned long)vv,gViewOK?"PASS":"FAIL",(long)gChildCount);
  }
  gWidget->SetFocus();
  if(gViewOK){
    nsRect client;gWidget->GetClientBounds(client);
    nsresult ur=gViewManager->UpdateView(gRootView,client,NS_VMREFRESH_IMMEDIATE);
    fprintf(stderr,"M7W133: original M7 region compositor update 0x%lx\n",(unsigned long)ur);
  }
  gWidget->Invalidate(PR_FALSE);
  rc=gShell->Run();
  fprintf(stderr,"M7W133: event loop rc=0x%lx paint=%ld original M7 Paint()=%ld resize=%ld moves=%ld clicks=%ld keys=%ld\n",(unsigned long)rc,(long)gPaints,(long)gVMpaints,(long)gResizes,(long)gMoves,(long)gClicks,(long)gKeys);
  if(gMetrics){gMetrics->Release();gMetrics=0;}
  if(gViewManager){
    // The root view owns its associated widget. Detach it before view-manager
    // destruction to preserve the native PM window lifetime and its refcount.
    if(gRootView){gWidget->SetClientData(0);gRootView->SetWidget(0);}
    gViewManager->Release(); gViewManager=0; gRootView=0;gChildView=0;
  }
  if(gObserver){gObserver->Release();gObserver=0;}
  gWidget->Destroy();gWidget->Release();gWidget=0;
  gShell->Release();gShell=0;
  return NS_FAILED(rc)?6:0;
}
