extern void M7TimerStart(unsigned long,unsigned long);
extern int M7TimerDispatch(unsigned long);
extern void M7TimerStop();
/* Stage 137: local-file HTML through original Mozilla M7 parser, DOM,
 * style-set, frame construction, reflow, nsViewManager and OS/2 PM GPI.
 * No custom tokenizer, layout or text renderer.
 * NOTE: HCOPPC/LDPPC runtime link remains to be validated on PowerStack.
 */
#define INCL_PM
#define INCL_DOS
#include <os2.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "PMAPP.H"
#include "PMWID.H"
#include "NSGUIEV.H"
#include "NSERROR.H"
#include "NSRECT.H"
#include "NSSTRING.H"
#include "NSCOMPTR.H"
#include "NSISUP.H"
#include "NSIDEV.H"
#include "NSIREND.H"
#include "NSIFRA71.H"
#include "NSIPRE4D.H"
#include "NSIPRE49.H"
#include "NSIVIE8F.H"
#include "NSVIEW0F.H"
#include "NSVIEW7C.H"
#include "NSIDOC8D.H"
#include "NSHTMLE9.H"
#include "NSIHTM54.H"
#include "NSICON55.H"
#include "NSISTYF7.H"
#include "NSISTY48.H"
#include "NSISTYDA.H"
#include "NSICSS30.H"
#include "NSICSS3F.H"
#include "NSIUNIFF.H"
#include "NSHTMLE8.H"
#include "NSPARS01.H"
#include "NSIURL2E.H"
#include "NSIFRA7D.H"
#include "NSICMGR.H"
#include "NSIGFACT.H"
#include "NSISMGR.H"
#include "NSINET.H"
#include "NSEVQS.H"
#include "NSEVIMP.H"
#include "NSEVSVC.H"
#include "NSIINPT.H"
#include "NSIBSTR.H"
#include "plstr.h"
#include "NSVIEW81.H"
#include "NSWIDGC8.H"
#include "NSISCRE9.H"
#include "NSILINE4.H"
#ifdef M7_LE139G_CHECK
#include "prtime.h"
#include "prnetdb.h"
#if !defined(IS_LITTLE_ENDIAN) || defined(IS_BIG_ENDIAN) || defined(HAVE_LONG_LONG)
#error Inconsistent NSPR CPU configuration for OS2 PPC
#endif

/* Check the real NSPR objects linked into this browser before any HTTP request. */
static PRBool CheckNSPREndian(void)
{
  PRInt64 sample=LL_INIT(0x11223344,0x55667788);
  PRTime fixed=LL_INIT(0x00035d01,0x3b37e000); /* 2000-01-01 00:00 UTC */
  PRInt64 max=LL_MAXINT;
  PRTime roundtrip,now;
  PRExplodedTime t;
  PRUint32 network=PR_htonl(0x01020304U);
  PRUint16 port=PR_htons(443);
  const unsigned char *b=(const unsigned char *)&sample;
  const unsigned char *n=(const unsigned char *)&network;
  const unsigned char *q=(const unsigned char *)&port;
  if(sizeof(sample)!=8 || sample.hi!=0x11223344U || sample.lo!=0x55667788U ||
     b[0]!=0x88 || b[1]!=0x77 || b[2]!=0x66 || b[3]!=0x55 ||
     b[4]!=0x44 || b[5]!=0x33 || b[6]!=0x22 || b[7]!=0x11 ||
     max.hi!=0x7fffffffU || max.lo!=0xffffffffU ||
     n[0]!=1 || n[1]!=2 || n[2]!=3 || n[3]!=4 || q[0]!=1 || q[1]!=0xbb ||
     PR_ntohl(network)!=0x01020304U || PR_ntohs(port)!=443) {
    fprintf(stderr,"LE139G: FAIL CPU/PRInt64/network byte order\n");
    return PR_FALSE;
  }
  PR_ExplodeTime(fixed,PR_GMTParameters,&t);
  roundtrip=PR_ImplodeTime(&t);
  if(t.tm_year!=2000 || t.tm_month!=0 || t.tm_mday!=1 || t.tm_hour!=0 ||
     t.tm_min!=0 || t.tm_sec!=0 || t.tm_usec!=0 || !LL_EQ(roundtrip,fixed)) {
    fprintf(stderr,"LE139G: FAIL PRTime cross-module conversion\n");
    return PR_FALSE;
  }
  now=PR_Now();
  PR_ExplodeTime(now,PR_GMTParameters,&t);
  fprintf(stderr,"LE139G: PASS byte order, PRInt64, network conversion and fixed-date roundtrip; UTC %04d-%02d-%02d %02d:%02d:%02d\n",
    (int)t.tm_year,(int)t.tm_month+1,(int)t.tm_mday,(int)t.tm_hour,(int)t.tm_min,(int)t.tm_sec);
  return PR_TRUE;
}
#endif

/* Stage 127 static network and event queue factories. */
static NS_DEFINE_IID(kNetCID, NS_NETSERVICE_CID);
static NS_DEFINE_IID(kEventCID, NS_EVENTQUEUE_CID);
static NS_DEFINE_IID(kEventServiceCID, NS_EVENTQUEUESERVICE_CID);
extern "C" nsresult NSGetFactory(nsISupports*, const nsCID&, const char*, const char*, nsIFactory**);

class PMLocalHTMLDocument : public nsHTMLDocument {
public:
  nsresult ResetForLocal(nsIURL* url) { return Reset(url); }
};

