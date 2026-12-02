/* Mozilla M7 (June 1999) real nsIWidget implementation on OS/2 PM.
 * This is a platform backend, not a separate HTML/browser implementation.
 */
#ifndef M7_PMWID_H
#define M7_PMWID_H
#define INCL_PM
#define INCL_DOS
#include <os2.h>
#include "NSIWDGT.H"
#include "NSRECT.H"
#include "PMREN.H"
class PMDeviceContext;
class PMWidget : public nsIWidget {
public:
  PMWidget();
  virtual ~PMWidget();
  NS_DECL_ISUPPORTS
  HWND Client() const { return mClient; }
  HWND Frame() const { return mFrame; }
  MRESULT Handle(ULONG msg, MPARAM mp1, MPARAM mp2);
  NS_IMETHOD Create(nsIWidget *aParent, const nsRect &aRect, EVENT_CALLBACK aHandleEventFunction, nsIDeviceContext *aContext, nsIAppShell *aAppShell, nsIToolkit *aToolkit, nsWidgetInitData *aInitData);
  NS_IMETHOD Create(nsNativeWidget aParent, const nsRect &aRect, EVENT_CALLBACK aHandleEventFunction, nsIDeviceContext *aContext, nsIAppShell *aAppShell, nsIToolkit *aToolkit, nsWidgetInitData *aInitData);
  NS_IMETHOD GetClientData(void*& aClientData);
  NS_IMETHOD SetClientData(void* aClientData);
  NS_IMETHOD Destroy(void);
  NS_IMETHOD Show(PRBool aState);
  NS_IMETHOD SetModal(void);
  NS_IMETHOD IsVisible(PRBool & aState);
  NS_IMETHOD Move(PRUint32 aX, PRUint32 aY);
  NS_IMETHOD Resize(PRUint32 aWidth, PRUint32 aHeight, PRBool aRepaint);
  NS_IMETHOD Resize(PRUint32 aX, PRUint32 aY, PRUint32 aWidth, PRUint32 aHeight, PRBool aRepaint);
  NS_IMETHOD Enable(PRBool aState);
  NS_IMETHOD SetFocus(void);
  NS_IMETHOD GetBounds(nsRect &aRect);
  NS_IMETHOD GetClientBounds(nsRect &aRect);
  NS_IMETHOD GetBorderSize(PRInt32 &aWidth, PRInt32 &aHeight);
  NS_IMETHOD SetForegroundColor(const nscolor &aColor);
  NS_IMETHOD SetBackgroundColor(const nscolor &aColor);
  NS_IMETHOD SetFont(const nsFont &aFont);
  NS_IMETHOD SetCursor(nsCursor aCursor);
  NS_IMETHOD Invalidate(PRBool aIsSynchronous);
  NS_IMETHOD Invalidate(const nsRect & aRect, PRBool aIsSynchronous);
  NS_IMETHOD Update();
  NS_IMETHOD AddMouseListener(nsIMouseListener * aListener);
  NS_IMETHOD AddEventListener(nsIEventListener * aListener);
  NS_IMETHOD AddMenuListener(nsIMenuListener * aListener);
  NS_IMETHOD SetColorMap(nsColorMap *aColorMap);
  NS_IMETHOD Scroll(PRInt32 aDx, PRInt32 aDy, nsRect *aClipRect);
  NS_IMETHOD SetBorderStyle(nsBorderStyle aBorderStyle);
  NS_IMETHOD SetTitle(const nsString& aTitle);
  NS_IMETHOD SetMenuBar(nsIMenuBar * aMenuBar);
  NS_IMETHOD ShowMenuBar(PRBool aShow);
  NS_IMETHOD IsMenuBarVisible(PRBool *aVisible);
  NS_IMETHOD SetTooltips(PRUint32 aNumberOfTips,nsRect* aTooltipAreas[]);
  NS_IMETHOD UpdateTooltips(nsRect* aNewTips[]);
  NS_IMETHOD RemoveTooltips();
  NS_IMETHOD WidgetToScreen(const nsRect& aOldRect, nsRect& aNewRect);
  NS_IMETHOD ScreenToWidget(const nsRect& aOldRect, nsRect& aNewRect);
  NS_IMETHOD BeginResizingChildren(void);
  NS_IMETHOD EndResizingChildren(void);
  NS_IMETHOD GetPreferredSize(PRInt32& aWidth, PRInt32& aHeight);
  NS_IMETHOD SetPreferredSize(PRInt32 aWidth, PRInt32 aHeight);
  NS_IMETHOD DispatchEvent(nsGUIEvent* event, nsEventStatus & aStatus);
  NS_IMETHOD SetVerticalScrollbar(nsIWidget * aScrollbar);
  NS_IMETHOD Paint(nsIRenderingContext& aRenderingContext, const nsRect& aDirtyRect);
  NS_IMETHOD EnableFileDrop(PRBool aEnable);
  virtual nsIWidget* GetParent(void);
  virtual nsIEnumerator*  GetChildren(void);
  virtual nscolor GetForegroundColor(void);
  virtual nscolor GetBackgroundColor(void);
  virtual nsIFontMetrics* GetFont(void);
  virtual nsCursor GetCursor(void);
  virtual nsIToolkit* GetToolkit();
  virtual void AddChild(nsIWidget* aChild);
  virtual void RemoveChild(nsIWidget* aChild);
  virtual void* GetNativeData(PRUint32 aDataType);
  virtual void FreeNativeData(void * data, PRUint32 aDataType);
  virtual nsIRenderingContext* GetRenderingContext();
  virtual nsIDeviceContext* GetDeviceContext();
  virtual nsIAppShell *GetAppShell();
  virtual void  ConvertToDeviceCoordinates(nscoord	&aX,nscoord	&aY);
protected:
  nsresult CreateNative(HWND aParent, const nsRect& aRect, EVENT_CALLBACK aEvent,
                         nsIAppShell* aAppShell, nsWidgetInitData* aInitData);
  nsEventStatus Event(nsGUIEvent* aEvent);
  void InitEvent(nsGUIEvent* aEvent, PRUint32 aStruct, PRUint32 aMsg, void* native);
  PMDeviceContext* mDevCtx;
  HWND mFrame;
  HWND mClient;
  HWND mParent;
  nsIAppShell* mShell;
  EVENT_CALLBACK mCallback;
  nsRect mBounds;
  void* mClientData;
  nscolor mColor;
  nscolor mBackground;
  nsCursor mCursor;
  nsBorderStyle mBorderStyle;
  PRBool mVisible;
  PRInt32 mPreferredW;
  PRInt32 mPreferredH;
};
extern "C" MRESULT EXPENTRY M7PMWProc(HWND hwnd, ULONG msg, MPARAM mp1, MPARAM mp2);
#endif
