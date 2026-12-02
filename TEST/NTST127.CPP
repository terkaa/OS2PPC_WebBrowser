/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 *
 * The contents of this file are subject to the Netscape Public License
 * Version 1.0 (the "NPL"); you may not use this file except in
 * compliance with the NPL.  You may obtain a copy of the NPL at
 * http://www.mozilla.org/NPL/
 *
 * Software distributed under the NPL is distributed on an "AS IS" basis,
 * WITHOUT WARRANTY OF ANY KIND, either express or implied. See the NPL
 * for the specific language governing rights and limitations under the
 * NPL.
 *
 * The Initial Developer of this code under the NPL is Netscape
 * Communications Corporation.  Portions created by Netscape are
 * Copyright (C) 1998 Netscape Communications Corporation.  All Rights
 * Reserved.
 */

#include <stdio.h>
#include <assert.h>

#ifdef XK_OS2PPC
#define INCL_DOSFILEMGR
#include <os2.h>
#endif


#if defined(XP_PC) && !defined(XP_OS2)
#include <windows.h>
#endif

#include "plstr.h"
#include "plevent.h"

#include "NSISLIS.H"
#include "NSIINPT.H"
#include "NSIURL.H"
#include "NSINET.H"
#include "NSICMGR.H"
#include "NSISMGR.H"
#include "NSEVQS.H"
#include "NSSTRING.H"
#include "NSIGFACT.H"
#include "NSEVIMP.H"
#include "NSEVSVC.H"


int urlLoaded;
PRBool bTraceEnabled;
PRBool bLoadAsync;

#include "NSIPOST.H"
#include "NSINET.H"

#ifdef XP_PC
#define NETLIB_DLL "netlib.dll"
#define XPCOM_DLL  "xpcom32.dll"
#else
#ifdef XP_MAC
#include "nsMacRepository.h"
#else
#define NETLIB_DLL "libnetlib"MOZ_DLL_SUFFIX
#define XPCOM_DLL  "libxpcom"MOZ_DLL_SUFFIX
#endif
#endif

// Define CIDs...
static NS_DEFINE_IID(kNetServiceCID, NS_NETSERVICE_CID);
static NS_DEFINE_IID(kEventQueueServiceCID, NS_EVENTQUEUESERVICE_CID);
static NS_DEFINE_IID(kEventQueueCID, NS_EVENTQUEUE_CID);

// Define IIDs...
static NS_DEFINE_IID(kIEventQueueServiceIID, NS_IEVENTQUEUESERVICE_IID);
NS_DEFINE_IID(kIPostToServerIID, NS_IPOSTTOSERVER_IID);


/* XXX: Don't include net.h... */
extern "C" {
extern void NET_ToggleTrace();
};

class TestConsumer : public nsIStreamListener
{

public:
    NS_DECL_ISUPPORTS
    
    TestConsumer();
    virtual ~TestConsumer();

    NS_IMETHOD GetBindInfo(nsIURL* aURL, nsStreamBindingInfo* info);
    NS_IMETHOD OnProgress(nsIURL* aURL, PRUint32 Progress, PRUint32 ProgressMax);
    NS_IMETHOD OnStatus(nsIURL* aURL, const PRUnichar* aMsg);
    NS_IMETHOD OnStartBinding(nsIURL* aURL, const char *aContentType);
    NS_IMETHOD OnDataAvailable(nsIURL* aURL, nsIInputStream *pIStream, PRUint32 length);
    NS_IMETHOD OnStopBinding(nsIURL* aURL, nsresult status, const PRUnichar* aMsg);
};


TestConsumer::TestConsumer()
{
    NS_INIT_REFCNT();
}


NS_DEFINE_IID(kIStreamListenerIID, NS_ISTREAMLISTENER_IID);
NS_IMPL_ISUPPORTS(TestConsumer,kIStreamListenerIID);


TestConsumer::~TestConsumer()
{
    if (bTraceEnabled) {
        printf("\n+++ TestConsumer is being deleted...\n");
    }
}