static nsAppShell* gApp=0;
/* Native PM chrome glue for the M7 viewer toolbar (nsBrowserWindow.cpp).
 * The document still uses the existing M7 frame/view/scrolling pipeline. */
static PMWidget* gChrome=0;
static HWND gLocation=0,gGo=0,gHome=0,gReload=0;
static PFNWP gChromeProc=0,gEntryProc=0;
static PRBool gLoading=PR_FALSE;
static char gCurrentURL[2048]="";
static char kHomeURL[]="http://www.os2site.com/sw/";
#define ID_GO 201
#define ID_HOME 202
#define ID_RELOAD 203
#define ID_LOCATION 204
#define ID_LINK 205
static char gPendingLink[2048]="";

/* Native single-window adapter for the original M7 nsILinkHandler.
 * Like nsWebShell::OnLinkClick, defer navigation until DOM dispatch ends. */
class PMLinkHandler : public nsILinkHandler {
public:
  NS_DECL_ISUPPORTS
  PMLinkHandler() { NS_INIT_REFCNT(); }
  NS_IMETHOD OnLinkClick(nsIContent*, nsLinkVerb, const PRUnichar* spec,
                          const PRUnichar*, nsIPostData* post) {
    if(!spec || !gChrome || gLoading || post) return NS_ERROR_FAILURE;
    nsAutoString url(spec);
    if(!url.Length() || url.Length() >= (PRInt32)sizeof(gPendingLink))
      return NS_ERROR_FAILURE;
    char request[2048];
    url.ToCString(request,sizeof(request));
    if(PL_strncasecmp(request,"http://",7)!=0 &&
       PL_strncasecmp(request,"https://",8)!=0) return NS_ERROR_FAILURE;
    if(gPendingLink[0]) return NS_OK;
    strcpy(gPendingLink,request);
    if(!WinPostMsg(gChrome->Client(),WM_COMMAND,MPFROMSHORT(ID_LINK),0)) {
      gPendingLink[0]=0; return NS_ERROR_FAILURE;
    }
    fprintf(stderr,"141: link queued %s\n",request);
    return NS_OK;
  }
  NS_IMETHOD OnOverLink(nsIContent*,const PRUnichar*,const PRUnichar*) {return NS_OK;}
  NS_IMETHOD GetLinkState(const PRUnichar*,nsLinkState& state) {
    state=eLinkState_Unvisited;return NS_OK;
  }
};
NS_IMPL_ADDREF(PMLinkHandler)
NS_IMPL_RELEASE(PMLinkHandler)
NS_IMETHODIMP PMLinkHandler::QueryInterface(REFNSIID aIID, void** aInstancePtr)
{
  if (!aInstancePtr) return NS_ERROR_NULL_POINTER;
  *aInstancePtr = NULL;
  static NS_DEFINE_IID(kLinkIID, NS_ILINKHANDLER_IID);
  if (aIID.Equals(kLinkIID)) {
    *aInstancePtr = (void*)((nsILinkHandler*)this);
  } else if (aIID.Equals(nsISupports::GetIID())) {
    *aInstancePtr = (void*)((nsISupports*)this);
  } else {
    return NS_NOINTERFACE;
  }
  AddRef();
  return NS_OK;
}
static PMLinkHandler* gLinkHandler=0;
#define TOOLBAR_H 28
static nsresult LoadAndReflow(const char* name);
static nsEventStatus PR_CALLBACK OnPageEvent(nsGUIEvent* e);

static PMWidget* gWindow=0;
static nsViewManager* gVM=0;
static nsView* gRoot=0;
static nsIPresShell* gPres=0;
static PRBool gLayoutReady=PR_FALSE;
static PRBool gMouseDown=PR_FALSE;
static nsPoint gMouseStart;
static nsIEventQueueService* gNetQueue=0;
static NS_DEFINE_IID(kNetQueueIID, NS_IEVENTQUEUESERVICE_IID);

static nsresult InitNetURLFactory(void)
{
  nsIComponentManager* cm=0;
  nsresult r=NS_GetGlobalComponentManager(&cm);
  if(NS_FAILED(r) || !cm) return r;
  /* Match the proven Stage 127 static XPCOM factory order. */
  nsIGenericFactory* factory=0;
  r=NS_NewGenericFactory(&factory,nsEventQueueImpl::Create);
  if(NS_SUCCEEDED(r) && factory) {
    r=cm->RegisterFactory(kEventCID,"M7 Event Queue",0,factory,PR_TRUE);
    factory->Release();
  }
  if(NS_SUCCEEDED(r)) {
    factory=0;
    r=NS_NewGenericFactory(&factory,nsEventQueueServiceImpl::Create);
    if(NS_SUCCEEDED(r) && factory) {
      r=cm->RegisterFactory(kEventServiceCID,"M7 Event Queue Service",0,factory,PR_TRUE);
      factory->Release();
    }
  }
  if(NS_SUCCEEDED(r)) {
    nsIFactory* f=0;
    r=NSGetFactory(0,kNetCID,0,0,&f);
    if(NS_SUCCEEDED(r) && f) {
      r=cm->RegisterFactory(kNetCID,"M7 local HTML URL service",0,f,PR_TRUE);
      f->Release();
    }
  }
  return r;
}

extern "C" nsresult NSGetViewFactory(nsISupports*,const nsCID&,const char*,const char*,nsIFactory**);
extern "C" nsresult NSGetWidgetFactory(nsISupports*,const nsCID&,const char*,const char*,nsIFactory**);

