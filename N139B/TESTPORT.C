#include "SECPORT.H"
static int lastError;
void *PORT_Alloc(size_t n) { return malloc(n ? n : 1); }
void *PORT_ZAlloc(size_t n) { return calloc(1,n ? n : 1); }
void PORT_Free(void *p) { free(p); }
void PORT_SetError(int e) { lastError=e; }
int PORT_GetError(void) { return lastError; }
/*
 * Perform a constant-time compare of two memory regions. The return value is
 * 0 if the memory regions are equal and non-zero otherwise.
 */
int
NSS_SecureMemcmp(const void *ia, const void *ib, size_t n)
{
    const unsigned char *a = (const unsigned char*) ia;
    const unsigned char *b = (const unsigned char*) ib;
    size_t i;
    unsigned char r = 0;

    for (i = 0; i < n; ++i) {
        r |= *a++ ^ *b++;
    }

    return r;
}
