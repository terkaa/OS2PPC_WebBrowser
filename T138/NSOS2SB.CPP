/* -*- Mode: C++; tab-width: 2; indent-tabs-mode: nil; c-basic-offset: 2 -*-
 *
 * The contents of this file are subject to the Mozilla Public
 * License Version 1.1 (the "License"); you may not use this file
 * except in compliance with the License. You may obtain a copy of
 * the License at http://www.mozilla.org/MPL/
 *
 * Software distributed under the License is distributed on an "AS
 * IS" basis, WITHOUT WARRANTY OF ANY KIND, either express or
 * implied. See the License for the specific language governing
 * rights and limitations under the License.
 *
 * The Original Code is the Mozilla OS/2 libraries.
 *
 * The Initial Developer of the Original Code is John Fairhurst,
 * <john_fairhurst@iname.com>.  Portions created by John Fairhurst are
 * Copyright (C) 1999 John Fairhurst. All
 * Rights Reserved.
 *
 * Contributor(s): 
 *   Pierre Phaneuf <pp@ludusdesign.com>
 */

#include "NSOS2SB.H"
#include "PMAPP.H"
#include "NSERROR.H"
/* PM calls run on the existing PM event thread; no nsToolkit proxy. */
#include "NSGUIEV.H"
#include "NSUNIT.H"


NS_IMPL_ADDREF_INHERITED(nsScrollbar, PMWidget)
NS_IMPL_RELEASE_INHERITED(nsScrollbar, PMWidget)

//-------------------------------------------------------------------------
//
// nsScrollbar constructor
//
//-------------------------------------------------------------------------
nsScrollbar::nsScrollbar(PRBool aIsVertical) : PMWidget(), nsIScrollbar()
{
  mPositionFlag = aIsVertical ? SBS_VERT : SBS_HORZ;
  mScaleFactor   = 1.0f;
  mLineIncrement = 0;
  mThumbSize = 0;
  mMaxRange = 0;
}


//-------------------------------------------------------------------------
//
// nsScrollbar destructor
//
//-------------------------------------------------------------------------
nsScrollbar::~nsScrollbar()
{
  Destroy();
}


//-------------------------------------------------------------------------
//
// Query interface implementation
//
//-------------------------------------------------------------------------
nsresult nsScrollbar::QueryInterface(const nsIID& aIID, void** aInstancePtr)
{
    nsresult result = PMWidget::QueryInterface(aIID, aInstancePtr);

    static NS_DEFINE_IID(kInsScrollbarIID, NS_ISCROLLBAR_IID);
    if (result == NS_NOINTERFACE && aIID.Equals(kInsScrollbarIID)) {
        nsScrollbar* self = this;
        *aInstancePtr = (void*)(nsIScrollbar*)self;
        NS_ADDREF_THIS();
        result = NS_OK;
    }

    return result;
}


//-------------------------------------------------------------------------
//
// Define the range settings 
//
//-------------------------------------------------------------------------
#define ROUND_D(u) NSToIntRound( (u) / mScaleFactor)
#define ROUND_U(u) (PRUint32) NSToIntRound( (u) * mScaleFactor)

void nsScrollbar::SetThumbRange( PRUint32 aEndRange, PRUint32 aSize)
{
  // get current position

  PRUint32 pos;
  GetPosition( pos);

  // set scale factor dependent on max range
  if( aEndRange > 32000)
    mScaleFactor = aEndRange / 32000.0f;
  else
    mScaleFactor = 1.0f;

  // set new sizes
  mMaxRange = aEndRange;
  mThumbSize = (aSize > aEndRange) ? aEndRange : aSize;
  if(pos > mMaxRange - mThumbSize) pos = mMaxRange - mThumbSize;

  // set range & pos
  WinSendMsg( mClient, SBM_SETSCROLLBAR,
                        MPFROMSHORT( ROUND_D(pos)),
                        MPFROM2SHORT( 0, ROUND_D(mMaxRange-mThumbSize)));

  // set thumb
  WinSendMsg( mClient, SBM_SETTHUMBSIZE,
                        MPFROM2SHORT( ROUND_D(mThumbSize),
                                      ROUND_D(mMaxRange)), 0); 
}

NS_IMETHODIMP nsScrollbar::SetMaxRange(PRUint32 aEndRange)
{
    SetThumbRange( aEndRange, mThumbSize);
    return NS_OK;
}


//-------------------------------------------------------------------------
//
// Return the range settings 
//
//-------------------------------------------------------------------------
NS_IMETHODIMP nsScrollbar::GetMaxRange(PRUint32& aRange)
{
  aRange = mMaxRange;
  return NS_OK;
}