/* Register original M7 view factory and the ported original Warpzilla widget
 * factory with the existing static XPCOM registry (no DLL loading). */
extern nsresult M7RegisterImageFactories();
static nsresult RegisterScrollFactories(void)
{
  static const nsCID views[]={NS_VIEW_CID,NS_SCROLLING_VIEW_CID};
  static const nsCID widgets[]={NS_CHILD_CID,NS_VERTSCROLLBAR_CID,NS_HORZSCROLLBAR_CID};
  nsIComponentManager* cm=0;
  nsresult rv=NS_GetGlobalComponentManager(&cm);
  if(NS_FAILED(rv)||!cm)return NS_ERROR_FAILURE;
  unsigned i;
  for(i=0;i<sizeof(views)/sizeof(views[0]);i++) {
    nsIFactory* f=0;
    rv=NSGetViewFactory(0,views[i],0,0,&f);
    if(NS_FAILED(rv)||!f)return NS_ERROR_FAILURE;
    rv=cm->RegisterFactory(views[i],"M7 view",0,f,PR_TRUE); f->Release();
    if(NS_FAILED(rv))return rv;
  }
  for(i=0;i<sizeof(widgets)/sizeof(widgets[0]);i++) {
    nsIFactory* f=0;
    rv=NSGetWidgetFactory(0,widgets[i],0,0,&f);
    if(NS_FAILED(rv)||!f)return NS_ERROR_FAILURE;
    rv=cm->RegisterFactory(widgets[i],"Warpzilla PM child/control",0,f,PR_TRUE); f->Release();
    if(NS_FAILED(rv))return rv;
  }
  fprintf(stderr,"138B: view and scrollbar factories registered\n");
  return NS_OK;
}

static int ReadLocal(const char* path, char* data, int capacity)
{
  FILE* f=fopen(path,"rb");
  if(!f) return -1;
  size_t n=fread(data,1,(size_t)(capacity-1),f);
  int truncated=(!feof(f));
  fclose(f);
  if(truncated) return -2;
  data[n]=0;
  return (int)n;
}

/* Existing TEST/NTST127.CPP synchronous NS_OpenURL path, with the
 * response body copied into the existing HTML viewer input buffer. */
static nsresult ReadHTTP(nsIURL* url,char* data,int capacity,int& n)
{
  n=0;
  nsresult rv=NS_OK;
  if(!gNetQueue) {
    rv=nsServiceManager::GetService(kEventServiceCID,kNetQueueIID,(nsISupports**)&gNetQueue);
    if(NS_FAILED(rv)||!gNetQueue)return NS_ERROR_FAILURE;
    rv=gNetQueue->CreateThreadEventQueue();
    if(NS_FAILED(rv)) {
      nsServiceManager::ReleaseService(kEventServiceCID,gNetQueue);
      gNetQueue=0;
      return rv;
    }
  }
  nsIInputStream* in=0;
  rv=NS_OpenURL(url,&in);
  if(NS_FAILED(rv)||!in){NS_IF_RELEASE(in);return NS_ERROR_FAILURE;}
  for(;;) {
    char buffer[1024]; PRUint32 len=0;
    rv=in->Read(buffer,sizeof(buffer),&len);
    if(len>(PRUint32)(capacity-1-n)){rv=NS_ERROR_FAILURE;break;}
    if(len){memcpy(data+n,buffer,len);n+=len;}
    if(rv==NS_BASE_STREAM_EOF){rv=NS_OK;break;}
    if(NS_FAILED(rv)||!len)break;
  }
  in->Release();data[n]=0;
  fprintf(stderr,"AO HTTP: %d response bytes, rv=%08lx\n",n,(unsigned long)rv);
  return rv;
}

