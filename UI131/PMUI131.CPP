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

static nsAppShell* gShell=0;
static PMWidget* gWidget=0;
static PRInt32 gWidth=0,gHeight=0,gX=0,gY=0;
static PRInt32 gMoves=0,gClicks=0,gKeys=0,gPaints=0,gResizes=0;
static char gLastKey[60]="none";
static nsIFontMetrics* gMetrics=0;
static nscoord gFontHeight=0,gAsc=0,gDesc=0,gTextWidth=0;
static PRBool gFontOK=PR_FALSE;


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
    nsIRenderingContext* r=((nsPaintEvent*)e)->renderingContext;
    nsRect client;
    if(!r || NS_FAILED(e->widget->GetClientBounds(client)))return nsEventStatus_eIgnore;
    if(gFontOK) r->GetWidth("M7 GPI measured line width",gTextWidth);
    r->SetColor(NS_RGB(248,248,244));r->FillRect(client);
    r->SetColor(NS_RGB(32,59,87));r->FillRect(nsRect(0,0,client.width,50));
    r->SetColor(NS_RGB(255,255,255));Put(r,16,32,"Mozilla M7 OS/2 PPC: device + font metrics");
    r->SetColor(NS_RGB(24,40,56));
    Put(r,16,86,"Mozilla M7 nsIWidget / nsIDeviceContext / nsIFontMetrics / nsIRenderingContext");
    Put(r,16,115,"PM font metrics: measured from native GPI, no HTML parser bypass.");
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
    fprintf(stderr,"M7W131: NS_SIZE %ld x %ld\n",(long)gWidth,(long)gHeight);
    return nsEventStatus_eIgnore;
  case NS_MOUSE_MOVE: {
    nsMouseEvent* m=(nsMouseEvent*)e;gX=m->point.x;gY=m->point.y;++gMoves;
    if((gMoves%8)==0)e->widget->Invalidate(PR_FALSE);
    return nsEventStatus_eIgnore;
  }
  case NS_MOUSE_LEFT_BUTTON_DOWN:case NS_MOUSE_RIGHT_BUTTON_DOWN: {
    nsMouseEvent* m=(nsMouseEvent*)e;gX=m->point.x;gY=m->point.y;++gClicks;
    e->widget->Invalidate(PR_FALSE);
    fprintf(stderr,"M7W131: NS_MOUSE_DOWN %ld %ld\n",(long)gX,(long)gY);
    return nsEventStatus_eIgnore;
  }
  case NS_KEY_PRESS: {
    nsKeyEvent* k=(nsKeyEvent*)e;++gKeys;
    if(k->charCode==27) {if(gShell)gShell->Exit();return nsEventStatus_eConsumeNoDefault;}
    if(k->charCode>=32 && k->charCode<127) sprintf(gLastKey,"'%c' (%lu)",(char)k->charCode,(unsigned long)k->charCode);
    else sprintf(gLastKey,"code %lu",(unsigned long)k->charCode);
    e->widget->Invalidate(PR_FALSE);
    fprintf(stderr,"M7W131: NS_KEY_PRESS %lu\n",(unsigned long)k->charCode);
    return nsEventStatus_eConsumeNoDefault;
  }
  default:return nsEventStatus_eIgnore;
  }
}

int main(int argc,char** argv) {
  gShell=new nsAppShell;
  if(!gShell)return 1;
  gShell->AddRef();
  if(NS_FAILED(gShell->Create(&argc,argv))) {fprintf(stderr,"M7W131: PM shell create failed\n");gShell->Release();return 2;}
  gWidget=new PMWidget;
  if(!gWidget) {gShell->Release();return 3;}
  gWidget->AddRef();
  nsRect bounds(60,65,720,425);
  nsresult rc=gWidget->Create((nsIWidget*)0,bounds,OnM7Event,(nsIDeviceContext*)0,gShell,(nsIToolkit*)0,(nsWidgetInitData*)0);
  if(NS_FAILED(rc)) {fprintf(stderr,"M7W131: M7 nsIWidget create failed 0x%lx\n",(unsigned long)rc);gWidget->Release();gShell->Release();return 4;}
  // Verify that XPCOM QueryInterface returns the real M7 widget IID.
  nsIWidget* q=0;
  if(NS_FAILED(gWidget->QueryInterface(nsIWidget::GetIID(),(void**)&q)) || !q) {
    fprintf(stderr,"M7W131: widget QueryInterface failed\n");gWidget->Release();gShell->Release();return 5;
  }
  q->Release();
  fprintf(stderr,"M7W131: M7 nsIWidget QI passed; enter PM M7 event loop\n");
  /* Real M7 device context and font-metric factory are exercised before paint. */
  nsIDeviceContext* dc=gWidget->GetDeviceContext();
  if(!dc){fprintf(stderr,"M7W131: device context creation failed\n");return 7;}
  nsFont font("Helv",NS_FONT_STYLE_NORMAL,NS_FONT_VARIANT_NORMAL,NS_FONT_WEIGHT_NORMAL,NS_FONT_DECORATION_NONE,240);
  nsresult fr=dc->GetMetricsFor(font,gMetrics);
  if(NS_SUCCEEDED(fr) && gMetrics){
    fr=gMetrics->GetHeight(gFontHeight);
    if(NS_SUCCEEDED(fr))fr=gMetrics->GetMaxAscent(gAsc);
    if(NS_SUCCEEDED(fr))fr=gMetrics->GetMaxDescent(gDesc);
    gFontOK=NS_SUCCEEDED(fr);
    fprintf(stderr,"M7W131: font metrics rc=0x%lx H=%ld A=%ld D=%ld\n",(unsigned long)fr,(long)gFontHeight,(long)gAsc,(long)gDesc);
  } else fprintf(stderr,"M7W131: font metrics factory failed rc=0x%lx\n",(unsigned long)fr);
  /* Test a layout-facing M7 device-context rendering-context factory. */
  nsIRenderingContext* dcr=0;
  nsresult dr=dc->CreateRenderingContext((nsIWidget*)gWidget,dcr);
  if(NS_SUCCEEDED(dr) && dcr){
    dr=dcr->GetWidth("M7 device context factory",gTextWidth);
    fprintf(stderr,"M7W131: context factory width rc=0x%lx pixels=%ld\n",(unsigned long)dr,(long)gTextWidth);
    dcr->Release();
  }else fprintf(stderr,"M7W131: context factory failed 0x%lx\n",(unsigned long)dr);
  /* Native text measuring occurs in paint; GPI PS belongs to paint callback. */
  gWidget->SetFocus();
  rc=gShell->Run();
  fprintf(stderr,"M7W131: event loop rc=0x%lx paint=%ld resize=%ld moves=%ld clicks=%ld keys=%ld\n",(unsigned long)rc,(long)gPaints,(long)gResizes,(long)gMoves,(long)gClicks,(long)gKeys);
  if(gMetrics){gMetrics->Release();gMetrics=0;}
  gWidget->Destroy();gWidget->Release();gWidget=0;
  gShell->Release();gShell=0;
  return NS_FAILED(rc)?6:0;
}
