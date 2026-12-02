/* Mozilla M7 preference API for the headless OS/2 PowerPC port.
 * Lightweight, functional typed preference storage derived from the
 * value/default/callback semantics of M7 modules/libpref/src/prefapi.c.
 * JavaScript file evaluation, autoconfiguration and UI are intentionally
 * NOT included.  No SpiderMonkey engine or JavaScript bytecode is linked.
 */
#include "PREFAPI.H"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct XKPref {
    struct XKPref *next;
    char *key;
    PrefType type;
    PRBool has_default, has_user;
    char *dstr,*ustr;
    PRInt32 dint, uintv;
    PRBool dbool, ubool;
} XKPref;
typedef struct XKCallback {
    struct XKCallback *next;
    char *domain;
    PrefChangedFunc func;
    void *arg;
} XKCallback;
static XKPref *xk_prefs=NULL;
static XKCallback *xk_callbacks=NULL;
static PRBool xk_prefs_initialized=PR_FALSE;
static char *xk_copy(const char *s)
{
    char *q; size_t n;
    if(!s) return NULL;
    n=strlen(s)+1; q=(char*)malloc(n);
    if(q) memcpy(q,s,n);
    return q;
}
static XKPref *xk_find(const char *key)
{
    XKPref *p;
    if(!key) return NULL;
    for(p=xk_prefs;p;p=p->next) if(strcmp(p->key,key)==0) return p;
    return NULL;
}
static void xk_notify(const char *key)
{
    XKCallback *c;size_t n;
    for(c=xk_callbacks;c;c=c->next){
        n=strlen(c->domain);
        if(strncmp(key,c->domain,n)==0) (void)(*c->func)(key,c->arg);
    }
}
static PrefResult xk_set(const char *key,PrefType type,const void *val,PRBool isdefault)
{
    XKPref *p; char *v=NULL; PRBool changed=PR_FALSE;
    if(!key || !*key || !val) return PREF_BAD_PARAMETER;
    if(!xk_prefs_initialized) xk_prefs_initialized=PR_TRUE;
    p=xk_find(key);
    if(p && p->type!=type) return PREF_TYPE_CHANGE_ERR;
    if(type==PREF_STRING){v=xk_copy((const char*)val);if(!v)return PREF_OUT_OF_MEMORY;}
    if(!p){
        p=(XKPref*)calloc(1,sizeof(*p));
        if(!p){free(v);return PREF_OUT_OF_MEMORY;}
        p->key=xk_copy(key);
        if(!p->key){free(v);free(p);return PREF_OUT_OF_MEMORY;}
        p->type=type;
        p->next=xk_prefs; xk_prefs=p;
    }
    if(isdefault){
        if(type==PREF_STRING){changed=!p->has_default || strcmp(p->dstr?p->dstr:"",(const char*)val)!=0;free(p->dstr);p->dstr=v;}
        else if(type==PREF_INT){changed=!p->has_default || p->dint!=*(const PRInt32*)val;p->dint=*(const PRInt32*)val;}
        else {changed=!p->has_default || p->dbool!=*(const PRBool*)val;p->dbool=*(const PRBool*)val;}
        p->has_default=PR_TRUE;
        if(p->has_user) changed=PR_FALSE;
    } else {
        if(type==PREF_STRING){changed=!p->has_user || strcmp(p->ustr?p->ustr:"",(const char*)val)!=0;free(p->ustr);p->ustr=v;}
        else if(type==PREF_INT){changed=!p->has_user || p->uintv!=*(const PRInt32*)val;p->uintv=*(const PRInt32*)val;}
        else {changed=!p->has_user || p->ubool!=*(const PRBool*)val;p->ubool=*(const PRBool*)val;}
        p->has_user=PR_TRUE;
    }
    if(changed) {xk_notify(key);return PREF_VALUECHANGED;}
    return PREF_OK;
}
static XKPref *xk_get(const char *key,PrefType type,PRBool isdefault)
{
    XKPref *p=xk_find(key);
    if(!p || p->type!=type || (!p->has_default && !p->has_user)) return NULL;
    if(isdefault && !p->has_default) return NULL;
    return p;
}
PRBool PREF_Init(const char *filename)
{
    /* The M7 preference file format is executable JS; do not execute it. */
    (void)filename;
    xk_prefs_initialized=PR_TRUE;
    return PR_TRUE;
}
void PREF_Cleanup(void)
{
    XKPref *p,*next;
    XKCallback *c,*nc;
    for(p=xk_prefs;p;p=next){next=p->next;free(p->key);free(p->dstr);free(p->ustr);free(p);}
    xk_prefs=NULL;
    for(c=xk_callbacks;c;c=nc){nc=c->next;free(c->domain);free(c);}
    xk_callbacks=NULL;
    xk_prefs_initialized=PR_FALSE;
}
PrefResult PREF_SetCharPref(const char *key,const char *v){return xk_set(key,PREF_STRING,v,PR_FALSE);}
PrefResult PREF_SetIntPref(const char *key,PRInt32 v){return xk_set(key,PREF_INT,&v,PR_FALSE);}
PrefResult PREF_SetBoolPref(const char *key,PRBool v){return xk_set(key,PREF_BOOL,&v,PR_FALSE);}
PrefResult PREF_SetDefaultCharPref(const char *key,const char *v){return xk_set(key,PREF_STRING,v,PR_TRUE);}
PrefResult PREF_SetDefaultIntPref(const char *key,PRInt32 v){return xk_set(key,PREF_INT,&v,PR_TRUE);}
PrefResult PREF_SetDefaultBoolPref(const char *key,PRBool v){return xk_set(key,PREF_BOOL,&v,PR_TRUE);}
static PrefResult xk_strget(const char *key,char *dst,int *length,PRBool def)
{
    XKPref *p=xk_get(key,PREF_STRING,def);
    const char *v;int n;
    if(!p)return PREF_ERROR;
    v=def||!p->has_user?p->dstr:p->ustr;
    if(!v)return PREF_ERROR;
    if(!length)return PREF_BAD_PARAMETER;
    n=(int)strlen(v)+1;
    if(*length==0){*length=n;return PREF_OK;}
    if(!dst)return PREF_BAD_PARAMETER;
    if(*length>0){int available=*length-1;if(available>n-1)available=n-1;
      if(available>0)memcpy(dst,v,(size_t)available);dst[available]=0;}
    return PREF_OK;
}
static PrefResult xk_strcopy(const char *key,char **dst,PRBool def)
{
    XKPref *p=xk_get(key,PREF_STRING,def);const char *v;
    if(!p||!dst)return PREF_ERROR;
    v=def||!p->has_user?p->dstr:p->ustr;
    if(!v)return PREF_ERROR;
    *dst=xk_copy(v);
    return *dst?PREF_OK:PREF_OUT_OF_MEMORY;
}
static PrefResult xk_intget(const char *key,PRInt32 *dst,PRBool def)
{
    XKPref *p=xk_get(key,PREF_INT,def);
    if(!p||!dst)return PREF_ERROR;
    *dst=def||!p->has_user?p->dint:p->uintv;
    return PREF_OK;
}
static PrefResult xk_boolget(const char *key,PRBool *dst,PRBool def)
{
    XKPref *p=xk_get(key,PREF_BOOL,def);
    if(!p||!dst)return PREF_ERROR;
    *dst=def||!p->has_user?p->dbool:p->ubool;
    return PREF_OK;
}
PrefResult PREF_GetCharPref(const char *k,char *b,int *n){return xk_strget(k,b,n,PR_FALSE);}
PrefResult PREF_CopyCharPref(const char *k,char **b){return xk_strcopy(k,b,PR_FALSE);}
PrefResult PREF_GetIntPref(const char *k,PRInt32 *v){return xk_intget(k,v,PR_FALSE);}
PrefResult PREF_GetBoolPref(const char *k,PRBool *v){return xk_boolget(k,v,PR_FALSE);}
PrefResult PREF_GetDefaultCharPref(const char *k,char *b,int *n){return xk_strget(k,b,n,PR_TRUE);}
PrefResult PREF_CopyDefaultCharPref(const char *k,char **b){return xk_strcopy(k,b,PR_TRUE);}
PrefResult PREF_GetDefaultIntPref(const char *k,PRInt32 *v){return xk_intget(k,v,PR_TRUE);}
PrefResult PREF_GetDefaultBoolPref(const char *k,PRBool *v){return xk_boolget(k,v,PR_TRUE);}
PrefResult PREF_CopyConfigString(const char *k,char **b){return xk_strcopy(k,b,PR_TRUE);}
PrefResult PREF_GetConfigInt(const char *k,PRInt32 *v){return xk_intget(k,v,PR_TRUE);}
PrefResult PREF_GetConfigBool(const char *k,PRBool *v){return xk_boolget(k,v,PR_TRUE);}
PrefResult PREF_ClearUserPref(const char *k)
{
    XKPref *p=xk_find(k);
    if(!p || !p->has_user)return PREF_ERROR;
    if(p->type==PREF_STRING){free(p->ustr);p->ustr=NULL;}
    p->has_user=PR_FALSE;
    xk_notify(k);
    return PREF_OK;
}
PrefType PREF_GetPrefType(const char *k)
{
    XKPref *p=xk_find(k);
    return p?p->type:PREF_INVALID;
}
void PREF_RegisterCallback(const char *domain,PrefChangedFunc fn,void *arg)
{
    XKCallback *c;
    if(!domain || !fn)return;
    c=(XKCallback*)calloc(1,sizeof(*c));if(!c)return;
    c->domain=xk_copy(domain);if(!c->domain){free(c);return;}
    c->func=fn;c->arg=arg;c->next=xk_callbacks;xk_callbacks=c;
}
PrefResult PREF_UnregisterCallback(const char *domain,PrefChangedFunc fn,void *arg)
{
    XKCallback *c,*prev=NULL;
    for(c=xk_callbacks;c;prev=c,c=c->next)
      if(c->func==fn && c->arg==arg && strcmp(c->domain,domain)==0){
        if(prev)prev->next=c->next;else xk_callbacks=c->next;
        free(c->domain);free(c);return PREF_OK;
      }
    return PREF_ERROR;
}
