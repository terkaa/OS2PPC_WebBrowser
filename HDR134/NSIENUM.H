/* M7 IDL-derived declarations: xpcom/ds/nsIEnumerator.idl (June 1999). */
#ifndef M7_NSIENUM_H
#define M7_NSIENUM_H
#include "NSISUP.H"
#define NS_ISIMPLEENUMERATOR_IID {0xd1899240,0xf9d2,0x11d2,{0xbd,0xd6,0x00,0x00,0x64,0x65,0x73,0x74}}
#define NS_IENUMERATOR_IID {0xad385286,0xcbc4,0x11d2,{0x8c,0xca,0x00,0x60,0xb0,0xfc,0x14,0xa3}}
#define NS_IBIDIRECTIONALENUMERATOR_IID {0x75f158a0,0xcadd,0x11d2,{0x8c,0xca,0x00,0x60,0xb0,0xfc,0x14,0xa3}}
class nsISimpleEnumerator : public nsISupports {
public: NS_DEFINE_STATIC_IID_ACCESSOR(NS_ISIMPLEENUMERATOR_IID)
  NS_IMETHOD HasMoreElements(PRBool *_retval)=0;
  NS_IMETHOD GetNext(nsISupports **_retval)=0;
};
class nsIEnumerator : public nsISupports {
public: NS_DEFINE_STATIC_IID_ACCESSOR(NS_IENUMERATOR_IID)
  NS_IMETHOD First()=0;
  NS_IMETHOD Next()=0;
  NS_IMETHOD CurrentItem(nsISupports **_retval)=0;
  NS_IMETHOD IsDone()=0;
};
class nsIBidirectionalEnumerator : public nsIEnumerator {
public: NS_DEFINE_STATIC_IID_ACCESSOR(NS_IBIDIRECTIONALENUMERATOR_IID)
  NS_IMETHOD Last()=0;
  NS_IMETHOD Prev()=0;
};
#endif
