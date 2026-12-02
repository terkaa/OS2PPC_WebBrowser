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
static PMWidget* gWindow=0;
static nsViewManager* gVM=0;
static nsView* gRoot=0;
static nsIPresShell* gPres=0;
static PRBool gLayoutReady=PR_FALSE;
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
  nsresult rv=nsServiceManager::GetService(kEventServiceCID,kNetQueueIID,(nsISupports**)&gNetQueue);
  if(NS_FAILED(rv)||!gNetQueue)return NS_ERROR_FAILURE;
  rv=gNetQueue->CreateThreadEventQueue();
  if(NS_FAILED(rv))return rv;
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
        gVM->DispatchEvent(e,status);
        return status;
      }
      return nsEventStatus_eIgnore;
    default: return nsEventStatus_eIgnore;
  }
}

static nsresult LoadAndReflow(const char* name)
{
  static char source[524288];
  int n=0;
  PRBool remote=(PL_strncasecmp(name,"http://",7)==0);
  if(!remote && strstr(name,"://")) {
    fprintf(stderr,"AO: only plain HTTP is supported; HTTPS/TLS is not ported: %s\n",name);
    return NS_ERROR_FAILURE;
  }
  nsresult rv=InitNetURLFactory();
  if(NS_FAILED(rv)) {
    fprintf(stderr,"M7HTML: net URL factory failed 0x%08lx\n",(unsigned long)rv);
    return rv;
  }
  rv=RegisterScrollFactories();
  if(NS_FAILED(rv))return rv;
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
  nsAutoString title;
  if(NS_SUCCEEDED(doc->GetTitle(title)) && title.Length())
    gWindow->SetTitle(title);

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

int main(int argc, char** argv)
{
  const char* file=(argc>=2)?argv[1]:"http://www.os2site.com/sw/";
  gApp=new nsAppShell;
  if(!gApp)return 1;
  gApp->AddRef();
  if(NS_FAILED(gApp->Create(&argc,argv)))return 2;
  gWindow=new PMWidget;
  if(!gWindow)return 3;
  gWindow->AddRef();
  nsRect bounds(20,20,480,320);
  nsresult rv=gWindow->Create((nsIWidget*)0,bounds,OnPageEvent,(nsIDeviceContext*)0,gApp,(nsIToolkit*)0,(nsWidgetInitData*)0);
  if(NS_FAILED(rv)) {
    fprintf(stderr,"M7HTML: PM window failed 0x%08lx\n",(unsigned long)rv);
    return 4;
  }
  fprintf(stderr,"M7HTML: native M7 window created\n");
  rv=LoadAndReflow(file);
  if(NS_FAILED(rv)) return 5;
  gApp->Run();
  if(gNetQueue){gNetQueue->DestroyThreadEventQueue();nsServiceManager::ReleaseService(kEventServiceCID,gNetQueue);}
  return 0;
}
