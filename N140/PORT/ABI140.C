#include "prtypes.h"
#include "prlong.h"
#include <stdio.h>
#include <stddef.h>
int main(void) {
    unsigned long x=0x01020304UL; PRUint64 a=LL_INIT(0x11223344,0x55667788);
    if(sizeof(void*)!=4||sizeof(unsigned long)!=4||sizeof(PRUint64)!=8||((unsigned char*)&x)[0]!=4){puts("FAIL PPC word size or endian");return 1;}
#ifdef HAVE_LONG_LONG
    puts("FAIL unexpected native 64-bit config");return 1;
#else
    if(offsetof(PRUint64,lo)!=0||offsetof(PRUint64,hi)!=4||a.lo!=0x55667788UL||a.hi!=0x11223344UL){puts("FAIL emulated 64-bit ABI");return 1;}
#endif
    puts("PASS 32-bit little-endian PPC / PRInt64 layout");return 0;
}
