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
 *   nsGIFDecoder.cpp --- interface to gif decoder
 */


#include "IF_S8A7D.H"
#include "PRMEMXE8.H"
#include "MERRORS.H"


#include "DLLCFD1A.H"
#include "GIF.H"
#include "GIFCID.H"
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
class GIFDecoder : public nsIImgDecoder   
{
public:
  GIFDecoder(il_container* aContainer);
  virtual ~GIFDecoder();
 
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

GIFDecoder::GIFDecoder(il_container* aContainer)
{
  NS_INIT_REFCNT();
  mContainer = aContainer;
};


GIFDecoder::~GIFDecoder(void)
{
  NS_ASSERTION(mRefCnt == 0, "non-zero refcnt at destruction");
};


NS_IMETHODIMP 
GIFDecoder::QueryInterface(const nsIID& aIID, void** aInstPtr)
{ 
  if (NULL == aInstPtr) {
    return NS_ERROR_NULL_POINTER;
  }

NS_DEFINE_IID(kISupportsIID, NS_ISUPPORTS_IID);

  if (aIID.Equals(kGIFDecoderIID) ||  
      aIID.Equals(kImgDecoderIID) ||
      aIID.Equals(kISupportsIID)) {
	  *aInstPtr = (void*) this;
    AddRef();
    return NS_OK;
  }
  return NS_NOINTERFACE;
}

NS_IMPL_ADDREF(GIFDecoder)
NS_IMPL_RELEASE(GIFDecoder)

void M7AttachGIFContainer(nsIImgDecoder* d, il_container* ic) { ((GIFDecoder*)d)->SetContainer(ic); }

/*-----------class----------------*/
class nsGIFDecFactory : public nsIFactory 
{
public:
  NS_DECL_ISUPPORTS

  nsGIFDecFactory(const nsCID &aClass);
  virtual ~nsGIFDecFactory();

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

static nsGIFDecFactory* gGIFFactory = NULL;

NS_DEFINE_IID(kIFactoryIID, NS_IFACTORY_IID);
NS_IMPL_ADDREF(nsGIFDecFactory)
NS_IMPL_RELEASE(nsGIFDecFactory)
NS_IMETHODIMP nsGIFDecFactory::QueryInterface(REFNSIID aIID, void** aInstancePtr)
{
  if (!aInstancePtr) return NS_ERROR_NULL_POINTER;
  *aInstancePtr = NULL;
  if (!aIID.Equals(kIFactoryIID) && !aIID.Equals(nsISupports::GetIID())) return NS_NOINTERFACE;
  *aInstancePtr = (void*)this;
  AddRef();
  return NS_OK;
}


nsGIFDecFactory::nsGIFDecFactory(const nsCID &aClass)
{
	NS_INIT_REFCNT();
	mClassID = aClass;
}

nsGIFDecFactory::~nsGIFDecFactory(void)
{
	NS_ASSERTION(mRefCnt == 0, "non-zero refcnt at destruction");
}
/*--------------------*/
NS_IMETHODIMP
nsGIFDecFactory::CreateInstance(nsISupports *aOuter,
                             const nsIID &aIID,
                             void **ppv)
{
   GIFDecoder *gifdec = NULL;
   *ppv  = NULL;
   il_container* ic = NULL;

NS_DEFINE_IID(kISupportsIID, NS_ISUPPORTS_IID);

   if (aOuter && !aIID.Equals(kISupportsIID))
       return NS_NOINTERFACE;  
   ic = NULL;

   gifdec = new GIFDecoder(ic);
   if (!gifdec) return NS_ERROR_OUT_OF_MEMORY;
   nsresult res = gifdec->QueryInterface(aIID,(void**)ppv);
       //interface is other than nsISupports and gifdecoder
       
    if (NS_FAILED(res)) {
    *ppv = NULL;
    delete gifdec;
  }
  /* container is assigned by ImageLib */

  return res;
}
 
NS_METHOD
nsGIFDecFactory::LockFactory(PRBool aLock)
{
    return NS_OK;
}

extern "C" NS_EXPORT nsresult
M7GetGIFFactory(nsISupports* serviceMgr,
             const nsCID &aClass,
             const char *aClassName,
             const char *aProgID,
             nsIFactory **aFactory)
{
  if( !aClass.Equals(kGIFDecoderCID))
		return NS_ERROR_FACTORY_NOT_REGISTERED;
  if( gGIFFactory == NULL){
	  gGIFFactory = new nsGIFDecFactory(aClass);
	  if( gGIFFactory == NULL)
		return NS_ERROR_OUT_OF_MEMORY;
	  gGIFFactory->AddRef(); //for global
  }
  gGIFFactory->AddRef();   //for client
  *aFactory = gGIFFactory;
  return NS_OK;
}


/*----------------------------------------------------*/
// api functions
/*------------------------------------------------------*/
NS_IMETHODIMP
GIFDecoder::ImgDInit()
{
   if(mContainer != NULL) {
     return(il_gif_init(mContainer));
  }
  else {
    return nsnull;
  }
}


NS_IMETHODIMP 
GIFDecoder::ImgDWriteReady()
{
  if(mContainer != NULL) {
    /* see ImageConsumer::OnDataAvailable(). dummy return */ 
    return 1;
  }
  return 1;
}

NS_IMETHODIMP
GIFDecoder::ImgDWrite(const unsigned char *buf, int32 len)
{
  if( mContainer != NULL ) {
     return(il_gif_write(mContainer, buf,len));
  }
  return 0;
}

NS_IMETHODIMP 
GIFDecoder::ImgDComplete()
{
  if( mContainer != NULL ) {
     il_gif_complete(mContainer);
  }
  return 0;
}

NS_IMETHODIMP 
GIFDecoder::ImgDAbort()
{
  if( mContainer != NULL ) {
    il_gif_abort(mContainer);
  }
  return 0;
}
 

