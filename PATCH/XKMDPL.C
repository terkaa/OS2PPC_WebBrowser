/* Mozilla M7 NSPR _PR_MD_PR_POLL using XKSOCK, with layer poll hooks. */
#include "primpl.h"
#include "xksock.h"

PRInt32 _PR_MD_PR_POLL(PRPollDesc *pds,PRIntn npds,PRIntervalTime timeout)
{
 XksPollFd p[XKS_MAXPOLL];
 PRIntn which[XKS_MAXPOLL];PRInt16 onread[XKS_MAXPOLL],onwrite[XKS_MAXPOLL];
 PRPollDesc *d;PRFileDesc *bottom;PRThread *me=_PR_MD_CURRENT_THREAD();
 PRInt32 rc,ready=0,immediate=0;PRIntn i,j=0;PRUint32 ms;
 if(_PR_PENDING_INTERRUPT(me)){
  me->flags &= ~_PR_INTERRUPT;
  PR_SetError(PR_PENDING_INTERRUPT_ERROR,0);return -1;
 }
 if(npds<0 || npds>XKS_MAXPOLL || (npds && !pds)){
  PR_SetError(PR_INVALID_ARGUMENT_ERROR,0);return -1;
 }
 if(npds==0){PR_Sleep(timeout);return 0;}
 for(i=0;i<npds;i++){
  PRInt16 in_read=0,in_write=0,out_read=0,out_write=0;
  d=&pds[i];d->out_flags=0;
  if(!d->fd || !d->in_flags)continue;
  if((d->in_flags&PR_POLL_READ) && d->fd->methods->poll)
   in_read=d->fd->methods->poll(d->fd,(PRInt16)(d->in_flags&~PR_POLL_WRITE),&out_read);
  if((d->in_flags&PR_POLL_WRITE) && d->fd->methods->poll)
   in_write=d->fd->methods->poll(d->fd,(PRInt16)(d->in_flags&~PR_POLL_READ),&out_write);
  d->out_flags=(PRInt16)((in_read&out_read)|(in_write&out_write));
  if(d->out_flags){immediate++;continue;}
  bottom=PR_GetIdentitiesLayer(d->fd,PR_NSPR_IO_LAYER);
  if(!bottom || !bottom->secret || bottom->secret->state!=_PR_FILEDESC_OPEN){
   d->out_flags=PR_POLL_NVAL;immediate++;continue;
  }
  p[j].fd=(int)bottom->secret->md.osfd;
  p[j].events=0;p[j].revents=0;
  /* Use the layer's translated interest, not its caller's raw interest. */
  if(in_read&PR_POLL_READ)p[j].events|=XKS_POLLIN;
  if(in_read&PR_POLL_WRITE)p[j].events|=XKS_POLLOUT;
  if(in_write&PR_POLL_READ)p[j].events|=XKS_POLLIN;
  if(in_write&PR_POLL_WRITE)p[j].events|=XKS_POLLOUT;
  if(d->in_flags&PR_POLL_EXCEPT)p[j].events|=XKS_POLLERR;
  /* Store caller index for 1:1 mapping of results. */
  if(p[j].events){
   which[j]=i;
   onread[j]=(PRInt16)(((in_read&PR_POLL_READ)?PR_POLL_READ:0)|((in_write&PR_POLL_READ)?PR_POLL_WRITE:0));
   onwrite[j]=(PRInt16)(((in_read&PR_POLL_WRITE)?PR_POLL_READ:0)|((in_write&PR_POLL_WRITE)?PR_POLL_WRITE:0));
   j++;
  }
 }
 if(j){
  if(immediate || timeout==PR_INTERVAL_NO_WAIT)ms=0;
  else if(timeout==PR_INTERVAL_NO_TIMEOUT)ms=0xffffffffU;
  else ms=PR_IntervalToMilliseconds(timeout);
  rc=xks_poll(p,j,ms==0xffffffffU?-1:ms>2147483647U?2147483647:(int)ms);
  if(rc<0){
   if(xks_errno==XKS_EBADF)PR_SetError(PR_BAD_DESCRIPTOR_ERROR,xks_errno);
   else if(xks_errno==XKS_EINVAL)PR_SetError(PR_INVALID_ARGUMENT_ERROR,xks_errno);
   else PR_SetError(PR_IO_ERROR,xks_errno);
   return -1;
  }
  for(i=0;i<j;i++){
   PRInt16 flags=0;
   d=&pds[which[i]];
   if(p[i].revents & XKS_POLLIN)flags|=onread[i];
   if(p[i].revents & XKS_POLLOUT)flags|=onwrite[i];
   if(p[i].revents & XKS_POLLERR)flags|=PR_POLL_ERR;
   if(p[i].revents & XKS_POLLHUP)flags|=PR_POLL_HUP;
   if(p[i].revents & XKS_POLLNVAL)flags|=PR_POLL_NVAL;
   d->out_flags=flags;
  }
 }
 for(i=0;i<npds;i++)if(pds[i].out_flags)ready++;
 return ready;
}
