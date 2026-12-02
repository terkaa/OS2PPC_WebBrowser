/* M7 IDL-derived declarations: xpcom/ds/nsICollection.idl (June 1999). */
#ifndef M7_NSICOLL_H
#define M7_NSICOLL_H
#include "NSISUP.H"
#include "NSIENUM.H"
#define NS_ICOLLECTION_IID {0x83b6019c,0xcbc4,0x11d2,{0x8c,0xca,0x00,0x60,0xb0,0xfc,0x14,0xa3}}
class nsICollection : public nsISupports {
public: NS_DEFINE_STATIC_IID_ACCESSOR(NS_ICOLLECTION_IID)
  NS_IMETHOD Count(PRUint32 *_retval)=0;
  NS_IMETHOD GetElementAt(PRUint32 index, nsISupports **_retval)=0;
  NS_IMETHOD SetElementAt(PRUint32 index,nsISupports *item)=0;
  NS_IMETHOD AppendElement(nsISupports *item)=0;
  NS_IMETHOD RemoveElement(nsISupports *item)=0;
  NS_IMETHOD Enumerate(nsIEnumerator **_retval)=0;
  NS_IMETHOD Clear()=0;
};
#endif
