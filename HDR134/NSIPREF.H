/* Interface declarations transcribed from original Mozilla M7
 * modules/libpref/public/nsIPref.idl (June 1999).
 * No SpiderMonkey runtime is linked. See IDLPREF/IPREF.IDL. */
#ifndef M7_NSIPREF_H
#define M7_NSIPREF_H
#include "NSISUP.H"
#include "NSROOTID.H"
struct JSContext; struct JSObject; class nsIFileSpec;
typedef int (*PrefChangedFunc)(const char *, void *);
#define NS_IPREF_IID {0xa22ad7b0,0xca86,0x11d1,{0xa9,0xa4,0x00,0x80,0x5f,0x8a,0x7a,0xc4}}
class nsIPref : public nsISupports {
public:
  NS_DEFINE_STATIC_IID_ACCESSOR(NS_IPREF_IID)
  NS_IMETHOD StartUp() = 0;
  NS_IMETHOD ReadUserPrefs() = 0;
  NS_IMETHOD ReadUserPrefsFrom(nsIFileSpec * spec) = 0;
  NS_IMETHOD ShutDown() = 0;
  NS_IMETHOD ReadUserJSFile(nsIFileSpec * filename) = 0;
  NS_IMETHOD ReadLIJSFile(nsIFileSpec * filename) = 0;
  NS_IMETHOD EvaluateConfigScript(const char * js_buffer, PRUint32 length, PRBool bGlobalContext, PRBool bCallbacks) = 0;
  NS_IMETHOD EvaluateConfigScriptFile(const char * js_buffer, PRUint32 length, nsIFileSpec * filename, PRBool bGlobalContext, PRBool bCallbacks) = 0;
  NS_IMETHOD SavePrefFileAs(nsIFileSpec * filename) = 0;
  NS_IMETHOD SaveLIPrefFile(nsIFileSpec * filename) = 0;
  NS_IMETHOD GetConfigContext(JSContext ** aConfigContext) = 0;
  NS_IMETHOD GetGlobalConfigObject(JSObject ** aGlobalConfigObject) = 0;
  NS_IMETHOD GetPrefConfigObject(JSObject ** aPrefConfigObject) = 0;
  NS_IMETHOD GetIntPref(const char * pref, PRInt32 * _retval) = 0;
  NS_IMETHOD GetBoolPref(const char * pref, PRBool * _retval) = 0;
  NS_IMETHOD GetBinaryPref(const char * pref, void * buf, PRInt32 * buf_length) = 0;
  NS_IMETHOD GetColorPref(const char * pref, PRUint8 * red, PRUint8 * green, PRUint8 * blue) = 0;
  NS_IMETHOD GetColorPrefDWord(const char * pref, PRInt32 * _retval) = 0;
  NS_IMETHOD GetRectPref(const char * pref, PRInt16 * left, PRInt16 * top, PRInt16 * right, PRInt16 * bottom) = 0;
  NS_IMETHOD SetCharPref(const char * pref, const char * value) = 0;
  NS_IMETHOD SetIntPref(const char * pref, PRInt32 value) = 0;
  NS_IMETHOD SetBoolPref(const char * pref, PRBool value) = 0;
  NS_IMETHOD SetBinaryPref(const char * pref, void * value, PRUint32 size) = 0;
  NS_IMETHOD SetColorPref(const char * pref, PRUint8 red, PRUint8 green, PRUint8 blue) = 0;
  NS_IMETHOD SetColorPrefDWord(const char * pref, PRUint32 colorref) = 0;
  NS_IMETHOD SetRectPref(const char * pref, PRInt16 left, PRInt16 top, PRInt16 right, PRInt16 bottom) = 0;
  NS_IMETHOD ClearUserPref(const char * pref_name) = 0;
  NS_IMETHOD GetDefaultIntPref(const char * pref, PRInt32 * _retval) = 0;
  NS_IMETHOD GetDefaultBoolPref(const char * pref, PRBool * _retval) = 0;
  NS_IMETHOD GetDefaultBinaryPref(const char * pref, void * value, PRInt32 * length) = 0;
  NS_IMETHOD GetDefaultColorPref(const char * pref, PRUint8 * red, PRUint8 * green, PRUint8 * blue) = 0;
  NS_IMETHOD GetDefaultColorPrefDWord(const char * pref, PRInt32 * _retval) = 0;
  NS_IMETHOD GetDefaultRectPref(const char * pref, PRInt16 * left, PRInt16 * top, PRInt16 * right, PRInt16 * bottom) = 0;
  NS_IMETHOD SetDefaultCharPref(const char * pref, const char * value) = 0;
  NS_IMETHOD SetDefaultIntPref(const char * pref, PRInt32 value) = 0;
  NS_IMETHOD SetDefaultBoolPref(const char * pref, PRBool value) = 0;
  NS_IMETHOD SetDefaultBinaryPref(const char * pref, void * value, PRUint32 size) = 0;
  NS_IMETHOD SetDefaultColorPref(const char * pref, PRUint8 red, PRUint8 green, PRUint8 blue) = 0;
  NS_IMETHOD SetDefaultRectPref(const char * pref, PRInt16 left, PRInt16 top, PRInt16 right, PRInt16 bottom) = 0;
  NS_IMETHOD CopyCharPref(const char * pref, char ** _retval) = 0;
  NS_IMETHOD CopyBinaryPref(const char * pref, PRInt32 * size, void ** _retval) = 0;
  NS_IMETHOD CopyDefaultCharPref(const char * pref, char ** _retval) = 0;
  NS_IMETHOD CopyDefaultBinaryPref(const char * pref, PRInt32 * size, void ** _retval) = 0;
  NS_IMETHOD GetFilePref(const char * pref, nsIFileSpec ** _retval) = 0;
  NS_IMETHOD SetFilePref(const char * pref, nsIFileSpec * value, PRBool setDefault) = 0;
  NS_IMETHOD PrefIsLocked(const char * pref, PRBool * _retval) = 0;
  NS_IMETHOD SavePrefFile() = 0;
  NS_IMETHOD RegisterCallback(const char * domain, PrefChangedFunc callback, void * closure) = 0;
  NS_IMETHOD UnregisterCallback(const char * domain, PrefChangedFunc callback, void * closure) = 0;
  NS_IMETHOD CopyPrefsTree(const char * srcRoot, const char * destRoot) = 0;
  NS_IMETHOD DeleteBranch(const char * branchName) = 0;
  NS_IMETHOD CreateChildList(const char * parent_node, char ** _retval) = 0;
  NS_IMETHOD NextChild(const char * child_list, PRInt16 * index, char ** _retval) = 0;
};
#endif
