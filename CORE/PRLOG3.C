/* Native OS/2 PowerPC NSPR diagnostic logging for the M7 bootstrap.
 * Semantics: persistent modules, initially at PR_LOG_NONE; explicit
 * PR_LogPrint messages go to a file if configured, otherwise stderr.
 * There is deliberately no per-packet logging or JS dependency.
 */
#include "prlog.h"
#include "prprf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
static PRLogModuleInfo *xk_log_modules = NULL;
static FILE *xk_log_file = NULL;
static PRBool xk_log_owns_file = PR_FALSE;
PRLogModuleInfo *PR_NewLogModule(const char *name)
{
    PRLogModuleInfo *m;
    if (!name) return NULL;
    for (m=xk_log_modules; m; m=m->next)
        if (strcmp(m->name,name)==0) return m;
    m=(PRLogModuleInfo*)malloc(sizeof(*m));
    if (!m) return NULL;
    m->name=(char*)malloc(strlen(name)+1);
    if (!m->name) { free(m);return NULL; }
    strcpy((char*)m->name,name);
    m->level=PR_LOG_NONE;
    m->next=xk_log_modules;
    xk_log_modules=m;
    return m;
}
PRBool PR_SetLogFile(const char *name)
{
    FILE *f;
    if (!name) return PR_FALSE;
    f=fopen(name,"a");
    if (!f) return PR_FALSE;
    if (xk_log_owns_file && xk_log_file) fclose(xk_log_file);
    xk_log_file=f; xk_log_owns_file=PR_TRUE;
    return PR_TRUE;
}
void PR_SetLogBuffering(PRIntn buffer_size)
{
    FILE *f=xk_log_file?xk_log_file:stderr;
    if (buffer_size<=0) setvbuf(f,NULL,_IONBF,0);
    else setvbuf(f,NULL,_IOFBF,(size_t)buffer_size);
}
void PR_LogPrint(const char *fmt, ...)
{
    va_list ap;
    char buffer[1024];
    FILE *f=xk_log_file?xk_log_file:stderr;
    size_t n;
    if (!fmt) return;
    va_start(ap,fmt);
    PR_vsnprintf(buffer,sizeof(buffer),fmt,ap);
    va_end(ap);
    fputs(buffer,f);
    n=strlen(buffer);
    if (!n || buffer[n-1]!='\n') fputc('\n',f);
}
void PR_LogFlush(void)
{
    fflush(xk_log_file?xk_log_file:stderr);
}
