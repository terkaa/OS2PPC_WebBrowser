#ifndef M7CMGR_H
#define M7CMGR_H
#include "NSICMGR.H"
/* Static-registration subset of the original Mozilla M7 nsIComponentManager API.
   This is not Mozilla's original nsComponentManagerImpl. */
NS_COM nsresult M7_NewComponentManager(nsIComponentManager **out);
#endif
