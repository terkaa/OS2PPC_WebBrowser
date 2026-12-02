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

static nsAppShell* gShell=0;
static PMWidget* gWidget=0;
static PRInt32 gWidth=0,gHeight=0,gX=0,gY=0;
static PRInt32 gMoves=0,gClicks=0,gKeys=0,gPaints=0,gResizes=0;
static char gLastKey[60]="none";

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
    r->SetColor(NS_RGB(248,248,244));r->FillRect(client);
    r->SetColor(NS_RGB(32,59,87));r->FillRect(nsRect(0,0,client.width,50));
    r->SetColor(NS_RGB(255,255,255));Put(r,16,32,"Mozilla M7 native OS/2 widget + graphics");
    r->SetColor(NS_RGB(24,40,56));
    Put(r,16,86,"The window below is an M7 nsIWidget; text/rectangles use M7 nsIRenderingContext.");
    Put(r,16,115,"Move or click mouse; type any key; resize; ESC exits.");
    char tmp[160];
    sprintf(tmp,"Client size: %ld x %ld    Resize events: %ld",(long)client.width,(long)client.height,(long)gResizes);
    Put(r,16,160,tmp);
    sprintf(tmp,"Mouse: %ld,%ld    Moves: %ld    Clicks: %ld",(long)gX,(long)gY,(long)gMoves,(long)gClicks);
    Put(r,16,190,tmp);
    sprintf(tmp,"Keyboard events: %ld    Last key: %s",(long)gKeys,gLastKey);
    Put(r,16,220,tmp);
    sprintf(tmp,"Repaint events: %ld",(long)gPaints);
    Put(r,16,250,tmp);
    r->SetColor(NS_RGB(30,92,152));r->DrawRect(nsRect(14,270,client.width>30?client.width-28:0,60));
    r->DrawLine(20,295,client.width>35?client.width-20:20,295);
    r->SetColor(NS_RGB(25,25,25));Put(r,23,318,"M7 paint callback -> OS/2 GPI (no JavaScript / images / plugins)");
    return nsEventStatus_eConsumeNoDefault;
  }
  case NS_SIZE:
    ++gResizes;
    if(e->eventStructType==NS_SIZE_EVENT) {nsSizeEvent* s=(nsSizeEvent*)e;gWidth=s->mWinWidth;gHeight=s->mWinHeight;}
    fprintf(stderr,"M7W130: NS_SIZE %ld x %ld\n",(long)gWidth,(long)gHeight);
    return nsEventStatus_eIgnore;
  case NS_MOUSE_MOVE: {
    nsMouseEvent* m=(nsMouseEvent*)e;gX=m->point.x;gY=m->point.y;++gMoves;
    if((gMoves%8)==0)e->widget->Invalidate(PR_FALSE);
    return nsEventStatus_eIgnore;
  }
  case NS_MOUSE_LEFT_BUTTON_DOWN:case NS_MOUSE_RIGHT_BUTTON_DOWN: {
    nsMouseEvent* m=(nsMouseEvent*)e;gX=m->point.x;gY=m->point.y;++gClicks;
    e->widget->Invalidate(PR_FALSE);
    fprintf(stderr,"M7W130: NS_MOUSE_DOWN %ld %ld\n",(long)gX,(long)gY);
    return nsEventStatus_eIgnore;
  }
  case NS_KEY_PRESS: {
    nsKeyEvent* k=(nsKeyEvent*)e;++gKeys;
    if(k->charCode==27) {if(gShell)gShell->Exit();return nsEventStatus_eConsumeNoDefault;}
    if(k->charCode>=32 && k->charCode<127) sprintf(gLastKey,"'%c' (%lu)",(char)k->charCode,(unsigned long)k->charCode);
    else sprintf(gLastKey,"code %lu",(unsigned long)k->charCode);
    e->widget->Invalidate(PR_FALSE);
    fprintf(stderr,"M7W130: NS_KEY_PRESS %lu\n",(unsigned long)k->charCode);
    return nsEventStatus_eConsumeNoDefault;
  }
  default:return nsEventStatus_eIgnore;
  }
}

int main(int argc,char** argv) {
  gShell=new nsAppShell;
  if(!gShell)return 1;
  gShell->AddRef();
  if(NS_FAILED(gShell->Create(&argc,argv))) {fprintf(stderr,"M7W130: PM shell create failed\n");gShell->Release();return 2;}
  gWidget=new PMWidget;
  if(!gWidget) {gShell->Release();return 3;}
  gWidget->AddRef();
  nsRect bounds(60,65,720,425);
  nsresult rc=gWidget->Create((nsIWidget*)0,bounds,OnM7Event,(nsIDeviceContext*)0,gShell,(nsIToolkit*)0,(nsWidgetInitData*)0);
  if(NS_FAILED(rc)) {fprintf(stderr,"M7W130: M7 nsIWidget create failed 0x%lx\n",(unsigned long)rc);gWidget->Release();gShell->Release();return 4;}
  // Verify that XPCOM QueryInterface returns the real M7 widget IID.
  nsIWidget* q=0;
  if(NS_FAILED(gWidget->QueryInterface(nsIWidget::GetIID(),(void**)&q)) || !q) {
    fprintf(stderr,"M7W130: widget QueryInterface failed\n");gWidget->Release();gShell->Release();return 5;
  }
  q->Release();
  fprintf(stderr,"M7W130: M7 nsIWidget QI passed; enter PM M7 event loop\n");
  gWidget->SetFocus();
  rc=gShell->Run();
  fprintf(stderr,"M7W130: event loop rc=0x%lx paint=%ld resize=%ld moves=%ld clicks=%ld keys=%ld\n",(unsigned long)rc,(long)gPaints,(long)gResizes,(long)gMoves,(long)gClicks,(long)gKeys);
  gWidget->Destroy();gWidget->Release();gWidget=0;
  gShell->Release();gShell=0;
  return NS_FAILED(rc)?6:0;
}
