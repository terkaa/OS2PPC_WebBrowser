/* OS/2 PowerPC static XPCOM bootstrap for original Mozilla M7 netlib.
 * The sequence follows M7 xpcom/build/nsXPComInit.cpp: create global service
 * manager, then component manager, and publish component manager service.
 * The static M7CMGR implementation replaces the DLL/registry manager for this
 * single executable; it stores actual nsIFactory objects and creates components.
 */
#include "NSISMGR.H"
#include "NSICMGR.H"
#include "M7CMGR.H"
#include "prinit.h"

static nsIComponentManager *gStaticComponentManager = NULL;
static NS_DEFINE_CID(kComponentManagerCID, NS_COMPONENTMANAGER_CID);
nsIServiceManager *nsServiceManager::mGlobalServiceManager = NULL;

nsresult NS_InitXPCOM(nsIServiceManager **result)
{
    nsresult rv;
    nsIServiceManager *service;
    nsIComponentManager *component;
    if (result) *result = NULL;
    if (gStaticComponentManager && nsServiceManager::mGlobalServiceManager) {
        if (result) {
            nsServiceManager::mGlobalServiceManager->AddRef();
            *result = nsServiceManager::mGlobalServiceManager;
        }
        return NS_OK;
    }
    PR_Init(PR_USER_THREAD, PR_PRIORITY_NORMAL, 0);
    service = nsServiceManager::mGlobalServiceManager;
    if (!service) {
        rv = NS_NewServiceManager(&service);
        if (NS_FAILED(rv)) return rv;
        nsServiceManager::mGlobalServiceManager = service;
    }
    component = gStaticComponentManager;
    if (!component) {
        rv = M7_NewComponentManager(&component);
        if (NS_FAILED(rv)) return rv;
        rv = service->RegisterService(kComponentManagerCID, component);
        if (NS_FAILED(rv)) {
            component->Release();
            return rv;
        }
        gStaticComponentManager = component;
    }
    if (result) {
        service->AddRef();
        *result = service;
    }
    return NS_OK;
}

NS_COM nsresult NS_GetGlobalComponentManager(nsIComponentManager **result)
{
    nsresult rv;
    if (!result) return NS_ERROR_NULL_POINTER;
    *result = NULL;
    if (!gStaticComponentManager) {
        rv = NS_InitXPCOM(NULL);
        if (NS_FAILED(rv)) return rv;
    }
    /* Original M7 accessor returns a borrowed global pointer, no AddRef. */
    *result = gStaticComponentManager;
    return NS_OK;
}