NS_IMETHODIMP TestConsumer::GetBindInfo(nsIURL* aURL, nsStreamBindingInfo* info)
{
    if (bTraceEnabled) {
        printf("\n+++ TestConsumer::GetBindInfo: URL: %p\n", aURL);
    }

    return 0;
}

NS_IMETHODIMP TestConsumer::OnProgress(nsIURL* aURL, PRUint32 Progress, 
                                       PRUint32 ProgressMax)
{
    if (bTraceEnabled) {
        printf("\n+++ TestConsumer::OnProgress: URL: %p - %d of total %d\n", aURL, Progress, ProgressMax);
    }

    return 0;
}

NS_IMETHODIMP TestConsumer::OnStatus(nsIURL* aURL, const PRUnichar* aMsg)
{
    if (bTraceEnabled) {
        printf("\n+++ TestConsumer::OnStatus: ");
        nsAutoString str(aMsg);
        char* c = str.ToNewCString();
        fputs(c, stdout);
        delete[] c;
        fputs("\n", stdout);
    }

    return 0;
}

NS_IMETHODIMP TestConsumer::OnStartBinding(nsIURL* aURL, const char *aContentType)
{
    if (bTraceEnabled) {
        printf("\n+++ TestConsumer::OnStartBinding: URL: %p, Content type: %s\n", aURL, aContentType);
    }

    return 0;
}


NS_IMETHODIMP TestConsumer::OnDataAvailable(nsIURL* aURL, nsIInputStream *pIStream, PRUint32 length) 
{
    PRUint32 len;

    if (bTraceEnabled) {
        printf("\n+++ TestConsumer::OnDataAvailable: URL: %p, %d bytes available...\n", aURL, length);
    }

    do {
        nsresult err;
        char buffer[80];
        PRUint32 i;

        err = pIStream->Read(buffer, 80, &len);
        if (err == NS_OK) {
            for (i=0; i<len; i++) {
                putchar(buffer[i]);
            }
        }
    } while (len > 0);

    return 0;
}


NS_IMETHODIMP TestConsumer::OnStopBinding(nsIURL* aURL, nsresult status, const PRUnichar* aMsg)
{
    if (bTraceEnabled) {
        printf("\n+++ TestConsumer::OnStopBinding... URL: %p status: %d\n", aURL, status);
    }

    if (NS_FAILED(status)) {
      const char* url;
      aURL->GetSpec(&url);

      printf("Unable to load URL %s\n", url);
    }
    /* The document has been loaded, so drop out of the message pump... */
    urlLoaded = 1;
    return 0;
}


/* Keep HTTP body bytes untouched. The OS/2 C stdout text mode alters
 * binary bytes, including gzip data, so use the OS/2 file API directly.
 */
static int WriteResponseBody(const char *buf, PRUint32 size)
{
#ifdef XK_OS2PPC
    while (size != 0) {
        ULONG written = 0;
        APIRET rc = DosWrite((HFILE)1, (PVOID)buf, (ULONG)size, &written);
        if (rc != 0 || written == 0)
            return -1;
        buf += written;
        size -= written;
    }
    return 0;
#else
    return fwrite(buf, 1, size, stdout) == size ? 0 : -1;
#endif
}

nsresult ReadStreamSynchronously(nsIInputStream* aIn)
{
    nsresult rv;
    char buffer[1024];
    PRUint32 total = 0;

    if (nsnull == aIn) return NS_ERROR_NULL_POINTER;
    for (;;) {
        PRUint32 len = 0;
        rv = aIn->Read(buffer, sizeof(buffer), &len);
        if (len != 0) {
            if (WriteResponseBody(buffer, len) != 0) {
                fprintf(stderr, "M7: cannot write response body to stdout\n");
                return NS_ERROR_FAILURE;
            }
            total += len;
        }
        /* M7's NS_BASE_STREAM_EOF is normal completion, not a failed read.
         * Write any final bytes before testing it. */
        if (rv == NS_BASE_STREAM_EOF) {
            fprintf(stderr, "M7: received %lu response bytes (EOF)\n",
                    (unsigned long)total);
            return NS_OK;
        }
        if (NS_FAILED(rv)) {
            fprintf(stderr, "M7: stream read failed (%ld) after %lu bytes\n",
                    (long)rv, (unsigned long)total);
            return rv;
        }
        if (len == 0) {
            fprintf(stderr, "M7: received %lu response bytes\n",
                    (unsigned long)total);
            return NS_OK;
        }
    }
}


