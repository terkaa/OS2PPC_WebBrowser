/* Test harness for original Mozilla NSPR PLArena and XPCOM nsArena. */
#include "NSIARENA.H"
#define PL_ARENA_CONST_ALIGN_MASK 7
#include "PLARENA.H"
#include "prinit.h"
#include <stdio.h>
#include <string.h>
#define CHECK(c,n) do {if(!(c)){printf("M7ARE FAIL %d\n",n);return n;}} while(0)
int main(void){
 nsIArena *a=0; int i; unsigned char *p;
 PR_Init(PR_USER_THREAD,PR_PRIORITY_NORMAL,0);
 CHECK(NS_NewHeapArena(&a,128)==NS_OK && a,1);
 for(i=0;i<256;i++){
   p=(unsigned char*)a->Alloc(1+(i%67));
   CHECK(p!=0,2);
   p[0]=(unsigned char)i;
 }
 a->Release();
 puts("M7ARE original XPCOM nsArena PASS");
 PLArenaPool pool;
 PL_INIT_ARENA_POOL(&pool,"M7",256);
 for(i=0;i<256;i++){
   void *b;
   PL_ARENA_ALLOCATE(b,&pool,32);
   CHECK(b!=0,3);
   memset(b,0x3c,32);
 }
 PL_FinishArenaPool(&pool);
 puts("M7ARE original NSPR PLArena PASS");
 CHECK(PR_Cleanup()==PR_SUCCESS,4);
 puts("M7ARE ALL TESTS PASS");return 0;
}
