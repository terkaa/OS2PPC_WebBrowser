/* M7 PowerPC static component registry: native original nsIComponentManager
   interface, using original nsIFactory. No DLL/registry persistence yet. */
#include "M7CMGR.H"
#include "prlock.h"
#include <string.h>
#include <stdlib.h>

const nsIID& nsIComponentManager::GetIID() {
    static nsIID iid = NS_ICOMPONENTMANAGER_IID;
    return iid;
}
static char *m7copy(const char *s) {
    unsigned long n; char *p;
    if (!s) return 0;
    n = (unsigned long)strlen(s)+1UL;
    p=(char*)malloc(n);
    if(p) memcpy(p,s,n);
    return p;
}
class M7ComponentManager : public nsIComponentManager {
    struct Entry {
        nsCID cid;
        char *name;
        char *contract;
        nsIFactory *factory;
    };
    enum { MAX_ENTRY = 64 };
    Entry entries[MAX_ENTRY];
    unsigned int count;
    nsrefcnt refs;
    PRLock *lock;
    int findCID(const nsCID &cid) const;
    int findContract(const char *contract) const;
public:
    M7ComponentManager();
    virtual ~M7ComponentManager();
    PRBool Ready() const;
    NS_IMETHOD QueryInterface(REFNSIID iid, void **out);
    NS_IMETHOD_(nsrefcnt) AddRef(void);
    NS_IMETHOD_(nsrefcnt) Release(void);
    NS_IMETHOD FindFactory(const nsCID &cid, nsIFactory **out);
    NS_IMETHOD ProgIDToCLSID(const char *contract, nsCID *out);
    NS_IMETHOD CLSIDToProgID(nsCID *cid, char **name, char **contract);
    NS_IMETHOD CreateInstance(const nsCID &cid, nsISupports *outer, const nsIID &iid, void **out);
    NS_IMETHOD CreateInstance(const char *contract, nsISupports *outer, const nsIID &iid, void **out);
    NS_IMETHOD RegisterFactory(const nsCID &cid, const char *name, const char *contract, nsIFactory *factory, PRBool replace);
    NS_IMETHOD RegisterComponent(const nsCID &cid, const char *name, const char *contract, const char *library, PRBool replace, PRBool persist);
    NS_IMETHOD UnregisterFactory(const nsCID &cid, nsIFactory *factory);
    NS_IMETHOD UnregisterComponent(const nsCID &cid, const char *library);
    NS_IMETHOD FreeLibraries(void);
    NS_IMETHOD AutoRegister(RegistrationTime when, const char *directory);
    NS_IMETHOD AutoRegisterComponent(RegistrationTime when, const char *fullname);
};
M7ComponentManager::M7ComponentManager():count(0),refs(0),lock(PR_NewLock()) {
    unsigned int i;
    for(i=0;i<MAX_ENTRY;i++) { entries[i].name=0;entries[i].contract=0;entries[i].factory=0; }
}
M7ComponentManager::~M7ComponentManager() {
    unsigned int i;
    /* The manager is destroyed after its callers have released all references. */
    for(i=0;i<count;i++) {
        entries[i].factory->Release();
        free(entries[i].name);free(entries[i].contract);
    }
    if(lock) PR_DestroyLock(lock);
}
PRBool M7ComponentManager::Ready() const { return lock ? PR_TRUE : PR_FALSE; }
int M7ComponentManager::findCID(const nsCID &cid) const {
    unsigned int i;for(i=0;i<count;i++)if(entries[i].cid.Equals(cid))return (int)i;
    return -1;
}
int M7ComponentManager::findContract(const char *contract) const {
    unsigned int i;if(!contract)return -1;
    for(i=0;i<count;i++)if(entries[i].contract && !strcmp(entries[i].contract,contract))return (int)i;
    return -1;
}
NS_IMETHODIMP M7ComponentManager::QueryInterface(REFNSIID iid,void **out) {
    if(!out)return NS_ERROR_NULL_POINTER;
    *out=0;
    if(iid.Equals(nsISupports::GetIID()) || iid.Equals(nsIComponentManager::GetIID())) {
        nsIComponentManager *p=this;*out=p;AddRef();return NS_OK;
    }
    return NS_NOINTERFACE;
}
NS_IMETHODIMP_(nsrefcnt) M7ComponentManager::AddRef(void) {return ++refs;}
NS_IMETHODIMP_(nsrefcnt) M7ComponentManager::Release(void) {
    nsrefcnt n=--refs;if(!n)delete this;return n;
}
NS_IMETHODIMP M7ComponentManager::FindFactory(const nsCID &cid,nsIFactory **out) {
    int i;if(!out)return NS_ERROR_NULL_POINTER;*out=0;
    PR_Lock(lock);i=findCID(cid);
    if(i>=0){*out=entries[i].factory;(*out)->AddRef();}
    PR_Unlock(lock);
    return i>=0?NS_OK:NS_ERROR_FACTORY_NOT_REGISTERED;
}
NS_IMETHODIMP M7ComponentManager::ProgIDToCLSID(const char *contract,nsCID *out) {
    int i;if(!out || !contract)return NS_ERROR_NULL_POINTER;
    PR_Lock(lock);i=findContract(contract);if(i>=0)*out=entries[i].cid;PR_Unlock(lock);
    return i>=0?NS_OK:NS_ERROR_FACTORY_NOT_REGISTERED;
}
NS_IMETHODIMP M7ComponentManager::CLSIDToProgID(nsCID *cid,char **name,char **contract) {
    int i;char *n=0,*c=0;
    if(!cid || !name || !contract)return NS_ERROR_NULL_POINTER;
    *name=0;*contract=0;
    PR_Lock(lock);i=findCID(*cid);
    if(i>=0) {
        n=m7copy(entries[i].name);c=m7copy(entries[i].contract);
        if((entries[i].name && !n)||(entries[i].contract && !c))i=-2;
    }
    PR_Unlock(lock);
    if(i==-2){free(n);free(c);return NS_ERROR_OUT_OF_MEMORY;}
    if(i<0)return NS_ERROR_FACTORY_NOT_REGISTERED;
    *name=n;*contract=c;return NS_OK;
}
NS_IMETHODIMP M7ComponentManager::CreateInstance(const nsCID &cid,nsISupports *outer,const nsIID &iid,void **out) {
    nsIFactory *factory=0;nsresult rv;
    if(!out)return NS_ERROR_NULL_POINTER;*out=0;
    rv=FindFactory(cid,&factory);if(rv!=NS_OK)return rv;
    /* Never hold registry mutex while calling application code. */
    rv=factory->CreateInstance(outer,iid,out);factory->Release();return rv;
}
NS_IMETHODIMP M7ComponentManager::CreateInstance(const char *contract,nsISupports *outer,const nsIID &iid,void **out) {
    nsCID cid;nsresult rv;
    if(!out)return NS_ERROR_NULL_POINTER;*out=0;
    rv=ProgIDToCLSID(contract,&cid);if(rv!=NS_OK)return rv;
    return CreateInstance(cid,outer,iid,out);
}
NS_IMETHODIMP M7ComponentManager::RegisterFactory(const nsCID &cid,const char *name,const char *contract,nsIFactory *factory,PRBool replace) {
    int i,j;char *n=0,*c=0;nsIFactory *old=0;
    if(!factory)return NS_ERROR_NULL_POINTER;
    n=m7copy(name);c=m7copy(contract);
    if((name && !n)||(contract && !c)){free(n);free(c);return NS_ERROR_OUT_OF_MEMORY;}
    PR_Lock(lock);i=findCID(cid);j=findContract(contract);
    if((i>=0&&!replace)||(j>=0&&j!=i)){
        PR_Unlock(lock);free(n);free(c);return NS_ERROR_FACTORY_EXISTS;
    }
    if(i<0 && count>=MAX_ENTRY){PR_Unlock(lock);free(n);free(c);return NS_ERROR_OUT_OF_MEMORY;}
    if(i<0)i=(int)count++;
    old=entries[i].factory;
    entries[i].cid=cid;entries[i].factory=factory;
    factory->AddRef();
    {char *prev=entries[i].name;entries[i].name=n;n=prev;}
    {char *prev=entries[i].contract;entries[i].contract=c;c=prev;}
    PR_Unlock(lock);
    /* Release prior factory after unlocking: destructors can invoke the manager. */
    if(old)old->Release();free(n);free(c);
    return NS_OK;
}
NS_IMETHODIMP M7ComponentManager::UnregisterFactory(const nsCID &cid,nsIFactory *factory) {
    int i;nsIFactory *old;char *n,*c;
    if(!factory)return NS_ERROR_NULL_POINTER;
    PR_Lock(lock);i=findCID(cid);
    if(i<0 || entries[i].factory!=factory){PR_Unlock(lock);return NS_ERROR_FACTORY_NOT_REGISTERED;}
    old=entries[i].factory;n=entries[i].name;c=entries[i].contract;
    entries[i]=entries[--count];
    entries[count].factory=0;entries[count].name=0;entries[count].contract=0;
    PR_Unlock(lock);
    old->Release();free(n);free(c);return NS_OK;
}
NS_IMETHODIMP M7ComponentManager::RegisterComponent(const nsCID &,const char *,const char *,const char *,PRBool,PRBool){return NS_ERROR_NOT_IMPLEMENTED;}
NS_IMETHODIMP M7ComponentManager::UnregisterComponent(const nsCID &,const char *){return NS_ERROR_NOT_IMPLEMENTED;}
NS_IMETHODIMP M7ComponentManager::FreeLibraries(void){return NS_OK;}
NS_IMETHODIMP M7ComponentManager::AutoRegister(RegistrationTime,const char *){return NS_ERROR_NOT_IMPLEMENTED;}
NS_IMETHODIMP M7ComponentManager::AutoRegisterComponent(RegistrationTime,const char *){return NS_ERROR_NOT_IMPLEMENTED;}
nsresult M7_NewComponentManager(nsIComponentManager **out) {
    M7ComponentManager *p;
    if(!out)return NS_ERROR_NULL_POINTER;*out=0;
    p=new M7ComponentManager;
    if(!p)return NS_ERROR_OUT_OF_MEMORY;
    if(!p->Ready()){delete p;return NS_ERROR_OUT_OF_MEMORY;}
    p->AddRef();*out=p;return NS_OK;
}