static nsEventStatus PR_CALLBACK OnPageEvent(nsGUIEvent* e)
{
  if(!e || !e->widget) return nsEventStatus_eIgnore;
  switch(e->message) {
    case NS_PAINT:
      if(gLayoutReady && gVM && e->eventStructType==NS_PAINT_EVENT) {
        nsPaintEvent* paint=(nsPaintEvent*)e;
        if(!paint->renderingContext || !paint->rect) return nsEventStatus_eIgnore;
        /* Same Init call used by PMWidget::GetRenderingContext(). */
        nsresult init=paint->renderingContext->Init(gWindow->GetDeviceContext(),e->widget);
        if(NS_FAILED(init)) return nsEventStatus_eIgnore;
        /* Restore the Stage 136 VIEW135/PMUI135.CPP background fill.
         * Clear the invalidated client rectangle before M7 frame painting. */
        nscolor savedColor;
        paint->renderingContext->GetColor(savedColor);
        paint->renderingContext->SetColor(NS_RGB(255,255,255));
        nsRect dirty(*paint->rect);
        float dev2app=1.0f;gWindow->GetDeviceContext()->GetDevUnitsToAppUnits(dev2app);
        dirty.ScaleRoundOut(dev2app);
        paint->renderingContext->FillRect(dirty);
        paint->renderingContext->SetColor(savedColor);
        nsEventStatus status=nsEventStatus_eIgnore;
        nsresult rv=gVM->DispatchEvent(e,status);
        fprintf(stderr,"M7HTML paint: rc=0x%08lx status=%d dirty=%ld,%ld %ldx%ld\n",(unsigned long)rv,(int)status,(long)paint->rect->x,(long)paint->rect->y,(long)paint->rect->width,(long)paint->rect->height);
        return status;
      }
      return nsEventStatus_eIgnore;
    case NS_SIZE:
      if(gLayoutReady && gVM && e->eventStructType==NS_SIZE_EVENT) {
        nsEventStatus status=nsEventStatus_eIgnore;
        nsresult rv=gVM->DispatchEvent(e,status);
        fprintf(stderr,"M7HTML resize/reflow: 0x%08lx\n",(unsigned long)rv);
      }
      return nsEventStatus_eIgnore;
    case NS_KEY_DOWN: {
      if(gLayoutReady && gVM && e->eventStructType==NS_KEY_EVENT) {
        nsKeyEvent* key=(nsKeyEvent*)e;
        nsIScrollableView* sv=0; gVM->GetRootScrollableView(&sv);
        if(sv) {
          switch(key->keyCode) {
            case VK_UP: sv->ScrollByLines(-1); return nsEventStatus_eConsumeNoDefault;
            case VK_DOWN: sv->ScrollByLines(1); return nsEventStatus_eConsumeNoDefault;
            case VK_PAGEUP: sv->ScrollByPages(-1); return nsEventStatus_eConsumeNoDefault;
            case VK_PAGEDOWN: sv->ScrollByPages(1); return nsEventStatus_eConsumeNoDefault;
          }
        }
      }
      return nsEventStatus_eIgnore;
    }
    case NS_KEY_PRESS: {
      nsKeyEvent* k=(nsKeyEvent*)e;
      if(k->charCode==27 && gApp) {
        gApp->Exit();
        return nsEventStatus_eConsumeNoDefault;
      }
      return nsEventStatus_eIgnore;
    }
    case NS_MOUSE_MOVE:
    case NS_MOUSE_LEFT_BUTTON_DOWN:
    case NS_MOUSE_LEFT_BUTTON_UP:
    case NS_MOUSE_RIGHT_BUTTON_DOWN:
    case NS_MOUSE_RIGHT_BUTTON_UP:
      if(gLayoutReady && gVM) {
        nsEventStatus status=nsEventStatus_eIgnore;
        if(e->message==NS_MOUSE_LEFT_BUTTON_DOWN) {
          gMouseDown=PR_TRUE;gMouseStart=e->point;
        }
        if(e->message==NS_MOUSE_MOVE && gMouseDown &&
           (abs(e->point.x-gMouseStart.x)>4 || abs(e->point.y-gMouseStart.y)>4))
          gMouseDown=PR_FALSE;
        PRBool click=(e->message==NS_MOUSE_LEFT_BUTTON_UP && gMouseDown &&
                      e->eventStructType==NS_MOUSE_EVENT &&
                      abs(e->point.x-gMouseStart.x)<=4 && abs(e->point.y-gMouseStart.y)<=4);
        if(e->message==NS_MOUSE_LEFT_BUTTON_UP)gMouseDown=PR_FALSE;
        if(click) {
          nsMouseEvent clicked=*(nsMouseEvent*)e;
          clicked.message=NS_MOUSE_LEFT_CLICK;clicked.clickCount=1;
          gVM->DispatchEvent(e,status);
          status=nsEventStatus_eIgnore;
          gVM->DispatchEvent(&clicked,status);
        } else gVM->DispatchEvent(e,status);
        return status;
      }
      return nsEventStatus_eIgnore;
    default: return nsEventStatus_eIgnore;
  }
}

/* M7 nsBrowserWindow::Layout uses a separate toolbar and content area.
 * Native OS/2 controls are used here because the original M7 text/button
 * widget factories have not been ported. No replacement HTML renderer. */
static void LayoutChrome(void)
{
  if(!gChrome || !gChrome->Client())return;
  nsRect r; if(NS_FAILED(gChrome->GetClientBounds(r)))return;
  if(r.width<4 || r.height<TOOLBAR_H+2)return;
  LONG y=r.height-TOOLBAR_H+3;
  LONG field=r.width-156;
  if(field<1)field=1;
  if(gHome)WinSetWindowPos(gHome,0,3,y,49,22,SWP_MOVE|SWP_SIZE);
  if(gReload)WinSetWindowPos(gReload,0,54,y,53,22,SWP_MOVE|SWP_SIZE);
  if(gLocation)WinSetWindowPos(gLocation,0,110,y,field,22,SWP_MOVE|SWP_SIZE);
  if(gGo)WinSetWindowPos(gGo,0,112+field,y,39,22,SWP_MOVE|SWP_SIZE);
  if(gWindow && gWindow->Client())
    WinSetWindowPos(gWindow->Client(),0,0,0,r.width,r.height-TOOLBAR_H,SWP_MOVE|SWP_SIZE);
}

/* M7 DocumentViewerImpl destructor ends document observation before
 * releasing the presentation shell. The viewport frame owns its root view;
 * nsViewManager::Release destroys any remaining root view. */
static void ClosePage(void)
{
  gLayoutReady=PR_FALSE;
  gMouseDown=PR_FALSE;
  if(gVM)gVM->DisableRefresh();
  if(gPres) {
    nsIPresContext* pc=0; if(NS_SUCCEEDED(gPres->GetPresContext(&pc)) && pc){pc->Stop();pc->Release();}
    gPres->EndObservingDocument();
    gPres->Release();
    gPres=0;
  }
  if(gVM) {
    gVM->SetViewObserver(0);
    gVM->Release();
    gVM=0;
  }
  gRoot=0;
  if(gWindow) {
    gWindow->Destroy();
    gWindow->Release();
    gWindow=0;
  }
}