int main(int argc, char **argv)
{
    nsAutoString url_address;
    char buf[256];
    nsIStreamListener *pConsumer;
    nsIEventQueueService* pEventQService;
    nsIURL *pURL;
    nsresult result;
    int i;

    if (argc < 2) {
        printf("test: [-trace] [-sync] <URL>\n");
        return 0;
    }

    fprintf(stderr, "M7DBG 01: entering XPCOM startup\n"); fflush(stderr);
    /* Use M7's existing component-manager interface. */
    nsIComponentManager *pCompMgr = nsnull;
    fprintf(stderr, "M7DBG 02: NS_GetGlobalComponentManager call\n"); fflush(stderr);
    result = NS_GetGlobalComponentManager(&pCompMgr);
    fprintf(stderr, "M7DBG 03: NS_GetGlobalComponentManager rc=%08lx\n", (unsigned long)result); fflush(stderr);
    if (NS_FAILED(result) || pCompMgr == nsnull) {
        fprintf(stderr, "Cannot obtain XPCOM component manager\n");
        return 1;
    }
    /* The original M7 DLL registration requires a loader/registry, absent
     * in this static OS/2 PowerPC executable. Register genuine M7 factories.
     */
    {
        nsIGenericFactory *factory = nsnull;
        nsIFactory *netFactory = nsnull;
        fprintf(stderr, "M7DBG 04: creating event queue factory\n"); fflush(stderr);
        result = NS_NewGenericFactory(&factory, nsEventQueueImpl::Create);
        fprintf(stderr, "M7DBG 05: event queue factory rc=%08lx\n", (unsigned long)result); fflush(stderr);
        if (NS_SUCCEEDED(result)) {
            fprintf(stderr, "M7DBG 06: registering event queue factory\n"); fflush(stderr);
            result = pCompMgr->RegisterFactory(kEventQueueCID,
                         "M7 Event Queue", NULL, factory, PR_TRUE);
            factory->Release();
        }
        if (NS_SUCCEEDED(result)) {
            factory = nsnull;
            fprintf(stderr, "M7DBG 07: creating event queue service factory\n"); fflush(stderr);
            result = NS_NewGenericFactory(&factory, nsEventQueueServiceImpl::Create);
            fprintf(stderr, "M7DBG 08: event queue service factory rc=%08lx\n", (unsigned long)result); fflush(stderr);
            if (NS_SUCCEEDED(result)) {
                fprintf(stderr, "M7DBG 09: registering event queue service factory\n"); fflush(stderr);
                result = pCompMgr->RegisterFactory(kEventQueueServiceCID,
                         "M7 Event Queue Service", NULL, factory, PR_TRUE);
                factory->Release();
            }
        }
        if (NS_SUCCEEDED(result)) {
            fprintf(stderr, "M7DBG 10: NSGetFactory network\n"); fflush(stderr);
            result = NSGetFactory(NULL, kNetServiceCID, NULL, NULL, &netFactory);
            fprintf(stderr, "M7DBG 11: NSGetFactory rc=%08lx\n", (unsigned long)result); fflush(stderr);
            if (NS_SUCCEEDED(result)) {
                fprintf(stderr, "M7DBG 12: registering network factory\n"); fflush(stderr);
                result = pCompMgr->RegisterFactory(kNetServiceCID,
                         "M7 Network Service", NULL, netFactory, PR_TRUE);
                netFactory->Release();
            }
        }
    }
    /* Borrowed global manager: no Release here. */
    if (NS_FAILED(result)) {
        fprintf(stderr, "Cannot register M7 network components\n");
        return 1;
    }

    // Create the Event Queue for this thread...
    fprintf(stderr, "M7DBG 13: factories registered, obtaining event queue service\n"); fflush(stderr);
    pEventQService = nsnull;
    result = nsServiceManager::GetService(kEventQueueServiceCID,
                                          kIEventQueueServiceIID,
                                          (nsISupports **)&pEventQService);
    fprintf(stderr, "M7DBG 14: GetService rc=%08lx\n", (unsigned long)result); fflush(stderr);
    if (NS_SUCCEEDED(result)) {
      // XXX: What if this fails?
      fprintf(stderr, "M7DBG 15: CreateThreadEventQueue call\n"); fflush(stderr);
      result = pEventQService->CreateThreadEventQueue();
      fprintf(stderr, "M7DBG 16: CreateThreadEventQueue rc=%08lx\n", (unsigned long)result); fflush(stderr);
    }

    bTraceEnabled = PR_FALSE;
#ifdef XP_OS2
    bLoadAsync    = PR_FALSE; /* No PM event pump; stream HTML to stdout. */
#else
    bLoadAsync    = PR_TRUE;
#endif

    fprintf(stderr, "M7DBG 17: startup complete; processing command arguments\n"); fflush(stderr);
    for (i=1; i < argc; i++) {
        // Turn on netlib tracing...
        if (PL_strcasecmp(argv[i], "-trace") == 0) {
            NET_ToggleTrace();
            bTraceEnabled = PR_TRUE;
            continue;
        } 
        // Turn on synchronous URL loading...
        if (PL_strcasecmp(argv[i], "-sync") == 0) {
            fprintf(stderr, "M7DBG 18: -sync parsed\n"); fflush(stderr);
            bLoadAsync = PR_FALSE;
            continue;
        }

        /* This port deliberately has no TLS, PAC, JS or browser protocols.
         * Never send an HTTPS request through an unencrypted socket. */
        if (PL_strncasecmp(argv[i], "http://", 7) != 0) {
            fprintf(stderr, "M7: only plain HTTP URLs are supported: %s\n", argv[i]);
            return 2;
        }
        urlLoaded = 0;

        url_address = argv[i];
        if (bTraceEnabled) {
            url_address.ToCString(buf, 256);
            printf("+++ loading URL: %s...\n", buf);
        }

        pConsumer = new TestConsumer;
        pConsumer->AddRef();
        
        // Create the URL object...
        pURL = NULL;
        result = NS_NewURL(&pURL, url_address);
        if (NS_OK != result) {
            if (bTraceEnabled) {
                printf("NS_NewURL() failed...\n");
            }
            return 1;
        }

#if 0
        nsIPostToServer *pPoster;
        result = pURL->QueryInterface(kIPostToServerIID, (void**)&pPoster);
        if (result == NS_OK) {
            pPoster->SendFile("foo.txt");
        }
        NS_IF_RELEASE(pPoster);
#endif
        
        // Start the URL load...
        if (PR_TRUE == bLoadAsync) {
            result = NS_OpenURL(pURL, pConsumer);

            /* If the open failed, then do not drop into the message loop... */
            if (NS_OK != result) {
                const char* url;
                pURL->GetSpec(&url);

                printf("Unable to load URL %s\n", url);
                urlLoaded = 1;
            }
        } 
        // Load the URL synchronously...
        else {
            nsIInputStream *in = nsnull;

            result = NS_OpenURL(pURL, &in);
            if (NS_FAILED(result) || in == nsnull) {
                fprintf(stderr, "M7: HTTP open failed (%ld)\n", (long)result);
                NS_IF_RELEASE(in);
                pURL->Release();
                return 1;
            }
            result = ReadStreamSynchronously(in);
            NS_IF_RELEASE(in);
            if (NS_FAILED(result)) {
                pURL->Release();
                return 1;
            }
            urlLoaded = 1;
        }
        
        
        // Enter the message pump to allow the URL load to proceed.
        while ( !urlLoaded ) {
#if defined(XP_PC) && !defined(XP_OS2)
            MSG msg;

            if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
#endif
        }
        
        pURL->Release();
    }
    
    fprintf(stderr, "M7DBG 19: cleanup event queue\n"); fflush(stderr);
    if (nsnull != pEventQService) {
        pEventQService->DestroyThreadEventQueue();
        nsServiceManager::ReleaseService(kEventQueueServiceCID, pEventQService);
    }
    fprintf(stderr, "M7DBG 20: clean return\n"); fflush(stderr);
    return 0;
}
