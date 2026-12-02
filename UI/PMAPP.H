/* Mozilla M7 / Warpzilla OS/2 PowerPC PM AppShell.
 * Implements the exact June 1999 nsIAppShell (UI/NSIAPP.H).
 * Derived from original Warpzilla 1999 PM event-loop implementation.
 * No Win32, JavaScript, XUL, or network implementation here.
 */
#ifndef M7_PMAPPSHELL_H
#define M7_PMAPPSHELL_H
#define INCL_PM
#define INCL_DOS
#include <os2.h>
#include "NSIAPP.H"

class nsAppShell : public nsIAppShell
{
public:
    nsAppShell();
    virtual ~nsAppShell();
    NS_DECL_ISUPPORTS
    HAB GetHAB() const { return mHab; } /* PM host test only */
    NS_IMETHOD Create(int *argc, char **argv);
    virtual nsresult Run();
    NS_IMETHOD Spinup() { return NS_OK; }
    NS_IMETHOD Spindown() { return NS_OK; }
    NS_IMETHOD GetNativeEvent(PRBool &aRealEvent, void *&aEvent);
    NS_IMETHOD DispatchNativeEvent(PRBool aRealEvent, void *aEvent);
    NS_IMETHOD SetDispatchListener(nsDispatchListener *aListener);
    NS_IMETHOD Exit();
    virtual void *GetNativeData(PRUint32 aDataType);
    NS_IMETHOD EventIsForModalWindow(PRBool aRealEvent, void *aEvent,
                                    nsIWidget *aWidget, PRBool *aForWindow);
private:
    nsDispatchListener *mDispatchListener;
    HAB mHab;
    HMQ mHmq;
    QMSG mNativeEvent;
    PRBool mCreated;
    PRBool mRunning;
};
#endif
