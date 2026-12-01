/* NSPR 3.1 file and directory interfaces for OS/2 PowerPC / MetaWare.
 * Reuses M7's PRFileDesc cache and PRIOMethods dispatch, maps native file
 * descriptors to C runtime file I/O and OS/2 DosFindFirst/Next/Close.
 * Native socket methods remain with the existing XKernel-backed NSPR.
 */
#include "primpl.h"
#include "prsystem.h"
#include <sys/stat.h>
#include <fcntl.h>
#include <io.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#ifndef O_BINARY
#define O_BINARY 0
#endif
static PRIOMethods xk_fmethods;
static PRBool xk_fmethods_ready=PR_FALSE;
static PRStatus xk_file_close(PRFileDesc *fd)
{
    int r;
    if(!fd)return PR_FAILURE;
    r=close(fd->secret->md.osfd);
    fd->secret->state=_PR_FILEDESC_CLOSED;
    PR_FreeFileDesc(fd);
    if(r<0){PR_SetError(PR_UNKNOWN_ERROR,errno);return PR_FAILURE;}
    return PR_SUCCESS;
}
static PRInt32 xk_file_read(PRFileDesc *fd,void *buf,PRInt32 n)
{
    int r=read(fd->secret->md.osfd,buf,(unsigned int)n);
    if(r<0)PR_SetError(PR_UNKNOWN_ERROR,errno);
    return (PRInt32)r;
}
static PRInt32 xk_file_write(PRFileDesc *fd,const void *buf,PRInt32 n)
{
    int r=write(fd->secret->md.osfd,buf,(unsigned int)n);
    if(r<0)PR_SetError(PR_UNKNOWN_ERROR,errno);
    return (PRInt32)r;
}
static PRInt32 xk_file_seek(PRFileDesc *fd,PRInt32 offset,PRSeekWhence how)
{
    long r=lseek(fd->secret->md.osfd,(long)offset,(int)how);
    if(r<0)PR_SetError(PR_UNKNOWN_ERROR,errno);
    return (PRInt32)r;
}
static PRInt32 xk_file_available(PRFileDesc *fd)
{
    long cur=lseek(fd->secret->md.osfd,0L,SEEK_CUR);
    long end;
    if(cur<0)return -1;
    end=lseek(fd->secret->md.osfd,0L,SEEK_END);
    lseek(fd->secret->md.osfd,cur,SEEK_SET);
    return end<0?-1:(PRInt32)(end-cur);
}
static void xk_info_fill(PRFileInfo *p,const struct stat *st)
{
    PRInt64 factor;
    memset(p,0,sizeof(*p));
    p->type=((st->st_mode&S_IFMT)==S_IFDIR)?PR_FILE_DIRECTORY:PR_FILE_FILE;
    p->size=(PRUint32)st->st_size;
    LL_I2L(factor,1000000);
    LL_I2L(p->creationTime,(PRInt32)st->st_ctime);
    LL_I2L(p->modifyTime,(PRInt32)st->st_mtime);
    LL_MUL(p->creationTime,p->creationTime,factor);
    LL_MUL(p->modifyTime,p->modifyTime,factor);
}
static PRStatus xk_file_info(PRFileDesc *fd,PRFileInfo *info)
{
    struct stat st;
    if(fstat(fd->secret->md.osfd,&st)!=0){PR_SetError(PR_UNKNOWN_ERROR,errno);return PR_FAILURE;}
    xk_info_fill(info,&st);return PR_SUCCESS;
}
static PRInt16 xk_file_poll(PRFileDesc *fd,PRInt16 in,PRInt16 *out)
{
    (void)fd; if(out)*out=in; return in;
}
static void xk_init_fmethods(void)
{
    if(xk_fmethods_ready)return;
    xk_fmethods=_pr_faulty_methods;
    xk_fmethods.file_type=PR_DESC_FILE;
    xk_fmethods.close=xk_file_close;
    xk_fmethods.read=xk_file_read;
    xk_fmethods.write=xk_file_write;
    xk_fmethods.seek=xk_file_seek;
    xk_fmethods.available=xk_file_available;
    xk_fmethods.fileInfo=xk_file_info;
    xk_fmethods.poll=xk_file_poll;
    xk_fmethods_ready=PR_TRUE;
}
const PRIOMethods *PR_GetFileMethods(void)
{
    if(!_pr_initialized)_PR_ImplicitInitialization();
    xk_init_fmethods();return &xk_fmethods;
}
PRFileDesc *PR_Open(const char *name,PRIntn flags,PRIntn mode)
{
    int f=O_BINARY;int fd;PRFileDesc *p;
    if(!name)return NULL;
    if(flags & PR_RDWR)f|=O_RDWR;
    else if(flags & PR_WRONLY)f|=O_WRONLY;
    else f|=O_RDONLY;
    if(flags & PR_CREATE_FILE)f|=O_CREAT;
    if(flags & PR_APPEND)f|=O_APPEND;
    if(flags & PR_TRUNCATE)f|=O_TRUNC;
    if(!_pr_initialized)_PR_ImplicitInitialization();
    fd=open(name,f,(int)mode);
    if(fd<0){PR_SetError(PR_UNKNOWN_ERROR,errno);return NULL;}
    xk_init_fmethods();
    p=PR_AllocFileDesc((PRInt32)fd,&xk_fmethods);
    if(!p)close(fd);
    return p;
}
PRStatus PR_Delete(const char *name)
{
    if(name && remove(name)==0)return PR_SUCCESS;
    PR_SetError(PR_UNKNOWN_ERROR,errno);return PR_FAILURE;
}
PRStatus PR_GetFileInfo(const char *name,PRFileInfo *info)
{
    struct stat st;
    if(!name || !info)return PR_FAILURE;
    if(stat(name,&st)!=0){PR_SetError(PR_UNKNOWN_ERROR,errno);return PR_FAILURE;}
    xk_info_fill(info,&st);return PR_SUCCESS;
}
/* OS/2 native directory enumeration, matches NSPR's opaque PRDir API. */
struct PRDir {
    HDIR handle;
    PRDirEntry entry;
    FILEFINDBUF3 info;
    PRBool have_first;
};
PRDir *PR_OpenDir(const char *name)
{
    PRDir *dir; char path[512]; ULONG n=1; APIRET rc; size_t len;
    if(!name)return NULL;
    len=strlen(name);
    if(len+3>=sizeof(path))return NULL;
    dir=(PRDir*)calloc(1,sizeof(*dir));if(!dir)return NULL;
    strcpy(path,name);
    if(len && path[len-1]!='\\' && path[len-1]!='/')strcat(path,"\\");
    strcat(path,"*");
    dir->handle=HDIR_CREATE;
    rc=DosFindFirst(path,&dir->handle,FILE_DIRECTORY|FILE_ARCHIVED|FILE_HIDDEN|FILE_SYSTEM|FILE_READONLY,
                     &dir->info,sizeof(dir->info),&n,FIL_STANDARD);
    if(rc==0)dir->have_first=PR_TRUE;
    else {free(dir);PR_SetError(PR_UNKNOWN_ERROR,(PRInt32)rc);return NULL;}
    return dir;
}
PRDirEntry *PR_ReadDir(PRDir *dir,PRDirFlags flags)
{
    APIRET rc; ULONG n;
    if(!dir)return NULL;
    for(;;){
        if(dir->have_first)dir->have_first=PR_FALSE;
        else {n=1;rc=DosFindNext(dir->handle,&dir->info,sizeof(dir->info),&n);
          if(rc!=0)return NULL;}
        if((flags&PR_SKIP_DOT) && strcmp(dir->info.achName,".")==0)continue;
        if((flags&PR_SKIP_DOT_DOT) && strcmp(dir->info.achName,"..")==0)continue;
        if((flags&PR_SKIP_HIDDEN) && (dir->info.attrFile&FILE_HIDDEN))continue;
        dir->entry.name=dir->info.achName;
        return &dir->entry;
    }
}
PRStatus PR_CloseDir(PRDir *dir)
{
    APIRET rc;
    if(!dir)return PR_SUCCESS;
    rc=DosFindClose(dir->handle);free(dir);
    return rc==0?PR_SUCCESS:PR_FAILURE;
}