static nsresult OpenPageWindow(void)
{
  nsRect r; gChrome->GetClientBounds(r);
  if(r.width<1 || r.height<=TOOLBAR_H)return NS_ERROR_FAILURE;
  gWindow=new PMWidget;
  if(!gWindow)return NS_ERROR_OUT_OF_MEMORY;
  gWindow->AddRef();
  nsRect bounds(0,TOOLBAR_H,r.width,r.height-TOOLBAR_H);
  nsWidgetInitData init;
  init.clipChildren=PR_TRUE; init.clipSiblings=PR_TRUE;
  nsresult rv=gWindow->Create((nsIWidget*)gChrome,bounds,OnPageEvent,
                 (nsIDeviceContext*)0,gApp,(nsIToolkit*)0,&init);
  if(NS_FAILED(rv)){gWindow->Release();gWindow=0;}
  return rv;
}

static nsEventStatus PR_CALLBACK OnChromeEvent(nsGUIEvent* e)
{
  if(e && e->message==NS_SIZE)LayoutChrome();
  if(e && e->message==NS_PAINT && e->eventStructType==NS_PAINT_EVENT) {
    nsPaintEvent* p=(nsPaintEvent*)e;
    if(p->renderingContext && p->rect) {
      p->renderingContext->SetColor(NS_RGB(204,204,204));
      p->renderingContext->FillRect(*p->rect);
    }
  }
  return nsEventStatus_eIgnore;
}

/* M7 viewer HandleLocationEvent loads the entered URL on Return.
 * Warpzilla nsWindow::SubclassWindow supplies the native subclass pattern. */
static MRESULT EXPENTRY LocationProc(HWND hwnd,ULONG msg,MPARAM mp1,MPARAM mp2)
{
  if(msg==WM_CHAR && (SHORT1FROMMP(mp1)&KC_VIRTUALKEY) &&
      SHORT2FROMMP(mp2)==VK_ENTER) {
    if(SHORT1FROMMP(mp1)&KC_KEYUP)
      WinPostMsg(gChrome->Client(),WM_COMMAND,MPFROMSHORT(ID_GO),0);
    return (MRESULT)0;
  }
  return gEntryProc?gEntryProc(hwnd,msg,mp1,mp2):WinDefWindowProc(hwnd,msg,mp1,mp2);
}

static void Navigate(const char* url)
{
  if(gLoading || !url || !*url)return;
  char request[2048];
  if(strlen(url)>=sizeof(request))return;
  strcpy(request,url);
  gLoading=PR_TRUE;
  nsresult rv=LoadAndReflow(request);
  if(NS_SUCCEEDED(rv)) {
    strcpy(gCurrentURL,request);
    if(gLocation)WinSetWindowText(gLocation,gCurrentURL);
  } else {
    fprintf(stderr,"138D navigation failed %08lx: %s\n",(unsigned long)rv,request);
    if(!gLayoutReady)ClosePage();
  }
  gLoading=PR_FALSE;
}

static MRESULT EXPENTRY ChromeProc(HWND hwnd,ULONG msg,MPARAM mp1,MPARAM mp2)
{
  if(msg==WM_TIMER && M7TimerDispatch((ULONG)SHORT1FROMMP(mp1)))return (MRESULT)0;
  if(msg==WM_COMMAND) {
    char url[2048];
    switch(SHORT1FROMMP(mp1)) {
      case ID_GO:
        url[0]=0;
        WinQueryWindowText(gLocation,sizeof(url),url);
        url[sizeof(url)-1]=0;
        Navigate(url);return (MRESULT)0;
      case ID_LINK:
        strcpy(url,gPendingLink);gPendingLink[0]=0;
        Navigate(url);return (MRESULT)0;
      case ID_HOME: Navigate(kHomeURL);return (MRESULT)0;
      case ID_RELOAD: Navigate(gCurrentURL);return (MRESULT)0;
    }
  }
  return gChromeProc?gChromeProc(hwnd,msg,mp1,mp2):WinDefWindowProc(hwnd,msg,mp1,mp2);
}

static PRBool CreateToolbar(void)
{
  HWND parent=gChrome->Client();
  static char home[]="Home",reload[]="Reload",go[]="Go",empty[]="";
  gHome=WinCreateWindow(parent,WC_BUTTON,home,WS_VISIBLE|BS_PUSHBUTTON,
                        0,0,1,1,parent,HWND_TOP,ID_HOME,0,0);
  gReload=WinCreateWindow(parent,WC_BUTTON,reload,WS_VISIBLE|BS_PUSHBUTTON,
                        0,0,1,1,parent,HWND_TOP,ID_RELOAD,0,0);
  gLocation=WinCreateWindow(parent,WC_ENTRYFIELD,empty,WS_VISIBLE|ES_MARGIN|ES_AUTOSCROLL,
                        0,0,1,1,parent,HWND_TOP,ID_LOCATION,0,0);
  gGo=WinCreateWindow(parent,WC_BUTTON,go,WS_VISIBLE|BS_PUSHBUTTON,
                        0,0,1,1,parent,HWND_TOP,ID_GO,0,0);
  if(!gHome || !gReload || !gLocation || !gGo)return PR_FALSE;
  WinSendMsg(gLocation,EM_SETTEXTLIMIT,MPFROMSHORT(2047),0);
  gChromeProc=WinSubclassWindow(parent,ChromeProc);
  gEntryProc=WinSubclassWindow(gLocation,LocationProc);
  if(!gChromeProc || !gEntryProc)return PR_FALSE;
  LayoutChrome();
  return PR_TRUE;
}