//-------------------------------------------------------------------------
//
// Set the thumb position
//
//-------------------------------------------------------------------------
NS_IMETHODIMP nsScrollbar::SetPosition(PRUint32 aPos)
{
  if(aPos > mMaxRange - mThumbSize) aPos = mMaxRange - mThumbSize;
  WinSendMsg( mClient, SBM_SETPOS, MPFROMSHORT(ROUND_D( aPos)), 0);
  return NS_OK;
}


//-------------------------------------------------------------------------
//
// Get the current thumb position.
//
//-------------------------------------------------------------------------
NS_IMETHODIMP nsScrollbar::GetPosition(PRUint32& aPosition)
{
  MRESULT rc = WinSendMsg( mClient, SBM_QUERYPOS, 0, 0);
  aPosition = ROUND_U( SHORT1FROMMR(rc));
  return NS_OK;
}


//-------------------------------------------------------------------------
//
// Set the thumb size
//
//-------------------------------------------------------------------------
NS_IMETHODIMP nsScrollbar::SetThumbSize(PRUint32 aSize)
{
  SetThumbRange( mMaxRange, aSize);
  return NS_OK;
}


//-------------------------------------------------------------------------
//
// Get the thumb size
//
//-------------------------------------------------------------------------
NS_IMETHODIMP nsScrollbar::GetThumbSize(PRUint32& aSize)
{
  aSize = mThumbSize;
  return NS_OK;
}


//-------------------------------------------------------------------------
//
// Set the line increment for this scrollbar
//
//-------------------------------------------------------------------------
NS_IMETHODIMP nsScrollbar::SetLineIncrement(PRUint32 aSize)
{
  mLineIncrement = NSToIntRound(aSize / mScaleFactor);
  if(aSize && !mLineIncrement) mLineIncrement=1;
  return NS_OK;
}


//-------------------------------------------------------------------------
//
// Get the line increment for this scrollbar
//
//-------------------------------------------------------------------------
NS_IMETHODIMP nsScrollbar::GetLineIncrement(PRUint32& aSize)
{
  aSize = (PRUint32)NSToIntRound(mLineIncrement * mScaleFactor);
  return NS_OK;
}


//-------------------------------------------------------------------------
//
// Set all scrolling parameters
//
//-------------------------------------------------------------------------
NS_IMETHODIMP nsScrollbar::SetParameters(PRUint32 aMaxRange, PRUint32 aThumbSize,
                                PRUint32 aPosition, PRUint32 aLineIncrement)
{
  SetThumbRange( aMaxRange, aThumbSize);
  SetPosition( aPosition);
  SetLineIncrement( aLineIncrement);
  return NS_OK;
}


//-------------------------------------------------------------------------
//
// Deal with scrollbar messages (actually implemented only in nsScrollbar)
//
//-------------------------------------------------------------------------
PRBool nsScrollbar::OnScroll( ULONG msgid, MPARAM mp1, MPARAM mp2)
{
    PRBool result = PR_TRUE;

    USHORT   scrollCode = SHORT2FROMMP(mp2);
    int      msg = 0;

    BOOL hasEvent = mCallback != nsnull;

    PRUint32 newpos, li, ts;

    GetPosition( newpos);
    GetLineIncrement( li);
    GetThumbSize( ts);

    switch (scrollCode) {

        // scroll one line right or down
        // SB_LINERIGHT and SB_LINEDOWN are actually the same value
        //case SB_LINERIGHT: 
        case SB_LINEDOWN: 
        {
            newpos += li;
            msg = NS_SCROLLBAR_LINE_NEXT;
            break;
        }


        // scroll one line left or up
        //case SB_LINELEFT:
        case SB_LINEUP: 
        {
            if( newpos > li) newpos -= li;
            else newpos = 0;
            msg = NS_SCROLLBAR_LINE_PREV;
            break;
        }

        // Scrolls one page right or down
        // case SB_PAGERIGHT:
        case SB_PAGEDOWN: 
        {
            newpos += (ts > li ? ts - li : li);
            msg = NS_SCROLLBAR_PAGE_NEXT;
            break;
        }

        // Scrolls one page left or up.
        //case SB_PAGELEFT:
        case SB_PAGEUP: 
        {
            PRUint32 delta;
            delta = ts > li ? ts - li : li;
            if( newpos > delta) newpos -= delta;
            else newpos = 0;
            msg = NS_SCROLLBAR_PAGE_PREV;
            break;
        }

        case SB_SLIDERPOSITION:
        case SB_SLIDERTRACK:
        {
            newpos = ROUND_U( SHORT1FROMMP(mp2));
            msg = NS_SCROLLBAR_POS;
            break;
        }
    }

    if( msg != 0)
    {
        // Ensure newpos is sensible
        if( newpos > (mMaxRange - mThumbSize))
            newpos = mMaxRange - mThumbSize;
    
        // if there are listeners, give them a chance to alter newpos
        if( hasEvent )
        {
            nsScrollbarEvent event;
            InitEvent(&event, NS_SCROLLBAR_EVENT, msg, 0);
            event.position = newpos;
            Event(&event); /* M7 PMWidget::InitEvent uses a borrowed widget. */

            // Ensure position is still sensible
            newpos = event.position;
            if( newpos > (mMaxRange - mThumbSize))
                newpos = mMaxRange - mThumbSize;
        }
    
        // Now move the scrollbar
        SetPosition( newpos);
    }

  return result;
}


