/* Real M7 nsIWidget vtable, PM window and native-to-M7 event bridge. */
#include "PMWID.H"
#include "PMAPP.H"
#include "PMDC.H"
#include "NSISUP.H"
#include "NSERROR.H"
#include "NSSTRING.H"
#include <string.h>
extern PRBool M7DispatchScrollbar(HWND,ULONG,MPARAM,MPARAM);
static const nsIID kPMWidgetIID = NS_IWIDGET_IID;
/* HCOPPC OS/2 PM APIs take PSZ (char*), not PCSZ (const char*). */
static char kPMClass[] = "M7W130";
static char kPMTitle[] = "Mozilla M7 UI / OS2 PPC";
static char kPMEmpty[] = "";
NS_IMPL_ISUPPORTS(PMWidget, kPMWidgetIID)
PMWidget::PMWidget():mDevCtx(0),mFrame(0),mClient(0),mParent(0),mShell(0),mCallback(0),mBounds(0,0,0,0),mClientData(0),mColor(NS_RGB(0,0,0)),mBackground(NS_RGB(255,255,255)),mCursor(eCursor_standard),mBorderStyle(eBorderStyle_window),mVisible(PR_FALSE),mPreferredW(0),mPreferredH(0) { NS_INIT_REFCNT(); }
PMWidget::~PMWidget() { if(mDevCtx){mDevCtx->Release();mDevCtx=0;} Destroy(); if(mShell)mShell->Release(); }
nsresult PMWidget::CreateNative(HWND parent,const nsRect& rect,EVENT_CALLBACK cb,nsIAppShell* sh,nsWidgetInitData* init) {
 if(mClient)return NS_ERROR_FAILURE;
 HAB hab=WinQueryAnchorBlock(HWND_DESKTOP);
 static PRBool registered=PR_FALSE;
 if(!registered){ if(!WinRegisterClass(hab,kPMClass,M7PMWProc,CS_SIZEREDRAW,sizeof(PVOID))) return NS_ERROR_FAILURE; registered=PR_TRUE; }
 mBounds=rect; mCallback=cb; mParent=parent; mShell=sh; if(mShell)mShell->AddRef();
 if(parent==HWND_DESKTOP){
   ULONG fl=FCF_TITLEBAR|FCF_SYSMENU|FCF_SIZEBORDER|FCF_MINMAX|FCF_TASKLIST;
   mFrame=WinCreateStdWindow(HWND_DESKTOP,0,&fl,kPMClass,kPMTitle,WS_CLIPCHILDREN,NULLHANDLE,0,&mClient);
 } else {
   RECTL pr; WinQueryWindowRect(parent,&pr);
   ULONG style=0;
   if(init && init->clipChildren) style|=WS_CLIPCHILDREN;
   if(init && init->clipSiblings) style|=WS_CLIPSIBLINGS;
   LONG w=rect.width>0?rect.width:1, h=rect.height>0?rect.height:1;
   mClient=WinCreateWindow(parent,kPMClass,kPMEmpty,style,rect.x,pr.yTop-rect.y-h,w,h,parent,HWND_TOP,1,0,0);mFrame=mClient;
 }
 if(!mClient||!mFrame)return NS_ERROR_FAILURE;
 WinSetWindowPtr(mClient,QWL_USER,(PVOID)this);
 if(parent==HWND_DESKTOP) { RECTL dr; WinQueryWindowRect(HWND_DESKTOP,&dr); WinSetWindowPos(mFrame,HWND_TOP,rect.x,dr.yTop-rect.y-rect.height,rect.width,rect.height,SWP_MOVE|SWP_SIZE|SWP_SHOW|SWP_ACTIVATE); }
 else WinShowWindow(mFrame,TRUE);
 mVisible=PR_TRUE; nsGUIEvent ev; InitEvent(&ev,NS_GUI_EVENT,NS_CREATE,0);Event(&ev);
 return NS_OK;
}
nsEventStatus PMWidget::Event(nsGUIEvent* e) { return mCallback? mCallback(e):nsEventStatus_eIgnore; }
void PMWidget::InitEvent(nsGUIEvent* e,PRUint32 str,PRUint32 msg,void* native) {
 e->eventStructType=(PRUint8)str;e->message=msg;e->point.x=0;e->point.y=0;e->refPoint.x=0;e->refPoint.y=0;
 e->time=(PRUint32)WinGetCurrentTime(WinQueryAnchorBlock(mClient?mClient:HWND_DESKTOP));e->widget=this;e->nativeMsg=native;
}
extern "C" MRESULT EXPENTRY M7PMWProc(HWND hwnd,ULONG msg,MPARAM mp1,MPARAM mp2) {
 PMWidget* w=(PMWidget*)WinQueryWindowPtr(hwnd,QWL_USER);
 if(w)return w->Handle(msg,mp1,mp2);
 return WinDefWindowProc(hwnd,msg,mp1,mp2);
}
MRESULT PMWidget::Handle(ULONG msg,MPARAM mp1,MPARAM mp2) {
 switch(msg) {
 case WM_VSCROLL: case WM_HSCROLL:
   if(M7DispatchScrollbar(mClient,msg,mp1,mp2))return (MRESULT)0;
   break;
 case WM_PAINT: {
   RECTL rr; HPS ps=WinBeginPaint(mClient,0,&rr);
   if(!ps)return (MRESULT)0;
   RECTL wr;WinQueryWindowRect(mClient,&wr);
   nsRect dirty(rr.xLeft,wr.yTop-rr.yTop,rr.xRight-rr.xLeft,rr.yTop-rr.yBottom);
   PMRender* rc=new PMRender;
   if(rc) { rc->AddRef(); rc->Attach(ps,wr.yTop);
     /* IBM Warpzilla nsCanvas::OnPaint: initialize context before dispatch. */
     rc->Init(GetDeviceContext(),(nsDrawingSurface)ps);
     /* Reuse AK's background clear for native clip/corner child windows.
      * Their callback is the original nsView::HandleEvent, not OnPageEvent. */
     if(mFrame==mClient) {
       float d2a=1.0f; GetDeviceContext()->GetDevUnitsToAppUnits(d2a);
       nsRect clear(dirty); clear.ScaleRoundOut(d2a);
       rc->SetColor(NS_RGB(255,255,255)); rc->FillRect(clear);
       rc->SetColor(NS_RGB(0,0,0));
     }
     nsPaintEvent ev; InitEvent(&ev,NS_PAINT_EVENT,NS_PAINT,0);ev.rect=&dirty;ev.renderingContext=rc;
     nsEventStatus st=Event(&ev); (void)st; rc->Release(); }
   WinEndPaint(ps);return (MRESULT)0;
 }
 case WM_SIZE: {
   /* Warpzilla nsFrameWindow::FrameMessage ignores minimized resize events. */
   if(mFrame!=mClient && (WinQueryWindowULong(mFrame,QWL_STYLE)&WS_MINIMIZED)) break;
   RECTL client;
   if(!WinQueryWindowRect(mClient,&client)) break;
   if(client.xRight<=client.xLeft || client.yTop<=client.yBottom) break;
   mBounds.width=client.xRight-client.xLeft;
   mBounds.height=client.yTop-client.yBottom;
   nsSizeEvent ev; InitEvent(&ev,NS_SIZE_EVENT,NS_SIZE,0);nsRect r(0,0,mBounds.width,mBounds.height);
   ev.windowSize=&r;ev.mWinWidth=mBounds.width;ev.mWinHeight=mBounds.height; Event(&ev);break;
 }
 case WM_SETFOCUS: { nsGUIEvent ev;InitEvent(&ev,NS_GUI_EVENT,SHORT1FROMMP(mp2)?NS_GOTFOCUS:NS_LOSTFOCUS,0);Event(&ev);break; }
 case WM_MOUSEMOVE: case WM_BUTTON1DOWN: case WM_BUTTON1UP: case WM_BUTTON2DOWN: case WM_BUTTON2UP: {
   PRUint32 t=NS_MOUSE_MOVE;
   if(msg==WM_BUTTON1DOWN)t=NS_MOUSE_LEFT_BUTTON_DOWN;
   if(msg==WM_BUTTON1UP)t=NS_MOUSE_LEFT_BUTTON_UP;
   if(msg==WM_BUTTON2DOWN)t=NS_MOUSE_RIGHT_BUTTON_DOWN;
   if(msg==WM_BUTTON2UP)t=NS_MOUSE_RIGHT_BUTTON_UP;
   nsMouseEvent ev; InitEvent(&ev,NS_MOUSE_EVENT,t,0);
   ev.point.x=ev.refPoint.x=(PRInt32)(SHORT)SHORT1FROMMP(mp1);
   ev.point.y=ev.refPoint.y=mBounds.height-(PRInt32)(SHORT)SHORT2FROMMP(mp1);
   ev.isShift=PR_FALSE; ev.isControl=PR_FALSE; ev.isAlt=PR_FALSE; ev.clickCount=1;
   if(Event(&ev)==nsEventStatus_eConsumeNoDefault)return (MRESULT)0;
   break;
 }
 case WM_CHAR: {
   USHORT flags=SHORT1FROMMP(mp1);
   nsKeyEvent ev;InitEvent(&ev,NS_KEY_EVENT,(flags&KC_KEYUP)?NS_KEY_UP:NS_KEY_DOWN,0);
   ev.isShift=(flags&KC_SHIFT)?PR_TRUE:PR_FALSE;
   ev.isControl=(flags&KC_CTRL)?PR_TRUE:PR_FALSE;
   ev.isAlt=(flags&KC_ALT)?PR_TRUE:PR_FALSE;
   ev.keyCode=(PRUint32)SHORT2FROMMP(mp2);ev.charCode=(PRUint32)SHORT1FROMMP(mp2);
   if(Event(&ev)==nsEventStatus_eConsumeNoDefault)return (MRESULT)0;
   if(!(flags&KC_KEYUP) && (flags&KC_CHAR)) {ev.message=NS_KEY_PRESS;if(Event(&ev)==nsEventStatus_eConsumeNoDefault)return (MRESULT)0;}
   break;
 }
 case WM_CLOSE: {nsGUIEvent ev; InitEvent(&ev,NS_GUI_EVENT,NS_DESTROY,0);Event(&ev); if(mShell) mShell->Exit();return (MRESULT)0;}
 default: break;
 }
 return WinDefWindowProc(mClient,msg,mp1,mp2);
}
NS_IMETHODIMP PMWidget::Create(nsIWidget *aParent, const nsRect &aRect, EVENT_CALLBACK aHandleEventFunction, nsIDeviceContext *aContext, nsIAppShell *aAppShell, nsIToolkit *aToolkit, nsWidgetInitData *aInitData) { (void)aToolkit; HWND parent=aParent?(HWND)aParent->GetNativeData(NS_NATIVE_WINDOW):HWND_DESKTOP; nsresult rv=CreateNative(parent,aRect,aHandleEventFunction,aAppShell,aInitData);
 if(NS_SUCCEEDED(rv) && aContext && parent!=HWND_DESKTOP) {
   float scale=1.0f; aContext->GetAppUnitsToDevUnits(scale);
   nsIDeviceContext* dc=GetDeviceContext(); if(dc)dc->SetAppUnitsToDevUnits(scale);
 }
 return rv; }