static nsresult LoadAndReflow(const char* name)
{
  static char source[524288];
  int n=0;
  PRBool remote=(PL_strncasecmp(name,"http://",7)==0 ||
                 PL_strncasecmp(name,"https://",8)==0);
  if(!remote && strstr(name,"://")) {
    fprintf(stderr,"140: unsupported URL scheme: %s\n",name);
    return NS_ERROR_FAILURE;
  }
  static PRBool registered=PR_FALSE;
  nsresult rv=NS_OK;
  if(!registered) {
    rv=InitNetURLFactory();
    if(NS_FAILED(rv))return rv;
    rv=RegisterScrollFactories();
    if(NS_FAILED(rv))return rv;
    rv=M7RegisterImageFactories(); if(NS_FAILED(rv))return rv;
    registered=PR_TRUE;
  }
  nsIURL* url=0;
  nsAutoString urlName(remote?name:"http://example.com/");
  rv=NS_NewURL(&url,urlName);
  if(NS_FAILED(rv) || !url) {
    fprintf(stderr,"M7HTML: M7 NS_NewURL failed 0x%08lx\n",(unsigned long)rv);
    return rv;
  }

  if(remote) {
    fprintf(stderr,"AO HTTP: fetching %s\n",name);
    rv=ReadHTTP(url,source,sizeof(source),n);
    if(NS_FAILED(rv)){url->Release();return rv;}
  } else n=ReadLocal(name,source,sizeof(source));
  if(n<=0){fprintf(stderr,"AO: no HTML input from %s\n",name);url->Release();return NS_ERROR_FAILURE;}
  fprintf(stderr,"M7HTML: input read %d bytes\n",n);

  PMLocalHTMLDocument* doc=new PMLocalHTMLDocument;
  if(doc) doc->AddRef();
  rv=doc?NS_OK:NS_ERROR_OUT_OF_MEMORY;
  if(NS_FAILED(rv) || !doc) {
    fprintf(stderr,"M7HTML: NS_NewHTMLDocument failed 0x%08lx\n",(unsigned long)rv);
    url->Release();return rv;
  }
  rv=doc->ResetForLocal(url);
  if(NS_FAILED(rv)) {
    fprintf(stderr,"M7HTML: document Reset failed 0x%08lx\n",(unsigned long)rv);
    doc->Release();url->Release();return rv;
  }
  fprintf(stderr,"M7HTML: M7 HTML document created\n");

  nsIHTMLContentSink* sink=0;
  rv=NS_NewHTMLContentSink(&sink,doc,url,(nsIWebShell*)0);
  if(NS_FAILED(rv) || !sink) {
    fprintf(stderr,"M7HTML: M7 HTML content sink failed 0x%08lx\n",(unsigned long)rv);
    doc->Release();url->Release();return rv;
  }
  fprintf(stderr,"M7HTML W01: sink ready; before new nsParser\n");
  nsParser* parser=new nsParser((nsITokenObserver*)0);
  fprintf(stderr,"M7HTML W02: nsParser allocated ptr=%p\n",(void*)parser);
  if(!parser) {sink->Release();doc->Release();url->Release();return NS_ERROR_OUT_OF_MEMORY;}
  parser->AddRef();
  fprintf(stderr,"M7HTML W03: parser AddRef complete\n");
  fprintf(stderr,"M7HTML W04: before SetContentSink\n");
  parser->SetContentSink(sink);
  fprintf(stderr,"M7HTML W05: SetContentSink returned\n");
  nsAutoString charset("ISO-8859-1");
  parser->SetDocumentCharset(charset,kCharsetFromDocTypeDefault);
  fprintf(stderr,"M7HTML W06: charset set\n");
  nsAutoString html(source);
  nsAutoString mime("text/html");
  fprintf(stderr,"M7HTML W07: before original nsParser::Parse length=%d\n",n);
  rv=parser->Parse(html,(void*)doc,mime,PR_FALSE,PR_TRUE);
  fprintf(stderr,"M7HTML W08: nsParser::Parse returned 0x%08lx\n",(unsigned long)rv);
  parser->Release();sink->Release();
  if(NS_FAILED(rv)) {doc->Release();url->Release();return rv;}
  nsIContent* rootContent=doc->GetRootContent();
  if(!rootContent) {
    fprintf(stderr,"M7HTML: parser produced NO document root\n");
    doc->Release();url->Release();return NS_ERROR_FAILURE;
  }
  rootContent->Release();
  fprintf(stderr,"M7HTML: original M7 DOM has root content\n");
  /* Fetch and parse before discarding the previous visible page. */
  ClosePage();
  rv=OpenPageWindow();
  if(NS_FAILED(rv)){doc->Release();url->Release();return rv;}
  nsAutoString title;
  if(NS_SUCCEEDED(doc->GetTitle(title)) && title.Length())
    gChrome->SetTitle(title);
  else gChrome->SetTitle(urlName);

  nsIDeviceContext* dc=gWindow->GetDeviceContext();
  if(!dc) {doc->Release();url->Release();return NS_ERROR_FAILURE;}
  /* Layout uses twips (M7 NSCOORD.H); PM widget events stay pixels. */
  float app2dev=1.0f; dc->GetTwipsToDevUnits(app2dev);
  rv=dc->SetAppUnitsToDevUnits(app2dev);
  if(NS_FAILED(rv)) return rv;
  fprintf(stderr,"AM app2dev=%f dev2app=%f\n",(double)app2dev,(double)(1.0f/app2dev));
  nsIPresContext* pc=0;
  rv=NS_NewGalleyContext(&pc);
  if(NS_SUCCEEDED(rv) && pc) rv=pc->Init(dc,(nsIPref*)0);
  if(NS_FAILED(rv) || !pc) {
    fprintf(stderr,"M7HTML: GalleyContext failed 0x%08lx\n",(unsigned long)rv);
    doc->Release();url->Release();return rv;
  }

  if(!gLinkHandler) {
    gLinkHandler=new PMLinkHandler;
    if(!gLinkHandler) {pc->Release();doc->Release();url->Release();return NS_ERROR_OUT_OF_MEMORY;}
    gLinkHandler->AddRef();
  }
  pc->SetLinkHandler(gLinkHandler); /* weak reference; retained for app lifetime */

  gVM=new nsViewManager;
  if(!gVM) {doc->Release();url->Release();return NS_ERROR_OUT_OF_MEMORY;}
  gVM->AddRef();
  rv=gVM->Init(dc);
  nsRect rect;
  gWindow->GetClientBounds(rect);
  if(NS_SUCCEEDED(rv)) {
    gRoot=new nsView;
    if(!gRoot) rv=NS_ERROR_OUT_OF_MEMORY;
    else {
      nsRect rootBounds(0,0,rect.width,rect.height);
      rootBounds.ScaleRoundOut(1.0f/app2dev);
      rv=gRoot->Init(gVM,rootBounds,(const nsIView*)0);
      if(NS_SUCCEEDED(rv)) rv=gRoot->SetWidget(gWindow);
      if(NS_SUCCEEDED(rv)) rv=gVM->SetRootView(gRoot);
    }
  }
  if(NS_FAILED(rv)) {fprintf(stderr,"M7HTML: nsViewManager setup failed 0x%08lx\n",(unsigned long)rv);return rv;}

  nsIStyleSet* style=0;
  rv=NS_NewStyleSet(&style);
  if(NS_FAILED(rv) || !style) {fprintf(stderr,"M7HTML: style set failed\n");return rv;}
  PRInt32 i,count=doc->GetNumberOfStyleSheets();
  for(i=count-1;i>=0;i--) {
    nsIStyleSheet* sheet=doc->GetStyleSheetAt(i);
    if(sheet) {style->AddDocStyleSheet(sheet,doc);sheet->Release();}
  }
  fprintf(stderr,"M7HTML: style sheets=%ld\n",(long)count);
  /* Original M7 DocumentViewerImpl::CreateStyleSet installs the agent
   * sheet as a backstop. Read the unmodified IBM Warpzilla html.css
   * locally and use the existing M7 CSS parser (no network dependency).
   * Stream construction follows M7 CSSLoaderImpl::DidLoadStyle. */
  static char agentSource[32768];
  int agentBytes=ReadLocal("HTML.CSS",agentSource,sizeof(agentSource));
  if(agentBytes<=0) {
    fprintf(stderr,"AH UA: cannot read HTML.CSS (%d)\n",agentBytes);
    return NS_ERROR_FAILURE;
  }
  nsIUnicharInputStream* agentInput=0;
  nsString* agentText=new nsString(agentSource);
  if(!agentText) return NS_ERROR_OUT_OF_MEMORY;
  rv=NS_NewStringUnicharInputStream(&agentInput,agentText);
  if(NS_FAILED(rv) || !agentInput) {
    delete agentText;
    return NS_FAILED(rv)?rv:NS_ERROR_FAILURE;
  }
  nsICSSParser* agentParser=0;
  nsICSSStyleSheet* agentSheet=0;
  rv=NS_NewCSSParser(&agentParser);
  if(NS_SUCCEEDED(rv) && agentParser) {
    rv=agentParser->SetCaseSensitive(PR_FALSE);
    if(NS_SUCCEEDED(rv)) rv=agentParser->Parse(agentInput,url,agentSheet);
    agentParser->Release();
  }
  agentInput->Release();
  if(NS_FAILED(rv) || !agentSheet) {
    fprintf(stderr,"AH UA: CSS parse failed 0x%08lx\n",(unsigned long)rv);
    if(agentSheet) agentSheet->Release();
    return NS_FAILED(rv)?rv:NS_ERROR_FAILURE;
  }
  PRInt32 agentRules=0;
  agentSheet->StyleRuleCount(agentRules);
  if(!agentRules) {
    agentSheet->Release();
    fprintf(stderr,"AH UA: no CSS rules\n");
    return NS_ERROR_FAILURE;
  }
  agentSheet->SetModified(PR_FALSE);
  style->AppendBackstopStyleSheet(agentSheet);
  agentSheet->Release();
  fprintf(stderr,"AH UA: HTML.CSS bytes=%d rules=%ld installed\n",
          agentBytes,(long)agentRules);

  /* Original M7 DocumentViewerImpl::Init (S137/SPR137.CPP):
   * register the shell with the document via nsMarkupDocument::CreateShell. */
  rv=doc->CreateShell(pc,gVM,style,&gPres);
  if(NS_FAILED(rv) || !gPres) {
    fprintf(stderr,"M7HTML: PresShell Init failed 0x%08lx\n",(unsigned long)rv);
    return rv;
  }
  /* PresShell::Init retains doc, context and style set via nsCOMPtr. */
  doc->Release(); pc->Release(); style->Release(); url->Release();
  fprintf(stderr,"M7HTML: M7 PresShell initialized\n");
  /* Follow the existing M7 document viewer startup order. */
  float p2t=1.0f;
  pc->GetPixelsToTwips(&p2t);
  nscoord width=(nscoord)(rect.width*p2t+0.5f);
  nscoord height=(nscoord)(rect.height*p2t+0.5f);
  gVM->DisableRefresh();
  gVM->SetWindowDimensions(width,height);
  gPres->BeginObservingDocument();
  rv=gPres->InitialReflow(width,height);
  fprintf(stderr,"M7HTML: InitialReflow rc=0x%08lx\n",(unsigned long)rv);
  if(NS_FAILED(rv)) return rv;
  nsIFrame* frame=0;
  rv=gPres->GetRootFrame(&frame);
  if(NS_FAILED(rv) || !frame) {
    fprintf(stderr,"M7HTML: no HTML root frame (0x%08lx)\n",(unsigned long)rv);
    return NS_ERROR_FAILURE;
  }
  /* Attach the original root frame to the already proven M7 root view.
   * PresShell::Paint() gets nsIFrame from the nsView client data. */
  gRoot->SetClientData((void*)frame);
  fprintf(stderr,"M7HTML: real M7 frame tree exists, requesting PM repaint\n");
  nsRect frameRect;
  frame->GetRect(frameRect);
  nsIFrame* child=0;
  frame->FirstChild(0,&child);
  fprintf(stderr,"M7HTML root frame=%ldx%ld child=%p\n",(long)frameRect.width,(long)frameRect.height,(void*)child);
  nsIScrollableView* scrolling=0;
  gVM->GetRootScrollableView(&scrolling);
  if(!scrolling) {fprintf(stderr,"138B: no root scrollable view\n");return NS_ERROR_FAILURE;}
  scrolling->SetScrollProperties(NS_SCROLL_PROPERTY_NEVER_BLIT);
  scrolling->ComputeScrollOffsets(PR_TRUE);
  nscoord sx=0,sy=0;
  scrolling->GetContainerSize(&sx,&sy);
  fprintf(stderr,"138B: scrollable content %ldx%ld app units\n",(long)sx,(long)sy);
  gLayoutReady=PR_TRUE;
  gVM->EnableRefresh();
  /* Reuse the Stage 136 VIEW135/PMUI135.CPP repaint sequence. */
  gWindow->SetFocus();
  nsRect client;
  gWindow->GetClientBounds(client);
  client.ScaleRoundOut(1.0f/app2dev);
  nsresult ur=gVM->UpdateView(gRoot,client,NS_VMREFRESH_IMMEDIATE);
  fprintf(stderr,"M7HTML: original M7 region compositor update 0x%lx\n",(unsigned long)ur);
  gWindow->Invalidate(PR_FALSE);
  return NS_OK;
}