//-------------------------------------------------------------------------
//
// return the window class name and initialize the class if needed
//
//-------------------------------------------------------------------------
PSZ nsScrollbar::WindowClass()
{
    return WC_SCROLLBAR;
}


//-------------------------------------------------------------------------
//
// return window styles
//
//-------------------------------------------------------------------------
ULONG nsScrollbar::WindowStyle()
{
    return mPositionFlag | SBS_THUMBSIZE | SBS_AUTOTRACK | WS_CLIPSIBLINGS;
}


//-------------------------------------------------------------------------
//
// get position/dimensions
//
//-------------------------------------------------------------------------

NS_IMETHODIMP nsScrollbar::GetBounds(nsRect &aRect)
{
  return PMWidget::GetBounds(aRect);
}



/* OS/2 PPC adaptation: the original nsWindow owns a native WC_SCROLLBAR.
 * This port uses the already-working PMWidget base and one root scroll view.
 * Native control IDs identify the two scrollbar instances; no OS/2 DLL
 * toolkit proxy or new document-scrolling algorithm is introduced. */
static nsScrollbar* sVertical = 0;
static nsScrollbar* sHorizontal = 0;

NS_IMETHODIMP nsScrollbar::Create(nsIWidget* parent, const nsRect& rect,
    EVENT_CALLBACK cb, nsIDeviceContext* dc, nsIAppShell* app,
    nsIToolkit* toolkit, nsWidgetInitData* init)
{
  if(!parent) return NS_ERROR_NULL_POINTER;
  return Create((nsNativeWidget)parent->GetNativeData(NS_NATIVE_WINDOW),
                rect, cb, dc, app, toolkit, init);
}
NS_IMETHODIMP nsScrollbar::Create(nsNativeWidget parent, const nsRect& rect,
    EVENT_CALLBACK cb, nsIDeviceContext* dc, nsIAppShell* app,
    nsIToolkit* toolkit, nsWidgetInitData* init)
{
  (void)dc; (void)toolkit; (void)init;
  if(!parent || mClient) return NS_ERROR_FAILURE;
  PRBool vertical = mPositionFlag == SBS_VERT;
  if(vertical ? sVertical != 0 : sHorizontal != 0) return NS_ERROR_FAILURE;
  mParent=(HWND)parent; mBounds=rect; mCallback=cb;
  RECTL r;
  if(!WinQueryWindowRect(mParent,&r)) return NS_ERROR_FAILURE;
  LONG w=rect.width>0?rect.width:1, h=rect.height>0?rect.height:1;
  mClient=WinCreateWindow(mParent,WindowClass(),0,WindowStyle(),
      rect.x,r.yTop-rect.y-h,w,h,mParent,HWND_TOP,
      vertical?0x7101:0x7102,0,0);
  if(!mClient) return NS_ERROR_FAILURE;
  mFrame=mClient; mVisible=PR_FALSE;
  if(app){mShell=app;mShell->AddRef();}
  if(vertical) sVertical=this; else sHorizontal=this;
  return NS_OK;
}
NS_IMETHODIMP nsScrollbar::Destroy(void)
{
  if(sVertical==this) sVertical=0;
  if(sHorizontal==this) sHorizontal=0;
  return PMWidget::Destroy();
}

PRBool M7DispatchScrollbar(HWND parent, ULONG msg, MPARAM mp1, MPARAM mp2)
{
  /* Original Warpzilla nsWindow.cpp: resolve the source child by control ID. */
  HWND child=WinWindowFromID(parent,SHORT1FROMMP(mp1));
  if(child && sVertical && sVertical->Client()==child)
    return sVertical->OnScroll(msg,mp1,mp2);
  if(child && sHorizontal && sHorizontal->Client()==child)
    return sHorizontal->OnScroll(msg,mp1,mp2);
  return PR_FALSE;
}
