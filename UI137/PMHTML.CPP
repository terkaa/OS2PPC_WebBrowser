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

/* Stage 127 static network factory: used here ONLY to create an nsIURL;
 * the local HTML bytes come from disk rather than network. */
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

static nsEventStatus PR_CALLBACK OnPageEvent(nsGUIEvent* e)
{
  if(!e || !e->widget) return nsEventStatus_eIgnore;
  switch(e->message) {
    case NS_PAINT:
      if(gLayoutReady && gVM) {
        nsEventStatus status=nsEventStatus_eIgnore;
        nsresult rv=gVM->DispatchEvent(e,status);
        if(NS_FAILED(rv)) fprintf(stderr,"M7HTML paint: 0x%08lx\n",(unsigned long)rv);
        return status;
      }
      return nsEventStatus_eIgnore;
    case NS_SIZE:
      if(gLayoutReady && gPres && e->eventStructType==NS_SIZE_EVENT) {
        nsSizeEvent* s=(nsSizeEvent*)e;
        nsresult rv=gPres->ResizeReflow(s->mWinWidth,s->mWinHeight);
        fprintf(stderr,"M7HTML resize/reflow: 0x%08lx\n",(unsigned long)rv);
      }
      return nsEventStatus_eIgnore;
    case NS_KEY_PRESS: {
      nsKeyEvent* k=(nsKeyEvent*)e;
      if(k->charCode==27 && gApp) {
        gApp->Exit();
        return nsEventStatus_eConsumeNoDefault;
      }
      return nsEventStatus_eIgnore;
    }
    default: return nsEventStatus_eIgnore;
  }
}

static nsresult LoadAndReflow(const char* name)
{
  /* Read-only input. The file size limit makes memory use predictable on
   * the 96 MB target while initial correctness is established. */
  static char source[32768];
  int n=ReadLocal(name,source,sizeof(source));
  if(n<=0) {
    fprintf(stderr,"M7HTML: cannot read %s (code %d)\n",name,n);
    return NS_ERROR_FAILURE;
  }
  fprintf(stderr,"M7HTML: input read %d bytes\n",n);

  nsresult rv=InitNetURLFactory();
  if(NS_FAILED(rv)) {
    fprintf(stderr,"M7HTML: net URL factory failed 0x%08lx\n",(unsigned long)rv);
    return rv;
  }
  nsIURL* url=0;
  nsAutoString urlName("http://example.com/");
  rv=NS_NewURL(&url,urlName);
  if(NS_FAILED(rv) || !url) {
    fprintf(stderr,"M7HTML: M7 NS_NewURL failed 0x%08lx\n",(unsigned long)rv);
    return rv;
  }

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
  nsParser* parser=new nsParser((nsITokenObserver*)0);
  if(!parser) {sink->Release();doc->Release();url->Release();return NS_ERROR_OUT_OF_MEMORY;}
  parser->AddRef();
  parser->SetContentSink(sink);
  nsAutoString charset("ISO-8859-1");
  parser->SetDocumentCharset(charset,kCharsetFromDocTypeDefault);
  nsAutoString html(source);
  nsAutoString mime("text/html");
  rv=parser->Parse(html,(void*)doc,mime,PR_FALSE,PR_TRUE);
  fprintf(stderr,"M7HTML: M7 nsParser::Parse returned 0x%08lx\n",(unsigned long)rv);
  parser->Release();sink->Release();
  if(NS_FAILED(rv)) {doc->Release();url->Release();return rv;}
  nsIContent* rootContent=doc->GetRootContent();
  if(!rootContent) {
    fprintf(stderr,"M7HTML: parser produced NO document root\n");
    doc->Release();url->Release();return NS_ERROR_FAILURE;
  }
  rootContent->Release();
  fprintf(stderr,"M7HTML: original M7 DOM has root content\n");

  nsIDeviceContext* dc=gWindow->GetDeviceContext();
  if(!dc) {doc->Release();url->Release();return NS_ERROR_FAILURE;}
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
      rv=gRoot->Init(gVM,nsRect(0,0,rect.width,rect.height),(const nsIView*)0);
      if(NS_SUCCEEDED(rv)) rv=gRoot->SetWidget(gWindow);
      if(NS_SUCCEEDED(rv)) rv=gVM->SetRootView(gRoot);
    }
  }
  if(NS_FAILED(rv)) {fprintf(stderr,"M7HTML: nsViewManager setup failed 0x%08lx\n",(unsigned long)rv);return rv;}

  nsIStyleSet* style=0;
  rv=NS_NewStyleSet(&style);
  if(NS_FAILED(rv) || !style) {fprintf(stderr,"M7HTML: style set failed\n");return rv;}
  PRInt32 i,count=doc->GetNumberOfStyleSheets();
  for(i=0;i<count;i++) {
    nsIStyleSheet* sheet=doc->GetStyleSheetAt(i);
    if(sheet) {style->AddDocStyleSheet(sheet,doc);sheet->Release();}
  }
  fprintf(stderr,"M7HTML: style sheets=%ld\n",(long)count);
  rv=NS_NewPresShell(&gPres);
  if(NS_SUCCEEDED(rv) && gPres) rv=gPres->Init(doc,pc,gVM,style);
  if(NS_FAILED(rv) || !gPres) {
    fprintf(stderr,"M7HTML: PresShell Init failed 0x%08lx\n",(unsigned long)rv);
    return rv;
  }
  fprintf(stderr,"M7HTML: M7 PresShell initialized\n");
  rv=gPres->InitialReflow(rect.width,rect.height);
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
  gLayoutReady=PR_TRUE;
  gWindow->Invalidate(PR_TRUE);
  return NS_OK;
}

int main(int argc, char** argv)
{
  const char* file=(argc>=2)?argv[1]:"SAMPLE.HTM";
  gApp=new nsAppShell;
  if(!gApp)return 1;
  gApp->AddRef();
  if(NS_FAILED(gApp->Create(&argc,argv)))return 2;
  gWindow=new PMWidget;
  if(!gWindow)return 3;
  gWindow->AddRef();
  nsRect bounds(60,60,720,470);
  nsresult rv=gWindow->Create((nsIWidget*)0,bounds,OnPageEvent,(nsIDeviceContext*)0,gApp,(nsIToolkit*)0,(nsWidgetInitData*)0);
  if(NS_FAILED(rv)) {
    fprintf(stderr,"M7HTML: PM window failed 0x%08lx\n",(unsigned long)rv);
    return 4;
  }
  fprintf(stderr,"M7HTML: native M7 window created\n");
  rv=LoadAndReflow(file);
  if(NS_FAILED(rv)) return 5;
  gApp->Run();
  return 0;
}
