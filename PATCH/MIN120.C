/* OS/2 PowerPC compatibility for prebuilt Mozilla M7 objects.
 * M7 xp_core.h defined MIN(a,b) as a call to min(a,b) on XP_OS2;
 * this function provides the actual minimum operation for old objects.
 * Recompiled objects use the corrected inline macro in XP_CORE.H.
 */
int min(int a, int b)
{
    return (a < b) ? a : b;
}
