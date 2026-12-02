/* Original Mozilla M7 nsIAppShell - OS/2 PowerPC PM implementation.
 * The message-queue lifecycle follows John Fairhurst's 1999 Warpzilla
 * implementation.  Interface comes from actual Mozilla M7 (June 1999).
 * (c) 2026 M7 PowerPC port contributors; original source attributions
 * supplied in the accompanying IBM/John Fairhurst source kit.
 */
#include "PMAPP.H"
#include "NSISUP.H"
#include "NSERROR.H"
#include "NSCORE.H"
#include "NSIAPP.H"
#include <stdio.h>
#include <string.h>

static const nsIID kAppShellIID = NS_IAPPSHELL_IID;
NS_IMPL_ISUPPORTS(nsAppShell, kAppShellIID)

nsAppShell::nsAppShell()
  : mDispatchListener(0), mHab((HAB)0), mHmq((HMQ)0),
    mCreated(PR_FALSE), mRunning(PR_FALSE)
{
    NS_INIT_REFCNT();
    memset(&mNativeEvent, 0, sizeof(mNativeEvent));
}

nsAppShell::~nsAppShell()
{
    if (mHmq) {
        WinDestroyMsgQueue(mHmq);
        mHmq = (HMQ)0;
    }
    if (mHab) {
        WinTerminate(mHab);
        mHab = (HAB)0;
    }
}

NS_IMETHODIMP nsAppShell::Create(int *argc, char **argv)
{
    (void)argc;
    (void)argv;
    if (mCreated) return NS_OK;
    /* Do not take ownership of an unrelated pre-existing PM queue. */
    mHab = WinInitialize(0);
    if (!mHab) {
        fprintf(stderr, "PMAPP: WinInitialize failed\n");
        return NS_ERROR_FAILURE;
    }
    mHmq = WinCreateMsgQueue(mHab, 0);
    if (!mHmq) {
        fprintf(stderr, "PMAPP: WinCreateMsgQueue failed\n");
        WinTerminate(mHab);
        mHab = (HAB)0;
        return NS_ERROR_FAILURE;
    }
    mCreated = PR_TRUE;
    return NS_OK;
}

nsresult nsAppShell::Run()
{
    if (!mCreated || !mHmq || mRunning) return NS_ERROR_FAILURE;
    mRunning = PR_TRUE;
    NS_ADDREF_THIS();
    while (WinGetMsg(mHab, &mNativeEvent, NULLHANDLE, 0, 0)) {
        WinDispatchMsg(mHab, &mNativeEvent);
        if (mDispatchListener) mDispatchListener->AfterDispatch();
    }
    mRunning = PR_FALSE;
    Release();
    return NS_OK;
}

NS_IMETHODIMP nsAppShell::GetNativeEvent(PRBool &aRealEvent, void *&aEvent)
{
    aRealEvent = PR_FALSE;
    aEvent = 0;
    if (!mHmq) return NS_ERROR_FAILURE;
    if (!WinGetMsg(mHab, &mNativeEvent, NULLHANDLE, 0, 0))
        return NS_ERROR_FAILURE;
    aEvent = &mNativeEvent;
    aRealEvent = PR_TRUE;
    return NS_OK;
}

NS_IMETHODIMP nsAppShell::DispatchNativeEvent(PRBool aRealEvent, void *aEvent)
{
    if (!aRealEvent || !aEvent) return NS_OK;
    WinDispatchMsg(mHab, (PQMSG)aEvent);
    if (mDispatchListener) mDispatchListener->AfterDispatch();
    return NS_OK;
}

NS_IMETHODIMP nsAppShell::SetDispatchListener(nsDispatchListener *aListener)
{
    mDispatchListener = aListener;
    return NS_OK;
}

NS_IMETHODIMP nsAppShell::Exit()
{
    if (!mHmq) return NS_ERROR_FAILURE;
    return WinPostQueueMsg(mHmq, WM_QUIT, (MPARAM)0, (MPARAM)0)
           ? NS_OK : NS_ERROR_FAILURE;
}

void *nsAppShell::GetNativeData(PRUint32 aDataType)
{
    if (aDataType == NS_NATIVE_SHELL)
        return (void *)mHmq;
    return 0;
}

NS_IMETHODIMP nsAppShell::EventIsForModalWindow(PRBool aRealEvent, void *aEvent,
                                                nsIWidget *aWidget,
                                                PRBool *aForWindow)
{
    /* Modal event restrictions are conservative at this porting stage.
     * The real HWND comparison will be enabled with M7's PM nsIWidget. */
    if (!aForWindow) return NS_ERROR_NULL_POINTER;
    *aForWindow = PR_TRUE;
    if (!aRealEvent || !aEvent || !aWidget) return NS_OK;
    /* Native-modal filtering must use M7 nsIWidget's GetNativeData().
     * Until the true M7 PM widget is built, fail closed for modal input;
     * otherwise keyboard/mouse could reach windows beneath a dialog. */
    *aForWindow = PR_FALSE;
    return NS_OK;
}