/* One command-line switch for old browser diagnostics and NSS traces.
 * Remove it before handing argv to the original application shell. */
static int gM7Verbose = 0;
extern "C" int M7_BrowserVerbose(void) { return gM7Verbose; }

static void M7_ParseVerbose(int *argc, char **argv)
{
  int in, out = 1;
  for (in = 1; in < *argc; ++in) {
    if (strcmp(argv[in], "--verbose") == 0)
      gM7Verbose = 1;
    else
      argv[out++] = argv[in];
  }
  argv[out] = 0;
  *argc = out;
}

static int M7_SetQuietOutput(void)
{
  if (gM7Verbose) return 1;
  /* Existing OBJs use stdio directly. Redirect both streams before
   * application/NSPR initialization; do not touch files opened by M7. */
  if (!freopen("NUL", "w", stdout)) {
    fprintf(stderr, "M7: cannot open NUL for stdout; use --verbose\n");
    return 0;
  }
  if (!freopen("NUL", "w", stderr)) return 0;
  return 1;
}

extern "C" int M7_SeedStartup(void);

int main(int argc, char** argv)
{
  M7_ParseVerbose(&argc, argv);
  if (!M7_SetQuietOutput()) return 6;
  const char* file=(argc>=2)?argv[1]:kHomeURL;
  gApp=new nsAppShell;
  if(!gApp)return 1;
  gApp->AddRef();
  if(NS_FAILED(gApp->Create(&argc,argv)))return 2;
#ifdef M7_LE139G_CHECK
  if(!CheckNSPREndian())return 5;
#endif
  gChrome=new PMWidget;
  if(!gChrome)return 3;
  gChrome->AddRef();
  nsRect bounds(20,20,480,320);
  nsresult rv=gChrome->Create((nsIWidget*)0,bounds,OnChromeEvent,
       (nsIDeviceContext*)0,gApp,(nsIToolkit*)0,(nsWidgetInitData*)0);
  if(NS_FAILED(rv) || !CreateToolbar())return 4;
  M7TimerStart((ULONG)WinQueryAnchorBlock(gChrome->Client()),(ULONG)gChrome->Client());
  if (!M7_SeedStartup())
    fprintf(stderr,"141B: seed not refreshed; see READ141B.TXT\n");
  Navigate(file);
  gApp->Run();
  ClosePage();
  M7TimerStop();
  NS_IF_RELEASE(gLinkHandler);
  if(gNetQueue){gNetQueue->DestroyThreadEventQueue();nsServiceManager::ReleaseService(kEventServiceCID,gNetQueue);}
  return 0;
}
