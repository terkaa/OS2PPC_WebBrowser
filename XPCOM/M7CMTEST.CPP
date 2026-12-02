#include "M7CMGR.H"
#include "NSGENFAC.H"
#include "prinit.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int born=0,dead=0;
class CObj : public nsISupports {
 nsrefcnt refs;
 public: CObj(); virtual ~CObj();
 NS_IMETHOD QueryInterface(REFNSIID iid,void **out);
 NS_IMETHOD_(nsrefcnt) AddRef(void);
 NS_IMETHOD_(nsrefcnt) Release(void);
};
CObj::CObj():refs(0){++born;}
CObj::~CObj(){++dead;}
NS_IMETHODIMP CObj::QueryInterface(REFNSIID iid,void **out){
 if(!out)return NS_ERROR_NULL_POINTER;*out=0;
 if(!iid.Equals(nsISupports::GetIID()))return NS_NOINTERFACE;
 nsISupports *v=this;*out=v;AddRef();return NS_OK;
}
NS_IMETHODIMP_(nsrefcnt) CObj::AddRef(void){return ++refs;}
NS_IMETHODIMP_(nsrefcnt) CObj::Release(void){nsrefcnt n=--refs;if(!n)delete this;return n;}
static nsresult NewObj(nsISupports *outer,REFNSIID iid,void **out){
 CObj *p;nsresult rv;
 if(!out)return NS_ERROR_NULL_POINTER;*out=0;
 if(outer)return NS_ERROR_NO_AGGREGATION;
 p=new CObj;if(!p)return NS_ERROR_OUT_OF_MEMORY;
 p->AddRef();rv=p->QueryInterface(iid,out);p->Release();return rv;
}
#define CHECK(x,n) do {if(!(x)){printf("M7CM FAIL %d\n",n);return n;}}while(0)
int main(void){
 nsIComponentManager *mgr=0,*mgr2=0;
 nsIGenericFactory *gen=0;nsIFactory *factory=0,*found=0;
 nsISupports *obj=0,*bad=0;
 nsCID cid={0x21342232,0x1200,0x1300,{1,2,3,4,5,6,7,8}};
 nsCID other={0x21342233,0x1200,0x1300,{1,2,3,4,5,6,7,8}};
 nsCID got;char *name=0,*contract=0;
 PR_Init(PR_USER_THREAD,PR_PRIORITY_NORMAL,0);
 CHECK(M7_NewComponentManager(&mgr)==NS_OK && mgr,1);
 CHECK(mgr->QueryInterface(nsIComponentManager::GetIID(),(void**)&mgr2)==NS_OK && mgr2,2);
 mgr2->Release();
 CHECK(NS_NewGenericFactory(&gen,NewObj,0)==NS_OK && gen,3);
 CHECK(gen->QueryInterface(nsIFactory::GetIID(),(void**)&factory)==NS_OK && factory,4);
 CHECK(mgr->RegisterFactory(cid,"M7 Static Object","@m7/test-object;1",factory,PR_FALSE)==NS_OK,5);
 CHECK(mgr->RegisterFactory(cid,"Duplicate","@m7/test-object;1",factory,PR_FALSE)==NS_ERROR_FACTORY_EXISTS,6);
 CHECK(mgr->ProgIDToCLSID("@m7/test-object;1",&got)==NS_OK && got.Equals(cid),7);
 CHECK(mgr->CLSIDToProgID(&cid,&name,&contract)==NS_OK && name && contract,8);
 CHECK(!strcmp(name,"M7 Static Object")&&!strcmp(contract,"@m7/test-object;1"),9);
 free(name);free(contract);
 puts("M7CM register / CID / contract ID PASS");
 CHECK(mgr->FindFactory(cid,&found)==NS_OK && found,10);found->Release();
 CHECK(mgr->CreateInstance(cid,0,nsISupports::GetIID(),(void**)&obj)==NS_OK && obj,11);
 CHECK(mgr->CreateInstance("@m7/test-object;1",0,nsISupports::GetIID(),(void**)&bad)==NS_OK && bad,12);
 CHECK(born==2 && dead==0,13);
 obj->Release();bad->Release();CHECK(dead==2,14);
 puts("M7CM factory lookup / CreateInstance PASS");
 CHECK(mgr->CreateInstance(other,0,nsISupports::GetIID(),(void**)&bad)==NS_ERROR_FACTORY_NOT_REGISTERED && !bad,15);
 CHECK(mgr->RegisterFactory(other,"Second","@m7/second;1",factory,PR_FALSE)==NS_OK,16);
 CHECK(mgr->RegisterFactory(other,"Collision","@m7/test-object;1",factory,PR_TRUE)==NS_ERROR_FACTORY_EXISTS,17);
 CHECK(mgr->UnregisterFactory(cid,factory)==NS_OK,18);
 CHECK(mgr->FindFactory(cid,&found)==NS_ERROR_FACTORY_NOT_REGISTERED && !found,19);
 CHECK(mgr->CreateInstance(other,0,nsISupports::GetIID(),(void**)&obj)==NS_OK && obj,20);
 obj->Release();CHECK(dead==3,21);
 CHECK(mgr->UnregisterFactory(other,factory)==NS_OK,22);
 puts("M7CM unregister / error paths PASS");
 CHECK(mgr->RegisterComponent(cid,"X","@m7/x;1","X.DLL",PR_FALSE,PR_FALSE)==NS_ERROR_NOT_IMPLEMENTED,23);
 CHECK(mgr->AutoRegister(nsIComponentManager::NS_Startup,".")==NS_ERROR_NOT_IMPLEMENTED,24);
 factory->Release();gen->Release();mgr->Release();
 CHECK(PR_Cleanup()==PR_SUCCESS,25);
 puts("M7CM ALL TESTS PASS");return 0;
}
