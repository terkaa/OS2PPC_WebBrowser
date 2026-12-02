/* Local adapters for the existing M7 two-word NSPR ABI. */
#ifndef M7LL140_H
#define M7LL140_H
#include "prlong.h"
#include "prtime.h"
static PRInt64 m7_u64(PRUint32 a) { PRInt64 r; LL_UI2L(r,a); return r; }
static PRTime m7_tadd_seconds(PRTime a, PRUint32 sec) {
    PRInt64 b, m; LL_UI2L(b,sec); LL_UI2L(m,1000000U);
    LL_MUL(b,b,m); LL_ADD(a,a,b); return a;
}
static PRBool m7_telapsed(PRTime a, PRTime b, PRTime interval) {
    PRTime d; LL_SUB(d,a,b); return LL_CMP(d,>,interval) || LL_CMP(a,<,b);
}
static PRUint32 m7_low32(PRInt64 a) { PRUint32 r; LL_L2UI(r,a); return r; }
static PRBool m7_hasbit(PRInt64 a, PRUint32 mask) {
    return (m7_low32(a) & mask) != 0;
}
static PRInt64 m7_setbit(PRInt64 a, PRUint32 mask) {
    PRInt64 b; LL_UI2L(b,mask); LL_OR(a,a,b); return a;
}
static PRInt64 m7_clearbit(PRInt64 a, PRUint32 mask) {
    PRInt64 b; LL_UI2L(b,mask); LL_NOT(b,b); LL_AND(a,a,b); return a;
}
#endif
