#include "NSID.H"
#include "NSCOMPTR.H"
#include "NSQSORT.H"
#include "prinit.h"
#include <stdio.h>
#include <string.h>

static int destroyed=0;
class Sample: public nsISupports {
    nsrefcnt refs;
public:
    Sample();
    ~Sample();
    NS_IMETHOD QueryInterface(REFNSIID iid,void **out);
    NS_IMETHOD_(nsrefcnt) AddRef(void);
    NS_IMETHOD_(nsrefcnt) Release(void);
};

/* Keep virtual implementations out of the class definition.  HCOPPC uses
 * the first non-pure non-inline virtual function to emit Sample's vtable. */
Sample::Sample():refs(0) {}
Sample::~Sample(){++destroyed;}

NS_IMETHODIMP Sample::QueryInterface(REFNSIID iid,void **out)
{
    nsISupports *iface;
    if(!out)return NS_ERROR_INVALID_POINTER;
    *out=0;
    if(!iid.Equals(nsISupports::GetIID()))return NS_NOINTERFACE;
    iface=this;     /* implicit derived-to-base conversion, no cast */
    *out=iface;
    AddRef();
    return NS_OK;
}

NS_IMETHODIMP_(nsrefcnt) Sample::AddRef(void)
{
    return ++refs;
}

NS_IMETHODIMP_(nsrefcnt) Sample::Release(void)
{
    nsrefcnt n=--refs;
    if(!n)delete this;
    return n;
}
static int compare(const void *a,const void *b,void *arg){
    int x=*(const int*)a,y=*(const int*)b;
    (void)arg; return (x>y)-(x<y);
}
int main(){
    char text[]="{12345678-abcd-ef01-2345-6789abcdef01}";
    nsID a,b; char *encoded; int v[]={9,2,-1,2,5,0}; unsigned i;
    PR_Init(PR_USER_THREAD,PR_PRIORITY_NORMAL,0);
    if(sizeof(nsID)!=16 || !a.Parse(text))return 1;
    encoded=a.ToString();
    if(!encoded || strcmp(encoded,text) || !b.Parse(encoded) || !a.Equals(b))return 2;
    delete[] encoded;
    puts("XPCOM nsID PASS");
    {
        nsISupports *raw=new Sample;
        nsCOMPtr<nsISupports> p(raw);
        nsCOMPtr<nsISupports> q(p);
        void *result=0;
        if(!p.get() || p.get()!=q.get())return 3;
        if(p.get()->QueryInterface(a,&result)!=NS_NOINTERFACE || result)return 4;
        if(p.get()->QueryInterface(nsISupports::GetIID(),&result)!=NS_OK || !result)return 5;
        ((nsISupports*)result)->Release();
        if(destroyed)return 6;
    }
    if(destroyed!=1)return 7;
    puts("XPCOM nsISupports / nsCOMPtr PASS");
    NS_QuickSort(v,6,sizeof(v[0]),compare,0);
    for(i=1;i<6;i++)if(v[i-1]>v[i])return 8;
    puts("XPCOM NS_QuickSort PASS");
    if(PR_Cleanup()!=PR_SUCCESS)return 9;
    puts("M7XPC ALL TESTS PASS");return 0;
}
