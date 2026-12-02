/* NSS 3.15.2 RNG_SystemRNG platform adapter.
 * The original FreeBL Hash_DRBG remains the generator. The OS/2 PPC system
 * entropy source is not yet verified, so the first client requires fresh
 * secret CSPRNG bytes provisioned on a trusted host for each process.
 * Never use fixed seeds or fall back to clocks as cryptographic entropy. */
#include "SECCOMON.H"
#include "SECERR.H"
#include "SECRNG.H"
#include "prtime.h"
#include "prinrval.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SEED_LEN 4096
static unsigned char seed[SEED_LEN];
static size_t seed_pos = SEED_LEN;
static PRBool attempted = PR_FALSE;
static void wipe(void *data, size_t count)
{
    volatile unsigned char *p = (volatile unsigned char *)data;
    while (count--) *p++ = 0;
}
size_t RNG_SystemRNG(void *dest, size_t maxLen)
{
    FILE *f;
    const char *path;
    size_t bytes;
    int extra;
    if (!maxLen) return 0;
    if (!attempted) {
        attempted = PR_TRUE;
        path = getenv("M7_RNGFILE");
        if (!path || !*path) {
            path = "SEED140.BIN";
            fprintf(stderr, "140O RNG: using SEED140.BIN in working directory\n");
            fflush(stderr);
        }
        f = fopen(path, "rb");
        if (!f) {
            fprintf(stderr, "140O RNG: cannot open seed file\n");
            fflush(stderr);
            goto failed;
        }
        bytes = fread(seed, 1, sizeof seed, f);
        extra = fgetc(f);
        if (ferror(f) || bytes != sizeof seed || extra != EOF) {
            fprintf(stderr, "140O RNG: seed read failed or size is not 4096 bytes\n");
            fflush(stderr);
            fclose(f); goto failed;
        }
        if (fclose(f) != 0 || remove(path) != 0) {
            fprintf(stderr, "140O RNG: cannot close or delete seed file\n");
            fflush(stderr);
            goto failed;
        }
        fprintf(stderr, "140O RNG: fresh seed loaded and file deleted\n");
        fflush(stderr);
        seed_pos = 0;
    }
    if (maxLen > SEED_LEN - seed_pos) goto failed;
    memcpy(dest, seed + seed_pos, maxLen);
    wipe(seed + seed_pos, maxLen);
    seed_pos += maxLen;
    return maxLen;
failed:
    wipe(seed, sizeof seed);
    seed_pos = SEED_LEN;
    PORT_SetError(SEC_ERROR_NEED_RANDOM);
    return 0;
}
void RNG_SystemInfoForRNG(void)
{
    /* Supplement only; these values are never used as the initial entropy. */
    PRTime now = PR_Now();
    PRIntervalTime ticks = PR_IntervalNow();
    RNG_RandomUpdate(&now, sizeof now);
    RNG_RandomUpdate(&ticks, sizeof ticks);
}
