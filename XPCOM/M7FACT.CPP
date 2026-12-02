#include "NSGENFAC.H"
#include "NSCOMPTR.H"
#include "prinit.h"
#include <stdio.h>
static int born=0, dead=0, fdestroy=0;
class FactObj : public nsISupports {
    nsrefcnt refs;
public:
    FactObj();
    ~FactObj();
    NS_IMETHOD QueryInterface(REFNSIID iid,void **out);
    NS_IMETHOD_(nsrefcnt) AddRef(void);
    NS_IMETHOD_(nsrefcnt) Release(void);
};
FactObj::FactObj():refs(0){++born;}
FactObj::~FactObj(){++dead;}
NS_IMETHODIMP FactObj::QueryInterface(REFNSIID iid, void **out) {
    nsISupports *base;
    if (!out) return NS_ERROR_NULL_POINTER;
    *out=0;
    if (!iid.Equals(nsISupports::GetIID()))return NS_NOINTERFACE;
    base=this; *out=base; AddRef(); return NS_OK;
}
NS_IMETHODIMP_(nsrefcnt) FactObj::AddRef(void){return ++refs;}
NS_IMETHODIMP_(nsrefcnt) FactObj::Release(void){nsrefcnt n=--refs; if(!n)delete this;return n;}
static nsresult NewObject(nsISupports *outer, REFNSIID iid,void **out){
    FactObj *p;nsresult rv;
    if(!out)return NS_ERROR_NULL_POINTER;
    *out=0;
    if(outer)return NS_ERROR_NO_AGGREGATION;
    p=new FactObj; if(!p)return NS_ERROR_OUT_OF_MEMORY;
    p->AddRef(); rv=p->QueryInterface(iid,out);p->Release(); return rv;
}
static nsresult FactoryGone(void){++fdestroy;return NS_OK;}
int main(void){
    nsIGenericFactory *generic=0;
    nsIFactory *factory=0;
    nsISupports *instance=0;
    nsISupports *bad=0;
    nsID absent={0xdeadbeef,0,0,{0,0,0,0,0,0,0,0}};
    PR_Init(PR_USER_THREAD,PR_PRIORITY_NORMAL,0);
    if(NS_NewGenericFactory(&generic,NewObject,FactoryGone)!=NS_OK || !generic) return 1;
    if(generic->QueryInterface(nsIFactory::GetIID(),(void**)&factory)!=NS_OK || !factory)return 2;
    puts("XPCOM generic factory QI PASS");
    if(factory->CreateInstance(0,nsISupports::GetIID(),(void**)&instance)!=NS_OK || !instance)return 3;
    if(born!=1 || dead!=0) return 4;
    if(factory->CreateInstance(instance,nsISupports::GetIID(),(void**)&bad)!=NS_ERROR_NO_AGGREGATION || bad)return 5;
    if(factory->CreateInstance(0,absent,(void**)&bad)!=NS_NOINTERFACE || bad || born!=2 || dead!=1)return 6;
    puts("XPCOM CreateInstance and errors PASS");
    instance->Release();
    if(dead!=2)return 7;
    factory->Release(); generic->Release();
    if(fdestroy!=1)return 8;
    puts("XPCOM reference counting / factory destructor PASS");
    if(PR_Cleanup()!=PR_SUCCESS)return 9;
    puts("M7FACT ALL TESTS PASS");return 0;
}
