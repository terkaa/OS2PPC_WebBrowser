/* Stage 139: test harness, not an NSS implementation. */
#include <stdio.h>
#include "mpi.h"
int main(void) {
    mp_int a,b,m,r,w;
    int i, rc=1;
    mp_int *v[5];
    v[0]=&a; v[1]=&b; v[2]=&m; v[3]=&r; v[4]=&w;
    if(sizeof(mp_digit)!=4) { puts("FAIL digit width"); return 1; }
    for(i=0;i<5;i++) if(mp_init(v[i])!=MP_OKAY) goto done;
    if(mp_read_radix(&a,"123456789ABCDEF0123456789ABCDEF0",16) ||
       mp_read_radix(&b,"FEDCBA9876543210",16) ||
       mp_read_radix(&w,"121FA00AD77D7422358D29092D964322236D88FE5618CF00",16) ||
       mp_mul(&a,&b,&r) || mp_cmp(&r,&w)) { puts("FAIL multiply"); goto done; }
    puts("PASS 128x64-bit multiply");
    if(mp_set(&a,65), mp_set(&b,17), mp_set(&m,3233),
       mp_exptmod(&a,&b,&m,&r) || mp_cmp_d(&r,2790)) { puts("FAIL modular exponentiation"); goto done; }
    puts("PASS modular exponentiation");
    mp_set(&a,17); mp_set(&m,3120);
    if(mp_invmod(&a,&m,&r) || mp_cmp_d(&r,2753)) { puts("FAIL modular inverse"); goto done; }
    puts("PASS modular inverse"); rc=0;
 done: while(i>0) mp_clear(v[--i]); return rc;
}
