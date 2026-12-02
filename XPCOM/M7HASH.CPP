/* Original Mozilla M7 nsHashtable/PLHash regression for OS/2 PowerPC. */
#include "NSHASH.H"
#include "prinit.h"
#include <stdio.h>
#include <string.h>
#define TEST(x,n) do {if(!(x)){printf("M7HASH FAIL %d\n",n);return n;}}while(0)
struct HCount { int num; long sum; };
static PRBool visit(nsHashKey *key, void *data, void *closure) {
    HCount *hc=(HCount*)closure;
    (void)key;
    ++hc->num;
    hc->sum+=(long)data;
    return PR_TRUE;
}
int main(void) {
    int i; HCount count; nsHashtable *copy;
    PR_Init(PR_USER_THREAD,PR_PRIORITY_NORMAL,0);
    nsHashtable table(16,PR_TRUE);
    for(i=1;i<=512;i++) {
        nsVoidKey k((void*)(unsigned long)i);
        TEST(table.Put(&k,(void*)(unsigned long)(i+1000))==0,1);
    }
    TEST(table.Count()==512,2);
    for(i=1;i<=512;i++) {
        nsVoidKey k((void*)(unsigned long)i);
        TEST((unsigned long)table.Get(&k)==(unsigned long)(i+1000),3);
        TEST(table.Exists(&k),4);
    }
    puts("M7HASH 512 entries / grow / lookup PASS");
    for(i=1;i<=256;i++) {
        nsVoidKey k((void*)(unsigned long)i);
        TEST((unsigned long)table.Remove(&k)==(unsigned long)(i+1000),5);
        TEST(!table.Exists(&k),6);
    }
    TEST(table.Count()==256,7);
    { nsCStringKey a("@mozilla.org/component-manager;1");
      nsCStringKey b("@mozilla.org/component-manager;1");
      nsCStringKey c("@mozilla.org/this-very-long-component-name/longer-than-sixty-four-bytes-for-testing;1");
      nsCStringKey d("@mozilla.org/this-very-long-component-name/longer-than-sixty-four-bytes-for-testing;1");
      TEST(a.Equals(&b),8);
      TEST(c.Equals(&d),9);
      TEST(c.HashValue()==d.HashValue(),10);
    }
    puts("M7HASH CString key / long string PASS");
    { nsID id={0x21342232,0x1200,0x1300,{1,2,3,4,5,6,7,8}};
      nsIDKey a(id),b(id);
      TEST(a.Equals(&b),11);
      TEST(a.HashValue()==b.HashValue(),12);
    }
    count.num=0;count.sum=0;
    table.Enumerate(visit,&count);
    TEST(count.num==256,13);
    copy=table.Clone();TEST(copy && copy->Count()==256,14);
    table.Reset();TEST(table.Count()==0,15);
    for(i=257;i<=512;i++){
       nsVoidKey k((void*)(unsigned long)i);
       TEST((unsigned long)copy->Get(&k)==(unsigned long)(i+1000),16);
    }
    delete copy;
    puts("M7HASH enumerate / clone / reset / remove PASS");
    TEST(PR_Cleanup()==PR_SUCCESS,17);
    puts("M7HASH ALL TESTS PASS");
    return 0;
}
