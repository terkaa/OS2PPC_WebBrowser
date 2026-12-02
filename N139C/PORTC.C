/* Test-only utility adapter. */
#include "SECPORT.H"
void PORT_ZFree(void *p, size_t n) {
    volatile unsigned char *q = (volatile unsigned char *)p;
    if (p) { while(n--) *q++ = 0; PORT_Free(p); }
}
