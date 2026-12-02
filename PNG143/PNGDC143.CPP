/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 2 -*-
 *
 * The contents of this file are subject to the Netscape Public License
 * Version 1.0 (the "NPL"); you may not use this file except in
 * compliance with the NPL.  You may obtain a copy of the NPL at
 * http:/www.mozilla.org/NPL/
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

/* -*- Mode: C; tab-width: 4 -*-
 *   nsPNGDecoder.cpp --- interface to png decoder
 */


#include "IF_S8A7D.H"
#include "PRMEMXE8.H"
#include "MERRORS.H"


#include "DLLCFD1A.H"
#include "PNGDEC.H"
#include "PNGCID.H"
#include "NSIMF3E6.H"
#include "NSIIA451.H"  /* interface class */
#include "NSIM04C5.H"   /* factory */
#include "NSCORE.H"

/*--- needed for autoregistry ---*/
#include "NSICMGR.H"
#include "NSISMGR.H"
#include "NSCOMPTR.H"


PR_BEGIN_EXTERN_C
extern int MK_OUT_OF_MEMORY;
PR_END_EXTERN_C


/*-----------class----------------*/
class PNGDecoder : public nsIImgDecoder   
{
public:
  PNGDecoder(il_container* aContainer);
  virtual ~PNGDecoder();
 
  NS_DECL_ISUPPORTS

  /* stream */
  NS_IMETHOD ImgDInit();

  NS_IMETHOD ImgDWriteReady();
  NS_IMETHOD ImgDWrite(const unsigned char *buf, int32 len);
  NS_IMETHOD ImgDComplete();
  NS_IMETHOD ImgDAbort();

  il_container *SetContainer(il_container *ic){mContainer = ic; return ic;}
  il_container *GetContainer() {return mContainer;}

  
private:
  il_container* mContainer;
};
/*-------------------------------------------------*/

PNGDecoder::PNGDecoder(il_container* aContainer)
{
  NS_INIT_REFCNT();
  mContainer = aContainer;
};


PNGDecoder::~PNGDecoder(void)
{
  NS_ASSERTION(mRefCnt == 0, "non-zero refcnt at destruction");
};


NS_IMETHODIMP 
PNGDecoder::QueryInterface(const nsIID& aIID, void** aInstPtr)
{ 
  if (NULL == aInstPtr) {
    return NS_ERROR_NULL_POINTER;
  }

NS_DEFINE_IID(kISupportsIID, NS_ISUPPORTS_IID);

  if (aIID.Equals(kPNGDecoderIID) ||  
      aIID.Equals(kImgDecoderIID) ||
      aIID.Equals(kISupportsIID)) {
	  *aInstPtr = (void*) this;
    AddRef();
    return NS_OK;
  }
  return NS_NOINTERFACE;
}

NS_IMPL_ADDREF(PNGDecoder)
NS_IMPL_RELEASE(PNGDecoder)

void M7AttachPNGContainer(nsIImgDecoder* d, il_container* ic) { ((PNGDecoder*)d)->SetContainer(ic); }

/*-----------class----------------*/
class nsPNGDecFactory : public nsIFactory 
{
public:
  NS_DECL_ISUPPORTS

  nsPNGDecFactory(const nsCID &aClass);
  virtual ~nsPNGDecFactory();

  NS_IMETHOD CreateInstance(nsISupports *aOuter,
                            REFNSIID aIID,
                            void **aResult);

  NS_IMETHOD LockFactory(PRBool aLock);
 
protected:

private:
	nsCID mClassID;
	il_container *mContainer;
};

/*-----------------------------------------*/

static nsPNGDecFactory* gPNGFactory = NULL;

NS_DEFINE_IID(kIFactoryIID, NS_IFACTORY_IID);
NS_IMPL_ADDREF(nsPNGDecFactory)
NS_IMPL_RELEASE(nsPNGDecFactory)
NS_IMETHODIMP nsPNGDecFactory::QueryInterface(REFNSIID aIID, void** aInstancePtr)
{
  if (!aInstancePtr) return NS_ERROR_NULL_POINTER;
  *aInstancePtr = NULL;
  if (!aIID.Equals(kIFactoryIID) && !aIID.Equals(nsISupports::GetIID())) return NS_NOINTERFACE;
  *aInstancePtr = (void*)this;
  AddRef();
  return NS_OK;
}


nsPNGDecFactory::nsPNGDecFactory(const nsCID &aClass)
{
	NS_INIT_REFCNT();
	mClassID = aClass;
}

nsPNGDecFactory::~nsPNGDecFactory(void)
{
	NS_ASSERTION(mRefCnt == 0, "non-zero refcnt at destruction");
}
/*--------------------*/
NS_IMETHODIMP
nsPNGDecFactory::CreateInstance(nsISupports *aOuter,
                             const nsIID &aIID,
                             void **ppv)
{
   PNGDecoder *pngdec = NULL;
   *ppv  = NULL;
   il_container* ic = NULL;

NS_DEFINE_IID(kISupportsIID, NS_ISUPPORTS_IID);

   if (aOuter && !aIID.Equals(kISupportsIID))
       return NS_NOINTERFACE;  
   ic = NULL;

   pngdec = new PNGDecoder(ic);
   if (!pngdec) return NS_ERROR_OUT_OF_MEMORY;
   nsresult res = pngdec->QueryInterface(aIID,(void**)ppv);
       //interface is other than nsISupports and pngdecoder
       
    if (NS_FAILED(res)) {
    *ppv = NULL;
    delete pngdec;
  }
  /* container is assigned by ImageLib */

  return res;
}
 
NS_METHOD
nsPNGDecFactory::LockFactory(PRBool aLock)
{
    return NS_OK;
}

extern "C" NS_EXPORT nsresult
M7GetPNGFactory(nsISupports* serviceMgr,
             const nsCID &aClass,
             const char *aClassName,
             const char *aProgID,
             nsIFactory **aFactory)
{
  if( !aClass.Equals(kPNGDecoderCID))
		return NS_ERROR_FACTORY_NOT_REGISTERED;
  if( gPNGFactory == NULL){
	  gPNGFactory = new nsPNGDecFactory(aClass);
	  if( gPNGFactory == NULL)
		return NS_ERROR_OUT_OF_MEMORY;
	  gPNGFactory->AddRef(); //for global
  }
  gPNGFactory->AddRef();   //for client
  *aFactory = gPNGFactory;
  return NS_OK;
}


/*----------------------------------------------------*/
// api functions
/*------------------------------------------------------*/
NS_IMETHODIMP
PNGDecoder::ImgDInit()
{
   if(mContainer != NULL) {
     return(il_png_init(mContainer));
  }
  else {
    return nsnull;
  }
}


NS_IMETHODIMP 
PNGDecoder::ImgDWriteReady()
{
  if(mContainer != NULL) {
    /* see ImageConsumer::OnDataAvailable(). dummy return */ 
    return 1;
  }
  return 1;
}

NS_IMETHODIMP
PNGDecoder::ImgDWrite(const unsigned char *buf, int32 len)
{
  if( mContainer != NULL ) {
     return(il_png_write(mContainer, buf,len));
  }
  return 0;
}

NS_IMETHODIMP 
PNGDecoder::ImgDComplete()
{
  if( mContainer != NULL ) {
     il_png_complete(mContainer);
  }
  return 0;
}

NS_IMETHODIMP 
PNGDecoder::ImgDAbort()
{
  if( mContainer != NULL ) {
    il_png_abort(mContainer);
  }
  return 0;
}
 