NS_IMETHODIMP PMWidget::Create(nsNativeWidget aParent, const nsRect &aRect, EVENT_CALLBACK aHandleEventFunction, nsIDeviceContext *aContext, nsIAppShell *aAppShell, nsIToolkit *aToolkit, nsWidgetInitData *aInitData) { (void)aToolkit; HWND parent=aParent?(HWND)aParent:HWND_DESKTOP; nsresult rv=CreateNative(parent,aRect,aHandleEventFunction,aAppShell,aInitData);
 if(NS_SUCCEEDED(rv) && aContext && parent!=HWND_DESKTOP) {
   float scale=1.0f; aContext->GetAppUnitsToDevUnits(scale);
   nsIDeviceContext* dc=GetDeviceContext(); if(dc)dc->SetAppUnitsToDevUnits(scale);
 }
 return rv; }
NS_IMETHODIMP PMWidget::GetClientData(void*& aClientData) { aClientData=mClientData; return NS_OK; }
NS_IMETHODIMP PMWidget::SetClientData(void* aClientData) { mClientData=aClientData; return NS_OK; }
NS_IMETHODIMP PMWidget::Destroy(void) { if(mFrame) { HWND frame=mFrame; mFrame=0; mClient=0; WinDestroyWindow(frame); } return NS_OK; }
NS_IMETHODIMP PMWidget::Show(PRBool aState) { if(!mFrame) return NS_ERROR_FAILURE; mVisible=aState; return WinShowWindow(mFrame,aState?TRUE:FALSE)?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMWidget::SetModal(void) { return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMWidget::IsVisible(PRBool & aState) { aState=mVisible; return NS_OK; }
NS_IMETHODIMP PMWidget::Move(PRUint32 aX, PRUint32 aY) { if(!mFrame)return NS_ERROR_FAILURE; mBounds.x=aX; mBounds.y=aY; RECTL r; WinQueryWindowRect(mParent?mParent:HWND_DESKTOP,&r); return WinSetWindowPos(mFrame,0,(LONG)aX,r.yTop-(LONG)aY-mBounds.height,0,0,SWP_MOVE)?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMWidget::Resize(PRUint32 aWidth, PRUint32 aHeight, PRBool aRepaint) {
 if(!mFrame || !mClient)return NS_ERROR_FAILURE;
 /* Initial native children may be created before their first reflow. */
 if(mFrame==mClient) {
   if((LONG)aWidth<0)aWidth=0;
   if((LONG)aHeight<0)aHeight=0;
 }
 /* M7 nsView::SetDimensions supplies CLIENT pixels. Do not send them
  * back as frame pixels: WM_SIZE would recursively shrink the frame.
  * Warpzilla nsFrameWindow::UpdateClientSize uses WinCalcFrameRect;
  * use its inverse here to translate client size to frame size. */
 if(mFrame!=mClient && (WinQueryWindowULong(mFrame,QWL_STYLE)&WS_MINIMIZED))return NS_OK;
 RECTL client;
 if(!WinQueryWindowRect(mClient,&client))return NS_ERROR_FAILURE;
 if((LONG)aWidth==client.xRight-client.xLeft &&
    (LONG)aHeight==client.yTop-client.yBottom) return NS_OK;
 RECTL frame;
 frame.xLeft=0;frame.yBottom=0;frame.xRight=(LONG)aWidth;frame.yTop=(LONG)aHeight;
 if(mFrame!=mClient && !WinCalcFrameRect(mFrame,&frame,FALSE))return NS_ERROR_FAILURE;
 SWP pos;
 if(!WinQueryWindowPos(mFrame,&pos))return NS_ERROR_FAILURE;
 LONG w=frame.xRight-frame.xLeft,h=frame.yTop-frame.yBottom;
 /* Warpzilla nsWindow::Resize preserves the top-left corner and
  * requests invalidation separately from SWP_SIZE (not SWP_SHOW). */
 if(!WinSetWindowPos(mFrame,0,pos.x,pos.y+pos.cy-h,w,h,SWP_MOVE|SWP_SIZE))return NS_ERROR_FAILURE;
 mBounds.width=(LONG)aWidth; mBounds.height=(LONG)aHeight;
 if(aRepaint)Invalidate(PR_FALSE);
 return NS_OK;
}
NS_IMETHODIMP PMWidget::Resize(PRUint32 aX, PRUint32 aY, PRUint32 aWidth, PRUint32 aHeight, PRBool aRepaint) { nsresult r=Resize(aWidth,aHeight,aRepaint); if(NS_FAILED(r))return r; return Move(aX,aY); }
NS_IMETHODIMP PMWidget::Enable(PRBool aState) { if(!mClient)return NS_ERROR_FAILURE; return WinEnableWindow(mClient,aState?TRUE:FALSE)?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMWidget::SetFocus(void) { if(!mClient)return NS_ERROR_FAILURE; return WinSetFocus(HWND_DESKTOP,mClient)?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMWidget::GetBounds(nsRect &aRect) { aRect=mBounds; return NS_OK; }
NS_IMETHODIMP PMWidget::GetClientBounds(nsRect &aRect) { if(!mClient)return NS_ERROR_FAILURE; RECTL r; WinQueryWindowRect(mClient,&r); aRect.SetRect(0,0,r.xRight-r.xLeft,r.yTop-r.yBottom); return NS_OK; }
NS_IMETHODIMP PMWidget::GetBorderSize(PRInt32 &aWidth, PRInt32 &aHeight) { aWidth=0;aHeight=0;return NS_OK; }
NS_IMETHODIMP PMWidget::SetForegroundColor(const nscolor &aColor) { mColor=aColor; return NS_OK; }
NS_IMETHODIMP PMWidget::SetBackgroundColor(const nscolor &aColor) { mBackground=aColor; Invalidate(PR_FALSE); return NS_OK; }
NS_IMETHODIMP PMWidget::SetFont(const nsFont &aFont) { (void)aFont; return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMWidget::SetCursor(nsCursor aCursor) { mCursor=aCursor; return NS_OK; }
NS_IMETHODIMP PMWidget::Invalidate(PRBool aIsSynchronous) { if(!mClient)return NS_ERROR_FAILURE; WinInvalidateRect(mClient,0,TRUE); if(aIsSynchronous) WinUpdateWindow(mClient); return NS_OK; }
NS_IMETHODIMP PMWidget::Invalidate(const nsRect & aRect, PRBool aIsSynchronous) { if(!mClient)return NS_ERROR_FAILURE; RECTL wr; WinQueryWindowRect(mClient,&wr); RECTL r; r.xLeft=aRect.x; r.xRight=aRect.x+aRect.width; r.yTop=wr.yTop-aRect.y; r.yBottom=r.yTop-aRect.height; WinInvalidateRect(mClient,&r,TRUE); if(aIsSynchronous)WinUpdateWindow(mClient); return NS_OK; }
NS_IMETHODIMP PMWidget::Update() { if(!mClient)return NS_ERROR_FAILURE; WinUpdateWindow(mClient); return NS_OK; }
NS_IMETHODIMP PMWidget::AddMouseListener(nsIMouseListener * aListener) { (void)aListener; return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMWidget::AddEventListener(nsIEventListener * aListener) { (void)aListener; return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMWidget::AddMenuListener(nsIMenuListener * aListener) { (void)aListener; return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMWidget::SetColorMap(nsColorMap *aColorMap) { (void)aColorMap; return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMWidget::Scroll(PRInt32 aDx, PRInt32 aDy, nsRect *aClipRect) { (void)aDx;(void)aDy;(void)aClipRect; return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMWidget::SetBorderStyle(nsBorderStyle aBorderStyle) { mBorderStyle=aBorderStyle; return NS_OK; }
NS_IMETHODIMP PMWidget::SetTitle(const nsString& aTitle) { if(!mFrame)return NS_ERROR_FAILURE; const PRUnichar* v=aTitle.GetUnicode(); char name[256]; PRInt32 n=aTitle.Length(); if(n>255)n=255; for(PRInt32 i=0;i<n;i++)name[i]=(v[i]<128)?(char)v[i]:'?'; name[n]=0; return WinSetWindowText(mFrame,name)?NS_OK:NS_ERROR_FAILURE; }
NS_IMETHODIMP PMWidget::SetMenuBar(nsIMenuBar * aMenuBar) { (void)aMenuBar; return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMWidget::ShowMenuBar(PRBool aShow) { (void)aShow; return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMWidget::IsMenuBarVisible(PRBool *aVisible) { if(!aVisible)return NS_ERROR_NULL_POINTER; *aVisible=PR_FALSE; return NS_OK; }
NS_IMETHODIMP PMWidget::SetTooltips(PRUint32 aNumberOfTips,nsRect* aTooltipAreas[]) { (void)aNumberOfTips;(void)aTooltipAreas;return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMWidget::UpdateTooltips(nsRect* aNewTips[]) { (void)aNewTips;return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMWidget::RemoveTooltips() { return NS_OK; }
NS_IMETHODIMP PMWidget::WidgetToScreen(const nsRect& aOldRect, nsRect& aNewRect) { if(!mClient)return NS_ERROR_FAILURE; POINTL p; p.x=aOldRect.x;p.y=mBounds.height-aOldRect.y; WinMapWindowPoints(mClient,HWND_DESKTOP,&p,1L); RECTL r; WinQueryWindowRect(HWND_DESKTOP,&r); aNewRect.SetRect(p.x,r.yTop-p.y,aOldRect.width,aOldRect.height);return NS_OK; }
NS_IMETHODIMP PMWidget::ScreenToWidget(const nsRect& aOldRect, nsRect& aNewRect) { if(!mClient)return NS_ERROR_FAILURE; POINTL p; RECTL r; WinQueryWindowRect(HWND_DESKTOP,&r);p.x=aOldRect.x;p.y=r.yTop-aOldRect.y;WinMapWindowPoints(HWND_DESKTOP,mClient,&p,1L);aNewRect.SetRect(p.x,mBounds.height-p.y,aOldRect.width,aOldRect.height);return NS_OK; }
NS_IMETHODIMP PMWidget::BeginResizingChildren(void) { return NS_OK; }
NS_IMETHODIMP PMWidget::EndResizingChildren(void) { return NS_OK; }
NS_IMETHODIMP PMWidget::GetPreferredSize(PRInt32& aWidth, PRInt32& aHeight) { aWidth=mPreferredW;aHeight=mPreferredH;return NS_OK; }
NS_IMETHODIMP PMWidget::SetPreferredSize(PRInt32 aWidth, PRInt32 aHeight) { mPreferredW=aWidth;mPreferredH=aHeight;return NS_OK; }
NS_IMETHODIMP PMWidget::DispatchEvent(nsGUIEvent* event, nsEventStatus & aStatus) { if(!event)return NS_ERROR_NULL_POINTER; aStatus=Event(event);return NS_OK; }
NS_IMETHODIMP PMWidget::SetVerticalScrollbar(nsIWidget * aScrollbar) { (void)aScrollbar;return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMWidget::Paint(nsIRenderingContext& aRenderingContext, const nsRect& aDirtyRect) { (void)aRenderingContext;(void)aDirtyRect;return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP PMWidget::EnableFileDrop(PRBool aEnable) { (void)aEnable;return NS_ERROR_NOT_IMPLEMENTED; }

nsIWidget* PMWidget::GetParent(void) { return 0; }

nsIEnumerator* PMWidget::GetChildren(void) { return 0; }

nscolor PMWidget::GetForegroundColor(void) { return mColor; }

nscolor PMWidget::GetBackgroundColor(void) { return mBackground; }

nsIFontMetrics* PMWidget::GetFont(void) { return 0; }

nsCursor PMWidget::GetCursor(void) { return mCursor; }

nsIToolkit* PMWidget::GetToolkit() { return 0; }

void PMWidget::AddChild(nsIWidget* aChild) { (void)aChild; }

void PMWidget::RemoveChild(nsIWidget* aChild) { (void)aChild; }

void* PMWidget::GetNativeData(PRUint32 aDataType) { if(aDataType==NS_NATIVE_WINDOW)return (void*)mClient; if(aDataType==NS_NATIVE_GRAPHIC)return (void*)WinGetPS(mClient);return 0; }

void PMWidget::FreeNativeData(void * data, PRUint32 aDataType) { if(aDataType==NS_NATIVE_GRAPHIC && data) WinReleasePS((HPS)data); }

nsIRenderingContext* PMWidget::GetRenderingContext() {
 if(!mClient)return 0;
 HPS ps=WinGetPS(mClient);if(!ps)return 0;
 RECTL wr;WinQueryWindowRect(mClient,&wr);
 PMRender* r=new PMRender;if(!r){WinReleasePS(ps);return 0;}
 r->AddRef();r->AttachOwned(ps,wr.yTop);r->Init(GetDeviceContext(),this);
 return r;
}

nsIDeviceContext* PMWidget::GetDeviceContext() {
 if(!mClient)return 0;
 if(!mDevCtx) {mDevCtx=new PMDeviceContext;if(!mDevCtx)return 0;mDevCtx->AddRef();
   if(NS_FAILED(mDevCtx->Init((nsNativeWidget)mClient))){mDevCtx->Release();mDevCtx=0;return 0;}}
 return mDevCtx;
}

nsIAppShell * PMWidget::GetAppShell() { if(mShell)mShell->AddRef(); return mShell; }

void PMWidget::ConvertToDeviceCoordinates(nscoord	&aX,nscoord	&aY) { (void)aX;(void)aY; }
